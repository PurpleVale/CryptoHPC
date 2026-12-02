# If gtkmm-4.0 cannot be found the target is simply skipped, so the library, the demo and the tests still build
# everywhere.
find_package(PkgConfig QUIET)
if(NOT PkgConfig_FOUND)
    message(WARNING "pkg-config not found: skipping the GUI")
    return()
endif()

pkg_check_modules(GTKMM IMPORTED_TARGET gtkmm-4.0)
if(NOT GTKMM_FOUND)
    message(WARNING "gtkmm-4.0 not found: skipping the GUI") #TODO we can specify a section in the readme to deal with it in Window
    return()
endif()

add_executable(cryptohpc_gui gui.cpp)
target_link_libraries(cryptohpc_gui PRIVATE PkgConfig::GTKMM cryptohpc_core cryptohpc_options)

# gui.cpp loads "assets/cryptohpc.ui" relative to the working directory
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/../../assets)
    add_custom_command(TARGET cryptohpc_gui POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/../../assets
            $<TARGET_FILE_DIR:cryptohpc_gui>/assets)
endif()