# Custom Main Levels (Geode mod)

For Geometry Dash 2.2091 and Geode 6.1.0 or newer.
This is source code. It must be built into a `.geode` file before the game can load it.

## Build with GitHub (no tools to install)
1. Create a new GitHub repository.
2. Upload everything in this folder, so `mod.json` is at the top level.
   Make sure the hidden `.github` folder is included.
3. Open the **Actions** tab and wait for "Build Geode Mod" to finish.
4. Download **Build Output** and unzip it to get the `.geode` file.
5. Put the `.geode` file in your Geode mods folder and restart the game.

## Build on your computer
Install the Geode CLI, SDK and a C++23 compiler (see docs.geode-sdk.org), then run:

    geode sdk install-binaries
    geode build

## Before sharing
Change `id` and `developer` in `mod.json`.

## Test checklist
- Add a level with a built-in song, then one with a custom song.
- Scroll through level select in both directions.
- Play, quit from the pause menu, and finish a level.
- Remove a level, and delete an added level from your saved levels.

## Limits
- Works with downloaded online levels, not unpublished editor levels.
- Daily, weekly and gauntlet levels can't be added.
- Stars and progress stay those of the original online level.
