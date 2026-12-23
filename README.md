# Forma External

Real external overlay for Roblox 0.751.0.7511602 (`version-c1f9d027352b4852`).

Forma External is a separate process. It opens `RobloxPlayerBeta.exe` with
`PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION`, resolves the exe
base (with a `MEM_IMAGE` mapping fallback for stealth modules), reads the
DataModel / Players / VisualEngine view matrix using the Forma offsets, and
renders an ImGui DirectX 11 overlay on top of the Roblox window.

## Build

```
powershell -NoProfile -ExecutionPolicy Bypass -File build.ps1
```

Output: `build/bin/x64/Release/FormaExternal.exe` (uses the ImGui sources from
`../forma-module/third_party/imgui`).

## Run

1. Start Roblox.
2. Run `FormaExternal.exe`.
3. `Insert` toggles the menu (click-through is disabled while the menu is open).
4. `End` unloads.

`FormaExternal.exe --selftest` attaches, reads the game state once and writes
`%LOCALAPPDATA%\Forma\external-selftest.txt` (pid, base, DataModel, view matrix,
players, projected screen positions) then exits.

## Features

- **Visuals**: ESP boxes, names, health bars, distance, team colors, skeleton,
  head dot, offscreen arrows, radar, player tracker, waypoints, fullbright,
  no fog, FOV changer, camera zoom unlock, third-person unlock, freecam.
- **Combat**: aimbot (FOV, smoothing, head/torso bone, team check, sticky),
  triggerbot, rapid fire, auto reload, auto heal, instant respawn.
- **Movement**: walkspeed, jump power, infinite jump, fly, noclip, bunny hop,
  anti-fling, anti-ragdoll, no fall damage, gravity, slow motion.
- **Automation**: auto clicker, anti-AFK, auto press key, tool spam, spinbot,
  animation speed, macro recorder/player.
- **Utility**: FPS/ping display, inventory viewer, config save/load
  (`%LOCALAPPDATA%\Forma\external-config.json`), waypoints.

## Offsets

`src/offsets.hpp` holds the offsets for `version-c1f9d027352b4852` (vexor.wtf
dump + FormaModule client offsets). Re-dump and update when Roblox updates.
