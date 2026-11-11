# SPDX-FileCopyrightText: None
# SPDX-License-Identifier: CC0-1.0

cmake_minimum_required(VERSION 3.16.0)
project(greeter-app)

# Versions
set(LIGHTDM_KDE_VERSION_MAJOR 6)
set(LIGHTDM_KDE_VERSION_MINOR 1)
set(LIGHTDM_KDE_VERSION_PATCH 8)
set(LIGHTDM_KDE_VERSION ${LIGHTDM_KDE_VERSION_MAJOR}.${LIGHTDM_KDE_VERSION_MINOR}.${LIGHTDM_KDE_VERSION_PATCH})

enable_testing()

# directory where images will be saved so that the greeter has access to it,
# since it runs without privileges
if(NOT DEFINED GREETER_IMAGES_DIR)
    message(FATAL_ERROR "GREETER_IMAGES_DIR must be provided!")
endif()

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(KF6_MIN_VERSION 6.3.0)

find_package(ECM ${KF6_MIN_VERSION} REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules" ${ECM_MODULE_PATH})
include(ECMInstallIcons)
include(KDEInstallDirs)
include(KDECMakeSettings)
include(KDECompilerSettings NO_POLICY_SCOPE)

set(LIGHTDM_CONFIG_DIR "/etc/lightdm"
    CACHE PATH "Directory where LightDM configuration files are kept")
set(GREETER_DEFAULT_WALLPAPER "${CMAKE_INSTALL_PREFIX}/share/design/current/backgrounds/xdm.png"
    CACHE PATH "Path to image file")

find_package(X11 REQUIRED)
find_package(XCB REQUIRED)
find_package(XKB REQUIRED)

find_package(Qt6 CONFIG REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    DBus
    Qml
    Quick
    QuickWidgets
    QuickTest
    UiPlugin
    UiTools
    QuickControls2
    Core5Compat
    ShaderTools
    WaylandClientPrivate # for qt-wrappers of Wayland core objects
)

# Qt::WaylancClientPrivate imports Qt::GuiPrivate, which needs XKB::XKB target
add_library(XKB::XKB INTERFACE IMPORTED)

find_package(PkgConfig REQUIRED)
pkg_check_modules(liblightdm REQUIRED IMPORTED_TARGET liblightdm-gobject-1)
pkg_check_modules(gtk2 REQUIRED IMPORTED_TARGET gtk+-2.0)
pkg_check_modules(libei REQUIRED IMPORTED_TARGET libei-1.0)

find_package(KF6 ${KF6_MIN_VERSION} REQUIRED COMPONENTS
    IconThemes
    KCMUtils
    Package
    Config
    ConfigWidgets
    I18n
    Auth
    NetworkManagerQt
)

# KF6PulseAudioQt has its own versioning (1.x), so it cannot be found through
# the KF6 supermodule with the 6.3.0 minimum version.
find_package(KF6PulseAudioQt CONFIG REQUIRED)

find_package(Plasma REQUIRED)

find_package(Gettext REQUIRED)

add_compile_definitions(QT_DISABLE_DEPRECATED_BEFORE=0x060000 KF_NO_DEPRECATED)
add_compile_options(-Werror=pedantic)

include_directories(${CMAKE_CURRENT_BINARY_DIR})
configure_file(config.h.in ${CMAKE_CURRENT_BINARY_DIR}/config.h @ONLY)

add_subdirectory(liblightdm-qt)
add_subdirectory(greeter)
add_subdirectory(kcm)
add_subdirectory(themes)
add_subdirectory(tests)

find_package(KF6I18n CONFIG REQUIRED)
ki18n_install(po)

# Display feature summary
feature_summary(WHAT ALL FATAL_ON_MISSING_REQUIRED_PACKAGES)
