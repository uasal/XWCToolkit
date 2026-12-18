#!/usr/bin/env python3
"""XWCToolkit sync: bring a pinned MagAOX commit into XWCToolkit, reproducibly.

Run from the root of an XWCToolkit clone, with the branch to sync from checked out:

    python3 sync/sync.py all          # = mirror, then check, then compose
    python3 sync/sync.py mirror       # step 1: copy MagAOX history into XWCToolkit's layout
    python3 sync/sync.py check        # step 2: refuse to go on if anything is undecided or inconsistent
    python3 sync/sync.py compose      # step 3: create branch resync/<SYNC_NAME> with the result

Inputs are only the files under sync/ (config.sh says which MagAOX commit) and the checked-out commit.
The same inputs give the same commits, with the same IDs, on any machine. Nothing is pushed.
"""
import argparse, fnmatch, json, os, re, subprocess, sys, tempfile

ROOT = os.getcwd()
SYNC = os.path.join(ROOT, "sync")


def die(msg):
    print("\nSTOP: " + msg, file=sys.stderr)
    sys.exit(1)


def run(*args, cwd=ROOT, env=None, input=None, check=True):
    r = subprocess.run(list(args), cwd=cwd, env=env, input=input, capture_output=True, text=True)
    if check and r.returncode != 0:
        die(f"command failed: {' '.join(args)}\n{r.stdout}{r.stderr}")
    return r.stdout


def git(*args, **kw):
    return run("git", *args, **kw)


def config():
    cfg = {}
    for line in open(os.path.join(SYNC, "config.sh")):
        m = re.match(r'\s*([A-Z_]+)=("?)([^"#]*)\2', line)
        if m:
            cfg[m.group(1)] = m.group(3).strip()
    return cfg


def patterns(name):
    return [l.strip() for l in open(os.path.join(SYNC, name)) if l.strip() and not l.lstrip().startswith("#")]


def excluded_matcher():
    rules = patterns("exclude.txt")
    globs = [r for r in rules if not r.startswith("logtype:")]
    types = [r[len("logtype:"):] for r in rules if r.startswith("logtype:")]
    files = {f"XWCTk/logger/types/{t}.hpp" for t in types} | {f"XWCTk/logger/types/schemas/{t}.fbs" for t in types}
    return (lambda p: p in files or any(fnmatch.fnmatchcase(p, g) for g in globs)), types


def work_dir(args):
    d = os.path.abspath(args.work)
    os.makedirs(d, exist_ok=True)
    return d


# ---------------------------------------------------------------------------------------------- step 1: mirror
def cmd_mirror(args):
    cfg = config(); work = work_dir(args)
    pyver = run(sys.executable, "-c", "import importlib.metadata as m; print(m.version('git-filter-repo'))", check=False).strip()
    if pyver != cfg["GIT_FILTER_REPO_VERSION"]:
        found = "found " + pyver if pyver else "not installed with pip"
        die(f"this sync needs git-filter-repo {cfg['GIT_FILTER_REPO_VERSION']} ({found}): "
            f"pip install git-filter-repo=={cfg['GIT_FILTER_REPO_VERSION']}")

    src = os.path.join(work, "magaox.git")
    if not os.path.isdir(src):
        print(f"cloning {cfg['MAGAOX_URL']} (once; later runs reuse it)")
        run("git", "clone", "--quiet", "--bare", "--no-tags", args.magaox_source or cfg["MAGAOX_URL"], src, cwd=work)
    if subprocess.run(["git", "cat-file", "-e", cfg["MAGAOX_COMMIT"] + "^{commit}"], cwd=src).returncode != 0:
        run("git", "fetch", "--quiet", cfg["MAGAOX_URL"], cfg["MAGAOX_BRANCH"], cwd=src)

    mir = os.path.join(work, "mirror.git")
    run("rm", "-rf", mir)
    run("git", "clone", "--quiet", "--bare", "--no-tags", src, mir, cwd=work)
    for ref in run("git", "for-each-ref", "--format=%(refname)", cwd=mir).split():
        run("git", "update-ref", "-d", ref, cwd=mir)
    run("git", "update-ref", "refs/heads/" + cfg["MAGAOX_BRANCH"], cfg["MAGAOX_COMMIT"], cwd=mir)
    env = dict(os.environ, SYNC_DIR=SYNC)
    print(f"mirroring MagAOX {cfg['MAGAOX_BRANCH']} at {cfg['MAGAOX_COMMIT'][:10]} ...")
    # Commit messages: '#123' means MagAOX's issue or pull request 123. Written out as 'magao-x/MagAOX#123', so
    # that on GitHub it links there, and a 'Closes #123' cannot close XWCToolkit's own issue 123.
    msg_cb = "import re\nreturn re.sub(rb'(?<![A-Za-z0-9_/&.#-])#([0-9]+)\\b', rb'magao-x/MagAOX#\\1', message)"
    # Each mirror commit records the MagAOX commit it was made from, as a trailer line
    # 'MagAOX-original: magao-x/MagAOX@<id>' (a link on GitHub). Not 'MagAOX-commit:', which marks syncs.
    commit_cb = (
        "if commit.original_id:\n"
        "    msg = commit.message.rstrip(b'\\n')\n"
        "    last = msg.split(b'\\n\\n')[-1].split(b'\\n')\n"
        "    trailers = len(msg.split(b'\\n\\n')) > 1 and all(re.match(rb'^[A-Za-z0-9-]+: ', l) for l in last)\n"
        "    commit.message = msg + (b'\\n' if trailers else b'\\n\\n') + b'MagAOX-original: magao-x/MagAOX@' + commit.original_id + b'\\n'\n")
    run("git", "filter-repo", "--force", "--quiet", "--paths-from-file", os.path.join(SYNC, "paths.txt"),
        "--file-info-callback", os.path.join(SYNC, "mirror_callback.py"), "--message-callback", msg_cb,
        "--commit-callback", "import re\n" + commit_cb, "--preserve-commit-hashes", cwd=mir, env=env)
    tip = run("git", "rev-parse", "refs/heads/" + cfg["MAGAOX_BRANCH"], cwd=mir).strip()
    cmap = dict(l.split() for l in open(os.path.join(mir, "filter-repo", "commit-map")) if not l.startswith("old"))
    jan = cmap.get(run("git", "rev-parse", cfg["MAGAOX_JANUARY_BASE"], cwd=src).strip())
    if not jan or set(jan) == {"0"}:
        die("the January base commit did not map to a mirrored commit")

    # A mirror branch that has been published must only ever move forward. Published means on GitHub: run
    # 'git fetch origin' first. A local mirror branch that was never pushed is simply replaced.
    ref = "refs/heads/mirror/magaox/" + cfg["MAGAOX_BRANCH"]
    published = "refs/remotes/origin/mirror/magaox/" + cfg["MAGAOX_BRANCH"]
    old = git("rev-parse", "--verify", "--quiet", published, check=False).strip()
    if old:
        git("fetch", "--quiet", mir, tip)
        if subprocess.run(["git", "merge-base", "--is-ancestor", old, tip], cwd=ROOT).returncode != 0:
            die(f"the new mirror does not contain the published {published} ({old[:10]}): the mirror would "
                "rewrite published history. Was paths.txt, exclude.txt or mirror_callback.py changed for something "
                "already mirrored?")
    git("fetch", "--quiet", mir, f"+refs/heads/{cfg['MAGAOX_BRANCH']}:{ref}")
    state = dict(mirror_tip=tip, january_base_mirrored=jan, magaox_commit=cfg["MAGAOX_COMMIT"],
                 magaox_date=run("git", "log", "-1", "--format=%cI", cfg["MAGAOX_COMMIT"], cwd=src).strip())
    json.dump(state, open(os.path.join(work, "state.json"), "w"), indent=1)
    print(f"mirror: {ref} = {tip}")
    print(f"January base {cfg['MAGAOX_JANUARY_BASE'][:10]} is mirrored as {jan}")


# ----------------------------------------------------------------------------------------------- step 2: check
def last_synced_magaox(cfg):
    out = git("log", "--format=%(trailers:key=MagAOX-commit,valueonly)", "HEAD").split()
    return out[0] if out else cfg["MAGAOX_JANUARY_BASE"]


def cmd_check(args):
    cfg = config(); work = work_dir(args)
    state = json.load(open(os.path.join(work, "state.json")))
    mir = os.path.join(work, "mirror.git"); src = os.path.join(work, "magaox.git")
    is_excluded, out_types = excluded_matcher()
    problems = []

    # Nothing left out appears in any mirrored commit ...
    ever = set(run("git", "log", "--all", "--format=", "--name-only", cwd=mir).split())
    bad = sorted(p for p in ever if is_excluded(p))
    if bad:
        problems.append("left-out files appear in the mirror:\n  " + "\n  ".join(bad[:20]))
    tipfiles = run("git", "ls-tree", "-r", "--name-only", state["mirror_tip"], cwd=mir).split("\n")
    code_files = [p for p in tipfiles if p.endswith((".hpp", ".cpp", ".h", ".c", ".dat"))]
    # ... and no mirrored code uses a left-out log type (comments don't count).
    # a use is the type as a template argument, qualified with ::, or in an include path; not the bare word,
    # since some type names (observer) are ordinary words. logCodes.dat lines name types first on the line.
    alt = "|".join(map(re.escape, out_types))
    upper = "|".join(re.escape(t.upper()) for t in out_types)   # eventCodes::TEXT_LOG style constants
    type_re = re.compile(rf"(?:<\s*|::|/|^\s*)({alt})\b(?!\w)|\b({alt})\s*(?:::|>|\.hpp)|eventCodes::({upper})\b", re.M)
    uses = {}
    for p in code_files:
        text = run("git", "show", f"{state['mirror_tip']}:{p}", cwd=mir)
        text = re.sub(r"//[^\n]*|/\*.*?\*/", "", text, flags=re.S)
        if p.endswith(".dat"):
            text = re.sub(r"#[^\n]*", "", text)
        for m in type_re.finditer(text):
            uses.setdefault((m.group(1) or m.group(2) or m.group(3)).lower(), set()).add(p)
    for t, ps in sorted(uses.items()):
        problems.append(f"left-out log type {t} is still used by mirrored code: {', '.join(sorted(ps)[:5])}")

    # Every MagAOX log type is decided: kept in the core, or left out.
    core = set(patterns("core-logtypes.txt"))
    dat = run("git", "show", f"{cfg['MAGAOX_COMMIT']}:libMagAOX/logger/logCodes.dat", cwd=src)
    magaox_types = [l.split()[0] for l in dat.split("\n") if l.strip() and not l.strip().startswith("#")]
    undecided = [t for t in magaox_types if t not in core and t not in out_types]
    if undecided:
        problems.append("MagAOX has log types that are neither in sync/core-logtypes.txt nor left out in "
                        "sync/exclude.txt; decide them first: " + ", ".join(undecided))

    # Owned files must never also be MagAOX files.
    owned = patterns("xwctk-owned.txt")
    overlap = [p for p in tipfiles if p and any(fnmatch.fnmatchcase(p, g) for g in owned)]
    if overlap:
        problems.append("files listed as XWCToolkit-owned also come from MagAOX: " + ", ".join(overlap[:10]))

    # Report, not a stop: MagAOX changes to tests XWCToolkit replaced, and files new to XWCToolkit.
    last = last_synced_magaox(cfg)
    print(f"MagAOX changes since the last sync ({last[:10]} .. {cfg['MAGAOX_COMMIT'][:10]}):")
    for line in patterns("replaced-tests.txt"):
        orig, repl = line.split()
        log = run("git", "log", "--format=    %h %cs %s", f"{last}..{cfg['MAGAOX_COMMIT']}", "--", orig, cwd=src).rstrip()
        print(f"  {orig}: " + ("unchanged" if not log else f"CHANGED; copy the core parts into {repl}:\n{log}"))
    prev = git("log", "--format=%(trailers:key=Mirror-commit,valueonly)", "HEAD").split()
    prev = prev[0] if prev else state["january_base_mirrored"]
    added = run("git", "diff", "--name-only", "--diff-filter=A", prev, state["mirror_tip"], cwd=mir).split()
    print(f"  {len(added)} files are new to XWCToolkit since the last sync (review them in the pull request).")

    if problems:
        die("\n- " + "\n- ".join(problems))
    print("check: passed")


# --------------------------------------------------------------------------------------------- step 3: compose
def cmd_compose(args):
    cfg = config(); work = work_dir(args)
    state = json.load(open(os.path.join(work, "state.json")))
    if state["magaox_commit"] != cfg["MAGAOX_COMMIT"]:
        die("the mirror was made for another MagAOX commit; run the mirror step again")
    tip, jan = state["mirror_tip"], state["january_base_mirrored"]
    base = git("rev-parse", "HEAD").strip()
    env = dict(os.environ, GIT_AUTHOR_NAME=cfg["SYNC_AUTHOR_NAME"], GIT_AUTHOR_EMAIL=cfg["SYNC_AUTHOR_EMAIL"],
               GIT_COMMITTER_NAME=cfg["SYNC_AUTHOR_NAME"], GIT_COMMITTER_EMAIL=cfg["SYNC_AUTHOR_EMAIL"],
               GIT_AUTHOR_DATE=state["magaox_date"], GIT_COMMITTER_DATE=state["magaox_date"])
    index = os.path.join(work, "index")
    ienv = dict(env, GIT_INDEX_FILE=index)

    def commit(tree, parents, msg):
        pargs = [a for p in parents for a in ("-p", p)]
        return git("-c", "commit.gpgsign=false", "commit-tree", tree, *pargs, "-m", msg, env=env).strip()

    def is_ancestor(a, b):
        return subprocess.run(["git", "merge-base", "--is-ancestor", a, b], cwd=ROOT).returncode == 0

    head = base
    log = []
    # 1. Record, once, which MagAOX commit XWCToolkit's January import came from. Changes no files.
    if not is_ancestor(jan, head):
        head = commit(git("rev-parse", head + "^{tree}").strip(), [head, jan],
                      f"Record the MagAOX commit XWCToolkit's January import came from\n\n"
                      f"XWCToolkit's January 2026 import was copied from MagAOX dev {cfg['MAGAOX_JANUARY_BASE']}.\n"
                      f"This merge records its mirrored copy ({jan}) as already included, so that\n"
                      f"later merges bring in only what MagAOX changed since. It changes no files.")
        log.append(("record January base", head))

    # 2. Merge the mirror. The result is: every file from the mirror, unchanged, plus XWCToolkit's owned files.
    owned = patterns("xwctk-owned.txt")
    mirror_entries = git("ls-tree", "-r", "-z", tip).split("\0")
    ours = git("ls-tree", "-r", "-z", head).split("\0")
    entries, paths = [], set()
    for e in mirror_entries:
        if e:
            entries.append(e); paths.add(e.split("\t", 1)[1])
    removed = []
    for e in ours:
        if not e:
            continue
        p = e.split("\t", 1)[1]
        if any(fnmatch.fnmatchcase(p, g) for g in owned):
            if p in paths:
                die(f"{p} is listed as XWCToolkit-owned but also comes from MagAOX")
            entries.append(e)
        elif p not in paths:
            removed.append(p)
    git("read-tree", "--empty", env=ienv)
    info = "".join(f"{e.split()[0]} {e.split()[2]}\t{e.split(chr(9), 1)[1]}\n" for e in entries)
    git("update-index", "--index-info", env=ienv, input=info)
    tree = git("write-tree", env=ienv).strip()
    msg = (f"Merge MagAOX {cfg['MAGAOX_BRANCH']} at {cfg['MAGAOX_COMMIT'][:10]}\n\n"
           f"Every MagAOX file is taken from the mirror unchanged; XWCToolkit's owned files\n"
           f"(sync/xwctk-owned.txt) are kept as they were.")
    if removed:
        msg += f" {len(removed)} files that were neither are removed:\n\n" + \
               "\n".join("  " + p for p in removed[:400]) + ("\n  ..." if len(removed) > 400 else "")
    msg += f"\n\nMagAOX-commit: {cfg['MAGAOX_COMMIT']}\nMirror-commit: {tip}"
    head = commit(tree, [head, tip], msg)
    log.append(("merge MagAOX", head))

    # 3. XWCToolkit's patches to MagAOX files, and 4. XWCToolkit's own updates for this sync.
    def apply_dir(d, title):
        nonlocal head, tree
        if not os.path.isdir(d):
            return
        for name in sorted(f for f in os.listdir(d) if f.endswith(".patch")):
            git("read-tree", tree, env=ienv)
            r = subprocess.run(["git", "apply", "--cached", "--whitespace=nowarn", os.path.join(d, name)],
                               cwd=ROOT, env=ienv, capture_output=True, text=True)
            if r.returncode != 0:
                die(f"{os.path.relpath(os.path.join(d, name), ROOT)} does not apply. Usually MagAOX changed the "
                    f"lines it touches: update the patch, then run again. Git says:\n{r.stderr}")
            new = git("write-tree", env=ienv).strip()
            if new != tree:
                head = commit(new, [head], f"{title}: {name}"); tree = new
                log.append((name, head))
    apply_dir(os.path.join(SYNC, "patches"), "Apply XWCToolkit patch to MagAOX files")
    apply_dir(os.path.join(SYNC, "updates", cfg["SYNC_NAME"]), "XWCToolkit update for this sync")

    branch = "resync/" + cfg["SYNC_NAME"]
    git("update-ref", "refs/heads/" + branch, head)
    print(f"from {base[:10]}:")
    for what, c in log:
        print(f"  {c[:10]}  {what}")
    print(f"branch {branch} = {head}\ntree {tree}")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("step", choices=["all", "mirror", "check", "compose"])
    ap.add_argument("--work", default=os.path.join(ROOT, "..", "xwctk-sync-work"),
                    help="scratch folder for the MagAOX clone and the mirror (default: ../xwctk-sync-work)")
    ap.add_argument("--magaox-source", help="clone MagAOX from this path or URL instead of MAGAOX_URL")
    args = ap.parse_args()
    if not os.path.isfile(os.path.join(SYNC, "config.sh")):
        die("run this from the root of an XWCToolkit clone")
    for step in (["mirror", "check", "compose"] if args.step == "all" else [args.step]):
        print(f"\n=== {step}")
        globals()["cmd_" + step](args)


if __name__ == "__main__":
    main()
