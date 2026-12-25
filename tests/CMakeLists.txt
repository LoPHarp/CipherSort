# LoPHarp · CipherSort
find_package(Qt6 6.8 REQUIRED COMPONENTS Test)

function(ciphersort_test name)
    qt_add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE ciphersort_core Qt6::Test ${ARGN})
    # a Windows program may have no console, so the words go into a file as well
    add_test(NAME ${name} COMMAND ${name} -o ${name}.log,txt -o -,txt)
endfunction()

ciphersort_test(tst_container)
ciphersort_test(tst_legacy)
ciphersort_test(tst_linecipher)
ciphersort_test(tst_passwords)
ciphersort_test(tst_text)
ciphersort_test(tst_sorter)
ciphersort_test(tst_edits)
if(CIPHERSORT_BUILD_APP)
    ciphersort_test(tst_document ciphersort_ui)
    ciphersort_test(tst_window ciphersort_ui ciphersort_uiplugin)
endif()
ciphersort_test(tst_cli)
target_compile_definitions(tst_cli PRIVATE CLI="$<TARGET_FILE:ciphersort-cli>")
add_dependencies(tst_cli ciphersort-cli)
