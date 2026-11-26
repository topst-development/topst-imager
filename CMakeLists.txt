# Copyright (C) 2026 Telechips Inc.
# SPDX-License-Identifier: LGPL-3.0-only

cmake_minimum_required(VERSION 3.25)
project(TopstImager VERSION 0.9.0 LANGUAGES CXX)

# Keep the numeric version valid for CMake and Windows version resources.
set(TOPST_VERSION_SUFFIX "-b")
set(TOPST_APP_VERSION "${PROJECT_VERSION}${TOPST_VERSION_SUFFIX}")

include(CTest)

if(UNIX AND NOT APPLE)
    string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" TOPST_SYSTEM_PROCESSOR)
    if(NOT TOPST_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64)$")
        message(FATAL_ERROR
            "TOPST Imager supports Linux x86_64 only. "
            "The bundled FWDN executables do not support ${CMAKE_SYSTEM_PROCESSOR}."
        )
    endif()
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)

configure_file(
    src/AppVersion.h.in
    "${CMAKE_CURRENT_BINARY_DIR}/generated/AppVersion.h"
    @ONLY
)

option(TOPST_PACKAGE_DEB "Build a Debian installer with bundled Qt runtime" OFF)

if(UNIX AND NOT APPLE AND TOPST_PACKAGE_DEB)
    # Keep Qt, QML and FWDN tools in an application-private install tree.
    set(CMAKE_INSTALL_BINDIR ".")
    set(CMAKE_INSTALL_LIBDIR "lib")
    set(CMAKE_INSTALL_RPATH "$ORIGIN/lib")
    set(CMAKE_INSTALL_RPATH_USE_LINK_PATH FALSE)
endif()

find_package(Qt6 6.12 REQUIRED COMPONENTS Core Gui Network Qml Quick)
qt_policy(SET QTP0001 NEW)
qt_policy(SET QTP0004 NEW)

option(TOPST_ENABLE_DEVELOPER_OPTIONS
    "Enable live QML, device simulation and catalog override options"
    OFF
)

set(TOPST_BACKEND_SOURCES
    src/FwdnManager.h
    src/FwdnManager.cpp
    src/OsCatalog.h
    src/OsCatalog.cpp
    src/device/IDeviceBackend.h
    src/device/DeviceBackendFactory.cpp
    src/device/DeviceManager.h
    src/device/DeviceManager.cpp
    src/device/SerialPortManager.h
    src/device/SerialPortManager.cpp
    src/driver/DriverInstaller.h
    src/driver/DriverInstaller.cpp
    src/local/LocalImageManager.h
    src/local/LocalImageManager.cpp
    src/logging/AppLogger.h
    src/logging/AppLogger.cpp
    src/network/AiNetworkManager.h
    src/network/AiNetworkManager.cpp
    src/package/PackageManager.h
    src/package/PackageManager.cpp
    src/security/TrustedUrlPolicy.h
    src/security/TrustedUrlPolicy.cpp
    src/security/CatalogValidator.h
    src/security/CatalogValidator.cpp
    src/settings/AppSettings.h
    src/settings/AppSettings.cpp
    src/support/AppSupport.h
    src/support/AppSupport.cpp
    src/fwdn/FwdnOutputParser.h
    src/fwdn/FwdnOutputParser.cpp
    src/fwdn/FwdnToolResolver.h
    src/fwdn/FwdnToolResolver.cpp
)

# USB and serial enumeration is the one backend that differs per platform.
if(WIN32)
    list(APPEND TOPST_BACKEND_SOURCES
        src/device/WindowsDeviceBackend.h
        src/device/WindowsDeviceBackend.cpp
    )
elseif(UNIX AND NOT APPLE)
    list(APPEND TOPST_BACKEND_SOURCES
        src/device/LinuxDeviceBackend.h
        src/device/LinuxDeviceBackend.cpp
    )
else()
    message(FATAL_ERROR "TOPST Imager supports Windows and Linux only.")
endif()

set(TOPST_QML_FILES
    qml/main.qml
    qml/Translations.js
    qml/PrimaryActionButton.qml
    qml/SecondaryActionButton.qml
    qml/BootModeMarker.qml
    qml/Sidebar.qml
    qml/DeviceSelectionPage.qml
    qml/OperatingSystemSelectionPage.qml
    qml/ImageSelectionPage.qml
    qml/FlashSetupPage.qml
    qml/FlashPreparationPage.qml
    qml/FlashConnectionPage.qml
    qml/FlashProgressPage.qml
    qml/CompletionPage.qml
    qml/CustomImageDialog.qml
    qml/WriteWarningDialog.qml
    qml/FlashCancelDialog.qml
    qml/OperationErrorDialog.qml
    qml/SettingsSelectBox.qml
    qml/SettingsPopup.qml
)

qt_add_executable(TopstImager
    src/main.cpp
    ${TOPST_BACKEND_SOURCES}
)

qt_add_qml_module(TopstImager
    URI Topst
    VERSION 1.0
    RESOURCE_PREFIX "/qt/qml"
    QML_FILES ${TOPST_QML_FILES}
)

qt_add_resources(TopstImager "app_icons"
    PREFIX "/"
    FILES images/topstlogo.ico
)

qt_add_resources(TopstImager "catalog_data"
    PREFIX "/"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES
        data/os-list.json
        data/device-hardware.json
)

file(GLOB DEVICE_BOARD_IMAGES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/images/topst_*.png"
)
if(DEVICE_BOARD_IMAGES)
    qt_add_resources(TopstImager "board_images"
        BIG_RESOURCES
        PREFIX "/"
        BASE "${CMAKE_CURRENT_SOURCE_DIR}"
        FILES ${DEVICE_BOARD_IMAGES}
    )
endif()

target_link_libraries(TopstImager PRIVATE
    Qt6::Core Qt6::Gui Qt6::Network Qt6::Qml Qt6::Quick
)

if(WIN32)
    set_target_properties(TopstImager PROPERTIES
        OUTPUT_NAME "TOPST Imager"
        WIN32_EXECUTABLE TRUE
    )
else()
    # Keep the Linux binary name free of spaces.
    set_target_properties(TopstImager PROPERTIES OUTPUT_NAME "topst-imager")
endif()

target_include_directories(TopstImager PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_BINARY_DIR}/generated"
)

if(TOPST_ENABLE_DEVELOPER_OPTIONS)
    target_compile_definitions(TopstImager PRIVATE
        TOPST_ENABLE_DEVELOPER_OPTIONS=1
    )
endif()

add_custom_target(TopstRuntimeTools ALL
    COMMAND ${CMAKE_COMMAND} -E remove_directory
        "$<TARGET_FILE_DIR:TopstImager>/tools"
    COMMAND ${CMAKE_COMMAND} -E make_directory
        "$<TARGET_FILE_DIR:TopstImager>/tools"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/tools"
        "$<TARGET_FILE_DIR:TopstImager>/tools"
    COMMENT "Refreshing bundled TOPST FWDN tools"
    VERBATIM
)
add_dependencies(TopstImager TopstRuntimeTools)

if(WIN32)
    set(VTC_DRIVER_INSTALLER
        "${CMAKE_CURRENT_SOURCE_DIR}/drivers/vtc/VTC Driver Installer v5.0.0.14 for win10 x64.exe"
    )

    configure_file(
        deploy/windows/TopstImager.rc.in
        "${CMAKE_CURRENT_BINARY_DIR}/generated/TopstImager.rc"
        @ONLY
    )

    target_sources(TopstImager PRIVATE
        "${CMAKE_CURRENT_BINARY_DIR}/generated/TopstImager.rc"
        deploy/windows/TopstImager.manifest
    )
    # windres does not track the manifest referenced by the .rc file itself.
    set_source_files_properties(
        "${CMAKE_CURRENT_BINARY_DIR}/generated/TopstImager.rc"
        PROPERTIES
        OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/deploy/windows/TopstImager.manifest"
    )
    target_link_libraries(TopstImager PRIVATE setupapi shell32)

    add_executable(TopstFwdnPty
        src/fwdn/TopstFwdnPty.cpp
    )
    target_link_libraries(TopstFwdnPty PRIVATE shell32)
    add_dependencies(TopstImager TopstFwdnPty)

    if(EXISTS "${VTC_DRIVER_INSTALLER}")
        add_custom_command(TARGET TopstImager POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory
                "$<TARGET_FILE_DIR:TopstImager>/drivers/vtc"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${VTC_DRIVER_INSTALLER}"
                "$<TARGET_FILE_DIR:TopstImager>/drivers/vtc/"
            VERBATIM
        )
    else()
        message(WARNING "VTC driver installer was not found: ${VTC_DRIVER_INSTALLER}")
    endif()
endif()
install(TARGETS TopstImager
    RUNTIME DESTINATION .
)
install(FILES
    LICENSE.txt
    DESTINATION .
)

if(WIN32)
    install(TARGETS TopstFwdnPty RUNTIME DESTINATION .)
endif()

if(WIN32)
    install(DIRECTORY tools/
        DESTINATION tools
        OPTIONAL
        # Match the Linux binaries only, not their containing board folders.
        REGEX "/fwdn_d3/fwdn_d3$" EXCLUDE
        REGEX "/fwdn_ai/fwdn_ai$" EXCLUDE
        REGEX "/fwdn_vcp/fwdn_vcp$" EXCLUDE
    )
else()
    # Windows FWDN binaries are useless on Linux; ship only what is portable
    # (boot firmware, ROMs and any Linux FWDN executables placed in tools/).
    install(DIRECTORY tools/
        DESTINATION tools
        OPTIONAL
        USE_SOURCE_PERMISSIONS
        PATTERN "*.exe" EXCLUDE
        PATTERN "*.dll" EXCLUDE
    )
endif()

if(WIN32 AND EXISTS "${VTC_DRIVER_INSTALLER}")
    install(FILES "${VTC_DRIVER_INSTALLER}"
        DESTINATION drivers/vtc
    )
endif()

if(UNIX AND NOT APPLE AND TOPST_PACKAGE_DEB)
    qt_generate_deploy_qml_app_script(
        TARGET TopstImager
        OUTPUT_SCRIPT topst_deploy_script
        NO_TRANSLATIONS
        INCLUDE_PLUGINS qoffscreen
    )
    install(SCRIPT ${topst_deploy_script})
    install(PROGRAMS deploy/linux/topst-imager DESTINATION /usr/bin)
    install(FILES deploy/linux/topst-imager.desktop
        DESTINATION /usr/share/applications)
    install(FILES deploy/linux/70-topst-d3.rules
        DESTINATION /usr/lib/udev/rules.d)
    set(CPACK_DEBIAN_PACKAGE_CONTROL_EXTRA
        "${CMAKE_CURRENT_SOURCE_DIR}/deploy/linux/postinst"
        "${CMAKE_CURRENT_SOURCE_DIR}/deploy/linux/postrm")
    set(CPACK_DEBIAN_PACKAGE_CONTROL_STRICT_PERMISSION TRUE)

    set(CPACK_GENERATOR DEB)
    set(CPACK_PACKAGE_NAME "topst-imager")
    set(CPACK_PACKAGE_VENDOR "Telechips Inc.")
    set(CPACK_PACKAGE_CONTACT "Telechips Inc.")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "TOPST board image and firmware installer")
    set(CPACK_PACKAGE_VERSION "${TOPST_APP_VERSION}")
    set(CPACK_PACKAGING_INSTALL_PREFIX "/opt/topst-imager")
    set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "amd64")
    # Debian sorts a tilde prerelease before the corresponding stable release.
    string(REPLACE "-" "~" CPACK_DEBIAN_PACKAGE_VERSION "${TOPST_APP_VERSION}")
    set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
    # Prefer the split pkexec package; retain compatibility with older distributions.
    set(CPACK_DEBIAN_PACKAGE_DEPENDS "unzip, acl, pkexec | policykit-1, udev, libxcb-cursor0")
    include(CPack)
elseif(UNIX AND NOT APPLE)
    set(CPACK_GENERATOR TGZ)
    set(CPACK_PACKAGE_NAME "topst-imager")
    set(CPACK_PACKAGE_VERSION "${TOPST_APP_VERSION}")
    set(CPACK_PACKAGE_FILE_NAME
        "TOPST-Imager-${TOPST_APP_VERSION}-Linux-${CMAKE_SYSTEM_PROCESSOR}")
    set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY ON)
    include(CPack)
endif()

if(BUILD_TESTING)
    find_package(Qt6 6.12 REQUIRED COMPONENTS Test)

    if(UNIX AND NOT APPLE)
        find_package(Python3 QUIET COMPONENTS Interpreter)
        if(Python3_Interpreter_FOUND)
            add_test(NAME linux-udev-packaging
                COMMAND ${Python3_EXECUTABLE}
                    ${CMAKE_CURRENT_SOURCE_DIR}/tests/linux-udev-packaging.py)
        endif()
    endif()

    add_test(NAME license-policy
        COMMAND ${CMAKE_COMMAND}
            -DTOPST_SOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}
            -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/license-policy.cmake
    )

    qt_add_executable(TopstSecurityTests
        tests/security-tests.cpp
        src/package/PackageManager.h
        src/package/PackageManager.cpp
        src/security/TrustedUrlPolicy.h
        src/security/TrustedUrlPolicy.cpp
        src/security/CatalogValidator.h
        src/security/CatalogValidator.cpp
        src/fwdn/FwdnToolResolver.h
        src/fwdn/FwdnToolResolver.cpp
    )
    target_include_directories(TopstSecurityTests PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}"
    )
    target_link_libraries(TopstSecurityTests PRIVATE
        Qt6::Core Qt6::Network Qt6::Test
    )
    add_test(NAME security COMMAND TopstSecurityTests)

    qt_add_executable(TopstFwdnOutputParserTests
        tests/fwdn-output-parser-tests.cpp
        src/fwdn/FwdnOutputParser.h
        src/fwdn/FwdnOutputParser.cpp
    )
    target_include_directories(TopstFwdnOutputParserTests PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}"
    )
    target_link_libraries(TopstFwdnOutputParserTests PRIVATE
        Qt6::Core Qt6::Test
    )
    add_test(NAME fwdn-output-parser COMMAND TopstFwdnOutputParserTests)

    qt_add_executable(TopstQmlIntegrationTests
        tests/qml-integration-tests.cpp
        ${TOPST_BACKEND_SOURCES}
    )
    qt_add_qml_module(TopstQmlIntegrationTests
        URI TopstTest
        VERSION 1.0
        RESOURCE_PREFIX "/qt/qml"
        OUTPUT_DIRECTORY
            "${CMAKE_CURRENT_BINARY_DIR}/test_qml/TopstTest"
        QML_FILES ${TOPST_QML_FILES}
    )
    add_dependencies(TopstQmlIntegrationTests TopstRuntimeTools)
    qt_add_resources(TopstQmlIntegrationTests "test_catalog_data"
        PREFIX "/"
        BASE "${CMAKE_CURRENT_SOURCE_DIR}"
        FILES
            data/os-list.json
            data/device-hardware.json
    )
    if(DEVICE_BOARD_IMAGES)
        qt_add_resources(TopstQmlIntegrationTests "test_board_images"
            BIG_RESOURCES
            PREFIX "/"
            BASE "${CMAKE_CURRENT_SOURCE_DIR}"
            FILES ${DEVICE_BOARD_IMAGES}
        )
    endif()
    target_compile_definitions(TopstQmlIntegrationTests PRIVATE
        TOPST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
    )
    target_include_directories(TopstQmlIntegrationTests PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}"
        "${CMAKE_CURRENT_BINARY_DIR}/generated"
    )
    target_link_libraries(TopstQmlIntegrationTests PRIVATE
        Qt6::Core Qt6::Gui Qt6::Network Qt6::Qml Qt6::Quick Qt6::Test
    )
    if(WIN32)
        target_link_libraries(TopstQmlIntegrationTests PRIVATE
            setupapi shell32
        )
    endif()
    add_test(NAME qml-integration COMMAND TopstQmlIntegrationTests)
    set_tests_properties(qml-integration PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )

    if(NOT TOPST_ENABLE_DEVELOPER_OPTIONS)
        add_test(NAME release-blocks-developer-options
            COMMAND TopstImager --simulate-device ai-g
        )
        set_tests_properties(release-blocks-developer-options PROPERTIES
            WILL_FAIL TRUE
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
        )
    endif()
endif()
