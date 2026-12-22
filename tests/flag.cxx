#include "check.hxx"

#include <usagi/flag.hxx>

#include <cstdlib>
#include <string>

enum class modern : unsigned char { a = 1, b = 2, c = 4 };
enum legacy { d = 1, e = 2, f = 4 };
#define Z_G 1
#define Z_H ( Z_G << 1 )

auto main() -> int
{
  usagi::flag::wrapper< modern > o;
  o + modern::a + modern::b - modern::a;
  CHECK( o.value == modern::b );
  CHECK( o.has( modern::b ) );
  CHECK( not o.has( modern::a ) );
  CHECK_EQ( o.to_string(), std::string( "00000010" ) );

  usagi::flag::wrapper< legacy > p;
  p + d + f;
  CHECK_EQ( static_cast< int >( p.underlying_value() ), 5 );

  usagi::flag::wrapper< decltype( Z_G ) > q;
  q + Z_G + Z_H;
  CHECK_EQ( q.value, 3 );
  q.reset();
  CHECK_EQ( q.value, 0 );
  q.all();
  CHECK_EQ( q.value, -1 );

  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
