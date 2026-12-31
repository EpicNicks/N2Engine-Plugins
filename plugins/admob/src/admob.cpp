// admob: full-screen ads for N2Engine games (README.md). The work is in Bridge.java; here are the functions a script calls.
#include "android_bridge.hpp"

namespace
{
    /// Every function but start: a method of the Java class whose answer is yes or no
    int Ask(void *method, const n2_value *, std::uint32_t, n2_value *result, char *, std::uint32_t)
    {
        n2bridge::GiveBool(result, n2bridge::Call(static_cast<const char *>(method)) == 1);
        return 0;
    }

    int Start(void *, const n2_value *, std::uint32_t, n2_value *result, char *, std::uint32_t)
    {
        const std::string ids = n2bridge::Setting("appId") + "\n" + n2bridge::Setting("interstitialUnit");
        n2bridge::GiveBool(result, n2bridge::Call("start", ids.c_str()) == 1);
        return 0;
    }
}

N2_PLUGIN_ENTRY(admob)
{
    info->abi = N2_PLUGIN_ABI;
    info->name = "admob";
    info->version = "0.1.0";
    if (const int failed = n2bridge::Begin(host, "com.n2engine.plugin.admob.Bridge", error, error_capacity))
    {
        return failed;
    }
    int failed = host->register_function(host->context, "start", Start, nullptr);
    const struct { const char *name; const char *method; } functions[] = {
        {"is_ready", "isReady"}, {"show", "show"}, {"stop", "stop"}, {"privacy_required", "privacyRequired"}, {"show_privacy", "showPrivacy"}};
    for (const auto &f : functions)
    {
        failed |= host->register_function(host->context, f.name, Ask, const_cast<char *>(f.method));
    }
    return failed;
}
