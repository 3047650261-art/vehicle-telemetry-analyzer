#include "report_file_io.h"

#include <cstdlib>

namespace {

bool faultEnabled(std::string_view fault)
{
    const char* configuredFault = std::getenv("TELEMETRY_TEST_REPORT_FAULT");
    return configuredFault && configuredFault == fault;
}

} // namespace

namespace telemetry::detail {

// 只有测试可执行文件链接这些替代函数，打开文件和返回错误仍走实际 CLI。
std::size_t writeReportBytes(std::FILE* file, std::string_view report)
{
    const auto size = faultEnabled("short_write") ? report.size() / 2 : report.size();
    return std::fwrite(report.data(), 1, size, file);
}

int closeReportFile(std::FILE* file)
{
    const int result = std::fclose(file);
    return faultEnabled("close_failure") ? EOF : result;
}

} // namespace telemetry::detail
