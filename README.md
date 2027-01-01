# N2Engine plugins

Native plugins for [N2Engine](https://github.com/EpicNicks/N2Engine) that any game can take. The engine itself knows nothing about them, and a game that doesn't list one gets nothing of it.

| Plugin | What it does | You also need |
|---|---|---|
| [admob](plugins/admob) | Full-screen ads on Android, with the consent form | An AdMob account; Google's test ids work without one |
| [game-center](plugins/game-center) | Achievements of Apple's Game Center on iOS. Never run yet | An app in App Store Connect |
| [keep-awake](plugins/keep-awake) | An Android phone's screen stays on while the game asks for it | |
| [play-games](plugins/play-games) | Achievements of Google Play Games on Android | A game in the Play Console |
| [safe-area](plugins/safe-area) | How much of an Android phone's screen the camera and the bars cover. Newer engines can tell a script themselves | |
| [steamworks](plugins/steamworks) | Steam achievements and rich presence | The Steamworks SDK |
| [store](plugins/store) | One product on Google Play that is bought once and kept | An app in the Play Console |

`n2plugins.json` holds the same list for `n2build`, with the commit of each version.

## Using one

From the engine's folder:

```sh
node tools/n2build/n2build.mjs plugins list --available --project <your game>
node tools/n2build/n2build.mjs plugins add steamworks --project <your game>
```

This copies the plugin's latest version into the game's `plugins/<name>/`, lists it in `project.n2proj` and records the commit and every file's hash. It builds nothing: the game's build does that, with `--allow-plugins`. If your engine says that no plugin repository is set, add `--repository https://github.com/EpicNicks/N2Engine-Plugins.git`.

Each plugin's README has the rest. How plugins work: [`docs/scripting-lua.html#native-plugins`](https://github.com/EpicNicks/N2Engine/blob/master/docs/scripting-lua.html) in the engine.

**A plugin is native code with your game's full rights.** Read it before you build it.

## Adding one

- A folder `plugins/<name>/` with `CMakeLists.txt`, sources, a README, an `n2plugin.json` (`name`, `version`, `licence`, `abi`, `platforms`) and an entry in `n2plugins.json`.
- **A version is a commit, and never changes.** Commit the plugin with its new `version` first. Then, in a second commit, add that version with the first commit's full hash to `n2plugins.json` and make it `latest`. Merge the pull request with a merge commit: squashing or rebasing makes other commits, and `scripts/check.py` then refuses the index.
- **Only files you may publish.** No SDK headers, libraries or DLLs of someone else's, unless their licence allows it in a public repository. A wrapper takes the path of the developer's own copy.
- It builds without the SDK, as a stub that answers "not available". CI builds that stub.
- No binaries. `scripts/check.py` refuses them.

## Licence

MIT, see [LICENSE](LICENSE). It covers this repository's own code, not the SDKs that plugins wrap.
