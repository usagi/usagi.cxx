/// @file
/// @brief iso8601 string to time_point converter
#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <ctime>
#include <expected>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

namespace usagi::chrono
{
  enum class iso8601_error
  { invalid_date_time ///< 日付や時刻が読めない、または存在しない
  , invalid_time_zone ///< 時差が無い、または読めない
  , out_of_range      ///< 時計の型で表せない
  };
  
  constexpr auto to_string( const iso8601_error e ) noexcept
    -> std::string_view
  {
    switch ( e )
    {
      case iso8601_error::invalid_date_time: return "cannot parse date-time part";
      case iso8601_error::invalid_time_zone: return "cannot parse iso8601 time zone";
      case iso8601_error::out_of_range:      return "out of range of the clock";
    }
    return "unknown error";
  }
  
  namespace detail
  {
    /// @brief 先頭から順に読む
    struct iso8601_reader
    {
      std::string_view rest;
      
      constexpr auto literal( const char c ) noexcept
        -> bool
      {
        if ( not rest.starts_with( c ) )
          return false;
        rest.remove_prefix( 1 );
        return true;
      }
      
      constexpr auto number( const std::size_t digits ) noexcept
        -> std::optional< int >
      {
        if ( rest.size() < digits )
          return std::nullopt;
        auto r = 0;
        for ( const auto c : rest.substr( 0, digits ) )
        {
          if ( c < '0' or c > '9' )
            return std::nullopt;
          r = r * 10 + ( c - '0' );
        }
        rest.remove_prefix( digits );
        return r;
      }
      
      /// @brief 小数点以下。無ければ 0 。ナノ秒より細かい桁は捨てる
      constexpr auto fraction() noexcept
        -> std::optional< std::chrono::nanoseconds >
      {
        if ( not literal( '.' ) and not literal( ',' ) )
          return std::chrono::nanoseconds( 0 );
        std::int64_t r = 0;
        std::int64_t unit = 1'000'000'000;
        auto is_empty = true;
        while ( const auto n = number( 1 ) )
        {
          unit /= 10;
          r += *n * unit;
          is_empty = false;
        }
        if ( is_empty )
          return std::nullopt;
        return std::chrono::nanoseconds( r );
      }
      
      /// @brief "Z", "+09:00", "-0530"
      constexpr auto time_zone() noexcept
        -> std::optional< std::chrono::minutes >
      {
        if ( literal( 'Z' ) )
          return std::chrono::minutes( 0 );
        const auto is_negative = literal( '-' );
        if ( not is_negative and not literal( '+' ) )
          return std::nullopt;
        const auto h = number( 2 );
        literal( ':' );
        const auto m = number( 2 );
        if ( not h or not m or *h > 23 or *m > 59 )
          return std::nullopt;
        const auto r = std::chrono::hours( *h ) + std::chrono::minutes( *m );
        return is_negative ? -r : r;
      }
    };
  }
  
  /// @brief "2017-02-13T09:00:00+09:00" のような、時差を伴う拡張形式の日時を読む
  /// @note 秒は小数も使える。うるう秒 ( :60 ) は次の分の 0 秒になる
  template < typename T = std::chrono::system_clock >
    requires requires { T::from_time_t( std::time_t{ } ); }
  constexpr auto try_from_iso8601( const std::string_view iso8601_string )
    -> std::expected< std::chrono::time_point< T >, iso8601_error >
  {
    using namespace std::chrono;
    
    detail::iso8601_reader r{ iso8601_string };
    const auto y = r.number( 4 );
    const auto a = r.literal( '-' );
    const auto m = r.number( 2 );
    const auto b = r.literal( '-' );
    const auto d = r.number( 2 );
    const auto c = r.literal( 'T' );
    const auto hour = r.number( 2 );
    const auto e = r.literal( ':' );
    const auto minute = r.number( 2 );
    const auto f = r.literal( ':' );
    const auto second = r.number( 2 );
    if ( not ( y and a and m and b and d and c and hour and e and minute and f and second ) )
      return std::unexpected( iso8601_error::invalid_date_time );
    const auto fraction = r.fraction();
    const auto date = year( *y ) / month( static_cast< unsigned >( *m ) ) / day( static_cast< unsigned >( *d ) );
    if ( not fraction or not date.ok() or *hour > 23 or *minute > 59 or *second > 60 )
      return std::unexpected( iso8601_error::invalid_date_time );
    
    const auto zone = r.time_zone();
    if ( not zone or not r.rest.empty() )
      return std::unexpected( iso8601_error::invalid_time_zone );
    
    const auto s = sys_seconds( sys_days( date ) ) + hours( *hour ) + minutes( *minute ) + seconds( *second ) - *zone;
    using duration_type = typename T::duration;
    // ナノ秒の時計では 1677 年から 2262 年までしか表せない
    if ( s.time_since_epoch() >= floor< seconds >( duration_type::max() ) or s.time_since_epoch() <= ceil< seconds >( duration_type::min() ) )
      return std::unexpected( iso8601_error::out_of_range );
    return time_point< T >( duration_cast< duration_type >( s.time_since_epoch() ) + duration_cast< duration_type >( *fraction ) );
  }
  
  /// @exception std::runtime_error 読めない
  template < typename T = std::chrono::system_clock >
    requires requires { T::from_time_t( std::time_t{ } ); }
  constexpr auto from_iso8601( const std::string_view iso8601_string )
    -> std::chrono::time_point< T >
  {
    const auto r = try_from_iso8601< T >( iso8601_string );
    if ( not r )
      throw std::runtime_error( std::string( to_string( r.error() ) ) );
    return *r;
  }
}
