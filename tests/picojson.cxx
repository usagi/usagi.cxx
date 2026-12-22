#include "check.hxx"

#include <usagi/json/picojson.hxx>

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <limits>
#include <memory>
#include <sstream>
#include <string>
#include <thread>
#include <utility>
#include <vector>

using namespace usagi::json::picojson;
using namespace std::literals;

namespace
{
  auto test_make()
  {
    CHECK_EQ( make_array_value( 1, "a", "b"s, "c"sv, true, null_type(), 0.5f, make_array( 2 ), make_object( "k", 3 ) ).serialize(), R"([1,"a","b","c",true,null,0.5,[2],{"k":3}])"s );
    CHECK_EQ( make_object_value( "a", 1, "b"s, false ).serialize(), R"({"a":1,"b":false})"s );
    CHECK_EQ( make_object_value().serialize(), "{}"s );
    
    // 左辺値を渡しても中身は奪われない
    auto a = make_array( 1, 2 );
    CHECK_EQ( make_value( a ).serialize(), "[1,2]"s );
    CHECK_EQ( a.size(), std::size_t( 2 ) );
    
    constexpr auto nan = std::numeric_limits< double >::quiet_NaN();
    CHECK_THROWS( make_value( nan ) );
    CHECK( make_value_noexcept( nan ).is< null_type >() );
  }
  
  auto test_get()
  {
    auto v = io::string::load( R"({"a":{"b":{"c":123.75}},"s":"1.5","n":null,"big":"9007199254740993","l":[1],"t":true,"x":"12abc","neg":-1})" );
    const auto& c = std::as_const( v );
    
    CHECK_EQ( get_value( c, "a.b.c" ).get< double >(), 123.75 );
    CHECK_THROWS( get_value( c, "a.b.z" ) );
    CHECK_THROWS( get_value( c, "s.b" ) );
    get_value( v, "a.b.c" ) = make_value( 7 );
    CHECK_EQ( get_value_optional( c, "a.b.c" )->get< double >(), 7.0 );
    CHECK( not get_value_optional( c, "a.z.c" ) );
    
    CHECK_EQ( get_value_as< int >( c, "a.b.c" ), 7 );
    CHECK_EQ( get_value_as< float >( c, "s" ), 1.5f );
    CHECK_EQ( get_value_as< int >( c, "s" ), 1 );
    CHECK_EQ( get_value_as< std::int64_t >( c, "big" ), std::int64_t( 9007199254740993 ) );
    CHECK_EQ( get_value_as< std::string >( c, "n" ), "null"s );
    CHECK_EQ( get_value_as< std::string >( c, "s"s ), "1.5"s );
    CHECK_EQ( get_value_as< bool >( c, "t" ), true );
    CHECK_EQ( get_value_as< array_type >( c, "l" ).size(), std::size_t( 1 ) );
    CHECK_THROWS( get_value_as< std::string >( c, "n", false ) );
    CHECK_THROWS( get_value_as< double >( c, "s", false ) );
    CHECK_THROWS( get_value_as< int >( c, "x" ) );
    CHECK_THROWS( get_value_as< unsigned >( c, "neg" ) );
    CHECK( get_value_as_optional< int >( c, "a.b.c" ) == 7 );
    CHECK( not get_value_as_optional< int >( c, "a.b.d" ) );
    CHECK( not get_value_as_optional< int >( c, "l" ) );
    
    // 範囲の端
    CHECK_EQ( get_value_as< std::int64_t >( make_value( -9223372036854775808.0 ) ), std::numeric_limits< std::int64_t >::min() );
    CHECK_THROWS( get_value_as< std::int64_t >( make_value( 9223372036854775808.0 ) ) );
    CHECK_EQ( static_cast< int >( get_value_as< std::uint8_t >( make_value( 255.9 ) ) ), 255 );
    CHECK_THROWS( get_value_as< std::uint8_t >( make_value( 256 ) ) );
  }
  
  auto test_set()
  {
    value_type v{ object_type() };
    set_value( v, "a.b.c", 1 );
    set_value( v, "a.b.d", "text" );
    set_value( v, "a.e" );
    set_value( v, "f", true );
    CHECK_EQ( v.serialize(), R"({"a":{"b":{"c":1,"d":"text"},"e":null},"f":true})"s );
    set_value( v, "f.g", make_array( 1 ) );
    CHECK_EQ( get_value( v, "f" ).serialize(), R"({"g":[1]})"s );
    
    auto s = "keep"s;
    set_value( v, "s", s );
    CHECK_EQ( s, "keep"s );
    
    // 自分の一部を自分の中へ
    set_value( v, "a", get_value( v, "a.b" ) );
    CHECK_EQ( get_value( v, "a" ).serialize(), R"({"c":1,"d":"text"})"s );
  }
  
  auto test_to_bool()
  {
    for ( const auto& [ json, expected ] : std::vector< std::pair< std::string, bool > >
      { { "0", false }, { "-1", true }, { "\"\"", false }, { "\"0\"", true }, { "[]", true }, { "{}", true }, { "null", false }, { "true", true }, { "false", false } } )
      CHECK_EQ( to_bool( io::string::load( json ) ), expected );
  }
  
  auto test_io()
  {
    CHECK_THROWS( io::string::load( "{" ) );
    CHECK( not io::string::load_optional( "{" ) );
    
    std::istringstream i( R"({"a":"x y"})" );
    CHECK_EQ( io::stream::load( std::istreambuf_iterator< char >( i ) ).serialize(), R"({"a":"x y"})"s );
    
    const auto path = std::filesystem::temp_directory_path() / u8"usagi-羊蹄山.json";
    const auto v = make_object_value( "名前", "羊蹄山\n" );
    io::filesystem::store( v, path );
    CHECK( io::filesystem::load( path ) == v );
    std::filesystem::remove( path );
    CHECK( not io::filesystem::load_optional( path ) );
    CHECK_THROWS( io::filesystem::load( path ) );
    CHECK( not io::filesystem::store_noexcept( v, path / "a" / "b" ) );
  }
  
  auto test_rpc()
  {
    using namespace rpc::jsonrpc20;
    server_type s;
    const auto code = []( const value_type& v ){ return get_value_as_optional< int >( v, "error.code" ).value_or( 0 ); };
    
    CHECK_EQ( code( s( make_request( "aaa" ) ) ), -32601 );
    auto c = s.connect( "aaa", []( const value_type& p ){ return make_value( p.get< double >() * 2.0 ); } );
    CHECK( c.connected() );
    
    const auto request = make_request_with_uuidv4( "aaa", make_value( 1.5 ) );
    const auto id = get_value_as< std::string >( request, "id" );
    CHECK_EQ( id.size(), std::size_t( 36 ) );
    CHECK_EQ( id[ 14 ], '4' );
    CHECK( "89ab"s.contains( id[ 19 ] ) );
    CHECK_EQ( get_value_as< double >( s( request ), "result" ), 3.0 );
    CHECK_EQ( get_value_as< std::string >( s( request ), "id" ), id );
    
    CHECK_EQ( code( s( make_request( "aaa", make_value( "x" ) ) ) ), -32603 );
    CHECK_EQ( code( s( "{" ) ), -32700 );
    CHECK_EQ( code( s( "1" ) ), -32600 );
    CHECK_EQ( code( s( R"({"jsonrpc":"2.0","id":1})" ) ), -32600 );
    CHECK_EQ( code( s( R"({"method":"aaa","id":1})" ) ), -32600 );
    
    // 関数の中の out_of_range を、メソッドが無いことと取り違えない
    s.connect( "throw", []( const value_type& ) -> value_type { return make_value( std::vector< int >().at( 0 ) ); } );
    CHECK_EQ( code( s( make_request( "throw" ) ) ), -32603 );
    s.connect( "params", []( const value_type& ) -> value_type { throw exception_type( error_code_type::invalid_params ); } );
    CHECK_EQ( code( s( make_request( "params" ) ) ), -32602 );
    
    CHECK_EQ( to_string( error_code_type::server_error_42 ), "Server error ( -32042 )"s );
    CHECK_EQ( to_string( error_code_type( -31999 ) ), "Unknown error code ( -31999 )"s );
    
    c.disconnect();
    c.disconnect();
    CHECK( not c.connected() );
    CHECK_EQ( code( s( request ) ), -32601 );
    
    // 追跡する対象が無くなると切断される
    auto target = std::make_shared< int >( 5 );
    const auto t = s.connect( "bbb", [ p = target.get() ]( const auto& ){ return make_value( *p ); }, target );
    CHECK_EQ( get_value_as< int >( s( make_request( "bbb" ) ), "result" ), 5 );
    target.reset();
    CHECK( not t.connected() );
    CHECK_EQ( code( s( make_request( "bbb" ) ) ), -32601 );
    
    // 関数の中から自分を切断できる
    server_type::connection_type self;
    self = s.connect( "once", [ & ]( const auto& ){ self.disconnect(); return make_value( 1 ); } );
    CHECK_EQ( code( s( make_request( "once" ) ) ), 0 );
    CHECK_EQ( code( s( make_request( "once" ) ) ), -32601 );
    
    // 通知とバッチ
    auto count = 0;
    s.connect( "n", [ & ]( const auto& ){ return make_value( ++count ); } );
    CHECK( not s.serve( make_notification( "n" ) ) );
    CHECK_EQ( count, 1 );
    CHECK( not s.serve( make_notification( "nothing" ) ) );
    CHECK( s.serve( R"([{"jsonrpc":"2.0","method":"n"},{"jsonrpc":"2.0","method":"n","id":7},1])"s )->starts_with( '[' ) );
    CHECK_EQ( count, 3 );
    CHECK_EQ( io::string::load( *s.serve( R"([{"jsonrpc":"2.0","method":"n","id":7},1])"s ) ).get< array_type >().size(), std::size_t( 2 ) );
    CHECK_EQ( code( *s.serve( value_type( array_type() ) ) ), -32600 );
    CHECK( not s.serve( R"([{"jsonrpc":"2.0","method":"n"}])"s ) );
    
    // 複数のスレッドから
    s.connect( "add", []( const auto& p ){ return make_value( p.template get< double >() + 1 ); } );
    std::vector< std::jthread > threads;
    for ( auto n = 0; n < 4; ++n )
      threads.emplace_back
      ( [ & ]
        {
          for ( auto m = 0; m < 200; ++m )
          {
            const auto x = s.connect( "add2", []( const auto& ){ return value_type(); } );
            if ( get_value_as< int >( s( make_request( "add", make_value( m ) ) ), "result" ) != m + 1 )
              std::abort();
            x.disconnect();
          }
        }
      );
  }
}

auto main() -> int
{
  test_make();
  test_get();
  test_set();
  test_to_bool();
  test_io();
  test_rpc();
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
