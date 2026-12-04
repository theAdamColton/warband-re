// Explicit instantiations of append_to_string_with_xml_tag for game-area use.

#include "../../include/xml_string_util.h"

template void append_to_string_with_xml_tag<rglString>(rglString &out, const rglString &name,
                                                       const rglString &value);
template void append_to_string_with_xml_tag<int>(rglString &out, const rglString &name, const int &value);
template void append_to_string_with_xml_tag<long long>(rglString &out, const rglString &name,
                                                       const long long &value);

template <> void append_to_string_with_xml_tag<bool>(rglString &out, const rglString &name, const bool &value)
{
    out.append(rglString("<"));
    out.append(name);
    out.append(rglString(">"));
    if (value)
        out.append(rglString("Yes"));
    else
        out.append(rglString("No"));
    out.append(rglString("</"));
    out.append(name);
    out.append(rglString(">"));
    out.append(rglString("\n"));
}
