/// @file
/// @brief time_point to iso8601 string converter

#pragma once

#include "calendar.hxx"
#include "default_clock.hxx"
#include "to_time_t.hxx"
#include <chrono>
#include <cstdint>
#include <ctime>
#include <iomanip>
#include <locale>
#include <sstream>
#include <string>

namespace usagi
{
  namespace chrono
  {
    constexpr auto format_date_time = "%Y-%m-%dT%H:%M:%S";
    
    namespace detail
    {
      /// @brief SECOND_UNIT を表すのに必要な小数点以下の桁数
      template < typename SECOND_UNIT >
      constexpr auto get_sub_second_digits()
      {
        auto digits = 0;
        for ( std::intmax_t n = SECOND_UNIT::period::num; n < SECOND_UNIT::period::den; n *= 10 )
          ++digits;
        return digits;
      }
      
      /// @brief 秒未満を ".123" のような文字列にする。表せない端数は切り捨てる
      template < typename SECOND_UNIT >
      auto get_sub_second_string( const std::chrono::system_clock::time_point& t )
        -> std::string
      {
        using namespace std::chrono;
        constexpr auto digits = get_sub_second_digits< SECOND_UNIT >();
        
        if constexpr ( digits == 0 )
          return "";
        else
        {
          static_assert( digits <= 9, "SECOND_UNIT must not be finer than nanoseconds" );
          auto value = duration_cast< nanoseconds >( t - floor< seconds >( t ) ).count();
          for ( auto n = digits; n < 9; ++n )
            value /= 10;
          
          std::ostringstream s;
          s.imbue( std::locale::classic() );
          s << "." << std::setw( digits ) << std::setfill( '0' ) << value;
          return s.str();
        }
      }
      
      /// @brief "+09:00" のような時差の文字列にする
      inline auto get_time_zone_string( const std::chrono::seconds& difference )
        -> std::string
      {
        const auto is_negative = difference.count() < 0;
        const auto minutes = std::chrono::duration_cast< std::chrono::minutes >( is_negative ? -difference : difference ).count();
        
        std::ostringstream s;
        s.imbue( std::locale::classic() );
        s << ( is_negative ? "-" : "+" )
          << std::setfill( '0' )
          << std::setw( 2 ) << minutes / 60
          << ":"
          << std::setw( 2 ) << minutes % 60
          ;
        return s.str();
      }
    }
    
    /// @brief time_point to iso8601 string in GMT
    /// @tparam TIME_POINT time_point type
    /// @tparam SECOND_UNIT 出力する秒の細かさ。例えば std::chrono::milliseconds なら小数点以下 3 桁まで
    /// @param t time_point
    /// @return iso8601 string
    template
    < typename TIME_POINT = default_clock::time_point
    , typename SECOND_UNIT = std::chrono::seconds
    >
    auto to_string_iso8601_gmt
    ( const TIME_POINT& t = TIME_POINT::clock::now()
    )
    -> std::string
    {
      const auto st = detail::to_system_time_point( t );
      const auto gt = detail::to_gmt( to_time_t( st ) );
      std::ostringstream r;
      r << std::put_time( &gt, format_date_time )
        << detail::get_sub_second_string< SECOND_UNIT >( st )
        << "Z"
        ;
      return r.str();
    }
    
    /// @brief time_point to iso8601 string in the local time zone
    /// @note 名前は jst だが、実際には実行環境のタイムゾーンで出力する。時差は t の時点のもの (夏時間を含む)
    template
    < typename TIME_POINT = default_clock::time_point
    , typename SECOND_UNIT = std::chrono::seconds
    >
    auto to_string_iso8601_jst
    ( const TIME_POINT& t = TIME_POINT::clock::now()
    )
    -> std::string
    {
      const auto st = detail::to_system_time_point( t );
      const auto ct = to_time_t( st );
      const auto lt = detail::to_local( ct );
      std::ostringstream r;
      r << std::put_time( &lt, format_date_time )
        << detail::get_sub_second_string< SECOND_UNIT >( st )
        << detail::get_time_zone_string( detail::to_seconds( lt ) - detail::to_seconds( detail::to_gmt( ct ) ) )
        ;
      return r.str();
    }
    
    template
    < typename TIME_POINT = default_clock::time_point
    , typename SECOND_UNIT = std::chrono::seconds
    >
    [[deprecated ( "to use: to_string_iso8601_gmt" )]]
    auto to_string_iso8601
    ( const TIME_POINT& t = TIME_POINT::clock::now()
    )
    { return to_string_iso8601_gmt< TIME_POINT, SECOND_UNIT > ( t ); }
  }
}
