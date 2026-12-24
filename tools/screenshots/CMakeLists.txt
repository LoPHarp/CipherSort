# Draws the pictures for README from made-up lists: screenshots <folder> [language]
find_package(Qt6 REQUIRED COMPONENTS Test)
qt_add_executable(screenshots main.cpp stage.h)
target_compile_definitions(screenshots PRIVATE CIPHERSORT_VERSION="${PROJECT_VERSION}")
target_link_libraries(screenshots PRIVATE ciphersort_ui ciphersort_uiplugin Qt6::Test)
