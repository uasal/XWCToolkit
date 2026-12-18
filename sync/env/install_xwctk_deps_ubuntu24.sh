#!/usr/bin/env bash
# Install XWCToolkit's build dependencies on Ubuntu 24.04 (x86_64 or aarch64), at pinned versions.
#
# Only what XWCToolkit's CMake (cmake/dependencies.cmake) and mxlib need. Versions are the ones
# magao-x-setup uses, so XWCToolkit is built against the same libraries as MagAO-X:
#   magao-x-setup f372a9b (2026-12-14): first_party/install_mxlib.sh, install_xrif.sh,
#   install_milk_and_cacao.sh; third_party/install_flatbuffers.sh, install_eigen.sh.
# Run as root, or as a user with sudo. Re-running is safe: each step is skipped if already done.
#
# Options, for XWCToolkit's optional harnesses (both off by default):
#   --gui      Qt 5 and Qwt, to build with -DXWCTK_BUILD_GUI=ON
#   --python   Miniforge (conda) in /opt/conda and the environment 'xwctk', to build with -DXWCTK_BUILD_PYTHON=ON;
#              in a shell, 'xpy' activates it
# Then run configure_system_ubuntu24.sh, which sets up MagAO-X's users, folders and system settings.
set -euo pipefail

WITH_GUI=0; WITH_PYTHON=0
for arg in "$@"; do
    case $arg in
        --gui) WITH_GUI=1 ;;
        --python) WITH_PYTHON=1 ;;
        *) echo "unknown option $arg (options: --gui --python)"; exit 1 ;;
    esac
done

MILK_COMMIT=7b7d99e94fa684b95c44e9d7ac60ea8c309a4ecd      # xwcl/milk, branch "magaox"
MXLIB_COMMIT=0b191abd1840171965a084318b54a4ab1ee186e2     # jaredmales/mxlib
XRIF_COMMIT=2d0196246ecc2ae6bbc353c02959bde8b5e380b9      # jaredmales/xrif
FLATBUFFERS_VERSION=23.5.26                               # google/flatbuffers
MINIFORGE_VERSION=24.9.2-0                                # conda-forge/miniforge (--python)
CONDA_PREFIX_DIR=/opt/conda; CONDA_ENV=xwctk; CONDA_PYTHON=3.13   # Python as MagAO-X's environment (--python)
PUREPYINDI2_COMMIT=30ccc3a2fbdfc20fcd0f60462d9290bedb9878b0  # xwcl/purepyindi2, from GitHub as magao-x-setup does
XCONF_COMMIT=d6f4de40bd290510bfe191b777d85d36b467d0ce        # xwcl/xconf, from GitHub as magao-x-setup does
HCIPY_VERSION=0.7.1                                       # hcipy on PyPI (magaox.camera)

# MagAOX requires GCC 14 or newer (its Make build refuses older ones); Ubuntu 24.04's default is GCC 13, so
# everything here, and XWCToolkit itself, is built with Ubuntu's gcc-14 package.
export CC=gcc-14 CXX=g++-14

HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)   # this script's folder (sync/env)
SRC=${SRC:-/opt/xwctk-deps/src}       # where sources are cloned and built
JOBS=${JOBS:-$(nproc)}
SUDO=""; [[ $EUID -ne 0 ]] && SUDO=sudo

step() { echo; echo "=== $*"; }

clone_at() {   # clone_at <url> <dir> <commit>
    if [[ ! -d $2/.git ]]; then git clone --quiet "$1" "$2"; fi
    git -C "$2" fetch --quiet origin
    git -C "$2" checkout --quiet "$3"
}

step "1/6 Ubuntu packages"
$SUDO apt-get update
$SUDO apt-get install -y --no-install-recommends \
    build-essential gcc-14 g++-14 gfortran cmake git pkg-config ca-certificates curl \
    zlib1g-dev libudev-dev libncurses-dev libreadline-dev \
    libeigen3-dev libcfitsio-dev libboost-dev libgsl-dev \
    libfftw3-dev liblapack-dev liblapacke-dev libopenblas-dev \
    bison flex xxd \
    python-is-python3 python3-psutil tmux   # to run xctrl
# libeigen3-dev on 24.04 is Eigen 3.4.0, the version magao-x-setup builds from source.

$SUDO mkdir -p "$SRC"; $SUDO chown "$(id -u):$(id -g)" "$SRC"

step "2/6 flatbuffers $FLATBUFFERS_VERSION"
if ! command -v flatc >/dev/null || [[ $(flatc --version) != *"$FLATBUFFERS_VERSION"* ]]; then
    [[ -d $SRC/flatbuffers/.git ]] || \
        git clone --quiet --depth 1 --branch "v$FLATBUFFERS_VERSION" https://github.com/google/flatbuffers.git "$SRC/flatbuffers"
    cd "$SRC/flatbuffers"
    cmake -S . -B _build -DCMAKE_BUILD_TYPE=Release -DFLATBUFFERS_BUILD_TESTS=OFF
    cmake --build _build -j "$JOBS"
    $SUDO cmake --install _build
fi

step "3/6 xrif $XRIF_COMMIT"
if [[ ! -e /usr/local/lib/libxrif.a ]]; then
    clone_at https://github.com/jaredmales/xrif.git "$SRC/xrif" "$XRIF_COMMIT"
    cmake -S "$SRC/xrif" -B "$SRC/xrif/_build"
    cmake --build "$SRC/xrif/_build" -j "$JOBS"
    $SUDO cmake --install "$SRC/xrif/_build"
fi

step "4/6 milk $MILK_COMMIT (provides ImageStreamIO)"
# magao-x-setup also fetches cacao into milk; XWCToolkit only needs ImageStreamIO, so cacao is skipped.
if [[ ! -e /usr/local/milk/lib/pkgconfig/ImageStreamIO.pc ]]; then
    clone_at https://github.com/xwcl/milk.git "$SRC/milk" "$MILK_COMMIT"
    git -C "$SRC/milk" submodule update --init --recursive
    rm -rf "$SRC/milk/_build"
    CFLAGS="-std=gnu17 ${CFLAGS:-}" cmake -S "$SRC/milk" -B "$SRC/milk/_build" \
        -DCMAKE_INSTALL_PREFIX=/usr/local -Dbuild_python_module=OFF
    cmake --build "$SRC/milk/_build" -j "$JOBS"
    $SUDO cmake --install "$SRC/milk/_build"
    milkdir=$(dirname "$(dirname "$(grep -m1 -e '/bin/milk$' "$SRC/milk/_build/install_manifest.txt")")")
    $SUDO ln -sfn "$milkdir" /usr/local/milk
    echo /usr/local/milk/lib | $SUDO tee /etc/ld.so.conf.d/milk.conf >/dev/null
fi
# milk's settings for every login, as magao-x-setup writes them (MILK_ROOT is milk's source folder, here in $SRC):
# its tools on PATH; pkg-config (used by XWCToolkit and by app packages) finds ImageStreamIO; image streams in
# /milk/shm, which configure_system_ubuntu24.sh mounts.
cat <<HERE | $SUDO tee /etc/profile.d/milk.sh >/dev/null
export PATH="\$PATH:/usr/local/milk/bin"
export PKG_CONFIG_PATH=\${PKG_CONFIG_PATH:+\$PKG_CONFIG_PATH:}/usr/local/milk/lib/pkgconfig
export MILK_SHM_DIR=/milk/shm
export MILK_ROOT=$SRC/milk
export MILK_INSTALLDIR=/usr/local/milk
HERE

step "5/6 mxlib $MXLIB_COMMIT"
if [[ ! -e /usr/local/lib/libmxlib.so ]]; then
    clone_at https://github.com/jaredmales/mxlib.git "$SRC/mxlib" "$MXLIB_COMMIT"
    case $(uname -m) in
        aarch64) MXFLAGS="-march=armv8.2-a+crypto+crc -mtune=generic" ;;   # as magao-x-setup does for VMs
        *)       MXFLAGS="-march=x86-64-v2 -mtune=generic" ;;
    esac
    rm -rf "$SRC/mxlib/_build"
    PKG_CONFIG_PATH=/usr/local/milk/lib/pkgconfig:${PKG_CONFIG_PATH:-} cmake -S "$SRC/mxlib" -B "$SRC/mxlib/_build" \
        -DMXLIB_USE_CUDA=OFF -DMXLIB_USE_ISIO=ON \
        -DMXLIB_CXXFLAGS="$MXFLAGS" -DMXLIB_CFLAGS="$MXFLAGS"
    cmake --build "$SRC/mxlib/_build" -j "$JOBS"
    $SUDO cmake --install "$SRC/mxlib/_build"
fi

if [[ $WITH_GUI == 1 ]]; then
    step "GUI harness: Qt 5 and Qwt"
    $SUDO apt-get install -y --no-install-recommends qtbase5-dev qtbase5-dev-tools libqwt-qt5-dev
fi

if [[ $WITH_PYTHON == 1 ]]; then
    step "Python harness: Miniforge $MINIFORGE_VERSION in $CONDA_PREFIX_DIR, environment $CONDA_ENV"
    if [[ ! -x $CONDA_PREFIX_DIR/bin/conda ]]; then
        curl -fsSL -o "$SRC/miniforge.sh" \
            "https://github.com/conda-forge/miniforge/releases/download/$MINIFORGE_VERSION/Miniforge3-$MINIFORGE_VERSION-Linux-$(uname -m).sh"
        $SUDO bash "$SRC/miniforge.sh" -b -p "$CONDA_PREFIX_DIR"
    fi
    if [[ ! -x $CONDA_PREFIX_DIR/envs/$CONDA_ENV/bin/python ]]; then
        $SUDO "$CONDA_PREFIX_DIR/bin/conda" create -y -q -n "$CONDA_ENV" "python=$CONDA_PYTHON" pip
    fi
    PY="$CONDA_PREFIX_DIR/envs/$CONDA_ENV/bin/python"
    # As magao-x-setup does: 'xpy' activates the environment in a shell. Defined as 'xpy() {' rather than
    # magao-x-setup's 'function xpy() {', so that logins whose shell is /bin/sh (useradd's default) read it too.
    cat <<HERE | $SUDO tee /etc/profile.d/conda.sh >/dev/null
export INSTRUMENT_CONDA_ENV=$CONDA_ENV
export CONDA_BASE=$CONDA_PREFIX_DIR
HERE
    cat <<'HERE' | $SUDO tee -a /etc/profile.d/conda.sh >/dev/null
xpy() {
  if [ -f "$CONDA_BASE/etc/profile.d/conda.sh" ]; then
      . "$CONDA_BASE/etc/profile.d/conda.sh"
      CONDA_CHANGEPS1=false conda activate ${INSTRUMENT_CONDA_ENV}
  else
      \export PATH="$CONDA_BASE/envs/$INSTRUMENT_CONDA_ENV/bin:$PATH"
  fi
}
HERE
    $SUDO "$PY" -m pip install --no-input --quiet --root-user-action=ignore \
        "xconf[all] @ git+https://github.com/xwcl/xconf.git@$XCONF_COMMIT" \
        "purepyindi2[all] @ git+https://github.com/xwcl/purepyindi2.git@$PUREPYINDI2_COMMIT" \
        "hcipy==$HCIPY_VERSION"
    # milk's Python bindings, ImageStreamIOWrap (magaox.shmim), built for this Python as magao-x-setup does
    $SUDO "$PY" -m pip install --no-input --quiet --root-user-action=ignore "$SRC/milk/src/ImageStreamIO/"
    # The other dependencies of the Python harness, as listed in its pyproject.toml (if this checkout has it)
    PYPROJECT="$HERE/../../magaox-python/pyproject.toml"
    if [[ -f $PYPROJECT ]]; then
        "$PY" -c "import tomllib,sys; print('\n'.join(tomllib.load(open(sys.argv[1],'rb'))['project']['dependencies']))" \
            "$PYPROJECT" > "$SRC/magaox-python-requirements.txt"
        $SUDO "$PY" -m pip install --no-input --quiet --root-user-action=ignore -r "$SRC/magaox-python-requirements.txt"
    else
        echo "No magaox-python/ in this checkout: its dependencies will be installed with it (cmake --install)."
    fi
fi

step "6/6 ldconfig and record versions"
$SUDO ldconfig
{
    echo "ubuntu: $(. /etc/os-release; echo "$VERSION") $(uname -m)"
    echo "gcc: $($CXX -dumpfullversion)"; echo "cmake: $(cmake --version | head -1)"
    echo "flatbuffers: $(flatc --version)"; echo "xrif: $XRIF_COMMIT"; echo "milk: $MILK_COMMIT"; echo "mxlib: $MXLIB_COMMIT"
    dpkg-query -W -f='${Package} ${Version}\n' libeigen3-dev libcfitsio-dev libboost-dev libgsl-dev libfftw3-dev libudev-dev libncurses-dev
    if [[ $WITH_GUI == 1 ]]; then dpkg-query -W -f='${Package} ${Version}\n' qtbase5-dev libqwt-qt5-dev; fi
    if [[ $WITH_PYTHON == 1 ]]; then
        echo "miniforge: $MINIFORGE_VERSION; $CONDA_ENV: $("$CONDA_PREFIX_DIR/envs/$CONDA_ENV/bin/python" --version)"
        echo "purepyindi2: $PUREPYINDI2_COMMIT; xconf: $XCONF_COMMIT; hcipy: $HCIPY_VERSION"
    fi
} | tee "$SRC/versions.txt"
echo; echo "Done. Versions recorded in $SRC/versions.txt"
