#include "check.hxx"

#include <usagi/chrono.hxx>

#include <chrono>
#include <cstdlib>
#include <string>

using namespace std::chrono;
using usagi::chrono::from_iso8601;
using usagi::chrono::to_string_iso8601_gmt;
using usagi::chrono::to_string_iso8601_jst;
using usagi::chrono::to_time_t;

namespace
{
  auto set_time_zone( const char* name )
  {
#ifdef _WIN32
    _putenv_s( "TZ", name );
    _tzset();
#else
    setenv( "TZ", name, 1 );
    tzset();
#endif
  }

  auto parse( const std::string& s ) { return static_cast< long long >( system_clock::to_time_t( from_iso8601( s ) ) ); }

  auto at( const long long seconds, const milliseconds fraction = milliseconds( 0 ) )
  { return system_clock::time_point( duration_cast< system_clock::duration >( std::chrono::seconds( seconds ) + fraction ) ); }

  using tp = system_clock::time_point;

  // 2017-02-13T00:00:00Z, 2017-07-01T00:00:00Z
  constexpr auto winter = 1486944000ll;
  constexpr auto summer = 1498867200ll;

  auto test_from_iso8601()
  {
    CHECK_EQ( parse( "1970-01-01T00:00:00Z" ), 0ll );
    CHECK_EQ( parse( "2017-02-13T00:00:00Z" ), winter );
    CHECK_EQ( parse( "2017-07-01T00:00:00Z" ), summer );
    CHECK_EQ( parse( "2017-02-13T09:00:00+09:00" ), winter );
    CHECK_EQ( parse( "2017-02-13T05:30:00+05:30" ), winter );
    CHECK_EQ( parse( "2017-02-12T19:00:00-05:00" ), winter );
    CHECK_EQ( parse( "2017-02-12T20:30:00-03:30" ), winter );
    CHECK_EQ( parse( "2016-02-29T00:00:00Z" ), 1456704000ll );
    CHECK_THROWS( from_iso8601( "2017-02-13T00:00:00" ) );
    CHECK_THROWS( from_iso8601( "hoge" ) );
    CHECK_THROWS( from_iso8601( "hogeZ" ) );
    CHECK_THROWS( from_iso8601( "2017-02-13T00:00:00+xx:yy" ) );
  }

  auto test_to_string()
  {
    CHECK_EQ( to_string_iso8601_gmt( at( winter ) ), std::string( "2017-02-13T00:00:00Z" ) );
    CHECK_EQ( ( to_string_iso8601_gmt< tp, milliseconds >( at( winter, milliseconds(   7 ) ) ) ), std::string( "2017-02-13T00:00:00.007Z" ) );
    CHECK_EQ( ( to_string_iso8601_gmt< tp, milliseconds >( at( winter, milliseconds( 999 ) ) + microseconds( 900 ) ) ), std::string( "2017-02-13T00:00:00.999Z" ) );
    CHECK_EQ( to_time_t( at( winter, milliseconds( 999 ) ) + microseconds( 999 ) ), static_cast< std::time_t >( winter ) );
  }
}

auto main() -> int
{
  // POSIX 形式の TZ は Windows の CRT でも解釈できる
  set_time_zone( "UTC0" );
  test_from_iso8601();
  test_to_string();
  CHECK_EQ( to_string_iso8601_jst( at( winter ) ), std::string( "2017-02-13T00:00:00+00:00" ) );

  set_time_zone( "JST-9" );
  test_from_iso8601();
  test_to_string();
  CHECK_EQ( to_string_iso8601_jst( at( winter ) ), std::string( "2017-02-13T09:00:00+09:00" ) );
  CHECK_EQ( ( to_string_iso8601_jst< tp, milliseconds >( at( winter, milliseconds( 120 ) ) ) ), std::string( "2017-02-13T09:00:00.120+09:00" ) );

  set_time_zone( "IST-5:30" );
  test_from_iso8601();
  CHECK_EQ( to_string_iso8601_jst( at( winter ) ), std::string( "2017-02-13T05:30:00+05:30" ) );

  // 夏時間のある地域
  set_time_zone( "EST5EDT" );
  test_from_iso8601();
  CHECK_EQ( to_string_iso8601_jst( at( winter ) ), std::string( "2017-02-12T19:00:00-05:00" ) );
  CHECK_EQ( to_string_iso8601_jst( at( summer ) ), std::string( "2017-06-30T20:00:00-04:00" ) );

  // 書いて読むと元に戻る
  CHECK( from_iso8601( to_string_iso8601_jst( at( summer ) ) ) == at( summer ) );
  CHECK( from_iso8601( to_string_iso8601_gmt< tp, milliseconds >( at( summer, milliseconds( 125 ) ) ) ) == at( summer, milliseconds( 125 ) ) );

  // 既定の時計でも呼び出せる
  CHECK_EQ( to_string_iso8601_gmt().size(), std::string( "2017-02-13T00:00:00Z" ).size() );

  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
