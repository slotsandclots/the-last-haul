# THE LAST HAUL
## Game Design Blueprint

**Document:** `design.md`  
**Version:** 0.2 — Expanded Concept Blueprint  
**Status:** Core identity established; recommended defaults filled in; production details remain subject to prototyping  
**Working title:** The Last Haul  
**Primary reference:** American Truck Simulator (ATS)  
**Secondary references:** SnowRunner, Star Trucker  
**Setting:** A geographically inspired, post-collapse Northern New England, United States  
**Genre:** First-person / cab-first trucking and vehicle simulation with exploration and light career progression  
**Combat:** None  
**Intended experience:** A single-player, open-ended trucking career focused on driving, deliveries, vehicle ownership, route discovery and atmosphere

---

# 0. How to Use This Document

This document is the creative and product-design source of truth for the project. It is intended to give human developers and AI coding agents a coherent target without encouraging them to invent unrelated features or prematurely implement unproven systems.

## 0.1 Decision labels

- **LOCKED:** Explicitly established by the project owner. Do not contradict without being asked.
- **RECOMMENDED:** A concrete design direction selected to close a gap and give development a usable target. Treat as the default unless the owner changes it.
- **OPEN:** A genuinely unresolved production decision. Do not silently convert it into a permanent requirement.
- **LATER:** A valid long-term possibility that must not displace the core game or enter the first playable scope by default.

A recommendation is not the same as an owner-approved requirement. When a major decision is changed, update the decision register and version history rather than leaving contradictory instructions scattered through the document.

## 0.2 Agent operating rules

Before proposing or implementing a feature, an agent must:

1. Identify the player experience the feature improves.
2. Check that it strengthens the trucking-first identity.
3. Check that it respects the no-combat rule.
4. Prefer the smallest reliable system that creates the desired experience.
5. Keep repeatable content data-driven where practical: cargo, trailers, jobs, facilities, settlements, road conditions, weather and vehicle parts.
6. Prove a small end-to-end driving and delivery loop before building large amounts of content.
7. Read the current project documentation and inspect the existing codebase before proposing architecture changes.
8. Avoid broad rewrites, speculative frameworks and unrelated feature additions.
9. Document assumptions, trade-offs and out-of-scope ideas in the relevant design or technical notes.
10. Never represent placeholder content or untested simulation as finished functionality.

## 0.3 Explicit non-goals

Do not independently introduce:

- Combat, weapons, enemy combat AI, raider attacks or hostile ambush encounters.
- Zombies, infected enemies, monsters or a horror-survival loop.
- Base building, settlement construction management or population management.
- Hunger, thirst, body temperature, disease or a large survival-stat system.
- Survival crafting, scavenging as the dominant activity or inventory micromanagement.
- A transportation-company tycoon, large driver fleet or employee-management endgame.
- A large linear story campaign that competes with open-ended trucking.
- Mandatory multiplayer, PvP, or online-world infrastructure.
- Extensive free-roam interiors unrelated to trucking.

The project is a trucking simulator. Its setting, economy, people, weather and exploration exist to make truck journeys more meaningful.

---

# 1. High Concept

**The Last Haul** is a post-apocalyptic American trucking simulator set in a forested, geographically recognizable version of Northern New England. Society has fragmented, but people and communities have endured. The interstate supply chains of the old United States are gone or greatly reduced. In their place are local trade networks, independent settlements, surviving industrial towns and regional agreements.

The player is an independent trucker. They own an aging but roadworthy semi-truck and make a living transporting goods between farms, logging towns, mills, workshops, trading communities, coastal facilities and surviving population centers. They accept jobs, prepare their rig, choose a route, drive, maintain the vehicle, deliver cargo, get paid and gradually build a better-equipped and more trusted trucking career.

The game borrows the familiar job structure, long-distance rhythm, cab immersion and vehicle ownership of **American Truck Simulator**. It borrows selected terrain and recovery challenges from **SnowRunner**, and the feeling of living with and maintaining a vehicle from **Star Trucker**. It uses a distinctly different setting: a recovering, inhabited New England rather than a modern national freight network, a wilderness obstacle course or a hostile wasteland.

### The central fantasy

> Be an independent trucker keeping the surviving communities of New England connected, one delivery at a time.

The emotional appeal is the open road, the sound and weight of a working American truck, the changing forest landscape, the quiet routine of life on the road, the satisfaction of completing a demanding haul and the small comfort of reaching a functioning town after miles of woodland and abandoned infrastructure.

## 1.1 Product identity in one sentence

**American long-haul trucking in a quiet, post-collapse New England where the road is the adventure and the player is a trucker—not a soldier, savior or business magnate.**

## 1.2 The intended balance

The game should feel familiar to an ATS player at the level of the core loop, while the setting changes the meaning and texture of each trip.

- **ATS-like:** take a contract, prepare a truck, haul cargo, navigate roads, park, deliver, earn money and upgrade the rig.
- **Last Haul-specific:** roads are unevenly maintained, fuel and repair services are regional, settlements have distinct local economies, nature has reclaimed neglected infrastructure, and route conditions can change with weather and maintenance.
- **SnowRunner influence:** difficult access roads and occasional terrain challenges—not constant deep mud or extreme off-road recovery.
- **Star Trucker influence:** vehicle upkeep, cab familiarity and the feeling that the truck is a personal space—not a checklist of dozens of chores.

---

# 2. Design Pillars

## 2.1 Trucking is the main activity — LOCKED

Driving a truck and completing deliveries are the primary gameplay. Most playtime should be spent driving or performing activities directly related to operating, preparing, maintaining, loading or parking the truck.

The game must not become a settlement simulator, combat game, survival-crafting game or fleet-management tycoon.

## 2.2 The journey is the content — LOCKED

The drive itself must be rewarding. Roads have identities, scenery changes naturally, destinations are distinct and route decisions matter. A delivery is not merely a progress bar between two map markers.

## 2.3 The truck is personal — LOCKED

The player's truck is their primary possession and the center of their career. It should feel like a machine they know, maintain, repair, customize and gradually improve. Its cabin becomes a familiar space in a world that has changed dramatically.

## 2.4 A recognizable America — LOCKED

The setting must read clearly as the United States, specifically Northern New England. Use American truck silhouettes, road signage, highway shields, mile markers, roadside businesses, diners, motels, gas stations, warehouses, farms, barns, utility infrastructure, water towers, industrial sites and town layouts.

## 2.5 New England is a character — LOCKED DIRECTION

Forests, mountains, rivers, lakes, small towns, changing seasons and regional industries define the game's identity. Do not treat the setting as a generic evergreen forest that could be anywhere in the world.

## 2.6 A dangerous road, not a hostile game — LOCKED

Challenge comes from road quality, terrain, weather, visibility, closures, vehicle condition, fuel planning, cargo handling and navigation. There is **no combat**. Human encounters are ordinary, neutral, cooperative, commercial or occasionally tense through dialogue and local rules—not violent gameplay.

## 2.7 Simulation with accessibility — RECOMMENDED

The truck should feel heavy and convincing, but the game should support a range of players. Offer configurable steering, braking, transmission, parking and damage assistance. Simulation depth should be adjustable rather than imposed as a single difficulty setting.

## 2.8 A life on the road, not a life-management simulator — RECOMMENDED

The player can stop, stretch their legs, talk to people, inspect the rig, eat at a diner and rest. These activities create texture and pacing. They must not turn into a separate survival game with constant needs meters and chores.

---

# 3. Reference Study: American Truck Simulator

ATS is the primary reference for the game's structure. It should be studied as a complete trucking experience—not merely as a visual reference for trucks and highways.

## 3.1 What ATS establishes

The official ATS description presents a progression from hired driver to owner-operator and, eventually, transportation-company operator. It also highlights licensed American trucks, configurable cabins and chassis, multiple cargo and trailer types, varied delivery companies, adjustable driving simulation, cab positioning and mirrors, road rules, route assistance and company growth.

The Last Haul should retain the parts that directly serve a personal trucking career and deliberately stop before company management becomes the endgame.

### A. A clear career loop

ATS gives jobs a role in progression. Quick Jobs let players work before owning a truck; owning a truck opens additional freight opportunities and makes the vehicle a personal asset.

**Adaptation:** The Last Haul starts closer to the owner-operator fantasy. The recommended opening is that the player has recently acquired an old, functional used truck. They are not starting with a fleet, a corporation or a large debt. They need to build stability, improve the truck and establish a reputation.

### B. Jobs give structure to open driving

A contract provides a destination, cargo, weight, reward, equipment requirement and delivery conditions. The player remains free to choose how to get there.

**Adaptation:** use a regional freight market with jobs that reflect what local farms, mills, workshops, ports, stores and utility facilities actually produce or need. Jobs should be contextual rather than random pairings of arbitrary locations.

### C. The truck is both tool and home

Truck configuration, cabin comfort, mirrors, seating, sound and cosmetic details all contribute to ownership and familiarity.

**Adaptation:** cab immersion and vehicle identity are top-tier priorities. The player should have reasons to care about their rig beyond its numerical statistics.

### D. Cargo and trailer variety changes the work

Cargo mass, dimensions, trailer type and handling requirements create different driving and parking problems.

**Adaptation:** start with a curated roster of New England-relevant freight. A logging load, refrigerated food delivery and machinery haul should look and behave differently.

### E. Destinations need functional identity

A mill, warehouse, farm, fuel depot and repair yard should not be interchangeable delivery markers.

**Adaptation:** design a modest number of reusable facility archetypes with distinct layouts, loading areas, signage, approach roads and vehicle maneuvering requirements.

### F. Operational details create routine

Fuel, rest, cargo weight, parking, truck configuration, vehicle condition and navigation give a driving session texture.

**Adaptation:** keep fuel, rest, vehicle damage, cargo security, reversing and service stops. Do not create constant punitive checks or make every mile a compliance exam.

### G. Information must be easy to read

A truck simulator asks players to monitor a lot of information. The interface should present it in layers: essential driving information at a glance, more detailed job and vehicle information when paused or parked.

**Adaptation:** distinguish the in-drive display from a stationary job/vehicle information screen. Essential information includes route, next turn, destination, cargo, estimated arrival, fuel range and critical warnings.

## 3.2 ATS systems to adapt

| ATS system | The Last Haul direction |
|---|---|
| Quick Jobs | Limited early work using a provided truck/trailer can exist, but the player should acquire their own truck early. Not the long-term career identity. |
| Freight Market | Core system. Regional contracts are contextualized by settlement industries and local needs. |
| External / owned freight | Core. The player primarily hauls with their own truck and may use rented or supplied trailers. |
| Truck ownership | Core progression and emotional anchor. |
| Truck configuration | Core. Powertrain, chassis, tires, cab, fuel capacity and practical accessories. |
| Trailer variety | Core, but introduced gradually and based on regional cargo. |
| Cargo variety | Essential. Cargo must have meaningful dimensions, mass, trailer compatibility and visual representation. |
| Delivery parking | Preserve as a satisfying skill expression; offer assisted drop-off for accessibility. |
| Rest and fatigue | Optional or adjustable simulation. Rest locations and sleeper cabs matter even in relaxed mode. |
| Traffic, rules and weigh stations | Adapt selectively. Local road rules and weight / bridge restrictions matter; intact nationwide enforcement should not be assumed. |
| Garages and hired drivers | Exclude as a career-management loop. A personal garage / small vehicle collection may be considered later. |
| Company expansion | Explicitly out of core scope. |
| Exploration / tourist discovery | Adapt to discovering old roads, landmarks, local history, scenic overlooks and new service locations. |

## 3.3 Lessons from ATS's continued development

SCS's published development notes provide useful production lessons:

- The official Steam description emphasizes truck configuration, multiple cargo and trailer categories, delivery-company variety, driving assists, seat and mirror adjustment, route assistance and support for different input devices.
- SCS's March 2025 cargo-system update describes moving away from separately authored pre-baked cargo/trailer combinations. Cargo and trailer combinations are assembled from compatibility, loading and securing rules. This is a useful scalability principle for The Last Haul.
- SCS's February 2026 ATS update reworked a quick-information screen to bring controls, truck data, job details and local regulations together, while keeping the on-road display cleaner. This supports a layered information design.
- SCS's November 2026 ATS update continued to invest in environmental discovery, interior materials and game radio. This reinforces that presentation, exploration and cabin detail are long-term parts of the trucking experience, not disposable polish.

**Production lesson:** ATS is a long-running, content-rich game. The Last Haul should not attempt to match its launch breadth or accumulated content. It should borrow its proven structure and build a smaller, more distinctive experience with a stronger regional identity.

## 3.4 Reference boundaries

ATS is the main model for long-haul structure and truck operation. SnowRunner is a reference for terrain and recovery. Star Trucker is a reference for the sense of living with and maintaining a vehicle.

The Last Haul must not become:

- A modern national logistics-company simulation.
- A constant off-road recovery challenge.
- A survival game disguised as a trucking game.
- A hostile apocalypse game where driving is secondary.

---

# 4. World History and Social Conditions

## 4.1 Recommended collapse model

**RECOMMENDED:** The game takes place roughly 10–15 years after a prolonged national infrastructure and economic crisis known informally as **The Break**.

The Break was not one clean cinematic event. It was a cascade: prolonged grid failures, fuel distribution problems, financial disruption, communication outages, breakdowns in national freight and failures of public institutions compounded one another. Federal and state systems did not vanish everywhere at once, but their ability to coordinate and supply distant communities deteriorated. In many regions, local authorities and communities became responsible for maintaining essential services.

The precise trigger can remain deliberately ambiguous. Environmental details, radio fragments, old notices and conversations can reveal pieces of the history without forcing a single exposition-heavy explanation.

This model is recommended because it explains why modern roads, trucks, warehouses, motels and factories still exist while their original national systems no longer function reliably.

## 4.2 What survived

The world is not a blank wasteland. Much of the physical environment remains:

- Interstates, bridges, state highways and rural roads still exist, though their maintenance varies.
- Towns, farms, industrial buildings, shopping centers and service stations remain standing.
- Many trucks, cars, tractors and industrial machines are still in use.
- Local electrical systems function in some places through restored grid connections, hydroelectric generation, generators or small community networks.
- Diesel and gasoline remain available through regional storage, recovered stock, local distribution and limited production. Supply is uneven, not universally absent.
- Local radio and short-range communication are common. Long-distance data networks are unreliable or fragmented.
- Mechanics, machine shops, salvage operations and remanufacturing keep older equipment operating.

## 4.3 What changed

- National retail and freight networks no longer provide dependable service everywhere.
- Communities rely more heavily on local production and regional trade.
- Some towns are thriving, some are stagnant and some have been partially abandoned.
- Road maintenance prioritizes essential corridors; secondary roads may deteriorate.
- New heavy trucks are uncommon. Existing rigs are repaired, rebuilt, modified and kept in service longer.
- Fuel, tires, parts and specialized equipment are available, but access depends on location and local relationships.
- Large former commercial sites are often repurposed as warehouses, markets, workshops, storage yards or community facilities.

## 4.4 Society and public order

The region is fragmented but not in a state of constant warfare. Town councils, county-level associations, cooperative utilities, trading agreements, local public-safety organizations and regional compacts provide varying degrees of governance.

Rules differ by community. Some roads have weight restrictions or require local permits. Some facilities have gate procedures or delivery appointments. Most people are occupied with practical concerns: maintaining homes, producing food, keeping equipment running, operating shops and exchanging goods.

**There is no combat.** The game does not depict factions fighting over territory. Local politics may affect contracts, access and relationships, but it is handled through dialogue, reputation and practical permissions—not violence.

## 4.5 Currency and trade

**RECOMMENDED:** Keep the player-facing economy simple. The U.S. dollar remains a familiar accounting unit for most contracts, while some communities also issue vouchers, trade credits or accept barter for specific goods. The player does not need to manage exchange rates.

For gameplay, contracts pay a clear, universal amount. Local trade variation may appear through prices and rewards, but the interface should not make the economy difficult to understand.

## 4.6 The emotional tone

The setting is melancholic but not relentlessly grim. The old world is visible in abandoned infrastructure, empty commercial strips, faded advertisements, parked cars and neglected roads. The new world is visible in repaired storefronts, smoke from chimneys, working farms, road crews, open diners, active workshops and people going about their lives.

The player should regularly experience this contrast:

> A long quiet drive through a forest, a glimpse of an abandoned rest area, then the warm lights of a small town where trucks are parked outside a diner and a mechanic is still working late.

---

# 5. Geographic and Map Design

## 5.1 Geographic identity — LOCKED DIRECTION

The game takes place in a fictionalized region inspired by **Northern New England**, primarily:

- **Maine:** dense forests, logging, timber processing, paper mills, lakes, rural settlements and a possible coastal trade corridor.
- **New Hampshire:** White Mountain-inspired scenery, river valleys, mountain passes, forest highways, small mill towns and steep grades.
- **Vermont:** dairy farms, rolling countryside, historic villages, covered bridges, barns, wooded hills and small industrial centers.

The game should be recognizable as New England without requiring an exact recreation of every road or town. Real geography, climate, architecture, vegetation, signage and road conventions should inform a fictional composite map.

## 5.2 Recommended map concept: The North Country

**RECOMMENDED:** Build one continuous fictional region called **The North Country** (working regional name). It combines the visual and economic character of western and central Maine, the White Mountains of New Hampshire and northeastern Vermont.

The region should not be a literal map of all three states. It should be a coherent, compressed area with recognizable influences and a road network designed around good trucking routes.

Use real American road conventions and, where appropriate, recognizable route numbering and highway-shield styles. Fictional towns and businesses are preferred so the developers can design practical layouts without being constrained by exact real-world building placement.

## 5.3 Map subregions

### A. The North Woods — Maine influence

**Identity:** Dense spruce, fir, pine and mixed forest; lakes; logging operations; sawmills; paper production; sparse settlements; long wooded roads.

**Road experience:** Long, relatively quiet stretches interrupted by logging entrances, gravel spurs, work zones, bridges and small service towns. Some industrial roads are narrow or rough and are unsuitable for the longest trailers.

**Freight identity:** Logs, lumber, pulp, paper products, forestry equipment, fuel, tires, tools and replacement parts.

### B. The Granite Range — New Hampshire influence

**Identity:** Mountain ridges, valleys, rivers, scenic overlooks, resort-era towns, steep forest roads and dramatic weather.

**Road experience:** Grades, winding two-lane highways, tight turns, bridge limits, snow, fog and exposed sections. Heavy trucks must use suitable corridors; scenic shortcuts can be unsuitable for loaded rigs.

**Freight identity:** Construction materials, heating fuel, food, equipment, utility supplies and general freight to mountain communities.

### C. The Green Valleys — Vermont influence

**Identity:** Rolling hills, dairy farms, red barns, village centers, maple and birch forests, small manufacturing and historic bridges.

**Road experience:** Rural paved roads, gentle hills, narrow village streets, farm traffic and roads with bridge or weight limitations. The player must use bypasses where a heavy rig cannot fit.

**Freight identity:** Dairy and agricultural supplies, animal feed, packaged food, timber products, machinery and household goods.

### D. The River and Mill Corridor — shared regional identity

**Identity:** The main commercial spine of the map. Older mill towns follow rivers and rail corridors. Warehouses, workshops, a regional market, utility facilities and a few larger population centers sit along the most dependable roads.

**Road experience:** The most reliable long-distance trucking routes, with bridges, industrial access roads, delivery yards and some heavier traffic.

**Freight identity:** Paper, lumber, general merchandise, machinery, fuel, food and construction materials.

### E. The Lakes and Eastern Reach — later expansion candidate

**Identity:** Lakeside settlements, seasonal tourism remnants, fishing, water infrastructure and more isolated communities.

**Road experience:** Scenic two-lane roads, lake crossings, causeways, narrow approaches and occasional remote routes.

**Freight identity:** Seafood, food, ice, marine supplies, fuel, maintenance equipment and general goods.

A coastal port and full eastern Maine coastline are attractive longer-term expansions, but they should not be required for the initial playable region.

## 5.4 Proposed town and facility layout

All names below are placeholders to communicate the intended structure. They should be renamed during proper worldbuilding.

| Placeholder location | Role | Key facilities | Main freight |
|---|---|---|---|
| **Millhaven** | Central starter town and regional hub | Small garage, diner, fuel stop, general warehouse, freight board, used-truck dealer | General freight, food, parts, construction goods |
| **Pine Creek** | North Woods logging town | Logging yard, sawmill, timber depot, repair shed, fuel storage | Logs, lumber, pulp, forestry equipment |
| **Riverton** | River mill town | Paper mill, warehouse, machine shop, river utility site | Paper, pulp, machinery, chemicals and repair goods |
| **Maple Junction** | Green Valley agricultural town | Dairy cooperative, grain/feed store, farm supply, cold storage | Dairy products, feed, produce, machinery |
| **Granite Pass** | Mountain service town | Roadside motel, garage, fuel point, construction yard | Heating fuel, food, building materials and parts |
| **Loon Lake** | Lakeside community | General store, utility facility, small warehouse, marina or fish processor | Food, utility parts, ice, marine supplies |
| **Ashford Crossing** | Highway / trading center | Truck stop, transfer yard, market, tire shop, small motel | Mixed freight, tires, fuel and household goods |
| **Port Alder** | Future coastal community | Working harbor, cold storage, fuel depot, fish processing | Seafood, marine equipment and coastal supplies |

The initial full map should have a handful of memorable towns, not dozens of empty labels. Each settlement should have multiple reasons to visit and a distinct silhouette.

## 5.5 Road hierarchy

1. **Interstate / major divided highway:** the fastest and most reliable long-distance corridors. They connect the central hub, larger towns and major facilities. Some sections are closed or partially maintained, but the main network remains usable.
2. **U.S. and state routes:** the backbone between towns. These provide the most scenic and varied trucking routes and should make up a large proportion of the player's driving.
3. **County and local roads:** access to farms, smaller communities, service stops and local facilities. Some are narrow and have vehicle restrictions.
4. **Industrial and logging roads:** specialized access to timber yards, quarries, utilities and remote sites. These provide occasional SnowRunner-like route challenges but are not the default long-haul network.

## 5.6 Road suitability and truck restrictions

A believable road network must distinguish between roads that exist and roads that are suitable for a loaded semi.

Each road segment should have data for, where relevant:

- Surface type and quality.
- Lane width and shoulder condition.
- Grade and curvature.
- Bridge weight limit and clearance.
- Trailer length / turning restrictions.
- Seasonal restrictions.
- Known closures or work zones.
- Fuel and service access nearby.

The GPS should avoid sending a long combination vehicle onto a road it cannot reasonably use. If the player deliberately takes a restricted route, the game should communicate the risk clearly and provide a safe way to turn around where possible.

## 5.7 Route network philosophy

The map should be designed as a graph of meaningful connections, not a collection of isolated point-to-point tracks. Each major destination should ideally be reachable by more than one sensible route once the region is sufficiently developed.

- A fast highway route may be longer in distance but easier on the truck.
- A scenic state route may be shorter but slower and more winding.
- A rural shortcut may have rougher surfaces or bridge restrictions.
- A mountain pass may be affected by snow, fog or closures.
- A logging route may only be sensible for a short, specific delivery.

Routes should be interesting, but the player should not be forced into tedious detours on every job.

## 5.8 Map scale and density

**RECOMMENDED:** Prioritize route quality and meaningful density over a huge acreage count. Use real-world inspired distances and road rhythm, with measured compression as necessary for development and playability.

The map should support:

- Short local jobs that take a few minutes of driving.
- Medium regional jobs that feel like a proper trip.
- Long cross-region jobs with meaningful route planning and rest opportunities.

Exact map dimensions, travel-time targets and road density should be established through a playable prototype, not guessed in advance.

---

# 6. Player Role, Start and Career Structure

## 6.1 Player role — LOCKED

The player is a trucker. They are not a soldier, mercenary, sheriff, settlement leader, chosen one or corporate executive.

## 6.2 Recommended opening situation

**RECOMMENDED:** The player begins as a newly independent owner-operator who has recently acquired an older, used American semi-truck.

The truck is roadworthy but worn. It is not a wreck that requires hours of repair before the player can begin. The player has a modest cash reserve, basic equipment and access to local contracts through Millhaven.

This opening establishes the core fantasy immediately: the player has their own truck, needs to make a living and is responsible for keeping it running.

### Why this is the recommended start

- It avoids a long pre-ownership phase that delays the main fantasy.
- It makes vehicle condition and early upgrades immediately meaningful.
- It gives the player a reason to take modest local jobs before attempting long hauls.
- It creates a natural personal progression without introducing employees or a company-management layer.

A very short tutorial can still use a supplied trailer or a local employer's yard, but the player should own or control their tractor from the beginning.

## 6.3 Starting truck condition

The starter truck should be:

- Mechanically functional and safe to drive.
- Visibly older and cosmetically imperfect.
- Less powerful or less efficient than later options.
- Equipped for common regional freight.
- Affordable to maintain through early local jobs.

Do not begin with a catastrophic breakdown, crippling debt, scarce fuel or an impossible repair bill. Early progression should feel like improvement, not punishment.

## 6.4 Career structure

The recommended career is **open-ended with light milestones** rather than a linear campaign.

Progression comes from:

- Building financial stability.
- Maintaining and improving the player's truck.
- Acquiring useful equipment and trailer access.
- Developing a reputation with settlements and businesses.
- Gaining access to more specialized contracts.
- Discovering routes and services.
- Completing regional delivery chains and community projects.

The game can have optional regional storylines told through recurring customers, delivery chains and environmental discoveries, but there should be no mandatory main quest that dictates every trip.

## 6.5 Reputation

Use a small number of understandable reputation values rather than an elaborate relationship simulator.

Possible layers:

- **Regional reputation:** general reliability as a trucker.
- **Business familiarity:** repeat work and access to specialist contracts from individual customers or local industry groups.
- **Community standing:** practical access and trust in a town, affected by delivery performance and helpful jobs.

Reputation should unlock opportunities, not lock the player out of large parts of the game after one mistake. It should recover through consistent work.

## 6.6 Financial progression

Money should be meaningful but not oppressive. It pays for fuel, repairs, parts, trailers, truck upgrades, service fees and personal convenience. A good delivery should make visible progress.

Avoid a debt spiral where one missed job makes the player unable to refuel or repair the truck. Provide a recovery path: modest local contracts, a low-cost service option, or a limited assistance loan that can be repaid through future work.

---

# 7. Core Gameplay Loop

1. **Find work.** Review the regional freight market, local job boards or direct offers from familiar businesses.
2. **Evaluate the job.** Check cargo, weight, destination, reward, equipment, deadline and known route conditions.
3. **Prepare the rig.** Select trailer, inspect condition, check fuel, secure cargo and ensure the truck is suitable for the route.
4. **Plan the route.** Compare travel time, road type, grade, weather, bridge limits, fuel availability and service locations.
5. **Drive.** Operate the truck, manage speed and braking, monitor the vehicle, navigate traffic and respond to road events.
6. **Stop when useful.** Refuel, rest, repair, eat, inspect the truck, talk with a contact or simply enjoy a roadside location.
7. **Deliver.** Reach the destination, maneuver into the loading area and unload or drop the trailer.
8. **Get paid.** Receive payment and performance feedback based on delivery quality and agreed conditions.
9. **Maintain and progress.** Repair wear, buy parts, customize the truck, improve reputation and choose the next job.

The loop should create the satisfying rhythm of work, road, stop, delivery and return. The player should be able to ignore contracts and free-drive when they simply want to explore.

---

# 8. Contracts, Cargo and Delivery

## 8.1 Regional freight market

The freight market is a central interface, but it should be grounded in the world. Contracts are generated from authored facilities, industries, local inventory bands and route availability.

A contract should clearly display:

- Pickup and delivery location.
- Cargo name, category, mass and quantity.
- Trailer / equipment requirements.
- Estimated distance and journey time.
- Reward and optional bonus.
- Delivery window, if any.
- Cargo sensitivity or special handling requirement, if any.
- Known road restrictions or notable route issues.

The player should be able to sort or filter jobs by distance, reward, cargo type, destination, equipment and difficulty without drowning in menus.

## 8.2 Job types

### Local deliveries
Short jobs between nearby facilities. Useful for early progression, learning a new town and filling gaps between long hauls.

### Regional freight
The everyday core. Food, lumber, supplies, equipment and mixed cargo moving between communities.

### Long-haul contracts
Longer trips across multiple subregions. These should create a sense of distance and make fuel, rest and route selection more relevant.

### Specialized freight
Heavier, longer, fragile, temperature-sensitive or otherwise demanding loads. These require suitable equipment and more careful driving.

### Recovery and assistance freight
Transport a tire, generator, repair part, fuel supply or equipment package to a stranded driver or remote facility. The activity remains trucking and delivery—not combat or an action sequence.

### Community projects
Multi-stage delivery contracts supporting a visible local improvement, such as restocking a clinic, repairing a bridge, reopening a workshop, restoring a road-maintenance depot or supplying a mill. The player is contributing freight, not managing construction.

### Seasonal freight
Heating fuel, snow equipment, agricultural supplies, harvest cargo, road salt, timber and other goods whose demand shifts with the calendar.

## 8.3 Cargo families

Start with cargo families that make sense for the region and can be reused across multiple settlements.

| Cargo family | Examples | Likely equipment |
|---|---|---|
| Timber | Logs, cut timber, lumber bundles | Logging trailer, flatbed |
| Paper and mill goods | Pulp, rolls, boxed paper, packaging | Flatbed, dry van |
| Agriculture | Feed, grain, produce, farm supplies | Dry van, flatbed, bulk trailer later |
| Dairy and refrigerated goods | Milk products, chilled food, seafood | Refrigerated trailer / tanker only if justified |
| Construction | Timber, cement products, steel, roofing, road materials | Flatbed, dry van, dump trailer later |
| Machinery | Tractors, generators, excavator components, shop equipment | Flatbed, lowboy |
| Fuel and heating supplies | Diesel, heating oil, propane equipment and related supplies | Specialized tank trailer or approved delivery vehicle later |
| General merchandise | Tools, household goods, packaged supplies | Dry van |
| Vehicle and workshop supplies | Tires, batteries, engines, replacement parts | Dry van, flatbed |

The initial playable build does not need every family. A few well-presented cargo types are better than a broad but visually generic catalog.

## 8.4 Trailer roster

**Recommended initial selection:**

1. **Dry van:** general freight and the most flexible introductory trailer.
2. **Flatbed:** lumber, building materials, machinery and palletized outdoor cargo.
3. **Logging trailer:** a signature regional trailer that gives the North Woods identity.
4. **Refrigerated trailer:** food, dairy and seafood deliveries; can be introduced after the basic cargo loop.

**Later options:** lowboy / equipment trailer, dump trailer, specialized bulk trailer and additional logging configurations.

Do not add a trailer type unless the map, cargo and delivery sites give it a meaningful role.

## 8.5 Cargo behavior

Each cargo definition should specify:

- Mass and dimensions.
- Center of mass / load behavior where relevant.
- Compatible trailer types.
- Visual cargo asset or reusable visual representation.
- Loading method and placement rules.
- Securing / tie-down rules.
- Fragility or damage sensitivity.
- Temperature requirement, where relevant.
- Delivery facility compatibility.

Cargo should affect vehicle handling through total load mass and, for selected loads, load distribution. A top-heavy or poorly secured load may be more demanding, but do not simulate every cargo with bespoke physics.

## 8.6 Data-driven cargo and trailer system

Use compatibility rules to assemble cargo and trailer combinations instead of pre-authoring a unique model for every possible pairing. This follows a production lesson SCS has publicly described for ATS.

A cargo definition should own its visual asset, placement pattern, loading type and securing setup. A trailer definition should provide usable deck / volume dimensions, attachment points and compatibility tags. The system combines the two when a job is created.

The implementation must support clear exceptions for unusual loads without requiring a rewrite of the general system.

## 8.7 Loading and unloading

The player should feel connected to the physical task without becoming a warehouse worker.

Recommended interaction:

- Drive into a marked loading bay or yard.
- Position the truck or trailer.
- Trigger a short loading / unloading sequence or watch a visible machinery animation.
- For selected cargo, perform a brief securing check or optional tie-down interaction.
- Leave the facility with cargo visibly on the trailer.

Fully manual forklift operation, extensive crate carrying or inventory management is out of scope.

## 8.8 Delivery scoring

Reward competent work without turning each job into a harsh exam.

Consider:

- Cargo condition.
- Vehicle / trailer damage caused during the job.
- Delivery within a reasonable window.
- Correct equipment.
- Optional precision parking or securing bonus.

Deadlines should generally be generous or optional. Urgent jobs can pay more, but most work should let players enjoy the road rather than race against a clock.

## 8.9 Delivery-site variety

Facilities should have distinct silhouettes and approaches:

- Sawmill log deck and lumber yard.
- Paper mill loading dock and industrial gate.
- Farm supply yard and grain elevator.
- Dairy cooperative with a clean loading bay.
- Town general warehouse and transfer yard.
- Road-maintenance depot with plows and salt storage.
- Utility site with fenced equipment delivery.
- Harbor cold-storage building and loading apron.
- Small store delivery area with limited maneuvering room.

Offer a normal forgiving drop zone and an optional precision-parking challenge. Not every job should demand a difficult reverse.

---

# 9. Trucking and Vehicle Simulation

## 9.1 Driving feel

The truck should feel heavy, mechanical and deliberate. It is not a racing vehicle. Speed, momentum, steering, braking, gearing, suspension and tire grip should respond to cargo and road conditions.

Core driving properties:

- Vehicle mass and momentum.
- Acceleration under different loads.
- Braking distances and brake fade / heat where feasible.
- Gear selection and transmission behavior.
- Trailer articulation and turning radius.
- Tire grip across asphalt, gravel, mud, snow and ice.
- Suspension response over uneven surfaces.
- Weight distribution and rollover risk.
- Engine braking / retarder behavior as appropriate to the truck.
- Speed appropriate to road geometry and visibility.

The initial simulation should prioritize consistency and player readability over exhaustive mechanical fidelity.

## 9.2 Vehicle lineup and licensing

**OPEN:** Licensed real-world brands versus fictional manufacturers.

**RECOMMENDED FOR PROTOTYPING:** Begin with one original, fictional American conventional tractor. Give it recognizable U.S. proportions and a believable mechanical identity without copying a specific licensed model. A later licensing decision can be made after the core game has demonstrated value.

Long-term roster should favor variety in use rather than a huge list of nearly identical trucks:

- Older conventional day cab / sleeper as the starter platform.
- More modern regional tractor with better comfort and efficiency.
- Heavy-haul configuration with appropriate chassis and power.
- Optional vocational / short-haul truck if it supports meaningful local jobs.

The focus remains highway tractors and semi-trailers.

## 9.3 Truck configuration

Potential meaningful upgrades:

- Engine and torque characteristics.
- Transmission and gear ratios.
- Axle / chassis configuration.
- Differential and traction options.
- Suspension and ride height.
- Tire type and condition.
- Brakes and retarder options.
- Fuel capacity.
- Cab and sleeper configuration.
- Mirrors, lights, bumpers and practical accessories.
- Paint, decals and cosmetic details.

Each upgrade should have trade-offs. More power may cost more fuel. Larger fuel tanks add weight. Off-road tires may be noisier or less efficient on highways. A heavy chassis may support larger loads but change handling.

## 9.4 Vehicle condition and maintenance

Maintenance should matter over the course of a career but should not become a constant chore.

Potential systems:

- Engine condition and overheating.
- Transmission / drivetrain condition.
- Tires, tread wear and punctures.
- Brake condition.
- Suspension and chassis damage.
- Lights and basic electrical components.
- Fuel and fluid checks.

Condition should degrade from use, harsh terrain, impacts and poor operation in predictable ways. Random catastrophic failures should be rare or disabled in relaxed modes.

The player needs clear warnings, affordable repairs and a reliable recovery path. A breakdown should create an interesting decision—repair, roadside service or tow—not permanently trap the player.

## 9.5 Fuel

Fuel is a strategic consideration because remote areas have fewer dependable stops. Fuel should not become a constant survival countdown.

- Fuel stations exist in larger towns and major service stops.
- Remote industrial sites may have limited or contract-only fuel access.
- The route planner should show known fuel locations and estimated range.
- Fuel price and availability may vary regionally within understandable limits.
- A roadside emergency option should prevent a softlock, at a meaningful cost.

## 9.6 Trailers and coupling

Trailer coupling should be satisfying, readable and reliable. The player should be able to inspect compatibility, align the truck and trailer, connect lines and confirm the load. An optional assisted coupling mode should be available.

Trailer ownership versus rental remains a later career-economy decision. The initial game can use supplied trailers at facilities to reduce setup complexity.

## 9.7 Cab experience

Cab-first driving is a defining priority.

The player should have:

- Functional mirrors and adjustable seating / view position.
- Readable gauges and warnings.
- Useful dashboard controls.
- A clear navigation display or route adviser.
- Engine, transmission, tire, rain and road audio.
- Wipers, lights, turn signals, horn and other essential controls.
- Cabin accessories and personal details as progression.

An exterior camera should exist for maneuvering, trailer inspection and screenshots. It should not undermine the intended in-cab experience.

## 9.8 Camera and input

**RECOMMENDED:** Cab view is primary; optional exterior chase / orbit views are available. Support keyboard and mouse, gamepad and steering wheels where practical. The control model should be configurable and not assume a wheel.

---

# 10. On-Foot Interaction and Life Outside the Cab

## 10.1 Design decision

**RECOMMENDED:** The player can leave the truck, but on-foot gameplay is deliberately compact and functional.

The player may walk around:

- Truck stops and rest areas.
- Diner and motel exteriors / selected interiors.
- Garages and repair yards.
- Loading yards and delivery zones.
- Small trading counters and job offices.
- Scenic viewpoints and a limited number of roadside discoveries.

Not every building needs an enterable interior. Focus on places the trucker has a reason to visit.

## 10.2 Useful on-foot activities

- Talk to a dispatcher, business owner, mechanic or other driver.
- Accept / review a job at a board or terminal.
- Inspect tires, cargo straps, lights and visible damage.
- Interact with a fuel pump or service terminal.
- Purchase basic supplies.
- Rest in a motel or sleeper cab.
- Discover a local landmark, noticeboard or small environmental story.

## 10.3 Explicit limits

Do not add hunger/thirst survival pressure, first-person melee, weapon handling, deep character customization, complex inventory grids, freeform looting or fully simulated shop interiors as default features.

On-foot activity should enrich the road-trip rhythm. If an activity does not support trucking, atmosphere or useful interaction, it probably does not belong.

---

# 11. Roads, Navigation and Exploration

## 11.1 Road condition system

Roads should communicate a range of conditions:

- Maintained asphalt.
- Cracked or patched asphalt.
- Uneven pavement and potholes.
- Gravel and graded dirt.
- Muddy or washed-out surfaces.
- Snow, slush and ice.
- Debris and abandoned vehicles.
- Roadwork, temporary lane closures and detours.
- Bridge weight / clearance restrictions.

Hazards should be visible or communicated early. Avoid invisible damage traps and unavoidable collisions at normal speed.

## 11.2 Route planner

Route planning should show:

- Distance and estimated drive time.
- Road categories and surface types.
- Major grades and difficult turns.
- Bridge limits and vehicle restrictions.
- Known closures and weather issues.
- Fuel and service stops.
- Rest opportunities.
- Optional scenic alternatives.

The GPS may recommend a sensible route, but the player should be able to choose alternatives. A shorter route can be slower for a heavy truck; a longer highway route may be easier and safer.

## 11.3 Road knowledge and discovery

The player learns the region through repeated travel. Discovery can reveal:

- New towns and companies.
- Truck stops, fuel points and garages.
- Alternate routes and scenic roads.
- Old landmarks and abandoned facilities.
- Local stories, radio stations and community projects.

Do not turn exploration into a giant checklist of collectibles. Its primary value is making the player familiar with the region.

## 11.4 Traffic and other road users

The region should be inhabited enough to feel active, but not as crowded as a modern major interstate network.

Traffic may include:

- Local cars and pickups.
- Other semi-trucks and delivery vehicles.
- Farm equipment.
- Logging trucks.
- Road-maintenance vehicles.
- Utility crews.
- Occasional buses or community transport.

Vehicles should obey road logic, use passing behavior sensibly and avoid reckless or hostile driving. The player should sometimes recognize repeat traffic or familiar drivers, but a deep NPC life simulation is not required.

---

# 12. Weather, Seasons, Time and Rest

## 12.1 Weather

Weather is both atmosphere and gameplay. Potential conditions:

- Clear skies and changing cloud cover.
- Rain and wet pavement.
- Fog in valleys, near lakes and rivers.
- Snowfall and accumulation.
- Freezing rain and icy surfaces.
- Wind on exposed roads and bridges.
- Spring flooding and localized washouts.

Weather must affect visibility, traction and braking in a readable, consistent way. It should not be a decorative overlay with no driving consequence.

## 12.2 Seasonal identity

The long-term vision includes all four New England seasons.

### Spring
Thawing ground, rain, muddy industrial roads, swollen rivers, potholes and changing vegetation.

### Summer
Green forests, clear roads, warm weather, long daylight and the busiest general travel season.

### Autumn
Strong foliage colors, falling leaves, cooler temperatures, harvest freight and a signature visual identity for the region.

### Winter
Snow, ice, shorter daylight, snowplows, road salt, difficult mountain routes and the most demanding driving conditions.

**Production recommendation:** Treat full seasonal transformation as a major feature, not a free visual toggle. The first playable slice only needs a limited weather set. The first substantial release should prioritize a complete and polished autumn / late-summer environment, then add winter and other seasonal states when the road and weather systems can support them. A full four-season launch is desirable but not a requirement for proving the core game.

## 12.3 Time of day

Support a full day/night cycle. Dawn, dusk, rainy afternoons, foggy mornings and night driving help the region feel alive. Night driving should be atmospheric but not arbitrarily punishing.

## 12.4 Rest and fatigue

Rest should support the fantasy of long-distance trucking. Truck stops, motels, rest areas and sleeper cabs provide natural breaks.

**RECOMMENDED:** fatigue can be enabled as a configurable simulation. In relaxed mode, the player can rest to advance time or access time-sensitive jobs, but they are not forced to sleep constantly. Avoid a strict schedule that interrupts every enjoyable drive.

---

# 13. Lightweight Regional Economy

## 13.1 Design goal

Settlements should have believable economic identities and trade relationships without requiring the player to run a supply-chain strategy game.

The economy exists to create coherent work, regional differences and occasional visible consequences. It is not intended to simulate every household, company balance sheet or commodity market.

## 13.2 Facility model

Each facility can define:

- What it produces.
- What it consumes.
- What it stores.
- What it imports.
- What it exports.
- What trailer / cargo types it can handle.
- Its approximate demand level.
- Which route connections it uses.

Examples:

- A sawmill consumes logs, fuel, spare parts and maintenance goods; produces lumber.
- A paper mill consumes pulp, chemicals, fuel and machinery parts; produces paper products.
- A dairy cooperative receives milk and supplies; produces packaged dairy freight.
- A farm needs feed, equipment and fuel; produces food and agricultural goods.
- A trading town receives mixed freight and redistributes it to stores and smaller communities.

## 13.3 Economy simulation depth

**RECOMMENDED:** Use a lightweight inventory and demand model, not a full market simulation.

A facility can have coarse stock states such as **Surplus**, **Normal**, **Low** and **Critical**. Production and consumption update on a simple time tick. These states influence which contracts appear and how attractive their rewards are.

The player's deliveries can improve a facility's stock and unlock subsequent jobs, but the player should not be required to keep a community alive. The world should not permanently collapse because the player ignored one delivery.

## 13.4 Regional projects

Regional projects are a strong way to make the world respond to the player without adding settlement management.

Examples:

- Deliver road materials and machinery to reopen a short road section.
- Supply a mill with components to restore one production line.
- Deliver refrigeration equipment to a food cooperative.
- Supply a clinic with medicine and generator parts.
- Transport a replacement transformer to a utility site.

Projects should create visible, bounded changes: a road opens, a facility begins producing again, a service becomes available or a town gains new contracts. The player delivers materials; they do not manage the project.

## 13.5 Seasonal demand

Demand should reflect the region:

- Heating supplies and road salt before / during winter.
- Snow-clearing equipment and replacement parts during winter.
- Feed and agricultural inputs around planting and harvest periods.
- Timber and construction freight during suitable working seasons.
- Food and maintenance supplies to isolated communities during poor weather.

Seasonal changes should create variety without making contracts impossible to find.

---

# 14. Roadside Events and Non-Combat Encounters

The game does not need combat to create moments of tension or human connection. Events should arise naturally from trucking, weather, infrastructure and life in the region.

## 14.1 Environmental events

- Fallen tree or branches blocking part of a rural road.
- Flash flooding or a washed-out shoulder.
- Snow accumulation or temporary mountain-pass closure.
- Fog reducing visibility near a river or lake.
- Construction crew operating on a bridge.
- Abandoned vehicle partially obstructing a lane.
- Detour signs directing trucks around a damaged section.
- Farm or logging equipment moving slowly on a rural route.

## 14.2 Human events

- Another trucker stopped with a tire problem.
- A local driver sharing news of a road closure.
- A mechanic offering roadside repair.
- A community work crew asking for a delivery or reporting a route issue.
- A diner owner recognizing a regular customer.
- A stranded traveler asking for a lift or help contacting a town.
- A seasonal market or local event changing traffic around a town.

## 14.3 Event design rules

- Events should be understandable and fair.
- The player should usually have a choice: stop, help, detour or continue.
- Rewards can be money, reputation, route knowledge or a new contact.
- Events should not fire constantly. Quiet driving is a feature.
- No event should secretly be a combat encounter.
- Avoid random failures that invalidate a carefully planned job without warning.

## 14.4 Repeat characters

A small set of recurring NPCs can make the region feel familiar: a mechanic, diner owner, dispatcher, fellow trucker, mill manager and local road supervisor. They can appear in job descriptions, short conversations, radio reports and occasional in-person interactions.

This is not a requirement for hundreds of fully simulated NPCs. A few memorable recurring people are more valuable than a large anonymous dialogue system.

---

# 15. Radio, Audio and Atmosphere

## 15.1 Radio as a worldbuilding system

The truck radio should be a companion during long drives and a subtle way to make the world feel inhabited.

Potential station types:

- Local music station.
- Community radio with notices and town news.
- Regional weather / road information.
- Talk radio with discussions of local events and recovery.
- Quiet public-service broadcasts.

Radio should be optional. Long stretches of engine and road ambience should remain enjoyable.

Use original music, properly licensed music or user-provided / public-domain material. Do not assume commercial tracks can be included without licensing.

## 15.2 Audio priorities

- Distinct engine and transmission behavior.
- Idle, revs, gear changes and engine braking.
- Tire noise on asphalt, gravel, mud, snow and wet roads.
- Air brakes, turn signals, warning sounds and wipers.
- Cab rattles and suspension movement.
- Rain, wind, forest ambience, water and distant wildlife.
- Town ambience, garages, loading yards, diners and roadside stops.

Audio should reinforce truck weight and road texture. Avoid constant random chatter and intrusive event stingers.

## 15.3 Visual atmosphere

- Dense but varied forests, not repetitive walls of identical trees.
- Believable New England vegetation and terrain transitions.
- Distinct town silhouettes, storefronts, barns, mills and utility structures.
- Abandoned infrastructure that tells stories without exposition.
- Functioning communities with warm, practical details.
- Strong weather, seasonal light and roadside atmosphere.
- Authentic American signage and highway furniture.

---

# 16. User Interface and Accessibility

## 16.1 Interface philosophy

The player should be able to understand the job, operate the truck and plan the route without repeatedly opening large menus. Put essential information in the cab display; put detailed information in a quick-info or map screen.

## 16.2 In-drive information

- Route guidance and next turn.
- Destination and remaining distance.
- Estimated arrival.
- Current speed and relevant speed guidance.
- Fuel level and estimated range.
- Critical vehicle warnings.
- Cargo condition, where relevant.
- Rest status, if fatigue simulation is enabled.

Keep the display configurable and avoid excessive HUD clutter.

## 16.3 Stationary / quick information

When parked or paused, provide a clearer overview of:

- Job details and delivery conditions.
- Truck and trailer condition.
- Cargo weight and compatibility.
- Local road rules and restrictions.
- Known route closures and service locations.
- Available repair / roadside service.
- Controls and assistance settings.

## 16.4 Accessibility and simulation settings

Potential options:

- Automatic, simplified manual or full manual transmission.
- Steering and braking assist.
- Brake intensity and stability assistance.
- Simplified or detailed vehicle damage.
- Fatigue simulation on / relaxed / off.
- Assisted trailer coupling.
- Standard or precision delivery parking.
- Cargo damage sensitivity.
- Driving camera and mirror adjustment.
- UI scaling and key remapping.
- Controller and steering-wheel profiles.

Accessibility settings should not shame players or imply that one configuration is the only correct way to play.

---

# 17. Content Targets and Scope

These are planning targets to guide content architecture, not hard production promises. They must be validated against the team's capacity and the quality of the first playable slice.

## 17.1 Prototype scope

- One drivable fictional American semi-truck.
- One trailer type.
- One small test route with highway, town road and rough access road.
- Basic traffic or a small set of road vehicles.
- One cargo type.
- One pickup and one delivery facility.
- Contract acceptance, pickup, driving, delivery and payment.
- Basic navigation, fuel and vehicle condition.

## 17.2 Vertical-slice scope

- One polished starter town based on Millhaven.
- Two or three connected destinations.
- One truck with cab interior and basic customization.
- Two trailer types, ideally dry van and flatbed.
- Three or four cargo families, including at least one regional signature cargo such as lumber.
- A complete contract loop with visible loading / delivery behavior.
- A garage, fuel stop and one roadside service location.
- A meaningful day/night cycle and a small weather set.
- A few civilian vehicles and at least one other trucker encounter.
- One short regional economic chain linking two facilities.

## 17.3 First substantial release target

A credible initial release target might include:

- One continuous North Country region.
- Approximately 6–8 distinct towns / settlements.
- Approximately 20–30 distinct delivery facilities / businesses, many built from reusable archetypes.
- A small but meaningful set of American tractor configurations.
- Four core trailer categories introduced over progression.
- A curated cargo catalog with meaningful visual and handling differences.
- A mix of highway, state route, rural road and selected industrial access routes.
- Day/night, dynamic weather and a strong autumn identity.
- Winter conditions if the weather and road systems are sufficiently mature.
- A lightweight regional economy and a few community delivery projects.

These figures are intentionally modest compared with ATS. Map quality, road flow and facility variety are more important than raw quantity.

---

# 18. Development Strategy and Acceptance Criteria

## 18.1 Development principle

Prove the driving and delivery experience before building the full map, economy, content roster or seasonal simulation.

## 18.2 Milestone 1 — Driving proof

Build a test area with a working truck, cab view, external camera and a simple trailer.

**Acceptance criteria:**

- Truck starts, accelerates, steers, shifts and brakes consistently.
- Vehicle feels heavy and responds to load.
- Trailer follows correctly and has believable articulation.
- Mirrors and camera views are usable.
- Basic collisions and road contact behave reliably.
- Keyboard / mouse and controller control are usable; steering wheel support can be tested later.
- The route is enjoyable to drive even without jobs or economy systems.

## 18.3 Milestone 2 — Complete delivery loop

Add one cargo type, pickup / delivery facilities, a job board, payment and a simple career save state.

**Acceptance criteria:**

- Player can review and accept a job.
- Cargo and trailer requirements are clear.
- Player can collect the trailer and cargo.
- Route guidance leads to the correct destination.
- Delivery can be completed and scored.
- Payment is awarded correctly.
- Player can select another job without restarting the game.

## 18.4 Milestone 3 — Truck ownership and upkeep

Add fuel, wear, repair, basic upgrades and a garage / service location.

**Acceptance criteria:**

- Fuel consumption is predictable and readable.
- Vehicle condition changes through use and impacts.
- The player can refuel and repair.
- Upgrades have understandable trade-offs.
- A breakdown or low-fuel situation has a recovery path.

## 18.5 Milestone 4 — Regional identity

Build a representative New England region with one town, a forest road, an industrial yard and a second settlement.

**Acceptance criteria:**

- Environment reads clearly as Northern New England.
- Road hierarchy and signage are recognizable.
- The route includes a meaningful but fair challenge.
- Delivery locations are distinct.
- Traffic and background activity support the feeling of an inhabited region.

## 18.6 Milestone 5 — World systems

Add a small set of contracts, settlement needs, road events, weather and NPC interactions.

**Acceptance criteria:**

- Contract selection reflects the facilities and cargo in the region.
- A delivery can influence a local stock state or unlock a follow-up job.
- Road events have fair warnings and useful player choices.
- Weather changes driving conditions in readable ways.
- The world does not require constant player intervention to keep functioning.

## 18.7 Milestone 6 — Content expansion and polish

Expand towns, cargo, trailers, trucks, seasons, audio, radio, roadside points of interest and optional on-foot interactions only after the earlier milestones are proven.

---

# 19. Technical and Content Architecture Principles

This is a design-level direction, not an engine-specific implementation spec. The engine and exact technical stack remain open.

## 19.1 Data-driven content

Keep frequently expanded content in data definitions rather than hard-coded one-off logic:

- Cargo definitions.
- Trailer definitions and compatibility.
- Truck configurations and parts.
- Contract templates.
- Facility types and inventories.
- Settlement profiles.
- Road segments, restrictions and condition states.
- Weather profiles and seasonal rules.
- Roadside event templates.

## 19.2 Route graph

Represent the road network as connected segments with attributes for travel time, speed, surface, restrictions, grade, closure state and available services. Route planning should use truck / trailer restrictions rather than shortest distance alone.

## 19.3 Separation of systems

Keep the following responsibilities distinct:

- Vehicle simulation.
- Trailer and cargo behavior.
- Contract generation and job state.
- Route planning and navigation.
- Economy and facility inventories.
- Weather and time.
- Road events and traffic.
- Player progression and reputation.
- UI and interaction.

Avoid a single monolithic manager controlling the entire simulation.

## 19.4 Save-game reliability

Save the player's truck configuration and condition, money, active job, cargo state, discovered locations, reputation, facility / regional project state and relevant world changes. A player must not lose a long delivery because of a routine save or reload.

## 19.5 Performance and content reuse

The map needs forests, traffic, facilities and distant scenery while maintaining stable performance. Use reusable environment kits and facility archetypes, but vary layout, signage, clutter and approach geometry enough to avoid obvious repetition.

Do not build an expensive full NPC simulation if lightweight schedules and event-driven interactions produce the required feeling of life.

---

# 20. Risks and Scope Traps

## 20.1 Becoming SnowRunner instead of a trucking simulator

**Risk:** Too many rough roads, mud, recovery tasks and difficult terrain make normal long-haul driving secondary.

**Guardrail:** Highway and state-route trucking remains dominant. Difficult access roads are occasional specialized challenges.

## 20.2 Becoming a survival game

**Risk:** Fuel, food, sleep, repairs, scavenging and inventory become a constant sequence of chores.

**Guardrail:** Only systems that create meaningful trucking decisions belong. Fatigue is adjustable, fuel is manageable and supplies are simple.

## 20.3 Becoming a logistics tycoon

**Risk:** The player spends more time managing contracts, drivers, depots and stock dashboards than driving.

**Guardrail:** No large fleet or employee-management endgame. The player's truck and reputation remain central.

## 20.4 Oversized map

**Risk:** A huge map creates empty travel time and delays polish.

**Guardrail:** Build a compact, interconnected region with memorable routes and distinctive destinations. Expand only after the core loop is fun.

## 20.5 Economy simulation overreach

**Risk:** A detailed supply-chain model becomes difficult to balance and is not visible enough to justify its cost.

**Guardrail:** Use coarse inventory states and contextual contract generation. The player should notice consequences without managing the whole region.

## 20.6 Seasonal technology overreach

**Risk:** Four fully simulated seasons multiply environment, road and weather content needs.

**Guardrail:** Build weather and road behavior as modular systems. Prototype a small set of conditions, then expand the seasonal art and gameplay content deliberately.

## 20.7 Licensing and asset burden

**Risk:** Real truck brands, radio music and recognizable commercial designs may require licensing, while high-quality vehicle interiors and cargo assets are expensive to create.

**Guardrail:** Prototype with original fictional assets. Make licensing and music rights a separate business decision. Prioritize one excellent truck and reusable cargo systems.

## 20.8 Random frustration

**Risk:** Unannounced road closures, random breakdowns, severe weather or tight deadlines make jobs feel unfair.

**Guardrail:** Communicate risks, provide alternate routes and recovery options, and keep most jobs flexible.

---

# 21. Current Design Decision Register

| Topic | Decision / default | Status |
|---|---|---|
| Genre | Trucking simulator | **LOCKED** |
| Primary reference | American Truck Simulator | **LOCKED** |
| Secondary references | SnowRunner, Star Trucker | **LOCKED** |
| Main activity | Driving trucks and making deliveries | **LOCKED** |
| Player identity | Trucker / owner-operator, not fleet executive | **LOCKED** |
| Combat | None | **LOCKED** |
| Setting | Post-collapse United States | **LOCKED** |
| Society | Fragmented but inhabited, with many settlement types | **LOCKED** |
| Geography | Geographically inspired Northern New England | **LOCKED** |
| Visual identity | Forested, rural, mountainous New England with recognizable American infrastructure | **LOCKED** |
| Tone | Grounded, atmospheric, somewhat melancholic but peaceful and hopeful | **LOCKED DIRECTION** |
| Main challenges | Roads, terrain, weather, vehicle condition, fuel, cargo and navigation | **LOCKED** |
| Primary gameplay ratio | Driving and trucking activities dominate; on-foot activity is secondary | **RECOMMENDED** |
| Collapse timeline | Approximately 10–15 years before the game | **RECOMMENDED** |
| Collapse cause | Cascading infrastructure / economic crisis; exact trigger left ambiguous | **RECOMMENDED** |
| Regional map | Fictional North Country composite inspired by Maine, NH and VT | **RECOMMENDED** |
| Settlement names | Placeholder names in this document | **PROVISIONAL** |
| Player start | Newly independent owner-operator with a worn but roadworthy used truck | **RECOMMENDED** |
| Career structure | Open-ended sandbox with light milestones and optional regional job chains | **RECOMMENDED** |
| On-foot gameplay | Limited interactions at truck stops, garages, yards, diners and selected locations | **RECOMMENDED** |
| Economy | Lightweight facility inventories and contextual contracts | **RECOMMENDED** |
| Currency | Simple dollar-based accounting; local vouchers can be flavor only | **RECOMMENDED** |
| Seasons | Four-season long-term vision; stage implementation | **RECOMMENDED** |
| Truck brands | Original fictional truck for prototype; licensing undecided | **OPEN** |
| Trailer ownership | Not required for prototype; decide during career economy design | **OPEN** |
| Exact map boundaries / scale | To be established through route blockout and driving tests | **OPEN** |
| Exact truck roster | To be established after vehicle prototype | **OPEN** |
| Multiplayer | Not assumed; default concept is single-player | **OPEN** |
| Engine / technical stack | Not decided | **OPEN** |
| Target platforms | Not decided | **OPEN** |

---

# 22. Research References: American Truck Simulator

Research snapshot: **December 18, 2026**. The following sources are used to ground the ATS reference discussion. Features and update details can change; consult current official material when making implementation comparisons.

1. **American Truck Simulator — Steam product page**  
   Official feature summary: driver-for-hire to owner-operator progression, truck configuration, cargo and trailer variety, delivery locations, driving simulation options, seat / mirror adjustment, road rules, route adviser, company growth and input-device support.  
   https://store.steampowered.com/app/270880/american_truck_simulator/

2. **SCS Software — American Truck Simulator 1.62 Update Release (November 3, 2026)**  
   Illustrates ongoing investment in exploration content, interior materials and game radio.  
   https://blog.scssoft.com/2026/11/american-truck-simulator-162-update.html

3. **SCS Software — American Truck Simulator 1.58 Update Release (February 10, 2026)**  
   Includes the Route 66 rework and a driving-academy module focused on double-trailer handling.  
   https://blog.scssoft.com/2026/02/american-truck-simulator-158-update.html

4. **SCS Software — American Truck Simulator 1.54 Update Release (March 27, 2025)**  
   Describes the redesigned data-driven cargo system and improved truck adjustment menu.  
   https://blog.scssoft.com/2025/03/american-truck-simulator-154-update.html

5. **SCS Software — American Truck Simulator 1.60 Update Release (June 16, 2026)**  
   Covers the Game Radio system, improved interior materials, a job-details widget with estimated arrival information and an expanded rest mechanic.  
   https://blog.scssoft.com/2026/06/american-truck-simulator-160-update-release.html

---

# 23. Final Creative Direction

**The Last Haul is a trucking game about keeping the surviving communities of a recognizable New England connected.** It captures the satisfaction of American long-haul trucking while making the roads, weather, infrastructure, local economies and settlements feel different because society has changed.

The player begins with an aging truck and a modest opportunity. They learn the region one route at a time, become familiar with its businesses and people, improve their rig, discover better roads and take on more demanding freight. They may help reopen a mill, restock a remote town or deliver supplies after a storm, but they never become a soldier, savior or settlement manager.

The game should make an ordinary delivery feel worthwhile. A long forest highway, an autumn mountain pass, a quiet roadside stop, a difficult reverse into a mill yard and the relief of a warm diner at the end of a cold drive are the experiences to build around.

**The road is the adventure. The truck is the player's livelihood and companion. The world is recovering. There is no combat.**
