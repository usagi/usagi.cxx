/// @file
/// @brief JSON-RPC 2.0 の要求を、登録した関数へ振り分ける
#pragma once

#include "request.hxx"
#include "response.hxx"

#include <algorithm>
#include <cstdint>
#include <exception>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace usagi::json::picojson::rpc::jsonrpc20
{
  /// @note スレッドセーフ。登録した関数はロックの外で呼ぶため、その中から connect や disconnect もできる
  class server_type
  {
  public:
    
    using method_signature_type = auto ( const value_type& params ) -> value_type;
    using method_functor_type = std::function< method_signature_type >;
    
  private:
    
    struct slot_type
    {
      std::uint64_t id;
      std::shared_ptr< const method_functor_type > functor;
      std::optional< std::weak_ptr< const void > > track_target;
    };
    
    struct state_type
    {
      std::mutex mutex;
      std::uint64_t next_id = 0;
      std::map< std::string, std::vector< slot_type >, std::less<> > mapper;
    };
    
    std::shared_ptr< state_type > _state = std::make_shared< state_type >();
    
    static auto is_expired( const slot_type& s )
      -> bool
    { return s.track_target and s.track_target->expired(); }
    
  public:
    
    /// @brief 登録した関数との接続。破棄しても切断はされない
    class connection_type
    {
      friend server_type;
      std::weak_ptr< state_type > _state;
      std::string _method;
      std::uint64_t _id = 0;
      
    public:
      
      /// @brief 切断する。既に切断されていれば何もしない
      auto disconnect() const
        -> void
      {
        const auto s = _state.lock();
        if ( not s )
          return;
        const std::lock_guard lock( s->mutex );
        const auto i = s->mapper.find( _method );
        if ( i == s->mapper.end() )
          return;
        std::erase_if( i->second, [ this ]( const auto& slot ){ return slot.id == _id; } );
        if ( i->second.empty() )
          s->mapper.erase( i );
      }
      
      auto connected() const
        -> bool
      {
        const auto s = _state.lock();
        if ( not s )
          return false;
        const std::lock_guard lock( s->mutex );
        const auto i = s->mapper.find( _method );
        return i != s->mapper.end()
           and std::ranges::any_of( i->second, [ this ]( const auto& slot ){ return slot.id == _id and not is_expired( slot ); } )
           ;
      }
    };
    
    server_type() = default;
    server_type( const server_type& ) = delete;
    auto operator=( const server_type& ) -> server_type& = delete;
    
    /// @note 1 つのメソッドに複数の関数を登録すると、登録した順にすべて呼び、最後の結果を返す
    auto connect( const std::string& method, method_functor_type functor )
      -> connection_type
    { return connect_slot( method, std::move( functor ), std::nullopt ); }
    
    /// @param track_target これが破棄されると自動的に切断される。呼んでいる間は破棄されない
    template < typename T >
    auto connect( const std::string& method, method_functor_type functor, const std::shared_ptr< T >& track_target )
      -> connection_type
    { return connect_slot( method, std::move( functor ), std::weak_ptr< const void >( track_target ) ); }
    
    /// @brief request を受けて処理し result または error の value_type を返す
    /// @note id の有無によらず応答を返す。仕様どおりに通知とバッチを扱うには serve を使う
    auto operator()( const value_type& request ) const
      -> value_type
    {
      try
      {
        const auto [ method, params ] = extract_request( request );
        return make_result_from_request( request, call( method, params ) );
      }
      catch ( const exception_type& e )
      { return make_error_from_request( request, e ); }
      catch ( const std::exception& e )
      { return make_error_from_request( request, exception_type( error_code_type::internal_error, e.what() ) ); }
      catch ( ... )
      { return make_error_from_request( request, exception_type( error_code_type::internal_error ) ); }
    }
    
    auto operator()( const std::string& request_string ) const
      -> value_type
    {
      value_type request;
      if ( not ::picojson::parse( request, request_string ).empty() )
        return make_error( exception_type( error_code_type::parse_error ) );
      return operator()( request );
    }
    
    // const char* は value_type にも std::string にも変換できるため、別に用意する
    auto operator()( const char* request_string ) const
      -> value_type
    { return operator()( std::string( request_string ) ); }
    
    /// @brief JSON-RPC 2.0 の仕様どおりに、通知 ( id が無い要求 ) とバッチ ( 要求の配列 ) も扱う
    /// @return 返すべき応答。通知だけの場合は nullopt
    auto serve( const value_type& request ) const
      -> std::optional< value_type >
    {
      if ( not request.is< array_type >() )
        return serve_one( request );
      
      const auto& requests = request.get< array_type >();
      if ( requests.empty() )
        return make_error( exception_type( error_code_type::invalid_request ) );
      
      array_type responses;
      for ( const auto& r : requests )
        if ( auto response = serve_one( r ) )
          responses.push_back( *std::move( response ) );
      if ( responses.empty() )
        return std::nullopt;
      return value_type( std::move( responses ) );
    }
    
    auto serve( const std::string& request_string ) const
      -> std::optional< std::string >
    {
      value_type request;
      if ( not ::picojson::parse( request, request_string ).empty() )
        return make_error( exception_type( error_code_type::parse_error ) ).serialize();
      return serve( request ).transform( []( const auto& v ){ return v.serialize(); } );
    }
    
    auto serve( const char* request_string ) const
      -> std::optional< std::string >
    { return serve( std::string( request_string ) ); }
    
  private:
    
    auto serve_one( const value_type& request ) const
      -> std::optional< value_type >
    {
      auto response = operator()( request );
      // 要求として正しくない場合は、通知かどうかを判断できないため応答する
      const auto is_notification
         = is_jsonrpc20( request )
       and not request.contains( key_id )
       and request.contains( key_method ) and request.get( key_method ).is< string_type >()
         ;
      if ( is_notification )
        return std::nullopt;
      return response;
    }
    
    auto connect_slot( const std::string& method, method_functor_type&& functor, std::optional< std::weak_ptr< const void > > track_target )
      -> connection_type
    {
      auto f = std::make_shared< const method_functor_type >( std::move( functor ) );
      connection_type c;
      c._state = _state;
      c._method = method;
      const std::lock_guard lock( _state->mutex );
      c._id = _state->next_id++;
      _state->mapper[ method ].push_back( { c._id, std::move( f ), std::move( track_target ) } );
      return c;
    }
    
    auto call( const std::string& method, const value_type& params ) const
      -> value_type
    {
      std::vector< std::pair< std::shared_ptr< const method_functor_type >, std::shared_ptr< const void > > > targets;
      {
        const std::lock_guard lock( _state->mutex );
        const auto i = _state->mapper.find( method );
        if ( i != _state->mapper.end() )
        {
          std::erase_if( i->second, is_expired );
          for ( const auto& slot : i->second )
          {
            auto tracked = slot.track_target ? slot.track_target->lock() : nullptr;
            if ( tracked or not slot.track_target )
              targets.emplace_back( slot.functor, std::move( tracked ) );
          }
          if ( i->second.empty() )
            _state->mapper.erase( i );
        }
      }
      
      if ( targets.empty() )
        throw exception_type( error_code_type::method_not_found, method );
      
      value_type result;
      for ( const auto& [ functor, tracked ] : targets )
        result = (*functor)( params );
      return result;
    }
  };
}
