// rglString: the engine's own string class.

#ifndef WBRE_RGL_STRING_H
#define WBRE_RGL_STRING_H

class rglString
{
  public:
    rglString();
    ~rglString();
    void reset_cursor();
    void clear();
    char *char_p() const; // not reconstructed yet
    char *buffer_p() const;
    void push_back(const void *data, unsigned int count);
    void ensure_length(unsigned int);         // not reconstructed yet
    void ensure_length_discard(unsigned int); // not reconstructed yet
    char *operator[](unsigned int);           // not reconstructed yet
    char *operator[](unsigned int) const;     // not reconstructed yet
    bool operator==(const rglString &other) const;
    void capitalize_initial();

    void replace_underscores_with_spaces();
    void replace_spaces_with_underscores();
    void convert_to_uppercase();
    void convert_to_lowercase();
    int rgl_find_last_of(char c) const;
    int operator==(const char *other) const; // not reconstructed yet
    int operator!=(const char *other) const;
    rglString &operator=(const rglString &other); // not reconstructed yet

  private:
    friend class rglIO_Stream;
    friend class rglIO_binary_stream;
    friend class rglIO_text_stream;

    void str_init();
    void ensure_length_impl(unsigned int);
    void ensure_length_discard_impl(unsigned int);

    int cursor;              // 0x00
    char *data;              // 0x08
    int capacity;            // 0x10
    int length;              // 0x14
    char inline_storage[24]; // 0x18
};

#endif
