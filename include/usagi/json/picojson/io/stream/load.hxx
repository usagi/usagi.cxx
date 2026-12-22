#pragma once

#include "../../type.hxx"

#include <iterator>
#include <stdexcept>
#include <string>

namespace usagi::json::picojson::io::stream
{
  namespace detail
  {
    template < typename ITERATOR >
    auto load( const ITERATOR in )
      -> value_type
    {
      std::string e;
      value_type v;
      ::picojson::parse( v, in, ITERATOR(), &e );
      if ( not e.empty() )
        throw std::runtime_error( e );
      return v;
    }
  }
  
  /// @exception std::runtime_error JSON として読めない
  inline auto load( const std::istream_iterator< char > in ) -> value_type { return detail::load( in ); }
  inline auto load( const std::istreambuf_iterator< char > in ) -> value_type { return detail::load( in ); }
}
