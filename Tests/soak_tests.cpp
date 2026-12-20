// A long random-play check. It presses the career's buttons in random order for
// thousands of steps (accepting, loading, delivering at the right and wrong yards,
// driving, crashing, refuelling, repairing, buying, calling recovery, helping Hank,
// saving and reloading) and after every single step checks the things that must
// always be true. The random numbers come from fixed seeds, so every run plays the
// same games and a failure can be reproduced.
#include "harness.h"

#include <cstdint>

using namespace Haul;
using namespace HaulTest;

namespace
{
class FRandom
{
public:
    explicit FRandom(std::uint64_t Seed) : State(Seed * 2862933555777941757ULL + 3037000493ULL) {}

    std::uint32_t Next()
    {
        State = State * 6364136223846793005ULL + 1442695040888963407ULL;
        return static_cast<std::uint32_t>(State >> 32);
    }
    int Below(int Count) { return static_cast<int>(Next() % static_cast<std::uint32_t>(Count)); }
    bool Chance(int Percent) { return Below(100) < Percent; }
    double Unit() { return Next() / 4294967296.0; }
    double Between(double Lo, double Hi) { return Lo + (Hi - Lo) * Unit(); }

private:
    std::uint64_t State;
};

EFacilityId RandomYard(FRandom& Random)
{
    return static_cast<EFacilityId>(Random.Below(3));
}

// Returns false at the first broken rule so the caller can stop that game.
bool CareerIsSound(const FCareerState& Career)
{
    bool bSound = true;
    bSound &= CHECK(Career.Cash >= 0);
    bSound &= CHECK(Career.FuelLiters >= 0. && Career.FuelLiters <= Career.FuelCapacityLiters);
    bSound &= CHECK_NEAR(Career.FuelCapacityLiters, Career.HasAuxTanks ? 675. : 450., 1e-9);
    bSound &= CHECK(Career.Wear >= 0. && Career.Wear <= 1.);
    bSound &= CHECK(Career.JobStartWear >= 0. && Career.JobStartWear <= 1.);
    bSound &= CHECK(Career.Reliability >= 50 && Career.Reliability <= 150);
    bSound &= CHECK_EQ(Career.CompletedJobs, Career.SettledJobIds.Num());
    bSound &= CHECK(Career.EventsHelped >= 0 && Career.JobsSinceLastEvent >= 0);
    bSound &= CHECK(Career.EconomyRecoveryHours >= 0.);

    // Every yard's stock is always one of the four real bands.
    bSound &= CHECK(Career.MillhavenStock >= EStockBand::Critical && Career.MillhavenStock <= EStockBand::Surplus);
    bSound &= CHECK(Career.RivertonPartsStock >= EStockBand::Critical && Career.RivertonPartsStock <= EStockBand::Surplus);
    bSound &= CHECK(Career.RivertonPaperStock >= EStockBand::Critical && Career.RivertonPaperStock <= EStockBand::Surplus);
    bSound &= CHECK(Career.PineCreekTimberStock >= EStockBand::Critical && Career.PineCreekTimberStock <= EStockBand::Surplus);

    // The freight board always shows four distinct contracts that have not been paid yet.
    bSound &= CHECK_EQ(Career.Offers.Num(), 4);
    TSet<int32> OfferIds;
    for (const FContract& Offer : Career.Offers)
    {
        bSound &= CHECK(Offer.Id > 0);
        bSound &= CHECK(!OfferIds.Contains(Offer.Id));
        bSound &= CHECK(!Career.SettledJobIds.Contains(Offer.Id));
        bSound &= CHECK(Offer.BasePay > 0 && Offer.ReverseBonus > 0);
        OfferIds.Add(Offer.Id);
    }

    if (Career.Stage != EJobStage::None)
    {
        bSound &= CHECK(Career.ActiveJob.Id > 0);
        bSound &= CHECK(!Career.ActiveJob.CargoName.IsEmpty());
        bSound &= CHECK(!Career.SettledJobIds.Contains(Career.ActiveJob.Id));
        if (Career.Stage == EJobStage::Loaded)
        {
            bSound &= CHECK(Career.SafeLoaded); // cargo on the contract means cargo in the van
        }
    }
    return bSound;
}

// From wherever the career stands, the player must be able to call recovery, finish a
// haul and be paid for it. This is the "never stuck" promise.
bool CanAlwaysGetPaidAgain(FCareerState Career)
{
    FString Message;
    bool bOk = CHECK(Career.RoadsideRecovery(Message));
    const int32 CashBefore = Career.Cash;
    if (Career.Stage == EJobStage::None)
    {
        bOk &= CHECK(Career.AcceptOffer(PartsSlot, Message));
    }
    if (Career.Stage == EJobStage::Accepted)
    {
        bOk &= CHECK(Career.TryLoadAtFacility(Career.ActiveJob.OriginId, true, true, Message));
    }
    bOk &= CHECK(Career.TryUnloadAtFacility(Career.ActiveJob.DestId, true, false, true, Message));
    bOk &= CHECK(Career.Cash > CashBefore);
    return bOk;
}

void PlayOneRandomGame(std::uint64_t Seed, int Steps)
{
    FRandom Random(Seed);
    FCareerState Career = NewCareer();
    const FString Path(TempDir() + "/Soak" + std::to_string(Seed) + ".json");
    FString Message;

    for (int Step = 0; Step < Steps; ++Step)
    {
        const int32 CashBefore = Career.Cash;
        const int32 JobsBefore = Career.CompletedJobs;
        const int Action = Random.Below(100);
        bool bStepOk = true;

        if (Action < 14)
        {
            Career.AcceptOffer(Random.Below(7) - 1, Message);
            bStepOk &= CHECK_EQ(Career.Cash, CashBefore);
        }
        else if (Action < 16)
        {
            Career.CancelActiveJob(Message);
            bStepOk &= CHECK_EQ(Career.Cash, CashBefore);
        }
        else if (Action < 32)
        {
            // Mostly sensible attempts, sometimes at the wrong yard, rolling, or without the trailer.
            const EFacilityId Yard = Random.Chance(70) ? Career.ActiveJob.OriginId : RandomYard(Random);
            Career.TryLoadAtFacility(Yard, Random.Chance(90), Random.Chance(90), Message);
            bStepOk &= CHECK_EQ(Career.Cash, CashBefore);
        }
        else if (Action < 50)
        {
            const EFacilityId Yard = Random.Chance(70) ? Career.ActiveJob.DestId : RandomYard(Random);
            const bool bPaid = Career.TryUnloadAtFacility(Yard, Random.Chance(90), Random.Chance(40), Random.Chance(90), Message);
            if (bPaid)
            {
                bStepOk &= CHECK(Career.LastReceipt.TotalPaid > 0);
                bStepOk &= CHECK_EQ(Career.Cash - CashBefore, Career.LastReceipt.TotalPaid);
                bStepOk &= CHECK_EQ(Career.CompletedJobs, JobsBefore + 1);
                bStepOk &= CHECK_EQ(Career.Stage, EJobStage::None);
                // Asking again straight away must never pay twice.
                bStepOk &= CHECK(!Career.TryUnloadAtFacility(Yard, true, true, true, Message));
                bStepOk &= CHECK_EQ(Career.Cash - CashBefore, Career.LastReceipt.TotalPaid);
            }
            else
            {
                bStepOk &= CHECK_EQ(Career.Cash, CashBefore);
                bStepOk &= CHECK_EQ(Career.CompletedJobs, JobsBefore);
            }
        }
        else if (Action < 66)
        {
            const double Gross = Career.Stage == EJobStage::Loaded ? EmptyRigKg + Career.ActiveJob.CargoMassKg : EmptyRigKg;
            Career.ConsumeFuelAndWear(Random.Between(0., 4000.), Random.Unit(), Gross, Random.Between(0., 120.));
            bStepOk &= CHECK_EQ(Career.Cash, CashBefore);
        }
        else if (Action < 70)
        {
            Career.ApplyImpactWear(Random.Between(0., 14.));
            bStepOk &= CHECK_EQ(Career.Cash, CashBefore);
        }
        else if (Action < 76)
        {
            const int32 Quote = Career.EstimatedRefuelCost();
            Career.Refuel(Message);
            bStepOk &= CHECK(Career.Cash <= CashBefore);
            bStepOk &= CHECK(CashBefore - Career.Cash <= Quote);
        }
        else if (Action < 82)
        {
            const int32 Quote = Career.EstimatedRepairCost();
            Career.Repair(Message);
            bStepOk &= CHECK(Career.Cash <= CashBefore);
            bStepOk &= CHECK(CashBefore - Career.Cash <= Quote);
        }
        else if (Action < 86)
        {
            Career.BuyUpgrade(static_cast<EUpgradeId>(Random.Below(3)), Message);
            bStepOk &= CHECK(Career.Cash <= CashBefore);
        }
        else if (Action < 88)
        {
            bStepOk &= CHECK(Career.RoadsideRecovery(Message));
            bStepOk &= CHECK(CashBefore - Career.Cash >= 0 && CashBefore - Career.Cash <= 120);
        }
        else if (Action < 92)
        {
            const bool bHelped = Career.CompleteRoadsideEvent(Random.Chance(80), Random.Chance(80), Message);
            bStepOk &= CHECK_EQ(Career.Cash - CashBefore, bHelped ? 125 : 0);
        }
        else if (Action < 94)
        {
            Career.TickEconomy(Random.Between(0., 1.5));
            bStepOk &= CHECK_EQ(Career.Cash, CashBefore);
        }
        else if (Action < 96)
        {
            // A checkpoint, recorded the way the driver code does it: on a contract the van's
            // load follows the contract; in free drive the player may have toggled it. The
            // trailer may be unhitched either way.
            bool bLoaded = Career.SafeLoaded;
            if (Career.Stage == EJobStage::None)
            {
                bLoaded = Random.Chance(50);
            }
            else if (Career.Stage == EJobStage::Loaded)
            {
                bLoaded = true;
            }
            Career.RecordCheckpoint(
                FVector(Random.Between(-40000., 80000.), Random.Between(-20000., 6000.), Random.Between(0., 900.)),
                Random.Between(-3.2, 3.2),
                FVector(Random.Between(-40000., 80000.), Random.Between(-20000., 6000.), Random.Between(0., 900.)),
                Random.Between(-3.2, 3.2),
                Random.Chance(85),
                bLoaded);
            bStepOk &= CHECK_EQ(Career.Cash, CashBefore);
        }
        else
        {
            // Save, load into a brand-new career, and keep playing from the loaded copy.
            bStepOk &= CHECK(Career.SaveAtomic(Path));
            FCareerState Reloaded;
            FString Status;
            bStepOk &= CHECK(Reloaded.LoadWithFallback(Path, Status));
            // One thing is tidied on load: while a contract is active, the van's load flag is
            // reset to match the contract (so a free-drive load does not linger on it).
            FCareerState Expected = Career;
            if (Expected.Stage != EJobStage::None)
            {
                Expected.SafeLoaded = (Expected.Stage == EJobStage::Loaded);
            }
            bStepOk &= CHECK_SAME_CAREER(Reloaded, Expected);
            // The delivery receipt's on-screen timer is not saved; everything else carries on.
            Career = Reloaded;
        }

        bStepOk &= CareerIsSound(Career);
        if (Step % 97 == 0)
        {
            bStepOk &= CanAlwaysGetPaidAgain(Career);
        }
        if (!bStepOk)
        {
            HaulTest::ReportFailure(__FILE__, __LINE__, "random game with seed " + std::to_string(Seed) + " broke a rule at step " + std::to_string(Step) + " (action " + std::to_string(Action) + ")");
            return;
        }
    }

    // A game this long should actually have exercised the career, not idled.
    CHECK(Career.CompletedJobs > Steps / 200);
}
}

HAUL_TEST(RandomPlay, ThousandsOfRandomStepsNeverBreakTheCareer)
{
    for (std::uint64_t Seed = 1; Seed <= 8; ++Seed)
    {
        PlayOneRandomGame(Seed, 6000);
    }
}

HAUL_TEST(RandomPlay, EveryReachableBoardKeepsTheUS2OnlyFlagHonest)
{
    // Whatever the stock bands do to pay, the weight flag on each contract stays right.
    FRandom Random(4242);
    FCareerState Career = NewCareer();
    for (int Round = 0; Round < 400; ++Round)
    {
        REQUIRE(Deliver(Career, Random.Below(4), Random.Chance(50)));
        for (const FContract& Offer : Career.Offers)
        {
            CHECK_EQ(Offer.HeavyRouteOnly, EmptyRigKg + Offer.CargoMassKg > BridgeLimitKg);
        }
    }
    CHECK_EQ(Career.CompletedJobs, 400);
}
