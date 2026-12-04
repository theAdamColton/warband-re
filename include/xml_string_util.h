// append_to_string_with_xml_tag: appends an XML-style tag with a value
// to an rglString. Produces: <name>value</name>\n

#ifndef WBRE_XML_STRING_UTIL_H
#define WBRE_XML_STRING_UTIL_H

#include "../src/rgl/rgl_string.h"

template <class T> void append_to_string_with_xml_tag(rglString &out, const rglString &name, const T &value)
{
    out.append(rglString("<"));
    out.append(name);
    out.append(rglString(">"));
    out.append(value);
    out.append(rglString("</"));
    out.append(name);
    out.append(rglString(">"));
    out.append(rglString("\n"));
}

// Explicit specialization for bool: appends "Yes"/"No" instead of the raw value.
template <>
void append_to_string_with_xml_tag<bool>(rglString &out, const rglString &name, const bool &value);

#endif
