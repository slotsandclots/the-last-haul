# Milestones 2 & 3 implementation notes

## Overview & architecture

Milestones 2 and 3 build directly on the Milestone 1 coupled tractor-trailer driving proof (`UE 5.9`, deterministic 120 Hz rear-bogie bicycle + analytical kingpin articulation model) to deliver the complete playable trucking prototype on the Millhaven–Riverton corridor:

- **Milestone 2 (Complete Delivery Loop & Persistence):** Freight Board contract selection, Millhaven Loading Bay pickup, live Route Adviser guidance, Riverton Pull-Through and Reverse Bay (+bonus) delivery, settlement receipt, unique job IDs with double-pay protection, multi-job repeat play without restarting, and atomic JSON checkpoint saving with `.bak` fallback.
- **Milestone 3 (Truck Ownership, Upkeep, Upgrades, Recovery & Ambient Traffic):** Realistic diesel consumption and range estimation, distance/impact mechanical wear affecting torque and braking, Millhaven Diesel & Service canopy/garage with refueling, repairs, and 3 trade-off upgrades, zero-soft-lock Roadside Recovery, live cab `FUEL` / `COND` / `AIR` dashboard needles, and ambient oncoming traffic on the opposing lane.

All implementation choices adhere to `Documentation/The_Last_Haul_Design_v0.2.md` and `Documentation/M2_M3_Spec.md`: trucking-first gameplay, zero combat, zero survival-needs creep, untimed ordinary freight, ATS-style layered HUD, and guaranteed anti-soft-lock recovery.

## Separation of systems (§19.3)

| Module | Ownership | Responsibility |
|---|---|---|
| `Source/LastHaul/HaulCareer.h/.cpp` | Core Systems | Pure career, contract catalog, bay load/unload validation, double-pay guard (`SettledJobIds`), fuel/wear math, upgrade modifiers, recovery rules, and atomic JSON persistence (`SaveAtomic` / `LoadWithFallback`). Only this module mutates cash, settles contracts, or writes saves. |
| `Source/LastHaul/HaulMesh.h` & `Range.cpp` | Environment & Facilities | Single-source-of-truth bay predicates (`InMillhavenLoadBay`, `InMillhavenServiceBay`, `InRivertonPullBay`, `InRivertonReverseBay`), Millhaven Loading Bay markings/beacons, Millhaven Diesel & Service canopy/pumps/shed, Riverton drop-zone floodlighting & signage, and New England roadside scenery. |
| `Source/LastHaul/Rig.cpp`, `Trailer.cpp`, `Traffic.cpp` | Vehicle, Cab & Traffic | Live rotating cab `FUEL` / `COND` / `AIR` dash needles and cab trim (`Rig.cpp`), interior cargo-bay dome lighting on door open (`Trailer.cpp`), and 3 procedural oncoming vehicles (`Traffic.cpp`) running counter-clockwise in the opposing lane with polite yield logic. |
| `Source/LastHaul/HaulDriver.h/.cpp` | Simulation & Integration | Wires `FCareerState` modifiers (`PowerFactor`, `BrakeFactor`, `FuelBurnFactor`), `TrailerCenter` bay validation, checkpoint saving (including en-route Riverton Bridge checkpoint), modal input precedence (`J` / `E` / `B` / `Tab` / `1–5` / `X` / `Esc`), Route Adviser computation, live air-pressure & gauge animation, and expanded `-HaulCheck` / `-HaulKeys` suites. |
| `Source/LastHaul/HaulHUD.cpp` | UI & Presentation | Read-only Canvas HUD at `1440×810` virtual coordinates: Top-Left Route Adviser & Career strip, Lower-Right Instrument Cluster with Fuel/Cond bars, Bottom-Center Bay Prompt, Top-Right Delivery Receipt card, Stationary `860×580` Freight Board & Diesel/Garage modal, and 15-row Pause/Controls overlay. |

## Facility bay coordinates (flat `Elevation == 0`)

- **Millhaven Loading Bay (`InMillhavenLoadBay`):** `X = [2450, 5250]`, `Y = [3650, 4650]` (`28 × 10 m`). Checked against tractor or trailer center; Millhaven slalom cones cleared from approach lanes.
- **Millhaven Diesel & Service Bay (`InMillhavenServiceBay`):** `X = [-2400, 0]`, `Y = [3750, 4950]` (`24 × 12 m`). Checked against tractor position so bobtail or coupled rigs can refuel, repair, and install upgrades under the `560 cm` steel canopy (`1.52 m` roof clearance over the `408 cm` dry van).
- **Riverton Pull-Through Bay (`InRivertonPullBay`):** `X = [61200, 65600]`, `Y = [-19150, -18050]` (`44 × 11 m`). Checked against `TrailerCenter` (`TrailerPos - TrailerFwd * 621.5`).
- **Riverton Reverse Bay (`InRivertonReverseBay`):** `X = [57800, 59200]`, `Y = [-19450, -17050]` (`14 × 24 m`). Checked against `TrailerCenter` so the full dry van must sit inside the reverse lane to earn the skill bonus.

## Economy, contracts & ownership balance

- **Starting state:** `$850` cash, `420 / 450 L` diesel (`93%`, `~580 mi` loaded range), `92%` condition (`Wear = 0.08`), stock tractor.
- **Three untimed Millhaven -> Riverton offers (unique incrementing `JobId`s starting at `#101`):**
  - **Crated Replacement Parts:** `17,240 kg` (`71,000 lb` gross), `$450` base + `$150` reverse bonus.
  - **Heavy Mill Valve & Bearing Kits:** `21,500 kg` (`80,400 lb` gross), `$540` base + `$160` reverse bonus.
  - **Shop Tools & Electrical Spares:** `11,800 kg` (`59,000 lb` gross), `$380` base + `$120` reverse bonus.
- **Damage deduction:** Compares `Wear - JobStartWear` against a `3%` road-wear deadzone so normal driving wear (`~0.008 / km`, `~1.8%` per trip) always pays `$0` deduction. Impact damage above the deadzone is capped at `25%` of `BasePay`.
- **Fuel & wear:** `0.28–0.42 L/km` scaled by load, throttle, and `FuelBurnFactor()`, plus `0.0012 L/s` idle burn. Diesel costs `$1.45/L`; repairs cost `max($20, round($420 * Wear))`. Both support partial purchases when low on cash. Mechanical wear smoothly reduces `PowerFactor` (`1.0 -> 0.72`) and `BrakeFactor` (`1.0 -> 0.80`).
- **Upgrades (installed at Millhaven Diesel & Service):**
  - **Turbocharger (`$650`):** `+20%` climb torque (`PowerFactor × 1.20`), `+12%` fuel burn (`FuelBurnFactor × 1.12`).
  - **Heavy Air Brakes (`$550`):** `+18%` stopping power (`BrakeFactor × 1.18`).
  - **Auxiliary Fuel Tanks (`$500`):** expands tank capacity from `450 L` to `675 L` (`+50%`).
- **Anti-soft-lock Roadside Recovery (`B`):** Charges `min(Cash, $120)` (`$0` when broke), tops diesel to at least `90 L`, repairs wear to at most `0.55`, relocates tractor and trailer cleanly to `SafeRear` / `SafeHeading`, restores ignition, and preserves any active contract and cargo.

## Save-file atomicity & integrity

- **Atomic write (`SaveAtomic`):** Serializes versioned JSON (`SchemaVersion = 1`) including `Cash`, `CompletedJobs`, `NextJobId`, `SettledJobIds`, `Stage`, `ActiveJob`, `Offers`, `LastReceipt`, fuel/wear/upgrades, and `Safe*` checkpoint pose -> writes `CareerSave.json.tmp` -> reads back and validates JSON parse -> rotates existing `CareerSave.json` to `CareerSave.json.bak` -> moves `.tmp` over `CareerSave.json`.
- **Resilient load (`LoadWithFallback`):** Parses `CareerSave.json`; if missing, truncated, corrupt, or unsupported schema, falls back automatically to `CareerSave.json.bak`, clamps/sanitizes all fields, and prevents any already-settled job ID from re-opening as active.
- **Test isolation:** Automated `-HaulCheck` runs write exclusively to `Saved/TestCareerSave.json` and remove all `.json` / `.bak` / `.tmp` artifacts afterward so player saves in `Saved/CareerSave.json` are never touched.

## Local build & verification criteria

`Build Unreal.cmd` compiles `LastHaulEditor` (Win64 Development); `Package Unreal.cmd` cooks and packages the standalone build to `Builds/Windows/LastHaul.exe`.

Automated headless checks run against the packaged executable:

- `Builds\Windows\LastHaul\Binaries\Win64\LastHaul.exe -HaulCheck -RenderOffscreen -unattended -log=HaulCheck_M2M3.log`
  - `HAUL_WEIGHT PASS`, `HAUL_TRAILER PASS`, `HAUL_CIRCUIT PASS`, `HAUL_CAREER PASS`, `HAUL_TRAFFIC PASS`, `HAUL_TEST PASS`
- `Builds\Windows\LastHaul\Binaries\Win64\LastHaul.exe -HaulKeys -RenderOffscreen -unattended -log=HaulKeys_M2M3.log`
  - `HAUL_INPUT PASS`

## Verification results

Packaged standalone Windows Development verification (`Builds/Windows/LastHaul/Binaries/Win64/LastHaul.exe`, UE 5.9.0, `-RenderOffscreen -unattended`):

- **Build & package**: `Build Unreal.cmd` (`LastHaulEditor` Win64 Development) succeeded with 0 errors and 0 project warnings; `Package Unreal.cmd` succeeded cleanly (ExitCode `0`, cooked & archived in `1m 29s`).
- **0–30 mph flat acceleration (`HAUL_WEIGHT PASS`)**:
  - Tractor only (19,000 lb): `8.78 s`
  - Empty van (33,000 lb): `11.26 s`
  - Loaded van (71,000 lb): `21.82 s`
- **6% grade climb minimum speed & gear**:
  - Tractor only: `30.0 mph` (Gear 6)
  - Empty van: `30.0 mph` (Gear 6)
  - Loaded van: `29.7 mph` (Gear 6)
- **35 mph flat emergency stopping distance**:
  - Tractor only: `22.2 m`
  - Empty van: `25.4 m`
  - Loaded van: `34.2 m`
- **Loaded 6% grade parking-brake hold**: `PASS` (`gradeHold=1`, zero drift at rest)
- **Trailer kinematics & surfaces (`HAUL_TRAILER PASS`)**: forward turn articulation `20.6 deg`, stable reverse backing `8.3 deg`, reverse jackknife guard cap `78.0 deg`, synchronized tractor + trailer reset `PASS`, bridge-seam impulse (`0.20` shake) verified.
- **Full Millhaven–Riverton circuit (`HAUL_CIRCUIT PASS`)**:
  - Empty van: `2,292.7 m` completed, max lane error `14.3 cm`, max articulation `8.9 deg`, `0` hits
  - Loaded van: `2,292.7 m` completed, max lane error `14.3 cm`, max articulation `8.9 deg`, `0` hits
- **Career, economy, upgrades, recovery & atomic save (`HAUL_CAREER PASS`)**:
  - `t1_save=1` (accept -> load -> atomic save/reload preserves cash, stage, contract, cargo, and checkpoint)
  - `t2_rev_dup=1` (Riverton Reverse Bay payout + strict `SettledJobIds` double-pay rejection)
  - `t3_job2=1` (second contract completed in same session without restart)
  - `t4_bak=1` (corrupt primary save cleanly recovered from `.bak`)
  - `t5_upkeep=1` (fuel burn, refuel, impact wear, repair, Turbocharger `PowerFactor`/`FuelBurnFactor`, Heavy Air Brakes `BrakeFactor`, Aux Tanks `675 L`)
  - `t6_recovery=1` (zero-cash + empty tank + 90% wear Roadside Recovery restores `>= 90 L`, reduces wear, preserves job & cargo, cash stays `>= 0`)
  - Save hygiene: `0` leftover `TestCareerSave.json` / `.bak` / `.tmp` files in `Saved/` or `Builds/Windows/LastHaul/Saved/`.
- **Ambient traffic (`HAUL_TRAFFIC PASS`)**: `count=3` opposing-lane vehicles (`moved=1`, `laneClear=1` with zero player right-lane interference, `overlapHit=1` collision check verified).
- **Aggregate driving test (`HAUL_TEST PASS`)**: `31.5 mph` peak; braking, reverse, steering, reset, and hold all passed.
- **Simulated input check (`-HaulKeys` / `HAUL_INPUT PASS`)**: verified driving (`speed 2.00`, `heading -0.037`), steering, braking, reverse (`V`), camera (`C`), parking brake (`Space`), Freight Board (`J`), tab switch (`Tab`), offer accept (`1`), active-contract `L`-guard, cancel (`X`), `Esc` modal precedence, Roadside Recovery (`B` -> `HAUL_KEYS_RECOVERY PASS fuel=90.00 ignition=1`), and pause/resume.
- **Visual inspection (12 fresh captures in `Builds/Windows/LastHaul/Saved/*.png`)**: Verified live `FUEL`/`COND`/`AIR` cab needles and overhead CB console (`Cab`, `Climb`, `Bend`, `Passenger`), Millhaven Diesel & Service canopy clearance/pumps/shed (`ServiceStation`, `Tractor`), crisp zero-overlap Dispatch & Garage modal across both tabs (`FreightBoard`, `ServiceGarage`), Riverton Pull-Through Bay with active Route Adviser & unload prompt (`RivertonMill`), interior cargo dome lighting (`TrailerLoaded`, `Chase`), and 15-row Controls pause overlay (`Controls`). Hands-on gamepad and subjective driving-feel testing remain for a human driver.
