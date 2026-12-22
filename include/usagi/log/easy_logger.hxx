/// @file
/// @brief すぐ使える実用的な簡易ロガー
/// @description LOGI, LOGD, LOGW, LOGE の4つのマクロが定義され、それぞれをログ出力ストリームと見做して LOGI << "hoge"; のように使う。
/// LOGI ... info  レベルのログメッセージ出力（白色）
/// LOGD ... debug レベルのログメッセージ出力（緑色）
/// LOGW ... warn  レベルのログメッセージ出力（黄色）
/// LOGE ... error レベルのログメッセージ出力（赤色）
/// @note
/// (a): 時間計測には既定で usagi::chrono::default_clock ( = std::chrono::steady_clock ) を使用する。USAGI_LOG_EASY_LOGGER_CLOCK_TYPE を事前に定義しておくと他の時計に置き換え可能。
/// (b): 1 件のログは std::osyncstream で出力するため、複数のスレッドから同時に出力しても途中で混ざらない。
/// (c): DISABLE_USAGI_LOG_EASY_LOGGER が定義されている場合、全てのログ出力は事実上無効になる。
/// USAGI_LOG_EASY_LOGGER_GET_{ FUNCTION | FILE | LINE } を事前に定義しておくとユーザー定義の何かそういうものに置き換え可能。（ "" をユーザー定義すれば出力から消す事も可能。 ）
/// USAGI_LOG_EASY_LOGGER_{INFO|DEBUG|WARN|ERROR}_PREFIX を事前に定義しておくと [ info ] 的な部分をユーザー定義に置き換え可能。（ "" をユーザー定義すれば出力から消す事も可能。 ）

#pragma once

#ifdef DISABLE_USAGI_LOG_EASY_LOGGER

#define LOGI ::usagi::log::easy_logger::log_null()
#define LOGD ::usagi::log::easy_logger::log_null()
#define LOGW ::usagi::log::easy_logger::log_null()
#define LOGE ::usagi::log::easy_logger::log_null()

#else

#ifndef USAGI_LOG_EASY_LOGGER_GET_FILE
  #define USAGI_LOG_EASY_LOGGER_GET_FILE __FILE__
#endif

#ifndef USAGI_LOG_EASY_LOGGER_GET_LINE
  #define USAGI_LOG_EASY_LOGGER_GET_LINE __LINE__
#endif

#ifndef USAGI_LOG_EASY_LOGGER_GET_FUNCTION
  #if defined( __clang__ ) || defined( __GNUC__ )
    #define USAGI_LOG_EASY_LOGGER_GET_FUNCTION __PRETTY_FUNCTION__
  #else
    #define USAGI_LOG_EASY_LOGGER_GET_FUNCTION __func__
  #endif
#endif

#ifndef USAGI_LOG_EASY_LOGGER_INFO_PREFIX
  #define USAGI_LOG_EASY_LOGGER_INFO_PREFIX  " [ info  ]\t"
#endif

#ifndef USAGI_LOG_EASY_LOGGER_DEBUG_PREFIX
  #define USAGI_LOG_EASY_LOGGER_DEBUG_PREFIX " [ debug ]\t"
#endif

#ifndef USAGI_LOG_EASY_LOGGER_WARN_PREFIX
  #define USAGI_LOG_EASY_LOGGER_WARN_PREFIX  " [ warn  ]\t"
#endif

#ifndef USAGI_LOG_EASY_LOGGER_ERROR_PREFIX
  #define USAGI_LOG_EASY_LOGGER_ERROR_PREFIX " [ error ]\t"
#endif


#define LOGI ::usagi::log::easy_logger::log_intermediate::make_info \
  ( USAGI_LOG_EASY_LOGGER_GET_FILE \
  , USAGI_LOG_EASY_LOGGER_GET_LINE \
  , USAGI_LOG_EASY_LOGGER_GET_FUNCTION \
  ) << USAGI_LOG_EASY_LOGGER_INFO_PREFIX
#define LOGD ::usagi::log::easy_logger::log_intermediate::make_debug\
  ( USAGI_LOG_EASY_LOGGER_GET_FILE \
  , USAGI_LOG_EASY_LOGGER_GET_LINE \
  , USAGI_LOG_EASY_LOGGER_GET_FUNCTION \
  ) << USAGI_LOG_EASY_LOGGER_DEBUG_PREFIX
#define LOGW ::usagi::log::easy_logger::log_intermediate::make_warn \
  ( USAGI_LOG_EASY_LOGGER_GET_FILE \
  , USAGI_LOG_EASY_LOGGER_GET_LINE \
  , USAGI_LOG_EASY_LOGGER_GET_FUNCTION \
  ) << USAGI_LOG_EASY_LOGGER_WARN_PREFIX
#define LOGE ::usagi::log::easy_logger::log_intermediate::make_error\
  ( USAGI_LOG_EASY_LOGGER_GET_FILE \
  , USAGI_LOG_EASY_LOGGER_GET_LINE \
  , USAGI_LOG_EASY_LOGGER_GET_FUNCTION \
  ) << USAGI_LOG_EASY_LOGGER_ERROR_PREFIX

#endif

#ifndef USAGI_LOG_EASY_LOGGER_CLOCK_TYPE
  #include "../chrono/default_clock.hxx"
  #define USAGI_LOG_EASY_LOGGER_CLOCK_TYPE ::usagi::chrono::default_clock
#endif

#ifndef USAGI_LOG_EASY_LOGGER_OUT
  #define USAGI_LOG_EASY_LOGGER_OUT ::std::cout
#endif

#ifndef USAGI_LOG_EASY_LOGGER_FLUSH
  #define USAGI_LOG_EASY_LOGGER_FLUSH ::std::flush
#endif

#include <chrono>
#include <cstddef>
#include <exception>
#include <format>
#include <iostream>
#include <source_location>
#include <sstream>
#include <syncstream>

namespace usagi::log::easy_logger
{
#ifdef DISABLE_USAGI_LOG_EASY_LOGGER
  
  struct log_null
  {
    template < typename T >
    auto operator<<( const T& ) const noexcept -> const log_null& { return *this; }
  };
  
#else
  
  inline const auto global_start_time = USAGI_LOG_EASY_LOGGER_CLOCK_TYPE::now();
  
  /// @brief LOGI などの 1 行分の出力を溜め、破棄される時にまとめて出力する
  class log_intermediate
  {
    std::ostringstream buffer;
    const char* const prefix;
    const char* const suffix;
    const char* const source;
    const std::size_t line;
    const char* const function;
    
    static constexpr auto reset  = "\x1b[0m";
    static constexpr auto green  = "\x1b[32m";
    static constexpr auto yellow = "\x1b[33m";
    static constexpr auto red    = "\x1b[31m";
    
    log_intermediate( const char* p, const char* s, const char* source_, const std::size_t line_, const char* function_ )
      : prefix( p )
      , suffix( s )
      , source( source_ )
      , line( line_ )
      , function( function_ )
    { }
    
  public:
    
    log_intermediate( const log_intermediate& ) = delete;
    auto operator=( const log_intermediate& ) -> log_intermediate& = delete;
    
    static auto make_info ( const char* s, const std::size_t l, const char* f ) { return log_intermediate( ""    , ""   , s, l, f ); }
    static auto make_debug( const char* s, const std::size_t l, const char* f ) { return log_intermediate( green , reset, s, l, f ); }
    static auto make_warn ( const char* s, const std::size_t l, const char* f ) { return log_intermediate( yellow, reset, s, l, f ); }
    static auto make_error( const char* s, const std::size_t l, const char* f ) { return log_intermediate( red   , reset, s, l, f ); }
    
    template < typename T >
    auto operator<<( const T& in )
      -> std::ostream&
    { return buffer << in; }
    
    ~log_intermediate() noexcept
    {
      try
      {
        const std::chrono::duration< double > elapsed = USAGI_LOG_EASY_LOGGER_CLOCK_TYPE::now() - global_start_time;
        std::osyncstream( USAGI_LOG_EASY_LOGGER_OUT )
          << std::format( "{}[ {:16.9f} ]\t{}\t{}\t{}\t{}{}\n", prefix, elapsed.count(), buffer.view(), source, line, function, suffix )
          << USAGI_LOG_EASY_LOGGER_FLUSH
          ;
      }
      // ログの失敗で本体を止めない
      catch ( const std::exception& e )
      { std::cerr << "\n\n<<<<<\nexception on " << std::source_location::current().function_name() << "\nwhat=" << e.what() << "\n>>>>>\n\n"; }
      catch ( ... )
      { std::cerr << "\n\n<<<<<\nexception on " << std::source_location::current().function_name() << "\nunknown\n>>>>>\n\n"; }
    }
  };
  
#endif
}
