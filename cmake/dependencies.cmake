# 連携のテストだけに使う外部ライブラリー
# 手元にあるものを使うには、FETCHCONTENT_SOURCE_DIR_PICOJSON などにそのフォルダーを指定する
include( FetchContent )

# どれもヘッダーなどを直接使い、それぞれの CMakeLists.txt は使わない
function( usagi_fetch name repository tag )
  FetchContent_Declare( ${name} GIT_REPOSITORY ${repository} GIT_TAG ${tag} GIT_SHALLOW TRUE SOURCE_SUBDIR this-directory-does-not-exist )
  FetchContent_MakeAvailable( ${name} )
  set( ${name}_SOURCE_DIR ${${name}_SOURCE_DIR} PARENT_SCOPE )
endfunction()

usagi_fetch( picojson https://github.com/kazuho/picojson.git v1.3.0 )
usagi_fetch( imgui    https://github.com/ocornut/imgui.git   v1.93.1 )
usagi_fetch( cereal   https://github.com/USCiLab/cereal.git  v1.3.2 )
usagi_fetch( glm      https://github.com/g-truc/glm.git      1.0.3 )

add_library( usagi_test_picojson INTERFACE )
target_include_directories( usagi_test_picojson SYSTEM INTERFACE ${picojson_SOURCE_DIR} )

add_library( usagi_test_imgui STATIC EXCLUDE_FROM_ALL
  ${imgui_SOURCE_DIR}/imgui.cpp
  ${imgui_SOURCE_DIR}/imgui_draw.cpp
  ${imgui_SOURCE_DIR}/imgui_tables.cpp
  ${imgui_SOURCE_DIR}/imgui_widgets.cpp
)
target_include_directories( usagi_test_imgui SYSTEM PUBLIC ${imgui_SOURCE_DIR} )

add_library( usagi_test_cereal INTERFACE )
target_include_directories( usagi_test_cereal SYSTEM INTERFACE ${cereal_SOURCE_DIR}/include )
# cereal 1.3.2 は C++23 で非推奨になった std::aligned_storage を使っている
target_compile_definitions( usagi_test_cereal INTERFACE _SILENCE_CXX23_ALIGNED_STORAGE_DEPRECATION_WARNING )

add_library( usagi_test_glm INTERFACE )
target_include_directories( usagi_test_glm SYSTEM INTERFACE ${glm_SOURCE_DIR} )
