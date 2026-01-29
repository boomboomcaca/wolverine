cmake_policy(SET CMP0057 NEW)

find_package(Git REQUIRED)

if(NOT Git_FOUND)
    message(WARNING "Git not found!")
else()
    message(STATUS "Git found: ${GIT_EXECUTABLE}")

    if(PULL_GIT_REPO)
        if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/lib/argparse")
            execute_process(
                COMMAND ${GIT_EXECUTABLE} clone https://github.com/p-ranav/argparse.git
                WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/lib"
            )
        else()
            execute_process(
                COMMAND ${GIT_EXECUTABLE} pull
                WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/lib/argparse"
            )
        endif()

        if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/lib/json")
            execute_process(
                COMMAND ${GIT_EXECUTABLE} clone https://github.com/nlohmann/json.git
                WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/lib")
        else()
            execute_process(
                COMMAND ${GIT_EXECUTABLE} pull
                WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/lib/json/")
        endif()

        if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/lib/music/")
            execute_process(
                COMMAND ${GIT_EXECUTABLE} clone git@gitlab.aleph.com:sw-dev-algorithm/music.git
                WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/lib")
        else()
            execute_process(
                COMMAND ${GIT_EXECUTABLE} pull
                WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/lib/music")
        endif()

        if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/lib/stduuid")
            execute_process(
                COMMAND ${GIT_EXECUTABLE} clone https://github.com/mariusbancila/stduuid.git
                WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/lib"
            )
        else()
            execute_process(
                COMMAND ${GIT_EXECUTABLE} pull
                WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/lib/stduuid"
            )
        endif()
    endif()

    execute_process(
        COMMAND ${GIT_EXECUTABLE} describe --abbrev=8 --dirty --always --tags
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        OUTPUT_VARIABLE GIT_COMMIT_ID
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )
    add_compile_definitions(GIT_COMMIT_ID="${GIT_COMMIT_ID}")
endif()

add_compile_definitions("${SDR_STRATEGY}")

if(MSVC)
    add_compile_options(/wd4819 /wd4200)
endif()

# #######################################
# The third-party libraries with cmake building system generators
# #######################################

# argparse
set(ARGPARSE_BUILD_TESTS OFF CACHE INTERNAL "")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/lib/argparse")

# nlohmann_json
set(JSON_BuildTests OFF CACHE INTERNAL "")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/lib/json")

# music
set(BUILD_SHARED_LIBS OFF CACHE INTERNAL "")
set(BUILD_STATIC_LIBS OFF CACHE INTERNAL "")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/lib/music")

# stduuid
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/lib/stduuid")

# #######################################
# The third-part libraries with source code in-place building configuration.
# #######################################
# TODO:

# The first level sub-directories of the current directory to be ignored.
set(ignored_dirs "lib" "test" "pkg")

function(list_sub_dirs_recursive current_dir sub_dirs)
    file(GLOB children RELATIVE ${current_dir} ${current_dir}/*)

    set(dir_list "")

    foreach(child ${children})
        if(IS_DIRECTORY ${current_dir}/${child})
            if(${child} IN_LIST ignored_dirs)
                continue()
            endif()

            list(APPEND dir_list ${child})
            list_sub_dirs_recursive(${current_dir}/${child} child_sub_dirs)

            foreach(child_sub_dir ${child_sub_dirs})
                list(APPEND dir_list ${child}/${child_sub_dir})
            endforeach()
        endif()
    endforeach()

    set(${sub_dirs} ${dir_list} PARENT_SCOPE)
endfunction()

list_sub_dirs_recursive("${CMAKE_CURRENT_SOURCE_DIR}" sub_dirs)

foreach(dir ${sub_dirs})
    aux_source_directory(${dir} dir_src)
    list(APPEND sub_dirs_src ${dir_src})
    set(dir_src "")
endforeach()

aux_source_directory(. root_src)

add_executable(${PROJECT_NAME} ${sub_dirs_src} ${root_src})

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_COMPILER_IS_GNUCC)
    # Strip the executable in release mode
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -s")
    endif()
endif()

# Application level main includepath
target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# The third-party package path
target_include_directories("${PROJECT_NAME}" PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/pkg/include")

# The third-party libraries linked to the current executable
target_link_libraries(${PROJECT_NAME} PRIVATE nlohmann_json)
target_link_libraries(${PROJECT_NAME} PRIVATE stduuid)
target_link_libraries(${PROJECT_NAME} PRIVATE argparse::argparse)
target_link_libraries(${PROJECT_NAME} PRIVATE music_object)

if(${SDR_STRATEGY} STREQUAL "Z702BX")
    find_library(Z702BX_Library zxsdr_702bx HINTS "${CMAKE_CURRENT_SOURCE_DIR}/pkg/lib/z702bx")

    if(Z702BX_Library)
        if(CMAKE_C_COMPILER_ID MATCHES "GNU" AND CMAKE_CXX_COMPILER_ID MATCHES "GNU" AND CMAKE_SYSTEM_PROCESSOR MATCHES "arm")
            target_link_libraries(${PROJECT_NAME} PRIVATE "${Z702BX_Library}")
        else()
            message(WARNING "zxsdr_702bx found with uncompitable format to the current compiling environment")
        endif()
    else()
        message(FATAL_ERROR "zxsdr_702bx not found")
    endif()
elseif(${SDR_STRATEGY} STREQUAL "Z702DX")
    find_library(Z702DX_Library zxsdr_702dx HINTS "${CMAKE_CURRENT_SOURCE_DIR}/pkg/lib/z702dx")

    if(Z702DX_Library)
        if(CMAKE_C_COMPILER_ID MATCHES "GNU" AND CMAKE_CXX_COMPILER_ID MATCHES "GNU" AND CMAKE_SYSTEM_PROCESSOR MATCHES "arm")
            target_link_libraries(${PROJECT_NAME} PRIVATE "${Z702DX_Library}")
        else()
            message(WARNING "zxsdr_702dx found with uncompitable format to the current compiling environment")
        endif()
    else()
        message(FATAL_ERROR "zxsdr_702dx not found")
    endif()
elseif(${SDR_STRATEGY} STREQUAL "Z501BX")
    # MINGW does not support "#pragma comment" declaration while MSVC may use a library with wrong bit-width format
    # So in this CMakeLists.txt, we use the "find_library" command to find the library and link it to the current executable when the compiler is GNU
    # And we use the "#pragma comment" declaration in specific code to link the library when the compiler is MSVC
    if(CMAKE_C_COMPILER_ID MATCHES "GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "GNU")
        find_library(WS2_32_LIBRARY NAMES ws2_32)

        if(WS2_32_LIBRARY)
            target_link_libraries(${PROJECT_NAME} PRIVATE ${WS2_32_LIBRARY})
        else()
            message(FATAL_ERROR "ws2_32 library not found")
        endif()
    endif()

    if(CMAKE_SIZEOF_VOID_P EQUAL 8)
        find_library(Z501BX_Library PCIEApi HINTS "${CMAKE_CURRENT_SOURCE_DIR}/pkg/lib/z501bx/x64")
    else()
        find_library(Z501BX_Library PCIEApi HINTS "${CMAKE_CURRENT_SOURCE_DIR}/pkg/lib/z501bx/x86")
    endif()

    if(Z501BX_Library)
        target_link_libraries(${PROJECT_NAME} PRIVATE "${Z501BX_Library}")
    else()
        message(FATAL_ERROR "PCIEApi for Z501BX not found")
    endif()
elseif(${SDR_STRATEGY} STREQUAL "Z502AX")
    # MINGW does not support "#pragma comment" declaration while MSVC may use a library with wrong bit-width format
    # So in this CMakeLists.txt, we use the "find_library" command to find the library and link it to the current executable when the compiler is GNU
    # And we use the "#pragma comment" declaration in specific code to link the library when the compiler is MSVC
    if(CMAKE_C_COMPILER_ID MATCHES "GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "GNU")
        find_library(WS2_32_LIBRARY NAMES ws2_32)

        if(WS2_32_LIBRARY)
            target_link_libraries(${PROJECT_NAME} PRIVATE ${WS2_32_LIBRARY})
        else()
            message(FATAL_ERROR "ws2_32 library not found")
        endif()
    endif()

    if(CMAKE_SIZEOF_VOID_P EQUAL 8)
        find_library(Z502AX_Library PCIEApi HINTS "${CMAKE_CURRENT_SOURCE_DIR}/pkg/lib/z502ax/x64")
    else()
        find_library(Z502AX_Library PCIEApi HINTS "${CMAKE_CURRENT_SOURCE_DIR}/pkg/lib/z502ax/x86")
    endif()

    if(Z502AX_Library)
        target_link_libraries(${PROJECT_NAME} PRIVATE "${Z502AX_Library}")
    else()
        message(FATAL_ERROR "PCIEApi for Z502AX not found")
    endif()
endif()

if(${CMAKE_SYSTEM_NAME} STREQUAL "Linux")
    if(${CMAKE_SYSTEM_NAME} STREQUAL ${CMAKE_HOST_SYSTEM_NAME})
        set_target_properties(${PROJECT_NAME} PROPERTIES INSTALL_RPATH "${CMAKE_INSTALL_PREFIX}/lib:$ORIGIN:$ORIGIN/../lib")
    else()
        set_target_properties(${PROJECT_NAME} PROPERTIES INSTALL_RPATH "$ORIGIN:$ORIGIN/../lib")
    endif()
elseif(${CMAKE_SYSTEM_NAME} STREQUAL "Darwin")
    if(${CMAKE_SYSTEM_NAME} STREQUAL ${CMAKE_HOST_SYSTEM_NAME})
        set_target_properties(${PROJECT_NAME} PROPERTIES INSTALL_RPATH "${CMAKE_INSTALL_PREFIX}/lib:@loader_path:@loader_path/../lib")
    else()
        set_target_properties(${PROJECT_NAME} PROPERTIES INSTALL_RPATH "@loader_path:@loader_path/../lib")
    endif()
endif()

if(Z702BX_Library)
    install(FILES ${Z702BX_Library} DESTINATION lib)
    install(FILES ${Z702BX_Library} DESTINATION bin)
endif()

if(Z702DX_Library)
    install(FILES ${Z702DX_Library} DESTINATION lib)
    install(FILES ${Z702DX_Library} DESTINATION bin)
endif()

if(Z501BX_Library)
    string(REPLACE ".lib" ".dll" Z501BXLibrary_DLL ${Z501BX_Library})
    install(FILES "${Z501BXLibrary_DLL}" DESTINATION bin)
endif()

if(Z502AX_Library)
    string(REPLACE ".lib" ".dll" Z502AXLibrary_DLL ${Z502AX_Library})
    install(FILES "${Z502AXLibrary_DLL}" DESTINATION bin)
endif()

install(TARGETS ${PROJECT_NAME} DESTINATION bin)