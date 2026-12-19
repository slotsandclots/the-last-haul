# The Last Haul

## 01 / Pre-production assessment and technical roadmap
### Would you drive it back empty?

> Build one stretch of road that makes an empty return trip appealing. If that works, giving the driver a reason to come back with freight will be worth the investment.

#### The experience to protect
An aging American tractor pulls away from a working warehouse. The engine settles as the road follows the river. A closed rest area slips past. Ahead, someone has patched one lane of a bridge. By the time the mill whistle sounds, the driver is checking the right mirror and setting up a wide turn. That small change from quiet cruising to precise work is the heart of this game.

American Truck Simulator sets the rhythm. The collapse changes which roads are maintained, where freight comes from and how welcome a lit workshop feels. Keep rough access brief. Let a familiar cab, a particular engine note and the sight of productive towns carry the sense of ownership and recovery.

#### Production verdict
| Decision | Recommendation |
|---|---|
| Start now | A small Windows driving test is feasible for one beginner with AI assistance. Use Unity 6.7 for the trial. Spend the first effort on weight, steering, braking, trailer movement, sound and sightlines. |
| Prove next | One paid job that survives a restart. Then give the same road a second purpose with return freight and one meaningful route choice. |
| Limit investment | A polished corridor is a credible next goal. Before committing to six to eight towns, 20 to 30 businesses and four trailer types, measure the time it takes to finish two different yards on the same road. |

#### Where the time will go
The biggest technical risk is an unstable trailer. The biggest production risk is how many satisfying miles one person can build and test. AI can help write code and repeat tests. It takes a driver to judge whether a bend feels natural, a mirror is useful or the next town feels worth reaching.

#### How to read this plan
The blueprint v0.2 governs the game. Its locked direction stands. Every new route, number, tool choice and test threshold here is a proposal. The examples use provisional town names. This assessment records no new owner approvals or playtest results.

**Guide**   Design 2   /   Drive tests 3-4   /   Engine 5   /   Freight 6   /   Roadmap 7-8   /   Next build 9

## 02 / Design review
### Where the blueprint needs a ruling

> The creative direction holds together. The largest conflicts concern when something must work and what happens when the player goes off plan.

| Tension in v0.2 | Proposed interpretation and reason |
|---|---|
| Two prototype definitions (§17.1 and §18) | Call milestone 1 the driving proof. Call milestones 1-3 together the complete prototype, adding a few road vehicles before sign-off. This keeps fuel, payment and traffic out of handling tests without losing them. |
| First town or first region (§17.2 and §18) | A second settlement proves regional identity. The larger sample requires Millhaven plus two or three destinations. Try one other town and a separate rural facility before building another town. |
| Owner from day one vs. hired work (§§3, 6, 21) | Start in the player’s worn, dependable tractor. A customer can supply a trailer and a tutorial job. Defer truck loans, rental prices and trailer ownership until an operating cost exists. |
| Visible freight inside a closed van (§8) | Use one pallet group at the dock, show it inside the open doors and close them. Confirm weight on the dashboard. Save exposed loads and tie-downs for a lumber flatbed. |
| Free driving vs. live world (§§7, 13-14) | Keep ordinary work untimed. Leaving the road to explore cannot silently cancel a job. Stock can affect offers, but a town should recover on its own and local work must remain available. |
| Route choice vs. restrictions (§§5, 11, 14) | A bridge limit is a hard routing constraint. Rough pavement is a preference. Check a legal path before offering work and warn before the last safe turn. Protect accepted jobs from forced dead ends. |
| Seasons and walking (§§10, 12, 17-18) | Start in dry autumn daylight. Prove rain and darkness separately. Keep services usable from the cab. Later, try one optional walk-around only if it improves inspection or a stop. |

#### Still open by design
Exact scale, town names, final platform list, future multiplayer, licensed brands, trailer ownership and the truck roster stay open. Use local single-player for the proof. Revisit multiplayer before committing to production if it becomes a real goal, because shared vehicles and saves would change the design.

## 03 / First playable drive
### The Millhaven road test

> Start seated, engine idling, with an enclosed trailer (a dry van) already hitched. One button switches between empty and loaded while parked at the start. No menu stands between the player and the road.

**Route sketch**   Warehouse yard → Town exit → River highway → Mill approach → Riverton yard

#### Build the road around the truck
| Segment | What the driver does and what it reveals |
|---|---|
| 01   Warehouse yard | Pull away, creep beside cones, stop and reverse straight. Set seat height and mirror angles here. Leave room to recover from a bad turn. |
| 02   Town exit | Make a right turn past a curb. The trailer wheels should cut inside the tractor’s line. A wide setup should clear it. A tight setup should teach why. |
| 03   River highway | Hold a lane through a long bend. Leave at least a minute of uninterrupted cruising. A short grade should make a loaded downshift audible and a descent reward early braking. |
| 04   Mill approach | Read a sign, slow before the turn and cross a short gravel apron. A patched seam tests wheel contact. Gravel should change the sound and grip without forcing a rescue. |
| 05   Riverton yard | Stop in a forgiving pull-through bay. Try a separate reverse bay, then turn around and drive the same road home. No payment or parking score yet. |

#### Working dimensions
Try roughly three road miles and five to eight minutes each way, including slow approaches. Keep most of the run paved. Use full-size vehicles, lanes and yards. Compress the distance between landmarks first. Time the trip before deciding any regional map scale or clock speed.

**Build cheaply.** Use simple shapes with correct dimensions, a believable hood and pillars, two live mirrors, readable mph and gear, engine sound under load, road noise and a brake release. A patched bridge, a shuttered stop and a working mill are enough to test the tone.

## 04 / Driving acceptance sheet
### Is the truck ready for freight?

> Run these tests on the same road in a standalone build. An automated pass can catch a broken hitch. Only a driver can tell whether the trip feels worth repeating.

#### Proposed checks for the driving proof
| Test | Pass condition and response if it fails |
|---|---|
| Tractor alone | Start and stop the engine, pull away, shift automatically, hold a grade on the parking brake and reverse gently. If it feels like a car, tune power, gearing and steering before adding trailer mass. |
| Weight comparison | Repeat a 0-30 mph pull, the climb and a 35 mph stop from the same mark three times per load. Log times, gears and stopping distances. Loaded acceleration should be slower and the climb harder. Check trailer brakes work. Investigate runs with over 10% variation at the same load and speed. |
| Trailer control | Make five passes each through the turn, crest, seam and yard. No hitch separation, runaway sway, wheel launch or unexplained drift at rest. Deliberate oversteering may still fold the rig. Reset must recover both halves together. |
| Cab and controls | Complete the route by keyboard and mouse, then gamepad. Check gentle corrections at speed, low-speed full lock, free look and recentering. Back into the practice bay using mirrors. Keep the outside camera available. |
| Smoothness | Compare the same bend with mirrors on and off. Aim for 60 frames per second at 1080p on the development PC. Repeat at a 30 fps cap to expose handling changes. Record stalls, especially when looking sideways. |
| Desire to repeat | Let the owner and, if available, two new drivers drive unaided. Ask where they felt weight, when they lost sight of the trailer and whether they want the return run. Watch what they actually do. |

#### When to stop expanding
If drivers fight the steering, distrust the mirrors or feel bored as soon as the road straightens, repeat the test after changing one thing. Try steering response, cab sound, sightlines or road rhythm in that order as symptoms warrant. A cash reward could conceal every one of these problems.

**Decision to proceed**   The rig passes the mechanical checks, the owner likes an ordinary drive, and someone can explain the difference between the two loads without seeing the label. Record any untested device as unverified.

## 05 / Technical direction
### One project, one road, one rig

> I recommend Unity 6.7 with C# and the Universal Render Pipeline for the Windows proof. The installed editor and Windows build support make this a low-friction starting point. Confirm it with a launchable build before investing in assets.

#### Why this engine
Unity lets agents work mainly in small, readable scripts and run checks without hand-editing large scenes. Its built-in wheels, adjustable joints and camera outputs give us parts to test [1-5]. Unreal Engine 5 with Chaos Vehicles is a credible alternative [6]. It still needs a tuned semi, trailer and mirrors. I see little benefit in maintaining two trials unless the handling test exposes a specific blocker.

#### Who controls what
| Part | Smallest useful implementation |
|---|---|
| Driver and cab | Unity Input System maps devices to the same controls. Smooth key presses and ease steering at speed. Cab gauges, sound and cameras read actual truck behavior. Two mirror cameras draw onto small textures. Keep the trailer visible and exclude other mirrors. |
| Tractor and trailer | Simulate two physical bodies. Connect them at the fifth wheel, the hitch over the rear axles. Lock sliding, allow turning and pitch over crests, limit roll. Apply drive to tractor axles and brakes to both vehicles. Use a fixed physics step. |
| Tires and load | Start with WheelColliders. Each samples the ground along one line [2], so small sharp steps can make wheels jump. Use smooth driving surfaces beneath visible cracks. Set grip by surface. Add cargo mass and its balance point to the trailer once, while stopped. |
| Road and guidance | Start with one scene and signed turns. Use simple road curves for construction. When a fork exists, connect named junctions with road records carrying distance, grade, limits and surface. Guidance and job checks must use the same records. |
| Jobs and saves | Add one job controller and a separate local save file for the first delivery. Keep truck, trailer, cargo and facility definitions in reusable Unity data assets. Keep changing values in the save. Screens show results and request actions. Only job logic pays. |

#### If the rig is unstable
Check scale, wheel positions, mass balance, hitch pivots and road seams on a flat test strip. If problems persist after a focused tuning pass, compare a specialist vehicle package on the same tests before considering custom physics or an engine change. Keep the first stable build available throughout.

## 06 / First paid delivery
### One job, one payment, a way home

> Deliver crated replacement parts from the Millhaven warehouse to Riverton’s paper mill. The destination needs the load, the van can carry it and the same mill can later supply paper for a return trip.

#### The complete contract
| Stage | Player experience and rule |
|---|---|
| Available | Review origin, destination, cargo, weight, required van, estimated trip and fixed dollar reward while parked. Choose free drive or accept one job. Skip deadlines and deductions. |
| Accepted | Approach the supplied trailer, align slowly and confirm assisted coupling while stopped. Explain a failed connection. Loading requires the assigned trailer in the pickup bay. |
| Loaded | Show the pallet group, close the doors and apply its mass. Display the next turn, remaining distance and destination. Let the player miss a turn, turn around and continue. |
| At the mill | Check the trailer is inside the correct bay and stopped. Confirm unload. A pull-through earns full base pay. A marked reverse bay can earn a small optional bonus. Passing the gate earns nothing. |
| Paid and ready | Remove the payload, credit the job once, record completion and show a receipt. Leave the supplied van. Offer the same contract again with a clearly marked empty return to pickup. Add a paid backhaul at the next content step. |

#### Save the promise made to the player
Give every accepted job a unique number. Write the job stage, cargo, assigned equipment, money, settled job number and last safe location together. Save to a new file, check it, then replace the previous save and keep a backup. Restore a stationary rig at a clear, marked spot with the right load. Disclose any lost road distance.

Use checkpoints at acceptance, loading, an en-route pull-off and payment. Before longer jobs, support a safe roadside resume that preserves progress. Test closing the game before and after each change, pressing unload twice, loading a damaged save and completing a second job in the same session.

**Recovery rule**   Returning a stuck rig to a safe spot keeps the job and cargo. Canceling a job returns the supplied equipment and clears its load without pay. Neither action should duplicate money or leave an invisible trailer blocking the bay.

## 07 / Proposed roadmap
### Build in playable steps

> Plan around short builds that can be driven and rejected. The estimates below are rough effort allowances for one beginner working with AI agents, including playtests and fixes. They are not measured production rates.

| Step and effort | Deliverable and condition for moving on |
|---|---|
| A   First drive / 1-2 weeks | Save a clean starting version. Open a Windows build directly in the cab. Drive a plain tractor on a strip with cones, a grade and a brake marker. Check reset, steering and brakes outside the editor. |
| B   Driving proof / 3-6 more weeks | Hitch the van, then add load, mirrors, basic audio and the road on p. 3. Pass p. 4. This closes §18 milestone 1. Stop and fix handling if the return drive feels like a chore. |
| C   Paid freight / 2-4 more weeks | Build the single contract on p. 6. Complete it twice without restarting and once across a reload. Money and load must always agree. This closes milestone 2. |
| D   Complete prototype / 2-4 more weeks | Add fuel, simple wear, service, one upgrade with a cost, recovery and a few parked or scripted road vehicles. Complete the job after a mistake and afford another trip. Covers milestone 3 and §17.1. |
| E   Two routes / re-estimate after D | Add a second route, a return load, distinct approaches, light moving traffic and one finished stretch of autumn forest. Time the work per road mile and facility. Prove both routes are useful. This is milestone 4. |
| F   Polished sample / months of work | Build toward §17.2 in steps on p. 8. One delivery changes the next offer. Test night and rain. Only expand once the trip, the service stop and the return load hold up together. Covers milestone 5. |

#### What these ranges buy
At roughly 12-15 focused hours per week, allow **4-8 weeks to judge the drive** and **8-16 weeks for the complete prototype** if each earlier test passes. These ranges assume placeholder art, one PC, existing tools and no custom vehicle solver. If the hitch needs a redesign, add time for that separately. Revise after the first two builds.

**Release planning**   Milestone 6 has no fixed date. Measure a second repeatable yard and road segment before estimating a region. Count testing, signs, lighting, sounds, performance fixes and return approaches in that measure.

## 08 / Scope and feasibility
### Grow one corridor in layers

> The strongest early expansion is a reason to use a familiar road differently. Deliver parts to the mill, then carry boxed paper home. The player sees an industry working without ever managing it.

#### Where to spend effort
| System and risk | Small version first, then the test for more |
|---|---|
| Ownership / moderate | Track fuel by use and wear by distance or significant impacts. One service point and one engine upgrade let the driver weigh better climbing against fuel use. Compare income after normal costs. Test empty tank, zero cash and a damaged tractor together. Guarantee basic recovery and local work. |
| Roads / high | Offer a longer, easier valley road and a shorter, steeper state route. Compare empty and loaded trip times. Check total rig weight, height and length before routing. Drive both directions with the longest supported rig. Reject layouts with no legal exit. |
| Scenery and traffic / high | Finish one river bend and a mill gate. Try a few cars following lanes with simple stop and yield rules. Test a slow reversing truck at the gate. Reduce traffic density if queues block the job. Measure forest and mirror cost together on a less powerful PC before setting requirements. |
| Freight variety / moderate | Add a rural lumber yard, a flatbed and lumber after the van works. Parts, paper and lumber give three cargo families. Match equipment, capacity, space and receiving site. Test one incompatible job. Add a logging trailer or refrigeration only with distinct work. |
| Economy / moderate | Let the parts delivery unlock paper shipments. Add simple stock bands only when more than one supplier competes for attention. Start with one reliability score if repeat business needs it. Keep one ordinary job available even after mistakes. |
| Time and weather / high | Compare the same bend dry and wet. Rain needs wipers, visible wet pavement and predictable braking. Test dusk, headlights, sign visibility and mirror readability before cycling time. Delay ice, snow accumulation and seasonal road closures. |

#### What completes the polished sample
Aim for Millhaven, the mill town and lumber yard, one personalized cab, two trailers, three cargo families, visible loading, a garage, fuel and roadside service. Add one encounter with a fellow trucker, one clearly signed optional detour and the mill chain. Verify that declining optional work never blocks ordinary freight. Stage these additions across builds.

## 09 / Production controls
### Keep the next build small

> The proposed first assignment is a Windows build that opens in the cab of a fictional conventional tractor. Drive, brake, reverse, look around and reset on a test strip. Deliver a launch shortcut, a one-page control guide and a short record of what was actually tested.

#### How to work with AI coding agents
- **One change at a time.** Name the driving problem, the smallest change and the road test that will prove it. Keep each working build. Record changes in Git and pin the engine and package versions. Avoid engine upgrades during handling comparisons.
- **Keep the evidence.** For each build record input device, load, route, results and known faults. Automate repeated checks for braking, trailer attachment, valid jobs and payment. Have a person judge steering effort, comfort, sound and pacing.
- **Protect the budget.** Keep a list of asset sources and permissions. Prioritize cab proportions, engine recordings and road kits once driving works. Track hours for a finished mile, a yard and a load. Reuse the kit in a second location before assuming savings.
- **Control expansion.** Add a third destination only if it creates different work. If content costs outrun capacity, shorten the region and keep both routes, a return load, usable mirrors and reliable saves. Revisit the §17.3 counts after measuring this smaller game.

#### What stays out of the first prototype
Prove one physical wheel and pedal set before promising broad wheel support or force feedback. Leave detailed transmissions, brake heat, optional fatigue and deep wear for longer routes. Keep walking, radio programming, seasonal freight, winter, the coastline and additional trucks outside the prototype. Exclude combat, survival chores, fleets and settlement administration throughout.

#### When to increase technical complexity
Keep the test route in one level. If the second route causes memory problems or visible pauses, measure the cause before loading scenery in sections. Try a distant test yard early to check for shaking at the edge of the planned map. Keep job and road records available even when the scenery is unloaded.

#### Basis and technical references
**Design authority**   The Last Haul, Game Design Blueprint v0.2, §§0-23 including the decision register. This assessment interprets the brief. It does not revise the register. The engine sources below establish available tools. Handling, performance, effort and driver enjoyment remain unverified.

[1] [Unity 6000.7.0f1 release](https://unity.com/releases/editor/whats-new/6000.7.0f1)   /   [2] [Wheel contact and road steps](https://docs.unity3d.com/6000.7/Documentation/Manual/wheel-colliders-introduction.html)  
[3] [Configurable Joint limits](https://docs.unity.com/en-us/engine/6000.7/manual/physics-section/physics-overview/joints-section/create-configurable-joint/class-configurable-joint)   /   [4] [Camera output in URP](https://docs.unity.com/en-us/engine/6000.7/manual/cameras/urp/multiple/rendering-to-a-render-texture)  
[5] [Unity Input System](https://docs.unity3d.com/6000.7/Documentation/Manual/com.unity.inputsystem.html)   /   [6] [Epic Games, Chaos Vehicles](https://dev.epicgames.com/documentation/en-us/unreal-engine/chaos-vehicles)  

