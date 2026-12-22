/// @file
/// @brief 暦の計算と、スレッドセーフな std::gmtime / std::localtime

#pragma once

#include <chrono>
#include <cstdint>
#include <ctime>
#include <stdexcept>

namespace usagi
{
  namespace chrono
  {
    namespace detail
    {
      /// @brief 時差を考えずに tm の年月日時分秒を 1970-01-01T00:00:00 からの秒数へ変換
      /// @note std::mktime と異なり、環境のタイムゾーンや夏時間に影響されない
      /// @reference http://howardhinnant.github.io/date_algorithms.html#days_from_civil
      inline auto to_seconds( const std::tm& t )
        -> std::chrono::seconds
      {
        const auto m = t.tm_mon + 1;
        const auto y = static_cast< std::int64_t >( t.tm_year ) + 1900 - ( m <= 2 ? 1 : 0 );
        const auto era = ( y >= 0 ? y : y - 399 ) / 400;
        const auto year_of_era = y - era * 400;
        const auto day_of_year = ( 153 * ( m + ( m > 2 ? -3 : 9 ) ) + 2 ) / 5 + t.tm_mday - 1;
        const auto day_of_era = year_of_era * 365 + year_of_era / 4 - year_of_era / 100 + day_of_year;
        const auto days = era * 146097 + day_of_era - 719468;
        return std::chrono::seconds( ( ( days * 24 + t.tm_hour ) * 60 + t.tm_min ) * 60 + t.tm_sec );
      }
      
      inline auto to_gmt( const std::time_t t )
        -> std::tm
      {
        std::tm r{ };
#ifdef _WIN32
        if ( gmtime_s( &r, &t ) != 0 )
#else
        if ( not gmtime_r( &t, &r ) )
#endif
          throw std::runtime_error( "cannot convert to GMT" );
        return r;
      }
      
      inline auto to_local( const std::time_t t )
        -> std::tm
      {
        std::tm r{ };
#ifdef _WIN32
        if ( localtime_s( &r, &t ) != 0 )
#else
        if ( not localtime_r( &t, &r ) )
#endif
          throw std::runtime_error( "cannot convert to local time" );
        return r;
      }
    }
  }
}
