#include "check.hxx"

#include <usagi/compiler.hxx>
#include <usagi/environment.hxx>
#include <usagi/iterator.hxx>
#include <usagi/math/circular_modulus.hxx>
#include <usagi/mutex.hxx>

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


  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
