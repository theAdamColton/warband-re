#include "tinyxml.h"

TiXmlElement::~TiXmlElement()
{
    ClearThis();
}

void TiXmlElement::SetAttribute(const char *name, int value)
{
    TiXmlAttribute *attrib = attributeSet.FindOrCreate(name);
    if (attrib)
        attrib->SetIntValue(value);
}

TiXmlElement &TiXmlElement::operator=(const TiXmlElement &copy)
{
    ClearThis();
    copy.CopyTo(this);
    return *this;
}

const char *TiXmlElement::GetText() const
{
    const TiXmlNode *node = FirstChild();
    if (!node)
        return 0;
    const TiXmlText *text = node->ToText();
    if (!text)
        return 0;
    return text->Value();
}

void TiXmlElement::SetDoubleAttribute(const char *name, double value)
{
    TiXmlAttribute *attrib = attributeSet.FindOrCreate(name);
    if (attrib)
        attrib->SetDoubleValue(value);
}
