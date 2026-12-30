cmake_minimum_required(VERSION 3.21)
project(shotnote VERSION 1.0.2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Network LinguistTools)
qt_standard_project_setup(I18N_TRANSLATED_LANGUAGES vi)

# Wayland does not let applications read the screen; the desktop portal does.
if(UNIX AND NOT APPLE)
    set(portal_default ON)
else()
    set(portal_default OFF)
endif()
option(WITH_PORTAL "Build the xdg-desktop-portal backend (needs Qt DBus)" ${portal_default})

qt_add_library(capture_core STATIC
    src/app/autostart.cpp src/app/autostart.h
    src/app/dock.cpp src/app/dock.h
    src/app/hotkeys.cpp src/app/hotkeys.h
    src/app/inputmethod.cpp src/app/inputmethod.h
    src/app/language.cpp src/app/language.h
    src/app/mainwindow.cpp src/app/mainwindow.h
    src/app/permissions.cpp src/app/permissions.h
    src/app/settingsdialog.cpp src/app/settingsdialog.h
    src/capture/capturepreview.cpp src/capture/capturepreview.h
    src/capture/regionbar.cpp src/capture/regionbar.h
    src/capture/regionselector.cpp src/capture/regionselector.h
    src/capture/screencapturer.cpp src/capture/screencapturer.h
    src/editor/annotation.cpp src/editor/annotation.h
    src/editor/canvas.cpp src/editor/canvas.h
    src/editor/document.cpp src/editor/document.h
    src/editor/toolinfo.cpp src/editor/toolinfo.h
    src/ui/icons.cpp src/ui/icons.h
    src/ui/theme.cpp src/ui/theme.h
)
target_include_directories(capture_core PUBLIC src)
target_link_libraries(capture_core PUBLIC Qt6::Widgets)
target_compile_definitions(capture_core PUBLIC APP_VERSION="${PROJECT_VERSION}")
if(MSVC)
    target_compile_options(capture_core PRIVATE /W4)
else()
    target_compile_options(capture_core PRIVATE -Wall -Wextra)
endif()

if(WIN32)
    target_link_libraries(capture_core PRIVATE dwmapi)
endif()
if(APPLE)
    target_link_libraries(capture_core PRIVATE "-framework CoreGraphics" "-framework Carbon")
endif()

if(WITH_PORTAL)
    find_package(Qt6 REQUIRED COMPONENTS DBus)
    target_sources(capture_core PRIVATE src/capture/portalcapture.cpp src/capture/portalcapture.h)
    target_link_libraries(capture_core PRIVATE Qt6::DBus)
    target_compile_definitions(capture_core PRIVATE HAS_PORTAL)
endif()

qt_add_executable(shotnote src/main.cpp)
target_link_libraries(shotnote PRIVATE capture_core Qt6::Network)
if(WIN32)
    enable_language(RC)
    target_sources(shotnote PRIVATE resources/app.rc) # the icon Explorer shows
    set_source_files_properties(resources/app.rc PROPERTIES
        OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/resources/app.ico")
endif()
if(APPLE)
    # The icon Finder and the Dock show before the app starts. Made from appIconImage()
    # in src/ui/icons.cpp with iconutil: render it again when that drawing changes.
    target_sources(shotnote PRIVATE resources/shotnote.icns)
    set_source_files_properties(resources/shotnote.icns PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
endif()
set_target_properties(shotnote PROPERTIES
    WIN32_EXECUTABLE ON
    MACOSX_BUNDLE ON
    MACOSX_BUNDLE_GUI_IDENTIFIER io.github.tadangky.shotnote
    MACOSX_BUNDLE_BUNDLE_NAME ShotNote
    MACOSX_BUNDLE_ICON_FILE shotnote.icns
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
)
qt_add_translations(shotnote
    SOURCE_TARGETS capture_core shotnote
    # Listed so that updating on Windows or macOS keeps the Linux-only strings.
    SOURCES src/capture/portalcapture.cpp src/capture/portalcapture.h
    TS_FILES translations/shotnote_vi.ts
    RESOURCE_PREFIX /i18n
)

include(GNUInstallDirs)
install(TARGETS shotnote
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
qt_generate_deploy_app_script(TARGET shotnote OUTPUT_SCRIPT deploy_script NO_UNSUPPORTED_PLATFORM_ERROR)
install(SCRIPT ${deploy_script})

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    qt_add_executable(test_shotnote tests/test_shotnote.cpp)
    target_link_libraries(test_shotnote PRIVATE capture_core Qt6::Test)
    target_compile_definitions(test_shotnote PRIVATE
        VI_QM="${CMAKE_CURRENT_BINARY_DIR}/shotnote_vi.qm")
    set(test_bus "")
    if(WITH_PORTAL)
        target_link_libraries(test_shotnote PRIVATE Qt6::DBus)
        target_compile_definitions(test_shotnote PRIVATE HAS_PORTAL)
        # The fake portal needs a bus of its own, away from the desktop's real one.
        find_program(DBUS_RUN_SESSION dbus-run-session)
        if(DBUS_RUN_SESSION)
            set(test_bus ${DBUS_RUN_SESSION} -- ${CMAKE_COMMAND} -E env SHOTNOTE_TEST_BUS=1)
        endif()
    endif()
    add_test(NAME test_shotnote COMMAND ${test_bus} $<TARGET_FILE:test_shotnote>)
    set_tests_properties(test_shotnote PROPERTIES
        TIMEOUT 120
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    if(WIN32) # the offscreen platform has no system fonts there
        file(TO_CMAKE_PATH "$ENV{WINDIR}/Fonts" font_dir)
        set_property(TEST test_shotnote APPEND PROPERTY
            ENVIRONMENT "QT_QPA_FONTDIR=${font_dir}")
    endif()
endif()
