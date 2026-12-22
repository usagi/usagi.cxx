#pragma once

#include "../../../type.hxx"
#include "../constant.hxx"
#include "../exception_type.hxx"

namespace usagi::json::picojson::rpc::jsonrpc20
{
  /// @return params 。無ければ null
  inline auto get_params( const object_type& request )
    -> value_type
  {
    const auto i = request.find( key_params );
    return i == request.cend() ? value_type() : i->second;
  }
  
  inline auto get_params( const value_type& request )
    -> value_type
  {
    if ( not request.is< object_type >() )
      throw exception_type( error_code_type::invalid_request, "request is not an object" );
    return get_params( request.get< object_type >() );
  }
}
