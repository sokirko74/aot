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

# the neural disambiguation (CNeuralTagger) needs ONNX Runtime (apt install libonnxruntime-dev, cmake -DUSE_ONNXRUNTIME=ON);
# without it RML is built as before and LoadNeuralTagger throws
if (USE_ONNXRUNTIME)
find_path(ONNXRUNTIME_INCLUDE_DIR onnxruntime_cxx_api.h PATH_SUFFIXES onnxruntime onnxruntime/core/session)
find_library(ONNXRUNTIME_LIBRARY onnxruntime)
if (ONNXRUNTIME_INCLUDE_DIR AND ONNXRUNTIME_LIBRARY)
    message("use ONNX Runtime ${ONNXRUNTIME_LIBRARY}")
    target_compile_definitions(MAPostLib PUBLIC USE_ONNXRUNTIME)
    target_include_directories(MAPostLib PRIVATE ${ONNXRUNTIME_INCLUDE_DIR})
    target_link_libraries(MAPostLib ${ONNXRUNTIME_LIBRARY})
else()
    message(FATAL_ERROR "USE_ONNXRUNTIME=ON, but no ONNX Runtime found")
endif()
endif()

if (BUILD_DICTS)
    add_dependencies (MAPostLib MorphDicts)
endif()
