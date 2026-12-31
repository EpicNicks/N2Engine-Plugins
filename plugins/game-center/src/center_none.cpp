// Every platform without Game Center: the functions are there and answer "no"
#include "center.hpp"

namespace center
{
    bool Start() { return false; }
    bool SignedIn() { return false; }
    bool SignIn() { return false; }
    bool Unlock(const std::string &, bool) { return false; }
    bool Show() { return false; }
}
