# Root CMake Build-System Reference

## Document Information

| Field | Value |
|---|---|
| Document type | Read-only build-system inventory and command-line reference |
| Date | 2027-01-01 |
| Repository | `aoalib/dev-workspace` |
| Branch and commit inspected | `main`, `e9e54dd449546a56a3da9b01d7c840e56f7640b0` |
| Status | Informational; describes the inspected build configuration |
| Primary sources | `CMakeLists.txt`, `CMakePresets.json`, `tests/CMakeLists.txt`, component `CMakeLists.txt` files |

This reference documents current CMake controls and targets. It does not
change or approve build configuration.

## Purpose and Scope

Inventory the options, cache variables, targets and common command-line
workflows exposed by the repository's root CMake build.

The root project adds `components/hw_device`, `components/hw_interface`, and
`tests/` when testing is enabled. It conditionally adds ESP-IDF convenience
targets and Doxygen documentation generation. CMake files in protocol,
transport, platform and firmware subdirectories are not all added to the root
build; their targets are not automatically available from a root build.

The root `CMakeLists.txt` declares CMake 3.16 as its minimum. The
`CMakePresets.json` file declares CMake 3.21 as its minimum, so preset-based
examples require CMake 3.21 or later; direct `-S`/`-B` commands can be used
with the root project's lower declared minimum.

## Methodology and Limitations

The root and relevant nested CMake files and presets were inspected. The
commands below are examples derived from configuration; they were not run as
part of this documentation task. Target availability can depend on the
generator, installed tools, and configure-time options.

## Configure-Time Options and Cache Variables

### Project Boolean options

| Name | Default | Effect |
|---|---:|---|
| `EMBEDDED_ENABLE_WARNINGS` | `ON` | For GNU/Clang, enables strict warning flags on project targets linked to `embedded_build_options`. |
| `EMBEDDED_ENABLE_SANITIZERS` | `OFF` | For GNU/Clang, enables AddressSanitizer and UndefinedBehaviorSanitizer on targets linked to `embedded_sanitizers`. Other compilers emit a warning and do not receive these flags. |
| `EMBEDDED_BUILD_DOCUMENTATION` | `ON` | Searches for Doxygen and, if found, defines the `docs` target. |
| `BUILD_TESTING` | `ON` | Standard CTest option from `include(CTest)`; adds `tests/` and root validation targets when enabled. |
| `EMBEDDED_ENABLE_ESP32_TARGETS` | `ON` | Searches for `idf.py`; if found, defines ESP32 build/flash/monitor targets. If `idf.py` is not found, those targets are unavailable and CMake emits a warning. |

`BUILD_TESTING` is the standard CTest option, not a project-specific
`option()` declaration in this file. The other four are project-defined
Boolean options.

### Other relevant cache/configuration variables

| Variable | Default/availability | Effect |
|---|---|---|
| `CMAKE_BUILD_TYPE` | Defaults to `Debug` when a single-configuration generator is used and no value is supplied | Selects the build configuration; typical values are `Debug`, `Release`, `RelWithDebInfo` and `MinSizeRel`. Multi-configuration generators use their configuration selection instead. |
| `ESP32_SERIAL_PORT` | Empty; created only when `EMBEDDED_ENABLE_ESP32_TARGETS` is enabled and `idf.py` is found | Adds `-p <port>` to ESP-IDF flash, monitor, flash-monitor and erase-flash commands. Example: `/dev/ttyUSB0`. |

The root `CMakeLists.txt` fixes C11 and C++17 as required standards, disables
compiler language extensions, and enables `CMAKE_EXPORT_COMPILE_COMMANDS`.
These are set by the project, not exposed there as user-facing options.

## Root Build Targets

Targets are grouped by their conditions and effect.

| Target | Availability | Effect / use |
|---|---|---|
| `hw_device` | Root host build | Builds the `hw_device` static library. |
| `hw_interface` | Root host build | Builds the `hw_interface` static library and links it publicly to `hw_device`. |
| `embedded_build_options` | Root host build | Interface target carrying compiler warning options; not a standalone binary. |
| `embedded_sanitizers` | Root host build | Interface target carrying sanitizer compile/link options when enabled; not a standalone binary. |
| `test_hw_device` | `BUILD_TESTING=ON` | Builds the device unit-test executable. |
| `test_hw_i2c` | `BUILD_TESTING=ON` | Builds the I2C interface unit-test executable. |
| `test_hw_spi` | `BUILD_TESTING=ON` | Builds the SPI interface unit-test executable. |
| `test_hw_uart` | `BUILD_TESTING=ON` | Builds the UART interface unit-test executable. |
| `format` | `clang-format` found at configure time | Runs `clang-format -i` on discovered component and test C/H files. **This target modifies source files.** |
| `format-check` | Always defined | Runs `clang-format --dry-run --Werror` when found; otherwise prints that the check is skipped. |
| `check` | `BUILD_TESTING=ON` | Depends on `format-check` and all four test executables, then runs CTest with failure output. |
| `check-sanitized` | `BUILD_TESTING=ON` | Configures/builds the `host-sanitized` preset and invokes its `check` target. |
| `check-all` | `BUILD_TESTING=ON` | Depends on `check` and `check-sanitized`. |
| `clean-all` | `BUILD_TESTING=ON` | Cleans the current build and **removes `${CMAKE_SOURCE_DIR}/build-sanitized`**. Review this side effect before using it. |
| `rebuild` | `BUILD_TESTING=ON` | Cleans and rebuilds the current binary directory. |
| `esp32-build` | ESP32 option on and `idf.py` found | Runs `idf.py build` in `platforms/esp32/firmware.c`. |
| `esp32-flash` | ESP32 option on and `idf.py` found | Flashes the ESP32 project, optionally using `ESP32_SERIAL_PORT`. |
| `esp32-monitor` | ESP32 option on and `idf.py` found | Opens the ESP-IDF serial monitor, optionally using the configured port. |
| `esp32-flash-monitor` | ESP32 option on and `idf.py` found | Runs the ESP-IDF `flash monitor` command. |
| `esp32-erase-flash` | ESP32 option on and `idf.py` found | Erases the device flash. This is a destructive device operation. |
| `docs` | Documentation option on and Doxygen found | Generates HTML documentation from the README and components. |

CTest registers the test names `hw_device`, `hw_i2c`, `hw_spi` and `hw_uart`.
These are test cases, distinct from the `test_hw_*` executable build targets.

CMake and the selected generator also expose built-in targets such as `all`,
`clean` and `help`; exact additional targets vary by generator.

## Presets

`CMakePresets.json` defines two configure, build and test presets:

| Preset | Binary directory | Key cache values |
|---|---|---|
| `host-debug` | `build/` | Debug, warnings on, sanitizers off, testing on |
| `host-sanitized` | `build-sanitized/` | Debug, warnings on, sanitizers on, testing on |

List available presets and targets:

```sh
cmake --list-presets
cmake --build build --target help
```

Inspect configured cache values:

```sh
cmake -LAH -N build
```

## Command-Line Use Cases

### Configure, build and run the normal host tests

```sh
cmake --preset host-debug
cmake --build --preset host-debug --parallel
ctest --preset host-debug
```

The configure preset enables warnings and tests, and writes generated output
under `build/`.

### Configure, build and run with sanitizers

```sh
cmake --preset host-sanitized
cmake --build --preset host-sanitized --parallel
ctest --preset host-sanitized
```

Or, from an already configured normal build, invoke the validation target:

```sh
cmake --build build --target check-sanitized
```

`check-sanitized` configures and builds the sanitized preset itself.

### Run the available validation targets

```sh
cmake --build build --target check
cmake --build build --target check-all
```

`check` runs format-check and the registered host tests. `check-all` also runs
the sanitized validation path.

### Configure a custom build directory or release configuration

```sh
cmake -S . -B build-release \
  -DCMAKE_BUILD_TYPE=Release \
  -DEMBEDDED_ENABLE_WARNINGS=ON \
  -DEMBEDDED_ENABLE_SANITIZERS=OFF \
  -DBUILD_TESTING=ON
cmake --build build-release --parallel
ctest --test-dir build-release --output-on-failure
```

For a multi-configuration generator, select the configuration at build time,
for example `cmake --build build --config Release`.

### Disable tests or documentation

```sh
cmake -S . -B build-minimal \
  -DBUILD_TESTING=OFF \
  -DEMBEDDED_BUILD_DOCUMENTATION=OFF
```

With testing disabled, `tests/` and the root `check`, `check-sanitized`,
`check-all`, `clean-all` and `rebuild` targets are not added. The component
libraries and any otherwise-enabled platform targets may still be configured.

### Control warning and sanitizer instrumentation

```sh
cmake -S . -B build-asan \
  -DEMBEDDED_ENABLE_WARNINGS=ON \
  -DEMBEDDED_ENABLE_SANITIZERS=ON
cmake --build build-asan --parallel
ctest --test-dir build-asan --output-on-failure
```

Sanitizer flags apply only to targets that link `embedded_sanitizers` and only
for supported GNU/Clang compilers.

### Configure and use ESP-IDF convenience targets

Ensure `idf.py` is available on `PATH`, then configure:

```sh
cmake -S . -B build \
  -DEMBEDDED_ENABLE_ESP32_TARGETS=ON \
  -DESP32_SERIAL_PORT=/dev/ttyUSB0
cmake --build build --target esp32-build
cmake --build build --target esp32-flash
cmake --build build --target esp32-monitor
```

To disable these targets:

```sh
cmake -S . -B build -DEMBEDDED_ENABLE_ESP32_TARGETS=OFF
```

The monitor, flash and erase targets interact with physical hardware. The
erase target destroys the device's current flash contents.

### Generate API documentation

```sh
cmake -S . -B build -DEMBEDDED_BUILD_DOCUMENTATION=ON
cmake --build build --target docs
```

The `docs` target exists only when Doxygen is found at configure time. Disable
the integration with `-DEMBEDDED_BUILD_DOCUMENTATION=OFF`.

### Format C source

```sh
cmake --build build --target format-check
cmake --build build --target format
```

`format` writes formatting changes to component and test C/H files.
`format-check` is intended as a non-modifying check; when `clang-format` is
unavailable, the configured target reports that it skipped the check.

## Targets Not Available Through the Root Build

Root `CMakeLists.txt` does not add the Modbus, RS485, Linux, RP2040 or
standalone ESP-IDF component directories with `add_subdirectory()`. Their
targets should not be assumed available to `cmake --build build --target ...`.
ESP-IDF component registration is used when these components are consumed by
an ESP-IDF project, which is a separate build context.

## Conclusion

The root build exposes four project-specific Boolean options, the standard
CTest `BUILD_TESTING` option, and an ESP32 serial-port cache variable under a
tool-availability condition. Most host workflows are covered by the
`host-debug` and `host-sanitized` presets. Target availability is conditional;
the most important command side effects are source modification by `format`,
sanitized-directory deletion by `clean-all`, and hardware interaction by
ESP32 flash/erase targets.
