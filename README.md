# Wolverine

无线电监测测向设备端控制软件，开发代号：Wolverine（金刚狼），隶属于无线电管理平台与应用软件项目（开发代号：X-Men）的子项目。涉及射频中频的控制，IQ采样，控制协议与数据协议封装，测向算法和通用解调解码算法实现，以及远程服务集成等应用。

## 前提条件

> 编译脚本适用于**Windows**和**Linux**，且工程构建使用**cmake**，因此，需要先在开发主机上安装符合操作系统要求的cmake，软件版本大于等于 v3.10。

> Windows环境下编译本地可执行文件，需要先安装MSVC编译器（cl.exe），推荐安装Visual Studio 2022。

> Winodws环境下交叉编译Linux arm/aarch64可执行文件，需要先安装相应的交叉编译工具，将设置交叉编译主目录为**ARM-GNU-TOOLCHAIN**系统环境变量。

> Linux环境下编译本地可执行文件，需要先安装gcc编译器，并安装相应的32位编译库，便于在64位系统和编译器环境下生成32位可执行文件。

> Linux环境下交叉编译Linux arm/aarch64可执行文件，需林先安装相庆的交叉编译工具。

## 编译脚本

### build_win_x86

> [build_win_x86.bat](build_win_x86.bat) 适用于Windows环境下32位可执行文件的编译，依赖MSVC编译器，当前脚本使用Visual Studio 2022包含的编译工具。

### build_win_x86_64

> [build_win_x86_64.bat](build_win_x86_64.bat) 适用于Windows环境下64位可执行文件的编译，依赖MSVC编译器，当前脚本使用Visual Studio 2022包含的编译工具。

### build_win_arm

> [build_win_arm.bat](build_win_arm.bat) 适用于Windows环境下Linux-arm的32位可执行文件交叉编译，依赖Windows环境下的32位GNU交叉编译[工具链](#win_x86_64-linux_arm)。

### build_win_aarch64

> [build_win_aarch64.bat](build_win_aarch64.bat) 适用于Windows环境下Linux-aarch64的64位可执行文件交叉编译，依赖Windows环境下的64位GNU交叉编译[工具链](#win_x86_64-linux_aarch64)。

### build_linux_x86

> [build_linux_x86.sh](build_linux_x86.sh) 适用于Linux环境下32位可执行文件的编译，依赖GNU/GCC编译器，64位编译器需要安装多架构编译组件以及32位选项“**-m32**”。

### build_linux_x86_64

> [build_linux_x86_64.sh](build_linux_x86_64.sh) 适用于Linux环境下64位可执行文件的编译，依赖GNU/GCC编译器。

### build_linux_arm

> [build_linux_arm.sh](build_linux_arm.sh) 适用于Linux环境下Linux-arm的32位可执行文件交叉编译，依赖Linux环境下的32位GNU交叉编译[工具链](#linux_x86_64-linux_arm)。

### build_linux_aarch64

> [build_linux_aarch64.sh](build_linux_aarch64.sh) 适用于Linux环境下Linux-aarch64的64位可执行文件交叉编译，依赖Linux环境下的64位GNU交叉编译[工具链](#linux_x86_64-linux_arm)。

## 工具链

### win_x86_64-linux_arm

> [win_x86_64-linux_arm.cmake](toolchain/win_x86_64-linux_arm.cmake) 适用于Windows环境下的linux_arm交叉编译cmake工具链，需要提前设置工具链目录环境变量**ARM-GNU-TOOLCHAIN**。

### win_x86_64-linux_aarch64

> [win_x86_64-linux_aarch64.cmake](toolchain/win_x86_64-linux_aarch64.cmake) 适用于Windows环境下的linux_aarch64交叉编译cmake工具链，需要提前设置工具链目录环境变量**ARM-GNU-TOOLCHAIN**。

### linux_x86_64-linux_arm

> [linux_x86_64-linux_arm.cmake](toolchain/linux_x86_64-linux_arm.cmake) 适用于linux环境的linux_arm交叉编译cmake工具链。

### linux_x86_64-linux_aarch64

> [linux_x86_64-linux_aarch64.cmake](toolchain/linux_x86_64-linux_aarch64.cmake) 适用于linux环境的linux_aarch64交叉编译cmake工具链。
