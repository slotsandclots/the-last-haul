// Checks of truck upkeep: diesel, wear, the service station, upgrades and roadside recovery.
//
// These run the game's real rules (Source/LastHaul/HaulCareer.cpp). Prices pinned here
// come from the project README.md or the Documentation specs.
#include "harness.h"

#include <cmath>

using namespace Haul;
using namespace HaulTest;

namespace
{
constexpr double LoadedRigKg = EmptyRigKg + 17240.;
}

HAUL_TEST(Upkeep, DrivingBurnsDieselAndHeavierLoadsBurnMore)
{
    FCareerState Empty = NewCareer();
    FCareerState Loaded = NewCareer();
    Empty.ConsumeFuelAndWear(1000., 0.7, EmptyRigKg, 0.);
    Loaded.ConsumeFuelAndWear(1000., 0.7, LoadedRigKg, 0.);

    const double EmptyBurn = 420. - Empty.FuelLiters;
    const double LoadedBurn = 420. - Loaded.FuelLiters;
    CHECK(EmptyBurn > 0.);
    CHECK(LoadedBurn > EmptyBurn);

    // A heavier foot burns more over the same distance.
    FCareerState Gentle = NewCareer();
    FCareerState Flat = NewCareer();
    Gentle.ConsumeFuelAndWear(1000., 0.2, LoadedRigKg, 0.);
    Flat.ConsumeFuelAndWear(1000., 1.0, LoadedRigKg, 0.);
    CHECK(Flat.FuelLiters < Gentle.FuelLiters);
}

HAUL_TEST(Upkeep, IdlingBurnsALittleDieselButAddsNoWear)
{
    FCareerState Career = NewCareer();
    Career.ConsumeFuelAndWear(0., 0., LoadedRigKg, 100.);
    CHECK(Career.FuelLiters < 420.);
    CHECK(Career.FuelLiters > 419.);
    CHECK_NEAR(Career.Wear, 0.08, 1e-12);
}

HAUL_TEST(Upkeep, FuelAndWearStayInsideTheirLimits)
{
    FCareerState Career = NewCareer();
    Career.ConsumeFuelAndWear(1.0e9, 1.0, LoadedRigKg, 1.0e6);
    CHECK_NEAR(Career.FuelLiters, 0., 1e-12);
    CHECK_NEAR(Career.Wear, 1.0, 1e-12);

    // Nonsense inputs (driving backwards in time or distance) never hand diesel back.
    FCareerState Odd = NewCareer();
    Odd.ConsumeFuelAndWear(-5000., 0.5, LoadedRigKg, -60.);
    CHECK_NEAR(Odd.FuelLiters, 420., 1e-12);
    CHECK_NEAR(Odd.Wear, 0.08, 1e-12);
    Odd.ConsumeFuelAndWear(1000., 5.0, LoadedRigKg, 0.);
    Odd.ConsumeFuelAndWear(1000., -5.0, LoadedRigKg, 0.);
    CHECK(Odd.FuelLiters < 420. && Odd.FuelLiters > 0.);
}

HAUL_TEST(Upkeep, RangeEstimateFollowsFuelAndWeight)
{
    FCareerState Career = NewCareer();
    const double EmptyRange = Career.EstimatedRangeMiles(EmptyRigKg);
    const double LoadedRange = Career.EstimatedRangeMiles(LoadedRigKg);
    CHECK(EmptyRange > LoadedRange);
    CHECK(LoadedRange > 0.);

    Career.FuelLiters = 210.;
    CHECK_NEAR(Career.EstimatedRangeMiles(LoadedRigKg), LoadedRange / 2., 1e-6);
    Career.FuelLiters = 0.;
    CHECK_NEAR(Career.EstimatedRangeMiles(LoadedRigKg), 0., 1e-12);

    // The estimate is for steady driving at moderate throttle (a heavy foot burns more
    // and gets less far). At that pace it must match what driving really burns: after
    // 99% of the estimated distance there is still diesel left, and after all of it the
    // tank is all but empty.
    FCareerState Driver = NewCareer();
    const int RangeKm = static_cast<int>(Driver.EstimatedRangeMiles(LoadedRigKg) / 0.621371192);
    for (int Km = 0; Km < RangeKm; ++Km)
    {
        if (Km == RangeKm * 99 / 100)
        {
            CHECK(Driver.FuelLiters > 0.);
        }
        Driver.ConsumeFuelAndWear(1000., 0.75, LoadedRigKg, 0.);
    }
    CHECK(Driver.FuelLiters < 420. * 0.01);
}

HAUL_TEST(Upkeep, OnlyRealImpactsAddWear)
{
    FCareerState Career = NewCareer();
    Career.ApplyImpactWear(0.5);
    Career.ApplyImpactWear(1.5);
    CHECK_NEAR(Career.Wear, 0.08, 1e-12); // gentle bumps are free

    Career.ApplyImpactWear(1.6);
    CHECK_NEAR(Career.Wear, 0.09, 1e-9); // the smallest real hit costs 1%

    FCareerState Crash = NewCareer();
    Crash.ApplyImpactWear(30.);
    CHECK_NEAR(Crash.Wear, 0.20, 1e-9); // one hit never costs more than 12%

    double Previous = 0.;
    for (int Speed = 0; Speed <= 40; ++Speed)
    {
        FCareerState Sweep = NewCareer();
        Sweep.ApplyImpactWear(Speed);
        const double Added = Sweep.Wear - 0.08;
        CHECK(Added >= Previous - 1e-12);
        Previous = Added;
    }

    FCareerState Wreck = NewCareer();
    for (int Hit = 0; Hit < 50; ++Hit)
    {
        Wreck.ApplyImpactWear(30.);
    }
    CHECK_NEAR(Wreck.Wear, 1.0, 1e-12);
}

HAUL_TEST(Upkeep, RefuelFillsTheTankAtTheDocumentedPrice)
{
    FCareerState Career = NewCareer();
    Career.FuelLiters = 410.; // 40 L short of full, at $1.45 per litre, is $58
    CHECK_EQ(Career.EstimatedRefuelCost(), 58);
    FString Message;
    REQUIRE(Career.Refuel(Message));
    CHECK_EQ(Career.Cash, 850 - 58);
    CHECK_NEAR(Career.FuelLiters, 450., 1e-9);

    CHECK_EQ(Career.EstimatedRefuelCost(), 0);
    CHECK(!Career.Refuel(Message)); // already full
    CHECK_EQ(Career.Cash, 850 - 58);
}

HAUL_TEST(Upkeep, RefuelWithLittleCashBuysWhatItCan)
{
    FCareerState Career = NewCareer();
    Career.FuelLiters = 0.;
    Career.Cash = 29;
    FString Message;
    REQUIRE(Career.Refuel(Message));
    CHECK_EQ(Career.Cash, 0);
    CHECK_NEAR(Career.FuelLiters, 20., 1e-9); // $29 at $1.45 per litre

    CHECK(!Career.Refuel(Message)); // nothing left to spend
    CHECK_EQ(Career.Cash, 0);
    CHECK_NEAR(Career.FuelLiters, 20., 1e-9);
}

HAUL_TEST(Upkeep, RepairRestoresTheTruckAtAFairPrice)
{
    FCareerState Career = NewCareer();
    CHECK_EQ(Career.EstimatedRepairCost(), 34); // 8% wear of a $420 full repair
    FString Message;
    REQUIRE(Career.Repair(Message));
    CHECK_EQ(Career.Cash, 850 - 34);
    CHECK_NEAR(Career.Wear, 0., 1e-12);

    CHECK_EQ(Career.EstimatedRepairCost(), 0);
    CHECK(!Career.Repair(Message)); // already in top condition
    CHECK_EQ(Career.Cash, 850 - 34);

    FCareerState Light = NewCareer();
    Light.Wear = 0.02;
    CHECK_EQ(Light.EstimatedRepairCost(), 20); // minimum shop charge
    REQUIRE(Light.Repair(Message));
    CHECK_EQ(Light.Cash, 850 - 20);

    FCareerState Wrecked = NewCareer();
    Wrecked.Wear = 1.0;
    CHECK_EQ(Wrecked.EstimatedRepairCost(), 420);
}

HAUL_TEST(Upkeep, RepairWithLittleCashFixesPartOfTheDamage)
{
    FCareerState Career = NewCareer();
    Career.Wear = 0.5; // full repair would be $210
    Career.Cash = 21;  // a tenth of that
    FString Message;
    REQUIRE(Career.Repair(Message));
    CHECK_EQ(Career.Cash, 0);
    CHECK_NEAR(Career.Wear, 0.45, 1e-9);

    CHECK(!Career.Repair(Message)); // nothing left to spend
    CHECK_NEAR(Career.Wear, 0.45, 1e-9);
}

HAUL_TEST(Upkeep, LoyaltyDiscountTakesTenPercentOffDieselAndRepairs)
{
    FCareerState Career = NewCareer();
    Career.Reliability = 115;
    Career.FuelLiters = 410.;
    Career.Wear = 0.5;
    CHECK_EQ(Career.EstimatedRefuelCost(), 52);  // $58 less 10% is $52.20
    CHECK_EQ(Career.EstimatedRepairCost(), 189); // $210 less 10%
    FString Message;
    REQUIRE(Career.Refuel(Message));
    CHECK_EQ(Career.Cash, 850 - 52);
    REQUIRE(Career.Repair(Message));
    CHECK_EQ(Career.Cash, 850 - 52 - 189);
}

HAUL_TEST(Upkeep, LoyaltyDiscountIsOnlyForDieselAndRepairs)
{
    // The README gives the 10% off "on diesel and repairs". Upgrades and the recovery
    // tow stay at full price.
    FCareerState Career = NewCareer();
    Career.Reliability = 150;
    Career.Cash = 5000;
    FString Message;
    REQUIRE(Career.BuyUpgrade(EUpgradeId::Turbo, Message));
    CHECK_EQ(Career.Cash, 5000 - 650);
    REQUIRE(Career.BuyUpgrade(EUpgradeId::HeavyBrakes, Message));
    CHECK_EQ(Career.Cash, 5000 - 650 - 550);
    REQUIRE(Career.BuyUpgrade(EUpgradeId::AuxTanks, Message));
    CHECK_EQ(Career.Cash, 5000 - 650 - 550 - 500);
    REQUIRE(Career.RoadsideRecovery(Message));
    CHECK_EQ(Career.Cash, 5000 - 650 - 550 - 500 - 120);
}

HAUL_TEST(Upkeep, QuotedPriceIsAlwaysThePriceCharged)
{
    // The garage screen shows EstimatedRefuelCost / EstimatedRepairCost. Whatever state the
    // truck is in, paying must take exactly the quoted amount.
    for (int32 Reliability : { 100, 114, 115, 150 })
    {
        for (int Step = 0; Step <= 20; ++Step)
        {
            FCareerState Fuel = NewCareer();
            Fuel.Cash = 5000;
            Fuel.Reliability = Reliability;
            Fuel.FuelLiters = 450. * Step / 20.;
            const int32 FuelQuote = Fuel.EstimatedRefuelCost();
            FString Message;
            if (Fuel.Refuel(Message))
            {
                CHECK_EQ(5000 - Fuel.Cash, FuelQuote);
                CHECK_NEAR(Fuel.FuelLiters, 450., 1e-9);
            }
            else
            {
                CHECK_EQ(FuelQuote, 0);
                CHECK_EQ(Fuel.Cash, 5000);
            }

            FCareerState Shop = NewCareer();
            Shop.Cash = 5000;
            Shop.Reliability = Reliability;
            Shop.Wear = Step / 20.;
            const int32 RepairQuote = Shop.EstimatedRepairCost();
            if (Shop.Repair(Message))
            {
                CHECK_EQ(5000 - Shop.Cash, RepairQuote);
                CHECK_NEAR(Shop.Wear, 0., 1e-12);
            }
            else
            {
                CHECK_EQ(RepairQuote, 0);
                CHECK_EQ(Shop.Cash, 5000);
            }
        }
    }
}

HAUL_TEST(Upkeep, DamageAfterAMidHaulRepairStillCounts)
{
    // A repair in the middle of a haul must not buy immunity for the rest of the trip.
    // (Whether a repair should also wipe the penalty for damage done before it is a design
    // choice the documents do not settle, so that is deliberately not checked here.)
    FCareerState Career = NewCareer();
    REQUIRE(AcceptAndLoad(Career, PartsSlot));
    FString Message;
    REQUIRE(Career.Repair(Message)); // truck back to 0% wear
    Career.ApplyImpactWear(3.5);     // a knock after leaving the shop: 5% wear, 2% over the allowance
    REQUIRE(Career.TryUnloadAtFacility(EFacilityId::Riverton, true, false, true, Message));
    CHECK_EQ(Career.LastReceipt.DamagePenalty, 20);
    CHECK_EQ(Career.Reliability, 100);
}

HAUL_TEST(Upkeep, UpgradesCostWhatTheGarageSays)
{
    FCareerState Career = NewCareer();
    const TArray<FUpgradeDef> Listed = Career.GetUpgrades();
    REQUIRE(Listed.Num() == 3);
    CHECK_EQ(Listed[0].Cost, 650);
    CHECK_EQ(Listed[1].Cost, 550);
    CHECK_EQ(Listed[2].Cost, 500);

    for (const FUpgradeDef& Upgrade : Listed)
    {
        FCareerState Buyer = NewCareer();
        Buyer.Cash = 1000;
        FString Message;
        REQUIRE(Buyer.BuyUpgrade(Upgrade.Id, Message));
        CHECK_EQ(1000 - Buyer.Cash, Upgrade.Cost); // charged exactly the listed price
        CHECK(!Buyer.BuyUpgrade(Upgrade.Id, Message)); // cannot be bought twice
        CHECK_EQ(1000 - Buyer.Cash, Upgrade.Cost);
    }
}

HAUL_TEST(Upkeep, UpgradesAreRefusedWithoutEnoughCash)
{
    FCareerState Career = NewCareer();
    Career.Cash = 499;
    FString Message;
    CHECK(!Career.BuyUpgrade(EUpgradeId::Turbo, Message));
    CHECK(!Career.BuyUpgrade(EUpgradeId::HeavyBrakes, Message));
    CHECK(!Career.BuyUpgrade(EUpgradeId::AuxTanks, Message));
    CHECK_EQ(Career.Cash, 499);
    CHECK(!Career.HasTurbo && !Career.HasHeavyBrakes && !Career.HasAuxTanks);

    Career.Cash = 500;
    CHECK(Career.BuyUpgrade(EUpgradeId::AuxTanks, Message));
    CHECK_EQ(Career.Cash, 0);
}

HAUL_TEST(Upkeep, UpgradesDoWhatTheySay)
{
    FCareerState Stock = NewCareer();
    FCareerState Tuned = NewCareer();
    Tuned.Cash = 5000;
    FString Message;
    REQUIRE(Tuned.BuyUpgrade(EUpgradeId::Turbo, Message));
    REQUIRE(Tuned.BuyUpgrade(EUpgradeId::HeavyBrakes, Message));
    REQUIRE(Tuned.BuyUpgrade(EUpgradeId::AuxTanks, Message));

    CHECK_NEAR(Tuned.PowerFactor() / Stock.PowerFactor(), 1.20, 1e-9);       // +20% torque
    CHECK_NEAR(Tuned.FuelBurnFactor() / Stock.FuelBurnFactor(), 1.12, 1e-9); // +12% fuel burn
    CHECK_NEAR(Tuned.BrakeFactor() / Stock.BrakeFactor(), 1.18, 1e-9);       // +18% stopping power
    CHECK_NEAR(Tuned.FuelCapacityLiters, 675., 1e-9);
    CHECK_NEAR(Tuned.FuelLiters, 420., 1e-9); // bigger tanks arrive empty, diesel is not free

    // The turbo's thirst is real: same trip, more diesel.
    FCareerState StockTrip = NewCareer();
    FCareerState TurboTrip = NewCareer();
    TurboTrip.HasTurbo = true;
    StockTrip.ConsumeFuelAndWear(5000., 0.8, LoadedRigKg, 0.);
    TurboTrip.ConsumeFuelAndWear(5000., 0.8, LoadedRigKg, 0.);
    CHECK(TurboTrip.FuelLiters < StockTrip.FuelLiters);

    // The bigger tank really fills to 675 L.
    REQUIRE(Tuned.Refuel(Message));
    CHECK_NEAR(Tuned.FuelLiters, 675., 1e-9);
}

HAUL_TEST(Upkeep, AWornTruckIsWeakerButNeverDead)
{
    double PreviousPower = 10.;
    double PreviousBrakes = 10.;
    for (int Step = 0; Step <= 10; ++Step)
    {
        FCareerState Career = NewCareer();
        Career.Wear = Step / 10.;
        CHECK(Career.PowerFactor() < PreviousPower);
        CHECK(Career.BrakeFactor() < PreviousBrakes);
        CHECK(Career.PowerFactor() > 0.5);
        CHECK(Career.BrakeFactor() > 0.5);
        PreviousPower = Career.PowerFactor();
        PreviousBrakes = Career.BrakeFactor();
    }
}

HAUL_TEST(Upkeep, RoadsideRecoveryCostsAtMost120AndIsFreeWhenBroke)
{
    FString Message;

    FCareerState Rich = NewCareer();
    CHECK(Rich.RoadsideRecovery(Message));
    CHECK_EQ(Rich.Cash, 850 - 120);

    FCareerState Poor = NewCareer();
    Poor.Cash = 50;
    CHECK(Poor.RoadsideRecovery(Message));
    CHECK_EQ(Poor.Cash, 0);

    FCareerState Broke = NewCareer();
    Broke.Cash = 0;
    CHECK(Broke.RoadsideRecovery(Message));
    CHECK_EQ(Broke.Cash, 0);
}

HAUL_TEST(Upkeep, RoadsideRecoveryGetsTheRigMovingAndKeepsTheJob)
{
    FCareerState Career = NewCareer();
    REQUIRE(AcceptAndLoad(Career, HeavySlot));
    const int32 ActiveId = Career.ActiveJob.Id;
    Career.Cash = 0;
    Career.FuelLiters = 0.;
    Career.Wear = 0.90;

    FString Message;
    REQUIRE(Career.RoadsideRecovery(Message));
    CHECK(Career.FuelLiters >= 90.);
    CHECK(Career.Wear <= 0.55 + 1e-12);
    CHECK_EQ(Career.Stage, EJobStage::Loaded);
    CHECK_EQ(Career.ActiveJob.Id, ActiveId);

    // And the rescued haul can still be finished and paid.
    REQUIRE(Career.TryUnloadAtFacility(EFacilityId::Riverton, true, false, true, Message));
    CHECK(Career.Cash > 0);
}

HAUL_TEST(Upkeep, RoadsideRecoveryNeverMakesTheTruckWorse)
{
    FCareerState Career = NewCareer();
    Career.FuelLiters = 300.;
    Career.Wear = 0.20;
    FString Message;
    REQUIRE(Career.RoadsideRecovery(Message));
    CHECK_NEAR(Career.FuelLiters, 300., 1e-12);
    CHECK_NEAR(Career.Wear, 0.20, 1e-12);
}
