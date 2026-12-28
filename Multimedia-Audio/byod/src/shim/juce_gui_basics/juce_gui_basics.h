// In place of JUCE's windows and controls. The sound of BYOD names these types, for
// menus and for the pedal that a file dialog belongs to, but nothing here is ever shown:
// the window is ../../BoardView.cpp.

#pragma once

#include "../juce_graphics/juce_graphics.h"

#include <juce_data_structures/juce_data_structures.h>

namespace juce
{
class LookAndFeel
{
public:
    virtual ~LookAndFeel() = default;
    static void setDefaultLookAndFeel (LookAndFeel*) {}
};

class Drawable
{
public:
    virtual ~Drawable() = default;
    static std::unique_ptr<Drawable> createFromImageData (const void*, size_t) { return {}; }
};

class Component;
class ComponentListener
{
public:
    virtual ~ComponentListener() = default;
    virtual void componentBeingDeleted (Component&) {}
    virtual void componentMovedOrResized (Component&, bool, bool) {}
};

class Component
{
public:
    Component() = default;
    virtual ~Component() { masterReference.clear(); }
    void addComponentListener (ComponentListener*) {}
    void removeComponentListener (ComponentListener*) {}
    void setBounds (Rectangle<int>) {}
    void setSize (int, int) {}
    Rectangle<int> getBounds() const { return {}; }
    int getWidth() const { return 0; }
    int getHeight() const { return 0; }

    template <typename ComponentType>
    class SafePointer
    {
    public:
        SafePointer() = default;
        SafePointer (ComponentType* component) : weakRef (component) {}
        ComponentType* getComponent() const { return dynamic_cast<ComponentType*> (weakRef.get()); }
        operator ComponentType*() const { return getComponent(); }
        ComponentType* operator->() const { return getComponent(); }

    private:
        WeakReference<Component> weakRef;
    };

private:
    JUCE_DECLARE_WEAK_REFERENCEABLE (Component)
    JUCE_DECLARE_NON_COPYABLE (Component)
};

class Slider : public Component
{
public:
    struct Listener
    {
        virtual ~Listener() = default;
        virtual void sliderValueChanged (Slider*) = 0;
        virtual void sliderDragStarted (Slider*) {}
        virtual void sliderDragEnded (Slider*) {}
    };
    void addListener (Listener*) {}
    void removeListener (Listener*) {}
    double getValue() const { return 0; }
    void setValue (double, NotificationType) {}
    void setNormalisableRange (NormalisableRange<double>) {}
    void setDoubleClickReturnValue (bool, double) {}
    void valueChanged() {}
    std::function<String (double)> textFromValueFunction;
    std::function<double (const String&)> valueFromTextFunction;
};

class ComboBox : public Component
{
public:
    struct Listener
    {
        virtual ~Listener() = default;
        virtual void comboBoxChanged (ComboBox*) = 0;
    };
    void addListener (Listener*) {}
    void removeListener (Listener*) {}
    int getNumItems() const { return 0; }
    int getSelectedItemIndex() const { return 0; }
    void setSelectedItemIndex (int, NotificationType) {}
};

class Button : public Component
{
public:
    struct Listener
    {
        virtual ~Listener() = default;
        virtual void buttonClicked (Button*) = 0;
        virtual void buttonStateChanged (Button*) {}
    };
    void addListener (Listener*) {}
    void removeListener (Listener*) {}
    bool getToggleState() const { return false; }
    void setToggleState (bool, NotificationType) {}
};

// A list of what a pedal wants in its menu.
class PopupMenu
{
public:
    struct Item
    {
        Item() = default;
        Item (String name) : text (std::move (name)) {}

        String text;
        int itemID = 0;
        std::function<void()> action;
        Colour colour;
        std::shared_ptr<PopupMenu> subMenu;
        bool isEnabled = true, isTicked = false, isSeparator = false, isSectionHeader = false;
    };

    struct Options
    {
    };

    void addItem (Item item) { items.push_back (std::move (item)); }
    void addItem (String name, std::function<void()> action)
    {
        Item item { std::move (name) };
        item.action = std::move (action);
        items.push_back (std::move (item));
    }
    void addSeparator()
    {
        Item item;
        item.isSeparator = true;
        items.push_back (item);
    }
    void addSectionHeader (String title)
    {
        Item item { std::move (title) };
        item.isSectionHeader = true;
        items.push_back (item);
    }

    void addSubMenu (String name, PopupMenu menu)
    {
        Item item { std::move (name) };
        item.subMenu = std::make_shared<PopupMenu> (std::move (menu));
        items.push_back (std::move (item));
    }
    bool containsAnyActiveItems() const
    {
        return std::any_of (items.begin(), items.end(), [] (const Item& item)
                            { return item.isEnabled && ! item.isSeparator && ! item.isSectionHeader; });
    }

    std::vector<Item> items;
};

struct FileBrowserComponent
{
    enum FileChooserFlags
    {
        openMode = 1,
        saveMode = 2,
        canSelectFiles = 4,
        canSelectDirectories = 8
    };
};

// Asks the window for a file, and calls back when the user has chosen one or none.
class FileChooser
{
public:
    FileChooser (const String& titleText, const File& = {}, const String& patterns = {}, bool = true, bool = false, Component* = nullptr)
        : title (titleText), filePatterns (patterns) {}

    void launchAsync (int, std::function<void (const FileChooser&)> done)
    {
        callback = std::move (done);
        if (ask != nullptr)
            ask (*this);
        else
            finish ({});
    }
    File getResult() const { return result; }

    void finish (const File& file)
    {
        result = file;
        if (callback != nullptr)
            callback (*this);
    }

    const String title, filePatterns;
    static inline std::function<void (FileChooser&)> ask;

private:
    std::function<void (const FileChooser&)> callback;
    File result;
};
} // namespace juce
