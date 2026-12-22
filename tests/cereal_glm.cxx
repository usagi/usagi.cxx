#include "check.hxx"

#include <usagi/cereal/type/glm.hxx>

#include <cereal/archives/json.hpp>
#include <cereal/archives/portable_binary.hpp>

#include <cstdlib>
#include <sstream>
#include <string>

namespace
{
  template < typename OUTPUT, typename INPUT, typename T >
  auto round_trip( const T& in )
  {
    std::stringstream s;
    { OUTPUT a( s ); a( in ); }
    T out( 0 );
    { INPUT a( s ); a( out ); }
    return out == in;
  }
  
  template < typename T >
  auto test( const T& v )
  {
    CHECK( round_trip< cereal::JSONOutputArchive, cereal::JSONInputArchive >( v ) );
    CHECK( round_trip< cereal::PortableBinaryOutputArchive, cereal::PortableBinaryInputArchive >( v ) );
  }
  
  template < typename T >
  auto make_matrix()
  {
    T m( 0 );
    auto n = 0;
    for ( auto c = 0; c < T::length(); ++c )
      for ( auto r = 0; r < T::col_type::length(); ++r )
        m[ c ][ r ] = static_cast< typename T::value_type >( ++n );
    return m;
  }
}

auto main() -> int
{
  test( glm::vec1( 1 ) );
  test( glm::vec2( 1, 2 ) );
  test( glm::dvec3( 1, 2, 3 ) );
  test( glm::ivec4( 1, 2, 3, 4 ) );
  
  const auto q = glm::quat( 1, 2, 3, 4 );
  {
    std::stringstream s;
    { cereal::JSONOutputArchive a( s ); a( cereal::make_nvp( "q", q ) ); }
    CHECK( s.str().find( "\"w\": 1.0" ) != std::string::npos );
    glm::quat r( 0, 0, 0, 0 );
    { cereal::JSONInputArchive a( s ); a( cereal::make_nvp( "q", r ) ); }
    CHECK( r == q );
  }
  
  test( make_matrix< glm::mat2 >() );
  test( make_matrix< glm::mat3 >() );
  test( make_matrix< glm::dmat4 >() );
  // 2.0.0 より前は一部の列が失われていた
  test( make_matrix< glm::mat2x3 >() );
  test( make_matrix< glm::mat3x2 >() );
  test( make_matrix< glm::mat4x2 >() );
  test( make_matrix< glm::mat4x3 >() );
  test( make_matrix< glm::mat2x4 >() );
  test( make_matrix< glm::mat3x4 >() );
  
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
