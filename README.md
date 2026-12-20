# The Last Haul

**Milestones 2 & 3 | Paid Freight, Fuel, Garage & Traffic (Millhaven – Riverton corridor) | Windows | Unreal Engine 5.9**

Double-click **Play The Last Haul** in this folder. The same game is in **Builds / Windows / LastHaul.exe**. Leave that file together with its neighboring folders. The game opens in the cab of your worn conventional tractor, idling in Drive with a 48-ft enclosed dry van hitched behind you (or restores your last saved checkpoint automatically). Press **Esc** to see the controls or pause the drive; press **Q** while paused to quit.

## First paid haul

1. **Open the Freight Board (`J`)**: While stopped anywhere, press **J** (or **View / Back** on a gamepad) to open the Dispatch & Garage screen. Review the three untimed regional contracts from **Millhaven Freight Co-op** to **Riverton Paper Mill**:
   - **[1] Crated Replacement Parts** (`38,000 lb` / `71,000 lb` gross) — `$450` base + `$150` reverse bay bonus
   - **[2] Heavy Mill Valve & Bearing Kits** (`47,400 lb` / `80,400 lb` gross) — `$540` base + `$160` reverse bay bonus
   - **[3] Shop Tools & Electrical Spares** (`26,000 lb` / `59,000 lb` gross) — `$380` base + `$120` reverse bay bonus
   Press **1**, **2**, or **3** to accept a contract, then press **J** or **Esc** to return to the cab.
2. **Load at the Millhaven Loading Bay (`E`)**: Follow the top-left Route Adviser across the Millhaven yard to the painted **Loading Bay** in front of the Freight Co-op warehouse. Stop with your dry van coupled and press **E**. The rear doors swing open as the freight is loaded, gross weight increases on the lower-right readout, and your career auto-saves.
3. **Haul to Riverton Paper Mill**: Ease around the right-turn exit curb watching the dry van track in both side mirrors (**M** switches mirror zoom). Climb the 6% grade, hold the right lane as oncoming Northern New England traffic passes in the opposing lane, brake early for the east bend, cross the patched **Riverton Bridge** (auto-saving an en-route checkpoint), and turn left across the gravel apron into the **Riverton Paper Mill** yard.
4. **Deliver at Pull-Through or Reverse Bay (`E`)**:
   - Pull through the marked **Pull-Through Bay** and press **E** while stopped for full base pay.
   - Or switch to Reverse (**V**), watch your mirrors and the lower-right trailer articulation readout, back the dry van cleanly into the **Reverse Bay**, and press **E** for an extra `+$120–$160` skill bonus.
   - A settlement receipt appears in the top-right corner, your cash updates, and fresh contracts are immediately available—no restart needed.
5. **Refuel, Repair & Upgrade at Millhaven Diesel & Service**: Drive back to Millhaven and pull under the illuminated **Millhaven Diesel & Service** canopy. Stop and press **E** (or **J**, then **Tab** to switch to **2. Diesel & Garage**):
   - **[1] Refuel Diesel** (`$1.45/L`, partial fill supported if low on cash)
   - **[2] Repair Truck** (restores lost torque and braking power; partial repair supported)
   - **[3] Turbocharger (`$650`)** — `+20%` climb torque with `+12%` fuel burn
   - **[4] Heavy Air Brakes (`$550`)** — `+18%` stopping power
   - **[5] Auxiliary Fuel Tanks (`$500`)** — `675 L` tank capacity (`+50%` range)
6. **Saving, Recovery & Free Drive**:
   - Your career (`Cash`, active contract, cargo, fuel, wear, upgrades, and safe checkpoint pose) saves atomically to `Saved/CareerSave.json` (with automatic `.bak` recovery) whenever you accept, load, cross Riverton Bridge, deliver, buy service/upgrades, or recover.
   - Run out of diesel or get wedged? Press **B** (from the cab or the Freight Board) for **Roadside Recovery**—tows tractor and trailer cleanly to your last safe checkpoint with emergency diesel (`$120` max, **free if broke**) while keeping your active contract and cargo intact.
   - Prefer free-drive handling tests? With no contract active (`FREE DRIVE`), **L** toggles empty/loaded cargo anywhere while stopped and **T** hitches/unhitches the trailer.

## Controls

| Action | Keyboard and mouse | Xbox-style gamepad |
|---|---|---|
| Apply power or brake | W or S, also up or down arrows | Right or left trigger |
| Steer | A or D, also left or right arrows | Left stick |
| Change direction when stopped | V | B |
| Parking brake | Space | A |
| Freight Board / Garage (stopped) | J | View / Back |
| Switch Freight / Garage tab | Tab (while board is open) | |
| Select contract / service / upgrade | 1 – 5 (while board is open) | |
| Cancel active contract | X (on Freight Board tab) | |
| Load, unload, or open service at bay | E (stopped inside bay) | |
| Roadside recovery (tow + diesel) | B | |
| Toggle empty / loaded van (free drive) | L (stopped) | D-Pad Up |
| Hitch / unhitch trailer (stopped) | T | D-Pad Down |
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

Does accepting a load, pulling into the Millhaven dock, hauling an 80,400 lb heavy valve kit up the 6% grade past oncoming traffic, backing into the Riverton reverse bay for the bonus, and stopping under the Millhaven canopy for diesel or a turbocharger feel grounded and genuinely rewarding? Are the cab needles (`FUEL`, `COND`, `AIR`), Route Adviser, bay prompts, and Freight Board clear without cluttering your view of the road and mirrors?

This build completes the Milestone 2 & 3 playable prototype on the Millhaven–Riverton corridor (`UE 5.9`). All tractor, trailer, facility, traffic, and landscape geometry is original procedural prototype art and engine/road audio is synthesized.
