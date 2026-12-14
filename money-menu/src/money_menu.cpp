// Money Menu for GTA VI Story Mode via ViceHook.
// Standalone .asi; no original game files are edited.
//
// The wallet/BuckMe access below is deliberately build-locked and signature-checked.
// It follows the publicly documented Kerosene wallet research for Xbox Series build
// 1.0.2.1; these are private game internals, not a general ViceHook money API.

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <string>
#include <type_traits>

#include "natives.h" // ViceHook SDK; provides PLAYER::PLAYER_PED_ID().

namespace {

// -----------------------------------------------------------------------------
// UI and actions
// -----------------------------------------------------------------------------

struct OpenKeyChoice {
    const wchar_t* name;
    DWORD virtualKey;
    const char* label;
};

constexpr OpenKeyChoice kOpenKeyChoices[] = {
    {L"F1", VK_F1, "F1"}, {L"F2", VK_F2, "F2"}, {L"F3", VK_F3, "F3"},
    {L"F4", VK_F4, "F4"}, {L"F5", VK_F5, "F5"}, {L"F6", VK_F6, "F6"},
    {L"F7", VK_F7, "F7"}, {L"F8", VK_F8, "F8"}, {L"F9", VK_F9, "F9"},
    {L"F10", VK_F10, "F10"}, {L"F11", VK_F11, "F11"}, {L"F12", VK_F12, "F12"},
    {L"INSERT", VK_INSERT, "INSERT"}, {L"HOME", VK_HOME, "HOME"},
    {L"END", VK_END, "END"}, {L"PAGE UP", VK_PRIOR, "PAGE UP"},
    {L"PAGE DOWN", VK_NEXT, "PAGE DOWN"}
};

DWORD g_openKey = VK_F1;
std::string g_openKeyName = "F1";
HMODULE g_pluginModule = nullptr;
constexpr DWORD kPadA = 0x580;
constexpr DWORD kPadB = 0x581;
constexpr DWORD kPadDpadUp = 0x588;
constexpr DWORD kPadDpadDown = 0x589;
constexpr DWORD kPadDpadLeft = 0x58A;
constexpr DWORD kPadDpadRight = 0x58B;

constexpr std::uint32_t kEventUp = 1u << 0;
constexpr std::uint32_t kEventDown = 1u << 1;
constexpr std::uint32_t kEventSelect = 1u << 2;
constexpr std::uint32_t kEventClose = 1u << 3;
constexpr std::uint32_t kEventPreviousTab = 1u << 4;
constexpr std::uint32_t kEventNextTab = 1u << 5;

struct MenuAction {
    bool bank;
    std::int64_t amount;
};

const MenuAction kActions[] = {
    // Pocket cash: presets stay within the documented $20,000 cap.
    {false, 250}, {false, 500}, {false, 1000}, {false, 2500},
    {false, 5000}, {false, 10000}, {false, 15000}, {false, 20000},
    // BuckMe bank: quick small, medium, large and maximum additions.
    {true, 1000}, {true, 2500}, {true, 5000}, {true, 10000}, {true, 25000},
    {true, 50000}, {true, 75000}, {true, 100000}, {true, 250000},
    {true, 500000}, {true, 750000}, {true, 1000000}, {true, 2500000},
    {true, 5000000}, {true, 10000000}, {true, 25000000}, {true, 50000000},
    {true, 100000000}, {true, 250000000}, {true, 500000000}, {true, 999999999}
};

constexpr int kWalletPresetCount = 8;
constexpr int kActionCount = static_cast<int>(sizeof(kActions) / sizeof(kActions[0]));
constexpr int kBankPresetCount = kActionCount - kWalletPresetCount;
constexpr int kVisibleRows = 8;
static_assert(kWalletPresetCount == 8, "Wallet base preset count changed");
static_assert(kBankPresetCount == 21, "BuckMe base preset count changed");

std::atomic<bool> g_menuOpen{false};
std::atomic<std::uint32_t> g_events{0};
std::atomic<bool> g_keyboardRegistered{false};
int g_selection = 0;
int g_activeTab = 0; // 0 = wallet, 1 = BuckMe bank
std::int64_t g_customWalletAmount = 7500;
std::int64_t g_customBankAmount = 2000000;

std::string g_walletText = "N/A";
std::string g_bankText = "N/A";
std::string g_statusText = "Waiting for Story Mode...";
std::uint64_t g_nextBalanceRefresh = 0;

int activePresetCount() {
    return g_activeTab == 0 ? kWalletPresetCount + 1 : kBankPresetCount + 1;
}

MenuAction presetAt(int index) {
    if (g_activeTab == 0) {
        if (index == kWalletPresetCount) return {false, g_customWalletAmount};
        return kActions[index];
    }
    if (index == kBankPresetCount) return {true, g_customBankAmount};
    return kActions[kWalletPresetCount + index];
}

MenuAction selectedAction() {
    return presetAt(g_selection);
}

// -----------------------------------------------------------------------------
// Build-specific wallet access
// -----------------------------------------------------------------------------

constexpr std::uint32_t kGameTimestamp = 1794606036u; // Xbox Series 1.0.2.1
constexpr std::uint32_t kImageSize = 0x0B06D000u;

constexpr std::uint64_t kInfoRva = 0x0AB56E38;
constexpr std::uint64_t kPedHandleOffset = 0x9C;
constexpr std::uint64_t kEntityFromHandleRva = 0x050AB0D0;

constexpr std::uint64_t kBankRva = 0x00B7C910;
constexpr std::uint64_t kStashRva = 0x00B7C990;
constexpr std::uint64_t kCashRva = 0x00B7C9E0;
constexpr std::uint64_t kTotalRva = 0x00B7CA30;
constexpr std::uint64_t kHudRva = 0x00B7CA60;

constexpr std::uint64_t kReadyRva = 0x00129270;
constexpr std::uint64_t kCurrencyDefRva = 0x03338D40;
constexpr std::uint64_t kForEachRva = 0x02EB7360;
constexpr std::uint64_t kItemLookupRva = 0x02EB6CA0;
constexpr std::uint64_t kCopy16Rva = 0x008D04C0;
constexpr std::uint64_t kNoopRva = 0x00004380;

constexpr std::uint64_t kPedEntityRva = 0x0526E340;
constexpr std::uint64_t kInventoryCashRva = 0x00B7CA10;
constexpr std::uint64_t kPayRva = 0x011FC930;
constexpr std::uint64_t kNoTransactionRva = 0x0AB3CD80;
constexpr std::uint64_t kInventoryQueryOffset = 0x198;

constexpr std::uint32_t kMoneyItemHash = 0x7C407083u;
constexpr std::uint32_t kBankBucketHash = 0x545AA73Au;
constexpr std::uint32_t kPayReason = 0xBC9403C8u;

constexpr std::int64_t kWalletCap = 20000;
constexpr std::int64_t kBuckMeCap = 999999999;
constexpr std::int64_t kMaxPlausibleItemQuantity = 1000000000000LL;
constexpr std::int64_t kMaxPlausibleCash = 2000000000LL;

struct Signature {
    std::uint32_t rva;
    std::uint8_t bytes[12];
};

// Function prologues checked against the source's recorded 1.0.2.1 build.
constexpr Signature kHudSignature = {
    static_cast<std::uint32_t>(kHudRva),
    {0x48, 0x83, 0xEC, 0x48, 0x48, 0x8D, 0x44, 0x24, 0x40, 0x4C, 0x8D, 0x5C}
};

constexpr Signature kCoreSignatures[] = {
    {static_cast<std::uint32_t>(kBankRva), {0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x05, 0x1D, 0xA5, 0xFD, 0x09, 0x48}},
    {static_cast<std::uint32_t>(kStashRva), {0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x05, 0x9D, 0xA4, 0xFD, 0x09, 0x48}},
    {static_cast<std::uint32_t>(kCashRva), {0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x05, 0x4D, 0xA4, 0xFD, 0x09, 0x48}},
    {static_cast<std::uint32_t>(kTotalRva), {0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x05, 0xFD, 0xA3, 0xFD, 0x09, 0x48}},
    {static_cast<std::uint32_t>(kReadyRva), {0x48, 0x89, 0xD0, 0x48, 0x85, 0xD2, 0x74, 0x0A, 0x89, 0xCA, 0x48, 0x89}},
    {static_cast<std::uint32_t>(kCurrencyDefRva), {0x56, 0x48, 0x8B, 0x05, 0x58, 0xE8, 0x87, 0x07, 0x48, 0x85, 0xC0, 0x74}},
    {static_cast<std::uint32_t>(kForEachRva), {0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x81, 0xEC, 0xF8, 0x00, 0x00, 0x00}},
    {static_cast<std::uint32_t>(kItemLookupRva), {0x56, 0x57, 0x66, 0x85, 0xD2, 0x74, 0x6D, 0x0F, 0xB7, 0xD2, 0xC1, 0xE2}},
    {static_cast<std::uint32_t>(kCopy16Rva), {0x48, 0x85, 0xC9, 0x74, 0x08, 0xC5, 0xF8, 0x10, 0x02, 0xC5, 0xF8, 0x11}},
    {static_cast<std::uint32_t>(kNoopRva), {0xC3, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC}},
    {static_cast<std::uint32_t>(kEntityFromHandleRva), {0x48, 0x83, 0xEC, 0x28, 0xE8, 0x17, 0x00, 0x00, 0x00, 0x48, 0x85, 0xC0}}
};

constexpr Signature kPaySignatures[] = {
    {static_cast<std::uint32_t>(kPedEntityRva), {0x56, 0x48, 0x83, 0xEC, 0x20, 0xE8, 0x86, 0x8F, 0x1C, 0xFB, 0x48, 0x85}},
    {static_cast<std::uint32_t>(kInventoryCashRva), {0x48, 0x85, 0xC9, 0x74, 0x10, 0xBA, 0x83, 0x70, 0x40, 0x7C, 0x41, 0xB8}},
    {static_cast<std::uint32_t>(kPayRva), {0x4D, 0x85, 0xC9, 0x0F, 0x8F, 0xA7, 0x7E, 0xCC, 0x01, 0x8B, 0x05, 0x41}}
};

std::uintptr_t g_gameBase = 0;
int g_coreState = 0; // 0 not checked, 1 supported, -1 unsupported
int g_payState = 0;  // 0 not checked, 1 supported, -1 unsupported
bool g_hudSupported = false; // optional refresh only; money functions do not depend on this callback
std::string g_coreWhy;
std::string g_payWhy;
bool g_faulted = false;

struct Scan;
using ItemLookupFn = std::uint64_t(__fastcall*)(std::uint64_t items, std::uint16_t count,
                                                std::uint32_t type, std::uint32_t variant);
using BalanceFn = std::int64_t(__fastcall*)();
using ReadyFn = std::uint32_t(__fastcall*)(std::uint32_t id, std::uint64_t storage);
using CurrencyDefFn = void*(__fastcall*)(std::uint32_t hash);
using ForEachFn = void(__fastcall*)(std::uint64_t owner, void* definition, void* callback);
using HudFn = void(__fastcall*)(std::int64_t total, std::int64_t cash,
                                std::int64_t stash, std::int64_t bank);
using EntityFromHandleFn = std::uint64_t(__fastcall*)(std::uint32_t handle);
using PedEntityFn = std::uint64_t(__fastcall*)(const Ped* ref);
using InventoryCashFn = std::int64_t(__fastcall*)(std::uint64_t inventory);
using PayFn = void(__fastcall*)(std::uint64_t query, std::uint32_t* transaction,
                               std::uint32_t item, std::int64_t amount,
                               std::uint32_t reason, const std::uint8_t* flags);

struct Scan {
    ItemLookupFn lookup;
    std::uint32_t count;
    bool overflow;
    std::uint64_t items[8];
};

struct alignas(16) GameCallback {
    void* payload[10];
    void* invoke;
    void* copy;
    void* destroy;
};
static_assert(offsetof(GameCallback, invoke) == 0x50, "game callback layout changed");
static_assert(offsetof(GameCallback, destroy) == 0x60, "game callback layout changed");

struct Purse {
    std::uint64_t inventory;
    std::uint64_t storage;
    std::uint64_t query;
    std::uint32_t id;
};

bool pageReadable(std::uintptr_t address, std::size_t bytes) {
    if (bytes == 0) return true;
    if (address < 0x10000 || address + bytes < address) return false;
    const std::uintptr_t end = address + bytes;
    for (std::uintptr_t page = address & ~static_cast<std::uintptr_t>(0xFFF); page < end; page += 0x1000) {
        MEMORY_BASIC_INFORMATION info{};
        if (!VirtualQuery(reinterpret_cast<const void*>(page), &info, sizeof(info))) return false;
        if (info.State != MEM_COMMIT || (info.Protect & (PAGE_GUARD | PAGE_NOACCESS))) return false;
        const DWORD protection = info.Protect & 0xFF;
        const bool readable = protection == PAGE_READONLY || protection == PAGE_READWRITE ||
                              protection == PAGE_WRITECOPY || protection == PAGE_EXECUTE_READ ||
                              protection == PAGE_EXECUTE_READWRITE || protection == PAGE_EXECUTE_WRITECOPY;
        if (!readable) return false;
    }
    return true;
}

bool pageWritable(std::uintptr_t address, std::size_t bytes) {
    if (bytes == 0) return true;
    if (address < 0x10000 || address + bytes < address) return false;
    const std::uintptr_t end = address + bytes;
    for (std::uintptr_t page = address & ~static_cast<std::uintptr_t>(0xFFF); page < end; page += 0x1000) {
        MEMORY_BASIC_INFORMATION info{};
        if (!VirtualQuery(reinterpret_cast<const void*>(page), &info, sizeof(info))) return false;
        if (info.State != MEM_COMMIT || (info.Protect & (PAGE_GUARD | PAGE_NOACCESS))) return false;
        const DWORD protection = info.Protect & 0xFF;
        const bool writable = protection == PAGE_READWRITE || protection == PAGE_WRITECOPY ||
                              protection == PAGE_EXECUTE_READWRITE || protection == PAGE_EXECUTE_WRITECOPY;
        if (!writable) return false;
    }
    return true;
}

// Kept separate so MSVC's SEH does not cross C++ objects with destructors.
bool guardedCopy(void* destination, const void* source, std::size_t bytes) {
    __try {
        std::memcpy(destination, source, bytes);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

template <typename T>
bool peek(std::uintptr_t address, T* out) {
    static_assert(std::is_trivially_copyable<T>::value, "peek requires a trivial type");
    return out && pageReadable(address, sizeof(T)) && guardedCopy(out, reinterpret_cast<const void*>(address), sizeof(T));
}

bool guardedWrite64(std::uintptr_t address, std::int64_t value) {
    __try {
        *reinterpret_cast<volatile std::int64_t*>(address) = value;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool disableCore(const std::string& why) {
    g_coreState = -1;
    g_coreWhy = why;
    const std::string line = "MoneyMenu: unsupported: " + why;
    logLine(line.c_str());
    return false;
}

bool checkCore(std::string* why = nullptr) {
    if (g_coreState == 1) return true;
    if (g_coreState == -1) {
        if (why) *why = g_coreWhy;
        return false;
    }

    g_gameBase = reinterpret_cast<std::uintptr_t>(getGameBase());
    if (!g_gameBase) {
        if (why) *why = "ViceHook has not exposed the game image yet";
        return false; // transient; allow a later retry
    }
    if (getGameVersion() != kGameTimestamp) {
        const std::string reason = "requires Xbox Series game build 1.0.2.1 (PE timestamp 1794606036)";
        if (why) *why = reason;
        return disableCore(reason);
    }

    std::uint32_t peOffset = 0, timestamp = 0, imageSize = 0;
    if (!peek(g_gameBase + 0x3C, &peOffset) || peOffset < 0x40 || peOffset > 0x1000 ||
        !peek(g_gameBase + peOffset + 8, &timestamp) ||
        !peek(g_gameBase + peOffset + 0x18 + 0x38, &imageSize)) {
        const std::string reason = "could not validate the game image headers";
        if (why) *why = reason;
        return disableCore(reason);
    }
    if (timestamp != kGameTimestamp || imageSize != kImageSize) {
        const std::string reason = "game image timestamp/size does not match the verified build";
        if (why) *why = reason;
        return disableCore(reason);
    }

    for (const Signature& signature : kCoreSignatures) {
        std::uint8_t actual[12]{};
        if (!peek(g_gameBase + signature.rva, actual) || std::memcmp(actual, signature.bytes, sizeof(actual)) != 0) {
            char message[128]{};
            std::snprintf(message, sizeof(message), "function signature mismatch at RVA 0x%08X", signature.rva);
            if (why) *why = message;
            return disableCore(message);
        }
    }

    std::uint8_t hudBytes[12]{};
    g_hudSupported = peek(g_gameBase + kHudSignature.rva, hudBytes) &&
                     std::memcmp(hudBytes, kHudSignature.bytes, sizeof(hudBytes)) == 0;
    if (!g_hudSupported) {
        logLine("MoneyMenu: optional wallet HUD refresh signature mismatch; refresh will be skipped");
    }

    g_coreState = 1;
    g_coreWhy = "verified build 1.0.2.1";
    logLine("MoneyMenu: required wallet function signatures verified for 1.0.2.1");
    if (why) *why = g_coreWhy;
    return true;
}

bool checkPay(std::string* why = nullptr) {
    if (!checkCore(why)) return false;
    if (g_payState == 1) return true;
    if (g_payState == -1) {
        if (why) *why = g_payWhy;
        return false;
    }
    for (const Signature& signature : kPaySignatures) {
        std::uint8_t actual[12]{};
        if (!peek(g_gameBase + signature.rva, actual) || std::memcmp(actual, signature.bytes, sizeof(actual)) != 0) {
            char message[144]{};
            std::snprintf(message, sizeof(message), "cash-payment signature mismatch at RVA 0x%08X", signature.rva);
            g_payState = -1;
            g_payWhy = message;
            logLine(g_payWhy.c_str());
            if (why) *why = g_payWhy;
            return false;
        }
    }
    g_payState = 1;
    if (why) *why = "verified";
    return true;
}

void tripFault(const char* where) {
    if (g_faulted) return;
    g_faulted = true;
    char line[192]{};
    std::snprintf(line, sizeof(line), "MoneyMenu: private game call faulted (%s); money actions disabled until restart", where);
    logLine(line);
}

bool guardedBalance(std::uint64_t rva, std::int64_t* out) {
    __try {
        *out = reinterpret_cast<BalanceFn>(g_gameBase + rva)();
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool guardedHud(std::int64_t total, std::int64_t cash, std::int64_t stash, std::int64_t bank) {
    __try {
        reinterpret_cast<HudFn>(g_gameBase + kHudRva)(total, cash, stash, bank);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// 1 = player entity found; 0 = no current player; -1 = memory fault.
int guardedPlayerEntity(std::uint64_t* out) {
    *out = 0;
    __try {
        const std::uint64_t info = *reinterpret_cast<const std::uint64_t*>(g_gameBase + kInfoRva);
        if (!info) return 0;
        const std::uint32_t handle = *reinterpret_cast<const std::uint32_t*>(info + kPedHandleOffset);
        if (!handle) return 0;
        *out = reinterpret_cast<EntityFromHandleFn>(g_gameBase + kEntityFromHandleRva)(handle);
        return *out ? 1 : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        *out = 0;
        return -1;
    }
}

std::uint32_t __fastcall collectMoneyItem(void* payload, std::uint64_t element, std::uint32_t variant) {
    Scan* scan = *reinterpret_cast<Scan**>(payload);
    const std::uint64_t list = *reinterpret_cast<const std::uint64_t*>(element + 0x08);
    const std::uint16_t count = *reinterpret_cast<const std::uint16_t*>(element + 0x10);
    const std::uint64_t item = scan->lookup(list, count, kMoneyItemHash, variant);
    if (item) {
        if (scan->count < 8) scan->items[scan->count++] = item;
        else scan->overflow = true;
    }
    return 1;
}

// 0 = success, 1 = inventory not ready, 2 = currency definition missing,
// 3 = game call fault, 4 = too many stacks to validate safely.
int guardedCollect(std::uint64_t playerEntity, std::uint32_t bucketHash, Scan* scan) {
    __try {
        const std::uint32_t id = *reinterpret_cast<const std::uint32_t*>(playerEntity + 0x0C);
        const std::uint64_t storage = *reinterpret_cast<const std::uint64_t*>(playerEntity + 0x10);
        if (!reinterpret_cast<ReadyFn>(g_gameBase + kReadyRva)(id, storage)) return 1;
        void* definition = reinterpret_cast<CurrencyDefFn>(g_gameBase + kCurrencyDefRva)(bucketHash);
        if (!definition) return 2;

        GameCallback callback;
        std::memset(&callback, 0, sizeof(callback));
        callback.payload[0] = scan;
        callback.invoke = reinterpret_cast<void*>(&collectMoneyItem);
        callback.copy = reinterpret_cast<void*>(g_gameBase + kCopy16Rva);
        callback.destroy = reinterpret_cast<void*>(g_gameBase + kNoopRva);
        reinterpret_cast<ForEachFn>(g_gameBase + kForEachRva)(playerEntity, definition, &callback);
        return scan->overflow ? 4 : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 3;
    }
}

bool validMoneyItem(std::uint64_t item, std::int64_t* quantity) {
    constexpr std::uint64_t kQuantityOffset = 0x18;
    constexpr std::uint64_t kDefinitionOffset = 0x38;
    constexpr std::uint64_t kDefinitionHashOffset = 0x08;
    std::uint64_t definition = 0;
    std::uint32_t typeHash = 0;
    std::int64_t qty = 0;
    if (!peek(item + kDefinitionOffset, &definition) || !definition ||
        !peek(definition + kDefinitionHashOffset, &typeHash) || typeHash != kMoneyItemHash ||
        !peek(item + kQuantityOffset, &qty) || qty < 0 || qty > kMaxPlausibleItemQuantity) {
        return false;
    }
    if (quantity) *quantity = qty;
    return true;
}

// 0 = purse found, 1 = no purse, 2 = memory fault.
int guardedPurse(const Ped& who, Purse* out) {
    std::memset(out, 0, sizeof(*out));
    alignas(16) const Ped reference = who;
    __try {
        const std::uint64_t entity = reinterpret_cast<PedEntityFn>(g_gameBase + kPedEntityRva)(&reference);
        if (!entity) return 1;
        const std::uint32_t handle = *reinterpret_cast<const std::uint32_t*>(entity + kPedHandleOffset);
        if (!handle) return 1;
        const std::uint64_t inventory = reinterpret_cast<EntityFromHandleFn>(g_gameBase + kEntityFromHandleRva)(handle);
        if (!inventory) return 1;
        out->inventory = inventory;
        out->id = *reinterpret_cast<const std::uint32_t*>(inventory + 0x0C);
        out->storage = *reinterpret_cast<const std::uint64_t*>(inventory + 0x10);
        out->query = *reinterpret_cast<const std::uint64_t*>(inventory + kInventoryQueryOffset);
        return 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        std::memset(out, 0, sizeof(*out));
        return 2;
    }
}

bool guardedInventoryCash(std::uint64_t inventory, std::int64_t* out) {
    __try {
        *out = reinterpret_cast<InventoryCashFn>(g_gameBase + kInventoryCashRva)(inventory);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// 0 = transaction accepted, 1 = inventory not ready, 2 = game refused it,
// 3 = memory/call fault.
int guardedPay(const Purse& purse, std::int64_t amount) {
    __try {
        if (!reinterpret_cast<ReadyFn>(g_gameBase + kReadyRva)(purse.id, purse.storage)) return 1;
        const std::uint32_t none = *reinterpret_cast<const std::uint32_t*>(g_gameBase + kNoTransactionRva);
        std::uint32_t transaction = none;
        const std::uint8_t flags = 0;
        reinterpret_cast<PayFn>(g_gameBase + kPayRva)(purse.query, &transaction,
            kMoneyItemHash, amount, kPayReason, &flags);
        return transaction != none ? 0 : 2;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 3;
    }
}

bool g_pendingCash = false;
Ped g_pendingPed{};
std::uint64_t g_pendingInventory = 0;
std::int64_t g_pendingBefore = 0;
std::int64_t g_pendingRequested = 0;
std::uint64_t g_pendingStarted = 0;
std::uint64_t g_pendingNextPoll = 0;

// -----------------------------------------------------------------------------
// Money operations
// -----------------------------------------------------------------------------

enum class ResultCode {
    Ok, Pending, Unsupported, NoPlayer, NotReady, NoItem,
    Invalid, AtLimit, Faulted, Refused, Unconfirmed
};

struct Outcome {
    ResultCode code;
    std::int64_t before;
    std::int64_t after;
};

Outcome result(ResultCode code, std::int64_t before = 0, std::int64_t after = 0) {
    return {code, before, after};
}

Outcome addBuckMe(std::int64_t amount) {
    if (g_faulted) return result(ResultCode::Faulted);
    if (amount < 1) return result(ResultCode::Invalid);

    std::string why;
    if (!checkCore(&why)) return result(ResultCode::Unsupported);

    std::uint64_t playerEntity = 0;
    const int playerStatus = guardedPlayerEntity(&playerEntity);
    if (playerStatus < 0) {
        tripFault("finding the Story Mode player inventory");
        return result(ResultCode::Faulted);
    }
    if (playerStatus == 0) return result(ResultCode::NoPlayer);

    Scan scan{};
    scan.lookup = reinterpret_cast<ItemLookupFn>(g_gameBase + kItemLookupRva);
    const int walked = guardedCollect(playerEntity, kBankBucketHash, &scan);
    if (walked == 3) {
        tripFault("walking the bank inventory");
        return result(ResultCode::Faulted);
    }
    if (walked == 1) return result(ResultCode::NotReady);
    if (walked == 2 || walked == 4) return result(ResultCode::Invalid);
    if (scan.count == 0) return result(ResultCode::NoItem);

    std::int64_t quantities[8]{};
    for (std::uint32_t i = 0; i < scan.count; ++i) {
        if (!validMoneyItem(scan.items[i], &quantities[i])) return result(ResultCode::Invalid);
    }

    std::int64_t before = 0;
    if (!guardedBalance(kBankRva, &before)) {
        tripFault("reading the BuckMe balance");
        return result(ResultCode::Faulted);
    }
    if (before < 0 || before > kMaxPlausibleItemQuantity) return result(ResultCode::Invalid, before, before);
    if (before >= kBuckMeCap) return result(ResultCode::AtLimit, before, before);

    const std::int64_t target = std::min(kBuckMeCap, before + amount);
    const std::int64_t delta = target - before;
    if (delta <= 0 || quantities[0] > kMaxPlausibleItemQuantity - delta) {
        return result(ResultCode::Invalid, before, before);
    }
    const std::int64_t newQuantity = quantities[0] + delta;
    constexpr std::uint64_t kQuantityOffset = 0x18;
    const std::uintptr_t writeAddress = static_cast<std::uintptr_t>(scan.items[0] + kQuantityOffset);
    if (!pageWritable(writeAddress, sizeof(std::int64_t)) || !guardedWrite64(writeAddress, newQuantity)) {
        tripFault("writing the BuckMe item");
        return result(ResultCode::Faulted, before, before);
    }

    std::int64_t after = 0;
    if (!guardedBalance(kBankRva, &after)) {
        tripFault("verifying the BuckMe balance");
        return result(ResultCode::Faulted, before, before);
    }
    if (after != target) {
        logLine("MoneyMenu: BuckMe write did not match the game's balance getter; check the balance before retrying");
        return result(ResultCode::Unconfirmed, before, after);
    }
    return result(ResultCode::Ok, before, after);
}

Outcome startCashCredit(std::int64_t amount) {
    if (g_faulted) return result(ResultCode::Faulted);
    if (g_pendingCash) return result(ResultCode::Pending, g_pendingBefore, g_pendingBefore);
    if (amount < 1) return result(ResultCode::Invalid);

    std::string why;
    if (!checkPay(&why)) return result(ResultCode::Unsupported);

    const Ped who = PLAYER::PLAYER_PED_ID();
    if (!who.valid()) return result(ResultCode::NoPlayer);

    Purse purse{};
    const int purseStatus = guardedPurse(who, &purse);
    if (purseStatus == 2) {
        tripFault("finding the wallet transaction query");
        return result(ResultCode::Faulted);
    }
    if (purseStatus != 0 || !purse.inventory) return result(ResultCode::NoPlayer);
    if (!purse.query || !pageReadable(static_cast<std::uintptr_t>(purse.query), sizeof(std::uint64_t))) {
        return result(ResultCode::NotReady);
    }

    std::int64_t before = 0;
    if (!guardedInventoryCash(purse.inventory, &before)) {
        tripFault("reading the wallet balance");
        return result(ResultCode::Faulted);
    }
    if (before < 0 || before > kMaxPlausibleCash) return result(ResultCode::Invalid, before, before);
    if (before >= kWalletCap) return result(ResultCode::AtLimit, before, before);

    const std::int64_t payment = std::min(amount, kWalletCap - before);
    const int paid = guardedPay(purse, payment);
    if (paid == 3) {
        tripFault("calling the game's wallet transaction");
        return result(ResultCode::Faulted, before, before);
    }
    if (paid == 1) return result(ResultCode::NotReady, before, before);
    if (paid == 2) return result(ResultCode::Refused, before, before);

    g_pendingCash = true;
    g_pendingPed = who;
    g_pendingInventory = purse.inventory;
    g_pendingBefore = before;
    g_pendingRequested = amount;
    g_pendingStarted = GetTickCount64();
    g_pendingNextPoll = g_pendingStarted + 100;
    return result(ResultCode::Pending, before, before);
}

void postWalletHudMessage() {
    if (!g_hudSupported) {
        logLine("MoneyMenu: cash was credited; optional wallet HUD refresh was skipped because its signature was not verified");
        return;
    }
    std::int64_t cash = 0, bank = 0, stash = 0, total = 0;
    if (!guardedBalance(kCashRva, &cash) || !guardedBalance(kBankRva, &bank) ||
        !guardedBalance(kStashRva, &stash) || !guardedBalance(kTotalRva, &total)) {
        logLine("MoneyMenu: cash was credited; optional wallet HUD refresh was skipped");
        return;
    }
    if (!guardedHud(total, cash, stash, bank)) {
        logLine("MoneyMenu: cash was credited; the game's wallet HUD refresh call was skipped");
    }
}

std::string formatMoney(std::int64_t amount) {
    std::string digits = std::to_string(amount);
    std::string formatted = "$";
    for (std::size_t i = 0; i < digits.size(); ++i) {
        if (i && ((digits.size() - i) % 3 == 0)) formatted += ',';
        formatted += digits[i];
    }
    return formatted;
}

void notify(const std::string& text) {
    showNotification(text.c_str());
    logLine(text.c_str());
}

void finishCashCredit(ResultCode code, std::int64_t after) {
    const std::int64_t before = g_pendingBefore;
    const std::int64_t requested = g_pendingRequested;
    g_pendingCash = false;
    g_pendingPed = Ped{};
    g_pendingInventory = 0;
    g_nextBalanceRefresh = 0;

    if (code == ResultCode::Ok) {
        postWalletHudMessage();
        std::string text = "Wallet: " + formatMoney(before) + " -> " + formatMoney(after) +
                           ". The game HUD may catch up after a purchase or shop visit.";
        notify(text);
        if (after - before < requested) notify("Wallet cap reached: pocket cash stops at $20,000.");
    } else if (code == ResultCode::Faulted) {
        notify("Wallet operation faulted; money actions are disabled until the game restarts.");
    } else {
        notify("Cash credit was not confirmed. Check the wallet before trying again.");
    }
}

void pollCashCredit() {
    if (!g_pendingCash) return;
    const std::uint64_t now = GetTickCount64();
    if (now < g_pendingNextPoll) return;
    g_pendingNextPoll = now + 100;

    const Ped current = PLAYER::PLAYER_PED_ID();
    if (current != g_pendingPed) {
        finishCashCredit(ResultCode::Unconfirmed, g_pendingBefore);
        return;
    }

    Purse purse{};
    const int purseStatus = guardedPurse(current, &purse);
    if (purseStatus == 2) {
        tripFault("rechecking the wallet after payment");
        finishCashCredit(ResultCode::Faulted, g_pendingBefore);
        return;
    }
    if (purseStatus != 0 || purse.inventory != g_pendingInventory) {
        finishCashCredit(ResultCode::Unconfirmed, g_pendingBefore);
        return;
    }

    std::int64_t after = 0;
    if (!guardedInventoryCash(purse.inventory, &after)) {
        tripFault("verifying the wallet payment");
        finishCashCredit(ResultCode::Faulted, g_pendingBefore);
        return;
    }
    if (after > g_pendingBefore && after <= kMaxPlausibleCash) {
        finishCashCredit(ResultCode::Ok, after);
        return;
    }
    if (now - g_pendingStarted >= 1500) {
        finishCashCredit(ResultCode::Unconfirmed, after);
    }
}

const char* outcomeText(ResultCode code) {
    switch (code) {
    case ResultCode::Ok: return "Added.";
    case ResultCode::Pending: return "Adding cash; waiting for the game to confirm...";
    case ResultCode::Unsupported: return "Unavailable on this game build or function signature.";
    case ResultCode::NoPlayer: return "No player wallet is available right now.";
    case ResultCode::NotReady: return "The game's inventory is not ready; try again in a moment.";
    case ResultCode::NoItem: return "No BuckMe item was found in the bank inventory; nothing changed.";
    case ResultCode::Invalid: return "The money item did not pass validation; nothing was changed.";
    case ResultCode::AtLimit: return "This balance is already at its supported limit.";
    case ResultCode::Faulted: return "A protected game call faulted; restart the game before retrying.";
    case ResultCode::Refused: return "The game refused the cash transaction; nothing was confirmed.";
    case ResultCode::Unconfirmed: return "The change was not confirmed. Check the balance before retrying.";
    }
    return "Unknown result.";
}

void runSelectedAction() {
    if (g_pendingCash) {
        notify("Cash is still being confirmed; wait a moment.");
        return;
    }
    if (g_selection < 0 || g_selection >= activePresetCount()) return;

    const MenuAction action = selectedAction();
    if (!action.bank) {
        const Outcome out = startCashCredit(action.amount);
        if (out.code == ResultCode::Pending) {
            notify("Cash request sent; waiting for the game to confirm it.");
        } else if (out.code != ResultCode::Ok) {
            notify(outcomeText(out.code));
        }
        return;
    }

    const Outcome out = addBuckMe(action.amount);
    g_nextBalanceRefresh = 0;
    if (out.code == ResultCode::Ok) {
        notify("BuckMe: " + formatMoney(out.before) + " -> " + formatMoney(out.after) +
               ". The bank screens catch up when opened.");
        if (out.after < out.before + action.amount) notify("BuckMe cap reached: maximum $999,999,999.");
    } else {
        notify(outcomeText(out.code));
    }
}

// -----------------------------------------------------------------------------
// Menu rendering and input
// -----------------------------------------------------------------------------

void refreshBalances() {
    const std::uint64_t now = GetTickCount64();
    if (!g_menuOpen.load() || now < g_nextBalanceRefresh) return;
    g_nextBalanceRefresh = now + 750;

    if (g_faulted) {
        g_walletText = "N/A";
        g_bankText = "N/A";
        g_statusText = "Disabled after a protected game-call fault; restart the game.";
        return;
    }

    std::string why;
    if (!checkCore(&why)) {
        g_walletText = "N/A";
        g_bankText = "N/A";
        g_statusText = why;
        return;
    }

    std::uint64_t player = 0;
    const int playerStatus = guardedPlayerEntity(&player);
    if (playerStatus < 0) {
        tripFault("checking for the Story Mode player");
        g_walletText = "N/A";
        g_bankText = "N/A";
        g_statusText = "Protected memory check failed; money actions disabled.";
        return;
    }
    if (playerStatus == 0) {
        g_walletText = "N/A";
        g_bankText = "N/A";
        g_statusText = "Waiting for a Story Mode player...";
        return;
    }

    std::int64_t cash = 0, bank = 0;
    if (!guardedBalance(kCashRva, &cash) || !guardedBalance(kBankRva, &bank)) {
        tripFault("reading the current balances");
        g_walletText = "N/A";
        g_bankText = "N/A";
        g_statusText = "Balance read fault; money actions disabled until restart.";
        return;
    }
    if (cash < 0 || cash > kMaxPlausibleCash || bank < 0 || bank > kMaxPlausibleItemQuantity) {
        g_walletText = "N/A";
        g_bankText = "N/A";
        g_statusText = "Balance failed plausibility checks; no actions will run.";
        return;
    }

    g_walletText = formatMoney(cash);
    g_bankText = formatMoney(bank);
    g_statusText = "Build 1.0.2.1 verified. Story Mode only; all buttons ADD money.";
}

std::string actionLabel(const MenuAction& action, bool custom) {
    const std::string amount = std::string("+ ") + formatMoney(action.amount);
    if (custom) return std::string("CUSTOM  |  ") + amount;
    return action.bank && action.amount == 999999999 ? std::string("MAX  |  ") + amount : amount;
}

void drawMenu() {
    refreshBalances();

    const bool bankTab = g_activeTab == 1;
    const int count = activePresetCount();
    int first = std::max(0, g_selection - kVisibleRows + 1);
    first = std::min(first, std::max(0, count - kVisibleRows));

    // Dark glass panel, restrained cyan/teal accents, generous spacing and clear hierarchy.
    drawRect(0.14f, 0.08f, 0.72f, 0.84f, 0x080D15F8);
    drawRect(0.14f, 0.08f, 0.72f, 0.006f, 0x39D5C5FF);
    drawRect(0.14f, 0.08f, 0.004f, 0.84f, 0x39D5C5FF);

    drawText("MONEY MENU", 0.18f, 0.108f, 0.030f, 0xF3F8FCFF, 0);
    drawText("STORY MODE  /  ADD-ONLY PRESETS", 0.18f, 0.158f, 0.013f, 0x8FA4B7FF, 0);
    drawRect(0.695f, 0.112f, 0.125f, 0.040f, 0x142A35F5);
    drawText("ADD ONLY", 0.757f, 0.124f, 0.011f, 0x69E3C9FF, 1);

    drawRect(0.18f, 0.205f, 0.30f, 0.096f, 0x121D29F5);
    drawRect(0.50f, 0.205f, 0.30f, 0.096f, 0x121D29F5);
    drawRect(0.18f, 0.205f, 0.004f, 0.096f, 0x49D6AFFF);
    drawRect(0.50f, 0.205f, 0.004f, 0.096f, 0x54B8F0FF);
    drawText("POCKET CASH", 0.205f, 0.218f, 0.012f, 0x8FA4B7FF, 0);
    drawText(g_walletText.c_str(), 0.205f, 0.247f, 0.022f, 0xE8FFF7FF, 0);
    drawText("BUCKME BANK", 0.525f, 0.218f, 0.012f, 0x8FA4B7FF, 0);
    drawText(g_bankText.c_str(), 0.525f, 0.247f, 0.022f, 0xEAF6FFFF, 0);

    drawRect(0.18f, 0.316f, 0.62f, 0.034f, 0x101923F5);
    drawRect(0.18f, 0.316f, 0.003f, 0.034f, 0x8FA4B7FF);
    drawText(g_statusText.c_str(), 0.195f, 0.325f, 0.012f, 0xB7C5D1FF, 0);

    const std::uint32_t walletTabColor = bankTab ? 0x121D29F5 : 0x174236F5;
    const std::uint32_t bankTabColor = bankTab ? 0x183A52F5 : 0x121D29F5;
    drawRect(0.18f, 0.370f, 0.30f, 0.046f, walletTabColor);
    drawRect(0.50f, 0.370f, 0.30f, 0.046f, bankTabColor);
    drawText("WALLET PRESETS  09", 0.33f, 0.384f, 0.014f,
             bankTab ? 0x91A4B7FF : 0x78F0C5FF, 1);
    drawText("BUCKME PRESETS  22", 0.65f, 0.384f, 0.014f,
             bankTab ? 0x77CCFFFF : 0x91A4B7FF, 1);

    drawText(bankTab ? "Choose an amount to add to BuckMe" : "Choose an amount to add to pocket cash",
             0.19f, 0.427f, 0.012f, 0x91A4B7FF, 0);
    char counter[48]{};
    std::snprintf(counter, sizeof(counter), "%02d / %02d", g_selection + 1, count);
    drawText(counter, 0.79f, 0.427f, 0.012f, 0x91A4B7FF, 2);

    const float top = 0.454f;
    const float rowHeight = 0.044f;
    for (int row = 0; row < kVisibleRows; ++row) {
        const int index = first + row;
        if (index >= count) break;
        const float y = top + row * rowHeight;
        const MenuAction rowAction = presetAt(index);
        const bool custom = index == (bankTab ? kBankPresetCount : kWalletPresetCount);
        const bool selected = index == g_selection;
        drawRect(0.18f, y, 0.62f, 0.038f,
                 selected ? (bankTab ? 0x17364BF5 : 0x173C32F5) : 0x0D151FF0);
        if (selected) drawRect(0.18f, y, 0.004f, 0.038f, bankTab ? 0x54B8F0FF : 0x49D6AFFF);
        const std::string label = actionLabel(rowAction, custom);
        drawText(label.c_str(), 0.205f, y + 0.008f, 0.016f,
                 selected ? 0xF5FAFFFF : 0xC0CDD8FF, 0);
        drawText(selected ? "ENTER TO ADD" : "ADD", 0.785f, y + 0.011f, 0.010f,
                 selected ? (bankTab ? 0x77CCFFFF : 0x78F0C5FF) : 0x6F8294FF, 2);
    }

    if (g_pendingCash) {
        drawText("WALLET TRANSACTION PENDING...", 0.19f, 0.817f, 0.012f, 0xFFD166FF, 0);
    }
    drawRect(0.18f, 0.846f, 0.62f, 0.0015f, 0x314050C0);
    const std::string keyHelp = g_openKeyName + "  toggle     LEFT / RIGHT  category     UP / DOWN  preset     ENTER  add     ESC  close";
    drawText(keyHelp.c_str(), 0.19f, 0.866f, 0.011f, 0x91A4B7FF, 0);
}

void onKeyboard(DWORD key, WORD, BYTE, BOOL, BOOL, BOOL wasDownBefore, BOOL isUpNow) {
    if (wasDownBefore || isUpNow) return; // react only to a fresh key-down

    if (key == g_openKey) {
        blockGameKey(static_cast<int>(key));
        const bool open = !g_menuOpen.load();
        g_menuOpen.store(open);
        g_events.store(0);
        logLine(open ? "MoneyMenu: menu toggled open" : "MoneyMenu: menu toggled closed");
        showNotification(open ? "MoneyMenu: opening menu" : "MoneyMenu: closing menu");
        return;
    }
    if (!g_menuOpen.load()) return;

    std::uint32_t event = 0;
    if (key == VK_UP || key == kPadDpadUp) event = kEventUp;
    else if (key == VK_DOWN || key == kPadDpadDown) event = kEventDown;
    else if (key == VK_LEFT || key == kPadDpadLeft) event = kEventPreviousTab;
    else if (key == VK_RIGHT || key == kPadDpadRight) event = kEventNextTab;
    else if (key == VK_RETURN || key == kPadA) event = kEventSelect;
    else if (key == VK_ESCAPE || key == VK_BACK || key == kPadB) event = kEventClose;
    if (event) g_events.fetch_or(event);
}

void processEvents() {
    const std::uint32_t events = g_events.exchange(0);
    if (events & kEventClose) {
        g_menuOpen.store(false);
        return;
    }
    if (!g_menuOpen.load()) return;
    if (events & (kEventPreviousTab | kEventNextTab)) {
        g_activeTab = 1 - g_activeTab;
        g_selection = 0;
        g_nextBalanceRefresh = 0;
        notify(g_activeTab == 0 ? "Wallet presets selected." : "BuckMe bank presets selected.");
    }
    const int count = activePresetCount();
    if (events & kEventUp) g_selection = (g_selection + count - 1) % count;
    if (events & kEventDown) g_selection = (g_selection + 1) % count;
    if (events & kEventSelect) runSelectedAction();
}

void loadMenuSettings() {
    wchar_t modulePath[MAX_PATH]{};
    const DWORD pathLength = g_pluginModule ? GetModuleFileNameW(g_pluginModule, modulePath, MAX_PATH) : 0;
    if (pathLength == 0 || pathLength >= MAX_PATH) {
        logLine("MoneyMenu: could not find plugin folder; defaults will be used (F1)");
        return;
    }

    std::wstring settingsPath(modulePath, pathLength);
    const std::size_t separator = settingsPath.find_last_of(L"\\/");
    if (separator == std::wstring::npos) {
        logLine("MoneyMenu: could not locate MoneyMenu.ini; defaults will be used (F1)");
        return;
    }
    settingsPath.resize(separator + 1);
    settingsPath += L"MoneyMenu.ini";

    wchar_t configuredKey[32]{};
    GetPrivateProfileStringW(L"MoneyMenu", L"OpenKey", L"F1", configuredKey,
                              static_cast<DWORD>(sizeof(configuredKey) / sizeof(configuredKey[0])),
                              settingsPath.c_str());
    bool foundKey = false;
    for (const OpenKeyChoice& choice : kOpenKeyChoices) {
        if (_wcsicmp(configuredKey, choice.name) == 0) {
            g_openKey = choice.virtualKey;
            g_openKeyName = choice.label;
            foundKey = true;
            break;
        }
    }
    if (!foundKey) {
        g_openKey = VK_F1;
        g_openKeyName = "F1";
        logLine("MoneyMenu: invalid OpenKey in MoneyMenu.ini; using F1");
    }

    wchar_t amountText[32]{};
    wchar_t* amountEnd = nullptr;
    GetPrivateProfileStringW(L"MoneyMenu", L"CustomWalletAmount", L"7500", amountText,
                              static_cast<DWORD>(sizeof(amountText) / sizeof(amountText[0])),
                              settingsPath.c_str());
    const long long walletAmount = std::wcstoll(amountText, &amountEnd, 10);
    if (amountEnd != amountText && *amountEnd == L'\0' && walletAmount >= 1 && walletAmount <= kWalletCap)
        g_customWalletAmount = walletAmount;
    else
        logLine("MoneyMenu: invalid CustomWalletAmount; using default $7,500");

    amountEnd = nullptr;
    GetPrivateProfileStringW(L"MoneyMenu", L"CustomBankAmount", L"2000000", amountText,
                              static_cast<DWORD>(sizeof(amountText) / sizeof(amountText[0])),
                              settingsPath.c_str());
    const long long bankAmount = std::wcstoll(amountText, &amountEnd, 10);
    if (amountEnd != amountText && *amountEnd == L'\0' && bankAmount >= 1 && bankAmount <= kBuckMeCap)
        g_customBankAmount = bankAmount;
    else
        logLine("MoneyMenu: invalid CustomBankAmount; using default $2,000,000");
}

void scriptMain() {
    loadMenuSettings();
    keyboardHandlerRegister(onKeyboard);
    g_keyboardRegistered.store(true);
    char line[160]{};
    std::snprintf(line, sizeof(line), "MoneyMenu: loaded. %s opens the standalone menu.", g_openKeyName.c_str());
    logLine(line);
    const std::string notice = std::string("MoneyMenu loaded: ") + g_openKeyName + " opens it.";
    showNotification(notice.c_str());

    for (;;) {
        processEvents();
        pollCashCredit();
        if (g_menuOpen.load()) {
            blockGameInput(VH_BLOCK_KEYBOARD | VH_BLOCK_PAD_NAV);
            drawMenu();
        }
        WAIT(0);
    }
}

} // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_pluginModule = module;
        DisableThreadLibraryCalls(module);
        scriptRegister(module, scriptMain);
    } else if (reason == DLL_PROCESS_DETACH) {
        if (g_keyboardRegistered.exchange(false)) keyboardHandlerUnregister(onKeyboard);
        scriptUnregister(module);
    }
    return TRUE;
}
