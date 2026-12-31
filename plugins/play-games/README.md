# play-games

Achievements of Google Play Games Services (v2), for an N2Engine game on Android.

This is an unofficial wrapper. It is not made, endorsed or supported by Google.

**State: 0.1.0, early.** Android only, with the library `play-services-games-v2` 22.1.0, which Gradle fetches from Google's Maven repository. **No achievement has been unlocked with it yet**: that needs a game in the Play Console. Standard achievements only: no incremental ones, no leaderboards, no saved games.

On iOS, [game-center](../game-center) has the same functions, so one script serves both.

## Install

```
node tools/n2build/n2build.mjs plugins add play-games --project path/to/game
```

In `project.n2proj`, give the project's id: the number under the game's name in the Play Console, **Grow users > Play Games Services > Setup and management > Configuration**.

```json
"build": {
  "plugins": ["play-games"],
  "pluginSettings": { "play-games": { "projectId": "123456789012" } }
}
```

Build with `--allow-plugins`, the first time also with `--accept-dependencies`, and commit the lock file that it writes.

## In the Play Console

1. **Configuration**: make the Play Games Services project, set up the OAuth consent screen (scopes `games` and `games_lite`), and add an Android credential for the app's package name and the SHA-1 of its signing certificate. An app that Google Play signs has Google's certificate (Play Console, app signing), and one that you install yourself has yours: each needs a credential. **With the wrong one the player is never signed in**, and the event `problem` may say nothing about it.
2. **Achievements**: make them one by one, or import a zip. Google gives each an id, such as `CgkI...EAIQAQ`; **Get resources** shows all of them.
3. **Testers**: until the project is published, only the accounts listed there can sign in. Yours is not on the list by itself.
4. **Publishing**: a published achievement can never be deleted.

Google's limits: 1000 points for the game in all, each achievement 5 to 200 points in steps of 5.

## Use

```lua
local games = Plugins.Get("play-games")     -- nil on every platform but Android
local function Bytes(text)                   -- plugin functions take no strings
    local b = Buffer.New("u8", #text)
    for i = 1, #text do b:Set(i, text:byte(i)) end
    return b
end
if games then
    games:On("signed_in", function(how) if how == "yes" then games.unlock(Bytes("CgkI...EAIQAQ")) end end)
    games.start()
end
```

| Function | Gives | |
|---|---|---|
| `start()` | whether it began | Google signs the player in by itself as the app starts. This asks how it went: one `signed_in` follows, `"yes"` or `"no"` |
| `signed_in()` | true or false | The last answer |
| `sign_in()` | whether it began | Asks the player to sign in, for a button. One `signed_in` follows |
| `unlock(id)` | whether Google took it | The id is a `u8` Buffer. Google keeps it on the phone and sends it when there is a connection. False while nobody is signed in: try again after `signed_in` |
| `show()` | whether it began | Opens Google's list of the game's achievements. The game is paused while it is there |

There is one more event, `problem`, with a line for the log. `unlock` answers before Google has checked the id, so a wrong one shows up only in Android's own log.

Google's library asks a player who has no Play Games profile to make one, as the app starts. The manifest key `com.google.android.gms.games.SUPPRESS_GAME_PROFILE_CREATION` stops that; this plugin does not set it, as Google advises against it.
