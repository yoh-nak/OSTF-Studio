#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <numbers>

namespace ostfstudio::visualmic {

inline constexpr std::array<double, 14> chartHz{
    20, 40, 63, 100, 160, 250, 500, 1000, 2000, 3150, 5000, 8000, 12500, 20000
};

enum class Icon { reference, instrument, vocal, condenser };

struct Profile {
    const char* name;
    const char* detail;
    const char* chartUrl;
    Icon icon;
    std::array<double, chartHz.size()> db;
};

// Rounded readings of the manufacturers' typical curves, normalized at 1 kHz.
// Endpoints hold the nearest plotted trend. The correction applies a separate gain cap.
inline constexpr std::array<Profile, 4> profiles{{
    {"Flat reference", "Unity reference", "", Icon::reference, {}},
    {"Shure SM57", "Dynamic / cardioid / typical", "https://www.shure.com/en-US/docs/guide/SM57",
     Icon::instrument, {-15, -12, -8, -4, -1, -.5, -1, 0, .5, 2, 6, 4, 0, -14}},
    {"Shure SM58", "Dynamic / cardioid / typical", "https://www.shure.com/en-US/docs/guide/SM58",
     Icon::vocal, {-16, -11, -5, 0, 0, 0, -.5, 0, 1, 2, 4, 2, -2, -8}},
    {"Neumann U 87 Ai", "Cardioid / modelled response", "https://www.neumann.com/en/products/microphones/u-87-ai/",
     Icon::condenser, {-8, -2.5, -.5, 0, 0, 0, 0, 0, 0, .5, 0, 2, -2, -10}}
}};

inline constexpr std::array<Profile, 9> pickups{{
    {"Flat DI", "Uncoloured reference", "", Icon::reference, {}},
    {"Bridge single coil", "Guitar / bright bridge", "", Icon::instrument, {-4,-4,-2,-1,0,0,0,0,1,4,2,-6,-12,-18}},
    {"Neck single coil", "Guitar / warm neck", "", Icon::instrument, {0,0,1,2,2,1,0,0,2,3,-3,-9,-15,-18}},
    {"Series humbucker", "Guitar / dual coil", "", Icon::vocal, {-3,-2,-1,0,2,2,1,0,3,1,-6,-12,-18,-20}},
    {"Under-saddle piezo", "Guitar / piezo", "", Icon::condenser, {-6,-4,-2,-1,0,-1,-1,0,3,5,4,1,-3,-6}},
    {"Split coil", "Bass / split coil", "", Icon::vocal, {-3,2,3,2,1,1,0,0,3,-2,-8,-15,-18,-20}},
    {"Neck single coil", "Bass / full low end", "", Icon::instrument, {-3,2,3,2,1,1,0,0,2,4,-5,-12,-17,-20}},
    {"Bridge single coil", "Bass / defined attack", "", Icon::instrument, {-6,-1,0,0,0,0,1,0,4,3,-4,-10,-16,-20}},
    {"Soapbar humbucker", "Bass / dual coil", "", Icon::vocal, {-3,3,3,2,1,1,1,0,4,0,-6,-12,-16,-20}}
}};

struct MicSettings {
    bool lowCut = false;
    int proximity = 0;
    bool operator==(const MicSettings&) const = default;
};

inline Profile microphoneResponse(int index, MicSettings settings) {
    auto profile = profiles[std::size_t(index)];
    for (std::size_t i = 0; i < chartHz.size(); ++i) {
        const auto hz = chartHz[i];
        if (index == 3 && settings.lowCut)
            profile.db[i] -= 10. * std::log10(1. + std::pow(100. / hz, 2));
        if (index != 0)
            profile.db[i] += 3. * settings.proximity / (1. + std::pow(hz / 200., 2));
    }
    return profile;
}

inline double profileDb(const Profile& profile, double hz) {
    const auto upper = std::upper_bound(chartHz.begin(), chartHz.end(), hz);
    if (upper == chartHz.begin()) return profile.db.front();
    if (upper == chartHz.end()) return profile.db.back();
    const auto k = std::size_t(upper - chartHz.begin());
    const double position = std::log(hz / chartHz[k - 1]) / std::log(chartHz[k] / chartHz[k - 1]);
    return std::lerp(profile.db[k - 1], profile.db[k], position);
}

struct Section {
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;

    Section inverse() const { return {1 / b0, a1 / b0, a2 / b0, b1 / b0, b2 / b0}; }

    double response(std::complex<double> z) const {
        return std::abs((b0 + z * (b1 + z * b2)) / (1.0 + z * (a1 + z * a2)));
    }
};

inline Section bell(double hz, double gain, double rate) {
    if (std::abs(gain) < .001 || hz >= rate * .45) return {};
    const double w = 2 * std::numbers::pi * hz / rate;
    const double a = std::pow(10., gain / 40.);
    const double alpha = std::sin(w) / (2 * .95);
    const double midpoint = -2 * std::cos(w);
    const double a0 = 1 + alpha / a;
    return {(1 + alpha * a) / a0, midpoint / a0, (1 - alpha * a) / a0,
            midpoint / a0, (1 - alpha / a) / a0};
}

inline constexpr std::array<double, 10> centres{45, 85, 170, 340, 680, 1360, 2720, 4700, 7600, 12800};
using Filter = std::array<Section, centres.size()>;
inline constexpr double maxStageDb = 8.;

inline double responseDb(const Filter& filter, double rate, double hz) {
    const auto z = std::polar(1., -2 * std::numbers::pi * hz / rate);
    double magnitude = 1.;
    for (const auto& section : filter) magnitude *= section.response(z);
    return 20 * std::log10(std::max(1.e-9, magnitude));
}

inline Filter design(const Profile& profile, double rate) {
    Filter filter{};
    std::array<double, centres.size()> gains{};
    // Iterate over overlapping broad bells, correcting the actual summed response.
    for (int pass = 0; pass < 4; ++pass) {
        for (size_t i = 0; i < centres.size(); ++i) {
            const auto hz = centres[i];
            if (hz >= rate * .45) break;
            const auto target = std::clamp(profileDb(profile, hz), -maxStageDb, maxStageDb);
            gains[i] = std::clamp(gains[i] + .8 * (target - responseDb(filter, rate, hz)),
                                  -maxStageDb, maxStageDb);
            filter[i] = bell(hz, gains[i], rate);
        }
    }
    for (int pass = 0; pass < 4; ++pass) {
        double peak = 0;
        for (int i = 0; i <= 240; ++i)
            peak = std::max(peak, std::abs(responseDb(filter, rate, rate * i / 480.)));
        for (double hz = 20; hz < rate * .5; hz *= 1.035)
            peak = std::max(peak, std::abs(responseDb(filter, rate, hz)));
        if (peak <= maxStageDb) break;
        for (size_t i = 0; i < centres.size(); ++i)
            filter[i] = bell(centres[i], gains[i] *= (maxStageDb - .1) / peak, rate);
    }
    return filter;
}

inline Filter inverse(Filter filter) {
    for (auto& section : filter) section = section.inverse();
    return filter;
}

struct ChannelState {
    struct Memory { double z1 = 0, z2 = 0; };
    std::array<Memory, centres.size()> memory{};

    float process(float input, const Filter& filter) noexcept {
        double value = input;
        for (size_t i = 0; i < filter.size(); ++i) {
            const auto& c = filter[i];
            auto& m = memory[i];
            const auto out = c.b0 * value + m.z1;
            m.z1 = c.b1 * value - c.a1 * out + m.z2;
            m.z2 = c.b2 * value - c.a2 * out;
            value = out;
        }
        return static_cast<float>(value);
    }
};

} // namespace ostfstudio::visualmic
