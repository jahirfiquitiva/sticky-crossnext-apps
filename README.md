# Sticky CrossNext apps

Apps for [Sticky CrossNext](https://github.com/jahirfiquitiva/sticky-crossnext), the CrossNext firmware for the Seeed reTerminal Sticky. You download them on the device from **Settings > Connectivity > App Store**, and they open from **Games** or **Apps** without flashing a new firmware.

## These apps are not mine

Except for Weather, which was written here, I did not make these apps and I don't own them. Each one was made by the person credited below, in their own repository and under their own license. This repository only adapts them to the Sticky CrossNext app interface, so they can be downloaded instead of built into the firmware. The code written here, such as each app's screen, the kit and the scripts, is under the MIT license in [LICENSE](LICENSE), and each app's original code keeps its creator's license.

Where possible, an app includes its creator's code unchanged from their repository, and only the screen code that connects it to the firmware is written here. If you made one of these apps and would like it changed or removed, please open an issue.

Each app's shelf icon comes from its original repository where it has one, as the PocketPlay games and the sticky-toybox tools do. The other apps use [Lucide](https://lucide.dev) icons (ISC license), turned into the shelf's 32 by 32 format with `scripts/app-icon.py`.

| App | Creator | Original repository | License |
| --- | --- | --- | --- |
| Bingo Caller | [Srijith](https://github.com/jsrijith) | [PocketPlay](https://github.com/jsrijith/pocketplay) | MIT |
| Blackjack | [z4b333](https://github.com/z4b333) | [sticky-toybox](https://github.com/z4b333/sticky-toybox) | MIT |
| Book of Answers | [limengdu](https://github.com/limengdu), with answers from [DBinK](https://github.com/DBinK) | [reTerminal_Sticky_Bunny](https://github.com/limengdu/reTerminal_Sticky_Bunny), [The-Book-of-Answers-Interpreter](https://github.com/DBinK/The-Book-of-Answers-Interpreter) | MIT, answers under Apache 2.0 |
| Coin Flip | [z4b333](https://github.com/z4b333) | [sticky-toybox](https://github.com/z4b333/sticky-toybox) | MIT |
| Codebreaker | [z4b333](https://github.com/z4b333) | [sticky-toybox](https://github.com/z4b333/sticky-toybox) | MIT |
| Decision Picker | [z4b333](https://github.com/z4b333) | [sticky-toybox](https://github.com/z4b333/sticky-toybox) | MIT |
| Dice Roller | [Srijith](https://github.com/jsrijith) | [PocketPlay](https://github.com/jsrijith/pocketplay) | MIT |
| Geometry Tutor | [The Sticky OS contributors](https://github.com/Sticky-OS) | [sticky-os](https://github.com/Sticky-OS/sticky-os) | MIT |
| Handwriting Pad | [limengdu](https://github.com/limengdu) | [reterminal_sticky_handwriting_pad](https://github.com/limengdu/reterminal_sticky_handwriting_pad) | MIT |
| Higher or Lower | [z4b333](https://github.com/z4b333) | [sticky-toybox](https://github.com/z4b333/sticky-toybox) | MIT |
| Lights Out | [Srijith](https://github.com/jsrijith), with puzzles from [Omer Faruk Inel](https://github.com/omer-faruq-xteink) | [PocketPlay](https://github.com/jsrijith/pocketplay), [touch-licorice-apps](https://github.com/omer-faruq-xteink/touch-licorice-apps) | MIT |
| Memory | [z4b333](https://github.com/z4b333) | [sticky-toybox](https://github.com/z4b333/sticky-toybox) | MIT |
| Nonogram | [Srijith](https://github.com/jsrijith), with puzzles from [Omer Faruk Inel](https://github.com/omer-faruq-xteink) | [PocketPlay](https://github.com/jsrijith/pocketplay), [touch-licorice-apps](https://github.com/omer-faruq-xteink/touch-licorice-apps) | MIT |
| One Clue | [Srijith](https://github.com/jsrijith) | [PocketPlay](https://github.com/jsrijith/pocketplay) | MIT |
| Random | [z4b333](https://github.com/z4b333) | [sticky-toybox](https://github.com/z4b333/sticky-toybox) | MIT |
| Think Alike | [Srijith](https://github.com/jsrijith) | [PocketPlay](https://github.com/jsrijith/pocketplay) | MIT |
| Tic-Tac-Toe | [Srijith](https://github.com/jsrijith) | [PocketPlay](https://github.com/jsrijith/pocketplay) | MIT |
| Timer | [z4b333](https://github.com/z4b333) | [sticky-toybox](https://github.com/z4b333/sticky-toybox) | MIT |
| Tower of Hanoi | [z4b333](https://github.com/z4b333) | [sticky-toybox](https://github.com/z4b333/sticky-toybox) | MIT |
| Weather | [Jahir Fiquitiva](https://github.com/jahirfiquitiva), inspired by [estebangel-crypto](https://github.com/estebangel-crypto)'s app and [@loitq07](https://github.com/loitq07)'s version of it | [sticky-weather](https://github.com/estebangel-crypto/sticky-weather), [CrossNext-for-Sticky](https://github.com/loitq07/CrossNext-for-Sticky) | MIT, for the code written here. Icons from [Lucide](https://lucide.dev), ISC |

If you enjoy an app, please star its original repository, since that is where the work was done.

Most of these apps were chosen from the ones [@loitq07](https://github.com/loitq07) offers in the App Store of [CrossNext for Sticky](https://github.com/loitq07/CrossNext-for-Sticky), which first brought them to the Sticky. This repository builds them again from their creators' code, because [@loitq07](https://github.com/loitq07)'s app files only run on his firmware.

## Downloading apps

The catalog is built into Sticky CrossNext. On the device, open **Settings > Connectivity > App Store** and tap **Get apps and games**, then pick one and download it. Games show up in **Games** and apps in **Apps**.

## Getting the apps from their sources

`sources.tsv` lists each original repository and the commit the apps here are built from. To get them:

```bash
./scripts/fetch-sources.sh
```

That clones every repository into `sources/`, at the listed commit. To see which ones have changed since:

```bash
./scripts/fetch-sources.sh --check
```

To update an app to its creator's latest version, change its commit in `sources.tsv`, fetch again and build.

## Building

Building needs the Xtensa compiler that PlatformIO installs with the ESP32 platform, so building the firmware once is enough to have it.

```bash
./scripts/build.sh
```

Each app in `apps/` becomes `dist/<app>.elf`. GitHub Actions builds every app on each push, and pushing a version tag such as `v1.1.0` attaches them to that tag's release and publishes them to the `downloads` branch. The catalog downloads them from that branch, because a release link redirects twice and each redirect makes the Sticky wait for another secure connection.

## Writing an app

An app includes `sdk/StickyAppApi.h` and exports `sticky_app()`, which returns its `StickyApp`. The header documents every call. The apps here set `api_version` to the oldest interface version that has every call they use, so they also run on firmware that has not been updated: 1 unless they need `paragraph` or `ask_text`, which came in version 2, or `keep_awake` and `sound`, which came in version 3. It is a copy of `src/sticky_apps/StickyAppApi.h` in the firmware, so the two need to change together.

Set the app's version with `STICKY_APP_VERSION("1.0.0")`, and use the same version in `catalog/catalog.json`. The App Store reads the version from each downloaded file, so it can show when an app has an update.

Set whether it's a game or an app with `STICKY_APP_TYPE("game")` or `STICKY_APP_TYPE("app")`, once at file scope. The firmware moves the file to `/games` or `/apps` to match, so it shows in **Games** or **Apps**. An app without a type stays in the folder it was copied to.

Name it on the shelf with `STICKY_APP_TITLE("Tower of Hanoi")`, once at file scope, in up to 32 characters. It is optional: without it, the shelf names the app after its file, so `tower-of-hanoi.elf` shows as "Tower of hanoi".

The firmware's libc exports only a few functions to apps, such as `memset`, `memcpy`, `strlen` and `malloc`. There is no `snprintf`, `memmove` or C++ runtime, so `kit/sticky_kit.h` has what the apps here share: joining text and numbers, `memmove`, a random number generator, and drawing triangles, symbols and playing cards.
