# SPDX-License-Identifier: Apache-2.0
"""Compare `groovespec json` with the Python evaluator over every conformance case
and every spec in examples/.

    python3 tools/compare_command.py <path to groovespec>

The two share no code. The command must print what `perform` returns in Python, and
exit 0 for a spec that performs and 1 for one that is refused. It says more of a
refusal than Python does, and that is left out of the comparison: `reason`, and `line`
and `column` where Python gives none. It must be there, though: every refusal needs a
sentence and a place.

Exit status: 0 when every case agrees, 1 when one does not, 2 for wrong use.
"""

import sys

from run_conformance import CASES, README, capabilities_bytes, document_bytes  # noqa: E402
from run_conformance import example_cases, load_case, readme_cases  # noqa: E402

import json  # noqa: E402
import os  # noqa: E402
import subprocess  # noqa: E402
import tempfile  # noqa: E402
from concurrent.futures import ThreadPoolExecutor  # noqa: E402
from pathlib import Path  # noqa: E402

from groovespec import perform  # noqa: E402  (run_conformance puts it on the path)


def every_case():
    """Every conformance case, the README's, and the specs in examples/; or None."""
    cases = [load_case(path.read_bytes(), path.stem) for path in sorted(CASES.glob("*.json"))]
    from_readme, problems = readme_cases(README.read_text(encoding="utf-8"))
    examples = example_cases()
    if not cases or not from_readme or not examples or problems:
        return None
    return cases + from_readme + examples


def _difference(case, command):
    """What is wrong with the command's answer to one case, or None."""
    text, declaration = document_bytes(case), capabilities_bytes(case)
    arguments = [command, "json", "-"]
    with tempfile.TemporaryDirectory() as scratch:
        if declaration is not None:
            engine = Path(scratch) / "engine.json"
            engine.write_bytes(declaration)
            arguments += ["--engine", str(engine)]
        ran = subprocess.run(arguments, input=text, capture_output=True, timeout=60)
    want = perform(text, declaration)
    status = 1 if "refused" in want else 0
    if ran.returncode != status:
        return "exit status %d, expected %d: %s" % (
            ran.returncode,
            status,
            ran.stderr.decode("utf-8", "replace").strip(),
        )
    if ran.stderr:
        return "wrote to standard error: %s" % ran.stderr.decode("utf-8", "replace").strip()
    return compare(want, ran.stdout)


def compare(want, printed):
    """How the JSON in `printed`, bytes, differs from what `perform` returned; or None."""
    try:
        got = json.loads(printed.decode("utf-8"))
    except ValueError as error:
        return "not JSON: %s" % error
    if "refused" in want and len(got.get("refused", [])) == len(want["refused"]):
        for theirs, ours in zip(want["refused"], got["refused"]):
            if not ours.pop("reason", ""):
                return "a refusal has no sentence: %s" % json.dumps(ours)
            if not ours.get("line") or not ours.get("column"):
                return "a refusal has no place: %s" % json.dumps(ours)
            for field in ("line", "column"):
                if field not in theirs:
                    del ours[field]
    # As text, so that 1 and true differ, and with the keys of an object in any order.
    a, b = (json.dumps(value, sort_keys=True) for value in (want, got))
    return None if a == b else "expected %s, got %s" % (a, b)


def main():
    if len(sys.argv) != 2 or not os.path.isfile(sys.argv[1]):
        sys.stderr.write("usage: compare_command.py <path to the built groovespec>\n")
        return 2
    command = os.path.abspath(sys.argv[1])
    cases = every_case()
    if cases is None:
        print("compare_command: the cases cannot be read; run tools/run_conformance.py")
        return 1
    with ThreadPoolExecutor(max_workers=os.cpu_count()) as pool:
        differences = list(pool.map(lambda case: _difference(case, command), cases))
    wrong = 0
    for case, difference in zip(cases, differences):
        if difference:
            wrong += 1
            print("FAIL %s: %s" % (case["case"], difference))
    if wrong:
        print("compare_command: %d of %d cases differ" % (wrong, len(cases)))
        return 1
    print("compare_command: %d cases agree" % len(cases))
    return 0


if __name__ == "__main__":
    sys.exit(main())
