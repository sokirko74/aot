cmake_minimum_required(VERSION 3.16)

project(aot)

set(CMAKE_LEGACY_CYGWIN_WIN32 0)

macro (declare_cmake_min_version)
    cmake_minimum_required(VERSION 3.16)
endmacro(declare_cmake_min_version)

# the build type: Release (-O3 -DNDEBUG) by default; -DCMAKE_BUILD_TYPE=Debug (-O0 -g -D_DEBUG) or
# -DCMAKE_BUILD_TYPE=RelWithDebInfo (-O2 -g -DNDEBUG, for perf)
if (NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Release, Debug or RelWithDebInfo" FORCE)
endif()
message ("build type: " ${CMAKE_BUILD_TYPE})

set(BUILD_DICTS 1)  # build dicts by default, disable it in CMakeLists.my if you want
set(BUILD_HTTP_SERVERS 0) # do not build http-servers by default  (aot_ru_daemon; cpp-httplib is in nlp_base/contrib/httplib)
set(DICTS_FOLDER  ${PROJECT_SOURCE_DIR}/Dicts )

if (EXISTS  ${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.my)
    message ("use " ${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.my)
    include (${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.my)
endif()


set (RML $ENV{RML})
#set (INSTALL_BIN_FOLDER $ENV{RML}/Bin)
#set (RML ${CMAKE_CURRENT_SOURCE_DIR})
message ("RML=" ${RML})


set (INSTALL_BIN_FOLDER /Bin) # not "Bin", but "/Bin"

if (NOT RML)
    message (FATAL_ERROR "environment variable RML is not set")
endif (NOT RML)
message ("use environment variable RML = " ${RML} )

macro (ConvertStructDict name)
    add_custom_target(
        ${name}
        SOURCES ${PROJECT_SOURCE_DIR}/units.bin
        WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
    )

    add_custom_command(
        OUTPUT ${PROJECT_SOURCE_DIR}/units.bin ${PROJECT_SOURCE_DIR}/cortege.bin ${PROJECT_SOURCE_DIR}/comments.bin
        COMMAND StructDictLoader --action from_txt --input-file ross.txt  --output-ross-folder .
        DEPENDS StructDictLoader ross.txt fields.json domains.json
        COMMENT "Convert StructDict for ${name} to the binary format"
        WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
        VERBATIM
    )

endmacro(ConvertStructDict)

enable_testing()

add_subdirectory (Source)

if (BUILD_DICTS)
    message ("build dicts...")
    add_subdirectory (Dicts)
    add_subdirectory (Thes)
endif()


