#pragma once

#include "../../type.hxx"

#include <optional>
#include <stdexcept>
#include <string>

namespace usagi::json::picojson::io::string
{
  /// @exception std::runtime_error JSON として読めない
  inline auto load( const std::string& json_string )
    -> value_type
  {
    value_type v;
    const auto e = ::picojson::parse( v, json_string );
    if ( not e.empty() )
      throw std::runtime_error( e );
    return v;
  }
  
  inline auto load_optional( const std::string& in )
    noexcept -> std::optional< value_type >
  {
    try
    { return load( in ); }
    catch ( ... )
    { return std::nullopt; }
  }
}
