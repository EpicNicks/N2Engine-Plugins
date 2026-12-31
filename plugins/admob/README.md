# admob

Full-screen ads of Google AdMob for an N2Engine game on Android, with Google's consent form where the law asks for one.

This is an unofficial wrapper. It is not made, endorsed or supported by Google.

**State: 0.1.0, early.** Android only. Tried with Google's test ads; see the game's own notes for what else. No iOS part yet: an iOS app gets no ads.

It uses Google's Next-Gen Mobile Ads SDK 1.7.0 and the User Messaging Platform 4.0.0. Gradle fetches both from Google's Maven repository, so there is nothing to download. Their terms are Google's.

## Install

```
node tools/n2build/n2build.mjs plugins add admob --project path/to/game
```

In `project.n2proj`, give it your ids. While you build and test, use Google's own test ids, which are these. **Never test with your real ad unit: Google can suspend the account.**

```json
"build": {
  "plugins": ["admob"],
  "pluginSettings": {
    "admob": {
      "appId": "ca-app-pub-3940256099942544~3347511713",
      "interstitialUnit": "ca-app-pub-3940256099942544/1033173712"
    }
  }
}
```

Build with `--allow-plugins`, the first time also with `--accept-dependencies`, and commit the lock file that it writes.

## Use

```lua
local ads = Plugins.Get("admob")          -- nil on every platform but Android
if ads then
    ads:On("closed", function(how) ... end)     -- "shown", or "none" when it could not be shown
    ads.start()
end

if ads and ads.is_ready() then ads.show() end   -- between two levels, say
```

| Function | Gives | |
|---|---|---|
| `start()` | whether it began | Asks for consent if it must, starts the SDK and keeps one ad loaded. Call it once, where a form over the game does no harm |
| `is_ready()` | whether an ad is loaded | |
| `show()` | whether one opens | The game stands still under it. One `closed` follows |
| `stop()` | | For a player who has paid: nothing more is loaded or shown until the app starts again |
| `privacy_required()` | true or false | If true, the game must have a button for `show_privacy()` |
| `show_privacy()` | whether the form opens | |

| Event | Data |
|---|---|
| `loaded` | |
| `closed` | `shown` or `none` |
| `privacy` | `required` |
| `problem` | What went wrong, for the log |

The consent form is one that you write in AdMob under Privacy & messaging. Without one there, none is shown.
