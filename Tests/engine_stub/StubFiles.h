// Stand-in for the Unreal file helpers that HaulCareer.cpp uses.
// Used ONLY by the rules checks in Tests/. See Tests/README.md.
#pragma once

#include "CoreMinimal.h"

class IPlatformFile
{
public:
    bool FileExists(const TCHAR* Path);
};

class FPlatformFileManager
{
public:
    static FPlatformFileManager& Get();
    IPlatformFile& GetPlatformFile();
};

enum ECopyResult : uint32
{
    COPY_OK = 0,
    COPY_Fail = 1,
    COPY_Canceled = 2
};

class IFileManager
{
public:
    static IFileManager& Get();

    bool MakeDirectory(const TCHAR* Path, bool bTree = false);
    bool Delete(const TCHAR* Path, bool bRequireExists = false, bool bEvenReadOnly = false, bool bQuiet = false);
    uint32 Copy(const TCHAR* Dest, const TCHAR* Src, bool bReplace = true, bool bEvenIfReadOnly = false);
    bool Move(const TCHAR* Dest, const TCHAR* Src, bool bReplace = true, bool bEvenIfReadOnly = false);
};

struct FFileHelper
{
    enum class EEncodingOptions
    {
        AutoDetect,
        ForceAnsi,
        ForceUnicode,
        ForceUTF8,
        ForceUTF8WithoutBOM
    };

    static bool LoadFileToString(FString& OutText, const TCHAR* Path);
    static bool SaveStringToFile(const FString& Text, const TCHAR* Path, EEncodingOptions Encoding = EEncodingOptions::AutoDetect);
};

struct FPaths
{
    // Folder part of a path ("a/b/c.json" -> "a/b").
    static FString GetPath(const FString& Path);
};

// Test-only switches. They let a check pretend the disk failed at an exact step
// (for example "the next move fails"), to prove a failed save never loses the
// career. Each counter is how many upcoming calls should fail. A failed write or
// copy leaves a damaged destination file; a failed move leaves no destination file at all.
namespace HaulStub
{
struct FFileFaults
{
    int FailWrites = 0;
    int FailCopies = 0;
    int FailMoves = 0;
};

FFileFaults& FileFaults();
}
