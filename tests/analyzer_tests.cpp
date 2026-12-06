#include "telemetry/analyzer.h"
#include "telemetry/loader.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <type_traits>

namespace {

using namespace telemetry;

constexpr char firstTime[] = "2026-12-06T08:00:00Z";
constexpr char secondTime[] = "2026-12-06T08:00:01Z";
constexpr char thirdTime[] = "2026-12-06T08:00:02Z";

static_assert(std::is_same_v<decltype(SpeedExceedance::sample), TelemetrySample>,
              "A speed exceedance must own its sample by value.");

bool near(double actual, double expected)
{
    return std::abs(actual - expected) <= 1e-9;
}

bool sameSample(const TelemetrySample& actual, const TelemetrySample& expected)
{
    return actual.timestampUtc == expected.timestampUtc &&
           actual.vehicleId == expected.vehicleId &&
           actual.speedKmh == expected.speedKmh &&
           actual.sourceLine == expected.sourceLine &&
           actual.position.has_value() == expected.position.has_value() &&
           (!actual.position ||
            (actual.position->latitude == expected.position->latitude &&
             actual.position->longitude == expected.position->longitude));
}

class TestRun {
public:
    void verify(const char* name, const AnalysisResult& result, const AnalysisResult& expected)
    {
        ++cases;
        check(result.vehicles.size() == expected.vehicles.size(), name, "vehicle count");
        for (const auto& wanted : expected.vehicles) {
            const auto actual = std::find_if(result.vehicles.begin(), result.vehicles.end(),
                                             [&wanted](const auto& vehicle) {
                                                 return vehicle.vehicleId == wanted.vehicleId;
                                             });
            check(actual != result.vehicles.end(), name, wanted.vehicleId + " is missing");
            if (actual == result.vehicles.end()) {
                continue;
            }

            const auto prefix = wanted.vehicleId + " ";
            check(actual->sampleCount == wanted.sampleCount, name, prefix + "sample count");
            check(near(actual->minSpeedKmh, wanted.minSpeedKmh), name, prefix + "min speed");
            check(near(actual->maxSpeedKmh, wanted.maxSpeedKmh), name, prefix + "max speed");
            check(near(actual->avgSpeedKmh, wanted.avgSpeedKmh), name, prefix + "average speed");
            check(actual->exceedanceCount == wanted.exceedanceCount, name, prefix + "exceedance count");
            check(near(actual->exceedanceRate, wanted.exceedanceRate), name, prefix + "exceedance rate");
            check(actual->gpsSampleCount == wanted.gpsSampleCount, name, prefix + "GPS sample count");
            check(near(actual->gpsCoverage, wanted.gpsCoverage), name, prefix + "GPS coverage");
        }

        check(result.exceedances.size() == expected.exceedances.size(), name, "exceedance size");
        const auto count = std::min(result.exceedances.size(), expected.exceedances.size());
        for (std::size_t i = 0; i < count; ++i) {
            const auto& actual = result.exceedances[i];
            const auto& wanted = expected.exceedances[i];
            const auto prefix = "exceedance at index " + std::to_string(i) + " ";
            check(sameSample(actual.sample, wanted.sample), name, prefix + "sample");
            check(near(actual.excessSpeedKmh, wanted.excessSpeedKmh), name, prefix + "excess speed");
        }
    }

    void check(bool condition, const char* name, const std::string& message)
    {
        if (!condition) {
            std::cerr << name << ": " << message << "\n";
            ++failures;
        }
    }

    std::size_t cases = 0;
    std::size_t failures = 0;
};

void testInterleaved(TestRun& tests)
{
    const TelemetrySample first{thirdTime, "V002", 130.5, {}, 2};
    const TelemetrySample second{secondTime, "V001", 143, GpsPosition{0, 0}, 6};
    const TelemetrySample third{firstTime, "V002", 120, {}, 8};
    const TelemetrySample fourth{firstTime, "V001", 17, GpsPosition{39.9, 116.4}, 9};
    const TelemetrySample fifth{secondTime, "V002", 50, {}, 11};
    const std::vector<TelemetrySample> original{first, second, third, fourth, fifth};
    auto samples = original;

    constexpr char name[] = "interleaved vehicles and unchanged input";
    tests.verify(name, analyzeTelemetry(samples, 120), {
        {{"V001", 2, 17, 143, 80, 1, 0.5, 2, 1},
         {"V002", 3, 50, 130.5, 300.5 / 3, 1, 1.0 / 3, 0, 0}},
        {{first, 10.5}, {second, 23}}
    });
    tests.check(std::equal(samples.begin(), samples.end(), original.begin(), original.end(), sameSample),
                name, "input samples changed");
}

void testThresholds(TestRun& tests)
{
    const TelemetrySample stationary{firstTime, "V001", 0, {}, 2};
    const TelemetrySample topSpeed{secondTime, "V001", 400, GpsPosition{0, 0}, 4};
    const std::vector<TelemetrySample> samples{stationary, topSpeed};
    tests.verify("threshold 0", analyzeTelemetry(samples, 0), {
        {{"V001", 2, 0, 400, 200, 1, 0.5, 1, 0.5}},
        {{topSpeed, 400}}
    });
    tests.verify("threshold 400", analyzeTelemetry(samples, 400), {
        {{"V001", 2, 0, 400, 200, 0, 0, 1, 0.5}},
        {}
    });
}

void testOwnership(TestRun& tests)
{
    const TelemetrySample original{firstTime, "Long_Vehicle_Id_0123456789", 90.5,
                                   GpsPosition{-20, 40}, 7};
    AnalysisResult result;
    {
        std::vector<TelemetrySample> samples{original};
        result = analyzeTelemetry(samples, 80);
        samples.front() = {secondTime, "V002", 17, {}, 19};
    }
    tests.verify("exceedance outlives input", result, {
        {{original.vehicleId, 1, 90.5, 90.5, 90.5, 1, 1, 1, 1}},
        {{original, 10.5}}
    });
}

void testMixedFixture(TestRun& tests, const char* fixture)
{
    constexpr char name[] = "mixed simulated Loader fixture";
    const auto loaded = loadTelemetryFile(fixture);
    tests.check(!loaded.fatalError.has_value(), name, "fixture must load successfully");
    tests.verify(name, analyzeTelemetry(loaded.samples, 120), {
        {{"V001", 3, 0, 130, 250.0 / 3, 1, 1.0 / 3, 2, 2.0 / 3},
         {"V002", 3, 100, 400, 640.0 / 3, 2, 2.0 / 3, 2, 2.0 / 3},
         {"V003", 1, 60, 60, 60, 0, 0, 0, 0}},
        {{{secondTime, "V002", 140, {}, 4}, 20},
         {{thirdTime, "V001", 130, GpsPosition{0, 0}, 6}, 10},
         {{thirdTime, "V002", 400, GpsPosition{90, -180}, 14}, 280}}
    });
}

} // namespace

int main(int argc, char* argv[])
{
    if (argc != 2) {
        std::cerr << "Expected the path to the mixed telemetry fixture.\n";
        return EXIT_FAILURE;
    }

    TestRun tests;
    tests.verify("empty input", analyzeTelemetry({}, 120), {});
    tests.verify("single vehicle and sample",
                 analyzeTelemetry({{firstTime, "V001", 55.5, GpsPosition{0, 0}, 2}}, 120),
                 {{{"V001", 1, 55.5, 55.5, 55.5, 0, 0, 1, 1}}, {}});
    tests.verify("all vehicles stationary",
                 analyzeTelemetry({{firstTime, "V001", 0, {}, 2},
                                   {firstTime, "V002", 0, {}, 3},
                                   {secondTime, "V001", 0, {}, 4}}, 120),
                 {{{"V001", 2, 0, 0, 0, 0, 0, 0, 0},
                   {"V002", 1, 0, 0, 0, 0, 0, 0, 0}}, {}});
    testInterleaved(tests);
    testThresholds(tests);
    testOwnership(tests);
    testMixedFixture(tests, argv[1]);

    std::cout << "Analyzer cases: " << tests.cases << ", failures: " << tests.failures << "\n";
    return tests.failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
