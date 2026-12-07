#pragma once
#include "ui/LaneMemo.h"
#include <regex>

class NoteSourceEditor final : public LaneMemoEditor {
public:
    struct Match {
        juce::Range<int> range;
        juce::String replacement;
    };
    NoteSourceEditor() : LaneMemoEditor(TRANS("Markdown"), TRANS("Write arrangement or recording notes here...")) {}

    static std::vector<Match> find(const juce::String& source, const juce::String& pattern,
                                   const juce::String& replacement, bool matchCase, bool regex,
                                   bool& valid) {
        valid = true;
        std::vector<Match> result;
        if (pattern.isEmpty()) return result;
        if (!regex) {
            const juce::String search = matchCase ? source : source.toLowerCase();
            const juce::String needle = matchCase ? pattern : pattern.toLowerCase();
            for (int from = 0; from < source.length();) {
                const int pos = search.indexOf(from, needle);
                if (pos < 0) break;
                from = pos + needle.length();
                result.push_back({{pos, from}, replacement});
            }
            return result;
        }
        const std::wstring text(source.toWideCharPointer());
        const std::wstring expression(pattern.toWideCharPointer());
        const std::wstring format(replacement.toWideCharPointer());
        try {
            const std::wregex rule(expression, matchCase ? std::regex::ECMAScript
                                                        : std::regex::ECMAScript | std::regex::icase);
            int position = 0;
            size_t widePosition = 0;
            for (auto i = std::wsregex_iterator(text.begin(), text.end(), rule); i != std::wsregex_iterator{}; ++i) {
                const auto start = size_t(i->position());
                position += juce::String(text.substr(widePosition, start - widePosition).c_str()).length();
                const int end = position + juce::String(i->str().c_str()).length();
                result.push_back({{position, end}, juce::String(i->format(format).c_str())});
                widePosition = start + size_t(i->length());
                position = end;
            }
        } catch (const std::regex_error&) {
            valid = false;
        }
        return result;
    }

    void replaceMatches(const std::vector<Match>& matches) {
        if (isReadOnly() || matches.empty()) return;
        clearCarets();
        newTransaction();
        for (auto i = matches.rbegin(); i != matches.rend(); ++i) {
            setHighlightedRegion(i->range);
            juce::TextEditor::insertTextAtCaret(i->replacement);
        }
        newTransaction();
    }

    void setPresentation(bool numbers, bool wrap, float size) {
        showNumbers_ = numbers;
        setIndents(numbers ? 47 : 9, 6);
        setMultiLine(true, wrap);
        setFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), size, juce::Font::plain));
        applyFontToAllText(getFont());
        repaint();
    }

    std::function<bool(const juce::KeyPress&)> onShortcut;

    bool keyPressed(const juce::KeyPress& key) override {
        if (onShortcut && onShortcut(key)) return true;
        const auto mods = key.getModifiers();
        const auto c = juce::CharacterFunctions::toLowerCase(static_cast<juce::juce_wchar>(key.getKeyCode()));
        if (mods.isCommandDown() && (c == 'd' || (c == 'l' && mods.isShiftDown()))) {
            selectOccurrences(c == 'l');
            return true;
        }
        if (!carets_.empty()) {
            const auto code = key.getKeyCode();
            if (code == juce::KeyPress::escapeKey) {
                clearCarets();
                return true;
            }
            if (!isReadOnly() && !mods.isAnyModifierKeyDown()
                && (code == juce::KeyPress::backspaceKey || code == juce::KeyPress::deleteKey)) {
                const bool back = code == juce::KeyPress::backspaceKey;
                const int length = getTotalNumChars();
                for (auto& caret : carets_) {
                    if (caret.isEmpty())
                        caret = back ? juce::Range<int>{juce::jmax(0, caret.getStart() - 1), caret.getStart()}
                                     : juce::Range<int>{caret.getEnd(), juce::jmin(length, caret.getEnd() + 1)};
                }
                editCarets({});
                return true;
            }
            if (code == juce::KeyPress::leftKey || code == juce::KeyPress::rightKey || code == juce::KeyPress::upKey
                || code == juce::KeyPress::downKey || (mods.isCommandDown() && c != 'v'))
                clearCarets();
        }
        if (!isReadOnly() && mods.isCommandDown() && (c == 'b' || c == 'i' || c == 'k')) {
            const auto before = getHighlightedText();
            const juce::String mark = c == 'b' ? "**" : "*";
            if (c == 'k') insertTextAtCaret("[" + before + "](https://)");
            else insertTextAtCaret(mark + before + mark);
            return true;
        }
        if (!isReadOnly() && key == juce::KeyPress::tabKey) {
            insertTextAtCaret("  ");
            return true;
        }
        if (!isReadOnly() && carets_.empty() && getHighlightedRegion().isEmpty()
            && key == juce::KeyPress::returnKey && continueList()) return true;
        return juce::TextEditor::keyPressed(key);
    }

    void mouseDown(const juce::MouseEvent& mouse) override {
        clearCarets();
        juce::TextEditor::mouseDown(mouse);
    }

    void insertTextAtCaret(const juce::String& text) override {
        if (carets_.empty() || isReadOnly()) juce::TextEditor::insertTextAtCaret(text);
        else editCarets(text);
    }

    void paintOverChildren(juce::Graphics& g) override {
        using namespace juce;
        if (showNumbers_) {
            g.setColour(Colour(0xff1d2b30));
            g.fillRect(2, 3, 36, getHeight() - 6);
            g.setColour(Colour(0xff8da5aa));
            g.setFont(FontOptions(getFont().getHeight() - 2.f));
            int number = 1, index = 0;
            auto mark = [&](int start) {
                const auto caret = getCaretRectangleForCharIndex(start);
                if (caret.getBottom() > 3 && caret.getY() < getHeight() - 3)
                    g.drawText(String(number), 4, caret.getY(), 29, caret.getHeight(), Justification::centredRight);
            };
            const auto source = getText();
            auto cursor = source.getCharPointer();
            mark(0);
            while (!cursor.isEmpty()) {
                const auto c = cursor.getAndAdvance();
                ++index;
                if (c == '\n') { ++number; mark(index); }
            }
        }
        for (auto range : carets_) {
            if (range == getHighlightedRegion()) continue;
            if (range.isEmpty()) {
                g.setColour(Colour(0xff8ce5d5));
                g.fillRect(getCaretRectangleForCharIndex(range.getStart()).withWidth(2));
            } else {
                g.setColour(Colour(0x5539af9e));
                for (const auto& rect : getTextBounds(range)) g.fillRect(rect);
            }
        }
    }

private:
    bool continueList() {
        const int caret = getCaretPosition();
        const auto before = getText().substring(0, caret);
        const int start = before.lastIndexOfChar('\n') + 1;
        const auto line = before.substring(start);
        const auto item = line.trimStart();
        const auto indent = line.substring(0, line.length() - item.length());
        juce::String marker;
        int prefixLength = 0;
        if (item.startsWith("- ") || item.startsWith("* ") || item.startsWith("+ ")) {
            prefixLength = 2;
            marker = item.substring(0, prefixLength);
        } else {
            const int dot = item.indexOf(". ");
            const auto number = item.substring(0, dot);
            if (dot > 0 && dot < 9 && number.containsOnly("0123456789")) {
                prefixLength = dot + 2;
                marker = juce::String(number.getIntValue() + 1) + ". ";
            }
        }
        if (marker.isEmpty()) return false;
        const auto task = item.substring(prefixLength, prefixLength + 4);
        if (task == "[ ] " || task.equalsIgnoreCase("[x] ")) {
            marker += "[ ] ";
            prefixLength += 4;
        }
        if (item.substring(prefixLength).trim().isNotEmpty()) insertTextAtCaret("\n" + indent + marker);
        else {
            setHighlightedRegion({start, caret});
            insertTextAtCaret("\n");
        }
        return true;
    }

    void clearCarets() {
        if (!carets_.empty()) { carets_.clear(); needle_.clear(); repaint(); }
    }
    void selectOccurrences(bool all) {
        const auto text = getText();
        if (needle_.isEmpty()) {
            auto range = getHighlightedRegion();
            const auto word = [](juce::juce_wchar c) { return juce::CharacterFunctions::isLetterOrDigit(c) || c == '_'; };
            if (range.isEmpty()) {
                int first = range.getStart(), last = first;
                while (first > 0 && word(text[first - 1])) --first;
                while (last < text.length() && word(text[last])) ++last;
                range = {first, last};
            }
            if (range.isEmpty()) return;
            needle_ = text.substring(range.getStart(), range.getEnd());
            carets_ = {range};
            setHighlightedRegion(range);
        }
        bool valid = false;
        const auto matches = find(text, needle_, {}, true, false, valid);
        if (all) {
            carets_.clear();
            for (const auto& match : matches) carets_.push_back(match.range);
        } else {
            auto unused = [&](const auto& m) {
                return std::find(carets_.begin(), carets_.end(), m.range) == carets_.end();
            };
            auto next = std::find_if(matches.begin(), matches.end(), [&](const auto& m) {
                return m.range.getStart() >= carets_.back().getEnd() && unused(m);
            });
            if (next == matches.end()) next = std::find_if(matches.begin(), matches.end(), unused);
            if (next != matches.end()) carets_.push_back(next->range);
        }
        if (!carets_.empty()) setHighlightedRegion(carets_.back());
        repaint();
    }

    void editCarets(const juce::String& text) {
        std::sort(carets_.begin(), carets_.end(), [](auto a, auto b) { return a.getStart() < b.getStart(); });
        // Adjacent backspaces can select the same character.
        std::vector<juce::Range<int>> ranges;
        for (auto caret : carets_) {
            if (!ranges.empty() && (ranges.back().intersects(caret) || ranges.back() == caret))
                ranges.back() = ranges.back().getUnionWith(caret);
            else ranges.push_back(caret);
        }
        newTransaction();
        for (auto i = ranges.rbegin(); i != ranges.rend(); ++i) {
            setHighlightedRegion(*i);
            juce::TextEditor::insertTextAtCaret(text);
        }
        newTransaction();
        int delta = 0;
        carets_.clear();
        for (auto range : ranges) {
            const auto end = range.getStart() + delta + text.length();
            delta += text.length() - range.getLength();
            carets_.push_back({end, end});
        }
        if (!carets_.empty()) setHighlightedRegion(carets_.back());
        repaint();
    }

    bool showNumbers_ = true;
    std::vector<juce::Range<int>> carets_;
    juce::String needle_;
};
