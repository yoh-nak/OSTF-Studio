#pragma once
#include "ui/ConsoleDisplay.h"

class ProjectNotesPane final : public juce::Component {
public:
    explicit ProjectNotesPane(juce::String title = {}, juce::String placeholder = {});
    ~ProjectNotesPane() override;

    void loadDocument(const juce::String& markdown, bool editable);
    void setMarkdown(const juce::String&);
    const juce::String& markdown() const { return markdown_; }
    void setToolButton(juce::Button&);
    juce::Button& openButton() const;
    void useInspectorLayout();
    void openEditor();
    void setMemoHeading(const juce::String&);
    static void drawMemoIcon(juce::Graphics&, juce::Rectangle<float>, bool filled);
    void paint(juce::Graphics& g) override;
    void resized() override;

    std::function<void(const juce::String&)> onChange;

private:
    class Preview;
    class Window;
    class OpenButton;
    void applyMarkdown(const juce::String&, bool refreshNow);
    void updateViews();
    void toggleTask(int marker, bool checked);

    juce::String markdown_;
    bool editable_ = false;
    bool inspector_ = false;
    juce::Label heading_;
    juce::Component::SafePointer<juce::Button> tool_;
    std::unique_ptr<OpenButton> open_;
    std::unique_ptr<Preview> preview_;
    std::unique_ptr<Window> window_;
};
