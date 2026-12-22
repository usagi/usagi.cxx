#pragma once

#include "../../type.hxx"

namespace usagi::json::picojson::io::string
{
  inline auto store( const value_type& in, string_type& out )
    -> void
  { out = in.serialize(); }
  
  inline auto store_noexcept( const value_type& in, string_type& out )
    noexcept -> bool
  {
    try
    { store( in, out ); }
    catch ( ... )
    { return false; }
    return true;
  }
}
