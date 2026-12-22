#include "check.hxx"

#include <usagi/imgui.hxx>

#include <cstdlib>
#include <string>

namespace
{
  /// @brief 画面の無い環境で 1 フレーム進める
  template < typename F >
  auto frame( F&& f, const ImVec2 mouse = { -1, -1 }, const bool is_down = false )
  {
    auto& io = ImGui::GetIO();
    io.AddMousePosEvent( mouse.x, mouse.y );
    io.AddMouseButtonEvent( 0, is_down );
    ImGui::NewFrame();
    ImGui::SetNextWindowPos( { 0, 0 } );
    ImGui::SetNextWindowSize( { 600, 400 } );
    ImGui::Begin( "test", nullptr, ImGuiWindowFlags_NoDecoration );
    f();
    ImGui::End();
    ImGui::Render();
  }
  
  template < typename F >
  auto click( F&& f, const ImVec2 mouse )
  {
    frame( f, mouse );
    frame( f, mouse, true );
    frame( f, mouse );
    frame( f, mouse );
  }
  
  auto test_small_button_cloud()
  {
    usagi::imgui::small_button_cloud c;
    std::string pressed;
    // 説明の % が書式として解釈されないこと
    c.emplace( "a", [ & ]{ pressed += 'a'; c.erase( "a" ); }, "100%s %n" );
    c.insert( "b", [ & ]{ pressed += 'b'; } );
    c.insert( "c", "description only" );
    CHECK_EQ( c.size(), std::size_t( 3 ) );
    c.width( 500.0f );
    
    ImVec2 min, max;
    const auto draw = [ & ]
    {
      c();
      min = ImGui::GetItemRectMin();
      max = ImGui::GetItemRectMax();
    };
    frame( draw );
    const auto one_line_height = max.y - min.y;
    
    // ツールチップを出してから押す
    for ( auto n = 0; n < 60; ++n )
      frame( draw, { min.x + 3, min.y + 3 } );
    click( draw, { min.x + 3, min.y + 3 } );
    CHECK_EQ( pressed, std::string( "a" ) );
    CHECK_EQ( c.size(), std::size_t( 2 ) );
    
    // 狭くすると折り返す
    c.width( 1.0f );
    frame( draw );
    CHECK( max.y - min.y > one_line_height * 1.5f );
  }
  
  auto test_statefull_menu()
  {
    usagi::imgui::statefull_menu_type m( false );
    std::string selected;
    m.add( "x", [ & ]{ selected += 'x'; m.modify( "x", [ & ]{ selected += 'X'; } ); } );
    m.add( "p/q/r", []{ } );
    CHECK( m.empty() );
    
    ImVec2 first;
    const auto draw = [ & ]
    {
      first = ImGui::GetCursorScreenPos();
      m();
    };
    frame( draw );
    CHECK( not m.empty() );
    
    // "p" の次に "x" が並ぶ。関数の中から同じメニューを操作しても止まらない
    const ImVec2 x( first.x + 3, first.y + ImGui::GetTextLineHeightWithSpacing() + 3 );
    click( draw, x );
    click( draw, x );
    CHECK_EQ( selected, std::string( "xX" ) );
    
    m.remove( "x" );
    m.remove( "p/q/r" );
    frame( draw );
    CHECK( m.empty() );
    
    // 無い項目の削除は 1 回だけ報告する
    m.remove( "nothing/here" );
    auto thrown = 0;
    const auto draw_and_count = [ & ]{ try { m(); } catch ( const std::runtime_error& ) { ++thrown; } };
    frame( draw_and_count );
    frame( draw_and_count );
    CHECK_EQ( thrown, 1 );
    m.ignore_exceptions( true );
    m.remove( "nothing/here" );
    frame( draw_and_count );
    CHECK_EQ( thrown, 1 );
    
    m.path_separator( ">" );
    using value_type = usagi::imgui::statefull_menu_type::value_type;
    m.add( value_type( "a>b", []{ } ), value_type( "a>c", []{ } ) );
    m.clear();
    m.add( "d", []{ } );
    m.is_popup( true );
    auto is_open = false;
    frame( [ & ]{ m.show(); m(); is_open = ImGui::IsPopupOpen( m.root_node_label().c_str() ); } );
    CHECK( is_open );
    CHECK( not m.empty() );
    CHECK( usagi::imgui::statefull_menu_type().root_node_label() != m.root_node_label() );
  }
}

auto main() -> int
{
  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  auto& io = ImGui::GetIO();
  io.DisplaySize = { 800, 600 };
  io.DeltaTime = 1.0f / 60.0f;
  io.IniFilename = nullptr;
  io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
  
  test_small_button_cloud();
  test_statefull_menu();
  
  ImGui::DestroyContext();
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
