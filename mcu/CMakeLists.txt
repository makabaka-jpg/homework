cmake_minimum_required(VERSION 3.20)

project(s800_mcu LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(S800_APP_SOURCES
    src/main.c
    RTE/Device/TM4C1294NCPDT/system_TM4C129.c
)

set(S800_APP_HEADERS
    Inc/app_config.h
    Inc/s800_hw.h
    RTE/_Target_1/RTE_Components.h
)

add_library(s800_mcu_compile_check STATIC
    ${S800_APP_SOURCES}
    ${S800_APP_HEADERS}
)

target_include_directories(s800_mcu_compile_check
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Inc
        ${CMAKE_CURRENT_SOURCE_DIR}/Driverlib
        ${CMAKE_CURRENT_SOURCE_DIR}/RTE/_Target_1
        ${CMAKE_CURRENT_SOURCE_DIR}/cmake/stubs
)

target_compile_definitions(s800_mcu_compile_check
    PRIVATE
        PART_TM4C1294NCPDT
)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(s800_mcu_compile_check
        PRIVATE
            -Wall
            -Wextra
            -Wno-unused-parameter
    )
endif()

set_target_properties(s800_mcu_compile_check PROPERTIES
    OUTPUT_NAME s800_mcu_compile_check
)

add_custom_target(s800_mcu_project_files SOURCES
    ${S800_APP_SOURCES}
    ${S800_APP_HEADERS}
    RTE/Device/TM4C1294NCPDT/startup_TM4C129.s
    s800_mcu.uvprojx
    s800_mcu.uvoptx
    CMakePresets.json
    README.md
)
