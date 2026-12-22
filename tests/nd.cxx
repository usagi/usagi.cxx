#include "check.hxx"

#include <usagi/nd.hxx>

#include <array>
#include <cstdlib>
#include <limits>
#include <memory>
#include <numeric>
#include <string>
#include <vector>

auto main() -> int
{
  using namespace usagi::nd;
  
  std::vector< int > raw{ 1, 2, 3, 4, 5, 6 };
  
  // 固定長の組として見る
  {
    const auto pairs = try_as_arrays< 2 >( raw );
    CHECK( pairs.has_value() );
    CHECK_EQ( pairs->size(), std::size_t( 3 ) );
    CHECK_EQ( ( *pairs )[ 2 ][ 1 ], 6 );
    static_assert( decltype( ( *pairs )[ 0 ] )::extent == 2 );
    CHECK( try_as_arrays< 4 >( raw ).error() == ( NotDivisible{ 6, 4, 2 } ) );
    CHECK_EQ( to_string( NotDivisible{ 6, 4, 2 } ), std::string( "length 6 is not divisible by dimension 4 (remainder 2)" ) );
    
    ( *try_as_arrays< 3 >( raw ) )[ 1 ][ 0 ] = 40;
    CHECK_EQ( raw[ 3 ], 40 );
    auto sum = 0;
    sum += 6;
    for ( const auto p : *try_as_arrays< 3 >( std::as_const( raw ) ) )
      sum += p[ 0 ];
    CHECK_EQ( sum, 47 );
  }
  
  // ムーブだけできる型でもよい
  {
    std::vector< std::unique_ptr< int > > v;
    for ( auto n = 0; n < 4; ++n )
      v.push_back( std::make_unique< int >( n ) );
    CHECK( not vec_into_arrays< 3 >( std::move( v ) ) );
    CHECK_EQ( v.size(), std::size_t( 4 ) ); // 失敗したら元のまま
    const auto a = vec_into_arrays< 2 >( std::move( v ) );
    CHECK_EQ( *( *a )[ 1 ][ 0 ], 2 );
    
    CHECK( vec_into_arrays_padded< 4 >( std::vector{ 1, 2, 3, 4, 5 }, 0 ) == ( std::vector< std::array< int, 4 > >{ { 1, 2, 3, 4 }, { 5, 0, 0, 0 } } ) );
    CHECK( vec_flatten_arrays( std::vector< std::array< int, 2 > >{ { 1, 2 }, { 3, 4 } } ) == ( std::vector{ 1, 2, 3, 4 } ) );
  }
  
  // 所有しないグリッド
  {
    const auto r = Grid2Ref< int >::from_span( raw, 3, 2 );
    CHECK( r.has_value() );
    CHECK_EQ( ( *r )( 0, 1 ), 40 );
    CHECK( r->get( 3, 0 ) == nullptr );
    CHECK_THROWS( ( *r )( 0, 2 ) );
    CHECK_THROWS( r->row( 2 ) );
    CHECK_EQ( r->row( 1 )[ 2 ], 6 );
    CHECK( Grid2Ref< int >::from_span( raw, 4, 2 ).error() == ( GridSizeMismatch{ 4, 2, 6 } ) );
    // 掛け算が一周して要素数と一致する大きさも拒む
    constexpr auto half = std::numeric_limits< std::size_t >::max() / 2 + 1;
    CHECK( not Grid2Ref< int >::from_span( { }, half, 2 ) );
    
    auto m = *Grid2Mut< int >::from_span( raw, 3, 2 );
    m( 2, 1 ) = 60;
    CHECK_EQ( raw[ 5 ], 60 );
  }
  
  // 所有するグリッド
  {
    auto g = Grid2< int >::from_fn( 4, 3, []( const auto x, const auto y ){ return static_cast< int >( y * 10 + x ); } );
    CHECK_EQ( g( 2, 1 ), 12 );
    g( 2, 1 ) = 99;
    CHECK_EQ( *g.get( 2, 1 ), 99 );
    CHECK_EQ( g.map( []( auto, auto, const int v ){ return v * 2.0; } )( 2, 1 ), 198.0 );
    CHECK_EQ( g.neighbors4( 0, 0 ).size(), std::size_t( 2 ) );
    CHECK_EQ( g.neighbors4( 1, 1 ).size(), std::size_t( 4 ) );
    CHECK_EQ( g.neighbors4( 4, 0 ).size(), std::size_t( 0 ) );
    CHECK( *g.neighbors4( 3, 2 ).begin() == ( usagi::container::indices_2d{ 3, 1 } ) );
    auto sum = 0;
    for ( const auto row : g.rows() )
      sum += std::accumulate( row.begin(), row.end(), 0 );
    CHECK_EQ( sum, 6 + 46 + 86 + 99 - 12 );
    
    CHECK( Grid2< int >::filled( 2, 1, 7 ) == *Grid2< int >::from_vec( { 7, 7 }, 2, 1 ) );
    CHECK( not Grid2< int >::from_vec( { 7, 7 }, 2, 2 ) );
    CHECK_THROWS( Grid2< char >::filled( std::numeric_limits< std::size_t >::max(), 2, ' ' ) );
    CHECK_EQ( std::move( g ).into_vec().size(), std::size_t( 12 ) );
  }
  
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
