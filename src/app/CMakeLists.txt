# LoPHarp · CipherSort
qt_add_library(ciphersort_ui STATIC)
file(GLOB QML_FILES RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS qml/*.qml)
foreach(file IN LISTS QML_FILES)
    get_filename_component(name ${file} NAME)
    set_source_files_properties(${file} PROPERTIES QT_RESOURCE_ALIAS ${name})
endforeach()
set_source_files_properties(qml/Theme.qml qml/Tr.qml qml/Glyphs.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(ciphersort_ui
    URI CipherSort
    VERSION 3.0
    RESOURCE_PREFIX /qt/qml
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/CipherSort
    QML_FILES ${QML_FILES}
    SOURCES
        appcontroller.h appcontroller.cpp
        translator.h translator.cpp
        model/document.h model/document.cpp
        model/filetree.h model/filetree.cpp
        model/history.h model/history.cpp
        model/linemodel.h model/linemodel.cpp
        tools/batch.h tools/batch.cpp
        tools/browsers.h tools/browsers.cpp
        tools/ciphertool.h tools/ciphertool.cpp
        tools/linktool.h tools/linktool.cpp
        tools/searchtool.h tools/searchtool.cpp
        tools/sorttool.h tools/sorttool.cpp
        items/byteprint.h items/byteprint.cpp
        items/loom.h items/loom.cpp
)
target_include_directories(ciphersort_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/model
    ${CMAKE_CURRENT_SOURCE_DIR}/tools ${CMAKE_CURRENT_SOURCE_DIR}/items)
target_link_libraries(ciphersort_ui PUBLIC ciphersort_core Qt6::Quick Qt6::Qml Qt6::QuickControls2 Qt6::Concurrent)

if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/shaders)
    file(GLOB SHADERS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS shaders/*.frag)
    qt_add_shaders(ciphersort_ui "shaders" PREFIX "/" FILES ${SHADERS})
endif()

file(GLOB FONTS CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/assets/fonts/*.ttf)
qt_add_resources(ciphersort_ui "fonts" PREFIX "/fonts" BASE ${PROJECT_SOURCE_DIR}/assets/fonts FILES ${FONTS})
file(GLOB LANGUAGES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/i18n/*.json)
qt_add_resources(ciphersort_ui "i18n" PREFIX "/i18n" BASE ${CMAKE_CURRENT_SOURCE_DIR}/i18n FILES ${LANGUAGES})
file(GLOB ICONS CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/assets/icons/*.png)
if(ICONS)
    qt_add_resources(ciphersort_ui "icons" PREFIX "/icons" BASE ${PROJECT_SOURCE_DIR}/assets/icons FILES ${ICONS})
endif()

qt_add_executable(ciphersort WIN32 MACOSX_BUNDLE main.cpp)
target_compile_definitions(ciphersort PRIVATE CIPHERSORT_VERSION="${PROJECT_VERSION}")
target_link_libraries(ciphersort PRIVATE ciphersort_ui ciphersort_uiplugin)
if(WIN32)
    target_sources(ciphersort PRIVATE ${PROJECT_SOURCE_DIR}/packaging/ciphersort.rc)
endif()

include(GNUInstallDirs)
install(TARGETS ciphersort RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} BUNDLE DESTINATION .)
if(UNIX AND NOT APPLE)
    install(FILES ${PROJECT_SOURCE_DIR}/packaging/ciphersort.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES ${PROJECT_SOURCE_DIR}/packaging/ciphersort-mime.xml DESTINATION ${CMAKE_INSTALL_DATADIR}/mime/packages RENAME ciphersort.xml)
    foreach(size 16 24 32 48 64 128 256 512)
        install(FILES ${PROJECT_SOURCE_DIR}/assets/icons/ciphersort-${size}.png
            DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/${size}x${size}/apps RENAME ciphersort.png)
    endforeach()
endif()

# cmake --install puts Qt next to the program, so that it runs on a computer without Qt
if(CIPHERSORT_PORTABLE)
    qt_generate_deploy_qml_app_script(TARGET ciphersort OUTPUT_SCRIPT deploy_script
        NO_UNSUPPORTED_PLATFORM_ERROR)
    install(SCRIPT ${deploy_script})
endif()
