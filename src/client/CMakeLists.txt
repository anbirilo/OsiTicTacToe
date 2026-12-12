qt_add_executable(tttclient WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.h
    mainwindow.cpp
    boardwidget.h
    boardwidget.cpp
    networkclient.h
    networkclient.cpp
    theme.h
    theme.cpp
)

set_target_properties(tttclient PROPERTIES
    MACOSX_BUNDLE_BUNDLE_NAME "OsiTicTacToe"
    MACOSX_BUNDLE_GUI_IDENTIFIER "com.osi.tictactoe"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
)

if(WIN32)
    target_sources(tttclient PRIVATE client.rc)
endif()

target_link_libraries(tttclient PRIVATE Qt6::Widgets Qt6::Network tttcore tttserverlib)
