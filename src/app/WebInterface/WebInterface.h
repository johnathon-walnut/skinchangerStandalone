#pragma once

// undefine any windows defines

#include "../../utils/httplib.hpp"

#include <string>
#include <memory>

class WebInterface
{
    std::string m_WebContent;
    std::shared_ptr<httplib::Server> m_Server;
    std::unique_ptr<std::thread> m_ServerThread;

public:
    void Init();
    void Stop();
};

inline WebInterface g_WebInterface;
