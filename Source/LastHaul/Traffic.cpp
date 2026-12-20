#include "HaulDriver.h"
#include "HaulMesh.h"
#include "Engine/World.h"

using namespace Haul;

namespace
{
constexpr double InnerRadius = Haul::Radius - 204.0;
constexpr double StraightLen = Haul::Last - Haul::First;
constexpr double InnerCircuitLen = 2.0 * StraightLen + 2.0 * PI * InnerRadius;
constexpr double CruiseSpeeds[4] = {12.4, 13.4, 11.4, 10.6}; // 10.6-13.4 m/s (~24-30 mph)

double WrapS(double s)
{
    double wrapped = fmod(s, InnerCircuitLen);
    if (wrapped < 0.0) wrapped += InnerCircuitLen;
    return wrapped;
}

// Evaluates position (XY) and unit forward direction along the opposing inner lane.
// North straight runs westbound (-X at Y=-204), west bend curves south, south straight
// runs eastbound (+X at Y=-13796 across the river bridge), east bend returns north.
void SampleInnerLane(double s, FVector& OutPos, FVector& OutFwd)
{
    const double u = WrapS(s);
    const double arcLen = PI * InnerRadius;
    if (u < StraightLen)
    {
        OutPos = V(Haul::Last - u, -Haul::Radius + InnerRadius, 0.0);
        OutFwd = V(-1.0, 0.0, 0.0);
    }
    else if (u < StraightLen + arcLen)
    {
        const double a = (u - StraightLen) / InnerRadius;
        OutPos = V(Haul::First - sin(a) * InnerRadius, -Haul::Radius + cos(a) * InnerRadius, 0.0);
        OutFwd = V(-cos(a), -sin(a), 0.0);
    }
    else if (u < 2.0 * StraightLen + arcLen)
    {
        const double d = u - (StraightLen + arcLen);
        OutPos = V(Haul::First + d, -Haul::Radius - InnerRadius, 0.0);
        OutFwd = V(1.0, 0.0, 0.0);
    }
    else
    {
        const double a = (u - (2.0 * StraightLen + arcLen)) / InnerRadius;
        OutPos = V(Haul::Last + sin(a) * InnerRadius, -Haul::Radius - cos(a) * InnerRadius, 0.0);
        OutFwd = V(cos(a), sin(a), 0.0);
    }
}

void AddWheel(FBatch& b, double x, double ySide, double radius, double width, uint32 rimCol, bool dual = false)
{
    constexpr uint32 rubber = 0x15181a, tread = 0x222528, hub = 0x2b3033;
    const double sign = ySide < 0.0 ? -1.0 : 1.0;
    const int count = dual ? 2 : 1;
    for (int k = 0; k < count; k++)
    {
        const double cy = ySide - sign * k * (width + 3.0);
        b.Round({x, cy - width * 0.5, radius}, {x, cy + width * 0.5, radius}, radius, rubber, 22);
        b.Round({x, cy - width * 0.38, radius}, {x, cy + width * 0.38, radius}, radius + 0.35, tread, 22);
    }
    const double outFace = ySide + sign * (width * 0.5 + 0.4);
    b.Round({x, ySide + sign * width * 0.45, radius}, {x, outFace + sign * 1.4, radius}, radius * 0.56, rimCol, 18);
    b.Round({x, outFace + sign * 1.4, radius}, {x, outFace + sign * 2.4, radius}, radius * 0.24, hub, 14);
}

// 1. Forest-green weathered 1990s New England pickup truck with toolbox & stacked timber in bed.
void BuildPickup(FBatch& b, FBatch& l)
{
    constexpr uint32 paint = 0x2d4a36, rocker = 0x3b352c, chrome = 0xa7b0b2;
    constexpr uint32 glass = 0x24333b, dark = 0x1e2225, bedDark = 0x25282a;
    constexpr uint32 timberA = 0xa8814d, timberB = 0x8f6b3e, strap = 0x202326;
    constexpr uint32 headLamp = 0xfff0c8, amber = 0xff9b28, tailRed = 0xdc281c;

    // Frame, rocker trim, front & rear chrome bumpers.
    b.Box({0, 0, 56}, {460, 140, 22}, dark);
    b.Box({0, 0, 74}, {496, 192, 22}, rocker);
    b.Box({255, 0, 66}, {18, 198, 22}, chrome);
    b.Box({-256, 0, 68}, {18, 196, 22}, chrome);
    b.Box({-256, 0, 68}, {20, 68, 10}, dark); // rear bumper step recess

    // Square-body hood, grille, and front fenders.
    b.Box({168, 0, 104}, {162, 192, 42}, paint);
    b.Box({250, 0, 104}, {6, 150, 32}, chrome);
    b.Box({252, 0, 104}, {5, 136, 24}, dark);
    for (int bar = -1; bar <= 1; bar++)
        b.Box({254, 0, 104 + bar * 7.0}, {3, 134, 2.5}, chrome);

    // Regular cab with sloped windshield, glass, roof, and side mirrors.
    b.Box({34, 0, 104}, {114, 192, 42}, paint);
    b.Box({28, 0, 151}, {108, 178, 54}, paint);
    b.Box({24, 0, 178}, {102, 172, 6}, paint);
    b.Box({82, 0, 151}, {10, 160, 44}, glass, FRotator(18, 0, 0));
    b.Box({-25, 0, 151}, {4, 154, 38}, glass);
    for (int side : {-1, 1})
    {
        b.Box({34, side * 90.0, 150}, {84, 4, 40}, glass);
        b.Box({76, side * 104.0, 134}, {6, 16, 20}, chrome);
        b.Round({76, side * 94.0, 134}, {76, side * 102.0, 134}, 1.8, dark, 8);
        // Subtle body trim molding.
        b.Box({10, side * 97.0, 96}, {468, 2.5, 4.5}, chrome);
    }

    // Open pickup bed walls, floor, tailgate, diamond-plate toolbox & pine timber load.
    b.Box({-136, 0, 84}, {228, 174, 8}, bedDark);
    b.Box({-246, 0, 104}, {10, 190, 42}, paint);
    for (int side : {-1, 1})
        b.Box({-136, side * 90.0, 104}, {228, 12, 42}, paint);
    // Cross-bed aluminum contractor toolbox behind cab.
    b.Box({-48, 0, 122}, {44, 180, 34}, chrome);
    b.Box({-48, 0, 140}, {46, 184, 5}, 0xbac2c4);
    // Stacked timber boards resting in bed.
    b.Box({-152, -32, 102}, {176, 36, 24}, timberA);
    b.Box({-156, 14, 104}, {182, 34, 28}, timberB);
    b.Box({-148, -10, 124}, {168, 42, 18}, timberA, FRotator(2.5, 0, 0));
    for (double sx : {-196., -108.})
        b.Box({sx, -10, 114}, {4, 106, 40}, strap);

    // Wheels (radius 37 cm).
    for (double wx : {160., -155.})
        for (int side : {-1, 1})
            AddWheel(b, wx, side * 88.0, 37.0, 24.0, 0x838b8e, false);

    // Warm headlights, amber corners, and red taillights.
    for (int side : {-1, 1})
    {
        l.Box({254, side * 74.0, 106}, {4, 26, 15}, headLamp);
        l.Box({253, side * 89.0, 104}, {4, 8, 15}, amber);
        l.Box({-252, side * 85.0, 106}, {4, 13, 28}, tailRed);
    }
    l.Box({-28, 0, 176}, {3, 26, 5}, tailRed);
}

// 2. Faded slate-blue American 1990s station wagon with woodgrain molding & roof rack.
void BuildWagon(FBatch& b, FBatch& l)
{
    constexpr uint32 paint = 0x4c6273, woodTrim = 0x7a5134, trimChrome = 0xa2abad;
    constexpr uint32 bumper = 0x262a2d, glass = 0x24323b, dark = 0x1c2023;
    constexpr uint32 headLamp = 0xfff0c8, amber = 0xff9b28, tailRed = 0xdc281c;

    // Lower body, bumpers, and front hood/grille.
    b.Box({0, 0, 62}, {468, 180, 42}, paint);
    b.Box({241, 0, 52}, {16, 184, 20}, bumper);
    b.Box({-241, 0, 54}, {16, 184, 20}, bumper);
    b.Box({158, 0, 88}, {152, 178, 22}, paint, FRotator(-3.0, 0, 0));
    b.Box({236, 0, 80}, {6, 114, 18}, dark);
    b.Box({238, 0, 80}, {4, 110, 3}, trimChrome);

    // Long wagon greenhouse, raked windshield, side & rear windows, and roof luggage rack.
    b.Box({-60, 0, 121}, {284, 160, 46}, paint);
    b.Box({-64, 0, 145}, {272, 154, 6}, paint);
    b.Box({84, 0, 120}, {10, 148, 42}, glass, FRotator(28, 0, 0));
    b.Box({-204, 0, 120}, {8, 146, 38}, glass, FRotator(-16, 0, 0));
    for (int side : {-1, 1})
    {
        // Woodgrain body trim band & side mirror.
        b.Box({-4, side * 91.2, 68}, {420, 2.2, 16}, woodTrim);
        b.Box({-4, side * 91.8, 77}, {422, 2.4, 2.2}, trimChrome);
        b.Box({56, side * 98.0, 108}, {10, 14, 10}, bumper);
        // Side glass panes (front door, rear door, cargo quarter).
        b.Box({24, side * 80.6, 121}, {78, 3.0, 34}, glass);
        b.Box({-62, side * 80.6, 121}, {74, 3.0, 34}, glass);
        b.Box({-148, side * 80.6, 121}, {78, 3.0, 34}, glass);
        // Roof rack rails.
        b.Round({-180, side * 56.0, 152}, {44, side * 56.0, 152}, 2.0, dark, 8);
        for (double rx : {-172., -68., 36.})
            b.Box({rx, side * 56.0, 149}, {8, 4, 7}, dark);
    }
    for (double rx : {-145., -20.})
        b.Box({rx, 0, 152.5}, {5, 112, 2.5}, dark);

    // Wheels (radius 32 cm).
    for (double wx : {145., -142.})
        for (int side : {-1, 1})
            AddWheel(b, wx, side * 84.0, 32.0, 22.0, 0x8f969a, false);

    // Headlights & wide rear wagon taillights.
    for (int side : {-1, 1})
    {
        l.Box({236, side * 66.0, 81}, {4, 26, 13}, headLamp);
        l.Box({235, side * 83.0, 81}, {4, 8, 13}, amber);
        l.Box({-236, side * 72.0, 82}, {4, 32, 15}, tailRed);
    }
    l.Box({-237, 0, 72}, {3, 18, 4}, headLamp);
}

// 3. Cream-and-rust regional local delivery box truck.
void BuildBoxTruck(FBatch& b, FBatch& l)
{
    constexpr uint32 cream = 0xe4dcc8, rust = 0x8b3e28, alum = 0xa4acb0;
    constexpr uint32 frame = 0x222629, glass = 0x25333c, rubber = 0x15181a;
    constexpr uint32 headLamp = 0xfff0c8, amber = 0xff9b28, tailRed = 0xdc281c;

    // Steel ladder frame, bumpers, step, and rear mudflaps.
    for (int side : {-1, 1})
    {
        b.Box({-20, side * 42.0, 68}, {610, 10, 22}, frame);
        b.Box({-242, side * 88.0, 48}, {4, 48, 62}, rubber);
    }
    b.Box({322, 0, 66}, {16, 206, 26}, alum);
    b.Box({-322, 0, 74}, {14, 218, 18}, frame);
    b.Box({-325, 0, 56}, {10, 180, 10}, alum);

    // Short-nose delivery cab (cream upper, rust lower band).
    b.Box({210, 0, 118}, {182, 194, 58}, rust);
    b.Box({268, 0, 146}, {88, 174, 36}, cream, FRotator(-7.0, 0, 0));
    b.Box({174, 0, 186}, {108, 190, 78}, cream);
    b.Box({174, 0, 226}, {102, 184, 8}, cream);
    b.Box({312, 0, 128}, {6, 134, 44}, alum);
    b.Box({314, 0, 128}, {4, 120, 34}, frame);
    for (int bar = -2; bar <= 2; bar++)
        b.Box({316, 0, 128 + bar * 7.0}, {3, 118, 2.4}, alum);
    b.Box({228, 0, 188}, {8, 172, 52}, glass, FRotator(14, 0, 0));
    for (int side : {-1, 1})
    {
        b.Box({176, side * 96.0, 188}, {72, 4, 46}, glass);
        b.Box({218, side * 116.0, 178}, {6, 16, 36}, frame);
        b.Round({216, side * 96.0, 194}, {216, side * 116.0, 194}, 1.8, alum, 8);
        b.Round({216, side * 96.0, 162}, {216, side * 116.0, 162}, 1.8, alum, 8);
    }

    // Aluminum-framed regional delivery cargo box (X=-318..+110, Y=-112..+112, Z=96..292).
    b.Box({-104, 0, 194}, {428, 224, 196}, cream);
    b.Box({-104, 0, 294}, {430, 226, 8}, alum);
    b.Box({-104, 0, 96}, {432, 226, 12}, frame);
    b.Box({-320, 0, 194}, {4, 206, 178}, 0xd4ccb8); // rear roll-up door
    for (int slat = 0; slat < 8; slat++)
        b.Box({-322.5, 0, 114 + slat * 22.0}, {1.5, 202, 1.8}, 0x8f8a7d);
    b.Box({-323.5, 0, 110}, {3, 28, 6}, frame);
    for (int side : {-1, 1})
    {
        // Rust regional stripe + vertical box ribs.
        b.Box({-104, side * 112.8, 134}, {424, 1.6, 26}, rust);
        b.Box({-104, side * 112.8, 256}, {424, 1.6, 8}, rust);
        for (double rx = -290.; rx <= 80.; rx += 62.)
            b.Box({rx, side * 113.0, 194}, {4, 1.8, 190}, alum);
    }

    // Heavy commercial tires (radius 41 cm, dual rear).
    for (int side : {-1, 1})
    {
        AddWheel(b, 215.0, side * 94.0, 41.0, 24.0, 0x90989c, false);
        AddWheel(b, -175.0, side * 96.0, 41.0, 22.0, 0x90989c, true);
    }

    // Headlights, amber box/cab clearance lamps, and rear red brake/clearance lamps.
    for (int side : {-1, 1})
    {
        l.Box({315, side * 78.0, 112}, {4, 24, 16}, headLamp);
        l.Box({314, side * 92.0, 112}, {4, 8, 14}, amber);
        l.Box({112, side * 102.0, 286}, {4, 12, 6}, amber);
        l.Box({-321, side * 98.0, 286}, {4, 12, 6}, tailRed);
        l.Round({-321, side * 86.0, 96}, {-324, side * 86.0, 96}, 6.0, tailRed, 12);
        l.Round({-321, side * 68.0, 96}, {-324, side * 68.0, 96}, 6.0, tailRed, 12);
    }
    for (double cy : {-24., 0., 24.})
    {
        l.Box({112, cy, 286}, {4, 9, 5}, amber);
        l.Box({-321, cy, 286}, {4, 9, 5}, tailRed);
    }
}

// 4. Pine Creek Logging / Pulp Straight Truck (weathered red cab + heavy steel log bunks + strapped spruce logs).
void BuildLoggingTruck(FBatch& b, FBatch& l)
{
    constexpr uint32 cabRed = 0x7e2f24, trim = 0xd9cbb0, chrome = 0x9ea8ac;
    constexpr uint32 frame = 0x222629, bunkSteel = 0x3b4246, glass = 0x24323b, rubber = 0x15181a;
    constexpr uint32 barkA = 0x57402e, barkB = 0x4b3828, barkC = 0x644b35, cutEnd = 0xd4bc8e;
    constexpr uint32 chain = 0x282c2f, binder = 0xb85224;
    constexpr uint32 headLamp = 0xfff0c8, amber = 0xff9b28, tailRed = 0xdc281c;

    // Twin heavy steel frame rails, bumpers, saddle fuel tanks, and tandem mudflaps.
    for (int side : {-1, 1})
    {
        b.Box({0, side * 44.0, 72}, {700, 12, 24}, frame);
        b.Round({122, side * 82.0, 68}, {210, side * 82.0, 68}, 25.0, chrome, 16);
        for (double sx : {142., 190.})
            b.Round({sx, side * 82.0, 68}, {sx + 6., side * 82.0, 68}, 25.8, frame, 16);
        b.Box({-326, side * 94.0, 48}, {4, 56, 66}, rubber);
    }
    b.Box({360, 0, 62}, {20, 224, 30}, chrome);
    b.Box({-352, 0, 66}, {16, 218, 22}, frame);

    // Weathered barn-red conventional logging cab with chrome grille and exhaust stack.
    b.Box({296, 0, 146}, {104, 146, 56}, cabRed);
    b.Box({296, 0, 175}, {102, 5, 2}, chrome);
    for (int side : {-1, 1})
    {
        b.Box({292, side * 94.0, 114}, {104, 48, 42}, cabRed);
        b.Box({292, side * 116.0, 118}, {100, 4, 6}, trim);
        b.Box({345, side * 94.0, 104}, {5, 42, 24}, chrome);
    }
    b.Box({351, 0, 130}, {10, 146, 108}, chrome);
    b.Box({356, 0, 130}, {4, 132, 96}, frame);
    for (int j = -7; j <= 7; j++)
        b.Box({358, j * 8.2, 130}, {3, 2.6, 92}, chrome);

    b.Box({188, 0, 136}, {118, 206, 66}, cabRed);
    b.Box({186, 0, 204}, {112, 198, 72}, cabRed);
    b.Box({186, 0, 243}, {116, 204, 10}, cabRed);
    b.Box({248, 0, 236}, {28, 200, 5}, frame, FRotator(-9, 0, 0));
    b.Box({244, 0, 204}, {8, 176, 52}, glass, FRotator(10, 0, 0));
    b.Box({246, 0, 204}, {6, 5, 54}, frame, FRotator(10, 0, 0));
    // Vertical chrome exhaust stack tucked cleanly outside passenger rear corner of cab.
    b.Round({123, 109, 82}, {123, 109, 326}, 7.0, chrome, 14);
    b.Round({123, 109, 128}, {123, 109, 256}, 11.5, 0x576062, 14);
    for (int side : {-1, 1})
    {
        b.Box({188, side * 104.0, 144}, {114, 2.5, 8}, trim);
        b.Box({188, side * 100.0, 204}, {76, 4, 46}, glass);
        b.Box({226, side * 120.0, 196}, {6, 18, 42}, frame);
        b.Round({224, side * 102.0, 212}, {224, side * 120.0, 212}, 2.0, chrome, 8);
        b.Round({224, side * 102.0, 178}, {224, side * 120.0, 178}, 2.0, chrome, 8);
    }

    // Heavy steel cab-guard headache rack behind cab (X = 110).
    for (int side : {-1, 1})
        b.Box({110, side * 98.0, 200}, {12, 12, 224}, bunkSteel);
    b.Box({110, 0, 308}, {12, 208, 12}, bunkSteel);
    for (double hz : {140., 182., 224., 266.})
        b.Box({110, 0, hz}, {8, 192, 8}, bunkSteel);
    for (double hy : {-56., -18., 18., 56.})
        b.Box({110, hy, 224}, {6, 6, 166}, frame);

    // Three heavy steel log bunks & vertical log stakes along the timber bed.
    for (double bx : {60., -85., -230.})
    {
        b.Box({bx, 0, 94}, {22, 228, 22}, bunkSteel);
        for (int side : {-1, 1})
        {
            b.Box({bx, side * 108.0, 198}, {13, 12, 204}, bunkSteel);
            b.Beam({bx, side * 86.0, 102}, {bx, side * 106.0, 134}, 10, 10, bunkSteel);
        }
    }

    // Stacked spruce pulpwood / sawlogs with pale fresh-cut end caps & tie-down chains.
    struct FLogSpec
    {
        double Y, Z, R, XFront, XBack;
        uint32 Bark;
    };
    const FLogSpec logs[] = {
        // Bottom tier (5 logs)
        {-76.0, 124.0, 18.5, 98.0, -342.0, barkA},
        {-38.0, 125.0, 19.5, 100.0, -348.0, barkB},
        {  1.0, 124.5, 19.0, 96.0, -336.0, barkC},
        { 39.0, 125.0, 19.5, 99.0, -345.0, barkA},
        { 77.0, 124.0, 18.5, 95.0, -338.0, barkB},
        // Second tier (4 logs)
        {-57.0, 158.0, 18.5, 97.0, -334.0, barkC},
        {-19.0, 159.0, 19.0, 99.0, -346.0, barkA},
        { 20.0, 158.5, 18.5, 95.0, -340.0, barkB},
        { 58.0, 158.0, 18.0, 98.0, -332.0, barkC},
        // Third tier (3 logs)
        {-38.0, 191.0, 17.5, 96.0, -336.0, barkB},
        {  0.0, 192.0, 18.5, 99.0, -344.0, barkA},
        { 38.0, 191.0, 17.5, 94.0, -330.0, barkC},
        // Crown tier (2 logs)
        {-19.0, 223.0, 17.0, 95.0, -338.0, barkA},
        { 19.0, 223.0, 17.0, 97.0, -332.0, barkB},
    };
    for (const FLogSpec& log : logs)
    {
        b.Round({log.XBack, log.Y, log.Z}, {log.XFront, log.Y, log.Z}, log.R, log.Bark, 14);
        b.Round({log.XBack - 1.5, log.Y, log.Z}, {log.XBack + 0.5, log.Y, log.Z}, log.R - 1.4, cutEnd, 14);
        b.Round({log.XFront - 0.5, log.Y, log.Z}, {log.XFront + 1.5, log.Y, log.Z}, log.R - 1.4, cutEnd, 14);
    }
    // Heavy steel tie-down chains & orange load binders securing the spruce logs.
    for (double cx : {-12., -158.})
    {
        b.Box({cx, 0, 241}, {5, 110, 4}, chain);
        for (int side : {-1, 1})
        {
            b.Beam({cx, side * 52.0, 240}, {cx, side * 98.0, 126}, 4.5, 4.5, chain);
            b.Box({cx, side * 101.0, 118}, {8, 6, 22}, binder);
        }
    }

    // Heavy commercial tandem drive wheels (radius 46 cm) + front steer axle.
    for (int side : {-1, 1})
    {
        AddWheel(b, 278.0, side * 98.0, 46.0, 26.0, 0x8f989c, false);
        AddWheel(b, -155.0, side * 98.0, 46.0, 24.0, 0x8f989c, true);
        AddWheel(b, -265.0, side * 98.0, 46.0, 24.0, 0x8f989c, true);
    }

    // Warm headlights, 5 amber cab roof clearance lights, and rear red brake/overhang lights.
    for (int side : {-1, 1})
    {
        l.Box({349, side * 90.0, 104}, {4, 24, 15}, headLamp);
        l.Box({348, side * 108.0, 104}, {4, 8, 14}, amber);
        l.Box({-230, side * 112.0, 294}, {6, 5, 10}, amber);
        l.Round({-360, side * 82.0, 66}, {-363, side * 82.0, 66}, 6.5, tailRed, 12);
        l.Round({-360, side * 62.0, 66}, {-363, side * 62.0, 66}, 6.5, tailRed, 12);
    }
    for (double cy : {-72., -36., 0., 36., 72.})
        l.Box({240, cy, 251}, {12, 11, 7}, amber);
    // Red warning lamp clipped onto the rearmost overhanging spruce log.
    l.Box({-350, -38, 125}, {4, 10, 10}, tailRed);
}

// Hank Thibodeau's stranded weathered blue/tan conventional tractor with popped hood,
// DOT warning triangles behind the rear axle, and separate blinking amber HazardLamps.
void BuildHankRoadsideRig(FBatch& b, FBatch& staticLamps, FBatch& hazardLamps)
{
    constexpr uint32 blue = 0x36556e, tan = 0xc9b38c, chrome = 0x9aa4a8;
    constexpr uint32 frame = 0x1e2225, engine = 0x2f3638, valveRed = 0x8b3526;
    constexpr uint32 glass = 0x24323b, rubber = 0x15181a;
    constexpr uint32 triOrange = 0xf45a18, triCore = 0xffdf9e;
    constexpr uint32 amber = 0xff9b28, tailRed = 0xdc281c, headLamp = 0xfff0c8;

    // Frame rails, chrome front bumper, saddle tanks, fifth wheel, exhaust stacks, and mudflaps.
    for (int side : {-1, 1})
    {
        b.Box({-40, side * 40.0, 78}, {720, 12, 26}, frame);
        b.Round({-125, side * 82.0, 70}, {45, side * 82.0, 70}, 32.0, chrome, 18);
        for (double sx : {-100., 20.})
            b.Round({sx, side * 82.0, 70}, {sx + 7., side * 82.0, 70}, 32.8, frame, 18);
        b.Round({-98, side * 114.0, 82}, {-98, side * 114.0, 362}, 7.5, chrome, 14);
        b.Round({-98, side * 114.0, 122}, {-98, side * 114.0, 272}, 12.5, 0x566062, 14);
        b.Box({-402, side * 92.0, 48}, {5, 58, 74}, rubber);
    }
    b.Box({336, 0, 52}, {18, 240, 34}, chrome);
    b.Box({-398, 0, 78}, {28, 156, 24}, frame);
    b.Round({-285, 0, 96}, {-285, 0, 118}, 46.0, frame, 20);
    b.Box({-285, 0, 108}, {82, 110, 10}, frame);

    // Weathered blue/tan cab + vintage 36-inch sleeper box.
    b.Box({8, 0, 140}, {194, 214, 72}, blue);
    b.Box({8, 0, 224}, {188, 208, 96}, blue);
    b.Box({8, 0, 280}, {194, 216, 16}, tan);
    b.Box({108, 0, 274}, {34, 210, 5}, frame, FRotator(-9, 0, 0));
    b.Box({102, 0, 226}, {8, 184, 62}, glass, FRotator(10, 0, 0));
    b.Box({104, 0, 226}, {6, 5, 64}, frame, FRotator(10, 0, 0));
    // Compact sleeper behind cab.
    b.Box({-134, 0, 198}, {86, 208, 152}, blue);
    b.Box({-134, 0, 278}, {90, 212, 14}, tan);
    for (int side : {-1, 1})
    {
        // Classic two-tone tan beltline stripe along cab & sleeper.
        b.Box({-38, side * 108.0, 144}, {278, 2.5, 24}, tan);
        b.Box({18, side * 105.0, 224}, {96, 4, 54}, glass);
        b.Box({66, side * 128.0, 218}, {6, 20, 52}, frame);
        b.Round({64, side * 106.0, 238}, {64, side * 128.0, 238}, 2.2, chrome, 8);
        b.Round({64, side * 106.0, 198}, {64, side * 128.0, 198}, 2.2, chrome, 8);
        // Cab steps.
        b.Box({8, side * 104.0, 62}, {132, 24, 8}, chrome);
    }

    // Exposed inline-six diesel engine, red valve cover, radiator, and hanging red air hose.
    b.Box({195, 0, 128}, {138, 62, 62}, engine);
    b.Box({195, 0, 166}, {122, 46, 16}, valveRed);
    b.Round({222, -46, 146}, {162, -46, 146}, 14.0, chrome, 12); // turbo / intake pipe
    b.Box({292, 0, 134}, {18, 108, 96}, frame);
    b.Box({296, 0, 134}, {12, 92, 82}, 0x5c6466); // radiator fins
    // Loose red air line hanging down from firewall where Hank needs a patch.
    b.Round({110, -42, 174}, {134, -56, 132}, 2.2, 0xc22b20, 8);
    b.Round({134, -56, 132}, {128, -62, 94}, 2.2, 0xc22b20, 8);

    // Popped forward-tilting conventional hood (pivoted at front (312,0,100), tilted -24 deg so cowl lifts high).
    const FRotator hoodRot(-24.0, 0.0, 0.0);
    const FQuat hoodQ = hoodRot.Quaternion();
    const V hoodPivot(312.0, 0.0, 100.0);
    auto hoodBox = [&](V localOff, V size, uint32 col)
    {
        b.Box(hoodPivot + hoodQ.RotateVector(localOff), size, col, hoodRot);
    };
    hoodBox({-98, 0, 52}, {194, 146, 56}, blue);
    hoodBox({-98, 0, 81}, {190, 5, 2}, chrome);
    hoodBox({2, 0, 36}, {12, 148, 112}, chrome);
    hoodBox({7, 0, 36}, {4, 132, 98}, frame);
    for (int j = -7; j <= 7; j++)
        hoodBox({9, j * 8.0, 36}, {3, 2.5, 94}, chrome);
    for (int side : {-1, 1})
    {
        hoodBox({-94, side * 96.0, 22}, {186, 48, 24}, tan);
        hoodBox({-20, side * 96.0, 10}, {46, 48, 40}, tan);
        hoodBox({4, side * 96.0, 14}, {6, 42, 24}, chrome);
        staticLamps.Box(hoodPivot + hoodQ.RotateVector({7, side * 96.0, 14}), {3, 34, 16}, headLamp, hoodRot);
    }

    // Steer axle & tandem drive wheels (radius 50 cm).
    for (int side : {-1, 1})
    {
        AddWheel(b, 218.0, side * 100.0, 50.0, 26.0, 0x8e969a, false);
        AddWheel(b, -228.0, side * 100.0, 50.0, 24.0, 0x8e969a, true);
        AddWheel(b, -352.0, side * 100.0, 50.0, 24.0, 0x8e969a, true);
    }

    // Static rear red tail/marker lamps.
    for (int side : {-1, 1})
        staticLamps.Round({-413, side * 44.0, 78}, {-416, side * 44.0, 78}, 7.0, tailRed, 12);

    // DOT roadside orange warning triangles placed behind the rear axle:
    // Actor is at X=12500 facing West (Yaw=180), so local X=-700 -> world X=13200, local X=-950 -> world X=13450.
    auto addWarningTriangle = [&](double lx, double ly)
    {
        b.Box({lx, ly, 3.0}, {14, 52, 6}, frame);
        b.Beam({lx, ly - 22.0, 6.0}, {lx, ly, 46.0}, 5.5, 5.5, triOrange);
        b.Beam({lx, ly + 22.0, 6.0}, {lx, ly, 46.0}, 5.5, 5.5, triOrange);
        b.Box({lx, ly, 8.5}, {5.5, 44, 5.5}, triOrange);
        // Double-sided high-visibility reflective strips facing both approaching & departing traffic.
        for (double faceX : {-3.2, 3.2})
        {
            staticLamps.Beam({lx + faceX, ly - 15.0, 11.0}, {lx + faceX, ly, 39.0}, 2.4, 2.4, triCore);
            staticLamps.Beam({lx + faceX, ly + 15.0, 11.0}, {lx + faceX, ly, 39.0}, 2.4, 2.4, triCore);
            staticLamps.Box({lx + faceX, ly, 12.0}, {2.0, 30, 2.6}, triCore);
        }
    };
    addWarningTriangle(-700.0, 0.0);    // World (13200, -14880)
    addWarningTriangle(-950.0, -55.0);  // World (13450, -14825), slightly angled toward shoulder

    // Separate blinking amber HazardLamps component (toggled by UpdateAtmosphere while Career.RoadsideEventActive).
    for (int side : {-1, 1})
    {
        // Front bumper/fender corner hazard flashers.
        hazardLamps.Box({338, side * 112.0, 68}, {10, 14, 14}, amber);
        hazardLamps.Box(hoodPivot + hoodQ.RotateVector({4, side * 114.0, 14}), {6, 10, 16}, amber, hoodRot);
        // Side cab/sleeper amber hazard markers.
        hazardLamps.Box({-134, side * 107.0, 136}, {18, 4, 8}, amber);
        // Rear frame twin amber hazard flashers.
        hazardLamps.Round({-413, side * 66.0, 78}, {-417, side * 66.0, 78}, 8.0, amber, 12);
        hazardLamps.Round({-413, side * 88.0, 78}, {-417, side * 88.0, 78}, 8.0, amber, 12);
    }
    // Cab roof amber clearance/hazard beacons.
    for (double cy : {-76., -38., 0., 38., 76.})
        hazardLamps.Box({98, cy, 291}, {14, 13, 8}, amber);
}
} // namespace

void AHaulDriver::MakeTraffic()
{
    for (auto& actor : TrafficActors)
    {
        if (IsValid(actor)) actor->Destroy();
    }
    TrafficActors.Empty();
    TrafficS.Empty();
    TrafficSpeed.Empty();

    if (IsValid(RoadsideEventActor))
    {
        RoadsideEventActor->Destroy();
        RoadsideEventActor = nullptr;
        HazardLamps = nullptr;
    }

    UWorld* world = GetWorld();
    if (!world) return;

    // Start the pickup ~72 m ahead of the player on the north straight (opposing lane),
    // with wagon, box truck, and Pine Creek logging truck evenly spaced around the 2.27 km inner circuit.
    const double startS = Haul::Last - 7200.0;
    for (int i = 0; i < 4; i++)
    {
        AActor* car = world->SpawnActor<AActor>();
        if (!car) continue;
        auto* root = NewObject<USceneComponent>(car);
        car->SetRootComponent(root);
        root->RegisterComponent();

        FBatch body, lamps;
        if (i == 0) BuildPickup(body, lamps);
        else if (i == 1) BuildWagon(body, lamps);
        else if (i == 2) BuildBoxTruck(body, lamps);
        else BuildLoggingTruck(body, lamps);

        body.Finish(car, root);
        lamps.Finish(car, root, TEXT("/Game/Haul/M_Lamp.M_Lamp"), false);

        TrafficActors.Add(car);
        TrafficS.Add(WrapS(startS + i * (InnerCircuitLen / 4.0)));
        TrafficSpeed.Add(CruiseSpeeds[i]);
    }

    // Spawn Hank Thibodeau's stranded roadside rig inside Hank's pull-off (completely clear of US 2).
    RoadsideEventActor = world->SpawnActor<AActor>();
    if (IsValid(RoadsideEventActor))
    {
        auto* hRoot = NewObject<USceneComponent>(RoadsideEventActor);
        RoadsideEventActor->SetRootComponent(hRoot);
        hRoot->RegisterComponent();

        FBatch hankBody, hankLamps, hankHazards;
        BuildHankRoadsideRig(hankBody, hankLamps, hankHazards);
        hankBody.Finish(RoadsideEventActor, hRoot);
        hankLamps.Finish(RoadsideEventActor, hRoot, TEXT("/Game/Haul/M_Lamp.M_Lamp"), false);
        HazardLamps = hankHazards.Finish(RoadsideEventActor, hRoot, TEXT("/Game/Haul/M_Lamp.M_Lamp"), false);
        if (HazardLamps)
            HazardLamps->SetVisibility(Career.RoadsideEventActive);

        RoadsideEventActor->SetActorLocationAndRotation(
            V(12500.0, -14880.0, Haul::Elevation(12500.0)),
            FRotator(0.0, 180.0, 0.0));
    }

    UpdateTraffic(0.0);
}

void AHaulDriver::UpdateTraffic(double dt)
{
    const int32 count = TrafficActors.Num();
    if (count == 0 || TrafficS.Num() != count || TrafficSpeed.Num() != count) return;

    // Gather player rig sample points so oncoming traffic politely yields if the player
    // crosses into the opposing lane within 22 m ahead of a vehicle.
    TArray<FVector2D, TInlineAllocator<8>> playerPoints;
    const FVector tractorFwd(cos(Heading), sin(Heading), 0.0);
    for (double offset : {-100.0, 120.0, 340.0, 560.0})
    {
        const FVector p = Rear + tractorFwd * offset;
        playerPoints.Emplace(p.X, p.Y);
    }
    if (TrailerAttached)
    {
        const FVector trailerFwd(cos(TrailerHeading), sin(TrailerHeading), 0.0);
        for (double offset : {250.0, 620.0, 990.0, 1340.0})
        {
            const FVector p = TrailerPos - trailerFwd * offset;
            playerPoints.Emplace(p.X, p.Y);
        }
    }

    for (int32 i = 0; i < count; i++)
    {
        AActor* car = TrafficActors[i];
        if (!IsValid(car)) continue;

        FVector pos, fwd;
        SampleInnerLane(TrafficS[i], pos, fwd);

        if (dt > 0.0)
        {
            const double cruise = CruiseSpeeds[i % UE_ARRAY_COUNT(CruiseSpeeds)];
            double targetSpeed = cruise;

            // Keep safe headway behind any slower traffic vehicle ahead in the same lane.
            for (int32 j = 0; j < count; j++)
            {
                if (i == j) continue;
                const double gap = WrapS(TrafficS[j] - TrafficS[i]);
                if (gap < 3600.0)
                {
                    const double scale = FMath::Clamp((gap - 1200.0) / 2400.0, 0.0, 1.0);
                    targetSpeed = FMath::Min(targetSpeed, FMath::Min(TrafficSpeed[j], cruise * scale));
                }
            }

            // Politely slow/stop if the player crosses into the opposing lane within 22 m ahead.
            const FVector2D carPos(pos.X, pos.Y);
            const FVector2D carFwd(fwd.X, fwd.Y);
            const FVector2D carRight(-fwd.Y, fwd.X);
            for (const FVector2D& p : playerPoints)
            {
                const FVector2D rel = p - carPos;
                const double ahead = FVector2D::DotProduct(rel, carFwd);
                const double lateral = fabs(FVector2D::DotProduct(rel, carRight));
                if (lateral < 255.0 && ahead > -250.0 && ahead < 2200.0)
                {
                    const double yieldScale = FMath::Clamp((ahead - 750.0) / 1450.0, 0.0, 1.0);
                    targetSpeed = FMath::Min(targetSpeed, cruise * yieldScale);
                }
            }

            const double rate = targetSpeed < TrafficSpeed[i] ? 9.0 : 3.5;
            TrafficSpeed[i] = FMath::FInterpConstantTo(TrafficSpeed[i], targetSpeed, dt, rate);
            TrafficS[i] = WrapS(TrafficS[i] + TrafficSpeed[i] * 100.0 * dt);
            SampleInnerLane(TrafficS[i], pos, fwd);
        }

        const double z = Haul::Elevation(pos.X);
        const double zFront = Haul::Elevation(pos.X + fwd.X * 160.0);
        const double zBack = Haul::Elevation(pos.X - fwd.X * 160.0);
        const double pitchDeg = FMath::RadiansToDegrees(atan2(zFront - zBack, 320.0));
        const double yawDeg = FMath::RadiansToDegrees(atan2(fwd.Y, fwd.X));
        car->SetActorLocationAndRotation(V(pos.X, pos.Y, z), FRotator(pitchDeg, yawDeg, 0.0));
    }
}

bool AHaulDriver::CheckTrafficOverlap(const FVector& Point, double RadiusCm) const
{
    const double limit = RadiusCm + 115.0;
    const double limitSq = limit * limit;
    for (const TObjectPtr<AActor>& car : TrafficActors)
    {
        if (!IsValid(car)) continue;
        const FVector loc = car->GetActorLocation();
        const double dx = Point.X - loc.X;
        const double dy = Point.Y - loc.Y;
        if (dx * dx + dy * dy < limitSq) return true;
    }
    return false;
}
