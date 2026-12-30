# components/hw_device/CMakeLists.txt
if(COMMAND idf_component_register)

    # ESP-IDF build
    idf_component_register(
        SRCS
            "src/hw_device.c"

        INCLUDE_DIRS
            "include"

        PRIV_INCLUDE_DIRS
            "src"
    )

else()

    # Standalone host build
    add_library(hw_device STATIC
        "src/hw_device.c"
    )

    target_include_directories(hw_device
        PUBLIC
            "include"

        PRIVATE
            "src"
    )

    target_link_libraries(hw_device
        PRIVATE
            embedded_build_options
            embedded_sanitizers
    )

endif()
