# Milestones 4 & 5 implementation notes

## Overview & architecture

Milestones 4 and 5 expand the Milestone 1–3 Millhaven–Riverton trucking prototype (`UE 5.9`, deterministic 120 Hz rear-bogie bicycle + analytical kingpin articulation model) into a three-facility Northern New England regional freight loop with route weight constraints, coarse supply-chain states, weather and day/night driving, and optional non-combat roadside encounters:

- **Milestone 4 (Two-Route Regional Corridor & Industry Chains):** Adds the **VT 14 Pine Ridge Cutoff** (shorter gravel/bridge north–south link posted at `36 tons` / `72,000 lb` gross max), **Pine Creek Sawmill** (third working destination with North Woods lumber bay), a 4-contract regional Freight Board (`Millhaven -> Riverton`, heavy `US 2 ONLY` valves, boosted `Riverton -> Millhaven` Return Paper Haul, and `Pine Creek -> Millhaven` Cedar Lumber), coarse facility stock bands (`Critical` / `Low` / `Normal` / `Surplus`) with gentle self-recovery, Reliability tracking (`100` start, `+5` per clean haul), Dale Kowalski's 10% loyalty service discount at `Reliability >= 115`, and schema v2 atomic JSON persistence (backward-compatible with v1 saves).
- **Milestone 5 (Weather, Day/Night, Headlights, Wipers & Non-Combat Encounters):** Adds dynamic **Clear Autumn**, **River Fog**, and **Autumn Rain** (`0.84x` wet asphalt/bridge traction and braking, sweeping cab wipers, animated cab rain veil, and rain-on-roof audio), continuous + step-testable **Morning / Afternoon / Dusk / Night** lighting with warm town/bridge lamps, dual halogen tractor headlight spotlights (`K` toggle + auto-on in dusk/night/fog/rain), a 4th opposing-lane **Pine Creek Logging Truck**, and **Hank Thibodeau's** optional roadside breakdown assist at the `US 2` scenic pull-off (`+$125`, `+10` Reliability).

All implementation choices adhere to `Documentation/The_Last_Haul_Design_v0.2.md` and `Documentation/M4_M5_Spec.md`: trucking-first gameplay, zero combat, zero survival-needs creep, untimed ordinary freight, warning-first route rules (never an inescapable dead end), and optional roadside encounters that never gate contracts.

## Separation of systems (§19.3)

| Module | Ownership | Responsibility |
|---|---|---|
| `Documentation/M4_M5_Spec.md` | Regional Design | Authoritative layout coordinates, bridge weight rule, 4-contract supply-chain rules, weather/time parameters, NPC/encounter spec, and QA acceptance criteria. |
| `Source/LastHaul/HaulMesh.h` & `Range.cpp` | Regional Environment | Single-source-of-truth predicates (`OnRidgeCutoff`, `OnCutoffBridge`, `OnCutoffGravel`, `InPineCreekYard`, `OnPineCreekGravel`, `InPineCreekBay`, `InRoadsideEventZone`), `VT 14` Cutoff road/bridge/signs, Pine Creek Sawmill yard/shed/log decks/bay, Hank's scenic pull-off, warm dusk/night town & bridge lamps, and dynamic sun/sky/fog component wiring. |
| `Source/LastHaul/Rig.cpp`, `Trailer.cpp`, `Traffic.cpp` | Vehicle, FX & Traffic | Articulated windshield wipers (`WiperL`/`WiperR`), dual warm-halogen tractor `USpotLightComponent` headlights (`HeadlightL`/`HeadlightR`), 4th opposing-lane Pine Creek logging truck, and Hank Thibodeau's roadside tractor with popped hood, warning triangles, and blinking `HazardLamps`. |
| `Source/LastHaul/HaulCareer.h/.cpp` | Economy & Persistence | `EFacilityId`, `EStockBand`, `EWeatherType`, 4 contextual regional contracts, multi-facility `TryLoadAtFacility` / `TryUnloadAtFacility` (preserving M2–M3 wrappers), Riverton Parts -> Paper stock propagation, `TickEconomy` self-recovery, `Reliability` & `ServiceDiscountFactor()` (10% discount at `>= 115`), `CompleteRoadsideEvent`, and schema v2 atomic JSON save/load with v1 fallback. |
| `Source/LastHaul/HaulDriver.h/.cpp` | Simulation & Verification | `VT 14` 72,000 lb bridge overweight detection & wear cooldown, dynamic `UpdateAtmosphere` lighting/fog/wipers/rain veil/headlights/hazards, `0.84x` wet-road rain physics and cab rain audio, `K`/`G`/`N` and `1–4` controls, multi-facility `E` context handling & Route Adviser, and expanded `-HaulCheck` / `-HaulKeys` suites (`HAUL_ROUTES`, `HAUL_ECONOMY`, `HAUL_WEATHER`, `HAUL_EVENTS`). |
| `Source/LastHaul/HaulHUD.cpp` | HUD & Dispatch UI | Read-only Canvas HUD at `1440×810` pure ASCII: Top-Left Route Adviser with Reliability & Clock/Weather/Lights tag, Overweight Bridge Alert strip, Lower-Right `LIGHTS` badge, expanded `900×630` Regional Dispatch & Garage modal (Regional Industry Bar, 4 contracts with route/return badges, Dale Kowalski loyalty pricing parity, clamped in-modal toast), and 18-row Pause/Controls overlay. |

## Regional layout & coordinates (flat `Elevation == 0`)

All Milestone 1–3 corridor invariants (`US 2` outer loop `First = -12500`, `Last = 79500`, `Radius = 7000`, and all 4 existing Millhaven/Riverton bay predicates) remain unchanged. New regional zones share single-source-of-truth predicates in `HaulMesh.h`:

- **`VT 14` Pine Ridge Cutoff (`OnRidgeCutoff`):** North–south link at `X = 55200`, `Y = [0, -14000]` with wide flared paved approaches into `US 2` (`Y = 0` and `Y = -14000`), gravel central approaches (`OnCutoffGravel`, `Y ∈ (-2000, -5600)` and `(-8400, -12000)`), timber/steel bridge (`OnCutoffBridge`, `X ∈ 55200 ± 480`, `Y ∈ [-8400, -5600]`, expansion seams at `Y = -5600` & `-8400`), and advance `36 TONS (72K LB)` signage before the north turn (`X = 53200, Y = 640`) and south turn.
- **Pine Creek Sawmill (`InPineCreekYard` / `InPineCreekBay`):** Southwest timber yard at `X = [-5200, 6200]`, `Y = [-14000, -19400]`, gravel logging apron (`Y = [-14435, -15700]`), and forgiving **Pine Creek Pull-Through Bay** (`X = [-3400, 1200]`, `Y = [-19050, -17850]`, `46 × 12 m`) with open sawmill shed, sawdust silo, log decks, and bundled lumber stacks outside driving lanes.
- **Hank's `US 2` Scenic Pull-Off (`InRoadsideEventZone`):** South gravel shoulder off `US 2` West at `X = [10200, 14800]`, `Y = [-15600, -14250]` (`46 × 13.5 m`), clear of highway traffic (`Y = -14000 ± 435`). Hank's disabled tractor sits parked facing west at `(12500, -14880, 0)` with rear warning triangles and animated hazard lamps.

## Regional economy, stock bands & loyalty

- **Coarse stock bands (`EStockBand`):** `Critical`, `Low`, `Normal`, `Surplus`. Starting state: `MillhavenStock = Normal`, `RivertonPartsStock = Low`, `RivertonPaperStock = Low`, `PineCreekTimberStock = Normal`.
- **Four contextual untimed offers (`RefreshOffers`, incrementing `JobId`s with `SettledJobIds` double-pay guard):**
  1. **Crated Replacement Parts** (`Millhaven -> Riverton`, Marge Callahan): `17,240 kg` (`71,000 lb` gross), `$450` base (`+$60` urgency bonus when `RivertonPartsStock <= Low`), `+$150` reverse bay bonus. Legal on `VT 14`.
  2. **Heavy Mill Valve & Bearing Kits** (`Millhaven -> Riverton`, Marge Callahan): `21,500 kg` (`80,400 lb` gross), `$540` base, `+$160` reverse bay bonus, `HeavyRouteOnly = true` (`[US 2 ONLY - >72K LB]`).
  3. **Boxed Paper & Pulp Rolls** (`Riverton -> Millhaven`, Riverton Mill Dispatch): `14,500 kg`, `IsReturnHaul = true`, `$460` base — boosted **`+$90` to `$550`** once `RivertonPaperStock >= Normal`, plus `$140` dock bonus.
  4. **Bundled Cedar Lumber & Mill Shims** (`Pine Creek -> Millhaven`, Pine Creek Timber): `15,400 kg`, `$430` base (`+$50` when `MillhavenStock <= Low`), `+$120` bonus.
- **Supply-chain updates & self-recovery:**
  - Delivering Parts/Valves to Riverton raises both `RivertonPartsStock` and `RivertonPaperStock` by 1 band (capped at `Surplus`), immediately turning Return Paper Hauls into high-paying `$550` backhauls.
  - Delivering Return Paper to Millhaven raises `MillhavenStock` by 1 band and steps `RivertonPaperStock` down by 1 band (floor `Low`).
  - Delivering Pine Creek Lumber raises `MillhavenStock` by 1 band and gently cycles `PineCreekTimberStock`.
  - `TickEconomy(DeltaHours)` nudges any `Critical` stock up to `Low` over simulated hours so no facility ever deadlocks.
- **Reliability & Dale Kowalski's loyalty discount:**
  - Starts at `100` (`50..150`). Clean deliveries (`DamagePenalty == 0`) grant `+5` Reliability; assisting Hank Thibodeau grants `+10` Reliability.
  - At `Reliability >= 115`, `ServiceDiscountFactor()` returns `0.90` (10% discount on Millhaven diesel and truck repairs). `HaulHUD.cpp` applies the exact same `ServiceDiscountFactor()` rounding as `HaulCareer.cpp` so displayed and charged totals match to the dollar.
- **Persistence (`SchemaVersion = 2`):** Atomically writes `.tmp` -> validates JSON -> rotates `.bak` -> replaces `CareerSave.json`, storing all M4/M5 stock bands, Reliability, roadside event counters, weather, time of day, and extended contract fields while transparently loading legacy `SchemaVersion = 1` saves with sensible defaults.

## Weather, day/night simulation & roadside encounters

- **Time of Day (`TimeOfDayHours`, `N` key):** Advances gently during active driving (`+dt / 50.0`, paused in modals and tests) across Morning (`6:00–11:00`), Afternoon (`11:00–16:30`), Dusk (`16:30–20:00`), and Night (`20:00–6:00`), smoothly adjusting sun pitch/color/intensity, skylight intensity, and highlighting warm `M_Lamp` fixtures across Millhaven, Riverton, Pine Creek, and bridges. Pressing `N` steps through `10:30 -> 16:30 -> 19:06 -> 21:48 -> 10:30`.
- **Weather (`EWeatherType`, `G` key):**
  - `Clear Autumn`: full dry asphalt grip, crisp sun, `FogDensity = 0.012`, `FogStartDistance = 3800`.
  - `River Fog`: softened sun (`0.55x`), silver-blue valley fog (`FogDensity = 0.048`, `FogStartDistance = 900`), auto-headlights engaged.
  - `Autumn Rain`: overcast sun (`0.42x`), slate-grey fog (`FogDensity = 0.026`, `FogStartDistance = 1500`), **`0.84x` wet asphalt/bridge traction and braking**, smoothly sweeping `WiperL`/`WiperR`, scrolling `RainVeil` streaks ahead of the windshield, and filtered cab-roof rain hiss.
- **Headlights (`K` key):** Dual forward-aimed `USpotLightComponent` beams (`AttenuationRadius = 110 m`, warm halogen tint). Auto-activate when `TimeOfDayHours >= 18.0 || <= 6.5` or `Weather != Clear` unless manually overridden via `K`.
- **Hank Thibodeau's Roadside Encounter (`E` key in `InRoadsideEventZone`):** Active on career start and re-armed every 2 completed hauls (`JobsSinceLastEvent`). Stopping in the pull-off and pressing `E` awards `+$125` and `+10` Reliability, extinguishes Hank's blinking hazard lamps, and auto-saves. Ignoring or driving past never blocks or penalizes freight.

## HUD, Dispatch modal & Controls layout (`1440×810` pure ASCII)

- **Top-Left Route Adviser:** Shows `$Cash`, `N DONE`, `REL %d` (green at `>= 115`), and a right-aligned `HH:MM  CLEAR/FOG/RAIN  [LIGHTS ON]` status tag, plus dynamic multi-facility contract origin/destination and `RouteGuideText` cleanly above the driver side mirror.
- **VT 14 Overweight Alert:** Centered dark-red/amber banner below the top-center (`y = 122..162`) whenever `OverweightBridgeWarning` is active, clear of both the Route Adviser and Delivery Receipt.
- **Lower-Right Instrument Cluster:** Preserves all M1–M3 readouts (speed, gear, RPM, distance, `FUEL`/`COND` bars, gross weight, trailer angle/jackknife, gravel/dirt tag) and adds a subtle gold `LIGHTS` pill above `MPH` when headlights are on.
- **Regional Dispatch & Garage Modal (`900×630` centered):**
  - **Tab 0 (Freight Board):** Color-coded Regional Industry Bar (`Critical` red, `Low` amber, `Normal` cream, `Surplus` green) plus 4 regional contract cards (`[1]`–`[4]`) displaying route, dispatcher, payload, `[US 2 ONLY - >72K LB]` / `[RETURN HAUL]` badges, and dynamic market bonus notes. Active-contract view dynamically reflects any origin/destination facility and route weight rule.
  - **Tab 1 (Diesel & Garage):** Displays Dale Kowalski's Reliability and 10% loyalty discount status alongside discounted Refuel and Repair estimates matching `HaulCareer.cpp`.
  - **In-modal feedback toast:** Clamped cleanly below the modal frame (`my + mh + 12`, max `h - 46`) inside `810 px`.
- **Pause / Controls Overlay (`ShowHelp`):** `780×720` centered panel (`y = 45..765`) with subtitle `NORTH COUNTRY CORRIDOR    /    MILESTONES 4 & 5      PAUSED` and 18 evenly spaced rows adding `K` (Headlights), `G` (Weather), and `N` (Time of day) with zero clipping or overlap.

## Local build & verification criteria

`Build Unreal.cmd` compiles `LastHaulEditor` (Win64 Development); `Package Unreal.cmd` cooks and packages the standalone build to `Builds/Windows/LastHaul.exe`.

Automated headless checks run against the packaged executable:

- `Builds\Windows\LastHaul\Binaries\Win64\LastHaul.exe -HaulCheck -RenderOffscreen -unattended -log=HaulCheck_M4M5.log`
  - Required gates: `HAUL_WEIGHT PASS`, `HAUL_TRAILER PASS`, `HAUL_CIRCUIT PASS`, `HAUL_CAREER PASS`, `HAUL_TRAFFIC PASS`, `HAUL_ROUTES PASS`, `HAUL_ECONOMY PASS`, `HAUL_WEATHER PASS`, `HAUL_EVENTS PASS`, `HAUL_TEST PASS`
- `Builds\Windows\LastHaul\Binaries\Win64\LastHaul.exe -HaulKeys -RenderOffscreen -unattended -log=HaulKeys_M4M5.log`
  - Required gate: `HAUL_INPUT PASS`

## Verification results

Packaged standalone Windows Development verification (`Builds/Windows/LastHaul/Binaries/Win64/LastHaul.exe`, UE 5.9.0, `-RenderOffscreen -unattended`):

- **Build & package**: `Build Unreal.cmd` (`LastHaulEditor` Win64 Development) succeeded with `0` C++ errors and `0` C++ warnings across all 8 translation units; `Package Unreal.cmd` succeeded cleanly (`ExitCode = 0`, `BuildCookRun` `184.4 s`, Cook `0` errors / `0` warnings; packaged `Builds/Windows/LastHaul.exe` `174,080 B` and `Builds/Windows/LastHaul/Binaries/Win64/LastHaul.exe` `367,647,232 B`).
- **0–30 mph flat acceleration (`HAUL_WEIGHT PASS`, `-HaulCheck` `22.5 s`)**:
  - Tractor only (19,000 lb): `8.78 s`
  - Empty van (33,000 lb): `11.26 s`
  - Loaded van (71,000 lb): `21.82 s`
- **6% grade climb minimum speed & gear**:
  - Tractor only: `30.0 mph` (Gear 6)
  - Empty van: `30.0 mph` (Gear 6)
  - Loaded van: `29.7 mph` (Gear 6)
- **35 mph flat emergency stopping distance (Clear / Dry)**:
  - Tractor only: `22.2 m`
  - Empty van: `25.4 m`
  - Loaded van: `34.2 m`
- **Loaded 6% grade parking-brake hold**: `PASS` (`gradeHold=1`, zero drift at rest)
- **Trailer kinematics & surfaces (`HAUL_TRAILER PASS`)**: forward turn articulation `20.6 deg`, stable reverse backing `8.3 deg`, reverse jackknife guard cap `78.0 deg`, synchronized tractor + trailer reset (`reset=1`), bridge-seam impulse (`seamShake=0.20`).
- **Full `US 2` outer circuit (`HAUL_CIRCUIT PASS`)**:
  - Empty van: `2,292.7 m` completed, max lane error `14.3 cm`, max articulation `8.9 deg`, `0` hits
  - Loaded van: `2,292.7 m` completed, max lane error `14.3 cm`, max articulation `8.9 deg`, `0` hits
- **Core career, upkeep, upgrades, recovery & atomic save (`HAUL_CAREER PASS`)**: `t1_save=1`, `t2_rev_dup=1`, `t3_job2=1`, `t4_bak=1`, `t5_upkeep=1`, `t6_recovery=1`.
- **Ambient oncoming traffic (`HAUL_TRAFFIC PASS`)**: `count=4` vehicles including the new Pine Creek Logging Truck (`moved=1`, `laneClear=1`, `overlapHit=1`).
- **Two-route geometry & bridge limit (`HAUL_ROUTES PASS`)**: `cutoff=1`, `bridge=1`, `gravel=1`, `pine=1`, `roadside=1`, `heavyWarn=1` (72,000 lb overweight warning on `VT 14` bridge), `legalOk=1`.
- **Regional 3-facility economy & supply chain (`HAUL_ECONOMY PASS`)**: `offers=4`, `partsToNorm=1` (Parts delivery raises Riverton Paper stock to `Normal`), `paperPay=550` (`+$90` boosted Return Paper payout), `pineDone=1`, `rel=115`, `persist=1` (stock bands & reliability round-tripped through Schema v2 atomic save).
- **Weather, wet-road braking & day/night lighting (`HAUL_WEATHER PASS`)**: Empty van 35 mph emergency stop `clearStopM = 25.4 m` vs. `rainStopM = 30.0 m` (`1.18x` wet braking ratio, gate `> 1.12x`), `Fog` density `0.048`, auto-headlights `duskLights=1`, `nightLights=1`.
- **Roadside encounter & loyalty discount (`HAUL_EVENTS PASS`)**: `hankPay=125`, `rel=115`, `discount=0.90` (Dale Kowalski 10% loyalty discount active), `ignoreOk=1` (declining never blocks freight).
- **Aggregate driving test (`HAUL_TEST PASS`)**: `31.5 mph` peak; brake, reverse, steer, reset, and hold all passed.
- **Simulated input check (`-HaulKeys` `19.3 s` / `HAUL_INPUT PASS`)**: Verified driving, steering, braking, reverse (`V`), camera (`C`), parking brake (`Space`), Freight Board (`J` / `Tab` / `1–4` / `X`), headlights (`K`), weather cycle (`G`), time step (`N`), `Esc` precedence, and Roadside Recovery (`HAUL_KEYS_RECOVERY PASS`, `fuel=90.00`, `ignition=1`).
- **Save hygiene**: `0` leftover `TestWorldSave*` or `TestCareerSave*` `.json` / `.bak` / `.tmp` files in `Saved/` or `Builds/Windows/LastHaul/Saved/`.
- **Visual inspection (16 fresh PNGs in `Builds/Windows/LastHaul/Saved/*.png`)**: Verified `FreightBoard` (4 contracts, color-coded Regional Industry Bar, `[US 2 ONLY - >72K LB]` and `[RETURN HAUL]` badges, zero text overlap), `Controls` (all 18 rows including `K`/`G`/`N` inside `y = 45..765` with zero clipping), `PineCreekMill` (striped lumber bay, sawtooth shed, cedar stacks, sawdust pile, bay beacon, active Pine Creek contract HUD), `RidgeCutoff` (advance `36 TONS (72K LB)` and `VT 14 CUTOFF` signs + heavy-load Route Adviser warning), `RainDrive` (swept wipers, rain streaks, `RAIN LIGHTS ON` tag and `LIGHTS` pill), and `DuskHeadlights` (dusk sky, illuminated truss bridge & yard lamps, forward headlight beams). Optional non-gating visual polish noted by QA for future tuning: reducing halogen spotlight intensity (`Rig.cpp`) and darkening overcast sun/fog in `Rain` (`HaulDriver.cpp`). Hands-on gamepad and subjective driving-feel testing remain for a human driver.
