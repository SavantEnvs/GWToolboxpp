// JSON settings loader (GWToolboxdll/Utils/SettingsDoc.cpp, glaze): SettingsDoc::LoadFile on the
// input, then the typed lenient readers (Get<T>, GetStruct) on section "s" (seeds use it).
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <unistd.h>
#include <vector>

#include "Utils/SettingsDoc.h"

// Reflected by glaze, so it needs external linkage (not in an anonymous namespace).
struct FuzzWindow {
    int x = 0;
    int y = 0;
    float scale = 1.0f;
    bool visible = false;
    std::string name;
    std::vector<int> ids;
};

namespace {
std::string g_path;
}

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
    const char* tmp = getenv("TMPDIR");
    std::string tmpl = std::string(tmp && *tmp ? tmp : "/tmp") + "/settingsdoc-XXXXXX";
    int fd = mkstemp(tmpl.data());
    if (fd < 0)
        abort();
    close(fd);
    g_path = tmpl;
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    // LoadFile reads a file path; the input file is rewritten in full for every input.
    FILE* f = fopen(g_path.c_str(), "wb");
    if (!f)
        abort();
    if (size && fwrite(data, 1, size, f) != size)
        abort();
    fclose(f);

    SettingsDoc doc;
    if (!doc.LoadFile(g_path))
        return 0;

    static const char* const keys[] = {"x", "y", "scale", "visible", "name", "ids"};
    for (const char* k : keys) {
        (void)doc.Has("s", k);
        int i = 0;
        (void)doc.Get("s", k, i);
        float fl = 0;
        (void)doc.Get("s", k, fl);
        bool b = false;
        (void)doc.Get("s", k, b);
        std::string str;
        (void)doc.Get("s", k, str);
        std::vector<int> v;
        (void)doc.Get("s", k, v);
        SettingWString ws;
        (void)doc.Get("s", k, ws);
    }
    FuzzWindow w;
    (void)doc.GetStruct("s", w);
    // Round-trip: write the parsed document back out and load it again.
    if (doc.SaveFile(g_path)) {
        SettingsDoc again;
        (void)again.LoadFile(g_path);
    }
    return 0;
}
