/// @file
/// @brief time zone difference

#pragma once

#include "calendar.hxx"
#include <chrono>
#include <ctime>

namespace usagi
{
  namespace chrono
  {
    /// @brief 実行環境のタイムゾーンの、標準時での UTC との時差を得る
    /// @note 夏時間は含まない。ある時刻での実際の時差は to_string_iso8601_jst が内部で求めている
    template < typename T = std::chrono::minutes >
    static auto time_zone_difference()
    {
      const auto current_time = std::time( nullptr );
      auto utc_tm = detail::to_gmt( current_time );
      const auto utc_time = std::mktime( &utc_tm );
      return std::chrono::duration_cast< T >
        ( std::chrono::duration< double >( std::difftime( current_time, utc_time ) )
        );
    }
  }
}
