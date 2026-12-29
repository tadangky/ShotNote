#pragma once

// The app's icon in the macOS Dock. Elsewhere this does nothing.
namespace Dock {

// Shows the icon, with the menu bar, or hides both while the app has no window open.
// Showing does not bring the app to the front.
void setIconVisible(bool visible);

} // namespace Dock
