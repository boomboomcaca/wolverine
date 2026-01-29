# Specify the target system and processor
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)

file(TO_CMAKE_PATH $ENV{ARM-GNU-TOOLCHAIN} TOOLCHAIN_DIR_PREFIX)

if(NOT TOOLCHAIN_DIR_PREFIX)
    message(FATAL_ERROR "Please set ARM-GNU-TOOLCHAIN environment variable to the path of the ARM GNU toolchain")
endif()

# Set the cross-compiler and linker commands
set(CMAKE_C_COMPILER ${TOOLCHAIN_DIR_PREFIX}/aarch64-none-linux-gnu/bin/aarch64-none-linux-gnu-gcc.exe)
set(CMAKE_CXX_COMPILER ${TOOLCHAIN_DIR_PREFIX}/aarch64-none-linux-gnu/bin/aarch64-none-linux-gnu-g++.exe)
set(CMAKE_LINKER ${TOOLCHAIN_DIR_PREFIX}/aarch64-none-linux-gnu/bin/aarch64-none-linux-gnu-ld.exe)

# Set the root directory of the cross-compiling environment
set(CMAKE_FIND_ROOT_PATH ${TOOLCHAIN_DIR_PREFIX}/aarch64-none-linux-gnu/aarch64-none-linux-gnu/libc)

# Specify the architecture-specific flags
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -march=armv8-a -mtune=cortex-a57 -mabi=lp64")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -march=armv8-a -mtune=cortex-a57 -mabi=lp64")

# Remove debug info when building executable
# set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -s")

# Set the path to the system header files
set(CMAKE_SYSROOT ${TOOLCHAIN_DIR_PREFIX}/aarch64-none-linux-gnu/aarch64-none-linux-gnu/libc)
include_directories(${CMAKE_SYSROOT}/usr/include)
