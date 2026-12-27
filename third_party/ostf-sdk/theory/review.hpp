#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <iterator>
#include <utility>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace ostf::theory {
using Tick = std::int64_t;
using Mask = unsigned;
inline constexpr Tick max_tick = 9007199254740991LL;
inline constexpr int pc(int pitch) { return (pitch % 12 + 12) % 12; }
inline constexpr Mask bit(int pitch) { return 1u << pc(pitch); }
struct Span { Tick start, end; };
inline void validate(Span s) {
    if (s.start < 0 || s.end <= s.start || s.end > max_tick)
        throw std::invalid_argument("Expected a nonempty safe source tick interval");
}
struct Chord {
    int root;
    Mask tones, extensions, bass;
    Mask mask() const { return tones ? tones | bass : 0; }
};
inline Chord chord(int root, std::initializer_list<int> intervals, int bass = -1) {
    if (root < 0 || root >= 12 || bass < -1 || bass >= 12)
        throw std::invalid_argument("Expected pitch classes");
    Chord c{root, 0, 0, bass < 0 ? 0 : bit(bass)};
    for (int n : intervals) {
        c.tones |= bit(root + pc(n));
        if (n >= 12) c.extensions |= bit(root + pc(n));
    }
    return c;
}

enum class Role { unknown, root, guide, fifth, chord, tension, avoid, scale, outside };
inline Role role(int pitch, Chord c, Mask scale) {
    const auto p = pc(pitch);
    if (bit(p) & c.mask()) {
        const auto d = pc(p - c.root);
        if (!d) return Role::root;
        if (c.extensions & bit(p)) return Role::tension;
        if (d == 7) return Role::fifth;
        if (d == 4 || d == 10 || d == 11 || (d == 3 && !(c.tones & bit(c.root + 4))))
            return Role::guide;
        return Role::chord;
    }
    if (!(bit(p) & scale)) return (scale || c.mask()) ? Role::outside : Role::unknown;
    if (!c.tones) return Role::scale;
    return (bit(p - 1) & c.tones & ~c.extensions) ? Role::avoid : Role::tension;
}
inline const char* interval(int pitch, int root) {
    constexpr const char* labels[]{"1","b2","2","b3","3","4","#4/b5","5","b6","6","b7","7"};
    return root < 0 ? "" : labels[pc(pc(pitch) - root)];
}

struct Note { Span gate; int pitch; int track; };
struct Match { std::string label; Mask mask; double score; int part_percent; };
struct Review {
    std::array<Tick, 12> weights{}, part{};
    int bass = -1;
    std::vector<Match> best;
    int fit(Mask mask) const {
        double total = 0, inside = 0;
        for (int i = 0; i < 12; ++i) {
            total += part[i];
            if (bit(i) & mask) inside += part[i];
        }
        return mask && total ? static_cast<int>(std::nearbyint(100 * inside / total)) : -1;
    }
};

class Index {
    std::vector<Note> notes;
    std::vector<Tick> latest;
public:
    // Supply only eligible pitched gates, already mapped to the source clock.
    explicit Index(std::vector<Note> input) : notes(std::move(input)) {
        std::sort(notes.begin(), notes.end(), [](auto a, auto b) { return a.gate.start < b.gate.start; });
        Tick through = 0;
        for (auto n : notes) {
            validate(n.gate);
            if (n.pitch < 0 || n.pitch > 127 || n.track < 0)
                throw std::invalid_argument("Invalid MIDI pitch or track index");
            through = std::max(through, n.gate.end);
            latest.push_back(through);
        }
    }
    Review review(Span span, int track = -1) const {
        validate(span);
        if (track < -1) throw std::invalid_argument("Invalid track index");
        Review out;
        Tick total = 0;
        auto it = std::upper_bound(latest.begin(), latest.end(), span.start);
        for (auto n = notes.begin() + (it - latest.begin()); n != notes.end() && n->gate.start < span.end; ++n) {
            const auto length = std::min(n->gate.end, span.end) - std::max(n->gate.start, span.start);
            if (length <= 0) continue;
            if (total > max_tick - length) throw std::overflow_error("Tick weight exceeds safe integer range");
            total += length;
            if (out.bass < 0 || n->pitch < out.bass) out.bass = n->pitch;
            out.weights[pc(n->pitch)] += length;
            if (track == n->track) out.part[pc(n->pitch)] += length;
        }
        if (!total) return out;
        constexpr const char* names[]{"C","Db","D","Eb","E","F","F#","G","Ab","A","Bb","B"};
        struct Shape { const char* suffix; Mask mask; };
        constexpr Mask major = bit(0)|bit(4)|bit(7);
        constexpr Mask minor = bit(0)|bit(3)|bit(7);
        constexpr Mask diminished = bit(0)|bit(3)|bit(6);
        constexpr Shape shapes[] = {
            {"",major}, {"m",minor}, {"7",major|bit(10)}, {"maj7",major|bit(11)}, {"m7",minor|bit(10)},
            {"dim",diminished}, {"m7b5",diminished|bit(10)}, {"aug",bit(0)|bit(4)|bit(8)},
            {"sus4",bit(0)|bit(5)|bit(7)}, {"sus2",bit(0)|bit(2)|bit(7)}
        };
        for (int root = 0; root < 12; ++root) {
            for (auto shape : shapes) {
                const Mask mask = ((shape.mask << root) | (shape.mask >> (12 - root))) & 4095;
                Tick covered = 0;
                int missing = 0;
                for (int p = 0; p < 12; ++p) if (mask & bit(p)) {
                    covered += out.weights[p];
                    missing += out.weights[p] == 0;
                }
                const double score = double(covered) / double(total) - 0.13 * missing
                    + 0.08 * double(out.weights[root]) / double(total) + (pc(out.bass) == root ? 0.04 : 0);
                auto& top = out.best;
                const auto pos = std::find_if(top.begin(), top.end(), [score](const Match& m) {
                    return m.score < score;
                });
                if (pos == top.end() && top.size() == 3) continue;
                top.insert(pos, Match{std::string(names[root]) + shape.suffix, mask, score, out.fit(mask)});
                if (top.size() > 3) top.pop_back();
            }
        }
        return out;
    }
};

// Only insert bar lines in gaps of the saved chart. Incoming changes can
// introduce additional boundaries without changing the original Score.
inline std::vector<Span> regions(Tick end, Tick bar, std::vector<Span> affected,
                                 std::vector<Span> saved = {}, std::vector<Span> incoming = {},
                                 bool crop = false) {
    validate({0,end});
    validate({0,bar});
    std::set<Tick> edges{0,end};
    for (const auto* list : {&saved, &incoming}) for (auto s : *list) {
        validate(s);
        if (s.start < end) edges.insert(s.start);
        if (s.end < end) edges.insert(s.end);
    }
    auto order = [](Span a, Span b) { return a.start < b.start; };
    std::sort(saved.begin(), saved.end(), order);
    std::sort(affected.begin(), affected.end(), order);
    std::size_t chordIndex = 0;
    Tick through = 0, next = 0;
    for (auto s : affected) {
        validate(s);
        if (s.start >= end) continue;
        s.end = std::min(s.end,end);
        if (crop) { edges.insert(s.start); edges.insert(s.end); }
        for (Tick t = std::max(next, s.start / bar * bar); t <= std::min(end,s.end + bar); t += bar) {
            while (chordIndex < saved.size() && saved[chordIndex].start <= t)
                through = std::max(through, saved[chordIndex++].end);
            if (t >= through) edges.insert(t);
            if (edges.size() > 65536) throw std::length_error("Narrow review scope");
            next = t + bar;
            if (through > next) t = ((through - 1) / bar) * bar;
        }
    }
    std::vector<Span> result;
    auto a = affected.begin();
    Tick previous = 0;
    for (auto t : edges) {
        while (a != affected.end() && a->end <= previous) ++a;
        if (t > previous && a != affected.end() && a->start < t) result.push_back({previous,t});
        previous = t;
    }
    return result;
}
} // namespace ostf::theory
