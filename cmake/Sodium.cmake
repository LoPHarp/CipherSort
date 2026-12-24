# libsodium from the system if it is there, otherwise built from source.
find_path(SODIUM_INCLUDE_DIR sodium.h)
find_library(SODIUM_LIBRARY NAMES sodium libsodium)

add_library(ciphersort_sodium INTERFACE)
if(SODIUM_INCLUDE_DIR AND SODIUM_LIBRARY)
    message(STATUS "libsodium: ${SODIUM_LIBRARY}")
    target_include_directories(ciphersort_sodium INTERFACE ${SODIUM_INCLUDE_DIR})
    target_link_libraries(ciphersort_sodium INTERFACE ${SODIUM_LIBRARY})
else()
    message(STATUS "libsodium: not found, building from source")
    include(FetchContent)
    set(SODIUM_DISABLE_TESTS ON CACHE BOOL "" FORCE)
    FetchContent_Declare(sodium
        GIT_REPOSITORY https://github.com/robinlinden/libsodium-cmake.git
        GIT_TAG master
        GIT_SUBMODULES_RECURSE ON)
    FetchContent_MakeAvailable(sodium)
    target_link_libraries(ciphersort_sodium INTERFACE sodium)
endif()
