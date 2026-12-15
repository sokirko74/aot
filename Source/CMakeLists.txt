project(aot_cpp_sources)

set(CMAKE_LEGACY_CYGWIN_WIN32 0)
declare_cmake_min_version()

include_directories("${CMAKE_CURRENT_SOURCE_DIR}")

option(USE_ONNXRUNTIME "build the neural tagger of MAPostLib with ONNX Runtime (the executables become dynamic)" OFF)
set (CMAKE_CXX_STANDARD 17)

# The references of the Russian synan and seman tests are made with the neural tagger (Dicts/NeuralTagger, the model
# v4 int8 of the corpus nkrya2005): the test runs with RML_NEURAL_TAGGER; without the model its comparisons fail
if (USE_ONNXRUNTIME AND NOT NEURAL_TAGGER_DIR)
    set (NEURAL_TAGGER_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../Dicts/NeuralTagger)
endif()
if (USE_ONNXRUNTIME AND NEURAL_TAGGER_DIR)
    message ("the neural tagger of the tests: ${NEURAL_TAGGER_DIR}")
else()
    message (WARNING "no neural tagger (USE_ONNXRUNTIME, NEURAL_TAGGER_DIR): the references of the Russian synan and seman tests are made with it, their comparisons will fail")
endif()
macro (SetNeuralTaggerEnvironment test_name)
    if (USE_ONNXRUNTIME AND NEURAL_TAGGER_DIR)
        set_tests_properties(${test_name} PROPERTIES ENVIRONMENT "RML_NEURAL_TAGGER=${NEURAL_TAGGER_DIR}")
    endif()
endmacro()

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
    # ONNX Runtime (the neural tagger of MAPostLib) is available only as a shared library
    IF (NOT USE_ONNXRUNTIME)
        SET (CMAKE_EXE_LINKER_FLAGS  "${CMAKE_EXE_LINKER_FLAGS} -static")
    ENDIF()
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


if(CMAKE_BUILD_TYPE MATCHES "Debug")
    message ("compile debug")
    if (NOT CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
        set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -O0 -g -D_DEBUG")
    endif()

    enable_testing()
elseif (CMAKE_BUILD_TYPE MATCHES "RelWithDebInfo")
    message ("compile RelWithDebInfo")
    if (NOT CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
        set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_RELEASE} -O0")
    endif()
else()
    message ("compile release")
    if (NOT CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
        set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_RELEASE} -O2")
    endif()
endif()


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
