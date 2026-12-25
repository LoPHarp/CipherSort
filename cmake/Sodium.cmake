# LoPHarp · CipherSort
# libsodium from the system if it is there, otherwise built from source.
option(CIPHERSORT_BUNDLED_SODIUM "Build libsodium from source even if the system has it" OFF)
if(NOT CIPHERSORT_BUNDLED_SODIUM)
    find_path(SODIUM_INCLUDE_DIR sodium.h)
    find_library(SODIUM_LIBRARY NAMES sodium libsodium)
endif()

add_library(ciphersort_sodium INTERFACE)
if(NOT CIPHERSORT_BUNDLED_SODIUM AND SODIUM_INCLUDE_DIR AND SODIUM_LIBRARY)
    message(STATUS "libsodium: ${SODIUM_LIBRARY}")
    target_include_directories(ciphersort_sodium INTERFACE ${SODIUM_INCLUDE_DIR})
    target_link_libraries(ciphersort_sodium INTERFACE ${SODIUM_LIBRARY})
else()
    message(STATUS "libsodium: building from source")
    include(FetchContent)
    set(SODIUM_DISABLE_TESTS ON CACHE BOOL "" FORCE)
    # CMake files around the official libsodium, held at one commit so that the build never changes by itself
    FetchContent_Declare(sodium
        GIT_REPOSITORY https://github.com/robinlinden/libsodium-cmake.git
        GIT_TAG 9b2848dfc1b917a9410f0de9d81059b26cbfaa8d
        GIT_SUBMODULES_RECURSE ON)
    FetchContent_MakeAvailable(sodium)
    target_link_libraries(ciphersort_sodium INTERFACE sodium)
endif()
