cmake_minimum_required(VERSION 3.20)
project(IbraSigilsLite LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

set(WEBVIEW2_DIR "" CACHE PATH "Path to Microsoft.Web.WebView2 build/native folder")
set(APP_VERSION "1.0.0" CACHE STRING "App version")
string(REPLACE "." ";" _v "${APP_VERSION}")
list(GET _v 0 V_MAJ)
list(GET _v 1 V_MIN)
list(GET _v 2 V_PAT)

add_executable(IbraSigils WIN32 src/main.cpp src/app.rc src/app.manifest)
target_compile_definitions(IbraSigils PRIVATE UNICODE _UNICODE NOMINMAX)
target_compile_options(IbraSigils PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/utf-8 /W3 /EHsc>)
configure_file(src/version.h.in ${CMAKE_CURRENT_BINARY_DIR}/gen/version.h @ONLY)
target_include_directories(IbraSigils PRIVATE ${WEBVIEW2_DIR}/include src ${CMAKE_CURRENT_BINARY_DIR}/gen)
target_link_libraries(IbraSigils PRIVATE
  ${WEBVIEW2_DIR}/x64/WebView2LoaderStatic.lib
  version ole32 shell32 uuid dwmapi advapi32)
