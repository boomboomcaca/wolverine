# Specify the target system and processor
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)

# Set the cross-compiler and linker commands
set(CMAKE_C_COMPILER /opt/arm-gnu-toolchain/aarch64-none-linux-gnu/bin/aarch64-none-linux-gnu-gcc)
set(CMAKE_CXX_COMPILER /opt/arm-gnu-toolchain/aarch64-none-linux-gnu/bin/aarch64-none-linux-gnu-g++)
set(CMAKE_LINKER /opt/arm-gnu-toolchain/aarch64-none-linux-gnu/bin/aarch64-none-linux-gnu-ld)

# Specify the architecture-specific flags
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -march=armv8-a -mtune=cortex-a57 -mabi=lp64")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -march=armv8-a -mtune=cortex-a57 -mabi=lp64")

# Remove debug info when building executable
# set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -s")

# set(CMAKE_SYSROOT /usr/aarch64-linux-gnueabihf)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
