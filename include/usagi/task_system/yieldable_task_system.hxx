/// @file
/// @brief 途中で譲りながら進むタスクを、順番に少しずつ実行する
#pragma once

#include <coroutine>
#include <cstddef>
#include <exception>
#include <functional>
#include <iterator>
#include <list>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace usagi::task_system
{
  /// @brief yieldable_task_system_type へ渡すコルーチンの戻り値の型
  class task_type
  {
  public:
    
    struct promise_type
    {
      std::exception_ptr exception;
      
      auto get_return_object() noexcept { return task_type( handle_type::from_promise( *this ) ); }
      auto initial_suspend() const noexcept { return std::suspend_always{ }; }
      auto final_suspend() const noexcept { return std::suspend_always{ }; }
      auto return_void() const noexcept -> void { }
      auto unhandled_exception() noexcept -> void { exception = std::current_exception(); }
    };
    
    task_type( task_type&& o ) noexcept : _handle( std::exchange( o._handle, { } ) ) { }
    auto operator=( task_type&& o ) noexcept
      -> task_type&
    {
      std::swap( _handle, o._handle );
      return *this;
    }
    ~task_type() { if ( _handle ) _handle.destroy(); }
    
    /// @brief 次に譲るか終わるまで進める
    /// @return まだ続きがあるか
    auto resume()
      -> bool
    {
      if ( not _handle or _handle.done() )
        return false;
      _handle.resume();
      if ( const auto e = std::exchange( _handle.promise().exception, nullptr ) )
        std::rethrow_exception( e );
      return not _handle.done();
    }
    
  private:
    
    using handle_type = std::coroutine_handle< promise_type >;
    handle_type _handle;
    explicit task_type( const handle_type h ) noexcept : _handle( h ) { }
  };
  
  /// @brief co_await yield; で次のタスクへ譲る
  inline constexpr auto yield = std::suspend_always{ };
  
  /// @note スレッドセーフではない。1 つのスレッドから使うこと
  class yieldable_task_system_type
  {
    struct entry_type
    {
      // コルーチンがラムダ式の場合、キャプチャーした値はラムダ式の側にあるため、終わるまで一緒に保持する
      std::shared_ptr< void > functor;
      task_type task;
    };
    
    std::list< entry_type > _entries;
    bool _is_consuming = false;
    
  public:
    
    yieldable_task_system_type() = default;
    yieldable_task_system_type( const yieldable_task_system_type& ) = delete;
    auto operator=( const yieldable_task_system_type& ) -> yieldable_task_system_type& = delete;
    virtual ~yieldable_task_system_type() = default;
    
    /// @param functor 引数が無く task_type を返すコルーチン
    /// @note 登録しただけでは実行されない。実行中のタスクからも呼べて、次の周から実行される
    template < typename F >
      requires std::is_invocable_r_v< task_type, std::decay_t< F >& >
    auto push( F&& functor )
      -> void
    {
      auto f = std::make_shared< std::decay_t< F > >( std::forward< F >( functor ) );
      auto task = std::invoke( *f );
      _entries.push_back( { std::move( f ), std::move( task ) } );
    }
    
    auto push( task_type&& task )
      -> void
    { _entries.push_back( { nullptr, std::move( task ) } ); }
    
    auto empty() const noexcept { return _entries.empty(); }
    
    /// @brief すべてのタスクを、それぞれ次に譲るまで 1 回ずつ進める
    /// @return まだ続きのあるタスクがあるか
    /// @exception タスクが送出した例外。そのタスクは取り除かれ、残りは次の呼び出しで続けられる
    virtual auto consume_one()
      -> bool
    {
      if ( _is_consuming )
        throw std::logic_error( "usagi::task_system: consume_one is called from a running task" );
      
      struct guard_type
      {
        bool& flag;
        explicit guard_type( bool& f ) noexcept : flag( f ) { flag = true; }
        ~guard_type() { flag = false; }
      } const guard( _is_consuming );
      
      auto i = _entries.begin();
      for ( auto rest = _entries.size(); rest > 0; --rest )
      {
        auto is_continued = false;
        try
        { is_continued = i->task.resume(); }
        catch ( ... )
        {
          _entries.erase( i );
          throw;
        }
        i = is_continued ? std::next( i ) : _entries.erase( i );
      }
      return not _entries.empty();
    }
    
    auto consume_all()
      -> void
    { while ( consume_one() ); }
    
    auto operator()()
      -> void
    { consume_all(); }
  };
}
