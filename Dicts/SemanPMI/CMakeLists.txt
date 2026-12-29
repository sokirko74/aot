project (SemanPMI)

# the automaton of LexAssocPMI (key RML_SEMAN_PMI of Bin/rml.ini) from the table (Source/dicts/PmiAutomGen)
set(PmiAutomat ${PROJECT_SOURCE_DIR}/pmi_pairs.automat)
add_custom_command(
    OUTPUT ${PmiAutomat}
    COMMAND PmiAutomGen ${PROJECT_SOURCE_DIR}/pmi_pairs.tsv.gz ${PmiAutomat}
    DEPENDS PmiAutomGen ${PROJECT_SOURCE_DIR}/pmi_pairs.tsv.gz
    COMMENT "PmiAutomGen pmi_pairs.tsv.gz pmi_pairs.automat"
    WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
    VERBATIM
)
add_custom_target(SemanPMI SOURCES ${PmiAutomat})
