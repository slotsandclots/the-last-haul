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

FString FormatClock(double Hours)
{
    double Wrapped = FMath::Fmod(Hours, 24.0);
    if(Wrapped < 0.0) Wrapped += 24.0;
    int32 TotalMinutes = FMath::RoundToInt32(Wrapped * 60.0) % (24 * 60);
    if(TotalMinutes < 0) TotalMinutes += 24 * 60;
    return FString::Printf(TEXT("%02d:%02d"), TotalMinutes / 60, TotalMinutes % 60);
}

FString ShortWeatherTag(Haul::EWeatherType Weather)
{
    switch(Weather){
    case Haul::EWeatherType::Fog:  return TEXT("FOG");
    case Haul::EWeatherType::Rain: return TEXT("RAIN");
    default:                       return TEXT("CLEAR");
    }
}

FLinearColor StockBandColor(
    Haul::EStockBand Band,
    const FLinearColor& AlertCol,
    const FLinearColor& GoldCol,
    const FLinearColor& CreamCol,
    const FLinearColor& GoodCol)
{
    switch(Band){
    case Haul::EStockBand::Critical: return AlertCol;
    case Haul::EStockBand::Low:      return GoldCol;
    case Haul::EStockBand::Surplus:  return GoodCol;
    default:                         return CreamCol;
    }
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
    const FString clockStr = FormatClock(d->Career.TimeOfDayHours);
    const bool bKmh = d->Career.UseKmh;
    const double distScale = bKmh ? 1.609344 : 1.0;
    const TCHAR* distUnit = bKmh ? TEXT("KM") : TEXT("MI");
    const bool bFlatbed = d->Career.CurrentTrailer == Haul::ETrailerType::Flatbed;

    if(d->ShowHUD){
        // 1. Top-Left Route Adviser & Regional Status Strip (stays cleanly above left side mirror)
        const bool bOnJob = d->Career.Stage != Haul::EJobStage::None;
        const FString cashStr = FormatMoney(d->Career.Cash);
        const FString jobsStr = FString::Printf(TEXT("%d DONE"), d->Career.CompletedJobs);
        const FString relStr = FString::Printf(TEXT("REL %d"), d->Career.Reliability);
        const FString envStr = d->HeadlightsOn
            ? FString::Printf(TEXT("%s  %s  LIGHTS ON"), *clockStr, *ShortWeatherTag(d->Career.Weather))
            : FString::Printf(TEXT("%s  %s"), *clockStr, *ShortWeatherTag(d->Career.Weather));
        const FLinearColor envCol = d->HeadlightsOn
            ? gold
            : (d->Career.Weather == Haul::EWeatherType::Clear ? soft : cream);

        const FString stageBadge = !bOnJob
            ? TEXT("FREE DRIVE")
            : (d->Career.Stage == Haul::EJobStage::Accepted ? TEXT("PICKUP BAY") : TEXT("LOADED HAUL"));
        const FLinearColor stageCol = !bOnJob
            ? muted
            : (d->Career.Stage == Haul::EJobStage::Accepted ? gold : good);

        const FString activeDest = !d->Career.ActiveJob.Destination.IsEmpty()
            ? d->Career.ActiveJob.Destination
            : Haul::FCareerState::FacilityName(d->Career.ActiveJob.DestId);
        const FString contractLine = bOnJob
            ? FString::Printf(TEXT("CONTRACT: %s -> %s"), *d->Career.ActiveJob.CargoName, *activeDest)
            : TEXT("");
        const FString guideLine = !d->RouteGuideText.IsEmpty()
            ? d->RouteGuideText
            : TEXT("FREE DRIVE   /   J for Freight Board");
        const FString remStr = bOnJob
            ? FString::Printf(TEXT("%.2f %s"), FMath::Max(0., d->RouteRemainingMi) * distScale, distUnit)
            : TEXT("");

        const float cashW = textW(cashStr, 1.04f);
        const float jobsW = textW(jobsStr, .82f);
        const float relW = textW(relStr, .82f);
        const float topRowMinW = 16.f + cashW + 14.f + jobsW + 14.f + relW + 24.f + textW(envStr, .82f) + 14.f;
        const float contractW = bOnJob
            ? (16.f + textW(contractLine, .82f) + 20.f + textW(stageBadge, .80f) + 14.f)
            : 0.f;
        const float guideW = bOnJob
            ? (16.f + textW(guideLine, .82f) + 20.f + textW(remStr, .86f) + 14.f)
            : (16.f + textW(guideLine, .82f) + 20.f + textW(stageBadge, .80f) + 14.f);
        const float advW = FMath::Clamp(FMath::Max3(topRowMinW, contractW, guideW), 460.f, 720.f);
        const float advH = bOnJob ? 94.f : 64.f;
        const float ax = 22.f, ay = 20.f;

        rect(ax, ay, advW, advH, ink);
        rect(ax, ay, 4.f, advH, bOnJob ? gold : soft);

        const float jobsX = ax + 16.f + cashW + 14.f;
        const float relX = jobsX + jobsW + 14.f;
        txt(ax + 16.f, ay + 6.f, cashStr, 1.04f, gold);
        txt(jobsX, ay + 9.f, jobsStr, .82f, soft);
        txt(relX, ay + 9.f, relStr, .82f, d->Career.Reliability >= 115 ? good : soft);
        txtRight(ax + advW - 14.f, ay + 9.f, envStr, .82f, envCol);

        rect(ax + 14.f, ay + 33.f, advW - 28.f, 1.f, divider);
        if(bOnJob){
            txt(ax + 16.f, ay + 39.f, contractLine, .82f, cream);
            txtRight(ax + advW - 14.f, ay + 40.f, stageBadge, .80f, stageCol);
            txt(ax + 16.f, ay + 64.f, guideLine, .82f, gold);
            txtRight(ax + advW - 14.f, ay + 63.f, remStr, .86f, cream);
        }else{
            txt(ax + 16.f, ay + 40.f, guideLine, .82f, soft);
            txtRight(ax + advW - 14.f, ay + 41.f, stageBadge, .80f, stageCol);
        }

        // 1b. VT 14 Overweight Bridge Warning Strip (below top-center, clear of Route Adviser & Receipt)
        if(!bModalOpen && d->OverweightBridgeWarning){
            const FString warnText = TEXT("VT 14 BRIDGE OVERWEIGHT (72,000 LB MAX)   /   USE US 2 VALLEY");
            const float warnScale = .90f;
            const float wbW = FMath::Clamp(textW(warnText, warnScale) + 48.f, 480.f, 760.f);
            const float wbX = w * 0.5f - wbW * 0.5f;
            const float wbY = 122.f;
            rect(wbX, wbY, wbW, 40.f, warnInk);
            rect(wbX, wbY, wbW, 2.f, gold);
            rect(wbX, wbY, 4.f, 40.f, alert);
            rect(wbX + wbW - 4.f, wbY, 4.f, 40.f, alert);
            txtCenter(w * 0.5f, wbY + 11.f, warnText, warnScale, cream);
        }

        // 2. Lower-Right Instrument Cluster
        rect(rx, ry, cardW, 93.f, ink);
        rect(rx, ry, 4.f, 93.f, gold);
        const double speedMph = fabs(d->Speed) * 2.23694;
        const FString speedStr = FString::Printf(TEXT("%02d"), FMath::RoundToInt32(bKmh ? speedMph * 1.609344 : speedMph));
        txt(rx + 17.f, ry + 6.f, speedStr, 2.6f, cream);
        // Unit label normally sits at rx + 92; it slides right only if a three-digit km/h reading needs the room
        const float unitX = FMath::Max(rx + 92.f, rx + 17.f + textW(speedStr, 2.6f) + 8.f);
        if(d->HeadlightsOn){
            const FString lightTag = TEXT("LIGHTS");
            const float pillW = textW(lightTag, .66f) + 14.f;
            rect(unitX, ry + 7.f, pillW, 17.f, FLinearColor(.12f, .08f, .02f, .92f));
            rect(unitX, ry + 7.f, 2.f, 17.f, gold);
            txt(unitX + 7.f, ry + 8.f, lightTag, .66f, gold);
        }
        txt(unitX, ry + 28.f, bKmh ? TEXT("KM/H") : TEXT("MPH"), .95f, soft);
        const FString gear = d->Parked ? TEXT("PARK") : d->Reverse ? TEXT("R") : FString::Printf(TEXT("D%d"), d->Gear);
        txtRight(rx + cardW - 18.f, ry + (d->Parked ? 18.f : 10.f), gear, d->Parked ? 1.25f : 1.95f, gold);
        const float rpmBarW = cardW - 38.f;
        rect(rx + 19.f, ry + 59.f, rpmBarW, 3.f, Haul::Paint(0x4b5857));
        rect(rx + 19.f, ry + 59.f, static_cast<float>(FMath::Clamp(d->Rpm, 0., 2260.) / 2260.) * rpmBarW, 3.f, gold);
        txt(rx + 18.f, ry + 66.f, FString::Printf(TEXT("%4d RPM"), FMath::RoundToInt32(d->Rpm)), .91f, cream);
        txtRight(rx + cardW - 18.f, ry + 66.f, FString::Printf(TEXT("%.2f %s"), d->Distance / 1609.344 * distScale, distUnit), .91f, soft);

        // Fuel & Condition horizontal bar strip directly above main instrument card
        const float fy = ry - 50.f;
        const double fuelCap = FMath::Max(1., d->Career.FuelCapacityLiters);
        const double fuelFrac = FMath::Clamp(d->Career.FuelLiters / fuelCap, 0., 1.);
        const int32 fuelPct = FMath::RoundToInt32(fuelFrac * 100.0);
        const bool bFuelOut = d->FuelEmpty || d->Career.FuelLiters <= 0.01;
        const bool bFuelLow = !bFuelOut && fuelFrac < 0.20;
        const FLinearColor fuelCol = bFuelOut ? alert : (bFuelLow ? gold : good);
        const int32 rangeDist = FMath::Max(0, FMath::RoundToInt32(d->Career.EstimatedRangeMiles(d->CurrentGrossKg) * distScale));
        const FString fuelText = bFuelOut
            ? TEXT("EMPTY")
            : FString::Printf(TEXT("%d%%  ~%d %s"), fuelPct, rangeDist, distUnit);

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
        const FString rigLabel = !d->TrailerAttached
            ? TEXT("TRACTOR ONLY")
            : bFlatbed
                ? (d->TrailerLoaded ? TEXT("LOADED FLATBED") : TEXT("EMPTY FLATBED"))
                : (d->TrailerLoaded ? TEXT("LOADED VAN") : TEXT("EMPTY VAN"));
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
            tagY -= 34.f;
        }

        // Cab radio tag: top of the lower-right stack, right edge flush with the cluster, hidden when the radio is off
        if(d->Career.Radio != Haul::ERadioStation::Off){
            const FString callSign = d->Career.Radio == Haul::ERadioStation::NorthCountryAM
                ? TEXT("WNCR")
                : (d->Career.Radio == Haul::ERadioStation::ValleyClassics ? TEXT("WVLY") : TEXT("NOAA"));
            const FString nowPlaying = d->RadioNowPlaying().Left(40);
            const float radioScale = .72f;
            const float callW = textW(callSign, radioScale);
            const float playW = nowPlaying.IsEmpty() ? 0.f : (12.f + textW(nowPlaying, radioScale));
            const float radioW = 14.f + callW + playW + 12.f;
            const float radioX = rx + cardW - radioW;
            rect(radioX, tagY + 4.f, radioW, 24.f, ink);
            rect(radioX, tagY + 4.f, 4.f, 24.f, soft);
            txt(radioX + 14.f, tagY + 8.f, callSign, radioScale, gold);
            if(!nowPlaying.IsEmpty()){
                txt(radioX + 14.f + callW + 12.f, tagY + 8.f, nowPlaying, radioScale, soft);
            }
        }

        // 3. Contextual Bay / Roadside Assist Prompt Banner (bottom-center, cleanly above lower-left notice bar)
        if(!bModalOpen && !d->BayPrompt.IsEmpty()){
            const float promptScale = .92f;
            const float bw = FMath::Clamp(textW(d->BayPrompt, promptScale) + 46.f, 340.f, 780.f);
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
                            : TEXT("W/S Drive   A/D Steer   J Dispatch   E Bay/Assist   K Lights   ESC Controls");
            const float hintScale = .90f;
            const float boxW = FMath::Clamp(textW(msg, hintScale) + 34.f, 260.f, rx - 44.f);
            rect(22.f, h - 68.f, boxW, 44.f, bShowEmptyAlert ? warnInk : ink);
            rect(22.f, h - 68.f, 4.f, 44.f, bShowEmptyAlert ? alert : gold);
            txt(38.f, h - 56.f, msg, hintScale, bShowEmptyAlert ? alert : cream);
        }
    }

    // 6. Stationary Regional Dispatch & Garage Overlay (900 x 630 centered)
    if(d->ShowBoard && !d->ShowHelp){
        rect(0.f, 0.f, w, h, FLinearColor(.002f, .005f, .007f, .64f));
        const float mw = 900.f, mh = 630.f;
        const float mx = w * 0.5f - mw * 0.5f;
        const float my = h * 0.5f - mh * 0.5f;
        rect(mx, my, mw, mh, ink);
        rect(mx, my, mw, 4.f, gold);

        // Header: title + upgrades + cash/jobs/reliability + fuel/cond/weather
        txt(mx + 28.f, my + 14.f, TEXT("NORTH COUNTRY DISPATCH & GARAGE"), 1.36f, cream);

        TArray<FString> ownedNames;
        if(d->Career.HasTurbo) ownedNames.Add(TEXT("Turbo"));
        if(d->Career.HasHeavyBrakes) ownedNames.Add(TEXT("Heavy Brakes"));
        if(d->Career.HasAuxTanks) ownedNames.Add(TEXT("Aux Tanks"));
        const FString upLine = ownedNames.Num() > 0
            ? FString::Printf(TEXT("UPGRADES: %s"), *FString::Join(ownedNames, TEXT(", ")))
            : TEXT("UPGRADES: Stock tractor");
        txt(mx + 28.f, my + 48.f, upLine, .80f, ownedNames.Num() > 0 ? good : muted);

        const FString headCash = FString::Printf(TEXT("%s   |   %d JOBS   |   REL %d"),
            *FormatMoney(d->Career.Cash), d->Career.CompletedJobs, d->Career.Reliability);
        txtRight(mx + mw - 28.f, my + 16.f, headCash, 1.00f, gold);
        const int32 fPct = FMath::RoundToInt32(FMath::Clamp(d->Career.FuelLiters / FMath::Max(1., d->Career.FuelCapacityLiters), 0., 1.) * 100.0);
        const int32 cPct = FMath::RoundToInt32(FMath::Clamp(1.0 - d->Career.Wear, 0., 1.) * 100.0);
        const FString headStats = FString::Printf(TEXT("FUEL %d%% (%.0f/%.0f L)  |  COND %d%%  |  %s %s"),
            fPct, d->Career.FuelLiters, d->Career.FuelCapacityLiters, cPct, *clockStr, *Haul::FCareerState::WeatherName(d->Career.Weather));
        txtRight(mx + mw - 28.f, my + 48.f, headStats, .80f, soft);

        // Tab Bar
        const float tabY = my + 74.f;
        const float tabW = 272.f;
        const float tabH = 34.f;
        const bool bTab1 = d->BoardTab == 1;
        const bool bTab2 = d->BoardTab == 2;
        const bool bTab0 = !bTab1 && !bTab2;

        const TCHAR* tabNames[3] = { TEXT("1. FREIGHT BOARD"), TEXT("2. DIESEL & GARAGE"), TEXT("3. OPTIONS") };
        const bool tabActive[3] = { bTab0, bTab1, bTab2 };
        for(int32 t = 0; t < 3; t++){
            const float tabX = mx + 28.f + t * (tabW + 14.f);
            rect(tabX, tabY, tabW, tabH, tabActive[t] ? inkCard : FLinearColor(.008f, .014f, .016f, .70f));
            rect(tabX, tabY + tabH - 3.f, tabW, 3.f, tabActive[t] ? gold : divider);
            txtCenter(tabX + tabW * 0.5f, tabY + 7.f, tabNames[t], .90f, tabActive[t] ? gold : muted);
        }

        rect(mx + 28.f, my + 114.f, mw - 56.f, 1.f, divider);

        auto drawBoardRow = [&](float rowY, float rowH, const FString& keyTag, const FString& title, const FString& desc, const FString& rightLabel, FLinearColor accentCol, FLinearColor rightCol){
            const float pad = (rowH - 52.f) * 0.5f;
            rect(mx + 28.f, rowY, mw - 56.f, rowH, inkCard);
            rect(mx + 28.f, rowY, 4.f, rowH, accentCol);
            txt(mx + 44.f, rowY + 14.f + pad, keyTag, .96f, accentCol);
            txt(mx + 92.f, rowY + 7.f + pad, title, .92f, cream);
            txt(mx + 92.f, rowY + 29.f + pad, desc, .76f, muted);
            txtRight(mx + mw - 44.f, rowY + 14.f + pad, rightLabel, .92f, rightCol);
        };

        if(bTab0){
            // Tab 0: Regional Industry Bar (Millhaven / Riverton Parts & Paper / Pine Creek)
            const float indY = my + 120.f;
            rect(mx + 28.f, indY, mw - 56.f, 30.f, inkCard);
            rect(mx + 28.f, indY, 4.f, 30.f, soft);

            const float indScale = .78f;
            const FString millBand = Haul::FCareerState::StockBandName(d->Career.MillhavenStock);
            const FString rivPartsBand = Haul::FCareerState::StockBandName(d->Career.RivertonPartsStock);
            const FString rivPaperBand = Haul::FCareerState::StockBandName(d->Career.RivertonPaperStock);
            const FString pineBand = Haul::FCareerState::StockBandName(d->Career.PineCreekTimberStock);

            const FLinearColor millCol = StockBandColor(d->Career.MillhavenStock, alert, gold, cream, good);
            const FLinearColor rivPartsCol = StockBandColor(d->Career.RivertonPartsStock, alert, gold, cream, good);
            const FLinearColor rivPaperCol = StockBandColor(d->Career.RivertonPaperStock, alert, gold, cream, good);
            const FLinearColor pineCol = StockBandColor(d->Career.PineCreekTimberStock, alert, gold, cream, good);

            const FString millPrefix = TEXT("MILLHAVEN: ");
            txt(mx + 44.f, indY + 7.f, millPrefix, indScale, muted);
            txt(mx + 44.f + textW(millPrefix, indScale), indY + 7.f, millBand, indScale, millCol);

            const FString rivP1 = TEXT("RIVERTON PARTS: ");
            const FString rivP2 = TEXT(" / PAPER: ");
            const float rivTotalW = textW(rivP1, indScale) + textW(rivPartsBand, indScale) + textW(rivP2, indScale) + textW(rivPaperBand, indScale);
            float rivX = mx + mw * 0.5f - rivTotalW * 0.5f;
            txt(rivX, indY + 7.f, rivP1, indScale, muted);
            rivX += textW(rivP1, indScale);
            txt(rivX, indY + 7.f, rivPartsBand, indScale, rivPartsCol);
            rivX += textW(rivPartsBand, indScale);
            txt(rivX, indY + 7.f, rivP2, indScale, muted);
            rivX += textW(rivP2, indScale);
            txt(rivX, indY + 7.f, rivPaperBand, indScale, rivPaperCol);

            const FString pinePrefix = TEXT("PINE CREEK: ");
            const float pineRightX = mx + mw - 44.f;
            const float pineBandW = textW(pineBand, indScale);
            txt(pineRightX - pineBandW, indY + 7.f, pineBand, indScale, pineCol);
            txt(pineRightX - pineBandW - textW(pinePrefix, indScale), indY + 7.f, pinePrefix, indScale, muted);

            if(d->Career.Stage == Haul::EJobStage::None){
                txt(mx + 28.f, my + 158.f, TEXT("REGIONAL CONTRACTS   /   Press 1-4 to accept (no deadlines)"), .82f, soft);
                const int32 count = FMath::Min(4, d->Career.Offers.Num());
                for(int32 i = 0; i < count; i++){
                    const auto& job = d->Career.Offers[i];
                    const float cy = my + 184.f + i * 90.f;
                    const FLinearColor cardAccent = job.IsReturnHaul ? good : (job.HeavyRouteOnly ? alert : gold);
                    rect(mx + 28.f, cy, mw - 56.f, 82.f, inkCard);
                    rect(mx + 28.f, cy, 4.f, 82.f, cardAccent);

                    txt(mx + 44.f, cy + 8.f, FString::Printf(TEXT("[%d]"), i + 1), 1.12f, gold);
                    txt(mx + 88.f, cy + 8.f, job.CargoName, .96f, cream);
                    const FString payLine = job.ReverseBonus > 0
                        ? FString::Printf(TEXT("%s   +%s Bonus"), *FormatMoney(job.BasePay), *FormatMoney(job.ReverseBonus))
                        : FormatMoney(job.BasePay);
                    txtRight(mx + mw - 44.f, cy + 8.f, payLine, .96f, good);

                    bool bFlatbedBadgeOnTitle = false;
                    const FString flatbedBadge = TEXT("[FLATBED SUPPLIED]");
                    if(job.TrailerType == Haul::ETrailerType::Flatbed){
                        // Sits beside the cargo name so it never meets the right-hand badge or bonus note
                        const float fbX = mx + 88.f + textW(job.CargoName, .96f) + 16.f;
                        const float payLeft = mx + mw - 44.f - textW(payLine, .96f);
                        if(fbX + textW(flatbedBadge, .78f) + 16.f <= payLeft){
                            txt(fbX, cy + 11.f, flatbedBadge, .78f, gravelCol);
                            bFlatbedBadgeOnTitle = true;
                        }
                    }

                    const FString origName = !job.Origin.IsEmpty() ? job.Origin : Haul::FCareerState::FacilityName(job.OriginId);
                    const FString destName = !job.Destination.IsEmpty() ? job.Destination : Haul::FCareerState::FacilityName(job.DestId);
                    const FString routeLine = FString::Printf(TEXT("%s  ->  %s   (%.2f %s)"), *origName, *destName, job.DistanceMi * distScale, distUnit);
                    txt(mx + 88.f, cy + 34.f, routeLine, .80f, soft);

                    FString badgeText = TEXT("Pull-through Bay");
                    FLinearColor badgeCol = muted;
                    if(job.HeavyRouteOnly){
                        badgeText = TEXT("[US 2 ONLY - >72K LB]");
                        badgeCol = alert;
                    }else if(job.IsReturnHaul){
                        badgeText = TEXT("[RETURN HAUL]");
                        badgeCol = good;
                    }else if(job.DestId == Haul::EFacilityId::Riverton){
                        badgeText = TEXT("Pull-through or Reverse Bay");
                        badgeCol = muted;
                    }
                    txtRight(mx + mw - 44.f, cy + 35.f, badgeText, .78f, badgeCol);

                    const FString dispName = !job.Dispatcher.IsEmpty() ? job.Dispatcher : TEXT("Regional Dispatch");
                    const FString cargoLine = FString::Printf(TEXT("%s  |  %s  |  Untimed"),
                        *FormatPounds(job.CargoMassKg), *dispName);
                    txt(mx + 88.f, cy + 56.f, cargoLine, .76f, muted);
                    if(job.TrailerType == Haul::ETrailerType::Flatbed && !bFlatbedBadgeOnTitle){
                        // Fallback for a very long cargo name: badge follows the payload line instead
                        txt(mx + 88.f + textW(cargoLine, .76f) + 14.f, cy + 56.f, flatbedBadge, .76f, gravelCol);
                    }

                    FString marketNote;
                    FLinearColor noteCol = muted;
                    if(job.HeavyRouteOnly){
                        marketNote = TEXT("Avoid VT 14 Bridge (72K LB max)");
                        noteCol = gold;
                    }else if(job.IsReturnHaul && d->Career.RivertonPaperStock >= Haul::EStockBand::Normal){
                        marketNote = TEXT("Paper boost (+$90) active");
                        noteCol = good;
                    }else if(job.DestId == Haul::EFacilityId::Riverton && d->Career.RivertonPartsStock <= Haul::EStockBand::Low){
                        marketNote = TEXT("Parts shortage bonus");
                        noteCol = gold;
                    }else if(job.OriginId == Haul::EFacilityId::PineCreek && d->Career.MillhavenStock <= Haul::EStockBand::Low){
                        marketNote = TEXT("Millhaven shortage bonus");
                        noteCol = gold;
                    }
                    if(!marketNote.IsEmpty()){
                        txtRight(mx + mw - 44.f, cy + 57.f, marketNote, .74f, noteCol);
                    }
                }
                txt(mx + 28.f, my + 546.f, TEXT("Load at Origin bay (E), unload at Destination (E).   Keys: K Lights  /  G Weather  /  N Time"), .78f, muted);
            }else{
                const auto& job = d->Career.ActiveJob;
                const bool bLoaded = d->Career.Stage == Haul::EJobStage::Loaded;
                const FString origName = !job.Origin.IsEmpty() ? job.Origin : Haul::FCareerState::FacilityName(job.OriginId);
                const FString destName = !job.Destination.IsEmpty() ? job.Destination : Haul::FCareerState::FacilityName(job.DestId);
                const FString dispName = !job.Dispatcher.IsEmpty() ? job.Dispatcher : TEXT("Regional Dispatch");
                const float cy = my + 162.f;
                rect(mx + 28.f, cy, mw - 56.f, 242.f, inkCard);
                rect(mx + 28.f, cy, 4.f, 242.f, bLoaded ? good : gold);

                FString jobHeader = FString::Printf(TEXT("ACTIVE CONTRACT   #%d"), job.Id);
                if(job.HeavyRouteOnly) jobHeader += TEXT("   [US 2 ONLY - >72K LB]");
                else if(job.IsReturnHaul) jobHeader += TEXT("   [RETURN HAUL]");
                txt(mx + 46.f, cy + 16.f, jobHeader, .86f, job.HeavyRouteOnly ? alert : gold);

                const FString statusStr = bLoaded
                    ? FString::Printf(TEXT("LOADED  /  EN ROUTE TO %s"), *destName.ToUpper())
                    : FString::Printf(TEXT("ACCEPTED  /  LOAD AT %s"), *origName.ToUpper());
                txtRight(mx + mw - 44.f, cy + 16.f, statusStr, .82f, bLoaded ? good : gold);

                txt(mx + 46.f, cy + 46.f, job.CargoName, 1.28f, cream);
                const bool bJobFlatbed = job.TrailerType == Haul::ETrailerType::Flatbed;
                const FString equipLine = bJobFlatbed
                    ? FString::Printf(TEXT("TRAILER: %s   [FLATBED SUPPLIED]"), *Haul::FCareerState::TrailerName(job.TrailerType))
                    : FString::Printf(TEXT("TRAILER: %s"), *Haul::FCareerState::TrailerName(job.TrailerType));
                if(mx + 46.f + textW(job.CargoName, 1.28f) + 20.f <= mx + mw - 44.f - textW(equipLine, .80f)){
                    txtRight(mx + mw - 44.f, cy + 54.f, equipLine, .80f, bJobFlatbed ? gravelCol : muted);
                }
                const FString routeInfo = FString::Printf(TEXT("%s  ->  %s   (%.2f %s remaining)   |   Dispatch: %s"),
                    *origName, *destName, FMath::Max(0., d->RouteRemainingMi) * distScale, distUnit, *dispName);
                txt(mx + 46.f, cy + 84.f, routeInfo, .86f, soft);

                const FString payloadInfo = FString::Printf(TEXT("Payload: %s     |     Base Pay: %s     |     Bay Bonus: +%s"),
                    *FormatPounds(job.CargoMassKg), *FormatMoney(job.BasePay), *FormatMoney(job.ReverseBonus));
                txt(mx + 46.f, cy + 114.f, payloadInfo, .86f, cream);

                const FString routeRule = job.HeavyRouteOnly
                    ? TEXT("ROUTE RULE: Gross weight exceeds 72,000 lb VT 14 bridge limit - stay on US 2 Valley Highway")
                    : TEXT("ROUTE RULE: Legal on both US 2 Valley Highway and VT 14 Pine Ridge Cutoff (72,000 lb bridge)");
                txt(mx + 46.f, cy + 142.f, routeRule, .78f, job.HeavyRouteOnly ? alert : muted);

                rect(mx + 46.f, cy + 170.f, mw - 92.f, 1.f, divider);
                const FString nextStep = !d->RouteGuideText.IsEmpty()
                    ? FString::Printf(TEXT("NEXT STEP: %s"), *d->RouteGuideText)
                    : FString::Printf(TEXT("NEXT STEP: Pull into %s bay and press E"), bLoaded ? *destName : *origName);
                txt(mx + 46.f, cy + 188.f, nextStep, .90f, gold);

                // Cancel and Recovery action rows
                const float actY1 = my + 420.f;
                rect(mx + 28.f, actY1, mw - 56.f, 48.f, inkCard);
                rect(mx + 28.f, actY1, 4.f, 48.f, alert);
                txt(mx + 46.f, actY1 + 13.f, TEXT("[X]   Cancel Contract"), .92f, alert);
                txtRight(mx + mw - 44.f, actY1 + 14.f, TEXT("Clears active cargo with $0 pay and refreshes regional offers"), .80f, soft);

                const float actY2 = my + 480.f;
                rect(mx + 28.f, actY2, mw - 56.f, 48.f, inkCard);
                rect(mx + 28.f, actY2, 4.f, 48.f, gold);
                txt(mx + 46.f, actY2 + 13.f, TEXT("[B]   Roadside Recovery"), .92f, gold);
                const FString recCost = d->Career.Cash <= 0
                    ? TEXT("FREE town assist  /  keeps contract & cargo")
                    : FString::Printf(TEXT("Up to %s  /  tow + diesel, keeps contract"), *FormatMoney(FMath::Min(d->Career.Cash, Haul::MaxRecoveryCost)));
                txtRight(mx + mw - 44.f, actY2 + 14.f, recCost, .80f, soft);
            }
        }else if(bTab1){
            // Tab 1: Diesel & Garage (with Dale Kowalski loyalty discount status)
            const bool bAtService = Haul::InMillhavenServiceBay(d->GetActorLocation());
            const double discountFactor = d->Career.ServiceDiscountFactor();
            const bool bLoyaltyActive = d->Career.Reliability >= 115 || discountFactor < 0.999;

            const float banY = my + 122.f;
            rect(mx + 28.f, banY, mw - 56.f, 50.f, inkCard);
            rect(mx + 28.f, banY, 4.f, 50.f, bAtService ? good : gold);
            txt(mx + 44.f, banY + 6.f,
                bAtService
                    ? TEXT("PARKED AT MILLHAVEN DIESEL & SERVICE   /   Pumps, repairs, and upgrades ready")
                    : TEXT("AWAY FROM SERVICE BAY   /   Drive under Millhaven Diesel & Service canopy for [1]-[6]"),
                .82f, bAtService ? good : gold);
            const FString loyaltyLine = bLoyaltyActive
                ? FString::Printf(TEXT("DALE KOWALSKI: RELIABILITY %d   (10%% LOYALTY DISCOUNT ACTIVE ON DIESEL & REPAIRS)"), d->Career.Reliability)
                : FString::Printf(TEXT("DALE KOWALSKI: RELIABILITY %d   (115+ unlocks 10%% loyalty discount on diesel & repairs)"), d->Career.Reliability);
            txt(mx + 44.f, banY + 27.f, loyaltyLine, .78f, bLoyaltyActive ? good : soft);

            const double capL = FMath::Max(1., d->Career.FuelCapacityLiters);
            const bool bFullTank = d->Career.FuelLiters >= capL * 0.995;
            const double needL = FMath::Max(0., capL - d->Career.FuelLiters);
            const double effectiveDieselPrice = Haul::DieselPricePerLiter * discountFactor;
            const int32 refuelCost = d->Career.EstimatedRefuelCost();
            const int32 wearPct = FMath::RoundToInt32(FMath::Clamp(d->Career.Wear, 0., 1.) * 100.0);
            const bool bHealthy = d->Career.Wear <= 0.01;
            const int32 repairCost = d->Career.EstimatedRepairCost();

            // Seven rows ([1]-[6] and [B]) at a 54 px pitch, 48 px tall: my + 184 .. my + 556, above the footer rule at my + 572
            auto drawServiceRow = [&](int32 idx, const FString& keyTag, const FString& title, const FString& desc, const FString& rightLabel, FLinearColor accentCol, FLinearColor rightCol){
                drawBoardRow(my + 184.f + idx * 54.f, 48.f, keyTag, title, desc, rightLabel, accentCol, rightCol);
            };

            const FString fuelDesc = bLoyaltyActive
                ? FString::Printf(TEXT("Fill to %.0f L ($%.2f/L, 10%% loyalty discount; partial OK)"), d->Career.FuelCapacityLiters, effectiveDieselPrice)
                : FString::Printf(TEXT("Fill to %.0f L ($%.2f/L; partial fill if low on cash)"), d->Career.FuelCapacityLiters, Haul::DieselPricePerLiter);
            drawServiceRow(
                0, TEXT("[1]"), TEXT("Refuel Diesel"),
                fuelDesc,
                bFullTank ? TEXT("TANK FULL") : FString::Printf(TEXT("+%.0f L   %s"), needL, *FormatMoney(refuelCost)),
                bAtService ? gold : muted,
                bFullTank ? good : (bAtService ? gold : muted));

            const FString repairDesc = bLoyaltyActive
                ? TEXT("Restore torque & braking (10% loyalty discount; partial OK)")
                : TEXT("Restore torque & braking (partial repair if low on cash)");
            drawServiceRow(
                1, TEXT("[2]"), TEXT("Repair Truck"),
                repairDesc,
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
            // [6] Repaint: same price and rounding as FCareerState::Repaint
            const int32 repaintCost = FMath::RoundToInt32(static_cast<double>(Haul::RepaintCost) * discountFactor);
            const int32 paintNow = FMath::Clamp(d->Career.CabPaint, 0, Haul::CabPaintCount - 1);
            const int32 paintNext = (paintNow + 1) % Haul::CabPaintCount;
            const bool bCanPaint = bAtService && d->Career.Cash >= repaintCost;
            const FString paintDesc = FString::Printf(TEXT("Now: %s   ->   Next: %s%s"),
                *Haul::FCareerState::CabPaintDef(paintNow).Name,
                *Haul::FCareerState::CabPaintDef(paintNext).Name,
                discountFactor < 0.999 ? TEXT("   (10% loyalty discount)") : TEXT(""));
            drawServiceRow(
                5, TEXT("[6]"), TEXT("Repaint Cab"),
                paintDesc,
                FormatMoney(repaintCost),
                bCanPaint ? gold : muted,
                bCanPaint ? cream : muted);

            drawServiceRow(
                6, TEXT("[B]"), TEXT("Roadside Recovery"),
                TEXT("Tow to safe checkpoint + emergency diesel (works anywhere, keeps active job)"),
                recRight,
                gold,
                gold);
        }else{
            // Tab 2: Options (comfort settings only; nothing here touches pay or contracts)
            const float banY = my + 122.f;
            rect(mx + 28.f, banY, mw - 56.f, 40.f, inkCard);
            rect(mx + 28.f, banY, 4.f, 40.f, soft);
            txt(mx + 44.f, banY + 10.f, TEXT("CAB OPTIONS   /   Press 1-3 to change a setting"), .82f, soft);

            const Haul::ESteeringFeel feel = d->Career.SteeringFeel;
            const FString feelDesc = feel == Haul::ESteeringFeel::Gentle
                ? TEXT("Gentle: slower, calmer wheel")
                : (feel == Haul::ESteeringFeel::Quick
                    ? TEXT("Quick: faster wheel for tight yards")
                    : TEXT("Standard: balanced wheel response"));
            drawBoardRow(my + 176.f, 52.f, TEXT("[1]"), TEXT("Steering feel"), feelDesc,
                Haul::FCareerState::SteeringFeelName(feel).ToUpper(), gold, cream);

            drawBoardRow(my + 236.f, 52.f, TEXT("[2]"), TEXT("Speed units"),
                bKmh ? TEXT("Speed in km/h, distances in kilometres") : TEXT("Speed in mph, distances in miles"),
                bKmh ? TEXT("KM/H") : TEXT("MPH"), gold, cream);

            const int32 vol = FMath::Clamp(d->Career.RadioVolume, 0, Haul::MaxRadioVolume);
            const FString volLabel = vol <= 0 ? FString(TEXT("OFF")) : FString::Printf(TEXT("%d / %d"), vol, Haul::MaxRadioVolume);
            const FString radioDesc = FString::Printf(TEXT("Station: %s   /   O changes station"), *Haul::FCareerState::RadioName(d->Career.Radio));
            const float volRowY = my + 296.f;
            drawBoardRow(volRowY, 52.f, TEXT("[3]"), TEXT("Radio volume"), radioDesc, volLabel, gold, vol <= 0 ? muted : cream);
            const float segW = 16.f, segGap = 5.f;
            const float segRight = mx + mw - 44.f - textW(volLabel, .92f) - 16.f;
            for(int32 i = 0; i < Haul::MaxRadioVolume; i++){
                const float segX = segRight - (Haul::MaxRadioVolume - i) * (segW + segGap) + segGap;
                rect(segX, volRowY + 20.f, segW, 12.f, i < vol ? gold : barBg);
            }

            // Places found
            const bool bOverlook = d->Career.OverlookDiscovered;
            const float plY = my + 366.f;
            rect(mx + 28.f, plY, mw - 56.f, 52.f, inkCard);
            rect(mx + 28.f, plY, 4.f, 52.f, bOverlook ? good : muted);
            txt(mx + 44.f, plY + 7.f, bOverlook ? TEXT("PLACES FOUND 1/1") : TEXT("PLACES FOUND 0/1"), .86f, bOverlook ? good : soft);
            txt(mx + 44.f, plY + 29.f,
                bOverlook ? TEXT("KETTLE BROOK OVERLOOK   /   FOUND") : TEXT("???   /   Not yet found"),
                .76f, bOverlook ? cream : muted);

            txt(mx + 28.f, my + 546.f, TEXT("These options never change pay or contracts."), .78f, muted);
        }

        // Modal Footer
        rect(mx + 28.f, my + 572.f, mw - 56.f, 1.f, divider);
        txt(mx + 28.f, my + 588.f, TEXT("TAB   Switch Tab       |       J / ESC   Close"), .92f, gold);
        txtRight(mx + mw - 28.f, my + 590.f, TEXT("Career auto-saves at checkpoints"), .80f, soft);

        // In-modal live action feedback toast cleanly below the modal frame (clamped inside screen height)
        if(d->NoticeTime > 0 && !d->Notice.IsEmpty()){
            const float toastScale = .88f;
            const float toastW = FMath::Clamp(textW(d->Notice, toastScale) + 44.f, 320.f, mw);
            const float toastX = w * 0.5f - toastW * 0.5f;
            const float toastY = FMath::Min(my + mh + 12.f, h - 46.f);
            rect(toastX, toastY, toastW, 38.f, ink);
            rect(toastX, toastY, 4.f, 38.f, gold);
            rect(toastX + toastW - 4.f, toastY, 4.f, 38.f, gold);
            txtCenter(w * 0.5f, toastY + 9.f, d->Notice, toastScale, cream);
        }
    }

    // 7. Pause / Controls Overlay (20 rows cleanly inside 810 px height)
    if(!d->ShowHelp) return;
    rect(0.f, 0.f, w, h, FLinearColor(.002f, .005f, .007f, .58f));
    const float pw = 780.f, ph = 720.f;
    const float a = w * 0.5f - pw * 0.5f;
    const float b = h * 0.5f - ph * 0.5f;
    rect(a, b, pw, ph, ink);
    rect(a, b, pw, 4.f, gold);
    txt(a + 34.f, b + 16.f, TEXT("THE LAST HAUL"), 1.78f, cream);
    txt(a + 34.f, b + 56.f, TEXT("NORTH COUNTRY CORRIDOR    /    MILESTONE 6      PAUSED"), .88f, gold);
    rect(a + 34.f, b + 82.f, pw - 68.f, 1.f, divider);
    const TCHAR* rows[][3] = {
        {TEXT("Accelerate / brake"), TEXT("W / S"), TEXT("RT / LT")},
        {TEXT("Steer"), TEXT("A / D"), TEXT("Left stick")},
        {TEXT("Drive / reverse at rest"), TEXT("V"), TEXT("B")},
        {TEXT("Parking brake"), TEXT("Space"), TEXT("A")},
        {TEXT("Freight / Garage / Options board"), TEXT("J (stopped)"), TEXT("View / Back")},
        {TEXT("Board tab: Freight/Garage/Options"), TEXT("Tab"), TEXT("")},
        {TEXT("Load / unload / service / assist"), TEXT("E"), TEXT("")},
        {TEXT("Roadside recovery"), TEXT("B"), TEXT("")},
        {TEXT("Headlights on / off"), TEXT("K"), TEXT("")},
        {TEXT("Radio station (next / off)"), TEXT("O"), TEXT("")},
        {TEXT("Cycle weather (Clear/Fog/Rain)"), TEXT("G"), TEXT("")},
        {TEXT("Advance time of day"), TEXT("N"), TEXT("")},
        {TEXT("Empty / loaded van (free drive)"), TEXT("L"), TEXT("D-Pad Up")},
        {TEXT("Hitch / unhitch (stopped)"), TEXT("T"), TEXT("D-Pad Down")},
        {TEXT("Cab / chase camera"), TEXT("C"), TEXT("X")},
        {TEXT("Look around"), TEXT("Hold right mouse"), TEXT("Right stick")},
        {TEXT("Center view"), TEXT("F"), TEXT("Click right stick")},
        {TEXT("Reset / recover truck"), TEXT("R"), TEXT("Y")},
        {TEXT("Engine on / off"), TEXT("I at rest"), TEXT("")},
        {TEXT("Mirror zoom / HUD"), TEXT("M / H"), TEXT("")}
    };
    for(int i = 0; i < 20; i++){
        const float yy = b + 90.f + i * 28.f;
        txt(a + 34.f, yy, rows[i][0], .88f, soft);
        txt(a + 400.f, yy, rows[i][1], .88f, cream);
        txt(a + 585.f, yy, rows[i][2], .88f, cream);
    }
    rect(a + 34.f, b + 656.f, pw - 68.f, 1.f, Haul::Paint(0x576660));
    txt(a + 34.f, b + 674.f, TEXT("ESC / START    Resume"), 1.02f, gold);
    txt(a + 585.f, b + 674.f, TEXT("Q    Quit game"), 1.02f, cream);
}
