// Request: a minimal network request class that resolves hostnames and sends
// strings over a socket.

#include <netdb.h>
#include <string>
#include <unistd.h>

#include "../rgl/rgl_string.h"
#include "../rgl/rgl_gl_common.h"

extern "C" int isalpha(int);

// libcurl entry points (the target links libcurl through its PLT).
extern "C"
{
    void *curl_easy_init();
    int curl_easy_setopt(void *curl, int option, ...);
    int curl_easy_perform(void *curl);
    void curl_easy_cleanup(void *curl);
}

// Accumulates the body of the response written by libcurl.
extern std::string curl_return_data;
long output_callback(char *data, unsigned long size, unsigned long count, void *user);

// HTTP response buffer. The engine treats it as an rglString, so it derives
// from one without adding any state.
class HTTPRequest : public rglString
{
};

class Request
{
  public:
    static int GetHostAddress(const char *name);
    static void SendString(int fd, const rglString &str);
    static int SendHTTP(const rglString &url, const unsigned char *data, int size, HTTPRequest *result,
                        bool https);
    static int ValidHostChar(char c);
};

int Request::ValidHostChar(char c)
{
    bool valid = true;
    if (!isalpha(c) && (unsigned int)(c - '0') > 9)
        valid = (unsigned char)(c - '-') <= 1 || c == ':';
    return valid;
}

int Request::GetHostAddress(const char *name)
{
    hostent *h = gethostbyname(name);
    if (h == 0)
        return 0;
    return *(int *)h->h_addr_list[0];
}

void Request::SendString(int fd, const rglString &str)
{
    send(fd, str.char_p(), str.length, 0);
}

int Request::SendHTTP(const rglString &url, const unsigned char *data, int size, HTTPRequest *result,
                      bool https)
{
    std::string unused;
    void *curl = curl_easy_init();
    curl_return_data.clear();
    if (curl)
    {
        curl_easy_setopt(curl, 10002 /* CURLOPT_URL */, url.char_p());
        curl_easy_setopt(curl, 20011 /* CURLOPT_WRITEFUNCTION */, output_callback);
        int code = curl_easy_perform(curl);
        if (code == 6 /* CURLE_COULDNT_RESOLVE_HOST */)
            rgl_post_warning_line("Please check your internet connection.");
        {
            rglString response(curl_return_data.c_str());
            result->append(response);
        }
        curl_easy_cleanup(curl);
    }
    return 0;
}

// WBRE_EQUIV _Z15output_callbackPcmmPv: codegen only - target keeps the loop
// end in r12 and the new length in r13 (we swap them) and schedules the
// end-pointer lea after the zero check instead of before
long output_callback(char *data, unsigned long size, unsigned long count, void *user)
{
    unsigned long total = size * count;
    for (unsigned long i = 0; i < total; i++)
        curl_return_data.push_back(data[i]);
    return total;
}
