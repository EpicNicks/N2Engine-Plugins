# steamworks

Steam achievements and rich presence for an N2Engine game, through the Steamworks SDK.

This is an unofficial wrapper. It is not made, endorsed or supported by Valve. Steam and Steamworks are Valve's trademarks.

**State: 0.2.0, early.** Tested on Windows with SDK 1.65 and Valve's sample game Spacewar: start-up, achievements (unlock, read, clear) and setting rich presence. Not tried yet: the overlay, the restart through Steam (`"restarting"`), a packaged game, and the Steam calls on Linux or macOS, where only the stub has been built.

## You bring the SDK

**No file of the Steamworks SDK is in this repository, and none may be added.** Download it from [partner.steamgames.com](https://partner.steamgames.com/doc/sdk) and accept Valve's licence yourself. Keep it outside your game's repository.

Set `STEAMWORKS_SDK` to its folder, the one holding `public/` and `redistributable_bin/`. Without it, the plugin builds as a stub that answers "no Steam". Games for the web, Android and iOS are built without the plugin (`platforms` in `n2plugin.json`), and `lua/Steamworks.lua` answers `"none"` there.

## Install

1. Add it to your project, from the engine's folder: `node tools/n2build/n2build.mjs plugins add steamworks --project <your game>`. It copies this folder to `plugins/steamworks/` and lists it in `project.n2proj`.
2. Copy `plugins/steamworks/lua/Steamworks.lua` to `assets/scripts/`.
3. Set `STEAMWORKS_SDK` and build with `n2build build ... --allow-plugins`. n2build puts Steam's library (`steam_api64.dll` on Windows) from your SDK beside the game's executable. For the editor, `n2build plugins ... --allow-plugins` puts both libraries into `plugins/steamworks/bin/`. Don't commit that folder to a public repository: it holds a file of Valve's.

With an engine older than 24 December 2026, copy Steam's library beside the executable yourself. Without it the plugin doesn't load, and the game runs on without Steam.

## Use

```lua
local Steamworks = require("scripts.Steamworks")

function Main:OnAttach()
    if Steamworks.Init(480) == "restarting" then Application.Quit() end   -- your own App ID here
end

function Main:OnUpdate() Steamworks.Poll() end

Steamworks.Unlock("ACH_WIN_ONE_GAME")
Steamworks.SetPresence("status", "Wave 12")
```

| Lua | Plugin function | Gives |
|---|---|---|
| `Init(appId)` | `init(appId)` | `"none"` / `"ready"` / `"restarting"` (0 / 1 / 2) |
| `Poll()` | `poll()` | nothing |
| `Unlock(name)` | `unlock(name)` | whether Steam took it |
| `IsUnlocked(name)` | `is_unlocked(name)` | true, false, or nil when Steam can't say |
| `Clear(name)` | `clear(name)` | whether Steam took it. For testing |
| `SetPresence(key, value)` | `presence(key, value)` | whether Steam took it. No value removes the key |

The plugin's functions take text as a `u8` Buffer; the Lua file does that for you.

## Trying it without an App ID

Valve's sample game Spacewar has the App ID 480. Put a file `steam_appid.txt` holding `480` in the folder you start the game from, keep Steam running, and use Spacewar's achievements, such as `ACH_WIN_ONE_GAME`. Don't ship that file, and don't release a game under 480.
