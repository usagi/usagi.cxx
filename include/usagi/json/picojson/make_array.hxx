#pragma once

#include "make_value.hxx"

#include <utility>

namespace usagi::json::picojson
{
  /// @brief make_array( 1, "a", true ) -> [1,"a",true]
  template < typename ... TS >
  auto make_array( TS&& ... vs )
    -> array_type
  {
    array_type a;
    a.reserve( sizeof ... ( TS ) );
    ( a.push_back( make_value( std::forward< TS >( vs ) ) ), ... );
    return a;
  }
  
  template < typename ... TS >
  auto make_array_value( TS&& ... vs )
    -> value_type
  { return value_type( make_array( std::forward< TS >( vs ) ... ) ); }
}
