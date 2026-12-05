// Free functions: https requests to the master server.

#include "../../include/basic_game.h"

class Network_manager
{
  public:
    rglString send_https_request(rglString const &url);
};

extern Network_manager network_manager;

// Asks the server handler about `type` (e.g. "chkserial"), passing `param` on
// when it is not empty.
rglString send_https_message_to_server(rglString const &type, rglString const &param)
{
    rglString url(basic_game.m_98);
    url.append("handlerservers.ashx?type=");
    url.append(type);
    if (param.get_length() > 0)
        url.append(param);
    return network_manager.send_https_request(url);
}