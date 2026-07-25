# Changelog

All notable changes to TrueHeight are documented here.
Format based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/);
versioning follows [Semantic Versioning](https://semver.org/).

## [0.1.0] — 2026-07-25

First public release.

### Added
- Automatic SteamVR floor-height lock: continuously offsets the vertical origin
  of the standing tracking universe so the HMD stays at a fixed height above the
  play-area floor.
- Works at the chaperone level, so it applies to **every** SteamVR title and any
  headset that connects to SteamVR (Quest via Link / Virtual Desktop / ALVR,
  Index, Vive, Pico, ...). No game mods, no injected DLLs.
- Console status display: live height, applied offset and lock state.
- `config.ini` with target height, smoothing time, deadzone, max correction
  speed, `only_when_worn`, `restore_on_exit` and `invert`.
- Global hotkeys — **F7** reload config, **F8** pause/resume, **F9** restore the
  real calibrated floor.
- `--register` / `--unregister` to auto-start with SteamVR through
  `trueheight.vrmanifest`.
- Floor is restored automatically on a clean exit.

### Known issues
- The chaperone grid can flash briefly during large corrections (e.g. the
  initial lock-on while seated).
- The correction direction was derived analytically rather than measured on
  hardware. If the floor runs away instead of locking, set `invert=true`.

[0.1.0]: https://github.com/PolBarreiro/TrueHeight/releases/tag/v0.1.0
