# Repository Housekeeping Review

## Document Information

| Field | Value |
|---|---|
| Title | Repository Housekeeping Review |
| Audit type | Lightweight repository maintenance |
| Date | 2026-12-31 |
| Repository | `aoalib/dev-workspace` |
| Branch and commit | `main`; repository revision not pinned in this report |
| Auditor | GitHub Copilot |
| Document status | Assessment draft |

This report identifies small, independently actionable housekeeping issues.
It does not authorize deletion, renaming or source changes.

## Purpose

Identify minor maintenance issues that can be reviewed independently of ongoing
firmware development, while avoiding assumptions that unfinished files are
defects.

## Scope

### Included

- Tracked build and generated output.
- Zero-byte files.
- Placeholder source and headers.
- TODO, FIXME and related markers.
- Duplicate or empty documentation entry points.
- Directory naming and stale reference patterns.
- Repository ignore configuration.

### Excluded

- Architectural redesign.
- Firmware behavior or source-code correctness.
- Decisions to remove unused but intentional components.
- Changes to build files, source files or existing documentation.

## Methodology

The tracked-file inventory was inspected with Git. Repository-wide file scans
checked zero-byte files, TODO/FIXME markers and known generated directory
patterns. `.gitignore` was compared with observed tracked build and Doxygen
paths.

No build or test was run. Findings use the following classes:

1. **Confirmed housekeeping issue:** directly observed and independently actionable.
2. **Intentional placeholder:** structure or file may reserve future work.
3. **Potential issue:** maintainer confirmation is needed.
4. **Future improvement:** useful cleanup or consistency work, not immediate
   defect evidence.

## Executive Summary

The highest-priority housekeeping opportunity is tracked build and generated
output. Git currently tracks approximately 5,876 files under `build`,
`build-sanitized`, `platforms/esp32/firmware.c/build` and
`docs/doxygen`; this includes CMake state, object and binary artifacts and
generated Doxygen HTML. The review also found 1,893 tracked zero-byte files,
most of them generated ESP-IDF `.cdep` dependency marker or build stamp files,
not authored source.

Outside generated output, the remaining obvious authored placeholders are
concentrated in `components/devices/ads111x`, ESP32 firmware variant `A`, and
an empty `components/hw_interface/README.md`. These may be intentional future
development reservations, so they should not be removed without maintainer
confirmation.

No meaningful TODO or FIXME marker was found in authored source, build or
Markdown files. Terms found by broad searches were mostly generated
dependency/configuration text or template placeholders.

## Findings

### HOUSE-01 — Generated build output is tracked

**Classification:** 1. Confirmed housekeeping issue

**Priority:** High

**Evidence:** Git tracks large build-output sets:

- `build/`: 1,086 tracked files by top-level count;
- `build-sanitized/`: 357 tracked files by top-level count;
- `platforms/esp32/firmware.c/build/`: 3,887 tracked files;
- `docs/doxygen/`: 546 tracked files;
- `build/html/`: 721 tracked files.

The ESP32 build includes CMake cache/configuration, Ninja metadata,
object files, archives, ELF/BIN/MAP files and bootloader output.

**Impact:** Repository size and clone cost increase, generated diffs become
noisy, stale output can be mistaken for source evidence and local builds can
produce unrelated Git changes.

**Recommended action:** Decide whether generated output has a reproducibility
or documentation-release purpose. If not, remove tracked build directories
from version control and reinforce ignore rules. Generated Doxygen output
should be built from source or intentionally published, not mixed into an
uncontrolled source tree.

**Priority rationale:** This is the largest, clearest independently actionable
maintenance concern.

### HOUSE-02 — `.gitignore` patterns do not match every tracked build location

**Classification:** 1. Confirmed housekeeping issue

**Priority:** High

**Evidence:** `.gitignore` contains `./build`, `./build-sanitize` and
`./platforms/*/*/build`, but also not:

- `build-sanitized/` for the actual observed directory;
- `docs/doxygen/`, although `./docs` is ignored;
- some platform build naming that is already tracked.

The literal patterns `./build-sanitize` and `./platforms/*/*/build` also need
verification as repository ignore semantics; `build-sanitized` is the present
directory name.

**Impact:** Existing ignored build directories may remain tracked until Git
index entries are removed, and some future build locations may not be covered.

**Recommended action:** Canonicalize generated-directory names and review ignore
rules after the repository's intended build layout is established.

**Maintainer confirmation:** Needed for whether `docs/doxygen/` should be
published artifacts or local generated output.

### HOUSE-03 — Most tracked zero-byte files are generated build markers

**Classification:** 1. Confirmed housekeeping issue

**Priority:** Medium

**Evidence:** There are 1,893 tracked zero-byte files. Nearly all additional
non-authored examples are under `platforms/esp32/firmware.c/build/config/`
as `.cdep` markers or other ESP-IDF build stamp state.

**Impact:** They obscure the small number of meaningful empty source and
documentation files and add unnecessary repository content.

**Recommended action:** Reassess zero-byte files only after generated build
directories are removed from Git. Do not delete them as a stand-alone cleanup
before determining the build layout.

### HOUSE-04 — ADS111x header/source files are empty placeholders

**Classification:** 2. Intentional placeholder

**Priority:** Medium

**Evidence:** Eight files under `components/devices/ads111x/include/` and
`components/devices/ads111x/src/` are zero bytes:

- `ads1113.h`
- `ads1114.h`
- `ads1115.h`
- `ads111x.h`
- `ads1113.c`
- `ads1114.c`
- `ads1115.c`
- `ads111x.c`

**Impact:** Directory presence may suggest implementation coverage that source
does not provide.

**Recommended action:** Preserve until the component is intentionally implemented
or removed. If placeholders remain, document them as planned rather than
implemented.

**Maintainer confirmation:** Needed to confirm whether the variant set is
retained.

### HOUSE-05 — ESP32 firmware variant A contains empty I2C source/header files

**Classification:** 2. Intentional placeholder or 3. Potential issue

**Priority:** Medium

**Evidence:** `platforms/esp32/firmware.a/include/esp32_i2c.h` and
`platforms/esp32/firmware.a/src/esp32_i2c.c` are zero bytes. Nearby
firmware.a UART files and CMake files exist.

**Impact:** A reader may expect I2C support from a platform variant when no
implementation is present.

**Recommended action:** Confirm whether firmware.a is a reserved variant,
then label the I2C placeholder consistently or remove only after an
explicit implementation decision.

### HOUSE-06 — `hw_interface` README is empty

**Classification:** 1. Confirmed housekeeping issue

**Priority:** Medium

**Evidence:** `components/hw_interface/README.md` is zero bytes while the
component has public headers and implementation files.

**Impact:** It is discoverable as a README but provides no component purpose,
layout or navigation context.

**Recommended action:** Populate the component README or remove the empty
entry point. The latter requires a maintainer decision, while populating it is
a small documentation task outside this audit.

**Note:** This overlaps the navigation audit, but its immediate housekeeping
aspect is the empty file itself.

### HOUSE-07 — Empty formatter configuration files are tracked

**Classification:** 3. Potential issue

**Priority:** Low

**Evidence:** `.clang-format`, `.clang-tidy` and `.editorconfig` are zero bytes.

**Impact:** Tool configuration may appear present while none of it is active.
Developers might infer formatting or lint policies that do not exist.

**Recommended action:** Confirm whether these are planned configuration
files. Populate them if policy exists or remove them as separate empty
housekeeping tasks.

### HOUSE-08 — Duplicate naming patterns are retained across platform variants

**Classification:** 3. Potential issue

**Priority:** Low

**Evidence:** ESP32 variants use lowercase `firmware.a`, `firmware.b` and
`firmware.c`, while Linux and RP2040 names include `firmware.A` and
`firmware.B`. Several directories contain only placeholders or unclear intent.

**Impact:** Naming inconsistency may make documentation, scripts and future
navigation ambiguous.

**Recommended action:** Define one naming convention only after the intended
variant model is confirmed. Do not rename directories solely in this review.

### HOUSE-09 — No authored TODO or FIXME markers were found

**Classification:** 4. Future improvement / no confirmed issue

**Priority:** Low

**Evidence:** Repository-wide searches found no meaningful TODO/FIXME marker
in authored C, C++, headers, Markdown, CMake or shell files. Generated and
third-party-style configuration text contains unrelated placeholder terms.

**Impact:** No immediate marker cleanup is indicated.

**Recommended action:** Retain a periodic marker scan in future repository
maintenance; no action is required now.

## Recommended Priority

| Priority | Action |
|---|---|
| High | Decide and clean tracked build/generated output. |
| High | Correct ignore rules for actual build and documentation output names. |
| Medium | Resolve or label ADS111x and ESP32 firmware.a placeholders. |
| Medium | Populate or remove the empty `hw_interface` README. |
| Low | Decide on empty formatter configuration files. |
| Low | Adopt a consistent variant naming convention if one is needed. |

## Limitations

- The review did not identify whether generated Doxygen or build artifacts
  are intentionally retained for distribution or reproducibility.
- The review did not establish maintainer intent for ADS111x or firmware
  variant directories.
- "No TODO/FIXME" refers to the repository patterns searched and does not
  cover prose in binary files or generated third-party content.
- No source, build configuration or documentation change was made.

## Conclusion

The strongest housekeeping opportunities concern tracked build/generated
artifacts and ignore coverage. Authored placeholders should be preserved until
maintainers confirm their purpose. No immediate TODO/FIXME cleanup or
source-level defect was established.
