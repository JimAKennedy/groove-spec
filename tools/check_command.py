# SPDX-License-Identifier: Apache-2.0
"""Run the built groovespec program on a file and on standard input.

    python3 tools/check_command.py <path to groovespec>

tests/command_test.cpp tests what it says. This tests what only a process has: its
arguments, its streams, its exit code, and the same bytes out on every platform.
"""

import subprocess
import sys
import tempfile
from pathlib import Path

VALID = b'{"schemaVersion": 1, "ensemble": {"lanes": {}},\r\n "statements": []}\r\n'
REFUSED = b'{"schemaVersion": 1, "ensemble": {"lanes": {}},\r\n "statements": [], "x": 1}\r\n'


def main():
    command = str(Path(sys.argv[1]).resolve())
    with tempfile.TemporaryDirectory() as scratch:
        # A space in the name, as people have.
        valid, refused = Path(scratch) / "my spec.json", Path(scratch) / "refused.json"
        valid.write_bytes(VALID)
        refused.write_bytes(REFUSED)
        name = str(refused).encode()
        for arguments, given, code, out in (
            (["check", str(valid)], b"", 0, str(valid).encode() + b": valid\n"),
            (["check", "-"], VALID, 0, b"<stdin>: valid\n"),
            (["json", "-"], VALID, 0, b'{"lanes": {}}\n'),
            (["check", str(refused)], b"", 1, name + b":2:25: key not allowed: x\n"),
            (["check", "-"], REFUSED, 1, b"<stdin>:2:25: key not allowed: x\n"),
            (["check"], b"", 2, b""),
            ([], b"", 2, b""),
        ):
            ran = subprocess.run([command] + arguments, input=given, capture_output=True, timeout=60)
            if (ran.returncode, ran.stdout) != (code, out) or bool(ran.stderr) != (code == 2):
                print("FAIL %s: expected %d and %r, got %s" % (arguments, code, out, ran))
                return 1
    print("check_command: the program answers as it should")
    return 0


if __name__ == "__main__":
    sys.exit(main())
