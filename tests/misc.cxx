#include "check.hxx"

#include <usagi/base64.hxx>
#include <usagi/compiler.hxx>
#include <usagi/container/indices_2d.hxx>
#include <usagi/environment.hxx>
#include <usagi/http/constant.hxx>
#include <usagi/iterator.hxx>
#include <usagi/math/circular_modulus.hxx>
#include <usagi/mutex.hxx>
#include <usagi/url_encode.hxx>

#include <cstdlib>
#include <string>
#include <vector>

auto main() -> int
{
  using usagi::math::circular_modulus;
  CHECK_EQ( circular_modulus( -1, 7 ), 6 );
  CHECK_EQ( circular_modulus( -7, 7 ), 0 );
  CHECK_EQ( circular_modulus(  8, 7 ), 1 );
  // 要素数は std::size_t で得られることが多い
  CHECK( circular_modulus( -1, std::size_t( 7 ) ) == 6 );
  CHECK( circular_modulus( -8, 7u ) == 6 );
  CHECK( circular_modulus( std::size_t( 8 ), std::size_t( 7 ) ) == 1 );

  // RFC 4648 10. Test Vectors
  const std::vector< std::pair< std::string, std::string > > vectors
  { { "", "" }, { "f", "Zg==" }, { "fo", "Zm8=" }, { "foo", "Zm9v" }, { "foob", "Zm9vYg==" }, { "fooba", "Zm9vYmE=" }, { "foobar", "Zm9vYmFy" } };
  for ( const auto& v : vectors )
  {
    CHECK_EQ( usagi::base64::encode( v.first ), v.second );
    CHECK_EQ( usagi::base64::decode( v.second ), v.first );
  }
  std::string bytes;
  for ( auto n = 0; n < 256; ++n )
    bytes.push_back( static_cast< char >( n ) );
  CHECK( usagi::base64::decode( usagi::base64::encode( bytes ) ) == bytes );

  CHECK_EQ( usagi::url_encode::encode( std::string( "aZ09-_.~ /?&\n" ) ), std::string( "aZ09-_.~%20%2F%3F%26%0A" ) );
  CHECK_EQ( usagi::url_encode::encode( std::string( "\xE3\x81\x86" ) ), std::string( "%E3%81%86" ) );

  using compiler = usagi::compiler::type;
  using environment = usagi::environment::type;
#if defined( _MSC_VER )
  CHECK( usagi::compiler::compile_time == compiler::MSVC );
#elif defined( __clang__ )
  CHECK( usagi::compiler::compile_time == compiler::CLANG );
#elif defined( __GNUC__ )
  CHECK( usagi::compiler::compile_time == compiler::GCC );
#endif
#if defined( _WIN32 )
  CHECK( usagi::environment::compile_time == environment::WINDOWS );
#elif defined( __linux__ )
  CHECK( usagi::environment::compile_time == environment::LINUX );
#endif

  usagi::mutex::read_write_mutex_type m;
  {
    usagi::mutex::read_lock_type a( m );
    usagi::mutex::read_lock_type b( m );
  }
  usagi::mutex::write_lock_type c( m );

  auto sum = 0;
  const std::vector< int > xs{ 1, 2, 3 };
  for ( const auto x : usagi::iterator::make_range_object( xs ) )
    sum += x;
  CHECK_EQ( sum, 6 );

  CHECK_EQ( std::string( usagi::http::http_separator ).size(), usagi::http::size_of_http_separator );

  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
