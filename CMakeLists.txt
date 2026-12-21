cmake_minimum_required(VERSION 3.19)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(APPLICATION_NAME "AITranslator")
project(${APPLICATION_NAME} VERSION 0.1.1 LANGUAGES CXX)

if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(VER_FULL "${PROJECT_VERSION}.0")
string(REPLACE "." ";" VER_LIST ${VER_FULL})
list(GET VER_LIST 0 VER_MAJOR)
list(GET VER_LIST 1 VER_MINOR)
list(GET VER_LIST 2 VER_PATCH)
list(GET VER_LIST 3 VER_TWEAK)

set(APPLICATION_VERSION_RC "${VER_MAJOR},${VER_MINOR},${VER_PATCH},${VER_TWEAK}")

set(APPLICATION_NAME ${APPLICATION_NAME})
set(APPLICATION_VERSION "${VER_FULL}")
set(APPLICATION_COMPANY "Typestart")
set(APPLICATION_PRODUCT ${APPLICATION_NAME})
set(APPLICATION_COPYRIGHT "Ivan <mail@typestart.ru>")
set(APPLICATION_DESCRIPTION "AI Image Activity - переводчик использующий LLM, скриншот, OCR, перевод")
string(MD5 APPLICATION_NAME_HASH "${APPLICATION_NAME}.${PROJECT_VERSION}")

add_compile_definitions(
    APPLICATION_NAME="${APPLICATION_NAME}"
    APPLICATION_VERSION="${VER_FULL}"
    APPLICATION_COMPANY="${APPLICATION_COMPANY}"
    APPLICATION_PRODUCT="${APPLICATION_PRODUCT}"
    APPLICATION_COPYRIGHT="${APPLICATION_COPYRIGHT}"
    APPLICATION_DESCRIPTION="${APPLICATION_DESCRIPTION}"
)




find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Network LinguistTools)
qt_standard_project_setup()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin/$<LOWER_CASE:$<CONFIG>>)

qt_add_executable(${APPLICATION_NAME}
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    res.qrc
    actionmenu.cpp actionmenu.h llm.cpp llm.h mousebuttonhook.cpp mousebuttonhook.h screencapture.cpp screencapture.h
    floatingwindow.cpp floatingwindow.h
    widgetnetworkparam.h widgetnetworkparam.cpp widgetnetworkparam.ui
    promptfolderwatcher.h promptfolderwatcher.cpp
    rectanglegrabber.h rectanglegrabber.cpp
    widgetaction.h widgetaction.cpp widgetaction.ui
    comboboxactionlist.h comboboxactionlist.cpp
    restrictedkeysequenceedit.h restrictedkeysequenceedit.cpp
    globals.h globals.cpp
    action.h action.cpp
    app.h app.cpp
    .gitignore




)

qt_add_translations(
    TARGETS ${APPLICATION_NAME}
    TS_FILES ${APPLICATION_NAME}_ru_RU.ts
)


if(WIN32)
    set_target_properties(${APPLICATION_NAME} PROPERTIES WIN32_EXECUTABLE ON)
    target_sources(${APPLICATION_NAME} PRIVATE
        QHotkey/qhotkey.cpp
        QHotkey/qhotkey.h
        QHotkey/qhotkey_p.h
        QHotkey/qhotkey_win.cpp )
endif()



if(WIN32)
    set(APPLICATION_ICON "${CMAKE_CURRENT_SOURCE_DIR}/png/notepad.ico")
    file(TO_NATIVE_PATH "${APPLICATION_ICON}" APP_ICON_NATIVE)
    string(REPLACE "\\" "\\\\" APP_ICON_RC "${APP_ICON_NATIVE}")

    set(RC_CONTENT "
#pragma code_page(65001)
#include <windows.h>

IDI_ICON1 ICON DISCARDABLE \"${APP_ICON_RC}\"

VS_VERSION_INFO VERSIONINFO
FILEVERSION ${APPLICATION_VERSION_RC}
PRODUCTVERSION ${APPLICATION_VERSION_RC}
FILEFLAGSMASK 0x3fL
#ifdef _DEBUG
 FILEFLAGS 0x1L
#else
 FILEFLAGS 0x0L
#endif
 FILEOS 0x4L
 FILETYPE 0x1L
 FILESUBTYPE 0x0L
BEGIN
    BLOCK \"StringFileInfo\"
    BEGIN
        BLOCK \"041904b0\"
        BEGIN
            VALUE \"CompanyName\", \"${APPLICATION_COMPANY}\"
            VALUE \"FileDescription\", \"${APPLICATION_DESCRIPTION}\"
            VALUE \"FileVersion\", \"${VER_FULL}\"
            VALUE \"InternalName\", \"${APPLICATION_NAME}\"
            VALUE \"LegalCopyright\", \"Сухарев Иван. Copyright (C) 2025\"
            VALUE \"OriginalFilename\", \"${APPLICATION_NAME}.exe\"
            VALUE \"ProductName\", \"${APPLICATION_NAME}\"
            VALUE \"ProductVersion\", \"${VER_FULL}\"
        END
    END
    BLOCK \"VarFileInfo\"
    BEGIN
        VALUE \"Translation\", 0x419, 1200
    END
END
")
set(RC_FILE_PATH "${CMAKE_CURRENT_BINARY_DIR}/project_info.rc")
file(WRITE "${RC_FILE_PATH}" "${RC_CONTENT}")

target_sources(${APPLICATION_NAME} PRIVATE ${RC_FILE_PATH})
endif()

































target_link_libraries(${APPLICATION_NAME}
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::Network
)


if(WIN32)
    set(_platform_dir "windows")
elseif(UNIX)
    set(_platform_dir "linux")
endif()


set(BIN_OUTPUT ${CMAKE_SOURCE_DIR}/${_platform_dir}/release)

set_target_properties(${APPLICATION_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/${_platform_dir}/$<LOWER_CASE:$<CONFIG>>"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/${_platform_dir}/$<LOWER_CASE:$<CONFIG>>"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/${_platform_dir}/$<LOWER_CASE:$<CONFIG>>"
)


install(TARGETS ${APPLICATION_NAME}
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET ${APPLICATION_NAME}
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})



if(WIN32)

if("${CMAKE_BUILD_TYPE}" STREQUAL "Release")
    find_program(WINDEPLOYQT windeployqt)
    if(WINDEPLOYQT)

        add_custom_command(TARGET ${APPLICATION_NAME} POST_BUILD
            COMMAND "${WINDEPLOYQT}" "$<TARGET_FILE:${APPLICATION_NAME}>"
            COMMENT "Running windeployqt..."
        )

    endif()
endif()

file(WRITE ${APPLICATION_NAME}.iss
"
#define MyAppName \"${APPLICATION_NAME}\"
#define MyAppVersion \"${APPLICATION_VERSION}\"
#define MyAppPublisher \"${APPLICATION_COMPANY}\"
#define MyAppURL \"https://typestart.ru\"
#define MyAppExeName \"${APPLICATION_NAME}.exe\"
[Setup]
AppId={{${APPLICATION_NAME_HASH}}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName}-{#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
AppSupportURL={#MyAppURL}
AppUpdatesURL={#MyAppURL}
DefaultDirName={autopf}\\{#MyAppName}
DisableDirPage=yes
DefaultGroupName={#MyAppPublisher}
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=commandline
OutputDir=${CMAKE_CURRENT_SOURCE_DIR}
OutputBaseFilename=${APPLICATION_NAME}-x64-${APPLICATION_VERSION}
Compression=lzma
SolidCompression=yes
WizardStyle=modern
[Files]
Source: \"${BIN_OUTPUT}\\{#MyAppExeName}\"; DestDir: \"{app}\"; Flags: ignoreversion
Source: \"${BIN_OUTPUT}\\*\"; DestDir: \"{app}\"; Flags: ignoreversion recursesubdirs createallsubdirs
[Languages]
Name: \"russian\"; MessagesFile: \"compiler:Languages\\Russian.isl\"
[Tasks]
Name: \"desktopicon\"; Description: \"{cm:CreateDesktopIcon}\"; GroupDescription: \"{cm:AdditionalIcons}\"; Flags: unchecked
[Icons]
Name: \"{group}\\{#MyAppName}\"; Filename: \"{app}\\{#MyAppExeName}\"
Name: \"{group}\\{cm:UninstallProgram,{#MyAppName}}\"; Filename: \"{uninstallexe}\"
Name: \"{autodesktop}\\{#MyAppName}\"; Filename: \"{app}\\{#MyAppExeName}\"; Tasks: desktopicon
[Run]
Filename: \"{app}\\{#MyAppExeName}\"; Description: \"{cm:LaunchProgram,{#StringChange(MyAppName, '&', '&&')}}\"; Flags: nowait postinstall skipifsilent
")


endif()







