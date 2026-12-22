/// @file
/// @brief time_point to iso8601 string converter
#pragma once

#include "time_zone_difference.hxx"
#include "to_time_t.hxx"

#include <chrono>
#include <format>
#include <string>

namespace usagi::chrono
{
  /// @brief time_point to iso8601 string in GMT
  /// @tparam TIME_POINT time_point type
  /// @tparam SECOND_UNIT 出力する秒の細かさ。例えば std::chrono::milliseconds なら小数点以下 3 桁まで。表せない端数は切り捨てる
  /// @param t time_point
  /// @return iso8601 string
  template
  < typename TIME_POINT = std::chrono::system_clock::time_point
  , typename SECOND_UNIT = std::chrono::seconds
  >
  auto to_string_iso8601_gmt( const TIME_POINT& t = TIME_POINT::clock::now() )
    -> std::string
  { return std::format( "{:%FT%T}Z", std::chrono::floor< SECOND_UNIT >( detail::to_system_time_point( t ) ) ); }
  
  /// @brief time_point to iso8601 string in the local time zone
  /// @note 時差は t の時点のもの ( 夏時間を含む )
  template
  < typename TIME_POINT = std::chrono::system_clock::time_point
  , typename SECOND_UNIT = std::chrono::seconds
  >
  auto to_string_iso8601_local( const TIME_POINT& t = TIME_POINT::clock::now() )
    -> std::string
  {
    using namespace std::chrono;
    const auto st = floor< SECOND_UNIT >( detail::to_system_time_point( t ) );
    const auto offset = duration_cast< minutes >( detail::get_local_offset( floor< seconds >( st ) ) );
    const auto magnitude = abs( offset ).count();
    return std::format( "{:%FT%T}{}{:02}:{:02}", st + offset, offset.count() < 0 ? '-' : '+', magnitude / 60, magnitude % 60 );
  }
  
  template
  < typename TIME_POINT = std::chrono::system_clock::time_point
  , typename SECOND_UNIT = std::chrono::seconds
  >
  [[deprecated( "名前に反して実行環境のタイムゾーンで出力するため、to_string_iso8601_local に改名した" )]]
  auto to_string_iso8601_jst( const TIME_POINT& t = TIME_POINT::clock::now() )
    -> std::string
  { return to_string_iso8601_local< TIME_POINT, SECOND_UNIT >( t ); }
}
