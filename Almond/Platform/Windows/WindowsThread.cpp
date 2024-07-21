#include "alpch.h"
#include "Almond/Core/Thread.h"

#define GLFW_EXPOSE_NATIVE_WIN32
#include <Windows.h>

namespace Almond
{
    Thread::Thread(std::string name)
    : m_Name(std::move(name))
    {}

    void Thread::SetName(const std::string& name)
    {
        const HANDLE threadHandle = m_Thread.native_handle();

        const std::wstring wName(name.begin(), name.end());
        SetThreadDescription(threadHandle, wName.c_str());
        SetThreadAffinityMask(threadHandle, 8);
    }

    void Thread::Join()
    {
        if (m_Thread.joinable())
            m_Thread.join();
    }

    ThreadSignal::ThreadSignal(const std::string& name, bool manualReset)
    {
        const std::wstring str(name.begin(), name.end());
        m_SignalHandle = CreateEvent(nullptr, (BOOL)manualReset, FALSE, str.c_str());
    }

    void ThreadSignal::Wait() const
    {
        WaitForSingleObject(m_SignalHandle, INFINITE);
    }

    void ThreadSignal::Signal() const
    {
        SetEvent(m_SignalHandle);
    }

    void ThreadSignal::Reset() const
    {
        ResetEvent(m_SignalHandle);
    }

    std::thread::id Thread::GetID() const
    {
        return m_Thread.get_id();
    }
}
