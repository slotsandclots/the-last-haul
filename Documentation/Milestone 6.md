# Milestone 6 implementation notes

## Overview

Milestone 6 (design v0.2 §18.7, content expansion and polish) closes the remaining gaps in the vertical-slice list (§17.2) without growing the map. The plan and the shared interface are in `Documentation/M6_Spec.md`.

| # | Feature | Where it lives |
|---|---|---|
| F1 | Customer-supplied 48 ft flatbed with visible strapped cedar lumber for the Pine Creek contract | `Trailer.cpp`, `HaulCareer.cpp` |
| F2 | Cab radio with three synthesized stations | `Radio.cpp` (new) |
| F3 | Kettle Brook Overlook, a signed optional pull-through recorded as discovered | `Range.cpp`, `HaulMesh.h` |
| F4 | Five cab paint schemes bought at the garage | `Rig.cpp`, `HaulCareer.cpp` |
| F5 | Options tab: steering feel, mph or km/h, radio volume | `HaulHUD.cpp`, `HaulDriver.cpp` |
| F6 | Softer headlights, darker overcast rain | `Rig.cpp`, `HaulDriver.cpp` |

Left out on purpose: seasons and winter (§20.6), walking, extra trucks, extra towns.

## Flatbed and lumber

- The Pine Creek lumber offer has `TrailerType = Flatbed`. Loading at the Pine Creek bay swaps the van for the yard's loaded flatbed; delivering at Millhaven, or cancelling, puts the van back. The player never owns or parks the flatbed.
- The flatbed shares the van's kingpin, axles, wheels, landing gear and length, so the driving maths is untouched apart from tare mass (`FlatbedTareKg = 4760` against `DryVanTareKg = 6350`).
- A loaded lumber haul grosses `28,780 kg` (`63,450 lb`), legal on `VT 14`.
- The load is 14 banded cedar bundles in three stacks on dunnage, two shim crates and eleven ratchet straps. The headboard reads `PINE CREEK TIMBER`.
- `CurrentTrailer` is saved, so a reload or roadside recovery mid-haul keeps the flatbed and its lumber. The free-drive `L` toggle refuses while the flatbed is hitched.

## Radio

`O` steps through Off, `WNCR 1240 AM North Country` (fiddle and guitar jigs, reels and waltzes with AM hum and crackle), `WVLY 98.3 Valley Classics` (slow instrumental ballads) and `NOAA 162.475 Weather Band` (carrier hiss, a soft chime and a voice-like murmur). Everything is synthesized in code at 24 kHz on its own audio component.

- The HUD shows the call sign and tune title, or a forecast matching the game's weather and time of day.
- The radio is silent on the pause screen, quieter in the chase camera, and keeps playing on the freight board. AM picks up extra static in rain and reception fades a little under the truss bridges.
- The weather chime is 880 Hz then 660 Hz. Real emergency-alert tones are deliberately not imitated.
- Overall level is one constant, `RadioMasterGain = 0.22` in `Radio.cpp`. It was set by calculation and has not been judged by ear.

## Kettle Brook Overlook

- Gravel pull-through on the north side of `US 2` at the hill crest. Entry taper `X = 28950..32150`, pad (`InOverlookZone`) `X = 32150..37350`, `Y = 600..1800` (`52 x 12 m`), exit taper `X = 37350..40550`. `OnOverlookLoop` covers the whole of it and `SurfaceAt` returns gravel there.
- Advance `SCENIC OVERLOOK 1/4 MI` signs and `KETTLE BROOK OVERLOOK` arrow signs for both directions of travel.
- On the pad: timber rail, a shuttered `REST AREA CLOSED` hut, a timber name sign, two picnic tables, an interpretive board, a cairn and a lamp that lights at dusk. Beyond the rail a hollow drops about 7 m to a brook, a falls and autumn maples and birches.
- Slowing below 5 mph on the pad discovers it once, shows a message and saves. It pays nothing and is never an objective.
- Moved to make room: the `VT 14 NORTH` shield (now `X = 42300`) and the crest guard rail (now two short pieces).

## Paint, options and polish

- **Paint:** `[6] Repaint Cab` on the Garage tab, in the service bay, costs `$75` (`$68` with Dale's loyalty discount) and steps through Worn Fleet Red, Northwoods Green, Champlain Navy, Creamery White and Granite Charcoal. Only exterior body and stripe panels change.
- **Options (third tab on `J`):** `[1]` steering feel (Gentle `0.80x`, Standard, Quick `1.25x` wheel speed, full lock unchanged), `[2]` mph or km/h (speed and every distance readout), `[3]` radio volume `0..4`. The tab also lists places found. Options save immediately without moving the recovery checkpoint.
- **Headlights:** `42000` to `28000` candelas.
- **Rain:** sun multiplier `0.42x` to `0.32x`, with a darker, greyer sky and fog tint. Fog density and wet grip are unchanged.

## Saves

`SchemaVersion = 3` adds `CurrentTrailer`, `Radio`, `RadioVolume`, `CabPaint`, `SteeringFeel`, `UseKmh`, `OverlookDiscovered` and a `TrailerType` on each contract. Version 1 and 2 saves still load with defaults, and their Pine Creek offers are upgraded to flatbed jobs. Atomic write, `.bak` rotation and fallback are unchanged.

## Verification results

Packaged standalone Windows Development build (`Builds/Windows/LastHaul/Binaries/Win64/LastHaul.exe`, UE 5.9, `-RenderOffscreen -unattended`).

- **Build and package:** `Build Unreal.cmd` and `Package Unreal.cmd` both succeeded with `0` C++ errors and `0` C++ warnings.
- **`-HaulCheck`:** every Milestone 1 to 5 gate passes with the same figures as before (`HAUL_WEIGHT`, `HAUL_TRAILER`, `HAUL_CIRCUIT`, `HAUL_CAREER`, `HAUL_TRAFFIC`, `HAUL_ROUTES`, `HAUL_ECONOMY`, `HAUL_WEATHER`, `HAUL_EVENTS`, `HAUL_TEST`), plus:
  - `HAUL_M6 PASS flatbed=1 vanBack=1 cancelBack=1 persist3=1 legacy=1 paint=1 radio=1 overlook=1 steer=1 grossKg=28780 padCells=676 padRules=1 padDrive=1 padSafe=1`
- **`-HaulKeys`:** `HAUL_KEYS_RECOVERY PASS`, `HAUL_KEYS_M6 PASS radio=1 tabs=1 options=1`, `HAUL_INPUT PASS`.
- **Save hygiene:** no leftover `Test*` files in either `Saved` folder.
- **Screenshots checked by eye:** flatbed with lumber at Pine Creek, three-tab freight board with the `[FLATBED SUPPLIED]` badge, seven-row garage with the repaint row, Options tab, 20-row controls overlay, overlook entry sign from the cab, overlook pad with a Northwoods Green cab, and the brook view from the driver's seat. Copies are in `Documentation/Milestone 6 *.png`.

## Not verified

- Nobody has listened to the radio. Loudness, tone and how musical the tunes sound are unjudged.
- Nobody has driven the build by hand. Steering feel settings, the overlook's entry and exit with a trailer, and the darker rain are checked only by the automated tests and still screenshots.
- Not captured in screenshots: the four other paint schemes, km/h readouts, the advance `1/4 MI` signs, the overlook at dusk, and the radio tag together with the trailer-angle and gravel tags.
- Gamepad has no bindings for the radio, Options keys or repaint.
- Route guide hints written in `HaulDriver.cpp` still say `mph` and `mi` when km/h is selected.
