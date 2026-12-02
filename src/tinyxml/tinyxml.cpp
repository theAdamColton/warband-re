// TinyXML (zlib licence): tinyxml.cpp / tinyxmlparser.cpp.
#include <cassert>
#include <cctype>
#include <cstdlib>
#include "tinyxml.h"

// The original keeps its asserts (no NDEBUG); the line numbers are those of tinyxml.cpp.
#define TIXML_ASSERT(expr, text, line)                                                                       \
    (static_cast<bool>(expr) ? void(0) : __assert_fail(text, __FILE__, line, __ASSERT_FUNCTION))

TiXmlNode::~TiXmlNode()
{
    TiXmlNode *node = firstChild;
    TiXmlNode *temp = 0;
    while (node)
    {
        temp = node;
        node = node->next;
        delete temp;
    }
}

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

const TiXmlElement *TiXmlNode::NextSiblingElement() const
{
    const TiXmlNode *node;
    for (node = next; node; node = node->NextSibling())
    {
        if (node->ToElement())
            return node->ToElement();
    }
    return 0;
}

const TiXmlNode *TiXmlNode::IterateChildren(const TiXmlNode *previous) const
{
    if (previous == 0)
        return firstChild;
    assert(previous->parent == this);
    return previous->next;
}

TiXmlHandle TiXmlHandle::FirstChild() const
{
    TiXmlNode *child = node ? const_cast<TiXmlNode *>(node->FirstChild()) : 0;
    if (!child)
        return TiXmlHandle(0);
    return TiXmlHandle(child);
}

TiXmlHandle TiXmlHandle::FirstChildElement() const
{
    const TiXmlNode *child = node ? node->FirstChildElement() : 0;
    TiXmlNode *result = const_cast<TiXmlNode *>(child);
    if (!result)
        return TiXmlHandle(0);
    return TiXmlHandle(result);
}

TiXmlHandle TiXmlHandle::FirstChildElement(const char *name) const
{
    const TiXmlNode *child = node ? node->FirstChildElement(name) : 0;
    TiXmlNode *result = const_cast<TiXmlNode *>(child);
    if (!result)
        return TiXmlHandle(0);
    return TiXmlHandle(result);
}

TiXmlHandle TiXmlHandle::FirstChild(const char *name) const
{
    TiXmlNode *child = node ? const_cast<TiXmlNode *>(node->FirstChild(name)) : 0;
    if (!child)
        return TiXmlHandle(0);
    return TiXmlHandle(child);
}

const TiXmlAttribute *TiXmlAttribute::Previous() const
{
    if (prev->value.empty() && prev->name.empty())
        return 0;
    return prev;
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

bool TiXmlDocument::SaveFile() const
{
    return SaveFile(value.c_str());
}

// WBRE_WIP _ZNK13TiXmlDocument8SaveFileEPKc: needed for tail-call in SaveFile()
bool TiXmlDocument::SaveFile(const char *filename) const
{
    FILE *file = fopen(filename, "w");
    bool result = false;
    if (file)
    {
        result = SaveFile(file);
        fclose(file);
    }
    return result;
}

bool TiXmlDeclaration::Accept(TiXmlVisitor *visitor) const
{
    return visitor->Visit(*this);
}

// WBRE_WIP _ZNK16TiXmlDeclaration6CopyToEPS_: needed by matching operator=; 4B register scheduling diff
void TiXmlDeclaration::CopyTo(TiXmlDeclaration *other) const
{
    const char *s = value.c_str();
    other->value.assign(s, strlen(s));
    other->userData = userData;
    other->cursor = cursor;
    other->version.assign(version.c_str(), version.size());
    other->encoding.assign(encoding.c_str(), encoding.size());
    other->standalone.assign(standalone.c_str(), standalone.size());
}

TiXmlDeclaration &TiXmlDeclaration::operator=(const TiXmlDeclaration &copy)
{
    TiXmlDeclaration *node = static_cast<TiXmlDeclaration *>(firstChild);
    while (node)
    {
        TiXmlDeclaration *next = static_cast<TiXmlDeclaration *>(node->next);
        delete node;
        node = next;
    }
    firstChild = 0;
    lastChild = 0;
    copy.CopyTo(this);
    return *this;
}

bool TiXmlUnknown::Accept(TiXmlVisitor *visitor) const
{
    return visitor->Visit(*this);
}

int TiXmlAttribute::QueryIntValue(int *ival) const
{
    return (sscanf(value.c_str(), "%d", ival) != 1) * 2;
}

int TiXmlAttribute::QueryDoubleValue(double *dval) const
{
    return (sscanf(value.c_str(), "%lf", dval) != 1) * 2;
}

TiXmlString::Rep TiXmlString::nullrep_ = {0, 0, {}};

TiXmlString operator+(const TiXmlString &lhs, const TiXmlString &rhs)
{
    TiXmlString result;
    result.reserve(rhs.size() + lhs.size());
    result.append(lhs.c_str(), lhs.size());
    result.append(rhs.c_str(), rhs.size());
    return result;
}

TiXmlString operator+(const TiXmlString &lhs, const char *rhs)
{
    TiXmlString result;
    unsigned long len = strlen(rhs);
    result.reserve(len + lhs.size());
    result.append(lhs.c_str(), lhs.size());
    result.append(rhs, len);
    return result;
}

TiXmlString operator+(const char *lhs, const TiXmlString &rhs)
{
    TiXmlString result;
    unsigned long len = strlen(lhs);
    result.reserve(len + rhs.size());
    result.append(lhs, len);
    result.append(rhs.c_str(), rhs.size());
    return result;
}

const TiXmlNode *TiXmlNode::FirstChild(const char *name) const
{
    for (const TiXmlNode *node = firstChild; node; node = node->next)
    {
        if (strcmp(node->value.c_str(), name) == 0)
            return node;
    }
    return 0;
}

const TiXmlNode *TiXmlNode::LastChild(const char *name) const
{
    for (const TiXmlNode *node = lastChild; node; node = node->prev)
    {
        if (strcmp(node->value.c_str(), name) == 0)
            return node;
    }
    return 0;
}

const TiXmlNode *TiXmlNode::NextSibling(const char *name) const
{
    for (const TiXmlNode *node = next; node; node = node->next)
    {
        if (strcmp(node->value.c_str(), name) == 0)
            return node;
    }
    return 0;
}

TiXmlAttributeSet::TiXmlAttributeSet()
{
    sentinel.next = &sentinel;
    sentinel.prev = &sentinel;
}

TiXmlAttribute *TiXmlAttributeSet::Find(const char *name) const
{
    for (TiXmlAttribute *node = sentinel.next; node != &sentinel; node = node->next)
    {
        if (strcmp(node->name.c_str(), name) == 0)
            return node;
    }
    return 0;
}

void TiXmlAttributeSet::Add(TiXmlAttribute *addMe)
{
    if (Find(addMe->Name()))
        __assert_fail("!Find( addMe->Name() )", __FILE__, __LINE__,
                      "void TiXmlAttributeSet::Add(TiXmlAttribute*)");
    addMe->next = &sentinel;
    addMe->prev = sentinel.prev;
    sentinel.prev->next = addMe;
    sentinel.prev = addMe;
}

void TiXmlAttributeSet::Remove(TiXmlAttribute *attribute)
{
    for (TiXmlAttribute *node = sentinel.next; node != &sentinel; node = node->next)
    {
        if (node == attribute)
        {
            node->prev->next = node->next;
            node->next->prev = node->prev;
            node->next = 0;
            node->prev = 0;
            return;
        }
    }
    assert(0);
}

const TiXmlAttribute *TiXmlAttribute::Next() const
{
    // We are using knowledge of the sentinel. The sentinel
    // have a value or name.
    if (next->value.empty() && next->name.empty())
        return 0;
    return next;
}

// WBRE_WIP _ZNK12TiXmlElement5PrintEP8_IO_FILEi: matches with -fno-builtin on this TU (keeps fprintf(f, "    ") as
// __fprintf_chk); needed here so TiXmlElement's vtable is emitted and FirstChildElement isn't speculatively devirtualized
void TiXmlElement::Print(FILE *cfile, int depth) const
{
    int i;
    TIXML_ASSERT(cfile, "cfile", 805);
    for (i = 0; i < depth; i++)
    {
        fprintf(cfile, "    ");
    }

    fprintf(cfile, "<%s", value.c_str());

    const TiXmlAttribute *attrib;
    for (attrib = attributeSet.First(); attrib; attrib = attrib->Next())
    {
        fprintf(cfile, " ");
        attrib->Print(cfile, depth);
    }

    TiXmlNode *node;
    if (!firstChild)
    {
        fprintf(cfile, " />");
    }
    else if (firstChild == lastChild && firstChild->ToText())
    {
        fprintf(cfile, ">");
        firstChild->Print(cfile, depth + 1);
        fprintf(cfile, "</%s>", value.c_str());
    }
    else
    {
        fprintf(cfile, ">");

        for (node = firstChild; node; node = node->next)
        {
            if (!node->ToText())
            {
                fprintf(cfile, "\n");
            }
            node->Print(cfile, depth + 1);
        }
        fprintf(cfile, "\n");
        for (i = 0; i < depth; ++i)
        {
            fprintf(cfile, "    ");
        }
        fprintf(cfile, "</%s>", value.c_str());
    }
}
