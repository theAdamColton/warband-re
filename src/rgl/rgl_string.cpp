// rglString: the engine's own string class.

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "rgl_string.h"
#include "rgl_snprintf.h"

#include <assert.h>

// The original's bounds asserts: expression text as written upstream, and
// the line numbers of rglString.cpp they were on.
#define RGL_STRING_ASSERT(expr, text, line)                                                                  \
    (static_cast<bool>(expr) ? void(0) : __assert_fail(text, "rglString.cpp", line, __ASSERT_FUNCTION))

void rglString::str_init()
{
    capacity = 128;
    length = 0;
    inline_storage[0] = 0;
    cursor = 0;
    data = inline_storage;
}

rglString::rglString()
{
    data = inline_storage;
    capacity = 128;
    length = 0;
    inline_storage[0] = 0;
    cursor = 0;
}

rglString::rglString(const char *other)
{
    capacity = 128;
    data = inline_storage;
    length = 0;
    inline_storage[0] = 0;
    cursor = 0;
    unsigned int len = strlen(other);
    if (len != 0)
    {
        ensure_length_discard_impl(len);
        memcpy(data, other, len + 1);
        length = len;
    }
}

rglString::rglString(const rglString &other)
{
    str_init();
    unsigned int len = other.get_length();
    if (len != 0)
    {
        ensure_length_discard_impl(len);
        memcpy(data, other.data, len + 1);
        length = len;
    }
}

rglString::~rglString()
{
    if (data != (char *)this + 24)
        free(data);
}

void rglString::read_file(struct _IO_FILE *file, unsigned int count)
{
    unsigned int n = count + 1;
    if (n != 0)
        ensure_length_discard_impl(n);
    unsigned int r = fread(data, 1, count, file);
    data[r] = 0;
    length = r;
}

char *rglString::char_p() const
{
    char *d = data;
    return d ? d : (char *)&data;
}

char *rglString::buffer_p() const
{
    return data ? data + cursor : (char *)&data;
}

char &rglString::operator[](rglUint32 i)
{
    RGL_STRING_ASSERT(i < (unsigned int)length, "i<str_length", 198);
    return data[i];
}

const char &rglString::operator[](rglUint32 i) const
{
    RGL_STRING_ASSERT(i < (unsigned int)length, "i<str_length", 204);
    return data[i];
}

rglString &rglString::operator=(const rglString &other)
{
    int len = other.length;
    if (len != 0)
    {
        ensure_length_discard_impl(len);
        memcpy(data, other.data, (unsigned int)len);
    }
    length = len;
    if (data != 0)
        data[len] = 0;
    cursor = other.cursor;
}

rglString &rglString::operator=(const char *other)
{
    int len = (int)strlen(other);
    if (len != 0)
    {
        ensure_length_discard_impl(len);
        memcpy(data, other, (unsigned int)len);
    }
    length = len;
    if (data != 0)
        data[len] = 0;
    cursor = 0;
}

bool rglString::operator==(const char *other) const
{
    if (length == 0 && *other == 0)
        return true;
    if (length == 0 || *other == 0)
        return false;
    return strcmp(data, other) == 0;
}

bool rglString::operator==(const rglString &other) const
{
    return strcmp(data, other.data) == 0;
}

bool rglString::operator!=(const char *other) const
{
    return (*this == other) ^ 1;
}

bool rglString::same_as(const rglString &other) const
{
    if (length == other.length && length != 0 && other.length != 0)
        return strcmp(data, other.data) == 0;
    return (length | other.length) == 0;
}

bool rglString::operator>(const rglString &other) const
{
    if (length == 0)
        return false;
    if (other.length == 0)
        return true;
    return strcmp(data, other.data) > 0;
}

bool rglString::operator<=(const rglString &other) const
{
    if (length == 0)
        return true;
    if (other.length == 0)
        return false;
    return strcmp(data, other.data) <= 0;
}

bool rglString::operator<(const rglString &other) const
{
    if (other.length == 0)
        return false;
    if (length == 0)
        return true;
    return strcmp(other.data, data) > 0;
}

bool rglString::operator>=(const rglString &other) const
{
    if (other.length == 0)
        return true;
    if (length == 0)
        return false;
    return strcmp(other.data, data) <= 0;
}

int rglString::begins_with(const rglString &other) const
{
    int n = other.length;
    if (n > length)
        return 0;
    for (int i = 0; i < n; i++)
        if (data[i] != other.data[i])
            return 0;
    return 1;
}

// Grows the buffer so `n` characters plus the NUL fit, copying the current
// contents; the new capacity is the larger of capacity+0x80 and 2*capacity,
// rounded so (need & ~7) + 8 bytes are allocated.
void rglString::ensure_length_impl(unsigned int n) noexcept
{
    unsigned int need = n + 1;
    if ((unsigned int)capacity >= need)
        return;
    unsigned int grow = capacity + 0x80;
    unsigned int doubled = (unsigned int)(2.0f * (float)capacity);
    if (doubled >= grow)
        grow = doubled;
    if (need < grow)
        need = grow;
    unsigned int size = (need & 0xfffffff8u) + 8;
    char *new_data = (char *)malloc(size);
    memcpy(new_data, data, length + 1);
    if (data != inline_storage)
        free(data);
    data = new_data;
    capacity = (int)size;
}

// Same growth, but the contents are not copied and length is reset: callers
// that fill the buffer themselves use this.
void rglString::ensure_length_discard_impl(unsigned int n) noexcept
{
    unsigned int need = n + 1;
    if ((unsigned int)capacity >= need)
        return;
    unsigned int grow = capacity + 0x80;
    unsigned int doubled = (unsigned int)(2.0f * (float)capacity);
    if (doubled >= grow)
        grow = doubled;
    if (need < grow)
        need = grow;
    unsigned int size = need + ((0u - need) & 7u);
    char *new_data = (char *)malloc(size);
    if (data != inline_storage)
        free(data);
    data = new_data;
    capacity = (int)size;
    length = 0;
    data[0] = 0;
}

// WBRE_EQUIV _ZN9rglString13ensure_lengthEj: identical zero-check + tail call to ensure_length_impl; GCC 5.4 inverts the branch polarity (jne-over vs je-over) and pads the layout, 21B vs 18B
void rglString::ensure_length(unsigned int n)
{
    if (n == 0)
        return;
    ensure_length_impl(n);
}

// WBRE_EQUIV _ZN9rglString21ensure_length_discardEj: identical zero-check + tail call to ensure_length_discard_impl; GCC 5.4 inverts the branch polarity (jne-over vs je-over) and pads the layout, 21B vs 18B
void rglString::ensure_length_discard(unsigned int n)
{
    if (n == 0)
        return;
    ensure_length_discard_impl(n);
}

void rglString::clear()
{
    length = 0;
    if (data != 0)
        data[0] = 0;
}

void rglString::append(const rglString &other)
{
    if (other.data == 0)
        return;
    int newlen = length + other.get_length();
    if (newlen != 0)
        ensure_length_impl(newlen);
    memcpy(data + length, other.data, other.get_length() + 1);
    length = newlen;
}

rglString rglString::operator+(const rglString &other) const
{
    rglString r;
    r = *this;
    r.append(other);
    return r;
}

void rglString::append(char c)
{
    int newlen = length + 1;
    if (newlen != 0)
        ensure_length_impl(newlen);
    data[length] = c;
    data[length + 1] = 0;
    length++;
}

void rglString::append(const int &other)
{
    char buf[16];
    sprintf(buf, "%d", other);
    append(rglString(buf));
}

rglString rglString::operator+(const int &other) const noexcept
{
    rglString r;
    r = *this;
    r.append(other);
    return r;
}

void rglString::append(const unsigned int &other)
{
    char buf[32];
    rgl_snprintf(buf, sizeof buf, "%lld", other);
    append(rglString(buf));
}

void rglString::append(const float &other)
{
    char buf[16];
    rgl_snprintf(buf, sizeof buf, "%f", other);
    append(rglString(buf));
}

void rglString::append(const long long &other)
{
    char buf[32];
    rgl_snprintf(buf, sizeof buf, "%lld", other);
    append(rglString(buf));
}

void rglString::append(const unsigned long long &other)
{
    char buf[32];
    rgl_snprintf(buf, sizeof buf, "%lu", other);
    append(rglString(buf));
}

void rglString::delete_range(int start, int count)
{
    if (start + count > length)
        count = length - start;
    for (int i = start + count; i < length; i++)
        data[i - count] = data[i];
    length -= count;
    data[length] = 0;
}

// Skips whitespace at the cursor; true when a token follows.
bool is_white_space(unsigned char c)
{
    return c < 0x21;
}

void rglString::reset_cursor()
{
    cursor = 0;
}

// WBRE_EQUIV _ZN9rglString15has_more_tokensEv: 3 bytes off, the entry cursor/length cmp has its operands swapped (cmp length,cursor vs cmp cursor,length); kept as the non-const operator[] caller that makes it split like the target
bool rglString::has_more_tokens()
{
    while (cursor < length && is_white_space((*this)[cursor]))
        cursor++;
    if (cursor < length)
        return !is_white_space((*this)[cursor]);
    return false;
}

void rglString::get_front_str(rglString &front, const unsigned int &count)
{
    unsigned int n = count;
    int newlen = length + n;
    if (newlen != 0)
    {
        ensure_length_impl(newlen);
        n = count;
    }
    memcpy(data + length, front.data + front.cursor, n);
    front.cursor += n;
    length = newlen;
    data[newlen] = 0;
}

void rglString::push_back(const void *src, unsigned int count)
{
    int len = length;
    int newlen = len + count;
    if (newlen != 0)
    {
        ensure_length_impl(newlen);
        len = length;
    }
    memcpy(data + len, src, count);
    length = newlen;
    data[newlen] = 0;
}

void rglString::replace_underscores_with_spaces()
{
    for (int i = 0; i < length; i++)
        if (data[i] == '_')
            data[i] = ' ';
}

void rglString::replace_spaces_with_underscores()
{
    for (int i = 0; i < length; i++)
        if (data[i] == ' ')
            data[i] = '_';
}

void rglString::convert_to_uppercase()
{
    for (int i = 0; i < length; i++)
        if (data[i] >= 'a' && data[i] <= 'z')
            data[i] -= 'a' - 'A';
}

void rglString::convert_to_lowercase()
{
    for (int i = 0; i < length; i++)
        if (data[i] >= 'A' && data[i] <= 'Z')
            data[i] += 'a' - 'A';
}

void rglString::capitalize_initial()
{
    if (length <= 0)
        return;
    unsigned char c = data[0];
    if (c >= 'a' && c <= 'z')
        data[0] = c - ('a' - 'A');
}

int rglString::search_char(const char &c, int start) const
{
    for (int i = start; i < length; i++)
        if (data[i] == c)
            return i;
    return -1;
}

void rglString::move_cursor_to_next_char(const char &c)
{
    for (int i = cursor; i < length; i++)
        if (data[i] == c)
        {
            cursor = i;
            return;
        }
    cursor = length;
}

int rglString::search_char_reverse(const char &c, int start, int end) const
{
    for (int i = (end == -1 ? length : end) - 1; i >= start; i--)
        if (data[i] == c)
            return i;
    return -1;
}

void rglString::insert(int pos, const rglString &other)
{
    rglString tail;
    for (int i = pos; i < length; i++)
        tail.append(data[i]);
    length = pos;
    append(other);
    append(tail);
}

void rglString::insert(int pos, const char &c)
{
    rglString tail;
    for (int i = pos; i < length; i++)
        tail.append(data[i]);
    length = pos;
    append(c);
    append(tail);
}

rglString rglString::get_substring(const int &start, const int &end) const
{
    rglString r;
    for (int i = start; i < end && i < length; i++)
        r.append(data[i]);
    return r;
}

// Cuts [start, end) out of the string.
void rglString::remove(const int &start, const int &end)
{
    rglString tail;
    for (int i = end; i < length; i++)
        tail.append(data[i]);
    length = start;
    append(tail);
}

// A copy with every c replaced by other.
rglString rglString::replace(const char &c, const rglString &other)
{
    rglString r;
    for (int i = 0; i < length; i++)
    {
        if (data[i] == c)
            r.append(other);
        else
            r.append(data[i]);
    }
    return r;
}

// Turns the two-character escapes \n and \r into the characters themselves.
void rglString::replace_new_line_codes_with_new_lines()
{
    int j = 0;
    int i = 0;
    for (; j < length - 1; j++, i++)
    {
        char ch = data[i];
        if (ch == '\\' && data[i + 1] == 'n')
        {
            data[j] = '\n';
            i++;
            length--;
        }
        else if (ch == '\\' && data[i + 1] == 'r')
        {
            data[j] = '\r';
            i++;
            length--;
        }
        else
            data[j] = ch;
    }
    data[j] = data[i];
    data[j + 1] = 0;
}

// WBRE_EQUIV _ZN9rglString4trimEv: compiler codegen only - target uses rsi for the tail-scan index and hoists b before the data check; matching loops still schedule the cold paths differently (462-464B vs 395B), same leading/trailing-space trimming
// Strips leading and trailing spaces.
void rglString::trim()
{
    int a = 0, b = length;
    for (int i = 0; i < length && data[i] == ' '; i++)
        a++;
    for (int i = length - 1; i >= 0; i--)
    {
        if (data[i] != ' ')
            break;
        b--;
    }
    rglString t = get_substring(a, b);
    length = 0;
    append(t);
}

// Index of the last c, or length if absent.
int rglString::rgl_find_last_of(char c) const
{
    int r = length;
    for (int i = 0; i < length; i++)
        if (data[i] == c)
            r = i;
    return r;
}

// Index of the last character (before the final one) that occurs in other,
// or length if none does.
int rglString::rgl_find_last_of(const rglString &other) const
{
    int r = length;
    for (int i = 0; i < length - 1; i++)
        for (int j = 0; j < other.length; j++)
            if (data[i] == other[j])
                r = i;
    return r;
}

// Characters kept verbatim by get_url_encoded: a 256-entry table that the
// original indexes with a (signed) char through its midpoint.
namespace
{
template <int... I> struct Index_seq
{
};
template <int N, int... I> struct Make_index_seq : Make_index_seq<N - 1, N - 1, I...>
{
};
template <int... I> struct Make_index_seq<0, I...>
{
    typedef Index_seq<I...> type;
};

constexpr char url_table_entry(int j)
{
    return j < 128 ? (j < 50 || (j >= 64 && j < 102))
                   : ((j >= 128 + '0' && j <= 128 + '9') || (j >= 128 + 'A' && j <= 128 + 'Z') ||
                      (j >= 128 + 'a' && j <= 128 + 'z'));
}

struct Url_table
{
    char v[256];
    template <int... I> constexpr Url_table(Index_seq<I...>) : v{url_table_entry(I)...} {}
};

const Url_table url_table((Make_index_seq<256>::type()));
} // namespace

rglString rglString::get_extension_tail(const rglString &s, int start)
{
    int len = s.length;
    rglString out;
    for (int i = start; i < len && i < s.length; i++)
        out.append(s.data[i]);
    return out;
}

// WBRE_EQUIV _ZN9rglString13get_extensionERKS_c: compiler codegen only - register allocation (target copies s to r14 in the prologue, ours late), cmp operand order in the scan and len==p check, jne vs jg loop backedge (VRP range proof), and the len<=0 exit block layout (201B vs 209B)
rglString rglString::get_extension(const rglString &s, char c)
{
    int len = s.length;
    int p = len;
    for (int i = 0; i < len; i++)
        if (c == s.data[i])
            p = i;
    if (len != p)
        return get_extension_tail(s, p + 1);
    return rglString("");
}

rglString rglString::get_no_extension(const rglString &s, char c)
{
    int p = s.rgl_find_last_of(c);
    if (p != s.length)
        return s.get_substring(0, p);
    return s;
}

// WBRE_EQUIV _ZN9rglString11get_no_pathERKS_S1_: 3 instructions off, the inlined get_substring loop exits on jne (ours) vs jg and its entry cmp has swapped operands
rglString rglString::get_no_path(const rglString &s, const rglString &sep)
{
    int p = s.rgl_find_last_of(sep);
    int len = s.length;
    if (p != len)
        return s.get_substring(p + 1, len);
    return s;
}

rglString rglString::get_url_encoded(const bool &keep_query) const noexcept
{
    if (length > 0)
    {
        const char hex[17] = "0123456789ABCDEF";
        const char *p = data;
        char *out = new char[length * 3];
        const char *end = p + length;
        char *o = out;
        if (keep_query)
        {
            for (; p < end; p++)
            {
                *o++ = *p;
                if (*p == '?')
                {
                    p++;
                    break;
                }
            }
        }
        for (; p < end; p++)
        {
            if ((url_table.v + 128)[*p])
                *o++ = *p;
            else
            {
                *o++ = '%';
                *o++ = hex[*p >> 4];
                *o++ = hex[*p & 15];
            }
        }
        *o = 0;
        rglString tmp(out);
        delete[] out;
        return rglString(tmp);
    }
    return rglString(*this);
}

// Hex digit values for get_url_decoded, as a signed-char table. The first 128
// entries are padding: the original indexes this table with a (signed) char, so
// bytes >= 0x80 land below it (in zeroes there, just like in the original).
namespace
{
const unsigned char url_hex_table[384] = {
    0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
    0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
    0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
    0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
    0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
    0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
    0,   0,   255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 0,   1,   2,   3,   4,   5,   6,   7,   8,   9,   255, 255, 255,
    255, 255, 255, 255, 10,  11,  12,  13,  14,  15,  255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 10,  11,  12,  13,  14,  15,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255,
};
} // namespace

rglString rglString::get_url_decoded() const
{
    const char *p = data;
    const char *end = p + length;
    const char *lim = end - 2;
    char *out = new char[length];
    char *o = out;
    while (p < lim)
    {
        char c = *p;
        if (c == '%' && (url_hex_table + 128)[p[1]] != 0xff && (url_hex_table + 128)[p[2]] != 0xff)
        {
            *o++ = (char)((url_hex_table + 128)[p[1]] * 16 + (url_hex_table + 128)[p[2]]);
            p += 3;
        }
        else
        {
            *o++ = c;
            p++;
        }
    }
    while (p < end)
        *o++ = *p++;
    *o = 0;
    rglString r(out);
    delete[] out;
    return r;
}

// WBRE_EQUIV _ZNK9rglString16substring_equalsERKiS1_RKS_: compiler codegen only - cmp uses reg-vs-reg vs mem-vs-reg operand, movsxd vs mov for *start load timing, 14B size diff from scheduling
bool rglString::substring_equals(const int &start, const int &end, const rglString &other) const
{
    if (length != 0)
    {
        int e = length;
        if (end <= e)
            e = end;
        if (e - start > 0)
        {
            if (e - start != other.length)
                return false;
            if (start >= e)
                return true;
            for (int i = start; i < e; i++)
                if (data[i] != other.data[i])
                    return false;
            return true;
        }
    }
    return other.length == 0;
}

// WBRE_EQUIV _ZNK9rglString13search_stringERKS_i: compiler codegen only - target uses r12 for precomputed max_pos (3 callee-saved regs vs our 2), different register allocation and scheduling in the outer loop
int rglString::search_string(const rglString &other, int start) const
{
    int max_pos = length - other.length;
    if (start > max_pos)
        return -1;
    do
    {
        if (other.length > 0)
        {
            if (data[start] == other.data[0])
            {
                int j = 0, k = 0;
                do
                {
                    k++;
                    if (k == other.length)
                        return start;
                    j++;
                } while (data[start + j] == other.data[j]);
            }
        }
        else if (other.length == 0)
            return start;
        start++;
    } while (start <= max_pos);
    return -1;
}

bool rglString::check_int_value(int &value)
{
    value = 0;
    int len = length;
    if (len <= 0)
        return true;
    bool neg = false;
    for (int i = 0; i < len; i++)
    {
        if (i == 0 && data[0] == '-')
            neg = true;
        else
        {
            char c = data[i];
            if ((unsigned char)(c - '0') <= 9)
                value = c - '0' + value * 10;
            else if (c == '\r' || c == '\n')
            {
                // end of line: keep the digits parsed so far
            }
            else
                return false;
        }
    }
    if (neg)
        value = -value;
    return true;
}

// WBRE_EQUIV _ZN9rglString13get_int_valueEv: compiler codegen only - value/char register choice in the loop body and 8-byte padding of the cold return block
int rglString::get_int_value()
{
    if (length <= 0)
        return 0;
    int value = 0;
    bool neg = false;
    for (int i = 0; i < length; i++)
    {
        if (i == 0 && data[0] == '-')
            neg = true;
        else
            value = data[i] - '0' + value * 10;
    }
    if (neg)
        value = -value;
    return value;
}

// WBRE_EQUIV _ZN9rglString10next_tokenEPcRi: compiler codegen only - the whitespace-skip loop's entry length/cursor compare and the operator[] assert compare have swapped operands (cmp cursor,length/jge + cmp length,cursor/jbe vs the target's cmp length,cursor/jle + cmp cursor,length/jae)
// WBRE_WIP _ZN9rglString14next_token_strERS_: compiler codegen only - identical statements and CFG; the target shrink-wraps its prologue past the early return, flips two length/cursor compare operand orders, and reaches the operator[] assert via its own out-of-line stub [demoted seed=0xa40244ea5aeaf901: run #63 (m8:0x30000008=ptr): call #0 differs: target=_ZN9rglString6appendEc((806354944, 160)) vs ours=<none>]
void rglString::next_token_str(rglString &out)
{
    out.clear();
    while (cursor < length && is_white_space((*this)[cursor]))
        cursor++;
    if (cursor >= length)
        return;
    if ((*this)[cursor] == '"')
    {
        cursor++;
        while (cursor < length && (*this)[cursor] != '"')
        {
            out.append((*this)[cursor]);
            cursor++;
        }
        cursor++;
    }
    else
    {
        while (cursor < length && (*this)[cursor] > ' ')
        {
            out.append((*this)[cursor]);
            cursor++;
        }
    }
}

void rglString::next_token(char *out, int &count)
{
    count = 0;
    while (cursor < length && is_white_space((*this)[cursor]))
        cursor++;
    if (cursor >= length)
    {
        out[0] = 0;
        return;
    }
    if ((*this)[cursor] == '"')
    {
        cursor++;
        while (cursor < length && (*this)[cursor] != '"' && count < 0x2000)
        {
            out[count] = (*this)[cursor];
            count++;
            cursor++;
        }
        cursor++;
    }
    else
    {
        while (cursor < length && (unsigned char)(*this)[cursor] > ' ' && count < 0x2000)
        {
            out[count] = (*this)[cursor];
            count++;
            cursor++;
        }
    }
    int n = count;
    if (n >= 0x1fff)
        n = 0x1fff;
    out[n] = 0;
}

// WBRE_EQUIV _ZNK9rglString9subdivideERKcRi: compiler codegen only - equivalent split/append logic, target uses length-1 pointer bound and different register allocation
rglString *rglString::subdivide(const char &c, int &count) const
{
    int n = 0;
    if (length > 0)
    {
        const char *end = data + length - 1;
        for (const char *p = data; p <= end; p++)
        {
            if (*p == c)
                n++;
        }
    }
    count = n + 1;
    rglString *result = new rglString[count];
    int start = 0;
    int out = 0;
    int i = 0;
    while (i < length)
    {
        if (data[i] == c)
        {
            rglString piece;
            for (int j = start; j < i; j++)
                piece.append(data[j]);
            result[out] = piece;
            out++;
            start = i + 1;
            i++;
            if (start >= length)
                break;
        }
        else
            i++;
    }
    rglString piece;
    for (int j = start; j < length; j++)
        piece.append(data[j]);
    result[out] = piece;
    return result;
}

// Returns a copy with every "<...>" span removed; text after an unterminated
// '<' is kept verbatim (the scan stops there).
// WBRE_WIP _ZNK9rglString19remove_capped_partsEv: body complete and logic-verified against the disasm (same scan/append calls, same order), but it returns rglString by value (sret: rdi=result buffer, rsi=this), so the fuzz harness - which only drives rdi per the no-arg demangled name - leaves rsi poisoned and both sides fault in block 1: equiv reports insufficient coverage 1/35, byte-diff is register allocation only (512B vs 527B)
rglString rglString::remove_capped_parts() const
{
    rglString result;
    int n = length;
    int i = 0;
    while (n > i)
    {
        int k = i;
        while (k != n && data[k] != '<')
            k++;
        int j = n;
        if (k != n && k + 1 < n)
        {
            j = k + 1;
            while (j != n && data[j] != '>')
                j++;
        }
        rglString part;
        if (j < n)
        {
            while (i != k)
            {
                part.append(data[i]);
                i++;
            }
            result.append(part);
            i = j + 1;
        }
        else
        {
            while (i != length)
            {
                part.append(data[i]);
                i++;
            }
            result.append(part);
            i = n;
        }
    }
    return result;
}
