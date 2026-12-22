cmake_minimum_required( VERSION 3.25...4.2 )

project( usagi VERSION 2.0.0 LANGUAGES CXX )

option( USAGI_BUILD_TESTS             "標準ライブラリーだけで動く機能のテストをビルドする" ${PROJECT_IS_TOP_LEVEL} )
option( USAGI_BUILD_INTEGRATION_TESTS "picojson, Dear ImGui, cereal, GLM との連携のテストもビルドする ( 無ければダウンロードする )" OFF )
option( USAGI_BUILD_EXAMPLES          "例をビルドする" OFF )

# ヘッダーオンリーのライブラリー
# 使う側: target_link_libraries( your_target PRIVATE usagi::usagi )
include( GNUInstallDirs )
include( CMakePackageConfigHelpers )

add_library( usagi INTERFACE )
add_library( usagi::usagi ALIAS usagi )
target_compile_features( usagi INTERFACE cxx_std_23 )
target_include_directories( usagi INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

set( USAGI_CMAKE_DIR ${CMAKE_INSTALL_DATADIR}/usagi/cmake )
write_basic_package_version_file( ${CMAKE_CURRENT_BINARY_DIR}/usagi-config-version.cmake COMPATIBILITY SameMajorVersion ARCH_INDEPENDENT )
install( DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR} )
install( TARGETS usagi EXPORT usagi-config )
install( EXPORT usagi-config NAMESPACE usagi:: DESTINATION ${USAGI_CMAKE_DIR} )
install( FILES ${CMAKE_CURRENT_BINARY_DIR}/usagi-config-version.cmake DESTINATION ${USAGI_CMAKE_DIR} )

if( MSVC )
  set( USAGI_DEVELOPMENT_FLAGS /utf-8 /W4 /WX /permissive- /EHsc /external:anglebrackets /external:W0 )
else()
  set( USAGI_DEVELOPMENT_FLAGS -Wall -Wextra -Wpedantic -Werror )
endif()

if( USAGI_BUILD_EXAMPLES OR USAGI_BUILD_TESTS )
  find_package( Threads REQUIRED )
endif()

if( USAGI_BUILD_INTEGRATION_TESTS )
  include( cmake/dependencies.cmake )
endif()

if( USAGI_BUILD_EXAMPLES )
  set( examples circular_tile easy_logger geo mutex wake_ptr yieldable_task_system )
  if( USAGI_BUILD_INTEGRATION_TESTS )
    list( APPEND examples jsonrpc20 )
  endif()
  foreach( name IN LISTS examples )
    add_executable( example_${name} example/${name}.cxx )
    target_link_libraries( example_${name} PRIVATE usagi::usagi Threads::Threads )
    target_compile_options( example_${name} PRIVATE ${USAGI_DEVELOPMENT_FLAGS} )
  endforeach()
  if( USAGI_BUILD_INTEGRATION_TESTS )
    target_link_libraries( example_jsonrpc20 PRIVATE usagi_test_picojson )
  endif()
endif()

if( USAGI_BUILD_TESTS )
  enable_testing()
  add_subdirectory( tests )
endif()
