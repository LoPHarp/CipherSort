# LoPHarp · CipherSort
# Draws the pictures for README from made-up lists: screenshots <folder> [language] [readme|corners|film] [frames a second]
find_package(Qt6 REQUIRED COMPONENTS Test)
qt_add_executable(screenshots main.cpp film.cpp film.h samples.cpp samples.h stage.h)
target_compile_definitions(screenshots PRIVATE CIPHERSORT_VERSION="${PROJECT_VERSION}"
    SAMPLES="${PROJECT_SOURCE_DIR}/tests/data")
target_link_libraries(screenshots PRIVATE ciphersort_ui ciphersort_uiplugin Qt6::Test)
