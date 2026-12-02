// Free functions: application-level stubs.

enum _D3DXIMAGE_FILEFORMAT
{
    D3DXIFF_BMP = 0,
    D3DXIFF_DIB = 1,
    D3DXIFF_JPG = 2,
    D3DXIFF_PNG = 3,
    D3DXIFF_TGA = 4
};

void application_change_object_selection(int);
void application_save_new_screenshot();
bool application_is_resolution_supported(int, int, int, bool, bool);
int application_take_screenshot_Imp(const char *, _D3DXIMAGE_FILEFORMAT);

void application_change_object_selection(int) {}

void application_save_new_screenshot() {}

bool application_is_resolution_supported(int, int, int, bool p4, bool)
{
    return p4;
}

int application_take_screenshot_Imp(const char *, _D3DXIMAGE_FILEFORMAT)
{
    return 0;
}
