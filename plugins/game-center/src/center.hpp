// What game_center.cpp asks of the platform: center_ios.mm does it, center_none.cpp says no. All on the game's thread, which is
// the main one on iOS.
#pragma once
#include <string>

namespace center
{
    bool Start();
    bool SignedIn();
    bool SignIn();
    bool Unlock(const std::string &id, bool quiet);
    bool Show();

    // game_center.cpp has these two for it
    void Event(const char *name, const char *data);
    void *ViewController(); // the window's root UIViewController, or null
}
