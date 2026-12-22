#include "check.hxx"

#include <usagi/task_system/yieldable_task_system.hxx>

#include <cstdlib>
#include <memory>
#include <stdexcept>
#include <string>

using usagi::task_system::task_type;
using usagi::task_system::yield;
using usagi::task_system::yieldable_task_system_type;

namespace
{
  auto free_task( std::string& out )
    -> task_type
  {
    out += 'f';
    co_await yield;
    out += 'g';
  }
}

auto main() -> int
{
  std::string out;
  
  {
    yieldable_task_system_type s;
    // キャプチャーした値は、push が終わった後も使える
    s.push( [ &out, text = std::make_unique< std::string >( "XYZ" ) ]() -> task_type { for ( const auto c : *text ) { out += c; co_await yield; } } );
    s.push( [ &out ]() -> task_type { out += '1'; co_await yield; out += '2'; } );
    s.push( free_task( out ) );
    CHECK_EQ( out, std::string() );
    CHECK( s.consume_one() );
    CHECK_EQ( out, std::string( "X1f" ) );
    s();
    CHECK_EQ( out, std::string( "X1fY2gZ" ) );
    CHECK( s.empty() );
    CHECK( not s.consume_one() );
  }
  
  // 例外を送出したタスクだけが取り除かれる
  {
    out.clear();
    yieldable_task_system_type s;
    s.push( []() -> task_type { throw std::runtime_error( "a" ); co_return; } );
    s.push( [ &out ]() -> task_type { out += 'b'; co_return; } );
    CHECK_THROWS( s.consume_one() );
    s();
    CHECK_EQ( out, std::string( "b" ) );
  }
  
  // タスクの中からの登録は次の周に実行され、タスクの中からの実行は拒まれる
  {
    out.clear();
    yieldable_task_system_type s;
    s.push
    ( [ & ]() -> task_type
      {
        s.push( [ &out ]() -> task_type { out += 'n'; co_return; } );
        CHECK_THROWS( s.consume_one() );
        out += 'm';
        co_return;
      }
    );
    CHECK( s.consume_one() );
    CHECK_EQ( out, std::string( "m" ) );
    CHECK( not s.consume_one() );
    CHECK_EQ( out, std::string( "mn" ) );
  }
  
  // 途中のまま破棄しても、キャプチャーした値が解放される
  {
    const auto p = std::make_shared< int >( 1 );
    {
      yieldable_task_system_type s;
      s.push( [ p ]() -> task_type { const auto q = p; while ( true ) co_await yield; } );
      s.consume_one();
      CHECK_EQ( p.use_count(), 3L );
    }
    CHECK_EQ( p.use_count(), 1L );
  }
  
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
