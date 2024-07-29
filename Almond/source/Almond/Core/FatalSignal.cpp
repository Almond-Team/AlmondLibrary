#include "alpch.h"

#include "FatalSignal.h"

#ifndef AL_PLATFORM_WINDOWS
#include <unistd.h>
#endif

#include <backward-cpp/backward.hpp>

namespace Almond {
    FatalSignal FatalSignal::s_State;

    void FatalSignal::Die() {
        auto st = backward::StackTrace();
        st.load_here(32);
        backward::Printer().print(st);

        _Exit(-1); // Exit immediately with no more process entry.
    }

    void FatalSignal::Timeout() {
        puts("FATAL SIGNAL TIMEOUT");
        Die();
    }

    void FatalSignal::Handler(const char* what) {
        if(m_Active) {
            puts("NESTED ERROR STATE"); // Safest output mode we can muster fn.
            puts(what);
            Die();
        }

        puts("FATAL SIGNAL RECEIVED");
        puts(what);
        m_Active = true;

#ifndef AL_PLATFORM_WINDOWS
        ualarm(m_Timeout * 1000, 0);
#else
        std::thread t([&] {
            const auto dur = std::chrono::duration<long, std::milli>(m_Timeout);
            std::this_thread::sleep_for(dur);
            Timeout();
        });
#endif

        for(auto& fn : m_Callbacks) fn();

        Die();
    }
    
    void FatalSignal::Install(long timeout) {
        s_State.m_Timeout = timeout;

        std::set_terminate([] {
            const auto eptr = std::current_exception();
            auto what = "<none>";
            try {
                if(eptr) std::rethrow_exception(eptr);
            }
            catch(const std::exception& e) {
                what = e.what();
            }
            s_State.Handler(what);
        });

        // Technically using most of the stdlib is UB in many of these signals'
        // Cases but most implementations allow a lot more of it to be used.
        // Worst case scenario is we just don't get a chance to do our desired
        // Cleanup -- but we should still be able to do enough file io and
        // State reads to emit an emergency save.
        void (*sig)(int) = [] (int sig) {
            auto name = "<none>";
            switch(sig) {
                case SIGABRT: name = "SIGABRT"; break;
                case SIGFPE: name = "SIGFPE"; break;
                case SIGILL: name = "SIGILL"; break;
                case SIGINT: name = "SIGINT"; break;
                case SIGSEGV: name = "SIGSEGV"; break;
                case SIGTERM: name = "SIGTERM"; break;
            }
            s_State.Handler(name);
        };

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