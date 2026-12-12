qt_add_library(tttserverlib STATIC
    game_server.h
    game_server.cpp
)

target_include_directories(tttserverlib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(tttserverlib PUBLIC tttcore Qt6::Network)

qt_add_executable(tttserver
    main.cpp
)

target_link_libraries(tttserver PRIVATE tttserverlib)
