#pragma once

#include "make_value.hxx"

#include <string>
#include <utility>

namespace usagi::json::picojson
{
  namespace detail
  {
    inline auto emplace_all( object_type& ) -> void { }
    
    template < typename V, typename ... TAIL >
    auto emplace_all( object_type& o, const std::string& k, V&& v, TAIL&& ... tail )
      -> void
    {
      o.emplace( k, make_value( std::forward< V >( v ) ) );
      emplace_all( o, std::forward< TAIL >( tail ) ... );
    }
  }
  
  /// @brief make_object( "a", 1, "b", true ) -> {"a":1,"b":true}
  template < typename ... TS >
  auto make_object( TS&& ... vs )
    -> object_type
  {
    static_assert( sizeof ... ( TS ) % 2 == 0, "make_object requires pairs of a key and a value" );
    object_type o;
    detail::emplace_all( o, std::forward< TS >( vs ) ... );
    return o;
  }
  
  template < typename ... TS >
  auto make_object_value( TS&& ... vs )
    -> value_type
  { return value_type( make_object( std::forward< TS >( vs ) ... ) ); }
}
