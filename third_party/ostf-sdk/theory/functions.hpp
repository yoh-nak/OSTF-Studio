#pragma once
#include "review.hpp"

namespace ostf::theory {
enum class Mode { unknown, major, minor };
struct Key { int root; Mode mode; int event; };
struct Segment { Span span; Chord chord; Key key; };
struct Function { std::string degree, name; };
struct Progression { Span span; std::string label; };
struct Functions { std::vector<Function> rows; std::vector<Progression> phrases; };

inline Function function_of(const Segment& s) {
    if (!s.chord.tones || s.key.mode == Mode::unknown) return {};
    const int degree = pc(s.chord.root - s.key.root);
    const bool minor = s.key.mode == Mode::minor;
    const auto has = [&](int n) { return (s.chord.tones & ~s.chord.extensions & bit(s.chord.root+n)) != 0; };
    const bool majorTriad = has(4) && !has(3) && has(7);
    const bool minorTriad = has(3) && !has(4) && has(7);
    if (degree == 0 && (minor ? minorTriad : majorTriad)) return {minor ? "i" : "I","Tonic"};
    if (degree == 2) {
        if (!minor && minorTriad) return {"ii","Subdominant"};
        if (minor && has(3) && has(6) && !has(7)) return {has(10) ? "iiø" : "ii°","Subdominant"};
    }
    if (degree == 5 && (minor ? minorTriad : majorTriad)) return {minor ? "iv" : "IV","Subdominant"};
    if (degree == 7 && majorTriad) return {"V","Dominant"};
    if (!minor && minorTriad && (degree == 4 || degree == 9))
        return {degree == 4 ? "iii" : "vi","Tonic substitute"};
    if (minor && majorTriad && (degree == 3 || degree == 8 || degree == 10))
        return {degree == 3 ? "III" : degree == 8 ? "VI" : "VII","Diatonic"};
    return {};
}

// Supply disjoint, time-ordered chord segments split at authored key changes.
// A new key event breaks a phrase even when its tonic and mode are unchanged.
inline Functions functions(const std::vector<Segment>& input) {
    Functions result;
    auto& f = result.rows;
    auto& phrases = result.phrases;
    const auto linked = [&](std::size_t i) {
        const auto& a = input[i-1];
        const auto& b = input[i];
        return a.span.end == b.span.start && a.key.event == b.key.event &&
            a.key.mode == b.key.mode && a.key.root == b.key.root;
    };
    for (const auto& s : input) {
        validate(s.span);
        if ((!f.empty() && s.span.start < input[f.size()-1].span.end)
            || (s.key.mode != Mode::unknown && (s.key.root < 0 || s.key.root > 11)))
            throw std::invalid_argument("Invalid key or overlapping segments");
        f.push_back(function_of(s));
    }
    for (std::size_t i = 1; i < f.size(); ++i) {
        if (!linked(i) || f[i].degree.empty()) continue;
        auto& from = f[i-1];
        const auto& to = f[i];
        const auto c = input[i-1].chord;
        const auto has = [&](int n) { return (c.tones & bit(c.root+n)) != 0; };
        if (!has(4) || !has(10) || has(11)) continue;
        const auto motion = pc(c.root - input[i].chord.root);
        if (to.name == "Tonic") {
            if (motion == 1) from = {"subV","Dominant substitute"};
        } else if (motion == 7 && has(7) && from.degree != "V") {
            from = {"V/" + to.degree,"Secondary dominant"};
        }
    }
    for (std::size_t i = 1; i < f.size(); ++i) {
        if (!linked(i)) continue;
        const auto& prev = f[i-1];
        const auto& to = f[i];
        const auto& v = prev.degree;
        const bool authentic = (v == "V" || v == "subV") && to.name == "Tonic";
        const bool applied = prev.name == "Secondary dominant";
        const bool plagal = (v == "IV" || v == "iv") && to.name == "Tonic";
        const bool deceptive = v == "V" && (to.degree == "vi" || to.degree == "VI");
        if (!authentic && !applied && !plagal && !deceptive) continue;
        std::size_t start = i-1;
        std::string label = applied ? v : v + "-" + to.degree;
        if (i >= 2 && linked(i-1)) {
            const auto& pre = f[i-2].degree;
            if (applied) {
                const auto c = input[i-2].chord;
                const auto has = [&](int n) { return (c.tones & ~c.extensions & bit(c.root+n)) != 0; };
                if (pc(c.root-input[i].chord.root) == 2 && has(3) && !has(4) && (has(6) || has(7))) {
                    start = i-2;
                    label = "(ii-V)/" + to.degree;
                }
            } else if (authentic && (pre.rfind("ii",0) == 0 || pre == "iv" || pre == "IV")) {
                start = i-2;
                label = pre + "-" + label;
                if (i >= 4 && pre == "ii" && linked(i-2) && linked(i-3) && f[i-3].degree == "vi"
                    && (f[i-4].degree == "I" || f[i-4].degree == "iii")) {
                    start = i-4;
                    label = f[start].degree + "-vi-" + label;
                }
            }
        }
        const Tick at = input[start].span.start;
        while (!phrases.empty() && phrases.back().span.start >= at) phrases.pop_back();
        if (!phrases.empty()) phrases.back().span.end = std::min(phrases.back().span.end,at);
        phrases.push_back({{at,input[i].span.end},label});
    }
    return result;
}
} // namespace ostf::theory
