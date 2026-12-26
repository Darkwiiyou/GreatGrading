// Disposable native test companion only. Never packaged with the player mod.
#define GRADE_TEST
#include "../grades.cpp"

namespace {
using namespace grades;
alignas(16) unsigned char site[0x20000], idle[0x20000], machine[0x1000], wheel[0x200];
uintptr_t methods[100];
float hold[] = {0, 0, .02f, 3.f};
bool hasHold = true;
uintptr_t getHold(uintptr_t) { return hasHold ? uintptr_t(hold) : 0; }
int pressed;
int key(const char*, const char* name) { return (pressed & (1 << (name[5] - '1'))) != 0; }
template<class T> void put(unsigned char* p, size_t offset, T value) {
    memcpy(p + offset, &value, sizeof value);
}

#define CHECK(expr) do { if (!(expr)) { api->Log("GradeTest", "FAIL line %d: %s", __LINE__, #expr); return; } } while (0)

void run() {
    static MLApi test;
    test = *MLBind();
    api = &test;
    for (auto& b : builds) if (!strcmp(b.id, api->game_id)) layout = &b;
    CHECK(layout && matches(*layout));
    struct Fixture { const char* id; int list, player, choose, pos; };
    // Site machine-list and player-owner offsets follow the loader's own
    // per-build tables; choose and pos locate the site capture in its array.
    constexpr Fixture fixtures[] = {
        {"c0b48cb517ec", 0x135b0, 0x13a74, 0x947230, 12},
        {"8bc760ee0dcf", 0x15760, 0x15c14, 0x968790, 10},
        {"778e4f870e24", 0x11870, 0x11b34, 0x94ed60, 12},
        {"b9b1e6c63227", 0x117f0, 0x11ab4, 0x9538b0, 12},
    };
    const Fixture* fixture = nullptr;
    for (const auto& f : fixtures) if (!strcmp(f.id, layout->id)) fixture = &f;
    CHECK(fixture);
    const int list = fixture->list;
    const int player = fixture->player;
    uintptr_t machines[] = {uintptr_t(machine)};
    int owners[] = {0};
    put(site, list, machines);
    put(site, list+8, size_t(1));
    put(site, layout->seatKind, 2);
    put(site, player+4, owners);
    methods[layout->gradeMethod/8] = uintptr_t(getHold);
    put(machine, 0, methods);

    // The test copy of the frame handler uses real loader settings and Controlled.
    // Only key edges are simulated. Both opens go through the shipped DLL's hooks.
    test.KeyPressed = key;
    ready = true;
    auto open = [](uint32_t call) {
        auto at = api->game + call;
        auto target = at + 5 + read<int32_t>(uintptr_t(at+1));
        if (target == api->game + layout->builder) return false;
        reinterpret_cast<Open>(target)(wheel, uintptr_t(machine));
        return read<size_t>(uintptr_t(wheel+0x18)) == 9 && read<size_t>(uintptr_t(wheel+0x30)) == 9;
    };
    auto label = [](int i) {
        auto labels = read<uintptr_t>(uintptr_t(wheel + 0x28));
        return read<const char*>(labels + i * 32);
    };
    auto select = [&](int index) {
        // Supply the normal dispatcher's captured references. Route post-click
        // feedback to an empty site so the fixture needs no audio or UI objects.
        int focus = 0, input = 0;
        void* feedback[] = {idle};
        void* captures[16]{wheel, &focus, &input};
        captures[fixture->pos] = site;
        captures[fixture->pos+1] = feedback;
        put(wheel, 4, index);
        using Choose = void (*)(void**, bool, int);
        auto choose = reinterpret_cast<Choose>(api->game + fixture->choose);
        choose(captures, true, 0);
        return read<float>(uintptr_t(machine+0x608));
    };

    char value[64]{};
    api->Setting(mod, "slot 2", value, sizeof value);
    if (strcmp(value, "stock")) {
        CHECK(open(layout->submenu));
        CHECK(!strcmp(label(1), "-14 cm"));
        CHECK(fabsf(select(1) + .14f) < .00001f);
        api->Log("GradeTest", "PASS restart");
        return;
    }
    CHECK(open(layout->direct));
    CHECK(!strcmp(label(1), "+2 cm"));
    pressed = 2;
    put(machine, 0x608, -.14f);
    frame(uintptr_t(site));
    CHECK(fabsf(select(1) - .02f) < .00001f); // open snapshot
    CHECK(open(layout->submenu));
    CHECK(!strcmp(label(1), "-14 cm"));
    CHECK(fabsf(select(1) + .14f) < .00001f);
    CHECK(open(layout->direct));
    CHECK(read<int>(uintptr_t(wheel+8)) == 1);

    // A different machine should round without changing the saved metres.
    hold[2] = .05f;
    hold[3] = .10f;
    CHECK(open(layout->direct));
    CHECK(!strcmp(label(1), "-10 cm"));
    CHECK(fabsf(select(1) + .10f) < .00001f);
    hold[2] = .02f;
    hold[3] = 3;
    hasHold = false;
    frame(uintptr_t(site));
    hasHold = true;
    put(site, layout->seatKind, 0);
    frame(uintptr_t(site));
    put(site, layout->seatKind, 2);
    pressed = 3;
    frame(uintptr_t(site));
    CHECK(open(layout->submenu));
    CHECK(!strcmp(label(1), "-14 cm") && !strcmp(label(0), "0"));

    pressed = 2;
    put(machine, 0x608, .22f);
    frame(uintptr_t(site));
    CHECK(open(layout->direct));
    CHECK(!strcmp(label(1), "+22 cm") && !strcmp(label(2), "+6 cm"));
    CHECK(api->SetSetting(mod, "slot 2", "stock"));
    CHECK(open(layout->submenu));
    CHECK(!strcmp(label(1), "+2 cm"));

    for (int i = 0; i < 9; ++i) {
        pressed = 1 << i;
        float offset = i == 1 ? -.14f : (i-4) * .08f;
        put(machine, 0x608, offset);
        frame(uintptr_t(site));
        put(machine, 0x608, .98f);
        CHECK(open(i%2 ? layout->submenu : layout->direct));
        CHECK(fabsf(select(i) - offset) < .00001f);
    }
    api->Log("GradeTest", "PASS nine saves, native labels and selections");
}

DWORD WINAPI probe(void*) {
    __try { run(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        if (api) api->Log("GradeTest", "FAIL exception %lx", GetExceptionCode());
    }
    return 0;
}
}

BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH && GetFileAttributesW(L"grade-test.fixture") != INVALID_FILE_ATTRIBUTES) {
        if (HANDLE h = CreateThread(nullptr, 0, probe, nullptr, 0, nullptr)) CloseHandle(h);
    }
    return TRUE;
}
