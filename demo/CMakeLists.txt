# PB Kit Demo: Testplugin mit den Bausteinbögen des Designschemas Alu v2 (nur zum Prüfen, nie veröffentlichen).
#
#   cmake -S demo -B demo/build -A x64
#   cmake --build demo/build --config Release --target PbKitDemoEditorSnapshot
#   $env:PB_DEMO_SHEET = "komponenten"   # komponenten | funktionsregler | neue-regler | kopf-presets | bauteile
#   $env:PB_LANG = "de"
#   demo\build\Release\PbKitDemoEditorSnapshot.exe bild.png dark
#
# Bilder aller Bögen in Hell und Dunkel: demo\snapshots.ps1 (legt sie neben die Soll-Bilder in demo\shots).
# Nimmt das Designsystem direkt aus "D:\Claude Projekte\Design System" (design\ und libs\JUCE), das Kit aus ..\kit.

cmake_minimum_required(VERSION 3.22)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
project(PbKitDemo VERSION 1.0.0)

set(PB_DESIGN_SYSTEM "${CMAKE_CURRENT_SOURCE_DIR}/../../Design System" CACHE PATH "Designsystem (design/ und libs/JUCE)")

add_subdirectory("${PB_DESIGN_SYSTEM}/libs/JUCE" juce)
include("${PB_DESIGN_SYSTEM}/design/DesignSystem.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/../kit/PbKit.cmake")

pb_add_plugin(PbKitDemo
    NAME        "PB Kit Demo"
    CODE        Pkdm
    CATEGORIES  Fx
    SOURCES     Source/DemoPlugin.cpp
    STRINGS     Source/Strings.cpp)

# Selbsttest der Kit-Formatierung (Werttexte), gegen den Shared-Code des Demo-Plugins gelinkt
add_executable(PbKitSelfTest Source/SelfTest.cpp)
target_link_libraries(PbKitSelfTest PRIVATE PbKitDemo)
target_compile_definitions(PbKitSelfTest PRIVATE $<TARGET_PROPERTY:PbKitDemo,COMPILE_DEFINITIONS>)
target_include_directories(PbKitSelfTest PRIVATE $<TARGET_PROPERTY:PbKitDemo,INCLUDE_DIRECTORIES>)
target_compile_features(PbKitSelfTest PRIVATE cxx_std_17)
if(MSVC)
    target_compile_options(PbKitSelfTest PRIVATE /utf-8)
endif()
add_test(NAME PbKitSelfTest COMMAND PbKitSelfTest)
