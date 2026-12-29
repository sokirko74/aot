declare_cmake_min_version()

project(PmiAutomGen)

add_executable (PmiAutomGen main.cpp)

target_link_libraries(PmiAutomGen
    lemmatizer_base_lib
)
