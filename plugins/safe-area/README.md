# safe-area

How much of the screen's edges a phone's camera cut-out and system bars cover, for an N2Engine game on Android. **Not needed with an engine from 2026-12-31 on**: there `Application.GetSafeAreaInsets()` and a script's `OnSafeAreaChanged` tell the same.

**State: 0.1.0, early.** Android only. Before Android 9 every edge is 0.

## Install

```
node tools/n2build/n2build.mjs plugins add safe-area --project path/to/game
```

Build with `--allow-plugins`, the first time also with `--accept-dependencies`.

## Use

```lua
local area = Plugins.Get("safe-area")     -- nil on every platform but Android
if area then
    area:On("changed", function() Place(area.left(), area.top(), area.right(), area.bottom()) end)
    area.refresh()                        -- and again whenever the window's size changes
end
```

`left()`, `top()`, `right()` and `bottom()` are in the window's pixels, 0 until the first `changed`. The player's app hides the system bars, so they count only while a swipe has brought them back.
