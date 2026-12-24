# N2Engine plugins

Native plugins for [N2Engine](https://github.com/EpicNicks/N2Engine) that any game can take. The engine itself knows nothing about them, and a game that doesn't list one gets nothing of it.

| Plugin | What it does | You also need |
|---|---|---|
| [steamworks](plugins/steamworks) | Steam achievements and rich presence | The Steamworks SDK |

`plugins.json` holds the same list for tools.

## Using one

Copy its folder to your project's `plugins/<name>/`, list it under `build.plugins` in `project.n2proj`, and build with `--allow-plugins`. Each plugin's README has the rest. How plugins work: [`docs/scripting-lua.html#native-plugins`](https://github.com/EpicNicks/N2Engine/blob/master/docs/scripting-lua.html) in the engine. An `n2build plugins add` command is planned in [N2Engine#614](https://github.com/EpicNicks/N2Engine/issues/614).

**A plugin is native code with your game's full rights.** Read it before you build it.

## Adding one

- A folder `plugins/<name>/` with `CMakeLists.txt`, sources, a README and an entry in `plugins.json`.
- **Only files you may publish.** No SDK headers, libraries or DLLs of someone else's, unless their licence allows it in a public repository. A wrapper takes the path of the developer's own copy.
- It builds without the SDK, as a stub that answers "not available". CI builds that stub.
- No binaries. `scripts/check.py` refuses them.

## Licence

MIT, see [LICENSE](LICENSE). It covers this repository's own code, not the SDKs that plugins wrap.
