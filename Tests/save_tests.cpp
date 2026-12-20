// Checks of saving and loading a career: nothing is lost, a damaged save falls back
// to the backup, a failed save never harms the save that was already there, and a
// hand-edited or older save is cleaned up instead of breaking the game.
//
// These run the game's real save code (Source/LastHaul/HaulCareer.cpp) against real
// files in a scratch folder that is deleted afterwards. They never touch a player's save.
#include "harness.h"

#include "StubFiles.h"

#include <filesystem>
#include <fstream>
#include <sstream>

using namespace Haul;
using namespace HaulTest;

namespace
{
FString SavePath(const char* Name = "CareerSave.json")
{
    return FString(TempDir() + "/" + Name);
}

bool Exists(const FString& Path)
{
    return std::filesystem::is_regular_file(Path.Std());
}

void WriteText(const FString& Path, const std::string& Text)
{
    std::ofstream Out(Path.Std(), std::ios::binary | std::ios::trunc);
    Out << Text;
}

std::string ReadText(const FString& Path)
{
    std::ifstream In(Path.Std(), std::ios::binary);
    std::ostringstream Buffer;
    Buffer << In.rdbuf();
    return Buffer.str();
}

// The smallest save the game accepts, plus any extra fields a check wants to try.
std::string MinimalSave(const std::string& ExtraFields = "")
{
    return std::string("{\"SchemaVersion\":2,\"Cash\":100,\"Stage\":0,\"FuelLiters\":200,\"Wear\":0.25") +
           (ExtraFields.empty() ? "" : "," + ExtraFields) + "}";
}

// Load a hand-written save that has no backup beside it.
bool LoadText(const std::string& Text, FCareerState& OutCareer, FString* OutStatus = nullptr)
{
    static int Counter = 0;
    const FString Path = SavePath(("handwritten" + std::to_string(++Counter) + ".json").c_str());
    WriteText(Path, Text);
    FString Status;
    const bool bLoaded = OutCareer.LoadWithFallback(Path, Status);
    if (OutStatus)
    {
        *OutStatus = Status;
    }
    return bLoaded;
}

// A career with something in every corner, so a lost field shows up.
FCareerState BusyCareer()
{
    FCareerState Career = NewCareer();
    FString Message;
    Deliver(Career, PartsSlot, true);
    Career.CompleteRoadsideEvent(true, true, Message);
    Deliver(Career, LumberSlot);
    Career.Cash = 5000;
    Career.BuyUpgrade(EUpgradeId::Turbo, Message);
    Career.BuyUpgrade(EUpgradeId::AuxTanks, Message);
    Career.Refuel(Message);
    AcceptAndLoad(Career, ReturnPaperSlot);
    Career.ConsumeFuelAndWear(12345., 0.6, 29470., 30.);
    Career.ApplyImpactWear(4.2);
    Career.Weather = EWeatherType::Rain;
    Career.TimeOfDayHours = 19.25;
    Career.RivertonPartsStock = EStockBand::Critical;
    Career.TickEconomy(0.75);
    Career.RecordCheckpoint(FVector(3850.5, 4150.25, 12.), 0.15, FVector(3228.75, 4100., 11.5), 0.12, true, true);
    return Career;
}
}

HAUL_TEST(Saves, RoundTripKeepsEveryField)
{
    const FCareerState Saved = BusyCareer();
    REQUIRE(Saved.Stage == EJobStage::Loaded);
    REQUIRE(Saved.HasTurbo && Saved.HasAuxTanks && !Saved.HasHeavyBrakes);
    REQUIRE(Saved.CompletedJobs == 2);

    const FString Path = SavePath();
    REQUIRE(Saved.SaveAtomic(Path));

    FCareerState Loaded;
    FString Status;
    REQUIRE(Loaded.LoadWithFallback(Path, Status));
    CHECK_EQ(Status.Std(), "Career restored from save");
    CHECK_SAME_CAREER(Loaded, Saved);
}

HAUL_TEST(Saves, ANewCareerRoundTripsToo)
{
    const FCareerState Saved = NewCareer();
    const FString Path = SavePath();
    REQUIRE(Saved.SaveAtomic(Path));
    FCareerState Loaded;
    Loaded.Cash = 1; // make sure the values really come from the file
    FString Status;
    REQUIRE(Loaded.LoadWithFallback(Path, Status));
    CHECK_SAME_CAREER(Loaded, Saved);
}

HAUL_TEST(Saves, CheckpointDetailsSurviveInFreeDrive)
{
    // With no contract, the trailer can be unhitched and the van toggled loaded or empty.
    // Both have to come back as they were left.
    for (int Case = 0; Case < 4; ++Case)
    {
        const bool bAttached = (Case & 1) != 0;
        const bool bLoaded = (Case & 2) != 0;
        FCareerState Saved = NewCareer();
        Saved.RecordCheckpoint(FVector(100., -200., 3.), -1.25, FVector(40., -260., 2.5), -1.5, bAttached, bLoaded);
        const FString Path = SavePath(("FreeDrive" + std::to_string(Case) + ".json").c_str());
        REQUIRE(Saved.SaveAtomic(Path));

        FCareerState Loaded;
        FString Status;
        REQUIRE(Loaded.LoadWithFallback(Path, Status));
        CHECK_EQ(Loaded.SafeTrailerAttached, bAttached);
        CHECK_EQ(Loaded.SafeLoaded, bLoaded);
        CHECK_SAME_CAREER(Loaded, Saved);
    }
}

HAUL_TEST(Saves, SavingAgainAndAgainIsStable)
{
    // Load -> save -> load must settle immediately: nothing drifts on each pass.
    const FString Path = SavePath();
    FCareerState Career = BusyCareer();
    REQUIRE(Career.SaveAtomic(Path));
    const std::string FirstFile = ReadText(Path);
    for (int Pass = 0; Pass < 5; ++Pass)
    {
        FCareerState Reloaded;
        FString Status;
        REQUIRE(Reloaded.LoadWithFallback(Path, Status));
        REQUIRE(Reloaded.SaveAtomic(Path));
        CHECK_EQ(ReadText(Path), FirstFile);
    }
}

HAUL_TEST(Saves, FirstSaveLeavesASaveABackupAndNoLeftovers)
{
    const FString Path = SavePath();
    REQUIRE(NewCareer().SaveAtomic(Path));
    CHECK(Exists(Path));
    CHECK(Exists(Path + TEXT(".bak")));
    CHECK(!Exists(Path + TEXT(".tmp")));
}

HAUL_TEST(Saves, SavingCreatesAMissingFolder)
{
    const FString Path = SavePath("Saved/Deeper/CareerSave.json");
    REQUIRE(NewCareer().SaveAtomic(Path));
    CHECK(Exists(Path));
}

HAUL_TEST(Saves, EmptyPathsAreRefused)
{
    FCareerState Career = NewCareer();
    CHECK(!Career.SaveAtomic(FString()));
    FString Status;
    CHECK(!Career.LoadWithFallback(FString(), Status));
    CHECK(!Status.IsEmpty());
    CHECK_EQ(Career.Cash, 850);
}

HAUL_TEST(Saves, EachSaveKeepsThePreviousOneAsBackup)
{
    const FString Path = SavePath();
    FCareerState Career = NewCareer();
    Career.Cash = 1111;
    REQUIRE(Career.SaveAtomic(Path));
    Career.Cash = 2222;
    REQUIRE(Career.SaveAtomic(Path));
    Career.Cash = 3333;
    REQUIRE(Career.SaveAtomic(Path));

    FCareerState Main;
    FCareerState Backup;
    FString Status;
    REQUIRE(Main.LoadWithFallback(Path, Status));
    REQUIRE(Backup.LoadWithFallback(Path + TEXT(".bak"), Status));
    CHECK_EQ(Main.Cash, 3333);
    CHECK_EQ(Backup.Cash, 2222);
    CHECK(!Exists(Path + TEXT(".tmp")));
}

HAUL_TEST(Saves, ADamagedSaveFallsBackToTheBackup)
{
    const std::string Damage[] = {
        "{ CORRUPT_SAVE_DATA !!! not valid json",
        "",
        "null",
        "[1, 2, 3]",
        "{\"SchemaVersion\":2,\"Cash\":",
    };
    int Index = 0;
    for (const std::string& Garbage : Damage)
    {
        const FString Path = SavePath(("Damaged" + std::to_string(++Index) + ".json").c_str());
        FCareerState Career = NewCareer();
        Career.Cash = 1111;
        REQUIRE(Career.SaveAtomic(Path));
        Career.Cash = 2222;
        REQUIRE(Deliver(Career, PartsSlot));
        REQUIRE(Career.SaveAtomic(Path));

        WriteText(Path, Garbage);

        FCareerState Recovered;
        FString Status;
        REQUIRE(Recovered.LoadWithFallback(Path, Status));
        CHECK(Status.Contains(TEXT("Recovered from backup")));
        CHECK_EQ(Recovered.Cash, 1111); // the save before the damaged one
        CHECK_EQ(Recovered.CompletedJobs, 0);
    }
}

HAUL_TEST(Saves, ACutOffSaveFallsBackToTheBackup)
{
    // A power cut can leave any front part of the file on disk. Whatever the cut point,
    // the game must either read the file correctly or fall back to the backup.
    const FString Path = SavePath();
    FCareerState Career = BusyCareer();
    REQUIRE(Career.SaveAtomic(Path));
    FCareerState Newer = Career;
    Newer.Cash += 777;
    REQUIRE(Newer.SaveAtomic(Path));
    const std::string Whole = ReadText(Path);
    REQUIRE(Whole.size() > 200);

    for (size_t Cut = 0; Cut < Whole.size(); Cut += 37)
    {
        WriteText(Path, Whole.substr(0, Cut));
        FCareerState Recovered;
        FString Status;
        REQUIRE(Recovered.LoadWithFallback(Path, Status));
        CHECK(Status.Contains(TEXT("Recovered from backup")));
        CHECK_EQ(Recovered.Cash, Career.Cash);
    }
}

HAUL_TEST(Saves, AMissingSaveWithABackupStillLoads)
{
    const FString Path = SavePath();
    FCareerState Career = NewCareer();
    Career.Cash = 1234;
    REQUIRE(Career.SaveAtomic(Path));
    std::filesystem::remove(Path.Std());

    FCareerState Recovered;
    FString Status;
    REQUIRE(Recovered.LoadWithFallback(Path, Status));
    CHECK_EQ(Recovered.Cash, 1234);
}

HAUL_TEST(Saves, NoSaveAtAllIsReportedAndChangesNothing)
{
    // A failed load reports why and leaves the career object exactly as it was. Starting
    // the new career is then done by the driver code (HaulDriver.cpp), outside these checks.
    FCareerState Career = NewCareer();
    FString Status;
    CHECK(!Career.LoadWithFallback(SavePath("NeverWritten.json"), Status));
    CHECK(Status.Contains(TEXT("No save found")));
    CHECK_EQ(Career.Cash, 850);
    CHECK_EQ(Career.Offers.Num(), 4);
}

HAUL_TEST(Saves, SaveAndBackupBothDamagedIsReportedAndChangesNothing)
{
    const FString Path = SavePath();
    REQUIRE(BusyCareer().SaveAtomic(Path));
    WriteText(Path, "not a save");
    WriteText(Path + TEXT(".bak"), "also not a save");

    FCareerState Career = NewCareer();
    FString Status;
    CHECK(!Career.LoadWithFallback(Path, Status));
    CHECK(Status.Contains(TEXT("Starting fresh career")));
    CHECK(!Status.Contains(TEXT("No save found"))); // the player is told the files were unreadable
    CHECK_EQ(Career.Cash, 850);
    CHECK_EQ(Career.CompletedJobs, 0);
    CHECK_EQ(Career.Stage, EJobStage::None);
}

HAUL_TEST(Saves, SavingOverADamagedFileKeepsTheGoodBackup)
{
    const FString Path = SavePath();
    FCareerState Career = NewCareer();
    Career.Cash = 1111;
    REQUIRE(Career.SaveAtomic(Path));
    Career.Cash = 2222;
    REQUIRE(Career.SaveAtomic(Path)); // backup now holds 1111

    WriteText(Path, "{ damaged");
    Career.Cash = 3333;
    REQUIRE(Career.SaveAtomic(Path));

    // The damaged file must not have been copied over the good backup.
    FCareerState Main;
    FCareerState Backup;
    FString Status;
    REQUIRE(Main.LoadWithFallback(Path, Status));
    CHECK_EQ(Main.Cash, 3333);
    REQUIRE(Backup.LoadWithFallback(Path + TEXT(".bak"), Status));
    CHECK_EQ(Backup.Cash, 1111);
}

HAUL_TEST(Saves, AFailedWriteLeavesTheOldSaveUntouched)
{
    const FString Path = SavePath();
    FCareerState Career = NewCareer();
    Career.Cash = 1111;
    REQUIRE(Career.SaveAtomic(Path));
    const std::string Before = ReadText(Path);

    Career.Cash = 2222;
    HaulStub::FileFaults().FailWrites = 1; // the disk gives up part-way through the next write
    const bool bSaved = Career.SaveAtomic(Path);
    CHECK_EQ(HaulStub::FileFaults().FailWrites, 0); // the pretend failure really happened
    HaulStub::FileFaults() = HaulStub::FFileFaults();

    CHECK(!bSaved);
    CHECK_EQ(ReadText(Path), Before);

    // The half-written leftover does not get in the way of the next save.
    Career.Cash = 3333;
    REQUIRE(Career.SaveAtomic(Path));
    FCareerState Loaded;
    FString Status;
    REQUIRE(Loaded.LoadWithFallback(Path, Status));
    CHECK_EQ(Loaded.Cash, 3333);
}

HAUL_TEST(Saves, AFailedSwapFallsBackToTheBackup)
{
    // The last step of a save puts the new file in place of the old one. If that step
    // fails, the old file may already be gone (see the note on Move in the stand-in), so
    // the promise is: the save reports failure and the career as it was still loads.
    const FString Path = SavePath();
    FCareerState Career = NewCareer();
    Career.Cash = 1111;
    REQUIRE(Career.SaveAtomic(Path));

    Career.Cash = 2222;
    HaulStub::FileFaults().FailMoves = 1;
    const bool bSaved = Career.SaveAtomic(Path);
    CHECK_EQ(HaulStub::FileFaults().FailMoves, 0); // the pretend failure really happened
    HaulStub::FileFaults() = HaulStub::FFileFaults();

    CHECK(!bSaved);
    CHECK(!Exists(Path + TEXT(".tmp")));

    FCareerState Loaded;
    FString Status;
    REQUIRE(Loaded.LoadWithFallback(Path, Status));
    CHECK_EQ(Loaded.Cash, 1111);

    // The next save works normally again.
    Career.Cash = 3333;
    REQUIRE(Career.SaveAtomic(Path));
    FCareerState Again;
    REQUIRE(Again.LoadWithFallback(Path, Status));
    CHECK_EQ(Again.Cash, 3333);
    CHECK_EQ(Status.Std(), "Career restored from save");
}

HAUL_TEST(Saves, AFailedBackupCopyDoesNotStopTheSave)
{
    const FString Path = SavePath();
    FCareerState Career = NewCareer();
    Career.Cash = 1111;
    REQUIRE(Career.SaveAtomic(Path));
    Career.Cash = 2222;
    REQUIRE(Career.SaveAtomic(Path)); // backup now holds 1111

    Career.Cash = 3333;
    HaulStub::FileFaults().FailCopies = 1; // refreshing the backup fails and leaves it damaged
    const bool bSaved = Career.SaveAtomic(Path);
    CHECK_EQ(HaulStub::FileFaults().FailCopies, 0); // the pretend failure really happened
    HaulStub::FileFaults() = HaulStub::FFileFaults();

    // The save itself still goes through, and the game loads it.
    CHECK(bSaved);
    FCareerState Main;
    FString Status;
    REQUIRE(Main.LoadWithFallback(Path, Status));
    CHECK_EQ(Main.Cash, 3333);
    CHECK_EQ(Status.Std(), "Career restored from save");

    // And the following save puts a good backup back.
    Career.Cash = 4444;
    REQUIRE(Career.SaveAtomic(Path));
    FCareerState Backup;
    REQUIRE(Backup.LoadWithFallback(Path + TEXT(".bak"), Status));
    CHECK_EQ(Backup.Cash, 3333);
}

HAUL_TEST(Saves, AStateTheGameCouldNotReadBackIsNeverWritten)
{
    // SaveAtomic re-reads what it wrote before replacing the live save. If the new file
    // would not load, the old save has to stay exactly as it was.
    const FString Path = SavePath();
    FCareerState Career = NewCareer();
    Career.Cash = 1111;
    REQUIRE(Career.SaveAtomic(Path));
    const std::string Before = ReadText(Path);

    FCareerState Broken = Career;
    Broken.Cash = 2222;
    Broken.Stage = static_cast<EJobStage>(9); // not a real job stage
    CHECK(!Broken.SaveAtomic(Path));
    CHECK_EQ(ReadText(Path), Before);
    CHECK(!Exists(Path + TEXT(".tmp")));
}

HAUL_TEST(Saves, TheSmallestValidSaveLoadsWithSafeDefaults)
{
    FCareerState Career;
    FString Status;
    REQUIRE(LoadText(MinimalSave(), Career, &Status));
    CHECK_EQ(Status.Std(), "Career restored from save");
    CHECK_EQ(Career.Cash, 100);
    CHECK_NEAR(Career.FuelLiters, 200., 1e-12);
    CHECK_NEAR(Career.Wear, 0.25, 1e-12);
    CHECK_NEAR(Career.JobStartWear, 0.25, 1e-12);
    CHECK_NEAR(Career.FuelCapacityLiters, 450., 1e-12);
    CHECK_EQ(Career.Stage, EJobStage::None);
    CHECK_EQ(Career.CompletedJobs, 0);
    CHECK_EQ(Career.Reliability, 100);
    CHECK_EQ(Career.Offers.Num(), 4);
    CHECK(Career.NextJobId > 101);
    CHECK_EQ(Career.RivertonPartsStock, EStockBand::Low);
    CHECK_EQ(Career.MillhavenStock, EStockBand::Normal);
    CHECK_EQ(Career.Weather, EWeatherType::Clear);
    CHECK(Career.RoadsideEventActive);
    CHECK(Deliver(Career, PartsSlot)); // and it is playable
}

HAUL_TEST(Saves, SavesFromAnUnknownVersionAreRefused)
{
    const char* Versions[] = { "0", "-1", "3", "99" };
    for (const char* Version : Versions)
    {
        FCareerState Career = NewCareer();
        const std::string Text = std::string("{\"SchemaVersion\":") + Version + ",\"Cash\":100,\"Stage\":0,\"FuelLiters\":200,\"Wear\":0.25}";
        CHECK(!LoadText(Text, Career));
        CHECK_EQ(Career.Cash, 850);
    }
    FCareerState Career = NewCareer();
    CHECK(!LoadText("{\"Cash\":100,\"Stage\":0,\"FuelLiters\":200,\"Wear\":0.25}", Career)); // no version at all
    CHECK_EQ(Career.Cash, 850);
}

HAUL_TEST(Saves, SavesMissingTheEssentialsAreRefused)
{
    const char* Incomplete[] = {
        "{\"SchemaVersion\":2,\"Stage\":0,\"FuelLiters\":200,\"Wear\":0.25}",             // no Cash
        "{\"SchemaVersion\":2,\"Cash\":100,\"FuelLiters\":200,\"Wear\":0.25}",            // no Stage
        "{\"SchemaVersion\":2,\"Cash\":100,\"Stage\":0,\"Wear\":0.25}",                   // no FuelLiters
        "{\"SchemaVersion\":2,\"Cash\":100,\"Stage\":0,\"FuelLiters\":200}",              // no Wear
        "{\"SchemaVersion\":2,\"Cash\":100,\"Stage\":3,\"FuelLiters\":200,\"Wear\":0.25}", // job stage that does not exist
        "{\"SchemaVersion\":2,\"Cash\":100,\"Stage\":-1,\"FuelLiters\":200,\"Wear\":0.25}",
        "{\"SchemaVersion\":2,\"Cash\":100,\"Stage\":0,\"FuelLiters\":1e999,\"Wear\":0.25}", // not a real amount of fuel
        "{\"SchemaVersion\":2,\"Cash\":100,\"Stage\":0,\"FuelLiters\":200,\"Wear\":-1e999}",
        "{}",
    };
    for (const char* Text : Incomplete)
    {
        FCareerState Career = NewCareer();
        FString Status;
        CHECK(!LoadText(Text, Career, &Status));
        CHECK(Status.Contains(TEXT("Starting fresh career")));
        CHECK_EQ(Career.Cash, 850);
    }
}

HAUL_TEST(Saves, OutOfRangeNumbersAreClampedOnLoad)
{
    FCareerState Career;
    REQUIRE(LoadText(
        "{\"SchemaVersion\":2,\"Cash\":-50,\"Stage\":0,\"FuelLiters\":9999,\"Wear\":7,"
        "\"FuelCapacityLiters\":9999,\"JobStartWear\":5,\"CompletedJobs\":-3,\"NextJobId\":-20,"
        "\"Reliability\":999,\"EventsHelped\":-1,\"JobsSinceLastEvent\":-4,\"EconomyRecoveryHours\":-2,"
        "\"TimeOfDayHours\":25.5,\"Weather\":9,\"MillhavenStock\":9,\"RivertonPartsStock\":-1,"
        "\"RivertonPaperStock\":4,\"PineCreekTimberStock\":77}",
        Career));
    CHECK_EQ(Career.Cash, 0);
    CHECK_NEAR(Career.FuelLiters, 450., 1e-12);
    CHECK_NEAR(Career.FuelCapacityLiters, 450., 1e-12); // capacity comes from the upgrade, not the file
    CHECK_NEAR(Career.Wear, 1.0, 1e-12);
    CHECK_NEAR(Career.JobStartWear, 1.0, 1e-12);
    CHECK_EQ(Career.CompletedJobs, 0);
    CHECK(Career.NextJobId >= 101);
    CHECK_EQ(Career.Reliability, 150);
    CHECK_EQ(Career.EventsHelped, 0);
    CHECK_EQ(Career.JobsSinceLastEvent, 0);
    CHECK_NEAR(Career.EconomyRecoveryHours, 0., 1e-12);
    CHECK_NEAR(Career.TimeOfDayHours, 1.5, 1e-9);
    CHECK_EQ(Career.Weather, EWeatherType::Clear);
    CHECK_EQ(Career.MillhavenStock, EStockBand::Normal);
    CHECK_EQ(Career.RivertonPartsStock, EStockBand::Low);
    CHECK_EQ(Career.RivertonPaperStock, EStockBand::Low);
    CHECK_EQ(Career.PineCreekTimberStock, EStockBand::Normal);

    FCareerState Low;
    REQUIRE(LoadText("{\"SchemaVersion\":2,\"Cash\":100,\"Stage\":0,\"FuelLiters\":-30,\"Wear\":-2,\"Reliability\":-5,\"TimeOfDayHours\":-1}", Low));
    CHECK_EQ(Low.Reliability, 50);
    CHECK_NEAR(Low.TimeOfDayHours, 23., 1e-9);
    CHECK_NEAR(Low.FuelLiters, 0., 1e-12);
    CHECK_NEAR(Low.Wear, 0., 1e-12);

    FCareerState BigTank;
    REQUIRE(LoadText("{\"SchemaVersion\":2,\"Cash\":100,\"Stage\":0,\"FuelLiters\":9999,\"Wear\":0.25,\"HasAuxTanks\":true}", BigTank));
    CHECK_NEAR(BigTank.FuelCapacityLiters, 675., 1e-12);
    CHECK_NEAR(BigTank.FuelLiters, 675., 1e-12);
}

HAUL_TEST(Saves, AHaulInProgressSurvivesAReload)
{
    FCareerState Career;
    REQUIRE(LoadText(
        "{\"SchemaVersion\":2,\"Cash\":100,\"Stage\":2,\"FuelLiters\":200,\"Wear\":0.25,\"SafeLoaded\":false,"
        "\"ActiveJob\":{\"Id\":140,\"CargoName\":\"Crated Replacement Parts\",\"CargoMassKg\":17240,"
        "\"BasePay\":450,\"ReverseBonus\":150,\"OriginId\":0,\"DestId\":1}}",
        Career));
    CHECK_EQ(Career.Stage, EJobStage::Loaded);
    CHECK_EQ(Career.ActiveJob.Id, 140);
    CHECK(Career.SafeLoaded); // a loaded contract always comes back with the cargo on the trailer
    CHECK(Career.NextJobId > 140);
    for (const FContract& Offer : Career.Offers)
    {
        CHECK(Offer.Id > 140);
    }

    FString Message;
    REQUIRE(Career.TryUnloadAtFacility(EFacilityId::Riverton, true, true, true, Message));
    CHECK_EQ(Career.Cash, 100 + 450 + 150);
}

HAUL_TEST(Saves, AHaulThatWasAlreadyPaidIsNotRestored)
{
    FCareerState Career;
    REQUIRE(LoadText(
        "{\"SchemaVersion\":2,\"Cash\":100,\"Stage\":2,\"FuelLiters\":200,\"Wear\":0.25,\"SafeLoaded\":true,"
        "\"SettledJobIds\":[139,140],"
        "\"ActiveJob\":{\"Id\":140,\"CargoName\":\"Crated Replacement Parts\",\"BasePay\":450,\"OriginId\":0,\"DestId\":1}}",
        Career));
    CHECK_EQ(Career.Stage, EJobStage::None);
    CHECK_EQ(Career.ActiveJob.Id, 0);
    CHECK(!Career.SafeLoaded);
    FString Message;
    CHECK(!Career.TryUnloadAtFacility(EFacilityId::Riverton, true, true, true, Message));
    CHECK_EQ(Career.Cash, 100);
}

HAUL_TEST(Saves, AHaulWithNoRealContractIsNotRestored)
{
    const char* Broken[] = {
        "\"Stage\":1",                                                             // stage says "accepted" but there is no contract
        "\"Stage\":2,\"ActiveJob\":{\"Id\":0,\"CargoName\":\"Mystery Crates\"}",    // no contract number
        "\"Stage\":2,\"ActiveJob\":{\"Id\":-7,\"CargoName\":\"Mystery Crates\"}",
        "\"Stage\":1,\"ActiveJob\":{\"Id\":140,\"CargoName\":\"\"}",                // no cargo
        "\"Stage\":2,\"ActiveJob\":\"oops\"",
    };
    for (const char* Fields : Broken)
    {
        FCareerState Career;
        const std::string Text = std::string("{\"SchemaVersion\":2,\"Cash\":100,\"FuelLiters\":200,\"Wear\":0.25,") + Fields + "}";
        REQUIRE(LoadText(Text, Career));
        CHECK_EQ(Career.Stage, EJobStage::None);
        CHECK(!Career.SafeLoaded);
        CHECK(Deliver(Career, PartsSlot)); // the career carries on normally
    }
}

HAUL_TEST(Saves, ContractNumbersContinuePastEverythingInTheFile)
{
    FCareerState Career;
    REQUIRE(LoadText(
        MinimalSave("\"NextJobId\":101,\"CompletedJobs\":2,\"SettledJobIds\":[150,140,\"x\",-3,0]"),
        Career));
    CHECK_EQ(Career.SettledJobIds.Num(), 2);
    CHECK(Career.SettledJobIds.Contains(150));
    CHECK(Career.SettledJobIds.Contains(140));
    CHECK(Career.NextJobId > 150);
    REQUIRE(Career.Offers.Num() == 4);
    for (const FContract& Offer : Career.Offers)
    {
        CHECK(Offer.Id > 150);
    }
}

HAUL_TEST(Saves, OffersThatWereAlreadyPaidAreNotOfferedAgain)
{
    FCareerState Career;
    REQUIRE(LoadText(
        MinimalSave(
            "\"SettledJobIds\":[201],"
            "\"Offers\":["
            "{\"Id\":201,\"CargoName\":\"Crated Replacement Parts\",\"BasePay\":450,\"OriginId\":0,\"DestId\":1},"
            "{\"Id\":202,\"CargoName\":\"Heavy Mill Valve & Bearing Kits\",\"BasePay\":540,\"OriginId\":0,\"DestId\":1},"
            "{\"Id\":0,\"CargoName\":\"No Number\",\"BasePay\":999},"
            "{\"Id\":203,\"CargoName\":\"\",\"BasePay\":999},"
            "17, null, \"junk\"]"),
        Career));
    bool bKeptTheGoodOne = false;
    for (const FContract& Offer : Career.Offers)
    {
        CHECK(Offer.Id > 0);
        CHECK(Offer.Id != 201 && Offer.Id != 203);
        CHECK(!Offer.CargoName.IsEmpty());
        CHECK(!Career.SettledJobIds.Contains(Offer.Id));
        bKeptTheGoodOne |= (Offer.Id == 202);
    }
    CHECK(bKeptTheGoodOne);
    CHECK(Career.NextJobId > 202);
}

HAUL_TEST(Saves, StrangeContractValuesAreMadeSafe)
{
    FCareerState Career;
    REQUIRE(LoadText(
        MinimalSave(
            "\"Offers\":[{\"Id\":300,\"CargoName\":\"Odd Load\",\"CargoMassKg\":9e9,\"DistanceMi\":-4,"
            "\"BasePay\":-500,\"ReverseBonus\":-10,\"OriginId\":12,\"DestId\":-2,"
            "\"Origin\":\"Pine Creek Sawmill\",\"Destination\":\"Millhaven Freight Co-op\",\"Dispatcher\":\"\"}]"),
        Career));
    REQUIRE(Career.Offers.Num() >= 1);
    const FContract& Offer = Career.Offers[0];
    REQUIRE(Offer.Id == 300);
    CHECK(Offer.CargoMassKg <= 40000.);
    CHECK(Offer.DistanceMi > 0.);
    CHECK(Offer.BasePay >= 0); // never a contract that charges the player
    CHECK(Offer.ReverseBonus >= 0);
    CHECK_EQ(Offer.OriginId, EFacilityId::PineCreek); // worked out from the yard's name
    CHECK_EQ(Offer.DestId, EFacilityId::Millhaven);
    CHECK(!Offer.Dispatcher.IsEmpty());
}

HAUL_TEST(Saves, AnOlderVersionOneSaveStillLoads)
{
    // Written by hand from the Milestone 2-3 save description: no stock bands, Reliability,
    // weather or roadside fields, three offers, and contracts without yard numbers.
    FCareerState Career;
    FString Status;
    REQUIRE(LoadText(
        "{\"SchemaVersion\":1,\"Cash\":1310,\"CompletedJobs\":1,\"NextJobId\":107,\"SettledJobIds\":[101],"
        "\"Stage\":2,\"FuelLiters\":388.5,\"FuelCapacityLiters\":450,\"Wear\":0.11,\"JobStartWear\":0.1,"
        "\"HasTurbo\":true,\"HasHeavyBrakes\":false,\"HasAuxTanks\":false,"
        "\"SafeRear\":{\"X\":3850,\"Y\":4150,\"Z\":0},\"SafeHeading\":0.15,"
        "\"SafeTrailerPos\":{\"X\":3850,\"Y\":4150,\"Z\":0},\"SafeTrailerHeading\":0.15,"
        "\"SafeTrailerAttached\":true,\"SafeLoaded\":true,"
        "\"ActiveJob\":{\"Id\":105,\"Title\":\"Millhaven Freight Co-op -> Riverton Paper Mill\","
        "\"Origin\":\"Millhaven Freight Co-op\",\"Destination\":\"Riverton Paper Mill\","
        "\"CargoName\":\"Crated Replacement Parts\",\"CargoMassKg\":17240,\"DistanceMi\":1.42,"
        "\"BasePay\":450,\"ReverseBonus\":150,\"RequiresTrailer\":true},"
        "\"Offers\":["
        "{\"Id\":104,\"Origin\":\"Millhaven Freight Co-op\",\"Destination\":\"Riverton Paper Mill\",\"CargoName\":\"Palletized Paper Stock\",\"CargoMassKg\":9000,\"BasePay\":320,\"ReverseBonus\":120},"
        "{\"Id\":105,\"Origin\":\"Millhaven Freight Co-op\",\"Destination\":\"Riverton Paper Mill\",\"CargoName\":\"Crated Replacement Parts\",\"CargoMassKg\":17240,\"BasePay\":450,\"ReverseBonus\":150},"
        "{\"Id\":106,\"Origin\":\"Millhaven Freight Co-op\",\"Destination\":\"Riverton Paper Mill\",\"CargoName\":\"Shop Tools & Electrical Spares\",\"CargoMassKg\":21500,\"BasePay\":540,\"ReverseBonus\":160}"
        "],"
        "\"LastReceipt\":{\"JobId\":101,\"CargoName\":\"Crated Replacement Parts\",\"BasePay\":450,\"ReverseBonus\":150,\"DamagePenalty\":0,\"TotalPaid\":600,\"UsedReverseBay\":true}}",
        Career, &Status));

    CHECK_EQ(Status.Std(), "Career restored from save");
    CHECK_EQ(Career.Cash, 1310);
    CHECK_EQ(Career.CompletedJobs, 1);
    CHECK(Career.HasTurbo);
    CHECK_EQ(Career.Stage, EJobStage::Loaded);
    CHECK_EQ(Career.ActiveJob.Id, 105);
    CHECK_EQ(Career.ActiveJob.OriginId, EFacilityId::Millhaven); // worked out from the yard names
    CHECK_EQ(Career.ActiveJob.DestId, EFacilityId::Riverton);
    CHECK_NEAR(Career.SafeRear.X, 3850., 1e-9);
    CHECK_EQ(Career.LastReceipt.TotalPaid, 600);

    // The newer systems start from their defaults.
    CHECK_EQ(Career.Reliability, 100);
    CHECK_EQ(Career.RivertonPartsStock, EStockBand::Low);
    CHECK_EQ(Career.PineCreekTimberStock, EStockBand::Normal);
    CHECK_EQ(Career.Weather, EWeatherType::Clear);
    CHECK(Career.RoadsideEventActive);

    // The old three-contract board is replaced by today's four contracts, with new numbers.
    REQUIRE(Career.Offers.Num() == 4);
    for (const FContract& Offer : Career.Offers)
    {
        CHECK(Offer.Id >= 107);
        CHECK(Offer.Id != 105);
    }
    CHECK_EQ(Career.Offers[LumberSlot].OriginId, EFacilityId::PineCreek);

    // The haul that was on the truck can be finished and paid.
    FString Message;
    REQUIRE(Career.TryUnloadAtFacility(EFacilityId::Riverton, true, false, true, Message));
    CHECK_EQ(Career.Cash, 1310 + 450);

    // And saving it again writes today's format, which loads back the same.
    const FString Path = SavePath("Upgraded.json");
    REQUIRE(Career.SaveAtomic(Path));
    FCareerState Reloaded;
    REQUIRE(Reloaded.LoadWithFallback(Path, Status));
    CHECK_SAME_CAREER(Reloaded, Career);
}
