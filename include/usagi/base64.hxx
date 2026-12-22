/// @file
/// @brief Base64 ( RFC 4648 )
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>

namespace usagi::base64
{
  enum class alphabet_type
  { standard ///< "+/" を使い、'=' で埋める
  , url_safe ///< "-_" を使い、'=' で埋めない
  };
  
  /// @brief 復号できなかった位置
  struct decode_error
  {
    std::size_t position;
    constexpr auto operator==( const decode_error& ) const noexcept -> bool = default;
  };
  
  namespace detail
  {
    constexpr auto get_characters( const alphabet_type a ) noexcept
      -> std::string_view
    {
      return a == alphabet_type::standard
        ? "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"
        : "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_"
        ;
    }
    
    constexpr std::uint8_t invalid = 0xFF;
    
    constexpr auto make_table( const alphabet_type a ) noexcept
      -> std::array< std::uint8_t, 256 >
    {
      std::array< std::uint8_t, 256 > r{ };
      r.fill( invalid );
      const auto characters = get_characters( a );
      for ( std::size_t n = 0; n < characters.size(); ++n )
        r[ static_cast< unsigned char >( characters[ n ] ) ] = static_cast< std::uint8_t >( n );
      return r;
    }
    
    inline constexpr auto table_standard = make_table( alphabet_type::standard );
    inline constexpr auto table_url_safe = make_table( alphabet_type::url_safe );
  }
  
  constexpr auto encode( const std::string_view in, const alphabet_type alphabet = alphabet_type::standard )
    -> std::string
  {
    const auto characters = detail::get_characters( alphabet );
    std::string out;
    out.reserve( ( in.size() + 2 ) / 3 * 4 );
    
    for ( std::size_t n = 0; n < in.size(); n += 3 )
    {
      const auto size = in.size() - n < 3 ? in.size() - n : std::size_t( 3 );
      std::uint32_t bits = 0;
      for ( std::size_t m = 0; m < 3; ++m )
        bits = ( bits << 8 ) | ( m < size ? static_cast< unsigned char >( in[ n + m ] ) : 0u );
      
      for ( std::size_t m = 0; m < 4; ++m )
        if ( m <= size )
          out.push_back( characters[ ( bits >> ( 18 - 6 * m ) ) & 0x3F ] );
        else if ( alphabet == alphabet_type::standard )
          out.push_back( '=' );
    }
    
    return out;
  }
  
  inline auto encode( const std::span< const std::uint8_t > in, const alphabet_type alphabet = alphabet_type::standard )
    -> std::string
  { return encode( std::string_view( reinterpret_cast< const char* >( in.data() ), in.size() ), alphabet ); }
  
  /// @brief 復号する。末尾の '=' は省略してもよい
  /// @note 字母に無い文字、途中で終わる入力、余りのビットが 0 でない入力は失敗とする
  constexpr auto try_decode( const std::string_view in, const alphabet_type alphabet = alphabet_type::standard )
    -> std::expected< std::string, decode_error >
  {
    const auto& table = alphabet == alphabet_type::standard ? detail::table_standard : detail::table_url_safe;
    
    auto body = in;
    if ( in.size() % 4 == 0 )
      for ( auto n = 0; n < 2 and body.ends_with( '=' ); ++n )
        body.remove_suffix( 1 );
    
    if ( body.size() % 4 == 1 )
      return std::unexpected( decode_error{ body.size() } );
    
    std::string out;
    out.reserve( body.size() / 4 * 3 + 2 );
    std::uint32_t bits = 0;
    auto bit_count = 0;
    for ( std::size_t n = 0; n < body.size(); ++n )
    {
      const auto v = table[ static_cast< unsigned char >( body[ n ] ) ];
      if ( v == detail::invalid )
        return std::unexpected( decode_error{ n } );
      bits = ( bits << 6 ) | v;
      bit_count += 6;
      if ( bit_count >= 8 )
      {
        bit_count -= 8;
        out.push_back( static_cast< char >( static_cast< unsigned char >( bits >> bit_count ) ) );
        bits &= ( 1u << bit_count ) - 1;
      }
    }
    
    if ( bits != 0 )
      return std::unexpected( decode_error{ body.size() - 1 } );
    return out;
  }
  
  /// @exception std::invalid_argument 復号できない
  constexpr auto decode( const std::string_view in, const alphabet_type alphabet = alphabet_type::standard )
    -> std::string
  {
    if ( auto r = try_decode( in, alphabet ) )
      return *std::move( r );
    throw std::invalid_argument( "usagi::base64::decode: invalid input" );
  }
}
