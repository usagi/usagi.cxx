/// @file
/// @brief ECMA-262 の Boolean( x ) と同じ変換
#pragma once

#include "type.hxx"

#include <cmath>

namespace usagi::json::picojson
{
  inline auto to_bool( const boolean_type in ) noexcept { return in; }
  
  /// @note ECMA-262 NaN: Boolean( 0/0 ) -> false
  /// @note ECMA-262 +Inf: Boolean( +1/0 ) -> true
  /// @note ECMA-262 -Inf: Boolean( -1/0 ) -> true
  inline auto to_bool( const number_type in ) noexcept { return not std::isnan( in ) and in != 0; }
  
  /// @note ECMA-262 empty-string: Boolean( "" ) -> false
  inline auto to_bool( const string_type& in ) noexcept { return not in.empty(); }
  
  /// @note: ECMA-262 array: Boolean( [] ) -> true
  inline auto to_bool( const array_type& ) noexcept { return true; }
  
  /// @note: ECMA-262 object: Boolean( {} ) -> true
  inline auto to_bool( const object_type& ) noexcept { return true; }
  
  /// @note: ECMA-262 null: Boolean( null ) -> false
  inline auto to_bool( const null_type& = null_type() ) noexcept { return false; }
  
  /// @brief ECMA-262 Boolean( in ) 互換変換
  inline auto to_bool( const value_type& in )
  {
    if ( in.is< boolean_type >() )
      return to_bool( in.get< boolean_type >() );
    if ( in.is< number_type >() )
      return to_bool( in.get< number_type >() );
    if ( in.is< string_type >() )
      return to_bool( in.get< string_type >() );
    return in.is< array_type >() or in.is< object_type >();
  }
  
  /// @brief to_bool した結果を value_type で得る syntax sugar
  inline auto to_bool_value( const value_type& in )
    -> value_type
  { return value_type( to_bool( in ) ); }
}
