set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

find_program(ARM_NONE_EABI_GCC arm-none-eabi-gcc REQUIRED)
find_program(ARM_NONE_EABI_AR arm-none-eabi-ar REQUIRED)
find_program(ARM_NONE_EABI_RANLIB arm-none-eabi-ranlib REQUIRED)

set(CMAKE_C_COMPILER "${ARM_NONE_EABI_GCC}")
set(CMAKE_AR "${ARM_NONE_EABI_AR}")
set(CMAKE_RANLIB "${ARM_NONE_EABI_RANLIB}")

set(CMAKE_C_FLAGS_INIT "-mcpu=cortex-m4 -mthumb")
