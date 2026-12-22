/// @file
/// @brief 幅に合わせて折り返す、小さなボタンの集まり
#pragma once

#include <imgui.h>

#include <functional>
#include <map>
#include <string>
#include <utility>

namespace usagi::imgui
{
  using small_button_cloud_functor_type = std::function< auto () -> void >;
  
  struct small_button_cloud_entry_type
  {
    small_button_cloud_functor_type functor;
    std::string description;
  };
  
  /// @note キーがボタンの表示になり、キーの順に並ぶ。同じ表示のボタンは "表示##識別子" のように区別する
  class small_button_cloud
    : public std::multimap< std::string, small_button_cloud_entry_type >
  {
    float _width = 0.0f;
    
  public:
    
    using base_type = std::multimap< std::string, small_button_cloud_entry_type >;
    using functor_type = small_button_cloud_functor_type;
    
    auto emplace( std::string key, functor_type f, std::string description = { } )
    { return base_type::emplace( std::move( key ), small_button_cloud_entry_type{ std::move( f ), std::move( description ) } ); }
    
    /// @brief 押しても何もしないボタン
    auto emplace( std::string key, std::string description )
    { return emplace( std::move( key ), functor_type(), std::move( description ) ); }
    
    auto insert( std::string key, functor_type f, std::string description = { } )
    { return emplace( std::move( key ), std::move( f ), std::move( description ) ); }
    
    auto insert( std::string key, std::string description )
    { return emplace( std::move( key ), std::move( description ) ); }
    
    auto width() const noexcept { return _width; }
    auto width( const float in ) noexcept { return _width = in; }
    auto get_width_pointer() noexcept { return &_width; }
    
    /// @brief 描画する。押されたボタンの関数は、すべてのボタンを描画した後に呼ぶ
    auto operator()()
      -> void
    {
      functor_type pressed;
      
      ImGui::BeginGroup();
      const auto& s = ImGui::GetStyle();
      // SmallButton の左右の余白は FramePadding
      const auto padding = s.FramePadding.x * 2;
      auto line_width = 0.0f;
      
      for ( const auto& [ label, entry ] : *this )
      {
        const auto button_width = padding + ImGui::CalcTextSize( label.c_str(), nullptr, true ).x;
        const auto next_line_width = line_width + s.ItemSpacing.x + button_width;
        if ( line_width > 0.0f and next_line_width < _width )
        {
          ImGui::SameLine();
          line_width = next_line_width;
        }
        else
          line_width = button_width;
        
        if ( ImGui::SmallButton( label.c_str() ) )
          pressed = entry.functor;
        if ( not entry.description.empty() and ImGui::IsItemHovered() )
          ImGui::SetTooltip( "%s", entry.description.c_str() );
      }
      ImGui::EndGroup();
      
      // 関数の中でボタンを増減できるように、最後に呼ぶ
      if ( pressed )
        pressed();
    }
  };
}
