#ifndef TELEMETRY_REPORT_H
#define TELEMETRY_REPORT_H

#include "telemetry/types.h"

#include <iosfwd>
#include <optional>
#include <string>

namespace telemetry {

struct FileWriteResult {
    std::optional<std::string> error;
};

std::string generateReport(
    const AnalysisConfig& config, const LoadResult& loadResult, const AnalysisResult& analysisResult);
FileWriteResult writeReportFile(const std::filesystem::path& path, const std::string& report);
void writeRecordDiagnostics(std::ostream& output, const std::vector<RecordDiagnostic>& diagnostics);

} // namespace telemetry

#endif
