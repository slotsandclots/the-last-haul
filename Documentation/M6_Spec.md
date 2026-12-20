# Milestone 6 spec: content expansion and polish

Design authority: `Documentation/The_Last_Haul_Design_v0.2.md` §18.7, §17.2, §16.4, §19. Milestones 1 to 5 are finished and verified (`Documentation/Milestone 4-5.md`). This milestone closes the remaining gaps in the vertical-slice list (§17.2) without growing the map.

## What is in

| # | Feature | Design reference |
|---|---|---|
| F1 | Second trailer: a customer-supplied 48 ft flatbed carrying visible strapped cedar lumber for the Pine Creek contract | §17.2 two trailer types, §8.4, §8.7 visible loading |
| F2 | Cab radio: three synthesized stations plus off | §18.7 audio, radio |
| F3 | One clearly signed optional roadside point of interest, the Kettle Brook Overlook, recorded as discovered | §18.7 roadside points of interest, §19.4 discovered locations |
| F4 | Cab personalization: five paint schemes bought at Dale Kowalski's garage | §17.2 basic customization, §2.3 |
| F5 | Options: steering feel, mph or km/h, radio volume | §16.4 |
| F6 | Polish noted by M4/M5 QA: softer headlight beams, darker overcast rain | `Milestone 4-5.md` last paragraph |

## What stays out

Seasons and winter (§20.6), walking, extra trucks, extra towns, new facilities. No combat, no survival needs, no timers on ordinary freight. Nothing optional may block or penalize freight.

## Rules that must not break

- All Milestone 1 to 5 behaviour, numbers, predicates and `-HaulCheck` / `-HaulKeys` gates stay as they are. Van kinematics, masses and test results must not change. The flatbed uses the same kingpin, axle positions and length as the van, so driving maths is untouched apart from tare mass.
- Saves from schema v1 and v2 must still load, with sensible defaults for new fields.
- HUD text stays pure ASCII on the `1440x810` canvas. No overlapping or clipped text.
- All art is original procedural geometry built with `Haul::FBatch`. All audio is synthesized. No downloaded assets.
- Existing code style: follow the file you are editing.

## Shared interface (already in the headers, do not rename)

`Source/LastHaul/HaulCareer.h`

- Constants: `CareerSaveVersion = 3`, `TractorMassKg = 8620`, `DryVanTareKg = 6350`, `FlatbedTareKg = 4760`, `CabPaintCount = 5`, `RepaintCost = 75`, `RadioStationCount = 4`, `MaxRadioVolume = 4`.
- Enums: `ETrailerType { DryVan, Flatbed }`, `ERadioStation { Off, NorthCountryAM, ValleyClassics, WeatherBand }`, `ESteeringFeel { Gentle, Standard, Quick }`.
- `TrailerTareKg(ETrailerType)`, `FCabPaintDef { Name, BodyRgb, TrimRgb }`.
- `FContract::TrailerType` (default `DryVan`).
- `FCareerState` fields: `CurrentTrailer`, `Radio`, `RadioVolume` (0..4, default 3), `CabPaint` (0..4, default 0), `SteeringFeel`, `UseKmh`, `OverlookDiscovered`.
- `FCareerState` functions:
  - `TrailerName(ETrailerType)`: `"48 ft Dry Van"`, `"48 ft Flatbed"`.
  - `RadioName(ERadioStation)`: `"OFF"`, `"WNCR 1240 AM North Country"`, `"WVLY 98.3 Valley Classics"`, `"NOAA 162.475 Weather Band"`.
  - `SteeringFeelName(ESteeringFeel)`: `"Gentle"`, `"Standard"`, `"Quick"`.
  - `CabPaintDef(Index)`: clamps the index. Index 0 is `"Worn Fleet Red"` and its colours must equal the cab's current M5 colours so existing screenshots do not change. Four more named, period-plausible schemes.
  - `SteeringFactor()`: Gentle `0.80`, Standard `1.00`, Quick `1.25`.
  - `CycleRadio()`: advances `Radio` to the next station, wrapping to `Off`, returns the new value.
  - `CycleRadioVolume()`: `RadioVolume = (RadioVolume + 1) % (MaxRadioVolume + 1)`, returns it.
  - `CycleSteeringFeel()`: next feel, wrapping.
  - `Repaint(OutMessage)`: costs `RepaintCost` after `ServiceDiscountFactor()` rounding (same rounding as repairs), advances `CabPaint` to the next scheme, wrapping. Fails with a clear message and no change when cash is short. The caller checks the service bay.
  - `DiscoverOverlook(OutMessage)`: first call sets `OverlookDiscovered`, returns true with message `"Discovered   /   Kettle Brook Overlook"`. Later calls return false and leave the message empty. No money, no Reliability.

`Source/LastHaul/HaulDriver.h` (members of `AHaulDriver`)

- `void MakeRadio();` and `void UpdateRadio(double dt);` live in the new `Radio.cpp`. `MakeRadio` is called once at the end of `BeginPlay`. `UpdateRadio` is called every frame from `Tick`, before the board and pause screens return early, so the radio itself decides what to do while paused (silent on the pause screen and during `Testing`, quieter in the outside camera).
- `FString RadioNowPlaying() const;` lives in `Radio.cpp`. It returns one short ASCII line, at most 40 characters, for the HUD: empty when the radio is off, a programme or tune name for the two music stations, and a forecast that matches `Career.Weather` and `Career.TimeOfDayHours` for the weather band.
- `void ApplyCabPaint();` lives in `Rig.cpp`.
- `bool TestMilestone6();` lives in `HaulDriver.cpp`.
- `bool OverlookPromptShown`.
- Three marked blocks for private members. Add members only inside your own block.

`Source/LastHaul/HaulMesh.h` (written by the World owner)

- `inline bool InOverlookZone(V p)`: the gravel parking pad of the overlook, large enough for tractor and 48 ft trailer.
- `inline bool OnOverlookLoop(V p)`: the whole drivable pull-through loop, including the pad.
- `SurfaceAt` returns `Gravel` on the loop.

## Trailer swap rule (F1)

The flatbed belongs to Pine Creek Timber. The player never owns or parks it.

- The lumber offer (`Pine Creek -> Millhaven`) has `TrailerType = Flatbed`. All other offers stay `DryVan`.
- `TryLoadAtFacility` succeeding on a flatbed contract sets `CurrentTrailer = Flatbed`. The message says the yard swapped the van for a loaded flatbed and is holding the van.
- `TryUnloadAtFacility` succeeding, `CancelActiveJob`, and `ResetNewCareer` set `CurrentTrailer = DryVan`. The unload message says the van is back on the fifth wheel.
- `CurrentTrailer` is saved, so a reload mid-haul restores the flatbed and its lumber.
- Gross weight is `TractorMassKg + TrailerTareKg(CurrentTrailer) + cargo`. Lumber is `15,400 kg`, so the flatbed haul grosses `28,780 kg` (`63,450 lb`), legal on `VT 14`.
- The free-drive `L` toggle only applies to the dry van, which is the only trailer present in free drive.

## Controls added

| Key | Action |
|---|---|
| `O` | Next radio station (Off, WNCR, WVLY, NOAA) |
| `Tab` on the `J` board | Now cycles three tabs: Freight, Diesel & Garage, Options |
| `6` on the Garage tab | Repaint cab, in the service bay only |
| `1` / `2` / `3` on the Options tab | Steering feel / mph or km/h / radio volume |

The overlook needs no key. Slowing below 5 mph inside `InOverlookZone` discovers it once, shows the message and saves.

## Ownership

Each owner edits only the listed files. Anything else is read-only. Nobody but the lead runs `Build Unreal.cmd`, `Package Unreal.cmd` or the game, and nobody commits to git. The lead compiles everything together and sends compile errors back to the owner.

| Package | Files | Work |
|---|---|---|
| Career | `HaulCareer.cpp`, `HaulCareer.h` | Implement every new `FCareerState` function, the trailer swap rule, schema v3 save and load |
| Rig & trailer | `Rig.cpp`, `Trailer.cpp`, own block in `HaulDriver.h` | Flatbed and lumber visuals, `ApplyCabPaint`, softer headlights |
| World | `Range.cpp`, `HaulMesh.h` | Kettle Brook Overlook loop, signs, predicates |
| Radio | new `Radio.cpp`, own block in `HaulDriver.h` | Synthesized stations |
| HUD | `HaulHUD.cpp` | Options tab, repaint row, trailer badge, radio tag, km/h, places found |
| Driver | `HaulDriver.cpp`, own block in `HaulDriver.h` | Keys, hooks, mass, steering feel, discovery, rain polish, `TestMilestone6`, key test |

## Acceptance gates

`-HaulCheck` must still print every existing `PASS` line and add:

`HAUL_M6 PASS` with `flatbed=1` (loading lumber swaps to flatbed and gross is 28,780 kg within 1 kg), `vanBack=1` (delivery restores the van), `cancelBack=1`, `persist3=1` (trailer, radio, volume, paint, steering feel, units and overlook round-trip through a v3 save), `legacy=1` (a v2 save without the new fields loads with defaults), `paint=1` (repaint charges once and wraps after five), `radio=1` (cycle visits all four and wraps), `overlook=1` (discovered once only, never blocks freight), `steer=1` (three factors in order).

`-HaulKeys` must still print `HAUL_INPUT PASS` and now also exercise `O`, the third tab and its `1` / `2` / `3` keys.
