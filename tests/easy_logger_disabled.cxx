#define DISABLE_USAGI_LOG_EASY_LOGGER
#include <usagi/log/easy_logger.hxx>

auto main() -> int
{
  // コンパイルでき、何も出力しない ( CTest の側で出力が無いことを検査する )
  LOGI << "info" << ' ' << 123;
  LOGE << "error";
}
