#include "check.hxx"

#include <sstream>

// 出力先を差し替えて内容を検査する
inline std::ostringstream log_output;
#define USAGI_LOG_EASY_LOGGER_OUT ::log_output

#include <usagi/log/easy_logger.hxx>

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

  // 経過時間の起点は翻訳単位によらず共通
  CHECK( another_start_time_address() == static_cast< const void* >( &usagi::log::easy_logger::global_start_time ) );

  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
