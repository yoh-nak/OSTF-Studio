#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

// The caller supplies only plug-ins compatible with the destination.
class PluginPicker final : public juce::Component, private juce::ListBoxModel {
public:
    using Type = juce::PluginDescription;
    using Choice = std::function<void(const Type&)>;

    static void show(juce::Component& anchor, const juce::String& title, juce::Array<Type> types, Choice choose) {
        auto* picker = new PluginPicker(title, std::move(types), std::move(choose));
        juce::DialogWindow::LaunchOptions options;
        options.dialogTitle = title;
        options.dialogBackgroundColour = juce::Colour(0xff1c2429);
        options.content.setOwned(picker);
        options.componentToCentreAround = anchor.getTopLevelComponent();
        options.escapeKeyTriggersCloseButton = true;
        options.useNativeTitleBar = true;
        options.resizable = false;
        options.launchAsync();
        picker->search_.grabKeyboardFocus();
    }

    PluginPicker(const juce::String& title, juce::Array<Type> types, Choice choose)
        : types_(std::move(types)), choose_(std::move(choose)), add_(title) {
        juce::StringArray makers, categories;
        for (const auto& type : types_) {
            makers.addIfNotAlreadyThere(maker(type), true);
            for (const auto& tag : tags(type)) categories.addIfNotAlreadyThere(tag, true);
        }
        auto populate = [this](juce::ComboBox& box, juce::StringArray& items, const juce::String& all) {
            items.sort(true);
            box.setTitle(all);
            box.addItem(all, 1);
            box.addItemList(items, 2);
            box.setSelectedId(1, juce::dontSendNotification);
            box.onChange = [this] { filter(); };
        };
        populate(maker_, makers, TRANS("All manufacturers"));
        populate(category_, categories, TRANS("All categories"));
        for (auto* c : std::array<juce::Component*,8>{&search_, &maker_, &category_, &clear_, &list_, &count_, &cancel_, &add_})
            addAndMakeVisible(c);
        search_.setTitle(TRANS("Search plug-ins"));
        search_.setTextToShowWhenEmpty(TRANS("Search by name, manufacturer or category"), juce::Colours::lightgrey);
        search_.onTextChange = [this] { filter(); };
        search_.onReturnKey = [this] { accept(list_.getSelectedRow()); };
        search_.onEscapeKey = [this] { close(); };
        clear_.onClick = [this] {
            maker_.setSelectedId(1, juce::dontSendNotification);
            category_.setSelectedId(1, juce::dontSendNotification);
            search_.setText({}, false);
            filter();
            search_.grabKeyboardFocus();
        };
        list_.setRowHeight(42);
        list_.setColour(juce::ListBox::backgroundColourId, juce::Colour(0xff131a1e));
        add_.onClick = [this] { accept(list_.getSelectedRow()); };
        cancel_.onClick = [this] { close(); };
        setSize(530, 480);
        filter();
    }

    void resized() override {
        auto area = getLocalBounds().reduced(12);
        auto top = area.removeFromTop(32);
        clear_.setBounds(top.removeFromRight(110).reduced(2));
        search_.setBounds(top.reduced(2));
        auto filters = area.removeFromTop(34);
        maker_.setBounds(filters.removeFromLeft(280).reduced(2));
        category_.setBounds(filters.reduced(2));
        auto bottom = area.removeFromBottom(36);
        add_.setBounds(bottom.removeFromRight(145).reduced(2));
        cancel_.setBounds(bottom.removeFromRight(100).reduced(2));
        count_.setBounds(bottom);
        list_.setBounds(area.reduced(2,5));
    }

    static bool matches(const Type& type, const juce::String& manufacturer,
                        const juce::String& category, const juce::StringArray& words) {
        if (manufacturer.isNotEmpty() && !maker(type).equalsIgnoreCase(manufacturer)) return false;
        if (category.isNotEmpty() && !tags(type).contains(category, true)) return false;
        const auto text = type.name + " " + maker(type) + " " + type.category;
        for (const auto& word : words)
            if (word.isNotEmpty() && !text.containsIgnoreCase(word)) return false;
        return true;
    }

private:
    static juce::String maker(const Type& type) {
        return type.manufacturerName.isEmpty() ? TRANS("Unknown manufacturer") : type.manufacturerName;
    }
    static juce::StringArray tags(const Type& type) {
        auto items = juce::StringArray::fromTokens(type.category, "|,;", {});
        items.trim();
        items.removeEmptyStrings();
        return items;
    }
    void filter() {
        const auto words = juce::StringArray::fromTokens(search_.getText(), " \t　", {});
        const auto vendor = maker_.getSelectedId() > 1 ? maker_.getText() : juce::String{};
        const auto tag = category_.getSelectedId() > 1 ? category_.getText() : juce::String{};
        results_.clear();
        for (int i = 0; i < types_.size(); ++i)
            if (matches(types_.getReference(i), vendor, tag, words)) results_.push_back(i);
        std::stable_sort(results_.begin(), results_.end(), [this](int a, int b) {
            return types_.getReference(a).name.compareNatural(types_.getReference(b).name) < 0;
        });
        list_.deselectAllRows();
        list_.updateContent();
        if (!results_.empty()) list_.selectRow(0);
        list_.repaint();
        add_.setEnabled(!results_.empty());
        count_.setText(types_.isEmpty() ? TRANS("Scan VST3 in the plug-in browser")
            : results_.empty() ? TRANS("No matching plug-ins")
            : juce::String(getNumRows()) + " / " + juce::String(types_.size()), juce::dontSendNotification);
    }
    int getNumRows() override { return int(results_.size()); }
    void paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool selected) override {
        if (!juce::isPositiveAndBelow(row, getNumRows())) return;
        const auto& type = types_.getReference(results_[size_t(row)]);
        if (selected) g.fillAll(juce::Colour(0xff205f5b));
        g.setColour(juce::Colours::white);
        g.setFont(15.f);
        g.drawText(type.name, 10, 1, w-20, 21, juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xffb8ced4));
        g.setFont(12.f);
        g.drawText(maker(type) + "    " + type.category, 10, 22, w-20, h-24, juce::Justification::centredLeft);
    }
    void listBoxItemDoubleClicked(int row, const juce::MouseEvent&) override { accept(row); }
    void returnKeyPressed(int row) override { accept(row); }
    void close() {
        if (auto* window = findParentComponentOfClass<juce::DialogWindow>()) window->exitModalState(0);
    }
    void accept(int row) {
        if (!juce::isPositiveAndBelow(row, getNumRows()) || !choose_) return;
        auto chosen = types_.getReference(results_[size_t(row)]);
        auto callback = std::move(choose_);
        close();
        callback(chosen);
    }
    juce::Array<Type> types_;
    Choice choose_;
    std::vector<int> results_;
    juce::TextEditor search_;
    juce::ComboBox maker_, category_;
    juce::TextButton clear_{TRANS("Clear filters")}, cancel_{TRANS("Cancel")}, add_;
    juce::Label count_;
    juce::ListBox list_{TRANS("Search plug-ins"), this};
};
