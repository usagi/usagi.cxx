/// @file
/// @brief SHA-1 ( FIPS 180-4 )
/// @attention 衝突が見つかっているため、署名や改竄の検出には使わないこと。Git や WebSocket など、仕様が SHA-1 を求める場合のためのもの
#pragma once

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <format>
#include <span>
#include <string>
#include <string_view>

namespace usagi::hash
{
  using sha1_digest_type = std::array< std::uint32_t, 5 >;
  
  namespace detail
  {
    /// @param get_byte n 番目のバイトを返す関数
    template < typename F >
    constexpr auto sha1( const std::size_t size, const F& get_byte ) noexcept
      -> sha1_digest_type
    {
      sha1_digest_type h{ 0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0 };
      const auto bit_size = static_cast< std::uint64_t >( size ) * 8;
      // 0x80 と 64 bit の長さを加えて 64 バイトの倍数にする
      const auto padded_size = ( size / 64 + ( size % 64 < 56 ? 1 : 2 ) ) * 64;
      
      const auto get_padded_byte = [ & ]( const std::size_t n ) -> std::uint32_t
      {
        if ( n < size )
          return get_byte( n );
        if ( n == size )
          return 0x80;
        if ( n >= padded_size - 8 )
          return static_cast< std::uint8_t >( bit_size >> ( ( padded_size - 1 - n ) * 8 ) );
        return 0;
      };
      
      for ( std::size_t block = 0; block < padded_size; block += 64 )
      {
        std::array< std::uint32_t, 80 > w{ };
        for ( std::size_t t = 0; t < 16; ++t )
          for ( std::size_t n = 0; n < 4; ++n )
            w[ t ] = ( w[ t ] << 8 ) | get_padded_byte( block + t * 4 + n );
        for ( std::size_t t = 16; t < 80; ++t )
          w[ t ] = std::rotl( w[ t - 3 ] ^ w[ t - 8 ] ^ w[ t - 14 ] ^ w[ t - 16 ], 1 );
        
        auto [ a, b, c, d, e ] = h;
        for ( std::size_t t = 0; t < 80; ++t )
        {
          const auto fk
            = t < 20 ? ( ( b & c ) | ( ~b & d ) )            + 0x5A827999
            : t < 40 ? ( b ^ c ^ d )                         + 0x6ED9EBA1
            : t < 60 ? ( ( b & c ) | ( b & d ) | ( c & d ) ) + 0x8F1BBCDC
            :          ( b ^ c ^ d )                         + 0xCA62C1D6
            ;
          const auto temporary = std::rotl( a, 5 ) + fk + e + w[ t ];
          e = d;
          d = c;
          c = std::rotl( b, 30 );
          b = a;
          a = temporary;
        }
        h[ 0 ] += a;
        h[ 1 ] += b;
        h[ 2 ] += c;
        h[ 3 ] += d;
        h[ 4 ] += e;
      }
      return h;
    }
  }
  
  constexpr auto sha1( const std::span< const std::uint8_t > data ) noexcept
    -> sha1_digest_type
  { return detail::sha1( data.size(), [ data ]( const std::size_t n ){ return data[ n ]; } ); }
  
  constexpr auto sha1( const std::uint8_t* data, const std::size_t size ) noexcept
    -> sha1_digest_type
  { return sha1( std::span( data, size ) ); }
  
  constexpr auto sha1( const std::string_view data ) noexcept
    -> sha1_digest_type
  { return detail::sha1( data.size(), [ data ]( const std::size_t n ){ return static_cast< std::uint8_t >( data[ n ] ); } ); }
  
  /// @brief 40 桁の 16 進数にする
  inline auto to_string( const sha1_digest_type& d )
    -> std::string
  { return std::format( "{:08x}{:08x}{:08x}{:08x}{:08x}", d[ 0 ], d[ 1 ], d[ 2 ], d[ 3 ], d[ 4 ] ); }
}
