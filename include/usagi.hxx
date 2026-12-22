/// @file
/// @brief 標準ライブラリーだけで使える機能をまとめて読み込む
/// @note マクロを定義するもの ( log/easy_logger, memory/*, environment_special_support ) と、
/// 外部ライブラリーが必要なもの ( json/picojson, imgui, cereal ) は含まない。必要なものを個別に読み込むこと
#pragma once

#include "usagi/base64.hxx"
#include "usagi/chrono.hxx"
#include "usagi/compiler.hxx"
#include "usagi/container/circular_tile.hxx"
#include "usagi/container/indices_2d.hxx"
#include "usagi/coords.hxx"
#include "usagi/env.hxx"
#include "usagi/environment.hxx"
#include "usagi/flag.hxx"
#include "usagi/fs.hxx"
#include "usagi/hash/sha1.hxx"
#include "usagi/iterator.hxx"
#include "usagi/math.hxx"
#include "usagi/memory/wake_ptr.hxx"
#include "usagi/mutex.hxx"
#include "usagi/nd.hxx"
#include "usagi/sync.hxx"
#include "usagi/task_system/yieldable_task_system.hxx"
#include "usagi/text.hxx"
#include "usagi/url_encode.hxx"
#include "usagi/web_mercator.hxx"
#include "usagi/wgs84.hxx"
