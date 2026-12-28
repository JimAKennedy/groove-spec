# SPDX-License-Identifier: Apache-2.0
"""Say which links of the documents and the cases no longer lead to a page.

    python3 tools/report_links.py            print the report
    python3 tools/report_links.py --issue    keep one GitHub issue about it, with gh

It runs each week and blocks nothing: a site can be down for a day, and that says nothing
about a citation. It tells apart

- a page that is gone: 404, 410, or a site whose name no longer exists;
- a site that gave no answer, or an error of its own, three times;
- a site that refuses programs, which a person can still read. That is no fault.

The issue is opened when a link of the first two kinds is found, written over each week, and
closed when there is none. The exit code is 0 whatever is found, and 1 when nothing at all
answered, which is the fault of this machine's network and not of the links.
"""

import argparse
import collections
import concurrent.futures
import datetime
import http.client
import json
import re
import socket
import ssl
import subprocess
import sys
import time
import urllib.error
import urllib.parse
import urllib.request

from check_references import tracked

TITLE = "Links that no longer lead to a page"
AGENT = {"User-Agent": "Mozilla/5.0 (compatible; reference-check/1.0)", "Accept": "*/*"}
GONE = {404, 410}
REFUSES = {401, 403, 405, 406, 418, 429, 451, 999}
TRIES = 3
UNKNOWN_ISSUER = {19, 20, 21}  # OpenSSL's numbers for a chain that does not reach an issuer known here

Answer = collections.namedtuple("Answer", "kind why")  # kind: well, gone, silent or refuses


def links(files):
    """Every link of the Markdown pages and the JSON files, as address: the files it is in."""
    found = collections.defaultdict(set)
    for path, text in files.items():
        # The schemas have addresses for names, which lead nowhere.
        if not path.endswith((".md", ".json")) or path.startswith("schema/"):
            continue
        if path.endswith(".md"):
            text = re.sub(r"^```.*?^```", "", text, flags=re.M | re.S)
            text = re.sub(r"`[^`\n]*`", "", text)
        for url in re.findall(r"https?://(?:[^\s<>\"'`()\\]|\([^\s<>()]*\))+", text):
            found[url.partition("#")[0].rstrip(".,;:")].add(path)
    return {url: sorted(paths) for url, paths in sorted(found.items())}


def ask(url, patience, context=None):
    """What one request for an address comes to."""
    try:
        with urllib.request.urlopen(urllib.request.Request(url, headers=AGENT), timeout=patience, context=context) as page:
            return Answer("well", str(page.status))
    except urllib.error.HTTPError as e:
        e.close()
        return Answer("gone" if e.code in GONE else "refuses" if e.code in REFUSES else "silent", str(e.code))
    except (OSError, http.client.HTTPException, ValueError) as e:
        why = getattr(e, "reason", None) or e
        if isinstance(why, ssl.SSLCertVerificationError) and why.verify_code in UNKNOWN_ISSUER and context is None:
            # The certificate may be good, and its issuer not known here. A browser finds the issuer for itself.
            # Nothing is sent, and nothing that comes back is used but its status.
            return ask(url, patience, ssl._create_unverified_context())
        if isinstance(why, socket.gaierror):
            return Answer("gone", "no such site")
        return Answer("silent", "no answer in time" if isinstance(why, TimeoutError) else type(why).__name__)


def ask_all(urls, pause, patience):
    """Asks several sites at once, and each site for one page at a time. What gave no answer is asked again."""
    answers, left = {}, list(urls)
    for attempt in range(TRIES):
        if attempt and left:
            time.sleep(pause)
        sites = collections.defaultdict(list)
        for url in left:
            sites[urllib.parse.urlsplit(url).netloc].append(url)
        with concurrent.futures.ThreadPoolExecutor(16) as pool:
            for part in pool.map(lambda of_site: [(url, ask(url, patience)) for url in of_site], sites.values()):
                answers.update(part)
        left = [url for url in left if answers[url].kind == "silent" or answers[url].why == "no such site"]
    return {url: answers[url] for url in urls}


def report(found, answers, since, today):
    """The report, as Markdown. `since` has the day on which a dead link was first reported."""
    def table(kind):
        rows = [f"| <{url}> | {a.why} | {', '.join(found[url])} | {since.get(url, today)} |" for url, a in answers.items() if a.kind == kind]
        return "\n".join(["| Link | Answer | Where it stands | Reported since |", "|---|---|---|---|", *rows]) if rows else "None."

    refusing = [f"- <{url}> ({a.why})" for url, a in answers.items() if a.kind == "refuses"]
    return f"""Of {len(answers)} links, asked for on {today}. This text is written over each week, and the issue closes itself when all are well.
What to do is in `docs/citing.md`.

## Gone

{table("gone")}

## No answer

Asked {TRIES} times. The site may be back tomorrow, so wait until a link has stood here for some weeks.

{table("silent")}

## Refuses programs

These are no fault, and a person has to look. A page that is gone can hide here.

{chr(10).join(refusing) or "None."}
"""


def gh(*args, text=""):
    return subprocess.run(["gh", *args], input=text, check=True, capture_output=True, text=True).stdout


def open_issue():
    """The open issue that this program made, if there is one."""
    listed = json.loads(gh("issue", "list", "--state", "open", "--search", f'in:title "{TITLE}"', "--limit", "50",
                           "--json", "number,title,body,author"))
    # Anyone may open an issue here, and one by a person is not ours to write over.
    return next((i for i in listed if i["title"] == TITLE and i["author"].get("is_bot")), None)


def main(argv=None, today=None):
    parser = argparse.ArgumentParser(description="Say which links no longer lead to a page.")
    parser.add_argument("urls", nargs="*", help="only these, and not those of the documents")
    parser.add_argument("--issue", action="store_true", help="keep one GitHub issue about it")
    parser.add_argument("--pause", type=float, default=20, help="seconds before asking again")
    parser.add_argument("--patience", type=float, default=20, help="seconds to wait for an answer")
    options = parser.parse_args(argv)
    if options.issue and options.urls:
        parser.error("--issue is about the links of the documents, so it takes no addresses")
    today = str(today or datetime.date.today())
    found = {url: ["given by hand"] for url in options.urls} or links(tracked())
    answers = ask_all(list(found), options.pause, options.patience)
    dead = [url for url, a in answers.items() if a.kind in ("gone", "silent")]
    if options.issue and not any(a.why.isdigit() for a in answers.values()):  # not one status from anywhere
        print("report_links: nothing answered at all, so this says nothing about the links", file=sys.stderr)
        return 1
    issue = open_issue() if options.issue else None
    since = dict(re.findall(r"^\| <([^>]+)> \|.*\| (\d{4}-\d\d-\d\d) \|$", issue["body"].replace("\r", ""), flags=re.M)) if issue else {}
    text = report(found, answers, since, today)
    print(text)
    if options.issue and dead:
        where = ("edit", str(issue["number"])) if issue else ("create", "--title", TITLE)
        gh("issue", *where, "--body-file", "-", text=text)
    elif issue:
        gh("issue", "close", str(issue["number"]), "--comment", f"Every link leads to a page again, or to a site that refuses programs ({today}).")
    return 0


if __name__ == "__main__":
    sys.exit(main())
