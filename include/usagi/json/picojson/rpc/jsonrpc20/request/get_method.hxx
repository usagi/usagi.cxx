#pragma once

#include "../../../type.hxx"
#include "../constant.hxx"
#include "../exception_type.hxx"

namespace usagi::json::picojson::rpc::jsonrpc20
{
  /// @exception exception_type ( invalid_request ) method が無い、または文字列ではない
  inline auto get_method( const object_type& request )
    -> string_type
  {
    const auto i = request.find( key_method );
    if ( i == request.cend() or not i->second.is< string_type >() )
      throw exception_type( error_code_type::invalid_request, "method is not a string" );
    return i->second.get< string_type >();
  }
  
  inline auto get_method( const value_type& request )
    -> string_type
  {
    if ( not request.is< object_type >() )
      throw exception_type( error_code_type::invalid_request, "request is not an object" );
    return get_method( request.get< object_type >() );
  }
}
