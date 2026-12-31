// game-center: achievements of Apple's Game Center, for N2Engine games (README.md). The work is in center_ios.mm; here are the
// functions a script calls.
#include "center.hpp"

#include <n2plugin.h>

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace
{
    const n2_host *g_host = nullptr;

    int Fail(char *error, std::uint32_t capacity, const char *message)
    {
        std::snprintf(error, capacity, "%s", message);
        return 1;
    }

    void GiveBool(n2_value *result, bool value)
    {
        result->type = N2_TYPE_BOOL;
        result->as.boolean = value ? 1 : 0;
    }

    template <bool (*Asked)()>
    int Ask(void *, const n2_value *, std::uint32_t, n2_value *result, char *, std::uint32_t)
    {
        GiveBool(result, Asked());
        return 0;
    }

    // unlock(id, quiet) -> whether it was taken. The id is a u8 Buffer; quiet: without Game Center's banner
    int Unlock(void *, const n2_value *args, std::uint32_t count, n2_value *result, char *error, std::uint32_t capacity)
    {
        if (count < 1 || args[0].type != N2_TYPE_BUFFER || args[0].as.buffer.element != N2_ELEMENT_U8)
        {
            return Fail(error, capacity, "unlock expects the achievement's id in a u8 Buffer");
        }
        const std::string id(static_cast<const char *>(args[0].as.buffer.data), static_cast<std::size_t>(args[0].as.buffer.count));
        GiveBool(result, center::Unlock(id, count > 1 && args[1].type == N2_TYPE_BOOL && args[1].as.boolean != 0));
        return 0;
    }
}

namespace center
{
    void Event(const char *name, const char *data)
    {
        g_host->post_event(g_host->context, name, data, static_cast<std::uint32_t>(std::strlen(data)));
    }

    void *ViewController()
    {
        n2_platform platform;
        std::memset(&platform, 0, sizeof(platform));
        platform.struct_size = sizeof(platform);
        return g_host->get_platform(g_host->context, &platform) == 0 && platform.kind == N2_PLATFORM_IOS ? platform.view_controller : nullptr;
    }
}

N2_PLUGIN_ENTRY(game_center)
{
    constexpr std::uint64_t needed = N2_FEATURE_POST_EVENT | N2_FEATURE_PLATFORM;
    info->abi = N2_PLUGIN_ABI;
    info->name = "game-center";
    info->version = "0.1.0";
    if (host->struct_size < offsetof(n2_host, engine_features) + sizeof(host->engine_features) || (host->engine_features & needed) != needed)
    {
        return Fail(error, error_capacity, "the engine is older than this plugin");
    }
    g_host = host;
    int failed = host->register_function(host->context, "start", Ask<center::Start>, nullptr);
    failed |= host->register_function(host->context, "signed_in", Ask<center::SignedIn>, nullptr);
    failed |= host->register_function(host->context, "sign_in", Ask<center::SignIn>, nullptr);
    failed |= host->register_function(host->context, "show", Ask<center::Show>, nullptr);
    failed |= host->register_function(host->context, "unlock", Unlock, nullptr);
    return failed;
}
