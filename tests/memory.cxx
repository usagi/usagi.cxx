#include "check.hxx"

// OFFSETOF の後に読み込んでも、残り 2 つのマクロが定義されること (#2, #3)
#include <usagi/memory/offsetof.hxx>
#include <usagi/memory/array_elementsof.hxx>
#include <usagi/memory/elementsof.hxx>
#include <usagi/memory/wake_ptr.hxx>
#include <usagi/memory.hxx>

#include <cstdlib>
#include <vector>

struct pod { char a; int b; double c[ 4 ]; };

auto main() -> int
{
  int xs[ 7 ] = { };
  CHECK_EQ( ARRAY_ELEMENTSOF( xs ), std::size_t( 7 ) );
  CHECK_EQ( ELEMENTSOF( double[ 5 ], double ), std::size_t( 5 ) );
  CHECK_EQ( OFFSETOF( pod, a ), std::size_t( 0 ) );
  CHECK_EQ( OFFSETOF( pod, b ), sizeof( int ) );
  (void)xs;

  auto s = std::make_shared< std::vector< int > >();
  usagi::memory::wake_ptr< std::vector< int > > w = s;
  w->push_back( 123 );
  CHECK_EQ( ( *w )[ 0 ], 123 );
  CHECK_EQ( s.use_count(), 1L );
  s.reset();
  CHECK_THROWS( w->size() );
  CHECK_THROWS( *w );

  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
