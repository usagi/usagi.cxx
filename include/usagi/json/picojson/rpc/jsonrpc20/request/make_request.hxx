#pragma once

#include "../../../type.hxx"
#include "../../../make_object.hxx"
#include "../constant.hxx"

#include <array>
#include <cstdint>
#include <format>
#include <random>
#include <string>
#include <utility>

namespace usagi::json::picojson::rpc::jsonrpc20
{
  namespace detail
  {
    /// @brief UUID version 4 ( RFC 9562 )
    inline auto make_uuidv4()
      -> std::string
    {
      std::random_device r;
      std::array< std::uint32_t, 4 > v{ };
      for ( auto& a : v )
        a = static_cast< std::uint32_t >( r() );
      v[ 1 ] = ( v[ 1 ] & 0xFFFF0FFF ) | 0x00004000; // version
      v[ 2 ] = ( v[ 2 ] & 0x3FFFFFFF ) | 0x80000000; // variant
      return std::format( "{:08x}-{:04x}-{:04x}-{:04x}-{:04x}{:08x}", v[ 0 ], v[ 1 ] >> 16, v[ 1 ] & 0xFFFF, v[ 2 ] >> 16, v[ 2 ] & 0xFFFF, v[ 3 ] );
    }
  }
  
  inline auto make_request
  ( const std::string& method
  , const value_type& params = value_type()
  , const value_type& id = value_type()
  ) -> value_type
  {
    return
      make_object_value
      ( key_jsonrpc , value_jsonrpc
      , key_method  , method
      , key_params  , params
      , key_id      , id
      );
  }
  
  inline auto make_request_with_uuidv4
  ( const std::string& method
  , const value_type& params = value_type()
  ) -> value_type
  { return make_request( method, params, value_type( detail::make_uuidv4() ) ); }
  
  /// @brief 応答を求めない要求 ( id が無い )
  inline auto make_notification
  ( const std::string& method
  , const value_type& params = value_type()
  ) -> value_type
  {
    auto o = make_object( key_jsonrpc, value_jsonrpc, key_method, method );
    if ( not params.is< null_type >() )
      o.emplace( key_params, params );
    return value_type( std::move( o ) );
  }
}
