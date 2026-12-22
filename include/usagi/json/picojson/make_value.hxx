/// @file
/// @brief 任意の何かから value_type を"生成"する make_value さん群
#pragma once

#include "type.hxx"

#include <concepts>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace usagi::json::picojson
{
  inline auto make_value() -> value_type { return value_type(); }
  
  /// @note null, value, array, object, bool, 文字列、数値、数値へ変換できる enum に対応する
  /// @exception std::overflow_error nan, inf を与えた
  template < typename T >
  auto make_value( T&& in )
    -> value_type
  {
    using type = std::remove_cvref_t< T >;
    if constexpr ( std::same_as< type, null_type > or std::same_as< type, std::nullptr_t > )
      return value_type();
    else if constexpr ( std::same_as< type, value_type > )
      return std::forward< T >( in );
    else if constexpr ( std::same_as< type, array_type > or std::same_as< type, object_type > or std::same_as< type, std::string > or std::same_as< type, bool > )
      return value_type( std::forward< T >( in ) );
    else if constexpr ( std::convertible_to< T, std::string_view > )
      return value_type( std::string( std::string_view( in ) ) );
    else
    {
      static_assert( std::is_arithmetic_v< type > or std::is_enum_v< type >, "cannot make picojson::value from this type" );
      return value_type( static_cast< number_type >( in ) );
    }
  }
  
  /// @brief nan, inf を与えても例外にせず、null にする版
  template < typename T >
  auto make_value_noexcept( const T v )
    noexcept -> value_type
  {
    try { return make_value( v ); }
    catch ( const std::overflow_error& ) { return value_type(); }
  }
  
  /// @brief nan, inf を与えても picojson::value の ctor の isnan, isinf からの std::overflow_error を回避して無理矢理 nan, inf を持つ picojson::value を生成する版
  /// @warning ECMA-404 としては不正、シリアライズで nan, inf が発生した JSON もどき文字列を picojson::parse してもエラーとなる。永遠の deprecated
  template < typename T >
  [[deprecated]]
  auto make_value_nanable( const T v )
    -> value_type
  {
    // nan, inf の場合に exception を起こさないトリック
    value_type r( number_type( 0 ) );
    r.get< number_type >() = static_cast< number_type >( v );
    return r;
  }
}
