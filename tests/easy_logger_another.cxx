#include <sstream>

inline std::ostringstream log_output;
#define USAGI_LOG_EASY_LOGGER_OUT ::log_output

#include <usagi/log/easy_logger.hxx>

auto log_from_another_translation_unit() -> void { LOGI << "another"; }
auto another_start_time_address() -> const void* { return &usagi::log::easy_logger::global_start_time; }
