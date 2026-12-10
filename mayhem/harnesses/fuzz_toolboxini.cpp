// GWToolbox.ini parser (GWToolboxdll/ToolboxIni.cpp): LoadBuffer, then every read accessor on what
// it parsed, as the modules do when loading their settings.
#include <cstdint>
#include <string>
#include <string_view>

#include "ToolboxIni.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    // Alternate the multi-key mode on the first byte so both parse paths are reached.
    const bool multi_key = size > 0 && (data[0] & 1);
    ToolboxIni ini(false, multi_key, false);
    ini.LoadBuffer(std::string_view(reinterpret_cast<const char*>(data), size));

    TNamesDepend sections;
    ini.GetAllSections(sections);
    for (const auto& s : sections) {
        TNamesDepend keys;
        ini.GetAllKeys(s.pItem, keys);
        for (const auto& k : keys) {
            (void)ini.GetValue(s.pItem, k.pItem, "");
            (void)ini.GetLongValue(s.pItem, k.pItem, 0);
            (void)ini.GetDoubleValue(s.pItem, k.pItem, 0.0);
            (void)ini.GetBoolValue(s.pItem, k.pItem, false);
            TNamesDepend values;
            (void)ini.GetAllValues(s.pItem, k.pItem, values);
        }
    }
    return 0;
}
