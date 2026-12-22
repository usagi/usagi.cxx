#pragma once

#include "../../../type.hxx"
#include "../exception_type.hxx"
#include "../is_jsonrpc20.hxx"
#include "get_method.hxx"
#include "get_params.hxx"

#include <tuple>

namespace usagi::json::picojson::rpc::jsonrpc20
{
  /// @return ( method, params )
  /// @exception exception_type ( invalid_request )
  inline auto extract_request( const value_type& request )
    -> std::tuple< string_type, value_type >
  {
    if ( not is_jsonrpc20( request ) )
      throw exception_type( error_code_type::invalid_request );
    return { get_method( request ), get_params( request ) };
  }
}
