# 1337 NETRUNNERS

Cyberpunk netrunner RPG written in modular C11 with raylib, rendered on a crisp `640x360` realistic pixel-art virtual framebuffer for both **WebAssembly (Browser / GitHub Pages)** and **Native Linux/Windows Desktop**.

## Highlights
- **Realistic Atmospheric Pixel Art**: Virtual `640x360` point-filtered framebuffer (exact 2x at 720p, 3x at 1080p) featuring embedded realistic cyberpunk pixel-art scenes, 4 character origin portraits, 4 live CCTV surveillance locations, top-down Night City tactical map, parallax rain, aerial spinner traffic, CRT scanlines, and custom pixel icons.
- **Modular C11 Architecture**: Clean separation across core engine (`game`, `gfx`, `ui`, `assets`, `audio`, `data`), screens (`screen_menu`, `screen_creation`, `screen_desktop`), and interactive desktop apps (`app_terminal`, `app_cameras`, `app_hub`).
- **Self-Contained Assets**: All PNG pixel-art assets in `assets/art/` are packed into `src/assets_data.c` via `tools/pack_assets.py` so both the native binary and the WebAssembly bundle work with zero external file path issues.
- **Playable Netrunner Loop**:
  - **Character Creation**: 4 origins (*Corporate Heir*, *Academic*, *Criminal*, *Private-Corp Police*) with realistic pixel portraits, stats, and 36 origin-specific starting gear choices.
  - **Fictional OS Desktop**: Switch between **NightLinux 6.8** (tiling top bar) and **NightOS 11** (bottom taskbar) in Options.
  - **Messages**: Encrypted fixer contracts with progression, payouts (`ED`), and Street Cred.
  - **Watchdog (CCTV)**: 4 live surveillance feeds with pan/zoom, Night-Vision / Thermal / Decrypt filters, patrolling drones, and interactive target scanning for intel bonuses.
  - **City Grid**: Interactive Night City network map with animated fiber packets and direct node jack-in.
  - **Terminal & Breach Protocol**: Working fictional OS shell (`help`, `scan`, `status`, `whoami`, `breach <0-5>`) plus a playable hex-matrix ICE-cracking minigame.
  - **Onion-X (Darknet)**, **NetFlow (Browser)**, and **Trace/ID (Dossier)**: Upgrade cyberdeck RAM/ICE/Stealth, scrub trace heat, read dynamic city news, and track faction standings.

## Controls
- **Mouse**: Full click & hover support across all menus, desktop icons, CCTV controls, City Grid nodes, and Breach matrix cells.
- **Keyboard**:
  - `W/S` or `Up/Down`: Navigate lists and menus
  - `A/D` or `Left/Right`: Cycle loadout/options, pan CCTV, navigate Breach grid
  - `Enter` / `Space`: Confirm / Open / Hold to scan CCTV target
  - `Esc` / `Tab`: Back / Close active app window
  - `1-4`, `F`, `Z` (in Watchdog CCTV): Switch camera, cycle filter, toggle zoom

## Project Structure
```text
assets/art/          Source realistic pixel-art PNGs
tools/pack_assets.py Packs PNGs into embedded C byte arrays
include/             Modular C11 headers (config, types, assets, gfx, ui, data, audio, game, screens)
src/                 Modular C11 engine, screens, and desktop apps
web/shell.html       Responsive pixel-crisp WebAssembly browser shell
```

## Local Desktop Build
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/netrunners
```

## WebAssembly Build
```sh
emcmake cmake -S . -B build-web -DCMAKE_BUILD_TYPE=Release
cmake --build build-web -j
```
Pushing to `main` automatically builds both the WebAssembly game (deployed to GitHub Pages) and the native Linux executable via `.github/workflows/deploy-pages.yml`.
