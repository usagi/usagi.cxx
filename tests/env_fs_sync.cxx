#include "check.hxx"

#include <usagi/env.hxx>
#include <usagi/fs.hxx>
#include <usagi/sync.hxx>

#include <atomic>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <thread>
#include <vector>

using namespace std::literals;

namespace
{
  // 値は CTest が設定する
  auto test_env()
  {
    using namespace usagi::env;
    CHECK( var_non_empty( "USAGI_TEST_TEXT" ) == "羊蹄山" );
    CHECK( not var_non_empty( "USAGI_TEST_BLANK" ) );
    CHECK( not var_non_empty( "USAGI_TEST_UNSET" ) );
    CHECK( var_bool( "USAGI_TEST_BOOL" ) == true );
    CHECK( not var_bool( "USAGI_TEST_TEXT" ) );
    CHECK( var_or_fallback( "USAGI_TEST_TEXT", "x" ) == "羊蹄山" );
    CHECK( var_or_fallback( "USAGI_TEST_BLANK", "  fallback " ) == "fallback" );
    CHECK( not var_or_fallback( "USAGI_TEST_UNSET", "  " ) );
    CHECK( not var_or_fallback( "USAGI_TEST_UNSET", std::nullopt ) );
    CHECK( parse_bool_flag( "TRUE" ) == true );
    CHECK( parse_bool_flag( " off " ) == false );
    CHECK( not parse_bool_flag( "maybe" ) );
  }
  
  auto test_fs()
  {
    using namespace usagi::fs;
    const auto error = []( const std::filesystem::path& p ){ return validate_safe_relative_path( p ).error(); };
    
    CHECK( is_safe_relative_path( "assets/textures/albedo.png" ) );
    CHECK( is_safe_relative_path( "a..b/..c" ) );
    CHECK( is_safe_relative_path( "folder/" ) );
    CHECK( error( "../secret.toml" ) == SafePathError::ParentTraversal );
    CHECK( error( "a/../../b" ) == SafePathError::ParentTraversal );
    CHECK( error( "a\\..\\..\\b" ) == SafePathError::ParentTraversal );
    CHECK( error( "/etc/passwd" ) == SafePathError::AbsoluteOrPrefixed );
    CHECK( error( "C:evil.dll" ) == SafePathError::AbsoluteOrPrefixed );
    CHECK( error( "a/file.txt:stream" ) == SafePathError::AbsoluteOrPrefixed );
    CHECK( not is_safe_relative_path( "C:\\Windows" ) );
    CHECK( not is_safe_relative_path( "\\\\server\\share\\x" ) );
    CHECK( error( "" ) == SafePathError::Empty );
    CHECK( error( "./." ) == SafePathError::Empty );
    CHECK( resolve_confined_path( "workspace", "models/./avatar.vrm" ) == std::filesystem::path( "workspace" ) / "models" / "avatar.vrm" );
    CHECK( not resolve_confined_path( "workspace", ".." ) );
  }
  
  auto test_sync()
  {
    using usagi::sync::CancelLatch;
    
    CancelLatch< std::string > latch;
    const auto worker_latch = latch;
    CHECK( worker_latch.check().has_value() );
    CHECK( not worker_latch.reason() );
    CHECK( latch.trigger( "ctrl_c" ) );
    CHECK( not latch.trigger( "second" ) );
    CHECK( worker_latch.is_cancelled() );
    CHECK( worker_latch.reason() == "ctrl_c" );
    CHECK( worker_latch.check().error() == "ctrl_c" );
    
    CancelLatch<> simple;
    CHECK( simple.cancel() );
    CHECK( not simple.cancel() );
    
    // 競争しても、理由を書き込めるのは 1 つだけ
    CancelLatch< int > shared;
    std::atomic< int > winners = 0;
    std::atomic< int > winner = -1;
    {
      std::vector< std::jthread > threads;
      for ( auto n = 0; n < 8; ++n )
        threads.emplace_back
        ( [ &, shared, n ]
          {
            if ( shared.trigger( n ) )
            {
              ++winners;
              winner = n;
            }
            CHECK( shared.reason().has_value() );
          }
        );
    }
    CHECK_EQ( winners.load(), 1 );
    CHECK_EQ( *shared.reason(), winner.load() );
  }
}

auto main() -> int
{
  test_env();
  test_fs();
  test_sync();
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
