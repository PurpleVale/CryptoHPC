##############################################
#              Project Setup                 #
##############################################
cmake_minimum_required(VERSION 3.28.0)
project(CryptoHPC LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Default to Debug on single-config generators (Linux Make/Ninja)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

option(CRYPTOHPC_BUILD_TESTS "Build unit tests" ON)
option(CRYPTOHPC_BUILD_GUI    "Build the GUI (skipped automatically if gtkmm-4.0 is missing)" ON)
option(CRYPTOHPC_SANITIZE     "Enable ASan + UBSan in Debug builds (Linux/macOS only)" ON)

# Shared compiler warnings and debug checks
add_library(cryptohpc_options INTERFACE)
if(MSVC)
    target_compile_options(cryptohpc_options INTERFACE /W4)
else()
    target_compile_options(cryptohpc_options INTERFACE -Wall -Wextra -Wpedantic)
    target_compile_definitions(cryptohpc_options INTERFACE
            $<$<CONFIG:Debug>:_GLIBCXX_ASSERTIONS>)

    if(CRYPTOHPC_SANITIZE AND NOT WIN32)
        target_compile_options(cryptohpc_options INTERFACE
                $<$<CONFIG:Debug>:-fsanitize=address,undefined>
                $<$<CONFIG:Debug>:-fno-omit-frame-pointer>)
        target_link_options(cryptohpc_options INTERFACE
                $<$<CONFIG:Debug>:-fsanitize=address,undefined>)
    endif()
endif()

add_subdirectory(src)

if(CRYPTOHPC_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()