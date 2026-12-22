/// @file
/// @brief "a.b.c" のようなパスによる値の取り出しと、型変換
#pragma once

#include "type.hxx"

#include <charconv>
#include <cmath>
#include <concepts>
#include <limits>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>

namespace usagi::json::picojson
{
  namespace detail
  {
    /// @brief 文字列の全体が数値として読めれば、その値。前後の空白は許す
    template < typename T >
    auto parse_number( std::string_view s )
      -> std::optional< T >
    {
      constexpr std::string_view spaces = " \t\r\n";
      const auto begin = s.find_first_not_of( spaces );
      if ( begin == std::string_view::npos )
        return std::nullopt;
      s = s.substr( begin, s.find_last_not_of( spaces ) - begin + 1 );
      if ( s.starts_with( '+' ) and not s.starts_with( "+-" ) )
        s.remove_prefix( 1 );
      T out{ };
      const auto r = std::from_chars( s.data(), s.data() + s.size(), out );
      if ( r.ec != std::errc() or r.ptr != s.data() + s.size() )
        return std::nullopt;
      return out;
    }
    
    /// @brief 範囲を確かめて double から変換する。整数へは 0 の方向に丸める
    template < typename T >
    auto number_cast( const double v )
      -> T
    {
      if constexpr ( std::integral< T > )
      {
        // 2 の冪は double で正確に表せるため、max() + 1 と比べる
        const auto upper = std::ldexp( 1.0, std::numeric_limits< T >::digits );
        const auto lower = std::signed_integral< T > ? -upper : 0.0;
        const auto t = std::trunc( v );
        if ( not ( t >= lower and t < upper ) )
          throw std::runtime_error( "the number is out of range of the requested type. value = " + std::to_string( v ) );
        return static_cast< T >( t );
      }
      else
        return static_cast< T >( v );
    }
  }
  
  /// @brief value_type に対しドット区切りのパスで object_type の階層を辿り value_type を引っ張り出す
  /// @exception std::out_of_range 要素が無い
  /// @exception std::runtime_error 途中が object_type ではない
  inline auto get_value( const value_type& source, const std::string_view dot_separated_path )
    -> const value_type&
  {
    auto out = &source;
    for ( const auto part : dot_separated_path | std::views::split( '.' ) )
      out = &out->get< object_type >().at( std::string( part.begin(), part.end() ) );
    return *out;
  }
  
  inline auto get_value( value_type& source, const std::string_view dot_separated_path )
    -> value_type&
  { return const_cast< value_type& >( get_value( static_cast< const value_type& >( source ), dot_separated_path ) ); }
  
  /// @brief 例外の代わりに nullptr を返す get_value
  inline auto get_value_optional( const value_type& source, const std::string_view dot_separated_path )
    noexcept -> const value_type*
  {
    try
    { return &get_value( source, dot_separated_path ); }
    catch ( ... )
    { return nullptr; }
  }
  
  inline auto get_value_optional( value_type& source, const std::string_view dot_separated_path )
    noexcept -> value_type*
  { return const_cast< value_type* >( get_value_optional( static_cast< const value_type& >( source ), dot_separated_path ) ); }
  
  /// @brief get_value + picojson::get + 可能な限りの自動的な型変換（ double や string を float で取り出したり、 null を string で取り出したりもできる ）
  /// @param type_conversion true の場合には可能な限りの自動的な型変換を試みる。 false の場合には value_type::get のみ。
  /// @note 変換するのは数値型と std::string だけ。文字列から数値へは、全体が数値として読める場合だけ変換する
  /// @exception std::runtime_error 変換できない、または範囲外
  template < typename T >
  auto get_value_as( const value_type& v, const bool type_conversion = true )
    -> T
  {
    if constexpr ( std::is_arithmetic_v< T > and not std::same_as< T, bool > )
    {
      if ( v.is< double >() )
        return detail::number_cast< T >( v.get< double >() );
      if ( type_conversion and v.is< std::string >() )
      {
        const auto& s = v.get< std::string >();
        // 大きな整数の桁を落とさないように、まず整数として読む
        if ( const auto r = detail::parse_number< T >( s ) )
          return *r;
        if constexpr ( std::integral< T > )
          if ( const auto r = detail::parse_number< double >( s ) )
            return detail::number_cast< T >( *r );
      }
      throw std::runtime_error( "cannot convert to a number type. value = " + v.serialize() );
    }
    else if constexpr ( std::same_as< T, std::string > )
    {
      if ( type_conversion and not v.is< std::string >() )
        return v.serialize();
      return v.get< std::string >();
    }
    else
      return v.get< T >();
  }
  
  template < typename T >
  auto get_value_as( const value_type& source, const std::string_view dot_separated_path, const bool type_conversion = true )
    -> T
  { return get_value_as< T >( get_value( source, dot_separated_path ), type_conversion ); }
  
  // const char* から bool への変換が優先されないように、別に用意する
  template < typename T >
  auto get_value_as( const value_type& source, const char* dot_separated_path, const bool type_conversion = true )
    -> T
  { return get_value_as< T >( source, std::string_view( dot_separated_path ), type_conversion ); }
  
  /// @brief 例外の代わりに std::nullopt を返す get_value_as
  template < typename T >
  auto get_value_as_optional( const value_type& source, const bool type_conversion = true )
    noexcept -> std::optional< T >
  {
    try
    { return get_value_as< T >( source, type_conversion ); }
    catch ( ... )
    { return std::nullopt; }
  }
  
  template < typename T >
  auto get_value_as_optional( const value_type& source, const std::string_view dot_separated_path, const bool type_conversion = true )
    noexcept -> std::optional< T >
  {
    const auto v = get_value_optional( source, dot_separated_path );
    return v ? get_value_as_optional< T >( *v, type_conversion ) : std::nullopt;
  }
  
  template < typename T >
  auto get_value_as_optional( const value_type& source, const char* dot_separated_path, const bool type_conversion = true )
    noexcept -> std::optional< T >
  { return get_value_as_optional< T >( source, std::string_view( dot_separated_path ), type_conversion ); }
}
