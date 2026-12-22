#include "check.hxx"

#include <usagi/chrono.hxx>

#include <chrono>
#include <cstdlib>
#include <string>

using namespace std::chrono;
using usagi::chrono::from_iso8601;
using usagi::chrono::to_string_iso8601_gmt;
using usagi::chrono::to_string_iso8601_local;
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
    CHECK_EQ( parse( "2016-12-31T23:59:60Z" ), 1483228800ll );
    CHECK_EQ( parse( "2017-02-13T00:00:00.5Z" ), winter );
    
    using usagi::chrono::iso8601_error;
    using usagi::chrono::try_from_iso8601;
    const auto error = []( const char* s ){ return try_from_iso8601( s ).error_or( iso8601_error( -1 ) ); };
    CHECK( error( "2017-02-29T00:00:00Z" )      == iso8601_error::invalid_date_time );
    CHECK( error( "2017-02-13T24:00:00Z" )      == iso8601_error::invalid_date_time );
    CHECK( error( "2017-02-13T00:00:00.Z" )     == iso8601_error::invalid_date_time );
    CHECK( error( "2017-02-13T00:00:00Zz" )     == iso8601_error::invalid_time_zone );
    CHECK( error( "2017-02-13T00:00:00+24:00" ) == iso8601_error::invalid_time_zone );
#ifdef __GLIBCXX__
    // libstdc++ の system_clock はナノ秒で数えるため、2262 年までしか表せない
    CHECK( error( "9999-01-01T00:00:00Z" )      == iso8601_error::out_of_range );
#endif
    static_assert( *try_from_iso8601( "1970-01-02T00:00:00Z" ) == system_clock::time_point( hours( 24 ) ) );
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
  CHECK_EQ( to_string_iso8601_local( at( winter ) ), std::string( "2017-02-13T00:00:00+00:00" ) );

  set_time_zone( "JST-9" );
  test_from_iso8601();
  test_to_string();
  CHECK_EQ( to_string_iso8601_local( at( winter ) ), std::string( "2017-02-13T09:00:00+09:00" ) );
  CHECK_EQ( ( to_string_iso8601_local< tp, milliseconds >( at( winter, milliseconds( 120 ) ) ) ), std::string( "2017-02-13T09:00:00.120+09:00" ) );

  set_time_zone( "IST-5:30" );
  test_from_iso8601();
  CHECK_EQ( to_string_iso8601_local( at( winter ) ), std::string( "2017-02-13T05:30:00+05:30" ) );

  CHECK_EQ( usagi::chrono::time_zone_difference().count(), 330 );
  
  // 夏時間のある地域
  set_time_zone( "EST5EDT" );
  test_from_iso8601();
  CHECK_EQ( to_string_iso8601_local( at( winter ) ), std::string( "2017-02-12T19:00:00-05:00" ) );
  CHECK_EQ( to_string_iso8601_local( at( summer ) ), std::string( "2017-06-30T20:00:00-04:00" ) );

  // 書いて読むと元に戻る
  CHECK( from_iso8601( to_string_iso8601_local( at( summer ) ) ) == at( summer ) );
  CHECK( from_iso8601( to_string_iso8601_gmt< tp, milliseconds >( at( summer, milliseconds( 125 ) ) ) ) == at( summer, milliseconds( 125 ) ) );

  // 1970 年より前の秒未満も切り捨てる
  CHECK_EQ( ( to_string_iso8601_gmt< tp, milliseconds >( at( -1, milliseconds( 250 ) ) ) ), std::string( "1969-12-31T23:59:59.250Z" ) );
  
  // system_clock 以外の時計も使える
  CHECK_EQ( to_string_iso8601_gmt( usagi::chrono::default_clock::now() ).substr( 0, 2 ), std::string( "20" ) );
  
  // 引数を省略すると現在時刻
  CHECK_EQ( to_string_iso8601_gmt().size(), std::string( "2017-02-13T00:00:00Z" ).size() );

  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
