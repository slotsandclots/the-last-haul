// Stand-in for the parts of Unreal's Json module that HaulCareer.cpp uses.
// Used ONLY by the rules checks in Tests/. See Tests/README.md.
#pragma once

#include "CoreMinimal.h"

enum class EJson
{
    None,
    Null,
    String,
    Number,
    Boolean,
    Array,
    Object
};

class FJsonObject;

class FJsonValue
{
public:
    virtual ~FJsonValue() = default;

    EJson Type = EJson::None;

    // Stricter than Unreal on purpose: a value only answers as its own kind
    // (a number is never read out of a string, and so on).
    bool TryGetNumber(double& OutNumber) const;
    bool TryGetNumber(int32& OutNumber) const;
    bool TryGetString(FString& OutString) const;
    bool TryGetBool(bool& OutBool) const;
    const TSharedPtr<FJsonObject>& AsObject() const { return ObjectValue; }
    const TArray<TSharedPtr<FJsonValue>>& AsArray() const { return ArrayValue; }

    double NumberValue = 0.;
    FString StringValue;
    bool BoolValue = false;
    TSharedPtr<FJsonObject> ObjectValue;
    TArray<TSharedPtr<FJsonValue>> ArrayValue;
};

class FJsonValueNull : public FJsonValue
{
public:
    FJsonValueNull() { Type = EJson::Null; }
};

class FJsonValueNumber : public FJsonValue
{
public:
    explicit FJsonValueNumber(double InNumber)
    {
        Type = EJson::Number;
        NumberValue = InNumber;
    }
};

class FJsonValueString : public FJsonValue
{
public:
    explicit FJsonValueString(const FString& InString)
    {
        Type = EJson::String;
        StringValue = InString;
    }
};

class FJsonValueBoolean : public FJsonValue
{
public:
    explicit FJsonValueBoolean(bool InBool)
    {
        Type = EJson::Boolean;
        BoolValue = InBool;
    }
};

class FJsonValueArray : public FJsonValue
{
public:
    explicit FJsonValueArray(const TArray<TSharedPtr<FJsonValue>>& InArray)
    {
        Type = EJson::Array;
        ArrayValue = InArray;
    }
};

class FJsonValueObject : public FJsonValue
{
public:
    explicit FJsonValueObject(TSharedPtr<FJsonObject> InObject)
    {
        Type = EJson::Object;
        ObjectValue = MoveTemp(InObject);
    }
};

class FJsonObject
{
public:
    void SetNumberField(const TCHAR* Name, double Number);
    void SetStringField(const TCHAR* Name, const FString& Text);
    void SetBoolField(const TCHAR* Name, bool bValue);
    void SetObjectField(const TCHAR* Name, const TSharedPtr<FJsonObject>& Object);
    void SetArrayField(const TCHAR* Name, const TArray<TSharedPtr<FJsonValue>>& Array);
    void SetField(const TCHAR* Name, const TSharedPtr<FJsonValue>& Value);

    bool HasField(const TCHAR* Name) const { return Find(Name) != nullptr; }
    bool TryGetNumberField(const TCHAR* Name, double& OutNumber) const;
    bool TryGetNumberField(const TCHAR* Name, int32& OutNumber) const;
    bool TryGetStringField(const TCHAR* Name, FString& OutString) const;
    bool TryGetBoolField(const TCHAR* Name, bool& OutBool) const;
    bool TryGetObjectField(const TCHAR* Name, const TSharedPtr<FJsonObject>*& OutObject) const;
    bool TryGetArrayField(const TCHAR* Name, const TArray<TSharedPtr<FJsonValue>>*& OutArray) const;

    // Fields in the order they were added, so written files read top to bottom like the code.
    std::vector<std::pair<std::string, TSharedPtr<FJsonValue>>> Fields;

private:
    const FJsonValue* Find(const TCHAR* Name) const;
};

template <class CharType = TCHAR>
class TJsonReader
{
public:
    FString Text;
};

template <class CharType = TCHAR>
struct TJsonReaderFactory
{
    static TSharedRef<TJsonReader<CharType>> Create(const FString& Text)
    {
        TSharedRef<TJsonReader<CharType>> Reader = MakeShared<TJsonReader<CharType>>();
        Reader->Text = Text;
        return Reader;
    }
};

template <class CharType = TCHAR, class PrintPolicy = void>
class TJsonWriter
{
public:
    FString* Out = nullptr;
};

template <class CharType = TCHAR, class PrintPolicy = void>
struct TJsonWriterFactory
{
    static TSharedRef<TJsonWriter<CharType, PrintPolicy>> Create(FString* Out, int32 Indent = 0)
    {
        (void)Indent;
        TSharedRef<TJsonWriter<CharType, PrintPolicy>> Writer = MakeShared<TJsonWriter<CharType, PrintPolicy>>();
        Writer->Out = Out;
        return Writer;
    }
};

struct FJsonSerializer
{
    // Strict JSON only. Returns false (and leaves OutObject empty) for anything else.
    static bool Deserialize(const TSharedRef<TJsonReader<>>& Reader, TSharedPtr<FJsonObject>& OutObject);
    static bool Serialize(const TSharedRef<FJsonObject>& Object, const TSharedRef<TJsonWriter<>>& Writer, bool bCloseWriter = true);
};
