#include "tinyxml.h"

bool TiXmlPrinter::VisitEnter(const TiXmlDocument &doc)
{
    return true;
}

bool TiXmlPrinter::VisitExit(const TiXmlDocument &doc)
{
    return true;
}

bool TiXmlPrinter::Visit(const TiXmlDeclaration &declaration)
{
    for (int i = 0; i < depth; i++)
        str += lineBreak;
    declaration.Print(0, 0, &str);
    str += indent;
    return true;
}
