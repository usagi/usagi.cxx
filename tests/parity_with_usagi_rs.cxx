#include "check.hxx"
#include "golden_usagi_rs.hxx"

#include <usagi/coords.hxx>
#include <usagi/math.hxx>
#include <usagi/web_mercator.hxx>
#include <usagi/wgs84.hxx>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iterator>
#include <limits>

namespace
{
  constexpr auto nan = std::numeric_limits< double >::quiet_NaN();
  constexpr auto infinity = std::numeric_limits< double >::infinity();
  
  /// @note 三角関数などの最後の桁は標準ライブラリーによって異なる
  auto is_near( const double a, const double b )
  { return ( std::isnan( a ) and std::isnan( b ) ) or usagi::math::approx_eq( a, b, 1e-12, 1e-13 ); }
  
  auto test_coords()
  {
    using enum usagi::coords::SignedAxis3;
    using F = usagi::coords::CoordFrame3;
    
    static_assert( F::OPENGL_Y_UP_RH.is_orthogonal() );
    static_assert( F::OPENGL_Y_UP_RH.is_right_handed() );
    static_assert( F::GLTF_Y_UP_RH.is_right_handed() );
    static_assert( F::BLENDER_Z_UP_RH.is_right_handed() );
    static_assert( F::GIS_NED.is_right_handed() );
    static_assert( not F::UNITY_Y_UP_LH.is_right_handed() );
    static_assert( not F::UNREAL_Z_UP_LH.is_right_handed() );
    static_assert( not F::try_new( PosX, NegX, PosY ) );
    static_assert( F::try_new( PosX, PosZ, PosY ) == F::GIS_ENU );
    static_assert( -PosY == NegY and -NegZ == PosZ );
    
    constexpr F frames[] = { F::OPENGL_Y_UP_RH, F::GLTF_Y_UP_RH, F::UNITY_Y_UP_LH, F::BLENDER_Z_UP_RH, F::GIS_NED, F::UNREAL_Z_UP_LH };
    constexpr auto p = std::array{ 12.5, -34.0, 7.25 };
    for ( std::size_t n = 0; n < std::size( frames ); ++n )
    {
      CHECK( std::ranges::equal( F::GIS_ENU.convert_to( frames[ n ], p ), golden_coords[ n ] ) );
      for ( const auto& b : frames )
        CHECK( b.convert_to( F::GIS_ENU, frames[ n ].convert_to( b, F::GIS_ENU.convert_to( frames[ n ], p ) ) ) == p );
    }
    static_assert( F::GIS_ENU.convert_to( F::OPENGL_Y_UP_RH, std::array{ 10.f, 20.f, 5.f } ) == std::array{ 10.f, 5.f, -20.f } );
  }
  
  auto test_geo()
  {
    namespace wm = usagi::web_mercator;
    for ( const auto& g : golden_geo )
    {
      const auto lod = static_cast< std::uint8_t >( g.lod );
      const auto p = wm::angle_to_pixel_f64( g.lon, g.lat, lod );
      CHECK( is_near( p.x, g.px ) );
      CHECK( is_near( p.y, g.py ) );
      if ( lod <= 22 )
        CHECK( wm::angle_to_tile( g.lon, g.lat, lod ) == ( wm::Index{ g.tx, g.ty } ) );
      const auto b = wm::pixel_to_angle_f64( { g.px, g.py }, lod );
      CHECK( is_near( b.longitude, g.back_lon ) );
      CHECK( usagi::math::approx_eq( b.latitude, g.back_lat, 1e-11, 0.0 ) );
      CHECK( is_near( wm::meters_per_pixel( g.lat, lod ), g.resolution ) );
      CHECK( usagi::math::approx_eq( usagi::wgs84::haversine_distance_m( 141.0, 43.0, g.lon, g.lat ), g.distance, 1e-6, 1e-12 ) );
    }
    
    static_assert( wm::tiles_in_arris( 0 ) == 1 );
    static_assert( wm::pixels_in_arris( 24 ) == std::uint64_t( 256 ) << 24 );
    static_assert( wm::pixels_in_arris( 255 ) == std::uint64_t( 1 ) << 63 );
    static_assert( wm::pixel_to_tile( { 512 + 42, 768 + 99 } ) == wm::Index{ 2, 3 } );
    for ( const auto t : wm::to_upper_tiles( { 14600, 6031 } ) )
      CHECK( wm::to_lower_tile( t ) == ( wm::Index{ 14600, 6031 } ) );
    CHECK( wm::angle_to_tile( nan, 0.0, 3 ) == ( wm::Index{ 0, 0 } ) );
    CHECK( wm::angle_to_tile( 180.0, -90.0, 3 ) == ( wm::Index{ 7, 7 } ) );
    
    namespace c = usagi::wgs84::consts;
    const double constants[] = { c::FLATTENING, c::MINOR_RADIUS_IN_METER, c::MEAN_RADIUS_IN_METER, c::EQUATOR_LENGTH_IN_METER, c::FIRST_ECCENTRICITY_SQUARED, c::SECOND_ECCENTRICITY_SQUARED };
    CHECK( std::ranges::equal( constants, golden_wgs84 ) );
  }
  
  auto test_math()
  {
    using namespace usagi::math;
    
    for ( const auto& g : golden_wrap )
    {
      CHECK( is_near( wrap_degrees_unsigned( g[ 0 ] ), g[ 1 ] ) );
      CHECK( is_near( wrap_degrees_signed( g[ 0 ] ), g[ 2 ] ) );
    }
    CHECK( std::isnan( wrap_degrees_signed( infinity ) ) );
    
    OneEuroFilter f( 1.0, 0.05, 1.0 );
    CHECK( not f.last_value() );
    for ( const auto& g : golden_one_euro )
      CHECK( is_near( f.filter( g[ 0 ], g[ 1 ] ), g[ 2 ] ) );
    f.reset();
    CHECK_EQ( f.filter( 5.0, 1.0 ), 5.0 );
    
    CHECK( is_near( exp_decay_lerp( 3.0, 100.0, 3.0, 0.25 ), golden_exp_decay ) );
    CHECK( is_near( smoothstep( 0.0, 10.0, 3.3 ), golden_smoothstep ) );
    CHECK_EQ( exp_decay_lerp( 3.0, 100.0, 3.0, 0.0 ), 3.0 );
    
    static_assert( clamp( 99, 0, 10 ) == 10 );
    CHECK( std::isnan( clamp( nan, 0.0, 1.0 ) ) );
    CHECK_THROWS( clamp( 1, 2, 0 ) );
    CHECK_THROWS( clamp( 1.0, nan, 2.0 ) );
    static_assert( remap( 25.0, 0.0, 100.0, -2.0, 2.0 ) == -1.0 );
    static_assert( inverse_lerp( 5.0, 5.0, 7.0 ) == 0.0 );
    static_assert( approx_eq( infinity, infinity, 0.0, 0.0 ) );
    static_assert( not approx_eq( nan, nan, 1.0, 1.0 ) );
  }
}

auto main() -> int
{
  test_coords();
  test_geo();
  test_math();
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
