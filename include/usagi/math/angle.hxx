/// @file
/// @brief 角度
/// @note 名前と値は usagi.rs の usagi::math と同じ
#pragma once

#include <cmath>
#include <limits>
#include <numbers>

namespace usagi::math
{
  constexpr auto to_radians( const double degrees ) noexcept
    -> double
  { return degrees * ( std::numbers::pi / 180.0 ); }
  
  /// @brief [ 0, 360 ) に収める。有限でなければ NaN
  inline auto wrap_degrees_unsigned( const double degrees ) noexcept
    -> double
  {
    if ( not std::isfinite( degrees ) )
      return std::numeric_limits< double >::quiet_NaN();
    const auto r = std::fmod( degrees, 360.0 );
    const auto wrapped = r < 0.0 ? r + 360.0 : r;
    return wrapped >= 360.0 ? 0.0 : wrapped;
  }
  
  /// @brief [ -180, 180 ) に収める。有限でなければ NaN
  inline auto wrap_degrees_signed( const double degrees ) noexcept
    -> double
  { return wrap_degrees_unsigned( degrees + 180.0 ) - 180.0; }
}
