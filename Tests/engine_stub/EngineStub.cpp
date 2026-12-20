// Implementation of the small Unreal stand-in used by the rules checks.
// Used ONLY by Tests/. See Tests/README.md.
#include "StubFiles.h"
#include "StubJson.h"

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <system_error>

// ---------------------------------------------------------------------------
// JSON values and objects
// ---------------------------------------------------------------------------

bool FJsonValue::TryGetNumber(double& OutNumber) const
{
    if (Type != EJson::Number)
    {
        return false;
    }
    OutNumber = NumberValue;
    return true;
}

bool FJsonValue::TryGetNumber(int32& OutNumber) const
{
    double Number = 0.;
    // The range test is also false for NaN, so a non-number never becomes an integer.
    if (!TryGetNumber(Number) || !(Number >= -2147483648.0 && Number <= 2147483647.0))
    {
        return false;
    }
    OutNumber = static_cast<int32>(std::round(Number));
    return true;
}

bool FJsonValue::TryGetString(FString& OutString) const
{
    if (Type != EJson::String)
    {
        return false;
    }
    OutString = StringValue;
    return true;
}

bool FJsonValue::TryGetBool(bool& OutBool) const
{
    if (Type != EJson::Boolean)
    {
        return false;
    }
    OutBool = BoolValue;
    return true;
}

const FJsonValue* FJsonObject::Find(const TCHAR* Name) const
{
    const std::string Key = Name ? Name : "";
    for (const auto& Field : Fields)
    {
        if (Field.first == Key)
        {
            return Field.second.Get();
        }
    }
    return nullptr;
}

void FJsonObject::SetField(const TCHAR* Name, const TSharedPtr<FJsonValue>& Value)
{
    const std::string Key = Name ? Name : "";
    for (auto& Field : Fields)
    {
        if (Field.first == Key)
        {
            Field.second = Value;
            return;
        }
    }
    Fields.emplace_back(Key, Value);
}

void FJsonObject::SetNumberField(const TCHAR* Name, double Number)
{
    SetField(Name, MakeShared<FJsonValueNumber>(Number));
}

void FJsonObject::SetStringField(const TCHAR* Name, const FString& Text)
{
    SetField(Name, MakeShared<FJsonValueString>(Text));
}

void FJsonObject::SetBoolField(const TCHAR* Name, bool bValue)
{
    SetField(Name, MakeShared<FJsonValueBoolean>(bValue));
}

void FJsonObject::SetObjectField(const TCHAR* Name, const TSharedPtr<FJsonObject>& Object)
{
    if (Object.IsValid())
    {
        SetField(Name, MakeShared<FJsonValueObject>(Object));
    }
    else
    {
        SetField(Name, MakeShared<FJsonValueNull>());
    }
}

void FJsonObject::SetArrayField(const TCHAR* Name, const TArray<TSharedPtr<FJsonValue>>& Array)
{
    SetField(Name, MakeShared<FJsonValueArray>(Array));
}

bool FJsonObject::TryGetNumberField(const TCHAR* Name, double& OutNumber) const
{
    const FJsonValue* Value = Find(Name);
    return Value && Value->TryGetNumber(OutNumber);
}

bool FJsonObject::TryGetNumberField(const TCHAR* Name, int32& OutNumber) const
{
    const FJsonValue* Value = Find(Name);
    return Value && Value->TryGetNumber(OutNumber);
}

bool FJsonObject::TryGetStringField(const TCHAR* Name, FString& OutString) const
{
    const FJsonValue* Value = Find(Name);
    return Value && Value->TryGetString(OutString);
}

bool FJsonObject::TryGetBoolField(const TCHAR* Name, bool& OutBool) const
{
    const FJsonValue* Value = Find(Name);
    return Value && Value->TryGetBool(OutBool);
}

bool FJsonObject::TryGetObjectField(const TCHAR* Name, const TSharedPtr<FJsonObject>*& OutObject) const
{
    const FJsonValue* Value = Find(Name);
    if (!Value || Value->Type != EJson::Object || !Value->ObjectValue.IsValid())
    {
        return false;
    }
    OutObject = &Value->ObjectValue;
    return true;
}

bool FJsonObject::TryGetArrayField(const TCHAR* Name, const TArray<TSharedPtr<FJsonValue>>*& OutArray) const
{
    const FJsonValue* Value = Find(Name);
    if (!Value || Value->Type != EJson::Array)
    {
        return false;
    }
    OutArray = &Value->ArrayValue;
    return true;
}

// ---------------------------------------------------------------------------
// JSON reading (strict)
// ---------------------------------------------------------------------------

namespace
{
constexpr int MaxJsonDepth = 64;

class FParser
{
public:
    explicit FParser(const std::string& InText) : Text(InText) {}

    bool ParseDocument(TSharedPtr<FJsonObject>& OutObject)
    {
        SkipSpace();
        if (Peek() != '{')
        {
            return false;
        }
        TSharedPtr<FJsonObject> Root;
        if (!ParseObject(Root, 0))
        {
            return false;
        }
        SkipSpace();
        if (Pos != Text.size())
        {
            return false;
        }
        OutObject = Root;
        return true;
    }

private:
    char Peek() const { return Pos < Text.size() ? Text[Pos] : '\0'; }

    void SkipSpace()
    {
        while (Pos < Text.size() && (Text[Pos] == ' ' || Text[Pos] == '\t' || Text[Pos] == '\n' || Text[Pos] == '\r'))
        {
            ++Pos;
        }
    }

    bool Literal(const char* Word)
    {
        const size_t Length = std::strlen(Word);
        if (Text.compare(Pos, Length, Word) != 0)
        {
            return false;
        }
        Pos += Length;
        return true;
    }

    static void AppendUtf8(std::string& Out, unsigned Code)
    {
        if (Code < 0x80)
        {
            Out += static_cast<char>(Code);
        }
        else if (Code < 0x800)
        {
            Out += static_cast<char>(0xC0 | (Code >> 6));
            Out += static_cast<char>(0x80 | (Code & 0x3F));
        }
        else if (Code < 0x10000)
        {
            Out += static_cast<char>(0xE0 | (Code >> 12));
            Out += static_cast<char>(0x80 | ((Code >> 6) & 0x3F));
            Out += static_cast<char>(0x80 | (Code & 0x3F));
        }
        else
        {
            Out += static_cast<char>(0xF0 | (Code >> 18));
            Out += static_cast<char>(0x80 | ((Code >> 12) & 0x3F));
            Out += static_cast<char>(0x80 | ((Code >> 6) & 0x3F));
            Out += static_cast<char>(0x80 | (Code & 0x3F));
        }
    }

    bool ParseHex4(unsigned& OutCode)
    {
        if (Pos + 4 > Text.size())
        {
            return false;
        }
        unsigned Code = 0;
        for (int i = 0; i < 4; ++i)
        {
            const char C = Text[Pos++];
            Code <<= 4;
            if (C >= '0' && C <= '9')
            {
                Code |= static_cast<unsigned>(C - '0');
            }
            else if (C >= 'a' && C <= 'f')
            {
                Code |= static_cast<unsigned>(C - 'a' + 10);
            }
            else if (C >= 'A' && C <= 'F')
            {
                Code |= static_cast<unsigned>(C - 'A' + 10);
            }
            else
            {
                return false;
            }
        }
        OutCode = Code;
        return true;
    }

    bool ParseString(std::string& Out)
    {
        if (Peek() != '"')
        {
            return false;
        }
        ++Pos;
        while (Pos < Text.size())
        {
            const char C = Text[Pos++];
            if (C == '"')
            {
                return true;
            }
            if (static_cast<unsigned char>(C) < 0x20)
            {
                return false;
            }
            if (C != '\\')
            {
                Out += C;
                continue;
            }
            if (Pos >= Text.size())
            {
                return false;
            }
            const char Escape = Text[Pos++];
            switch (Escape)
            {
            case '"': Out += '"'; break;
            case '\\': Out += '\\'; break;
            case '/': Out += '/'; break;
            case 'b': Out += '\b'; break;
            case 'f': Out += '\f'; break;
            case 'n': Out += '\n'; break;
            case 'r': Out += '\r'; break;
            case 't': Out += '\t'; break;
            case 'u':
            {
                unsigned Code = 0;
                if (!ParseHex4(Code))
                {
                    return false;
                }
                if (Code >= 0xD800 && Code <= 0xDBFF)
                {
                    unsigned Low = 0;
                    if (Pos + 2 > Text.size() || Text[Pos] != '\\' || Text[Pos + 1] != 'u')
                    {
                        return false;
                    }
                    Pos += 2;
                    if (!ParseHex4(Low) || Low < 0xDC00 || Low > 0xDFFF)
                    {
                        return false;
                    }
                    Code = 0x10000 + ((Code - 0xD800) << 10) + (Low - 0xDC00);
                }
                else if (Code >= 0xDC00 && Code <= 0xDFFF)
                {
                    return false;
                }
                AppendUtf8(Out, Code);
                break;
            }
            default:
                return false;
            }
        }
        return false;
    }

    bool ParseNumber(double& Out)
    {
        const size_t Start = Pos;
        if (Peek() == '-')
        {
            ++Pos;
        }
        if (Peek() == '0')
        {
            ++Pos;
        }
        else if (Peek() >= '1' && Peek() <= '9')
        {
            while (Peek() >= '0' && Peek() <= '9')
            {
                ++Pos;
            }
        }
        else
        {
            return false;
        }
        if (Peek() == '.')
        {
            ++Pos;
            if (!(Peek() >= '0' && Peek() <= '9'))
            {
                return false;
            }
            while (Peek() >= '0' && Peek() <= '9')
            {
                ++Pos;
            }
        }
        if (Peek() == 'e' || Peek() == 'E')
        {
            ++Pos;
            if (Peek() == '+' || Peek() == '-')
            {
                ++Pos;
            }
            if (!(Peek() >= '0' && Peek() <= '9'))
            {
                return false;
            }
            while (Peek() >= '0' && Peek() <= '9')
            {
                ++Pos;
            }
        }
        // A number too large for a double (such as 1e999) becomes infinity here,
        // which is what lets the career code's "is this finite?" guards be checked.
        Out = std::strtod(Text.substr(Start, Pos - Start).c_str(), nullptr);
        return true;
    }

    bool ParseValue(TSharedPtr<FJsonValue>& Out, int Depth)
    {
        SkipSpace();
        const char C = Peek();
        if (C == '{')
        {
            TSharedPtr<FJsonObject> Object;
            if (!ParseObject(Object, Depth))
            {
                return false;
            }
            Out = MakeShared<FJsonValueObject>(Object);
            return true;
        }
        if (C == '[')
        {
            if (Depth >= MaxJsonDepth)
            {
                return false;
            }
            ++Pos;
            TArray<TSharedPtr<FJsonValue>> Items;
            SkipSpace();
            if (Peek() == ']')
            {
                ++Pos;
            }
            else
            {
                for (;;)
                {
                    TSharedPtr<FJsonValue> Item;
                    if (!ParseValue(Item, Depth + 1))
                    {
                        return false;
                    }
                    Items.Add(Item);
                    SkipSpace();
                    if (Peek() == ',')
                    {
                        ++Pos;
                        continue;
                    }
                    if (Peek() == ']')
                    {
                        ++Pos;
                        break;
                    }
                    return false;
                }
            }
            Out = MakeShared<FJsonValueArray>(Items);
            return true;
        }
        if (C == '"')
        {
            std::string Text8;
            if (!ParseString(Text8))
            {
                return false;
            }
            Out = MakeShared<FJsonValueString>(FString(Text8));
            return true;
        }
        if (C == 't')
        {
            if (!Literal("true"))
            {
                return false;
            }
            Out = MakeShared<FJsonValueBoolean>(true);
            return true;
        }
        if (C == 'f')
        {
            if (!Literal("false"))
            {
                return false;
            }
            Out = MakeShared<FJsonValueBoolean>(false);
            return true;
        }
        if (C == 'n')
        {
            if (!Literal("null"))
            {
                return false;
            }
            Out = MakeShared<FJsonValueNull>();
            return true;
        }
        double Number = 0.;
        if (!ParseNumber(Number))
        {
            return false;
        }
        Out = MakeShared<FJsonValueNumber>(Number);
        return true;
    }

    bool ParseObject(TSharedPtr<FJsonObject>& Out, int Depth)
    {
        if (Depth >= MaxJsonDepth || Peek() != '{')
        {
            return false;
        }
        ++Pos;
        TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
        SkipSpace();
        if (Peek() == '}')
        {
            ++Pos;
            Out = Object;
            return true;
        }
        for (;;)
        {
            SkipSpace();
            std::string Key;
            if (!ParseString(Key))
            {
                return false;
            }
            SkipSpace();
            if (Peek() != ':')
            {
                return false;
            }
            ++Pos;
            TSharedPtr<FJsonValue> Value;
            if (!ParseValue(Value, Depth + 1))
            {
                return false;
            }
            Object->SetField(Key.c_str(), Value);
            SkipSpace();
            if (Peek() == ',')
            {
                ++Pos;
                continue;
            }
            if (Peek() == '}')
            {
                ++Pos;
                break;
            }
            return false;
        }
        Out = Object;
        return true;
    }

    const std::string& Text;
    size_t Pos = 0;
};

// ---------------------------------------------------------------------------
// JSON writing
// ---------------------------------------------------------------------------

void WriteString(std::string& Out, const std::string& Text)
{
    Out += '"';
    for (const char C : Text)
    {
        switch (C)
        {
        case '"': Out += "\\\""; break;
        case '\\': Out += "\\\\"; break;
        case '\n': Out += "\\n"; break;
        case '\r': Out += "\\r"; break;
        case '\t': Out += "\\t"; break;
        case '\b': Out += "\\b"; break;
        case '\f': Out += "\\f"; break;
        default:
            if (static_cast<unsigned char>(C) < 0x20)
            {
                char Buffer[8];
                std::snprintf(Buffer, sizeof(Buffer), "\\u%04x", static_cast<unsigned>(static_cast<unsigned char>(C)));
                Out += Buffer;
            }
            else
            {
                Out += C;
            }
        }
    }
    Out += '"';
}

void WriteObject(std::string& Out, const FJsonObject& Object, int Indent);

void WriteValue(std::string& Out, const FJsonValue& Value, int Indent)
{
    switch (Value.Type)
    {
    case EJson::Number:
    {
        // 17 significant digits is enough to read every double back exactly.
        // A NaN or infinity prints as "nan"/"inf", which is not JSON: reading the
        // file back then fails, and SaveAtomic refuses to keep it.
        char Buffer[64];
        std::snprintf(Buffer, sizeof(Buffer), "%.17g", Value.NumberValue);
        Out += Buffer;
        break;
    }
    case EJson::String:
        WriteString(Out, Value.StringValue.Std());
        break;
    case EJson::Boolean:
        Out += Value.BoolValue ? "true" : "false";
        break;
    case EJson::Array:
    {
        if (Value.ArrayValue.Num() == 0)
        {
            Out += "[]";
            break;
        }
        Out += "[\n";
        bool bFirst = true;
        for (const TSharedPtr<FJsonValue>& Item : Value.ArrayValue)
        {
            if (!bFirst)
            {
                Out += ",\n";
            }
            bFirst = false;
            Out.append(static_cast<size_t>(Indent + 1), '\t');
            if (Item.IsValid())
            {
                WriteValue(Out, *Item, Indent + 1);
            }
            else
            {
                Out += "null";
            }
        }
        Out += '\n';
        Out.append(static_cast<size_t>(Indent), '\t');
        Out += ']';
        break;
    }
    case EJson::Object:
        if (Value.ObjectValue.IsValid())
        {
            WriteObject(Out, *Value.ObjectValue, Indent);
        }
        else
        {
            Out += "null";
        }
        break;
    case EJson::Null:
    case EJson::None:
    default:
        Out += "null";
        break;
    }
}

void WriteObject(std::string& Out, const FJsonObject& Object, int Indent)
{
    if (Object.Fields.empty())
    {
        Out += "{}";
        return;
    }
    Out += "{\n";
    bool bFirst = true;
    for (const auto& Field : Object.Fields)
    {
        if (!bFirst)
        {
            Out += ",\n";
        }
        bFirst = false;
        Out.append(static_cast<size_t>(Indent + 1), '\t');
        WriteString(Out, Field.first);
        Out += ": ";
        if (Field.second.IsValid())
        {
            WriteValue(Out, *Field.second, Indent + 1);
        }
        else
        {
            Out += "null";
        }
    }
    Out += '\n';
    Out.append(static_cast<size_t>(Indent), '\t');
    Out += '}';
}
}

bool FJsonSerializer::Deserialize(const TSharedRef<TJsonReader<>>& Reader, TSharedPtr<FJsonObject>& OutObject)
{
    FParser Parser(Reader->Text.Std());
    TSharedPtr<FJsonObject> Parsed;
    if (!Parser.ParseDocument(Parsed))
    {
        OutObject = nullptr;
        return false;
    }
    OutObject = Parsed;
    return true;
}

bool FJsonSerializer::Serialize(const TSharedRef<FJsonObject>& Object, const TSharedRef<TJsonWriter<>>& Writer, bool bCloseWriter)
{
    (void)bCloseWriter;
    if (!Writer->Out)
    {
        return false;
    }
    std::string Out;
    WriteObject(Out, *Object, 0);
    *Writer->Out = FString(Out);
    return true;
}

// ---------------------------------------------------------------------------
// Files
// ---------------------------------------------------------------------------

namespace
{
bool TakeFault(int& Counter)
{
    if (Counter > 0)
    {
        --Counter;
        return true;
    }
    return false;
}
}

HaulStub::FFileFaults& HaulStub::FileFaults()
{
    static FFileFaults Faults;
    return Faults;
}

bool IPlatformFile::FileExists(const TCHAR* Path)
{
    std::error_code Error;
    return Path && *Path && std::filesystem::is_regular_file(Path, Error);
}

FPlatformFileManager& FPlatformFileManager::Get()
{
    static FPlatformFileManager Manager;
    return Manager;
}

IPlatformFile& FPlatformFileManager::GetPlatformFile()
{
    static IPlatformFile File;
    return File;
}

IFileManager& IFileManager::Get()
{
    static IFileManager Manager;
    return Manager;
}

bool IFileManager::MakeDirectory(const TCHAR* Path, bool bTree)
{
    if (!Path || !*Path)
    {
        return false;
    }
    std::error_code Error;
    if (bTree)
    {
        std::filesystem::create_directories(Path, Error);
    }
    else
    {
        std::filesystem::create_directory(Path, Error);
    }
    return std::filesystem::is_directory(Path, Error);
}

bool IFileManager::Delete(const TCHAR* Path, bool bRequireExists, bool bEvenReadOnly, bool bQuiet)
{
    (void)bEvenReadOnly;
    (void)bQuiet;
    if (!Path || !*Path)
    {
        return false;
    }
    std::error_code Error;
    const bool bRemoved = std::filesystem::remove(Path, Error);
    if (Error)
    {
        return false;
    }
    return bRemoved || !bRequireExists;
}

uint32 IFileManager::Copy(const TCHAR* Dest, const TCHAR* Src, bool bReplace, bool bEvenIfReadOnly)
{
    (void)bEvenIfReadOnly;
    if (!Dest || !Src)
    {
        return COPY_Fail;
    }
    if (TakeFault(HaulStub::FileFaults().FailCopies))
    {
        // Assume the worst about a copy that fails part-way: the destination is left
        // holding a useless stub of a file, not its old contents.
        std::ofstream Partial(Dest, std::ios::binary | std::ios::trunc);
        Partial << "{";
        return COPY_Fail;
    }
    std::error_code Error;
    const auto Options = bReplace ? std::filesystem::copy_options::overwrite_existing : std::filesystem::copy_options::none;
    return std::filesystem::copy_file(Src, Dest, Options, Error) && !Error ? COPY_OK : COPY_Fail;
}

bool IFileManager::Move(const TCHAR* Dest, const TCHAR* Src, bool bReplace, bool bEvenIfReadOnly)
{
    (void)bReplace;
    (void)bEvenIfReadOnly;
    if (!Dest || !Src)
    {
        return false;
    }
    std::error_code Error;
    // As far as we know, Unreal's file manager does not swap files in one step: it
    // deletes the destination first and then moves the source into place. So a move
    // that fails leaves NO file at the destination. The stand-in copies that, because
    // it is the harsher case for a save system.
    std::filesystem::remove(Dest, Error);
    if (TakeFault(HaulStub::FileFaults().FailMoves))
    {
        return false;
    }
    if (!std::filesystem::is_regular_file(Src, Error))
    {
        return false;
    }
    std::filesystem::rename(Src, Dest, Error);
    return !Error;
}

bool FFileHelper::LoadFileToString(FString& OutText, const TCHAR* Path)
{
    if (!Path || !*Path)
    {
        return false;
    }
    std::ifstream In(Path, std::ios::binary);
    if (!In)
    {
        return false;
    }
    std::ostringstream Buffer;
    Buffer << In.rdbuf();
    if (In.bad())
    {
        return false;
    }
    std::string Text = Buffer.str();
    // Skip a UTF-8 byte-order mark if the file starts with one.
    if (Text.size() >= 3 && static_cast<unsigned char>(Text[0]) == 0xEF && static_cast<unsigned char>(Text[1]) == 0xBB && static_cast<unsigned char>(Text[2]) == 0xBF)
    {
        Text.erase(0, 3);
    }
    OutText = FString(Text);
    return true;
}

bool FFileHelper::SaveStringToFile(const FString& Text, const TCHAR* Path, EEncodingOptions Encoding)
{
    (void)Encoding;
    if (!Path || !*Path)
    {
        return false;
    }
    if (TakeFault(HaulStub::FileFaults().FailWrites))
    {
        // Assume the worst: the write gave up part-way and left a useless stub of a file.
        std::ofstream Partial(Path, std::ios::binary | std::ios::trunc);
        Partial << "{";
        return false;
    }
    std::ofstream Out(Path, std::ios::binary | std::ios::trunc);
    if (!Out)
    {
        return false;
    }
    Out << Text.Std();
    Out.flush();
    return Out.good();
}

FString FPaths::GetPath(const FString& Path)
{
    const std::string& Text = Path.Std();
    const size_t Slash = Text.find_last_of("/\\");
    if (Slash == std::string::npos)
    {
        return FString();
    }
    return FString(Text.substr(0, Slash));
}
