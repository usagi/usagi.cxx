#pragma once

#include "../../type.hxx"

#include <iterator>

namespace usagi::json::picojson::io::stream
{
  inline auto store( const value_type& v, const std::ostream_iterator< char > out )
    -> void
  { v.serialize( out ); }
}
