<div align="center">

<img src="data/gitvis.svg" width="128" alt="GitVis logo">

<h1>GitVis</h1>

<p>Your repository as a live timeline: who builds what, and what needs you.</p>

<p>
  <a href="#quick-start"><img src="https://img.shields.io/badge/platform-Linux%20%7C%20macOS-333333?style=flat-square" alt="Platform: Linux and macOS"></a>
  <a href="#quick-start"><img src="https://img.shields.io/badge/display-Wayland%20%7C%20Metal-4c7df0?style=flat-square" alt="Display: Wayland and Metal"></a>
</p>

<p>
  <a href="#build-from-source"><img src="https://img.shields.io/badge/built%20with-Blood%200.0.19-b3261e?style=flat-square" alt="Built with Blood 0.0.19"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-2ea043?style=flat-square" alt="License: MIT"></a>
</p>

<p>
  <a href="#quick-start"><strong>Install</strong></a> ·
  <a href="#features">Features</a> ·
  <a href="#limits">Limits</a> ·
  <a href="https://github.com/tristonarmstrong/gitvis/issues">Report a bug</a>
</p>

<img src="docs/readme/timeline.webp" width="100%" alt="GitVis window with the strip Needs you, colored branch lines and pull request cards on a timeline">

</div>

## About

GitVis shows a GitHub repository as a vertical timeline that moves while the team works.
You see each branch, push, check, review and merge, and the pull requests that wait for you.
It is a native app for Linux and macOS, written in [Blood](https://github.com/anomalyco/blood).

GitVis is an early prototype. It only reads from GitHub and changes nothing there.

## Features

<table>
  <tr>
    <td width="50%" valign="top">
      <img src="docs/readme/all.webp" width="100%" alt="Timeline with more than 20 colored branch lines next to each other">
      <p><strong>Every color is a branch</strong><br>A solid line is work that happened. A dashed line is a pull request that waits. An avatar shows the person.</p>
    </td>
    <td width="50%" valign="top">
      <img src="docs/readme/review.webp" width="100%" alt="Open pull request beside the timeline, with its text, checks and changed lines">
      <p><strong>Read a pull request in place</strong><br>The panel shows the text, the checks and the changed lines. The timeline stays beside it.</p>
    </td>
  </tr>
  <tr>
    <td width="50%" valign="top">
      <img src="docs/readme/merge.webp" width="100%" alt="Animation: the color of a branch runs into main, and a check mark falls to its place on the timeline">
      <p><strong>Watch a merge</strong><br>The color runs up to main. Then the merge falls to its place in the past, and the branch becomes gray.</p>
    </td>
    <td width="50%" valign="top">
      <img src="docs/readme/send-back.webp" width="100%" alt="Pull request panel with a text field that asks what the author must change">
      <p><strong>Decide</strong><br>Accept, merge, or send back with a reason. Each decision has an Undo. This works in the sample project only.</p>
    </td>
  </tr>
</table>

- **Watched before.** The start screen lists your repositories, with what is new since your last visit.
- **Needs you.** One strip shows what waits for you: a review, a failed check, a change, a merge, a mention or an assignment. An assignment stays until the pull request closes, and a mention stays until you answer.
- **Live.** GitVis asks GitHub for news every 15 seconds. New events wait while you read older ones.
- **Quiet.** At most 7 branches show at first. One button shows the others. Comments of bots stay out.
- **Sound.** Each action and event has its own short sound. No sound plays in the same form two times in a row.

## Quick start

GitVis has no release download. You build and install it from the source.
First install the [requirements](#build-from-source).

```sh
git clone https://github.com/tristonarmstrong/gitvis.git
cd gitvis
./install.sh                 # builds and installs to ~/.local, without sudo
gitvis                       # opens the list, with a sample project
```

To see a real repository, log in to GitHub with [`gh`](https://cli.github.com) one time. GitVis uses this login and does not store it.

```sh
gh auth login
gitvis OWNER/NAME            # a repository that you can read
```

You can also type the name, or paste a GitHub link, in the start screen. Press Escape to go back to the list.

| Command | Function |
|---|---|
| `gitvis` | Open the list of repositories, with the sample `rider-app` at the end |
| `gitvis --busy` | Open the sample with 12 people and more than 30 branches |
| `gitvis OWNER/NAME` | Show a GitHub repository, read-only. A GitHub link works too |
| `gitvis --update` | Install the newest release |
| `gitvis --version` | Show the version |
| `gitvis --sounds DIR` | Write all sounds as WAV files |
| `./install.sh --remove` | Remove GitVis |

If the shell does not find `gitvis`, add `~/.local/bin` to your `PATH`.

## Updates

GitVis looks for a new [release](https://github.com/tristonarmstrong/gitvis/releases) at the start and each 6 hours. It needs no GitHub login for this.
If there is one, the head shows a button. GitVis downloads the release, compares its checksum, and replaces the installed copy. Then it asks you to restart.
A copy that you start from `build/` does not update.

## Build from source

You need:

- Linux on aarch64 or x86_64, with systemd and a Vulkan driver, or macOS 15 or newer on Apple silicon
- [Blood](https://github.com/anomalyco/blood/releases) 0.0.19 and Clang. Linux needs Clang 19 or newer
- On Linux: `curl`, `unzip` and `pkg-config`
- `gh`, only for real repositories

<details>
<summary>Development packages for Fedora, Debian and Arch</summary>

```sh
# Fedora
sudo dnf install wayland-devel libxkbcommon-devel libxcb-devel harfbuzz-devel freetype-devel fontconfig-devel dbus-devel
# Debian
sudo apt install libwayland-dev libxkbcommon-dev libxcb1-dev libxcb-randr0-dev libharfbuzz-dev libfreetype-dev libfontconfig-dev libdbus-1-dev
# Arch
sudo pacman -S wayland libxkbcommon libxcb harfbuzz freetype2 fontconfig dbus
```

</details>

```sh
./build.sh
build/gitvis
```

On macOS, a newer Blood can be your default. Run `blood toolchain install 0.0.19` one time, and the scripts select it.
`./install.sh` also makes `~/Applications/GitVis.app` there.

On Linux, the first build downloads one file, the GPU library [wgpu-native](https://github.com/gfx-rs/wgpu-native), and checks its checksum.

## Limits

- GitVis reads only GitHub. It loads the 40 pull requests with the newest activity.
- GitVis keeps the list and the last answer of GitHub for each repository in `~/.local/state/gitvis`. This includes data of private repositories.
- Accept, Merge and Send back work only in the sample. For a real repository, a button opens the pull request on GitHub.
- We ran it only on Linux aarch64 with GNOME on Wayland, and on macOS with Apple silicon. Linux x86_64 and X11 are not tested.
- The theme is dark, and sound is always on.

## Contributing

Report bugs and ideas in [Issues](https://github.com/tristonarmstrong/gitvis/issues).
Read [AGENTS.md](AGENTS.md) for the packages and the design rules.
Run the tests of the package that you change:

```sh
tools/b test pkg/flow/
tools/b test pkg/github/
tools/b test pkg/sound/
tools/b test pkg/update/
tools/b test app/ --engine vm
```

## Acknowledgments

- `pkg/ui` and `pkg/abi` are copies from [Blood](https://github.com/anomalyco/blood), with small changes. Their license is [MIT](pkg/ui/LICENSE-blood).
- The style of the sounds comes from [blood-lang.org](https://blood-lang.org). See the [notice](pkg/sound/THIRD-PARTY.md).
- [wgpu-native](https://github.com/gfx-rs/wgpu-native) draws the window.

## License

[MIT](LICENSE)
