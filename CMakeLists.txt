cmake_minimum_required(VERSION 3.21)
project(freesbee-preview VERSION 0.45.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)
include(GNUInstallDirs)

# ---------------------------------------------------------------- Qt 6
find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Qml Quick)
qt_standard_project_setup(REQUIRES 6.5)

if(QT_KNOWN_POLICY_QTP0004)
    qt_policy(SET QTP0004 NEW)
endif()
if(QT_KNOWN_POLICY_QTP0005)
    qt_policy(SET QTP0005 NEW)
endif()

# ---------------------------------------------------------------- PDF backend
# Prefer lightweight poppler-qt6 (standard on FreeBSD via `pkg install poppler-qt6`).
# Fall back to Qt6::Pdf when installed (e.g. Qt Online Installer on Linux/macOS).
set(PREVIEW_PDF_SOURCES
    src/backend/pdf_backend.h
)
set(PREVIEW_PDF_LIBS)
set(PREVIEW_PDF_DEFS)

find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(POPPLER_QT6 QUIET IMPORTED_TARGET poppler-qt6)
endif()

if(TARGET PkgConfig::POPPLER_QT6)
    list(APPEND PREVIEW_PDF_SOURCES src/backend/poppler_pdf_backend.cpp)
    list(APPEND PREVIEW_PDF_LIBS PkgConfig::POPPLER_QT6)
    list(APPEND PREVIEW_PDF_DEFS PREVIEW_HAS_POPPLER=1)
    message(STATUS "freesbee-preview: PDF backend = poppler-qt6 (${POPPLER_QT6_VERSION})")
else()
    find_package(Qt6 6.5 QUIET COMPONENTS Pdf)
    if(Qt6Pdf_FOUND)
        list(APPEND PREVIEW_PDF_SOURCES src/backend/qt_pdf_backend.cpp)
        list(APPEND PREVIEW_PDF_LIBS Qt6::Pdf)
        list(APPEND PREVIEW_PDF_DEFS PREVIEW_HAS_QTPDF=1)
        message(STATUS "freesbee-preview: PDF backend = Qt6::Pdf")
    else()
        list(APPEND PREVIEW_PDF_SOURCES src/backend/null_pdf_backend.cpp)
        message(STATUS "freesbee-preview: PDF backend = none (install poppler-qt6 for PDF support)")
    endif()
endif()

# ---------------------------------------------------------------- Core library
add_library(preview_core STATIC
    src/preview_types.h
    src/preview_format.h
    src/preview_format.cpp
    src/backend/demo_content.h
    src/backend/demo_content.cpp
    src/backend/image_loader.h
    src/backend/image_loader.cpp
    ${PREVIEW_PDF_SOURCES}
)
target_include_directories(preview_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_definitions(preview_core PUBLIC ${PREVIEW_PDF_DEFS})
target_link_libraries(preview_core PUBLIC Qt6::Core Qt6::Gui ${PREVIEW_PDF_LIBS})

if(BUILD_TESTING)
    add_executable(test_preview tests/test_preview.cpp)
    target_link_libraries(test_preview PRIVATE preview_core)
    add_test(NAME preview_core COMMAND test_preview)
endif()

# ---------------------------------------------------------------- FreesbeeUI
# An installed Freesbee first (its port installs FreesbeeUI's package, so a
# port of this app downloads nothing while building); without one, fetch
# freesbee and build FreesbeeUI into this app.
if(NOT TARGET FreesbeeUI::FreesbeeUI)
    find_package(FreesbeeUI 0.45 QUIET)
endif()
if(NOT TARGET FreesbeeUI::FreesbeeUI)
    set(FREESBEE_GIT_REPOSITORY "https://github.com/freesbee-desktop/freesbee.git"
        CACHE STRING "Freesbee git repository")
    set(FREESBEE_GIT_TAG "v0.45.0"
        CACHE STRING "Freesbee branch or tag")

    include(FetchContent)
    FetchContent_Declare(freesbee
        GIT_REPOSITORY ${FREESBEE_GIT_REPOSITORY}
        GIT_TAG        ${FREESBEE_GIT_TAG}
    )
    FetchContent_MakeAvailable(freesbee)
endif()

# ---------------------------------------------------------------- Application
qt_add_executable(freesbee-preview
    src/main.cpp
    src/preview_controller.h
    src/preview_controller.cpp
    src/preview_image_provider.h
    src/preview_image_provider.cpp
)

set(PREVIEW_QML_FILES
    qml/Main.qml
    qml/PreviewView.qml
    qml/InfoDialog.qml
    qml/AboutDialog.qml
)
foreach(_qml IN LISTS PREVIEW_QML_FILES)
    get_filename_component(_qml_name "${_qml}" NAME)
    set_source_files_properties("${_qml}" PROPERTIES QT_RESOURCE_ALIAS "${_qml_name}")
endforeach()

# The QML modules this app's QML imports: the targets when FreesbeeUI is
# built here, the installed modules (by URI) otherwise.
if(TARGET FreesbeeUI)
    set(_freesbee_qml_dependencies TARGET FreesbeeUI TARGET Mahina)
else()
    set(_freesbee_qml_dependencies Freesbee.UI Mahina)
endif()
qt_add_qml_module(freesbee-preview
    URI Freesbee.Preview
    VERSION 1.0
    DEPENDENCIES ${_freesbee_qml_dependencies}
    QML_FILES ${PREVIEW_QML_FILES}
    RESOURCES
        assets/icons/freesbee-preview.svg
)

target_include_directories(freesbee-preview PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_definitions(freesbee-preview PRIVATE
    PREVIEW_VERSION="${PROJECT_VERSION}"
    PREVIEW_BUILD_TRANSLATIONS="${CMAKE_BINARY_DIR}/translations"
    PREVIEW_INSTALL_TRANSLATIONS="${CMAKE_INSTALL_FULL_DATADIR}/freesbee-preview/translations"
)

target_link_libraries(freesbee-preview PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    FreesbeeUI::FreesbeeUI
    preview_core
)

add_subdirectory(translations)

# ---------------------------------------------------------------- Install
install(TARGETS freesbee-preview RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES freesbee-preview.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES assets/icons/freesbee-preview.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/docs/help/
        DESTINATION ${CMAKE_INSTALL_DATADIR}/freesbee/help)
