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
    return Obj;
}

bool JsonToContract(const TSharedPtr<FJsonObject>& Obj, FContract& OutContract)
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
    if (!Root->TryGetNumberField(TEXT("SchemaVersion"), SchemaVersion) || SchemaVersion != CareerSaveVersion)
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
        JsonToContract(*ActiveJobObj, Candidate.ActiveJob);
        MaxSeenJobId = FMath::Max(MaxSeenJobId, Candidate.ActiveJob.Id);
    }

    const TArray<TSharedPtr<FJsonValue>>* OffersArray = nullptr;
    if (Root->TryGetArrayField(TEXT("Offers"), OffersArray) && OffersArray)
    {
        for (const TSharedPtr<FJsonValue>& Entry : *OffersArray)
        {
            FContract ParsedOffer;
            if (Entry.IsValid() && Entry->Type == EJson::Object && JsonToContract(Entry->AsObject(), ParsedOffer))
            {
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

    Candidate.NextJobId = FMath::Max(Candidate.NextJobId, MaxSeenJobId + 1);
    if (Candidate.Offers.Num() == 0)
    {
        Candidate.RefreshOffers();
    }

    OutState = MoveTemp(Candidate);
    return true;
}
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

    Offers.Empty(3);

    FContract Standard;
    Standard.Id = AllocJobId();
    Standard.Title = TEXT("Millhaven Freight Co-op -> Riverton Paper Mill");
    Standard.Origin = TEXT("Millhaven Freight Co-op");
    Standard.Destination = TEXT("Riverton Paper Mill");
    Standard.CargoName = TEXT("Crated Replacement Parts");
    Standard.CargoMassKg = 17240.;
    Standard.DistanceMi = 1.42;
    Standard.BasePay = 450;
    Standard.ReverseBonus = 150;
    Standard.RequiresTrailer = true;
    Offers.Add(MoveTemp(Standard));

    FContract Heavy;
    Heavy.Id = AllocJobId();
    Heavy.Title = TEXT("Millhaven Co-op -> Riverton Mill (Heavy)");
    Heavy.Origin = TEXT("Millhaven Freight Co-op");
    Heavy.Destination = TEXT("Riverton Paper Mill");
    Heavy.CargoName = TEXT("Heavy Mill Valve & Bearing Kits");
    Heavy.CargoMassKg = 21500.;
    Heavy.DistanceMi = 1.42;
    Heavy.BasePay = 540;
    Heavy.ReverseBonus = 160;
    Heavy.RequiresTrailer = true;
    Offers.Add(MoveTemp(Heavy));

    FContract Light;
    Light.Id = AllocJobId();
    Light.Title = TEXT("Millhaven Co-op -> Riverton Mill (Light)");
    Light.Origin = TEXT("Millhaven Freight Co-op");
    Light.Destination = TEXT("Riverton Paper Mill");
    Light.CargoName = TEXT("Shop Tools & Electrical Spares");
    Light.CargoMassKg = 11800.;
    Light.DistanceMi = 1.42;
    Light.BasePay = 380;
    Light.ReverseBonus = 120;
    Light.RequiresTrailer = true;
    Offers.Add(MoveTemp(Light));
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
        OutMessage = TEXT("Select a valid freight contract (1-3)");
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
    OutMessage = FString::Printf(TEXT("Accepted #%d: %s   /   Load at Millhaven bay (E)"), ActiveJob.Id, *ActiveJob.CargoName);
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
    RefreshOffers();

    OutMessage = FString::Printf(TEXT("Cancelled contract: %s   ($0 paid)"), *CancelledCargo);
    return true;
}

bool FCareerState::TryLoadAtOrigin(bool bTrailerAttached, bool bInLoadBay, bool bStopped, FString& OutMessage)
{
    if (Stage == EJobStage::None)
    {
        OutMessage = TEXT("No active contract   /   Press J to choose freight");
        return false;
    }

    if (Stage == EJobStage::Loaded)
    {
        OutMessage = TEXT("Cargo already loaded   /   Deliver to Riverton Paper Mill");
        return false;
    }

    if (!bStopped)
    {
        OutMessage = TEXT("Come to a complete stop inside the Millhaven Loading Bay");
        return false;
    }

    if (ActiveJob.RequiresTrailer && !bTrailerAttached)
    {
        OutMessage = TEXT("Couple the dry van trailer (T) before loading");
        return false;
    }

    if (!bInLoadBay)
    {
        OutMessage = TEXT("Pull into the Millhaven Loading Bay to load cargo");
        return false;
    }

    Stage = EJobStage::Loaded;
    SafeLoaded = true;
    OutMessage = FString::Printf(
        TEXT("Loaded %s (%.0f lb)   /   Deliver to Riverton Mill"),
        *ActiveJob.CargoName,
        ActiveJob.CargoMassKg * KgToPounds);
    return true;
}

bool FCareerState::TryUnloadAtDestination(bool bTrailerAttached, bool bInPullBay, bool bInReverseBay, bool bStopped, FString& OutMessage)
{
    if (Stage != EJobStage::Loaded)
    {
        if (Stage == EJobStage::Accepted)
        {
            OutMessage = TEXT("Load cargo at Millhaven Loading Bay before delivering");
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
        OutMessage = TEXT("Come to a complete stop inside a Riverton delivery bay");
        return false;
    }

    if (ActiveJob.RequiresTrailer && !bTrailerAttached)
    {
        OutMessage = TEXT("Keep the loaded trailer coupled to deliver");
        return false;
    }

    if (!bInPullBay && !bInReverseBay)
    {
        OutMessage = TEXT("Park in the Riverton Pull-Through or Reverse Bay to unload");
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

    SettledJobIds.Add(ActiveJob.Id);
    ++CompletedJobs;
    Cash += TotalPaid;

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

    return true;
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

    const double NeededLiters = FMath::Max(0., Capacity - FuelLiters);
    const int32 FullCost = FMath::Max(1, FMath::RoundToInt32(NeededLiters * DieselPricePerLiter));

    if (Cash >= FullCost)
    {
        Cash -= FullCost;
        FuelLiters = Capacity;
        OutMessage = FString::Printf(TEXT("Refueled %.0f L diesel for $%d (Tank full)"), NeededLiters, FullCost);
        return true;
    }

    const int32 Spent = Cash;
    const double BoughtLiters = FMath::Min(NeededLiters, static_cast<double>(Spent) / DieselPricePerLiter);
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

    const int32 FullCost = FMath::Max(MinRepairCost, FMath::RoundToInt32(FullRepairCost * Wear));

    if (Cash >= FullCost)
    {
        Cash -= FullCost;
        Wear = 0.;
        JobStartWear = FMath::Min(JobStartWear, Wear);
        OutMessage = FString::Printf(TEXT("Repaired truck to 100%% condition for $%d"), FullCost);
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
