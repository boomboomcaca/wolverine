# Specify the target system and processor
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR arm)

file(TO_CMAKE_PATH $ENV{ARM-GNU-TOOLCHAIN} TOOLCHAIN_DIR_PREFIX)

if(NOT TOOLCHAIN_DIR_PREFIX)
    message(FATAL_ERROR "Please set ARM-GNU-TOOLCHAIN environment variable to the path of the ARM GNU toolchain")
endif()

# Set the cross-compiler and linker commands
set(CMAKE_C_COMPILER ${TOOLCHAIN_DIR_PREFIX}/arm-none-linux-gnueabihf/bin/arm-none-linux-gnueabihf-gcc.exe)
set(CMAKE_CXX_COMPILER ${TOOLCHAIN_DIR_PREFIX}/arm-none-linux-gnueabihf/bin/arm-none-linux-gnueabihf-g++.exe)
set(CMAKE_LINKER ${TOOLCHAIN_DIR_PREFIX}/arm-none-linux-gnueabihf/bin/arm-none-linux-gnueabihf-ld.exe)

# Set the root directory of the cross-compiling environment
set(CMAKE_FIND_ROOT_PATH ${TOOLCHAIN_DIR_PREFIX}/arm-none-linux-gnueabihf/arm-none-linux-gnueabihf/libc)

# Specify the architecture-specific flags
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -march=armv7-a -mfpu=neon-vfpv4 -mfloat-abi=hard")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -march=armv7-a -mfpu=neon-vfpv4 -mfloat-abi=hard")

# Remove debug info when building executable
# set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -s")

# Set the path to the system header files
set(CMAKE_SYSROOT ${TOOLCHAIN_DIR_PREFIX}/arm-none-linux-gnueabihf/arm-none-linux-gnueabihf/libc)
include_directories(${CMAKE_SYSROOT}/usr/include)
