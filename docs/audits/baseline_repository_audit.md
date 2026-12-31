# Repository Baseline Documentation Audit

## Document status

This document records directly observed repository facts. It is not an
implementation report, architectural approval or architectural proposal.
Architectural recommendations belong in
`docs/audits/environment_architecture_proposal.md`.
The proposal references the baseline findings below as BF-01 through BF-10;
its traceability table distinguishes implementation facts, architectural
interpretations and future recommendations.

The repository was inspected independently. No repository source or build files
were modified during this audit.

## 1. Scope and evidence

Evidence is ordered from implementation and build configuration to tests and
documentation:

1. C and C++ source behaviour;
2. public headers and types;
3. CMake and preset configuration;
4. tests and mock implementations;
5. existing documentation and comments.

Generated Doxygen output and build artifacts are excluded from source truth.

## 2. Repository purpose and current implementation

The repository contains a C/C++ embedded-component workspace. It has:

- `components/hw_device/`, a static device registry and lifecycle state
  machine;
- `components/hw_interface/`, C operation-dispatch interfaces for GPIO,
  I2C, SPI and UART;
- `components/protocols/modbus/`, Modbus RTU and master source;
- `components/transports/rs485/`, a half-duplex RS485 transport;
- ESP-IDF GPIO, I2C and UART implementations;
- a Linux I2C implementation;
- ESP32 application-example source;
- host unit tests with mocked interfaces.

The root CMake host build currently adds only `hw_device` and `hw_interface`
at `CMakeLists.txt:144-157`. Modbus, RS485 and platform-specific components
are not root host targets.

## 3. Reconciled baseline findings

### BF-01 — ESP32 queue construction is source-unbuildable

**Severity: Critical**

`platforms/esp32/firmware.c/main/app.c:22-24` writes:

```c
xQueueCreate(
    APP_MESSAGE_QUEUE_LENGTH
    sizeof(app_message_t));
```

The queue item-size argument is missing a comma. This source is not a valid
function call and prevents the ESP32 application example from compiling as
written. It must not be presented as a verified firmware build.

### BF-02 — README scope overstates implemented drivers

**Severity: High**

`README.md:29-34` lists Growatt SPF and relay modules as device drivers.
No Growatt source exists in the inspected repository. Relay code exists only
as application-level ESP32 GPIO handling under
`platforms/esp32/firmware.c/main/relay.c` and is not a reusable relay device
driver.

### BF-03 — Application behavior is partial

**Severity: High**

`platforms/esp32/firmware.c/main/app_tasks.c:38-44` receives a message and
contains a comment that relay command and telemetry processing will be added
later. `app_tasks.c:52-60` and `app_tasks.c:68-77` implement only readiness
and delay loops for inverter and communication tasks.

The application README at
`platforms/esp32/firmware.c/main/README.md:5-15` presents the task hierarchy
but does not mark these behaviors as planned or incomplete.

### BF-04 — Device registry API documentation has a status-code conflict

**Severity: High**

`components/hw_device/include/hw_device.h:88-95` says `hw_device_read()` and
`hw_device_write()` return `HW_INVALID_ARG` for bad handle, NULL data or zero
size.

The implementation in `components/hw_device/src/hw_device.c:193-230`
returns `HW_NULLPTR` for NULL data, `HW_INVALID_ARG` for zero size and
`HW_INVALID_ARG` for a bad handle. The README repeats the incorrect combined
description at `components/hw_device/README.md:84`.

This is a documentation defect, not evidence that the implementation should
change.

### BF-05 — Test instructions reference absent tooling

**Severity: High**

`components/hw_device/README.md:121-123` instructs users to run:

```bash
source export.sh && compile_tests
```

Neither `export.sh` nor `compile_tests` was found in the repository. The
available build is expressed by `CMakePresets.json:8-60` and CMake CTest
targets in `CMakeLists.txt:249-270`.

### BF-06 — Placeholder components are not implemented

**Severity: High**

The ADS111x header/source files are zero bytes. ESP32 firmware A I2C files
and several firmware CMake directories are empty or duplicated. No public
API or build evidence establishes ADS111x or variant support.

These entries must be classified as placeholder, experimental or planned,
never as supported implemented components.

### BF-07 — Host build scope does not match component inventory

**Severity: High**

`CMakeLists.txt:148-157` adds only `hw_device` and `hw_interface`.
`tests/CMakeLists.txt` registers only the host unit tests for those libraries.

Modbus and RS485 have ESP-IDF component CMake files, while their host build
and test integration are not declared in the root build. The Linux I2C
integration test source exists but is not registered in CTest.

### BF-08 — Doxygen scope and main-page scope diverge

**Severity: Medium**

The standalone `Doxyfile:946` sets `INPUT = components`, while
`Doxyfile:1161` selects `README.md` as the main page.
`CMakeLists.txt:312-334` uses the root README and `components` in a separate
Doxygen target.

Platform and application sources are excluded from the standalone component
input. The intended documentation scope is not established.

### BF-09 — Generic interface API coverage is incomplete

**Severity: High**

`components/hw_interface/include/hw_interface.h:12-26` is a minimally
documented generic dispatch handle. I2C operations in
`components/hw_interface/interfaces/i2c/hw_i2c.h:9-25` contain public
callbacks and functions but omit complete callback, ownership and safety
contracts. SPI and GPIO headers have similar gaps.

The implementation/tests provide stronger evidence than documentation, but
public API contracts remain incomplete.

### BF-10 — Validation evidence is mock and host-oriented

**Severity: Medium**

Existing CTest configuration registers four host unit-test executables:
device, I2C, SPI and UART. Existing integration source mocks Linux I2C
system calls.

No repository evidence establishes registered Modbus, RS485, GPIO or ESP32
hardware validation. Mock and host tests must not be described as physical
hardware validation.

## 4. Confirmed source architecture

### Shared C hardware lifecycle

`components/hw_device/` demonstrates a static registry, generation-checked
handles and lifecycle state. It is reusable C infrastructure, but it is not
evidence for a universal shared foundation.

### Hardware-domain interfaces

`components/hw_interface/` demonstrates C operation-table dispatch for
GPIO, I2C, SPI and UART. It is a domain abstraction with concrete host
test backends and platform adapters.

### Domain protocols and transport

`components/protocols/modbus/` and
`components/transports/rs485/` demonstrate protocol and transport source
components. Modbus depends on RS485 in its ESP-IDF component CMake.

### Platform integrations

`platforms/esp32/components/` contains ESP-IDF adapters. A Linux I2C
implementation exists under `platforms/linux/firmware.A/`. No complete
multi-platform support matrix is established.

### Application integration

`platforms/esp32/firmware.c/main/` is application source with tasks and relay
GPIO handling. It is not an independently reusable embedded-driver library.

## 5. Terminology findings

- “Hardware-independent” overstates the entire repository's portability.
- “Interface” means a dispatch handle and operation table in this code; it
  should not be used ambiguously for a vendor implementation.
- “Driver” should be reserved for device-specific behavior implemented through
  appropriate interfaces, not every application module.
- “Register”, “initialize”, “open” and “deinitialize” must remain distinct.
- “Mock validation” must be distinguished from physical hardware validation.

## 6. Directory status

| Area | Status |
|---|---|
| `components/hw_device/` | Implemented host/ESP-IDF source |
| `components/hw_interface/` | Implemented generic C interfaces |
| Modbus/RS485 components | Implemented ESP-IDF-oriented source; host integration incomplete |
| ESP32 components | Implemented adapter source; hardware validation unverified |
| Linux I2C | Implemented Linux source; integration test exists but is unregistered |
| ADS111x directory | Placeholder |
| RP2040/Linux variant directories | Status not established; not safe to represent as supported |
| ESP32 firmware application | Partial application example |

## 7. Completion and limitations

No new build or hardware test was run for this reconciliation. Existing
repository evidence was inspected without modifying source or build files.
The baseline is complete for the available repository content but does not
establish ESP-IDF build success, physical hardware behavior or maintainer
intent for placeholders.
