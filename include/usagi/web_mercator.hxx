/// @file
/// @brief Web メルカトル ( EPSG:3857 ) の地図タイルとピクセルの座標
/// @note 名前と値は usagi.rs の usagi::web_mercator と同じ
#pragma once

#include "math/angle.hxx"
#include "math/interpolation.hxx"
#include "wgs84.hxx"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>

namespace usagi::web_mercator
{
  namespace consts
  {
    /// タイルの一辺のピクセル数
    inline constexpr std::uint64_t PIXELS_IN_TILE_ARRIS = 256;
    /// 地図が正方形になる緯度の上限 [deg]
    inline constexpr double CRITICAL_LATITUDE = 85.051'128'779'806'6;
    /// 投影後の X, Y の上限 [m]
    inline constexpr double PROJECTED_HALF_SPAN_IN_METERS = std::numbers::pi * wgs84::consts::MAJOR_RADIUS_IN_METER;
    /// 赤道から CRITICAL_LATITUDE までの子午線弧長 [m]
    inline constexpr double CRITICAL_LATITUDE_IN_METERS = 9'449'049.335'389'04;
    /// ピクセル数が std::uint64_t に収まるズームレベルの上限
    inline constexpr std::uint8_t MAX_LEVEL_OF_DETAIL = 55;
  }
  
  /// @brief タイルまたは整数のピクセルの座標
  struct Index
  {
    std::uint64_t x;
    std::uint64_t y;
    constexpr auto operator==( const Index& ) const noexcept -> bool = default;
  };
  
  /// @brief 小数を含むピクセルの座標
  struct Pixel
  {
    double x;
    double y;
  };
  
  struct LonLat
  {
    double longitude;
    double latitude;
  };
  
  /// @brief 地図の一辺のタイル数
  constexpr auto tiles_in_arris( const std::uint8_t level_of_detail ) noexcept
    -> std::uint64_t
  { return std::uint64_t( 1 ) << std::min( level_of_detail, consts::MAX_LEVEL_OF_DETAIL ); }
  
  /// @brief 地図の一辺のピクセル数
  constexpr auto pixels_in_arris( const std::uint8_t level_of_detail ) noexcept
    -> std::uint64_t
  { return consts::PIXELS_IN_TILE_ARRIS * tiles_in_arris( level_of_detail ); }
  
  constexpr auto pixel_to_tile( const Index pixel ) noexcept
    -> Index
  { return { pixel.x / consts::PIXELS_IN_TILE_ARRIS, pixel.y / consts::PIXELS_IN_TILE_ARRIS }; }
  
  /// @brief 1 つ粗いズームレベルの親タイル
  constexpr auto to_lower_tile( const Index tile ) noexcept
    -> Index
  { return { tile.x >> 1, tile.y >> 1 }; }
  
  /// @brief 1 つ細かいズームレベルの 4 枚の子タイル
  constexpr auto to_upper_tiles( const Index tile ) noexcept
    -> std::array< Index, 4 >
  {
    const auto x = tile.x << 1;
    const auto y = tile.y << 1;
    return { { { x, y }, { x + 1, y }, { x, y + 1 }, { x + 1, y + 1 } } };
  }
  
  /// @brief 1 ピクセルあたりの地上の距離 [m]
  inline auto meters_per_pixel( const double latitude, const std::uint8_t level_of_detail )
    -> double
  {
    const auto lat = math::clamp( latitude, -consts::CRITICAL_LATITUDE, consts::CRITICAL_LATITUDE );
    return std::cos( math::to_radians( lat ) ) * wgs84::consts::EQUATOR_LENGTH_IN_METER / std::ldexp( 256.0, level_of_detail );
  }
  
  /// @note 緯度は CRITICAL_LATITUDE に収めるため、極でも発散しない
  inline auto angle_to_pixel_f64( const double longitude, const double latitude, const std::uint8_t level_of_detail )
    -> Pixel
  {
    const auto lon = longitude >= -180.0 and longitude <= 180.0 ? longitude : math::wrap_degrees_signed( longitude );
    const auto lat = math::clamp( latitude, -consts::CRITICAL_LATITUDE, consts::CRITICAL_LATITUDE );
    const auto sin_lat = std::sin( math::to_radians( lat ) );
    const auto x = ( lon + 180.0 ) / 360.0;
    const auto y = 0.5 - std::log( ( 1.0 + sin_lat ) / ( 1.0 - sin_lat ) ) / ( 4.0 * std::numbers::pi );
    const auto span = static_cast< double >( pixels_in_arris( level_of_detail ) );
    return { math::clamp( x * span, 0.0, span ), math::clamp( y * span, 0.0, span ) };
  }
  
  /// @note 有限でない入力は ( 0, 0 ) になる
  inline auto angle_to_pixel( const double longitude, const double latitude, const std::uint8_t level_of_detail )
    -> Index
  {
    const auto p = angle_to_pixel_f64( longitude, latitude, level_of_detail );
    if ( not std::isfinite( p.x ) or not std::isfinite( p.y ) )
      return { 0, 0 };
    const auto max = pixels_in_arris( level_of_detail ) - 1;
    return { std::min( static_cast< std::uint64_t >( p.x ), max ), std::min( static_cast< std::uint64_t >( p.y ), max ) };
  }
  
  inline auto angle_to_tile( const double longitude, const double latitude, const std::uint8_t level_of_detail )
    -> Index
  { return pixel_to_tile( angle_to_pixel( longitude, latitude, level_of_detail ) ); }
  
  inline auto pixel_to_angle_f64( const Pixel pixel, const std::uint8_t level_of_detail )
    -> LonLat
  {
    const auto span = static_cast< double >( pixels_in_arris( level_of_detail ) );
    const auto x = math::clamp( pixel.x, 0.0, span ) / span - 0.5;
    const auto y = 0.5 - math::clamp( pixel.y, 0.0, span ) / span;
    return { 360.0 * x, 90.0 - 360.0 * std::atan( std::exp( -y * 2.0 * std::numbers::pi ) ) / std::numbers::pi };
  }
  
  inline auto pixel_to_angle( const Index pixel, const std::uint8_t level_of_detail )
    -> LonLat
  { return pixel_to_angle_f64( { static_cast< double >( pixel.x ), static_cast< double >( pixel.y ) }, level_of_detail ); }
}
