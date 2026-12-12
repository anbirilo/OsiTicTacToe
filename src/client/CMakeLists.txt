qt_add_executable(tttclient WIN32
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

target_link_libraries(tttclient PRIVATE Qt6::Widgets Qt6::Network tttcore tttserverlib)
