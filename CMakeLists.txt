cmake_minimum_required(VERSION 3.16)
project(vpld_production_line C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra -pedantic)
endif()

set(VPLD_INCLUDES ${CMAKE_SOURCE_DIR}/include)

set(VPLD_LIB_SOURCES
    src/hal/hal_gpio.c
    src/hal/hal_timer.c
    src/drivers/drv_device.c
    src/drivers/drv_conveyor.c
    src/drivers/drv_sensor.c
    src/drivers/drv_actuator.c
    src/core/pl_system.c
    src/core/io_dispatch.c
    src/core/line_controller.c
    src/protocol/modbus_slave.c
)

add_library(vpld STATIC ${VPLD_LIB_SOURCES})
target_include_directories(vpld PUBLIC ${VPLD_INCLUDES})

add_executable(vpld_demo src/app/main.c src/app/pl_console.c)
target_link_libraries(vpld_demo PRIVATE vpld)

if(MSVC)
    target_link_options(vpld_demo PRIVATE
        "/MANIFESTINPUT:${CMAKE_SOURCE_DIR}/src/app/vpld_demo.manifest")
endif()

install(TARGETS vpld_demo RUNTIME DESTINATION bin)
