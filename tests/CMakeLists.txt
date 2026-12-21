include(FetchContent)

find_package(GTest QUIET)
if(NOT GTest_FOUND)
    message(STATUS "GoogleTest not found on the system: fetching it")
    FetchContent_Declare(
            googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)  # MSVC only
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
endif()

include(GoogleTest)

function(cryptohpc_add_test name)
    add_executable(${name} ${ARGN})
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(${name} PRIVATE
            cryptohpc_core cryptohpc_options GTest::gtest_main)
    gtest_discover_tests(${name} DISCOVERY_MODE PRE_TEST)
endfunction()

# Tests
cryptohpc_add_test(test_CryptoInt test_cryptoint_basic.cpp test_cryptoint_compare.cpp test_cryptoint_add.cpp test_cryptoint_sub.cpp)
cryptohpc_add_test(test_KeyManagers test_KeyManagers.cpp)
cryptohpc_add_test(test_Ciphers test_Ciphers.cpp)