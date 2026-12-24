find_package(Qt6 6.5 REQUIRED COMPONENTS Test)

function(ciphersort_test name)
    qt_add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE ciphersort_core Qt6::Test ${ARGN})
    add_test(NAME ${name} COMMAND ${name})
endfunction()

ciphersort_test(tst_container)
ciphersort_test(tst_legacy)
ciphersort_test(tst_linecipher)
ciphersort_test(tst_passwords)
