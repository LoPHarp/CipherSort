# LoPHarp · CipherSort
qt_add_executable(ciphersort-cli main.cpp)
target_compile_definitions(ciphersort-cli PRIVATE CIPHERSORT_VERSION="${PROJECT_VERSION}")
target_link_libraries(ciphersort-cli PRIVATE ciphersort_core)
include(GNUInstallDirs)
install(TARGETS ciphersort-cli RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
