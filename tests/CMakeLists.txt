include(CTest)

function(ttt_add_test name)
    add_executable(${name} ${ARGN})
    target_link_libraries(${name} PRIVATE Qt6::Test tttserverlib)
    add_test(NAME ${name} COMMAND ${name})

    if(WIN32)
        # Make Qt DLLs visible to the test executable even when the build tree
        # is not inside the Qt Creator environment.
        get_target_property(_qt_qmake Qt6::qmake IMPORTED_LOCATION)
        get_filename_component(_qt_bin_dir "${_qt_qmake}" DIRECTORY)
        set_tests_properties(${name} PROPERTIES
            ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${_qt_bin_dir}")
    endif()
endfunction()

ttt_add_test(tst_board test_board.cpp)
ttt_add_test(tst_gamesession test_gamesession.cpp)
ttt_add_test(tst_protocol test_protocol.cpp)
ttt_add_test(tst_config test_config.cpp)
ttt_add_test(tst_server test_server.cpp)
