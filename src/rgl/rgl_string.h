// rglString: the engine's own string class.

#ifndef WBRE_RGL_STRING_H
#define WBRE_RGL_STRING_H

typedef unsigned int rglUint32;

// True for spaces and control characters (the token separators).
bool is_white_space(unsigned char c);

class rglString
{
  public:
    rglString();
    rglString(const rglString &other);
    rglString(const char *other);
    ~rglString();
    rglString &operator=(const rglString &other);
    rglString &operator=(const char *other);
    void reset_cursor();
    void clear();
    char *char_p() const;
    char *buffer_p() const;
    void push_back(const void *data, unsigned int count);
    void ensure_length(unsigned int);
    void ensure_length_discard(unsigned int);
    char &operator[](rglUint32 i);
    const char &operator[](rglUint32 i) const;
    bool operator==(const rglString &other) const;
    bool operator==(const char *other) const;
    bool operator!=(const char *other) const;
    bool operator>(const rglString &other) const;
    bool operator<=(const rglString &other) const;
    bool operator<(const rglString &other) const;
    bool operator>=(const rglString &other) const;
    rglString operator+(const rglString &other) const;
    rglString operator+(const int &other) const noexcept;
    bool same_as(const rglString &other) const;
    int begins_with(const rglString &other) const;
    bool substring_equals(const int &start, const int &end, const rglString &other) const;
    void capitalize_initial();
    int get_length() const
    {
        return length;
    }

    int get_cursor() const
    {
        return cursor;
    }

    void replace_underscores_with_spaces();
    void replace_spaces_with_underscores();
    void convert_to_uppercase();
    void convert_to_lowercase();
    int rgl_find_last_of(char c) const;
    int rgl_find_last_of(const rglString &other) const;
    void append(char c);
    void append(const rglString &other);
    void append(const int &other);
    void append(const unsigned int &other);
    void append(const long long &other);
    void append(const unsigned long long &other);
    void append(const float &other);
    rglString get_substring(const int &start, const int &end) const;
    int get_int_value();
    bool check_int_value(int &value);
    void read_file(struct _IO_FILE *file, unsigned int count);
    void insert(int pos, const rglString &other);
    void insert(int pos, const char &c);
    void remove(const int &start, const int &end);
    rglString replace(const char &c, const rglString &other);
    void replace_new_line_codes_with_new_lines();
    void trim();
    rglString *subdivide(const char &c, int &count) const;
    rglString remove_capped_parts() const;
    rglString remove_capped_parts_except_img() const;
    // Path helpers: the part after the last c (or "" when there is none), the
    // part before it (or the whole string), and the part after the last of
    // any separator in sep (or the whole string).
    static rglString get_extension(const rglString &s, char c);
    static rglString get_no_extension(const rglString &s, char c);
    static rglString get_no_path(const rglString &s, const rglString &sep);
    static rglString get_extension_tail(const rglString &s, int start);
    rglString get_url_decoded() const;
    rglString get_url_encoded(const bool &keep_query) const noexcept;
    bool has_more_tokens();
    void move_cursor_to_next_char(const char &c);
    void next_token_str(rglString &out);
    void next_token(char *out, int &count);
    void get_front_str(rglString &front, const unsigned int &count);
    void delete_range(int start, int count);
    int search_char(const char &c, int start) const;
    int search_char_reverse(const char &c, int start, int end) const;
    int search_string(const rglString &other, int start) const;

  private:
    friend class rglIO_Stream;
    friend class rglIO_binary_stream;
    friend class rglIO_text_stream;
    friend class rglIO_Output_text_file_stream;

    void str_init();
    void ensure_length_impl(unsigned int) noexcept;
    void ensure_length_discard_impl(unsigned int) noexcept;

    int cursor;   // 0x00
    char *data;   // 0x08
    int capacity; // 0x10

  public:
    int length; // 0x14

  private:
    char inline_storage[0x80]; // 0x18
};

#endif

// Number of UTF-8 code points in a string.
int rgl_get_num_chars(const rglString &text);
