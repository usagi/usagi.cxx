/// @file
/// @brief iso8601 string to time_point converter

#pragma once

#include "calendar.hxx"
#include <chrono>
#include <cstdint>
#include <ctime>
#include <iomanip>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>

namespace usagi
{
  namespace chrono
  {
    namespace detail
    {
      /// @brief "+09:00", "-0530" のような時差を読む
      inline auto parse_time_zone( const std::string& s )
        -> std::chrono::minutes
      {
        const auto digit = [&]( const std::size_t n )
        {
          if ( s[ n ] < '0' or s[ n ] > '9' )
            throw std::runtime_error( "cannot parse iso8601 time zone" );
          return s[ n ] - '0';
        };
        
        const auto has_colon = s.size() == sizeof( "+00:00" ) - 1 and s[ 3 ] == ':';
        if ( not has_colon and s.size() != sizeof( "+0000" ) - 1 )
          throw std::runtime_error( "cannot parse iso8601 time zone" );
        
        const auto m = has_colon ? 4u : 3u;
        const auto hours   = digit( 1 ) * 10 + digit( 2 );
        const auto minutes = digit( m ) * 10 + digit( m + 1 );
        if ( hours > 23 or minutes > 59 )
          throw std::runtime_error( "cannot parse iso8601 time zone" );
        
        const auto r = std::chrono::hours( hours ) + std::chrono::minutes( minutes );
        return s[ 0 ] == '-' ? -r : r;
      }
      
      /// @brief ".123" のような秒未満を読む。ナノ秒より細かい桁は捨てる
      inline auto parse_sub_second( const std::string& s )
        -> std::chrono::nanoseconds
      {
        if ( s.empty() )
          return std::chrono::nanoseconds( 0 );
        
        if ( ( s[ 0 ] != '.' and s[ 0 ] != ',' ) or s.size() < 2 )
          throw std::runtime_error( "cannot parse date-time part" );
        
        std::int64_t r = 0;
        std::int64_t unit = std::chrono::nanoseconds::period::den;
        for ( std::size_t n = 1; n < s.size(); ++n )
        {
          if ( s[ n ] < '0' or s[ n ] > '9' )
            throw std::runtime_error( "cannot parse date-time part" );
          unit /= 10;
          r += ( s[ n ] - '0' ) * unit;
        }
        return std::chrono::nanoseconds( r );
      }
    }
    
    template < typename T = std::chrono::system_clock >
    static auto from_iso8601( const std::string& iso8601_string )
    {
      // 日付の区切りの '-' を時差の符号と取り違えないように、時刻の部分から探す
      const auto time_position = iso8601_string.find( 'T' );
      const auto zone_position = time_position == std::string::npos
        ? std::string::npos
        : iso8601_string.find_first_of( "Z+-", time_position )
        ;
      
      if ( zone_position == std::string::npos )
        throw std::runtime_error( "cannot parse iso8601 time zone" );
      
      const auto zone = iso8601_string.substr( zone_position );
      const auto zone_difference = zone == "Z" ? std::chrono::minutes( 0 ) : detail::parse_time_zone( zone );
      
      std::istringstream s( iso8601_string.substr( 0, zone_position ) );
      s.imbue( std::locale::classic() );
      
      std::tm t{ };
      constexpr auto format_string = "%Y-%m-%dT%H:%M:%S";
      s >> std::get_time( &t, format_string );
      
      if ( s.fail() )
        throw std::runtime_error( "cannot parse date-time part" );
      
      std::string rest;
      std::getline( s, rest );
      const auto sub_second = std::chrono::duration_cast< typename T::duration >( detail::parse_sub_second( rest ) );
      
      const auto seconds = detail::to_seconds( t ) - zone_difference;
      return T::from_time_t( static_cast< std::time_t >( seconds.count() ) ) + sub_second;
    }
  }
}
