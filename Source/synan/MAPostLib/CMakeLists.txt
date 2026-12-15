declare_cmake_min_version()

project(MAPostLib)

add_library(MAPostLib
        Fio.cpp
        MAPostInit.cpp
        MAPostMain.cpp
        MAPostNeural.cpp
        MapostNumbers.cpp
        NeuralTagger.cpp
        WordPieceTokenizer.cpp
        MAPostMain.h
        NeuralTagger.h
        PostMorphInterface.h
        WordPieceTokenizer.h
)

# the neural disambiguation (CNeuralTagger) needs ONNX Runtime (apt install libonnxruntime-dev), a shared library:
# the executables of RML are dynamic
find_path(ONNXRUNTIME_INCLUDE_DIR onnxruntime_cxx_api.h PATH_SUFFIXES onnxruntime onnxruntime/core/session)
find_library(ONNXRUNTIME_LIBRARY onnxruntime)
if (ONNXRUNTIME_INCLUDE_DIR AND ONNXRUNTIME_LIBRARY)
    message("use ONNX Runtime ${ONNXRUNTIME_LIBRARY}")
    target_include_directories(MAPostLib PRIVATE ${ONNXRUNTIME_INCLUDE_DIR})
    target_link_libraries(MAPostLib ${ONNXRUNTIME_LIBRARY})
else()
    message(FATAL_ERROR "no ONNX Runtime found (apt install libonnxruntime-dev)")
endif()

if (BUILD_DICTS)
    add_dependencies (MAPostLib MorphDicts)
endif()
