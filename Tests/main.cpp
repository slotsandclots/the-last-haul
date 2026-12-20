// Runs every rules check and prints a plain summary.
// Exit code 0 means every check passed; anything else means at least one failed.
#include "harness.h"

#include "StubFiles.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <filesystem>
#include <system_error>

#include <unistd.h>

namespace
{
int GFailuresInCurrentCase = 0;
std::string GRunRoot;
std::string GCaseDir;
int GCaseCounter = 0;
}

std::vector<HaulTest::FCase>& HaulTest::Cases()
{
    static std::vector<FCase> All;
    return All;
}

int HaulTest::FailuresSoFar()
{
    return GFailuresInCurrentCase;
}

void HaulTest::ReportFailure(const char* File, int Line, const std::string& What)
{
    if (GFailuresInCurrentCase++ == 0)
    {
        std::printf("\n");
    }
    const char* Slash = std::strrchr(File, '/');
    std::printf("      FAILED at %s:%d\n        %s\n", Slash ? Slash + 1 : File, Line, What.c_str());
}

std::string HaulTest::TempDir()
{
    if (GCaseDir.empty())
    {
        GCaseDir = GRunRoot + "/case" + std::to_string(GCaseCounter);
        std::filesystem::create_directories(GCaseDir);
    }
    return GCaseDir;
}

int main(int argc, char** argv)
{
    // Print line by line, so that if a check crashes outright the log still shows
    // which checks ran before it.
    std::setvbuf(stdout, nullptr, _IOLBF, 0);

    const char* Filter = argc > 1 ? argv[1] : nullptr;

    // All save-file checks write inside one private scratch folder that is removed at the end.
    std::string Template = (std::filesystem::temp_directory_path() / "last-haul-checks-XXXXXX").string();
    if (!mkdtemp(Template.data()))
    {
        std::printf("Could not create a scratch folder for the save checks.\n");
        return 2;
    }
    GRunRoot = Template;

    int Passed = 0;
    int Failed = 0;
    std::vector<std::string> FailedNames;
    const char* LastGroup = "";

    for (const HaulTest::FCase& Case : HaulTest::Cases())
    {
        const std::string FullName = std::string(Case.Group) + "." + Case.Name;
        if (Filter && FullName.find(Filter) == std::string::npos)
        {
            continue;
        }
        if (std::strcmp(LastGroup, Case.Group) != 0)
        {
            std::printf("\n%s\n", Case.Group);
            LastGroup = Case.Group;
        }

        GFailuresInCurrentCase = 0;
        GCaseDir.clear();
        ++GCaseCounter;
        HaulStub::FileFaults() = HaulStub::FFileFaults();
        // Name the check before it runs, so a crash part-way still shows which one it was.
        std::printf("  %s ...", Case.Name);
        std::fflush(stdout);
        try
        {
            Case.Run();
        }
        catch (const std::exception& Error)
        {
            HaulTest::ReportFailure(__FILE__, __LINE__, std::string("the check crashed: ") + Error.what());
        }
        catch (...)
        {
            HaulTest::ReportFailure(__FILE__, __LINE__, "the check crashed with an unknown error");
        }

        if (GFailuresInCurrentCase == 0)
        {
            ++Passed;
            std::printf(" ok\n");
        }
        else
        {
            ++Failed;
            FailedNames.push_back(FullName);
            std::printf("    ^ %s FAILED\n", Case.Name);
        }
    }

    std::error_code Ignored;
    std::filesystem::remove_all(GRunRoot, Ignored);

    std::printf("\n%d checks passed, %d failed.\n", Passed, Failed);
    for (const std::string& Name : FailedNames)
    {
        std::printf("  failed: %s\n", Name.c_str());
    }
    if (Passed + Failed == 0)
    {
        std::printf("No checks ran. That is treated as a failure.\n");
        return 2;
    }
    return Failed == 0 ? 0 : 1;
}
