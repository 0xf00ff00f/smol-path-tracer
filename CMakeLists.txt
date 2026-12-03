cmake_minimum_required(VERSION 4.5)
project(smol_path_tracer)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_MODULE_STD ON)

find_package(Vulkan REQUIRED)
find_program(GLSLANG_VALIDATOR glslangValidator REQUIRED)

find_path(RENDERDOC_INCLUDE_DIR "renderdoc_app.h"
          HINTS "$ENV{HOME}/opt/renderdoc/include")
message(STATUS "RENDERDOC_INCLUDE_DIR=${RENDERDOC_INCLUDE_DIR}")
if(RENDERDOC_INCLUDE_DIR STREQUAL "RENDERDOC_INCLUDE_DIR-NOTFOUND")
  set(USE_RENDERDOC FALSE)
else()
  set(USE_RENDERDOC TRUE)
endif()

function(add_shaders TARGET_NAME)
  foreach(SHADER_SOURCE ${ARGN})
    set(SHADER_BINARY ${CMAKE_BINARY_DIR}/${SHADER_SOURCE}.spv)
    add_custom_command(
      OUTPUT ${SHADER_BINARY}
      COMMAND ${GLSLANG_VALIDATOR} -gVS -V --target-env vulkan1.2
              ${CMAKE_SOURCE_DIR}/${SHADER_SOURCE} -o ${SHADER_BINARY}
      DEPENDS ${PROJECT_SOURCE_DIR}/${SHADER_SOURCE})
    list(APPEND ${TARGET_NAME}_SHADER_BINARIES ${SHADER_BINARY})
  endforeach(SHADER_SOURCE)
  add_custom_target(${TARGET_NAME}_compile_shaders
                    DEPENDS ${${TARGET_NAME}_SHADER_BINARIES})
  add_dependencies(${TARGET_NAME} ${TARGET_NAME}_compile_shaders)
endfunction()

add_library(gpu)
target_sources(gpu PUBLIC FILE_SET CXX_MODULES FILES gpu.cpp)
target_link_libraries(gpu PRIVATE Vulkan::Vulkan)

add_library(vecmath)
target_sources(vecmath PUBLIC FILE_SET CXX_MODULES FILES vecmath.cpp)

add_library(mesh)
target_sources(mesh PUBLIC FILE_SET CXX_MODULES FILES mesh.cpp)
target_link_libraries(mesh PUBLIC vecmath)

if(USE_RENDERDOC)
  add_library(renderdoc)
  target_sources(renderdoc PUBLIC FILE_SET CXX_MODULES FILES renderdoc.cpp)
  target_include_directories(renderdoc PRIVATE ${RENDERDOC_INCLUDE_DIR})
endif()

add_library(pathtracer)
target_sources(pathtracer PUBLIC FILE_SET CXX_MODULES FILES pathtracer.cpp)
target_link_libraries(pathtracer PUBLIC mesh PRIVATE gpu)
if(USE_RENDERDOC)
  target_link_libraries(pathtracer PRIVATE renderdoc)
  target_compile_definitions(pathtracer PRIVATE USE_RENDERDOC)
endif()
add_shaders(pathtracer pathtrace.comp)

add_executable(simple simple.cpp)
target_link_libraries(simple PRIVATE gpu)
if(USE_RENDERDOC)
  target_link_libraries(simple PRIVATE renderdoc)
  target_compile_definitions(simple PRIVATE USE_RENDERDOC)
endif()
add_shaders(simple simple.comp)

add_executable(devaddr devaddr.cpp)
target_link_libraries(devaddr PRIVATE gpu)
if(USE_RENDERDOC)
  target_link_libraries(devaddr PRIVATE renderdoc)
  target_compile_definitions(devaddr PRIVATE USE_RENDERDOC)
endif()
add_shaders(devaddr devaddr.comp)

add_executable(raycast raycast.cpp)
target_link_libraries(raycast PRIVATE gpu)
if(USE_RENDERDOC)
  target_link_libraries(raycast PRIVATE renderdoc)
  target_compile_definitions(raycast PRIVATE USE_RENDERDOC)
endif()
add_shaders(raycast raycast.comp)

add_executable(render render.cpp)
target_link_libraries(render PRIVATE pathtracer)
