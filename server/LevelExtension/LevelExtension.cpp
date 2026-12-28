#include <windows.h>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace {

constexpr int OriginalCap = 85;
constexpr int SupportedCap = 99;
constexpr std::size_t ActorPropertySlot = 0x0c / 4;
constexpr std::size_t ExploitSlot = 0x30 / 4;

struct ActorProperties {
    int level;
    int hp;
    int mp;
    int hunger;
    int remaining[25];
};

struct ExploitRow {
    int level;
    int peerage;
    int nextExperience;
    int experienceCeiling;
    char shortTitle[16];
    char title[16];
    int equipmentTier;
    int foodTier;
    int medicineTier;
    int heroLimit;
    int heroExpansionCost;
    int monsterExperienceCeiling;
};

struct ScriptValue {
    int type;
    union { int number; char text[256]; } value;
};

static_assert(sizeof(void*) == 4, "Bundled server is x86");
static_assert(sizeof(ActorProperties) == 116, "Bundled actor property layout");
static_assert(sizeof(ExploitRow) == 72, "Bundled exploit layout");
static_assert(sizeof(ScriptValue) == 260, "Bundled Lua value layout");

using GetObject = void* (__thiscall*)(void*);
using GetExploit = const ExploitRow* (__thiscall*)(void*);
using GetProperties = const ActorProperties* (__thiscall*)(void*, int);
using CallFile = BOOL (__thiscall*)(void*, const char*);
using CallFunction = BOOL (__thiscall*)(void*, const char*, ScriptValue*, int, ScriptValue*, int);

struct CodeChange {
    unsigned rva;
    unsigned valueIndex;
    unsigned size;
    unsigned char expected[10];
};

constexpr CodeChange UpgradeChecks[] = {
    {0x33d58, 2, 5, {0x83, 0xf8, 0x55, 0x7c, 0x05}},
    {0x33ed4, 3, 6, {0x83, 0x7d, 0xe0, 0x55, 0x7e, 0x0c}},
    {0x33eda, 6, 10, {0xc7, 0x85, 0x84, 0xfa, 0xff, 0xff, 0x55, 0, 0, 0}},
};

std::array<ExploitRow, SupportedCap> exploitRows{};
std::array<ActorProperties, SupportedCap - OriginalCap> extendedProperties{};
GetExploit originalExploit = nullptr;
GetProperties originalProperties = nullptr;
const ExploitRow* originalTable = nullptr;
void** configurationMethods = nullptr;
unsigned char* thingImage = nullptr;
bool actorSlotInstalled = false;
bool exploitSlotInstalled = false;
std::size_t installedChecks = 0;
int testUpgradeCost = 0;

void Log(const char* message)
{
    FILE* file = nullptr;
    if (fopen_s(&file, "Log/LevelExtension.txt", "a") != 0) return;
    std::fprintf(file, "%s\n", message);
    std::fclose(file);
}

bool WriteMemory(void* address, const void* data, std::size_t size, bool executable)
{
    DWORD originalProtection = 0;
    if (!VirtualProtect(address, size, executable ? PAGE_EXECUTE_READWRITE : PAGE_READWRITE,
                        &originalProtection)) return false;
    std::memcpy(address, data, size);
    if (executable) FlushInstructionCache(GetCurrentProcess(), address, size);
    DWORD ignored = 0;
    VirtualProtect(address, size, originalProtection, &ignored);
    return true;
}

void** Methods(void* instance)
{
    return *static_cast<void***>(instance);
}

const ActorProperties* __fastcall ExtendedActorProperties(void* config, void*, int level)
{
    if (level > OriginalCap && level <= SupportedCap) {
        return &extendedProperties[level - OriginalCap - 1];
    }
    return originalProperties(config, level);
}

const ExploitRow* __fastcall ExtendedExploit(void* config, void*)
{
    const ExploitRow* latest = originalExploit(config);
    if (latest == originalTable) {
        return exploitRows.data();
    }
    return latest;
}

bool ReadLuaRows(void* lua, const ActorProperties& previous, const ExploitRow& previousExploit)
{
    void** methods = Methods(lua);
    auto load = reinterpret_cast<CallFile>(methods[1]);
    auto call = reinterpret_cast<CallFunction>(methods[2]);
    if (!load(lua, "Scp\\Lua\\LevelExtension.lua")) return false;

    ScriptValue overrideCost{};
    if (!call(lua, "LevelExtension_GetUpgradeCostOverride", nullptr, 0, &overrideCost, 1) ||
        overrideCost.type != 0 || overrideCost.value.number < 0) return false;
    testUpgradeCost = overrideCost.value.number;

    for (int level = OriginalCap + 1; level <= SupportedCap; ++level) {
        ScriptValue input{};
        input.value.number = level;
        ScriptValue output[5]{};
        if (!call(lua, "LevelExtension_GetNativeRow", &input, 1, output, 5)) return false;
        for (const auto& item : output) {
            if (item.type != 0 || item.value.number <= 0) return false;
        }
        int nextExperience = output[0].value.number;
        int experienceCeiling = output[1].value.number;
        if (experienceCeiling < nextExperience || output[2].value.number > 32767 ||
            output[3].value.number > 32767 || output[4].value.number > 32767) return false;

        auto& row = exploitRows[level - 1];
        row = previousExploit;
        row.level = level;
        row.nextExperience = nextExperience;
        row.experienceCeiling = experienceCeiling;
        sprintf_s(row.shortTitle, "Lv.%d", level);
        sprintf_s(row.title, "Lv.%d", level);

        auto& properties = extendedProperties[level - OriginalCap - 1];
        properties = previous;
        properties.level = level;
        properties.hp = output[2].value.number;
        properties.mp = output[3].value.number;
        properties.hunger = output[4].value.number;
    }
    if (testUpgradeCost > 0) {
        for (auto& row : exploitRows) {
            if (row.experienceCeiling < testUpgradeCost) return false;
            row.nextExperience = testUpgradeCost;
        }
    }
    return true;
}

bool PublishLuaCapacity(void* lua)
{
    auto call = reinterpret_cast<CallFunction>(Methods(lua)[2]);
    ScriptValue input[2]{};
    input[0].value.number = SupportedCap;
    input[1].value.number = testUpgradeCost;
    ScriptValue output{};
    return call(lua, "LevelExtension_SetNativeCapacity", input, 2, &output, 1) &&
           output.type == 0 && output.value.number == SupportedCap;
}

bool VerifyUpgradeCost(void* config, void* lua)
{
    if (testUpgradeCost == 0) return true;
    auto getExploit = reinterpret_cast<GetExploit>(Methods(config)[ExploitSlot]);
    const ExploitRow* activeRows = getExploit(config);
    if (!activeRows) return false;
    for (int level = 1; level < SupportedCap; ++level) {
        if (activeRows[level - 1].nextExperience != testUpgradeCost) return false;
    }

    auto call = reinterpret_cast<CallFunction>(Methods(lua)[2]);
    ScriptValue verified{};
    return call(lua, "LevelExtension_VerifyUpgradeCost", nullptr, 0, &verified, 1) &&
           verified.type == 0 && verified.value.number == SupportedCap - 1;
}

void Uninstall()
{
    while (installedChecks > 0) {
        const auto& change = UpgradeChecks[--installedChecks];
        WriteMemory(thingImage + change.rva + change.valueIndex,
                    &change.expected[change.valueIndex], 1, true);
    }
    if (exploitSlotInstalled) {
        WriteMemory(configurationMethods + ExploitSlot, &originalExploit, sizeof(void*), false);
        exploitSlotInstalled = false;
    }
    if (actorSlotInstalled) {
        WriteMemory(configurationMethods + ActorPropertySlot, &originalProperties, sizeof(void*), false);
        actorSlotInstalled = false;
    }
}

bool Install(void* server)
{
    auto* game = reinterpret_cast<unsigned char*>(GetModuleHandleW(nullptr));
    thingImage = reinterpret_cast<unsigned char*>(GetModuleHandleW(L"ThingServer.dll"));
    if (!game || !thingImage || !server) return false;
    for (const auto& change : UpgradeChecks) {
        if (std::memcmp(thingImage + change.rva, change.expected, change.size) != 0) return false;
    }

    void** serverMethods = Methods(server);
    void* config = reinterpret_cast<GetObject>(serverMethods[0x34 / 4])(server);
    void* lua = reinterpret_cast<GetObject>(serverMethods[0x14 / 4])(server);
    if (!config || !lua) return false;
    configurationMethods = Methods(config);
    if (configurationMethods[ActorPropertySlot] != game + 0x7e303 ||
        configurationMethods[ExploitSlot] != game + 0x7e41e) return false;
    originalProperties = reinterpret_cast<GetProperties>(configurationMethods[ActorPropertySlot]);
    originalExploit = reinterpret_cast<GetExploit>(configurationMethods[ExploitSlot]);
    originalTable = originalExploit(config);
    const ActorProperties* baseProperties = originalProperties(config, OriginalCap);
    if (!originalTable || originalTable[OriginalCap - 1].level != OriginalCap ||
        originalTable[OriginalCap - 1].nextExperience <= 0 ||
        !baseProperties || baseProperties->level != OriginalCap) return false;

    std::memcpy(exploitRows.data(), originalTable, sizeof(ExploitRow) * OriginalCap);
    if (!ReadLuaRows(lua, *baseProperties, originalTable[OriginalCap - 1])) return false;

    auto actorReplacement = &ExtendedActorProperties;
    auto exploitReplacement = &ExtendedExploit;
    actorSlotInstalled = WriteMemory(configurationMethods + ActorPropertySlot,
                                     &actorReplacement, sizeof(void*), false);
    exploitSlotInstalled = actorSlotInstalled && WriteMemory(configurationMethods + ExploitSlot,
                                     &exploitReplacement, sizeof(void*), false);
    if (!exploitSlotInstalled) return false;
    const unsigned char limit = SupportedCap;
    for (const auto& change : UpgradeChecks) {
        if (!WriteMemory(thingImage + change.rva + change.valueIndex, &limit, 1, true)) return false;
        ++installedChecks;
    }
    return PublishLuaCapacity(lua) && VerifyUpgradeCost(config, lua);
}

struct LevelPlugin {
    virtual const char* GetName() { return "LevelExtension"; }
    virtual int GetID() { return 19; }
    virtual void Release() { Uninstall(); }
};

LevelPlugin plugin;

} // namespace

extern "C" __declspec(dllexport) BOOL CreatePlugin(void* server, LevelPlugin** out)
{
    if (!out) return FALSE;
    *out = nullptr;
    if (!Install(server)) {
        Uninstall();
        Log("Level extension refused to start: binary layout or Lua data did not validate.");
        return FALSE;
    }
    *out = &plugin;
    Log("Level extension ready: Lua rows 86 through 99; original game modules retained.");
    if (testUpgradeCost == 1) Log("Verified: native and Lua queries return 1 merit for every upgrade from level 1 through 98.");
    return TRUE;
}
