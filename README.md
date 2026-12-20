# The Last Haul

**Milestone 6 | Flatbed Lumber, Cab Radio, Kettle Brook Overlook, Cab Paint & Options (Millhaven – Riverton – Pine Creek) | Windows | Unreal Engine 5.9**

Double-click **Play The Last Haul** in this folder. The same game is in **Builds / Windows / LastHaul.exe**. Leave that file together with its neighboring folders. The game opens in the cab of your worn conventional tractor, idling in Drive with a 48-ft enclosed dry van hitched behind you (or restores your last saved checkpoint automatically). Press **Esc** to see the controls or pause the drive; press **Q** while paused to quit.

## New in Milestone 6

- **Flatbed lumber hauls:** Contract `[4]` Bundled Cedar Lumber is now marked `[FLATBED SUPPLIED]`. Press **E** in the Pine Creek bay and the yard swaps your van for their flatbed, loaded with strapped cedar bundles (`63,450 lb` gross, legal on `VT 14`). Deliver at Millhaven and your van is back on the fifth wheel.
- **Cab radio (`O`):** Step through `WNCR 1240 AM` (fiddle tunes), `WVLY 98.3` (mellow classics), the `NOAA` weather band (its forecast matches the weather outside) and off.
- **Kettle Brook Overlook:** A signed, optional gravel pull-through at the top of the hill on `US 2`. Slow below 5 mph on the pad to record it as found. It pays nothing and is never required.
- **Cab paint:** Under Dale's canopy, open the Garage tab and press **6** to repaint the cab (`$75`, five schemes).
- **Options tab:** On the `J` board, **Tab** now reaches a third tab: **1** steering feel (Gentle / Standard / Quick), **2** mph or km/h, **3** radio volume. These never change pay or contracts.
- **Polish:** Softer headlight beams and a darker, greyer rain.

## Regional corridor & two-route hauling

Milestones 4 and 5 expand the Millhaven–Riverton corridor into a three-facility Northern New England freight loop with route choice, shifting facility stock bands, weather and day/night driving, and a non-combat roadside encounter:

- **Three working facilities:**
  - **Millhaven Freight Co-op & Diesel/Service:** Northwest hub with the Freight Loading Bay (`E`) and Dale Kowalski's illuminated **Millhaven Diesel & Service** canopy (`E` / `J`).
  - **Riverton Paper Mill:** Southeast paper mill with both **Pull-Through** and **Reverse Bay** (`+$150–$160` skill bonus) docks. Delivering Millhaven replacement parts raises Riverton's Parts and Paper stock bands, unlocking boosted return paper hauls.
  - **Pine Creek Sawmill:** Southwest North Woods timber yard off `US 2` West with stacked log decks, sawdust silo, gravel logging apron, and a forgiving **Pine Creek Pull-Through Bay** (`E`).
- **Two routes (`US 2` Valley Highway vs. `VT 14` Pine Ridge Cutoff):**
  - **`US 2` Valley Highway** is the full paved corridor around the valley with unlimited legal weight.
  - **`VT 14` Pine Ridge Cutoff** cuts north–south across the eastern valley via gravel approaches and a timber/steel deck bridge posted at **36 tons (`72,000 lb` gross max)**, saving roughly `0.55 mi` for legal loads.
  - Heavy **`80,400 lb`** valve-kit loads are flagged `[US 2 ONLY - >72K LB]` on the Freight Board, warned by advance `VT 14` signs and the Route Adviser before the turn, and trigger an amber/red overweight HUD alert (with gentle axle wear—never an inescapable dead end) if driven onto the cutoff bridge.

## Freight market, supply chain & loyalty

1. **Open Regional Dispatch & Garage (`J`)**: While stopped anywhere, press **J** (or **View / Back** on a gamepad). The top **Regional Industry Bar** tracks coarse stock bands (`Critical`, `Low`, `Normal`, `Surplus`) for Millhaven, Riverton Parts & Paper, and Pine Creek. Choose from **four untimed regional contracts (`1`–`4`)**:
   - **[1] Crated Replacement Parts** (`Millhaven -> Riverton`, `38,000 lb` payload / `71,000 lb` gross) — `$450` base (`+$60` urgency pay while Riverton Parts stock is `Low` or `Critical`) + `$150` reverse bay bonus. Legal on `VT 14`.
   - **[2] Heavy Mill Valve & Bearing Kits** (`Millhaven -> Riverton`, `47,400 lb` payload / `80,400 lb` gross) — `$540` base + `$160` reverse bay bonus. **`[US 2 ONLY - >72K LB]`** (skip `VT 14` bridge).
   - **[3] Boxed Paper & Pulp Rolls `[RETURN HAUL]`** (`Riverton -> Millhaven`, `32,000 lb` payload) — `$460` base, boosted **`+$90` to `$550`** once Riverton Paper stock reaches `Normal` or `Surplus` after parts deliveries, plus `$140` bonus.
   - **[4] Bundled Cedar Lumber & Mill Shims** (`Pine Creek -> Millhaven`, `34,000 lb` payload) — `$430` base (`+$50` when Millhaven stock is `Low` or `Critical`) + `$120` bonus.
2. **Load & Deliver (`E`)**: Follow the top-left Route Adviser to the contract's **Origin** bay, stop with your dry van coupled, and press **E** to load. Drive to the **Destination** bay and press **E** to settle. Clean deliveries (`$0` impact deduction) add **`+5` Reliability**.
3. **Refuel, Repair & Upgrade with Dale Kowalski (`E` / `J -> Tab`)**: Pull under the **Millhaven Diesel & Service** canopy for diesel (`$1.45/L`), truck repairs, and upgrades (**Turbocharger `$650`**, **Heavy Air Brakes `$550`**, **Auxiliary Fuel Tanks `$500`**). Reaching **`115+` Reliability** unlocks Dale Kowalski's **10% loyalty discount** on diesel and repairs.
4. **Weather, Time of Day & Headlights (`G`, `N`, `K`)**:
   - Time advances gently across Morning, Afternoon, Dusk, and Night with warm yard and bridge lamps; press **N** to step time of day immediately.
   - Weather shifts between **Clear Autumn**, **River Fog** (reduced visibility), and **Autumn Rain** (`0.84x` wet asphalt/bridge traction and longer braking distances, animated cab wipers, rain streaks, and rain-on-roof audio); press **G** to cycle weather anytime.
   - Dual halogen tractor headlights switch on automatically at dusk, night, fog, or rain; press **K** at any time to toggle them manually (indicated by `LIGHTS` on the instrument cluster and `LIGHTS ON` on the Route Adviser).
5. **Hank Thibodeau's Roadside Encounter (`E`)**:
   - Watch the scenic gravel pull-off along `US 2` West for fellow driver **Hank Thibodeau** stopped with his hood popped, warning triangles out, and amber hazards blinking.
   - Pulling into the pull-off and pressing **E** patches his air line for **`+$125`** and **`+10` Reliability** (and re-arms after two completed hauls). Driving past never blocks or penalizes your freight career.
6. **Saving, Recovery & Free Drive**:
   - Your regional career (`Cash`, Reliability, facility stock bands, active contract, cargo, fuel, wear, upgrades, weather, time of day, roadside event state, and checkpoint pose) saves atomically to `Saved/CareerSave.json` (schema v2 with automatic `.bak` fallback and backward compatibility for v1 saves).
   - Stuck or out of diesel? Press **B** for **Roadside Recovery** (`$120` max, **free if broke**) to tow tractor and trailer cleanly to your last safe checkpoint with emergency diesel while keeping your active contract and cargo.
   - In `FREE DRIVE` (no active contract), **L** toggles empty/loaded cargo anywhere while stopped and **T** hitches/unhitches the dry van.

## Controls

| Action | Keyboard and mouse | Xbox-style gamepad |
|---|---|---|
| Apply power or brake | W or S, also up or down arrows | Right or left trigger |
| Steer | A or D, also left or right arrows | Left stick |
| Change direction when stopped | V | B |
| Parking brake | Space | A |
| Freight Board / Garage (stopped) | J | View / Back |
| Switch Freight / Garage / Options tab | Tab (while board is open) | Shoulder buttons |
| Select contract / service / option | 1 – 4 (Freight) / 1 – 6 (Garage) / 1 – 3 (Options) | |
| Radio station (next / off) | O | |
| Cancel active contract | X (on Freight Board tab) | |
| Load, unload, service, or assist | E (stopped inside bay or pull-off) | |
| Roadside recovery (tow + diesel) | B | |
| Toggle tractor headlights | K | |
| Cycle weather (Clear / Fog / Rain) | G | |
| Advance time of day | N | |
| Toggle empty / loaded van (free drive) | L (stopped) | D-Pad Up |
| Hitch / unhitch trailer (stopped) | T (stopped) | D-Pad Down |
| Cab or chase camera | C | X |
| Look around | Hold right mouse and move | Right stick |
| Center the view | F or middle click | Click right stick |
| Reset (free drive) / checkpoint recover | R | Y |
| Engine on or off at rest | I | |
| Switch mirror zoom | M | |
| Hide or show driving display | H | |
| Close board / Pause and controls | Escape or F1 | Start |
| Quit while paused | Q | |

## What to judge

Does choosing between the faster gravel/bridge `VT 14` Pine Ridge Cutoff (under `72,000 lb`) and the unlimited `US 2` Valley Highway for heavy `80,400 lb` mill valves make route selection feel genuinely trucking-first? Does delivering parts to Riverton and immediately grabbing a boosted return paper haul back to Millhaven—or detouring into Pine Creek Sawmill or stopping to help Hank Thibodeau at dusk with your headlights on—create a grounded New England freight loop without survival bloat or HUD clutter?

For Milestone 6: does the flatbed haul feel like different work from the van, is the radio pleasant company at a sensible volume, and is the overlook worth pulling in for?

This build completes Milestone 6 on the North Country corridor (`UE 5.9`). All tractor, trailer, facility, traffic, weather, and landscape geometry is original procedural prototype art and engine, road, rain and radio audio is synthesized.
