// Known-answer checks of GWToolbox's settings parsers (ToolboxIni, SettingsDoc), built with normal
// flags by mayhem/build.sh and run by mayhem/test.sh. Prints one "PASS <name>"/"FAIL <name>" per check.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <unistd.h>
#include <vector>

#include "ToolboxIni.h"
#include "Utils/SettingsDoc.h"

static int failures = 0;
static void check(const char* name, bool ok)
{
    printf("%s %s\n", ok ? "PASS" : "FAIL", name);
    if (!ok)
        failures++;
}

struct Window {
    int x = 0;
    std::string name;
    std::vector<int> ids;
};

int main()
{
    {
        ToolboxIni ini;
        ini.LoadBuffer("; comment\n[General]\nname = Toolbox\ncount=42\nratio=2.5\nenabled=true\n"
                       "[Other Section]\nkey = value with spaces  \n");
        check("ini.string", std::string(ini.GetValue("General", "name", "")) == "Toolbox");
        check("ini.long", ini.GetLongValue("General", "count", 0) == 42);
        check("ini.double", std::fabs(ini.GetDoubleValue("General", "ratio", 0.0) - 2.5) < 1e-9);
        check("ini.bool", ini.GetBoolValue("General", "enabled", false) == true);
        check("ini.default", ini.GetLongValue("General", "missing", 7) == 7);
        check("ini.trim", std::string(ini.GetValue("Other Section", "key", "")) == "value with spaces");
        TNamesDepend sections;
        ini.GetAllSections(sections);
        check("ini.sections", sections.size() == 2);
        check("ini.no_comment_key", !ini.KeyExists("General", "; comment"));
    }
    {
        ToolboxIni ini(false, true, false);
        ini.LoadBuffer("[s]\nk=1\nk=2\nk=3\n");
        TNamesDepend values;
        ini.GetAllValues("s", "k", values);
        check("ini.multikey", values.size() == 3);
    }
    {
        char path[] = "/tmp/selftest-XXXXXX";
        int fd = mkstemp(path);
        const char* json = R"({"s":{"x":12,"name":"bar","ids":[1,2,3],"extra":true},"t":{"f":1.5}})";
        if (fd >= 0) {
            write(fd, json, strlen(json));
            close(fd);
        }
        SettingsDoc doc;
        check("json.load", doc.LoadFile(path));
        int x = 0;
        check("json.get_int", doc.Get("s", "x", x) && x == 12);
        std::string name;
        check("json.get_string", doc.Get("s", "name", name) && name == "bar");
        float f = 0;
        check("json.get_float", doc.Get("t", "f", f) && f == 1.5f);
        check("json.missing", !doc.Has("s", "nope") && doc.HasSection("t"));
        Window w;
        check("json.struct", doc.GetStruct("s", w) && w.x == 12 && w.name == "bar" && w.ids.size() == 3 && w.ids[2] == 3);
        std::ofstream(path, std::ios::trunc) << "{ not json";
        SettingsDoc bad;
        check("json.reject_invalid", !bad.LoadFile(path) && bad.Empty());
        unlink(path);
    }
    printf("selftest: %d failure(s)\n", failures);
    return failures ? 1 : 0;
}
