# Replay Bot

A cross-platform Geometry Dash Geode mod project for instant gameplay clips.

## Planned behavior

- Start a rolling recording when a level begins.
- Stop capture when the level ends or the player exits.
- Save the previous 120 seconds when the configured clip keybind is pressed.
- Capture the Geometry Dash game image and game audio only.
- Save exported clips in Replay Bot's cache directory.

## Target platforms

- Windows
- macOS (Intel and Apple Silicon, subject to the installed Geode/game build)
- Android
- Linux where supported by Geode

iOS is intentionally not a build target.

## Current status

This is the initial Geode project scaffold. It only logs that Replay Bot loaded.
It does **not** record video or audio yet. Capture APIs differ by operating system,
so those implementations will be added behind a shared interface and tested per
platform rather than pretending one backend works everywhere.

## Build

Use the Geode SDK version matching the Geode installation you are targeting.
The GitHub Actions workflow uses `geode-sdk/build-geode-mod@main`.
