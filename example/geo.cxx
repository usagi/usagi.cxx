#include <usagi/coords.hxx>
#include <usagi/web_mercator.hxx>
#include <usagi/wgs84.hxx>

#include <array>
#include <iostream>

auto main() -> int
{
  using usagi::coords::CoordFrame3;
  
  // 羊蹄山を含む地図タイル
  const auto tile = usagi::web_mercator::angle_to_tile( 140.8114, 42.8267, 14 );
  std::cout << "14/" << tile.x << "/" << tile.y << "\n";
  
  // 札幌市時計台からの距離
  std::cout << usagi::wgs84::haversine_distance_m( 141.354389, 43.062083, 140.8114, 42.8267 ) / 1000 << " km\n";
  
  // 東へ 10 m 、北へ 20 m 、上へ 5 m の点を Unity の座標系へ
  const auto p = CoordFrame3::GIS_ENU.convert_to( CoordFrame3::UNITY_Y_UP_LH, std::array{ 10.0, 20.0, 5.0 } );
  std::cout << p[ 0 ] << ", " << p[ 1 ] << ", " << p[ 2 ] << "\n";
}
