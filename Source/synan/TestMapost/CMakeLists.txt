declare_cmake_min_version()

project(TestMapost)

add_executable (${PROJECT_NAME} TestMapost.cpp)

target_link_libraries(${PROJECT_NAME} 
    LemmatizerLib
    MAPostLib
    SynanLib
)

macro (TestMapostMacro lang test_directory)
    set (test_directory_in_project "${PROJECT_SOURCE_DIR}/${test_directory}")
    get_filename_component(test_name ${test_directory} NAME)
    set (test_directory_in_build "${CMAKE_CURRENT_BINARY_DIR}/test")
    file(COPY ${test_directory_in_project} DESTINATION ${test_directory_in_build})
    set (file_mask ${test_directory_in_build}/${test_name}/*.txt )

    add_test(
        NAME Mapost_${lang} 
        COMMAND TestMapost --language ${lang} --input-file-mask ${file_mask}
    )

    file(GLOB tests ${file_mask})
    foreach (input_file ${tests})
        get_filename_component(base_name ${input_file} NAME)
        add_test(
            NAME Mapost_${lang}_${base_name}_cmp 
            COMMAND ${CMAKE_COMMAND} -E compare_files  ${test_directory_in_project}/${base_name}.mapost ${input_file}.mapost
        )
        # the comparison must not run before the test that writes the file (ctest -j)
        set_tests_properties(Mapost_${lang}_${base_name}_cmp PROPERTIES DEPENDS Mapost_${lang})
    endforeach()
endmacro()

TestMapostMacro(Russian test/Russian)

# the tokenizer of the neural tagger
add_executable (TestWordPiece TestWordPiece.cpp ../MAPostLib/WordPieceTokenizer.cpp)
set (wordpiece_dir ${PROJECT_SOURCE_DIR}/test/wordpiece)
add_test(NAME WordPiece COMMAND TestWordPiece ${wordpiece_dir}/vocab.txt ${wordpiece_dir}/input.txt
         ${CMAKE_CURRENT_BINARY_DIR}/wordpiece.out)
add_test(NAME WordPiece_cmp COMMAND ${CMAKE_COMMAND} -E compare_files ${wordpiece_dir}/input.txt.expected
         ${CMAKE_CURRENT_BINARY_DIR}/wordpiece.out)
set_tests_properties(WordPiece_cmp PROPERTIES DEPENDS WordPiece)

# MAPost with the neural tagger: only with ONNX Runtime and the exported model (not in the repository: 160 MB, the
# corpus nkrya2005, nn/run_v4.sh), cmake -DUSE_ONNXRUNTIME=ON -DNEURAL_TAGGER_DIR=.../nn/models/onnx_v4.
# test/neural/neural.txt.mapost and the references of the Russian synan and seman tests are made with the model v4.
if (USE_ONNXRUNTIME AND NEURAL_TAGGER_DIR)
    set (neural_dir ${PROJECT_SOURCE_DIR}/test/neural)
    add_test(NAME Mapost_Neural COMMAND TestMapost --language Russian --input-file ${neural_dir}/neural.txt
             --output-file ${CMAKE_CURRENT_BINARY_DIR}/neural.txt.mapost --neural-tagger ${NEURAL_TAGGER_DIR})
    add_test(NAME Mapost_Neural_cmp COMMAND ${CMAKE_COMMAND} -E compare_files ${neural_dir}/neural.txt.mapost
             ${CMAKE_CURRENT_BINARY_DIR}/neural.txt.mapost)
    set_tests_properties(Mapost_Neural_cmp PROPERTIES DEPENDS Mapost_Neural)
endif()


if (BUILD_DICTS)
    add_dependencies (TestLem MorphDicts)
endif()

