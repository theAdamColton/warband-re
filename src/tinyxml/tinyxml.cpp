// TinyXML (zlib licence): tinyxml.cpp / tinyxmlparser.cpp.
#include <cctype>
#include "tinyxml.h"

const TiXmlElement *TiXmlNode::FirstChildElement() const
{
    const TiXmlNode *node;
    for (node = FirstChild(); node; node = node->NextSibling())
    {
        if (node->ToElement())
            return node->ToElement();
    }
    return 0;
}

const TiXmlAttribute *TiXmlAttribute::Next() const
{
    // We are using knowledge of the sentinel. The sentinel
    // have a value or name.
    if (next->value.empty() && next->name.empty())
        return 0;
    return next;
}

int TiXmlBase::IsAlpha(unsigned char anyByte, TiXmlEncoding /*encoding*/)
{
    if (anyByte < 127)
        return isalpha(anyByte);
    else
        return 1; // What else to do? The unicode set is huge...get the english ones right.
}
