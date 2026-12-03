#include "SP_pch.h"
#include "Space/Core/Log.h"

namespace Space
{
    std::deque<Message> Log::m_MessageHistory;
    std::shared_ptr<LogRenderer> Log::m_LogRenderer = nullptr;

    void Log::Init()
    {
        m_MessageHistory = std::deque<Message>();
    }
}
