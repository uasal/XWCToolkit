# XWCToolkit library and utilities

This is the core library extracted from [MagAOX](https://github.com/magao-x/MagAOX), the software which runs the MagAO-X ExAO system.

## 1. Dependencies

#### 1.1 Installing them (Ubuntu 24.04, x86_64 or arm64)

`sync/env/install_xwctk_deps_ubuntu24.sh` installs everything below at the versions MagAO-X uses, including
GCC 14, which MagAOX's code needs (configure with `CC=gcc-14 CXX=g++-14`). `sync/env/configure_system_ubuntu24.sh`
sets up the computer for apps (section 5); `sync/build_and_test.sh` builds and runs the tests.

The [XWCTk provisioning playbook](https://github.com/uasal/XWCTk_provisioning_playbook) (Ansible) has not been
updated for these scripts.

#### 1.2 List of dependencies
1. milk & ImageStreamIO (https://github.com/milk-org/milk)
2. mxlib (https://github.com/jaredmales/mxlib).
   The flag `MXLIB_MILK` needs to be passed to enable `milk` for `mxlib` (accounted for in CMakeLists.txt)
3. libudev (for introspective device discovery). Get from package manager.
4. zlib (compression for INDI). Get from package manager:
    - zlib1g-dev [ubuntu]
5. pthread (standards based thread API included in [ubuntu]; for indiserver)
6. eigen (also requirement for mxlib)
    - library for linear algebra: matrices, vectors, numerical solvers, and related algorithms
    - [clone](https://eigen.tuxfamily.org/index.php?title=Main_Page) and install with cmake 
7. cfitsio (also requirement for mxlib)
    - library of subroutines for reading and writing data files in FITS data format
    - [download](https://heasarc.gsfc.nasa.gov/fitsio/), untar & make
8. xrif
    - a fast, high performance, lossless compression system.
    - [clone](https://github.com/jaredmales/xrif) and follow [instructions](https://github.com/jaredmales/xrif?tab=readme-ov-file#configure-make-and-install)
9. xxd (turns binary log schemas into C arrays during the build). Get from package manager: xxd [ubuntu]
10. openmp (multi-platform shared-memory multiprocessing programming interface included in [ubuntu])
11. flatbuffers (https://google.github.io/flatbuffers/flatbuffers_guide_building.html)
   To build and install the flatc compiler and install the include files in /usr/local:
   ```
   $ cmake -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release
   $ make
   $ sudo make install
   ```
<!---
11. instGraph
    - [clone](https://github.com/jaredmales/instGraph.git) and follow [instructions](https://github.com/jaredmales/instGraph/tree/main?tab=readme-ov-file#building)
-->

## 2. Software Configuration

For a standard build and install:
```
CC=gcc-14 CXX=g++-14 cmake -S . -B build
cmake --build build -j"$(nproc)"
sudo cmake --install build
```

However, various defaults can be changed with build options.

#### 2.1 Options

The following options are available on build. They do not need to be set, but can be used to override relevant defaults.

| Name                        | Default               | Description |
|-----------------------------|-----------------------|-------------|
| `BUILD_SHARED_LIBS`         | ON                    | Build all libraries as shared libraries |
| `MXLIB_MILK`                | TRUE                  | Enable milk (required by mxlib) |
| `XWCTK_BUILD_<utility>`     | ON                    | Build the utility `<utility>` (one option per utility listed in section 3), and its tests |

#### 2.2 Paths

The following options are available on build. They do not need to be set, but can be used to override relevant defaults.

| Name                        | Default                  | Description |
|-----------------------------|--------------------------|-------------|
| `XWCTK_PREFIX`              | `/opt/MagAOX`            | Base directory for MagAOX vendor, packages, configs, drivers, apps & logs |
| `PREFIX`                    | `/usr/local`             | Default system installation path |
| `XWCTK_APPS_PATH`           | `/opt/MagAOX/apps`       | Where app packages are cloned, by convention (any folder works) |
| `MILK_PATH`                 | `${PREFIX}/milk-1.03.00` | Path to the milk directory |
| `MXLIB_PATH`                | `${PREFIX}/lib`          | Path to the mxlib lib directory |
| `INGR_LIB_PATH`             | `${PREFIX}/lib`          | Path to the instGraph lib |
| `INGR_HEADER_PATH`          | `${PREFIX}/include`      | Path to the instGraph headers directory |


## 3. Building

The system builds and installs:
- the core library `libXWCTk`,
as well as dependency libraries:
- `flatlogs` (based on `flatbuffers`),
- `libtelnet` (telnet protocol allowing for programmatic access to a telnet server),
- `libindi`, `libindi_common` (LBTI INDI application framework), and
- `liblilxml` (LBTI library to handle parsing and processing an XML file)

The system also builds and installs the following executables:
- `flatlogcodes` (program to parse a log type to a code file)
- `indiserver` (TCP server that provides network access to any number of local INDI Driver programs or INDI Devices running on other indiservers in a chained fashion; see man page for details)
- `getINDI` (connects to an indiserver and reports the current value of one or more properties; see man page for details)
- `setINDI` (connects to an indiserver and sends commands to set new values for specified properties; see man page for details)
- `evalINDI` (connects to an indiserver and listens for the values of properties to evaluate an arithmetic expression; see man page for details)
- `xindidriver` (acts as the INDI driver for indiserver, but pass the STDIN and STDOUT to/from FIFOs exposed by a device controller with INDI driver functionality)
- `cursesINDI` (utility for curses-type INDI parameter control)
- `logdump` (utility to dump MagAO-X binary logs to stdout)
- `logsurgeon` (utility to fix corrupted MagAO-X binary logs)
- `shmimDelta`, `shmimInfo`, `shmimLat`, `shmimPlot` (utilities to inspect shared-memory image streams)
- `xrif2fits` (utility to read images from an xrif archive and write to FITS)
- `xrif2shmim` (utility to stream images from an xrif archive to shared memory)
- `xindiserver` (XWCTk app that wraps INDI Server)
- `xctrl` (MagAOX's script to start, stop and inspect apps; needs python, psutil and tmux to run)

Each utility in this list from `cursesINDI` to `xindiserver` can be left out with `-DXWCTK_BUILD_<utility>=OFF`.

Note the difference between the `apps` and `utils` components, is that upon install MagAO-X Applications get setuid, whereas the utilities do not.

## 4. Adding apps

Copy the template repository [XWCTkapps](https://github.com/uasal/XWCTkapps) as a new repository. To add a new app to this new repository, copy the templateCtrl folder and follow the instructions in the templateCtrl's README.md. Each app folder implements a single app. See [ESCapps](https://github.com/uasal/ESCapps/) for an example.

### External Telemetry Types (Plugin System)
External app packages register telemetry types via a single instrumentation plugin (.so).

Key points — quick reference
- Event code ranges: `0..20999` reserved for XWCTk core. External packages MUST use codes >= `21000`.
- `eventCodes::UNKNOWN` (sentinel) / maximum code value: `65535` is reserved for unknown telemetry types.
- Each instrument publishes one plugin (.so) that registers all of that instrument's telemetry types.
- Plugins are installed under: `/opt/MagAOX/plugins/<InstrumentName>/` (controlled by `XWCTk_PLUGIN_DIR`).
- Use `flatlogcodes` with a guard prefix (e.g. your package name) to avoid header-guard collisions between instrument packages.
- Keep all instrument plugin types and their `logCodes.dat` in the same package so the single plugin can register them together.

Files you will typically need to include in an instrument package that uses telemetry:
- `logger/types/schemas/*.fbs` — FlatBuffers schema files for all telemetry types.
- `logger/types/logCodes.dat` — list of type names and their numeric event codes (must be >= 21000).
- Generated headers from `flatc` and `flatlogcodes` (the latter produces `logCodes.hpp`/`logTypes.hpp` with a guard prefix to avoid header-guard collisions between packages).
- A single `logger/types/<instrument>_plugin.cpp` that instantiates one `LogSchemaPlugin` and registers `LogTypeHandlerAdapter<logT>` instances for each type.

Minimal plugin example (recommended, adapter-based)
```cpp
#include <XWCTk/XWCTk/logger/plugin.hpp>
#include "../loggerIncludes.hpp"

using namespace MagAOX::logger;

class MyInstrumentPlugin : public LogSchemaPlugin {
    LogTypeHandlerAdapter<telem_mytype> m_mytypeHandler{"telem_mytype"};
public:
    const char* pluginName() const override { return "MyInstrument"; }
    const char* pluginVersion() const override { return "1.0.0"; }
    uint32_t numTypes() const override { return 1; }
    const LogSchemaTypeHandler* getType(uint32_t i) const override { return (i==0) ? &m_mytypeHandler : nullptr; }
    const LogSchemaTypeHandler* getTypeByCode(uint32_t c) const override { return (m_mytypeHandler.logCode() == c) ? &m_mytypeHandler : nullptr; }
};

extern "C" {
    LogSchemaPlugin* create_schema_plugin() { return new MyInstrumentPlugin(); }
    void destroy_schema_plugin(LogSchemaPlugin* p) { delete p; }
    uint32_t get_schema_plugin_abi_version() { return XWCTK_PLUGIN_ABI_VERSION; }
}
```

## 5. Software Install

Install requires root privileges. It also refreshes the dynamic linker's cache (`ldconfig`), so that apps,
which run setuid and so ignore `LD_LIBRARY_PATH`, find XWCToolkit's shared libraries.

### Directory structure

| Directory                   | Description |
|-----------------------------|-------------|
| `/opt/MagAOX`               | MagAOX system directory |
| `/opt/MagAOX/apps`          | Clones of app packages (see section 4) |
| `/opt/MagAOX/bin`           | Contains all applications |
| `/opt/MagAOX/calib`         | [magao-x/calib](https://github.com/magao-x/calib) repo for instrument calibration files |
| `/opt/MagAOX/config`        | [magao-x/config](https://github.com/magao-x/config) repo for instrument config files |
| `/opt/MagAOX/drivers`       | Symlinks for INDI |
| `/opt/MagAOX/drivers/fifos` | FIFOs for INDI |
| `/opt/MagAOX/logs`          | Directory where logs are written by the applications |
| `/opt/MagAOX/plugins`       | Telemetry schema plugins from external app packages |
| `/opt/MagAOX/rawimages`     | Directory where raw images are written by the applications |
| `/opt/MagAOX/secrets`       | Directory containing device passwords, etc. |
| `/opt/MagAOX/source`        | Directory containing clones of this repo, [cacao-org/cacao](https://github.com/cacao-org/cacao), [jaredmales/mxlib](https://github.com/jaredmales/mxlib)                    , [jaredmales/milkzmq](https://github.com/jaredmales/milkzmq) |
| `/opt/MagAOX/sys`           | Directory for application status files, e.g. PID lock-files |
| `/opt/MagAOX/telem`         | Directory where telemetry is written by the applications |
| `/opt/MagAOX/vendor`        | Vendor software packages (anything we aren't frequent committers to ourselves) |

The folders for config, calib, logs, telem, sys, secrets, drivers and rawimages are #define-ed in
`XWCTk/common/paths.hpp`; bin, apps and plugins are CMake settings (section 2.2).
`sync/env/configure_system_ubuntu24.sh` creates them with MagAO-X's owners and permissions, with the rest of the
setup apps need (`sync/README.md`). Apps run as `xsup`. It is safe to re-run.

## 5 Documentation

The code is more-or-less carefully documented with doxygen.

## 6 To-Do

To-do items are listed in the above sections.  Also see the Todo page in the doxygen html.  Other misc. items below:

- [] split base INDI off into separate repo, which will be the minimum someone needs to have INDI utils for interacting with MagAO-X without installing the whole tree.
- [] create indiserver startup script which takes a list of drivers from a config file, creates symlinks to xindidriver as needed, and then starts indiserver itself.
