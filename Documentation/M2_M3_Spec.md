# The Last Haul — Milestones 2 & 3 Design & Balance Specification

**Document:** `Documentation/M2_M3_Spec.md`  
**Scope:** Milestone 2 (Complete Delivery Loop & Atomic Save) + Milestone 3 (Truck Ownership, Upkeep, Upgrades, Recovery & Ambient Traffic)  
**Authority:** Compliant with `Documentation/The_Last_Haul_Design_v0.2.md` and `Documentation/The Last Haul - Pre-production Assessment and Roadmap.md`  
**Status:** Authoritative implementation & verification spec for Milestones 2–3 on the Millhaven–Riverton corridor (`UE 5.9`, 120 Hz vehicle sim).

---

## 1. Design Pillar Compliance Check (v0.2)

Every Milestone 2 & 3 system is audited against the LOCKED and RECOMMENDED pillars in `The_Last_Haul_Design_v0.2.md` (§0.3, §2, §6, §8, §16, §18–§21):

| v0.2 Pillar / Rule | Milestone 2 & 3 Implementation | Compliance Guardrail |
|---|---|---|
| **Trucking is the main activity (§2.1, LOCKED)** | Full loop is driving, coupling, bay positioning, loading, delivering, refueling, repairing, and upgrading the player's own tractor. | Zero base-building, zero fleet/employee management, zero on-foot warehouse minigames. |
| **No combat / dangerous road, not hostile world (§2.6, LOCKED)** | Challenge comes from 6% grades, heavy 71k–80k lb loads, gravel transitions, reverse docking, fuel/wear planning, and sharing the road with civilian traffic. | Zero weapons, zero hostile NPCs, zero ambushes. Oncoming traffic yields politely if the player crosses lanes. |
| **Life on the road, not survival chores (§2.8, §20.2)** | Only fuel (`L`) and mechanical wear (`%`) are tracked—both directly tied to driving, load mass, and real impacts. | Zero hunger, thirst, temperature, scavenging, or mandatory sleep timers. |
| **Untimed ordinary freight & player freedom (§8.8, Roadmap §02)** | All regional freight offers are untimed; players may free-drive (`Stage == None`), stop for service mid-haul, or miss a turn and circle back without silent job failure. | No countdown clocks or punitive delivery deadlines; canceling a job clears cargo with `$0` pay and never locks the board. |
| **ATS-style layered UI (§3.1G, §16.1–§16.3)** | **In-drive layer:** compact top-left Route Adviser, lower-right instrument + Fuel/Cond bars, contextual bottom-center bay prompt, live cab dash needles (`FUEL`, `COND`, `AIR`). **Stationary layer:** `J` modal (Freight Board / Diesel & Garage) and `Esc` Controls overlay. | On-road HUD stays uncluttered and never obscures side mirrors or forward sightlines. |
| **Guaranteed anti-soft-lock recovery (§6.6, §18.4, Roadmap §06)** | Roadside Recovery (`B`) costs `min(Cash, $120)`—**free (`$0`) when broke**—restores `>= 90 L` diesel, lowers wear to `<= 55%`, relocates tractor + trailer together to the last safe checkpoint, and preserves active contracts/cargo. Partial refuel/repair prevent low-cash deadlocks. | Tested explicitly under simultaneous `Cash == $0`, `Fuel == 0 L`, and `Wear == 90%`. |
| **Separation of systems (§19.3)** | Economy, contracts, upkeep, upgrades, and atomic JSON persistence live in `HaulCareer.h/.cpp`, separate from vehicle sim (`HaulDriver.*`), world (`Range.cpp`/`HaulMesh.h`), vehicles/traffic (`Rig.cpp`, `Trailer.cpp`, `Traffic.cpp`), and presentation (`HaulHUD.cpp`). | Only `HaulCareer` mutates cash, settles contracts, and writes saves; UI requests actions and displays state. |

---

## 2. Exact Facility Bay Coordinates & Signage Plan

All four bays sit on flat ground (`Haul::Elevation(x) == 0`) inside the paved Millhaven (`InMillhavenYard`) and Riverton (`InRivertonYard`) aprons. Single-source-of-truth query helpers live in `Source/LastHaul/HaulMesh.h` (`namespace Haul`) and are shared by `Range.cpp`, `HaulDriver.cpp`, and automated tests.

| Facility Bay | `HaulMesh.h` Helper | Exact Bounds (cm) | Size (m) | Trigger Reference Point | Visual & Signage Plan (`Range.cpp`) |
|---|---|---|---|---|---|
| **Millhaven Loading Bay** | `InMillhavenLoadBay(V p)` | `X = [2450, 5250]`<br>`Y = [3650, 4650]` | `28.0 × 10.0` | Tractor (`GetActorLocation()`) **or** Trailer center inside bay | Yellow/cream perimeter stripes + `LOAD BAY` / flow arrows in front of Millhaven Freight Co-op (`X=3850, Y=6000`). Staged pallets & crates tucked safely along dock apron (`Y=4950..5100`, clear of bay). Amber corner beacons (`M_Lamp`) + overhead sign `LOADING BAY / PRESS E`. **Clearance rule:** shift/trim Millhaven slalom cones (`Y <= 2500` or clear of `X=2000..5600`) so a 20.35 m coupled rig swings cleanly in and out without snagging. |
| **Millhaven Diesel & Service Bay** | `InMillhavenServiceBay(V p)` | `X = [-2400, 0]`<br>`Y = [3750, 4950]` | `24.0 × 12.0` | Tractor (`GetActorLocation()`) inside bay (allows bobtail or coupled service) | Drive-through steel canopy (`X=-2200..-200, Y=4350`, soffit `Z=560` giving `1.52 m` clearance over the `408 cm` dry van), columns outside driving lane (`Y <= 3600` and `Y >= 5050`), 2 vintage diesel pumps + canopy under-lights (`M_Lamp`) along `Y=5020`, repair shed behind (`X=-1200, Y=5850`). Gold/white floor bay stripes. Signs: `MILLHAVEN DIESEL & SERVICE` + `FUEL / REPAIR / UPGRADES`. **Obstacle rule:** `block()` ONLY on solid shed & north fuel island (`Y >= 5000`); drive-through lane `X=[-2400,0], Y=[3750,4950]` is 100% unobstructed. |
| **Riverton Pull-Through Bay** | `InRivertonPullBay(V p)` | `X = [61200, 65600]`<br>`Y = [-19150, -18050]` | `44.0 × 11.0` | **Trailer Center** (`TrailerPos - TrailerFwd * 621.5`) inside bay | Forgiving open-ended yellow/gold drop zone around painted `X=61600..65200, Y=-18950..-18250` markings, flow arrows, warm dock floodlamps (`M_Lamp`), sign `PULL-THROUGH BAY (E)`. Passing the main gate or gravel apron earns nothing. |
| **Riverton Reverse Bay** | `InRivertonReverseBay(V p)` | `X = [57800, 59200]`<br>`Y = [-19450, -17050]` | `14.0 × 24.0` | **Trailer Center** (`TrailerPos - TrailerFwd * 621.5`) inside bay | High-visibility yellow/cream reverse dock lines (`X=58160..58860, Y=-17250..-19250`), visual guide cones (non-blocking so light grazes never trap the trailer), warm dock floodlamps, sign `REVERSE BAY +$150 BONUS`. Checking `TrailerCenter` guarantees the 48-ft van is genuinely backed into the bay even if the tractor nose sits slightly north of `Y=-17050`. |

### Corridor & Environmental Clearance Invariants
- **Main road invariant:** No `block()` obstacle may encroach within `RoadDistance < 650 cm` of the stadium highway centerline (`First = -12500`, `Last = 79500`, `Radius = 7000`).
- **Regional New England props:** Route shields (`US 2` / `VT 14`), wooden guardrails, distant red-barn / shuttered rest-area silhouettes, and 2 parked yard utility vehicles must sit strictly outside all road shoulders and all 4 bay bounding boxes.
- **Ambient oncoming traffic (`Traffic.cpp`):** 3 distinct procedural vehicles (forest-green 1990s pickup, faded slate-blue sedan/wagon, cream-and-rust box truck) run counter-clockwise on the inner opposing lane (`r = Haul::Radius - 204`, `11–14 m/s`), never entering the player's right lane (`r = Haul::Radius + 204`) and yielding smoothly if the player crosses into the opposing lane within `22 m`.

---

## 3. Freight Contract Catalog & Delivery Rules

All Milestone 2–3 contracts originate at **Millhaven Freight Co-op** and deliver to **Riverton Paper Mill** (`~1.42 mi` clockwise corridor distance; standard 48-ft dry van required). Every offer generated by `RefreshOffers()` receives a monotonically increasing unique `Id` (`NextJobId` starting at `101`).

| Slot | Contract Title / Cargo Family | Cargo Mass | Total Gross (w/ Dry Van) | Base Pay | Optional Reverse Bonus | Handling Identity |
|---|---|---|---|---|---|---|
| `[1]` | **Crated Replacement Parts** | `17,240 kg` (`38,000 lb`) | `32,210 kg` (`71,000 lb`) | `$450` | `+$150` (`$600` max) | Baseline regional haul matching Milestone 1 loaded benchmark; balanced grade & braking feel. |
| `[2]` | **Heavy Mill Valve & Bearing Kits** | `21,500 kg` (`47,400 lb`) | `36,470 kg` (`80,400 lb`) | `$540` | `+$160` (`$700` max) | Max-weight U.S. 5-axle load (~80k lb gross); visibly slows 6% grade climb and rewards Turbocharger & Heavy Air Brakes. |
| `[3]` | **Light Local Hardware** (`Shop Tools & Electrical Spares`) | `11,800 kg` (`26,000 lb`) | `26,770 kg` (`59,000 lb`) | `$380` | `+$120` (`$500` max) | Forgiving lighter load for quick turnaround, lower fuel burn, and confident hill/bend handling. |

*(Spec alignment note: Slot 2 sits at `$540 + $160` and Slot 3 uses the specific cargo name `Shop Tools & Electrical Spares` in `HaulCareer.cpp` so all three offers have clear weight-to-pay proportionality: `~$14.60/t` light -> `~$26.10/t` standard -> `~$25.10/t` heavy, with `$120–$160` reverse bonuses representing a meaningful 29%–33% skill reward.)*

### Contract State Machine & Settlement Rules
1. **Stages:** `EJobStage::None` (Free Drive) -> `Accepted` (drive to Millhaven Loading Bay with trailer coupled) -> `Loaded` (cargo loaded, doors animate, mass applied, Route Adviser guides to Riverton Mill) -> `None` (paid, receipt shown, fresh offers generated immediately without restart).
2. **Untimed:** Zero expiration timers. Free-driving off-route or stopping at Millhaven Diesel & Service mid-haul never cancels or penalizes an active job.
3. **Cancel rule (`X` in Freight Board):** Clears active job and trailer cargo (`TrailerLoaded = false`), awards `$0`, never touches `SettledJobIds`, and refreshes offers.
4. **Damage deduction (fair & clean-run friendly):**
   - On job acceptance, record `JobStartWear = Wear`.
   - At delivery, compute `AddedWear = Wear - JobStartWear`.
   - Apply a **3% road-wear deadzone** (`ExcessWear = max(0.0, AddedWear - 0.03)`) so normal driving wear (~1.5%–2.0% per trip) ALWAYS yields **`$0` Damage Deduction**.
   - Only significant collision damage during the job incurs a deduction: `DamagePenalty = clamp(round(ExcessWear * BasePay * 2.0), 0, round(BasePay * 0.25))` (strictly capped at 25% of `BasePay`).
5. **Double-pay prevention (hard invariant):**
   - `TryUnloadAtDestination` rejects immediately if `Stage != Loaded` **or** `SettledJobIds.Contains(ActiveJob.Id)`.
   - On valid settlement: insert `ActiveJob.Id` into `SettledJobIds`, increment `CompletedJobs`, credit `TotalPaid = BasePay + ReverseBonus - DamagePenalty`, populate `LastReceipt` (`ShowTimer = 7.5 s`), set `Stage = None`, call `RefreshOffers()`, and write an atomic save checkpoint.
   - Pressing `E` twice at the dock or reloading after delivery can never pay the same `JobId` twice.
6. **Atomic Save & Backup (`Saved/CareerSave.json`):**
   - Checkpoints written on: contract accept, origin load, en-route Riverton Bridge pass (`X in [68500, 73000], Y < -13000` while loaded), destination delivery, service/upgrade purchase, and roadside recovery.
   - Write protocol: serialize JSON (including schema version, `Cash`, `CompletedJobs`, `NextJobId`, `SettledJobIds`, `Stage`, `ActiveJob`, `FuelLiters`, `FuelCapacityLiters`, `Wear`, `JobStartWear`, upgrade flags, and `Safe*` rig/trailer pose) -> write `.tmp` -> read back & verify JSON parse -> copy existing save to `.bak` -> move `.tmp` over main save.
   - Load protocol: parse main save -> on missing/corrupt/invalid schema, fall back to `.bak` -> clamp/sanitize all numeric fields -> notify player on restore or backup recovery.
   - **Test isolation:** Automated `-HaulCheck` runs MUST use a temporary path (`Saved/TestCareerSave.json`) and delete `.json` / `.bak` / `.tmp` upon completion so player saves are never touched.

---

## 4. Economy & Truck Ownership Balance

### Starting State (Used Owner-Operator Rig, v0.2 §6.2–§6.3)
- **Starting Cash:** `$850` (enough to operate comfortably, afford fuel/repairs, or commit early to one upgrade with a tight cash cushion).
- **Starting Fuel:** `420 L` / `450 L` (`93%`, `~580 mi` loaded range).
- **Starting Condition:** `92%` (`Wear = 0.08`, roadworthy but visibly used).
- **Starting Upgrades:** None (`HasTurbo = false`, `HasHeavyBrakes = false`, `HasAuxTanks = false`).

### Fuel & Wear Math
| Parameter | Formula / Value | Design Rationale |
|---|---|---|
| **Diesel Price** | `$1.45 / L` | Grounded regional post-Break diesel pricing; partial fill allowed if `Cash` is lower than full tank cost (`Cash` never goes negative). |
| **Tank Capacity** | `450 L` base / `675 L` with Aux Tanks (`+50%`) | Matches North American dual saddle tanks; visible range expansion in HUD (`EstimatedRangeMiles`). |
| **Fuel Consumption** | Base `~0.28 L/km` empty to `~0.42 L/km` loaded, scaled by throttle & `FuelBurnFactor()`, plus `0.0012 L/s` idle burn. | Predictable, real-world heavy diesel scale (~5.6 mpg loaded); readable without turning short trips into gas-station chores. |
| **Out of Diesel** | At `FuelLiters <= 0.001`: `FuelEmpty = true`, `Ignition = false`, `gas = 0`, HUD red warning + `"Out of diesel / Press B for roadside recovery"`. | Clear failure signal with immediate, zero-soft-lock recovery. |
| **Distance Wear** | `~0.008 / km` (`~1.8%` per full `2.3 km` round trip; ~125 km full wear span). | Noticeable over multi-haul careers; never interrupts every trip. |
| **Impact Wear** | Solid obstruction or traffic impact at `v > 1.5 m/s`: `+clamp((v - 1.5) * 0.025, 0.01, 0.12)` (`1%–12%`). | Rewards careful driving & mirror use without brittle instant-totaling. |
| **Wear Performance Curve** | `PowerFactor`: `lerp(1.0, 0.72, Wear)` (up to `-28%` torque at 100% wear).<br>`BrakeFactor`: `lerp(1.0, 0.80, Wear)` (up to `-20%` braking at 100% wear). | Truck feels progressively tired as condition drops, motivating preventive maintenance without rendering it unsteerable. |
| **Repair Cost** | `max($20, round($420 * Wear))` when `Wear > 0.01`. Partial repair proportional to `Cash` when low on funds. | Initial 8% wear costs `$34`; 50% wear costs `$210`; 100% overhaul costs `$420` (~1 contract). |

### Truck Upgrades (Clear Mechanical Trade-Offs)
Purchased only while stopped inside **Millhaven Diesel & Service Bay** (`J` -> Tab 2 or `E` at bay):

| Key | Upgrade | Cost | Mechanical Effect | Trade-Off / Role |
|---|---|---|---|---|
| `[3]` | **Turbocharger** | `$650` | `PowerFactor × 1.20` (`+20%` climb torque) | **`FuelBurnFactor × 1.12` (`+12%` fuel burn)**. Directly weighs faster 6% climbs with heavy 80k lb loads against higher fuel use and shorter range. |
| `[4]` | **Heavy Air Brakes** | `$550` | `BrakeFactor × 1.18` (`+18%` stopping power) | Capital outlay (`$550`); noticeably shortens 35 mph emergency stops, downhill speed control, and gravel apron braking. |
| `[5]` | **Auxiliary Fuel Tanks** | `$500` | `FuelCapacityLiters = 675 L` (`+50%` capacity) | Capital outlay (`$500`) with zero speed/brake gain; dramatically extends range (`~580 -> ~900+ mi`) and pairs cleanly with the Turbocharger's +12% burn. |

### Progression & Balance Verification
- **Net profit per clean haul:** `$380–$540` base (`$500–$700` w/ reverse bonus) minus `~$2–$5` fuel and `~$8` normal wear = **`$370–$687` net profit**.
- **All 3 upgrades total `$1,700`:** Starting from `$850`, a player can afford their first upgrade immediately (risking a thin cash reserve) or after 1 clean delivery, and outfit the full rig in **2–3 deliveries**—ideal pacing for the Milestone 2–3 playable slice.
- **Roadside Recovery (`B`):** Costs `min(Cash, $120)` (`$0` when broke), tops fuel to `>= 90 L`, repairs wear to `<= 0.55`, relocates tractor + trailer safely to `SafeRear`/`SafeHeading` (or Millhaven start line), restores `Ignition = true`, and keeps the active contract & cargo intact.

---

## 5. Controls, Modal Precedence & UX Ergonomics

### Control Map (Zero Key Conflicts)
| Action | Keyboard | Gamepad | Context / Guard |
|---|---|---|---|
| Drive / Brake | `W / S` (or Arrows) | `RT / LT` | Driving view only (paused when `ShowHelp` or `ShowBoard` open) |
| Steer | `A / D` (or Arrows) | `Left Stick` | Driving view only |
| Drive / Reverse | `V` | `B` | Stopped (`|Speed| <= 0.35 m/s`) |
| Parking Brake | `Space` | `A` | Anytime in driving view |
| **Freight Board / Garage** | **`J`** | **`View` (`Special_Left`)** | Stopped (`|Speed| < 0.35 m/s`). Auto-opens **Tab 1 (Service)** if inside `InMillhavenServiceBay`, else **Tab 0 (Freight Board)**. |
| **Context Bay Action** | **`E`** | `—` | Stopped inside bay: Loads (`Accepted` in Millhaven Load Bay), Unloads (`Loaded` in Riverton Pull/Reverse Bay), or opens Garage (`InMillhavenServiceBay`). |
| **Roadside Recovery** | **`B`** | `—` | Available in driving view **and** inside `ShowBoard`. |
| Switch Modal Tab | `Tab` | `—` | While `ShowBoard` is open (`0 = Freight Board`, `1 = Diesel & Garage`) |
| Board / Service Selection | `1–3` (Tab 0) / `1–5` (Tab 1) | `—` | Tab 0: accept offer 1–3; Tab 1: Refuel / Repair / Upgrades (requires Service Bay) |
| Cancel Active Contract | `X` | `—` | Inside `ShowBoard` Tab 0 only (prevents accidental mid-drive cancels) |
| Free-Drive Load Toggle | `L` | `D-Pad Up` | Stopped & coupled. Free Drive (`Stage == None`) only; during active contract displays `"Load controlled by active contract / Use E at bay or cancel in J"`. |
| Hitch / Unhitch Trailer | `T` | `D-Pad Down` | Stopped. Allowed during contracts (e.g. bobtailing to service); bay load/unload requires trailer coupled. |
| Camera / Look / Center | `C` / `RMB` / `F` | `X` / `R-Stick` / `R3` | Driving view |
| Reset / Checkpoint Recover | `R` | `Y` | Free Drive: reset to Millhaven line. Active contract: recover safely to `SafeRear` preserving job & cargo. |
| Engine / Mirrors / HUD | `I` / `M` / `H` | `—` | `I` requires stopped (`|Speed| < 0.25 m/s`) |
| Pause / Controls / Close | `Esc` / `F1` | `Start` | **Precedence rule:** If `ShowBoard` is open, `Esc` closes `ShowBoard` first (does not stack `ShowHelp` over `ShowBoard`). `Q` quits only when `ShowHelp` is open. |

### HUD, Cab Gauge & Layout Ergonomics (`1440×810` Virtual Grid)
1. **Top-Left Route Adviser & Career Strip** (`x=22, y=20`, compact width `~400–430 px`, height `~88–104 px`):
   - Shows `$Cash`, `N DONE`, active job badge (`FREE DRIVE` vs `CONTRACT: <Cargo> -> Riverton Mill`), and when `Stage != None`, contextual `RouteGuideText` + `RouteRemainingMi` (`1.42 MI`).
   - Kept strictly in the upper-left corner so it never overlaps the driver-side mirror or hood sightline.
2. **Lower-Right Instrument Cluster (`cardW = 268 px`)**:
   - Retains M1 Speed (`MPH`), Gear (`PARK` / `R` / `D1–D8`), RPM bar, Odometer (`MI`), Rig/Load + Gross Weight strip, and conditional `TRAILER / JACKKNIFE` & `GRAVEL / DIRT` tags.
   - Adds two compact horizontal status bars cleanly integrated into the cluster without crowding:
     - **FUEL**: `%` + `~XXX MI` range (cream normal, gold/amber `< 20%`, alert red when empty).
     - **COND**: truck condition `%` (cream normal, gold/amber `< 50%`, alert red `< 20%`).
3. **Bottom-Center Contextual Bay Prompt** (`BayPrompt` non-empty):
   - Positioned cleanly above the lower-left notice lane (`y ≈ h - 120`, centered horizontally) or width-bounded so `BayPrompt` and lower-left `Notice` can never overlap.
   - Example prompts:
     - `MILLHAVEN LOADING BAY   /   Press E to load <Cargo>`
     - `MILLHAVEN DIESEL & SERVICE   /   Press E or J for fuel, repair & upgrades`
     - `RIVERTON PULL-THROUGH BAY   /   Press E to unload ($<BasePay>)`
     - `RIVERTON REVERSE BAY (+$<RevBonus>)   /   Press E to unload`
4. **Top-Right Delivery Receipt Card** (`LastReceipt.ShowTimer > 0`, 7.5 s):
   - Displays Cargo, Base Pay, Reverse Bonus (if earned), Damage Deduction (only if `> $0` or shown as `$0`), and bold `TOTAL CREDITED +$XXX`.
5. **Stationary Freight Board & Garage Modal (`ShowBoard == true`, `860 × 580` centered)**:
   - Displays Cash, Fuel, Condition, and owned upgrade badges in header; Tab bar `[TAB]  1. FREIGHT BOARD  |  2. DIESEL & GARAGE`.
   - Tab 1 shows clear green/gold `AT MILLHAVEN DIESEL & SERVICE` badge vs soft reminder `"Drive to Millhaven Diesel & Service bay to refuel, repair, or install upgrades"`, plus `INSTALLED` tags on owned upgrades and live refuel/repair cost estimates.
6. **Controls Pause Screen (`ShowHelp == true`)**:
   - Must accommodate all 15 control rows cleanly above the bottom divider (`ESC / START Resume` / `Q Quit`) by tightening row pitch (`~28–29 px`) or slightly expanding panel height (`~640 px`) with zero overflow or overlap.
7. **Live Cab Dashboard Gauges (`Rig.cpp`)**:
   - Left small dial (`y = -83`): `FUEL` needle (`-124°` empty -> `+124°` full).
   - Middle-right small dial (`y = -31`): `COND` needle (`-124°` 0% -> `+124°` 100% healthy).
   - Far-right small dial (`y = -18`): `AIR` needle (`-124°` 0 -> `+124°` full tank pressure, visibly dipping on air-brake hiss and recharging while engine idles).
   - All needles use `M_Lamp` emissive orange with crisp `FUEL` / `COND` / `AIR` dash legends readable from the default cab camera.

---

## 6. Acceptance Criteria for `@code-reviewer` & `@qa-verifier`

### Code & Design Review Gate (`@code-reviewer`)
- [ ] **Pillar & scope compliance:** Zero combat, zero survival-needs creep, untimed ordinary freight, clean system separation (`HaulCareer` vs `HaulDriver` vs `HaulHUD` vs `Range`/`Rig`/`Trailer`/`Traffic`).
- [ ] **Exact coordinate agreement:** `HaulMesh.h` bay predicates, `Range.cpp` bay markings/obstacles, `HaulDriver.cpp` bay triggers (including `TrailerCenter` at Riverton bays), and `HaulCareer.cpp` state transitions match identically.
- [ ] **Obstacle & traffic safety:** Zero `block()` boxes inside any of the 4 bays or within `RoadDistance < 650`; Millhaven slalom cones clear of Loading Bay approach; oncoming traffic stays on opposing inner lane, yields within 22 m if player crosses over, and `TrafficActors` are destroyed in `EndPlay()`.
- [ ] **Double-pay & state integrity:** `SettledJobIds` blocks repeat payouts on double-`E` or save reload; `L` cannot desync cargo during an active contract; `Esc` closes `ShowBoard` cleanly without stacking `ShowHelp`; damage penalty ignores normal distance wear (`3%` deadzone) and caps at 25% of base pay.
- [ ] **Atomic save & isolation:** `SaveAtomic` writes `.tmp`, verifies read-back parse, rotates `.bak`, and replaces target; `LoadWithFallback` recovers corrupt main saves from `.bak`; `-HaulCheck` uses a temporary save file and cleans it up without touching `Saved/CareerSave.json`.
- [ ] **Anti-soft-lock:** Simultaneous `Cash == $0`, `Fuel == 0 L`, `Wear >= 0.90` recovers via `RoadsideRecovery` (`Cash >= 0`, `Fuel >= 90 L`, `Wear <= 0.55`, active job & cargo preserved).
- [ ] **UE 5.9 safety:** All `AActor`/`USceneComponent`/`UTextureRenderTarget2D` members are `UPROPERTY() TObjectPtr<...>` or safely null-checked; zero HUD text overlaps at `1440×810`.

### Build, Automated Test & Visual QA Gate (`@qa-verifier`)
1. **Clean Build & Package:** `Build Unreal.cmd` (0 errors/warnings) and `Package Unreal.cmd` produce `Builds/Windows/LastHaul.exe`.
2. **Headless Automated Suites (All `PASS`):**
   - `LastHaul.exe -HaulCheck -RenderOffscreen -unattended`:
     - `HAUL_WEIGHT PASS` (monotonic 0–30 mph, 6% climb, 35 mph stop, grade hold; unaffected by career fuel/upgrades)
     - `HAUL_TRAILER PASS` (turn articulation, reverse stability, jackknife cap, synchronized reset, gravel & bridge seam)
     - `HAUL_CIRCUIT PASS` (empty & loaded full circuit, zero collisions, tight lane tracking)
     - `HAUL_CAREER PASS` (accept -> load -> atomic save/reload -> reverse delivery + double-pay guard -> 2nd job same session -> corrupt save `.bak` fallback -> fuel/refuel/impact/repair/all 3 upgrades -> zero-cash/empty-tank/high-wear recovery)
     - `HAUL_TRAFFIC PASS` (opposing-lane traffic advances cleanly without hitting right-lane player)
     - `HAUL_TEST PASS` (aggregate pass)
     - Confirm zero leftover `TestCareerSave.json` / `.bak` / `.tmp` in `Saved/`.
   - `LastHaul.exe -HaulKeys -RenderOffscreen -unattended`:
     - `HAUL_INPUT PASS` (includes M1 controls plus `J` board open/close, `Esc` precedence, and clean pause/resume).
3. **Visual Screenshot Inspection (`Builds/Windows/LastHaul/Saved/*.png`):**
   - `Cab`: live `FUEL`/`COND`/`AIR` needles readable, mirrors clear, top-left Route Adviser & lower-right Fuel/Cond bars clean with zero overlap.
   - `ServiceStation`: Millhaven Diesel & Service canopy, pumps, shed, signage, and clean drive-through clearance.
   - `FreightBoard`: centered modal legible with zero text overlap across tabs/rows.
   - `RivertonMill`: Pull-Through & Reverse bays, dock signage, lighting, and oncoming traffic visibility.
   - `Controls`: all 15 control rows fit cleanly above the footer divider.
