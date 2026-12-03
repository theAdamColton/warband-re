// rglHyperlink_text_widget: a text widget with clickable hyperlink regions.

#ifndef WBRE_RGL_HYPERLINK_TEXT_WIDGET_H
#define WBRE_RGL_HYPERLINK_TEXT_WIDGET_H

#include "rgl_widget.h"

class rglHyperlink_text_widget : public rglWidget_base
{
  public:
    virtual ~rglHyperlink_text_widget()
    {
        if (m_378)
            delete m_378;
        if (m_360)
            delete m_360;
        if (m_348)
            delete m_348;
        if (m_330)
            delete m_330;
        if (m_318)
            delete m_318;
    }

  private:
    char pad_314[0x318 - 0x314];
    void *m_318;
    char pad_320[0x330 - 0x320];
    void *m_330;
    char pad_338[0x348 - 0x338];
    void *m_348;
    char pad_350[0x360 - 0x350];
    void *m_360;
    char pad_368[0x378 - 0x368];
    void *m_378;
    char pad_380[0x390 - 0x380];
    int m_390;
};

#endif
