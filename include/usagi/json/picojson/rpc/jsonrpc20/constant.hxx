#pragma once

namespace usagi::json::picojson::rpc::jsonrpc20
{
  inline constexpr auto key_jsonrpc   = "jsonrpc";
  inline constexpr auto value_jsonrpc = "2.0";
  inline constexpr auto key_method    = "method";
  inline constexpr auto key_params    = "params";
  inline constexpr auto key_id        = "id";
  inline constexpr auto key_result    = "result";
  inline constexpr auto key_error     = "error";
  inline constexpr auto key_code      = "code";
  inline constexpr auto key_message   = "message";
  inline constexpr auto key_data      = "data";
}