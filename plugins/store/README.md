# store

One product that is bought once and kept, such as "remove ads", through Google Play, for an N2Engine game on Android.

This is an unofficial wrapper. It is not made, endorsed or supported by Google.

**State: 0.1.0, early.** Android only, with the Play Billing Library 9.2.1, which Gradle fetches from Google's Maven repository. **No real purchase has been made with it yet**: that needs an app in the Play Console. No iOS part yet.

It has no server, so it believes what Google Play on the phone says. That is fine for removing ads, and not for anything worth stealing.

## Install

```
node tools/n2build/n2build.mjs plugins add store --project path/to/game
```

In `project.n2proj`, name the one-time product as it is in the Play Console:

```json
"build": {
  "plugins": ["store"],
  "pluginSettings": { "store": { "product": "remove_ads" } }
}
```

Build with `--allow-plugins`, the first time also with `--accept-dependencies`, and commit the lock file that it writes. To buy in a test, the app must be uploaded to a test track, and the account must be a licence tester.

## Use

```lua
local store = Plugins.Get("store")        -- nil on every platform but Android
if store then
    store:On("changed", function() ... end)      -- the price or the ownership is another: ask again
    store:On("bought", function(how) ... end)    -- "yes", "no", "pending" or "failed"
    store.start()
    if store.owned() then ... end
end
```

| Function | Gives | |
|---|---|---|
| `start()` | whether it began | Call it at every start of the game. It also brings back a purchase from another phone |
| `owned()` | true, false, or nil while nobody knows | What Google Play said last, also without a connection |
| `on_sale()` | whether it can be bought | |
| `price(buffer)` | how many bytes the price has | Writes it into a `u8` Buffer, as Google Play shows it: `CA$3.99` |
| `buy()` | whether Google Play's window opens | One `bought` follows |
| `refresh()` | | Asks Google Play again. Call it when the player comes back to the game |

There is one more event, `problem`, with a line for the log. **Ask `owned()` at every start and never go by the event alone**: the app can be closed before it arrives.

`pending` means a payment that is not through, such as cash at a shop. The product is not owned until a later start says so.
