add_library(ciphersort_core STATIC
    crypto/secret.h crypto/secret.cpp
    crypto/container.h crypto/container.cpp
    crypto/legacy.h crypto/legacy.cpp
    crypto/linecipher.h crypto/linecipher.cpp
    crypto/passwords.h crypto/passwords.cpp
)
target_include_directories(ciphersort_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ciphersort_core PUBLIC Qt6::Core PRIVATE ciphersort_sodium)
