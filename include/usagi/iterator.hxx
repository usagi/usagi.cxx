#pragma once

#include <ranges>

namespace usagi::iterator
{
  /// @brief イテレーターの組を range-based for で使えるようにする
  template < typename ITERATOR >
  constexpr auto make_range_object( const ITERATOR& a, const ITERATOR& b )
  { return std::ranges::subrange( a, b ); }
  
  /// @attention in は結果より長く存在すること
  template < typename ITERATABLE >
  constexpr auto make_range_object( const ITERATABLE& in )
  { return make_range_object( in.cbegin(), in.cend() ); }
}
