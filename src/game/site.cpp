// Site: campaign-map scene (site) teardown.

#include "../../include/game.h"

namespace
{
// A temporary binary scene stream, as built when a Site resets one of its
// two scene buffers: the header slot starts as rglIO_Stream's own, the
// buffer members default-construct, the stream base fields take their
// defaults, and the header slot ends up as rglIO_binary_stream's.
struct Site_stream_tmp
{
    void *header;         // 0x00 stream vtable slot
    rglString m_a;        // 0x08 file name
    int f_a0;             // 0xa0
    bool m_auto_flush;    // 0xa4
    int m_flushed_length; // 0xa8 bytes of m_b already written out
    bool f_ac;            // 0xac
    rglString m_b;        // 0xb0 byte buffer

    Site_stream_tmp() : header(reinterpret_cast<void *>(k_site_stream_header))
    {
        f_a0 = 0;
        m_auto_flush = false;
        m_flushed_length = 0;
        f_ac = true;
        header = reinterpret_cast<void *>(k_site_binary_stream_header);
    }

    ~Site_stream_tmp()
    {
        header = reinterpret_cast<void *>(k_site_stream_header);
    }
};
} // namespace

// WBRE_EQUIV _ZN4Site20unload_scene_objectsEv: GCC 5.4 codegen only: target
//   gives each stack temporary its own 0x150 slot (frame 0x2a8) while ours
//   reuses one 0x148 slot (frame 0x150); register allocation and EH-pad
//   ordering differ; the call sequence, field stores and entry release loop
//   (virtual dtor per element, single operator delete) are identical
void Site::unload_scene_objects()
{
    if (!scene_objects_loaded)
        return;
    Site_entry *entries = scene_entries;
    Site_entry *end = scene_entries_end;
    scene_entries = nullptr;
    scene_entries_end = nullptr;
    scene_entries_cap = nullptr;
    {
        Site_stream_tmp tmp;
        scene_stream1.m_a = tmp.m_a;
        scene_stream1.f_a0 = tmp.f_a0;
        scene_stream1.m_auto_flush = tmp.m_auto_flush;
        scene_stream1.m_flushed_length = tmp.m_flushed_length;
        scene_stream1.f_ac = tmp.f_ac;
        scene_stream1.m_b = tmp.m_b;
    }
    {
        Site_stream_tmp tmp;
        scene_stream2.m_a = tmp.m_a;
        scene_stream2.f_a0 = tmp.f_a0;
        scene_stream2.m_auto_flush = tmp.m_auto_flush;
        scene_stream2.m_flushed_length = tmp.m_flushed_length;
        scene_stream2.f_ac = tmp.f_ac;
        scene_stream2.m_b = tmp.m_b;
    }
    scene_objects_loaded = false;
    Site_entry *e = entries;
    while (e != end)
    {
        static_cast<Site_entry_base *>(e)->~Site_entry_base();
        e++;
    }
    if (entries)
        ::operator delete(entries);
}