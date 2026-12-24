# steamworks

Steam achievements and rich presence for an N2Engine game, through the Steamworks SDK.

This is an unofficial wrapper. It is not made, endorsed or supported by Valve. Steam and Steamworks are Valve's trademarks.

**State: 0.1.0, early.** Tested on Windows with SDK 1.65 and Valve's sample game Spacewar: start-up, achievements (unlock, read, clear) and setting rich presence. Not tried yet: the overlay, the restart through Steam (`"restarting"`), a packaged game, and the Steam calls on Linux or macOS, where only the stub has been built.

## You bring the SDK

**No file of the Steamworks SDK is in this repository, and none may be added.** Download it from [partner.steamgames.com](https://partner.steamgames.com/doc/sdk) and accept Valve's licence yourself. Keep it outside your game's repository.

Set `STEAMWORKS_SDK` to its folder, the one holding `public/` and `redistributable_bin/`. Without it, the plugin builds as a stub that answers "no Steam", and so it does for the web, Android and iOS.

## Install

1. Copy this folder to your project's `plugins/steamworks/`.
2. List it in `project.n2proj`: `"build": { "plugins": ["steamworks"] }`.
3. Copy `lua/Steamworks.lua` to `assets/scripts/`.
4. Build with `n2build ... --allow-plugins`.
5. **Copy Steam's library beside the game's executable yourself.** On Windows that is `redistributable_bin/win64/steam_api64.dll`. n2build packages only the plugin's own library until [N2Engine#613](https://github.com/EpicNicks/N2Engine/issues/613) is done. Without that file the plugin doesn't load, and the game runs on without Steam.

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
