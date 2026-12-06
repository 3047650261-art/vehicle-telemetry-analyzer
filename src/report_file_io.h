#ifndef TELEMETRY_REPORT_FILE_IO_H
#define TELEMETRY_REPORT_FILE_IO_H

#include <cstddef>
#include <cstdio>
#include <string_view>

namespace telemetry::detail {

std::size_t writeReportBytes(std::FILE* file, std::string_view report);
int closeReportFile(std::FILE* file);

} // namespace telemetry::detail

#endif
