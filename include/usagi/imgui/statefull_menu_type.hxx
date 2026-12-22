/// @file
/// @brief "File/Open" のようなパスで組み立てる、ImGui のメニュー
#pragma once

#include <imgui.h>

#include <atomic>
#include <concepts>
#include <cstdint>
#include <functional>
#include <map>
#include <mutex>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace usagi::imgui
{
  /// @brief ImGui の menu 系 API のステートフルラッパー
  /// @note Q: Is this a thread-safe? => Yes. ただし ImGui を呼ぶ operator() と show は、ImGui のスレッドから呼ぶこと
  /// @note add, remove, clear は記録するだけで、次の operator() の最初に呼んだ順に反映する。選ばれた項目の関数の中からも呼べる
  struct statefull_menu_type
  {
    using functor_type = std::function< auto () -> void >;
    using value_type = std::pair< std::string, functor_type >;
    
    explicit statefull_menu_type( const bool in_is_popup = true, const bool in_ignore_exceptions = false )
      : _root_node_label( make_unique_label() )
      , _is_popup( in_is_popup )
      , _ignore_exceptions( in_ignore_exceptions )
    { }
    
    /// @brief メニューを描画し、選ばれた項目があればその関数を呼ぶ
    /// @exception std::runtime_error remove で指定した項目が無い ( ignore_exceptions が false の場合 )
    auto operator()()
      -> void
    {
      functor_type selected;
      {
        const std::lock_guard lock( _mutex );
        apply_operations();
        
        if ( not _is_popup )
          render( _root, selected );
        else if ( ImGui::BeginPopup( _root_node_label.c_str() ) )
        {
          render( _root, selected );
          ImGui::EndPopup();
        }
      }
      // 関数の中からこのメニューを操作できるように、ロックの外で呼ぶ
      if ( selected )
        selected();
    }
    
    /// @brief 記録済みの操作も含めて、すべての項目を取り除く
    auto clear() -> void { push( clear_operation{ } ); }
    
    /// @brief 項目を取り除く。空になった親も取り除く
    auto remove( std::string concatenated_path ) -> void { push( remove_operation{ std::move( concatenated_path ) } ); }
    
    /// @param concatenated_path eg. "xxx/yyy/zzz" then xxx and yyy are intermediary node its like a directory, and zzz is marginal leaf node.
    /// @note you can change a path separator to use `path_separator( "your-separator" )`. 同じパスの項目があれば関数を置き換える
    auto add( std::string concatenated_path, functor_type f ) -> void { push( add_operation{ std::move( concatenated_path ), std::move( f ) } ); }
    
    template < std::same_as< value_type > ... T >
    auto add( const value_type& head, const T& ... tails )
      -> void
    {
      add( head.first, head.second );
      ( add( tails.first, tails.second ), ... );
    }
    
    /// @brief 項目の関数を置き換える
    auto modify( std::string concatenated_path, functor_type f ) -> void { add( std::move( concatenated_path ), std::move( f ) ); }
    
    /// @note default label will be "###usagi-menu-n", `n` is a serial number in the process.
    auto root_node_label() const { return get( _root_node_label ); }
    auto root_node_label( std::string in ) { return set( _root_node_label, std::move( in ) ); }
    
    /// @note 含まれる文字のどれでも区切りとして扱う
    auto path_separator() const { return get( _path_separator ); }
    auto path_separator( std::string in ) { return set( _path_separator, std::move( in ) ); }
    
    auto is_popup() const -> bool { return _is_popup; }
    auto is_popup( const bool in ) -> bool { return _is_popup = in; }
    
    auto ignore_exceptions() const -> bool { return _ignore_exceptions; }
    auto ignore_exceptions( const bool in ) -> bool { return _ignore_exceptions = in; }
    
    /// @brief ポップアップとして開く
    auto show() const -> void { ImGui::OpenPopup( root_node_label().c_str() ); }
    
    /// @brief 前回の operator() の時点で項目が無かったか
    auto empty() const
      -> bool
    {
      const std::lock_guard lock( _mutex );
      return _root.children.empty();
    }
    
  private:
    
    struct node_type
    {
      functor_type functor;
      std::map< std::string, node_type, std::less<> > children;
    };
    
    struct clear_operation { };
    struct remove_operation { std::string path; };
    struct add_operation { std::string path; functor_type functor; };
    using operation_type = std::variant< clear_operation, remove_operation, add_operation >;
    
    mutable std::mutex _mutex;
    std::vector< operation_type > _operations;
    node_type _root;
    std::string _root_node_label;
    std::string _path_separator = "/";
    std::atomic< bool > _is_popup;
    std::atomic< bool > _ignore_exceptions;
    
    static auto make_unique_label()
      -> std::string
    {
      static std::atomic< std::uint64_t > n = 0;
      return "###usagi-menu-" + std::to_string( n++ );
    }
    
    auto push( operation_type&& o )
      -> void
    {
      const std::lock_guard lock( _mutex );
      _operations.push_back( std::move( o ) );
    }
    
    auto get( const std::string& target ) const
      -> std::string
    {
      const std::lock_guard lock( _mutex );
      return target;
    }
    
    auto set( std::string& target, std::string&& in )
      -> std::string
    {
      const std::lock_guard lock( _mutex );
      return target = std::move( in );
    }
    
    /// @brief 先頭の部分と残りに分ける。残りが無ければ is_last
    struct split_type { std::string_view head; std::string_view tail; bool is_last; };
    auto split( const std::string_view path ) const
      -> split_type
    {
      const auto p = path.find_first_of( _path_separator );
      if ( p == std::string_view::npos )
        return { path, { }, true };
      return { path.substr( 0, p ), path.substr( p + 1 ), false };
    }
    
    auto apply_operations()
      -> void
    {
      // 途中で例外になっても同じ操作を繰り返さないように、先に取り出す
      const auto operations = std::exchange( _operations, { } );
      std::string missing;
      for ( const auto& operation : operations )
      {
        if ( std::holds_alternative< clear_operation >( operation ) )
          _root.children.clear();
        else if ( const auto r = std::get_if< remove_operation >( &operation ) )
        {
          if ( not remove( _root, r->path ) )
            missing = r->path;
        }
        else if ( const auto a = std::get_if< add_operation >( &operation ) )
          add( _root, a->path, a->functor );
      }
      if ( not missing.empty() and not _ignore_exceptions )
        throw std::runtime_error( "usagi::imgui::statefull_menu_type::remove: cannot find the given path `" + missing + "`." );
    }
    
    auto add( node_type& node, const std::string_view path, const functor_type& f )
      -> void
    {
      const auto [ head, tail, is_last ] = split( path );
      auto& child = node.children[ std::string( head ) ];
      if ( is_last )
        child.functor = f;
      else
        add( child, tail, f );
    }
    
    auto remove( node_type& node, const std::string_view path )
      -> bool
    {
      const auto [ head, tail, is_last ] = split( path );
      const auto i = node.children.find( head );
      if ( i == node.children.end() or ( not is_last and not remove( i->second, tail ) ) )
        return false;
      if ( is_last or i->second.children.empty() )
        node.children.erase( i );
      return true;
    }
    
    static auto render( const node_type& node, functor_type& selected )
      -> void
    {
      for ( const auto& [ label, child ] : node.children )
        if ( child.children.empty() )
        {
          if ( ImGui::MenuItem( label.c_str() ) )
            selected = child.functor;
        }
        else if ( ImGui::BeginMenu( label.c_str() ) )
        {
          render( child, selected );
          ImGui::EndMenu();
        }
    }
  };
}
