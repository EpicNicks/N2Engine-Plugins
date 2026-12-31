// store: one product that is bought once, through Google Play, for N2Engine games (README.md). The work is in Bridge.java; here
// are the functions a script calls.
#include "android_bridge.hpp"

#include <algorithm>

namespace
{
    int Ask(void *method, const n2_value *, std::uint32_t, n2_value *result, char *, std::uint32_t)
    {
        n2bridge::GiveBool(result, n2bridge::Call(static_cast<const char *>(method)) == 1);
        return 0;
    }

    int Start(void *, const n2_value *, std::uint32_t, n2_value *result, char *, std::uint32_t)
    {
        n2bridge::GiveBool(result, n2bridge::Call("start", n2bridge::Setting("product").c_str()) == 1);
        return 0;
    }

    // owned() -> true, false, or nil while nobody knows
    int Owned(void *, const n2_value *, std::uint32_t, n2_value *result, char *, std::uint32_t)
    {
        if (const int answer = n2bridge::Call("owned"); answer >= 0)
        {
            n2bridge::GiveBool(result, answer == 1);
        }
        return 0;
    }

    // price(buffer) -> how many bytes the price has; as many as fit are written into the u8 Buffer
    int Price(void *, const n2_value *args, std::uint32_t count, n2_value *result, char *error, std::uint32_t capacity)
    {
        if (count < 1 || args[0].type != N2_TYPE_BUFFER || args[0].as.buffer.element != N2_ELEMENT_U8)
        {
            return n2bridge::Fail(error, capacity, "price expects a u8 Buffer to write into");
        }
        const std::string text = n2bridge::Text("price");
        std::memcpy(args[0].as.buffer.data, text.data(), std::min<std::size_t>(text.size(), static_cast<std::size_t>(args[0].as.buffer.count)));
        n2bridge::GiveInt(result, static_cast<std::int64_t>(text.size()));
        return 0;
    }
}

N2_PLUGIN_ENTRY(store)
{
    info->abi = N2_PLUGIN_ABI;
    info->name = "store";
    info->version = "0.1.0";
    if (const int failed = n2bridge::Begin(host, "com.n2engine.plugin.store.Bridge", error, error_capacity))
    {
        return failed;
    }
    int failed = host->register_function(host->context, "start", Start, nullptr);
    failed |= host->register_function(host->context, "owned", Owned, nullptr);
    failed |= host->register_function(host->context, "price", Price, nullptr);
    const struct { const char *name; const char *method; } functions[] = {{"refresh", "refresh"}, {"buy", "buy"}, {"on_sale", "onSale"}};
    for (const auto &f : functions)
    {
        failed |= host->register_function(host->context, f.name, Ask, const_cast<char *>(f.method));
    }
    return failed;
}
