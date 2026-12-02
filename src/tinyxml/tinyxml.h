// TinyXML 2.5/2.6 (zlib licence), non-STL build (TiXmlString). Only what the
// reconstructed functions need; layout verified against the binary.
#ifndef WBRE_TINYXML_H
#define WBRE_TINYXML_H

#include <cstdio>
#include <cctype>
#include <cstring>

class TiXmlDocument;
class TiXmlElement;
class TiXmlComment;
class TiXmlText;
class TiXmlUnknown;
class TiXmlDeclaration;
class TiXmlAttribute;
class TiXmlAttributeSet;
class TiXmlVisitor;
class TiXmlParsingData;

enum TiXmlEncoding
{
    TIXML_ENCODING_UNKNOWN,
    TIXML_ENCODING_UTF8,
    TIXML_ENCODING_LEGACY
};

enum XMLError
{
    TIXML_NO_ERROR = 0,
    TIXML_ERROR,
    TIXML_ERROR_ID_TAG,
    TIXML_ERROR_ID_ATTRIBUTE,
    TIXML_ERROR_ID_TEXT,
    TIXML_ERROR_ID_COMMENT,
    TIXML_ERROR_ID_DECLARATION,
    TIXML_ERROR_ID_UNKNOWN,
    TIXML_ERROR_PARSING_ELEMENT,
    TIXML_ERROR_PARSING_UNKNOWN,
    TIXML_ERROR_PARSING_COMMENT,
    TIXML_ERROR_PARSING_DECLARATION,
    TIXML_ERROR_PARSING_TEXT,
    TIXML_ERROR_PARSING_ATTRIBUTE
};

class TiXmlString
{
  public:
    TiXmlString() : rep_(&nullrep_) {}
    bool empty() const
    {
        return rep_->size == 0;
    }
    unsigned long size() const
    {
        return rep_->size;
    }
    const char *c_str() const
    {
        return rep_->str;
    }
    TiXmlString &operator=(const char *copy)
    {
        assign(copy, strlen(copy));
        return *this;
    }
    TiXmlString &operator+=(const TiXmlString &other)
    {
        append(other.c_str(), other.size());
        return *this;
    }
    TiXmlString &operator+=(const char *s)
    {
        append(s, strlen(s));
        return *this;
    }
    TiXmlString &operator+=(char c)
    {
        append(&c, 1);
        return *this;
    }
    void assign(const char *copy, unsigned long len);
    void append(const char *str, unsigned long len);
    void reserve(unsigned long newCap);
    ~TiXmlString()
    {
        if (rep_ && rep_ != &nullrep_)
            delete[] rep_;
    }

  private:
    struct Rep
    {
        unsigned long size, capacity;
        char str[1];
    };
    static Rep nullrep_;
    Rep *rep_;
};

struct TiXmlCursor
{
    TiXmlCursor()
    {
        row = col = -1;
    }
    int row;
    int col;
};

class TiXmlBase
{
  public:
    TiXmlBase()
    {
        userData = 0;
    }
    virtual ~TiXmlBase() {}
    virtual void Print(FILE *cfile, int depth) const = 0;
    virtual const char *Parse(const char *p, TiXmlParsingData *data, TiXmlEncoding encoding) = 0;
    static int IsAlpha(unsigned char anyByte, TiXmlEncoding encoding);
    static int IsAlphaNum(unsigned char anyByte, TiXmlEncoding encoding);
    static const char *SkipWhiteSpace(const char *p, TiXmlEncoding encoding);
    static bool StringEqual(const char *p, const char *tag, bool ignoreCase, TiXmlEncoding encoding);
    static void EncodeString(const TiXmlString &str, TiXmlString *out);
    static const char *GetEntity(const char *in, char *value, int *length, TiXmlEncoding encoding);
    static void ConvertUTF32ToUTF8(unsigned int input, char *output, int *length);
    static const char *ReadName(const char *p, TiXmlString *name, TiXmlEncoding encoding);
    static const char *ReadText(const char *in, TiXmlString *text, bool ignoreWhiteSpace, const char *endTag,
                                bool ignoreCase, TiXmlEncoding encoding);
    static bool IsWhiteSpace(char c)
    {
        return isspace((unsigned char)c) || c == '\n' || c == '\r';
    }
    static const char *GetChar(const char *p, char *_value, int *length, TiXmlEncoding encoding);
    static const int utf8ByteTable[256];
    static bool condenseWhiteSpace;

  protected:
    friend class TiXmlElement;
    struct Entity
    {
        const char *str;
        unsigned int strLength;
        char chr;
    };
    enum
    {
        NUM_ENTITY = 5,
        MAX_ENTITY_LENGTH = 6
    };
    static Entity entity[NUM_ENTITY];
    TiXmlCursor cursor;
    void *userData;
};

class TiXmlParsingData
{
  public:
    TiXmlParsingData()
    {
        cursor.row = -1;
        cursor.col = -1;
    }
    void Stamp(const char *now, TiXmlEncoding encoding);

    TiXmlCursor cursor;
    const char *stamp;
    int tabsize;
};

class TiXmlNode : public TiXmlBase
{
  public:
    friend class TiXmlElement;
    virtual const TiXmlDocument *ToDocument() const
    {
        return 0;
    }
    virtual const TiXmlElement *ToElement() const
    {
        return 0;
    }
    virtual const TiXmlComment *ToComment() const
    {
        return 0;
    }
    virtual const TiXmlUnknown *ToUnknown() const
    {
        return 0;
    }
    virtual const TiXmlText *ToText() const
    {
        return 0;
    }
    virtual const TiXmlDeclaration *ToDeclaration() const
    {
        return 0;
    }
    virtual TiXmlDocument *ToDocument()
    {
        return 0;
    }
    virtual TiXmlElement *ToElement()
    {
        return 0;
    }
    virtual TiXmlComment *ToComment()
    {
        return 0;
    }
    virtual TiXmlUnknown *ToUnknown()
    {
        return 0;
    }
    virtual TiXmlText *ToText()
    {
        return 0;
    }
    virtual TiXmlDeclaration *ToDeclaration()
    {
        return 0;
    }
    virtual TiXmlNode *Clone() const;
    virtual bool Accept(TiXmlVisitor *visitor) const;
    const TiXmlNode *FirstChild() const
    {
        return firstChild;
    }
    const TiXmlNode *LastChild() const
    {
        return lastChild;
    }
    const TiXmlNode *NextSibling() const
    {
        return next;
    }
    const TiXmlNode *PreviousSibling() const
    {
        return prev;
    }
    const char *Value() const
    {
        return value.c_str();
    }
    const TiXmlElement *FirstChildElement() const;
    const TiXmlElement *FirstChildElement(const char *name) const;
    const TiXmlElement *NextSiblingElement() const;
    const TiXmlElement *NextSiblingElement(const char *name) const;
    const TiXmlNode *IterateChildren(const TiXmlNode *previous) const;
    TiXmlDocument *GetDocument() const;
    void CopyTo(TiXmlNode *other) const;
    void Clear();
    const TiXmlNode *FirstChild(const char *name) const;
    const TiXmlNode *LastChild(const char *name) const;
    const TiXmlNode *NextSibling(const char *name) const;
    virtual ~TiXmlNode();

  protected:
    TiXmlNode *parent; // 0x18
    int type;          // 0x20
    TiXmlNode *firstChild;
    TiXmlNode *lastChild;
    TiXmlString value;
    TiXmlNode *prev;
    TiXmlNode *next; // 0x48
};

class TiXmlAttribute : public TiXmlBase
{
  public:
    friend class TiXmlElement;
    friend class TiXmlAttributeSet;
    TiXmlAttribute()
    {
        document = 0;
        prev = next = 0;
    }
    const TiXmlAttribute *Next() const;
    const TiXmlAttribute *Previous() const;
    void Print(FILE *cfile, int depth) const
    {
        Print(cfile, depth, 0);
    }
    void Print(FILE *cfile, int depth, TiXmlString *str) const;
    virtual const char *Parse(const char *p, TiXmlParsingData *data, TiXmlEncoding encoding);
    int IntValue() const;
    double DoubleValue() const;
    int QueryIntValue(int *value) const;
    int QueryDoubleValue(double *value) const;
    void SetIntValue(int value);
    void SetDoubleValue(double value);
    TiXmlDocument *GetDocument() const
    {
        return document;
    }
    const char *Name() const
    {
        return name.c_str();
    }
    ~TiXmlAttribute();

  private:
    TiXmlDocument *document; // 0x18
    TiXmlString name;        // 0x20
    TiXmlString value;       // 0x28
    TiXmlAttribute *prev;    // 0x30
    TiXmlAttribute *next;    // 0x38
};

class TiXmlAttributeSet
{
  public:
    TiXmlAttributeSet();
    ~TiXmlAttributeSet();
    TiXmlAttribute *Find(const char *name) const;
    TiXmlAttribute *FindOrCreate(const char *name);
    void Add(TiXmlAttribute *attribute);
    void Remove(TiXmlAttribute *attribute);

  private:
    TiXmlAttribute sentinel; // 0x00
    friend class TiXmlElement;
};

class TiXmlVisitor
{
  public:
    virtual ~TiXmlVisitor() {}
    virtual bool VisitEnter(const TiXmlDocument &doc);
    virtual bool VisitExit(const TiXmlDocument &doc);
    virtual bool VisitEnter(const TiXmlElement &element, const TiXmlAttribute *attribute);
    virtual bool VisitExit(const TiXmlElement &element);
    virtual bool Visit(const TiXmlDeclaration &declaration);
    virtual bool Visit(const TiXmlText &text);
    virtual bool Visit(const TiXmlComment &comment);
    virtual bool Visit(const TiXmlUnknown &unknown);
};

class TiXmlElement : public TiXmlNode
{
  public:
    TiXmlElement(const char *name);
    virtual const TiXmlElement *ToElement() const
    {
        return this;
    }
    TiXmlElement *ToElement()
    {
        return this;
    }
    virtual void Print(FILE *cfile, int depth) const;
    virtual const char *Parse(const char *p, TiXmlParsingData *data, TiXmlEncoding encoding);
    void ClearThis();
    ~TiXmlElement();
    TiXmlElement &operator=(const TiXmlElement &copy);
    const char *GetText() const;
    const char *Attribute(const char *name) const;
    void SetAttribute(const char *name, const char *value);
    void SetAttribute(const char *name, int value);
    void SetDoubleAttribute(const char *name, double value);
    void RemoveAttribute(const char *name);
    void CopyTo(TiXmlElement *other) const;
    virtual TiXmlNode *Clone() const;
    virtual bool Accept(TiXmlVisitor *visitor) const;

  private:
    TiXmlAttributeSet attributeSet; // 0x50
};

class TiXmlDocument : public TiXmlNode
{
  public:
    virtual const TiXmlDocument *ToDocument() const
    {
        return this;
    }
    TiXmlDocument *ToDocument()
    {
        return this;
    }
    bool LoadFile(TiXmlEncoding encoding = TIXML_ENCODING_UNKNOWN);
    bool LoadFile(const char *filename, TiXmlEncoding encoding = TIXML_ENCODING_UNKNOWN);
    bool SaveFile() const;
    bool SaveFile(const char *filename) const;
    bool SaveFile(FILE *file) const;
    void SetError(int err, const char *p, TiXmlParsingData *data, TiXmlEncoding encoding);
    ~TiXmlDocument() {}

  private:
    bool error;            // 0x50
    int errorId;           // 0x54
    TiXmlString errorDesc; // 0x58
};

class TiXmlComment : public TiXmlNode
{
  public:
    virtual const TiXmlComment *ToComment() const
    {
        return this;
    }
    TiXmlComment *ToComment()
    {
        return this;
    }
    virtual void Print(FILE *cfile, int depth) const;
    virtual const char *Parse(const char *p, TiXmlParsingData *data, TiXmlEncoding encoding);
    bool Accept(TiXmlVisitor *visitor) const;
    ~TiXmlComment() {}
};

class TiXmlText : public TiXmlNode
{
  public:
    virtual const TiXmlText *ToText() const
    {
        return this;
    }
    TiXmlText *ToText()
    {
        return this;
    }
    virtual void Print(FILE *cfile, int depth) const;
    bool Accept(TiXmlVisitor *visitor) const;
    bool isBlank; // 0x50
    ~TiXmlText() {}
};

class TiXmlUnknown : public TiXmlNode
{
  public:
    virtual const TiXmlUnknown *ToUnknown() const
    {
        return this;
    }
    TiXmlUnknown *ToUnknown()
    {
        return this;
    }
    virtual const char *Parse(const char *p, TiXmlParsingData *data, TiXmlEncoding encoding);
    bool Accept(TiXmlVisitor *visitor) const;
    ~TiXmlUnknown() {}
};

// WBRE_WIP _ZN16TiXmlDeclarationD1Ev: compiler branch ordering for TiXmlString member destruction
// WBRE_WIP _ZN16TiXmlDeclarationD0Ev: same as D1 (compiler branch ordering)
// WBRE_WIP _ZN16TiXmlDeclarationD2Ev: same as D1 (merged for trivial base dtor)
class TiXmlDeclaration : public TiXmlNode
{
  public:
    virtual const TiXmlDeclaration *ToDeclaration() const
    {
        return this;
    }
    TiXmlDeclaration *ToDeclaration()
    {
        return this;
    }
    virtual void Print(FILE *cfile, int depth) const
    {
        Print(cfile, depth, 0);
    }
    virtual TiXmlNode *Clone() const;
    virtual bool Accept(TiXmlVisitor *visitor) const;
    virtual void Print(FILE *cfile, int depth, TiXmlString *str) const;
    void CopyTo(TiXmlDeclaration *other) const;
    TiXmlDeclaration &operator=(const TiXmlDeclaration &copy);
    ~TiXmlDeclaration() {}

  private:
    TiXmlString version;    // 0x50
    TiXmlString encoding;   // 0x58
    TiXmlString standalone; // 0x60
};

class TiXmlHandle
{
  public:
    TiXmlHandle() : node(0) {}
    TiXmlHandle(TiXmlNode *_node) : node(_node) {}
    TiXmlHandle(const TiXmlHandle &ref) : node(ref.node) {}
    TiXmlHandle FirstChild() const;
    TiXmlHandle FirstChild(const char *name) const;
    TiXmlHandle FirstChildElement() const;
    TiXmlHandle FirstChildElement(const char *name) const;
    TiXmlHandle Child(int index) const;
    TiXmlHandle ChildElement(int index) const;
    TiXmlHandle ChildElement(const char *name, int index) const;
    TiXmlNode *ToNode() const
    {
        return node;
    }
    TiXmlElement *ToElement() const;

  private:
    TiXmlNode *node;
};

// WBRE_WIP _ZN12TiXmlPrinterD1Ev: GCC branch reordering in inlined TiXmlString dtor
// WBRE_WIP _ZN12TiXmlPrinterD0Ev: same as D1
// WBRE_WIP _ZN12TiXmlPrinterD2Ev: same as D1
class TiXmlPrinter : public TiXmlVisitor
{
  public:
    bool VisitEnter(const TiXmlDocument &doc);
    bool VisitExit(const TiXmlDocument &doc);
    bool VisitEnter(const TiXmlElement &element, TiXmlAttribute const *firstAttribute);
    bool VisitExit(const TiXmlElement &element);
    bool Visit(const TiXmlDeclaration &declaration);
    bool Visit(const TiXmlText &text);
    bool Visit(const TiXmlComment &comment);
    bool Visit(const TiXmlUnknown &unknown);
    ~TiXmlPrinter() {}

  private:
    int depth; // 0x8
    bool firstIndent;
    TiXmlString str;
    TiXmlString lineBreak;
    TiXmlString indent;
};

#endif
