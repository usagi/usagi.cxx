/// @file
/// @brief UTF-8 の最小限の読み取り ( text, env の内部用 )
#pragma once

#include <cstddef>
#include <string>
#include <string_view>

namespace usagi::detail::utf8
{
  struct unit_type
  {
    char32_t    code_point;
    std::size_t size;
    bool        is_valid;
  };
  
  /// @brief 先頭の 1 文字を読む
  /// @note 不正なバイトは is_valid = false の 1 バイトとして返す。冗長な符号化とサロゲートも不正とする
  /// @pre not s.empty()
  constexpr auto read( const std::string_view s ) noexcept
    -> unit_type
  {
    constexpr auto invalid = unit_type{ U'\uFFFD', 1, false };
    const auto a = static_cast< unsigned char >( s[ 0 ] );
    
    if ( a < 0x80 )
      return { a, 1, true };
    
    const auto size = a >= 0xF0 ? std::size_t( 4 ) : a >= 0xE0 ? std::size_t( 3 ) : std::size_t( 2 );
    if ( a < 0xC2 or a > 0xF4 or s.size() < size )
      return invalid;
    
    auto c = static_cast< char32_t >( a & ( 0x7F >> size ) );
    for ( std::size_t n = 1; n < size; ++n )
    {
      const auto b = static_cast< unsigned char >( s[ n ] );
      if ( ( b & 0xC0 ) != 0x80 )
        return invalid;
      c = ( c << 6 ) | ( b & 0x3F );
    }
    
    if
    (  ( size == 3 and c < 0x800 )
    or ( size == 4 and c < 0x10000 )
    or ( c >= 0xD800 and c <= 0xDFFF )
    or c > 0x10FFFF
    )
      return invalid;
    
    return { c, size, true };
  }
  
  constexpr auto is_valid( std::string_view s ) noexcept
    -> bool
  {
    while ( not s.empty() )
    {
      const auto u = read( s );
      if ( not u.is_valid )
        return false;
      s.remove_prefix( u.size );
    }
    return true;
  }
  
  /// @pre c は Unicode スカラー値
  constexpr auto append( std::string& out, const char32_t c )
    -> void
  {
    const auto push = [ & ]( const char32_t v ){ out.push_back( static_cast< char >( static_cast< unsigned char >( v ) ) ); };
    if ( c < 0x80 )
      push( c );
    else if ( c < 0x800 )
    {
      push( 0xC0 | ( c >> 6 ) );
      push( 0x80 | ( c & 0x3F ) );
    }
    else if ( c < 0x10000 )
    {
      push( 0xE0 | ( c >> 12 ) );
      push( 0x80 | ( ( c >> 6 ) & 0x3F ) );
      push( 0x80 | ( c & 0x3F ) );
    }
    else
    {
      push( 0xF0 | ( c >> 18 ) );
      push( 0x80 | ( ( c >> 12 ) & 0x3F ) );
      push( 0x80 | ( ( c >> 6 ) & 0x3F ) );
      push( 0x80 | ( c & 0x3F ) );
    }
  }
}
