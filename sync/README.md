# Syncing XWCToolkit with MagAOX

XWCToolkit is MagAOX's core library (MagAOX's `libMagAOX`, here `XWCTk/`) plus flatlogs, INDI, libtelnet and a
few utilities, without MagAOX's instrument apps. This folder holds everything needed to bring a newer MagAOX into
XWCToolkit, so that anyone running it with the same inputs gets the same result, commit for commit.

## What a sync produces

A branch `resync/<SYNC_NAME>` made of these commits, on top of the commit you start from:

1. **Record the January base** (first sync only, changes no files). It tells git that XWCToolkit's January 2026
   import already contains MagAOX up to `MAGAOX_JANUARY_BASE`.
2. **Merge MagAOX.** One parent is XWCToolkit, the other is `mirror/magaox/dev`: MagAOX's history copied into
   XWCToolkit's folder layout. The merged files are exactly:
   - every file from the mirror, unchanged;
   - plus the files XWCToolkit owns (`xwctk-owned.txt`), as they were.

   Anything else is removed, and the commit message lists it.
3. **One commit per patch in `patches/`.** These are the few changes XWCToolkit makes to MagAOX files:
   the flatlogcodes generator's support for app packages' log types (their own generated headers, and the
   hand-over of their codes to log plugins), and the same hand-over in logMeta's entry check.
4. **One commit per patch in `updates/<SYNC_NAME>/`**, if any: changes to XWCToolkit's own files that this sync
   needs, such as CMake changes for new MagAOX code.

Every commit made by the pipeline has the same author and a date taken from the MagAOX commit. So the same
inputs always give the same commit IDs, and two people can compare results by comparing one ID.

Because the merge takes MagAOX's files unchanged, the patch commits apply XWCToolkit's edits to those files again
at every sync: in the history, the merge removes the patched lines and the patch commits put them back, so
`git blame` shows the latest sync's patch commit for them. Only the branch's last commit is meant to build; the
commits between the merge and the last update are steps of one change. To bisect on `main`, use
`git bisect --first-parent`, which steps over each sync as one change.

## The inputs

| File | What it decides |
| --- | --- |
| `config.sh` | which MagAOX commit to sync to; tool versions |
| `paths.txt` | which MagAOX folders XWCToolkit takes, and where they go |
| `exclude.txt` | what XWCToolkit never takes: files, and log types the core doesn't use |
| `core-logtypes.txt` | the log types the core keeps |
| `xwctk-owned.txt` | the files that are XWCToolkit's own |
| `patches/` | XWCToolkit's changes to MagAOX files |
| `replaced-tests.txt` | MagAOX tests XWCToolkit replaces with its own version (they also test left-out types) |
| `mirror_callback.py` | how files are moved and cleaned while mirroring |
| `updates/<SYNC_NAME>/` | XWCToolkit's own changes that this sync needs |
| `skip-tests.txt` | MagAOX tests not built, each with the reason (they don't compile in MagAOX either) |
| `known-failures.txt` | tests known to fail for reasons outside the sync, each with the reason |

Helpers:
- `build_and_test.sh` does a clean build and runs every test. Its report marks each failure as "known" or "NEW".
- `make_replaced_tests.py` regenerates the replaced tests from MagAOX.
- `env/install_xwctk_deps_ubuntu24.sh` installs the build dependencies.
- `env/configure_system_ubuntu24.sh` configures the computer as MagAO-X's are: users, groups, `/opt/MagAOX` folders,
  sudo rules, aliases, role and shared memory, which apps need.

In the mirror's commit messages, `#123` is written as `magao-x/MagAOX#123`, so that on GitHub it links to MagAOX,
and a "Closes #123" cannot close XWCToolkit's own issue 123. Each mirror commit also ends with a line
`MagAOX-original: magao-x/MagAOX@<id>`, naming the MagAOX commit it was made from (a link on GitHub).

**`paths.txt`, `exclude.txt` and `mirror_callback.py` are fixed once the mirror is published.** Changing what
they produce for MagAOX commits that are already mirrored would rewrite published history. The mirror step
refuses to do that.

## Running a sync

On Ubuntu 24.04, once per machine:

```bash
bash sync/env/install_xwctk_deps_ubuntu24.sh     # build dependencies at pinned versions, about 15 minutes
sudo apt-get install -y python3-pip
python3 -m pip install --user --break-system-packages git-filter-repo==2.47.0
export PATH="$HOME/.local/bin:$PATH"             # where pip puts git-filter-repo; new logins add it by themselves
```

Then, in an XWCToolkit clone with the starting branch checked out (normally `main`):

```bash
python3 sync/sync.py all          # mirror, check, compose; creates branch resync/<SYNC_NAME>
git switch resync/<SYNC_NAME>     # SYNC_NAME is set in sync/config.sh
bash sync/build_and_test.sh       # clean build, all tests, short report; run as your normal user
                                  # exit status 1 if a test fails that known-failures.txt does not list
```

`sync.py all` stops with a message, before it creates the resync branch, if:
- MagAOX added a log type that is neither kept nor left out: add it to `core-logtypes.txt` or `exclude.txt`;
- something left out appears in the mirror, or a left-out log type is still used by MagAOX code;
- a file listed as XWCToolkit-owned also exists in MagAOX;
- a patch in `patches/` no longer applies, because MagAOX changed those lines: update the patch;
- the new mirror would rewrite already-published mirror history.

It also reports, without stopping:
- changes MagAOX made to the tests XWCToolkit replaced, to copy across by hand;
- how many files are new to XWCToolkit, to review in the pull request.

## Building and testing a published sync (for colleagues)

On Ubuntu 24.04 (x86_64 or arm64), as your normal user:

```bash
git clone https://github.com/uasal/XWCToolkit.git && cd XWCToolkit
git switch --detach <tag or commit>                 # the exact version to test
bash sync/env/install_xwctk_deps_ubuntu24.sh        # once per machine; asks for your sudo password
bash sync/env/configure_system_ubuntu24.sh --role workstation   # once per machine: configure it as MagAO-X does
# log out and back in, so that your new groups and settings take effect
bash sync/build_and_test.sh                         # clean build, all tests, report in _build/xwctk-report.txt
```

`configure_system_ubuntu24.sh` does what magao-x-setup does for MagAO-X's computers, apart from what only the
instrument's own computers need (its header lists the differences):
- the groups `magaox` and `magaox-dev`, and you in both; the users `xsup` and `xdev`, without passwords;
- the folders in `/opt/MagAOX` with MagAO-X's owners and permissions, plus `plugins` (log plugins, writable only by
  root) and `apps` (where app packages are cloned), and an empty `config/magaox.conf`;
- sudo rules: members of `magaox` become `xsup` and run `write_magaox_pidfile` without a password; members of
  `magaox-dev` have sudo with their own password;
- the aliases `xsupify`/`xsupdo` and `xdevify`/`xdevdo` (become, or run a command as, `xsup` or `xdev`) and
  `teldump` (logdump for telemetry), also in terminal windows of a desktop session;
- `MAGAOX_ROLE` from `--role`: `xctrl` starts the apps listed in `/opt/MagAOX/config/proclist_<role>.txt`;
- `/milk/shm`, the shared memory for image streams, mounted at every boot;
- no automatic upgrades, the system log kept across reboots, and a higher file-watch limit (for VS Code over SSH).

It is safe to run again; it then sets owners and permissions again. Apps run as `xsup`, which owns
`/opt/MagAOX/logs`: an app run by anyone else stops with "You are running this app as the wrong user".

The report lists any failures as "known" (with the reason, from `known-failures.txt`) or "NEW". Send the report
with any NEW failure.

To install, first remove the previous install. Installing never deletes files, so log types and headers that a
newer XWCToolkit no longer has would otherwise stay behind:

```bash
sudo xargs -d '\n' rm -f < <previous build folder>/install_manifest.txt   # skip on a fresh machine
sudo cmake --install _build
```

Then build app packages (such as ESCapps) against it, with `CC=gcc-14 CXX=g++-14` set.

### The optional GUI and Python harnesses

XWCToolkit itself needs neither Qt nor Python. Its GUI harness (`gui/`: MagAOX's GUI library, generic widgets and
the widgets for the core's device classes) and Python harness (`magaox-python/` and `scripts/write_magaox_pidfile`)
are built, tested and installed only when asked for:

```bash
bash sync/env/install_xwctk_deps_ubuntu24.sh --gui --python   # adds Qt 5 + Qwt; Miniforge in /opt/conda, environment xwctk
bash sync/build_and_test.sh -DXWCTK_BUILD_GUI=ON -DXWCTK_BUILD_PYTHON=ON
```

Options given to `build_and_test.sh` go to CMake; install as above. The Python harness is installed into the conda
environment whose Python is `XWCTK_PYTHON` (default `/opt/conda/envs/xwctk/bin/python`). App packages then build
GUIs with `xwctk_add_gui()` and install Python apps with `xwctk_add_python_app()` (see XWCTkapps' README).

Python apps register themselves for xctrl by running `sudo /opt/MagAOX/bin/write_magaox_pidfile`, as in MagAO-X;
`configure_system_ubuntu24.sh` lets members of `magaox` run it without a password. In a shell, `xpy` activates the
conda environment.

## Publishing (a person does this)

1. Push `mirror/magaox/dev`, then the `resync/...` branch.
2. Open a pull request into `main`, and merge it with **"Create a merge commit"**. GitHub's "Rebase and merge"
   and "Squash and merge" create new commits and break the link to MagAOX's history.
3. Tag the result, so colleagues can build exactly that commit.

## Editing XWCToolkit between syncs

XWCToolkit has three kinds of files, and a sync treats them differently:

1. **Files from MagAOX** (everything in `mirror/magaox/dev`, e.g. `utils/logdump/logdump.hpp`). Every sync
   replaces them with MagAOX's version. An edit to one of them on `main` is kept only if it is also saved as a
   patch in `sync/patches/`; otherwise the next sync silently undoes it.
2. **XWCToolkit's own files** (listed in `xwctk-owned.txt`: CMake files, the plugin interface, `sync/`, ...).
   Edit them normally; syncs keep them as they are.
3. **Patches** (`sync/patches/`): XWCToolkit's edits to files from MagAOX, re-applied after every sync.

So, to change a file from MagAOX: edit and commit it as usual, then save the change as a patch (below). Better
still, where possible, propose the change to MagAOX, so the patch can be dropped once MagAOX has it.

**Before starting a sync** (from the second sync on), run `git fetch origin`, then find the last sync on `main`:
the merge commit that brought in its `resync/...` branch (GitHub's message for it starts "Merge pull request #N
from uasal/resync/..."). Its second parent is the last commit of that sync, which works even if the branch has
since been deleted:

```bash
last=$(git log origin/main --first-parent --merges --grep='^Merge pull request #[0-9]* from [^ ]*/resync/' -1 --format=%H)^2
git log -1 --format='%h %s' "$last"    # check: the last commit of the last sync
```

List the files from MagAOX that were edited on `main` since then:

```bash
git diff --name-only "$last" origin/main | grep -Fxf <(git ls-tree -r --name-only origin/mirror/magaox/dev)
```

For each file it lists, save the edit as a patch, so the sync keeps it (use the next free number):

```bash
git diff "$last" origin/main -- <file> > sync/patches/03-<what-it-does>.patch
```

Files added on `main` are kept by a sync only if `xwctk-owned.txt` lists them; any other new file is removed by
the next merge (its commit message lists what it removes). To list the files added since the last sync:

```bash
git diff --name-only --diff-filter=A "$last" origin/main
```

## The next sync

1. Edit `config.sh`: set `MAGAOX_COMMIT` to the new MagAOX commit and `SYNC_NAME` to a new name.
2. Run the steps above from the latest `main`.

The January base is already recorded, so the merge brings in only what MagAOX changed since the last sync.
