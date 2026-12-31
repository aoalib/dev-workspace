# Embedded Development Environment: Architectural Vision and Structure Proposal

## Document status

This document is an **architectural proposal**. It describes a recommended
direction; it is not an approved specification, implementation plan, or claim
of completed functionality.

The baseline audit is maintained separately at
`docs/audits/baseline_repository_audit.md`. It records observed repository
facts; this document records proposed future direction. Findings from the
baseline are referenced by BF identifiers in the traceability section below.

## Revision summary

This revision:

- separates core structural architecture from cross-cutting responsibilities;
- defines the meaning of every dependency diagram arrow;
- separates runtime dependency, governance, provisioning and validation
  relationships instead of presenting one graph as one kind of relationship;
- distinguishes common engineering principles from language-specific,
  domain-specific and platform-specific foundations;
- reclassifies `hw_device` and `hw_interface` outside a universal shared
  foundation layer;
- replaces implementation-mechanism standards with outcome-oriented global
  standards and explicit language/domain/platform profiles;
- discusses, without adopting, alternatives for separating platform
  integrations and project/application examples;
- adds source/configuration references for major existing-repository claims;
- clarifies that `Embedded Development Environment (Embedded Dev Env)` remains
  provisional and should not imply a firmware-only scope.
- In Phase 2C, dependency arrows are revised to use `A depends on B`
  consistently; interface provision is shown separately from runtime
  dependency; the foundational taxonomy is replaced by scoped
  language/domain foundations and cross-cutting principles; test-log claims distinguish registered targets from executed
  results; and BF traceability is checked against the baseline.
- A Phase 2D clarification now removes "Shared Foundations" as a structural
  layer: common principles are cross-cutting, language-specific and
  domain-specific foundations are scoped reuse categories, domain capabilities
  implement behavior, and platform integrations provide concrete adaptations.
- A Phase 2E precision pass distinguishes unregistered Linux I2C test source
  from executed CTest evidence, identifies `hw_device` reuse only where source
  demonstrates it, and distinguishes hardware-interface contracts from
  concrete platform implementations.

Unresolved questions include the approved repository/distribution model,
language profiles, platform support status, package discovery mechanism,
hardware-validation policy and the name decision. Those remain maintainer
decisions rather than approved proposal commitments.

## 1. Executive summary

The repository should evolve into an **Embedded Development Environment**
that provides reusable engineering foundations, domain components, platform
integrations, project templates, and consistent validation conventions. The
name is broader than firmware, and that breadth is desirable only if the
environment is governed as a collection of optional capabilities rather than
one mandatory framework.

The strongest existing reusable elements and infrastructure are:

- a static C-specific hardware lifecycle foundation in `components/hw_device`,
  with demonstrated reuse by the repository's ESP-IDF GPIO, I2C and UART
  adapters;
- a C hardware-domain interface capability in `components/hw_interface`;
- ESP-IDF implementations for GPIO, I2C and UART;
- host unit test targets using mocks and an existing unregistered Linux I2C
  mock integration-test source;
- Modbus RTU/master and RS485 implementations;
- CMake presets, sanitizer configuration, formatting checks and Doxygen setup;
- an ESP32 application example that demonstrates project integration.

The repository does not yet provide a complete environment. It has no general
developer provisioning workflow, project/template system, reusable package
distribution model, centralized standards document, or host-level build
integration for much of `components/`. Empty and duplicate directories
should not be interpreted as implemented support.

The recommended architecture separates core reusable classifications from
cross-cutting responsibilities:

1. **Common engineering principles** govern outcomes across the environment;
2. **Language-specific foundations** provide reusable mechanisms for a
   particular language ecosystem;
3. **Domain-specific foundations** support multiple capabilities in one
   engineering domain;
4. **Domain capabilities** implement reusable functional behavior;
5. **Platform and toolchain integrations** adapt reusable contracts to concrete
   vendors, operating systems and development tools;
6. **Projects and applications** compose reusable capabilities for a particular
   result;
7. **Environment standards, lifecycle/validation and environment management**
   remain cross-cutting responsibilities rather than structural runtime layers.

The architecture should be dependency-oriented rather than directory-oriented.
A directory should be used as a discovery and packaging convenience, not as
permission for all projects to inherit unrelated dependencies.

## 2. Purpose and scope

The environment should make engineering work consistent and reusable across
different projects while avoiding a monolithic platform framework.

Its purpose is to provide:

- reusable foundations and components;
- explicit architectural and engineering conventions;
- independent domain-specific libraries;
- isolated platform/toolchain adapters;
- reproducible project setup and build workflows;
- host testing, mocks, integration testing and hardware validation;
- documentation and API conventions;
- project templates and dependency discovery;
- upgrade and maintenance procedures.

It is not, as an architectural requirement:

- a single programming language runtime;
- an ESP32 framework;
- a Linux distribution;
- an RP2040 SDK;
- a firmware-only build system;
- a mandate to implement every interface on every platform;
- a substitute for project-specific application design.

The scope is initially evidenced for C, CMake and ESP-IDF, with a Linux I2C
example and placeholders for RP2040 and other firmware variants. Those facts
inform the first implementation priorities but do not define future
technologies or limits.

## 3. Conceptual architecture

The core structural architecture consists of:

- **Language-specific foundations**: reusable infrastructure associated with
  one language ecosystem;
- **Domain-specific foundations**: lower-level reusable infrastructure that
  supports multiple capabilities in one engineering domain;
- **Domain capabilities**: reusable functional behavior for a problem area;
- **Platform and technology integrations**: concrete adapters for vendors,
  operating systems and toolchains;
- **Projects and applications**: project-owned composition and requirements.

The following are cross-cutting responsibilities rather than mandatory runtime
layers:

- **Common engineering principles**: ownership, lifecycle, error handling,
  testability, reproducibility and documentation outcomes;
- **Environment standards and governance**: defines and approves outcomes;
- **Engineering lifecycle and validation**: applies evidence and quality gates;
- **Environment management**: provisions and discovers capabilities;
- **Developer experience and automation**: makes workflows usable and repeatable.

They may be represented by packages or services, but they should not acquire
runtime dependencies merely because the environment provides governance,
provisioning or validation tooling.

```mermaid
flowchart TD
    subgraph Structural["Core structure - solid arrows: A depends on B"]
        A[Projects and applications]
        D[Functional domain capabilities]
        H[Hardware-domain interface capability]
        LF[Language-specific foundations]
        DF[Domain-specific foundations]
        P[Platform and toolchain integrations]
    end

    A --> D
    A --> P
    A --> LF
    A --> DF
    D --> H
    D --> DF
    D --> LF
    DF --> LF
    P -->|implements relevant contract| H
    P --> LF
```

This is the structural dependency view. A functional capability depends on
the interface it uses. A platform implementation depends on and implements
the specific hardware-domain interface contract it supports; the labelled
`P --> H` relationship does not imply indiscriminate dependence on every
functional domain capability. Defining `H` does not implement GPIO, I2C, SPI
or UART on concrete hardware.

Governance and lifecycle relationships are shown separately:

```mermaid
flowchart LR
    CP[Common engineering principles]
    G[Environment standards and governance]
    V[Engineering lifecycle and validation]
    M[Environment management]
    X[Developer experience and automation]
    C[Architectural elements and projects]

    CP -. defines outcomes for .-> C
    G -. approves and governs .-> C
    V -. verifies evidence for .-> C
    M -. provisions and discovers .-> C
    X -. invokes tooling for .-> V
    X -. invokes tooling for .-> M
```

These dashed arrows represent governance, verification, provisioning or
automation. They are not runtime dependency arrows.

The model describes responsibilities rather than mandatory repository
packages. A project may consume language foundations, domain foundations or
domain capabilities directly, as well as platform adapters, without inheriting
the rest of the environment.

### 3.1 Environment standards and governance

This area defines approved cross-project engineering rules:

- repository and package conventions;
- approved programming-language profiles;
- naming and API conventions;
- source formatting and static-analysis profiles;
- error/status conventions;
- lifecycle and resource ownership rules;
- compatibility and versioning policy;
- documentation requirements;
- review, release and deprecation practices.

Global standards should be small and normative. Domain standards may add
constraints; platform standards may define vendor-specific or toolchain-specific
rules. Projects should be able to declare exceptions rather than silently
departing from governance.

### 3.2 Taxonomy of principles, foundations and capabilities

The more defensible model is **Option B**: foundations are scoped
classifications, not one universal structural layer. Common principles are
cross-cutting, while language-specific foundations and domain-specific
foundations remain separate. This is clearer than maintaining a broad
"Shared Foundations" layer that could absorb platform-independent abstractions,
language utilities and domain infrastructure at once.

- **Common engineering principles** are environment-wide outcomes such as
  explicit ownership and lifecycle, predictable error handling, testability,
  modularity, dependency discipline, reproducibility and documentation.
  They do not imply a runtime library or one implementation.
- **Language-specific foundations** are reusable mechanisms in a particular
  ecosystem, such as C utility types, C++ resource abstractions or Python
  tooling. C's `hw_status_t`, static pools or CMake integration are examples
  of C/build-specific mechanisms, not universal implementations.
- **Domain-specific foundations** are lower-level reusable infrastructure
  that supports multiple capabilities within one domain. A foundation should
  have a supporting role; a component that independently delivers a domain
  function is more likely to be a capability.
- **Domain capabilities** implement meaningful reusable behavior, such as
  RS485 transport behavior or Modbus protocol behavior. The
  `hw_interface` package is better described as a hardware-domain interface
  capability: it provides C operation-table abstractions for GPIO, I2C, SPI
  and UART, but does not itself implement those peripheral operations.
- **Platform and toolchain integrations** implement or adapt contracts for a
  concrete vendor, operating system or toolchain. ESP-IDF and Linux I2C are
  current examples.

These categories are related but not interchangeable. Common principles do
not require a universal status enum or allocator. A C project may use
`hw_status_t`, while C++ may use RAII or error objects. Domain foundations
may be reused by several domain capabilities, but they must not absorb
functional protocol or transport behavior merely for reuse.

**Existing component classification:**

- `hw_device` is a C-specific reusable hardware-domain lifecycle primitive in
  `components/hw_device/`. It provides registration, handles, operations and
  static allocation. It is a C-specific **domain foundation** for the hardware
  domain because it provides lifecycle/device-management support that can be
  used by hardware-backed capabilities. It does not belong to a universal
  foundation layer. The baseline demonstrates concrete reuse by the ESP32
  GPIO, I2C and UART adapters, not by multiple independent functional domain
  capabilities; broader reuse across future capabilities remains an
  architectural opportunity.
- `hw_interface` is a C **hardware-domain interface capability** for peripheral
  access, implemented through `hw_interface_t` and operation-table contracts
  (`components/hw_interface/include/hw_interface.h:12-26` and
  `components/hw_interface/interfaces/i2c/hw_i2c.h:9-25`). It exposes a
  reusable hardware-domain abstraction; it does not perform concrete
  peripheral operations itself. ESP-IDF or Linux implementations provide
  those operations behind the abstraction.

Status handling should remain reusable only within its profile. Vendor errors
should be translated at platform adapters rather than being absorbed into a
global status model unless that behavior is explicitly approved.

### 3.3 Domain capabilities

A domain package represents reusable behavior for a problem area. Examples
include communications, protocol implementations, control, embedded drivers,
device integration, data processing, desktop application infrastructure and
networking.

Domain packages should depend on foundations and on interfaces, but should
not depend on a specific vendor implementation unless the domain is inherently
platform-bound.

Existing evidence:

- RS485 is a transport/physical-direction domain capability;
- Modbus RTU/master is protocol behavior;
- generic I2C/SPI/UART/GPIO interfaces are hardware-domain interface
  capabilities;
- `hw_device` is a C-specific domain foundation used by the ESP-IDF GPIO,
  I2C and UART adapters in the observed repository; broader reuse by multiple
  independent domain capabilities is a future opportunity, not established
  repository evidence;
- relay task code is application integration, not a reusable relay library.

An implementation can prove the correctness of a domain boundary while the
documentation or build system is incomplete.

### 3.4 Platform and toolchain integrations

Platform integrations translate domain and foundation interfaces into external
SDK, operating-system or vendor APIs. Toolchain integrations provide compilers,
debuggers, linkers, packages and build semantics.

Examples of integrations include ESP-IDF, Linux I2C, RP2040 SDKs, STM32 SDKs,
desktop operating systems and future compilers or build systems.

A platform package should declare what it implements and which dependencies it
requires. It must not imply support for all interfaces simply because it belongs
to the platform. A platform may provide a partial implementation without making
the rest of the environment platform-dependent.

The ESP32 components are currently concrete examples of this area:
`esp32_gpio`, `esp32_i2c` and `esp32_uart`. Their presence in
`platforms/esp32/components/` is structurally reasonable. A complete ESP32
platform package would also need documented build and hardware expectations.

### 3.5 Projects and applications

A project is an owner of application requirements. It composes components,
chooses platform implementations, supplies configuration and owns
project-specific behavior.

Projects should contain or reference:

- dependency manifests;
- build presets;
- configuration profiles;
- application source;
- application tests;
- deployment or hardware information;
- project-specific documentation.

The relay panel in `platforms/esp32/firmware.c/main/` is application evidence,
not reusable infrastructure. It should remain project-owned unless maintainers
explicitly extract reusable relay behavior.

### 3.6 Lifecycle and validation

Validation should describe the execution context rather than assume every
component can run on physical hardware.

Recommended evidence levels include:

- static analysis and formatting;
- host unit tests with mocked dependencies;
- host integration tests with simulated OS/device calls;
- emulator or target-agnostic simulation;
- target compilation and packaging;
- hardware-in-the-loop tests;
- deployment, soak and field validation where applicable.

The available historical CTest logs at `build/Testing/Temporary/LastTest.log`
and `build-sanitized/Testing/Temporary/LastTest.log` record execution results
for the `hw_device`, `hw_i2c`, `hw_spi` and `hw_uart` registered targets.
The normal-build log and sanitized-build log both record test passes for those
four mock-based host executables. These logs demonstrate mock/host behavior
only; they do not establish target compilation beyond the recorded host build,
simulation, hardware-in-the-loop testing or physical hardware validation.

The repository also contains `tests/integration/test_linux_i2c.c`, but
`tests/CMakeLists.txt` does not register it. Its source mocks `open`, `close`
and `ioctl`; therefore it is a source-level mock integration test, not
verified executed evidence unless a future log or CI result demonstrates it.

## 4. Dependency and relationship model

### 4.1 Proposed dependency directions

Allowed dependencies should follow these directions:

```mermaid
flowchart LR
    LF[Language-specific foundations]
    DF[Domain-specific foundations]
    H[Hardware-domain interface capability]
    Domain[Functional domain capabilities]
    Platform[Platform integrations]
    Project[Projects and applications]

    DF --> LF
    H --> LF
    Domain --> H
    Domain --> DF
    Domain --> LF
    Platform -->|implements contract| H
    Platform --> LF
    Project --> Domain
    Project --> Platform
    Project --> DF
    Project --> LF
```
In this dependency diagram, **every solid arrow means `A depends on B`**.
For example, `Project --> Domain` means a project depends on a functional
domain capability. `Platform --> H` means a platform implementation depends
on the specific hardware-interface contract it implements. It does not imply
indiscriminate dependence on every domain capability or that the generic
interface implementation belongs to the platform.

Governance, provisioning and validation are intentionally absent from this
runtime-dependency graph:

```mermaid
flowchart LR
    CP[Common engineering principles]
    G[Environment standards and governance]
    M[Environment management]
    V[Engineering lifecycle and validation]
    X[Developer experience and automation]
    C[Capabilities and projects]

    CP -. outcome expectations .-> C
    G -. approved requirements .-> C
    M -. provisions/discovers/build inputs .-> C
    V -. observes/evaluates evidence .-> C
    X -. invokes .-> M
    X -. invokes .-> V
```

These dotted arrows represent different relationships:

- governance arrows grant or withhold approval and set requirements;
- provisioning arrows provide tools, dependencies or build inputs;
- validation arrows observe results and issue evidence;
- developer-experience arrows invoke tooling and do not create runtime package
  dependencies.

Interpretation:

- language/domain foundations must not depend on applications;
- domain foundations must not depend on a platform implementation;
- domains must not depend on applications;
- platform integrations depend on the domain or language interface contract
  they implement, and never on application types;
- projects may depend on multiple domains and one or more platforms;
- standards govern decisions but should not create runtime dependencies;
- environment management may orchestrate dependencies but should not become a
  runtime layer.

### 4.2 Interfaces and implementations

An interface should describe behavior needed by reusable code. It should not
copy a vendor SDK or expose vendor-specific fields unless the capability is
inherently vendor-specific.

An implementation or backend belongs at the platform layer or in an explicit
adapter package. It may implement only part of an interface.

Existing `hw_interface_t` is a general dispatch object. `hw_i2c_ops_t`,
`hw_spi_ops_t`, `hw_uart_ops_t` and `hw_gpio_ops_t` are operation tables,
not separate runtime frameworks. ESP-IDF and Linux I2C implementations should
remain discoverable adapters behind those tables.

### 4.3 Circular dependency risks

The environment should prevent:

- domain protocols requiring an ESP-IDF or vendor-specific header;
- platform implementations including application state or task types;
- language/domain foundations depending on CMake, ESP-IDF or another
  toolchain without a profile boundary;
- projects becoming the provider of interfaces needed by reusable libraries;
- interface backends being required to include every possible function;
- transport implementations owning protocol rules or protocol implementations
  owning a particular physical backend.

When a relationship is circular in practice, it should be resolved by extracting
an interface or dependency-inverted callback instead of introducing a global
cycle.

### 4.4 Component discovery and selection

Discovery and distribution should be package/build-system concerns, not
implicit recursion through repository directories. The proposed principles are:

- each reusable module declares direct dependencies;
- projects declare selected modules explicitly;
- an implementation is selected through an interface or configuration,
  rather than transitive include-directory leakage;
- missing optional capabilities fail at package resolution or explicit
  capability checks, not through undefined behavior;
- host and target builds select appropriate backend packages.

The repository has useful CMake component boundaries, but it is not currently a
complete discovery system. Modbus and RS485 do not participate in the root host
build, and multiple placeholder/duplicate folders have no package intent.

## 5. Existing repository map

| Existing area | Responsibility | Proposed architectural area | Status and integration |
|---|---|---|---|
| `components/hw_device/` | Static device registry and lifecycle | C-specific hardware-domain foundation supporting lifecycle/device management | Implemented host and ESP-IDF source; host CMake and CTest integration |
| `components/hw_interface/` | I2C, SPI, UART and GPIO operation dispatch contracts | C hardware-domain interface capability, not a universal foundation or concrete hardware implementation | Implemented host source; host CMake and I2C/SPI/UART unit tests; location/build boundary reasonable |
| `components/protocols/modbus/` | Modbus RTU framing and master behavior | Domain capability: protocol | Implemented source and ESP-IDF component CMake; no root host build/test integration evidenced |
| `components/transports/rs485/` | Half-duplex direction and UART/GPIO transport | Domain capability: transport | Implemented source and ESP-IDF component CMake; no tests evidenced |
| `components/devices/ads111x/` | Namespaces for ADS111x variants | Potential domain device component | Empty placeholders; no implementation or build integration |
| `platforms/esp32/components/esp32_*` | ESP-IDF GPIO/I2C/UART adapters | Platform integration | Implemented source/components; no root host build or registered hardware/mock tests evidenced |
| `platforms/esp32/firmware.c/` | ESP32 relay-panel application example | Project/application | Partially implemented; CMake integration exists but source/application behavior is incomplete |
| `platforms/esp32/firmware.a/`, `firmware.b/` | Example/variant projects | Future project structure | One source variant has 0-byte I2C placeholders; files/intent need maintainer decisions |
| `platforms/linux/firmware.A/` | Linux I2C adapter/example | Platform integration plus project example | Implemented Linux I2C source; CMake and CTest integration incomplete |
| `platforms/linux/firmware.B/` | Unclear Linux variant | Project or platform area, unknown | Contains implementation names but no active CMake or evidence defining intent |
| `platforms/rp2040/firmware.A/B/` | Candidate RP2040/Linux-named variants | Potential platform/project area | Names are currently suggestive; source is not established RP2040 functionality |
| `tests/unit/` | Host unit tests | Validation layer | Four unit-test targets registered in CTest |
| `tests/integration/test_linux_i2c.c` | Existing mock-based Linux I2C integration-test source | Validation layer | Source exists but is not registered in `tests/CMakeLists.txt`; no execution evidence is established |
| `platforms/esp32/firmware.c/tests/` | ESP32 test sources | Validation layer | ESP-IDF test intent exists, but inclusion and hardware requirements need verification |
| `Doxyfile` / CMake Doxygen target | API and Markdown documentation generation | Lifecycle/documentation tooling | Component-only standalone scope differs from CMake target scope |
| `CMakeLists.txt` | Host build, formatting, tests and ESP32 custom targets | CMake/toolchain environment infrastructure; no universal runtime foundation | Strong demonstration, but only two reusable components are integrated |
| `CMakePresets.json` | Host debug/sanitized presets | CMake/toolchain build profiles | Useful existing build profile infrastructure |
| `docs/doxygen/html/` | Generated API output | Generated artifact | Committed generated output should not be an authored source of truth |

### 5.1 Current structural problems

1. **The repository mixes a host library and platform projects.** This can remain
   initially, but the build and documentation should identify packages,
   projects and example status clearly.
2. **The root build is not the universal build.** ESP-IDF projects use separate
   CMake behavior and component discovery.
3. **Placeholder directories imply capabilities that do not exist.** They
   should be marked clearly or removed from discoverable package indexes.
4. **Generated Doxygen content is mixed with authored documentation.** It
   should remain generated and reproducible.
5. **Project examples may appear to be reusable components.** The ESP32 relay
   app and firmware variant directories need project-specific labeling.

These are candidates for later restructuring, not evidence that a wholesale
move should happen now.

### 5.2 Platform integrations versus projects

The current `platforms/esp32/firmware.c/main/CMakeLists.txt:1-23` declares
application sources and target component dependencies together. The same
directory also contains `main/` application code. This demonstrates the
repository's current mixing of platform integration and project/application
ownership.

Conceptually, a platform integration should provide:

- vendor SDK adapters;
- supported capability declarations;
- toolchain/build profiles;
- platform-specific configuration types;
- platform lifecycle and error translation.

A project should provide:

- application composition;
- project configuration;
- application-owned tasks and state;
- project-specific tests and deployment;
- hardware inventory and release evidence.

Two organization alternatives are possible:

| Alternative | Benefit | Trade-off |
|---|---|---|
| Keep platform directories as containers for both implementations and examples | Low short-term move cost; useful for discovery | Platform path may imply that every example is supported platform functionality |
| Separate platform integration from project/application directories | Clearer ownership and dependency boundaries | Requires maintainers to choose new paths and package/build discovery |
| Use package manifests with platform-independent project metadata while preserving existing paths | Avoids a forced directory move; enables gradual migration | Metadata is another source of truth unless generated or strongly governed |

No final directory layout is recommended here. The first needed decision is
ownership and support classification, not relocation.

## 6. Terminology

| Term | Proposed meaning |
|---|---|
| Environment | The governed set of standards, foundations, components, integrations, tooling and lifecycle practices for producing projects. |
| Framework | A set of prescriptive runtime or build abstractions that a project is required or encouraged to adopt. The environment should avoid becoming an unconditional framework. |
| Library | A distributable/reusable collection of code with declared APIs and dependencies. |
| Component | A reusable unit that provides a focused capability and is independently buildable or testable. |
| Module | An implementation or organizational unit with a clear dependency boundary; module should not be used when a component is meant. |
| Interface | A contract for behavior that is implementation-neutral within its approved domain or profile. It may be C-specific or language-specific. |
| Hardware-domain interface contract | A reusable contract describing operations such as GPIO, I2C, SPI or UART without providing the peripheral implementation. |
| Hardware-domain interface capability | The reusable abstraction and dispatch mechanism that exposes hardware-domain interface contracts. In this repository, `hw_interface` is the demonstrated C example. |
| Concrete platform implementation | A vendor, operating-system or hardware-specific implementation of one or more interface contracts, such as an ESP-IDF or Linux adapter. |
| Abstraction | A concept or interface that hides implementation details while exposing necessary behavior. |
| Backend | A concrete implementation selected behind an interface. |
| Adapter | Code that translates between an environment interface and an external API, SDK or protocol. |
| Driver | Device-specific or external-resource code implementing domain behavior through appropriate interfaces. |
| Protocol | Rules and message semantics for communication; independent of a preferred physical transport where possible. |
| Transport | Data movement and direction/physical medium responsibility, separated from protocol semantics. |
| Platform | A hardware, operating system or vendor environment that supplies concrete services. |
| Domain | A problem area such as embedded control, communications or data processing. |
| Project | An application or deliverable that selects components and owns project-specific configuration. |
| Application | Project-owned behavior that composes reusable capabilities to meet requirements. |
| Toolchain | A compiler/debugger/linker or language-specific toolset. |
| Build system | The mechanism that describes configuration, dependencies and outputs. |

### Name assessment

The current name remains provisional:
**Embedded Development Environment (Embedded Dev Env)**.
It is accurate for the broad core vision because embedded systems are a primary
domain and the term is not limited to any supported MCU or RTOS. It may still
suggest that every project must be embedded or that the environment is an
IDE-like firmware shell.

Reasonable alternatives include:

- Engineering Development Environment;
- Reusable Systems Engineering Workspace;
- Cross-Domain Embedded and Systems Environment.

Naming is a maintainer decision. The current name should remain until a
maintainer-approved scope and public audience are established.

## 7. Standards

Standards are grouped by authority and should include a maturity indicator:
**mandatory**, **recommended** or **optional**.

### 7.1 Global standards

| Standard | Governs | Maturity | Reason |
|---|---|---|---|
| Scope declaration | Every reusable unit and project declares purpose and direct dependencies | Mandatory for reusable units and released projects | Prevents hidden coupling and makes reuse decisions explicit |
| Public contract disclosure | Ownership, lifetime, pre/postconditions and failure behavior needed to use an API safely | Mandatory outcome; mechanism is language/profile-specific | Prevents implementation-only or misleading APIs |
| Stable identity | Public APIs and packages have stable names and documented compatibility policy | Mandatory for released packages | Protects downstream consumers |
| Evidence before support claims | Implemented, supported and experimental behavior has traceable evidence | Mandatory | Prevents placeholder or mock behavior being presented as hardware or platform support |
| Validation declaration | Every package/project declares which test, simulation and target levels are meaningful | Mandatory outcome | Makes validation claims auditable without requiring physical hardware for every project |
| License and provenance | Third-party code, vendors and distributions have documented provenance | Mandatory | Supports maintenance and supply-chain decisions |
| Documentation maintenance | Public behavior and approved guidance remain synchronized | Mandatory | Prevents duplicate or conflicting contracts |
| Language-specific conventions | Naming, formatting and diagnostics where a language profile applies | Profile-mandated; not global to all languages | Avoids imposing C/C++ or CMake conventions on unrelated projects |
| Host testability | Interfaces provide a substitute or host execution path where hardware independence is claimed | Recommended unless a package makes hardware independence mandatory | Reduces hardware-only validation and support risk |

### 7.2 Domain standards

| Standard | Applies to | Maturity | Reason |
|---|---|---|---|
| Domain interface contracts | Protocol, transport and hardware domains | Mandatory | Keeps domain behavior separable from platforms |
| Protocol correctness vectors | Protocol implementations | Mandatory | Enables deterministic validation |
| Transport timing/blocking contract | UART, RS485 and network-like transports | Mandatory | Prevents misleading timing assumptions |
| Device lifecycle conventions | Device registration/init/deinit/reset | Recommended | Provides consistency where lifecycle is relevant |
| Callback context documentation | APIs using callbacks | Mandatory | Clarifies thread/ISR/time context |
| Thread/ISR safety declaration | Public APIs | Mandatory if a safety property is claimed | Avoids unsupported concurrency claims |

### 7.3 Platform and toolchain standards

| Standard | Applies to | Maturity | Reason |
|---|---|---|---|
| Capability declaration | Platform/backend packages | Mandatory | Platforms need not implement every interface |
| Vendor dependency isolation | Vendor SDKs and headers | Mandatory | Prevents vendor types leaking into generic APIs |
| Toolchain pinning | Reproducible builds | Recommended; mandatory for releases | Makes builds and audits reproducible |
| Platform build profile | Target configuration and presets | Mandatory | Keeps target builds understandable |
| Hardware assumptions | Pins, peripherals, clocks and registers | Mandatory | Prevents unsafe integration claims |
| Error translation | Vendor error to environment status | Recommended | Separates vendor and reusable semantics |

### 7.4 Project standards

Projects may choose:

- application architecture;
- internal module organization;
- project-specific dependencies;
- task scheduling or runtime model;
- data formats;
- UI or external service frameworks;
- project-specific configuration values.

Projects must follow global standards and selected domain/platform standards.
They should not inherit standards or dependencies solely because they are in the
environment repository.

### 7.5 Profiles

Profiles apply only to their declared scope. A profile can make a global
outcome more specific without changing every project.

- **Language-specific profiles** may define formatting, ownership/lifetime,
  public API naming, error handling, testing and build integration for C,
  C++, Python or another language. The C profile may use `hw_status_t`, but
  C++ or another language is not required to expose that C status mechanism.
- **Domain-specific profiles** may define protocol correctness vectors,
  deterministic timing evidence, callback execution context or resource
  lifecycle rules. A networking profile should not require MCU interrupt APIs.
- **Platform-specific profiles** may define vendor SDK versions, supported
  capabilities, toolchains, pin and register assumptions, and hardware tests.
  They must declare unsupported interfaces rather than appearing to implement
  everything.
- **Project-specific choices** remain free except where they conflict with
  global outcomes or selected profiles. A project must document any exception
  rather than silently relying on an incompatible runtime or build model.

## 8. Extensibility

### 8.1 Adding a platform

A maintainer should add:

- a platform package or integration directory;
- vendor/toolchain dependencies;
- capability declarations;
- interface implementations;
- build profiles;
- hardware assumptions;
- host or target test strategy;
- platform documentation.

There is no requirement to implement every existing interface.

### 8.2 Adding a domain

A domain package should begin with:

- domain interfaces and models;
- dependencies on foundations only;
- no vendor-specific implementation;
- host-testable behavior;
- documentation;
- one or more example backends or mocks.

### 8.3 Adding a language

A language profile should define:

- build and package mechanism;
- source conventions;
- public API format;
- status/error model;
- ownership/lifetime rules;
- testing and documentation tools;
- interoperability rules.

Existing C/C++ work informs a C profile but should not define the environment's
universal language model.

### 8.4 Adding another build system or compiler

The build system should be an environment integration, not a shared runtime
dependency. Projects may use CMake, another build system or an external package
manager if they satisfy dependency and validation requirements.

### 8.5 Replacing a platform implementation

Replacement should require only backend/interface compatibility and project
configuration, unless domain behavior requires explicit capability checks.

### 8.6 Hardware-free projects

The environment must support projects that consume only foundations or
host/domain components without linking the ESP32 or embedded implementation
packages.

### 8.7 Non-embedded projects

The environment name and existing embedded examples must not make host or
desktop projects depend on firmware runtimes, interrupt models or MCU SDKs.
Domain-specific packages should be independently buildable.

## 9. Environment management and developer experience

Environment management is a distinct **responsibility**, but it may remain
cross-cutting rather than becoming a runtime architectural layer.

Responsibilities include:

- provisioning and pinned toolchain setup;
- project creation and templates;
- component discovery;
- dependency resolution and third-party integration;
- local build/test workflows;
- CI/CD profiles;
- environment upgrades and deprecation;
- documentation generation;
- artifact and release management.

The repository currently has CMake presets and ESP32 custom targets, but no
evidenced provisioning script or project/template system. These are important
foundations to add before the environment becomes difficult to reproduce.

Environment management may use scripts or a dedicated tooling package, but
runtime applications should not depend on it.

## 10. Documentation hierarchy

### 10.1 Proposed hierarchy

1. **Environment overview** — purpose, scope and entry-level concepts.
2. **Architectural proposal/specification** — this document for proposals;
   approved architecture separate from proposals.
3. **Engineering standards** — global, domain, platform and project rules.
4. **Language and domain foundation docs** — scoped foundations and contracts.
5. **Domain docs** — protocol, transport and application-independent behavior.
6. **Platform/toolchain docs** — vendor and operating environment integration.
7. **Project/application docs** — project ownership and configuration.
8. **Setup and lifecycle guides** — provisioning, build, test, release and
   maintenance.
9. **Audit records** — observed findings and separate baseline status.

### 10.2 Authority and review

- baseline audits describe observed repository state;
- architectural proposals recommend future direction;
- standards become authoritative only after an explicit maintainer approval;
- implementation documentation describes actual behavior and must be updated
  when behavior changes;
- project documentation may override project choices but not global standards;
- generated API documentation should be treated as an artifact derived from
  authoritative source comments and Markdown.

### 10.3 Duplication and conflicts

Avoid repeating a contract in README, headers and multiple platform docs.
Use:

- an interface document for reusable behavior;
- backend docs for platform-specific behavior;
- project docs for project configuration;
- release notes for migration and compatibility.

Conflicts should be resolved in this order: approved standard, implementation
contract, domain/platform documentation, project documentation and examples.

## 11. Repository mapping and risks

### 11.1 Existing strengths

- clear separation of generic hardware interfaces and some ESP-IDF backends;
- generation-checked static device handles;
- mock-based unit-test style;
- explicit CMake warning and sanitizer options;
- CMake presets for host debug/sanitized builds;
- component CMake registrations for ESP-IDF;
- Doxygen integration.

### 11.2 Immediate architectural risks

| Risk | Impact | Response |
|---|---|---|
| Root build becomes an all-domain monolith | Unnecessary dependencies and poor portability | Keep optional packages independently selectable |
| Directory structure is mistaken for architecture | Placeholder or example directories appear supported | Add capability/status metadata and package intent |
| Generic interface absorbs vendor behavior | Platform coupling leaks upward | Keep vendor types in adapters and translate at boundaries |
| Application code becomes reusable “driver” code | Architectural ownership becomes unclear | Keep application logic project-owned unless extraction is justified |
| Host tests are described as hardware validation | Unsafe overconfidence | Separate mock, target-compile and hardware evidence |
| Doxygen configurations diverge | Documentation drift | Define one authoritative input and generation process |
| Placeholder support gets advertised as current | Maintainer/users misunderstand scope | Classify and label unimplemented, experimental, partial and planned capability explicitly |

### 11.3 Trade-offs

- **Monorepo simplicity vs package independence:** monorepo discovery is
  convenient, but package dependencies must remain explicit.
- **Prescriptive standards vs project autonomy:** small global standards improve
  consistency; domain/project choices should remain optional.
- **Broad platform integration vs maintenance cost:** each backend must be
  declared and tested; maintainers should not promise parity.
- **Generated documentation vs source documentation:** generated pages improve
  API discovery, but authoritative contracts belong in source comments and
  maintained Markdown.
- **Host testing vs physical validation:** host tests are fast and portable,
  but cannot prove hardware timing or register behavior.

## 12. Phased evolution

The phases are proposed sequencing, not implementation commitments.

### Phase 1 — Establish governance and map the environment

Necessary now:

- approve this architectural scope and naming decision;
- introduce a concise environment overview;
- identify authoritative standards and owners;
- classify existing directories as foundation, domain, platform, project or
  placeholder;
- distinguish host, ESP-IDF, Linux and application builds.

### Phase 2 — Stabilize current foundations

Defer full restructuring:

- document actual `hw_device` and interface contracts;
- register or clearly exclude existing tests;
- make host build coverage explicit;
- correct unsupported documentation claims established from repository evidence;
- unify Doxygen scope and regenerate generated output.

### Phase 3 — Add package/module selection

Later:

- make reusable components independently selectable;
- add explicit package dependencies;
- add capability declarations for platforms;
- add a package or component discovery index if distribution requires it.

### Phase 4 — Add environment management

After the architecture and packages are stable:

- provide a provisioning strategy;
- add project templates;
- pin toolchain versions;
- integrate CI validation profiles;
- define upgrade and deprecation processes.

### Phase 5 — Expand domains and platforms

Maintain evidence-first growth:

- add only demonstrated or approved domains/platforms;
- require host tests plus target validation;
- document backend capability and hardware assumptions;
- add third-party integrations without coupling them to a universal
  foundation layer.

### 12.1 Recommendations by timing

| Recommendation | Priority | Timing |
|---|---|---|
| Document conceptual scope and terminology | High | Now |
| Classify existing components/projects/placeholders | High | Now |
| Establish global standards | High | Now |
| Stabilize host CMake/test boundaries | High | Phase 2 |
| Add explicit package/capability declarations | Medium | Phase 3 |
| Add provisioning/templates/upgrade tooling | Medium | Phase 4 |
| Add new domains/platforms | Variable | Evidence-driven, Phase 5 |

## 13. Proposed documentation hierarchy in repository terms

When maintainers approve documentation expansion, the hierarchy could be:

```text
README.md
docs/
  architecture/
  standards/
  domains/
  platforms/
  projects/
  setup/
  lifecycle/
  audits/
    baseline_repository_audit.md
    environment_architecture_proposal.md
```

This proposal does not implement that structure. It only defines a recommended
authoritative hierarchy. `docs/audits/` is appropriate for historical audits
and proposals; implementation, standards and platform information should not
remain in audit directories.

## 14. Maintainer decisions and unresolved questions

The following decisions require explicit maintainer approval:

1. **Environment name:** keep “Embedded Development Environment” or rename it
   to a broader systems-engineering name.
2. **Scope:** should host/desktop/data-processing projects be first-class
   consumers of the environment, or is embedded-first a long-term constraint?
3. **Repository model:** keep a monorepo or split into independently distributed
   packages while retaining shared governance.
4. **Package/build mechanism:** keep CMake, add another build system, or permit
   project-selected build systems.
5. **Language profile:** is C/C++ mandatory for language/domain foundations,
   or should language interoperability be a formal profile?
6. **Supported platforms:** which of ESP32, Linux and RP2040 are actual
   supported integrations versus demonstrations/placeholders.
7. **Growatt, ADS111x and relay scope:** are these planned reusable components,
   project examples or abandoned capabilities?
8. **Lifecycle model:** should every hardware domain use `hw_device` and
   `hw_interface`, or only peripheral implementations that genuinely benefit?
9. **Environment management:** should provisioning/template tools be repository
   scripts, an external package, or a future standalone tool?
10. **Hardware validation:** what hardware-in-the-loop and release gates are
    required, and for which components?
11. **Documentation authority:** which standards and API docs are approved,
    and how are examples kept synchronized?
12. **Compatibility policy:** which public APIs are stable and what release
    process will govern changes?

## 15. Source-evidence and assumption notes

### 15.1 Traceability to repository evidence

The repository baseline and architectural proposal are reconciled by finding
classifications rather than by copying findings into recommendations:

| Baseline finding | Architectural recommendation | Relationship |
|---|---|---|
| BF-01, ESP32 queue syntax | Existing app integration is project-specific evidence and must not be promoted to platform support | Direct implementation defect; scope and validation consequence |
| BF-02, README overstates Growatt/relay support | Separate reusable domain/device components from projects and applications | Documentation defect drives ownership/classification recommendation |
| BF-03, relay tasks are partial | Keep application logic project-owned until extraction is justified | Implementation gap constrains project/application boundary |
| BF-04, NULL status documentation conflict | Public API contracts should disclose language/profile-specific success/failure behavior | Documentation defect, not a universal error-model recommendation |
| BF-05, stale test instructions | Environment lifecycle should support reproducible host presets and declared profiles | Build gap informs lifecycle recommendations |
| BF-06, empty/variant files | Use capability/support declarations and do not infer support from directory names | Implementation-gap evidence for package discovery |
| BF-07, host build scope omits components | Components and projects need explicit package selection and declared dependencies | Build-configuration evidence for dependency model |
| BF-08, Doxygen scope diverges | Documentation hierarchy and source-of-truth rules should be explicit | Tooling evidence for documentation governance |
| BF-09, I2C/SPI/GPIO API contracts are incomplete | Standardize public contract outcomes in language/domain profiles | API documentation gap, not an implementation mechanism |
| BF-10, mock tests and mock-only integration source | Separate host, simulation, target and hardware evidence levels; registration is not execution | Validation evidence for lifecycle model |

Direct repository observations and architectural interpretations are kept
separate:

- **Observed fact:** evidence is visible in source, header, CMake or test files.
- **Interpretation:** the proposal assigns an architectural category or
  boundary to that fact.
- **Recommendation:** the proposal describes a future-direction response.
- **Maintainer decision:** scope, naming or compatibility choices require
  explicit approval.

The following claims are directly observed from source/configuration:

- The root build adds `components/hw_device` and
  `components/hw_interface` only; this is visible in
  `CMakeLists.txt:144-157`.
- Host warning, formatting, sanitizer and CTest targets are implemented in
  `CMakeLists.txt:80-142` and `CMakeLists.txt:245-270`.
- Host debug/sanitized presets are declared in
  `CMakePresets.json:8-60`.
- Historical host CTest execution logs are available at
  `build/Testing/Temporary/LastTest.log` and
  `build-sanitized/Testing/Temporary/LastTest.log`. They record passes for
  `hw_device`, `hw_i2c`, `hw_spi` and `hw_uart`; they do not contain evidence
  of target hardware execution.
- `hw_device` exposes a static pool, lifecycle state and public configuration
  types in `components/hw_device/include/hw_device.h:22-104`.
- `hw_interface_t` is a generic dispatch handle with type, operations and
  context fields in
  `components/hw_interface/include/hw_interface.h:12-26`.
- I2C operations are callback dispatch contracts in
  `components/hw_interface/interfaces/i2c/hw_i2c.h:9-25`.
- The ESP32 relay application component declares hardware-device, protocol,
  transport and ESP-IDF dependencies in
  `platforms/esp32/firmware.c/main/CMakeLists.txt:1-23`.
- The application task outline is `platforms/esp32/firmware.c/main/README.md`;
  `app_tasks.c:38-44` receives queue messages but says processing will be
  added later, and `app_tasks.c:52-60` and `app_tasks.c:68-77` are idle
  inverter/communication task loops.
- Empty placeholder files are directly observed in `components/devices/ads111x`
  and ESP32/Linux/RP2040 variant directories. Their intended status could not
  be established from source or maintainer evidence.

### 15.2 Baseline availability

The baseline audit was absent when reconciliation began. It has now been
restored at `docs/audits/baseline_repository_audit.md` as an observed-state
record. This proposal treats it as the baseline source for BF-01 through
BF-10 and does not reinterpret its findings as architectural approvals.

### Evidence confirmed by repository

- CMake host library and preset configuration;
- `hw_device` static registry implementation and tests;
- generic I2C/SPI/UART/GPIO dispatch implementations;
- ESP32 GPIO/I2C/UART component sources;
- Linux I2C source and an unregistered mock integration-test source;
- Modbus RTU/master and RS485 source;
- a partial ESP32 relay application;
- Doxygen and committed/generated documentation;
- multiple empty or duplicated placeholder files/directories.

### Proposal recommendations

- standards and governance model;
- separation between foundations/domains/platforms/projects;
- environment management as an explicit responsibility;
- package discovery and capability declarations;
- documentation hierarchy and phased evolution.

### Assumptions

- maintainers intend to support more than the currently demonstrated platforms;
- reusable component boundaries are conceptually preferred to application
  monoliths;
- explicit standards can improve consistency without requiring every project
  to use every environment component.

### Unresolved

- maintainers' final scope and name;
- language/build-system breadth;
- repository/package distribution model;
- status of placeholder device and firmware variants;
- hardware and release-validation policy.
