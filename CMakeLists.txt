cmake_minimum_required(VERSION 3.21)

project(MCO_PROJECT
        LANGUAGES CXX
        DESCRIPTION "Composable C++23 monadic combinators for free monoid binary operations."
        HOMEPAGE_URL "https://github.com/Konvt/mco")

include(CMakePackageConfigHelpers)

add_library(mco INTERFACE)
add_library(mco::mco ALIAS mco)

target_compile_features(mco INTERFACE cxx_std_23)
target_include_directories(
  mco INTERFACE
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)

if(PROJECT_IS_TOP_LEVEL)
  file(GLOB DEMO_SOURCES CONFIGURE_DEPENDS "demo/*.cpp")
  foreach(source IN LISTS DEMO_SOURCES)
    get_filename_component(demo_name ${source} NAME_WE)
    add_executable(${demo_name} ${source})
    target_link_libraries(${demo_name} PRIVATE mco)

    target_compile_options(${demo_name} PRIVATE
      $<$<CXX_COMPILER_ID:MSVC>:/Za;/permissive->
      $<$<OR:$<CXX_COMPILER_ID:GNU>,$<CXX_COMPILER_ID:Clang>>:-pedantic-errors>)

    set_target_properties(${demo_name} PROPERTIES EXCLUDE_FROM_ALL TRUE)
    list(APPEND DEMO_TARGETS ${demo_name})
  endforeach()
  add_custom_target(demos DEPENDS ${DEMO_TARGETS})
endif()

set_property(TARGET mco PROPERTY LICENSE "MIT")
