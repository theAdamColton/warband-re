#include "../../include/turkce_ekler.h"

rglString TurkceEkler::ekle_sahis3_tekil(const rglString &s)
{
    rglString sesli = iyelikEkiSeslisiStr(s);
    rglString harf = harfSertlesmesiOlur(s) ? "t" : "d";
    return harf + sesli + "r";
}

rglString TurkceEkler::ekle_iyelik1_tekil(const rglString &s)
{
    rglString harf = sonHarf(s);
    if (harfUnlu(harf))
        return "m";
    if (harfUnluInce(sonUnlu(s)))
        return "im";
    return i_ + "m";
}

rglString TurkceEkler::ekle_iyelik2_tekil(const rglString &s)
{
    rglString harf = sonHarf(s);
    if (harfUnlu(harf))
        return "n";
    if (harfUnluInce(sonUnlu(s)))
        return "in";
    return i_ + "n";
}
