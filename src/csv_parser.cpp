#include "telemetry/csv_parser.h"

namespace telemetry {
namespace {

enum class State {
    FieldStart,
    Unquoted,
    Quoted,
    AfterQuote
};

} // namespace

CsvParseResult parseCsvLine(const std::string& line)
{
    State state = State::FieldStart;
    // Keep one open field so an empty line or a trailing comma yields an empty field.
    std::vector<std::string> fields(1);

    for (const char character : line) {
        switch (state) {
        case State::FieldStart:
            if (character == ',') {
                fields.emplace_back();
            } else if (character == '"') {
                state = State::Quoted;
            } else {
                fields.back().push_back(character);
                state = State::Unquoted;
            }
            break;

        case State::Unquoted:
            if (character == ',') {
                fields.emplace_back();
                state = State::FieldStart;
            } else if (character == '"') {
                return CsvSyntaxError::QuoteInUnquotedField;
            } else {
                fields.back().push_back(character);
            }
            break;

        case State::Quoted:
            if (character == '"') {
                state = State::AfterQuote;
            } else {
                fields.back().push_back(character);
            }
            break;

        case State::AfterQuote:
            if (character == ',') {
                fields.emplace_back();
                state = State::FieldStart;
            } else if (character == '"') {
                // A second quote makes the pair a literal quote inside the field.
                fields.back().push_back('"');
                state = State::Quoted;
            } else {
                return CsvSyntaxError::UnexpectedCharacterAfterQuote;
            }
            break;
        }
    }

    if (state == State::Quoted) {
        return CsvSyntaxError::UnclosedQuote;
    }
    return fields;
}

} // namespace telemetry
