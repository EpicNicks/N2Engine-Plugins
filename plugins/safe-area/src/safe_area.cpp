// safe-area: how much of the screen's edges a phone's cut-out and system bars cover, for N2Engine games (README.md)
#include "android_bridge.hpp"

namespace
{
    int Edge(void *method, const n2_value *, std::uint32_t, n2_value *result, char *, std::uint32_t)
    {
        const int pixels = n2bridge::Call(static_cast<const char *>(method));
        n2bridge::GiveInt(result, pixels > 0 ? pixels : 0);
        return 0;
    }

    int Refresh(void *, const n2_value *, std::uint32_t, n2_value *result, char *, std::uint32_t)
    {
        n2bridge::GiveBool(result, n2bridge::Call("refresh") == 1);
        return 0;
    }
}

N2_PLUGIN_ENTRY(safe_area)
{
    info->abi = N2_PLUGIN_ABI;
    info->name = "safe-area";
    info->version = "0.1.0";
    if (const int failed = n2bridge::Begin(host, "com.n2engine.plugin.safe_area.Bridge", error, error_capacity))
    {
        return failed;
    }
    int failed = host->register_function(host->context, "refresh", Refresh, nullptr);
    for (const char *edge : {"left", "top", "right", "bottom"})
    {
        failed |= host->register_function(host->context, edge, Edge, const_cast<char *>(edge));
    }
    return failed;
}
