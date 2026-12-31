# game-center

Achievements of Apple's Game Center, for an N2Engine game on iOS.

This is an unofficial wrapper. It is not made, endorsed or supported by Apple.

**State: 0.1.0, early, and never run.** It is written from Apple's documentation. Neither a simulator nor a device has run it, and the engine has no signed device builds yet, which Game Center's entitlement needs (below). Achievements that are earned in one step only: no percentages, no leaderboards.

On Android, [play-games](../play-games) has the same functions, so one script serves both.

## Install

```
node tools/n2build/n2build.mjs plugins add game-center --project path/to/game
```

Build with `--allow-plugins`. It has no settings.

- **App Store Connect**: turn Game Center on for the app's version and make the achievements there. You choose each one's id, and can never change it. Apple's limits: 100 achievements, 100 points each and 1000 in all, and a picture of 1024 x 1024 for every one.
- **The entitlement** `com.apple.developer.game-center` must be in the app's signature, and Game Center switched on for its App ID. A plugin cannot add an entitlement: the build that signs the app does.

## Use

```lua
local games = Plugins.Get("game-center")     -- nil on every platform but iOS
local function Bytes(text)                    -- plugin functions take no strings
    local b = Buffer.New("u8", #text)
    for i = 1, #text do b:Set(i, text:byte(i)) end
    return b
end
if games then
    games:On("signed_in", function(how) if how == "yes" then games.unlock(Bytes("com.example.game.first"), true) end end)
    games.start()
end
```

| Function | Gives | |
|---|---|---|
| `start()` | whether it began | Call it early: Game Center may show its sign-in form then. One `signed_in` follows, `"yes"` or `"no"`, and another whenever the player signs in or out |
| `signed_in()` | true or false | True once the player is signed in and what they have already is known |
| `sign_in()` | whether the form opens | Only if Apple gave a form that could not be shown before. Otherwise the player signs in in the phone's settings |
| `unlock(id, quiet)` | whether it was taken | The id is a `u8` Buffer. `quiet` true: without Game Center's banner, for one earned some time ago. One the player has is not sent again. False while nobody is signed in |
| `show()` | whether it opens | Game Center's list of the achievements, over the game |

Two more events: `failed` with the id of an achievement that did not arrive (try it again later), and `problem` with a line for the log.
