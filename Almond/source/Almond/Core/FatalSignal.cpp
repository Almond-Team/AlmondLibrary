#include "alpch.h"

#include "FatalSignal.h"

#ifndef AL_PLATFORM_WINDOWS
#include <unistd.h>
#endif

#include <backward-cpp/backward.hpp>

namespace Almond {
    FatalSignal FatalSignal::s_State;

    void FatalSignal::Die() {
#ifdef _DEBUG
        AL_DEBUG_BREAK;
#endif

        // auto st = backward::StackTrace();
        // st.load_here(32);
        // backward::Printer().print(st);

        _Exit(-1); // Exit immediately with no more process entry.
    }

    void FatalSignal::Timeout() {
        puts("FATAL SIGNAL TIMEOUT");
        Die();
    }

    void FatalSignal::Handler() {
        if(m_Active) {
            puts("NESTED ERROR STATE"); // Safest output mode we can muster fn.
            Die();
        }

        puts("FATAL SIGNAL RECEIVED");
        m_Active = true;

#ifndef AL_PLATFORM_WINDOWS
        ualarm(m_Timeout * 1000, 0);
#else
        std::thread t([] {
            std::this_thread::sleep_for(std::chrono::milliseconds(s_State.m_Timeout));
            Timeout();
        });
#endif

        for(auto& fn : m_Callbacks) fn();

        Die();
    }

    void FatalSignal::Signal(int sig) { s_State.Handler(); }

    void FatalSignal::Install(long timeout) {
        s_State.m_Timeout = timeout;

        std::set_terminate([] { s_State.Handler(); });

        // Technically using most of the stdlib is UB in many of these signals'
        // Cases but most implementations allow a lot more of it to be used.
        // Worst case scenario is we just don't get a chance to do our desired
        // Cleanup -- but we should still be able to do enough file io and
        // State reads to emit an emergency save.
        void (*sig)(int) = [] (int _) { s_State.Handler(); };

        std::signal(SIGABRT, sig);
        std::signal(SIGFPE, sig);
        std::signal(SIGILL, sig);
        std::signal(SIGINT, sig);
        std::signal(SIGSEGV, sig);
        std::signal(SIGTERM, sig);

#ifndef AL_PLATFORM_WINDOWS
        signal(SIGALRM, [] (int _) { Timeout(); });
#endif
    }

    void FatalSignal::Add(ProcFn& fn) {
        s_State.m_Callbacks.emplace_back(fn);
    }
}