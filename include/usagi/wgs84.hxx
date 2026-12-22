/// @file
/// @brief WGS 84 準拠楕円体の定数と、大圏距離
/// @note 名前と値は usagi.rs の usagi::wgs84 と同じ
#pragma once

#include "math/angle.hxx"
#include "math/interpolation.hxx"

#include <cmath>
#include <numbers>

namespace usagi::wgs84
{
  namespace consts
  {
    /// 扁平率の逆数 ( 定義値 )
    inline constexpr double INVERSE_FLATTENING = 298.257'223'563;
    inline constexpr double FLATTENING = 1.0 / INVERSE_FLATTENING;
    /// 赤道半径 [m] ( 定義値 )
    inline constexpr double MAJOR_RADIUS_IN_METER = 6'378'137.0;
    /// 極半径 [m]
    inline constexpr double MINOR_RADIUS_IN_METER = ( 1.0 - FLATTENING ) * MAJOR_RADIUS_IN_METER;
    /// 平均半径 ( 2a + b ) / 3 [m]
    inline constexpr double MEAN_RADIUS_IN_METER = ( 2.0 * MAJOR_RADIUS_IN_METER + MINOR_RADIUS_IN_METER ) / 3.0;
    /// 赤道の全長 [m]
    inline constexpr double EQUATOR_LENGTH_IN_METER = MAJOR_RADIUS_IN_METER * 2.0 * std::numbers::pi;
    /// 第一離心率の 2 乗
    inline constexpr double FIRST_ECCENTRICITY_SQUARED = FLATTENING * ( 2.0 - FLATTENING );
    /// 第二離心率の 2 乗
    inline constexpr double SECOND_ECCENTRICITY_SQUARED = FIRST_ECCENTRICITY_SQUARED / ( 1.0 - FIRST_ECCENTRICITY_SQUARED );
    /// 赤道から極までの子午線弧長 [m]
    inline constexpr double MERIDIAN_QUADRANT_IN_METER = 10'001'965.729'312'722;
    inline constexpr double LATITUDE_MAX_IN_METER = MERIDIAN_QUADRANT_IN_METER;
  }
  
  /// @brief 平均半径の球とみなした、2 点間の大圏距離 [m] ( Haversine )
  inline auto haversine_distance_m( const double lon1_deg, const double lat1_deg, const double lon2_deg, const double lat2_deg )
    -> double
  {
    const auto sin_dlat = std::sin( math::to_radians( lat2_deg - lat1_deg ) * 0.5 );
    const auto sin_dlon = std::sin( math::to_radians( lon2_deg - lon1_deg ) * 0.5 );
    const auto a = math::clamp01
      ( sin_dlat * sin_dlat
      + std::cos( math::to_radians( lat1_deg ) ) * std::cos( math::to_radians( lat2_deg ) ) * sin_dlon * sin_dlon
      );
    return 2.0 * consts::MEAN_RADIUS_IN_METER * std::asin( std::sqrt( a ) );
  }
}
