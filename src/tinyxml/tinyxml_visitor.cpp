#include "tinyxml.h"

inline bool TiXmlVisitor::VisitEnter(const TiXmlDocument &doc)
{
    return true;
}
inline bool TiXmlVisitor::VisitExit(const TiXmlDocument &doc)
{
    return true;
}
inline bool TiXmlVisitor::VisitEnter(const TiXmlElement &element, const TiXmlAttribute *attribute)
{
    return true;
}
inline bool TiXmlVisitor::VisitExit(const TiXmlElement &element)
{
    return true;
}
inline bool TiXmlVisitor::Visit(const TiXmlDeclaration &declaration)
{
    return true;
}
inline bool TiXmlVisitor::Visit(const TiXmlText &text)
{
    return true;
}
inline bool TiXmlVisitor::Visit(const TiXmlComment &comment)
{
    return true;
}
inline bool TiXmlVisitor::Visit(const TiXmlUnknown &unknown)
{
    return true;
}
