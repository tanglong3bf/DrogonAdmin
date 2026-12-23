cmake_minimum_required(VERSION 3.12)

set(PROJ_VER_MAJOR 0)
set(PROJ_VER_MINOR 8)
set(PROJ_VER_PATCH 1)
set(PROJECT_VERSION "${PROJ_VER_MAJOR}.${PROJ_VER_MINOR}.${PROJ_VER_PATCH}")

project(
  DrogonAdminBackend
  VERSION ${PROJECT_VERSION}
  LANGUAGES CXX)

add_compile_definitions(
  VER_MAJOR=${PROJ_VER_MAJOR} VER_MINOR=${PROJ_VER_MINOR}
  VER_PATCH=${PROJ_VER_PATCH} VER_STR="${PROJECT_VERSION}")

set(CMAKE_CXX_STANDARD 20)

set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(${PROJECT_NAME} main.cc)

find_package(Drogon CONFIG REQUIRED)
find_package(Freetype REQUIRED)
target_link_libraries(${PROJECT_NAME} PRIVATE Drogon::Drogon Freetype::Freetype)

message(STATUS "use c++20")

file(
  GLOB_RECURSE
  BACKEND_SRC
  CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/adapter/*.cc"
  "${CMAKE_CURRENT_SOURCE_DIR}/adapter/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/application/*.cc"
  "${CMAKE_CURRENT_SOURCE_DIR}/application/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/domain/*.cc"
  "${CMAKE_CURRENT_SOURCE_DIR}/domain/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/common/*.cc"
  "${CMAKE_CURRENT_SOURCE_DIR}/common/*.cpp")
# 排除 插件自带的测试程序（含独立 main，会与入口冲突）
list(FILTER BACKEND_SRC EXCLUDE REGEX "/test/")

include_directories("./")
include_directories("./common/util/plugins")
include_directories("./common/util/third_party")

target_sources(${PROJECT_NAME} PRIVATE ${BACKEND_SRC})

file(COPY config.json DESTINATION ${CMAKE_BINARY_DIR})
file(COPY resources/fonts/DejaVuSansMono.ttf
     DESTINATION ${CMAKE_BINARY_DIR}/resources/fonts/)
