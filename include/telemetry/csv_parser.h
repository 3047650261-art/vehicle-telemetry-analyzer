#ifndef TELEMETRY_CSV_PARSER_H
#define TELEMETRY_CSV_PARSER_H

#include <string>
#include <variant>
#include <vector>

namespace telemetry {

enum class CsvSyntaxError {
    UnclosedQuote,
    QuoteInUnquotedField,
    UnexpectedCharacterAfterQuote
};

using CsvParseResult = std::variant<std::vector<std::string>, CsvSyntaxError>;

// Parse one physical line with its line ending already removed.
CsvParseResult parseCsvLine(const std::string& line);

} // namespace telemetry

#endif
