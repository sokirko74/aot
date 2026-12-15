declare_cmake_min_version()

project(aot_ru_daemon)

# the http daemon of aot.ru: morphology, bigrams, syntax, semantics and translation in one process
add_executable (aot_ru_daemon
        JVisualSynAnParamBuilder.cpp
        Main.cpp
        AotRuDaemon.cpp
        ../../common/http_server.cpp
)

target_link_libraries(aot_ru_daemon
    SynanLib
    SemanLib
    Threads::Threads
    BigramsLib
)

message ("install to " ${INSTALL_BIN_FOLDER})
install (TARGETS aot_ru_daemon
        RUNTIME DESTINATION ${INSTALL_BIN_FOLDER})
