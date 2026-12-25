add_library(ciphersort_core STATIC
    crypto/secret.h crypto/secret.cpp
    crypto/container.h crypto/container.cpp
    crypto/files.h crypto/files.cpp
    crypto/legacy.h crypto/legacy.cpp
    crypto/linecipher.h crypto/linecipher.cpp
    crypto/passwords.h crypto/passwords.cpp
    text/textfile.h text/textfile.cpp
    text/links.h text/links.cpp
    text/edits.h text/edits.cpp
    sort/keys.h sort/keys.cpp
    sort/sorter.h sort/sorter.cpp
    sort/textkey.h sort/textkey.cpp
)
target_include_directories(ciphersort_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ciphersort_core PUBLIC Qt6::Core PRIVATE ciphersort_sodium)
