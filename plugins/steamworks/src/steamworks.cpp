// steamworks: a few Steamworks calls for N2Engine games (README.md). Plugin functions take no strings, so a text comes as a u8
// Buffer; lua/Steamworks.lua wraps that. Without the SDK (N2_STEAMWORKS_HAS_SDK) every function is there and answers "no Steam".
#include <n2plugin.h>

#include <cstdint>
#include <cstdio>
#include <string>

#ifdef N2_STEAMWORKS_HAS_SDK
#include <steam/steam_api.h>
#endif

namespace
{
    enum : int64_t
    {
        NoSteam = 0,
        Ready = 1,
        Restarting = 2
    };

    bool ready = false;

    int Fail(char *error, uint32_t capacity, const char *message)
    {
        std::snprintf(error, capacity, "%s", message);
        return 1;
    }

    // Steam's own calls take zero-terminated text, so one with a zero inside is refused rather than cut short
    bool Text(const n2_value *args, uint32_t count, uint32_t index, std::string &out)
    {
        if (index >= count || args[index].type != N2_TYPE_BUFFER || args[index].as.buffer.element != N2_ELEMENT_U8)
        {
            return false;
        }
        const n2_buffer &buffer = args[index].as.buffer;
        out.assign(static_cast<const char *>(buffer.data), static_cast<size_t>(buffer.count));
        return !out.empty() && out.find('\0') == std::string::npos;
    }

    void GiveBool(n2_value *result, bool value)
    {
        result->type = N2_TYPE_BOOL;
        result->as.boolean = value ? 1 : 0;
    }

    // init(appId) -> 0 no Steam, 1 ready, 2 Steam is starting the game again: quit now. May be called again once ready
    int Init(void *, const n2_value *args, uint32_t count, n2_value *result, char *error, uint32_t capacity)
    {
        if (count < 1 || args[0].type != N2_TYPE_INT || args[0].as.integer <= 0 || args[0].as.integer > UINT32_MAX)
        {
            return Fail(error, capacity, "init expects the App ID, a whole number above 0");
        }
        int64_t answer = NoSteam;
#ifdef N2_STEAMWORKS_HAS_SDK
        if (ready)
        {
            answer = Ready;
        }
        else if (SteamAPI_RestartAppIfNecessary(static_cast<uint32>(args[0].as.integer)))
        {
            answer = Restarting;
        }
        else if (SteamAPI_Init())
        {
            ready = true;
            answer = Ready;
        }
#endif
        result->type = N2_TYPE_INT;
        result->as.integer = answer;
        return 0;
    }

    int Poll(void *, const n2_value *, uint32_t, n2_value *, char *, uint32_t)
    {
#ifdef N2_STEAMWORKS_HAS_SDK
        if (ready)
        {
            SteamAPI_RunCallbacks();
        }
#endif
        return 0;
    }

    int Unlock(void *, const n2_value *args, uint32_t count, n2_value *result, char *error, uint32_t capacity)
    {
        std::string name;
        if (!Text(args, count, 0, name))
        {
            return Fail(error, capacity, "unlock expects the achievement's API name as a u8 Buffer");
        }
        bool done = false;
#ifdef N2_STEAMWORKS_HAS_SDK
        ISteamUserStats *stats = ready ? SteamUserStats() : nullptr;
        done = stats != nullptr && stats->SetAchievement(name.c_str()) && stats->StoreStats();
#endif
        GiveBool(result, done);
        return 0;
    }

    // Takes an achievement away again: for testing
    int Clear(void *, const n2_value *args, uint32_t count, n2_value *result, char *error, uint32_t capacity)
    {
        std::string name;
        if (!Text(args, count, 0, name))
        {
            return Fail(error, capacity, "clear expects the achievement's API name as a u8 Buffer");
        }
        bool done = false;
#ifdef N2_STEAMWORKS_HAS_SDK
        ISteamUserStats *stats = ready ? SteamUserStats() : nullptr;
        done = stats != nullptr && stats->ClearAchievement(name.c_str()) && stats->StoreStats();
#endif
        GiveBool(result, done);
        return 0;
    }

    // is_unlocked(name) -> bool, or nil when Steam can't say (no Steam, or no achievement of that name)
    int IsUnlocked(void *, const n2_value *args, uint32_t count, n2_value *result, char *error, uint32_t capacity)
    {
        std::string name;
        if (!Text(args, count, 0, name))
        {
            return Fail(error, capacity, "is_unlocked expects the achievement's API name as a u8 Buffer");
        }
#ifdef N2_STEAMWORKS_HAS_SDK
        ISteamUserStats *stats = ready ? SteamUserStats() : nullptr;
        bool achieved = false;
        if (stats != nullptr && stats->GetAchievement(name.c_str(), &achieved))
        {
            GiveBool(result, achieved);
        }
#else
        (void)result;
#endif
        return 0;
    }

    // presence(key, value) -> bool; without a value the key is removed
    int Presence(void *, const n2_value *args, uint32_t count, n2_value *result, char *error, uint32_t capacity)
    {
        std::string key;
        std::string value;
        const bool remove = count < 2 || args[1].type == N2_TYPE_NIL;
        if (!Text(args, count, 0, key) || (!remove && !Text(args, count, 1, value)))
        {
            return Fail(error, capacity, "presence expects a key and a value as u8 Buffers");
        }
        bool done = false;
#ifdef N2_STEAMWORKS_HAS_SDK
        ISteamFriends *friends = ready ? SteamFriends() : nullptr;
        done = friends != nullptr && friends->SetRichPresence(key.c_str(), remove ? nullptr : value.c_str());
#endif
        GiveBool(result, done);
        return 0;
    }
}

N2_PLUGIN_ENTRY(steamworks)
{
    (void)error;
    (void)error_capacity;
    info->abi = N2_PLUGIN_ABI;
    info->name = "steamworks";
    info->version = "0.1.0";
    int failed = host->register_function(host->context, "init", Init, nullptr);
    failed |= host->register_function(host->context, "poll", Poll, nullptr);
    failed |= host->register_function(host->context, "unlock", Unlock, nullptr);
    failed |= host->register_function(host->context, "clear", Clear, nullptr);
    failed |= host->register_function(host->context, "is_unlocked", IsUnlocked, nullptr);
    failed |= host->register_function(host->context, "presence", Presence, nullptr);
    return failed;
}
