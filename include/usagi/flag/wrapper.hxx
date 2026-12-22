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
/// // 3. Get a raw flag value from a usagi::flag::wrapper object
///
/// const auto raw_o = o.value;
/// const auto raw_p = p.value;
/// const auto raw_q = q.value;

#pragma once

#include <type_traits>
#include <bitset>
#include <sstream>

namespace usagi
{
  namespace flag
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
    struct wrapper
    {
      T value = static_cast< T >( 0 );
      
      using underlying_type = typename detail::underlying_type< T >::type;
      
      static constexpr auto size = sizeof( T );
      static constexpr auto bits_of_byte = 8u;
      
      static inline auto _underlying_value( const T v ) { return static_cast< underlying_type >( v ); }
      
      wrapper( const underlying_type v = 0 ) : value( static_cast< T >( v ) ) {  }
      
      auto underlying_value() const { return _underlying_value( value ); }
      
      decltype(auto) operator+( const T f ){ value = static_cast< T >( _underlying_value( value ) |  _underlying_value( f ) ); return *this; }
      decltype(auto) operator-( const T f ){ value = static_cast< T >( _underlying_value( value ) & ~_underlying_value( f ) ); return *this; }
      
      auto reset() { return value = static_cast< T >(  0 ); }
      auto all()   { return value = static_cast< T >( -1 ); }
      
      auto to_string() const { std::stringstream s; s << static_cast< std::bitset< size * bits_of_byte > >( underlying_value() ); return s.str(); }
    };
  }
}
