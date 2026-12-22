/// @file
/// @brief 文字列の整形: 空白の除去、固定個数の分割、日本語の文字間の空白の除去、安全なファイル名
/// @note 文字列は UTF-8 とする。挙動は usagi.rs の usagi::text と同じ
/// @attention std::string_view を返す関数の結果は、引数の文字列より長く使わないこと
#pragma once

#include "detail/utf8.hxx"

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace usagi::text
{
  /// @brief Unicode の White_Space 特性
  constexpr auto is_white_space( const char32_t c ) noexcept
    -> bool
  {
    return ( c >= 0x09 and c <= 0x0D ) or c == 0x20 or c == 0x85 or c == 0xA0 or c == 0x1680
        or ( c >= 0x2000 and c <= 0x200A ) or c == 0x2028 or c == 0x2029 or c == 0x202F or c == 0x205F or c == 0x3000
        ;
  }
  
  constexpr auto trim_start( std::string_view s ) noexcept
    -> std::string_view
  {
    while ( not s.empty() )
    {
      const auto u = usagi::detail::utf8::read( s );
      if ( not u.is_valid or not is_white_space( u.code_point ) )
        break;
      s.remove_prefix( u.size );
    }
    return s;
  }
  
  constexpr auto trim_end( const std::string_view s ) noexcept
    -> std::string_view
  {
    std::size_t end = 0;
    for ( std::size_t n = 0; n < s.size(); )
    {
      const auto u = usagi::detail::utf8::read( s.substr( n ) );
      n += u.size;
      if ( not u.is_valid or not is_white_space( u.code_point ) )
        end = n;
    }
    return s.substr( 0, end );
  }
  
  constexpr auto trim( const std::string_view s ) noexcept
    -> std::string_view
  { return trim_end( trim_start( s ) ); }
  
  constexpr auto none_if_empty( const std::string_view s ) noexcept
    -> std::optional< std::string_view >
  {
    if ( s.empty() )
      return std::nullopt;
    return s;
  }
  
  /// @brief 前後の空白を除き、何も残らなければ nullopt
  constexpr auto non_empty_trimmed( const std::string_view s ) noexcept
    -> std::optional< std::string_view >
  { return none_if_empty( trim( s ) ); }
  
  /// @brief 最大 N 個に分割する。足りない分は nullopt 、余りは最後の要素に残す
  template < std::size_t N >
  constexpr auto split_n_optional( const std::string_view input, const std::string_view delimiter ) noexcept
    -> std::array< std::optional< std::string_view >, N >
  {
    std::array< std::optional< std::string_view >, N > out{ };
    if constexpr ( N > 0 )
    {
      auto rest = input;
      for ( std::size_t n = 0; n < N; ++n )
      {
        const auto p = n + 1 == N ? std::string_view::npos : rest.find( delimiter );
        out[ n ] = rest.substr( 0, p );
        if ( p == std::string_view::npos )
          break;
        rest.remove_prefix( p + delimiter.size() );
      }
    }
    return out;
  }
  
  /// @brief split_n_optional した各要素の前後の空白を除く。区切りが 1 つもない場合は入力をそのまま返す
  template < std::size_t N >
  constexpr auto split_n_trimmed( const std::string_view input, const std::string_view delimiter ) noexcept
    -> std::array< std::optional< std::string_view >, N >
  {
    auto parts = split_n_optional< N >( input, delimiter );
    if constexpr ( N >= 2 )
      if ( parts[ 1 ] )
        for ( auto& p : parts )
          if ( p )
            p = trim( *p );
    return parts;
  }
  
  /// @brief 文字の間に空白を置かない文字 ( かな、カナ、漢字など ) か
  constexpr auto is_cjk_script_for_spacing( const char32_t c ) noexcept
    -> bool
  {
    return ( c >= 0x3005 and c <= 0x3007 ) // 々 〆 〇
        or ( c >= 0x3040 and c <= 0x30FF ) // ひらがな、カタカナ
        or ( c >= 0x3400 and c <= 0x4DBF ) // CJK 統合漢字拡張 A
        or ( c >= 0x4E00 and c <= 0x9FFF ) // CJK 統合漢字
        or ( c >= 0xF900 and c <= 0xFAFF ) // CJK 互換漢字
        or ( c >= 0xFF66 and c <= 0xFF9F ) // 半角カタカナ
        ;
  }
  
  /// @brief 音声認識や OCR の結果に混ざる、日本語の文字に挟まれた空白だけを取り除く
  /// @note 例: "Rust と WebGL で 地 形 を 描 画" -> "Rust と WebGL で地形を描画"
  inline auto normalize_interstitial_cjk_spaces( const std::string_view s )
    -> std::string
  {
    std::string out;
    out.reserve( s.size() );
    
    auto is_previous_cjk = false;
    std::size_t spaces_begin = 0;
    auto in_spaces = false;
    
    for ( std::size_t n = 0; n < s.size(); )
    {
      const auto u = usagi::detail::utf8::read( s.substr( n ) );
      if ( u.is_valid and ( u.code_point == U' ' or u.code_point == U'\u3000' ) )
      {
        if ( not in_spaces )
          spaces_begin = n;
        in_spaces = true;
      }
      else
      {
        const auto is_cjk = u.is_valid and is_cjk_script_for_spacing( u.code_point );
        if ( in_spaces and not ( is_previous_cjk and is_cjk ) )
          out.append( s.substr( spaces_begin, n - spaces_begin ) );
        out.append( s.substr( n, u.size ) );
        in_spaces = false;
        is_previous_cjk = is_cjk;
      }
      n += u.size;
    }
    
    if ( in_spaces )
      out.append( s.substr( spaces_begin ) );
    
    return out;
  }
  
  namespace detail
  {
    constexpr auto is_forbidden_in_filename( const char32_t c ) noexcept
      -> bool
    {
      return c < 0x20 or ( c >= 0x7F and c <= 0x9F )
          or ( c < 0x80 and std::string_view( "/\\:*?\"<>|" ).contains( static_cast< char >( c ) ) )
          ;
    }
    
    constexpr auto equals_ignore_ascii_case( const std::string_view a, const std::string_view b ) noexcept
      -> bool
    {
      const auto to_lower = []( const char c ){ return c >= 'A' and c <= 'Z' ? static_cast< char >( c - 'A' + 'a' ) : c; };
      if ( a.size() != b.size() )
        return false;
      for ( std::size_t n = 0; n < a.size(); ++n )
        if ( to_lower( a[ n ] ) != to_lower( b[ n ] ) )
          return false;
      return true;
    }
    
    constexpr auto is_windows_reserved_device_name( const std::string_view stem ) noexcept
      -> bool
    {
      if ( stem.size() == 3 )
      {
        for ( const std::string_view name : { "CON", "PRN", "AUX", "NUL" } )
          if ( equals_ignore_ascii_case( stem, name ) )
            return true;
        return false;
      }
      return stem.size() == 4
         and ( equals_ignore_ascii_case( stem.substr( 0, 3 ), "COM" ) or equals_ignore_ascii_case( stem.substr( 0, 3 ), "LPT" ) )
         and stem[ 3 ] >= '1' and stem[ 3 ] <= '9'
         ;
    }
  }
  
  /// @brief Windows, macOS, Linux のどれでも使えるファイル名 1 個にする
  /// @note 使えない文字は replacement に、Windows の予約名 ( CON など ) は先頭に '_' を付け、空になる場合は "_" にする
  inline auto sanitize_filename( const std::string_view raw, char32_t replacement = U'_' )
    -> std::string
  {
    if
    (  detail::is_forbidden_in_filename( replacement ) or replacement == U'.' or replacement == U' '
    or replacement > 0x10FFFF or ( replacement >= 0xD800 and replacement <= 0xDFFF )
    )
      replacement = U'_';
    
    std::string out;
    out.reserve( raw.size() );
    for ( auto s = trim_start( raw ); not s.empty(); )
    {
      const auto u = usagi::detail::utf8::read( s );
      if ( not u.is_valid or detail::is_forbidden_in_filename( u.code_point ) )
        usagi::detail::utf8::append( out, replacement );
      else
        out.append( s.substr( 0, u.size ) );
      s.remove_prefix( u.size );
    }
    
    // 末尾の空白とピリオドは Win32 が取り除いてしまう
    out.resize( out.find_last_not_of( " ." ) + 1 );
    if ( out.empty() )
      return "_";
    
    if ( detail::is_windows_reserved_device_name( std::string_view( out ).substr( 0, out.find( '.' ) ) ) )
      out.insert( out.begin(), '_' );
    return out;
  }
}
