cmake_minimum_required (VERSION 3.22)

project(automatapp
  LANGUAGES CXX
  VERSION 1.0.0
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(AUTOMATAPP_BUILD_UI "Build the Qt UI" ON)

add_subdirectory(core)
if(AUTOMATAPP_BUILD_UI)
  add_subdirectory(ui)
endif()
