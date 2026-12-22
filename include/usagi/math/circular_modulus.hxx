#pragma once

#include <type_traits>

namespace usagi
{
  namespace math
  {
    /// @brief 負の値でも連続した並びになる剰余 ( 例: circular_modulus( -1, 7 ) == 6 )
    /// @note x が符号付きで y が符号なしの場合は、x が巨大な正の値に化けないように y を符号付きにして計算する
    template < typename TX, typename TY >
    inline static auto circular_modulus( const TX x, const TY y )
    {
      if constexpr ( std::is_signed_v< TX > and std::is_unsigned_v< TY > )
        return circular_modulus( x, static_cast< std::make_signed_t< TY > >( y ) );
      else
      {
        const auto r = x % y;
        if constexpr ( std::is_signed_v< decltype( x % y ) > )
          return r < 0 ? r + y : r;
        else
          return r;
      }
    }
  }
}
