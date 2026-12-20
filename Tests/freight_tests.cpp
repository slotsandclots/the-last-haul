// Checks of the freight economy: the freight board, accepting / loading / delivering,
// pay, the regional stock bands, Reliability, Hank's roadside assist.
//
// These run the game's real rules (Source/LastHaul/HaulCareer.cpp). Where a number
// is pinned here, it comes from the project README.md or the Documentation specs
// (M2_M3_Spec.md, M4_M5_Spec.md). If the design changes on purpose, change the
// documents and the number here together.
#include "harness.h"

#include <cmath>
#include <limits>

using namespace Haul;
using namespace HaulTest;

namespace
{
constexpr double PoundsPerKg = 2.20462262;
}

HAUL_TEST(Freight, NewCareerStartsAsDocumented)
{
    const FCareerState Career = NewCareer();
    CHECK_EQ(Career.Cash, 850);
    CHECK_EQ(Career.CompletedJobs, 0);
    CHECK_EQ(Career.SettledJobIds.Num(), 0);
    CHECK_EQ(Career.Stage, EJobStage::None);
    CHECK_NEAR(Career.FuelLiters, 420., 1e-9);
    CHECK_NEAR(Career.FuelCapacityLiters, 450., 1e-9);
    CHECK_NEAR(Career.Wear, 0.08, 1e-9);
    CHECK_EQ(Career.Reliability, 100);
    CHECK(!Career.HasTurbo && !Career.HasHeavyBrakes && !Career.HasAuxTanks);
    CHECK_EQ(Career.MillhavenStock, EStockBand::Normal);
    CHECK_EQ(Career.RivertonPartsStock, EStockBand::Low);
    CHECK_EQ(Career.RivertonPaperStock, EStockBand::Low);
    CHECK_EQ(Career.PineCreekTimberStock, EStockBand::Normal);
    CHECK(Career.RoadsideEventActive);
    CHECK_EQ(Career.Weather, EWeatherType::Clear);
}

HAUL_TEST(Freight, BoardOffersTheFourDocumentedContracts)
{
    const FCareerState Career = NewCareer();
    REQUIRE(Career.Offers.Num() == 4);

    const FContract& Parts = Career.Offers[PartsSlot];
    CHECK_EQ(Parts.CargoName.Std(), "Crated Replacement Parts");
    CHECK_EQ(Parts.OriginId, EFacilityId::Millhaven);
    CHECK_EQ(Parts.DestId, EFacilityId::Riverton);
    CHECK_EQ(Parts.BasePay, 450 + 60); // +$60 urgency: Riverton parts stock starts Low
    CHECK_EQ(Parts.ReverseBonus, 150);
    CHECK_NEAR(Parts.CargoMassKg * PoundsPerKg, 38000., 100.);
    CHECK(!Parts.IsReturnHaul);

    const FContract& Heavy = Career.Offers[HeavySlot];
    CHECK_EQ(Heavy.CargoName.Std(), "Heavy Mill Valve & Bearing Kits");
    CHECK_EQ(Heavy.OriginId, EFacilityId::Millhaven);
    CHECK_EQ(Heavy.DestId, EFacilityId::Riverton);
    CHECK_EQ(Heavy.BasePay, 540);
    CHECK_EQ(Heavy.ReverseBonus, 160);
    CHECK_NEAR(Heavy.CargoMassKg * PoundsPerKg, 47400., 100.);
    CHECK(!Heavy.IsReturnHaul);

    const FContract& Paper = Career.Offers[ReturnPaperSlot];
    CHECK_EQ(Paper.CargoName.Std(), "Boxed Paper & Pulp Rolls");
    CHECK_EQ(Paper.OriginId, EFacilityId::Riverton);
    CHECK_EQ(Paper.DestId, EFacilityId::Millhaven);
    CHECK_EQ(Paper.BasePay, 460); // not boosted yet: Riverton paper stock starts Low
    CHECK_EQ(Paper.ReverseBonus, 140);
    CHECK_NEAR(Paper.CargoMassKg * PoundsPerKg, 32000., 100.);
    CHECK(Paper.IsReturnHaul);

    const FContract& Lumber = Career.Offers[LumberSlot];
    CHECK_EQ(Lumber.CargoName.Std(), "Bundled Cedar Lumber & Mill Shims");
    CHECK_EQ(Lumber.OriginId, EFacilityId::PineCreek);
    CHECK_EQ(Lumber.DestId, EFacilityId::Millhaven);
    CHECK_EQ(Lumber.BasePay, 430); // no urgency: Millhaven stock starts Normal
    CHECK_EQ(Lumber.ReverseBonus, 120);
    CHECK_NEAR(Lumber.CargoMassKg * PoundsPerKg, 34000., 100.);
    CHECK(!Lumber.IsReturnHaul);

    for (const FContract& Offer : Career.Offers)
    {
        CHECK(Offer.Id >= 101);
        CHECK(Offer.RequiresTrailer);
        CHECK(!Offer.Title.IsEmpty());
        CHECK(!Offer.Dispatcher.IsEmpty());
        CHECK_EQ(Offer.Origin.Std(), FCareerState::FacilityName(Offer.OriginId).Std());
        CHECK_EQ(Offer.Destination.Std(), FCareerState::FacilityName(Offer.DestId).Std());
    }
}

HAUL_TEST(Freight, OfferIdsAreUnique)
{
    const FCareerState Career = NewCareer();
    TSet<int32> Seen;
    for (const FContract& Offer : Career.Offers)
    {
        CHECK(!Seen.Contains(Offer.Id));
        Seen.Add(Offer.Id);
    }
    CHECK_EQ(Seen.Num(), 4);
}

HAUL_TEST(Freight, US2OnlyFlagMatchesTheBridgeLimit)
{
    // A contract must be flagged "US 2 only" exactly when its loaded rig would be over
    // the VT 14 bridge limit. Otherwise the board would either send a legal load the long
    // way round, or send an overweight one onto the bridge without warning.
    const FCareerState Career = NewCareer();
    bool bSawLegal = false;
    bool bSawHeavy = false;
    for (const FContract& Offer : Career.Offers)
    {
        const bool bOverLimit = EmptyRigKg + Offer.CargoMassKg > BridgeLimitKg;
        CHECK_EQ(Offer.HeavyRouteOnly, bOverLimit);
        bSawLegal |= !bOverLimit;
        bSawHeavy |= bOverLimit;
    }
    CHECK(bSawLegal);
    CHECK(bSawHeavy);

    // The README's gross weights: 71,000 lb for parts, 80,400 lb for the heavy kits.
    CHECK_NEAR((EmptyRigKg + Career.Offers[PartsSlot].CargoMassKg) * PoundsPerKg, 71000., 100.);
    CHECK_NEAR((EmptyRigKg + Career.Offers[HeavySlot].CargoMassKg) * PoundsPerKg, 80400., 100.);
}

HAUL_TEST(Freight, AcceptRefusesBadSlotsAndSecondContract)
{
    FCareerState Career = NewCareer();
    FString Message;
    CHECK(!Career.AcceptOffer(-1, Message));
    CHECK(!Career.AcceptOffer(4, Message));
    CHECK(!Message.IsEmpty());
    CHECK_EQ(Career.Stage, EJobStage::None);

    REQUIRE(Career.AcceptOffer(PartsSlot, Message));
    CHECK_EQ(Career.Stage, EJobStage::Accepted);
    const int32 ActiveId = Career.ActiveJob.Id;
    CHECK(ActiveId > 0);

    CHECK(!Career.AcceptOffer(HeavySlot, Message));
    CHECK_EQ(Career.ActiveJob.Id, ActiveId);
}

HAUL_TEST(Freight, LoadingNeedsContractStopTrailerAndRightYard)
{
    FCareerState Career = NewCareer();
    FString Message;

    CHECK(!Career.TryLoadAtFacility(EFacilityId::Millhaven, true, true, Message)); // no contract yet

    REQUIRE(Career.AcceptOffer(PartsSlot, Message));
    CHECK(!Career.TryLoadAtFacility(EFacilityId::Millhaven, true, false, Message)); // still rolling
    CHECK(!Career.TryLoadAtFacility(EFacilityId::Millhaven, false, true, Message)); // no trailer
    CHECK(!Career.TryLoadAtFacility(EFacilityId::Riverton, true, true, Message));   // wrong yard
    CHECK(!Career.TryLoadAtFacility(EFacilityId::PineCreek, true, true, Message));  // wrong yard
    CHECK_EQ(Career.Stage, EJobStage::Accepted);

    CHECK(!Career.TryLoadAtOrigin(true, false, true, Message)); // at the yard but outside the bay
    CHECK_EQ(Career.Stage, EJobStage::Accepted);

    CHECK(Career.TryLoadAtOrigin(true, true, true, Message));
    CHECK_EQ(Career.Stage, EJobStage::Loaded);
    CHECK(Career.SafeLoaded);

    CHECK(!Career.TryLoadAtFacility(EFacilityId::Millhaven, true, true, Message)); // already loaded
    CHECK_EQ(Career.Stage, EJobStage::Loaded);
}

HAUL_TEST(Freight, DeliveryNeedsLoadStopTrailerAndRightYard)
{
    FCareerState Career = NewCareer();
    FString Message;
    const int32 StartCash = Career.Cash;

    CHECK(!Career.TryUnloadAtFacility(EFacilityId::Riverton, true, false, true, Message)); // nothing to deliver

    REQUIRE(Career.AcceptOffer(PartsSlot, Message));
    CHECK(!Career.TryUnloadAtFacility(EFacilityId::Riverton, true, false, true, Message)); // accepted, never loaded

    REQUIRE(Career.TryLoadAtFacility(EFacilityId::Millhaven, true, true, Message));
    CHECK(!Career.TryUnloadAtFacility(EFacilityId::Riverton, true, false, false, Message));  // still rolling
    CHECK(!Career.TryUnloadAtFacility(EFacilityId::Riverton, false, false, true, Message));  // trailer dropped
    CHECK(!Career.TryUnloadAtFacility(EFacilityId::Millhaven, true, false, true, Message));  // wrong yard
    CHECK(!Career.TryUnloadAtFacility(EFacilityId::PineCreek, true, false, true, Message));  // wrong yard
    CHECK(!Career.TryUnloadAtDestination(true, false, false, true, Message));                // outside both bays

    // None of the refused attempts paid anything or lost the load.
    CHECK_EQ(Career.Cash, StartCash);
    CHECK_EQ(Career.Stage, EJobStage::Loaded);
    CHECK_EQ(Career.CompletedJobs, 0);

    CHECK(Career.TryUnloadAtDestination(true, true, false, true, Message));
    CHECK_EQ(Career.Stage, EJobStage::None);
    CHECK_EQ(Career.CompletedJobs, 1);
}

HAUL_TEST(Freight, PullThroughDeliveryPaysBaseOnly)
{
    FCareerState Career = NewCareer();
    REQUIRE(AcceptAndLoad(Career, PartsSlot));
    const int32 JobId = Career.ActiveJob.Id;
    FString Message;
    REQUIRE(Career.TryUnloadAtFacility(EFacilityId::Riverton, true, false, true, Message));

    CHECK_EQ(Career.Cash, 850 + 510);
    CHECK_EQ(Career.LastReceipt.JobId, JobId);
    CHECK_EQ(Career.LastReceipt.BasePay, 510);
    CHECK_EQ(Career.LastReceipt.ReverseBonus, 0);
    CHECK_EQ(Career.LastReceipt.DamagePenalty, 0);
    CHECK_EQ(Career.LastReceipt.TotalPaid, 510);
    CHECK(!Career.LastReceipt.UsedReverseBay);
    CHECK(Career.SettledJobIds.Contains(JobId));
    CHECK(!Career.SafeLoaded);
}

HAUL_TEST(Freight, ReverseBayDeliveryAddsTheSkillBonus)
{
    FCareerState Career = NewCareer();
    REQUIRE(Deliver(Career, PartsSlot, true));
    CHECK_EQ(Career.Cash, 850 + 510 + 150);
    CHECK_EQ(Career.LastReceipt.ReverseBonus, 150);
    CHECK_EQ(Career.LastReceipt.TotalPaid, 660);
    CHECK(Career.LastReceipt.UsedReverseBay);

    FCareerState HeavyCareer = NewCareer();
    REQUIRE(Deliver(HeavyCareer, HeavySlot, true));
    CHECK_EQ(HeavyCareer.Cash, 850 + 540 + 160);
}

HAUL_TEST(Freight, AContractCanNeverBePaidTwice)
{
    FCareerState Career = NewCareer();
    REQUIRE(AcceptAndLoad(Career, PartsSlot));
    const int32 JobId = Career.ActiveJob.Id;
    FString Message;
    REQUIRE(Career.TryUnloadAtFacility(EFacilityId::Riverton, true, true, true, Message));
    const int32 CashAfter = Career.Cash;

    CHECK(!Career.TryUnloadAtFacility(EFacilityId::Riverton, true, true, true, Message));
    CHECK(!Career.TryUnloadAtDestination(true, true, false, true, Message));
    CHECK_EQ(Career.Cash, CashAfter);
    CHECK_EQ(Career.CompletedJobs, 1);

    // Even if a broken save claimed the settled contract was still on the truck, it must not pay again.
    FCareerState Tampered = Career;
    Tampered.Stage = EJobStage::Loaded;
    Tampered.ActiveJob = FContract();
    Tampered.ActiveJob.Id = JobId;
    Tampered.ActiveJob.CargoName = TEXT("Crated Replacement Parts");
    CHECK(!Tampered.TryUnloadAtFacility(EFacilityId::Riverton, true, true, true, Message));
    CHECK(!Tampered.TryUnloadAtDestination(true, true, false, true, Message));
    CHECK_EQ(Tampered.Cash, CashAfter);
    CHECK_EQ(Tampered.CompletedJobs, 1);
}

HAUL_TEST(Freight, FreshOffersAfterDeliveryNeverReuseIds)
{
    FCareerState Career = NewCareer();
    int32 HighestSeen = 0;
    for (int Round = 0; Round < 12; ++Round)
    {
        REQUIRE(Career.Offers.Num() == 4);
        for (const FContract& Offer : Career.Offers)
        {
            CHECK(Offer.Id > HighestSeen || Round == 0);
            CHECK(!Career.SettledJobIds.Contains(Offer.Id));
        }
        for (const FContract& Offer : Career.Offers)
        {
            HighestSeen = FMath::Max(HighestSeen, Offer.Id);
        }
        REQUIRE(Deliver(Career, Round % 4));
    }
    CHECK_EQ(Career.CompletedJobs, 12);
    CHECK_EQ(Career.SettledJobIds.Num(), 12);
}

HAUL_TEST(Freight, CancellingPaysNothingAndFreesTheTruck)
{
    FCareerState Career = NewCareer();
    FString Message;
    CHECK(!Career.CancelActiveJob(Message)); // nothing to cancel

    REQUIRE(AcceptAndLoad(Career, HeavySlot));
    const int32 CancelledId = Career.ActiveJob.Id;
    CHECK(Career.CancelActiveJob(Message));

    CHECK_EQ(Career.Cash, 850);
    CHECK_EQ(Career.Stage, EJobStage::None);
    CHECK_EQ(Career.CompletedJobs, 0);
    CHECK(!Career.SettledJobIds.Contains(CancelledId));
    CHECK(!Career.SafeLoaded);
    CHECK_EQ(Career.Offers.Num(), 4);

    // Straight back to work: a new contract can be taken and delivered.
    CHECK(Deliver(Career, PartsSlot));
    CHECK_EQ(Career.CompletedJobs, 1);
}

HAUL_TEST(Freight, NormalRoadWearCostsNothing)
{
    FCareerState Career = NewCareer();
    REQUIRE(AcceptAndLoad(Career, PartsSlot));
    Career.Wear = Career.JobStartWear + 0.02; // an ordinary trip adds about 1.5% to 2% wear
    FString Message;
    REQUIRE(Career.TryUnloadAtFacility(EFacilityId::Riverton, true, false, true, Message));
    CHECK_EQ(Career.LastReceipt.DamagePenalty, 0);
    CHECK_EQ(Career.LastReceipt.TotalPaid, 510);
    CHECK_EQ(Career.Reliability, 105);
}

HAUL_TEST(Freight, DamageOnTheHaulIsDeductedFromPay)
{
    FCareerState Career = NewCareer();
    REQUIRE(AcceptAndLoad(Career, PartsSlot));
    Career.Wear = Career.JobStartWear + 0.05; // 2% beyond the 3% clean-run allowance
    FString Message;
    REQUIRE(Career.TryUnloadAtFacility(EFacilityId::Riverton, true, false, true, Message));
    CHECK_EQ(Career.LastReceipt.DamagePenalty, 20);
    CHECK_EQ(Career.LastReceipt.TotalPaid, 490);
    CHECK_EQ(Career.Cash, 850 + 490);
    CHECK_EQ(Career.Reliability, 100); // a damaged delivery earns no Reliability
}

HAUL_TEST(Freight, DamagePenaltyIsCappedAndNeverShrinksWithMoreDamage)
{
    int32 PreviousPenalty = 0;
    for (int Step = 0; Step <= 90; ++Step)
    {
        FCareerState Career = NewCareer();
        Career.Wear = 0.;
        REQUIRE(AcceptAndLoad(Career, PartsSlot));
        Career.Wear = Step / 100.;
        const int32 CashBefore = Career.Cash;
        FString Message;
        REQUIRE(Career.TryUnloadAtFacility(EFacilityId::Riverton, true, true, true, Message));

        const FDeliveryReceipt& Receipt = Career.LastReceipt;
        CHECK(Receipt.DamagePenalty >= PreviousPenalty);
        CHECK(Receipt.DamagePenalty >= 0);
        CHECK(Receipt.DamagePenalty <= 128); // a quarter of the $510 base pay, rounded
        CHECK_EQ(Receipt.TotalPaid, Receipt.BasePay + Receipt.ReverseBonus - Receipt.DamagePenalty);
        CHECK_EQ(Career.Cash - CashBefore, Receipt.TotalPaid);
        CHECK(Receipt.TotalPaid > 0);
        PreviousPenalty = Receipt.DamagePenalty;
    }
    CHECK_EQ(PreviousPenalty, 128); // a wrecked run does hit the cap
}

HAUL_TEST(Freight, DamagePenaltyCapHoldsForEveryContract)
{
    // The deduction is capped at a quarter of the contract's base pay, whichever contract it is.
    for (int32 Slot = 0; Slot < 4; ++Slot)
    {
        FCareerState Career = NewCareer();
        Career.Wear = 0.;
        REQUIRE(AcceptAndLoad(Career, Slot));
        Career.Wear = 1.0; // wrecked on the way
        FString Message;
        REQUIRE(Career.TryUnloadAtFacility(Career.ActiveJob.DestId, true, false, true, Message));
        const FDeliveryReceipt& Receipt = Career.LastReceipt;
        CHECK(Receipt.DamagePenalty > 0);
        CHECK(Receipt.DamagePenalty * 4 <= Receipt.BasePay + 2); // a quarter, give or take rounding
        CHECK(Receipt.DamagePenalty * 4 >= Receipt.BasePay - 2);
        CHECK_EQ(Receipt.TotalPaid, Receipt.BasePay - Receipt.DamagePenalty);
    }
}

HAUL_TEST(Freight, BayRulesHoldForEveryContract)
{
    // The bay-level entry points the driver code uses, for all four contracts (not only
    // the Millhaven to Riverton ones).
    for (int32 Slot = 0; Slot < 4; ++Slot)
    {
        FCareerState Career = NewCareer();
        FString Message;
        REQUIRE(Career.AcceptOffer(Slot, Message));
        const int32 Base = Career.ActiveJob.BasePay;
        const int32 Bonus = Career.ActiveJob.ReverseBonus;

        CHECK(!Career.TryLoadAtOrigin(true, false, true, Message)); // outside the loading bay
        CHECK(!Career.TryLoadAtOrigin(false, true, true, Message)); // no trailer
        CHECK(!Career.TryLoadAtOrigin(true, true, false, Message)); // still rolling
        REQUIRE(Career.TryLoadAtOrigin(true, true, true, Message));

        CHECK(!Career.TryUnloadAtDestination(true, false, false, true, Message)); // outside both bays
        CHECK(!Career.TryUnloadAtDestination(false, true, false, true, Message)); // trailer dropped
        CHECK(!Career.TryUnloadAtDestination(true, true, false, false, Message)); // still rolling
        CHECK_EQ(Career.Cash, 850);

        const bool bReverse = (Slot % 2) == 1;
        REQUIRE(Career.TryUnloadAtDestination(true, !bReverse, bReverse, true, Message));
        CHECK_EQ(Career.Cash, 850 + Base + (bReverse ? Bonus : 0));
    }
}

HAUL_TEST(Freight, PartsDeliveriesRaiseRivertonStockAndBoostTheReturnHaul)
{
    FCareerState Career = NewCareer();
    REQUIRE(Deliver(Career, PartsSlot));
    CHECK_EQ(Career.RivertonPartsStock, EStockBand::Normal);
    CHECK_EQ(Career.RivertonPaperStock, EStockBand::Normal);

    REQUIRE(Career.Offers.Num() == 4);
    CHECK_EQ(Career.Offers[PartsSlot].BasePay, 450);       // urgency pay gone once parts stock is Normal
    CHECK_EQ(Career.Offers[ReturnPaperSlot].BasePay, 550); // +$90 boost once paper stock is Normal

    REQUIRE(Deliver(Career, HeavySlot));
    CHECK_EQ(Career.RivertonPartsStock, EStockBand::Surplus);
    CHECK_EQ(Career.RivertonPaperStock, EStockBand::Surplus);

    REQUIRE(Deliver(Career, PartsSlot));
    CHECK_EQ(Career.RivertonPartsStock, EStockBand::Surplus); // stays at the top band
    CHECK_EQ(Career.RivertonPaperStock, EStockBand::Surplus);
    CHECK_EQ(Career.Offers[ReturnPaperSlot].BasePay, 550);
}

HAUL_TEST(Freight, ReturnPaperHaulPaysTheBoostAndDrawsPaperDown)
{
    FCareerState Career = NewCareer();
    REQUIRE(Deliver(Career, PartsSlot));
    const int32 CashBefore = Career.Cash;

    FString Message;
    REQUIRE(Career.AcceptOffer(ReturnPaperSlot, Message));
    CHECK(!Career.TryLoadAtFacility(EFacilityId::Millhaven, true, true, Message)); // it loads at Riverton
    REQUIRE(Career.TryLoadAtFacility(EFacilityId::Riverton, true, true, Message));
    REQUIRE(Career.TryUnloadAtFacility(EFacilityId::Millhaven, true, false, true, Message));

    CHECK_EQ(Career.Cash, CashBefore + 550);
    CHECK_EQ(Career.MillhavenStock, EStockBand::Surplus);
    CHECK_EQ(Career.RivertonPaperStock, EStockBand::Low);
    CHECK_EQ(Career.Offers[ReturnPaperSlot].BasePay, 460); // boost gone again until more parts arrive

    // Paper stock never drops below Low, however many return hauls are run.
    REQUIRE(Deliver(Career, ReturnPaperSlot));
    CHECK_EQ(Career.RivertonPaperStock, EStockBand::Low);
}

HAUL_TEST(Freight, PineCreekLumberFeedsMillhaven)
{
    FCareerState Career = NewCareer();
    Career.MillhavenStock = EStockBand::Low;
    Career.RefreshOffers();
    CHECK_EQ(Career.Offers[LumberSlot].BasePay, 430 + 50); // urgency while Millhaven is Low

    const int32 CashBefore = Career.Cash;
    REQUIRE(Deliver(Career, LumberSlot));
    CHECK_EQ(Career.Cash, CashBefore + 480);
    CHECK_EQ(Career.MillhavenStock, EStockBand::Normal);
    CHECK_EQ(Career.PineCreekTimberStock, EStockBand::Low);
    CHECK_EQ(Career.Offers[LumberSlot].BasePay, 430);

    REQUIRE(Deliver(Career, LumberSlot));
    CHECK_EQ(Career.MillhavenStock, EStockBand::Surplus);
    CHECK_EQ(Career.PineCreekTimberStock, EStockBand::Normal);

    REQUIRE(Deliver(Career, LumberSlot));
    CHECK_EQ(Career.MillhavenStock, EStockBand::Surplus);
    CHECK_EQ(Career.PineCreekTimberStock, EStockBand::Low);
}

HAUL_TEST(Freight, UrgencyPayAlsoAppliesAtCriticalStock)
{
    FCareerState Career = NewCareer();
    Career.RivertonPartsStock = EStockBand::Critical;
    Career.MillhavenStock = EStockBand::Critical;
    Career.RefreshOffers();
    CHECK_EQ(Career.Offers[PartsSlot].BasePay, 510);
    CHECK_EQ(Career.Offers[LumberSlot].BasePay, 480);
}

HAUL_TEST(Freight, CriticalStockRecoversToLowAfterTwoQuietHours)
{
    // The two-hour figure comes from the code (EconomyRecoveryIntervalHours); the documents
    // do not give one. Nothing in normal play currently drives a yard down to Critical, so
    // the bands are set by hand here.
    FCareerState Career = NewCareer();
    Career.RivertonPartsStock = EStockBand::Critical;
    Career.PineCreekTimberStock = EStockBand::Critical;

    Career.TickEconomy(1.0);
    CHECK_EQ(Career.RivertonPartsStock, EStockBand::Critical);
    Career.TickEconomy(0.5);
    CHECK_EQ(Career.RivertonPartsStock, EStockBand::Critical);
    Career.TickEconomy(0.5);
    CHECK_EQ(Career.RivertonPartsStock, EStockBand::Low);
    CHECK_EQ(Career.PineCreekTimberStock, EStockBand::Low);
    CHECK_NEAR(Career.EconomyRecoveryHours, 0., 1e-12);

    // Bands that were not Critical are left alone.
    CHECK_EQ(Career.MillhavenStock, EStockBand::Normal);
    CHECK_EQ(Career.RivertonPaperStock, EStockBand::Low);
}

HAUL_TEST(Freight, EconomyClockIgnoresBadTimeSteps)
{
    FCareerState Career = NewCareer();
    Career.RivertonPartsStock = EStockBand::Critical;
    Career.TickEconomy(0.);
    Career.TickEconomy(-5.);
    Career.TickEconomy(std::numeric_limits<double>::quiet_NaN());
    Career.TickEconomy(std::numeric_limits<double>::infinity());
    CHECK_EQ(Career.RivertonPartsStock, EStockBand::Critical);
    CHECK_NEAR(Career.EconomyRecoveryHours, 0., 1e-12);

    // With nothing Critical the recovery clock does not run at all.
    FCareerState Calm = NewCareer();
    Calm.TickEconomy(1.5);
    CHECK_NEAR(Calm.EconomyRecoveryHours, 0., 1e-12);
    CHECK_EQ(Calm.RivertonPartsStock, EStockBand::Low);
}

HAUL_TEST(Freight, CleanDeliveriesBuildReliabilityUpToTheCap)
{
    FCareerState Career = NewCareer();
    REQUIRE(Deliver(Career, PartsSlot));
    CHECK_EQ(Career.Reliability, 105);

    Career.Reliability = 148;
    REQUIRE(Deliver(Career, PartsSlot));
    CHECK_EQ(Career.Reliability, 150);
    REQUIRE(Deliver(Career, PartsSlot));
    CHECK_EQ(Career.Reliability, 150);
}

HAUL_TEST(Freight, LoyaltyDiscountStartsAt115Reliability)
{
    FCareerState Career = NewCareer();
    Career.Reliability = 114;
    CHECK_NEAR(Career.ServiceDiscountFactor(), 1.0, 1e-12);
    Career.Reliability = 115;
    CHECK_NEAR(Career.ServiceDiscountFactor(), 0.90, 1e-12);
    Career.Reliability = 150;
    CHECK_NEAR(Career.ServiceDiscountFactor(), 0.90, 1e-12);

    // Three clean deliveries from a new career reach it (100 -> 115).
    FCareerState Fresh = NewCareer();
    REQUIRE(Deliver(Fresh, PartsSlot));
    REQUIRE(Deliver(Fresh, ReturnPaperSlot));
    CHECK_NEAR(Fresh.ServiceDiscountFactor(), 1.0, 1e-12);
    REQUIRE(Deliver(Fresh, LumberSlot));
    CHECK_EQ(Fresh.Reliability, 115);
    CHECK_NEAR(Fresh.ServiceDiscountFactor(), 0.90, 1e-12);
}

HAUL_TEST(Freight, HelpingHankPays125AndTenReliability)
{
    FCareerState Career = NewCareer();
    FString Message;
    CHECK(!Career.CompleteRoadsideEvent(false, true, Message)); // still rolling
    CHECK(!Career.CompleteRoadsideEvent(true, false, Message)); // not in the pull-off
    CHECK_EQ(Career.Cash, 850);
    CHECK(Career.RoadsideEventActive);

    CHECK(Career.CompleteRoadsideEvent(true, true, Message));
    CHECK_EQ(Career.Cash, 850 + 125);
    CHECK_EQ(Career.Reliability, 110);
    CHECK_EQ(Career.EventsHelped, 1);
    CHECK(!Career.RoadsideEventActive);

    CHECK(!Career.CompleteRoadsideEvent(true, true, Message)); // cannot be farmed
    CHECK_EQ(Career.Cash, 850 + 125);

    FCareerState NearCap = NewCareer();
    NearCap.Reliability = 145;
    CHECK(NearCap.CompleteRoadsideEvent(true, true, Message));
    CHECK_EQ(NearCap.Reliability, 150);
}

HAUL_TEST(Freight, HankComesBackAfterTwoCompletedHauls)
{
    FCareerState Career = NewCareer();
    FString Message;
    REQUIRE(Career.CompleteRoadsideEvent(true, true, Message));

    REQUIRE(Deliver(Career, PartsSlot));
    CHECK(!Career.RoadsideEventActive);
    REQUIRE(Deliver(Career, PartsSlot));
    CHECK(Career.RoadsideEventActive);

    CHECK(Career.CompleteRoadsideEvent(true, true, Message));
    CHECK_EQ(Career.EventsHelped, 2);
}

HAUL_TEST(Freight, HelpingHankPlusOneCleanHaulEarnsTheDiscount)
{
    FCareerState Career = NewCareer();
    FString Message;
    REQUIRE(Career.CompleteRoadsideEvent(true, true, Message));
    CHECK_NEAR(Career.ServiceDiscountFactor(), 1.0, 1e-12);
    REQUIRE(Deliver(Career, PartsSlot));
    CHECK_EQ(Career.Reliability, 115);
    CHECK_NEAR(Career.ServiceDiscountFactor(), 0.90, 1e-12);
}

HAUL_TEST(Freight, DrivingPastHankNeverBlocksFreight)
{
    FCareerState Career = NewCareer();
    for (int Round = 0; Round < 6; ++Round)
    {
        REQUIRE(Deliver(Career, Round % 4));
        CHECK(Career.RoadsideEventActive);
    }
    CHECK_EQ(Career.CompletedJobs, 6);
    CHECK_EQ(Career.EventsHelped, 0);
}

HAUL_TEST(Freight, ADamagedTruckStillGetsPaidForAHaul)
{
    // However battered the truck is when a haul starts, finishing it must put money in the
    // player's pocket, so a struggling career can always climb back out.
    FCareerState Career = NewCareer();
    Career.Cash = 0;
    Career.Wear = 1.0;
    Career.FuelLiters = 0.;
    for (int32 Slot = 0; Slot < 4; ++Slot)
    {
        const int32 CashBefore = Career.Cash;
        REQUIRE(Deliver(Career, Slot));
        CHECK(Career.Cash > CashBefore);
    }
}
