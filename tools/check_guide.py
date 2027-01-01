# SPDX-License-Identifier: Apache-2.0
"""Build the guide's site and test it, in the end in a real browser.

    python3 tools/check_guide.py            build, and run every test
    python3 tools/check_guide.py --serve    build, and serve it to look at

It needs Emscripten on the path, Node 22.23.4 or later with npm, and Chrome, which is the one
installed or the one that the environment variable CHROME names. It writes only in
build-guide/, web/site/node_modules/ and web/site/.astro/. Exit status: 0 when all passes.
"""

import functools
import json
import os
import shutil
import subprocess
import sys
import threading
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BUILT = ROOT / "build-guide"
SITE = ROOT / "web" / "site"
TESTS = ("unit.mjs", "page.mjs", "sound.mjs", "anyone.mjs", "looks.mjs", "spec-page.mjs", "roll.mjs", "frame.mjs")  # side by side


def run(*command, quiet=False, **more):
    done = subprocess.run([str(each) for each in command], cwd=ROOT, text=True,
                          stdout=subprocess.PIPE if quiet else None,
                          stderr=subprocess.STDOUT if quiet else None, **more)
    if done.returncode != 0:
        if quiet:
            sys.stdout.write(done.stdout)
        sys.exit("check_guide: failed: %s" % " ".join(map(str, command)))


def packages():
    """What the lock file says, installed again only when it has changed."""
    lock = (SITE / "package-lock.json").read_bytes()
    stamp = SITE / "node_modules" / ".installed-from"
    if not stamp.is_file() or stamp.read_bytes() != lock:
        run("npm", "ci", "--ignore-scripts", "--no-audit", "--no-fund", "--prefix", SITE, quiet=True)
        stamp.write_bytes(lock)


def command():
    """The groovespec command, for this machine: the tests open the pages it writes."""
    built = BUILT / "command"
    run("cmake", "-S", ROOT, "-B", built, "-DCMAKE_BUILD_TYPE=Release", "-DGROOVESPEC_BUILD_TESTS=OFF", quiet=True)
    run("cmake", "--build", built, "--parallel", quiet=True)
    return built / "tools" / "groovespec" / "groovespec"


def build():
    module = BUILT / "wasm"
    run("emcmake", "cmake", "-S", ROOT, "-B", module, "-DCMAKE_BUILD_TYPE=Release",
        "-DGROOVESPEC_BUILD_TESTS=OFF", quiet=True)
    run("cmake", "--build", module, "--parallel", quiet=True)
    packages()
    run("node", SITE / "build.mjs", module / "web", BUILT / "site")
    return module / "web" / "groovespec.mjs"


PATH = "/groove-spec"  # as GitHub Pages serves it, so that a link from the root is found out


class Files(SimpleHTTPRequestHandler):
    extensions_map = {**SimpleHTTPRequestHandler.extensions_map, ".mjs": "text/javascript",
                      ".js": "text/javascript"}

    def translate_path(self, path):
        inside = path.startswith(PATH + "/")
        return super().translate_path(path[len(PATH):] if inside else "/not-of-the-site")

    def end_headers(self):
        self.send_header("Cache-Control", "no-store")
        super().end_headers()

    def log_message(self, *_):
        pass


class Server(ThreadingHTTPServer):
    request_queue_size = 128  # of the usual 5, a page of many files drops some


def main():
    if sys.argv[1:] not in ([], ["--serve"]):
        sys.stderr.write(__doc__)
        return 2
    for tool in ("emcmake", "node", "npm"):
        if shutil.which(tool) is None:
            sys.exit("check_guide: there is no %s on the path" % tool)
    module = build()
    handler = functools.partial(Files, directory=str(BUILT / "site"))
    server = Server(("127.0.0.1", 8000 if sys.argv[1:] else 0), handler)
    address = "http://127.0.0.1:%d%s" % (server.server_port, PATH)
    if sys.argv[1:]:
        print("The guide is at %s/ until you press Ctrl-C." % address, flush=True)
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            return 0
    threading.Thread(target=server.serve_forever, daemon=True).start()
    specs = subprocess.run([sys.executable, str(ROOT / "tools" / "guide_specs.py")], check=True,
                           capture_output=True, text=True, encoding="utf-8").stdout
    json.loads(specs)
    run("node", "--test", "--test-reporter=spec", *(SITE / "test" / name for name in TESTS),
        env={**os.environ, "GROOVESPEC": str(command()), "GROOVESPEC_MODULE": str(module), "GUIDE_SPECS": specs, "SITE": address,
             "SITE_FOLDER": str(BUILT / "site")})
    return 0


if __name__ == "__main__":
    sys.exit(main())
