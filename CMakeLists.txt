cmake_minimum_required(VERSION 3.16)

project(embedded_components
    VERSION 0.1.0
    DESCRIPTION "Reusable embedded software components"
    LANGUAGES C CXX ASM
)

# ============================================================================
# Build configuration
# ============================================================================

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ============================================================================
# Build type
# ============================================================================

if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

# ============================================================================
# Development options
# ============================================================================

option(EMBEDDED_ENABLE_WARNINGS
    "Enable strict compiler warnings"
    ON
)

option(EMBEDDED_ENABLE_SANITIZERS
    "Enable address and undefined behaviour sanitizers"
    OFF
)

option(EMBEDDED_BUILD_DOCUMENTATION
    "Enable Doxygen documentation generation"
    ON
)

include(CTest)

# ============================================================================
# Compiler configuration
# ============================================================================

add_library(embedded_build_options INTERFACE)

if(EMBEDDED_ENABLE_WARNINGS)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(embedded_build_options INTERFACE
            -Wall
            -Wextra
            -Wpedantic
            -Wshadow
            -Wconversion
            -Wsign-conversion
            -Wformat=2
            -Wundef
        )
    endif()
endif()

# ============================================================================
# Runtime sanitizers
# ============================================================================

add_library(embedded_sanitizers INTERFACE)

if(EMBEDDED_ENABLE_SANITIZERS)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(embedded_sanitizers INTERFACE
            -fsanitize=address,undefined
            -fno-omit-frame-pointer
        )

        target_link_options(embedded_sanitizers INTERFACE
            -fsanitize=address,undefined
        )
    else()
        message(WARNING
            "Sanitizers are not configured for this compiler."
        )
    endif()
endif()

# ============================================================================
# Code formatting
# ============================================================================

find_program(CLANG_FORMAT_EXECUTABLE
    NAMES clang-format
)

if(CLANG_FORMAT_EXECUTABLE)
    file(GLOB_RECURSE EMBEDDED_FORMAT_SOURCES
        CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/components/*.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/components/*.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.h"
    )

    add_custom_target(format
        COMMAND "${CLANG_FORMAT_EXECUTABLE}" -i
            ${EMBEDDED_FORMAT_SOURCES}

        COMMENT "Formatting C source files"
        VERBATIM
    )

    add_custom_target(format-check
        COMMAND "${CLANG_FORMAT_EXECUTABLE}"
            --dry-run
            --Werror
            ${EMBEDDED_FORMAT_SOURCES}

        COMMENT "Checking C source formatting"
        VERBATIM
    )
else()
    message(STATUS
        "clang-format not found; formatting checks will be skipped."
    )

    add_custom_target(format-check
        COMMAND "${CMAKE_COMMAND}" -E echo
            "Skipping formatting check: clang-format not found."

        COMMENT "Skipping formatting check"
        VERBATIM
    )
endif()

# ============================================================================
# Components
# ============================================================================

add_subdirectory(components/hw_device)
add_subdirectory(components/hw_interface)

# ============================================================================
# Tests
# ============================================================================

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

# ============================================================================
# ESP32 firmware targets
# ============================================================================

option(EMBEDDED_ENABLE_ESP32_TARGETS
    "Enable ESP-IDF firmware development targets"
    ON
)

if(EMBEDDED_ENABLE_ESP32_TARGETS)

    find_program(IDF_PY_EXECUTABLE
        NAMES idf.py
    )

    if(IDF_PY_EXECUTABLE)

        set(ESP32_FIRMWARE_DIR
            "${CMAKE_CURRENT_SOURCE_DIR}/platforms/esp32/firmware.c"
        )

        set(ESP32_SERIAL_PORT ""
            CACHE STRING "ESP32 serial port"
        )

        set(ESP32_PORT_ARGS)

        if(ESP32_SERIAL_PORT)
            list(APPEND ESP32_PORT_ARGS
                -p "${ESP32_SERIAL_PORT}"
            )
        endif()

        add_custom_target(esp32-build
            COMMAND "${IDF_PY_EXECUTABLE}" build
            WORKING_DIRECTORY "${ESP32_FIRMWARE_DIR}"
            COMMENT "Building ESP32 firmware"
            VERBATIM
        )

        add_custom_target(esp32-flash
            COMMAND "${IDF_PY_EXECUTABLE}"
                ${ESP32_PORT_ARGS}
                flash
            WORKING_DIRECTORY "${ESP32_FIRMWARE_DIR}"
            COMMENT "Flashing ESP32 firmware"
            VERBATIM
        )

        add_custom_target(esp32-monitor
            COMMAND "${IDF_PY_EXECUTABLE}"
                ${ESP32_PORT_ARGS}
                monitor
            WORKING_DIRECTORY "${ESP32_FIRMWARE_DIR}"
            COMMENT "Opening ESP32 serial monitor"
            USES_TERMINAL
            VERBATIM
        )

        add_custom_target(esp32-flash-monitor
            COMMAND "${IDF_PY_EXECUTABLE}"
                ${ESP32_PORT_ARGS}
                flash monitor
            WORKING_DIRECTORY "${ESP32_FIRMWARE_DIR}"
            COMMENT "Flashing ESP32 and opening serial monitor"
            USES_TERMINAL
            VERBATIM
        )

        add_custom_target(esp32-erase-flash
            COMMAND "${IDF_PY_EXECUTABLE}"
                ${ESP32_PORT_ARGS}
                erase-flash
            WORKING_DIRECTORY "${ESP32_FIRMWARE_DIR}"
            COMMENT "Erasing ESP32 flash"
            USES_TERMINAL
            VERBATIM
        )

    else()
        message(WARNING
            "idf.py not found; ESP32 targets will not be available."
        )
    endif()
endif()

# ============================================================================
# Validation targets
# ============================================================================

if(BUILD_TESTING)
    add_custom_target(check
        COMMAND "${CMAKE_CTEST_COMMAND}"
            --test-dir "${CMAKE_BINARY_DIR}"
            --output-on-failure

        DEPENDS
            format-check
            test_hw_device
            test_hw_i2c
            test_hw_spi
            test_hw_uart

        COMMENT "Running formatting checks and unit tests"
        VERBATIM
    )

    add_custom_target(check-sanitized
        COMMAND "${CMAKE_COMMAND}" --preset host-sanitized

        COMMAND "${CMAKE_COMMAND}"
            --build
            --preset host-sanitized
            --target check

        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"

        COMMENT "Running tests with AddressSanitizer and UndefinedBehaviorSanitizer"
        VERBATIM
    )

    add_custom_target(check-all
        COMMENT "Running all project validation checks"
    )

    add_dependencies(check-all
        check
        check-sanitized
    )

    add_custom_target(clean-all
        COMMAND "${CMAKE_COMMAND}" --build
            "${CMAKE_BINARY_DIR}"
            --target clean

        COMMAND "${CMAKE_COMMAND}" -E remove_directory
            "${CMAKE_SOURCE_DIR}/build-sanitized"

        COMMENT "Cleaning all host build artifacts"
        VERBATIM
    )

    add_custom_target(rebuild
        COMMAND "${CMAKE_COMMAND}" --build
            "${CMAKE_BINARY_DIR}"
            --target clean

        COMMAND "${CMAKE_COMMAND}" --build
            "${CMAKE_BINARY_DIR}"
            --parallel

        COMMENT "Performing a clean rebuild"
        VERBATIM
    )
endif()

# ============================================================================
# Documentation
# ============================================================================

if(EMBEDDED_BUILD_DOCUMENTATION)
    find_package(Doxygen OPTIONAL_COMPONENTS dot)

    if(DOXYGEN_FOUND)
        set(PROJECT_README "${CMAKE_CURRENT_SOURCE_DIR}/README.md")

        set(DOXYGEN_PROJECT_NAME "${PROJECT_NAME}")
        set(DOXYGEN_PROJECT_NUMBER "${PROJECT_VERSION}")
        set(DOXYGEN_OPTIMIZE_OUTPUT_FOR_C YES)
        set(DOXYGEN_EXTRACT_ALL YES)
        set(DOXYGEN_EXTRACT_STATIC YES)
        set(DOXYGEN_RECURSIVE YES)
        set(DOXYGEN_FILE_PATTERNS *.c *.h *.md)
        set(DOXYGEN_USE_MDFILE_AS_MAINPAGE "${PROJECT_README}")
        set(DOXYGEN_GENERATE_LATEX NO)
        set(DOXYGEN_HAVE_DOT YES)
        set(DOXYGEN_CALL_GRAPH YES)
        set(DOXYGEN_CALLER_GRAPH YES)
        set(DOXYGEN_EXCLUDE_PATTERNS */test/* */tests/*)

        doxygen_add_docs(docs
            "${PROJECT_README}"
            "${CMAKE_CURRENT_SOURCE_DIR}/components"
            COMMENT "Generating HTML documentation for embedded_components"
        )
    endif()
endif()

