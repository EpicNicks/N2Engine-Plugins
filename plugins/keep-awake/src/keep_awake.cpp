// keep-awake: a phone's screen stays on while an N2Engine game asks for it (README.md)
#include "android_bridge.hpp"

namespace
{
    int Ask(void *method, const n2_value *, std::uint32_t, n2_value *result, char *, std::uint32_t)
    {
        n2bridge::GiveBool(result, n2bridge::Call(static_cast<const char *>(method)) == 1);
        return 0;
    }
}

N2_PLUGIN_ENTRY(keep_awake)
{
    info->abi = N2_PLUGIN_ABI;
    info->name = "keep-awake";
    info->version = "0.1.0";
    if (const int failed = n2bridge::Begin(host, "com.n2engine.plugin.keep_awake.Bridge", error, error_capacity))
    {
        return failed;
    }
    int failed = 0;
    for (const char *method : {"hold", "release"})
    {
        failed |= host->register_function(host->context, method, Ask, const_cast<char *>(method));
    }
    return failed;
}
