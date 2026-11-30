// TinyXML 2.5/2.6 (zlib licence), non-STL build (TiXmlString). Only what the
// reconstructed functions need; layout verified against the binary.
#ifndef WBRE_TINYXML_H
#define WBRE_TINYXML_H

#include <cstdio>

class TiXmlDocument;
class TiXmlElement;
class TiXmlParsingData;
enum TiXmlEncoding
{
    TIXML_ENCODING_UNKNOWN,
    TIXML_ENCODING_UTF8,
    TIXML_ENCODING_LEGACY
};

class TiXmlString
{
  public:
    bool empty() const
    {
        return rep_->size == 0;
    }

  private:
    struct Rep
    {
        unsigned long size, capacity;
        char str[1];
    };
    Rep *rep_;
};

class TiXmlBase
{
  public:
    virtual ~TiXmlBase() {}
    virtual void Print(FILE *cfile, int depth) const = 0;
    virtual const char *Parse(const char *p, TiXmlParsingData *data, TiXmlEncoding encoding) = 0;
    static int IsAlpha(unsigned char anyByte, TiXmlEncoding encoding);

  protected:
    int row_, col_; // TiXmlCursor location
    void *userData;
};

class TiXmlNode : public TiXmlBase
{
  public:
    virtual const TiXmlDocument *ToDocument() const
    {
        return 0;
    }
    virtual const TiXmlElement *ToElement() const
    {
        return 0;
    }
    const TiXmlNode *FirstChild() const
    {
        return firstChild;
    }
    const TiXmlNode *NextSibling() const
    {
        return next;
    }
    const TiXmlElement *FirstChildElement() const;

  protected:
    TiXmlNode *parent; // 0x18
    int type;          // 0x20
    TiXmlNode *firstChild;
    TiXmlNode *lastChild;
    TiXmlString value;
    TiXmlNode *prev;
    TiXmlNode *next; // 0x48
};

// Overrides matter for codegen: with only TiXmlNode::ToElement visible GCC
// speculatively devirtualises calls to it; the original TU saw these too.
class TiXmlElement : public TiXmlNode
{
  public:
    virtual const TiXmlElement *ToElement() const
    {
        return this;
    }
};

class TiXmlDocument : public TiXmlNode
{
  public:
    virtual const TiXmlDocument *ToDocument() const
    {
        return this;
    }
};

class TiXmlAttribute : public TiXmlBase
{
  public:
    const TiXmlAttribute *Next() const;

  private:
    TiXmlDocument *document; // 0x18
    TiXmlString name;        // 0x20
    TiXmlString value;       // 0x28
    TiXmlAttribute *prev;
    TiXmlAttribute *next; // 0x38
};

#endif
