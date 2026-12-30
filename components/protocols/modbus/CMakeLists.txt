idf_component_register(
    SRCS
        "src/modbus_rtu.c"
        "src/modbus_master.c"

    INCLUDE_DIRS
        "include"

    REQUIRES
        rs485
        hw_interface
)
