# Build Directory and Generated Artifact Cleanup Review

## Document Information

| Field | Value |
|---|---|
| Title | Build Directory and Generated Artifact Cleanup Review |
| Audit type | Repository housekeeping / generated artifact review |
| Date | 2026-12-31 |
| Repository | `aoalib/dev-workspace` |
| Branch and commit | `main` at `bee07c1107f89833a7722c3d603ccf47ace0a5c2` |
| Auditor | GitHub Copilot |
| Document status | Assessment draft |

This report proposes cleanup scope only. It does not authorize or perform
cleanup. Cleanup would require maintainer approval.

## Purpose

Determine whether build directories and generated artifacts should be removed
from Git and excluded by ignore rules, while preserving source, configuration,
tests and historical audit evidence.

## Scope

### Included

- `build/`
- `build-sanitized/`
- `platforms/esp32/firmware.c/build/`
- `build/html/`
- `docs/doxygen/`
- `.gitignore`
- `CMakePresets.json`
- `CMakeLists.txt`
- Documentation and audit references to build/test evidence

### Excluded

- Source, test, CMake and preset behavior changes.
- Physical cleanup or deletion.
- Regeneration of builds or documentation.
- Implementation of ignore or cleanup recommendations.

## Methodology

Git's tracked-file list was queried for build and documentation output
directories. Directory contents and names were classified by evidence:
generated CMake state, test output, binaries, configuration, source or
documentation. Ignore rules and build/test configuration were inspected.
Existing audit reports were searched for references to committed test logs.
No build or test was run and no files were removed.

## Git Tracking Status

| Directory | Tracked by Git | Tracked file count | Tracking conclusion |
|---|---:|---:|---|
| `build/` | Yes | 1,094 | Entire host build tree is committed |
| `build-sanitized/` | Yes | 349 | Entire sanitized host build tree is committed |
| `platforms/esp32/firmware.c/build/` | Yes | 3,887 | ESP-IDF build output is committed |
| `build/html/` | Yes | 721 | CMake/Doxygen-generated HTML is committed |
| `docs/doxygen/` | Yes | 546 | Direct-Doxygen-generated output is committed |

Counts were measured from the tracked-file inventory and may change after
future builds.

## Directory Contents and Classification

### `build/`

**Primary classification: generated build artifacts**

It contains:

- CMake cache and generated makefiles;
- CMake compiler and target metadata;
- test binaries;
- object and dependency files;
- CTest registration and cost data;
- Doxygen build state and generated `build/html/`;
- normal CTest logs.

**Test evidence:** `build/Testing/Temporary/LastTest.log` records a normal
CTest run with passes for `hw_device`, `hw_i2c`, `hw_spi` and `hw_uart`.

**Potentially important source files:** The directory is predominantly
generated state, but no authored source, CMake source, test source or project
configuration belongs in it. It should not be removed by itself unless
historical test logs are preserved elsewhere.

### `build-sanitized/`

**Primary classification: generated build artifacts and test output**

It contains:

- CMake cache and generated makefiles;
- sanitizer build metadata;
- test binaries and object files;
- CTest registration and data;
- sanitized CTest logs.

**Test evidence:** `build-sanitized/Testing/Temporary/LastTest.log` records a
sanitized CTest run with passes for `hw_device`, `hw_i2c`, `hw_spi` and
`hw_uart`.

**Potentially important source files:** None were identified as legitimate
project source. CMake cache and generated test-registration files are build
outputs, not source configuration.

### `platforms/esp32/firmware.c/build/`

**Primary classification: generated platform build artifacts**

It contains ESP-IDF and CMake/Ninja build state, including:

- CMake cache, compiler metadata and generated configuration;
- Ninja dependency state;
- object files;
- bootloader and application ELF/BIN/MAP files;
- ESP-IDF component build output;
- SDK configuration and generated headers;
- temporary stamps and dependency metadata.

**Potentially important source files:** The build directory is generated
output. It also contains generated copies or derived state that may encode
configuration, but it is not an authoritative replacement for the project's
SDK configuration or source. No legitimate source C/H/CMake file should be
unintentionally removed if cleanup is limited to this build tree.

### `build/html/`

**Primary classification: generated documentation**

This is Doxygen HTML output produced by CMake/Doxygen build integration.
It should not be treated as authored documentation. The README and
`Doxyfile` remain the relevant source inputs.

### `docs/doxygen/`

**Primary classification: generated documentation**

The README documents this location as the direct Doxygen output location.
It is generated output rather than the source of API documentation. Its 546
tracked files include HTML, CSS, JavaScript and search assets.

**Question:** If maintainers intentionally publish generated API documentation
in the repository, a documented policy for regeneration and tracking is needed.
Otherwise it should normally be ignored and generated in validation or release
workflows.

## Existing Ignore Rules

The current `.gitignore` is:

```text
./.git
./.cache

./docs
./build
./build-sanitize

# Platforms:
./platforms/*/*/build
```

**Verified behavior:** `git check-ignore -v --no-index` was run against
representative paths from each target and authored documentation:

| Path checked | Result |
|---|---|
| `build/CMakeCache.txt` | Not ignored |
| `build/new-output.bin` | Not ignored |
| `build-sanitize/new.log` | Not ignored |
| `build-sanitized/CMakeCache.txt` | Not ignored |
| `platforms/esp32/firmware.c/build/CMakeCache.txt` | Not ignored |
| `docs/doxygen/html/index.html` | Not ignored |
| `docs/audits/new-report.md` | Not ignored |

Thus, none of the current rules effectively ignores the checked paths.
`./build-sanitize` additionally does not match the actual
`build-sanitized/` directory. The broad-looking `./docs` rule also does not
ignore either tested `docs/` path. `git check-ignore` confirms this behavior
for the tested samples; no ignore rules were changed.

Tracked files remain tracked regardless of ignore rules. After correcting
patterns, files already in Git would still need an explicit index-removal
operation to stop being version-controlled.

No `.github/workflows/` directory was found in the repository.

## Build and Documentation Dependencies

### CMake configuration

`CMakePresets.json` defines:

- host build output at `build/`;
- sanitized build output at `build-sanitized/`.

The presets use these directories as binary directories, not source
directories.

`CMakeLists.txt` defines:

- test targets and CTest configuration;
- `clean-all` removal of `build-sanitized`;
- ESP32 build targets that operate from
  `platforms/esp32/firmware.c`;
- Doxygen generation through CMake.

None of these source/build configurations requires generated directories to
be committed. The ESP32 target writes under the firmware project build
directory; that directory is a runtime build location.

### Documentation

The root README says generated HTML documentation is available under
`docs/doxygen/html/index.html` and gives a direct `doxygen Doxyfile`
regeneration command.

The existing baseline and proposal refer to:

- `build/Testing/Temporary/LastTest.log`;
- `build-sanitized/Testing/Temporary/LastTest.log`.

These references mean historical audit evidence is currently located inside
generated directories.

### CI and scripts

No CI workflow directory was found. Shell scripts or build source may generate
the directories from CMake presets or direct Doxygen commands. No documentation
or source configuration was found that requires any build output directory to
exist in Git.

## Historical Test Evidence Risk

The normal and sanitized CTest logs are evidence referenced by existing audit
documents. Removing the directories from version control would remove their
normal repository representation unless the logs are preserved separately.

Recommended preservation order:

1. Record the exact test evidence in an authored audit or dedicated evidence
   record before untracking logs.
2. Preserve the two exact historical log paths in the audit text as historical
   evidence, even if the later working tree no longer contains them.
3. Move only confirmed, intentionally retained test reports to a non-build
   location if maintainers want durable repository evidence.

Do not overwrite or modify `baseline_repository_audit.md` or
`environment_architecture_proposal.md` as part of cleanup.

## Removal Risks

1. **Loss of historical evidence:** The log files exist only inside the
   committed build trees for the host test evidence currently cited.
2. **Large diff or merge noise:** A cleanup commit may appear as thousands of
   deletions. It is mechanically straightforward but should be reviewed.
3. **Local Git state:** Removing tracked directories from the index does not
   delete local files; it marks them for removal from Git. Physical deletion
   would be a separate local action.
4. **Generated documentation availability:** Removing `docs/doxygen/` can
   remove the current checked-in API entry point until documentation is
   regenerated or a release publication process is established.
5. **ESP-IDF SDK state:** The ESP32 build directory contains configuration
   and cached SDK state. It must not be confused with legitimate
   `sdkconfig` or source configuration.

## Recommended Ignore Rules

Recommended policy, for future implementation after approval:

```text
# Host build outputs
/build/
/build-sanitized/

# ESP-IDF/platform build outputs
/platforms/*/*/build/

# Generated API documentation
/docs/doxygen/
```

If CMake/Doxygen is configured to use `build/html/`, `/build/` already covers
it. Keep authored files under `docs/audits/`, `docs/` and the root README out
of ignore rules. These suggested patterns have not yet been added or
independently tested against an updated ignore file.

Do not add broad `/docs/` or `/platforms/` ignores. Do not ignore CMake source
or test directories.

## Recommended Cleanup Procedure

1. Obtain maintainer approval and decide whether generated Doxygen HTML should
   remain published in Git.
2. Preserve the exact historical CTest log contents or a concise authenticated
   summary in a committed evidence record if repository-retained logs are
   required.
3. Add explicit ignore rules for `/build/`, `/build-sanitized/`,
   `/platforms/*/*/build/` and, if not intentionally published,
   `/docs/doxygen/`.
4. Remove only the identified build/generated directories from Git index
   tracking; do not delete source, presets, test sources or SDK configuration.
5. Verify in a later clean checkout that source builds can recreate output
   directories and that authored documentation remains available.
6. Preserve existing audit documents and update links or evidence references
   only through an explicitly approved documentation change.

## Removal Recommendation

**Recommended:** Remove `build/`, `build-sanitized/`,
`platforms/esp32/firmware.c/build/`, `build/html/` and `docs/doxygen/` from
version control if generated artifacts are not intentionally published
outputs.

**Not recommended:** Deleting local directories or deleting source/configuration
files while performing cleanup. The host and ESP32 build directories can remain
present locally and are recreated by normal build commands.

## Limitations

- Maintainer intent for committed Doxygen output was not established.
- No CI workflow was found to verify whether generated directories are
  published as release artifacts.
- This review did not execute builds or regenerate output.
- Tracking counts are snapshots and can change after a build.
- The exact legal or reproducibility requirements for retaining test logs were
  not established.
