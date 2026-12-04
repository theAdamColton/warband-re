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

// WBRE_EQUIV _ZN11TurkceEkler12sonu_yumusatER9rglString: GCC omits the redundant `mov ebp,1` before the shared success epilogue (it knows bpl==1 there), so the return-value materialisation and block merging differ.
bool TurkceEkler::sonu_yumusat(rglString &s)
{
    int len = s.length;
    if (len <= 1)
        return false;
    rglString son = s.get_substring(len - 2, len);
    if (!son.same_as(c_))
    {
        if (s[len - 1] == 'p')
            s[len - 1] = 'b';
        else if (s[len - 1] == 't')
            s[len - 1] = 'd';
        else if (s[len - 1] == 'k')
        {
            s[len - 1] = 0;
            s.append(g_);
        }
        else
            return false;
    }
    else
    {
        s[len - 2] = 'c';
        s[len - 1] = 0;
    }
    return true;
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

rglString TurkceEkler::ekle_sahis2_tekil(const rglString &s)
{
    rglString sesli = iyelikEkiSeslisiStr(s);
    return rglString("s") + sesli + "m";
}

rglString TurkceEkler::sonUnlu(const rglString &s)
{
    if (s == "")
        return "";
    rglString last = sonHarf(s);
    if (harfUnlu(last))
        return last;
    rglString rest = s.get_substring(0, s.length - last.length);
    return sonUnlu(rest);
}

static void ekle_hal_ince(rglString &out, const rglString &s)
{
    rglString ek = TurkceEkler::harfSertlesmesiOlur(s) ? "te" : "de";
    out.append(ek);
}

static void ekle_hal_kalin(rglString &out, const rglString &s)
{
    rglString ek = TurkceEkler::harfSertlesmesiOlur(s) ? "ta" : "da";
    out.append(ek);
}

rglString TurkceEkler::eklehal_de(const rglString &s)
{
    rglString harf = sonHarf(s);
    rglString unlu = sonUnlu(s);
    rglString out = "";
    if (harfUnluInce(harf))
        out = "n";
    if (harfUnluInce(unlu))
        ekle_hal_ince(out, s);
    else
        ekle_hal_kalin(out, s);
    return out;
}
