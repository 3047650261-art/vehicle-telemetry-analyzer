#include "telemetry/csv_parser.h"

#include <cstdlib>
#include <iostream>
#include <iterator>
#include <string>
#include <variant>
#include <vector>

namespace {

using Fields = std::vector<std::string>;
using telemetry::CsvSyntaxError;

struct SuccessCase {
    const char* name;
    const char* line;
    Fields expected;
};

struct ErrorCase {
    const char* name;
    const char* line;
    CsvSyntaxError expected;
};

} // namespace

int main()
{
    const SuccessCase successes[] = {
        {"plain fields", "alpha,beta,gamma", {"alpha", "beta", "gamma"}},
        {"single field", "alpha", {"alpha"}},
        {"empty input", "", {""}},
        {"empty middle field", "alpha,,gamma", {"alpha", "", "gamma"}},
        {"empty first field", ",beta", {"", "beta"}},
        {"one trailing empty field", "alpha,", {"alpha", ""}},
        {"multiple trailing empty fields", "alpha,,", {"alpha", "", ""}},
        {"commas only", ",,", {"", "", ""}},
        {"quoted field at end of line", R"("alpha")", {"alpha"}},
        {"quoted comma", R"("alpha,beta",gamma)", {"alpha,beta", "gamma"}},
        {"escaped quote", R"("alpha""beta")", {"alpha\"beta"}},
        {"two adjacent escaped quotes", R"("alpha""""beta")", {"alpha\"\"beta"}},
        {"quoted literal quote only", R"("""")", {"\""}},
        {"empty quoted field", R"("")", {""}},
        {"mixed quoted and plain fields", R"(alpha,"beta",gamma,"",)", {"alpha", "beta", "gamma", "", ""}},
        {"spaces are preserved", R"( alpha ,  ," beta ")", {" alpha ", "  ", " beta "}},
        {"too many telemetry fields", "a,b,c,d,e,f", {"a", "b", "c", "d", "e", "f"}},
        {"invalid telemetry values", "yesterday,bad id,-999,999,", {"yesterday", "bad id", "-999", "999", ""}},
    };

    const ErrorCase errors[] = {
        {"opening quote only", "\"", CsvSyntaxError::UnclosedQuote},
        {"unclosed quoted field after a complete field", "alpha,\"beta", CsvSyntaxError::UnclosedQuote},
        {"escaped quote at end without closing quote", R"("alpha"")", CsvSyntaxError::UnclosedQuote},
        {"quote inside plain field", "al\"pha", CsvSyntaxError::QuoteInUnquotedField},
        {"quote after leading space", " \"alpha\"", CsvSyntaxError::QuoteInUnquotedField},
        {"letter after closing quote", "alpha,\"beta\"x", CsvSyntaxError::UnexpectedCharacterAfterQuote},
        {"space after closing quote", "\"alpha\" ,beta", CsvSyntaxError::UnexpectedCharacterAfterQuote},
    };

    int failures = 0;
    for (const auto& test : successes) {
        const auto result = telemetry::parseCsvLine(test.line);
        const auto* fields = std::get_if<Fields>(&result);
        if (!fields || *fields != test.expected) {
            std::cerr << test.name << ": expected exact parsed fields in input order\n";
            ++failures;
        }
    }

    for (const auto& test : errors) {
        const auto result = telemetry::parseCsvLine(test.line);
        const auto* error = std::get_if<CsvSyntaxError>(&result);
        if (!error || *error != test.expected) {
            std::cerr << test.name << ": expected the specified CSV syntax error\n";
            ++failures;
        }
    }

    std::cout << "CSV parser cases executed: " << std::size(successes) + std::size(errors) << '\n';
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
