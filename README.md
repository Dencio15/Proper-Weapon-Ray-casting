# Proper Weapon Ray-casting (aimfix.asi)

Third-person aiming fixes and Q/E leaning for GTA San Andreas 1.0 US, with an obstruction marker and bullet tracers. Works alongside SA-MP and open.mp clients.

![Obstruction marker in game](assets/preview.png)

Demo video: [assets/demo.mp4](assets/demo.mp4)

## What it does

- **Third-person leaning.** Hold Q to lean left or E to lean right while aiming on foot. The upper body and gun tilt together, with a shoulder camera offset and slight camera roll. Releasing the keys eases back to center; pressing both also centers. Clearance raycasts limit leaning near walls.
- **UltimateFP_SA compatibility.** The public `UltimateFP_IsFirstPerson` API disables this mod's lean and shot re-alignment in first person, leaving UltimateFP's native ADS lean and aiming path in control. Tracers remain enabled. UltimateFP is optional.
- **Shots hit what you aim at.** GTA fires third-person shots from the camera, so a wall between the gun and the target can be ignored, or the bullet can land beside the crosshair. With this mod, the shot starts at the gun and aims at the point under the crosshair. Cover in front of the gun blocks the bullet.
- **Obstruction marker.** While aiming, the mod predicts the shot. If something blocks it before the crosshair target, an X is drawn at the exact impact point. The X sits slightly off the surface, faces the camera, scales with distance and fades in and out.
- **Crosshair hiding.** The crosshair is hidden while the X is shown and returns as soon as the shot is clear.
- **Bullet tracers.** Each aimed or hip-fired shot draws a line from the gun to the real impact point, using GTA's own tracer renderer. Other players' shots get tracers too. NPC shots do not.
- **Multiplayer safe.** The mod identifies the shooter from GTA's firing code, so other players' shots are never re-aimed. samp's own hooks are chained rather than replaced, and the mod re-attaches if samp patches the same call later.

No IFP files or network protocol are changed. Leaning modifies only the local player's upper-body skin matrices; it does not move the ped collision capsule or synchronize a lean pose to other players.

## Requirements

- GTA San Andreas **1.0 US** (`gta_sa.exe`). Other versions are not supported. The mod checks each call site before patching and skips any that do not match.
- An ASI loader, such as Ultimate ASI Loader, or the one bundled with SA-MP or MoonLoader installs.
- Optional: SA-MP 0.3.7-R1 or 0.3.DL-R1 (developed against 0.3.DL), or open.mp.

## Installation

Use the release zip, or copy the files by hand:

1. Copy `aimfix.asi` into the game folder, next to `gta_sa.exe`.
2. Copy `aimfix.txd` into `models\txd\`.
3. Optionally copy `aimfix.ini` alongside it. Keep your existing INI if upgrading; missing lean settings use defaults. The game creates an INI when absent and writes `aimfix.log` next to `gta_sa.exe`.

`files/aimfix.ini` in this repository has the default settings.

## In-game settings

Press **F9** during gameplay to open the fixed-position Dear ImGui / DirectX 9 menu. Click **Leaning**, **Aiming**, **Marker** or **Tracers**, then use the sliders, switches, colour picker and key-binding buttons. **Reset defaults** restores the menu settings, including muzzle shots, marker limits and bindings. It saves when the menu closes. Keyboard navigation (Tab / Shift+Tab, arrows and Enter) is also available. F9, Tab, Escape, Enter and the arrow keys stay reserved for the menu; left and right lean cannot share a key.

**Escape** closes this menu without opening GTA's pause menu. During key binding it cancels the binding instead. The closing press and release are consumed before the native frontend processes them. The window cannot be dragged or resized. A single relative-input cursor path avoids the cursor-position jumps caused by mixing Windows and game mouse coordinates.

The menu undoes GTA's camera inversion when reading its relative mouse input, so menu movement follows the desktop direction. Its cursor is loaded from the game's `models/fronten_pc.txd` mouse texture; the Windows cursor is hidden only over the open menu and restored on close.

The compact options menu contains five pages: **Leaning**, **Aiming**, **Marker**, **Tracers** and **Recoil**. Each page lists its settings directly, with checkboxes, sliders and key bindings. There is no preview panel or cloned character. Longer pages scroll.

**Save & close**, **F9**, **Escape** or the window's close button saves changed values. Settings apply immediately. **Reset defaults** restores the settings on all five pages. Player controls are disabled while the menu is open; focus loss, pause or death also closes and saves.

### Weapon recoil

**Recoil** controls weapon-specific upward kick, a small sideways variation, and smooth recovery. Each firing feedback event adds one kick, so shotgun pellets do not multiply it. Pistols, Desert Eagle, shotguns, SMGs and rifles have different base strengths; crouching reduces kick by 30%. Recovery is critically damped and camera changes apply as differences so normal mouse aim is preserved. Pitch and sideways displacement are bounded during sustained fire.

Settings are **Weapon recoil**, **Recoil strength** (0–3), **Sideways amount** (0–0.5) and **Recovery speed** (8–30, higher settles faster). Disabling recoil restores GTA's original random camera nudge. UltimateFP retains control of first-person recoil. Scoped sniper, vehicle weapons, projectiles and NPC/remote shots retain native behavior. Menu, death and weapon/camera transitions clear the pending kick.

The native feedback random calls at `0x741EA9` and `0x741ED7` are verified before installation. A modified call disables this feature instead of overwriting another recoil mod. The implementation follows [gta-reversed's firing feedback](https://github.com/gta-reversed/gta-reversed/blob/master/source/game_sa/Weapon.cpp) and [Plugin-SDK's CCam field layout](https://github.com/DK22Pac/plugin-sdk/blob/master/plugin_sa/game_sa/CCam.h).

### Obstruction debug

Enable **Aiming > Obstruction debug** to inspect the actual prediction while aiming. Debug is off by default in distributed settings.

- Red / green line: the selected shot path, blocked / clear.
- Yellow line: the barrel estimate when it differs from the selected shot start.
- Blue line: the camera's aim ray.
- Dark impact dot: the predicted hit position. A second yellow dot identifies a blocked barrel when an elevated Origin shot still clears cover.
- Purple ring: a collision surface that the native bullet collision flags allow shots to pass through.

The overlay reports camera mode, shot source, prediction status and impact distance. The dots are temporary debug markers, not permanent bullet-hole decals; no debug bullets are fired. The regular X follows the selected shot source. **Origin** is elevated and can clear low cover that blocks the barrel; choose **Muzzle** for barrel-based cover checks. Prediction now uses the same chained camera-target function as the actual shot hook.

Gameplay hooks initialize on the first HUD frame. There is no 30-second SA-MP startup wait in single-player; late bullet/crosshair patches are still chained.

`aimfix.ini` is retained only as persistent storage and for compatibility with existing configurations. Advanced texture names remain file settings. Missing keys use the defaults below.

```ini
[Lean]
Enabled=1
LeftKey=81         ; hold Q (Windows virtual-key code)
RightKey=69        ; hold E
BodyDegrees=18     ; upper-body tilt, 0-30 degrees
CameraOffset=0.30  ; shoulder offset, 0-0.60 metres
CameraRollDegrees=6 ; camera tilt, 0-15 degrees
TransitionMs=150   ; easing time constant, 30-1000 ms

[Aim]
AlignShots=1        ; 1 = aim at the crosshair hit point; 0 = GTA default (fires from the camera)
ShotFrom=Muzzle     ; Muzzle = from the barrel; Origin = GTA's point (above the gun, clears low cover)

[Marker]
Enabled=1           ; the X marker
HideCrosshair=1     ; hide the crosshair while the X is shown
Txd=aimfix          ; texture dictionary in models\txd\
Texture=x           ; texture name inside it
Size=0.18           ; world metres
MinPx=10
MaxPx=42            ; on-screen size limits in pixels
Colour=FF3C3CE6     ; RRGGBBAA
MaxDistance=80      ; metres from the camera
Tolerance=0.3       ; how far short of the target the bullet must stop to count as blocked
Smoothing=20        ; how fast the X follows (higher = faster)
Fade=12             ; fade speed

[Tracer]
Enabled=1
Others=1            ; show other players' tracers
Radius=0.02         ; line thickness in metres
TimeMs=300          ; how long the line stays, in milliseconds
Alpha=200           ; 0-255
```

Third-person leaning operates in on-foot weapon aim mode (53); it stops on death, entering a vehicle, jumping, pausing, losing focus, or disabling player controls. Q/E retain their game bindings, so rebind either the game or `[Lean]` if they conflict. To use mouse side buttons, set `LeftKey=6` and `RightKey=5`, matching the supplied UltimateFP preset. First-person lean bindings are configured separately in UltimateFP's Weapons > ADS menu. This requires an UltimateFP version exporting `UltimateFP_IsFirstPerson`; an unrecognized API disables third-person leaning conservatively.

Tracer colour cannot be changed. GTA's tracer renderer uses a fixed colour.

## Building

Use the MSVC x86 toolchain (Visual Studio Build Tools, "Desktop development with C++"):

```bat
build.cmd
```

Pushing a tag such as `v1.0.0` runs `.github/workflows/release.yml`. It builds the ASI, runs the lean checks, packages the defaults and texture with the README (and LICENSE when present), and attaches the zip to a GitHub release.

## How it works

The mod redirects five aiming/HUD calls and four additional calls for leaning. Each replaced call still runs the original through a chained pointer.

| Address | Call | Used for |
|---|---|---|
| `0x7403BE` | `CCamera::Find3rdPersonCamTargetVector` in `CWeapon::FireInstantHit` | shot start and aim point |
| `0x740721` | bullet line-of-sight, aimed shots | aimed tracers |
| `0x740B69` | bullet line-of-sight, hip-fire shots | hip-fire tracers |
| `0x53E4FF` | `CHud::Draw` in `Render2dStuff` | drawing the marker |
| `0x52B90A` | `CCam::Process` in `CCamera::Process` | third-person camera lean |
| `0x5E01DE`, `0x5E429E`, `0x5E6664` | `CEntity::UpdateRpHAnim` in bone getters and ped pre-render | lean body, arms and muzzle after skin updates |
| `0x58FBBF` | `CHud::DrawCrossHairs` | hiding the crosshair |

The shooter is read from the `EBP` register at the first two call sites, then compared with the local player. The obstruction check uses `CWorld::ProcessLineOfSight` with the same collision flags GTA uses for a bullet.

## Validation

The F9 menu was observed rendering in the live Game Test installation. Startup logs confirm installation of the runtime and lean hooks without the old SA-MP polling wait. Full gameplay regression with every mod combination remains unverified.

The x86 MSVC build and `tests/lean_math_test.cpp` check rotation direction, easing across frame rates, the upper-body bone selection, unchanged lower body, and muzzle alignment with the tilted wrist. Run the check from an x86 developer prompt:

```bat
cl /nologo /O2 /MT /W4 /WX /EHsc /std:c++17 tests\lean_math_test.cpp /Fe:lean_math_test.exe
lean_math_test.exe
```

Additional in-game verification: aim beside cover and hold Q/E, release/both keys, crouch, switch into and out of UltimateFP first person, fire into nearby cover, and check death/vehicle/menu transitions. Check menu save/reload and key rebinding as well. Menu input and category checks are in `tests/menu_state_test.cpp`. `tests/menu_ui_test.cpp` checks the compact menu layout, quick Escape input, defaults and saved settings. These checks run in release CI.

## Limitations

- **Local pose only.** Other multiplayer clients do not see the lean. The collision capsule stays upright, and clearance uses rays rather than a full body volume sweep, so corners and thin geometry can still clip.

- **Collision, not visuals.** The marker and shot blocking use GTA's collision models, which is what bullets hit. A visible detail without collision does not block a bullet.
- **No spread prediction.** The marker shows the aim point, not the random spread GTA adds to each shot.
- **Aimed and hip-fire shots only.** Drive-by shots, rockets, thrown weapons and first-person scopes are not changed.
- **Muzzle start can clip.** With `ShotFrom=Muzzle` the shot starts at the barrel, so a barrel pressed into thin cover may still hit it. Use `ShotFrom=Origin` to shoot over low cover.
- **Lightly tested.** Developed against a small set of in-game test cases. Bug reports with `aimfix.log` attached are welcome.

## Troubleshooting

Check `aimfix.log`. A healthy start looks like this:

```
aimfix.asi loaded
settings: align=1 marker=1 txd=aimfix:x size=0.18 px=10..42 colour=FF3C3CE6
shot alignment: hooked 0x7403BE (chained to 0x00514970)
marker: hooked 0x53E4FF (chained to 0x0058FAE0)
crosshair: hooked 0x58FBBF (chained to 0x0058E020)
tracer (aimed): hooked 0x740721 (chained to 0x0056BA00)
tracer (hipfire): hooked 0x740B69 (chained to 0x0056BA00)
marker: loaded aimfix:x
```

- **`not a call` in the log:** the game is not 1.0 US, or another mod has patched that spot.
- **`marker: ... not found`:** `aimfix.txd` is not in `models\txd\`.
- **Crosshair stays visible on 0.3.DL:** samp may have re-hooked the crosshair call after aimfix. A second `crosshair: hooked` line appears in that case.

## License

Licensed under the [GNU Affero General Public License v3.0](LICENSE). If you run a modified version on a public server, you must offer its source to the players who connect.
