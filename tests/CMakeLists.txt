function( usagi_add_test name )
  add_executable( test_${name} ${ARGN} )
  target_link_libraries( test_${name} PRIVATE usagi::usagi Threads::Threads )
  target_compile_options( test_${name} PRIVATE ${USAGI_DEVELOPMENT_FLAGS} )
  if( MSVC )
    # 検査マクロには定数の条件式も渡す
    target_compile_options( test_${name} PRIVATE /wd4127 )
  endif()
  add_test( NAME ${name} COMMAND test_${name} )
endfunction()

usagi_add_test( chrono chrono.cxx )
usagi_add_test( flag flag.cxx )
usagi_add_test( memory memory.cxx )
usagi_add_test( misc misc.cxx )
usagi_add_test( easy_logger easy_logger.cxx easy_logger_another.cxx )
usagi_add_test( easy_logger_disabled easy_logger_disabled.cxx )
set_tests_properties( easy_logger_disabled PROPERTIES FAIL_REGULAR_EXPRESSION "." )

# どのヘッダーも、それだけを読み込んでコンパイルできること
set( standalone_headers
  base64
  chrono
  chrono/calendar
  chrono/default_clock
  chrono/from_iso8601
  chrono/time_zone_difference
  chrono/to_string_iso8601
  chrono/to_time_t
  chrono/windows_query_performance_counter_clock
  compiler
  container/indices_2d
  environment
  environment_special_support
  environment_special_support/ciso646
  environment_special_support/emscripten
  environment_special_support/use_math_defines
  environment_special_support/windows
  environment_special_support/winsock
  flag
  flag/wrapper
  http/constant
  iterator
  log/easy_logger
  math/circular_modulus
  memory
  memory/array_elementsof
  memory/elementsof
  memory/offsetof
  memory/wake_ptr
  mutex
  mutex/read_write_mutex
  url_encode
)

set( standalone_sources )
foreach( header IN LISTS standalone_headers )
  string( REPLACE "/" "_" name ${header} )
  set( source ${CMAKE_CURRENT_BINARY_DIR}/standalone/${name}.cxx )
  # 2 回読み込んでも問題ないことも確かめる
  file( GENERATE OUTPUT ${source} CONTENT "#include <usagi/${header}.hxx>\n#include <usagi/${header}.hxx>\n" )
  list( APPEND standalone_sources ${source} )
endforeach()

add_library( test_standalone_headers OBJECT ${standalone_sources} )
target_link_libraries( test_standalone_headers PRIVATE usagi::usagi )
target_compile_options( test_standalone_headers PRIVATE ${USAGI_DEVELOPMENT_FLAGS} )
