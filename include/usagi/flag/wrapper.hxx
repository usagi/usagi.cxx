/// @file
/// @brief useful and easy for use flag management wrapper class
/// 
/// // 1. Declaration
/// 
/// // case 1: T = enum class as a modern C++-style flag
/// enum class x { a, b, c };
/// usagi::flag::wrapper<x> o;
/// 
/// // case 2: T = enum as a C-style flag
/// enum y { d, e, f };
///
/// usagi::flag::wrapper<y> p;
///
/// // case 3: T = int or etc. as a legacy #define style flag
///
/// #define Z_G 1
/// #define Z_H ( Z_G << 1 )
/// #define Z_I ( Z_G << 2 )
///
/// usagi::flag::wrapper<decltype(Z_G)> q;
///
/// // 2. Set or reset flags
/// 
/// o + x::a + x::b - x::c; // Eq.: x j; j = ( x::a | x::b ) & ~ x::c;
/// p +    d +    e -    f; // Eq.: y k; k = (    d |    e ) & ~    f;
/// q +  Z_G +  Z_H -  Z_I; // Eq.: x l; l = (  Z_G |  Z_H ) & ~  Z_I;
///
/// // 3. Test flags
///
/// o.has( x::a );
///
/// // 4. Get a raw flag value from a usagi::flag::wrapper object
///
/// const auto raw_o = o.value;
/// const auto raw_p = p.value;
/// const auto raw_q = q.value;

#pragma once

#include <bitset>
#include <climits>
#include <string>
#include <type_traits>

namespace usagi::flag
{
  namespace detail
  {
    template < typename T, bool IS_ENUM = std::is_enum_v< T > >
    struct underlying_type { using type = std::underlying_type_t< T >; };
    template < typename T >
    struct underlying_type< T, false > { using type = T; };
  }
  
  /// @brief  useful and easy for use flag management wrapper class
  /// @tparam T enum or integral flag type( `enum class`, `enum` `int` or etc. ).
  template < typename T >
    requires ( std::is_enum_v< T > or std::is_integral_v< T > )
  struct wrapper
  {
    using underlying_type = typename detail::underlying_type< T >::type;
    
    T value = static_cast< T >( 0 );
    
    constexpr wrapper( const underlying_type v = 0 ) noexcept : value( static_cast< T >( v ) ) { }
    
    constexpr auto operator==( const wrapper& ) const noexcept -> bool = default;
    
    constexpr auto underlying_value() const noexcept { return static_cast< underlying_type >( value ); }
    
    /// @brief フラグを立てる。この値自身を変更する
    constexpr auto operator+( const T f ) noexcept
      -> wrapper&
    {
      value = static_cast< T >( underlying_value() | static_cast< underlying_type >( f ) );
      return *this;
    }
    
    /// @brief フラグを下ろす。この値自身を変更する
    constexpr auto operator-( const T f ) noexcept
      -> wrapper&
    {
      value = static_cast< T >( underlying_value() & ~static_cast< underlying_type >( f ) );
      return *this;
    }
    
    /// @brief f のビットがすべて立っているか
    constexpr auto has( const T f ) const noexcept
      -> bool
    { return ( underlying_value() & static_cast< underlying_type >( f ) ) == static_cast< underlying_type >( f ); }
    
    constexpr auto reset() noexcept { return value = static_cast< T >( 0 ); }
    constexpr auto all() noexcept   { return value = static_cast< T >( ~underlying_type( 0 ) ); }
    
    auto to_string() const
      -> std::string
    { return std::bitset< sizeof( T ) * CHAR_BIT >( static_cast< unsigned long long >( underlying_value() ) ).to_string(); }
  };
}
