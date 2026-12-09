# HEADS UP!
Before you download this, Make sure to get the API at https://github.com/thegameplay056-lang/ReplayBot-api

# Replay Bot

A Geometry Dash Geode mod project for instant gameplay clips.

## Planned behavior

- Start a rolling recording when a level begins.
- Stop capture when the level ends or the player exits.
- Save the previous 120 seconds when the configured clip keybind is pressed.
- Capture the Geometry Dash game image and game audio only.
- Save exported clips in Replay Bot's cache directory.

## Target platforms

- macOS
- Android 64-bit

Windows support is deferred and may be added in a future release. iOS is not a target.

## Current status

This is the initial Geode project scaffold. It currently logs that Replay Bot loaded
and checks the ReplayBot API capability flags. It does **not** record video or audio:
the API is still a scaffold and all capture capabilities are currently unavailable.
The rolling buffer, capture backends, and clip export still need to be implemented.

## Build

GitHub Actions builds the macOS and Android 64-bit targets using
geode-sdk/build-geode-mod@main. The workflow combines successful platform builds
into a .geode package artifact.
