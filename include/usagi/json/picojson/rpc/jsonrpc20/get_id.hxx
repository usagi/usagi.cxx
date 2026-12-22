#pragma once

#include "constant.hxx"
#include "../../type.hxx"

namespace usagi::json::picojson::rpc::jsonrpc20
{
  /// @brief id を抽出する
  /// @return 抽出できた場合には id 、抽出できなかった場合には null
  inline auto get_id( const object_type& in )
    -> value_type
  {
    const auto i = in.find( key_id );
    return i == in.cend() ? value_type() : i->second;
  }
  
  inline auto get_id( const value_type& in )
    -> value_type
  { return in.is< object_type >() ? get_id( in.get< object_type >() ) : value_type(); }
}
