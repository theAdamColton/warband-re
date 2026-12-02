#include "tinyxml.h"

TiXmlElement::~TiXmlElement()
{
    ClearThis();
}

void TiXmlElement::SetAttribute(const char *name, const char *value)
{
    TiXmlAttribute *attrib = attributeSet.FindOrCreate(name);
    if (attrib)
        attrib->value = value;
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

TiXmlNode *TiXmlElement::Clone() const
{
    TiXmlElement *clone = new TiXmlElement(value.c_str());
    CopyTo(clone);
    return clone;
}

const char *TiXmlElement::Attribute(const char *name) const
{
    TiXmlAttribute *node = attributeSet.sentinel.next;
    while (node != &attributeSet.sentinel)
    {
        if (strcmp(node->name.c_str(), name) == 0)
            return node->value.c_str();
        node = node->next;
    }
    return 0;
}

void TiXmlElement::RemoveAttribute(const char *name)
{
    TiXmlAttribute *node = attributeSet.sentinel.next;
    while (node != &attributeSet.sentinel)
    {
        if (strcmp(node->name.c_str(), name) == 0)
        {
            attributeSet.Remove(node);
            delete node;
            return;
        }
        node = node->next;
    }
}
