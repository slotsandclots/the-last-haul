#pragma once

#include "CoreMinimal.h"

namespace Haul
{
inline constexpr int32 CareerSaveVersion = 1;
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

    void ResetNewCareer();
    void RefreshOffers();

    bool AcceptOffer(int32 OfferIndex, FString& OutMessage);
    bool CancelActiveJob(FString& OutMessage);
    bool TryLoadAtOrigin(bool bTrailerAttached, bool bInLoadBay, bool bStopped, FString& OutMessage);
    bool TryUnloadAtDestination(bool bTrailerAttached, bool bInPullBay, bool bInReverseBay, bool bStopped, FString& OutMessage);

    void ConsumeFuelAndWear(double DistanceMeters, double Throttle, double GrossKg, double dt);
    void ApplyImpactWear(double ImpactSpeedMs);

    bool Refuel(FString& OutMessage);
    bool Repair(FString& OutMessage);
    bool BuyUpgrade(EUpgradeId Id, FString& OutMessage);
    bool RoadsideRecovery(FString& OutMessage);

    TArray<FUpgradeDef> GetUpgrades() const;
    double EstimatedRangeMiles(double GrossKg) const;
    double PowerFactor() const;
    double BrakeFactor() const;
    double FuelBurnFactor() const;

    void RecordCheckpoint(FVector Rear, double Heading, FVector TrailerPos, double TrailerHeading, bool bAttached, bool bLoaded);
    bool SaveAtomic(const FString& FilePath) const;
    bool LoadWithFallback(const FString& FilePath, FString& OutStatus);
};
}
