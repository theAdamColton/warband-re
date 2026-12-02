// Explicit instantiations of append_to_string_with_xml_tag for game-area use.

#include "../../include/xml_string_util.h"

template void append_to_string_with_xml_tag<rglString>(rglString &out, const rglString &name,
                                                       const rglString &value);
template void append_to_string_with_xml_tag<int>(rglString &out, const rglString &name, const int &value);
template void append_to_string_with_xml_tag<long long>(rglString &out, const rglString &name,
                                                       const long long &value);
