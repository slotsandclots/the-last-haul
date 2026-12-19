# Phase 1 implementation notes

## Decisions

The owner selected Unreal after the pre-production review. This supersedes the Unity recommendation on pages 1 and 5. The design blueprint v0.2 remains the creative reference. Engine version 5.9.0 matches the local installation. Windows is the current test target. Release platforms are still open.

The game starts on the engine Entry map. The game mode creates the driving circuit and tractor when play begins. The empty editor viewport before Play is expected. Materials are checked in. Tools/Materials.py was used once to create them on a blank project. Building the game does not require generating assets.

## Ownership of behavior

- HaulDriver.cpp contains the player input loop, cab and chase cameras, render targets, sound generator and driving tests. Advance runs at 120 updates per simulated second. It tracks the rear axle group, uses a 5.55 m wheelbase and a force model with eight forward gears, hill resistance and speed-dependent steering limits. This is a simplified on-road model, with approximate visual lean and pitch. The engine can idle without making the tractor creep.
- HaulMesh.h defines the shared road profile, geometry batching and paved area. Range.cpp generates the yard, circuit and scenery. Rig.cpp builds the truck. HaulHUD.cpp draws the controls and driving information.
- A selected set of buildings, trees, posts and outer guardrails use simplified collision boundaries. Cones and smaller props are visual. Mirrors update in cab view, up to 30 times per second. The exterior camera has no obstruction avoidance.
- Phase 2 should compare the handling baseline against a coupled trailer on the same loop. The current model has no wheel contact forces, trailer simulation or physical suspension. Prove braking, off-tracking and reversing before choosing a permanent physics solution.

## Local build and checks

Build Unreal.cmd compiles the editor target. Package Unreal.cmd compiles, cooks and archives the Development game under Builds/Windows. Both use the installed engine in the user profile.

Launch the standalone game with -HaulCheck -RenderOffscreen -unattended for the acceleration, stop, reverse, reset, parking brake and full right-lane circuit test. The internal lane-following controller only runs in this test. -HaulKeys -RenderOffscreen -unattended sends simulated keyboard events through the player controller. Both close automatically. Inspect the HAUL_ lines in the log for pass or fail. Physical gamepad operation, sound quality and the subjective handling still need a person.

No external service or remote repository is required for play.

## Packaged Windows verification

The standalone game completed a simulated 2,292.7 m circuit, reached 37.5 mph during the 12-second acceleration check, and passed braking, reverse, steering, reset and parking brake checks. The simulated keyboard sequence passed acceleration, left steering, braking, direction selection, camera switching, parking brake, reset, pause and resume. Cab, bend and pause-screen screenshots were reviewed. There has been no hands-on gamepad or driving-feel test.
