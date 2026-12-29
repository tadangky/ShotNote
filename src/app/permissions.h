#pragma once

// The macOS Screen Recording permission. Elsewhere there is nothing to ask for.
namespace Permissions {

// True where the system asks for the permission, that is on macOS.
bool screenRecordingNeeded();
// True when the app may read the screen, or when no permission is needed.
bool screenRecordingAllowed();
// Opens Privacy & Security > Screen Recording in System Settings.
bool openScreenRecordingSettings();

} // namespace Permissions
