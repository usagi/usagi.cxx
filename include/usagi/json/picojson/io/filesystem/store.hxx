#pragma once

#include "../../type.hxx"
#include "type.hxx"

#include <fstream>

namespace usagi::json::picojson::io::filesystem
{
  /// @exception std::ios_base::failure ファイルを開けない、または書けない
  inline auto store( const value_type& in, const path_type& filesystem_path )
    -> void
  {
    std::ofstream f;
    f.exceptions( std::ofstream::failbit | std::ofstream::badbit );
    f.open( filesystem_path, std::ofstream::binary );
    f << in;
    // デストラクターでは書き込みの失敗を検出できない
    f.close();
  }
  
  inline auto store_noexcept( const value_type& in, const path_type& filesystem_path )
    noexcept -> bool
  {
    try
    { store( in, filesystem_path ); }
    catch ( ... )
    { return false; }
    return true;
  }
}
