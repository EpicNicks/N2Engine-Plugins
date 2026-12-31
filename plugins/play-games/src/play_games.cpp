// play-games: achievements of Google Play Games Services, for N2Engine games (README.md). The work is in Bridge.java; here are
// the functions a script calls.
#include "android_bridge.hpp"

namespace
{
    int Ask(void *method, const n2_value *, std::uint32_t, n2_value *result, char *, std::uint32_t)
    {
        n2bridge::GiveBool(result, n2bridge::Call(static_cast<const char *>(method)) == 1);
        return 0;
    }

    // unlock(id) -> whether Google took it. The id is a u8 Buffer; a second argument is for game-center and does nothing here
    int Unlock(void *, const n2_value *args, std::uint32_t count, n2_value *result, char *error, std::uint32_t capacity)
    {
        if (count < 1 || args[0].type != N2_TYPE_BUFFER || args[0].as.buffer.element != N2_ELEMENT_U8)
        {
            return n2bridge::Fail(error, capacity, "unlock expects the achievement's id in a u8 Buffer");
        }
        const std::string id(static_cast<const char *>(args[0].as.buffer.data), static_cast<std::size_t>(args[0].as.buffer.count));
        n2bridge::GiveBool(result, n2bridge::Call("unlock", id.c_str()) == 1);
        return 0;
    }
}

N2_PLUGIN_ENTRY(play_games)
{
    info->abi = N2_PLUGIN_ABI;
    info->name = "play-games";
    info->version = "0.1.0";
    if (const int failed = n2bridge::Begin(host, "com.n2engine.plugin.play_games.Bridge", error, error_capacity))
    {
        return failed;
    }
    int failed = host->register_function(host->context, "unlock", Unlock, nullptr);
    const struct { const char *name; const char *method; } functions[] = {{"start", "start"}, {"signed_in", "signedIn"}, {"sign_in", "signIn"}, {"show", "show"}};
    for (const auto &f : functions)
    {
        failed |= host->register_function(host->context, f.name, Ask, const_cast<char *>(f.method));
    }
    return failed;
}
