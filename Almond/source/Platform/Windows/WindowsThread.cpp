#include "alpch.h"
#include "Almond/Core/Thread.h"

#define GLFW_EXPOSE_NATIVE_WIN32
#include <Windows.h>

namespace Almond
{
    Thread::Thread(const std::string& name)
        : m_Name(name)
    {
    }

    void Thread::SetName(const std::string& name)
    {
        const HANDLE threadHandle = m_Thread.native_handle();

        const std::wstring wName(name.begin(), name.end());
        SetThreadDescription(threadHandle, wName.c_str());
        SetThreadAffinityMask(threadHandle, 8);
    }

    void Thread::Join()
    {
        m_Thread.join();
    }

    ThreadSignal::ThreadSignal(const std::string& name, bool manualReset)
    {
        const std::wstring str(name.begin(), name.end());
        m_SignalHandle = CreateEvent(nullptr, (BOOL)manualReset, FALSE, str.c_str());
    }

    void ThreadSignal::Wait()
    {
        WaitForSingleObject(m_SignalHandle, INFINITE);
    }

    void ThreadSignal::Signal()
    {
        SetEvent(m_SignalHandle);
    }

    void ThreadSignal::Reset()
    {
        ResetEvent(m_SignalHandle);
    }
}
