# The launcher

One window for the five games: play, add a copy, rebuild. It holds no game code or data.

| Part | What |
|---|---|
| `ui/index.html` | every screen; no libraries, no network |
| `ui/img/` | crops of this project's own screenshots (`docs/screenshots/`) |
| `mac/main.m` | the Mac window (Cocoa, WebKit): file dialogs, dropped files, running the build, opening the games |
| `mac/make_app.sh` | makes the app from a kit |
| `../mac/launcher_copy.py` | says what a file is (disc, game folder, patch); puts a disc and its patch together |
| `../installer/install.sh` | the build itself, run without its own dialogs (`NFSPC_NO_UI=1`) |

Page to window, `send({cmd, ...})`: `ready`, `selected {game}`, `pick {cdFor?, game?}`, `install {game, src | rebuild | disc + patch, cd?}`,
`stop`, `play {game}`, `reveal {what: saves | app | log | licenses, game?}`, `open {url}`, `tools`, `drag`, `zoom`.

Window to page, `nfs.event({type, ...})`: `state {games, selected, tools, version}`, `over {on}`, `checking {path}`,
`identified {kind, game, name, path, missing, message}`, `cd {game, src, path}`, `tools`, `progress {stage, pct, text}`,
`done {ok, error}`, `failed {error, game}`.

`tests/launcher_ui_test.py` opens every screen in a browser (needs Playwright).
