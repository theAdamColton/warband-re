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

    static bool harfUnlu(const rglString &s);
    static bool harfUnluDuz(const rglString &s);
    static bool harfUnluInce(const rglString &s);
    static bool harfUnluYuvarlak(const rglString &s);
    static bool harfUnluKalin(const rglString &s);
    static rglString ilkHarf(const rglString &s);
    static rglString sonHarf(const rglString &s);
    static rglString sonUnlu(const rglString &s);
    static rglString sonUnsuz(const rglString &s);
    static rglString iyelikEkiSeslisi(const rglString &s);
    static rglString iyelikEkiSeslisiStr(const rglString &s);
    static bool harfSertlesmesiOlur(const rglString &s);
    static rglString ekle_sahis3_tekil(const rglString &s);
    static rglString ekle_sahis2_tekil(const rglString &s);
    static rglString ekle_sahis2_cogul(const rglString &s);
    static rglString ekle_iyelik1_tekil(const rglString &s);
    static rglString ekle_iyelik1_cogul(const rglString &s);
    static rglString ekle_iyelik2_tekil(const rglString &s);
    static rglString ekle_iyelik2_cogul(const rglString &s);
    static rglString eklehal_de(const rglString &s);
    static rglString eklehal_den(const rglString &s);
    static rglString eklehal_e(const rglString &s);
    static rglString ekle_iyelik3_tekil(const rglString &s);
    static rglString eklehal_le(const rglString &s);
    static rglString eklehal_i(const rglString &s);
    static rglString ekle_cogul(const rglString &s);
    static rglString ekle_iyelik3_cogul(const rglString &s);
    static rglString ekle_sahis1_tekil(const rglString &s);
    static rglString ekle_sahis1_cogul(const rglString &s);
    static rglString eklehal_ce(const rglString &s);
    static rglString ekle_sahis3_cogul(const rglString &s);
    static rglString ekle_ait(const rglString &s);
    static rglString kaynastirma(const rglString &s1, const rglString &s2);
    static bool unlu_ile_baslar(const rglString &s);
    static bool sonu_yumusat(rglString &s);

  private:
    static rglString c_;
    static rglString g_;
    static rglString i_;
    static rglString o_;
    static rglString s_;
    static rglString u_;
};

#endif
