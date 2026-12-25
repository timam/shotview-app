#pragma once

#include <QTranslator>

// macOS renames a menu item called exactly "Preferences" to "Settings…" each time it gets the menu.
// An invisible character keeps ShotView's own word.
class PreferencesName : public QTranslator
{
public:
    using QTranslator::QTranslator;
    bool isEmpty() const override { return false; }
    QString translate(const char *context, const char *text, const char *, int) const override
    {
        // Qt's own name for the item, whatever the menu calls it.
        return qstrcmp(context, "MAC_APPLICATION_MENU") == 0 && qstrcmp(text, "Preferences...") == 0
            ? QStringLiteral("Preferences\u2060…") : QString();
    }
};
