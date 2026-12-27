# GitVis

A native prototype that shows a repository as a live timeline. Blood 0.0.19. The data is a real GitHub repository (read-only) or the invented `rider-app`.

- `pkg/flow`: the events, the pull request rules, the layout (events to rows and lanes) and the sample. It has no UI types.
- `pkg/github`: loads a repository through the program `gh` (one GraphQL request) and the files of a pull request. `gh` keeps the login.
- `app`: the window. `live.blood` has the worker that loads every 15 seconds. `state.blood` has the messages, `timeline.blood` the lanes and cards, `panel.blood` the pull request view, `pick.blood` the list of repositories, `loading.blood` the gray rows of the first load, `store.blood` the saved files.
- `pkg/sound`: `cues.blood` makes the sounds with `audio.sfx` from Blood. `c/speaker.c` mixes them and plays them through ALSA (Linux) or an Audio Queue (macOS).
- `pkg/update`: the version, and the update from the releases on GitHub with `curl`. The shell scripts are in `update.blood`.
- `pkg/ui`, `pkg/abi`: copies from `~/Projects/hemoshot` without tests. Do not edit them. One exception, approved by the user: `ui_gpu_resize` in `pkg/ui/linux/wgpu_linux.c` builds the surface of a window only with the next frame. Keep it when you copy again.

## Commands

- Build: `./build.sh`, then `build/gitvis` or `build/gitvis --busy`.
- macOS: `tools/b` selects Blood 0.0.19, because 0.0.25 refuses `pkg/ui/package.blood`. `GITVIS_PATH` in `Info.plist` tells an app from Finder where `gh` is.
- For a test of `install.sh`, set `PREFIX` and, on macOS, `APPS` to scratch folders.
- Install for this user, with the icon and the app menu entry: `./install.sh`. Remove: `./install.sh --remove`.
- `build/gitvis` opens the list of repositories. The sample `rider-app` is its last row.
- Real repository: `build/gitvis OWNER/NAME`, and `build/gitvis --shots DIR OWNER/NAME` for pictures.
- Tests: `tools/b test pkg/github/`, `tools/b test pkg/flow/`, `tools/b test pkg/sound/`, `tools/b test pkg/update/`, and `tools/b test app/ --engine vm`. The native engine does not find `libwgpu_native.so`.
- A real update with a local server: `tools/test-update.sh`. Run it after a change in `pkg/update` or in the scripts of `tools`.
- A release: change the version in `pkg/update/update.blood` and `app/package.blood`, merge, then push the tag `vX.Y.Z`. The mirror brings the tag to GitHub, and `.github/workflows/release.yml` builds and publishes. Only the user makes a release.
- Sounds as WAV files: `build/gitvis --sounds DIR`.
- Pictures without a display: `build/gitvis --shots DIR`. It sends real clicks at fixed positions (`app/shots.blood`).

## Rules

- The color of a line tells the branch. An avatar tells the person.
- In the sample, the state of a pull request comes only from events (`Repo.record`). In a real repository, it comes from GitHub (`Repo.take`).
- An update starts only with a click or with `--update`. A look for one that fails shows nothing. The names of the archives and `SHA256SUMS` are a contract with the installed copies, so do not change them.
- GitVis changes nothing on GitHub. `record` refuses all actions when `Repo.live` is true.
- A load adds only events with a new id. Comments of bots do not show. Main shows the merge of each branch, also without a lane.
- "Needs you" has one card for each pull request, with the strongest reason (`Repo.needs`). An assignment comes last, stays until the end, and also shows for a draft. A mention stays until the user writes something after it. Mentions of bots do not count.
- The newest 40 pull requests are not enough for "Needs you", so searches find all open ones that are about the user (`mine` in `github.fetch`): in the large loads, and in each fourth small load. The first screen counts with the same reasons (`parse_waiting`). Change both together.
- The old events of a pull request that comes late go to their place in time (`Repo.take`), so they do not look new.
- Accept and Merge are two steps. Send back needs a reason.
- New events wait while the user reads older rows.
- Use the widgets and colors of `ui.kit`. Make a control only if the kit has none. Exception: Accept and Merge are green, because the primary button of the kit is red.
- The list of repositories is a timeline too: the field is above "now", the visits are below it, the newest first. A removed repository has Undo. After that, its saved answer goes too.
- A repository goes into the list when the user asks for it, not when the answer comes. A name that GitHub does not have goes out again.
- In a real repository, each commit on main has its own row. Some projects, such as `torvalds/linux`, have no pull requests.
- The first load has two steps at the same time: 5 pull requests (about 1 s), then 40 (5 to 7 s). Gray rows and growing lines show until the first answer.
- A repository from the list opens at once with the answer of the last visit, a little dark. It becomes bright when the new answer is here.
- While a repository loads, the head shows the pill "Syncing" and a light runs along its lower edge. Then the pill shows the result for 4 seconds, for example "12 new since your last visit". The small loads every 15 seconds show nothing.
- The files are in `$XDG_STATE_HOME/gitvis` or `~/.local/state/gitvis`: `watched.json` and one answer for each repository. For a test, set `XDG_STATE_HOME` to a scratch folder.
- In a real repository, the color of a branch comes from the number of its pull request, so it is the same after each load.
- The theme is dark. Sound, live events and the wide spacing are always on. Do not add switches for them.
- The layout is our own: the strip "Needs you", cards in the timeline, and a panel at the side. The video from the user gives ideas only. Do not copy it.
- Each decision shows a message with Undo for 7 seconds.
- All branch lines are one layer behind the rows (`app/lines.blood`). A light runs up each line that is not finished. A new branch grows out of main. At a merge, the color fills the dashed line up to main (`State.landing`, 0.6 s). Then the point falls from its ring through "now" to its row, and the line becomes gray. A request that is sent back falls in the same way. An open pull request makes the other lines weak.
- The dashes move up to main all the time. The canvas of Blood cannot move dashes, so the timer `march` draws the window 30 times a second while a request waits.
- A solid line is work that happened. A dashed line is a request that waits: it goes from the newest row of the branch, over the line "now", around a corner to an open ring on main (`app/ahead.blood`). It has no light. A request that was sent back is solid again. A thin line ties a ring or a node to its request. Lines turn with round corners, not with curves.
- Changes move with the springs of `ui.motion`. `draw` reads `v.width()` and `v.height()`, so a new size draws in one frame.
- The panel opens and closes with a quick paper sound without notes (`.Open` and `.Close` in `cues.blood`, only `air`). The user does not want a playful note there.
- The sounds follow the style of blood-lang.org, as the user asked: dry, short, no echo, filtered air with a small tone that falls, and warm low D minor notes for a result. The recipes come from the site (MIT, `pkg/sound/THIRD-PARTY.md`).
- Each sound has one meaning, and it never plays in the same form two times in a row. The notes, the time and the level change. Hover and scroll make no sound.
- Live events are quiet and have no end. Only a new need of the user plays the sound for attention.
- At most 7 branches show, but a branch that needs the user always shows.
