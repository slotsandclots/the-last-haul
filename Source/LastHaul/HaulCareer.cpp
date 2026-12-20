#include "HaulCareer.h"

#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace Haul
{
namespace
{
constexpr double EmptyRigMassKg = 14970.;
constexpr double ReferenceCargoKg = 17240.;
constexpr double EmptyLitersPerKm = 0.28;
constexpr double LoadedLitersPerKm = 0.42;
constexpr double IdleLitersPerSecond = 0.0012;
constexpr double WearPerKm = 0.008;
constexpr double CleanRunWearAllowance = 0.03;
constexpr double DamagePenaltyRate = 2.0;
constexpr double MaxDamagePenaltyFraction = 0.25;
constexpr double KmToMiles = 0.621371192;
constexpr double KgToPounds = 2.20462262;
constexpr double EconomyRecoveryIntervalHours = 2.0;

EStockBand StepStockUp(EStockBand Band)
{
    return static_cast<EStockBand>(FMath::Min(static_cast<int32>(EStockBand::Surplus), static_cast<int32>(Band) + 1));
}

EStockBand StepStockDown(EStockBand Band, EStockBand MinBand)
{
    return static_cast<EStockBand>(FMath::Max(static_cast<int32>(MinBand), static_cast<int32>(Band) - 1));
}

EStockBand CyclePineCreekStock(EStockBand Band)
{
    switch (Band)
    {
    case EStockBand::Surplus:
        return EStockBand::Normal;
    case EStockBand::Normal:
        return EStockBand::Low;
    case EStockBand::Low:
        return EStockBand::Normal;
    case EStockBand::Critical:
    default:
        return EStockBand::Low;
    }
}

EFacilityId InferFacilityIdFromName(const FString& Name, EFacilityId Fallback)
{
    if (Name.Contains(TEXT("Pine Creek"), ESearchCase::IgnoreCase))
    {
        return EFacilityId::PineCreek;
    }
    if (Name.Contains(TEXT("Riverton"), ESearchCase::IgnoreCase))
    {
        return EFacilityId::Riverton;
    }
    if (Name.Contains(TEXT("Millhaven"), ESearchCase::IgnoreCase))
    {
        return EFacilityId::Millhaven;
    }
    return Fallback;
}

EStockBand ParseStockBandField(const TSharedPtr<FJsonObject>& Root, const TCHAR* FieldName, EStockBand DefaultBand)
{
    int32 Raw = static_cast<int32>(DefaultBand);
    if (Root.IsValid() &&
        Root->TryGetNumberField(FieldName, Raw) &&
        Raw >= static_cast<int32>(EStockBand::Critical) &&
        Raw <= static_cast<int32>(EStockBand::Surplus))
    {
        return static_cast<EStockBand>(Raw);
    }
    return DefaultBand;
}

double NormalizeTimeOfDay(double Hours)
{
    if (!FMath::IsFinite(Hours))
    {
        return 10.5;
    }
    double Wrapped = FMath::Fmod(Hours, 24.);
    if (Wrapped < 0.)
    {
        Wrapped += 24.;
    }
    return Wrapped;
}

double BaseLitersPerKm(double GrossKg)
{
    const double LoadAlpha = FMath::Clamp((GrossKg - EmptyRigMassKg) / ReferenceCargoKg, 0., 1.35);
    return EmptyLitersPerKm + LoadAlpha * (LoadedLitersPerKm - EmptyLitersPerKm);
}

bool IsFiniteVector(const FVector& Vec)
{
    return FMath::IsFinite(Vec.X) && FMath::IsFinite(Vec.Y) && FMath::IsFinite(Vec.Z);
}

TSharedRef<FJsonObject> VectorToJson(const FVector& Vec)
{
    TSharedRef<FJsonObject> Obj = MakeShared<FJsonObject>();
    Obj->SetNumberField(TEXT("X"), Vec.X);
    Obj->SetNumberField(TEXT("Y"), Vec.Y);
    Obj->SetNumberField(TEXT("Z"), Vec.Z);
    return Obj;
}

bool JsonToVector(const TSharedPtr<FJsonObject>& Parent, const TCHAR* FieldName, FVector& OutVec)
{
    const TSharedPtr<FJsonObject>* SubObj = nullptr;
    if (!Parent.IsValid() || !Parent->TryGetObjectField(FieldName, SubObj) || !SubObj || !SubObj->IsValid())
    {
        return false;
    }

    double X = 0., Y = 0., Z = 0.;
    if (!(*SubObj)->TryGetNumberField(TEXT("X"), X) ||
        !(*SubObj)->TryGetNumberField(TEXT("Y"), Y) ||
        !(*SubObj)->TryGetNumberField(TEXT("Z"), Z))
    {
        return false;
    }

    const FVector Parsed(X, Y, Z);
    if (!IsFiniteVector(Parsed))
    {
        return false;
    }

    OutVec = Parsed;
    return true;
}

TSharedRef<FJsonObject> ContractToJson(const FContract& Contract)
{
    TSharedRef<FJsonObject> Obj = MakeShared<FJsonObject>();
    Obj->SetNumberField(TEXT("Id"), Contract.Id);
    Obj->SetStringField(TEXT("Title"), Contract.Title);
    Obj->SetStringField(TEXT("Origin"), Contract.Origin);
    Obj->SetStringField(TEXT("Destination"), Contract.Destination);
    Obj->SetStringField(TEXT("CargoName"), Contract.CargoName);
    Obj->SetNumberField(TEXT("CargoMassKg"), Contract.CargoMassKg);
    Obj->SetNumberField(TEXT("DistanceMi"), Contract.DistanceMi);
    Obj->SetNumberField(TEXT("BasePay"), Contract.BasePay);
    Obj->SetNumberField(TEXT("ReverseBonus"), Contract.ReverseBonus);
    Obj->SetBoolField(TEXT("RequiresTrailer"), Contract.RequiresTrailer);
    Obj->SetNumberField(TEXT("OriginId"), static_cast<int32>(Contract.OriginId));
    Obj->SetNumberField(TEXT("DestId"), static_cast<int32>(Contract.DestId));
    Obj->SetStringField(TEXT("Dispatcher"), Contract.Dispatcher);
    Obj->SetBoolField(TEXT("HeavyRouteOnly"), Contract.HeavyRouteOnly);
    Obj->SetBoolField(TEXT("IsReturnHaul"), Contract.IsReturnHaul);
    Obj->SetNumberField(TEXT("TrailerType"), static_cast<int32>(Contract.TrailerType));
    return Obj;
}

bool JsonToContract(const TSharedPtr<FJsonObject>& Obj, FContract& OutContract, bool bReadTrailerType = true)
{
    if (!Obj.IsValid())
    {
        return false;
    }

    FContract Parsed;
    Obj->TryGetNumberField(TEXT("Id"), Parsed.Id);
    Obj->TryGetStringField(TEXT("Title"), Parsed.Title);
    Obj->TryGetStringField(TEXT("Origin"), Parsed.Origin);
    Obj->TryGetStringField(TEXT("Destination"), Parsed.Destination);
    Obj->TryGetStringField(TEXT("CargoName"), Parsed.CargoName);
    Obj->TryGetNumberField(TEXT("CargoMassKg"), Parsed.CargoMassKg);
    Obj->TryGetNumberField(TEXT("DistanceMi"), Parsed.DistanceMi);
    Obj->TryGetNumberField(TEXT("BasePay"), Parsed.BasePay);
    Obj->TryGetNumberField(TEXT("ReverseBonus"), Parsed.ReverseBonus);
    Obj->TryGetBoolField(TEXT("RequiresTrailer"), Parsed.RequiresTrailer);

    int32 OriginIdInt = -1;
    if (Obj->TryGetNumberField(TEXT("OriginId"), OriginIdInt) &&
        OriginIdInt >= static_cast<int32>(EFacilityId::Millhaven) &&
        OriginIdInt <= static_cast<int32>(EFacilityId::PineCreek))
    {
        Parsed.OriginId = static_cast<EFacilityId>(OriginIdInt);
    }
    else
    {
        Parsed.OriginId = InferFacilityIdFromName(Parsed.Origin, EFacilityId::Millhaven);
    }

    int32 DestIdInt = -1;
    if (Obj->TryGetNumberField(TEXT("DestId"), DestIdInt) &&
        DestIdInt >= static_cast<int32>(EFacilityId::Millhaven) &&
        DestIdInt <= static_cast<int32>(EFacilityId::PineCreek))
    {
        Parsed.DestId = static_cast<EFacilityId>(DestIdInt);
    }
    else
    {
        Parsed.DestId = InferFacilityIdFromName(Parsed.Destination, EFacilityId::Riverton);
    }

    FString ParsedDispatcher;
    if (Obj->TryGetStringField(TEXT("Dispatcher"), ParsedDispatcher) && !ParsedDispatcher.IsEmpty())
    {
        Parsed.Dispatcher = MoveTemp(ParsedDispatcher);
    }
    Obj->TryGetBoolField(TEXT("HeavyRouteOnly"), Parsed.HeavyRouteOnly);
    Obj->TryGetBoolField(TEXT("IsReturnHaul"), Parsed.IsReturnHaul);

    int32 TrailerTypeInt = -1;
    if (bReadTrailerType &&
        Obj->TryGetNumberField(TEXT("TrailerType"), TrailerTypeInt) &&
        TrailerTypeInt >= static_cast<int32>(ETrailerType::DryVan) &&
        TrailerTypeInt <= static_cast<int32>(ETrailerType::Flatbed))
    {
        Parsed.TrailerType = static_cast<ETrailerType>(TrailerTypeInt);
    }
    else
    {
        Parsed.TrailerType = ETrailerType::DryVan;
    }

    Parsed.Id = FMath::Max(0, Parsed.Id);
    if (!FMath::IsFinite(Parsed.CargoMassKg))
    {
        Parsed.CargoMassKg = ReferenceCargoKg;
    }
    Parsed.CargoMassKg = FMath::Clamp(Parsed.CargoMassKg, 500., 40000.);
    if (!FMath::IsFinite(Parsed.DistanceMi))
    {
        Parsed.DistanceMi = 1.42;
    }
    Parsed.DistanceMi = FMath::Clamp(Parsed.DistanceMi, 0.1, 1000.);
    Parsed.BasePay = FMath::Max(0, Parsed.BasePay);
    Parsed.ReverseBonus = FMath::Max(0, Parsed.ReverseBonus);

    OutContract = MoveTemp(Parsed);
    return true;
}

TSharedRef<FJsonObject> ReceiptToJson(const FDeliveryReceipt& Receipt)
{
    TSharedRef<FJsonObject> Obj = MakeShared<FJsonObject>();
    Obj->SetNumberField(TEXT("JobId"), Receipt.JobId);
    Obj->SetStringField(TEXT("CargoName"), Receipt.CargoName);
    Obj->SetNumberField(TEXT("BasePay"), Receipt.BasePay);
    Obj->SetNumberField(TEXT("ReverseBonus"), Receipt.ReverseBonus);
    Obj->SetNumberField(TEXT("DamagePenalty"), Receipt.DamagePenalty);
    Obj->SetNumberField(TEXT("TotalPaid"), Receipt.TotalPaid);
    Obj->SetBoolField(TEXT("UsedReverseBay"), Receipt.UsedReverseBay);
    return Obj;
}

void JsonToReceipt(const TSharedPtr<FJsonObject>& Obj, FDeliveryReceipt& OutReceipt)
{
    if (!Obj.IsValid())
    {
        return;
    }

    FDeliveryReceipt Parsed;
    Obj->TryGetNumberField(TEXT("JobId"), Parsed.JobId);
    Obj->TryGetStringField(TEXT("CargoName"), Parsed.CargoName);
    Obj->TryGetNumberField(TEXT("BasePay"), Parsed.BasePay);
    Obj->TryGetNumberField(TEXT("ReverseBonus"), Parsed.ReverseBonus);
    Obj->TryGetNumberField(TEXT("DamagePenalty"), Parsed.DamagePenalty);
    Obj->TryGetNumberField(TEXT("TotalPaid"), Parsed.TotalPaid);
    Obj->TryGetBoolField(TEXT("UsedReverseBay"), Parsed.UsedReverseBay);
    Parsed.ShowTimer = 0.;
    OutReceipt = MoveTemp(Parsed);
}

TSharedRef<FJsonObject> CareerToJson(const FCareerState& State)
{
    TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
    Root->SetNumberField(TEXT("SchemaVersion"), CareerSaveVersion);
    Root->SetNumberField(TEXT("Cash"), State.Cash);
    Root->SetNumberField(TEXT("CompletedJobs"), State.CompletedJobs);
    Root->SetNumberField(TEXT("NextJobId"), State.NextJobId);
    Root->SetNumberField(TEXT("Stage"), static_cast<int32>(State.Stage));

    Root->SetNumberField(TEXT("FuelLiters"), State.FuelLiters);
    Root->SetNumberField(TEXT("FuelCapacityLiters"), State.FuelCapacityLiters);
    Root->SetNumberField(TEXT("Wear"), State.Wear);
    Root->SetNumberField(TEXT("JobStartWear"), State.JobStartWear);

    Root->SetBoolField(TEXT("HasTurbo"), State.HasTurbo);
    Root->SetBoolField(TEXT("HasHeavyBrakes"), State.HasHeavyBrakes);
    Root->SetBoolField(TEXT("HasAuxTanks"), State.HasAuxTanks);

    Root->SetObjectField(TEXT("SafeRear"), VectorToJson(State.SafeRear));
    Root->SetNumberField(TEXT("SafeHeading"), State.SafeHeading);
    Root->SetObjectField(TEXT("SafeTrailerPos"), VectorToJson(State.SafeTrailerPos));
    Root->SetNumberField(TEXT("SafeTrailerHeading"), State.SafeTrailerHeading);
    Root->SetBoolField(TEXT("SafeTrailerAttached"), State.SafeTrailerAttached);
    Root->SetBoolField(TEXT("SafeLoaded"), State.SafeLoaded);

    Root->SetNumberField(TEXT("MillhavenStock"), static_cast<int32>(State.MillhavenStock));
    Root->SetNumberField(TEXT("RivertonPartsStock"), static_cast<int32>(State.RivertonPartsStock));
    Root->SetNumberField(TEXT("RivertonPaperStock"), static_cast<int32>(State.RivertonPaperStock));
    Root->SetNumberField(TEXT("PineCreekTimberStock"), static_cast<int32>(State.PineCreekTimberStock));
    Root->SetNumberField(TEXT("Reliability"), State.Reliability);
    Root->SetBoolField(TEXT("RoadsideEventActive"), State.RoadsideEventActive);
    Root->SetNumberField(TEXT("EventsHelped"), State.EventsHelped);
    Root->SetNumberField(TEXT("Weather"), static_cast<int32>(State.Weather));
    Root->SetNumberField(TEXT("TimeOfDayHours"), State.TimeOfDayHours);
    Root->SetNumberField(TEXT("JobsSinceLastEvent"), State.JobsSinceLastEvent);
    Root->SetNumberField(TEXT("EconomyRecoveryHours"), State.EconomyRecoveryHours);

    Root->SetNumberField(TEXT("CurrentTrailer"), static_cast<int32>(State.CurrentTrailer));
    Root->SetNumberField(TEXT("Radio"), static_cast<int32>(State.Radio));
    Root->SetNumberField(TEXT("RadioVolume"), State.RadioVolume);
    Root->SetNumberField(TEXT("CabPaint"), State.CabPaint);
    Root->SetNumberField(TEXT("SteeringFeel"), static_cast<int32>(State.SteeringFeel));
    Root->SetBoolField(TEXT("UseKmh"), State.UseKmh);
    Root->SetBoolField(TEXT("OverlookDiscovered"), State.OverlookDiscovered);

    TArray<int32> SortedSettled = State.SettledJobIds.Array();
    SortedSettled.Sort();
    TArray<TSharedPtr<FJsonValue>> SettledArray;
    SettledArray.Reserve(SortedSettled.Num());
    for (int32 JobId : SortedSettled)
    {
        SettledArray.Add(MakeShared<FJsonValueNumber>(JobId));
    }
    Root->SetArrayField(TEXT("SettledJobIds"), SettledArray);

    Root->SetObjectField(TEXT("ActiveJob"), ContractToJson(State.ActiveJob));

    TArray<TSharedPtr<FJsonValue>> OffersArray;
    OffersArray.Reserve(State.Offers.Num());
    for (const FContract& Offer : State.Offers)
    {
        OffersArray.Add(MakeShared<FJsonValueObject>(ContractToJson(Offer)));
    }
    Root->SetArrayField(TEXT("Offers"), OffersArray);

    Root->SetObjectField(TEXT("LastReceipt"), ReceiptToJson(State.LastReceipt));
    return Root;
}

bool TryParseCareerFile(const FString& FilePath, FCareerState& OutState, FString& OutError)
{
    if (FilePath.IsEmpty() || !FPlatformFileManager::Get().GetPlatformFile().FileExists(*FilePath))
    {
        OutError = TEXT("file missing");
        return false;
    }

    FString JsonText;
    if (!FFileHelper::LoadFileToString(JsonText, *FilePath) || JsonText.IsEmpty())
    {
        OutError = TEXT("empty or unreadable file");
        return false;
    }

    TSharedPtr<FJsonObject> Root;
    const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
    if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
    {
        OutError = TEXT("invalid JSON");
        return false;
    }

    int32 SchemaVersion = 0;
    if (!Root->TryGetNumberField(TEXT("SchemaVersion"), SchemaVersion) ||
        SchemaVersion < 1 ||
        SchemaVersion > CareerSaveVersion)
    {
        OutError = TEXT("unsupported schema version");
        return false;
    }

    int32 ParsedCash = 0;
    int32 ParsedStageInt = 0;
    double ParsedFuel = 0.;
    double ParsedWear = 0.;
    if (!Root->TryGetNumberField(TEXT("Cash"), ParsedCash) ||
        !Root->TryGetNumberField(TEXT("Stage"), ParsedStageInt) ||
        !Root->TryGetNumberField(TEXT("FuelLiters"), ParsedFuel) ||
        !Root->TryGetNumberField(TEXT("Wear"), ParsedWear))
    {
        OutError = TEXT("missing required career fields");
        return false;
    }

    if (ParsedStageInt < static_cast<int32>(EJobStage::None) ||
        ParsedStageInt > static_cast<int32>(EJobStage::Loaded))
    {
        OutError = TEXT("invalid job stage");
        return false;
    }

    if (!FMath::IsFinite(ParsedFuel) || !FMath::IsFinite(ParsedWear))
    {
        OutError = TEXT("non-finite numeric values");
        return false;
    }

    FCareerState Candidate;
    Candidate.Offers.Empty();
    Candidate.SettledJobIds.Empty();

    Candidate.Cash = FMath::Max(0, ParsedCash);

    int32 ParsedCompleted = 0;
    if (Root->TryGetNumberField(TEXT("CompletedJobs"), ParsedCompleted))
    {
        Candidate.CompletedJobs = FMath::Max(0, ParsedCompleted);
    }

    int32 ParsedNextJobId = 101;
    if (Root->TryGetNumberField(TEXT("NextJobId"), ParsedNextJobId))
    {
        Candidate.NextJobId = FMath::Max(101, ParsedNextJobId);
    }

    Candidate.Stage = static_cast<EJobStage>(ParsedStageInt);

    Root->TryGetBoolField(TEXT("HasTurbo"), Candidate.HasTurbo);
    Root->TryGetBoolField(TEXT("HasHeavyBrakes"), Candidate.HasHeavyBrakes);
    Root->TryGetBoolField(TEXT("HasAuxTanks"), Candidate.HasAuxTanks);

    Candidate.FuelCapacityLiters = Candidate.HasAuxTanks ? AuxFuelCapacityLiters : BaseFuelCapacityLiters;
    Candidate.FuelLiters = FMath::Clamp(ParsedFuel, 0., Candidate.FuelCapacityLiters);
    Candidate.Wear = FMath::Clamp(ParsedWear, 0., 1.);

    double ParsedJobStartWear = Candidate.Wear;
    if (Root->TryGetNumberField(TEXT("JobStartWear"), ParsedJobStartWear) && FMath::IsFinite(ParsedJobStartWear))
    {
        Candidate.JobStartWear = FMath::Clamp(ParsedJobStartWear, 0., 1.);
    }
    else
    {
        Candidate.JobStartWear = Candidate.Wear;
    }

    FVector ParsedVec = FVector(-323, 204, 0);
    if (JsonToVector(Root, TEXT("SafeRear"), ParsedVec))
    {
        Candidate.SafeRear = ParsedVec;
    }

    double ParsedHeading = 0.;
    if (Root->TryGetNumberField(TEXT("SafeHeading"), ParsedHeading) && FMath::IsFinite(ParsedHeading))
    {
        Candidate.SafeHeading = ParsedHeading;
    }

    if (JsonToVector(Root, TEXT("SafeTrailerPos"), ParsedVec))
    {
        Candidate.SafeTrailerPos = ParsedVec;
    }

    if (Root->TryGetNumberField(TEXT("SafeTrailerHeading"), ParsedHeading) && FMath::IsFinite(ParsedHeading))
    {
        Candidate.SafeTrailerHeading = ParsedHeading;
    }

    Root->TryGetBoolField(TEXT("SafeTrailerAttached"), Candidate.SafeTrailerAttached);
    Root->TryGetBoolField(TEXT("SafeLoaded"), Candidate.SafeLoaded);

    Candidate.MillhavenStock = ParseStockBandField(Root, TEXT("MillhavenStock"), EStockBand::Normal);
    Candidate.RivertonPartsStock = ParseStockBandField(Root, TEXT("RivertonPartsStock"), EStockBand::Low);
    Candidate.RivertonPaperStock = ParseStockBandField(Root, TEXT("RivertonPaperStock"), EStockBand::Low);
    Candidate.PineCreekTimberStock = ParseStockBandField(Root, TEXT("PineCreekTimberStock"), EStockBand::Normal);

    int32 ParsedReliability = StartingReliability;
    if (Root->TryGetNumberField(TEXT("Reliability"), ParsedReliability))
    {
        Candidate.Reliability = FMath::Clamp(ParsedReliability, MinReliability, MaxReliability);
    }

    Root->TryGetBoolField(TEXT("RoadsideEventActive"), Candidate.RoadsideEventActive);

    int32 ParsedEventsHelped = 0;
    if (Root->TryGetNumberField(TEXT("EventsHelped"), ParsedEventsHelped))
    {
        Candidate.EventsHelped = FMath::Max(0, ParsedEventsHelped);
    }

    int32 ParsedWeatherInt = static_cast<int32>(EWeatherType::Clear);
    if (Root->TryGetNumberField(TEXT("Weather"), ParsedWeatherInt) &&
        ParsedWeatherInt >= static_cast<int32>(EWeatherType::Clear) &&
        ParsedWeatherInt <= static_cast<int32>(EWeatherType::Rain))
    {
        Candidate.Weather = static_cast<EWeatherType>(ParsedWeatherInt);
    }

    double ParsedTimeOfDay = 10.5;
    if (Root->TryGetNumberField(TEXT("TimeOfDayHours"), ParsedTimeOfDay))
    {
        Candidate.TimeOfDayHours = NormalizeTimeOfDay(ParsedTimeOfDay);
    }

    int32 ParsedJobsSinceEvent = 0;
    if (Root->TryGetNumberField(TEXT("JobsSinceLastEvent"), ParsedJobsSinceEvent))
    {
        Candidate.JobsSinceLastEvent = FMath::Max(0, ParsedJobsSinceEvent);
    }

    double ParsedRecoveryHours = 0.;
    if (Root->TryGetNumberField(TEXT("EconomyRecoveryHours"), ParsedRecoveryHours) && FMath::IsFinite(ParsedRecoveryHours))
    {
        Candidate.EconomyRecoveryHours = FMath::Max(0., ParsedRecoveryHours);
    }

    // Milestone 6 fields exist from schema v3 onward; older saves keep the defaults.
    const bool bHasM6Fields = SchemaVersion >= 3;
    if (bHasM6Fields)
    {
        int32 ParsedTrailerInt = static_cast<int32>(ETrailerType::DryVan);
        if (Root->TryGetNumberField(TEXT("CurrentTrailer"), ParsedTrailerInt) &&
            ParsedTrailerInt >= static_cast<int32>(ETrailerType::DryVan) &&
            ParsedTrailerInt <= static_cast<int32>(ETrailerType::Flatbed))
        {
            Candidate.CurrentTrailer = static_cast<ETrailerType>(ParsedTrailerInt);
        }

        int32 ParsedRadioInt = static_cast<int32>(ERadioStation::Off);
        if (Root->TryGetNumberField(TEXT("Radio"), ParsedRadioInt) &&
            ParsedRadioInt >= static_cast<int32>(ERadioStation::Off) &&
            ParsedRadioInt <= static_cast<int32>(ERadioStation::WeatherBand))
        {
            Candidate.Radio = static_cast<ERadioStation>(ParsedRadioInt);
        }

        int32 ParsedRadioVolume = 3;
        if (Root->TryGetNumberField(TEXT("RadioVolume"), ParsedRadioVolume))
        {
            Candidate.RadioVolume = FMath::Clamp(ParsedRadioVolume, 0, MaxRadioVolume);
        }

        int32 ParsedCabPaint = 0;
        if (Root->TryGetNumberField(TEXT("CabPaint"), ParsedCabPaint))
        {
            Candidate.CabPaint = FMath::Clamp(ParsedCabPaint, 0, CabPaintCount - 1);
        }

        int32 ParsedSteeringInt = static_cast<int32>(ESteeringFeel::Standard);
        if (Root->TryGetNumberField(TEXT("SteeringFeel"), ParsedSteeringInt) &&
            ParsedSteeringInt >= static_cast<int32>(ESteeringFeel::Gentle) &&
            ParsedSteeringInt <= static_cast<int32>(ESteeringFeel::Quick))
        {
            Candidate.SteeringFeel = static_cast<ESteeringFeel>(ParsedSteeringInt);
        }

        Root->TryGetBoolField(TEXT("UseKmh"), Candidate.UseKmh);
        Root->TryGetBoolField(TEXT("OverlookDiscovered"), Candidate.OverlookDiscovered);
    }

    int32 MaxSeenJobId = Candidate.NextJobId - 1;

    const TArray<TSharedPtr<FJsonValue>>* SettledArray = nullptr;
    if (Root->TryGetArrayField(TEXT("SettledJobIds"), SettledArray) && SettledArray)
    {
        for (const TSharedPtr<FJsonValue>& Entry : *SettledArray)
        {
            int32 SettledId = 0;
            if (Entry.IsValid() && Entry->TryGetNumber(SettledId) && SettledId > 0)
            {
                Candidate.SettledJobIds.Add(SettledId);
                MaxSeenJobId = FMath::Max(MaxSeenJobId, SettledId);
            }
        }
    }

    const TSharedPtr<FJsonObject>* ActiveJobObj = nullptr;
    if (Root->TryGetObjectField(TEXT("ActiveJob"), ActiveJobObj) && ActiveJobObj)
    {
        JsonToContract(*ActiveJobObj, Candidate.ActiveJob, bHasM6Fields);
        MaxSeenJobId = FMath::Max(MaxSeenJobId, Candidate.ActiveJob.Id);
    }

    const TArray<TSharedPtr<FJsonValue>>* OffersArray = nullptr;
    if (Root->TryGetArrayField(TEXT("Offers"), OffersArray) && OffersArray)
    {
        for (const TSharedPtr<FJsonValue>& Entry : *OffersArray)
        {
            FContract ParsedOffer;
            if (Entry.IsValid() && Entry->Type == EJson::Object && JsonToContract(Entry->AsObject(), ParsedOffer, bHasM6Fields))
            {
                // Older saves predate the flatbed: Pine Creek lumber offers pick it up on load.
                if (!bHasM6Fields && ParsedOffer.OriginId == EFacilityId::PineCreek)
                {
                    ParsedOffer.TrailerType = ETrailerType::Flatbed;
                }
                if (ParsedOffer.Id > 0 && !ParsedOffer.CargoName.IsEmpty() && !Candidate.SettledJobIds.Contains(ParsedOffer.Id))
                {
                    Candidate.Offers.Add(MoveTemp(ParsedOffer));
                    MaxSeenJobId = FMath::Max(MaxSeenJobId, Candidate.Offers.Last().Id);
                }
            }
        }
    }

    const TSharedPtr<FJsonObject>* ReceiptObj = nullptr;
    if (Root->TryGetObjectField(TEXT("LastReceipt"), ReceiptObj) && ReceiptObj)
    {
        JsonToReceipt(*ReceiptObj, Candidate.LastReceipt);
    }

    // Never allow a reloaded active job to reference an already-settled or invalid contract.
    if (Candidate.Stage != EJobStage::None)
    {
        if (Candidate.ActiveJob.Id <= 0 ||
            Candidate.ActiveJob.CargoName.IsEmpty() ||
            Candidate.SettledJobIds.Contains(Candidate.ActiveJob.Id))
        {
            Candidate.Stage = EJobStage::None;
            Candidate.ActiveJob = FContract();
            Candidate.SafeLoaded = false;
        }
        else
        {
            Candidate.SafeLoaded = (Candidate.Stage == EJobStage::Loaded);
        }
    }

    // An accepted but not yet loaded Pine Creek job from an older save also gets the yard's flatbed.
    if (!bHasM6Fields && Candidate.Stage == EJobStage::Accepted && Candidate.ActiveJob.OriginId == EFacilityId::PineCreek)
    {
        Candidate.ActiveJob.TrailerType = ETrailerType::Flatbed;
    }

    // The flatbed only exists while a flatbed contract is loaded.
    if (Candidate.Stage != EJobStage::Loaded || Candidate.ActiveJob.TrailerType != ETrailerType::Flatbed)
    {
        Candidate.CurrentTrailer = ETrailerType::DryVan;
    }

    Candidate.NextJobId = FMath::Max(Candidate.NextJobId, MaxSeenJobId + 1);
    if (Candidate.Offers.Num() == 0 || (SchemaVersion == 1 && Candidate.Offers.Num() < 4))
    {
        Candidate.RefreshOffers();
    }

    OutState = MoveTemp(Candidate);
    return true;
}
}

FString FCareerState::StockBandName(EStockBand Band)
{
    switch (Band)
    {
    case EStockBand::Critical:
        return TEXT("Critical");
    case EStockBand::Low:
        return TEXT("Low");
    case EStockBand::Normal:
        return TEXT("Normal");
    case EStockBand::Surplus:
        return TEXT("Surplus");
    default:
        return TEXT("Normal");
    }
}

FString FCareerState::FacilityName(EFacilityId Id)
{
    switch (Id)
    {
    case EFacilityId::Millhaven:
        return TEXT("Millhaven Freight Co-op");
    case EFacilityId::Riverton:
        return TEXT("Riverton Paper Mill");
    case EFacilityId::PineCreek:
        return TEXT("Pine Creek Sawmill");
    default:
        return TEXT("Millhaven Freight Co-op");
    }
}

FString FCareerState::WeatherName(EWeatherType W)
{
    switch (W)
    {
    case EWeatherType::Clear:
        return TEXT("Clear Autumn");
    case EWeatherType::Fog:
        return TEXT("River Fog");
    case EWeatherType::Rain:
        return TEXT("Autumn Rain");
    default:
        return TEXT("Clear Autumn");
    }
}

FString FCareerState::TrailerName(ETrailerType Type)
{
    switch (Type)
    {
    case ETrailerType::DryVan:
        return TEXT("48 ft Dry Van");
    case ETrailerType::Flatbed:
        return TEXT("48 ft Flatbed");
    default:
        return TEXT("48 ft Dry Van");
    }
}

FString FCareerState::RadioName(ERadioStation Station)
{
    switch (Station)
    {
    case ERadioStation::Off:
        return TEXT("OFF");
    case ERadioStation::NorthCountryAM:
        return TEXT("WNCR 1240 AM North Country");
    case ERadioStation::ValleyClassics:
        return TEXT("WVLY 98.3 Valley Classics");
    case ERadioStation::WeatherBand:
        return TEXT("NOAA 162.475 Weather Band");
    default:
        return TEXT("OFF");
    }
}

FString FCareerState::SteeringFeelName(ESteeringFeel Feel)
{
    switch (Feel)
    {
    case ESteeringFeel::Gentle:
        return TEXT("Gentle");
    case ESteeringFeel::Standard:
        return TEXT("Standard");
    case ESteeringFeel::Quick:
        return TEXT("Quick");
    default:
        return TEXT("Standard");
    }
}

const FCabPaintDef& FCareerState::CabPaintDef(int32 Index)
{
    // Index 0 must equal the M5 cab colours in Rig.cpp (red / trim).
    static const FCabPaintDef Paints[CabPaintCount] =
    {
        { TEXT("Worn Fleet Red"), 0x943727, 0xe7c694 },
        { TEXT("Northwoods Green"), 0x2f4f3a, 0xe3d3a4 },
        { TEXT("Champlain Navy"), 0x24374f, 0xd5d9d6 },
        { TEXT("Creamery White"), 0xd8cdab, 0x7a2f25 },
        { TEXT("Granite Charcoal"), 0x2e3133, 0xc98a2b }
    };
    return Paints[FMath::Clamp(Index, 0, CabPaintCount - 1)];
}

double FCareerState::SteeringFactor() const
{
    switch (SteeringFeel)
    {
    case ESteeringFeel::Gentle:
        return 0.80;
    case ESteeringFeel::Quick:
        return 1.25;
    case ESteeringFeel::Standard:
    default:
        return 1.00;
    }
}

ERadioStation FCareerState::CycleRadio()
{
    const int32 Current = FMath::Clamp(static_cast<int32>(Radio), 0, RadioStationCount - 1);
    Radio = static_cast<ERadioStation>((Current + 1) % RadioStationCount);
    return Radio;
}

int32 FCareerState::CycleRadioVolume()
{
    RadioVolume = (FMath::Clamp(RadioVolume, 0, MaxRadioVolume) + 1) % (MaxRadioVolume + 1);
    return RadioVolume;
}

ESteeringFeel FCareerState::CycleSteeringFeel()
{
    switch (SteeringFeel)
    {
    case ESteeringFeel::Gentle:
        SteeringFeel = ESteeringFeel::Standard;
        break;
    case ESteeringFeel::Standard:
        SteeringFeel = ESteeringFeel::Quick;
        break;
    case ESteeringFeel::Quick:
    default:
        SteeringFeel = ESteeringFeel::Gentle;
        break;
    }
    return SteeringFeel;
}

bool FCareerState::Repaint(FString& OutMessage)
{
    const double Discount = ServiceDiscountFactor();
    const int32 Cost = FMath::RoundToInt32(static_cast<double>(RepaintCost) * Discount);

    if (Cash < Cost)
    {
        OutMessage = FString::Printf(TEXT("Need $%d for a cab repaint (have $%d)"), Cost, Cash);
        return false;
    }

    Cash -= Cost;
    CabPaint = (FMath::Clamp(CabPaint, 0, CabPaintCount - 1) + 1) % CabPaintCount;
    if (Discount < 0.999)
    {
        OutMessage = FString::Printf(TEXT("Repainted cab: %s for $%d (10%% loyalty discount)"), *CabPaintDef(CabPaint).Name, Cost);
    }
    else
    {
        OutMessage = FString::Printf(TEXT("Repainted cab: %s for $%d"), *CabPaintDef(CabPaint).Name, Cost);
    }
    return true;
}

bool FCareerState::DiscoverOverlook(FString& OutMessage)
{
    if (OverlookDiscovered)
    {
        OutMessage.Reset();
        return false;
    }

    OverlookDiscovered = true;
    OutMessage = TEXT("Discovered   /   Kettle Brook Overlook");
    return true;
}

FCareerState::FCareerState()
{
    RefreshOffers();
}

void FCareerState::ResetNewCareer()
{
    Cash = StartingCash;
    CompletedJobs = 0;
    NextJobId = 101;
    SettledJobIds.Empty();
    Stage = EJobStage::None;
    ActiveJob = FContract();
    Offers.Empty();
    LastReceipt = FDeliveryReceipt();

    FuelLiters = 420.;
    FuelCapacityLiters = BaseFuelCapacityLiters;
    Wear = 0.08;
    JobStartWear = 0.08;

    HasTurbo = false;
    HasHeavyBrakes = false;
    HasAuxTanks = false;

    SafeRear = FVector(-323, 204, 0);
    SafeHeading = 0;
    SafeTrailerPos = FVector(-323, 204, 0);
    SafeTrailerHeading = 0;
    SafeTrailerAttached = true;
    SafeLoaded = false;

    MillhavenStock = EStockBand::Normal;
    RivertonPartsStock = EStockBand::Low;
    RivertonPaperStock = EStockBand::Low;
    PineCreekTimberStock = EStockBand::Normal;
    Reliability = StartingReliability;
    RoadsideEventActive = true;
    EventsHelped = 0;
    Weather = EWeatherType::Clear;
    TimeOfDayHours = 10.5;
    JobsSinceLastEvent = 0;
    EconomyRecoveryHours = 0.;

    CurrentTrailer = ETrailerType::DryVan;
    Radio = ERadioStation::Off;
    RadioVolume = 3;
    CabPaint = 0;
    SteeringFeel = ESteeringFeel::Standard;
    UseKmh = false;
    OverlookDiscovered = false;

    RefreshOffers();
}

void FCareerState::RefreshOffers()
{
    auto AllocJobId = [this]() -> int32
    {
        if (NextJobId < 101)
        {
            NextJobId = 101;
        }
        while (SettledJobIds.Contains(NextJobId) || (Stage != EJobStage::None && ActiveJob.Id == NextJobId))
        {
            ++NextJobId;
        }
        return NextJobId++;
    };

    Offers.Empty(4);

    // [0] Millhaven -> Riverton: Crated Replacement Parts (+$60 urgency when RivertonPartsStock <= Low)
    FContract Parts;
    Parts.Id = AllocJobId();
    Parts.Title = TEXT("Millhaven Freight Co-op -> Riverton Paper Mill");
    Parts.OriginId = EFacilityId::Millhaven;
    Parts.DestId = EFacilityId::Riverton;
    Parts.Origin = FacilityName(Parts.OriginId);
    Parts.Destination = FacilityName(Parts.DestId);
    Parts.CargoName = TEXT("Crated Replacement Parts");
    Parts.CargoMassKg = 17240.;
    Parts.DistanceMi = 1.42;
    Parts.BasePay = 450 + (RivertonPartsStock <= EStockBand::Low ? 60 : 0);
    Parts.ReverseBonus = 150;
    Parts.RequiresTrailer = true;
    Parts.Dispatcher = TEXT("Marge Callahan");
    Parts.HeavyRouteOnly = false;
    Parts.IsReturnHaul = false;
    Offers.Add(MoveTemp(Parts));

    // [1] Millhaven -> Riverton: Heavy Mill Valve & Bearing Kits (US 2 Valley only, >72,000 lb gross)
    FContract Heavy;
    Heavy.Id = AllocJobId();
    Heavy.Title = TEXT("Millhaven Co-op -> Riverton Mill (Heavy)");
    Heavy.OriginId = EFacilityId::Millhaven;
    Heavy.DestId = EFacilityId::Riverton;
    Heavy.Origin = FacilityName(Heavy.OriginId);
    Heavy.Destination = FacilityName(Heavy.DestId);
    Heavy.CargoName = TEXT("Heavy Mill Valve & Bearing Kits");
    Heavy.CargoMassKg = 21500.;
    Heavy.DistanceMi = 1.42;
    Heavy.BasePay = 540;
    Heavy.ReverseBonus = 160;
    Heavy.RequiresTrailer = true;
    Heavy.Dispatcher = TEXT("Marge Callahan");
    Heavy.HeavyRouteOnly = true;
    Heavy.IsReturnHaul = false;
    Offers.Add(MoveTemp(Heavy));

    // [2] Riverton -> Millhaven (RETURN HAUL): Boxed Paper & Pulp Rolls (+$90 boosted to $550 when RivertonPaperStock >= Normal)
    FContract ReturnPaper;
    ReturnPaper.Id = AllocJobId();
    ReturnPaper.Title = TEXT("Riverton Paper Mill -> Millhaven Co-op (Return)");
    ReturnPaper.OriginId = EFacilityId::Riverton;
    ReturnPaper.DestId = EFacilityId::Millhaven;
    ReturnPaper.Origin = FacilityName(ReturnPaper.OriginId);
    ReturnPaper.Destination = FacilityName(ReturnPaper.DestId);
    ReturnPaper.CargoName = TEXT("Boxed Paper & Pulp Rolls");
    ReturnPaper.CargoMassKg = 14500.;
    ReturnPaper.DistanceMi = 1.42;
    ReturnPaper.BasePay = 460 + (RivertonPaperStock >= EStockBand::Normal ? 90 : 0);
    ReturnPaper.ReverseBonus = 140;
    ReturnPaper.RequiresTrailer = true;
    ReturnPaper.Dispatcher = TEXT("Riverton Mill Dispatch");
    ReturnPaper.HeavyRouteOnly = false;
    ReturnPaper.IsReturnHaul = true;
    Offers.Add(MoveTemp(ReturnPaper));

    // [3] Pine Creek -> Millhaven: Bundled Cedar Lumber & Mill Shims (+$50 when MillhavenStock <= Low)
    FContract Lumber;
    Lumber.Id = AllocJobId();
    Lumber.Title = TEXT("Pine Creek Sawmill -> Millhaven Co-op");
    Lumber.OriginId = EFacilityId::PineCreek;
    Lumber.DestId = EFacilityId::Millhaven;
    Lumber.Origin = FacilityName(Lumber.OriginId);
    Lumber.Destination = FacilityName(Lumber.DestId);
    Lumber.CargoName = TEXT("Bundled Cedar Lumber & Mill Shims");
    Lumber.CargoMassKg = 15400.;
    Lumber.DistanceMi = 0.85;
    Lumber.BasePay = 430 + (MillhavenStock <= EStockBand::Low ? 50 : 0);
    Lumber.ReverseBonus = 120;
    Lumber.RequiresTrailer = true;
    Lumber.Dispatcher = TEXT("Pine Creek Timber");
    Lumber.HeavyRouteOnly = false;
    Lumber.IsReturnHaul = false;
    Lumber.TrailerType = ETrailerType::Flatbed;
    Offers.Add(MoveTemp(Lumber));
}

bool FCareerState::AcceptOffer(int32 OfferIndex, FString& OutMessage)
{
    if (Stage != EJobStage::None)
    {
        OutMessage = TEXT("Finish or cancel the active contract first");
        return false;
    }

    if (!Offers.IsValidIndex(OfferIndex))
    {
        OutMessage = FString::Printf(TEXT("Select a valid freight contract (1-%d)"), FMath::Max(1, Offers.Num()));
        return false;
    }

    ActiveJob = Offers[OfferIndex];
    if (ActiveJob.Id <= 0 || SettledJobIds.Contains(ActiveJob.Id))
    {
        if (NextJobId < 101)
        {
            NextJobId = 101;
        }
        while (SettledJobIds.Contains(NextJobId))
        {
            ++NextJobId;
        }
        ActiveJob.Id = NextJobId++;
    }

    Stage = EJobStage::Accepted;
    JobStartWear = Wear;
    OutMessage = FString::Printf(
        TEXT("Accepted #%d: %s   /   Load at %s (E)"),
        ActiveJob.Id,
        *ActiveJob.CargoName,
        *FacilityName(ActiveJob.OriginId));
    return true;
}

bool FCareerState::CancelActiveJob(FString& OutMessage)
{
    if (Stage == EJobStage::None)
    {
        OutMessage = TEXT("No active contract to cancel");
        return false;
    }

    const FString CancelledCargo = ActiveJob.CargoName;
    Stage = EJobStage::None;
    ActiveJob = FContract();
    JobStartWear = Wear;
    SafeLoaded = false;
    CurrentTrailer = ETrailerType::DryVan;
    RefreshOffers();

    OutMessage = FString::Printf(TEXT("Cancelled contract: %s   ($0 paid)"), *CancelledCargo);
    return true;
}

bool FCareerState::TryLoadAtFacility(EFacilityId AtFacility, bool bTrailerAttached, bool bStopped, FString& OutMessage)
{
    if (Stage == EJobStage::None)
    {
        OutMessage = TEXT("No active contract   /   Press J to choose freight");
        return false;
    }

    if (Stage == EJobStage::Loaded)
    {
        OutMessage = FString::Printf(TEXT("Cargo already loaded   /   Deliver to %s"), *FacilityName(ActiveJob.DestId));
        return false;
    }

    if (!bStopped)
    {
        OutMessage = FString::Printf(TEXT("Come to a complete stop inside the %s bay"), *FacilityName(ActiveJob.OriginId));
        return false;
    }

    if (ActiveJob.RequiresTrailer && !bTrailerAttached)
    {
        OutMessage = TEXT("Couple the dry van trailer (T) before loading");
        return false;
    }

    if (AtFacility != ActiveJob.OriginId)
    {
        OutMessage = FString::Printf(
            TEXT("Wrong yard (%s)   /   Load this contract at %s"),
            *FacilityName(AtFacility),
            *FacilityName(ActiveJob.OriginId));
        return false;
    }

    Stage = EJobStage::Loaded;
    SafeLoaded = true;
    if (ActiveJob.TrailerType == ETrailerType::Flatbed)
    {
        CurrentTrailer = ETrailerType::Flatbed;
        OutMessage = FString::Printf(
            TEXT("Yard swapped your van for a loaded flatbed (%.0f lb) and is holding the van   /   Deliver to %s"),
            ActiveJob.CargoMassKg * KgToPounds,
            *FacilityName(ActiveJob.DestId));
        return true;
    }

    OutMessage = FString::Printf(
        TEXT("Loaded %s (%.0f lb)   /   Deliver to %s"),
        *ActiveJob.CargoName,
        ActiveJob.CargoMassKg * KgToPounds,
        *FacilityName(ActiveJob.DestId));
    return true;
}

bool FCareerState::TryLoadAtOrigin(bool bTrailerAttached, bool bInLoadBay, bool bStopped, FString& OutMessage)
{
    if (Stage == EJobStage::Accepted && bStopped && (!ActiveJob.RequiresTrailer || bTrailerAttached) && !bInLoadBay)
    {
        OutMessage = FString::Printf(TEXT("Pull into the %s Loading Bay to load cargo"), *FacilityName(ActiveJob.OriginId));
        return false;
    }

    return TryLoadAtFacility(ActiveJob.OriginId, bTrailerAttached, bStopped, OutMessage);
}

bool FCareerState::TryUnloadAtFacility(EFacilityId AtFacility, bool bTrailerAttached, bool bInReverseBay, bool bStopped, FString& OutMessage)
{
    if (Stage != EJobStage::Loaded)
    {
        if (Stage == EJobStage::Accepted)
        {
            OutMessage = FString::Printf(TEXT("Load cargo at %s before delivering"), *FacilityName(ActiveJob.OriginId));
        }
        else
        {
            OutMessage = TEXT("No loaded contract to deliver");
        }
        return false;
    }

    if (ActiveJob.Id <= 0 || SettledJobIds.Contains(ActiveJob.Id))
    {
        OutMessage = TEXT("This contract has already been settled");
        return false;
    }

    if (!bStopped)
    {
        OutMessage = FString::Printf(TEXT("Come to a complete stop inside a %s delivery bay"), *FacilityName(ActiveJob.DestId));
        return false;
    }

    if (ActiveJob.RequiresTrailer && !bTrailerAttached)
    {
        OutMessage = TEXT("Keep the loaded trailer coupled to deliver");
        return false;
    }

    if (AtFacility != ActiveJob.DestId)
    {
        OutMessage = FString::Printf(
            TEXT("Wrong yard (%s)   /   Deliver this load to %s"),
            *FacilityName(AtFacility),
            *FacilityName(ActiveJob.DestId));
        return false;
    }

    const bool bUsedReverse = bInReverseBay;
    const int32 Base = FMath::Max(0, ActiveJob.BasePay);
    const int32 Bonus = bUsedReverse ? FMath::Max(0, ActiveJob.ReverseBonus) : 0;

    // Normal road wear (~1.5%-2.0% per trip) stays below the 3% deadzone and incurs $0 penalty.
    const double WearAdded = FMath::Max(0., Wear - JobStartWear);
    const double ExcessWear = FMath::Max(0., WearAdded - CleanRunWearAllowance);
    const int32 MaxPenalty = FMath::RoundToInt32(static_cast<double>(Base) * MaxDamagePenaltyFraction);
    const int32 DamagePenalty = ExcessWear > 0.
        ? FMath::Clamp(
            FMath::RoundToInt32(ExcessWear * static_cast<double>(Base) * DamagePenaltyRate),
            0,
            MaxPenalty)
        : 0;
    const int32 TotalPaid = FMath::Max(0, Base + Bonus - DamagePenalty);

    const EFacilityId DeliveredOrigin = ActiveJob.OriginId;
    const EFacilityId DeliveredDest = ActiveJob.DestId;
    const bool bDeliveredReturn = ActiveJob.IsReturnHaul;

    SettledJobIds.Add(ActiveJob.Id);
    ++CompletedJobs;
    Cash += TotalPaid;

    // Update regional 3-facility industry chain stock bands
    if (DeliveredDest == EFacilityId::Riverton)
    {
        RivertonPartsStock = StepStockUp(RivertonPartsStock);
        RivertonPaperStock = StepStockUp(RivertonPaperStock);
    }
    else if (DeliveredOrigin == EFacilityId::PineCreek)
    {
        MillhavenStock = StepStockUp(MillhavenStock);
        PineCreekTimberStock = CyclePineCreekStock(PineCreekTimberStock);
    }
    else if (DeliveredDest == EFacilityId::Millhaven && (bDeliveredReturn || DeliveredOrigin == EFacilityId::Riverton))
    {
        MillhavenStock = StepStockUp(MillhavenStock);
        RivertonPaperStock = StepStockDown(RivertonPaperStock, EStockBand::Low);
    }

    // Clean delivery increases dispatcher & mechanic reliability
    if (DamagePenalty == 0)
    {
        Reliability = FMath::Clamp(Reliability + 5, MinReliability, MaxReliability);
    }

    // Re-arm roadside encounter every 2 completed jobs once cleared
    ++JobsSinceLastEvent;
    if (!RoadsideEventActive && JobsSinceLastEvent >= 2)
    {
        RoadsideEventActive = true;
        JobsSinceLastEvent = 0;
    }

    LastReceipt.JobId = ActiveJob.Id;
    LastReceipt.CargoName = ActiveJob.CargoName;
    LastReceipt.BasePay = Base;
    LastReceipt.ReverseBonus = Bonus;
    LastReceipt.DamagePenalty = DamagePenalty;
    LastReceipt.TotalPaid = TotalPaid;
    LastReceipt.UsedReverseBay = bUsedReverse;
    LastReceipt.ShowTimer = 7.5;

    Stage = EJobStage::None;
    ActiveJob = FContract();
    JobStartWear = Wear;
    SafeLoaded = false;
    const bool bVanReturned = CurrentTrailer == ETrailerType::Flatbed;
    CurrentTrailer = ETrailerType::DryVan;
    RefreshOffers();

    if (bUsedReverse)
    {
        OutMessage = FString::Printf(
            TEXT("Delivered %s (Reverse Bay +$%d)   /   Credited +$%d"),
            *LastReceipt.CargoName,
            Bonus,
            TotalPaid);
    }
    else
    {
        OutMessage = FString::Printf(
            TEXT("Delivered %s   /   Credited +$%d"),
            *LastReceipt.CargoName,
            TotalPaid);
    }

    if (bVanReturned)
    {
        OutMessage += TEXT("   /   Van back on the fifth wheel");
    }

    return true;
}

bool FCareerState::TryUnloadAtDestination(bool bTrailerAttached, bool bInPullBay, bool bInReverseBay, bool bStopped, FString& OutMessage)
{
    if (Stage == EJobStage::Loaded &&
        ActiveJob.Id > 0 &&
        !SettledJobIds.Contains(ActiveJob.Id) &&
        bStopped &&
        (!ActiveJob.RequiresTrailer || bTrailerAttached) &&
        !bInPullBay &&
        !bInReverseBay)
    {
        OutMessage = FString::Printf(TEXT("Park in a %s delivery bay to unload"), *FacilityName(ActiveJob.DestId));
        return false;
    }

    return TryUnloadAtFacility(ActiveJob.DestId, bTrailerAttached, bInReverseBay, bStopped, OutMessage);
}

bool FCareerState::CompleteRoadsideEvent(bool bStopped, bool bInZone, FString& OutMessage)
{
    if (!RoadsideEventActive)
    {
        OutMessage = TEXT("No active roadside assist needed here");
        return false;
    }

    if (!bStopped)
    {
        OutMessage = TEXT("Come to a complete stop in the pull-off to help Hank");
        return false;
    }

    if (!bInZone)
    {
        OutMessage = TEXT("Pull into Hank Thibodeau's pull-off to assist");
        return false;
    }

    Cash += RoadsideEventReward;
    Reliability = FMath::Min(MaxReliability, Reliability + 10);
    ++EventsHelped;
    RoadsideEventActive = false;
    JobsSinceLastEvent = 0;
    OutMessage = TEXT("Helped Hank Thibodeau patch his air line   /   +$125 & +10 Reliability");
    return true;
}

void FCareerState::TickEconomy(double DeltaHours)
{
    if (!FMath::IsFinite(DeltaHours) || DeltaHours <= 0.)
    {
        return;
    }

    const bool bAnyCritical =
        MillhavenStock == EStockBand::Critical ||
        RivertonPartsStock == EStockBand::Critical ||
        RivertonPaperStock == EStockBand::Critical ||
        PineCreekTimberStock == EStockBand::Critical;

    if (!bAnyCritical)
    {
        EconomyRecoveryHours = 0.;
        return;
    }

    EconomyRecoveryHours += DeltaHours;
    if (EconomyRecoveryHours >= EconomyRecoveryIntervalHours)
    {
        EconomyRecoveryHours = 0.;
        if (MillhavenStock == EStockBand::Critical)
        {
            MillhavenStock = EStockBand::Low;
        }
        if (RivertonPartsStock == EStockBand::Critical)
        {
            RivertonPartsStock = EStockBand::Low;
        }
        if (RivertonPaperStock == EStockBand::Critical)
        {
            RivertonPaperStock = EStockBand::Low;
        }
        if (PineCreekTimberStock == EStockBand::Critical)
        {
            PineCreekTimberStock = EStockBand::Low;
        }
    }
}

void FCareerState::ConsumeFuelAndWear(double DistanceMeters, double Throttle, double GrossKg, double dt)
{
    const double SafeDistMeters = FMath::Max(0., DistanceMeters);
    const double SafeDt = FMath::Max(0., dt);
    const double ClampedThrottle = FMath::Clamp(Throttle, 0., 1.);
    const double DistKm = SafeDistMeters / 1000.;
    const double BurnFactor = FuelBurnFactor();

    const double MoveLiters = DistKm * BaseLitersPerKm(GrossKg) * FMath::Lerp(0.55, 1.15, ClampedThrottle) * BurnFactor;
    const double IdleLiters = SafeDt * IdleLitersPerSecond * BurnFactor;
    FuelLiters = FMath::Clamp(FuelLiters - (MoveLiters + IdleLiters), 0., FuelCapacityLiters);

    const double DistWear = DistKm * WearPerKm;
    Wear = FMath::Clamp(Wear + DistWear, 0., 1.);
}

void FCareerState::ApplyImpactWear(double ImpactSpeedMs)
{
    if (ImpactSpeedMs <= 1.5)
    {
        return;
    }

    const double AddedWear = FMath::Clamp((ImpactSpeedMs - 1.5) * 0.025, 0.01, 0.12);
    Wear = FMath::Clamp(Wear + AddedWear, 0., 1.);
}

bool FCareerState::Refuel(FString& OutMessage)
{
    const double Capacity = FMath::Max(1., FuelCapacityLiters);
    if (FuelLiters >= Capacity * 0.995)
    {
        OutMessage = TEXT("Diesel tank is already full");
        return false;
    }

    if (Cash <= 0)
    {
        OutMessage = TEXT("No cash for diesel   /   Complete a haul or press B for recovery");
        return false;
    }

    const double Discount = ServiceDiscountFactor();
    const double EffectivePrice = DieselPricePerLiter * Discount;
    const double NeededLiters = FMath::Max(0., Capacity - FuelLiters);
    const int32 FullCost = EstimatedRefuelCost();

    if (Cash >= FullCost)
    {
        Cash -= FullCost;
        FuelLiters = Capacity;
        if (Discount < 0.999)
        {
            OutMessage = FString::Printf(TEXT("Refueled %.0f L diesel for $%d (10%% loyalty discount)"), NeededLiters, FullCost);
        }
        else
        {
            OutMessage = FString::Printf(TEXT("Refueled %.0f L diesel for $%d (Tank full)"), NeededLiters, FullCost);
        }
        return true;
    }

    const int32 Spent = Cash;
    const double BoughtLiters = FMath::Min(NeededLiters, static_cast<double>(Spent) / EffectivePrice);
    Cash = 0;
    FuelLiters = FMath::Clamp(FuelLiters + BoughtLiters, 0., Capacity);
    OutMessage = FString::Printf(TEXT("Partial refuel: +%.0f L diesel for $%d"), BoughtLiters, Spent);
    return true;
}

bool FCareerState::Repair(FString& OutMessage)
{
    if (Wear <= 0.01)
    {
        OutMessage = TEXT("Truck is already in top condition");
        return false;
    }

    if (Cash <= 0)
    {
        OutMessage = TEXT("No cash for repairs   /   Complete a haul or press B for recovery");
        return false;
    }

    const double Discount = ServiceDiscountFactor();
    const int32 FullCost = EstimatedRepairCost();

    if (Cash >= FullCost)
    {
        Cash -= FullCost;
        Wear = 0.;
        JobStartWear = FMath::Min(JobStartWear, Wear);
        if (Discount < 0.999)
        {
            OutMessage = FString::Printf(TEXT("Repaired truck to 100%% condition for $%d (10%% loyalty discount)"), FullCost);
        }
        else
        {
            OutMessage = FString::Printf(TEXT("Repaired truck to 100%% condition for $%d"), FullCost);
        }
        return true;
    }

    const int32 Spent = Cash;
    const double Fraction = FMath::Clamp(static_cast<double>(Spent) / static_cast<double>(FullCost), 0., 1.);
    Cash = 0;
    Wear = FMath::Clamp(Wear * (1. - Fraction), 0., 1.);
    JobStartWear = FMath::Min(JobStartWear, Wear);
    const int32 CondPct = FMath::RoundToInt32((1. - Wear) * 100.);
    OutMessage = FString::Printf(TEXT("Partial repair for $%d   /   Condition now %d%%"), Spent, CondPct);
    return true;
}

bool FCareerState::BuyUpgrade(EUpgradeId Id, FString& OutMessage)
{
    switch (Id)
    {
    case EUpgradeId::Turbo:
        if (HasTurbo)
        {
            OutMessage = TEXT("Turbocharger is already installed");
            return false;
        }
        if (Cash < TurboUpgradeCost)
        {
            OutMessage = FString::Printf(TEXT("Need $%d for Turbocharger (have $%d)"), TurboUpgradeCost, Cash);
            return false;
        }
        Cash -= TurboUpgradeCost;
        HasTurbo = true;
        OutMessage = TEXT("Installed Turbocharger (+20% climb torque, +12% fuel burn)");
        return true;

    case EUpgradeId::HeavyBrakes:
        if (HasHeavyBrakes)
        {
            OutMessage = TEXT("Heavy Air Brakes are already installed");
            return false;
        }
        if (Cash < HeavyBrakesUpgradeCost)
        {
            OutMessage = FString::Printf(TEXT("Need $%d for Heavy Air Brakes (have $%d)"), HeavyBrakesUpgradeCost, Cash);
            return false;
        }
        Cash -= HeavyBrakesUpgradeCost;
        HasHeavyBrakes = true;
        OutMessage = TEXT("Installed Heavy Air Brakes (+18% stopping power)");
        return true;

    case EUpgradeId::AuxTanks:
        if (HasAuxTanks)
        {
            OutMessage = TEXT("Auxiliary Fuel Tanks are already installed");
            return false;
        }
        if (Cash < AuxTanksUpgradeCost)
        {
            OutMessage = FString::Printf(TEXT("Need $%d for Auxiliary Fuel Tanks (have $%d)"), AuxTanksUpgradeCost, Cash);
            return false;
        }
        Cash -= AuxTanksUpgradeCost;
        HasAuxTanks = true;
        FuelCapacityLiters = AuxFuelCapacityLiters;
        OutMessage = TEXT("Installed Auxiliary Fuel Tanks (675 L capacity)");
        return true;
    }

    OutMessage = TEXT("Unknown upgrade");
    return false;
}

bool FCareerState::RoadsideRecovery(FString& OutMessage)
{
    const int32 Fee = FMath::Clamp(Cash, 0, MaxRecoveryCost);
    Cash = FMath::Max(0, Cash - Fee);
    FuelLiters = FMath::Clamp(FMath::Max(FuelLiters, RecoveryMinFuelLiters), 0., FuelCapacityLiters);
    if (Wear > RecoveryMaxWear)
    {
        Wear = RecoveryMaxWear;
    }

    if (Fee == 0)
    {
        OutMessage = TEXT("Emergency town assist (Free)   /   90 L diesel & trail repair, job preserved");
    }
    else
    {
        OutMessage = FString::Printf(TEXT("Roadside recovery (-$%d)   /   Rig recovered, job preserved"), Fee);
    }

    return true;
}

TArray<FUpgradeDef> FCareerState::GetUpgrades() const
{
    TArray<FUpgradeDef> List;
    List.Reserve(3);
    List.Add({ EUpgradeId::Turbo, TEXT("Turbocharger"), TEXT("+20% climb torque, +12% fuel burn"), TurboUpgradeCost });
    List.Add({ EUpgradeId::HeavyBrakes, TEXT("Heavy Air Brakes"), TEXT("+18% stopping power"), HeavyBrakesUpgradeCost });
    List.Add({ EUpgradeId::AuxTanks, TEXT("Auxiliary Fuel Tanks"), TEXT("675 L capacity (+50% range)"), AuxTanksUpgradeCost });
    return List;
}

double FCareerState::EstimatedRangeMiles(double GrossKg) const
{
    const double LitersPerKm = FMath::Max(0.05, BaseLitersPerKm(GrossKg) * FuelBurnFactor());
    const double KmRemaining = FMath::Max(0., FuelLiters) / LitersPerKm;
    return KmRemaining * KmToMiles;
}

double FCareerState::PowerFactor() const
{
    return (HasTurbo ? 1.20 : 1.0) * FMath::Lerp(1.0, 0.72, FMath::Clamp(Wear, 0., 1.));
}

double FCareerState::BrakeFactor() const
{
    return (HasHeavyBrakes ? 1.18 : 1.0) * FMath::Lerp(1.0, 0.80, FMath::Clamp(Wear, 0., 1.));
}

double FCareerState::FuelBurnFactor() const
{
    return HasTurbo ? 1.12 : 1.0;
}

double FCareerState::ServiceDiscountFactor() const
{
    return Reliability >= LoyaltyDiscountReliability ? LoyaltyDiscountFactor : 1.0;
}

int32 FCareerState::EstimatedRefuelCost() const
{
    const double Capacity = FMath::Max(1., FuelCapacityLiters);
    if (FuelLiters >= Capacity * 0.995)
    {
        return 0;
    }
    const double NeededLiters = FMath::Max(0., Capacity - FuelLiters);
    return FMath::Max(1, FMath::RoundToInt32(NeededLiters * DieselPricePerLiter * ServiceDiscountFactor()));
}

int32 FCareerState::EstimatedRepairCost() const
{
    if (Wear <= 0.01)
    {
        return 0;
    }
    return FMath::Max(MinRepairCost, FMath::RoundToInt32(FullRepairCost * Wear * ServiceDiscountFactor()));
}

void FCareerState::RecordCheckpoint(FVector Rear, double Heading, FVector TrailerPos, double TrailerHeading, bool bAttached, bool bLoaded)
{
    SafeRear = Rear;
    SafeHeading = Heading;
    SafeTrailerPos = TrailerPos;
    SafeTrailerHeading = TrailerHeading;
    SafeTrailerAttached = bAttached;
    SafeLoaded = bLoaded;
}

bool FCareerState::SaveAtomic(const FString& FilePath) const
{
    if (FilePath.IsEmpty())
    {
        return false;
    }

    const FString Dir = FPaths::GetPath(FilePath);
    if (!Dir.IsEmpty())
    {
        IFileManager::Get().MakeDirectory(*Dir, true);
    }

    const TSharedRef<FJsonObject> Root = CareerToJson(*this);
    FString JsonText;
    const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&JsonText);
    if (!FJsonSerializer::Serialize(Root, Writer) || JsonText.IsEmpty())
    {
        return false;
    }

    const FString TempPath = FilePath + TEXT(".tmp");
    const FString BackupPath = FilePath + TEXT(".bak");

    if (!FFileHelper::SaveStringToFile(JsonText, *TempPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
    {
        return false;
    }

    // Verify read-back & JSON parse of the staged file before touching the live save or backup.
    FCareerState Verified;
    FString VerifyError;
    if (!TryParseCareerFile(TempPath, Verified, VerifyError))
    {
        IFileManager::Get().Delete(*TempPath, false, true);
        return false;
    }

    IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
    bool bBackedUpExisting = false;
    if (PlatformFile.FileExists(*FilePath))
    {
        // Only rotate a valid existing save into .bak so a corrupted live file never overwrites a good backup.
        FCareerState ExistingCheck;
        FString ExistingError;
        if (TryParseCareerFile(FilePath, ExistingCheck, ExistingError))
        {
            if (IFileManager::Get().Copy(*BackupPath, *FilePath, true, true) == COPY_OK)
            {
                bBackedUpExisting = true;
            }
        }
    }

    if (!IFileManager::Get().Move(*FilePath, *TempPath, true, true))
    {
        IFileManager::Get().Delete(*TempPath, false, true);
        return false;
    }

    // On first save (or if no backup existed yet), seed .bak from the verified save so fallback is immediately available.
    if (!bBackedUpExisting && !PlatformFile.FileExists(*BackupPath))
    {
        IFileManager::Get().Copy(*BackupPath, *FilePath, true, true);
    }

    return true;
}

bool FCareerState::LoadWithFallback(const FString& FilePath, FString& OutStatus)
{
    if (FilePath.IsEmpty())
    {
        OutStatus = TEXT("Invalid save path   /   Starting fresh career");
        return false;
    }

    const FString BackupPath = FilePath + TEXT(".bak");
    FCareerState Loaded;
    FString PrimaryError;

    if (TryParseCareerFile(FilePath, Loaded, PrimaryError))
    {
        *this = MoveTemp(Loaded);
        OutStatus = TEXT("Career restored from save");
        return true;
    }

    FString BackupError;
    if (TryParseCareerFile(BackupPath, Loaded, BackupError))
    {
        *this = MoveTemp(Loaded);
        OutStatus = FString::Printf(TEXT("Save unreadable (%s)   /   Recovered from backup"), *PrimaryError);
        return true;
    }

    IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
    if (!PlatformFile.FileExists(*FilePath) && !PlatformFile.FileExists(*BackupPath))
    {
        OutStatus = TEXT("No save found   /   Starting fresh career");
    }
    else
    {
        OutStatus = FString::Printf(TEXT("Save & backup unreadable (%s / %s)   /   Starting fresh career"), *PrimaryError, *BackupError);
    }

    return false;
}
}
