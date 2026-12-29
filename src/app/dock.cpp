#include "app/dock.h"

#include <QtGlobal>

#ifdef Q_OS_MACOS
#include <objc/message.h>
#include <objc/runtime.h>
#endif

namespace Dock {

void setIconVisible(bool visible)
{
#ifdef Q_OS_MACOS
    // NSApplication.sharedApplication.activationPolicy, called without Objective-C.
    // Without the Cocoa platform, as in the tests, there is no NSApplication and nothing happens.
    Class appClass = objc_getClass("NSApplication");
    if (!appClass)
        return;
    using GetApp = id (*)(Class, SEL);
    using SetPolicy = BOOL (*)(id, SEL, long);
    id app = reinterpret_cast<GetApp>(objc_msgSend)(appClass, sel_registerName("sharedApplication"));
    if (!app)
        return;
    const long regular = 0;   // NSApplicationActivationPolicyRegular
    const long accessory = 1; // NSApplicationActivationPolicyAccessory: no Dock icon, no menu bar
    reinterpret_cast<SetPolicy>(objc_msgSend)(app, sel_registerName("setActivationPolicy:"),
                                              visible ? regular : accessory);
#else
    Q_UNUSED(visible)
#endif
}

} // namespace Dock
