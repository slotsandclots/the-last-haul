# The Last Haul — Milestones 4 & 5 Regional World & Systems Specification

**Document:** `Documentation/M4_M5_Spec.md`  
**Scope:** Milestone 4 (Regional Identity: Two Routes, Third Destination & Expanded Traffic) + Milestone 5 (World Systems: Regional Economy Chain, Weather, Day/Night & Non-Combat Roadside Encounters)  
**Authority:** Compliant with `Documentation/The_Last_Haul_Design_v0.2.md` (§§5, 8, 12–15, 18.5–18.6, 19–21) and `Documentation/The Last Haul - Pre-production Assessment and Roadmap.md` (pp. 7–8)  
**Status:** Authoritative design, coordinate, economy, atmosphere, and verification spec for Milestones 4–5 on the North Country Corridor (`UE 5.9`, 120 Hz vehicle sim).

---

## 1. Design Pillar & Scope Compliance (v0.2 & Roadmap)

Every Milestone 4 & 5 addition is bounded by the LOCKED and RECOMMENDED pillars of `The_Last_Haul_Design_v0.2.md` and the layered corridor growth plan in the Pre-production Roadmap (pp. 7–8):

| v0.2 Pillar / Roadmap Rule | Milestone 4 & 5 Implementation | Compliance Guardrail |
|---|---|---|
| **Trucking is the main activity (§2.1, LOCKED)** | Every new feature changes a driving, routing, hauling, or maintenance decision: choosing `US 2` vs `VT 14`, picking up cedar lumber at a rural sawmill, hauling return paper back to Millhaven, braking earlier in rain, or flipping on headlights at dusk. | Zero settlement building, zero fleet/driver hiring, zero inventory crafting, zero mandatory walking minigames. |
| **Northern New England regional identity (§2.4–§2.5, §5, §18.5)** | Three distinct regional archetypes: **Millhaven** (hub town & service bay), **Riverton Paper Mill** (river industrial mill), and **Pine Creek Sawmill** (North Woods gravel logging yard), linked by `US 2` Valley Highway and `VT 14` Pine Ridge Cutoff plus a 4-vehicle local traffic mix (including a Pine Creek logging truck). | Authentic American signage (`US 2` / `VT 14` shields, 36-ton bridge limit postings, timber mill sheds, warm town lamps) with zero generic wasteland tropes. |
| **Route choice vs. hard restrictions (§5.6–§5.7, Roadmap §02)** | `VT 14` Pine Ridge Cutoff saves time/distance for legal loads (`<= 72,000 lb`), while `80,400 lb` heavy valve kits are warned on the Freight Board, on advance highway signs before the turn, and in the Route Adviser to stay on `US 2`. | Heavy loads always have a clear legal corridor (`US 2`); violating the bridge warns and adds gentle suspension wear on a cooldown without trapping, dead-ending, or canceling the contract. |
| **Lightweight regional economy (§13, §18.6, Roadmap §08)** | Coarse stock bands (`Critical`, `Low`, `Normal`, `Surplus`) drive contextual pay bonuses and unlock boosted return paper hauls (`+$90`) after parts reach Riverton. `TickEconomy` gently recovers `Critical` stock over time. | The player sees local industry respond to their deliveries without managing factories; the world never collapses if the player ignores a contract or free-drives. |
| **Weather & time affect driving (§12, §18.6, Roadmap §08)** | `Clear Autumn`, `River Fog` (visibility + auto-headlights), and `Autumn Rain` (`0.84×` wet asphalt traction/braking, sweeping wipers, rain streaks, rain-on-cab audio), plus a smooth 24-hour Morning/Afternoon/Dusk/Night light cycle with real halogen spotlights (`K`) and test keys (`G`, `N`). | Predictable, readable physics and visibility changes—never random unannounced storms or unfair blackouts. Winter/snow/ice remain deferred to Milestone 6+. |
| **No combat & fair roadside encounters (§2.6, §14, §18.6)** | Recurring non-combat New Englanders: **Marge Callahan** (dispatcher), **Dale Kowalski** (mechanic, 10% loyalty discount at `Reliability >= 115`), and **Hank Thibodeau** (stranded fellow trucker at a safe `US 2` gravel pull-off). | Zero combat or hostile NPCs. Helping Hank is 100% optional (`+$125`, `+10` Reliability); driving past never penalizes the player or blocks ordinary freight. Events re-arm calmly every 2 completed jobs. |
| **Separation of systems (§19.3)** | Geometry predicates live in `HaulMesh.h`; static world/scenery in `Range.cpp`; rig FX/wipers/headlights/traffic/Hank's rig in `Rig.cpp`/`Trailer.cpp`/`Traffic.cpp`; economy/stock/reliability/events/v2 atomic save in `HaulCareer.*`; simulation/atmosphere/tests in `HaulDriver.*`; pure read-only UI in `HaulHUD.cpp`. | Only `HaulCareer` mutates cash, stock bands, reliability, event state, and save files. All Milestone 1–3 tests and Schema v1 saves stay 100% backward-compatible. |

### Explicit Non-Goals (Deferred to Milestone 6+)
- No combat, weapons, raiders, or hostile roadblocks.
- No survival meters (hunger, thirst, fatigue timers, body temperature) or scavenging.
- No winter snowfall, ice physics, or seasonal road closures yet (autumn corridor first).
- No on-foot walking, radio music licensing/playlists, flatbed trailer swap, or multi-truck company fleets.

---

## 2. Two-Route Geography, Third Destination & Exact Coordinate Contract

All new Milestone 4–5 zones sit on **exact flat terrain (`Haul::Elevation(x) == 0`)** because the corridor hill ends at `X = 54500` (`15000 + 39500`) and begins at `X = 15000`. All M1–M3 constants (`First = -12500`, `Last = 79500`, `Radius = 7000`, `Elevation(x)`, `RoadDistance(x, y)`) and all four M2/M3 bay predicates (`InMillhavenLoadBay`, `InMillhavenServiceBay`, `InRivertonPullBay`, `InRivertonReverseBay`) remain **100% unchanged**.

Single-source-of-truth predicates live in `Source/LastHaul/HaulMesh.h` (`namespace Haul`) and are shared identically by `Range.cpp`, `Traffic.cpp`, `HaulDriver.cpp`, and automated tests:

### 2.1 Master Geometry & Predicate Specification (`HaulMesh.h`)

| Corridor Feature / Zone | `HaulMesh.h` Predicate | Exact Bounds (cm) | Ground / Surface | Clearance & Visual Rules (`Range.cpp` / `Traffic.cpp`) |
|---|---|---|---|---|
| **US 2 Valley Highway** *(Existing M1–M3)* | `RoadDistance(x, y) < 435` | Stadium loop `X = [-12500, 79500]`, `Y = 0` (eastbound) & `Y = -14000` (westbound), `Radius = 7000` (`2.28 km` / `1.42 mi` full circuit) | Paved `Asphalt` (Riverton River Bridge seams at `X = 68200, 73200` on `Y = -14000`) | **Unlimited legal weight.** Zero `block()` obstacles within `RoadDistance < 650`. Open white edge stripes at `VT 14` junctions (`X ≈ 55200`) and Pine Creek entrance (`X = -5200..6200, Y = -14000`). |
| **VT 14 Pine Ridge Cutoff** *(New Route)* | `OnRidgeCutoff(V p)` | `Y ∈ [-14435, 435]` AND (`\|X - 55200\| < 435`, plus `1150 cm` tapered flares within `1500 cm` of `Y = 0` and `Y = -14000`) | Flat `Elevation == 0`; paved junction aprons + gravel center + timber/steel bridge | **36-ton (`72,000 lb`) weight-limited shortcut** bypassing the eastern valley bend & Riverton Bridge (saves `~0.55 mi` vs. full east-corridor routing; `~440–566 m` direct geometric shortcut). Exclude all trees, brush, rocks, and poles in `\|X - 55200\| < 1200, Y ∈ [-14800, 800]`. |
| **VT 14 Cutoff Gravel Spans** | `OnCutoffGravel(V p)` | `\|X - 55200\| < 435`, `Y ∈ (-12000, -2000)` and `!OnCutoffBridge(p)` | `ESurface::Gravel` | Brownish-grey rural gravel surface on both bridge approaches (`Y = -2000..-5600` and `-8400..-12000`). |
| **VT 14 Timber/Steel Bridge** | `OnCutoffBridge(V p)` | `\|X - 55200\| < 480`, `Y ∈ [-8400, -5600]` (`28.0 m` span) | `ESurface::Asphalt` deck + `ESurface::BridgeSeam` at `Y = -5600` & `Y = -8400` (`±45 cm`, `\|X - 55200\| < 460`) | Timber/steel truss bridge over a winding shallow stream. Steel truss railings sit outside `X = 55200 ± 485`; solid `block()` colliders sit strictly outside `±520` so wide semis clear cleanly. |
| **Pine Creek Sawmill Yard** *(3rd Destination)* | `InPineCreekYard(V p)` | `X ∈ (-5200, 6200)`, `Y ∈ (-19400, -14000]` (`114 × 54 m`) | Flat `Elevation == 0`; compacted timber yard (`Asphalt`) behind gravel apron | Southwest North Woods sawmill off `US 2 West`. Open timber-framed sawmill shed, sawdust silo, stacked pine log decks, bundled cedar lumber stacks, and warm dusk/night floodlights (`M_Lamp`) strictly outside driving lanes (`Y < -19400` or `X < -5200` / `X > 6200`). Exclude trees/brush/rocks/posts in `X ∈ [-6400, 7400], Y ∈ [-22500, -13500]`. |
| **Pine Creek Gravel Apron** | `OnPineCreekGravel(V p)` | `X ∈ (-5200, 6200)`, `Y ∈ (-15700, -14435)` | `ESurface::Gravel` | Rural gravel logging apron transitioning off `US 2 West` into the sawmill yard; unmistakable gravel sound & grip shift. |
| **Pine Creek Pull-Through Bay** | `InPineCreekBay(V p)` | `X ∈ [-3400, 1200]`, `Y ∈ [-19050, -17850]` (`46.0 × 12.0 m`) | Flat compacted yard (`Asphalt`) | Triggered when **tractor or trailer center** stops inside bay. Painted yellow/cream bay markings, amber corner beacons (`M_Lamp`), sign `PINE CREEK SAWMILL / LUMBER BAY (E)`. |
| **Hank's US 2 Roadside Pull-Off** | `InRoadsideEventZone(V p)` | `X ∈ [10200, 14800]`, `Y ∈ [-15600, -14250]` (`46.0 × 13.5 m`) | Flat `Elevation == 0`; `ESurface::Gravel` | Clean gravel shoulder pull-off off the south side of `US 2 West`, clear of trees/obstacles. Weathered `SCENIC PULL-OFF` post. Hank's stranded tractor parked off-lane at `V(12500, -14880, 0)`, facing west (`Yaw = 180`), with popped hood, warning triangles at `X = 13200, 13450`, and blinking amber `HazardLamps`. |

### 2.2 Surface Precedence (`Haul::SurfaceAt`)
1. `BridgeSeam`: `OnBridgeSeam(p)` OR `VT 14` bridge expansion seams (`fabs(p.X - 55200) < 460 && (fabs(p.Y + 5600) < 45 || fabs(p.Y + 8400) < 45)`).
2. `Gravel`: `OnGravelApron(p)` OR `OnPineCreekGravel(p)` OR `OnCutoffGravel(p)` OR `InRoadsideEventZone(p)`.
3. `Asphalt`: `RoadDistance(p.X, p.Y) < 435` OR `OnRidgeCutoff(p)` OR `OnCutoffBridge(p)` OR `InMillhavenYard(p)` OR `InRivertonYard(p)` OR `InPineCreekYard(p)`.
4. `Dirt`: Everything else.

### 2.3 Route Trade-Off & 72,000 lb Bridge Restriction Rules
- **Two-route choice (`US 2` vs `VT 14`):**
  - **`US 2` Valley Highway:** Fully paved, smooth wide sweep around the eastern valley bend and Riverton River Bridge, **no weight restriction**. Required for heavy `80,400 lb` loads (`HeavyRouteOnly = true`) and forgiving in heavy rain.
  - **`VT 14` Pine Ridge Cutoff (`X = 55200`):** Straight north–south shortcut connecting `US 2 East` (`Y = 0`) and `US 2 West` (`Y = -14000`) directly west of Riverton Paper Mill. Legal for Empty Van (`33,000 lb`), Replacement Parts (`71,000 lb`), Return Paper (`65,000 lb`), and Cedar Lumber (`66,950 lb`). Trades paved speed for gravel approach handling and a narrow timber/steel bridge, saving `~0.55 mi` on corridor routing.
- **Fair advance warning chain (zero surprise traps):**
  1. **Before accepting:** Freight Board marks heavy loads `[US 2 ONLY - >72K LB]`.
  2. **Before the turn:** Advance roadside signs on `US 2 East` (`X = 53200, Y = 640`, 20 m ahead of the `X = 55200` cutoff) and the south junction display `VT 14 CUTOFF RIVERTON` and `BRIDGE LIMIT 36 TONS (72K LB)`.
  3. **In-cab Route Adviser:** When `ActiveJob.HeavyRouteOnly` and approaching `VT 14` (`X ∈ [46000, 56000], Y > -2000`), `RouteGuideText` explicitly states: `"Heavy load (>72k lb): Stay on US 2 East (skip VT 14 Cutoff)"`.
  4. **On bridge violation (`OnCutoffBridge(GetActorLocation())` with `CurrentGrossKg > 32700 kg` / `~72,000 lb`):**
     - Sets `OverweightBridgeWarning = true` (displays amber/red HUD strip `VT 14 BRIDGE OVERWEIGHT (72,000 LB MAX)   /   USE US 2 VALLEY`).
     - When `OverweightWearCooldown <= 0`: posts notice `"OVERWEIGHT ON VT 14 BRIDGE (72,000 LB LIMIT)   /   USE US 2 VALLEY"`, adds gentle `0.025` suspension/axle wear, and sets `OverweightWearCooldown = 3.0 s`.
     - **No dead end:** The truck is never frozen, destroyed, or stripped of its contract; the driver can safely finish crossing or turn back onto `US 2`.

### 2.4 Ambient Traffic Expansion (`Traffic.cpp`)
- Expand opposing-lane counter-clockwise traffic (`r = Haul::Radius - 204`, `11–14 m/s`) from 3 to **4 distinct New England vehicles** evenly spaced around the inner loop:
  1. Forest-green 1990s New England pickup truck (timber in bed)
  2. Faded slate-blue woodgrain station wagon
  3. Cream-and-rust regional delivery box truck
  4. **Pine Creek Logging / Pulp Straight Truck** (weathered red cab, heavy steel log bunks with strapped spruce logs, amber roof clearance lights `M_Lamp`)
- Invariants: zero encroachment into the player's right lane (`r = Radius + 204`), polite yield when the player crosses into the opposing lane within `22 m`, deterministic `HAUL_TRAFFIC` clearance, and full actor destruction in `EndPlay()`.

---

## 3. Regional Industry Chain, Coarse Stock States & Contextual Contracts

### 3.1 Facilities & Coarse Stock Model (`HaulCareer.h/.cpp`)
Three named facilities (`EFacilityId`) maintain coarse stock bands (`EStockBand: Critical = 0, Low = 1, Normal = 2, Surplus = 3`):

| Facility (`EFacilityId`) | Display Name | Tracked Stock Field(s) | Starting Band | Regional Role |
|---|---|---|---|---|
| `Millhaven` | `Millhaven Freight Co-op` | `MillhavenStock` | `Normal` | Central starter hub, freight board, Dale Kowalski's Diesel & Service Bay. Exports parts/valves; imports paper & cedar lumber. |
| `Riverton` | `Riverton Paper Mill` | `RivertonPartsStock`<br>`RivertonPaperStock` | `Low`<br>`Low` | River mill town. Needs replacement parts & valve kits to keep paper lines running; exports return boxed paper & pulp rolls once supplied. |
| `PineCreek` | `Pine Creek Sawmill` | `PineCreekTimberStock` | `Normal` | North Woods rural sawmill. Exports bundled cedar lumber & mill shims back to Millhaven over `US 2 West`. |

### 3.2 Contextual Regional Contract Catalog (`RefreshOffers()`, 4 Slots)
Every call to `RefreshOffers()` populates **4 untimed contracts** with monotonically incrementing unique IDs (`NextJobId >= 101`, never reusing `SettledJobIds` or active `JobId`):

| Slot | Route (`OriginId -> DestId`) | Cargo Name | Cargo Mass (Gross w/ Van) | Route / Legal Status | Base Pay & Dynamic Modifiers | Dock / Rev Bonus | Dispatcher |
|---|---|---|---|---|---|---|---|
| `[1]` | **Millhaven → Riverton** | **Crated Replacement Parts** | `17,240 kg` (`38,000 lb` / `71,000 lb` gross) | `US 2` or `VT 14` legal | **`$450`** + **`+$60`** urgency bonus when `RivertonPartsStock <= Low` (`$510` at career start) | `+$150` (Riverton Reverse Bay) | `Marge Callahan` |
| `[2]` | **Millhaven → Riverton** | **Heavy Mill Valve & Bearing Kits** | `21,500 kg` (`47,400 lb` / `80,400 lb` gross) | **`HeavyRouteOnly = true`** (`US 2 ONLY - >72K LB`) | **`$540`** | `+$160` (Riverton Reverse Bay) | `Marge Callahan` |
| `[3]` | **Riverton → Millhaven** *(Return Haul)* | **Boxed Paper & Pulp Rolls** | `14,500 kg` (`32,000 lb` / `65,000 lb` gross) | `US 2` or `VT 14` legal (`IsReturnHaul = true`) | **`$460`** — boosted **`+$90` (`$550`)** when `RivertonPaperStock >= Normal`! | `+$140` (dock/reverse bonus) | `Riverton Mill Dispatch` |
| `[4]` | **Pine Creek → Millhaven** | **Bundled Cedar Lumber & Mill Shims** | `15,400 kg` (`34,000 lb` / `66,950 lb` gross) | `US 2` or `VT 14` legal | **`$430`** + **`+$50`** shortage bonus when `MillhavenStock <= Low` | `+$120` (dock bonus) | `Pine Creek Timber` |

### 3.3 Industry Chain & Self-Recovery Rules
1. **Multi-facility pickup (`TryLoadAtFacility`):**
   - Validates `Stage == Accepted`, `bStopped`, `bTrailerAttached`, and `AtFacility == ActiveJob.OriginId`. If parked at the wrong facility, returns a clear message naming the required origin (e.g. `"Load this contract at Riverton Paper Mill"` / `"Load this contract at Pine Creek Sawmill"`).
   - `TryLoadAtOrigin(...)` remains 100% backward-compatible for M2/M3 callers/tests by delegating cleanly when inside Millhaven Loading Bay.
2. **Multi-facility delivery & stock updates (`TryUnloadAtFacility`):**
   - Validates `Stage == Loaded`, `bStopped`, `bTrailerAttached`, `AtFacility == ActiveJob.DestId`, and `SettledJobIds` double-pay guard.
   - Retains the M2/M3 fair damage formula (`3%` road-wear deadzone, capped at `25%` of `BasePay`).
   - **Stock band reactions on settlement:**
     - **Delivery to Riverton** (Parts or Heavy Valves): raises `RivertonPartsStock` by `+1` band (up to `Surplus`) **and** raises `RivertonPaperStock` by `+1` band (up to `Surplus`). From a fresh career (`Low -> Normal`), delivering one load of Parts immediately unlocks the **`$550` boosted Return Paper Haul** (`+$90`) on the next board refresh!
     - **Return Paper delivered to Millhaven:** raises `MillhavenStock` by `+1` band (up to `Surplus`) and drops `RivertonPaperStock` by `-1` band (floor `Low`), creating a natural two-way industrial rhythm.
     - **Pine Creek Lumber delivered to Millhaven:** raises `MillhavenStock` by `+1` band (up to `Surplus`) and gently cycles `PineCreekTimberStock` (e.g. `Surplus -> Normal`, or `Normal -> Low` while staying productive).
   - **Reliability gain:** Clean delivery (`DamagePenalty == 0`) increases `Reliability` by `+5` (clamped `50..150`).
   - **Roadside event cadence:** Increments `JobsSinceLastEvent`; whenever `JobsSinceLastEvent >= 2`, re-arms `RoadsideEventActive = true`.
   - `TryUnloadAtDestination(...)` remains 100% backward-compatible for M2/M3 tests.
3. **Background Self-Recovery (`TickEconomy(double DeltaHours)`):**
   - Accumulates simulated hours (`dt / 50.0` during active driving). Periodically nudges any facility sitting at `EStockBand::Critical` back up to `EStockBand::Low` (and prevents timber stock from stalling below `Low`) so the region never permanently collapses if the player explores, free-drives, or skips a route.
4. **Atomic Save Schema v2 & v1 Compatibility (`SaveAtomic` / `LoadWithFallback`):**
   - Bump `CareerSaveVersion = 2`. Persist all new M4/M5 fields: `MillhavenStock`, `RivertonPartsStock`, `RivertonPaperStock`, `PineCreekTimberStock`, `Reliability`, `RoadsideEventActive`, `EventsHelped`, `Weather`, `TimeOfDayHours`, `JobsSinceLastEvent`, plus extended `FContract` fields (`OriginId`, `DestId`, `Dispatcher`, `HeavyRouteOnly`, `IsReturnHaul`).
   - `TryParseCareerFile` MUST accept both `SchemaVersion == 1` and `SchemaVersion == 2`, applying sensible defaults for missing M4/M5 fields on v1 saves and sanitizing/clamping every enum and numeric value.
   - Automated tests (`-HaulCheck`) MUST use isolated temp save paths (`Saved/TestCareerSave.json`, `Saved/TestWorldSave.json`) and clean up `.json` / `.bak` / `.tmp` files on exit.

---

## 4. Weather, Day/Night & Cab Visibility Rules

### 4.1 Weather Profiles (`EWeatherType`)
Weather must be visually atmospheric **and** mechanically meaningful without causing sudden unfair crashes (v0.2 §12.1):

| Weather (`EWeatherType`) | Display Name | Asphalt / Bridge Traction & Braking | Sun & Fog Atmosphere (`UpdateAtmosphere`) | Cab Visuals & Audio | Headlights (Auto) |
|---|---|---|---|---|---|
| `Clear` | `Clear Autumn` | **`1.00×`** (baseline M1 dry benchmarks) | Full time-of-day sun; crisp autumn haze (`FogDensity = 0.012`, `FogStartDistance = 3800 cm`) | Wipers parked; `RainVeil` hidden; baseline diesel + tire audio | Off during daytime (`06:30–18:00`) |
| `Fog` | `River Fog` | **`1.00×`** (dry road, reduced sightlines) | Softened sun (`0.55×`), cool silver-blue valley fog (`FogDensity = 0.048`, `FogStartDistance = 900 cm`) | Wipers parked; `RainVeil` hidden; distant bends & yard lamps emerge smoothly through mist | **Auto ON** (unless manually overridden) |
| `Rain` | `Autumn Rain` | **`0.84×`** wet asphalt/bridge traction & braking (predictably lengthens 35 mph emergency stop by `> 12%`) | Overcast sun (`0.42×`), slate-grey rain mist (`FogDensity = 0.026`, `FogStartDistance = 1500 cm`) | Articulated `WiperL`/`WiperR` sweep smoothly (`sin(WiperPhase) * 34°`); lightweight animated `RainVeil` streaks visible ahead of cab; gentle filtered rain-on-cab-roof hiss blended in `UpdateSound` | **Auto ON** (unless manually overridden) |

*(Note: `TestLoadComparison()` resets `Career.Weather = Clear` before running baseline dry acceleration/climb/braking benchmarks so M1–M3 regression metrics remain deterministic; `HAUL_WEATHER` separately tests Clear vs. Rain 35 mph empty-van stopping distance and asserts `rainStopM > clearStopM * 1.12`.)*

### 4.2 Time of Day & Lighting (`TimeOfDayHours ∈ [0, 24)`)
- **Starting time:** `10.5` (`10:30` Morning, clear autumn daylight).
- **Progression:** Advances smoothly at `+dt / 50.0` hours/sec during live driving (`~20` real minutes per 24-hour cycle; paused when `Testing`, `ShowHelp`, or `ShowBoard` is open).
- **Lighting schedule (`SunLight`, `SkyLightComp`, `HeightFogComp`):**
  - **Morning (`06:00–11:00`):** Crisp golden low-mid sun (`Pitch -28°..-42°`, color `(1.00, 0.88, 0.72)`, intensity `6.3`).
  - **Afternoon (`11:00–16:30`):** Warm autumn sun (`Pitch -42°..-22°`, color `(1.00, 0.84, 0.65)`, intensity `6.0`).
  - **Dusk (`16:30–20:00`):** Deep sunset amber (`Pitch -22°..-4°`, color `(1.00, 0.52, 0.28)`, intensity `3.2 -> 0.4`, skylight drops toward `0.55`).
  - **Night (`20:00–06:00`):** Cool New England moonlight (`Pitch -25°`, color `(0.38, 0.48, 0.68)`, intensity `0.35`, skylight `0.22`).
- **Warm welcoming destinations:** Warm amber `M_Lamp` yard/bridge lanterns illuminate Millhaven Yard & Service Canopy, Riverton Mill bays, Pine Creek Sawmill, and the River Bridge so approaching a functioning town at Dusk or Night captures the v0.2 §4.6 emotional contrast.

### 4.3 Tractor Headlights & Articulated Wipers (`Rig.cpp` + `HaulDriver.cpp`)
- **Headlights (`HeadlightL`, `HeadlightR`):** Two `USpotLightComponent` beams mounted at `{334, -99, 103}` and `{334, +99, 103}`, aimed `FRotator(-6°, 0°, 0°)`, warm halogen `(1.00, 0.94, 0.80)`, `AttenuationRadius = 11000 cm` (`110 m`), `InnerConeAngle = 18°`, `OuterConeAngle = 42°`, `Intensity = 42000`.
  - Auto-engaged whenever `TimeOfDayHours >= 18.0 || TimeOfDayHours <= 6.5 || Career.Weather != Clear`, unless the player overrides manually via **`K`** (`HeadlightsManualOverride = true`).
- **Windshield Wipers (`WiperL`, `WiperR`):** Pivoted at `{91, -50, 214}` and `{91, +50, 214}`, rotating cleanly around local `X` (`FRotator(0, 0, angle)`) across the split windshield during `Autumn Rain` without clipping A-pillars or cab frame.
- **Manual Testing & Control Keys:**
  - **`K`**: Toggle tractor headlights (`Headlights ON` / `Headlights OFF`).
  - **`G`**: Cycle weather (`Clear Autumn -> River Fog -> Autumn Rain -> Clear Autumn`) with instant `UpdateAtmosphere(0)` refresh.
  - **`N`**: Step time of day (`10:30 Morning -> 16:30 Late Afternoon -> 19:10 Dusk -> 21:48 Night -> 10:30`) with instant `UpdateAtmosphere(0)` refresh.

---

## 5. Non-Combat Roadside Encounters & Recurring NPCs

### 5.1 Recurring Regional Cast (v0.2 §14.4)
| Character | Role & Location | Gameplay Integration |
|---|---|---|
| **Marge Callahan** | Dispatcher, **Millhaven Freight Co-op** | Listed as dispatcher on Millhaven outbound contracts (`[1]` Replacement Parts, `[2]` Heavy Valve Kits). Grounded local co-op voice without dialogue bloat. |
| **Dale Kowalski** | Mechanic, **Millhaven Diesel & Service Bay** | Runs diesel pumps, truck repairs, and upgrades. Tracks player `Reliability` (`50..150`, starts `100`): once `Reliability >= 115`, grants a **10% Regular-Customer Loyalty Discount** (`ServiceDiscountFactor() = 0.90`) on diesel and repairs! |
| **Hank Thibodeau** | Fellow Independent Trucker, **US 2 West Scenic Pull-Off** | Stranded safely off the highway (`InRoadsideEventZone`) with a blown air line, popped hood, warning triangles, and blinking amber hazards (`HazardLamps`). |

### 5.2 Hank Thibodeau Roadside Assist Rules
- **Discovery:** Visible off the south shoulder of `US 2 West` (`X = 12500, Y = -14880`), clearly out of the travel lane so cruising traffic and disinterested drivers pass effortlessly.
- **Interaction:** Pulling into `InRoadsideEventZone` (`X = [10200, 14800], Y = [-15600, -14250]`) and stopping while `RoadsideEventActive == true` shows the bottom-center prompt:
  `ROADSIDE ASSIST — HANK THIBODEAU   /   Press E to help (+$125)`
- **Resolution (`CompleteRoadsideEvent`):**
  - Requires `RoadsideEventActive`, `bStopped`, and `bInZone`.
  - Credits **`+$125`**, awards **`+10` Reliability** (capped at `150`), increments `EventsHelped`, sets `RoadsideEventActive = false` (extinguishing `HazardLamps`), resets `JobsSinceLastEvent = 0`, saves an atomic checkpoint, and posts `"Helped Hank Thibodeau patch his air line   /   +$125 & +10 Reliability"`.
- **Reliability & Loyalty Pacing:**
  - Starting `Reliability = 100`. Reaching Dale's `115+` loyalty tier takes either **1 roadside assist (`+10`) + 1 clean delivery (`+5`)** OR **3 clean deliveries (`3 × +5`)**.
  - **Strict discount parity:** Both `HaulCareer::Refuel`/`Repair` and `HaulHUD.cpp` Tab 1 cost readouts MUST apply `Career.ServiceDiscountFactor()` identically (e.g., `max(1, round(NeededLiters * DieselPricePerLiter * Discount))` and `max(MinRepairCost, round(FullRepairCost * Wear * Discount))` — note verify exact integer rounding matches between `HaulCareer.cpp` and `HaulHUD.cpp`!).
- **Non-blocking & Anti-Spam Rules:**
  - Declining or driving past Hank incurs **zero penalty** and never blocks, delays, or cancels freight contracts.
  - After Hank is helped, `RoadsideEventActive` stays `false` until the player completes **2 freight jobs** (`JobsSinceLastEvent >= 2`), preserving quiet, unhurried New England drives.

---

## 6. HUD, Modal & Controls Ergonomics (`1440×810` Virtual Grid)

All HUD strings use **pure ASCII** for `GEngine->GetLargeFont()` legibility and MUST fit cleanly inside the `1440×810` virtual grid with zero text overlap or off-screen clipping:

1. **Top-Left Route Adviser & Regional Status Strip** (`ax = 22, ay = 20`, above driver mirror):
   - Row 1: `$Cash`, `N DONE`, `REL %d` (Reliability), plus right-aligned **Time & Weather** readout (e.g. `10:30  CLEAR`, `19:10  RAIN`, plus `LIGHTS ON` tag when active).
   - Rows 2–3: Active contract (`Cargo -> Destination`), dynamic 3-facility `RouteGuideText` (including the `VT 14` heavy-load advisory when `HeavyRouteOnly`), and `RouteRemainingMi`.
2. **Top-Center Overweight Bridge Alert** (only when `OverweightBridgeWarning == true`):
   - Prominent amber/red warning strip below top-center: `VT 14 BRIDGE OVERWEIGHT (72,000 LB MAX)   /   USE US 2 VALLEY`.
3. **Lower-Right Instrument Cluster**:
   - Retains all M1–M3 Speed/Gear/RPM/Odometer/Fuel/Cond/Weight/Trailer/Surface elements, plus a compact gold **`LIGHTS`** badge when `HeadlightsOn == true`.
4. **Stationary Dispatch & Garage Modal (`ShowBoard`, `900 × 630` centered)**:
   - Modal occupies `Y = [90, 720]`, leaving `90 px` bottom margin so the centered in-modal notice toast (`my + mh + 12 = 732`, height `~38–44 px`, bottom `<= 776 px`) fits comfortably inside `h = 810 px`!
   - **Tab 0 (Freight Board):**
     - Compact **Regional Industry Stock Bar** along the top: `MILLHAVEN: Normal   |   RIVERTON PARTS: Low / PAPER: Low   |   PINE CREEK: Normal`.
     - Displays all **4 regional contracts (`[1]`–`[4]`)** with clean vertical padding: Route (`Origin -> Dest`), Dispatcher name, Payload in lb, badges (`[RETURN HAUL]`, `[US 2 ONLY - >72K LB]`), Base Pay + optional bonus.
   - **Tab 1 (Diesel & Garage):**
     - Displays Dale Kowalski's loyalty line: `RELIABILITY %d  (10% LOYALTY DISCOUNT ACTIVE)` when `>= 115`, else `RELIABILITY %d  (115+ unlocks 10% loyalty discount)`.
     - Displays Refuel & Repair cost estimates multiplied by `Career.ServiceDiscountFactor()`, matching `HaulCareer.cpp` to the dollar.
5. **Pause / Controls Overlay (`ShowHelp`)**:
   - Subtitle: `NORTH COUNTRY CORRIDOR    /    MILESTONES 4 & 5      PAUSED`.
   - Clean 18-row (or two-column) layout adding **`K`** (Headlights), **`G`** (Cycle weather), and **`N`** (Advance time of day) alongside all 15 existing M1–M3 rows, fitting completely inside `810 px` height with zero clipping above the bottom `ESC / START Resume | Q Quit` footer.

### Complete Keybind Conflict Check (M1–M5)
- Driving & Camera: `W/S`, `A/D`, `V`, `Space`, `C`, `RMB`, `F`, `I`, `M`, `H`, `R`, `T`, `L`
- Career & Interaction: `J` (Dispatch/Garage), `E` (Context Bay / Roadside Assist), `B` (Roadside Recovery), `Tab` (Modal Tab), `1–4` (Tab 0 Offers) / `1–5` (Tab 1 Service), `X` (Cancel Contract in Tab 0), `Esc`/`F1` (Close Board / Pause), `Q` (Quit in Pause)
- Atmosphere & Cab FX *(New M5)*: **`K`** (Headlights), **`G`** (Cycle Weather), **`N`** (Advance Time of Day) — **zero overlap** with any existing keybind!

---

## 7. Acceptance Criteria for `@senior-reviewer` & `@release-qa`

### 7.1 Independent Code & Design Review Gate (`@senior-reviewer`)
- [ ] **Design fidelity (v0.2):** Zero combat, zero survival-needs creep, untimed ordinary freight, declining Hank's encounter never blocks contracts, `TickEconomy` prevents permanent world deadlock, and heavy `80,400 lb` loads are warned before `VT 14` with `US 2` always open and legal.
- [ ] **Coordinate & geometry parity:** `US 2` (`First = -12500, Last = 79500, Radius = 7000`) has zero blocking obstacles (`RoadDistance < 650`) and preserves all M1–M3 bays unchanged; `VT 14` Cutoff (`X = 55200`), `VT 14` Bridge (`Y = -8400..-5600`), Pine Creek Yard (`X = -5200..6200, Y = -14000..-19400`), Pine Creek Bay (`X = -3400..1200, Y = -19050..-17850`), and Hank's Pull-Off (`X = 10200..14800, Y = -15600..-14250`) match identically across `HaulMesh.h`, `Range.cpp`, `Traffic.cpp`, and `HaulDriver.cpp`.
- [ ] **Economy, discount & persistence integrity:** Double-pay guard (`SettledJobIds`) enforced across all 3 facilities; Parts delivery to Riverton bumps `RivertonPaperStock` and boosts Return Paper pay by `+$90`; `ServiceDiscountFactor()` (`0.90` at `Reliability >= 115`) produces identical dollar amounts in `HaulCareer.cpp` and `HaulHUD.cpp`; Schema v2 save/load handles both v1 and v2 saves safely; `-HaulCheck` isolates and deletes all test save files.
- [ ] **UE 5.9 GC, lighting & HUD safety:** Every new `UObject*` member (`SunLight`, `SkyLightComp`, `HeightFogComp`, `WiperL`, `WiperR`, `HeadlightL`, `HeadlightR`, `RoadsideEventActor`, `HazardLamps`, `RainVeil`) is `UPROPERTY() TObjectPtr<...>` and null-checked; `RoadsideEventActor` is destroyed in `EndPlay()`. Modal (`900×630`), in-modal toast (`< 810 px`), 4-offer board, Regional Industry bar, overweight alert, and 18-row `ShowHelp` overlay fit inside `1440×810` with zero overflow or text collision.

### 7.2 Build, Automated Test & Visual QA Gate (`@release-qa`)
1. **Clean Build & Package:**
   - `Build Unreal.cmd` succeeds with **0 errors and 0 project warnings**.
   - `Package Unreal.cmd` produces `Builds/Windows/LastHaul.exe`.
2. **Automated Standalone Verification Suites (11/11 `PASS`):**
   - `Builds\Windows\LastHaul\Binaries\Win64\LastHaul.exe -HaulCheck -RenderOffscreen -unattended -log=HaulCheck_M4M5.log`:
     - **M1–M3 regression gates:** `HAUL_WEIGHT PASS`, `HAUL_TRAILER PASS`, `HAUL_CIRCUIT PASS`, `HAUL_CAREER PASS`, `HAUL_TRAFFIC PASS` (4 vehicles), `HAUL_TEST PASS`.
     - **M4–M5 new gates:**
       - `HAUL_ROUTES PASS`: `OnRidgeCutoff`, `OnCutoffBridge`, `OnCutoffGravel`, `InPineCreekYard`, `InPineCreekBay`, `InRoadsideEventZone`, and `72,000 lb` heavy-load bridge check verified.
       - `HAUL_ECONOMY PASS`: Parts -> Riverton raises `RivertonPaperStock` to `Normal` -> boosted `$550` Return Paper Haul back to Millhaven -> Pine Creek Cedar Lumber haul -> stock bands & reliability persist across `SaveAtomic` / `LoadWithFallback`.
       - `HAUL_WEATHER PASS`: `Autumn Rain` empty-van 35 mph stop exceeds `Clear Autumn` stop by `> 12%` (`rainStopM > clearStopM * 1.12`); `River Fog` increases `FogDensity`; Dusk/Night auto-enables `HeadlightsOn`.
       - `HAUL_EVENTS PASS`: Hank's roadside assist awards `+$125` + `+10 Reliability`, unlocks Dale's 10% loyalty discount at `Reliability >= 115`, and ignoring the event leaves normal freight unblocked.
     - **Save hygiene:** Zero leftover `TestCareerSave.*` or `TestWorldSave.*` files in `Saved/` or `Builds/Windows/LastHaul/Saved/`.
   - `Builds\Windows\LastHaul\Binaries\Win64\LastHaul.exe -HaulKeys -RenderOffscreen -unattended -log=HaulKeys_M4M5.log`:
     - `HAUL_INPUT PASS` (covers all M1–M3 bindings plus `K` headlights, `G` weather cycle, and `N` time-of-day step, restoring defaults cleanly).
3. **Visual Screenshot Inspection (`Builds/Windows/LastHaul/Saved/*.png`):**
   - **`PineCreekMill.png`**: Distinct North Woods sawmill shed, log decks, bundled lumber, gravel apron, clearly marked Pull-Through Bay, legible signs.
   - **`RidgeCutoff.png`**: `VT 14` junction flare, gravel center, timber/steel truss bridge over stream, advance `36 TONS (72K LB)` signage before the turn.
   - **`RainDrive.png`**: Overcast `Autumn Rain` mood, swept wipers across split windshield, visible rain streaks, wet-road/rain HUD tag.
   - **`DuskHeadlights.png`**: Atmospheric New England dusk/night sky, visible halogen headlight beams on the road ahead, warm yard/bridge lamps, `LIGHTS` HUD badge.
   - **`FreightBoard.png`**: 4 regional contracts (`[1]`–`[4]` incl. Return Paper & Heavy US 2 Only), Regional Industry Stock bar, zero text overlap, toast inside `810 px`.
   - **`Controls.png`**: All 18 rows cleanly arranged inside the pause modal with zero clipping or crowding.
