# Windows / MSVC build for full_quality_deposits.dll
# Same runtime and flags TesmioLoader uses for plugins (/MT, /O2, /LD).
#
# From a "x64 Native Tools Command Prompt for VS 2022", or after vcvars64:
#   cmake -S . -B cmake-out -G "Visual Studio 17 2022" -A x64
#   cmake --build cmake-out --config Release
# The DLL is copied back into this folder.

cmake_minimum_required(VERSION 3.16)
project(full_quality_deposits LANGUAGES CXX)

if(NOT WIN32)
  message(FATAL_ERROR "This plugin is a Windows DLL and must be built with MSVC.")
endif()

add_library(full_quality_deposits SHARED full_quality_deposits.cpp)
target_include_directories(full_quality_deposits PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_definitions(full_quality_deposits PRIVATE TSM_RELEASE_VERSION=0.4.6)
target_link_libraries(full_quality_deposits PRIVATE kernel32)

if(MSVC)
  set_property(TARGET full_quality_deposits PROPERTY
               MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
  target_compile_options(full_quality_deposits PRIVATE /O2 /W3 /EHsc)
endif()

add_custom_command(TARGET full_quality_deposits POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
          $<TARGET_FILE:full_quality_deposits>
          ${CMAKE_CURRENT_SOURCE_DIR}/full_quality_deposits.dll
  COMMENT "Copying full_quality_deposits.dll into the project folder")
