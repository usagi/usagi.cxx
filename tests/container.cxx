#include "check.hxx"

#include <usagi/container/circular_tile.hxx>

#include <cstdint>
#include <cstdlib>
#include <sstream>
#include <string>
#include <vector>

namespace
{
  template < typename T >
  auto to_string( const T& v )
  {
    std::ostringstream s;
    s << v;
    return s.str();
  }
}

auto main() -> int
{
  using usagi::container::circular_tile;
  using usagi::container::indices_2d;
  
  circular_tile< int > t( 3, 2 );
  auto n = 0;
  t.apply( [ & ]( auto& v ){ v = ++n; } );
  CHECK_EQ( to_string( t ), std::string( "1 2 3 \n4 5 6 \n" ) );
  CHECK_EQ( t.size(), std::size_t( 6 ) );
  
  // 回り込み
  CHECK_EQ( t( -1, -1 ), 6 );
  CHECK_EQ( t( 3, 2 ), 1 );
  CHECK_EQ( t( std::size_t( 4 ), std::size_t( 1 ) ), 5 );
  CHECK_EQ( t( std::int8_t( -4 ), std::int8_t( 0 ) ), 3 );
  CHECK_EQ( t( indices_2d{ 2, 1 } ), 6 );
  
  // 中央は ( 1, 1 )
  CHECK_EQ( t.from_center( 0, 0 ), 5 );
  CHECK_EQ( t.from_center( -2, 0 ), 6 );
  CHECK_EQ( t.from_center( 0, -1 ), 2 );
  struct { int x, y; } delta{ 1, -1 };
  CHECK_EQ( t.from_center( delta ), 3 );
  CHECK_EQ( std::as_const( t ).from_center( delta ), 3 );
  
  t.shift_to_right( { 7, 8 } );
  CHECK_EQ( to_string( t ), std::string( "2 3 7 \n5 6 8 \n" ) );
  t.shift_to_bottom( std::vector< int >{ 9, 10, 11 } );
  CHECK_EQ( to_string( t ), std::string( "5 6 8 \n9 10 11 \n" ) );
  t.shift_to_left( 0 );
  CHECK_EQ( to_string( t ), std::string( "0 5 6 \n0 9 10 \n" ) );
  t.shift_to_top();
  CHECK_EQ( to_string( t ), std::string( "0 0 0 \n0 5 6 \n" ) );
  
  CHECK_THROWS( t.shift_to_right( { 1, 2, 3 } ) );
  CHECK_THROWS( t.shift_to_top( { 1, 2 } ) );
  CHECK_EQ( to_string( t ), std::string( "0 0 0 \n0 5 6 \n" ) );
  
  auto notified = std::size_t( 0 );
  t.on_cols_resize_before = [ & ]( const auto& self, const auto size ){ notified += self.cols_size() * 10 + size; };
  t.on_cols_resize_after  = [ & ]( const auto& self, const auto size ){ notified += self.cols_size() * 1000 + size * 100; };
  t.resize( 2, 3, -1 );
  CHECK_EQ( to_string( t ), std::string( "0 0 \n0 5 \n-1 -1 \n" ) );
  CHECK_EQ( notified, std::size_t( 32 + 2200 ) );
  CHECK_THROWS( t.resize_cols( 0 ) );
  CHECK_THROWS( circular_tile< int >( 0 ) );
  
  // 1 x 1 でも壊れない
  circular_tile< std::string > one( 1 );
  one.shift_to_left( std::string( "a" ) );
  one.shift_to_top( std::vector< std::string >{ "b" } );
  CHECK_EQ( one( 5, -5 ), std::string( "b" ) );
  
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
