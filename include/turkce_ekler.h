// TurkceEkler: Turkish suffix vowel harmony helpers. The first member is an
// rglString that the query methods operate on via `this`; the static members
// hold the reference vowels for comparison.

#ifndef WBRE_TURKCE_EKLER_H
#define WBRE_TURKCE_EKLER_H

#include "../src/rgl/rgl_string.h"

class TurkceEkler
{
  public:
    rglString m_0; // 0x00

    char harfUnlu(const rglString &s);
    char harfUnluInce(const rglString &s);
    char harfUnluKalin(const rglString &s);
    TurkceEkler *iyelikEkiSeslisi(const rglString &s);
    void iyelikEkiSeslisiStr(const rglString &s);

  private:
    static rglString o_;
    static rglString u_;
    static rglString i_;
};

#endif
