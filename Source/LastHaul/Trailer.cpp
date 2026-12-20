#include "HaulDriver.h"
#include "HaulMesh.h"
#include "Engine/World.h"
#include "Components/PointLightComponent.h"
#include "Components/TextRenderComponent.h"

using namespace Haul;

void AHaulDriver::MakeTrailer()
{
    Trailer = GetWorld()->SpawnActor<AActor>();
    TrailerRoot = NewObject<USceneComponent>(Trailer);
    Trailer->SetRootComponent(TrailerRoot);
    TrailerRoot->RegisterComponent();
    TrailerWheels.Empty();

    FBatch b, l;
    constexpr uint32 body = 0xd8d3c8, rib = 0xc5bfb3, roofCol = 0xcbc7be;
    constexpr uint32 frame = 0x22272a, rail = 0x3b4144, alum = 0xa9b2b4;
    constexpr uint32 plywood = 0x9b7e58, oakFloor = 0x6f553b, oakSeam = 0x523d28, scuff = 0x565c5e;
    constexpr uint32 dotRed = 0xc8261e, dotWhite = 0xedeae0, crimson = 0x943727;
    constexpr uint32 rubber = 0x141719, steel = 0x97a6a7;
    constexpr uint32 amber = 0xff9b28, tailRed = 0xe6291a;

    // Hollow 48-ft dry van box: X = -1353..+110 (1463 cm), Y = -129.5..+129.5 (259 cm),
    // floor top Z = 132 cm, roof top Z = 408 cm. Origin (0,0,0) is road level under kingpin.
    b.Box({-621.5, 0, 129.5}, {1463, 244, 5}, oakFloor);
    for (int k = -4; k <= 4; k++)
        b.Box({-622.5, k * 25.5, 132.15}, {1448, 0.9, 0.3}, oakSeam);

    // Underbody steel crossmembers behind the upper coupler apron.
    for (double x = -1320.; x <= -100.; x += 65.)
        b.Box({x, 0, 123.}, {7, 246, 8}, frame);

    // Upper coupler skid plate & forged steel kingpin at X = 0, Z = 125 cm.
    b.Box({10., 0, 126.1}, {190, 244, 2.0}, frame);
    b.Box({106., 0, 128.5}, {12, 244, 3.0}, frame, FRotator(-20, 0, 0));
    b.Round({0, 0, 125.1}, {0, 0, 121.5}, 9.5, frame, 16);
    b.Round({0, 0, 121.5}, {0, 0, 114.5}, 3.8, steel, 16);
    b.Round({0, 0, 114.5}, {0, 0, 111.5}, 5.2, frame, 16);

    // Roof panel, interior roof bows, and warm amber ceiling dome lamp fixtures.
    b.Box({-621.5, 0, 404.}, {1459, 251, 8}, roofCol);
    for (double x = -1280.; x <= 40.; x += 110.)
        b.Box({x, 0, 398.5}, {6, 243, 3}, alum);
    for (double dx : {-1140., -700.})
    {
        b.Box({dx, 0., 397.8}, {32, 16, 2.2}, alum);
        l.Box({dx, 0., 396.4}, {26, 12, 1.2}, 0xffd584);
    }
    // Rear steel dock threshold scuff plate inside the doorway.
    b.Box({-1341., 0., 132.35}, {14, 242, 0.7}, steel);

    // Side walls (hollow exterior skin + interior plywood & scuff liner + vertical panel ribs + DOT tape).
    for (int side : {-1, 1})
    {
        b.Box({-621.5, side * 127.5, 267.5}, {1463, 4, 265}, body);
        b.Box({-624., side * 123.5, 274.}, {1446, 3, 250}, plywood);
        b.Box({-624., side * 123.5, 140.5}, {1446, 3.2, 17}, scuff);
        for (double z : {212., 296.})
            b.Box({-624., side * 121.6, z}, {1440, 1.2, 7}, rail);

        // Lower steel/aluminum rub rail and upper extruded aluminum roof rail.
        b.Box({-621.5, side * 127., 127.5}, {1463, 7, 15}, rail);
        b.Box({-621.5, side * 127.8, 404.}, {1463, 5.5, 9}, alum);

        // Subtle freight accent stripe tying the trailer to the Millhaven tractor.
        b.Box({-621.5, side * 129.65, 148.}, {1420, 0.8, 5}, crimson);

        // Vertical corrugated sheet-and-post panel ribs on 24-inch (61 cm) centers.
        for (double x = -1315.; x <= 76.; x += 61.)
            b.Box({x, side * 129.9, 267.5}, {4.5, 1.6, 264}, rib);

        // Alternating DOT-C2 red/white reflective conspicuity striping along lower rail.
        for (int i = 0; i < 39; i++)
        {
            double x = -1332. + i * 37.;
            b.Box({x, side * 130.9, 127.5}, {35, 1.0, 5.5}, (i % 2 == 0) ? dotRed : dotWhite);
        }

        // Side marker and clearance lamps.
        l.Box({94., side * 130.8, 404.}, {11, 2.5, 5}, amber);
        l.Box({-1336., side * 130.8, 404.}, {11, 2.5, 5}, tailRed);
        l.Box({92., side * 131.2, 128.}, {11, 2.5, 5}, amber);
        l.Box({-620., side * 131.2, 128.}, {15, 2.8, 6}, amber);
        l.Box({-1332., side * 131.2, 128.}, {11, 2.5, 5}, tailRed);
    }

    // Front bulkhead (X = +110 cm) with rounded nose corner posts and gladhand box.
    b.Box({106., 0, 267.5}, {8, 246, 267}, body);
    b.Box({101., 0, 274.}, {2, 244, 250}, plywood);
    b.Box({101., 0, 140.5}, {2.2, 244, 17}, scuff);
    b.Box({106., 0, 404.}, {9, 248, 9}, alum);
    b.Box({106., 0, 128.}, {9, 248, 14}, rail);
    for (int side : {-1, 1})
        b.Round({104., side * 123.5, 121.}, {104., side * 123.5, 408.}, 7.2, alum, 16);
    for (double y : {-84., -30., 30., 84.})
        b.Box({111.2, y, 267.5}, {3, 6, 262}, alum);
    // Front gladhand & 7-way electrical receptacle plate + document tube.
    b.Box({112.5, -4., 178.}, {3, 56, 24}, frame);
    b.Round({113., -18., 178.}, {119., -18., 178.}, 3.8, 0xb52b22, 12);
    b.Round({113., -4., 178.}, {118., -4., 178.}, 3.4, rail, 12);
    b.Round({113., 10., 178.}, {119., 10., 178.}, 3.8, 0x255b99, 12);
    b.Round({112.5, -98., 152.}, {112.5, -98., 178.}, 3.5, frame, 12);
    for (double y : {-116., -20., 0., 20., 116.})
        l.Box({111.2, y, 404.}, {2.5, 10, 5}, amber);

    // Rear door frame (open doorway Y = -122..+122, Z = 132..396) and ICC underride bumper.
    for (int side : {-1, 1})
    {
        b.Box({-1349., side * 126., 264.}, {10, 7.5, 288}, alum);
        b.Box({-1359., side * 114., 124.}, {8, 16, 20}, rubber);
        b.Box({-1342., side * 72., 87.}, {10, 10, 68}, frame);
        b.Beam({-1342., side * 72., 58.}, {-1292., side * 72., 120.}, 8, 8, frame);
    }
    b.Box({-1349., 0, 402.}, {10, 259, 12}, alum);
    b.Box({-1349., 0, 126.}, {14, 259, 12}, frame);
    b.Box({-1347., 0, 52.}, {11, 244, 13}, frame);
    // Rear DOT-C2 reflective striping on ICC underride bar and lower sill.
    for (int i = 0; i < 8; i++)
    {
        double y = -105. + i * 30.;
        b.Box({-1353.2, y, 52.}, {1.0, 28, 6.5}, (i % 2 == 0) ? dotRed : dotWhite);
    }
    for (int i = 0; i < 4; i++)
    {
        double y = -45. + i * 30.;
        b.Box({-1356.5, y, 126.}, {1.0, 28, 5.5}, (i % 2 == 0) ? dotRed : dotWhite);
    }
    // Rear license plate bracket and rear header / brake lamps.
    b.Box({-1356.5, 0, 111.}, {1.5, 28, 14}, 0xdcd7c8);
    l.Box({-1357.2, 0, 119.}, {1.5, 8, 2.5}, 0xfff0d0);
    for (double y : {-116., -18., 0., 18., 116.})
        l.Box({-1355.2, y, 403.}, {2.5, 10, 5}, tailRed);
    for (int side : {-1, 1})
        for (double off : {82., 99.})
            l.Round({-1356.5, side * off, 126.}, {-1358.5, side * off, 126.}, 6.2, tailRed, 16);

    // Tandem slider subframe (inboard of inner dual tires), suspension, air tanks & mudflaps.
    for (int side : {-1, 1})
    {
        b.Box({-1120., side * 44., 106.}, {430, 10, 26}, frame);
        b.Round({-985., side * 22., 98.}, {-925., side * 22., 98.}, 9.5, frame, 14);
        // Mudflaps cleanly behind rear tandem axle (-1185 - 52 = -1237).
        b.Box({-1256., side * 86., 96.}, {6, 76, 6}, frame);
        b.Box({-1256., side * 88., 56.}, {4, 62, 78}, rubber);
        b.Box({-1258.5, side * 88., 25.}, {1.5, 58, 6}, dotWhite);
    }
    for (double x : {-1315., -1120., -925.})
        b.Box({x, 0, 104.}, {10, 88, 14}, frame);
    for (double x : {-1055., -1185.})
    {
        b.Round({x, -97., 52.}, {x, 97., 52.}, 9.5, frame, 16);
        for (int side : {-1, 1})
        {
            b.Round({x - 24., side * 44., 62.}, {x - 24., side * 44., 93.}, 12.5, rubber, 14);
            b.Beam({x + 36., side * 44., 88.}, {x - 24., side * 44., 56.}, 10, 9, frame);
        }
    }

    // Upper fixed landing gear housings, bracing, drive shaft, and stowed crank at X = -210, Y = +/-82.
    for (int side : {-1, 1})
    {
        b.Box({-210., side * 82., 91.}, {18, 18, 66}, frame);
        b.Beam({-210., side * 82., 74.}, {-150., side * 82., 121.}, 8, 8, frame);
        b.Beam({-210., side * 82., 74.}, {-270., side * 82., 121.}, 8, 8, frame);
    }
    b.Round({-210., -82., 98.}, {-210., 82., 98.}, 3.5, rail, 10);
    b.Beam({-210., -74., 74.}, {-210., 74., 120.}, 6, 6, frame);
    // Folded crank handle on driver side.
    b.Round({-210., -91., 98.}, {-210., -98., 98.}, 2.5, steel, 8);
    b.Round({-210., -98., 98.}, {-210., -98., 68.}, 2.2, steel, 8);
    b.Round({-210., -98., 68.}, {-210., -106., 68.}, 2.5, rubber, 8);

    b.Finish(Trailer, TrailerRoot);
    l.Finish(Trailer, TrailerRoot, TEXT("/Game/Haul/M_Lamp.M_Lamp"), false);

    // Warm amber interior cargo-bay dome light (illuminates crates clearly when rear doors open).
    auto* domeLight = NewObject<UPointLightComponent>(Trailer);
    domeLight->SetupAttachment(TrailerRoot);
    domeLight->SetRelativeLocation(V(-1160., 0., 384.));
    domeLight->SetMobility(EComponentMobility::Movable);
    domeLight->SetIntensityUnits(ELightUnits::Candelas);
    domeLight->SetLightColor(FLinearColor(1.0f, 0.78f, 0.42f));
    domeLight->SetAttenuationRadius(680.f);
    domeLight->SetSourceRadius(18.f);
    domeLight->SetCastShadows(false);
    domeLight->SetIntensity(0.f);
    domeLight->RegisterComponent();

    // Stenciled fleet lettering on both trailer sides and front nose.
    auto stencil = [&](V origin, double yaw, float size, FString text, FColor col)
    {
        auto* mark = NewObject<UTextRenderComponent>(Trailer);
        mark->SetupAttachment(TrailerRoot);
        mark->SetRelativeLocationAndRotation(origin, FRotator(0, yaw, 0));
        mark->SetText(FText::FromString(text));
        mark->SetWorldSize(size);
        mark->SetHorizontalAlignment(EHTA_Center);
        mark->SetVerticalAlignment(EVRTA_TextCenter);
        mark->SetTextRenderColor(col);
        mark->SetCastShadow(false);
        mark->RegisterComponent();
    };
    for (int side : {-1, 1})
    {
        double yaw = side < 0 ? -90. : 90.;
        double y = side * 131.3;
        stencil({-470., y, 298.}, yaw, 62.f, TEXT("MILLHAVEN FREIGHT"), FColor(44, 52, 56));
        stencil({-470., y, 236.}, yaw, 32.f, TEXT("DRY VAN 48"), FColor(148, 55, 39));
        stencil({22., y, 368.}, yaw, 25.f, TEXT("4804"), FColor(56, 62, 66));
    }
    stencil({113.5, 0., 368.}, 0., 26.f, TEXT("4804"), FColor(56, 62, 66));

    // Retractable landing gear lower telescoping legs and sand shoes (Z = 0..68 when extended).
    FBatch gear;
    for (int side : {-1, 1})
    {
        gear.Box({-210., side * 82., 38.}, {13, 13, 60}, rail);
        gear.Box({-210., side * 82., 7.}, {18, 16, 8}, frame);
        gear.Box({-210., side * 82., 2.}, {34, 28, 4}, frame);
    }
    gear.Box({-210., 0., 24.}, {6, 156, 6}, rail);
    TrailerLandingGear = gear.Finish(Trailer, TrailerRoot);
    TrailerLandingGear->SetRelativeLocation(V(0, 0, TrailerAttached ? 42. : 0.));

    // Visible interior cargo (stacked wooden pallets & strapped replacement-parts crates).
    FBatch cargo;
    constexpr uint32 palletWood = 0x8e6b43, crateA = 0xb48c58, crateB = 0x9c7849;
    constexpr uint32 cleat = 0x765732, strap = 0x24282b, labelCol = 0xe5decb;
    const double bayX[] = {-1215., -1000., -785., -570., -355.};
    for (int bay = 0; bay < 5; bay++)
    {
        for (int row : {-1, 1})
        {
            double cx = bayX[bay], cy = row * 52.;
            // Wooden pallet base (Z = 132..145).
            for (double sy : {-36., 0., 36.})
                cargo.Box({cx, cy + sy, 137.}, {145, 9, 10}, palletWood);
            for (int slat = -2; slat <= 2; slat++)
                cargo.Box({cx + slat * 30., cy, 143.5}, {20, 88, 3}, palletWood);

            // Lower heavy parts crate (Z = 145..235).
            double h1 = (bay == 0 && row > 0) ? 105. : 88.;
            uint32 c1 = ((bay + (row > 0 ? 1 : 0)) % 2 == 0) ? crateA : crateB;
            cargo.Box({cx, cy, 145. + h1 * .5}, {136, 84, h1}, c1);
            // Corner framing cleats & strapping bands.
            for (double dx : {-67., 67.})
                cargo.Box({cx + dx, cy, 145. + h1 * .5}, {4, 86, h1 + 1}, cleat);
            for (double dy : {-41., 41.})
                cargo.Box({cx, cy + dy, 145. + h1 * .5}, {138, 4, h1 + 1}, cleat);
            for (double dx : {-38., 38.})
                cargo.Box({cx + dx, cy, 145. + h1 * .5}, {3, 87, h1 + 2}, strap);
            if (bay == 0)
                cargo.Box({cx - 69.5, cy, 145. + h1 * .58}, {1.2, 28, 18}, labelCol);

            // Upper stacked replacement-parts crate (Z up to ~312).
            double h2 = (bay % 2 == 0) ? 74. : 62.;
            double z2 = 145. + h1 + h2 * .5;
            uint32 c2 = (c1 == crateA) ? crateB : crateA;
            cargo.Box({cx + 4., cy, z2}, {122, 78, h2}, c2);
            for (double dx : {-32., 32.})
                cargo.Box({cx + 4. + dx, cy, z2}, {3, 81, h2 + 2}, strap);
            if (bay == 0)
                cargo.Box({cx - 58., cy, z2 + 4.}, {1.2, 24, 14}, labelCol);
        }
    }
    // Load-lock aluminum cargo bars securing the rear bay.
    for (double z : {205., 278.})
        cargo.Round({-1304., -121., z}, {-1304., 121., z}, 2.4, alum, 10);
    TrailerCargo = cargo.Finish(Trailer, TrailerRoot);
    TrailerCargo->SetVisibility(TrailerLoaded, true);

    // Rear swing doors pivoted at (-1353, +/-126, 270) with locking bars and hinges.
    auto makeDoor = [&](int side) -> USceneComponent*
    {
        FBatch d;
        double dir = -side; // Left door (side=-1) extends +Y; right door (side=+1) extends -Y.
        double midY = dir * 63.25;
        // Door panel (local Z = -137..+125 -> world Z = 133..395).
        d.Box({-1., midY, -6.}, {4, 124.5, 262}, body);
        d.Box({1.5, midY, -6.}, {1.5, 121, 258}, plywood);
        // Perimeter rubber door gasket & subtle aluminum edge trim.
        d.Box({-1., dir * 125.2, -6.}, {4.5, 1.8, 262}, rubber);
        d.Box({-1., midY, 125.2}, {4.5, 124.5, 2.0}, rubber);
        d.Box({-1., midY, -137.2}, {4.5, 124.5, 2.0}, rubber);
        // Lower rear DOT reflective tape on door bottom.
        for (int i = 0; i < 4; i++)
        {
            double ly = dir * (16. + i * 30.);
            d.Box({-3.5, ly, -125.}, {1.0, 27, 5.5}, (i % 2 == 0) ? dotRed : dotWhite);
        }
        // Four external hinge straps along the pivot edge.
        for (double hz : {-106., -36., 36., 106.})
        {
            d.Round({-2., 0., hz - 5.}, {-2., 0., hz + 5.}, 2.6, alum, 10);
            d.Box({-3.6, dir * 12., hz}, {2.2, 24, 6}, alum);
        }
        // Twin vertical galvanized steel cam-locking bars and latches.
        for (double f : {42., 94.})
        {
            double ly = dir * f;
            d.Round({-5.5, ly, -133.}, {-5.5, ly, 122.}, 1.6, alum, 10);
            for (double kz : {-132., 121.})
                d.Box({-4.8, ly, kz}, {4.5, 7, 7}, frame);
            for (double gz : {-74., 0., 74.})
                d.Box({-4.2, ly, gz}, {3.5, 6, 4}, frame);
            // Cam lock handle & retainer pocket.
            d.Box({-6.5, ly - dir * 11., -68.}, {2.2, 22, 3.2}, alum);
            d.Box({-4.2, ly - dir * 21., -68.}, {4.5, 5, 7}, frame);
        }
        auto* comp = d.Finish(Trailer, TrailerRoot);
        comp->SetRelativeLocation({-1353., side * 126., 270.});
        return comp;
    };
    TrailerDoorL = makeDoor(-1);
    TrailerDoorR = makeDoor(1);

    // Tandem dual wheel assemblies at X = -1055 and -1185 cm, Y = +/-102 cm, Z = 52 cm.
    for (double x : {-1055., -1185.})
    {
        for (int side : {-1, 1})
        {
            FBatch tire;
            for (int dual = 0; dual < 2; dual++)
            {
                double y = -side * dual * 29.;
                tire.Round({0, y - 13, 0}, {0, y + 13, 0}, 52, rubber, 36);
                for (int t = 0; t < 4; t++)
                    tire.Round({0, y - 12 + t * 6, 0}, {0, y - 7 + t * 6, 0}, 52.4, 0x242628, 36);
            }
            tire.Round({0, side * 13., 0}, {0, side * 14., 0}, 34, 0x3f4646, 36);
            tire.Round({0, side * 14., 0}, {0, side * 16., 0}, 30, steel, 32);
            tire.Round({0, side * 16., 0}, {0, side * 17., 0}, 22, frame, 24);
            tire.Round({0, side * 17., 0}, {0, side * 21., 0}, 13, steel, 24);
            for (int j = 0; j < 10; j++)
            {
                V offset(17 * cos(j * PI / 5.), 0, 17 * sin(j * PI / 5.));
                tire.Round(offset + V(0, side * 17., 0), offset + V(0, side * 20., 0), 2.35, steel, 6);
            }
            auto* comp = tire.Finish(Trailer, TrailerRoot);
            comp->SetRelativeLocation({x, side * 102., 52.});
            TrailerWheels.Add(comp);
        }
    }
}

void AHaulDriver::UpdateTrailerVisuals(double dt)
{
    if (!IsValid(Trailer)) return;

    Trailer->SetActorLocationAndRotation(
        V(TrailerPos.X, TrailerPos.Y, Haul::Elevation(TrailerPos.X)),
        FRotator(FMath::RadiansToDegrees(TrailerPitch), FMath::RadiansToDegrees(TrailerHeading), 0));

    if (TrailerCargo)
        TrailerCargo->SetVisibility(TrailerLoaded, true);

    const FRotator wheelRot(-FMath::RadiansToDegrees(TrailerWheelAngle), 0., 0.);
    for (auto& wheel : TrailerWheels)
    {
        if (wheel) wheel->SetRelativeRotation(wheelRot);
    }

    if (TrailerLandingGear)
    {
        const double targetZ = TrailerAttached ? 42. : 0.;
        FVector loc = TrailerLandingGear->GetRelativeLocation();
        loc.Z = dt > 0. ? FMath::FInterpConstantTo(loc.Z, targetZ, dt, 48.) : targetZ;
        TrailerLandingGear->SetRelativeLocation(loc);
    }

    if (dt > 0. && DoorTimer > 0.)
        DoorTimer = FMath::Max(0., DoorTimer - dt);

    double openFrac = 0.;
    if (DoorTimer > 0.)
    {
        // Smooth open over [2.0 -> 1.35], hold wide open over [1.35 -> 0.65], smooth shut over [0.65 -> 0.0].
        if (DoorTimer > 1.35)
            openFrac = FMath::Clamp((2.0 - DoorTimer) / 0.65, 0., 1.);
        else if (DoorTimer >= 0.65)
            openFrac = 1.;
        else
            openFrac = FMath::Clamp(DoorTimer / 0.65, 0., 1.);
        openFrac = openFrac * openFrac * (3. - 2. * openFrac);
    }
    const double doorDeg = openFrac * 115.;
    if (TrailerDoorL) TrailerDoorL->SetRelativeRotation(FRotator(0., doorDeg, 0.));
    if (TrailerDoorR) TrailerDoorR->SetRelativeRotation(FRotator(0., -doorDeg, 0.));
    if (auto* domeLight = Trailer->FindComponentByClass<UPointLightComponent>())
        domeLight->SetIntensity(static_cast<float>(openFrac * 48.0));
}
