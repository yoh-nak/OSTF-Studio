#include "ui/ProjectNotes.h"
#include "ui/NoteSourceEditor.h"
#include "ui/NoteTextFile.h"
#include <array>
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
    juce::String link, image;
    juce::StringArray cells;
};

std::vector<Block> readBlocks(const String& markdown) {
    std::vector<Block> blocks;
    juce_wchar fence = 0;
    int fenceLength = 0;
    int position = 0;
    auto cursor = markdown.getCharPointer();
    while (!cursor.isEmpty()) {
        const auto lineStart = cursor;
        const int offset = position;
        while (!cursor.isEmpty() && *cursor != '\n') { ++cursor; ++position; }
        auto line = String(lineStart, cursor);
        if (line.endsWithChar('\r')) line = line.dropLastCharacters(1);
        if (!cursor.isEmpty()) { ++cursor; ++position; }

        const auto trimmed = line.trimStart();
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
            const bool image = value.startsWith("![");
            if (image || value.startsWithChar('[')) {
                const int labelEnd = value.indexOf("](");
                if (labelEnd > 0 && value.endsWithChar(')')) {
                    const auto target = value.substring(labelEnd + 2, value.length() - 1).trim();
                    if (image) block.image = target;
                    else if (target.startsWithIgnoreCase("https://") || target.startsWithIgnoreCase("http://"))
                        block.link = target;
                    if (block.image.isNotEmpty() || block.link.isNotEmpty())
                        block.text = value.substring(image ? 2 : 1, labelEnd);
                }
            }
        }
        blocks.push_back(std::move(block));
    }
    const auto cells = [](juce::String line) {
        line = line.trim();
        if (line.startsWithChar('|')) line = line.substring(1);
        if (line.endsWithChar('|')) line = line.dropLastCharacters(1);
        auto result = juce::StringArray::fromTokens(line, "|", {});
        result.trim();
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

AttributedString formatBlock(const Block& block, float fontSize) {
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
        if (c == '\\' && i + 1 < text.length() && String("*_`[]\\").containsChar(text[i + 1])) {
            result.append(text.substring(plain, i) + text.substring(i + 1, i + 2), base, colour);
            i += 2;
            plain = i;
            continue;
        }
        if (c == '[') {
            const int endLabel = text.indexOf(i + 1, "](");
            const int close = endLabel >= 0 ? text.indexOfChar(endLabel + 2, ')') : -1;
            if (close >= 0) {
                result.append(text.substring(plain, i), base, colour);
                result.append(text.substring(i + 1, endLabel), base.withStyle(Font::underlined), accent);
                plain = i = close + 1;
                continue;
            }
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
    explicit Preview(float size) : fontSize_(size) {
        setTitle(TRANS("Markdown preview"));
        addAndMakeVisible(scroll_);
        scroll_.setViewedComponent(&page_, false);
        scroll_.setScrollBarsShown(true, false);
        scroll_.setScrollBarThickness(9);
    }

    std::function<void(int, bool)> onToggle;
    juce::ScrollBar& verticalScroll() { return scroll_.getVerticalScrollBar(); }
    void setImageBase(const juce::File& folder) { imageBase_ = folder; }
    juce::File imageBase() const { return imageBase_; }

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
        rows_.clear();
        if (text.trim().isEmpty()) {
            Block hint;
            hint.text = TRANS("Write arrangement or recording notes here...");
            rows_.push_back({std::move(hint)});
            placeholder_ = true;
        } else {
            placeholder_ = false;
            int hidingLevel = 0;
            for (auto& block : readBlocks(text)) {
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
                if (row.block.link.isNotEmpty()) {
                    auto link = std::make_unique<juce::HyperlinkButton>(row.block.text, juce::URL(row.block.link));
                    link->setTooltip(row.block.link);
                    page_.addAndMakeVisible(*link);
                    row.decoration = std::move(link);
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
        if (reset) scroll_.setViewPosition(0, 0);
    }

    void resized() override {
        scroll_.setBounds(getLocalBounds());
        layoutPage();
    }

private:
    struct Row {
        Block block;
        std::unique_ptr<juce::ToggleButton> button;
        juce::TextLayout layout;
        std::vector<juce::TextLayout> table;
        std::unique_ptr<juce::Component> decoration;
        juce::Image image;
        juce::Rectangle<int> bounds;
    };

    struct Page final : juce::Component {
        explicit Page(Preview& owner) : owner_(owner) {}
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
                if (row.block.link.isNotEmpty()) continue;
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
    bool placeholder_ = false, editable_ = false;
    juce::File imageBase_;
    juce::String text_;
    std::set<int> folded_;

    void layoutPage() {
        const int width = getWidth() - scroll_.getScrollBarThickness();
        if (width < 45) return;
        int y = 6;
        for (auto& row : rows_) {
            const int x = 8 + row.block.indent + (row.button ? 22 : row.block.heading ? 18 : row.block.quote ? 10 : 0);
            const int available = juce::jmax(10, width - x - 8);
            row.layout.createLayout(formatBlock(row.block, fontSize_), float(available));
            int height = juce::jmax(int(fontSize_ + 3), int(std::ceil(row.layout.getHeight())));
            row.table.clear();
            if (!row.block.cells.isEmpty()) {
                const int column = available / row.block.cells.size();
                for (const auto& value : row.block.cells) {
                    Block cell;
                    cell.text = value;
                    juce::TextLayout layout;
                    layout.createLayout(formatBlock(cell, fontSize_), float(juce::jmax(6, column - 8)));
                    height = juce::jmax(height, int(std::ceil(layout.getHeight())) + 4);
                    row.table.push_back(std::move(layout));
                }
            }
            if (row.image.isValid())
                height = juce::jmax(1, juce::jmin(220, juce::jmin(row.image.getHeight(),
                    juce::roundToInt(double(available) * row.image.getHeight() / row.image.getWidth()))));
            if (row.button) row.button->setBounds(x - 22, y - 2, 22, 22);
            row.bounds = {x, y, available, height};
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
        const auto icon = frame.withSizeKeepingCentre(13.f, 13.f);
        g.setColour(accent);
        g.drawRoundedRectangle(icon.reduced(1.5f, 0.f), 1.5f, 1.1f);
        for (const float dy : {4.f, 7.f, 10.f})
            g.drawHorizontalLine(int(icon.getY() + dy), icon.getX() + 4.f, icon.getRight() - (dy == 10.f ? 6.f : 4.f));
    }
};

class ProjectNotesPane::Window final : public juce::DocumentWindow {
public:
    struct Content final : juce::Component, private juce::ScrollBar::Listener {
        NoteSourceEditor editor;
        Preview preview{15.f};
        juce::Label sourceTitle, previewTitle, notice, findCount;
        juce::TextEditor findText, replacement;
        std::function<void(const juce::File&)> onImageBase;
        juce::TextButton open{TRANS("Open")}, save{TRANS("Save")}, saveAs{TRANS("Save As...")},
            editMode{TRANS("Edit")}, splitMode{TRANS("Split")}, previewMode{TRANS("Preview")},
            findButton{TRANS("Find")}, lines{TRANS("Lines")}, wrap{TRANS("Wrap")}, smaller{"A-"}, larger{"A+"},
            matchCase{"Aa"}, regex{".*"}, previous{TRANS("Previous")}, next{TRANS("Next")},
            replace{TRANS("Replace")}, replaceAll{TRANS("Replace all")};

        Content() {
            for (auto* item : std::array<juce::Component*, 17>{&editor, &preview, &sourceTitle, &previewTitle, &notice,
                    &open, &save, &saveAs, &editMode, &splitMode, &previewMode, &findButton, &lines, &wrap, &smaller, &larger,
                    &findCount})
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
            for (auto* button : {&findButton, &lines, &wrap, &matchCase, &regex}) button->setClickingTogglesState(true);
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
            for (auto* label : {&sourceTitle, &previewTitle, &notice, &findCount}) {
                label->setFont(juce::FontOptions(14.f, juce::Font::bold));
                label->setColour(juce::Label::textColourId, accent);
                label->setInterceptsMouseClicks(false, false);
            }
            sourceTitle.setText(TRANS("Markdown"), juce::dontSendNotification);
            previewTitle.setText(TRANS("Preview"), juce::dontSendNotification);
            for (auto* child : editor.getChildren())
                if (auto* view = dynamic_cast<juce::Viewport*>(child)) {
                    sourceScroll_ = &view->getVerticalScrollBar();
                    sourceScroll_->addListener(this);
                    break;
                }
            preview.verticalScroll().addListener(this);
            updateTypography();
            setMode(1);
        }
        ~Content() override {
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
        }

        void resized() override {
            auto area = getLocalBounds().reduced(12);
            auto bar = area.removeFromTop(29);
            const auto place = [](juce::Rectangle<int>& row, juce::Component& item, int width) {
                item.setBounds(row.removeFromLeft(width).reduced(2, 2));
            };
            for (auto* button : {&open, &save}) place(bar, *button, 75);
            place(bar, saveAs, 132);
            bar.removeFromLeft(10);
            for (auto* button : {&editMode, &splitMode, &previewMode, &findButton, &lines, &wrap}) place(bar, *button, 66);
            place(bar, smaller, 45); place(bar, larger, 45);
            notice.setBounds(area.removeFromBottom(22));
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
            auto right = mode_ == 1 ? left.removeFromRight(area.getWidth() / 2) : area;
            if (mode_ == 1) { left.removeFromRight(6); right.removeFromLeft(6); }
            sourceTitle.setBounds(left.removeFromTop(24));
            previewTitle.setBounds(right.removeFromTop(24));
            editor.setBounds(left);
            preview.setBounds(right);
        }

    private:
        void setMode(int mode) {
            mode_ = mode;
            for (auto* control : std::array<juce::Component*, 2>{&editor, &sourceTitle}) control->setVisible(mode != 2);
            for (auto* control : std::array<juce::Component*, 2>{&preview, &previewTitle}) control->setVisible(mode != 0);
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
            if (syncing_ || mode_ != 1 || !sourceScroll_) return;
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

        void report(const juce::String& text) { notice.setText(text, juce::dontSendNotification); }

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
            editor.replaceMatches({{{0, editor.getTotalNumChars()}, editorText(text)}});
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
            report(TRANS("Saved") + " " + file_.getFileName());
        }

        float fontSize_ = 15.f;
        int mode_ = 1;
        bool syncing_ = false;
        juce::ScrollBar* sourceScroll_ = nullptr;
        juce::File file_;
        juce::Time fileTime_;
        std::unique_ptr<juce::FileChooser> chooser_;
    };

    Window() : DocumentWindow(TRANS("Project notes"), Colour(0xff202b32), closeButton, false) {
        setUsingNativeTitleBar(true);
        setContentNonOwned(&content, false);
        setResizable(true, false);
        setResizeLimits(820, 330, 1800, 1350);
        centreWithSize(880, 560);
    }
    ~Window() override { clearContentComponent(); }
    void closeButtonPressed() override { setVisible(false); }
    Content content;
};

ProjectNotesPane::ProjectNotesPane() : open_(std::make_unique<OpenButton>()), preview_(std::make_unique<Preview>(14.f)) {
    setTitle(TRANS("Project notes"));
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

void ProjectNotesPane::loadDocument(const juce::String& text, bool editable) {
    window_.reset();
    markdown_ = text;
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
        editor.replaceCharacterUndoably(editorMarker, value);
    }
    applyMarkdown(updated, false);
}

void ProjectNotesPane::openEditor() {
    if (!window_) {
        window_ = std::make_unique<Window>();
        auto& content = window_->content;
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
        };
        content.preview.onToggle = [this](int marker, bool checked) { toggleTask(marker, checked); };
        updateViews();
        window_->setAssociatedComponent(this);
        window_->addToDesktop();
    }
    window_->setVisible(true);
    window_->toFront(true);
    window_->content.editor.grabKeyboardFocus();
}

void ProjectNotesPane::paint(Graphics& g) {
    ostfstudio::console::drawLcd(g, getLocalBounds());
}

void ProjectNotesPane::resized() {
    auto area = getLocalBounds().reduced(9, 4);
    auto header = area.removeFromTop(22);
    if (tool_) tool_->setBounds(header.removeFromRight(26));
    open_->setBounds(header.removeFromRight(27));
    heading_.setBounds(header);
    preview_->setBounds(area.reduced(1, 0));
}
