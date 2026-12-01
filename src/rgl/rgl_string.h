// rglString: the engine's own string class.

#ifndef WBRE_RGL_STRING_H
#define WBRE_RGL_STRING_H

class rglString
{
  public:
    void replace_underscores_with_spaces();
    void replace_spaces_with_underscores();
    void convert_to_uppercase();
    void convert_to_lowercase();
    int rgl_find_last_of(char c) const;
    int operator==(const char *other) const; // not reconstructed yet
    int operator!=(const char *other) const;
    rglString &operator=(const rglString &other); // not reconstructed yet

  private:
    char pad_0[8];
    char *data;   // 0x08
    int capacity; // 0x10 (?)
    int length;   // 0x14
};

#endif
