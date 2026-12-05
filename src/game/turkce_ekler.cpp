#include "../../include/turkce_ekler.h"

bool TurkceEkler::harfUnlu(const rglString &s)
{
    if (harfUnluInce(s))
        return true;
    return harfUnluKalin(s);
}

// WBRE_EQUIV _ZN11TurkceEkler12harfUnluInceERK9rglString: GCC block ordering differs (the shared `return true` cleanup block is laid out inline before the two-character check instead of out-of-line after it), though the control flow and result are identical.
bool TurkceEkler::harfUnluInce(const rglString &s)
{
    rglString ince[2] = {"e", "i"};
    int len = s.length;
    rglString last = s.get_substring(len - 1, len);
    if (!last.same_as(ince[0]))
    {
        if (!last.same_as(ince[1]))
        {
            rglString last2 = s.get_substring(len - 2, len);
            return last2.same_as(o_) || last2.same_as(u_);
        }
    }
    return true;
}

// WBRE_EQUIV _ZN11TurkceEkler11harfUnluDuzERK9rglString: GCC emits the loop-termination pointer compare with reversed operand order (`cmp end, p` vs `cmp p, end`); control flow and result are identical.
bool TurkceEkler::harfUnluDuz(const rglString &s)
{
    rglString duz[3] = {"a", "e", "i"};
    int len = s.length;
    rglString last = s.get_substring(len - 1, len);
    for (rglString *p = duz; p != duz + 3; ++p)
    {
        if (last.same_as(*p))
            return true;
    }
    rglString last2 = s.get_substring(len - 2, len);
    return last2.same_as(i_);
}

// WBRE_EQUIV _ZN11TurkceEkler13harfUnluKalinERK9rglString: GCC canonicalises the loop-termination pointer compare with reversed operand order (`cmp p, end` vs `cmp end, p`) and lays out the exception cleanup labels differently; control flow and result are identical.
bool TurkceEkler::harfUnluKalin(const rglString &s)
{
    rglString kalin[3] = {"a", "o", "u"};
    int len = s.length;
    rglString last = s.get_substring(len - 1, len);
    rglString *p = kalin;
    do
    {
        if (last.same_as(*p))
            return true;
        ++p;
    } while (p != kalin + 3);
    rglString last2 = s.get_substring(len - 2, len);
    return last2.same_as(i_);
}

// WBRE_EQUIV _ZN11TurkceEkler16iyelikEkiSeslisiERK9rglString: GCC turns the call into a tail call and omits the stack canary (no protected locals); the callee receives identical arguments (rdi=this, rsi=s) and the return value is identical.
TurkceEkler *TurkceEkler::iyelikEkiSeslisi(const rglString &s)
{
    // The original call passes the visible arguments straight through (no
    // temporary for the ignored return value), so retype the call to match.
    typedef void (*str_fn)(TurkceEkler *, const rglString &);
    reinterpret_cast<str_fn>(&TurkceEkler::iyelikEkiSeslisiStr)(this, s);
    return this;
}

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

rglString TurkceEkler::ekle_iyelik1_cogul(const rglString &s)
{
    rglString sesli = iyelikEkiSeslisiStr(s);
    if (harfUnlu(sonHarf(s)))
        return rglString("m") + sesli + "z";
    return sesli + "m" + sesli + "z";
}

rglString TurkceEkler::ekle_iyelik2_cogul(const rglString &s)
{
    rglString sesli = iyelikEkiSeslisiStr(s);
    if (harfUnlu(sonHarf(s)))
        return rglString("n") + sesli + "z";
    return sesli + "n" + sesli + "z";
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

rglString TurkceEkler::ekle_sahis2_cogul(const rglString &s)
{
    rglString sesli = iyelikEkiSeslisiStr(s);
    return rglString("s") + sesli + "n" + sesli + "z";
}

rglString TurkceEkler::sonHarf(const rglString &s)
{
    int len = s.length;
    if (len > 1)
    {
        rglString son = s.get_substring(len - 2, len);
        if (son.same_as(c_))
            return c_;
        if (son.same_as(g_))
            return g_;
        if (son.same_as(i_))
            return i_;
        if (son.same_as(o_))
            return o_;
        if (son.same_as(s_))
            return s_;
        if (son.same_as(u_))
            return u_;
    }
    return s.get_substring(len - 1, len);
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

rglString TurkceEkler::sonUnsuz(const rglString &s)
{
    if (s == "")
        return "";
    rglString last = sonHarf(s);
    if (!harfUnlu(last))
        return last;
    rglString rest = s.get_substring(0, s.length - last.length);
    return sonUnsuz(rest);
}

// WBRE_EQUIV _ZN11TurkceEkler11kaynastirmaERK9rglStringS2_: GCC lays blocks out differently (branch polarity, bool kept in registers vs ebp, push order/frame size) though the control flow is identical.
rglString TurkceEkler::kaynastirma(const rglString &s1, const rglString &s2)
{
    bool ok = s2 != "";
    if (ok)
    {
        rglString last = sonHarf(s1);
        ok = harfUnlu(last);
        if (ok)
        {
            rglString first = ilkHarf(s2);
            ok = harfUnlu(first);
        }
    }
    if (ok)
        return "y";
    return "";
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

rglString TurkceEkler::iyelikEkiSeslisiStr(const rglString &s)
{
    rglString unlu = sonUnlu(s);
    if (harfUnluYuvarlak(unlu))
    {
        if (harfUnluInce(unlu))
            return u_;
        return "u";
    }
    if (harfUnluInce(unlu))
        return "i";
    return i_;
}

rglString TurkceEkler::eklehal_e(const rglString &s)
{
    rglString harf = harfUnluInce(sonUnlu(s)) ? "e" : "a";
    return kaynastirma(s, harf) + harf;
}

// WBRE_EQUIV _ZN11TurkceEkler18ekle_iyelik3_tekilERK9rglString: GCC reuses the (already destroyed) `harf` stack slot for the "s" temporary here, so the frame is 0x148 instead of 0x1e8; the calls, their order and the returned string are identical.
rglString TurkceEkler::ekle_iyelik3_tekil(const rglString &s)
{
    rglString sesli = iyelikEkiSeslisiStr(s);
    bool unlu;
    {
        rglString harf = sonHarf(s);
        unlu = harfUnlu(harf);
    }
    if (unlu)
    {
        rglString t = "s";
        return sesli + t;
    }
    return sesli;
}

rglString TurkceEkler::eklehal_den(const rglString &s)
{
    return eklehal_de(s) + rglString("n");
}

rglString TurkceEkler::eklehal_ce(const rglString &s)
{
    rglString copy = s;
    rglString harf = sonHarf(s);
    rglString unlu = sonUnlu(s);
    rglString out;
    if (harfUnluInce(unlu))
    {
        out = harfSertlesmesiOlur(s) ? c_ : rglString("c");
        out = out + "e";
    }
    else
    {
        out = harfSertlesmesiOlur(s) ? c_ : rglString("c");
        out = out + "a";
    }
    return out;
}

rglString TurkceEkler::ekle_sahis3_cogul(const rglString &s)
{
    rglString sesli = iyelikEkiSeslisiStr(s);
    rglString harf = harfSertlesmesiOlur(s) ? "t" : "d";
    rglString unlu = harfUnluInce(sonUnlu(s)) ? "e" : "a";
    return harf + sesli + "r" + "l" + unlu + "r";
}

rglString TurkceEkler::ekle_ait(const rglString &s)
{
    rglString harf = sonHarf(s);
    rglString unlu = sonUnlu(s);
    rglString out;
    if (harfUnluInce(unlu))
    {
        out = harfUnluDuz(unlu) ? "i" : u_;
        out = out + "n";
        if (harfUnlu(harf))
        {
            rglString n = "n";
            n.append(out);
            out = n;
        }
    }
    else
    {
        out = harfUnluDuz(unlu) ? i_ : "u";
        out = out + "n";
        if (harfUnlu(harf))
        {
            rglString n = "n";
            n.append(out);
            out = n;
        }
    }
    return out;
}

// WBRE_EQUIV _ZN11TurkceEkler16harfUnluYuvarlakERK9rglString: GCC block ordering differs (the shared `return true` cleanup block is laid out inline before the two-character check instead of out-of-line after it), though the control flow and result are identical.
bool TurkceEkler::harfUnluYuvarlak(const rglString &s)
{
    rglString yuvarlak[2] = {"o", "u"};
    int len = s.length;
    rglString last = s.get_substring(len - 1, len);
    bool result;
    if (last.same_as(yuvarlak[0]) || last.same_as(yuvarlak[1]))
        result = true;
    else
    {
        rglString last2 = s.get_substring(len - 2, len);
        result = last2.same_as(o_) || last2.same_as(u_);
    }
    return result;
}

bool TurkceEkler::unlu_ile_baslar(const rglString &s)
{
    rglString ilk = ilkHarf(s);
    return harfUnlu(ilk);
}

rglString TurkceEkler::ilkHarf(const rglString &s)
{
    int len = s.length;
    if (len > 1)
    {
        rglString ilk = s.get_substring(0, 2);
        if (ilk.same_as(c_))
            return c_;
        if (ilk.same_as(g_))
            return g_;
        if (ilk.same_as(i_))
            return i_;
        if (ilk.same_as(o_))
            return o_;
        if (ilk.same_as(s_))
            return s_;
        if (ilk.same_as(u_))
            return u_;
    }
    return s.get_substring(0, 1);
}

bool TurkceEkler::harfSertlesmesiOlur(const rglString &s)
{
    rglString sertHarfler[6] = {"p", "t", "k", "s", "h", "f"};
    int len = s.length;
    rglString last = s.get_substring(len - 1, len);
    bool result = false;
    rglString *p = sertHarfler;
    do
    {
        result = last.same_as(*p);
        if (result)
            break;
        ++p;
    } while (p != sertHarfler + 6);
    if (!result)
    {
        rglString last2 = s.get_substring(len - 2, len);
        result = last2.same_as(c_);
        if (!result)
            result = last2.same_as(s_);
    }
    return result;
}

rglString TurkceEkler::ekle_cogul(const rglString &s)
{
    bool ince;
    {
        rglString unlu = sonUnlu(s);
        ince = harfUnluInce(unlu);
    }
    if (ince)
        return rglString("ler");
    return rglString("lar");
}

rglString TurkceEkler::eklehal_le(const rglString &s)
{
    rglString unlu = sonUnlu(s);
    bool ince = harfUnluInce(unlu);
    if (ince)
        return rglString("le");
    return rglString("la");
}

rglString TurkceEkler::ekle_sahis1_tekil(const rglString &s)
{
    rglString sesli = iyelikEkiSeslisiStr(s);
    rglString harf = "m";
    return sesli + harf;
}

rglString TurkceEkler::ekle_sahis1_cogul(const rglString &s)
{
    rglString sesli = iyelikEkiSeslisiStr(s);
    rglString harf = "z";
    return sesli + harf;
}

rglString TurkceEkler::eklehal_i(const rglString &s)
{
    rglString sesli = iyelikEkiSeslisiStr(s);
    rglString kayna = kaynastirma(s, sesli);
    return kayna + sesli;
}

rglString TurkceEkler::ekle_iyelik3_cogul(const rglString &s)
{
    bool ince;
    {
        rglString unlu = sonUnlu(s);
        ince = harfUnluInce(unlu);
    }
    if (ince)
        return rglString("leri");
    rglString harf = "lar";
    return harf + i_;
}
