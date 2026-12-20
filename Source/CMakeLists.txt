project(aot_cpp_sources)

set(CMAKE_LEGACY_CYGWIN_WIN32 0)
declare_cmake_min_version()

include_directories("${CMAKE_CURRENT_SOURCE_DIR}")

set (CMAKE_CXX_STANDARD 17)

# The neural tagger of MAPost (ONNX Runtime, a shared library: the executables are dynamic) is RML_NEURAL_TAGGER_RU of
# Bin/rml.ini (Dicts/NeuralTagger, the model v4 int8 of the corpus nkrya2005); the references of the Russian synan and
# seman tests are made with it

IF (WIN32)
    # download from https://sourceforge.net/projects/winflexbison/?source=typ_redirect
    SET (WIN_FLEX_FOLDER ${RML}/external/winflex)
    SET (FLEX_TOOL ${WIN_FLEX_FOLDER}/win_flex) 
    SET (BISON_TOOL ${WIN_FLEX_FOLDER}/win_bison) 
    add_compile_options("$<$<C_COMPILER_ID:MSVC>:/utf-8>")
    add_compile_options("$<$<CXX_COMPILER_ID:MSVC>:/utf-8>")
ELSE (WIN32)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -lstdc++fs")
    SET (CMAKE_EXE_LINKER_FLAGS  "${CMAKE_EXE_LINKER_FLAGS} -pthread -lstdc++fs")
    SET (FLEX_TOOL flex) 
    SET (BISON_TOOL bison) 
ENDIF()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_LIST_DIR}/cmake")

# Qt6 is required for the cross-platform GUI (gui/morphwizard).
# If Qt is installed in a non-standard place, set CMAKE_PREFIX_PATH, e.g. -DCMAKE_PREFIX_PATH=C:/Qt/6.8.0/msvc2022_64
find_package(Qt6 REQUIRED COMPONENTS Widgets)
message ("use Qt6 " ${Qt6_VERSION})


include_directories(nlp_base/contrib/plog)

include_directories(nlp_base/contrib/libzip/lib)


# the optimization flags come from CMAKE_BUILD_TYPE (Release by default, see the root CMakeLists.txt)
add_compile_definitions($<$<CONFIG:Debug>:_DEBUG>)


add_subdirectory (common)
add_subdirectory (nlp_base)
add_subdirectory (dicts)
add_subdirectory (morphan)
add_subdirectory (synan)
add_subdirectory (seman)
add_subdirectory (gui)

if(BUILD_HTTP_SERVERS)
    add_subdirectory (www)
endif()

if (BUILD_LEMMATIZER_PYTHON)
   add_subdirectory (morphan/lemmatizer_python)
endif()
