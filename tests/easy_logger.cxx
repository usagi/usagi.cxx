#include "check.hxx"

#include <sstream>

// 出力先を差し替えて内容を検査する
inline std::ostringstream log_output;
#define USAGI_LOG_EASY_LOGGER_OUT ::log_output

#include <usagi/log/easy_logger.hxx>

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <string>

// もう 1 つの翻訳単位から
auto log_from_another_translation_unit() -> void;
auto another_start_time_address() -> const void*;

auto main() -> int
{
  LOGI << "info" << ' ' << 123;
  LOGD << "debug";
  LOGW << "warn";
  LOGE << "error";
  log_from_another_translation_unit();

  const auto s = log_output.str();
  CHECK( s.find( " [ info  ]\tinfo 123\t" ) != std::string::npos );
  CHECK( s.find( " [ debug ]\tdebug\t" ) != std::string::npos );
  CHECK( s.find( " [ warn  ]\twarn\t" ) != std::string::npos );
  CHECK( s.find( " [ error ]\terror\t" ) != std::string::npos );
  CHECK( s.find( "easy_logger.cxx" ) != std::string::npos );
  CHECK( s.find( "another\t" ) != std::string::npos );

  // 行の書式: 色、経過秒、本文、ファイル、行、関数
  const auto lines = std::count( s.cbegin(), s.cend(), '\n' );
  CHECK_EQ( lines, std::ptrdiff_t( 5 ) );
  CHECK( s.starts_with( "[ " ) );
  CHECK_EQ( s.find( " ]\t [ info  ]" ), std::string( "[ " ).size() + 16 );
  CHECK( s.find( "\x1b[31m[ " ) != std::string::npos );
  CHECK( s.find( "\x1b[0m\n" ) != std::string::npos );
  
  // 経過時間の起点は翻訳単位によらず共通
  CHECK( another_start_time_address() == static_cast< const void* >( &usagi::log::easy_logger::global_start_time ) );

  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
