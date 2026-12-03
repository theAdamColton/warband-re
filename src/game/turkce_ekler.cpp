#include "../../include/turkce_ekler.h"

rglString TurkceEkler::ekle_sahis3_tekil(const rglString &s)
{
    rglString sesli = iyelikEkiSeslisiStr(s);
    rglString harf = harfSertlesmesiOlur(s) ? "t" : "d";
    return harf + sesli + "r";
}
