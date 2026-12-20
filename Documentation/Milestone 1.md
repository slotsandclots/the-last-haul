# Milestone 1 implementation notes

## Decisions

Milestone 1 extends the Phase 1 tractor trial into a coupled tractor-trailer driving proof on the Millhaven–Riverton circuit in Unreal Engine 5.9. Rather than replacing the Phase 1 vehicle loop with a full multi-body suspension solver prematurely, Milestone 1 keeps the deterministic 120 Hz rear-bogie bicycle model and couples an analytical kingpin-articulated trailer model to prove weight feel, off-tracking, mirror visibility, and reversing before locking in a longer-term physics stack.

The existing stadium circuit dimensions (`First = -12500`, `Last = 79500`, `Radius = 7000`, and the smooth 7.4 m hill profile) remain intact so Phase 1 and Milestone 1 driving behavior stay directly comparable. Players start seated in the cab with the engine idling and an empty 48-ft dry van already coupled on the Millhaven starting line.

## Trailer kinematics and mass model

- **Dry van assembly (`Trailer.cpp`)**: An original 48-ft enclosed dry van (`1463 cm` long, `259 cm` wide, `408 cm` roof height) built with `Haul::FBatch`, mounted with its root at road level under the kingpin. Includes corrugated side panels, DOT striping, marker/brake lamps, tandem dual wheels (`52 cm` radius), animated landing gear (retracting when hitched and extending to ground when uncoupled), and rear swing doors that open briefly on load changes to reveal stacked pallets and strapped replacement-parts crates inside.
- **Articulation (`HaulDriver.cpp`)**: With an effective kingpin-to-tandem wheelbase of `11.20 m`, trailer heading integrates at 120 Hz via `d(theta_t)/dt = (Speed / 11.20) * sin(Heading - TrailerHeading)`. Articulation beyond `58 deg` raises a HUD jackknife warning; reversing past `78 deg` triggers a jackknife stop so the trailer cannot fold through the cab. Six trailer collision discs (`126 cm` radius) are evaluated alongside the tractor's five discs against road boundaries, both yards, and solid scenery obstacles.
- **Gross weight and stopping feel**: Three operating weights are modeled—`8,620 kg` (~19,000 lb) tractor only, `14,970 kg` (~33,000 lb) empty van, and `32,210 kg` (~71,000 lb) loaded van (+38,000 lb crated parts). Traction limits and asphalt/gravel/dirt braking decelerations scale with configuration and surface so the loaded rig accelerates slower, downshifts deeper on the 6% climb, and requires meaningfully more stopping room than the empty van or bobtail tractor.
- **Coupling and load switching**: Pressing `L` (or `D-Pad Up`) at rest toggles empty vs. loaded cargo and cycles the rear doors. Pressing `T` (or `D-Pad Down`) at rest uncouples the van or re-couples when the tractor rear bogie is within `280 cm` of the kingpin and aligned within `35 deg`.
- **Mirrors, audio, and HUD (`HaulDriver.cpp`, `HaulHUD.cpp`)**: Both side mirrors are aimed to keep the trailer flank and rear tandems visible in normal and wide zoom. Surface audio adds gravel grit off pavement and scales diesel load tone on heavy climbs. The lower-right HUD adds a compact rig/load and gross-weight strip, conditional trailer angle / `JACKKNIFE` alert, and off-asphalt `GRAVEL` / `DIRT` tags; the pause overlay expands to 12 control rows.

## Millhaven–Riverton test features

- **Surface classification (`HaulMesh.h`)**: Adds `Haul::ESurface` (`Dirt`, `Asphalt`, `Gravel`, `BridgeSeam`) and yard/apron/seam queries shared between world geometry, vehicle physics, audio, and HUD.
- **Millhaven town exit curb (`Range.cpp`)**: A marked right-turn curb and bollard guide outside the Millhaven yard exit (`X = 8700..10400`) frames a wide corner for judging trailer off-tracking while staying clear of the main right lane.
- **Patched Riverton Bridge (`Range.cpp`)**: Spans `X = 68200..73200` on the south straight over a shallow river channel with steel trusses/guardrails, a patched deck, approach signage, and expansion seams at `X = 68200` and `73200` that deliver a subtle cab thump at speed.
- **Riverton Paper Mill yard (`Range.cpp`)**: Opens off the south straight (`X = 56000..67000`, flat elevation) across a gravel apron (`Y = -14435..-15550`) into a paved yard containing a forgiving pull-through bay, a marked reverse bay with cones, mill structures, stacks, and signage.

## Local build and verification criteria

`Build Unreal.cmd` compiles `LastHaulEditor`; `Package Unreal.cmd` cooks and packages the Windows Development build to `Builds/Windows/LastHaul.exe`.

Automated headless acceptance checks run against the packaged executable:

- `Builds\Windows\LastHaul.exe -HaulCheck -RenderOffscreen -unattended`
  - **`HAUL_WEIGHT PASS`**: Deterministic 0–30 mph acceleration time, 6% hill-climb minimum speed/gear, and 35 mph stopping distance for tractor-only, empty van, and loaded van confirm monotonic weight separation (loaded slowest to 30 mph, deepest climb gear, longest stopping distance) and zero drift at rest on grade under parking brake.
  - **`HAUL_TRAILER PASS`**: Confirms turn articulation/off-tracking, stable reverse backing without jackknife failure, and simultaneous tractor + trailer reset.
  - **`HAUL_CIRCUIT PASS`**: Completes the full Millhaven–Riverton circuit with both the empty van and the loaded van with tight lane tracking and zero collisions.
  - **`HAUL_TEST PASS`**: Aggregate `-HaulCheck` pass plus automated verification screenshots (`Cab`, `Tractor`, `Climb`, `Chase`, `Passenger`, `Bend`, `TrailerLoaded`).
- `Builds\Windows\LastHaul.exe -HaulKeys -RenderOffscreen -unattended`
  - **`HAUL_INPUT PASS`**: Simulated player-controller input sequence verifies driving, steering, braking, direction change, cameras, parking brake, load toggle (`L`), unhitch/re-hitch (`T`), reset, pause, and resume.

## Verification results

Packaged standalone Windows Development verification (`Builds/Windows/LastHaul.exe`, UE 5.9.0):

- **Build & package**: `Build Unreal.cmd` (`LastHaulEditor` Win64 Development) succeeded with 0 warnings/errors; `Package Unreal.cmd` (`LastHaul` Win64 Development) succeeded cleanly.
- **0–30 mph flat acceleration (`HAUL_WEIGHT PASS`)**:
  - Tractor only (19,000 lb): `8.78 s`
  - Empty van (33,000 lb): `11.26 s`
  - Loaded van (71,000 lb): `21.82 s`
- **6% grade climb minimum speed & gear**:
  - Tractor only: `30.0 mph` (Gear 6)
  - Empty van: `30.0 mph` (Gear 6)
  - Loaded van: `29.7 mph` (Gear 6) — all three configurations crested cleanly
- **35 mph flat emergency stopping distance**:
  - Tractor only: `22.2 m`
  - Empty van: `25.4 m`
  - Loaded van: `34.2 m`
- **Loaded 6% grade parking-brake hold**: `PASS` (zero drift at rest)
- **Trailer kinematics & surfaces (`HAUL_TRAILER PASS`)**: forward turn articulation `20.6 deg`, stable reverse backing `8.3 deg`, reverse jackknife guard cap at `78.0 deg`, synchronized tractor + trailer reset `PASS`, gravel surface response and bridge-seam impulse (`0.20` shake) verified.
- **Full Millhaven–Riverton circuit (`HAUL_CIRCUIT PASS`)**:
  - Empty van: `2,292.7 m` completed, max lane error `14.3 cm`, max articulation `8.9 deg`, `0` hits
  - Loaded van: `2,292.7 m` completed, max lane error `14.3 cm`, max articulation `8.9 deg`, `0` hits
- **Aggregate driving test (`HAUL_TEST PASS`)**: `31.5 mph` peak in 12 s coupled check; braking, reverse, steering, reset, and hold all passed.
- **Simulated input check (`-HaulKeys` / `HAUL_INPUT PASS`)**: passed `W`/`A`/`S`, `V` reverse, `C` chase camera, `Space` parking brake, `L` load/unload toggle, `T` unhitch/re-hitch, `R` reset, and `Esc` pause/resume.
- **Visual inspection**: All 8 captures (`Cab`, `Tractor`, `Climb`, `Chase`, `Passenger`, `Bend`, `TrailerLoaded`, `Controls`) verified clean fifth-wheel coupling and cab/stack clearance, open rear swing doors showing crated cargo inside, side mirrors framing the dry van flank and tandems, crisp HUD weight/load strip, and non-overlapping 12-row controls overlay. Hands-on gamepad and subjective driving-feel testing remain for a human driver.
