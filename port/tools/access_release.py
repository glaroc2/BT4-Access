#!/usr/bin/env python3
"""The accessible release follows the official one (.github/workflows/accessible-release.yml).

port/release/a11y/VERSION says what this branch is built on: the official release's tag, its commit, and this
fork's own count on top of it. Together they are the release's tag: v0.1.40.0-R5.4 and 1 make v0.1.40.0-R5.4-access.1.
To publish a change of this fork's own, raise the count by one.

    plan             is there a newer official release, or a version of ours not published yet? (GITHUB_OUTPUT)
    merge <tag>      puts that official release under this fork's changes, as one commit; exit status 3 when the two
                     touch the same lines and a person has to look (the files are listed)
    notes            the release's text, for the version in VERSION
"""
import difflib, json, os, pathlib, re, subprocess, sys, tempfile, urllib.error, urllib.request

ROOT = pathlib.Path(__file__).resolve().parents[2]
VERSION = ROOT / "port/release/a11y/VERSION"
OFFICIAL = "NauTaro/DBZ-BT4-Tag-Team-Decomp"
OURS = os.environ.get("GITHUB_REPOSITORY", "glaroc2/BT4-Access")
TAG = re.compile(r"v\d+(?:\.\d+){1,3}(?:-R\d+(?:\.\d+)?)?")
KEEP = ("README.md", "ACCESSIBILITY.md", ".github", "port/release/a11y")  # always this fork's own


def git(*args, check=True):
    r = subprocess.run(["git", *args], cwd=ROOT, stdout=subprocess.PIPE, text=True, encoding="utf-8")
    if check and r.returncode:
        sys.exit(f"git {args[0]} failed")
    return r if not check else r.stdout.strip()


def api(path):
    head = {"User-Agent": "BT4-Access-release", "Accept": "application/vnd.github+json"}
    if os.environ.get("GH_TOKEN"):
        head["Authorization"] = "Bearer " + os.environ["GH_TOKEN"]
    try:
        with urllib.request.urlopen(urllib.request.Request("https://api.github.com/repos/" + path, headers=head), timeout=60) as r:
            return json.load(r)
    except urllib.error.HTTPError as e:
        if e.code == 404:
            return None
        raise


def number(tag):
    base, _, rev = tag.lstrip("v").partition("-R")
    base = [int(x) for x in base.split(".")]
    rev = [int(x) for x in rev.split(".")] if rev else []
    return base + [0] * (4 - len(base)) + rev + [0] * (2 - len(rev))


def current():
    tag, commit, count = VERSION.read_text(encoding="utf-8").split()
    return tag, commit, int(count)


def output(**values):
    text = "".join(f"{k}={v}\n" for k, v in values.items())
    print(text, end="")
    if os.environ.get("GITHUB_OUTPUT"):
        with open(os.environ["GITHUB_OUTPUT"], "a", encoding="utf-8") as f:
            f.write(text)


def plan():
    tag, _, count = current()
    latest = (api(f"{OFFICIAL}/releases/latest") or {}).get("tag_name", "")
    merge = ""
    if TAG.fullmatch(latest) and number(latest) > number(tag):  # (texture packs and the like have other tags)
        merge, tag, count = latest, latest, 1
    version = f"{tag}-access.{count}"
    title = f"{version} could not be released automatically"
    needed = bool(merge) or api(f"{OURS}/releases/tags/{version}") is None
    if needed and os.environ.get("GITHUB_EVENT_NAME") == "schedule":  # a failure already reported waits for a person
        issues = api(f"{OURS}/issues?state=open&per_page=100") or []
        if any(i["title"] == title for i in issues):
            print("already reported: not tried again on its own")
            needed = False
    output(merge=merge, version=version, title=title, needed=str(needed).lower())


def join(base, ours, theirs):
    """Both sides' changes to a few lines, when no line was changed by both. (git also refuses changes that only
    touch each other.) None when they overlap, or when both add something at the same place."""
    def changes(side):
        return [(a, b, side[c:d]) for op, a, b, c, d in difflib.SequenceMatcher(None, base, side, False).get_opcodes() if op != "equal"]
    one, two = changes(ours), changes(theirs)
    for a, b, _ in one:
        for c, d, _ in two:
            if not (b <= c or d <= a) or (a == b == c == d):
                return None
    out, at = [], 0
    for a, b, lines in sorted(one + two, key=lambda x: (x[0], x[1])):
        out += base[at:a] + lines
        at = b
    return out + base[at:]


def neighbours(path, base, other):
    """The merged file when every clash in it is of the kind join() settles, else None."""
    sides = [subprocess.run(["git", "show", f"{c}:{path}"], cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
             for c in ("HEAD", base, other)]
    if any(r.returncode for r in sides):
        return None  # (added or deleted on one side)
    with tempfile.TemporaryDirectory() as d:
        names = [os.path.join(d, n) for n in ("ours", "base", "theirs")]
        for n, r in zip(names, sides):
            pathlib.Path(n).write_bytes(r.stdout)
        text = subprocess.run(["git", "merge-file", "-p", "--diff3", "--marker-size=40", *names], stdout=subprocess.PIPE).stdout
    out, parts = [], None
    for line in text.splitlines(keepends=True):
        mark = line[:40]
        if mark == b"<" * 40:
            parts, now = [[], [], []], 0
        elif parts is not None and mark == b"|" * 40:
            now = 1
        elif parts is not None and mark == b"=" * 40:
            now = 2
        elif parts is not None and mark == b">" * 40:
            joined = join(parts[1], parts[0], parts[2])
            if joined is None:
                return None
            out, parts = out + joined, None
        else:
            (out if parts is None else parts[now]).append(line)
    return b"".join(out)


def merge(new):
    if not TAG.fullmatch(new):
        sys.exit("not an official release's tag")
    old_tag, base, _ = current()
    url = f"https://github.com/{OFFICIAL}"
    git("fetch", "--quiet", "--depth=1", "--no-tags", url, base)
    git("fetch", "--quiet", "--depth=1", "--no-tags", url, f"refs/tags/{new}")
    commit = git("rev-parse", "FETCH_HEAD^{commit}")
    r = git("merge-tree", "--write-tree", "--name-only", "--no-messages", f"--merge-base={base}", "HEAD", commit, check=False)
    if r.returncode not in (0, 1):
        sys.exit("git merge-tree failed")
    tree, *files = r.stdout.split("\n")
    files = sorted({f for f in files if f})
    left = [f for f in files if not any(f == k or f.startswith(k + "/") for k in KEEP)]
    joined = {f: neighbours(f, base, commit) for f in left}
    left = [f for f in left if joined[f] is None]
    if left:
        text = "These files were changed both by the official release and by this fork:\n\n" + "".join(f"- `{f}`\n" for f in left)
        print(text)
        (ROOT / "merge-problem.md").write_text(text, encoding="utf-8")
        sys.exit(3)
    git("read-tree", "-u", "--reset", tree)
    for f, data in joined.items():
        (ROOT / f).write_bytes(data)
        git("add", "--", f)
        print(f"neighbouring changes joined: {f}")
    for k in KEEP:  # one commit, not a merge: the workflow's own token may not push official workflow changes
        git("rm", "-r", "-q", "-f", "--ignore-unmatch", "--", k)
        git("checkout", "HEAD", "--", k)
    VERSION.write_text(f"{new}\n{commit}\n1\n", encoding="utf-8", newline="\n")
    git("add", "--", "port/release/a11y/VERSION")
    git("commit", "-q", "-m", f"Official {new}", "-m",
        f"The changes of {OFFICIAL} from {old_tag} to {new} ({commit}), under this fork's own.")
    print(f"merged {new} ({commit})")


def notes():
    tag, commit, count = current()
    page = f"https://github.com/{OFFICIAL}/releases/tag/{tag}"
    text = (ROOT / "port/release/a11y/RELEASE.md").read_text(encoding="utf-8")
    text = text.replace("{official}", tag.lstrip("v")).replace("{official_page}", page)
    changes = ROOT / "port/release/a11y/CHANGES.md"
    if count > 1 and changes.is_file():
        text += "\n" + changes.read_text(encoding="utf-8")
    top = (ROOT / "CHANGELOG.md").read_text(encoding="utf-8").replace("\r\n", "\n").split("\n# ", 1)[0]
    for part in re.findall(r"<!-- bt4-update:(?:en|es|pt)\n.*?-->", top, re.S):  # what the game's update window reads
        text += "\n" + part + "\n"
    print(text)


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8", newline="\n")
    {"plan": plan, "merge": merge, "notes": notes}[sys.argv[1]](*sys.argv[2:])
