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

    int harfUnlu(const rglString &s);
    int harfUnluInce(const rglString &s);
    int harfUnluKalin(const rglString &s);
    void ilkHarf(const rglString &s);
    void sonHarf(const rglString &s);
    TurkceEkler *iyelikEkiSeslisi(const rglString &s);
    void iyelikEkiSeslisiStr(const rglString &s);
    TurkceEkler *kaynastirma(const rglString &s1, const rglString &s2);
    int unlu_ile_baslar(const rglString &s);

  private:
    static rglString c_;
    static rglString g_;
    static rglString i_;
    static rglString o_;
    static rglString s_;
    static rglString u_;
};

#endif
