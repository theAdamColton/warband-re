// TinyXML (zlib licence): tinyxml.cpp / tinyxmlparser.cpp.
#include <cctype>
#include <cstdlib>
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

const TiXmlAttribute *TiXmlAttribute::Previous() const
{
    if (prev->value.empty() && prev->name.empty())
        return 0;
    return prev;
}

int TiXmlBase::IsAlpha(unsigned char anyByte, TiXmlEncoding /*encoding*/)
{
    if (anyByte < 127)
        return isalpha(anyByte);
    else
        return 1; // What else to do? The unicode set is huge...get the english ones right.
}

int TiXmlBase::IsAlphaNum(unsigned char anyByte, TiXmlEncoding /*encoding*/)
{
    if (anyByte < 127)
        return isalnum(anyByte);
    else
        return 1; // What else to do? The unicode set is huge...get the english ones right.
}

int TiXmlAttribute::IntValue() const
{
    return (int)strtol(value.c_str(), 0, 10);
}

double TiXmlAttribute::DoubleValue() const
{
    return strtod(value.c_str(), 0);
}

bool TiXmlComment::Accept(TiXmlVisitor *visitor) const
{
    return visitor->Visit(*this);
}

bool TiXmlText::Accept(TiXmlVisitor *visitor) const
{
    return visitor->Visit(*this);
}

bool TiXmlDocument::LoadFile(TiXmlEncoding encoding)
{
    return LoadFile(value.c_str(), encoding);
}
