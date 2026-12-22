/// @file
/// @brief パーセントエンコーディング ( RFC 3986 )
#pragma once

#include <cstddef>
#include <expected>
#include <stdexcept>
#include <string>
#include <string_view>

namespace usagi::url_encode
{
  /// @brief 復号できなかった '%' の位置
  struct decode_error
  {
    std::size_t position;
    constexpr auto operator==( const decode_error& ) const noexcept -> bool = default;
  };
  
  /// @brief 非予約文字 ( 英数字と "-_.~" ) 以外のバイトを "%XX" にする
  constexpr auto encode( const std::string_view in )
    -> std::string
  {
    constexpr std::string_view hex = "0123456789ABCDEF";
    std::string out;
    out.reserve( in.size() );
    for ( const auto c : in )
      if ( ( c >= '0' and c <= '9' ) or ( c >= 'A' and c <= 'Z' ) or ( c >= 'a' and c <= 'z' ) or c == '-' or c == '_' or c == '.' or c == '~' )
        out.push_back( c );
      else
      {
        const auto b = static_cast< unsigned char >( c );
        out.push_back( '%' );
        out.push_back( hex[ b >> 4 ] );
        out.push_back( hex[ b & 0x0F ] );
      }
    return out;
  }
  
  /// @note '+' は空白にせず、そのまま残す
  constexpr auto try_decode( const std::string_view in )
    -> std::expected< std::string, decode_error >
  {
    constexpr auto to_number = []( const char c )
    {
      return c >= '0' and c <= '9' ? c - '0'
           : c >= 'A' and c <= 'F' ? c - 'A' + 10
           : c >= 'a' and c <= 'f' ? c - 'a' + 10
           : -1
           ;
    };
    std::string out;
    out.reserve( in.size() );
    for ( std::size_t n = 0; n < in.size(); ++n )
    {
      if ( in[ n ] != '%' )
      {
        out.push_back( in[ n ] );
        continue;
      }
      const auto high = in.size() - n > 2 ? to_number( in[ n + 1 ] ) : -1;
      const auto low  = in.size() - n > 2 ? to_number( in[ n + 2 ] ) : -1;
      if ( high < 0 or low < 0 )
        return std::unexpected( decode_error{ n } );
      out.push_back( static_cast< char >( static_cast< unsigned char >( high * 16 + low ) ) );
      n += 2;
    }
    return out;
  }
  
  /// @exception std::invalid_argument 復号できない
  constexpr auto decode( const std::string_view in )
    -> std::string
  {
    if ( auto r = try_decode( in ) )
      return *std::move( r );
    throw std::invalid_argument( "usagi::url_encode::decode: invalid input" );
  }
}
