#!/usr/bin/env bash
# sync/build_and_test.sh: build XWCToolkit from a clean build folder, run its tests, and write a report.
# Run from the root of an XWCToolkit clone, as your normal user (not root, not sudo: some tests check for
# permission errors that root never gets). Installing is a separate, deliberate step:  sudo cmake --install _build
# Options are passed to CMake, e.g. the optional harnesses:  bash sync/build_and_test.sh -DXWCTK_BUILD_GUI=ON -DXWCTK_BUILD_PYTHON=ON
set -uo pipefail
BUILD=${BUILD:-_build}
REPORT=${REPORT:-$BUILD/xwctk-report.txt}
[[ $EUID -eq 0 ]] && { echo "Run as your normal user, not root."; exit 1; }
[[ -f /etc/profile.d/milk.sh ]] && source /etc/profile.d/milk.sh
export CC=${CC:-gcc-14} CXX=${CXX:-g++-14}

# A login keeps the groups it started with, and so do terminals opened from it later (such as VS Code's).
have=" $(id -nG) "; missing=""
for g in $(id -nG "$(id -un)"); do [[ $have == *" $g "* ]] || missing+=" $g"; done
if [[ -n $missing ]]; then
    echo "STOP: this login lacks your group(s)$missing, added after it started. Start a new login" \
         "(e.g. 'sudo -iu $(id -un)' in this terminal, then cd back here, or reboot) and run this again." >&2
    exit 1
fi
shm=${MILK_SHM_DIR:-/milk/shm}   # where frameGrabber_integration_test makes an image stream
if [[ -d $shm && -r $shm && ! -w $shm ]]; then
    mountpoint -q "$shm" && why=$(stat -c '%U:%G %A' "$shm") || why="not mounted: sudo mount $shm"
    echo "STOP: you can't write to $shm ($why)." >&2
    exit 1
fi

rm -rf "$BUILD"
cmake -S . -B "$BUILD" -DCMAKE_BUILD_TYPE=Release "$@" > "$BUILD.configure.log" 2>&1 || { tail -30 "$BUILD.configure.log"; exit 1; }
mv "$BUILD.configure.log" "$BUILD/configure.log"
cmake --build "$BUILD" -j"$(nproc)" > "$BUILD/build.log" 2>&1 || { grep -m20 -E 'error' "$BUILD/build.log" || tail -20 "$BUILD/build.log"; exit 1; }
# Tests that write to fixed places in /tmp must not run at the same time, so one at a time.
ctest --test-dir "$BUILD" --output-on-failure -j1 > "$BUILD/test.log" 2>&1
{
    echo "XWCToolkit build and test report"
    echo "commit:   $(git rev-parse HEAD)  ($(git log -1 --format='%cs %s'))"
    echo "tree:     $(git rev-parse 'HEAD^{tree}')$(git diff --quiet HEAD || echo '  (plus uncommitted changes)')"
    echo "machine:  $(. /etc/os-release; echo "$PRETTY_NAME") $(uname -m)"
    echo "compiler: $($CXX --version | head -1)"
    [[ -f /opt/xwctk-deps/src/versions.txt ]] && sed 's/^/deps:     /' /opt/xwctk-deps/src/versions.txt
    echo
    grep -E 'Tests registered' "$BUILD/configure.log" | sed 's/^-- //'
    grep -E 'Test not built' "$BUILD/configure.log" | sed 's/^-- /  /'
    grep -E 'tests passed|tests failed' "$BUILD/test.log"
    failed=$(sed -n 's/^[[:space:]]*[0-9]* - \(.*\) (\(Failed\|SEGFAULT\|Timeout\|Subprocess aborted\|Not Run\).*/\1/p' "$BUILD/test.log")
    for t in $failed; do
        reason=$(awk -v t="$t" '$1 == t { $1 = ""; sub(/^ +/, ""); print }' sync/known-failures.txt 2>/dev/null)
        if [[ -n $reason ]]; then echo "  known failure: $t ($reason)"; else echo "  NEW FAILURE:   $t"; fi
    done
} > "$REPORT"
cat "$REPORT"
# Exit status: 0 when every failure is a known one, 1 otherwise
! grep -q 'NEW FAILURE' "$REPORT"
