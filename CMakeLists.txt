cmake_minimum_required(VERSION 3.22)

project(OsiTicTacToe
    VERSION 1.0.0
    DESCRIPTION "Online tic-tac-toe built with Qt 6"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS Debug Release RelWithDebInfo MinSizeRel)
endif()

# All executables live in <build>/bin, libraries in <build>/lib
# (on Windows the DLL must sit next to the .exe).
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
if(WIN32)
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
else()
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
endif()
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

if(MSVC)
    add_compile_options(/utf-8 /W3)
else()
    add_compile_options(-Wall -Wextra)
endif()

find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Widgets Network Test)
qt_standard_project_setup()

include(GNUInstallDirs)
if(APPLE)
    set(CMAKE_INSTALL_RPATH "@loader_path/../${CMAKE_INSTALL_LIBDIR}")
elseif(UNIX)
    set(CMAKE_INSTALL_RPATH "$ORIGIN/../${CMAKE_INSTALL_LIBDIR}")
endif()

add_subdirectory(src/core)
add_subdirectory(src/server)
add_subdirectory(src/client)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

install(TARGETS tttclient tttserver
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(TARGETS tttcore
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})

if(WIN32)
    # Copy the Qt runtime next to the installed executables.
    qt_generate_deploy_app_script(TARGET tttclient OUTPUT_SCRIPT TTT_DEPLOY_CLIENT
        NO_UNSUPPORTED_PLATFORM_ERROR)
    install(SCRIPT ${TTT_DEPLOY_CLIENT})

    qt_generate_deploy_app_script(TARGET tttserver OUTPUT_SCRIPT TTT_DEPLOY_SERVER
        NO_UNSUPPORTED_PLATFORM_ERROR)
    install(SCRIPT ${TTT_DEPLOY_SERVER})

    # Convenience target for running the apps straight from the build tree:
    #   cmake --build build --target deploy
    get_target_property(_qt_qmake Qt6::qmake IMPORTED_LOCATION)
    get_filename_component(_qt_bin_dir "${_qt_qmake}" DIRECTORY)
    find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${_qt_bin_dir}" NO_CACHE)
    if(WINDEPLOYQT_EXECUTABLE)
        add_custom_target(deploy
            COMMAND "${WINDEPLOYQT_EXECUTABLE}" --no-translations --no-opengl-sw
                    "$<TARGET_FILE:tttclient>"
            COMMAND "${WINDEPLOYQT_EXECUTABLE}" --no-translations
                    "$<TARGET_FILE:tttserver>"
            DEPENDS tttclient tttserver
            COMMENT "Copying Qt runtime next to the executables")
    endif()
endif()
