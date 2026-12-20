// Stand-in for Unreal's CoreMinimal.h, used ONLY by the rules checks in Tests/.
//
// The game itself never includes this file. Unreal's build only looks inside
// Source/, and Tests/ sits outside it. This header gives the real
// Source/LastHaul/HaulCareer.cpp just enough of Unreal's basic types (strings,
// arrays, sets, shared pointers, math helpers) to compile and run with an
// ordinary C++ compiler, so the game's rules can be checked without the engine.
//
// It is deliberately small and simple. It is not Unreal: see Tests/README.md
// for the known differences.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <set>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

using int32 = std::int32_t;
using uint32 = std::uint32_t;
using int64 = long long;
using uint8 = std::uint8_t;

// Unreal uses wide characters on Windows. Plain char keeps this stand-in simple;
// every string the career rules use is plain ASCII.
using TCHAR = char;
#define TEXT(x) x

template <class T>
constexpr std::remove_reference_t<T>&& MoveTemp(T&& Value) noexcept
{
    return static_cast<std::remove_reference_t<T>&&>(Value);
}

namespace ESearchCase
{
enum Type
{
    CaseSensitive,
    IgnoreCase
};
}

class FString
{
public:
    FString() = default;
    FString(const TCHAR* Text) : Data(Text ? Text : "") {}
    explicit FString(std::string Text) : Data(std::move(Text)) {}

    bool IsEmpty() const { return Data.empty(); }
    int32 Len() const { return static_cast<int32>(Data.size()); }
    const TCHAR* operator*() const { return Data.c_str(); }

    // Stand-in only: the underlying text, for exact (case-sensitive) comparisons in tests.
    const std::string& Std() const { return Data; }

    bool Contains(const TCHAR* Sub, ESearchCase::Type Case = ESearchCase::IgnoreCase) const
    {
        const std::string Needle = Sub ? Sub : "";
        if (Case == ESearchCase::CaseSensitive)
        {
            return Data.find(Needle) != std::string::npos;
        }
        return Lower(Data).find(Lower(Needle)) != std::string::npos;
    }
    bool Contains(const FString& Sub, ESearchCase::Type Case = ESearchCase::IgnoreCase) const
    {
        return Contains(*Sub, Case);
    }

    FString& operator+=(const FString& Other)
    {
        Data += Other.Data;
        return *this;
    }

    friend FString operator+(const FString& A, const FString& B) { return FString(A.Data + B.Data); }
    friend FString operator+(const FString& A, const TCHAR* B) { return FString(A.Data + (B ? B : "")); }
    friend FString operator+(const TCHAR* A, const FString& B) { return FString(std::string(A ? A : "") + B.Data); }

    // Like Unreal, == on FString ignores upper/lower case.
    friend bool operator==(const FString& A, const FString& B) { return Lower(A.Data) == Lower(B.Data); }
    friend bool operator!=(const FString& A, const FString& B) { return !(A == B); }

    // The compiler checks every call's arguments against its format text, so passing
    // the wrong kind of value to %d / %s / %f fails the build instead of printing garbage.
    static FString Printf(const TCHAR* Format, ...) __attribute__((format(printf, 1, 2)))
    {
        va_list Args;
        va_start(Args, Format);
        va_list Copy;
        va_copy(Copy, Args);
        const int Needed = std::vsnprintf(nullptr, 0, Format, Copy);
        va_end(Copy);
        std::string Out;
        if (Needed > 0)
        {
            Out.resize(static_cast<size_t>(Needed) + 1);
            std::vsnprintf(Out.data(), Out.size(), Format, Args);
            Out.resize(static_cast<size_t>(Needed));
        }
        va_end(Args);
        return FString(std::move(Out));
    }

private:
    static std::string Lower(std::string Text)
    {
        for (char& C : Text)
        {
            if (C >= 'A' && C <= 'Z')
            {
                C = static_cast<char>(C - 'A' + 'a');
            }
        }
        return Text;
    }

    std::string Data;
};

template <class T>
class TArray
{
public:
    TArray() = default;

    int32 Num() const { return static_cast<int32>(Items.size()); }
    bool IsValidIndex(int32 Index) const { return Index >= 0 && Index < Num(); }

    int32 Add(const T& Item)
    {
        Items.push_back(Item);
        return Num() - 1;
    }
    int32 Add(T&& Item)
    {
        Items.push_back(std::move(Item));
        return Num() - 1;
    }

    void Empty(int32 Slack = 0)
    {
        Items.clear();
        if (Slack > 0)
        {
            Items.reserve(static_cast<size_t>(Slack));
        }
    }
    void Reserve(int32 Count)
    {
        if (Count > 0)
        {
            Items.reserve(static_cast<size_t>(Count));
        }
    }

    // .at() so an out-of-range index stops the checks loudly instead of reading junk.
    T& operator[](int32 Index) { return Items.at(static_cast<size_t>(Index)); }
    const T& operator[](int32 Index) const { return Items.at(static_cast<size_t>(Index)); }
    T& Last() { return Items.at(Items.size() - 1); }
    const T& Last() const { return Items.at(Items.size() - 1); }

    bool Contains(const T& Item) const { return std::find(Items.begin(), Items.end(), Item) != Items.end(); }
    void Sort() { std::sort(Items.begin(), Items.end()); }

    auto begin() { return Items.begin(); }
    auto end() { return Items.end(); }
    auto begin() const { return Items.begin(); }
    auto end() const { return Items.end(); }

private:
    std::vector<T> Items;
};

template <class T>
class TSet
{
public:
    void Add(const T& Item) { Items.insert(Item); }
    bool Contains(const T& Item) const { return Items.count(Item) > 0; }
    void Empty() { Items.clear(); }
    int32 Num() const { return static_cast<int32>(Items.size()); }

    TArray<T> Array() const
    {
        TArray<T> Out;
        Out.Reserve(Num());
        for (const T& Item : Items)
        {
            Out.Add(Item);
        }
        return Out;
    }

    auto begin() const { return Items.begin(); }
    auto end() const { return Items.end(); }

private:
    std::set<T> Items;
};

template <class T>
class TSharedRef;

template <class T>
class TSharedPtr
{
public:
    TSharedPtr() = default;
    TSharedPtr(std::nullptr_t) {}
    explicit TSharedPtr(std::shared_ptr<T> In) : Ptr(std::move(In)) {}

    template <class U, class = std::enable_if_t<std::is_convertible_v<U*, T*>>>
    TSharedPtr(const TSharedPtr<U>& Other) : Ptr(Other.StdPtr()) {}

    template <class U, class = std::enable_if_t<std::is_convertible_v<U*, T*>>>
    TSharedPtr(const TSharedRef<U>& Other) : Ptr(Other.StdPtr()) {}

    bool IsValid() const { return Ptr != nullptr; }
    explicit operator bool() const { return IsValid(); }
    T* Get() const { return Ptr.get(); }
    T* operator->() const { return Ptr.get(); }
    T& operator*() const { return *Ptr; }

    const std::shared_ptr<T>& StdPtr() const { return Ptr; }

private:
    std::shared_ptr<T> Ptr;
};

template <class T>
class TSharedRef
{
public:
    explicit TSharedRef(std::shared_ptr<T> In) : Ptr(std::move(In)) {}

    template <class U, class = std::enable_if_t<std::is_convertible_v<U*, T*>>>
    TSharedRef(const TSharedRef<U>& Other) : Ptr(Other.StdPtr()) {}

    T* operator->() const { return Ptr.get(); }
    T& operator*() const { return *Ptr; }
    T& Get() const { return *Ptr; }

    const std::shared_ptr<T>& StdPtr() const { return Ptr; }

private:
    std::shared_ptr<T> Ptr;
};

template <class T, class... ArgTypes>
TSharedRef<T> MakeShared(ArgTypes&&... Args)
{
    return TSharedRef<T>(std::make_shared<T>(std::forward<ArgTypes>(Args)...));
}

struct FMath
{
    template <class A, class B>
    static constexpr std::common_type_t<A, B> Min(A X, B Y)
    {
        using R = std::common_type_t<A, B>;
        return static_cast<R>(X) < static_cast<R>(Y) ? static_cast<R>(X) : static_cast<R>(Y);
    }

    template <class A, class B>
    static constexpr std::common_type_t<A, B> Max(A X, B Y)
    {
        using R = std::common_type_t<A, B>;
        return static_cast<R>(X) > static_cast<R>(Y) ? static_cast<R>(X) : static_cast<R>(Y);
    }

    template <class A, class B, class C>
    static constexpr std::common_type_t<A, B, C> Clamp(A X, B Lo, C Hi)
    {
        return Max(Min(X, Hi), Lo);
    }

    template <class T>
    static constexpr double Lerp(T A, T B, double Alpha)
    {
        return static_cast<double>(A) + Alpha * (static_cast<double>(B) - static_cast<double>(A));
    }

    static bool IsFinite(double Value) { return std::isfinite(Value); }
    static double Fmod(double X, double Y) { return std::fmod(X, Y); }

    // Unreal rounds halves upward: RoundToInt32(x) == floor(x + 0.5).
    static int32 RoundToInt32(double Value) { return static_cast<int32>(std::floor(Value + 0.5)); }
    static int32 RoundToInt(double Value) { return RoundToInt32(Value); }
    static int32 FloorToInt32(double Value) { return static_cast<int32>(std::floor(Value)); }
};

struct FVector
{
    double X = 0.;
    double Y = 0.;
    double Z = 0.;

    FVector() = default;
    FVector(double InX, double InY, double InZ) : X(InX), Y(InY), Z(InZ) {}
};
