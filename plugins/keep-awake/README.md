# keep-awake

A phone's screen stays on while an N2Engine game on Android asks for it, so that a game that is watched more than it is touched isn't cut off by the phone's screen time-out. The engine's Android host can do it (`IPlatformHost::SetKeepScreenOn`), but scripts can't ask it yet; once they can, this plugin is not needed.

**State: 0.1.0, early.** Android only. It needs no permission: it sets `FLAG_KEEP_SCREEN_ON` on the game's window, so it only counts while the game is in front.

## Install

```
node tools/n2build/n2build.mjs plugins add keep-awake --project path/to/game
```

Build with `--allow-plugins`.

## Use

```lua
local awake = Plugins.Get("keep-awake")     -- nil on every platform but Android
if awake then
    awake.hold()        -- the screen stays on
    awake.release()     -- the phone's own time-out counts again
end
```

Both answer whether the call reached Android. A screen that is never turned off uses the battery and can wear an OLED display, so give the player a switch, and release it once nobody has touched the game for a long time.
