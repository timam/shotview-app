#pragma once

#include <functional>

class QQuickWindow;
class QScreen;

// Whether the display can go brighter than white.
bool showsHdr(const QScreen *screen);
// Call before the first window opens, or Qt draws every window without light above white.
void allowHdr();
// Once the window is on screen, keep its colors as they were and let the display brighten only
// while a bright photo is open. The render thread asks brightPhoto before each frame.
void prepareHdr(QQuickWindow &window, std::function<bool()> brightPhoto);
