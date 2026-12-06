#include "report_file_io.h"

namespace telemetry::detail {

std::size_t writeReportBytes(std::FILE* file, std::string_view report)
{
    return std::fwrite(report.data(), 1, report.size(), file);
}

int closeReportFile(std::FILE* file)
{
    return std::fclose(file);
}

} // namespace telemetry::detail
