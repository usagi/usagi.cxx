#pragma once

#include "../../type.hxx"
#include "type.hxx"
#include "../stream/load.hxx"

#include <fstream>
#include <iterator>
#include <optional>

namespace usagi::json::picojson::io::filesystem
{
  /// @exception std::ios_base::failure ファイルを開けない、または読めない
  /// @exception std::runtime_error JSON として読めない
  inline auto load( const path_type& filesystem_path )
    -> value_type
  {
    std::ifstream f;
    f.exceptions( std::ifstream::failbit | std::ifstream::badbit );
    f.open( filesystem_path, std::ifstream::binary );
    return stream::load( std::istreambuf_iterator< char >( f ) );
  }
  
  inline auto load_optional( const path_type& in )
    noexcept -> std::optional< value_type >
  {
    try
    { return load( in ); }
    catch ( ... )
    { return std::nullopt; }
  }
}
