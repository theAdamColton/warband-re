// Free functions: Steam Workshop module list loading.

#include <string.h>
#include <vector>

#include "../rgl/rgl_string.h"
#include "../tinyxml/tinyxml.h"

struct SteamWorkshopItem
{
    bool installed;    // 0x000
    char pad;          // 0x001
    char path[0x104];  // 0x002
    char name[0x104];  // 0x106
    long long unknown; // 0x210
};

std::vector<SteamWorkshopItem> *get_workshop_items();

// WBRE_EQUIV _Z17build_module_listP9rglStringRi: same logic and normal path;
// the compiler-generated unwind landing pad inlines ~TiXmlDocument instead of
// calling the out-of-line weak symbol as the target does.
void build_module_list(rglString *param_1, int &param_2)
{
    char filename[0x108];
    strncpy(filename, "Modules/steam_workshop_items.xml", 0x21);
    TiXmlDocument document(filename);
    if (document.LoadFile())
    {
        TiXmlHandle handle(&document);
        TiXmlElement *modules = handle.FirstChildElement("Modules").ToElement();
        if (modules && modules->FirstChild())
        {
            for (TiXmlElement *element = modules->FirstChild()->ToElement(); element;
                 element = element->NextSiblingElement())
            {
                SteamWorkshopItem item;
                item.installed = false;
                const char *name = element->Attribute("name");
                const char *path = element->Attribute("path");
                strcpy(item.name, name);
                strcpy(item.path, path);
                get_workshop_items()->push_back(item);
            }
        }
    }
}
