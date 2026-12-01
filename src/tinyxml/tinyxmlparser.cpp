// TinyXML (zlib licence): tinyxmlparser.cpp
#include <cctype>
#include <cassert>
#include "tinyxml.h"

const TiXmlAttribute *TiXmlAttribute::Next() const
{
    // We are using knowledge of the sentinel. The sentinel
    // have a value or name.
    if (next->value.empty() && next->name.empty())
        return 0;
    return next;
}
