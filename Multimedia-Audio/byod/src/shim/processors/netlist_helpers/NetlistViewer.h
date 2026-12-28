// Upstream's window for the parts of a circuit. Here BoardView opens its own.

#pragma once

#include "processors/netlist_helpers/CircuitQuantity.h"

namespace netlist
{
inline std::function<void (BaseProcessor&)> showParts;

inline juce::PopupMenu::Item createNetlistViewerPopupMenuItem (BaseProcessor& processor)
{
    juce::PopupMenu::Item item { "Circuit parts" };
    item.action = [&processor]
    {
        if (showParts != nullptr)
            showParts (processor);
    };
    return item;
}
} // namespace netlist
