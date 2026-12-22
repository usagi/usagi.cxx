/// @file
/// @brief 空文字列に惑わされない環境変数の読み取り
/// @note 未設定、空白だけ、UTF-8 でない値を、どれも nullopt として扱う。挙動は usagi.rs の usagi::env と同じ
#pragma once

#include "text.hxx"

#include <cstdlib>
#include <optional>
#include <string>
#include <string_view>

#ifdef _WIN32
  #include <filesystem>
  #include <memory>
  #include <system_error>
#endif

namespace usagi::env
{
  namespace detail
  {
    inline auto get( const std::string& key )
      -> std::optional< std::string >
    {
#ifdef _WIN32
      // 値を UTF-8 で得るために、ワイド文字版から変換する
      try
      {
        const auto wide_key = std::filesystem::path( std::u8string( key.cbegin(), key.cend() ) ).wstring();
        wchar_t* p = nullptr;
        if ( _wdupenv_s( &p, nullptr, wide_key.c_str() ) != 0 or not p )
          return std::nullopt;
        const std::unique_ptr< wchar_t, decltype( &std::free ) > holder( p, &std::free );
        const auto value = std::filesystem::path( p ).u8string();
        return std::string( value.cbegin(), value.cend() );
      }
      catch ( const std::system_error& )
      { return std::nullopt; } // UTF-8 と UTF-16 の間で変換できない
#else
      if ( const auto p = std::getenv( key.c_str() ) )
        return p;
      return std::nullopt;
#endif
    }
  }
  
  /// @brief 前後の空白を除いた値を得る。何も残らなければ nullopt
  inline auto var_non_empty( const std::string& key )
    -> std::optional< std::string >
  {
    const auto value = detail::get( key );
    if ( not value or not usagi::detail::utf8::is_valid( *value ) )
      return std::nullopt;
    return text::non_empty_trimmed( *value ).transform( []( const auto s ){ return std::string( s ); } );
  }
  
  /// @brief 環境変数が使えなければ、設定ファイルの値などの fallback を使う
  inline auto var_or_fallback( const std::string& key, const std::optional< std::string_view > fallback )
    -> std::optional< std::string >
  {
    if ( auto value = var_non_empty( key ) )
      return value;
    return fallback.and_then( text::non_empty_trimmed ).transform( []( const auto s ){ return std::string( s ); } );
  }
  
  /// @brief 1/true/yes/on と 0/false/no/off を大文字小文字を区別せずに読む。それ以外は nullopt
  constexpr auto parse_bool_flag( const std::string_view raw ) noexcept
    -> std::optional< bool >
  {
    const auto s = text::trim( raw );
    for ( const std::string_view t : { "1", "true", "yes", "on" } )
      if ( text::detail::equals_ignore_ascii_case( s, t ) )
        return true;
    for ( const std::string_view f : { "0", "false", "no", "off" } )
      if ( text::detail::equals_ignore_ascii_case( s, f ) )
        return false;
    return std::nullopt;
  }
  
  inline auto var_bool( const std::string& key )
    -> std::optional< bool >
  { return var_non_empty( key ).and_then( []( const auto& s ){ return parse_bool_flag( s ); } ); }
}
