// Engine diagnostics: rgl_error, rgl_warning, rgl_post_warning_line. Each
// formats into a stack buffer and logs to rgl_log (inlined text-stream flush).

#include <cstdarg>
#include <cstdio>
#include <cstdlib>

#include "../../include/rgl_window_manager.h"
#include "rgl_gl_common.h"
#include "rgl_io.h"
#include "rgl_string.h"

extern unsigned int directx_thread_id;
extern int rgl_dont_supress_initial_warnings;
void post_message_to_screen(const rglString &text, const int &color);

// Inlines rglIO_Output_text_file_stream::flush() (its error flag is unused here).
void rgl_error(const char *fmt, ...)
{
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    rgl_log << "ERROR:";
    rgl_log << buf;
    if (rgl_log.discard)
        rgl_log.m_b.clear();
    else if (rgl_log.open && rgl_log.m_flushed_length < rgl_log.m_b.length)
    {
        fwrite(rgl_log.m_b.char_p() + rgl_log.m_flushed_length, 1,
               rgl_log.m_b.length - rgl_log.m_flushed_length, rgl_log.m_file);
        rgl_log.m_flushed_length = rgl_log.m_b.length;
        fflush(rgl_log.m_file);
    }
    if (rgl_get_thread_id() == main_thread_id)
        rgl_window_manager.set_mouse_visible(true);
    printf("Error: %s\n", buf);
    printf("Error: %s", buf);
    fflush(stdout);
    exit(-1);
}

void rgl_warning(const char *fmt, ...)
{
    char buf[512];
    bool visible = rgl_window_manager.m_mouse_visible;
    rgl_window_manager.set_mouse_visible(true);
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    printf("Error: %s\n", buf);
    rgl_window_manager.set_mouse_visible(visible);
    rgl_log.write("\nrgl_warning: ");
    rgl_log << buf;
}

// WBRE_EQUIV _Z21rgl_post_warning_linePKcz: 16 bytes off; cold-block order differs (inlined auto-flush path vs
// post_message_to_screen block), same instructions
void rgl_post_warning_line(const char *fmt, ...)
{
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    if (rgl_get_thread_id() == directx_thread_id)
        return;
    rgl_log.write("\nrgl_post_warning_line:");
    rgl_log << buf;
    if (rgl_dont_supress_initial_warnings)
        post_message_to_screen(rglString(buf), 0xffff0000);
}
