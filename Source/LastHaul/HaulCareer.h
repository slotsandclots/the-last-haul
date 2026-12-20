#pragma once

#include "CoreMinimal.h"

namespace Haul
{
inline constexpr int32 CareerSaveVersion = 3;
inline constexpr double TractorMassKg = 8620.;
inline constexpr double DryVanTareKg = 6350.;
inline constexpr double FlatbedTareKg = 4760.;
inline constexpr int32 CabPaintCount = 5;
inline constexpr int32 RepaintCost = 75;
inline constexpr int32 RadioStationCount = 4;
inline constexpr int32 MaxRadioVolume = 4;
inline constexpr int32 StartingCash = 850;
inline constexpr double BaseFuelCapacityLiters = 450.;
inline constexpr double AuxFuelCapacityLiters = 675.;
inline constexpr double DieselPricePerLiter = 1.45;
inline constexpr double FullRepairCost = 420.;
inline constexpr int32 MinRepairCost = 20;
inline constexpr int32 TurboUpgradeCost = 650;
inline constexpr int32 HeavyBrakesUpgradeCost = 550;
inline constexpr int32 AuxTanksUpgradeCost = 500;
inline constexpr int32 MaxRecoveryCost = 120;
inline constexpr double RecoveryMinFuelLiters = 90.;
inline constexpr double RecoveryMaxWear = 0.55;
inline constexpr int32 StartingReliability = 100;
inline constexpr int32 MinReliability = 50;
inline constexpr int32 MaxReliability = 150;
inline constexpr int32 LoyaltyDiscountReliability = 115;
inline constexpr double LoyaltyDiscountFactor = 0.90;
inline constexpr int32 RoadsideEventReward = 125;

enum class EJobStage : uint8
{
    None = 0,
    Accepted = 1,
    Loaded = 2
};

enum class EUpgradeId : uint8
{
    Turbo = 0,
    HeavyBrakes = 1,
    AuxTanks = 2
};

enum class EFacilityId : uint8
{
    Millhaven = 0,
    Riverton = 1,
    PineCreek = 2
};

enum class EStockBand : uint8
{
    Critical = 0,
    Low = 1,
    Normal = 2,
    Surplus = 3
};

enum class EWeatherType : uint8
{
    Clear = 0,
    Fog = 1,
    Rain = 2
};

enum class ETrailerType : uint8
{
    DryVan = 0,
    Flatbed = 1
};

enum class ERadioStation : uint8
{
    Off = 0,
    NorthCountryAM = 1,
    ValleyClassics = 2,
    WeatherBand = 3
};

enum class ESteeringFeel : uint8
{
    Gentle = 0,
    Standard = 1,
    Quick = 2
};

inline double TrailerTareKg(ETrailerType Type)
{
    return Type == ETrailerType::Flatbed ? FlatbedTareKg : DryVanTareKg;
}

struct FCabPaintDef
{
    FString Name;
    uint32 BodyRgb = 0;
    uint32 TrimRgb = 0;
};

struct FContract
{
    int32 Id = 0;
    FString Title;
    FString Origin;
    FString Destination;
    FString CargoName;
    double CargoMassKg = 17240.;
    double DistanceMi = 1.42;
    int32 BasePay = 450;
    int32 ReverseBonus = 150;
    bool RequiresTrailer = true;

    EFacilityId OriginId = EFacilityId::Millhaven;
    EFacilityId DestId = EFacilityId::Riverton;
    FString Dispatcher = TEXT("Marge Callahan");
    bool HeavyRouteOnly = false;
    bool IsReturnHaul = false;
    ETrailerType TrailerType = ETrailerType::DryVan;
};

struct FDeliveryReceipt
{
    int32 JobId = 0;
    FString CargoName;
    int32 BasePay = 0;
    int32 ReverseBonus = 0;
    int32 DamagePenalty = 0;
    int32 TotalPaid = 0;
    bool UsedReverseBay = false;
    double ShowTimer = 0;
};

struct FUpgradeDef
{
    EUpgradeId Id = EUpgradeId::Turbo;
    FString Name;
    FString Summary;
    int32 Cost = 0;
};

struct FCareerState
{
    FCareerState();

    int32 Cash = StartingCash;
    int32 CompletedJobs = 0;
    int32 NextJobId = 101;
    TSet<int32> SettledJobIds;
    EJobStage Stage = EJobStage::None;
    FContract ActiveJob;
    TArray<FContract> Offers;
    FDeliveryReceipt LastReceipt;

    double FuelLiters = 420.;
    double FuelCapacityLiters = BaseFuelCapacityLiters;
    double Wear = 0.08;
    double JobStartWear = 0.08;

    bool HasTurbo = false;
    bool HasHeavyBrakes = false;
    bool HasAuxTanks = false;

    FVector SafeRear = FVector(-323, 204, 0);
    double SafeHeading = 0;
    FVector SafeTrailerPos = FVector(-323, 204, 0);
    double SafeTrailerHeading = 0;
    bool SafeTrailerAttached = true;
    bool SafeLoaded = false;

    EStockBand MillhavenStock = EStockBand::Normal;
    EStockBand RivertonPartsStock = EStockBand::Low;
    EStockBand RivertonPaperStock = EStockBand::Low;
    EStockBand PineCreekTimberStock = EStockBand::Normal;
    int32 Reliability = StartingReliability;
    bool RoadsideEventActive = true;
    int32 EventsHelped = 0;
    EWeatherType Weather = EWeatherType::Clear;
    double TimeOfDayHours = 10.5;
    int32 JobsSinceLastEvent = 0;
    double EconomyRecoveryHours = 0.;

    // Milestone 6
    ETrailerType CurrentTrailer = ETrailerType::DryVan;
    ERadioStation Radio = ERadioStation::Off;
    int32 RadioVolume = 3;
    int32 CabPaint = 0;
    ESteeringFeel SteeringFeel = ESteeringFeel::Standard;
    bool UseKmh = false;
    bool OverlookDiscovered = false;

    static FString TrailerName(ETrailerType Type);
    static FString RadioName(ERadioStation Station);
    static FString SteeringFeelName(ESteeringFeel Feel);
    static const FCabPaintDef& CabPaintDef(int32 Index);
    double SteeringFactor() const;
    ERadioStation CycleRadio();
    int32 CycleRadioVolume();
    ESteeringFeel CycleSteeringFeel();
    bool Repaint(FString& OutMessage);
    bool DiscoverOverlook(FString& OutMessage);

    static FString StockBandName(EStockBand Band);
    static FString FacilityName(EFacilityId Id);
    static FString WeatherName(EWeatherType W);

    void ResetNewCareer();
    void RefreshOffers();

    bool AcceptOffer(int32 OfferIndex, FString& OutMessage);
    bool CancelActiveJob(FString& OutMessage);
    bool TryLoadAtFacility(EFacilityId AtFacility, bool bTrailerAttached, bool bStopped, FString& OutMessage);
    bool TryLoadAtOrigin(bool bTrailerAttached, bool bInLoadBay, bool bStopped, FString& OutMessage);
    bool TryUnloadAtFacility(EFacilityId AtFacility, bool bTrailerAttached, bool bInReverseBay, bool bStopped, FString& OutMessage);
    bool TryUnloadAtDestination(bool bTrailerAttached, bool bInPullBay, bool bInReverseBay, bool bStopped, FString& OutMessage);
    bool CompleteRoadsideEvent(bool bStopped, bool bInZone, FString& OutMessage);

    void ConsumeFuelAndWear(double DistanceMeters, double Throttle, double GrossKg, double dt);
    void ApplyImpactWear(double ImpactSpeedMs);
    void TickEconomy(double DeltaHours);

    bool Refuel(FString& OutMessage);
    bool Repair(FString& OutMessage);
    bool BuyUpgrade(EUpgradeId Id, FString& OutMessage);
    bool RoadsideRecovery(FString& OutMessage);

    TArray<FUpgradeDef> GetUpgrades() const;
    double EstimatedRangeMiles(double GrossKg) const;
    double PowerFactor() const;
    double BrakeFactor() const;
    double FuelBurnFactor() const;
    double ServiceDiscountFactor() const;
    int32 EstimatedRefuelCost() const;
    int32 EstimatedRepairCost() const;

    void RecordCheckpoint(FVector Rear, double Heading, FVector TrailerPos, double TrailerHeading, bool bAttached, bool bLoaded);
    bool SaveAtomic(const FString& FilePath) const;
    bool LoadWithFallback(const FString& FilePath, FString& OutStatus);
};
}
