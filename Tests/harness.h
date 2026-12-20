// A very small test harness for the rules checks. No outside libraries.
#pragma once

#include "HaulCareer.h"

#include <cmath>
#include <functional>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

namespace HaulTest
{
struct FCase
{
    const char* Group;
    const char* Name;
    void (*Run)();
};

std::vector<FCase>& Cases();
void ReportFailure(const char* File, int Line, const std::string& What);

// How many failures the current check has recorded so far.
int FailuresSoFar();

// A fresh, empty folder for the current check. All of them are removed when the run ends.
std::string TempDir();

struct FRegistrar
{
    FRegistrar(const char* Group, const char* Name, void (*Run)()) { Cases().push_back({ Group, Name, Run }); }
};

inline std::string Show(bool Value) { return Value ? "true" : "false"; }
inline std::string Show(const std::string& Value) { return "\"" + Value + "\""; }
inline std::string Show(const char* Value) { return std::string("\"") + (Value ? Value : "") + "\""; }
inline std::string Show(const FString& Value) { return "\"" + Value.Std() + "\""; }

template <class T, std::enable_if_t<std::is_arithmetic_v<T> && !std::is_same_v<T, bool>, int> = 0>
std::string Show(T Value)
{
    std::ostringstream Out;
    Out.precision(17);
    Out << +Value;
    return Out.str();
}

template <class T, std::enable_if_t<std::is_enum_v<T>, int> = 0>
std::string Show(T Value)
{
    return Show(static_cast<long long>(Value));
}

template <class A, class B>
bool CheckEq(const char* File, int Line, const char* ActualText, const char* ExpectedText, const A& Actual, const B& Expected)
{
    if (Actual == Expected)
    {
        return true;
    }
    ReportFailure(File, Line, std::string(ActualText) + " should be " + ExpectedText + ": got " + Show(Actual) + ", expected " + Show(Expected));
    return false;
}

inline bool CheckNear(const char* File, int Line, const char* ActualText, const char* ExpectedText, double Actual, double Expected, double Tolerance)
{
    if (std::isfinite(Actual) && std::fabs(Actual - Expected) <= Tolerance)
    {
        return true;
    }
    ReportFailure(File, Line, std::string(ActualText) + " should be about " + ExpectedText + ": got " + Show(Actual) + ", expected " + Show(Expected));
    return false;
}

inline bool CheckTrue(const char* File, int Line, const char* Text, bool bValue)
{
    if (!bValue)
    {
        ReportFailure(File, Line, std::string("expected this to hold: ") + Text);
    }
    return bValue;
}
}

#define HAUL_TEST(Group, Name)                                                              \
    static void Group##_##Name();                                                           \
    static const HaulTest::FRegistrar Registrar_##Group##_##Name(#Group, #Name, &Group##_##Name); \
    static void Group##_##Name()

#define CHECK(Condition) HaulTest::CheckTrue(__FILE__, __LINE__, #Condition, static_cast<bool>(Condition))
#define CHECK_EQ(Actual, Expected) HaulTest::CheckEq(__FILE__, __LINE__, #Actual, #Expected, (Actual), (Expected))
#define CHECK_NEAR(Actual, Expected, Tolerance) HaulTest::CheckNear(__FILE__, __LINE__, #Actual, #Expected, (Actual), (Expected), (Tolerance))

// Stop the current check early when going on would only produce confusing follow-on failures.
#define REQUIRE(Condition)                                                                  \
    do                                                                                      \
    {                                                                                       \
        if (!HaulTest::CheckTrue(__FILE__, __LINE__, #Condition, static_cast<bool>(Condition))) \
        {                                                                                   \
            return;                                                                         \
        }                                                                                   \
    } while (false)

// ---------------------------------------------------------------------------
// Shared helpers for driving the career rules the way the game does.
// ---------------------------------------------------------------------------

namespace HaulTest
{
// Slots on the freight board, in the order RefreshOffers() fills them.
inline constexpr int32 PartsSlot = 0;       // [1] Crated Replacement Parts, Millhaven -> Riverton
inline constexpr int32 HeavySlot = 1;       // [2] Heavy Mill Valve & Bearing Kits, Millhaven -> Riverton
inline constexpr int32 ReturnPaperSlot = 2; // [3] Boxed Paper & Pulp Rolls, Riverton -> Millhaven
inline constexpr int32 LumberSlot = 3;      // [4] Bundled Cedar Lumber & Mill Shims, Pine Creek -> Millhaven

// Copied from Source/LastHaul/HaulDriver.cpp, which the checks cannot compile:
// the rig with an empty van weighs 14,970 kg (CurrentMassKg), and the VT 14 bridge
// warns above 32,700 kg gross, which is 72,000 lb (Advance). If either number changes
// there, change it here too.
inline constexpr double EmptyRigKg = 14970.;
inline constexpr double BridgeLimitKg = 32700.;

inline Haul::FCareerState NewCareer()
{
    Haul::FCareerState Career;
    Career.ResetNewCareer();
    return Career;
}

// Accept a contract and load it at its origin yard (stopped, trailer coupled).
inline bool AcceptAndLoad(Haul::FCareerState& Career, int32 Slot)
{
    FString Message;
    if (!Career.AcceptOffer(Slot, Message))
    {
        return false;
    }
    return Career.TryLoadAtFacility(Career.ActiveJob.OriginId, true, true, Message);
}

// Accept, load and deliver a contract cleanly. Returns false if any step is refused.
inline bool Deliver(Haul::FCareerState& Career, int32 Slot, bool bReverseBay = false)
{
    if (!AcceptAndLoad(Career, Slot))
    {
        return false;
    }
    FString Message;
    return Career.TryUnloadAtFacility(Career.ActiveJob.DestId, true, bReverseBay, true, Message);
}
}

// ---------------------------------------------------------------------------
// Comparing two careers field by field (everything a save file is meant to keep).
// ---------------------------------------------------------------------------

namespace HaulTest
{
inline void CheckSameContract(const char* File, int Line, const std::string& Where, const Haul::FContract& A, const Haul::FContract& B)
{
    const auto Field = [&](const char* Name) { return (Where + "." + Name); };
    CheckEq(File, Line, Field("Id").c_str(), "the saved value", A.Id, B.Id);
    CheckEq(File, Line, Field("Title").c_str(), "the saved value", A.Title.Std(), B.Title.Std());
    CheckEq(File, Line, Field("Origin").c_str(), "the saved value", A.Origin.Std(), B.Origin.Std());
    CheckEq(File, Line, Field("Destination").c_str(), "the saved value", A.Destination.Std(), B.Destination.Std());
    CheckEq(File, Line, Field("CargoName").c_str(), "the saved value", A.CargoName.Std(), B.CargoName.Std());
    CheckNear(File, Line, Field("CargoMassKg").c_str(), "the saved value", A.CargoMassKg, B.CargoMassKg, 1e-9);
    CheckNear(File, Line, Field("DistanceMi").c_str(), "the saved value", A.DistanceMi, B.DistanceMi, 1e-12);
    CheckEq(File, Line, Field("BasePay").c_str(), "the saved value", A.BasePay, B.BasePay);
    CheckEq(File, Line, Field("ReverseBonus").c_str(), "the saved value", A.ReverseBonus, B.ReverseBonus);
    CheckEq(File, Line, Field("RequiresTrailer").c_str(), "the saved value", A.RequiresTrailer, B.RequiresTrailer);
    CheckEq(File, Line, Field("OriginId").c_str(), "the saved value", A.OriginId, B.OriginId);
    CheckEq(File, Line, Field("DestId").c_str(), "the saved value", A.DestId, B.DestId);
    CheckEq(File, Line, Field("Dispatcher").c_str(), "the saved value", A.Dispatcher.Std(), B.Dispatcher.Std());
    CheckEq(File, Line, Field("HeavyRouteOnly").c_str(), "the saved value", A.HeavyRouteOnly, B.HeavyRouteOnly);
    CheckEq(File, Line, Field("IsReturnHaul").c_str(), "the saved value", A.IsReturnHaul, B.IsReturnHaul);
}

// "Loaded" is what came back from disk, "Saved" is what was written.
inline bool CheckSameCareer(const char* File, int Line, const Haul::FCareerState& Loaded, const Haul::FCareerState& Saved)
{
    const int FailuresBefore = FailuresSoFar();
#define HAUL_SAME(FieldName) CheckEq(File, Line, #FieldName, "the saved value", Loaded.FieldName, Saved.FieldName)
#define HAUL_SAME_NUMBER(FieldName) CheckNear(File, Line, #FieldName, "the saved value", Loaded.FieldName, Saved.FieldName, 1e-12)
    HAUL_SAME(Cash);
    HAUL_SAME(CompletedJobs);
    HAUL_SAME(NextJobId);
    HAUL_SAME(Stage);
    HAUL_SAME_NUMBER(FuelLiters);
    HAUL_SAME_NUMBER(FuelCapacityLiters);
    HAUL_SAME_NUMBER(Wear);
    HAUL_SAME_NUMBER(JobStartWear);
    HAUL_SAME(HasTurbo);
    HAUL_SAME(HasHeavyBrakes);
    HAUL_SAME(HasAuxTanks);
    HAUL_SAME_NUMBER(SafeRear.X);
    HAUL_SAME_NUMBER(SafeRear.Y);
    HAUL_SAME_NUMBER(SafeRear.Z);
    HAUL_SAME_NUMBER(SafeHeading);
    HAUL_SAME_NUMBER(SafeTrailerPos.X);
    HAUL_SAME_NUMBER(SafeTrailerPos.Y);
    HAUL_SAME_NUMBER(SafeTrailerPos.Z);
    HAUL_SAME_NUMBER(SafeTrailerHeading);
    HAUL_SAME(SafeTrailerAttached);
    HAUL_SAME(SafeLoaded);
    HAUL_SAME(MillhavenStock);
    HAUL_SAME(RivertonPartsStock);
    HAUL_SAME(RivertonPaperStock);
    HAUL_SAME(PineCreekTimberStock);
    HAUL_SAME(Reliability);
    HAUL_SAME(RoadsideEventActive);
    HAUL_SAME(EventsHelped);
    HAUL_SAME(Weather);
    HAUL_SAME_NUMBER(TimeOfDayHours);
    HAUL_SAME(JobsSinceLastEvent);
    HAUL_SAME_NUMBER(EconomyRecoveryHours);
    HAUL_SAME(LastReceipt.JobId);
    HAUL_SAME(LastReceipt.BasePay);
    HAUL_SAME(LastReceipt.ReverseBonus);
    HAUL_SAME(LastReceipt.DamagePenalty);
    HAUL_SAME(LastReceipt.TotalPaid);
    HAUL_SAME(LastReceipt.UsedReverseBay);
#undef HAUL_SAME
#undef HAUL_SAME_NUMBER
    CheckEq(File, Line, "LastReceipt.CargoName", "the saved value", Loaded.LastReceipt.CargoName.Std(), Saved.LastReceipt.CargoName.Std());

    CheckEq(File, Line, "SettledJobIds.Num()", "the saved value", Loaded.SettledJobIds.Num(), Saved.SettledJobIds.Num());
    for (const int32 JobId : Saved.SettledJobIds)
    {
        if (!Loaded.SettledJobIds.Contains(JobId))
        {
            ReportFailure(File, Line, "settled contract #" + std::to_string(JobId) + " was lost by the save");
        }
    }

    CheckSameContract(File, Line, "ActiveJob", Loaded.ActiveJob, Saved.ActiveJob);
    if (CheckEq(File, Line, "Offers.Num()", "the saved value", Loaded.Offers.Num(), Saved.Offers.Num()))
    {
        for (int32 Index = 0; Index < Saved.Offers.Num(); ++Index)
        {
            CheckSameContract(File, Line, "Offers[" + std::to_string(Index) + "]", Loaded.Offers[Index], Saved.Offers[Index]);
        }
    }
    return FailuresSoFar() == FailuresBefore;
}
}

#define CHECK_SAME_CAREER(Loaded, Saved) HaulTest::CheckSameCareer(__FILE__, __LINE__, (Loaded), (Saved))
