#pragma once

#include "constant.hxx"
#include "../../type.hxx"

namespace usagi::json::picojson::rpc::jsonrpc20
{
  inline auto is_jsonrpc20( const object_type& request )
    -> bool
  {
    const auto i = request.find( key_jsonrpc );
    return i != request.cend() and i->second.is< string_type >() and i->second.get< string_type >() == value_jsonrpc;
  }
  
  inline auto is_jsonrpc20( const value_type& request )
    -> bool
  { return request.is< object_type >() and is_jsonrpc20( request.get< object_type >() ); }
}
