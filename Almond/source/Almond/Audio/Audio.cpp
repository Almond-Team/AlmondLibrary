#include "alpch.h"
#include "Audio.h"

#include "Almond/Debug/Profiler.h"

#include <chrono>
using namespace std::chrono_literals;

namespace Almond::Audio
{
    std::thread* AudioThread::s_AudioThread = nullptr;
    std::atomic<bool> AudioThread::s_ThreadActive = false;
    std::atomic<std::thread::id> AudioThread::s_AudioThreadID = std::thread::id();

    std::queue<AudioFunctionCallback*> AudioThread::s_AudioThreadJobs;
    static std::queue<AudioFunctionCallback*> s_AudioThreadJobsLocal;
    std::mutex AudioThread::s_AudioThreadJobsLock;

    std::function<void(Almond::Timestep)> AudioThread::onUpdateCallback = nullptr;
    Almond::Timer AudioThread::s_Timer;
    std::atomic<float> AudioThread::s_LastFrameTime = 0.0f;
    Almond::Timestep AudioThread::s_TimeStep = 0.0f;

    bool AudioThread::Start()
    {
        if (s_ThreadActive) return false;

        s_ThreadActive = true;
        s_AudioThread = hnew std::thread([]
        {
            AL_PROFILE_THREAD("AudioThread");
#if defined(AL_PLATFORM_WINDOWS)

            HRESULT r = SetThreadDescription(
                GetCurrentThread(),
                L"Almond Audio Thread"
            );
#endif
            
            AL_CORE_INFO("Spinning up Audio Thread.");
            while (s_ThreadActive)
            {
                OnUpdate();
            }
            AL_CORE_INFO("Audio Thread stopped.");
        });

        s_AudioThreadID = s_AudioThread->get_id();
        s_AudioThread->detach();

        return true;
    }

    bool AudioThread::Stop()
    {
        if (!s_ThreadActive) return false;

        s_ThreadActive = false;
        return true;
    }

    bool AudioThread::IsRunning()
    {
        return s_ThreadActive;
    }

    bool AudioThread::IsAudioThread()
    {
        return std::this_thread::get_id() == s_AudioThreadID;
    }

    std::thread::id AudioThread::GetThreadID()
    {
        return s_AudioThreadID;
    }

    void AudioThread::AddTask(AudioFunctionCallback*&& funcCb)
    {
		AL_PROFILE_FUNC();

        std::scoped_lock lock(s_AudioThreadJobsLock);
        s_AudioThreadJobs.emplace(funcCb);
    }

    void AudioThread::OnUpdate()
    {
        AL_PROFILE_FUNC();

        s_Timer.Reset();

        //---------------------------
        //--- Handle AudioThread Jobs

        {
            AL_PROFILE_FUNC("AudioThread::OnUpdate - Execution");

            auto& jobs = s_AudioThreadJobsLocal;
            {
                std::scoped_lock lock(s_AudioThreadJobsLock);
                s_AudioThreadJobsLocal = s_AudioThreadJobs;
                s_AudioThreadJobs = std::queue<AudioFunctionCallback*>();
            }
            if (!jobs.empty())
            {
                // Should not run while jobs are not complete, instead re-add them to run on the next update loop
                for (int i = static_cast<int>(jobs.size()) - 1; i >= 0; i--)
                {
                    const auto job = jobs.front();
                    //AL_CONSOLE_LOG_INFO("AudioThread. Executing: {}", job->GetID());
                    job->Execute();

                    // TODO: check if job ran successfully, if not, notify and/or add back to the queue
                    jobs.pop();
                    delete job; // TODO: replace with smart pointer :[
                }
            }
        }

        AL_CORE_ASSERT(onUpdateCallback != nullptr, "Update Function is not bound!");
        onUpdateCallback(s_TimeStep);

        // Sleeping to let at least a single audio block to render before next OnUpdate
        // This should ensure that we don't pass too many updates to render thread
        // before it can handle previous ones.
        const uint32_t sleepDurationMS = glm::min(static_cast<uint32_t>(s_Timer.ElapsedMillis()) - PCM_FRAME_CHUNK_MS, PCM_FRAME_CHUNK_MS);
        std::this_thread::sleep_for(std::chrono::milliseconds(sleepDurationMS));

        s_TimeStep = s_Timer.Elapsed();
        s_LastFrameTime = s_TimeStep.GetMilliseconds();
    }
}

