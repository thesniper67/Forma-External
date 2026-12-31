# Forma External v1.4.2

Real external overlay for Roblox 0.751.0.7511608 (`version-dad5a61e875c45b3`).

Forma External is a separate process. It opens `RobloxPlayerBeta.exe` with
`PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION`, resolves the exe
base (with a `MEM_IMAGE` mapping fallback for stealth modules), reads the
DataModel / Players / VisualEngine view matrix using the Forma offsets, and
renders an ImGui DirectX 11 overlay on top of the Roblox window.

Features that need to live inside the Lua VM (hooks, remotes, GUI clicks,
character writes) are driven through the Forma module loopback bridge
(`%LOCALAPPDATA%\Forma\bridge-<pid>.json`, `POST /bridge`). The external
installs a small Lua agent once and pushes a config table to it whenever a
setting changes.

## Build

```
powershell -NoProfile -ExecutionPolicy Bypass -File build.ps1
```

Output: `build/bin/x64/Release/FormaExternal.exe` (uses the ImGui sources from
`../forma-module/third_party/imgui`).

## Run

1. Start Roblox (with the Forma module loaded for the Lua-backed features).
2. Run `FormaExternal.exe`.
3. `Right Ctrl` toggles the menu (click-through is disabled while the menu is open). Every bind is rebindable from the Keybinds tab by clicking it and pressing the key; `Insert` from older configs migrates to `Right Ctrl` automatically.
4. `End` unloads.

If more than one Roblox client is running the external attaches to the one with a
live DataModel (in game) rather than an idle app window.

`FormaExternal.exe --selftest` attaches, reads the game state once and writes
`%LOCALAPPDATA%\Forma\external-selftest.txt` (pid, base, DataModel, view matrix,
players, projected screen positions) then exits.

## Interface

The menu is a dark, card-based shell in the style of Orion: a title bar with the
Forma mark and attach status, a left sidebar (Home, Aimbot, Visuals, Movement,
Automation, Farming, State, Scripts, Dev, Keybinds, Settings), section cards with
toggle switches and sliders, and a footer with the local player and the menu key.
The light palette is available from Settings -> Dark theme.

## Features

- **Overlay**: corner boxes, box fill, snaplines, aim-target highlight (yellow
  bracket + arrow on the entity the aimbot would pick), aimbot FOV circle,
  crosshair, watermark (version, FPS, players, place id), toast notifications on
  hotkey toggles, dark/light theme, stream proof (excluded from capture),
  hide-when-Roblox-unfocused, Home tab with quick toggles and live status.
- **Visuals**: ESP boxes, names, health bars, armor bars, distance, team colors,
  skeleton, head dot, offscreen arrows, radar, player tracker, waypoints,
  fullbright, no fog, no flash/smoke, full map reveal, FOV changer, camera zoom
  unlock, third-person unlock, freecam, X-ray, chams, sound ESP, footstep ESP,
  projectile ESP, dropped item ESP, NPC ESP, boss ESP/timer, spectate player.
- **Combat**: aimbot (FOV, smoothing, head/torso bone, team check, sticky,
  visibility check, prediction, projectile aim), aim assist, triggerbot, silent
  aim (Lua), hitbox expander (Lua), melee reach (Lua), kill aura (Lua), auto
  block/parry/dodge, no recoil (Lua), auto equip best (Lua), rapid fire, auto
  reload, auto heal, auto potion, instant respawn.
- **Movement**: walkspeed, jump power, high jump, moon jump, infinite jump, fly,
  noclip, bunny hop, ladder speed (Lua), anti-fling, anti-ragdoll, no fall
  damage, gravity, slow motion, desync/fake lag (Lua), anti-kick (Lua),
  teleport to waypoint / player / cursor.
- **Automation / farming**: auto clicker, anti-AFK, auto press key, tool spam,
  spinbot, animation speed, emote spam, auto parkour, macro recorder/player,
  auto farm, auto collect, item magnet, auto interact/prompts, auto quest,
  auto claim daily, auto buy, auto upgrade, auto roll, auto hatch, auto rebirth,
  auto sell, auto trade, rejoin, server hop.
- **State / economy**: god mode, stat editor, name spoof, skin changer, dupe
  held tool, spawn tool copy, chat/admin command sender.
- **Dev**: remote spy, remote fuzzer, script dumper, save instance, model
  grabber, Lua script box, bridge status/output viewer.
- **Utility**: FPS/ping display, inventory viewer, config save/load
  (`%LOCALAPPDATA%\Forma\external-config.json`, also saved whenever the menu
  closes), waypoints, keybind editor with click-to-bind capture.

## Offsets

`src/offsets.hpp` holds the offsets for `version-dad5a61e875c45b3`
(0.751.0.7511608; Credoxy 3.8.9 dump + FormaModule client offsets). Re-dump and
update when Roblox updates.
