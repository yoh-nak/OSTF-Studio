#include "ui/ProjectNotes.h"
#include "ui/LaneMemo.h"
#include <array>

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
        blocks.push_back(std::move(block));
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

    void display(const juce::String& text, bool editable, bool reset = false) {
        rows_.clear();
        if (text.trim().isEmpty()) {
            Block hint;
            hint.text = TRANS("Write arrangement or recording notes here...");
            rows_.push_back({std::move(hint)});
            placeholder_ = true;
        } else {
            placeholder_ = false;
            for (auto& block : readBlocks(text)) {
                Row row{std::move(block)};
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
        juce::Rectangle<int> bounds;
    };

    struct Page final : juce::Component {
        explicit Page(Preview& owner) : owner_(owner) {}
        void paint(juce::Graphics& g) override {
            const auto clip = g.getClipBounds();
            for (const auto& row : owner_.rows_) {
                if (!clip.intersects(row.bounds)) continue;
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
    const float fontSize_;
    bool placeholder_ = false;

    void layoutPage() {
        const int width = getWidth() - scroll_.getScrollBarThickness();
        if (width < 45) return;
        int y = 6;
        for (auto& row : rows_) {
            const int x = 8 + row.block.indent + (row.button ? 22 : row.block.quote ? 10 : 0);
            const int available = juce::jmax(10, width - x - 8);
            row.layout.createLayout(formatBlock(row.block, fontSize_), float(available));
            const int height = juce::jmax(int(fontSize_ + 3), int(std::ceil(row.layout.getHeight())));
            if (row.button) row.button->setBounds(x - 22, y - 2, 22, 22);
            row.bounds = {x, y, available, height};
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
    struct Content final : juce::Component {
        LaneMemoEditor editor{TRANS("Markdown"), TRANS("Write arrangement or recording notes here...")};
        Preview preview{15.f};
        juce::Label sourceTitle, previewTitle;

        Content() {
            for (auto* component : std::array<juce::Component*, 4>{&editor, &preview, &sourceTitle, &previewTitle})
                addAndMakeVisible(*component);
            editor.setComponentID("project-notes-source");
            preview.setComponentID("project-notes-expanded-preview");
            editor.setFont(juce::FontOptions(15.f));
            sourceTitle.setText(TRANS("Markdown"), juce::dontSendNotification);
            previewTitle.setText(TRANS("Preview"), juce::dontSendNotification);
            for (auto* label : {&sourceTitle, &previewTitle}) {
                label->setFont(juce::FontOptions(15.f, juce::Font::bold));
                label->setColour(juce::Label::textColourId, accent);
            }
        }

        void paint(Graphics& g) override {
            g.fillAll(Colour(0xff202b32));
            ostfstudio::console::drawLcd(g, preview.getBounds());
        }

        void resized() override {
            auto left = getLocalBounds().reduced(12);
            auto right = left.removeFromRight(left.getWidth() / 2);
            left.removeFromRight(6);
            right.removeFromLeft(6);
            sourceTitle.setBounds(left.removeFromTop(24));
            previewTitle.setBounds(right.removeFromTop(24));
            editor.setBounds(left);
            preview.setBounds(right);
        }
    };

    Window() : DocumentWindow(TRANS("Project notes"), Colour(0xff202b32), closeButton, false) {
        setUsingNativeTitleBar(true);
        setContentNonOwned(&content, false);
        setResizable(true, false);
        setResizeLimits(540, 290, 1800, 1350);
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
