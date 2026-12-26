#include <modloader.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace grades {
constexpr char mod[] = "CustomGradeProfiles";
using Steps = std::array<int, 9>;
constexpr Steps stock{0, 1, 3, 5, -15, -10, -5, -3, -1};

struct Layout {
    const char* id;
    uint32_t direct, submenu, builder;
    uint32_t presets, labelRead, selectionRead;
    uint32_t seatKind, gradeMethod;
};

constexpr Layout builds[] = {
    {"c0b48cb517ec", 0x945dee, 0x9476da, 0x1311f90, 0x1e797e0, 0x131220f, 0x947368, 0x139b0, 0x278},
    {"8bc760ee0dcf", 0x967431, 0x968b92, 0x138d450, 0x1f51ba0, 0x138d6cf, 0x96889f, 0x15b60, 0x270},
    {"778e4f870e24", 0x94dc99, 0x94f227, 0x1333fd0, 0x1ea0cc0, 0x133424f, 0x94ee98, 0x11a88, 0x278},
    {"b9b1e6c63227", 0x9528d4, 0x953cd7, 0x1330410, 0x1e87520, 0x133068f, 0x9539e8, 0x11a08, 0x278},
};

const MLApi* api;
const Layout* layout;
std::atomic<bool> ready{false};
using Open = void (*)(void*, uintptr_t);
Open direct, submenu;
Steps installed = stock;

template<class T> T read(uintptr_t address) {
    T value;
    memcpy(&value, reinterpret_cast<const void*>(address), sizeof value);
    return value;
}

// Check both consumers of the same nine signed step counts. The loader checks
// each call to the builder separately, including hooks chained by other mods.
bool matches(const Layout& b) {
    const auto base = api->game;
    auto references = [&](uint32_t at, unsigned char reg) {
        return base[at] == 0x48 && base[at+1] == 0x8d && base[at+2] == reg &&
            at + 7 + read<int32_t>(uintptr_t(base + at + 3)) == b.presets;
    };
    return references(b.labelRead, 0x05) && references(b.selectionRead, 0x15) &&
        !memcmp(base + b.presets, stock.data(), sizeof stock) &&
        !memcmp(base + b.builder + 0x250, "\x48\x83\xfe\x09", 4) &&
        !memcmp(base + b.builder + 0x1da, "\xff\x90", 2) &&
        read<uint32_t>(uintptr_t(base + b.builder + 0x1dc)) == b.gradeMethod &&
        !memcmp(base + b.builder + 0x5f8, "\xc5\xf8\x2e\xb5\x08\x06\0\0", 8);
}

struct Grade {
    float step, limit, offset;
};

bool inspect(uintptr_t machine, Grade& grade) {
    __try {
        if (!machine) return false;
        using GetHold = uintptr_t (*)(uintptr_t);
        auto get = read<GetHold>(read<uintptr_t>(machine) + layout->gradeMethod);
        if (!get) return false;
        uintptr_t hold = get(machine);
        if (!hold) return false;
        grade = {read<float>(hold + 8), read<float>(hold + 12), read<float>(machine + 0x608)};
        return std::isfinite(grade.step) && grade.step > 0 &&
               std::isfinite(grade.limit) && grade.limit >= grade.step &&
               grade.limit / grade.step < 16777216.f && std::isfinite(grade.offset);
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

bool current(uintptr_t site, Grade& grade) {
    __try {
        if (!site || read<int>(site + layout->seatKind) != 2) return false;
        uintptr_t machine = api->Controlled(site);
        int player = 0;
        if (!machine || (api->Session(&player) && api->Simulator(site, machine) != player)) return false;
        return inspect(machine, grade) && fabsf(grade.offset) <= grade.limit + grade.step * .001f;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

int stepsFor(const char* text, int fallback, const Grade& g) {
    if (!strcmp(text, "stock")) return fallback;
    const char* end = text + strlen(text);
    float metres = 0;
    auto result = std::from_chars(text, end, metres);
    if (result.ec != std::errc{} || result.ptr != end || !std::isfinite(metres)) return fallback;
    const float maxSteps = floorf(g.limit / g.step + .001f);
    return int(std::clamp(roundf(metres / g.step), -maxSteps, maxSteps));
}

// The original wheel caches its labels, but reads the table again on click.
// Only publish new settings when opening a wheel. Saving during an open wheel
// must not change the meaning of a label the player is already looking at.
bool prepare(uintptr_t machine) {
    Grade grade{};
    Steps next = stock;
    if (inspect(machine, grade)) {
        for (int i = 0; i < 9; ++i) {
            char name[] = "slot 1", value[64]{};
            name[5] += char(i);
            int n = api->Setting(mod, name, value, sizeof value);
            if (n > 0 && n < int(sizeof value)) next[i] = stepsFor(value, stock[i], grade);
        }
    }

    auto table = api->game + layout->presets;
    if (memcmp(table, installed.data(), sizeof installed)) return false;
    if (next == installed) return true;
    DWORD old, unused;
    if (!VirtualProtect(table, sizeof next, PAGE_READWRITE, &old)) return false;
    memcpy(table, next.data(), sizeof next);
    installed = next;
    return VirtualProtect(table, sizeof next, old, &unused) != 0;
}

template<Open* original> void openWheel(void* wheel, uintptr_t machine) {
    if (ready) {
        bool ok = false;
        __try { ok = prepare(machine); }
        __except (EXCEPTION_EXECUTE_HANDLER) { ok = false; }
        if (!ok) {
            ready = false;
            api->Log(mod, "Preset table changed or unavailable. Further updates disabled.");
            api->Toast("Grade presets unavailable. Check modloader.log.");
        }
    }
    (*original)(wheel, machine);
}

void frame(uintptr_t site) {
    if (!ready) return;
    int slot = -1;
    for (int i = 0; i < 9; ++i) {
        char key[] = "save 1";
        key[5] += char(i);
        if (api->KeyPressed(mod, key)) slot = (slot == -1 ? i : -2);
    }
    if (slot == -1) return;
    if (slot == -2) return api->Toast("Press one grade shortcut at a time.");
    Grade g{};
    if (!current(site, g)) return api->Toast("Drive a machine with Hold offset to save a grade.");

    char key[] = "slot 1", value[64]{}, check[64]{}, note[128];
    key[5] += char(slot);
    auto result = std::to_chars(value, value + sizeof value - 1, g.offset);
    if (result.ec != std::errc{} || !api->SetSetting(mod, key, value) ||
        !api->Setting(mod, key, check, sizeof check) || strcmp(check, value))
        return api->Toast("Grade not saved. Check mod_configs folder permissions.");
    snprintf(note, sizeof note, "Grade %d saved   %+.5g cm", slot + 1, g.offset * 100.);
    api->Toast(note);
}

void start(const MLApi* loader) {
    if (!loader || loader->version < 5 || !loader->game_id) return;
    api = loader;
    for (const auto& b : builds) if (!strcmp(api->game_id, b.id)) layout = &b;
    if (!layout || !matches(*layout)) return api->Log(mod, "Unknown grade wheel layout. Disabled.");
    if (!api->HookCall(mod, layout->direct, layout->builder, (void*)openWheel<&direct>, (void**)&direct) ||
        !api->HookCall(mod, layout->submenu, layout->builder, (void*)openWheel<&submenu>, (void**)&submenu) ||
        !api->Subscribe(mod, ML_FRAME, (void*)frame))
        return api->Log(mod, "Cannot attach both wheel paths and frame event. Disabled.");
    ready = true;
    api->Log(mod, "Nine global grade slots ready on %s.", layout->id);
}
} // namespace grades

#ifndef GRADE_TEST
BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        grades::start(MLBind());
    }
    return TRUE;
}
#endif
