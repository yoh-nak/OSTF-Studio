#pragma once
#include "functions.hpp"
#include <map>


namespace ostf::theory {
struct Event { Span span; std::string id; };
struct Harmony { Event event; Chord value; };
enum class Scope { track, clip, note, chord, section };
struct Target { Scope type; std::string id; };
struct Scale { Event event; Mask mask; std::vector<Target> targets; };
struct Gate { Span span; std::string id, clip; int pitch; };
struct Fit {
    Tick inside = 0, total = 0;
    void add(Mask mask, int pitch, Tick duration) {
        if (!mask) return;
        if (duration > max_tick-total) throw std::overflow_error("Unsafe fit weight");
        total += duration;
        if (bit(pitch) & mask) inside += duration;
    }
    int percent() const {
        return total ? static_cast<int>(std::nearbyint(100.0*double(inside)/double(total))) : -1;
    }
};
struct Fits { Fit chord, scale; };
struct Cell {
    Span span{};
    std::string chord;
    Key key{-1,Mode::unknown,-1};
    std::vector<std::string> sections, scales;
    Fits local;
    Fit chord_fit;
};
struct Observation {
    std::size_t cell;
    std::string note, scale;
    bool ambiguous;
    Role role;
};
struct Analysis {
    std::vector<Cell> cells;
    std::vector<Observation> observations;
    std::map<std::string, Fit> chords, scales;
    std::map<std::pair<std::string,std::size_t>, Fits> clips;
    std::vector<Segment> segments;
    Functions functions;
};

class Timeline {
    std::map<std::string,Chord> chords;
    std::map<std::string,Scale> scales;
    std::vector<Cell> cells;
    std::vector<Segment> segments;
    Functions progression;
    Mask fallback;
    struct Edge { std::string id; int lane; bool on; };
public:
    Timeline(Tick end, const std::vector<Harmony>& chart, const std::vector<Scale>& modes,
             const std::vector<Event>& sections, const std::map<Tick,Key>& keys, Mask song = 0)
        : fallback(song) {
        validate({0,end});
        std::map<Tick,std::vector<Edge>> edges;
        edges[0]; edges[end];
        std::array<std::set<std::string>,3> seen, active;
        const auto place = [&](const Event& e, int lane) {
            validate(e.span);
            if (e.id.empty() || !seen[lane].insert(e.id).second || e.span.end > end)
                throw std::invalid_argument("Invalid event ID or range");
            edges[e.span.start].push_back({e.id,lane,true});
            edges[e.span.end].push_back({e.id,lane,false});
        };
        for (const auto& h : chart) { place(h.event,0); chords.emplace(h.event.id,h.value); }
        for (const auto& s : modes) { place(s.event,1); scales.emplace(s.event.id,s); }
        for (const auto& s : sections) place(s,2);
        for (const auto& item : keys) {
            if (item.first < 0 || item.first >= end) throw std::invalid_argument("Invalid key tick");
            edges[item.first];
        }
        Key key{-1,Mode::unknown,-1};
        for (auto it=edges.begin(); it->first < end; ++it) {
            const auto tick = it->first;
            for (const auto& edge : it->second) {
                if (edge.on) active[edge.lane].insert(edge.id);
                else active[edge.lane].erase(edge.id);
            }
            if (keys.count(tick)) key = keys.at(tick);
            Cell cell;
            cell.span = {tick,std::next(it)->first};
            cell.key = key;
            cell.scales.assign(active[1].begin(),active[1].end());
            cell.sections.assign(active[2].begin(),active[2].end());
            if (active[0].size() == 1) {
                cell.chord = *active[0].begin();
                if (!cells.empty() && cells.back().chord == cell.chord && !keys.count(tick))
                    segments.back().span.end = cell.span.end;
                else segments.push_back({cell.span,chords.at(cell.chord),key});
            }
            cells.push_back(std::move(cell));
        }
        progression = functions(segments);
    }

    Analysis analyze(const std::string& track, const std::vector<Gate>& gates,
                     const std::string& reference = {}) const {
        if (track.empty() || (!reference.empty() && !scales.count(reference)))
            throw std::invalid_argument("Unknown scale reference or missing track ID");
        Analysis result;
        result.cells = cells;
        result.segments = segments;
        result.functions = progression;
        std::vector<std::size_t> group(cells.size());
        for (std::size_t i=1; i<cells.size(); ++i)
            group[i] = cells[i].chord == cells[i-1].chord ? group[i-1] : i;
        std::set<std::string> ids;
        for (const auto& n : gates) {
            validate(n.span);
            if (n.pitch < 0 || n.pitch > 127 || n.id.empty() || !ids.insert(n.id).second)
                throw std::invalid_argument("Invalid gate or duplicate note ID");
            auto begin = std::lower_bound(cells.begin(),cells.end(),n.span.start,
                [](const Cell& c,Tick t) { return c.span.end <= t; });
            for (auto i=std::size_t(begin-cells.begin()); i<cells.size() && cells[i].span.start<n.span.end; ++i) {
                auto& c = result.cells[i];
                const auto length = std::min(c.span.end,n.span.end)-std::max(c.span.start,n.span.start);
                auto& clip = result.clips[{n.clip,group[i]}];
                const auto h = c.chord.empty() ? Chord{} : chords.at(c.chord);
                if (!c.chord.empty()) result.chords[c.chord].add(h.mask(),n.pitch,length);
                c.local.chord.add(h.mask(),n.pitch,length);
                clip.chord.add(h.mask(),n.pitch,length);
                const auto applies = [&](const Target& t) {
                    if (t.id.empty()) return false;
                    switch (t.type) {
                        case Scope::note: return t.id == n.id;
                        case Scope::track: return t.id == track;
                        case Scope::clip: return t.id == n.clip;
                        case Scope::chord: return t.id == c.chord;
                        case Scope::section: return std::find(c.sections.begin(),c.sections.end(),t.id) != c.sections.end();
                    }
                    return false;
                };
                const Scale* chosen = nullptr;
                bool conflict = false;
                for (const auto& id : c.scales) {
                    const auto& s = scales.at(id);
                    if (!s.targets.empty() && !std::any_of(s.targets.begin(),s.targets.end(),applies)) continue;
                    result.scales[id].add(s.mask,n.pitch,length);
                    if (!reference.empty() && reference != id) continue;
                    if (chosen) conflict = true;
                    chosen = &s;
                }
                const Mask mask = conflict ? 0 : chosen ? chosen->mask : reference.empty() ? fallback : 0;
                c.local.scale.add(mask,n.pitch,length);
                clip.scale.add(mask,n.pitch,length);
                result.observations.push_back({i,n.id,chosen && !conflict ? chosen->event.id : "",
                                               conflict,role(n.pitch,h,mask)});
            }
        }
        for (std::size_t first=0; first<cells.size();) {
            std::size_t last = first;
            Fit sum;
            do {
                const auto f = result.cells[last++].local.chord;
                sum.total += f.total;
                sum.inside += f.inside;
            } while (last<cells.size() && group[last] == first);
            while (first<last) result.cells[first++].chord_fit = sum;
        }
        return result;
    }
};
} // namespace ostf::theory
