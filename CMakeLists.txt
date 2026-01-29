cmake_minimum_required(VERSION 3.10)

project(wolverine
    VERSION 1.0.0.0
    DESCRIPTION "Radio monitoring and direction finding service"
    LANGUAGES C CXX)

set(CMAKE_C_STANDARD 17)
set(CMAKE_CXX_STANDARD 17)

set(CMAKE_SUPPRESS_REGENERATION true)

# set(CMAKE_SKIP_INSTALL_ALL_DEPENDENCY TRUE)
if(MSVC)
    add_definitions(-DUNICODE -D_UNICODE)

    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} /MP")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /MP")
    set(CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG} /MTd")
    set(CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS_RELEASE} /MT")
    set(CMAKE_C_FLAGS_MINSIZEREL "${CMAKE_C_FLAGS_MINSIZEREL} /MT")
    set(CMAKE_C_FLAGS_RELWITHDEBINFO "${CMAKE_C_FLAGS_RELWITHDEBINFO} /MT")
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} /MTd")
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} /MT")
    set(CMAKE_CXX_FLAGS_MINSIZEREL "${CMAKE_C_FLAGS_MINSIZEREL} /MT")
    set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "${CMAKE_C_FLAGS_RELWITHDEBINFO} /MT")
endif()

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_COMPILER_IS_GNUCC)
    # if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.12.0)
    # add_compile_definitions(-municode)
    # else()
    # add_definitions(-municode)
    # endif()
    add_compile_options(-fdiagnostics-color=always)

    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -MMD -MT")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -MMD -MT")
    set(CMAKE_C_VISIBILITY_PRESET hidden)
    set(CMAKE_CXX_VISIBILITY_PRESET hidden)

    if(${CMAKE_BUILD_TYPE} STREQUAL "Debug")
        # set(CMAKE_C_FLAGS_DEBUG "$ENV{CFLAGS} -O0 -ffast-math -Wall -g -ggdb")
        set(CMAKE_CXX_FLAGS_DEBUG "$ENV{CXXFLAGS} -O0 -ffast-math -Wall -g -ggdb")
    else()
        # set(CMAKE_C_FLAGS_RELEASE "$ENV{CFLAGS} -O3 -ffast-math -Wall")
        set(CMAKE_CXX_FLAGS_RELEASE "$ENV{CXXFLAGS} -O3 -ffast-math -Wall")
    endif()
endif()

option(PULL_GIT_REPO "Update third party repos" ON)

# SDR_STRATEGY can be Z702BX, Z702DX, Z501BX, Z502AX
option(SDR_STRATEGY "Which SDR strategy to use" Z702BX)

add_subdirectory(src)
