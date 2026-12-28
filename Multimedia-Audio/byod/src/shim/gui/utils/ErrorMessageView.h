// What the sound of BYOD wants to tell the user goes to the window.

#pragma once

#include <pch.h>

struct ErrorMessageView
{
    static void showErrorMessage (const String& title, const String& message, const String& buttonText, Component*);
    static bool showYesNoBox (const String& title, const String& message, Component*);
};
