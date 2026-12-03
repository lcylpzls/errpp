cmake_minimum_required(VERSION 3.28)
project(errpp VERSION 0.1.0 LANGUAGES C CXX)

# 语言基线：C++20 与 C++23 都支持，用 -DERRPP_CXX_STANDARD=20 切换。
set(ERRPP_CXX_STANDARD 23 CACHE STRING "C++ 标准版本（20 或 23）")
set(CMAKE_CXX_STANDARD ${ERRPP_CXX_STANDARD})
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

# 源码含中文注释（UTF-8 无 BOM），MSVC 必须显式声明编码。
if(MSVC)
  add_compile_options(/utf-8)
endif()

# 第三方：json++ 封装（vendored）。yyjson.c 按 C 编译，单独成库，
# 不套用本项目的告警等级，避免第三方告警淹没本项目构建输出。
add_library(errpp_jsonpp_vendor STATIC third_party/jsonpp/yyjson.c)
target_include_directories(errpp_jsonpp_vendor SYSTEM PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/third_party/jsonpp>)
set_target_properties(errpp_jsonpp_vendor PROPERTIES C_STANDARD 99)

add_library(errpp STATIC src/kind.cc src/error.cc src/aggregate.cc src/expected.cc
  src/json.cc src/observe.cc src/backtrace.cc)
target_include_directories(errpp PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>)
target_link_libraries(errpp PRIVATE errpp_jsonpp_vendor)

if(MSVC)
  target_compile_options(errpp PRIVATE /W4)
  # 公开头文件含中文注释（UTF-8 无 BOM），下游也必须按 UTF-8 解析，
  # 否则 MSVC 会按本地代码页解读，可能把注释的尾字节和下一行粘在一起。
  target_compile_options(errpp INTERFACE /utf-8)
else()
  target_compile_options(errpp PRIVATE -Wall -Wextra)
endif()

# 安装与包配置：让下游可以直接 find_package(errpp)。
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

install(TARGETS errpp errpp_jsonpp_vendor
  EXPORT errppTargets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT errppTargets
  FILE errppTargets.cmake
  NAMESPACE errpp::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/errpp)

configure_package_config_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/cmake/errppConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/errppConfig.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/errpp)
write_basic_package_version_file(
  ${CMAKE_CURRENT_BINARY_DIR}/errppConfigVersion.cmake
  VERSION ${PROJECT_VERSION}
  COMPATIBILITY SameMajorVersion)
install(FILES
  ${CMAKE_CURRENT_BINARY_DIR}/errppConfig.cmake
  ${CMAKE_CURRENT_BINARY_DIR}/errppConfigVersion.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/errpp)

option(ERRPP_BUILD_TESTS "构建测试" ON)
if(ERRPP_BUILD_TESTS)
  enable_testing()

  # 测试框架：GoogleTest（锁定 v1.15.2）。
  # 优先用仓库内 vendored 的源码包，保证构建期不联网；
  # 包缺失时回退到官方 URL（需要网络）。
  include(FetchContent)
  set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
  set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
  set(_errpp_gtest_local
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/googletest/googletest-1.15.2.tar.gz)
  if(EXISTS ${_errpp_gtest_local})
    FetchContent_Declare(googletest
      URL ${_errpp_gtest_local}
      URL_HASH
        SHA256=7B42B4D6ED48810C5362C265A17FAEBE90DC2373C885E5216439D37927F02926)
  else()
    message(STATUS "errpp: 未找到 vendored googletest，改为联网下载")
    FetchContent_Declare(googletest
      URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz)
  endif()
  FetchContent_MakeAvailable(googletest)

  find_package(Threads REQUIRED)

  # 普通用例：一个源文件一个目标。
  set(ERRPP_SIMPLE_TESTS
    kind_test error_test aggregate_test expected_test format_test
    observe_test try_test backtrace_test thread_test alloc_test)
  foreach(_t ${ERRPP_SIMPLE_TESTS})
    add_executable(${_t} tests/${_t}.cc)
    target_link_libraries(${_t} PRIVATE errpp GTest::gtest_main)
    target_include_directories(${_t} PRIVATE tests)
    add_test(NAME ${_t} COMMAND ${_t})
  endforeach()

  # 并发用例需要线程库。
  target_link_libraries(thread_test PRIVATE Threads::Threads)

  # 线格式回读用例需要 JSON 后端；回读只允许出现在 tests/ 内。
  add_executable(json_test tests/json_test.cc)
  target_link_libraries(json_test PRIVATE errpp errpp_jsonpp_vendor
    GTest::gtest_main)
  target_include_directories(json_test PRIVATE tests)
  add_test(NAME json_test COMMAND json_test)

  # 跨 TU 静态初始化用例：三个源文件构成一个目标。
  add_executable(static_init_test tests/static_init_test.cc
    tests/static_init_a.cc tests/static_init_b.cc)
  target_link_libraries(static_init_test PRIVATE errpp GTest::gtest_main)
  target_include_directories(static_init_test PRIVATE tests)
  add_test(NAME static_init_test COMMAND static_init_test)
endif()
