set(CMAKE_LEGACY_CYGWIN_WIN32 0)
cmake_minimum_required(VERSION 3.5)

add_subdirectory (Rus/Ross)

add_custom_target ( 
    ThesRosses
    DEPENDS ThesRoss
)
