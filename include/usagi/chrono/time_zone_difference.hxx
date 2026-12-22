/// @file
/// @brief time zone difference
#pragma once

#include <chrono>
#include <ctime>
#include <stdexcept>

namespace usagi::chrono
{
  namespace detail
  {
    /// @brief スレッドセーフな std::localtime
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
    
    /// @brief t の時点での、実行環境のタイムゾーンの UTC との時差 ( 夏時間を含む )
    /// @note 環境変数 TZ に従うように、std::chrono::current_zone ではなく C の関数を使う
    inline auto get_local_offset( const std::chrono::sys_seconds t )
      -> std::chrono::seconds
    {
      using namespace std::chrono;
      const auto l = to_local( system_clock::to_time_t( t ) );
      const auto days = sys_days( year( l.tm_year + 1900 ) / month( static_cast< unsigned >( l.tm_mon + 1 ) ) / day( static_cast< unsigned >( l.tm_mday ) ) );
      return days + hours( l.tm_hour ) + minutes( l.tm_min ) + seconds( l.tm_sec ) - t;
    }
  }
  
  /// @brief 実行環境のタイムゾーンの、現在の UTC との時差 ( 夏時間を含む )
  template < typename T = std::chrono::minutes >
  auto time_zone_difference()
    -> T
  { return std::chrono::duration_cast< T >( detail::get_local_offset( std::chrono::floor< std::chrono::seconds >( std::chrono::system_clock::now() ) ) ); }
}
