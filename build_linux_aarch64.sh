#!/usr/bin/env bash

if [ "$#" -lt 2 ]; then
    echo "Usage: $(basename "$0") [z702bx|z702dx] [on|off])"
    exit 1
fi

valid_sdr_strategies=("Z702BX" "Z702DX")
valid_git_pull_options=("ON" "OFF")

sdr_strategy=""
git_pull_switch=""

# Convert the arguments to uppercase
arg1="${1^^}"
arg2="${2^^}"

# Check if the first argument is a valid SDR strategy
if [[ " ${valid_sdr_strategies[@]} " =~ " ${arg1} " ]]; then
    sdr_strategy=$arg1
else
    echo "Invalid SDR strategy: $1. Expected 'Z702BX' or 'Z702DX'"
    exit 1
fi

# Check if the second argument is a valid git pull option
if [[ " ${valid_git_pull_options[@]} " =~ " ${arg2} " ]]; then
    if [ "${arg2}" == "ON" ]; then
        git_pull_switch="ON"
    else
        git_pull_switch="OFF"
    fi
else
    echo "Invalid git pull option: $2. Expected 'ON' or 'OFF'"
    exit 1
fi

echo Configuring ...
cmake -G "Ninja" --toolchain toolchain/linux_x86_64-linux_aarch64.cmake -S . -DSDR_STRATEGY=${sdr_strategy} -DPULL_GIT_REPO=${git_pull_switch} -B build/linux_aarch64-linux_cc -DCMAKE_BUILD_TYPE=Release

echo Building ...
cmake --build build/linux_aarch64-linux_cc --clean-first

echo Installing ...
cmake --install build/linux_aarch64-linux_cc --prefix install/linux_aarch64-linux_cc

echo Done