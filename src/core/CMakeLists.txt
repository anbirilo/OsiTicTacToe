qt_add_library(tttcore SHARED
    include/ttt/version.h
    include/ttt/board.h
    include/ttt/game_session.h
    include/ttt/protocol.h
    include/ttt/config.h
    src/board.cpp
    src/game_session.cpp
    src/protocol.cpp
    src/config.cpp
)

target_include_directories(tttcore PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)

target_link_libraries(tttcore PUBLIC Qt6::Core)

set_target_properties(tttcore PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
    WINDOWS_EXPORT_ALL_SYMBOLS ON)

install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
