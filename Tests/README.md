# Rules checks

These checks run The Last Haul's game rules without Unreal, in well under a minute.
GitHub runs them on every push (see `.github/workflows/rules-checks.yml`), so a change
that breaks pay, the freight board, upkeep prices or save files shows up as a red X on
the commit instead of being found later in a packaged build.

A red X does not block anything by itself; it is a warning. To see what failed, open the
repository's Actions tab, open the run with the red X, and look for the lines marked
`FAILED`. Each one names the check and says what it expected and what it got.

They do not replace the in-game run (`LastHaul.exe -HaulCheck -RenderOffscreen -unattended`).
That is still the only test of driving, the trailer, traffic, weather, lighting and the
world layout. See "What is not covered" below.

## What is checked

Everything in `Source/LastHaul/HaulCareer.h/.cpp`, which is where the career rules live:

| File | What it checks |
|---|---|
| `freight_tests.cpp` | The four contracts and their documented pay and weights, the `US 2 only` flag against the VT 14 bridge limit, accept / load / deliver and every refusal (rolling, no trailer, wrong yard, outside the bay), reverse bay bonus, damage deductions and their cap, no contract ever paid twice, contract numbers never reused, stock bands and urgency / return haul pay, Reliability and the loyalty discount, Hank's roadside assist. |
| `upkeep_tests.cpp` | Diesel burn and wear limits, the range estimate, impact damage, refuel and repair prices (full, partial, discounted, minimum charge), the quoted price always equals the price charged, upgrades (price, effect, no double purchase), roadside recovery (fee cap, free when broke, job kept). |
| `save_tests.cpp` | Every field survives save and load, the previous save is kept as `.bak`, a damaged / cut-off / missing save falls back to the backup, a damaged file is never copied over a good backup, a failed write leaves the old save untouched, a failed swap falls back to the backup, a failed backup copy does not stop the save, out-of-range and nonsense values are cleaned up on load, a paid contract is never restored, an older version 1 save still loads. |
| `soak_tests.cpp` | Eight long random games (48,000 steps in all, fixed seeds) that check after every step that cash, fuel, wear, Reliability, stock bands and the freight board are still valid and that pay always matches the receipt. Along the way they save and reload mid-game and check nothing changed, and every 97 steps they check the player could still call recovery and get paid for a haul. |

Numbers pinned in the checks (pay, prices, bonuses, weights) come from the project
`README.md` and the specs in `Documentation/`. If the design changes on purpose, a check
will fail: update the number in the check and in the documents together.

Two numbers are copied from `HaulDriver.cpp`, which these checks cannot compile: the empty
rig's weight and the VT 14 bridge limit. They live at the top of the helpers in
`harness.h`. Change them there if they change in the game.

## Running them

On GitHub: nothing to do. Every push to any branch runs them; the result shows next to
the commit and on pull requests. Once this is on `master` they can also be started by
hand from the Actions tab. Each run uses about a minute of the repository's GitHub
Actions time.

On a computer with a C++ compiler and bash (Linux, macOS, or WSL on Windows):

```
bash Tests/run.sh            # everything
bash Tests/run.sh Saves      # only checks whose name contains "Saves"
```

Nothing is written into the project. The build and the pretend save files used by the
checks go to one temporary folder that is removed afterwards, even if a check crashes.
A player's `Saved/CareerSave.json` is never touched.

## How it works

`HaulCareer.cpp` uses a handful of Unreal types (strings, arrays, JSON, file helpers) but
no actors or rendering. `Tests/engine_stub/` is a small stand-in for exactly those types,
so the real, unmodified `HaulCareer.cpp` compiles with an ordinary C++ compiler. The
checks then call the same functions the game calls.

`Tests/` sits outside `Source/`, so Unreal's build and packaging never see it.

If `HaulCareer.cpp` starts using an Unreal feature the stand-in does not have, the checks
will fail to compile with a "no member named ..." or "file not found" error. Add the
missing piece to `Tests/engine_stub/` (keep it small and simple).

## What is not covered

- Anything in `HaulDriver`, `HaulHUD`, `Rig`, `Trailer`, `Traffic` or `Range`: driving
  physics, braking distances, the trailer, traffic, weather and headlights, bay and road
  geometry, what the screens show. Those need the engine and stay in `-HaulCheck`.
- Whether the game compiles in Unreal. These checks compile `HaulCareer.cpp` only, with
  a different compiler.
- Unreal's own behaviour. The stand-in is not Unreal, and it was written from knowledge
  of Unreal rather than tested against it. Known or likely differences:
  - Reading JSON. The stand-in's reader is strict, its values are strictly typed (a
    number is never read out of a text field, `1` is not `true`), and field names must
    match exactly. Unreal is more forgiving on all three, and ignores upper/lower case
    in field names.
  - Whole numbers. For a field read as a whole number, Unreal is believed to cut off
    anything after the digits (`100.9` reads as 100, `1e3` as 1) and to accept numbers
    that are too big; the stand-in rounds, understands `1e3`, and refuses numbers that
    do not fit. Saves the game writes itself are not affected; hand-edited ones can be.
  - Writing. The stand-in lays out the save file its own way, so the file is not
    byte-for-byte what the game writes. The checks rely only on a save loading back to
    the same career.
  - Files. The stand-in's "move" deletes the destination first and then renames, which
    is how Unreal's file manager is believed to work. Its pretend failures are a guess
    at the worst case (a failed write or copy leaves a damaged file, a failed move leaves
    none).
    Real disks can fail in other ways.
  - Text is plain 8-bit characters, and text comparison ignores case only for A to Z.
  - Reading past the end of an array stops the checks with an error here; in a shipped
    game it would be a crash or worse.
- The older version 1 save used in `save_tests.cpp` was written by hand from the
  Milestone 2-3 save description, not taken from an old build.

## Adding a check

Add a block to the matching file:

```cpp
HAUL_TEST(Freight, ShortNameSayingWhatMustBeTrue)
{
    FCareerState Career = NewCareer();
    REQUIRE(Deliver(Career, PartsSlot));
    CHECK_EQ(Career.Cash, 850 + 510);
}
```

`CHECK...` records a failure and carries on, `REQUIRE` stops that one check. A new file
also needs a line in `Tests/run.sh`.
