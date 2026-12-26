#include "ui/ProjectNotes.h"
#include "ui/NoteSourceEditor.h"
#include "ui/NoteTextFile.h"
#include "ui/ViewButton.h"
#include <array>
#include <limits>
#include <map>
#include <set>

namespace {
using namespace juce;
const Colour ink{0xffc6d9dc}, accent{0xffa4e9d4}, muted{0xff839a98}, codeInk{0xffe4bc83};

String editorText(const String& markdown) {
    return markdown.replace("\r\n", "\n").replaceCharacter('\r', '\n');
}

struct Block {
    String text;
    int heading = 0;
    int indent = 0;
    int task = -1;
    bool checked = false;
    bool code = false;
    bool quote = false;
    bool rule = false;
    bool tableHeader = false;
    int source = 0;
    juce::String image;
    juce::StringArray cells;
};

std::vector<juce::Range<int>> tableCellRanges(const String& line) {
    std::vector<juce::Range<int>> ranges;
    bool escaped = false;
    int start = 0;
    for (int i = 0; i < line.length(); ++i) {
        if (!escaped && line[i] == '|') {
            ranges.emplace_back(start, i);
            start = i + 1;
        }
        escaped = !escaped && line[i] == '\\';
    }
    ranges.emplace_back(start, line.length());
    const auto empty = [&](auto range) { return line.substring(range.getStart(), range.getEnd()).trim().isEmpty(); };
    if (ranges.size() > 1 && empty(ranges.front())) ranges.erase(ranges.begin());
    if (ranges.size() > 1 && empty(ranges.back())) ranges.pop_back();
    return ranges;
}

std::vector<Block> readBlocks(const String& markdown) {
    std::vector<Block> blocks;
    juce_wchar fence = 0;
    int fenceLength = 0;
    int position = 0;
    bool comment = false;
    auto cursor = markdown.getCharPointer();
    while (!cursor.isEmpty()) {
        const auto lineStart = cursor;
        const int offset = position;
        while (!cursor.isEmpty() && *cursor != '\n') { ++cursor; ++position; }
        auto line = String(lineStart, cursor);
        if (line.endsWithChar('\r')) line = line.dropLastCharacters(1);
        if (!cursor.isEmpty()) { ++cursor; ++position; }

        const auto trimmed = line.trimStart();
        if (!fence && (comment || trimmed.startsWith("<!--"))) {
            comment = !trimmed.contains("-->");
            continue;
        }
        const int leading = line.length() - trimmed.length();
        int marks = 0;
        const auto first = trimmed[0];
        if (leading <= 3 && (first == '`' || first == '~'))
            while (trimmed[marks] == first) ++marks;
        if (marks >= 3 && (!fence || (first == fence && marks >= fenceLength
                                      && trimmed.substring(marks).trim().isEmpty()))) {
            if (fence) fence = 0;
            else { fence = first; fenceLength = marks; }
            continue;
        }

        Block block;
        block.source = offset;
        block.text = line;
        if (fence) {
            block.code = true;
        } else {
            int body = 0;
            if (trimmed[0] == '-' || trimmed[0] == '+' || trimmed[0] == '*') {
                if (trimmed[1] == ' ' || trimmed[1] == '\t') body = 2;
            } else {
                int digits = 0;
                while (digits < 9 && trimmed[digits] >= '0' && trimmed[digits] <= '9') ++digits;
                if (digits && (trimmed[digits] == '.' || trimmed[digits] == ')') && trimmed[digits + 1] == ' ')
                    body = digits + 2;
            }
            if (body) {
                while (trimmed[body] == ' ' || trimmed[body] == '\t') ++body;
                block.indent = jmin(leading, 8) * 7;
                if (trimmed.length() >= body + 3 && trimmed[body] == '[' && trimmed[body + 2] == ']'
                    && (trimmed[body + 1] == ' ' || trimmed[body + 1] == 'x' || trimmed[body + 1] == 'X')
                    && (trimmed[body + 3] == 0 || trimmed[body + 3] == ' ' || trimmed[body + 3] == '\t')) {
                    block.task = offset + leading + body + 1;
                    block.checked = trimmed[body + 1] != ' ';
                    block.text = trimmed.substring(body + 3).trimStart();
                } else {
                    const auto prefix = trimmed.substring(0, body).trimEnd();
                    block.text = (prefix.length() == 1 ? String::charToString(0x2022) : prefix) + "  " + trimmed.substring(body);
                }
            } else if (leading <= 3 && first == '#') {
                int level = 0;
                while (trimmed[level] == '#') ++level;
                if (level <= 6 && (trimmed[level] == ' ' || trimmed[level] == 0)) {
                    block.heading = level;
                    block.text = trimmed.substring(level).trim();
                }
            } else if (leading <= 3 && first == '>') {
                block.quote = true;
                block.text = trimmed.substring(1).trimStart();
            }
        }
        if (!block.code && !block.heading && block.task < 0) {
            const auto value = line.trim();
            const auto plain = value.removeCharacters(" \t");
            if (plain.length() >= 3 && (plain.containsOnly("-") || plain.containsOnly("*") || plain.containsOnly("_")))
                block.rule = true;
            if (value.startsWith("![")) {
                const int labelEnd = value.indexOf("](");
                if (labelEnd > 0 && value.endsWithChar(')')) {
                    block.image = value.substring(labelEnd + 2, value.length() - 1).trim();
                    block.text = value.substring(2, labelEnd);
                }
            }
        }
        blocks.push_back(std::move(block));
    }
    const auto cells = [](const String& line) {
        juce::StringArray result;
        for (auto range : tableCellRanges(line))
            result.add(line.substring(range.getStart(), range.getEnd()).trim());
        return result;
    };
    for (size_t i = 1; i < blocks.size(); ++i) {
        if (blocks[i].code || blocks[i - 1].code || !blocks[i].text.containsChar('|')
            || !blocks[i - 1].text.containsChar('|')) continue;
        const auto formats = cells(blocks[i].text);
        if (formats.size() < 2 || std::any_of(formats.begin(), formats.end(), [](auto format) {
                format = format.trimCharactersAtStart(":").trimCharactersAtEnd(":");
                return format.length() < 3 || !format.containsOnly("-");
            })) continue;
        auto header = cells(blocks[i - 1].text);
        if (header.size() != formats.size()) continue;
        blocks[i - 1].cells = std::move(header);
        blocks[i - 1].tableHeader = true;
        blocks.erase(blocks.begin() + static_cast<std::ptrdiff_t>(i));
        while (i < blocks.size() && !blocks[i].code && !blocks[i].heading && blocks[i].text.containsChar('|')) {
            auto next = cells(blocks[i].text);
            if (next.size() != formats.size()) break;
            blocks[i++].cells = std::move(next);
        }
        if (i > 0) --i;
    }
    return blocks;
}

struct NoteLink {
    String target, title;
};

struct LinkSpan {
    juce::Range<int> range;
    String label;
    NoteLink link;
};

using LinkReferences = std::map<String, NoteLink>;

bool isWebLink(const String& target) {
    return target.startsWithIgnoreCase("https://") || target.startsWithIgnoreCase("http://");
}

NoteLink readDestination(String body) {
    body = body.trim();
    int split = 0;
    String target;
    if (body.startsWithChar('<')) {
        const auto end = body.indexOfChar('>');
        if (end < 0) return {};
        target = body.substring(1, end);
        split = end + 1;
    } else {
        while (body[split] && !CharacterFunctions::isWhitespace(body[split])) ++split;
        target = body.substring(0, split);
    }
    if (!isWebLink(target) && !target.startsWithChar('#')) return {};
    if (isWebLink(target) && URL(target).getDomain().isEmpty()) return {};
    auto title = body.substring(split).trim();
    if (title.startsWithChar('"') && title.endsWithChar('"')) title = title.substring(1, title.length() - 1);
    else if (title.startsWithChar(39) && title.endsWithChar(39)) title = title.substring(1, title.length() - 1);
    else title.clear();
    return {target, title};
}

bool readReference(const String& line, LinkReferences& refs) {
    const auto text = line.trim();
    const int end = text.indexOf("]:");
    if (!text.startsWithChar('[') || end < 2) return false;
    const auto destination = readDestination(text.substring(end + 2));
    if (destination.target.isEmpty()) return false;
    refs.emplace(text.substring(1, end).trim().toLowerCase(), destination);
    return true;
}

String headingSlug(const String& title) {
    String slug;
    for (auto c : title.toLowerCase()) {
        if (CharacterFunctions::isLetterOrDigit(c) || c == '-' || c == '_') slug += String::charToString(c);
        else if (CharacterFunctions::isWhitespace(c)) slug += '-';
    }
    return slug;
}

AttributedString formatBlock(const Block& block, float fontSize, const LinkReferences& references,
                             std::vector<LinkSpan>& spans) {
    AttributedString result;
    result.setWordWrap(AttributedString::WordWrap::byWord);
    const float size = block.heading ? fontSize + float(jmax(2, 7 - block.heading)) : fontSize;
    const Font base(FontOptions(size, block.heading ? Font::bold : (block.quote ? Font::italic : Font::plain)));
    const Font mono(FontOptions(Font::getDefaultMonospacedFontName(), size, Font::plain));
    const auto colour = block.checked ? muted : block.heading ? accent : ink;
    if (block.code) {
        result.append(block.text, mono, codeInk);
        return result;
    }

    const auto& text = block.text;
    int plain = 0;
    for (int i = 0; i < text.length();) {
        const auto c = text[i];
        if (c == '\\' && i + 1 < text.length() && String("*_`[]|\\").containsChar(text[i + 1])) {
            result.append(text.substring(plain, i) + text.substring(i + 1, i + 2), base, colour);
            i += 2;
            plain = i;
            continue;
        }
        NoteLink link;
        String label;
        int after = i;
        if (c == '[') {
            const int endLabel = text.indexOfChar(i + 1, ']');
            if (endLabel > i + 1) {
                label = text.substring(i + 1, endLabel);
                if (text[endLabel + 1] == '(') {
                    int depth = 1;
                    auto close = endLabel + 2;
                    bool quoted = false;
                    for (; text[close] && depth; ++close) {
                        if (text[close] == '"') quoted = !quoted;
                        if (quoted) continue;
                        if (text[close] == '(') ++depth;
                        if (text[close] == ')') --depth;
                    }
                    if (depth == 0) {
                        link = readDestination(text.substring(endLabel + 2, close - 1));
                        after = close;
                    }
                } else {
                    const int endRef = text[endLabel + 1] == '[' ? text.indexOfChar(endLabel + 2, ']') : -1;
                    const auto id = endRef >= 0 ? text.substring(endLabel + 2, endRef) : label;
                    if (auto ref = references.find((id.isEmpty() ? label : id).trim().toLowerCase()); ref != references.end()) {
                        link = ref->second;
                        after = endRef >= 0 ? endRef + 1 : endLabel + 1;
                    }
                }
            }
        } else if (c == '<' && isWebLink(text.substring(i + 1, i + 9))) {
            const int close = text.indexOfChar(i + 1, '>');
            if (close > i + 1) {
                label = text.substring(i + 1, close);
                link = readDestination(label);
                after = close + 1;
            }
        } else if ((c == 'h' || c == 'H') && (i == 0 || !CharacterFunctions::isLetterOrDigit(text[i - 1]))
                   && isWebLink(text.substring(i, i + 8))) {
            after = i;
            while (text[after] && text[after] != '<' && text[after] != '>' &&
                   !CharacterFunctions::isWhitespace(text[after])) ++after;
            while (after > i && String(".,;:!?)]").containsChar(text[after - 1])) --after;
            label = text.substring(i, after);
            link = readDestination(label);
        }
        if (link.target.isNotEmpty() && after > i) {
            result.append(text.substring(plain, i), base, colour);
            const int start = result.getText().length();
            result.append(label, base.withStyle(Font::underlined), juce::Colour(
                juce::uint8(accent.getRed() + (spans.size() & 1)), accent.getGreen(), accent.getBlue()));
            spans.push_back({{start, start + label.length()}, label, std::move(link)});
            plain = i = after;
            continue;
        }
        if (c == '~' && text[i + 1] == '~') {
            const int close = text.indexOf(i + 2, "~~");
            if (close > i + 2) {
                result.append(text.substring(plain, i), base, colour);
                String struck;
                const auto inner = text.substring(i + 2, close);
                for (auto cursor = inner.getCharPointer(); !cursor.isEmpty();)
                    struck += String::charToString(cursor.getAndAdvance()) + String::charToString(0x0336);
                result.append(struck, base, muted);
                plain = i = close + 2;
                continue;
            }
        }
        if (c != '*' && c != '_' && c != '`') { ++i; continue; }
        if (c == '_' && i && CharacterFunctions::isLetterOrDigit(text[i - 1])) { ++i; continue; }
        const int count = c != '`' && text[i + 1] == c ? 2 : 1;
        if (text[i + count] == 0 || CharacterFunctions::isWhitespace(text[i + count])) {
            i += count;
            continue;
        }
        const auto delimiter = text.substring(i, i + count);
        const int close = text.indexOf(i + count, delimiter);
        if (close <= i + count) { i += count; continue; }
        result.append(text.substring(plain, i), base, colour);
        result.append(text.substring(i + count, close),
                      c == '`' ? mono : base.withStyle(count == 2 ? Font::bold : Font::italic),
                      c == '`' ? codeInk : colour);
        i = close + count;
        plain = i;
    }
    result.append(text.substring(plain), base, colour);
    return result;
}
}

class ProjectNotesPane::Preview final : public juce::Component {
public:
    explicit Preview(float size, juce::String placeholder = TRANS("Write arrangement or recording notes here...")) : fontSize_(size), emptyHint_(std::move(placeholder)) {
        setTitle(TRANS("Markdown preview"));
        addAndMakeVisible(scroll_);
        scroll_.setViewedComponent(&page_, false);
        scroll_.setScrollBarsShown(true, false);
        scroll_.setScrollBarThickness(9);
    }

    std::function<void(int, bool)> onToggle;
    std::function<void(int, int)> onEditTableCell;
    std::function<void(juce::Point<int>)> onNavigate;
    juce::ScrollBar& verticalScroll() { return scroll_.getVerticalScrollBar(); }
    void revealHeading(int source) {
        const auto row = std::find_if(rows_.begin(), rows_.end(), [this, source](const auto& item) {
            return item.block.heading && editorText(text_.substring(0, item.block.source)).length() == source;
        });
        if (row != rows_.end()) scroll_.setViewPosition(0, row->bounds.getY());
    }
    void setImageBase(const juce::File& folder) { imageBase_ = folder; }
    juce::File imageBase() const { return imageBase_; }

    juce::Point<int> position() const { return scroll_.getViewPosition(); }
    void restorePosition(juce::Point<int> position) { scroll_.setViewPosition(position); }

    void zoom(float size) {
        fontSize_ = size;
        layoutPage();
    }

    void display(const juce::String& text, bool editable, bool reset = false) {
        if (reset || text != text_) {
            if (reset) folded_.clear();
            text_ = text;
        }
        editable_ = editable;
        const auto previousPosition = position();
        rows_.clear();
        references_.clear();
        headings_.clear();
        if (text.trim().isEmpty()) {
            Block hint;
            hint.text = emptyHint_;
            rows_.push_back({std::move(hint)});
            placeholder_ = true;
        } else {
            placeholder_ = false;
            auto blocks = readBlocks(text);
            std::set<int> definitions;
            std::map<String, int> headingCounts;
            for (const auto& block : blocks) {
                if (!block.code && !block.heading && readReference(block.text, references_))
                    definitions.insert(block.source);
                if (block.heading) {
                    const auto slug = headingSlug(block.text);
                    const int index = headingCounts[slug]++;
                    headings_.emplace(index == 0 ? slug : slug + "-" + juce::String(index), block.source);
                }
            }
            int hidingLevel = 0;
            for (auto& block : blocks) {
                if (definitions.contains(block.source)) continue;
                if (hidingLevel) {
                    if (block.heading && block.heading <= hidingLevel) hidingLevel = 0;
                    else continue;
                }
                Row row{std::move(block)};
                if (row.block.heading) {
                    const bool folded = folded_.contains(row.block.source);
                    if (folded) hidingLevel = row.block.heading;
                    auto control = std::make_unique<juce::TextButton>(folded ? "+" : "-");
                    control->setTitle((folded ? TRANS("Expand") : TRANS("Collapse")) + " " + row.block.text);
                    control->setTooltip(control->getTitle());
                    control->onClick = [safe = SafePointer<Preview>(this), position = row.block.source] {
                        if (!safe) return;
                        if (!safe->folded_.erase(position)) safe->folded_.insert(position);
                        juce::MessageManager::callAsync([safe] { if (safe) safe->display(safe->text_, safe->editable_); });
                    };
                    page_.addAndMakeVisible(*control);
                    row.decoration = std::move(control);
                }
                if (row.block.image.isNotEmpty() && imageBase_ != juce::File{}) {
                    const auto imageFile = imageBase_.getChildFile(row.block.image);
                    if (imageFile.isAChildOf(imageBase_) && imageFile.existsAsFile()
                        && imageFile.hasFileExtension("png;jpg;jpeg;gif") && imageFile.getSize() <= 4 * 1024 * 1024)
                        row.image = juce::ImageCache::getFromFile(imageFile);
                }
                if (row.block.task >= 0) {
                    auto button = std::make_unique<juce::ToggleButton>();
                    button->setTitle(row.block.text.isEmpty() ? TRANS("Task") : row.block.text);
                    button->setTooltip(button->getTitle());
                    button->setComponentID("project-note-task-" + juce::String(row.block.task));
                    button->setEnabled(editable);
                    button->setToggleState(row.block.checked, juce::dontSendNotification);
                    button->onClick = [this, task = row.block.task, pointer = button.get()] {
                        if (onToggle) onToggle(task, pointer->getToggleState());
                    };
                    page_.addAndMakeVisible(*button);
                    row.button = std::move(button);
                }
                rows_.push_back(std::move(row));
            }
        }
        layoutPage();
        restorePosition(reset ? juce::Point<int>{} : previousPosition);
    }

    void resized() override {
        scroll_.setBounds(getLocalBounds());
        layoutPage();
    }

private:
    class LinkButton final : public juce::Button {
    public:
        explicit LinkButton(const LinkSpan& span) : Button(span.label) {
            setTitle(span.label);
            setTooltip(span.link.title.isEmpty() ? span.link.target : span.link.title + " / " + span.link.target);
            setMouseCursor(juce::MouseCursor::PointingHandCursor);
            setMouseClickGrabsKeyboardFocus(false);
        }
        void paintButton(juce::Graphics& g, bool hover, bool) override {
            if (hover || hasKeyboardFocus(false)) {
                g.setColour(accent.withAlpha(.28f));
                g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(.5f), 2.f, 1.f);
            }
        }
    };

    struct Row {
        Block block;
        std::unique_ptr<juce::ToggleButton> button;
        juce::TextLayout layout;
        std::vector<juce::TextLayout> table;
        std::unique_ptr<juce::Component> decoration;
        std::vector<std::unique_ptr<LinkButton>> links;
        juce::Image image;
        juce::Rectangle<int> bounds;
    };

    struct Page final : juce::Component {
        explicit Page(Preview& owner) : owner_(owner) {}
        void mouseDoubleClick(const juce::MouseEvent& event) override {
            if (!owner_.editable_ || !owner_.onEditTableCell) return;
            for (const auto& row : owner_.rows_) {
                if (row.table.empty() || !row.bounds.contains(event.getPosition())) continue;
                const auto width = std::max(1, row.bounds.getWidth() / int(row.table.size()));
                const int column = std::min(int(row.table.size()) - 1, (event.x - row.bounds.getX()) / width);
                owner_.onEditTableCell(row.block.source, column);
                break;
            }
        }
        void paint(juce::Graphics& g) override {
            const auto clip = g.getClipBounds();
            for (const auto& row : owner_.rows_) {
                if (!clip.intersects(row.bounds)) continue;
                if (row.block.rule) {
                    g.setColour(muted);
                    g.drawHorizontalLine(row.bounds.getCentreY(), float(row.bounds.getX()), float(row.bounds.getRight()));
                    continue;
                }
                if (row.image.isValid()) {
                    g.drawImageWithin(row.image, row.bounds.getX(), row.bounds.getY(), row.bounds.getWidth(), row.bounds.getHeight(),
                                      juce::RectanglePlacement::onlyReduceInSize | juce::RectanglePlacement::xLeft);
                    continue;
                }
                if (!row.table.empty()) {
                    const auto width = row.bounds.getWidth() / int(row.table.size());
                    g.setColour(row.block.tableHeader ? juce::Colour(0xff304951) : juce::Colour(0xff1d2b30));
                    g.fillRect(row.bounds);
                    for (size_t col = 0; col < row.table.size(); ++col) {
                        const auto box = row.bounds.withX(row.bounds.getX() + int(col) * width).withWidth(width);
                        g.setColour(juce::Colour(0xff53666c));
                        g.drawRect(box);
                        row.table[col].draw(g, box.reduced(4, 1).toFloat());
                    }
                    continue;
                }
                if (row.block.quote) {
                    g.setColour(muted);
                    g.fillRect(row.bounds.getX() - 8, row.bounds.getY(), 2, row.bounds.getHeight());
                }
                if (row.block.code) {
                    g.setColour(juce::Colour(0xff1d2b30));
                    g.fillRect(row.bounds.expanded(4, 0));
                }
                if (owner_.placeholder_) g.setOpacity(.6f);
                row.layout.draw(g, row.bounds.toFloat());
            }
        }
        Preview& owner_;
    } page_{*this};
    juce::Viewport scroll_;
    std::vector<Row> rows_;
    float fontSize_;
    juce::String emptyHint_;
    bool placeholder_ = false, editable_ = false;
    juce::File imageBase_;
    juce::String text_;
    LinkReferences references_;
    std::map<String, int> headings_;
    std::set<int> folded_;

    void followLink(const NoteLink& link) {
        if (isWebLink(link.target)) {
            juce::URL(link.target).launchInDefaultBrowser();
            return;
        }
        const auto key = juce::URL::removeEscapeChars(link.target.substring(1)).toLowerCase();
        const auto navigate = [this](juce::Point<int> point) {
            if (onNavigate) onNavigate(point);
            else restorePosition(point);
        };
        if (key.isEmpty()) { navigate({}); return; }
        const auto heading = headings_.find(key);
        if (heading == headings_.end()) return;
        const int source = heading->second;
        const auto visible = std::find_if(rows_.begin(), rows_.end(), [source](const auto& row) {
            return row.block.source == source && row.block.heading != 0;
        });
        if (visible != rows_.end()) {
            navigate({0, visible->bounds.getY()});
        } else if (!folded_.empty()) {
            MessageManager::callAsync([safe = SafePointer<Preview>(this), link] {
                if (!safe) return;
                safe->folded_.clear();
                safe->display(safe->text_, safe->editable_);
                safe->followLink(link);
            });
        }
    }

    void addLinkButtons(Row& row, const juce::TextLayout& layout, juce::Rectangle<int> area,
                        const std::vector<LinkSpan>& links) {
        for (int i = 0; !links.empty() && i < layout.getNumLines(); ++i) {
            const auto& line = layout.getLine(i);
            for (const auto* run : line.runs) {
                const auto span = std::find_if(links.begin(), links.end(), [&](const auto& item) {
                    return item.range.intersects(run->stringRange);
                });
                if (span == links.end() || run->glyphs.isEmpty()) continue;
                const auto x = run->getRunBoundsX() + line.lineOrigin.x + float(area.getX());
                const auto y = line.getLineBoundsY() + float(area.getY());
                const auto bounds = juce::Rectangle<float>{x.getStart(), y.getStart(), x.getLength(), y.getLength()}
                    .getSmallestIntegerContainer().getIntersection(area);
                if (bounds.isEmpty()) continue;
                auto button = std::make_unique<LinkButton>(*span);
                button->setComponentID("project-note-link");
                button->setBounds(bounds);
                button->onClick = [safe = SafePointer<Preview>(this), link = span->link] {
                    if (safe) safe->followLink(link);
                };
                page_.addAndMakeVisible(*button);
                row.links.push_back(std::move(button));
            }
        }
    }

    void layoutPage() {
        const int width = getWidth() - scroll_.getScrollBarThickness();
        if (width < 45) return;
        int y = 6;
        for (auto& row : rows_) {
            const int x = 8 + row.block.indent + (row.button ? 22 : row.block.heading ? 18 : row.block.quote ? 10 : 0);
            const int available = juce::jmax(10, width - x - 8);
            row.links.clear();
            std::vector<LinkSpan> textLinks;
            row.layout.createLayout(formatBlock(row.block, fontSize_, references_, textLinks), float(available));
            int height = juce::jmax(int(fontSize_ + 3), int(std::ceil(row.layout.getHeight())));
            row.table.clear();
            std::vector<std::vector<LinkSpan>> cellLinks;
            if (!row.block.cells.isEmpty()) {
                const int column = available / row.block.cells.size();
                for (const auto& value : row.block.cells) {
                    Block cell;
                    cell.text = value;
                    juce::TextLayout layout;
                    auto& links = cellLinks.emplace_back();
                    layout.createLayout(formatBlock(cell, fontSize_, references_, links), float(juce::jmax(6, column - 8)));
                    height = juce::jmax(height, int(std::ceil(layout.getHeight())) + 4);
                    row.table.push_back(std::move(layout));
                }
            }
            if (row.image.isValid())
                height = juce::jmax(1, juce::jmin(220, juce::jmin(row.image.getHeight(),
                    juce::roundToInt(double(available) * row.image.getHeight() / row.image.getWidth()))));
            if (row.button) row.button->setBounds(x - 22, y - 2, 22, 22);
            row.bounds = {x, y, available, height};
            if (row.table.empty()) {
                if (!row.image.isValid()) addLinkButtons(row, row.layout, row.bounds, textLinks);
            } else {
                const int widthPerCell = available / int(row.table.size());
                for (size_t i = 0; i < row.table.size(); ++i)
                    addLinkButtons(row, row.table[i], juce::Rectangle<int>{x + int(i) * widthPerCell, y, widthPerCell, height}
                        .reduced(4, 1), cellLinks[i]);
            }
            if (row.decoration) row.decoration->setBounds(row.block.heading
                ? juce::Rectangle<int>{x - 17, y + 2, 14, 15} : row.bounds);
            y += height + (row.block.heading ? 5 : 2);
        }
        page_.setSize(width, y + 4);
        page_.repaint();
    }
};

class ProjectNotesPane::OpenButton final : public juce::Button {
public:
    OpenButton() : Button(TRANS("Open project notes editor")) {
        setTitle(getName());
        setTooltip(getName());
        setComponentID("open-project-notes");
    }
private:
    void paintButton(Graphics& g, bool highlighted, bool down) override {
        auto frame = getLocalBounds().toFloat().reduced(1.f);
        g.setColour(Colour(down ? 0xff1e7771 : highlighted ? 0xff345352 : 0xff253638));
        g.fillRoundedRectangle(frame, 4.f);
        g.setColour(Colour(0xff627776));
        g.drawRoundedRectangle(frame, 4.f, 1.f);
        if (getWidth() < 40) {
            ProjectNotesPane::drawMemoIcon(g, frame, getToggleState());
            return;
        }
        // The project action opens a document. It is distinct from the clip visibility toggle.
        const auto colour = getToggleState() ? Colour(0xffffce70) : accent;
        g.setColour(colour);
        auto text = getLocalBounds().reduced(3,0);
        if (getWidth() >= 100) {
            auto page = text.removeFromLeft(21).toFloat().withSizeKeepingCentre(11.f,14.f);
            g.drawRoundedRectangle(page,1.f,1.2f);
            for (int line=0;line<3;++line)
                g.drawHorizontalLine(int(page.getY())+4+line*3,page.getX()+2,page.getRight()-2);
        }
        g.setFont(FontOptions(13.f,Font::bold));
        g.drawFittedText(getButtonText(),text,Justification::centred,1,.8f);
    }
};

void ProjectNotesPane::drawMemoIcon(Graphics& g, juce::Rectangle<float> frame, bool filled) {
    const auto icon = frame.withSizeKeepingCentre(13.f, 13.f);
    const auto page = icon.reduced(1.5f, 0.f);
    if (filled) {
        g.setColour(Colour(0xffffce70));
        g.fillRoundedRectangle(frame.reduced(0.5f), 3.f);
        g.setColour(Colour(0xff24201a));
        g.fillRoundedRectangle(page, 1.5f);
        g.setColour(Colour(0xffffce70));
        for (const float dy : {4.f, 7.f, 10.f})
            g.drawHorizontalLine(int(icon.getY() + dy), icon.getX() + 4.f, icon.getRight() - (dy == 10.f ? 6.f : 4.f));
    } else {
        g.setColour(Colour(0xff19242b));
        g.fillRoundedRectangle(frame.reduced(0.5f), 3.f);
        g.setColour(Colour(0xffa7b8c2));
        g.drawRoundedRectangle(page, 1.5f, 1.1f);
        g.drawHorizontalLine(int(icon.getCentreY()), icon.getX() + 4.f, icon.getRight() - 4.f);
    }
}

namespace {
class NotesIconButton final : public juce::Button {
public:
    enum Icon { open, save, saveAs, find, outline, zoomOut, zoomIn };
    NotesIconButton(Icon icon, const juce::String& title) : Button(title), icon_(icon) { setTitle(title); setTooltip(title); }
    void paintButton(juce::Graphics& g, bool hover, bool down) override {
        const auto panel = getLocalBounds().toFloat().reduced(2.f);
        const bool active = getToggleState();
        g.setColour(juce::Colour(active ? 0xff31565b : down ? 0xff2b555c : hover ? 0xff35454d : 0xff27343d));
        g.fillRoundedRectangle(panel, 4.f);
        g.setColour(juce::Colour(0xff50626b));
        g.drawRoundedRectangle(panel, 4.f, 1.f);
        if (hasKeyboardFocus(false)) { g.setColour(accent); g.drawRoundedRectangle(panel.reduced(1.f), 4.f, 1.f); }
        g.setColour((active ? accent : ink).withMultipliedAlpha(isEnabled() ? 1.f : .4f));
        g.addTransform(juce::AffineTransform::translation(panel.getCentreX() - 9.f, panel.getCentreY() - 9.f));
        const auto line = [&](float x1, float y1, float x2, float y2) { g.drawLine(x1, y1, x2, y2, 1.4f); };
        switch (icon_) {
            case open: {
                juce::Path folder;
                folder.startNewSubPath(1.f, 15.f); folder.lineTo(1.f, 4.f); folder.lineTo(7.f, 4.f);
                folder.lineTo(9.f, 6.f); folder.lineTo(16.f, 6.f); folder.lineTo(16.f, 8.f);
                folder.startNewSubPath(1.f, 15.f); folder.lineTo(4.f, 8.f); folder.lineTo(18.f, 8.f);
                folder.lineTo(15.f, 15.f); folder.closeSubPath();
                g.strokePath(folder, juce::PathStrokeType(1.4f));
                break;
            }
            case save: case saveAs:
                g.drawRoundedRectangle(2.f, 2.f, 14.f, 14.f, 2.f, 1.4f);
                g.drawRect(6.f, 2.f, 6.f, 4.f, 1.2f);
                g.drawRect(5.f, 10.f, 8.f, 6.f, 1.2f);
                if (icon_ == saveAs) { line(13, 4, 18, 4); line(16, 1, 16, 7); }
                break;
            case outline:
                for (int y : {4, 9, 14}) { g.fillEllipse(2.f, float(y - 1), 2.f, 2.f); line(6, float(y), 16, float(y)); }
                break;
            case find: case zoomOut: case zoomIn:
                g.drawEllipse(2.f, 2.f, 10.f, 10.f, 1.4f); line(11, 11, 16, 16);
                if (icon_ != find) line(4, 7, 10, 7);
                if (icon_ == zoomIn) line(7, 4, 7, 10);
                break;
        }
    }
private:
    Icon icon_;
};

class NotesDivider final : public juce::Component {
public:
    NotesDivider() { setMouseCursor(juce::MouseCursor::LeftRightResizeCursor); }
    std::function<void(int)> moved;
    std::function<void()> reset;
    void mouseDrag(const juce::MouseEvent& event) override { if (moved) moved(getX() + event.x); }
    void mouseDoubleClick(const juce::MouseEvent&) override { if (reset) reset(); }
    void paint(juce::Graphics& g) override {
        g.setColour(isMouseOverOrDragging() ? accent : muted);
        const int x = getWidth() / 2;
        for (int y : {-5, 0, 5}) g.fillEllipse(float(x - 1), float(getHeight() / 2 + y), 3.f, 3.f);
    }
    void mouseEnter(const juce::MouseEvent&) override { repaint(); }
    void mouseExit(const juce::MouseEvent&) override { repaint(); }
};
}

class ProjectNotesPane::Window final : public juce::DocumentWindow {
public:
    struct Content final : juce::Component, private juce::ScrollBar::Listener,
                           private juce::MenuBarModel, private juce::Timer {
        juce::String documentTitle = TRANS("Project notes");
        NoteSourceEditor editor;
        Preview preview{15.f};
        juce::Label sourceTitle, previewTitle, notice, findCount, documentLabel, statistics;
        juce::TextEditor findText, replacement;
        std::function<void(const juce::File&)> onImageBase;
        juce::TextButton editMode{TRANS("Edit")}, splitMode{TRANS("Split")}, previewMode{TRANS("Preview")},
            lines{TRANS("Lines")}, wrap{TRANS("Wrap")},
            matchCase{"Aa"}, regex{".*"}, previous{TRANS("Previous")}, next{TRANS("Next")},
            replace{TRANS("Replace")}, replaceAll{TRANS("Replace all")};
        NotesIconButton open{NotesIconButton::open, TRANS("Open")}, save{NotesIconButton::save, TRANS("Save")},
            saveAs{NotesIconButton::saveAs, TRANS("Save As...")}, findButton{NotesIconButton::find, TRANS("Find")},
            outline{NotesIconButton::outline, TRANS("Heading outline")}, smaller{NotesIconButton::zoomOut, TRANS("Zoom out")},
            larger{NotesIconButton::zoomIn, TRANS("Zoom in")};

        Content() {
            for (auto* item : std::array<juce::Component*, 24>{&editor, &preview, &sourceTitle, &previewTitle, &notice,
                    &open, &save, &saveAs, &editMode, &splitMode, &previewMode, &findButton, &lines, &wrap, &smaller, &larger,
                    &menu_, &undo_, &redo_, &outline, &documentLabel, &statistics, &divider_, &findCount})
                addAndMakeVisible(*item);
            for (auto* item : std::array<juce::Component*, 8>{&findText, &replacement, &matchCase, &regex,
                    &previous, &next, &replace, &replaceAll}) addChildComponent(*item);
            findText.setTextToShowWhenEmpty(TRANS("Find"), muted);
            replacement.setTextToShowWhenEmpty(TRANS("Replace with"), muted);
            editor.setComponentID("project-notes-source");
            preview.setComponentID("project-notes-expanded-preview");
            open.setComponentID("project-notes-open");
            save.setComponentID("project-notes-save");
            saveAs.setComponentID("project-notes-save-as");
            findText.setComponentID("project-notes-find-text");
            replacement.setComponentID("project-notes-replacement");
            findButton.setComponentID("project-notes-find");
            next.setComponentID("project-notes-find-next");
            replaceAll.setComponentID("project-notes-replace-all");
            for (auto* button : std::array<juce::Button*, 5>{&findButton, &lines, &wrap, &matchCase, &regex})
                button->setClickingTogglesState(true);
            menu_.setComponentID("project-notes-menu");
            statistics.setComponentID("project-notes-statistics");
            outline.setComponentID("project-notes-outline");
            for (auto* button : std::array<juce::Button*, 15>{&open, &save, &saveAs, &undo_, &redo_, &outline,
                    &editMode, &splitMode, &previewMode, &findButton, &lines, &wrap, &smaller, &larger, &replaceAll})
                button->setMouseClickGrabsKeyboardFocus(false);
            undo_.setTooltip(TRANS("Undo")); undo_.setTitle(TRANS("Undo"));
            redo_.setTooltip(TRANS("Redo")); redo_.setTitle(TRANS("Redo"));
            undo_.onClick = [this] { applyCommand(undoEdit); };
            redo_.onClick = [this] { applyCommand(redoEdit); };
            outline.onClick = [this] { showOutline(); };
            divider_.moved = [this](int x) {
                split_ = juce::jlimit(.25, .75, double(x - 12) / juce::jmax(1, getWidth() - 24));
                resized();
            };
            divider_.reset = [this] { split_ = .5; resized(); };
            lines.setToggleState(true, juce::dontSendNotification);
            wrap.setToggleState(true, juce::dontSendNotification);
            matchCase.setTooltip(TRANS("Match case"));
            regex.setTooltip(TRANS("Regular expression"));
            lines.onClick = wrap.onClick = [this] { updateTypography(); };
            smaller.onClick = [this] { fontSize_ = juce::jmax(10.f, fontSize_ - 1.f); updateTypography(); };
            larger.onClick = [this] { fontSize_ = juce::jmin(28.f, fontSize_ + 1.f); updateTypography(); };
            open.onClick = [this] { chooseFile(false); };
            save.onClick = [this] { saveFile(false); };
            saveAs.onClick = [this] { saveFile(true); };
            editMode.onClick = [this] { setMode(0); };
            splitMode.onClick = [this] { setMode(1); };
            previewMode.onClick = [this] { setMode(2); };
            findButton.onClick = [this] { showFind(findButton.getToggleState()); };
            matchCase.onClick = regex.onClick = findText.onTextChange = [this] { refreshFind(); };
            findText.onReturnKey = [this] { findStep(juce::ModifierKeys::getCurrentModifiers().isShiftDown() ? -1 : 1); };
            replacement.onReturnKey = [this] { replaceMatches(false); };
            previous.onClick = [this] { findStep(-1); };
            next.onClick = [this] { findStep(1); };
            replace.onClick = [this] { replaceMatches(false); };
            replaceAll.onClick = [this] { replaceMatches(true); };
            editor.onShortcut = [this](const juce::KeyPress& key) {
                const auto c = juce::CharacterFunctions::toLowerCase(static_cast<juce::juce_wchar>(key.getKeyCode()));
                if (key == juce::KeyPress::escapeKey && findButton.getToggleState()) {
                    showFind(false); editor.grabKeyboardFocus(); return true;
                }
                if (!key.getModifiers().isCommandDown()) return false;
                if (c == 'f' || c == 'h') {
                    showFind(true);
                    if (c == 'h') replacement.grabKeyboardFocus();
                    return true;
                }
                if (c == 'o' && !editor.isReadOnly()) { chooseFile(false); return true; }
                if (c == 's') { saveFile(key.getModifiers().isShiftDown()); return true; }
                return false;
            };
            for (auto* label : {&sourceTitle, &previewTitle, &notice, &findCount, &documentLabel, &statistics}) {
                label->setFont(juce::FontOptions(14.f, juce::Font::bold));
                label->setColour(juce::Label::textColourId, accent);
                label->setInterceptsMouseClicks(false, false);
            }
            statistics.setJustificationType(juce::Justification::centredRight);
            notice.setVisible(false);
            documentLabel.setColour(juce::Label::textColourId, ink);
            statistics.setColour(juce::Label::textColourId, ink);
            sourceTitle.setText(TRANS("Markdown"), juce::dontSendNotification);
            previewTitle.setText(TRANS("Preview"), juce::dontSendNotification);
            for (auto* child : editor.getChildren())
                if (auto* view = dynamic_cast<juce::Viewport*>(child)) {
                    sourceViewport_ = view;
                    sourceScroll_ = &view->getVerticalScrollBar();
                    sourceScroll_->addListener(this);
                    break;
                }
            preview.verticalScroll().addListener(this);
            preview.onNavigate = [this](juce::Point<int> point) {
                const auto revision = ++scrollRestore_;
                restoringTaskScroll_ = true;
                preview.restorePosition(point);
                MessageManager::callAsync([safe = SafePointer<Content>(this), revision, point] {
                    if (!safe || revision != safe->scrollRestore_) return;
                    safe->preview.restorePosition(point);
                    safe->releaseScrollSync(revision);
                });
            };
            updateTypography();
            setMode(1);
            updateStatus();
            startTimerHz(7);
        }
        ~Content() override {
            stopTimer();
            menu_.setModel(nullptr);
            if (sourceScroll_) sourceScroll_->removeListener(this);
            preview.verticalScroll().removeListener(this);
        }

        void refreshFind() {
            if (!findButton.getToggleState()) return;
            bool valid = false;
            const auto matches = matching(valid);
            findCount.setText(valid ? juce::String(matches.size()) + " " + TRANS("matches") : TRANS("Invalid expression"),
                              juce::dontSendNotification);
            previous.setEnabled(!matches.empty());
            next.setEnabled(!matches.empty());
            replace.setEnabled(!editor.isReadOnly() && !matches.empty());
            replaceAll.setEnabled(replace.isEnabled());
        }

        void paint(Graphics& g) override {
            g.fillAll(Colour(0xff202b32));
            if (preview.isVisible()) ostfstudio::console::drawLcd(g, preview.getBounds());
            g.setColour(Colour(0xff152029));
            g.fillRect(getLocalBounds().removeFromBottom(29));
            g.setColour(Colour(0xff475960));
            g.drawHorizontalLine(getHeight() - 29, 0.f, float(getWidth()));
        }

        void resized() override {
            auto area = getLocalBounds().reduced(12);
            menu_.setBounds(area.removeFromTop(25));
            auto bar = area.removeFromTop(35);
            const auto place = [](juce::Rectangle<int>& row, juce::Component& item, int width) {
                item.setBounds(row.removeFromLeft(width).reduced(2, 2));
            };
            for (auto* button : {&open, &save, &saveAs}) place(bar, *button, 34);
            bar.removeFromLeft(6);
            place(bar, undo_, 34); place(bar, redo_, 34);
            bar.removeFromLeft(6);
            place(bar, findButton, 34); place(bar, outline, 34);
            bar.removeFromLeft(6);
            for (auto* button : {&editMode, &splitMode, &previewMode, &lines, &wrap}) place(bar, *button, 69);
            place(bar, smaller, 34); place(bar, larger, 34);
            auto status = getLocalBounds().removeFromBottom(28).reduced(12, 0);
            statistics.setBounds(status.removeFromRight(std::min(465, status.getWidth() * 3 / 5)));
            documentLabel.setBounds(status);
            if (notice.isVisible()) notice.setBounds(area.removeFromBottom(23));
            else notice.setBounds({});
            area.removeFromBottom(25);
            if (findButton.getToggleState()) {
                auto row = area.removeFromTop(29);
                auto operation = row.removeFromRight(310);
                place(operation, matchCase, 34); place(operation, regex, 34);
                place(operation, previous, 72); place(operation, next, 62);
                findCount.setBounds(operation);
                findText.setBounds(row.reduced(2));
                auto replacementRow = area.removeFromTop(29);
                auto buttons = replacementRow.removeFromRight(200);
                place(buttons, replace, 93); place(buttons, replaceAll, 105);
                replacement.setBounds(replacementRow.reduced(2));
            }
            auto left = area;
            auto right = mode_ == 1 ? left.removeFromRight(int(area.getWidth() * (1. - split_))) : area;
            if (mode_ == 1) {
                auto divider = left.removeFromRight(5);
                divider_.setBounds(divider.getUnion(right.removeFromLeft(5)));
            }
            sourceTitle.setBounds(left.removeFromTop(24));
            previewTitle.setBounds(right.removeFromTop(24));
            editor.setBounds(left);
            preview.setBounds(right);
        }

        void noteSourceChanged() {
            lastText_ = editor.getText();
            lineStarts_ = {0};
            words_ = 0;
            bool inWord = false;
            int index = 0;
            for (auto c : lastText_) {
                if (c == '\n') lineStarts_.push_back(index + 1);
                const bool word = !juce::CharacterFunctions::isWhitespace(c);
                if (word && !inWord) ++words_;
                inWord = word;
                ++index;
            }
            updateStatus();
        }

        void retainScrollForTask(const std::function<void()>& change) {
            const auto source = sourceViewport_ ? sourceViewport_->getViewPosition() : juce::Point<int>{};
            const auto destination = preview.position();
            const auto revision = ++scrollRestore_;
            restoringTaskScroll_ = true;
            change();
            if (sourceViewport_) sourceViewport_->setViewPosition(source);
            preview.restorePosition(destination);
            MessageManager::callAsync([safe = SafePointer<Content>(this), source, destination, revision] {
                if (!safe || safe->scrollRestore_ != revision) return;
                if (safe->sourceViewport_) safe->sourceViewport_->setViewPosition(source);
                safe->preview.restorePosition(destination);
                safe->releaseScrollSync(revision);
            });
        }

        void editTableCell(int source, int column) {
            if (editor.isReadOnly()) return;
            const auto snapshot = editor.getText();
            const int end = snapshot.indexOfChar(source, '\n');
            const auto line = end < 0 ? snapshot.substring(source) : snapshot.substring(source, end);
            const auto cells = tableCellRanges(line);
            if (column < 0 || size_t(column) >= cells.size()) return;
            const auto cell = cells[size_t(column)];
            const auto range = juce::Range<int>(source + cell.getStart(), source + cell.getEnd());
            auto* dialog = new juce::AlertWindow(TRANS("Edit table cell"), {}, juce::MessageBoxIconType::NoIcon, this);
            dialog->addTextEditor("cell", line.substring(cell.getStart(), cell.getEnd()).trim().replace("\\|", "|"));
            dialog->addButton(TRANS("Apply"), 1, juce::KeyPress(juce::KeyPress::returnKey));
            dialog->addButton(TRANS("Cancel"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
            dialog->enterModalState(true, juce::ModalCallbackFunction::create(
                [safe = SafePointer<Content>(this), dialog, snapshot, range](int result) {
                    if (!safe || result != 1 || safe->editor.getText() != snapshot) return;
                    const auto cellValue = dialog->getTextEditorContents("cell").replace("|", "\\|");
                    safe->editor.replaceMatches({{range, " " + cellValue + " "}});
                }), true);
        }

    private:
        void releaseScrollSync(unsigned revision) {
            MessageManager::callAsync([safe = SafePointer<Content>(this), revision] {
                if (safe && safe->scrollRestore_ == revision) safe->restoringTaskScroll_ = false;
            });
        }

        enum Command {
            openFile = 1, saveCurrent, saveCopy, undoEdit, redoEdit, cutEdit, copyEdit, pasteEdit, selectText,
            findTextCommand, replaceTextCommand, editOnly, splitView, previewOnly, headingOutline, toggleLines,
            toggleWrap, increaseZoom, decreaseZoom, resetZoom
        };
        juce::StringArray getMenuBarNames() override { return {TRANS("File"), TRANS("Edit"), TRANS("View")}; }
        juce::PopupMenu getMenuForIndex(int index, const juce::String&) override {
            juce::PopupMenu menu;
            const bool writable = !editor.isReadOnly();
            const bool selected = !editor.getHighlightedRegion().isEmpty();
            if (index == 0) {
                menu.addItem(openFile, TRANS("Open") + "...", writable);
                menu.addItem(saveCurrent, TRANS("Save"));
                menu.addItem(saveCopy, TRANS("Save As..."));
            } else if (index == 1) {
                menu.addItem(undoEdit, TRANS("Undo"), writable);
                menu.addItem(redoEdit, TRANS("Redo"), writable);
                menu.addSeparator();
                menu.addItem(cutEdit, TRANS("Cut"), writable && selected);
                menu.addItem(copyEdit, TRANS("Copy"), selected);
                menu.addItem(pasteEdit, TRANS("Paste"), writable);
                menu.addItem(selectText, TRANS("Select all"));
                menu.addSeparator();
                menu.addItem(findTextCommand, TRANS("Find"));
                menu.addItem(replaceTextCommand, TRANS("Replace"), writable);
            } else {
                menu.addItem(editOnly, TRANS("Edit"), true, mode_ == 0);
                menu.addItem(splitView, TRANS("Split"), true, mode_ == 1);
                menu.addItem(previewOnly, TRANS("Preview"), true, mode_ == 2);
                menu.addSeparator();
                menu.addItem(headingOutline, TRANS("Heading outline"));
                menu.addItem(toggleLines, TRANS("Lines"), true, lines.getToggleState());
                menu.addItem(toggleWrap, TRANS("Wrap"), true, wrap.getToggleState());
                menu.addSeparator();
                menu.addItem(increaseZoom, TRANS("Zoom in"));
                menu.addItem(decreaseZoom, TRANS("Zoom out"));
                menu.addItem(resetZoom, TRANS("Reset zoom"));
            }
            return menu;
        }
        void menuItemSelected(int id, int) override { applyCommand(id); }
        void applyCommand(int id) {
            if (id >= undoEdit && id <= selectText && mode_ == 2) setMode(1);
            switch (id) {
                case openFile: chooseFile(false); break;
                case saveCurrent: saveFile(false); break;
                case saveCopy: saveFile(true); break;
                case undoEdit: editor.undo(); break;
                case redoEdit: editor.redo(); break;
                case cutEdit: editor.cut(); break;
                case copyEdit: editor.copy(); break;
                case pasteEdit: editor.paste(); break;
                case selectText: editor.selectAll(); break;
                case findTextCommand: showFind(true); break;
                case replaceTextCommand: showFind(true); replacement.grabKeyboardFocus(); break;
                case editOnly: setMode(0); break;
                case splitView: setMode(1); break;
                case previewOnly: setMode(2); break;
                case headingOutline: showOutline(); break;
                case toggleLines: lines.setToggleState(!lines.getToggleState(), juce::dontSendNotification); updateTypography(); break;
                case toggleWrap: wrap.setToggleState(!wrap.getToggleState(), juce::dontSendNotification); updateTypography(); break;
                case increaseZoom: larger.onClick(); break;
                case decreaseZoom: smaller.onClick(); break;
                case resetZoom: fontSize_ = 15.f; updateTypography(); break;
                default: break;
            }
            if (id >= undoEdit && id <= selectText) editor.grabKeyboardFocus();
            updateStatus();
        }
        void showOutline() {
            juce::PopupMenu menu;
            std::vector<int> offsets;
            for (const auto& block : readBlocks(editor.getText())) {
                if (block.heading == 0) continue;
                offsets.push_back(block.source);
                menu.addItem(int(offsets.size()), juce::String::repeatedString("   ", block.heading - 1) + block.text);
            }
            if (offsets.empty()) menu.addItem(1, TRANS("No headings"), false);
            menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&outline),
                [safe = SafePointer<Content>(this), offsets = std::move(offsets)](int item) {
                    if (!safe || item < 1 || size_t(item) > offsets.size()) return;
                    const auto position = offsets[size_t(item - 1)];
                    if (safe->mode_ != 2) {
                        safe->editor.setCaretPosition(position);
                        safe->editor.scrollEditorToPositionCaret(24, safe->editor.getHeight() / 5);
                        safe->editor.grabKeyboardFocus();
                    }
                    if (safe->mode_ != 0) safe->preview.revealHeading(position);
                    safe->updateStatus();
                });
        }
        void timerCallback() override { if (isShowing()) updateStatus(); }
        void updateStatus() {
            const bool writable = !editor.isReadOnly();
            undo_.setEnabled(writable);
            redo_.setEnabled(writable);
            const auto caret = editor.getCaretPosition();
            const auto row = std::upper_bound(lineStarts_.begin(), lineStarts_.end(), caret);
            const auto column = caret - (row == lineStarts_.begin() ? 0 : *std::prev(row)) + 1;
            const auto stats = TRANS("Ln") + " " + juce::String(row - lineStarts_.begin()) + "  "
                + TRANS("Col") + " " + juce::String(column) + "   |   "
                + juce::String(lineStarts_.size()) + " " + TRANS("lines") + "  "
                + juce::String(lastText_.length()) + " " + TRANS("characters") + "  "
                + juce::String(words_) + " " + TRANS("words") + "   |   "
                + juce::String(juce::roundToInt(fontSize_ * 100.f / 15.f)) + "%";
            statistics.setText(stats, juce::dontSendNotification);
            auto document = file_ == juce::File{} ? documentTitle : file_.getFileName();
            if (file_ != juce::File{} && lastText_ != savedText_) document += " *";
            if (!writable) document += "   |   " + TRANS("Read only");
            documentLabel.setText(document, juce::dontSendNotification);
        }
        void setMode(int mode) {
            mode_ = mode;
            for (auto* control : std::array<juce::Component*, 2>{&editor, &sourceTitle}) control->setVisible(mode != 2);
            for (auto* control : std::array<juce::Component*, 2>{&preview, &previewTitle}) control->setVisible(mode != 0);
            divider_.setVisible(mode == 1);
            int index = 0;
            for (auto* button : {&editMode, &splitMode, &previewMode}) button->setToggleState(mode == index++, juce::dontSendNotification);
            resized();
            repaint();
        }

        void showFind(bool show) {
            if (show && mode_ == 2) setMode(1);
            findButton.setToggleState(show, juce::dontSendNotification);
            for (auto* item : std::array<juce::Component*, 9>{&findText, &replacement, &matchCase, &regex,
                    &previous, &next, &replace, &replaceAll, &findCount}) item->setVisible(show);
            resized();
            if (show) {
                const auto selected = editor.getHighlightedText();
                if (selected.isNotEmpty() && !selected.containsChar('\n')) findText.setText(selected, false);
                findText.grabKeyboardFocus();
                findText.selectAll();
                refreshFind();
            }
        }

        std::vector<NoteSourceEditor::Match> matching(bool& valid) const {
            return NoteSourceEditor::find(editor.getText(), findText.getText(), replacement.getText(),
                                          matchCase.getToggleState(), regex.getToggleState(), valid);
        }

        void findStep(int direction) {
            bool valid = false;
            const auto matches = matching(valid);
            if (matches.empty()) return;
            const auto selected = editor.getHighlightedRegion();
            auto found = matches.front().range;
            if (direction > 0) {
                const auto nextMatch = std::find_if(matches.begin(), matches.end(), [&](const auto& m) {
                    return m.range != selected && m.range.getStart() >= selected.getEnd();
                });
                if (nextMatch != matches.end()) found = nextMatch->range;
            } else {
                found = matches.back().range;
                const auto prevMatch = std::find_if(matches.rbegin(), matches.rend(), [&](const auto& m) {
                    return m.range != selected && m.range.getEnd() <= selected.getStart();
                });
                if (prevMatch != matches.rend()) found = prevMatch->range;
            }
            editor.setHighlightedRegion(found);
            editor.scrollEditorToPositionCaret(24, editor.getHeight() / 3);
        }

        void replaceMatches(bool all) {
            bool valid = false;
            const auto matches = matching(valid);
            if (all) editor.replaceMatches(matches);
            else {
                const auto selected = editor.getHighlightedRegion();
                const auto item = std::find_if(matches.begin(), matches.end(), [&](const auto& m) { return m.range == selected; });
                if (item != matches.end()) editor.replaceMatches({*item});
                findStep(1);
            }
            refreshFind();
        }

        void updateTypography() {
            editor.setPresentation(lines.getToggleState(), wrap.getToggleState(), fontSize_);
            preview.zoom(fontSize_);
        }

        void scrollBarMoved(juce::ScrollBar* bar, double start) override {
            if (syncing_ || restoringTaskScroll_ || mode_ != 1 || !sourceScroll_) return;
            editor.repaint();
            auto& other = bar == sourceScroll_ ? preview.verticalScroll() : *sourceScroll_;
            const auto distance = [](const auto& scroll) {
                return juce::jmax(0.0, scroll.getRangeLimit().getLength() - scroll.getCurrentRange().getLength());
            };
            const auto available = distance(*bar);
            if (available == 0) return;
            const juce::ScopedValueSetter<bool> guard(syncing_, true);
            other.setCurrentRangeStart(other.getMinimumRangeLimit() + distance(other) *
                juce::jlimit(0.0, 1.0, (start - bar->getMinimumRangeLimit()) / available), juce::sendNotificationSync);
        }

        void report(const juce::String& text) {
            notice.setText(text, juce::dontSendNotification);
            notice.setVisible(text.isNotEmpty());
            resized();
            updateStatus();
        }

        void chooseFile(bool writing) {
            if (chooser_ || (!writing && editor.isReadOnly())) return;
            auto start = file_;
            if (start == juce::File{}) {
                start = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
                if (writing) start = start.getChildFile("Project notes.md");
            }
            chooser_ = std::make_unique<juce::FileChooser>(writing ? TRANS("Save notes as...") : TRANS("Open Markdown or text"),
                start, "*.md;*.markdown;*.txt");
            using Browser = juce::FileBrowserComponent;
            const auto flags = Browser::canSelectFiles | (writing ? Browser::saveMode | Browser::warnAboutOverwriting : Browser::openMode);
            chooser_->launchAsync(flags, [safe = SafePointer<Content>(this), writing](const auto& dialog) {
                const auto selected = dialog.getResult();
                juce::MessageManager::callAsync([safe, writing, selected] {
                    if (!safe) return;
                    safe->chooser_.reset();
                    if (selected == juce::File{}) return;
                    if (writing) safe->writeFile(selected.getFileExtension().isEmpty() ? selected.withFileExtension("md") : selected);
                    else safe->readFile(selected);
                });
            });
        }

        void saveFile(bool newName) {
            if (newName || file_ == juce::File{}) chooseFile(true);
            else if (file_.getLastModificationTime() != fileTime_) {
                report(TRANS("This file changed on disk. Choose Save As to keep both versions."));
                chooseFile(true);
            } else writeFile(file_);
        }

        void readFile(const juce::File& file) {
            using namespace ostfstudio::note_file;
            juce::String text;
            switch (read(file, text)) {
                case ReadResult::unreadable:
                    report(TRANS("Could not open notes.") + " " + file.getFileName());
                    return;
                case ReadResult::encoding:
                    report(TRANS("Choose a UTF-8 or UTF-16 text file."));
                    return;
                case ReadResult::ok: break;
            }
            file_ = file;
            const auto folder = file_.getParentDirectory();
            preview.setImageBase(folder);
            if (onImageBase) onImageBase(folder);
            fileTime_ = file_.getLastModificationTime();
            savedText_ = editorText(text);
            editor.replaceMatches({{{0, editor.getTotalNumChars()}, savedText_}});
            editor.setCaretPosition(0);
            report(TRANS("Opened") + " " + file_.getFileName());
        }

        void writeFile(const juce::File& file) {
            const auto text = editor.getText();
            if (!ostfstudio::note_file::write(file, text)) {
                report(TRANS("Could not save notes.") + " " + file.getFileName());
                return;
            }
            file_ = file;
            fileTime_ = file_.getLastModificationTime();
            savedText_ = text;
            report(TRANS("Saved") + " " + file_.getFileName());
        }

        float fontSize_ = 15.f;
        double split_ = .5;
        juce::MenuBarComponent menu_{this};
        ViewButton undo_{ViewButton::Icon::undo}, redo_{ViewButton::Icon::redo};
        NotesDivider divider_;
        juce::String lastText_, savedText_;
        std::vector<int> lineStarts_{0};
        int words_ = 0;
        int mode_ = 1;
        bool syncing_ = false;
        bool restoringTaskScroll_ = false;
        unsigned scrollRestore_ = 0;
        juce::Viewport* sourceViewport_ = nullptr;
        juce::ScrollBar* sourceScroll_ = nullptr;
        juce::File file_;
        juce::Time fileTime_;
        std::unique_ptr<juce::FileChooser> chooser_;
    };

    explicit Window(const juce::String& title) : DocumentWindow(title, Colour(0xff202b32), closeButton | maximiseButton, false) {
        setUsingNativeTitleBar(true);
        setContentNonOwned(&content, false);
        setResizable(true, false);
        constexpr int unbounded = std::numeric_limits<int>::max() / 2;
        setResizeLimits(720, 330, unbounded, unbounded);
        centreWithSize(880, 560);
    }
    ~Window() override { clearContentComponent(); }
    void closeButtonPressed() override { setVisible(false); }
    Content content;
};

ProjectNotesPane::ProjectNotesPane(juce::String title, juce::String placeholder) : open_(std::make_unique<OpenButton>()),
    preview_(std::make_unique<Preview>(14.f, placeholder.isEmpty() ? TRANS("Write arrangement or recording notes here...") : placeholder)) {
    setMemoHeading(title.isEmpty() ? TRANS("Project notes") : title);
    heading_.setText(getTitle(), juce::dontSendNotification);
    heading_.setFont(juce::FontOptions(14.f, juce::Font::bold));
    heading_.setColour(juce::Label::textColourId, accent);
    heading_.setInterceptsMouseClicks(false, false);
    addAndMakeVisible(heading_);
    addAndMakeVisible(*open_);
    addAndMakeVisible(*preview_);
    preview_->setComponentID("project-notes-compact-preview");
    open_->onClick = [this] { openEditor(); };
    preview_->onToggle = [this](int marker, bool checked) { toggleTask(marker, checked); };
    updateViews();
}

ProjectNotesPane::~ProjectNotesPane() = default;

void ProjectNotesPane::setToolButton(juce::Button& button) {
    tool_ = &button;
    addAndMakeVisible(button);
    resized();
}

void ProjectNotesPane::setMemoHeading(const juce::String& title) {
    if (title == getTitle()) return;
    setTitle(title);
    heading_.setText(title, juce::dontSendNotification);
    open_->setTitle(TRANS("Open notes editor") + " / " + title);
    open_->setTooltip(open_->getTitle());
    if (window_) {
        window_->setName(title);
        window_->content.documentTitle = title;
    }
}

void ProjectNotesPane::loadDocument(const juce::String& text, bool editable) {
    window_.reset();
    markdown_ = text;
    open_->setToggleState(text.trim().isNotEmpty(), juce::dontSendNotification);
    editable_ = editable;
    preview_->setImageBase({});
    preview_->display(markdown_, editable_, true);
}

void ProjectNotesPane::setMarkdown(const juce::String& text) {
    applyMarkdown(text, true);
}

void ProjectNotesPane::applyMarkdown(const juce::String& text, bool refreshNow) {
    if (!editable_ || text == markdown_) return;
    markdown_ = text;
    open_->setToggleState(text.trim().isNotEmpty(), juce::dontSendNotification);
    if (refreshNow) updateViews();
    else {
        // A checkbox may still be dispatching its click notification.
        MessageManager::callAsync([safe = SafePointer<ProjectNotesPane>(this)] {
            if (!safe) return;
            if (safe->window_) {
                const auto source = safe->window_->content.editor.getText();
                if (source != editorText(safe->markdown_)) {
                    safe->setMarkdown(source);
                    return;
                }
            }
            safe->updateViews();
        });
    }
    if (onChange) onChange(markdown_);
}

void ProjectNotesPane::updateViews() {
    preview_->display(markdown_, editable_);
    if (!window_) return;
    auto& content = window_->content;
    const auto source = editorText(markdown_);
    if (content.editor.getText() != source) content.editor.setText(source, false);
    content.noteSourceChanged();
    content.preview.display(markdown_, editable_);
    content.refreshFind();
}

void ProjectNotesPane::toggleTask(int marker, bool checked) {
    if (!editable_ || marker < 0 || marker >= markdown_.length()) return;
    const auto value = checked ? "x" : " ";
    const auto updated = markdown_.replaceSection(marker, 1, value);
    if (window_) {
        auto& editor = window_->content.editor;
        const auto text = editor.getText();
        const auto normalized = editorText(markdown_);
        if (text != markdown_ && text != normalized) {
            // A newer source edit can still be queued when a preview click arrives.
            applyMarkdown(text, false);
            return;
        }
        const int editorMarker = text == markdown_ ? marker : editorText(markdown_.substring(0, marker)).length();
        // Replace a single character in the editor so checkbox edits participate in its Undo.
        window_->content.retainScrollForTask([&] {
            editor.replaceCharacterUndoably(editorMarker, value);
            applyMarkdown(updated, false);
        });
        return;
    }
    applyMarkdown(updated, false);
}

void ProjectNotesPane::openEditor() {
    if (!window_) {
        window_ = std::make_unique<Window>(getTitle());
        auto& content = window_->content;
        content.documentTitle = getTitle();
        content.editor.setReadOnly(!editable_);
        content.open.setEnabled(editable_);
        content.preview.setImageBase(preview_->imageBase());
        content.onImageBase = [this](const juce::File& folder) {
            preview_->setImageBase(folder);
            preview_->display(markdown_, editable_);
            if (window_) window_->content.preview.display(markdown_, editable_);
        };
        content.editor.onTextChange = [this] {
            if (!window_) return;
            const auto source = window_->content.editor.getText();
            if (source != editorText(markdown_)) setMarkdown(source);
            else window_->content.noteSourceChanged();
        };
        content.preview.onToggle = [this](int marker, bool checked) { toggleTask(marker, checked); };
        content.preview.onEditTableCell = [this](int marker, int column) {
            if (window_) window_->content.editTableCell(editorText(markdown_.substring(0, marker)).length(), column);
        };
        updateViews();
        window_->setAssociatedComponent(this);
        window_->addToDesktop();
    }
    window_->setVisible(true);
    window_->toFront(true);
    window_->content.editor.grabKeyboardFocus();
}

juce::Button& ProjectNotesPane::openButton() const {
    return *open_;
}

void ProjectNotesPane::useInspectorLayout() {
    inspector_ = true;
    heading_.setVisible(false);
    open_->setComponentID("open-inspector-notes");
    preview_->setComponentID("inspector-notes-preview");
    resized();
}

void ProjectNotesPane::paint(Graphics& g) {
    const auto lcd = getLocalBounds();
    if (!lcd.isEmpty()) ostfstudio::console::drawLcd(g, lcd);
}

void ProjectNotesPane::resized() {
    if (inspector_) {
        auto area = getLocalBounds();
        preview_->setVisible(!area.isEmpty());
        preview_->setBounds(area.reduced(5,3));
        return;
    }
    auto area = getLocalBounds().reduced(9, 4);
    auto header = area.removeFromTop(22);
    if (tool_) tool_->setBounds(header.removeFromRight(26));
    if (open_->getParentComponent()==this) open_->setBounds(header.removeFromRight(27));
    heading_.setBounds(header);
    preview_->setBounds(area.reduced(1, 0));
}
