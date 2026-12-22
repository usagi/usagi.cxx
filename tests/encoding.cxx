#include "check.hxx"

#include <usagi/base64.hxx>
#include <usagi/hash/sha1.hxx>
#include <usagi/url_encode.hxx>

#include <cstdint>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

namespace
{
  auto make_all_bytes()
  {
    std::string r;
    for ( auto n = 0; n < 256; ++n )
      r.push_back( static_cast< char >( n ) );
    return r;
  }
  
  auto test_base64()
  {
    using namespace usagi::base64;
    
    // RFC 4648 10. Test Vectors
    const std::vector< std::pair< std::string, std::string > > vectors
    { { "", "" }, { "f", "Zg==" }, { "fo", "Zm8=" }, { "foo", "Zm9v" }, { "foob", "Zm9vYg==" }, { "fooba", "Zm9vYmE=" }, { "foobar", "Zm9vYmFy" } };
    for ( const auto& [ plain, encoded ] : vectors )
    {
      CHECK_EQ( encode( plain ), encoded );
      CHECK_EQ( decode( encoded ), plain );
      CHECK_EQ( decode( encoded.substr( 0, encoded.find( '=' ) ) ), plain );
    }
    
    const auto bytes = make_all_bytes();
    CHECK( decode( encode( bytes ) ) == bytes );
    CHECK( decode( encode( bytes, alphabet_type::url_safe ), alphabet_type::url_safe ) == bytes );
    CHECK_EQ( encode( "\xFB\xFF", alphabet_type::standard ), std::string( "+/8=" ) );
    CHECK_EQ( encode( "\xFB\xFF", alphabet_type::url_safe ), std::string( "-_8" ) );
    CHECK_EQ( encode( std::vector< std::uint8_t >{ 'f', 'o' } ), std::string( "Zm8=" ) );
    
    CHECK( try_decode( "Zm9v!mFy" ) == std::unexpected( decode_error{ 4 } ) );
    CHECK( try_decode( "+/8=", alphabet_type::url_safe ) == std::unexpected( decode_error{ 0 } ) );
    CHECK( not try_decode( "Zm9vY" ) );
    CHECK( not try_decode( "Zm9=Zm9v" ) );
    CHECK( not try_decode( "Zh==" ) ); // 余りのビットが 0 でない
    CHECK( not try_decode( "Zg=" ) );
    CHECK( not try_decode( "===" ) );
    CHECK( not try_decode( "====" ) );
    CHECK_THROWS( decode( "Zm9v Zm9v" ) );
  }
  
  auto test_url_encode()
  {
    using namespace usagi::url_encode;
    
    CHECK_EQ( encode( "aZ09-_.~ /?&\n" ), std::string( "aZ09-_.~%20%2F%3F%26%0A" ) );
    CHECK_EQ( encode( "\xE3\x81\x86" ), std::string( "%E3%81%86" ) );
    CHECK_EQ( decode( "%E3%81%86%e3%81%86+" ), std::string( "\xE3\x81\x86\xE3\x81\x86+" ) );
    const auto bytes = make_all_bytes();
    CHECK( decode( encode( bytes ) ) == bytes );
    CHECK( try_decode( "abc%" ) == std::unexpected( decode_error{ 3 } ) );
    CHECK( try_decode( "a%2" ) == std::unexpected( decode_error{ 1 } ) );
    CHECK( try_decode( "%2G" ) == std::unexpected( decode_error{ 0 } ) );
    CHECK_THROWS( decode( "%-1" ) );
  }
  
  auto test_sha1()
  {
    using usagi::hash::sha1;
    using usagi::hash::to_string;
    
    // FIPS 180 の例と、パディングの境界
    CHECK_EQ( to_string( sha1( "" ) ), std::string( "da39a3ee5e6b4b0d3255bfef95601890afd80709" ) );
    CHECK_EQ( to_string( sha1( "abc" ) ), std::string( "a9993e364706816aba3e25717850c26c9cd0d89d" ) );
    CHECK_EQ( to_string( sha1( "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq" ) ), std::string( "84983e441c3bd26ebaae4aa1f95129e5e54670f1" ) );
    CHECK_EQ( to_string( sha1( std::string( 1000000, 'a' ) ) ), std::string( "34aa973cd4c4daa4f61eeb2bdbad27316534016f" ) );
    CHECK_EQ( to_string( sha1( std::string( 55, 'a' ) ) ), std::string( "c1c8bbdc22796e28c0e15163d20899b65621d65a" ) );
    CHECK_EQ( to_string( sha1( std::string( 64, 'a' ) ) ), std::string( "0098ba824b5c16427bd7a1122a5a442a25ec644d" ) );
    CHECK( sha1( std::vector< std::uint8_t >{ 'a', 'b', 'c' } ) == sha1( "abc" ) );
    static_assert( sha1( "abc" )[ 0 ] == 0xa9993e36 );
  }
}

auto main() -> int
{
  test_base64();
  test_url_encode();
  test_sha1();
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
