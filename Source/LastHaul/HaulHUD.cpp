#include "HaulDriver.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "HaulCareer.h"
#include "HaulMesh.h"

namespace
{
FString FormatMoney(int32 Dollars)
{
    const bool bNeg = Dollars < 0;
    const int32 AbsVal = FMath::Abs(Dollars);
    const FString Num = AbsVal >= 1000
        ? FString::Printf(TEXT("%d,%03d"), AbsVal / 1000, AbsVal % 1000)
        : FString::Printf(TEXT("%d"), AbsVal);
    return bNeg ? FString::Printf(TEXT("-$%s"), *Num) : FString::Printf(TEXT("$%s"), *Num);
}

FString FormatPounds(double MassKg)
{
    const int32 RoundedLb = FMath::Max(0, FMath::RoundToInt32((MassKg * 2.20462) / 100.0) * 100);
    return RoundedLb >= 1000
        ? FString::Printf(TEXT("%d,%03d LB"), RoundedLb / 1000, RoundedLb % 1000)
        : FString::Printf(TEXT("%d LB"), RoundedLb);
}
}

void AHaulHUD::DrawHUD()
{
    Super::DrawHUD();
    if(!PlayerOwner || !Canvas || !GEngine) return;
    auto* d = Cast<AHaulDriver>(PlayerOwner->GetPawn());
    UFont* Font = GEngine->GetLargeFont();
    if(!d || !Font || (!d->ShowHUD && !d->ShowHelp && !d->ShowBoard)) return;

    const float s = FMath::Min(Canvas->SizeX / 1440.f, Canvas->SizeY / 810.f);
    if(s <= 0.01f) return;
    const float w = Canvas->SizeX / s, h = Canvas->SizeY / s;

    const FLinearColor ink(.006f, .012f, .013f, .90f);
    const FLinearColor inkCard(.013f, .022f, .024f, .94f);
    const FLinearColor cream = Haul::Paint(0xfff4db);
    const FLinearColor gold = Haul::Paint(0xf7aa4b);
    const FLinearColor soft = Haul::Paint(0xc1cfc6);
    const FLinearColor muted = Haul::Paint(0x7e8f88);
    const FLinearColor good = Haul::Paint(0x7bd389);
    const FLinearColor alert = Haul::Paint(0xff6347);
    const FLinearColor warnInk(.065f, .012f, .010f, .93f);
    const FLinearColor gravelCol = Haul::Paint(0xd4c3a3);
    const FLinearColor barBg = Haul::Paint(0x2d3736);
    const FLinearColor divider = Haul::Paint(0x435350);

    auto rect = [&](float x, float y, float a, float b, FLinearColor rgb){
        DrawRect(rgb, x * s, y * s, a * s, b * s);
    };
    auto txt = [&](float x, float y, const FString& t, float size, FLinearColor color){
        DrawText(t, color, x * s, y * s, Font, size * s * 1.16f);
    };
    auto textW = [&](const FString& t, float size) -> float {
        float tw = 0.f, th = 0.f;
        GetTextSize(t, tw, th, Font, size * s * 1.16f);
        return tw / s;
    };
    auto txtRight = [&](float rightX, float y, const FString& t, float size, FLinearColor color){
        txt(rightX - textW(t, size), y, t, size, color);
    };
    auto txtCenter = [&](float centerX, float y, const FString& t, float size, FLinearColor color){
        txt(centerX - textW(t, size) * 0.5f, y, t, size, color);
    };

    const bool bModalOpen = d->ShowHelp || d->ShowBoard;
    const float cardW = 288.f;
    const float rx = w - cardW - 22.f;
    const float ry = h - 115.f;

    if(d->ShowHUD){
        // 1. Top-Left Compact Route Adviser & Career Strip (stays cleanly above left side mirror)
        const bool bOnJob = d->Career.Stage != Haul::EJobStage::None;
        const FString cashStr = FormatMoney(d->Career.Cash);
        const FString jobsStr = FString::Printf(TEXT("%d DONE"), d->Career.CompletedJobs);
        const FString stageBadge = !bOnJob
            ? TEXT("FREE DRIVE")
            : (d->Career.Stage == Haul::EJobStage::Accepted ? TEXT("PICKUP BAY") : TEXT("LOADED HAUL"));
        const FLinearColor stageCol = !bOnJob
            ? soft
            : (d->Career.Stage == Haul::EJobStage::Accepted ? gold : good);

        const FString contractLine = bOnJob
            ? FString::Printf(TEXT("CONTRACT: %s -> %s"), *d->Career.ActiveJob.CargoName, *d->Career.ActiveJob.Destination)
            : TEXT("");
        const FString guideLine = !d->RouteGuideText.IsEmpty()
            ? d->RouteGuideText
            : TEXT("FREE DRIVE   /   J for Freight Board");
        const FString remStr = bOnJob
            ? FString::Printf(TEXT("%.2f MI"), FMath::Max(0., d->RouteRemainingMi))
            : TEXT("");

        const float topRowMinW = 16.f + textW(cashStr, 1.04f) + 18.f + textW(jobsStr, .84f) + 28.f + textW(stageBadge, .84f) + 16.f;
        const float contractW = bOnJob ? (16.f + textW(contractLine, .84f) + 16.f) : 0.f;
        const float guideW = bOnJob
            ? (16.f + textW(guideLine, .84f) + 22.f + textW(remStr, .88f) + 16.f)
            : (16.f + textW(guideLine, .84f) + 16.f);
        const float advW = FMath::Clamp(FMath::Max3(topRowMinW, contractW, guideW), 430.f, 620.f);
        const float advH = bOnJob ? 92.f : 64.f;
        const float ax = 22.f, ay = 20.f;

        rect(ax, ay, advW, advH, ink);
        rect(ax, ay, 4.f, advH, bOnJob ? gold : soft);

        txt(ax + 16.f, ay + 6.f, cashStr, 1.04f, gold);
        txt(ax + 16.f + textW(cashStr, 1.04f) + 18.f, ay + 9.f, jobsStr, .84f, soft);
        txtRight(ax + advW - 14.f, ay + 9.f, stageBadge, .84f, stageCol);

        rect(ax + 14.f, ay + 33.f, advW - 28.f, 1.f, divider);
        if(bOnJob){
            txt(ax + 16.f, ay + 39.f, contractLine, .84f, cream);
            txt(ax + 16.f, ay + 64.f, guideLine, .84f, gold);
            txtRight(ax + advW - 14.f, ay + 63.f, remStr, .88f, cream);
        }else{
            txt(ax + 16.f, ay + 40.f, guideLine, .84f, soft);
        }

        // 2. Lower-Right Instrument Cluster
        rect(rx, ry, cardW, 93.f, ink);
        rect(rx, ry, 4.f, 93.f, gold);
        txt(rx + 17.f, ry + 6.f, FString::Printf(TEXT("%02d"), FMath::RoundToInt32(fabs(d->Speed) * 2.23694)), 2.6f, cream);
        txt(rx + 92.f, ry + 26.f, TEXT("MPH"), .95f, soft);
        const FString gear = d->Parked ? TEXT("PARK") : d->Reverse ? TEXT("R") : FString::Printf(TEXT("D%d"), d->Gear);
        txtRight(rx + cardW - 18.f, ry + (d->Parked ? 18.f : 10.f), gear, d->Parked ? 1.25f : 1.95f, gold);
        const float rpmBarW = cardW - 38.f;
        rect(rx + 19.f, ry + 59.f, rpmBarW, 3.f, Haul::Paint(0x4b5857));
        rect(rx + 19.f, ry + 59.f, static_cast<float>(FMath::Clamp(d->Rpm, 0., 2260.) / 2260.) * rpmBarW, 3.f, gold);
        txt(rx + 18.f, ry + 66.f, FString::Printf(TEXT("%4d RPM"), FMath::RoundToInt32(d->Rpm)), .91f, cream);
        txtRight(rx + cardW - 18.f, ry + 66.f, FString::Printf(TEXT("%.2f MI"), d->Distance / 1609.344), .91f, soft);

        // Fuel & Condition horizontal bar strip directly above main instrument card
        const float fy = ry - 50.f;
        const double fuelCap = FMath::Max(1., d->Career.FuelCapacityLiters);
        const double fuelFrac = FMath::Clamp(d->Career.FuelLiters / fuelCap, 0., 1.);
        const int32 fuelPct = FMath::RoundToInt32(fuelFrac * 100.0);
        const bool bFuelOut = d->FuelEmpty || d->Career.FuelLiters <= 0.01;
        const bool bFuelLow = !bFuelOut && fuelFrac < 0.20;
        const FLinearColor fuelCol = bFuelOut ? alert : (bFuelLow ? gold : good);
        const int32 rangeMi = FMath::Max(0, FMath::RoundToInt32(d->Career.EstimatedRangeMiles(d->CurrentGrossKg)));
        const FString fuelText = bFuelOut
            ? TEXT("EMPTY")
            : FString::Printf(TEXT("%d%%  ~%d MI"), fuelPct, rangeMi);

        const double condFrac = FMath::Clamp(1.0 - d->Career.Wear, 0., 1.);
        const int32 condPct = FMath::RoundToInt32(condFrac * 100.0);
        const bool bCondCrit = condFrac < 0.20;
        const bool bCondWarn = !bCondCrit && condFrac < 0.50;
        const FLinearColor condCol = bCondCrit ? alert : (bCondWarn ? gold : soft);
        const FString condText = FString::Printf(TEXT("%d%%"), condPct);

        const FLinearColor fcAccent = (bFuelOut || bCondCrit) ? alert : ((bFuelLow || bCondWarn) ? gold : soft);
        rect(rx, fy, cardW, 44.f, bFuelOut ? warnInk : ink);
        rect(rx, fy, 4.f, 44.f, fcAccent);

        const float barX = rx + 62.f;
        const float barW = 84.f;
        txt(rx + 14.f, fy + 5.f, TEXT("FUEL"), .78f, bFuelOut ? alert : soft);
        rect(barX, fy + 11.f, barW, 5.f, barBg);
        if(fuelFrac > 0.001){
            rect(barX, fy + 11.f, FMath::Max(2.f, (float)(barW * fuelFrac)), 5.f, fuelCol);
        }
        txtRight(rx + cardW - 12.f, fy + 5.f, fuelText, .78f, bFuelOut ? alert : (bFuelLow ? gold : cream));

        txt(rx + 14.f, fy + 24.f, TEXT("COND"), .78f, (bCondCrit || bCondWarn) ? condCol : soft);
        rect(barX, fy + 30.f, barW, 5.f, barBg);
        if(condFrac > 0.001){
            rect(barX, fy + 30.f, FMath::Max(2.f, (float)(barW * condFrac)), 5.f, condCol);
        }
        txtRight(rx + cardW - 12.f, fy + 24.f, condText, .78f, (bCondCrit || bCondWarn) ? condCol : cream);

        // Compact rig / load / gross weight strip above fuel/condition
        const float sy = fy - 36.f;
        const FString rigLabel = !d->TrailerAttached ? TEXT("TRACTOR ONLY") : d->TrailerLoaded ? TEXT("LOADED VAN") : TEXT("EMPTY VAN");
        const FLinearColor rigCol = !d->TrailerAttached ? soft : d->TrailerLoaded ? gold : cream;
        const FString weightLabel = FormatPounds(d->CurrentGrossKg);
        rect(rx, sy, cardW, 30.f, ink);
        rect(rx, sy, 4.f, 30.f, rigCol);
        txt(rx + 16.f, sy + 6.f, rigLabel, .86f, rigCol);
        txtRight(rx + cardW - 14.f, sy + 6.f, weightLabel, .86f, cream);

        // Conditional trailer angle / jackknife and off-asphalt surface indicators stacked above
        float tagY = sy - 34.f;
        const double absAng = fabs(d->ArticulationDeg);
        if(d->TrailerAttached && (absAng > 5. || d->JackknifeWarning)){
            const int32 deg = FMath::RoundToInt32(absAng);
            const FLinearColor angBg = d->JackknifeWarning ? warnInk : ink;
            const FLinearColor angCol = d->JackknifeWarning ? alert : (absAng > 35. ? gold : cream);
            const FString angText = d->JackknifeWarning
                ? FString::Printf(TEXT("JACKKNIFE   %d DEG"), deg)
                : FString::Printf(TEXT("TRAILER   %d DEG"), deg);
            rect(rx, tagY, cardW, 28.f, angBg);
            rect(rx, tagY, 4.f, 28.f, angCol);
            txt(rx + 16.f, tagY + 5.f, angText, .86f, angCol);
            tagY -= 34.f;
        }
        if(d->CurrentSurface == Haul::ESurface::Gravel || d->CurrentSurface == Haul::ESurface::Dirt){
            const bool isGravel = d->CurrentSurface == Haul::ESurface::Gravel;
            const float tagW = 112.f;
            rect(rx + cardW - tagW, tagY, tagW, 28.f, ink);
            rect(rx + cardW - tagW, tagY, 4.f, 28.f, gravelCol);
            txt(rx + cardW - tagW + 16.f, tagY + 5.f, isGravel ? TEXT("GRAVEL") : TEXT("DIRT"), .86f, gravelCol);
        }

        // 3. Contextual Bay Prompt Banner (bottom-center, cleanly above lower-left notice bar)
        if(!bModalOpen && !d->BayPrompt.IsEmpty()){
            const float promptScale = .94f;
            const float bw = FMath::Clamp(textW(d->BayPrompt, promptScale) + 46.f, 340.f, 760.f);
            const float bx = w * 0.5f - bw * 0.5f;
            const float by = h - 126.f;
            rect(bx, by, bw, 42.f, ink);
            rect(bx, by, 4.f, 42.f, gold);
            rect(bx + bw - 4.f, by, 4.f, 42.f, gold);
            txtCenter(w * 0.5f, by + 11.f, d->BayPrompt, promptScale, cream);
        }

        // 4. Delivery Receipt Card (top-right when a recent delivery was settled)
        if(!bModalOpen && d->Career.LastReceipt.ShowTimer > 0.0){
            const auto& rec = d->Career.LastReceipt;
            const bool bShowRev = rec.UsedReverseBay && rec.ReverseBonus > 0;
            const bool bShowDmg = rec.DamagePenalty > 0;
            const float recW = 352.f;
            const float recX = w - recW - 22.f;
            const float recY = 20.f;
            float recH = 158.f + (bShowRev ? 24.f : 0.f) + (bShowDmg ? 24.f : 0.f);

            rect(recX, recY, recW, recH, ink);
            rect(recX, recY, 4.f, recH, good);

            txt(recX + 16.f, recY + 10.f, TEXT("DELIVERY SETTLED"), .92f, good);
            txtRight(recX + recW - 16.f, recY + 12.f, FString::Printf(TEXT("#%d"), rec.JobId), .82f, soft);
            txt(recX + 16.f, recY + 34.f, rec.CargoName, .88f, cream);
            rect(recX + 14.f, recY + 60.f, recW - 28.f, 1.f, divider);

            float ly = recY + 68.f;
            txt(recX + 16.f, ly, TEXT("Base Freight Pay"), .86f, soft);
            txtRight(recX + recW - 16.f, ly, FString::Printf(TEXT("+%s"), *FormatMoney(rec.BasePay)), .86f, cream);
            ly += 24.f;

            if(bShowRev){
                txt(recX + 16.f, ly, TEXT("Reverse Bay Bonus"), .86f, gold);
                txtRight(recX + recW - 16.f, ly, FString::Printf(TEXT("+%s"), *FormatMoney(rec.ReverseBonus)), .86f, gold);
                ly += 24.f;
            }
            if(bShowDmg){
                txt(recX + 16.f, ly, TEXT("Impact Deduction"), .86f, alert);
                txtRight(recX + recW - 16.f, ly, FString::Printf(TEXT("-%s"), *FormatMoney(rec.DamagePenalty)), .86f, alert);
                ly += 24.f;
            }

            rect(recX + 14.f, ly + 4.f, recW - 28.f, 1.f, divider);
            ly += 12.f;
            txt(recX + 16.f, ly + 2.f, TEXT("TOTAL CREDITED"), .92f, cream);
            txtRight(recX + recW - 16.f, ly, FString::Printf(TEXT("+%s"), *FormatMoney(rec.TotalPaid)), 1.06f, good);
        }

        // 5. Lower-left live notice / driving hint bar
        if(!bModalOpen && (d->Distance < 40 || d->NoticeTime > 0 || d->Parked || !d->Ignition || bFuelOut)){
            const bool bShowEmptyAlert = d->NoticeTime <= 0 && bFuelOut;
            const FString msg = d->NoticeTime > 0
                ? d->Notice
                : bFuelOut
                    ? TEXT("OUT OF DIESEL   /   Press B for Roadside Recovery")
                    : !d->Ignition
                        ? TEXT("I   Start engine")
                        : d->Parked
                            ? TEXT("SPACE   Release parking brake")
                            : TEXT("W/S  Drive    A/D  Steer    J  Freight & Garage    E  Bay Action    ESC  Controls");
            const float hintScale = .92f;
            const float boxW = FMath::Clamp(textW(msg, hintScale) + 34.f, 260.f, rx - 44.f);
            rect(22.f, h - 68.f, boxW, 44.f, bShowEmptyAlert ? warnInk : ink);
            rect(22.f, h - 68.f, 4.f, 44.f, bShowEmptyAlert ? alert : gold);
            txt(38.f, h - 56.f, msg, hintScale, bShowEmptyAlert ? alert : cream);
        }
    }

    // 6. Stationary Freight Board & Service/Garage Overlay
    if(d->ShowBoard && !d->ShowHelp){
        rect(0.f, 0.f, w, h, FLinearColor(.002f, .005f, .007f, .64f));
        const float mw = 860.f, mh = 580.f;
        const float mx = w * 0.5f - mw * 0.5f;
        const float my = h * 0.5f - mh * 0.5f;
        rect(mx, my, mw, mh, ink);
        rect(mx, my, mw, 4.f, gold);

        // Header: title + cash + fuel/condition + owned upgrades
        txt(mx + 28.f, my + 16.f, TEXT("MILLHAVEN DISPATCH & GARAGE"), 1.44f, cream);

        TArray<FString> ownedNames;
        if(d->Career.HasTurbo) ownedNames.Add(TEXT("Turbo"));
        if(d->Career.HasHeavyBrakes) ownedNames.Add(TEXT("Heavy Brakes"));
        if(d->Career.HasAuxTanks) ownedNames.Add(TEXT("Aux Tanks"));
        const FString upLine = ownedNames.Num() > 0
            ? FString::Printf(TEXT("UPGRADES: %s"), *FString::Join(ownedNames, TEXT(", ")))
            : TEXT("UPGRADES: Stock tractor");
        txt(mx + 28.f, my + 50.f, upLine, .82f, ownedNames.Num() > 0 ? good : muted);

        const FString headCash = FString::Printf(TEXT("%s   |   %d JOBS"), *FormatMoney(d->Career.Cash), d->Career.CompletedJobs);
        txtRight(mx + mw - 28.f, my + 18.f, headCash, 1.06f, gold);
        const int32 fPct = FMath::RoundToInt32(FMath::Clamp(d->Career.FuelLiters / FMath::Max(1., d->Career.FuelCapacityLiters), 0., 1.) * 100.0);
        const int32 cPct = FMath::RoundToInt32(FMath::Clamp(1.0 - d->Career.Wear, 0., 1.) * 100.0);
        const FString headStats = FString::Printf(TEXT("FUEL %d%% (%.0f/%.0f L)  |  COND %d%%"),
            fPct, d->Career.FuelLiters, d->Career.FuelCapacityLiters, cPct);
        txtRight(mx + mw - 28.f, my + 50.f, headStats, .82f, soft);

        // Tab Bar
        const float tabY = my + 78.f;
        const float tabW = 394.f;
        const float tabH = 36.f;
        const bool bTab0 = d->BoardTab == 0;
        const bool bTab1 = d->BoardTab == 1;

        rect(mx + 28.f, tabY, tabW, tabH, bTab0 ? inkCard : FLinearColor(.008f, .014f, .016f, .70f));
        rect(mx + 28.f, tabY + tabH - 3.f, tabW, 3.f, bTab0 ? gold : divider);
        txtCenter(mx + 28.f + tabW * 0.5f, tabY + 8.f, TEXT("[TAB]   1. FREIGHT BOARD"), .92f, bTab0 ? gold : muted);

        rect(mx + 438.f, tabY, tabW, tabH, bTab1 ? inkCard : FLinearColor(.008f, .014f, .016f, .70f));
        rect(mx + 438.f, tabY + tabH - 3.f, tabW, 3.f, bTab1 ? gold : divider);
        txtCenter(mx + 438.f + tabW * 0.5f, tabY + 8.f, TEXT("2. DIESEL & GARAGE"), .92f, bTab1 ? gold : muted);

        rect(mx + 28.f, my + 120.f, mw - 56.f, 1.f, divider);

        if(bTab0){
            // Tab 0: Freight Board
            if(d->Career.Stage == Haul::EJobStage::None){
                txt(mx + 28.f, my + 130.f, TEXT("AVAILABLE CONTRACTS   /   Press 1, 2, or 3 to accept (no deadlines)"), .86f, soft);
                const int32 count = FMath::Min(3, d->Career.Offers.Num());
                for(int32 i = 0; i < count; i++){
                    const auto& job = d->Career.Offers[i];
                    const float cy = my + 164.f + i * 106.f;
                    rect(mx + 28.f, cy, mw - 56.f, 94.f, inkCard);
                    rect(mx + 28.f, cy, 4.f, 94.f, gold);

                    txt(mx + 46.f, cy + 12.f, FString::Printf(TEXT("[%d]"), i + 1), 1.18f, gold);
                    txt(mx + 96.f, cy + 12.f, job.CargoName, 1.04f, cream);
                    const FString payLine = FString::Printf(TEXT("%s   +%s Rev"), *FormatMoney(job.BasePay), *FormatMoney(job.ReverseBonus));
                    txtRight(mx + mw - 44.f, cy + 12.f, payLine, 1.02f, good);

                    const FString routeLine = FString::Printf(TEXT("%s  ->  %s   (%.2f MI)"), *job.Origin, *job.Destination, job.DistanceMi);
                    txt(mx + 96.f, cy + 44.f, routeLine, .86f, soft);
                    txtRight(mx + mw - 44.f, cy + 44.f, TEXT("Pull-through or Reverse Bay"), .80f, muted);

                    const FString cargoLine = FString::Printf(TEXT("Payload: %s   |   48-ft Dry Van   |   Untimed"), *FormatPounds(job.CargoMassKg));
                    txt(mx + 96.f, cy + 68.f, cargoLine, .80f, muted);
                }
                txt(mx + 28.f, my + 492.f, TEXT("Drive to Millhaven Loading Bay (E) to load accepted freight, then unload at Riverton Paper Mill."), .82f, muted);
            }else{
                const auto& job = d->Career.ActiveJob;
                const bool bLoaded = d->Career.Stage == Haul::EJobStage::Loaded;
                const float cy = my + 138.f;
                rect(mx + 28.f, cy, mw - 56.f, 232.f, inkCard);
                rect(mx + 28.f, cy, 4.f, 232.f, bLoaded ? good : gold);

                txt(mx + 46.f, cy + 16.f, FString::Printf(TEXT("ACTIVE CONTRACT   #%d"), job.Id), .88f, gold);
                txtRight(mx + mw - 44.f, cy + 16.f, bLoaded ? TEXT("LOADED  /  EN ROUTE TO RIVERTON") : TEXT("ACCEPTED  /  LOAD AT MILLHAVEN BAY"), .86f, bLoaded ? good : gold);

                txt(mx + 46.f, cy + 48.f, job.CargoName, 1.32f, cream);
                const FString routeInfo = FString::Printf(TEXT("%s  ->  %s   (%.2f MI remaining)"), *job.Origin, *job.Destination, FMath::Max(0., d->RouteRemainingMi));
                txt(mx + 46.f, cy + 88.f, routeInfo, .92f, soft);

                const FString payloadInfo = FString::Printf(TEXT("Payload: %s     |     Base Pay: %s     |     Reverse Bay Bonus: +%s"),
                    *FormatPounds(job.CargoMassKg), *FormatMoney(job.BasePay), *FormatMoney(job.ReverseBonus));
                txt(mx + 46.f, cy + 122.f, payloadInfo, .88f, cream);

                rect(mx + 46.f, cy + 158.f, mw - 92.f, 1.f, divider);
                const FString nextStep = !d->RouteGuideText.IsEmpty()
                    ? FString::Printf(TEXT("NEXT STEP: %s"), *d->RouteGuideText)
                    : TEXT("NEXT STEP: Pull into Millhaven Loading Bay and press E");
                txt(mx + 46.f, cy + 176.f, nextStep, .92f, gold);

                // Cancel and Recovery action rows
                const float actY1 = my + 392.f;
                rect(mx + 28.f, actY1, mw - 56.f, 48.f, inkCard);
                rect(mx + 28.f, actY1, 4.f, 48.f, alert);
                txt(mx + 46.f, actY1 + 13.f, TEXT("[X]   Cancel Contract"), .94f, alert);
                txtRight(mx + mw - 44.f, actY1 + 14.f, TEXT("Clears active cargo with $0 pay and refreshes offers"), .82f, soft);

                const float actY2 = my + 452.f;
                rect(mx + 28.f, actY2, mw - 56.f, 48.f, inkCard);
                rect(mx + 28.f, actY2, 4.f, 48.f, gold);
                txt(mx + 46.f, actY2 + 13.f, TEXT("[B]   Roadside Recovery"), .94f, gold);
                const FString recCost = d->Career.Cash <= 0
                    ? TEXT("FREE town assist  /  keeps contract & cargo")
                    : FString::Printf(TEXT("Up to %s  /  tow + diesel, keeps contract"), *FormatMoney(FMath::Min(d->Career.Cash, Haul::MaxRecoveryCost)));
                txtRight(mx + mw - 44.f, actY2 + 14.f, recCost, .82f, soft);
            }
        }else{
            // Tab 1: Diesel & Garage
            const bool bAtService = Haul::InMillhavenServiceBay(d->GetActorLocation());
            const float banY = my + 130.f;
            rect(mx + 28.f, banY, mw - 56.f, 36.f, inkCard);
            rect(mx + 28.f, banY, 4.f, 36.f, bAtService ? good : gold);
            txt(mx + 44.f, banY + 8.f,
                bAtService
                    ? TEXT("PARKED AT MILLHAVEN DIESEL & SERVICE   /   Pumps, repairs, and upgrades ready")
                    : TEXT("AWAY FROM SERVICE BAY   /   Drive under Millhaven Diesel & Service canopy for [1]-[5]"),
                .84f, bAtService ? good : gold);

            const double capL = FMath::Max(1., d->Career.FuelCapacityLiters);
            const bool bFullTank = d->Career.FuelLiters >= capL * 0.995;
            const double needL = FMath::Max(0., capL - d->Career.FuelLiters);
            const int32 refuelCost = bFullTank ? 0 : FMath::Max(1, FMath::RoundToInt32(needL * Haul::DieselPricePerLiter));
            const int32 wearPct = FMath::RoundToInt32(FMath::Clamp(d->Career.Wear, 0., 1.) * 100.0);
            const bool bHealthy = d->Career.Wear <= 0.01;
            const int32 repairCost = bHealthy ? 0 : FMath::Max(Haul::MinRepairCost, FMath::RoundToInt32(Haul::FullRepairCost * d->Career.Wear));

            auto drawServiceRow = [&](int32 idx, const FString& keyTag, const FString& title, const FString& desc, const FString& rightLabel, FLinearColor accentCol, FLinearColor rightCol){
                const float rowY = my + 178.f + idx * 54.f;
                rect(mx + 28.f, rowY, mw - 56.f, 46.f, inkCard);
                rect(mx + 28.f, rowY, 4.f, 46.f, accentCol);
                txt(mx + 44.f, rowY + 12.f, keyTag, .96f, accentCol);
                txt(mx + 92.f, rowY + 6.f, title, .92f, cream);
                txt(mx + 92.f, rowY + 26.f, desc, .76f, muted);
                txtRight(mx + mw - 44.f, rowY + 12.f, rightLabel, .92f, rightCol);
            };

            drawServiceRow(
                0, TEXT("[1]"), TEXT("Refuel Diesel"),
                FString::Printf(TEXT("Fill tank to %.0f L  ($1.45/L, partial fill if low on cash)"), d->Career.FuelCapacityLiters),
                bFullTank ? TEXT("TANK FULL") : FString::Printf(TEXT("+%.0f L   %s"), needL, *FormatMoney(refuelCost)),
                bAtService ? gold : muted,
                bFullTank ? good : (bAtService ? gold : muted));

            drawServiceRow(
                1, TEXT("[2]"), TEXT("Repair Truck"),
                TEXT("Restore engine torque and braking power (partial repair if low on cash)"),
                bHealthy ? TEXT("100% HEALTHY") : FString::Printf(TEXT("%d%% wear   %s"), wearPct, *FormatMoney(repairCost)),
                bAtService ? gold : muted,
                bHealthy ? good : (bAtService ? gold : muted));

            const TArray<Haul::FUpgradeDef> upgrades = d->Career.GetUpgrades();
            struct FUpFallback { Haul::EUpgradeId Id; const TCHAR* Name; const TCHAR* Summary; int32 Cost; };
            const FUpFallback defaults[3] = {
                { Haul::EUpgradeId::Turbo, TEXT("Turbocharger"), TEXT("+20% climb torque, +12% fuel burn"), 650 },
                { Haul::EUpgradeId::HeavyBrakes, TEXT("Heavy Air Brakes"), TEXT("+18% stopping power"), 550 },
                { Haul::EUpgradeId::AuxTanks, TEXT("Auxiliary Fuel Tanks"), TEXT("675 L capacity (+50%)"), 500 }
            };
            for(int32 i = 0; i < 3; i++){
                const bool bHasDef = i < upgrades.Num();
                const Haul::EUpgradeId upId = bHasDef ? upgrades[i].Id : defaults[i].Id;
                const FString upName = bHasDef ? upgrades[i].Name : FString(defaults[i].Name);
                const FString upDesc = bHasDef ? upgrades[i].Summary : FString(defaults[i].Summary);
                const int32 upCost = bHasDef ? upgrades[i].Cost : defaults[i].Cost;
                const bool bOwned = (upId == Haul::EUpgradeId::Turbo && d->Career.HasTurbo)
                    || (upId == Haul::EUpgradeId::HeavyBrakes && d->Career.HasHeavyBrakes)
                    || (upId == Haul::EUpgradeId::AuxTanks && d->Career.HasAuxTanks);
                const bool bCanBuy = bAtService && !bOwned && d->Career.Cash >= upCost;
                drawServiceRow(
                    2 + i,
                    FString::Printf(TEXT("[%d]"), 3 + i),
                    upName,
                    upDesc,
                    bOwned ? TEXT("INSTALLED") : FormatMoney(upCost),
                    bOwned ? good : (bCanBuy ? gold : muted),
                    bOwned ? good : (bCanBuy ? cream : muted));
            }

            const FString recRight = d->Career.Cash <= 0
                ? TEXT("FREE (ASSIST)")
                : FString::Printf(TEXT("%s MAX"), *FormatMoney(FMath::Min(d->Career.Cash, Haul::MaxRecoveryCost)));
            drawServiceRow(
                5, TEXT("[B]"), TEXT("Roadside Recovery"),
                TEXT("Tow to safe checkpoint + emergency diesel (works anywhere, keeps active job)"),
                recRight,
                gold,
                gold);
        }

        // Modal Footer
        rect(mx + 28.f, my + 524.f, mw - 56.f, 1.f, divider);
        txt(mx + 28.f, my + 540.f, TEXT("TAB   Switch Tab       |       J / ESC   Close"), .94f, gold);
        txtRight(mx + mw - 28.f, my + 542.f, TEXT("Career auto-saves at checkpoints"), .82f, soft);

        // In-modal live action feedback toast cleanly below the modal frame
        if(d->NoticeTime > 0 && !d->Notice.IsEmpty()){
            const float toastScale = .90f;
            const float toastW = FMath::Clamp(textW(d->Notice, toastScale) + 44.f, 320.f, mw);
            const float toastX = w * 0.5f - toastW * 0.5f;
            const float toastY = my + mh + 14.f;
            rect(toastX, toastY, toastW, 40.f, ink);
            rect(toastX, toastY, 4.f, 40.f, gold);
            rect(toastX + toastW - 4.f, toastY, 4.f, 40.f, gold);
            txtCenter(w * 0.5f, toastY + 10.f, d->Notice, toastScale, cream);
        }
    }

    // 7. Pause / Controls Overlay
    if(!d->ShowHelp) return;
    rect(0.f, 0.f, w, h, FLinearColor(.002f, .005f, .007f, .58f));
    const float pw = 760.f, ph = 684.f;
    const float a = w * 0.5f - pw * 0.5f;
    const float b = h * 0.5f - ph * 0.5f;
    rect(a, b, pw, ph, ink);
    rect(a, b, pw, 4.f, gold);
    txt(a + 34.f, b + 20.f, TEXT("THE LAST HAUL"), 1.85f, cream);
    txt(a + 34.f, b + 62.f, TEXT("MILLHAVEN  -  RIVERTON    /    FREIGHT, FUEL & GARAGE      PAUSED"), .90f, gold);
    const TCHAR* rows[][3] = {
        {TEXT("Accelerate / brake"), TEXT("W / S"), TEXT("RT / LT")},
        {TEXT("Steer"), TEXT("A / D"), TEXT("Left stick")},
        {TEXT("Drive / reverse at rest"), TEXT("V"), TEXT("B")},
        {TEXT("Parking brake"), TEXT("Space"), TEXT("A")},
        {TEXT("Freight Board / Garage (stopped)"), TEXT("J"), TEXT("View / Back")},
        {TEXT("Load / unload / service at bay"), TEXT("E"), TEXT("")},
        {TEXT("Roadside recovery"), TEXT("B"), TEXT("")},
        {TEXT("Empty / loaded van (free drive)"), TEXT("L"), TEXT("D-Pad Up")},
        {TEXT("Hitch / unhitch (stopped)"), TEXT("T"), TEXT("D-Pad Down")},
        {TEXT("Cab / chase camera"), TEXT("C"), TEXT("X")},
        {TEXT("Look around"), TEXT("Hold right mouse"), TEXT("Right stick")},
        {TEXT("Center view"), TEXT("F"), TEXT("Click right stick")},
        {TEXT("Reset / recover truck"), TEXT("R"), TEXT("Y")},
        {TEXT("Engine on / off"), TEXT("I at rest"), TEXT("")},
        {TEXT("Mirror zoom / HUD"), TEXT("M / H"), TEXT("")}
    };
    for(int i = 0; i < 15; i++){
        const float yy = b + 104.f + i * 33.f;
        txt(a + 34.f, yy, rows[i][0], .94f, soft);
        txt(a + 390.f, yy, rows[i][1], .94f, cream);
        txt(a + 575.f, yy, rows[i][2], .94f, cream);
    }
    rect(a + 34.f, b + 612.f, pw - 68.f, 1.f, Haul::Paint(0x576660));
    txt(a + 34.f, b + 634.f, TEXT("ESC / START    Resume"), 1.04f, gold);
    txt(a + 575.f, b + 634.f, TEXT("Q    Quit game"), 1.04f, cream);
}
