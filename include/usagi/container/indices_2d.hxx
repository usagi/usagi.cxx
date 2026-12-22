#pragma once

#include <cstddef>
#include <ostream>

namespace usagi::container
{
  struct indices_2d final
  {
    std::size_t x = 0;
    std::size_t y = 0;
    
    constexpr auto operator==( const indices_2d& ) const noexcept -> bool = default;
  };
  
  inline auto operator<<( std::ostream& o , const indices_2d& indices )
    -> std::ostream&
  { return o << indices.x << " " << indices.y; }
}
