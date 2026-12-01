// full_quality_deposits - TesmioLoader plugin for Workers & Resources: Soviet Republic.
//
// When a type-7 mine (including an oil pumpjack) sits on a deposit, this sets
// its "quality of source" to a chosen value (default 1.0, i.e. 100%) just
// before the game's own production tick, so output is no longer scaled down by
// the deposit's richness.
//
// The hook pattern, the type-7 mine-tick prologue bytes, the building offsets
// and the quality-of-source behaviour are taken from the TesmioLoader
// depletion plugin by MaxLegend (https://github.com/MaxLegend/TesmioLoader),
// licensed under the GNU General Public License v3. This plugin is therefore
// also licensed under GNU GPL v3. See LICENSE.
//
// Offsets and the default RVA come from TesmioLoader's v1.2.0.8 depletion
// plugin. The RVA is unverified for game v1.2.0.9; this plugin can scan for
// the known prologue and will refuse to patch if the bytes do not match.

#include "tesmio_plugin.h"

#include <cmath>

#define PLUGIN_NAME    "full_quality_deposits"
#define PLUGIN_VERSION "1.0"
#define LOG_PREFIX     "fullqual "

// v1.2.0.8 (TesmioLoader depletion.cpp). UNVERIFIED for v1.2.0.9.
#define P_MINE_TICK_RVA_DEFAULT 0x1CC650u

#define B_TYPEDESC        0x318      // building -> type descriptor
#define B_QUALITY         0xDF8      // quality of source, 0..1
#define T_BUILDING_TYPE   0x368      // v1.2.0.8; was 0x360. 7 is a mine
#define T_DEPOSIT_TYPE    0x370      // v1.2.0.8; was 0x368

// 15 bytes, instruction-aligned, long enough for InstallInlineHook's 14-byte jump.
// v1.2.0.8 mine tick (depletion.cpp). Search this pattern in SOVIET64.exe to
// rebase the hook after a game update.
static const BYTE kMineTickPrologue[] = {
    0x48, 0x8B, 0xC4,                            // mov  rax,rsp
    0x57,                                        // push rdi
    0x41, 0x56,                                  // push r14
    0x41, 0x57,                                  // push r15
    0x48, 0x81, 0xEC, 0x20, 0x01, 0x00, 0x00     // sub  rsp,0x120
};

typedef void (*t_MineTick)(void*, void*);
static t_MineTick o_MineTick;

static int   g_enabled  = 1;
static int   g_scan     = 1;
static float g_quality  = 1.0f;
static DWORD g_iniRva   = P_MINE_TICK_RVA_DEFAULT;

// Vanilla deposit types the user can toggle. Wood (4) and water (8, 9) are
// left out on purpose: they are not ore/oil mines.
static int g_oil     = 1;   // type 0
static int g_iron    = 1;   // type 1
static int g_coal    = 1;   // type 2
static int g_gravel  = 1;   // type 3
static int g_uranium = 1;   // type 6
static int g_bauxite = 1;   // type 7

#define MAX_EXTRA_TYPES 32
static int g_extraType[MAX_EXTRA_TYPES];
static int g_extraCount = 0;

static int g_loggedApply = 0;

static const char* TypeName(int type)
{
    switch (type)
    {
        case 0: return "oil";
        case 1: return "iron";
        case 2: return "coal";
        case 3: return "gravel";
        case 6: return "uranium";
        case 7: return "bauxite";
        default: return "other";
    }
}

static bool TypeEnabled(int type)
{
    switch (type)
    {
        case 0: return g_oil != 0;
        case 1: return g_iron != 0;
        case 2: return g_coal != 0;
        case 3: return g_gravel != 0;
        case 6: return g_uranium != 0;
        case 7: return g_bauxite != 0;
        default:
            for (int i = 0; i < g_extraCount; i++)
                if (g_extraType[i] == type) return true;
            return false;
    }
}

static bool QualityIsOnDeposit(float q)
{
    // NaN compared with anything is false, but the explicit check is required.
    if (std::isnan(q)) return false;
    return q > 0.0f;
}

static void ApplyFullQuality(BYTE* b)
{
    if (!ReadablePtr(b, B_QUALITY + sizeof(float))) return;

    BYTE* typeDesc = *(BYTE**)(b + B_TYPEDESC);
    if (!typeDesc || !ReadablePtr(typeDesc + T_BUILDING_TYPE, 12)) return;
    if (*(int*)(typeDesc + T_BUILDING_TYPE) != 7) return;

    int dep = *(int*)(typeDesc + T_DEPOSIT_TYPE);
    if (!TypeEnabled(dep)) return;

    float q = *(float*)(b + B_QUALITY);
    if (!QualityIsOnDeposit(q)) return;
    if (q == g_quality) return;

    *(float*)(b + B_QUALITY) = g_quality;

    if (!g_loggedApply)
    {
        g_loggedApply = 1;
        Logf(LOG_PREFIX "first apply: %s (deposit type %d) quality %.3f -> %.3f",
             TypeName(dep), dep, q, g_quality);
    }
}

static void h_MineTick(void* game, void* building)
{
    if (g_enabled && building)
    {
        __try { ApplyFullQuality((BYTE*)building); }
        __except (FaultFilter("full quality deposits tick", GetExceptionInformation()))
        {
            Logf(LOG_PREFIX "disabled after a fault in the mine tick");
            g_enabled = 0;
        }
    }
    if (o_MineTick) o_MineTick(game, building);
}

// ---------------------------------------------------------------- PE scan

#define MAX_SCAN_HITS 16

static bool SectionIsExecutable(const IMAGE_SECTION_HEADER* sec)
{
    return (sec->Characteristics & IMAGE_SCN_MEM_EXECUTE) != 0;
}

static bool GetScanRange(BYTE* base, SIZE_T size, BYTE** start, SIZE_T* len)
{
    if (size < sizeof(IMAGE_DOS_HEADER)) return false;
    IMAGE_DOS_HEADER* dos = (IMAGE_DOS_HEADER*)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
    if (dos->e_lfanew < 0) return false;
    if ((SIZE_T)dos->e_lfanew + sizeof(IMAGE_NT_HEADERS64) > size) return false;

    IMAGE_NT_HEADERS64* nt = (IMAGE_NT_HEADERS64*)(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return false;
    if (nt->FileHeader.SizeOfOptionalHeader < sizeof(IMAGE_OPTIONAL_HEADER64))
        return false;

    IMAGE_SECTION_HEADER* sec = IMAGE_FIRST_SECTION(nt);
    unsigned n = nt->FileHeader.NumberOfSections;
    if ((BYTE*)(sec + n) > base + size) return false;

    // Prefer .text; otherwise the first executable section.
    for (unsigned i = 0; i < n; i++)
    {
        if (memcmp(sec[i].Name, ".text", 5) == 0)
        {
            if (sec[i].VirtualAddress == 0) return false;
            *start = base + sec[i].VirtualAddress;
            *len = sec[i].Misc.VirtualSize;
            if (*start < base || *start + *len > base + size)
                *len = (SIZE_T)(base + size - *start);
            return *len >= sizeof(kMineTickPrologue);
        }
    }
    for (unsigned i = 0; i < n; i++)
    {
        if (!SectionIsExecutable(&sec[i]) || sec[i].VirtualAddress == 0)
            continue;
        *start = base + sec[i].VirtualAddress;
        *len = sec[i].Misc.VirtualSize;
        if (*start < base || *start + *len > base + size)
            *len = (SIZE_T)(base + size - *start);
        return *len >= sizeof(kMineTickPrologue);
    }
    return false;
}

static int ScanPrologue(BYTE* base, SIZE_T size, DWORD* hits, int maxHits, int* totalOut)
{
    BYTE* range = NULL;
    SIZE_T len = 0;
    if (!GetScanRange(base, size, &range, &len))
    {
        *totalOut = 0;
        return 0;
    }

    const SIZE_T pat = sizeof(kMineTickPrologue);
    int total = 0;
    int kept = 0;
    for (SIZE_T i = 0; i + pat <= len; i++)
    {
        if (memcmp(range + i, kMineTickPrologue, pat) != 0) continue;
        DWORD rva = (DWORD)((range + i) - base);
        if (kept < maxHits) hits[kept++] = rva;
        total++;
    }
    *totalOut = total;
    return kept;
}

static bool BytesMatchAtRva(DWORD rva)
{
    if (!g_exeBase || g_exeSize < rva + sizeof(kMineTickPrologue)) return false;
    if (!ReadablePtr(g_exeBase + rva, sizeof(kMineTickPrologue))) return false;
    return memcmp(g_exeBase + rva, kMineTickPrologue, sizeof(kMineTickPrologue)) == 0;
}

static DWORD PickNearest(const DWORD* hits, int n, DWORD around)
{
    DWORD best = hits[0];
    DWORD bestDist = (hits[0] > around) ? (hits[0] - around) : (around - hits[0]);
    for (int i = 1; i < n; i++)
    {
        DWORD d = (hits[i] > around) ? (hits[i] - around) : (around - hits[i]);
        if (d < bestDist) { bestDist = d; best = hits[i]; }
    }
    return best;
}

static void LogHits(const char* why, const DWORD* hits, int kept, int total)
{
    char buf[512];
    int o = 0;
    o += _snprintf_s(buf + o, sizeof(buf) - o, _TRUNCATE, "%s%d site(s)", why, total);
    if (kept > 0)
    {
        o += _snprintf_s(buf + o, sizeof(buf) - o, _TRUNCATE, ":");
        for (int i = 0; i < kept && o < (int)sizeof(buf) - 16; i++)
            o += _snprintf_s(buf + o, sizeof(buf) - o, _TRUNCATE, " 0x%X", hits[i]);
        if (total > kept)
            _snprintf_s(buf + o, sizeof(buf) - o, _TRUNCATE, " ...");
    }
    Logf(LOG_PREFIX "%s", buf);
}

// Returns a chosen RVA, or 0 if the plugin must not hook.
static DWORD ResolveMineTickRva()
{
    DWORD hits[MAX_SCAN_HITS];
    int total = 0;
    int kept = 0;
    if (g_scan)
        kept = ScanPrologue(g_exeBase, g_exeSize, hits, MAX_SCAN_HITS, &total);

    if (g_iniRva && BytesMatchAtRva(g_iniRva))
    {
        if (g_scan)
            Logf(LOG_PREFIX "using mine_tick_rva 0x%X from the ini (scan found %d matching prologue%s)",
                 g_iniRva, total, total == 1 ? "" : "s");
        else
            Logf(LOG_PREFIX "using mine_tick_rva 0x%X from the ini (scan is off)", g_iniRva);
        return g_iniRva;
    }

    if (g_iniRva && !BytesMatchAtRva(g_iniRva))
    {
        Logf(LOG_PREFIX "mine_tick_rva 0x%X does not match the mine-tick prologue "
             "(default 0x%X is from game v1.2.0.8 and is unverified for v1.2.0.9)",
             g_iniRva, P_MINE_TICK_RVA_DEFAULT);
    }

    if (!g_scan)
    {
        Logf(LOG_PREFIX "scan is off and the ini RVA did not match - not hooking");
        return 0;
    }

    if (total == 0)
    {
        Logf(LOG_PREFIX "scan found no mine-tick prologue in SOVIET64.exe - not hooking. "
             "See README_STEPS.md");
        return 0;
    }

    if (total == 1)
    {
        Logf(LOG_PREFIX "scan found a single mine-tick prologue at RVA 0x%X - using it",
             hits[0]);
        return hits[0];
    }

    LogHits("scan found ", hits, kept, total);

    // Several functions can share this prologue. If exactly one hit sits within
    // 64 KB of the known v1.2.0.8 address, that is the likely rebase.
    const DWORD window = 0x10000u;
    int nearCount = 0;
    DWORD nearHit = 0;
    int limit = (kept < total) ? kept : total;
    for (int i = 0; i < limit; i++)
    {
        DWORD d = (hits[i] > P_MINE_TICK_RVA_DEFAULT)
                ? (hits[i] - P_MINE_TICK_RVA_DEFAULT)
                : (P_MINE_TICK_RVA_DEFAULT - hits[i]);
        if (d <= window) { nearCount++; nearHit = hits[i]; }
    }
    if (nearCount == 1)
    {
        Logf(LOG_PREFIX "using RVA 0x%X (the only scan hit within 64 KB of the v1.2.0.8 address 0x%X)",
             nearHit, P_MINE_TICK_RVA_DEFAULT);
        return nearHit;
    }

    DWORD guess = PickNearest(hits, limit, P_MINE_TICK_RVA_DEFAULT);
    Logf(LOG_PREFIX "scan is ambiguous - not hooking. Set mine_tick_rva in "
         "plugins\\full_quality_deposits.ini to one of the sites above "
         "(nearest to 0x%X is 0x%X) and restart. See README_STEPS.md",
         P_MINE_TICK_RVA_DEFAULT, guess);
    return 0;
}

// ---------------------------------------------------------------- settings

static void ParseExtraTypes(const char* s)
{
    g_extraCount = 0;
    if (!s) return;
    const char* p = s;
    while (*p && g_extraCount < MAX_EXTRA_TYPES)
    {
        while (*p == ' ' || *p == '\t' || *p == ',') p++;
        if (!*p) break;
        char* end = NULL;
        unsigned long v = strtoul(p, &end, 0);
        if (end == p) break;
        g_extraType[g_extraCount++] = (int)v;
        p = end;
    }
}

static void ReadSettings()
{
    const char* ini = "plugins\\full_quality_deposits.ini";
    char v[192];

    g_enabled  = H->configInt(ini, PLUGIN_NAME, "enabled",  g_enabled);
    g_scan     = H->configInt(ini, PLUGIN_NAME, "scan",     g_scan);
    g_oil      = H->configInt(ini, PLUGIN_NAME, "oil",      g_oil);
    g_iron     = H->configInt(ini, PLUGIN_NAME, "iron",     g_iron);
    g_coal     = H->configInt(ini, PLUGIN_NAME, "coal",     g_coal);
    g_uranium  = H->configInt(ini, PLUGIN_NAME, "uranium",  g_uranium);
    g_gravel   = H->configInt(ini, PLUGIN_NAME, "gravel",   g_gravel);
    g_bauxite  = H->configInt(ini, PLUGIN_NAME, "bauxite",  g_bauxite);

    if (H->configString(ini, PLUGIN_NAME, "quality", v, sizeof(v), "") && v[0])
    {
        double n = atof(v);
        if (n > 0.0 && n <= 1.0)
            g_quality = (float)n;
        else if (n >= 2.0 && n <= 100.0)
        {
            g_quality = (float)(n / 100.0);
            Logf(LOG_PREFIX "quality %s looked like a percent - stored as %.3f (range is 0..1)",
                 v, g_quality);
        }
        else
            Logf(LOG_PREFIX "quality %s is not a usable value (need greater than 0 and at most 1) - keeping %.3f",
                 v, g_quality);
    }

    if (H->configString(ini, PLUGIN_NAME, "mine_tick_rva", v, sizeof(v), "") && v[0])
    {
        char* end = NULL;
        unsigned long rva = strtoul(v, &end, 0);
        if (end != v && rva != 0)
            g_iniRva = (DWORD)rva;
        else
            Logf(LOG_PREFIX "mine_tick_rva %s is not a usable address - keeping default 0x%X",
                 v, g_iniRva);
    }

    if (H->configString(ini, PLUGIN_NAME, "extra_types", v, sizeof(v), "") && v[0])
        ParseExtraTypes(v);
}

// ---------------------------------------------------------------- exports

extern "C" __declspec(dllexport) unsigned TsmPluginApiVersion(void)
{
    return TSM_API_VERSION;
}

extern "C" __declspec(dllexport) int TsmPluginInit(const TsmHost* host, TsmPluginInfo* info)
{
    TsmBind(host);
    info->name    = PLUGIN_NAME;
    info->version = PLUGIN_VERSION;

    ReadSettings();
    if (!g_enabled)
    {
        Logf(LOG_PREFIX "enabled = 0 - not loaded");
        return 1;
    }
    Logf(LOG_PREFIX "v%s, target quality %.3f, types oil=%d iron=%d coal=%d uranium=%d gravel=%d bauxite=%d, "
         "extra=%d, scan=%d, ini RVA 0x%X (v1.2.0.8 default, unverified for v1.2.0.9)",
         PLUGIN_VERSION, g_quality, g_oil, g_iron, g_coal, g_uranium, g_gravel, g_bauxite,
         g_extraCount, g_scan, g_iniRva);
    return 0;
}

extern "C" __declspec(dllexport) int TsmPluginStart(void)
{
    if (!g_enabled) return 1;

    DWORD rva = ResolveMineTickRva();
    if (!rva)
    {
        Logf(LOG_PREFIX "hook FAILED  no usable mine-tick address - plugin stays idle. "
             "See tesmioloader.log above and README_STEPS.md");
        return 1;
    }

    if (!InstallInlineHook(g_exeBase + rva, (void*)h_MineTick,
                           (void**)&o_MineTick, kMineTickPrologue,
                           sizeof(kMineTickPrologue), "mine tick"))
    {
        Logf(LOG_PREFIX "hook FAILED  mine tick at RVA 0x%X - prologue bytes did not match, "
             "nothing was patched. See README_STEPS.md", rva);
        return 1;
    }

    Logf(LOG_PREFIX "hook ok      mine tick at RVA 0x%X - on-deposit type-7 mines will use quality %.3f",
         rva, g_quality);
    return 0;
}
