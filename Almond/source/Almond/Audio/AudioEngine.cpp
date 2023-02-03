#include "alpch.h"
#include "AudioEngine.h"

#include "AudioEvents/AudioCommandRegistry.h"

#include "Almond/Debug/Profiler.h"
#include "Almond/Core/Timer.h"

#include "DSP/Reverb/Reverb.h"
#include "DSP/Spatializer/Spatializer.h"

#include "yaml-cpp/yaml.h"

#include <algorithm>
#include <execution>
<<<<<<< HEAD
=======
#include <ranges>
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5

//#define LOG_MEMORY

// Enable logging and debugging for Voice handling
//#define DBG_VOICES

#ifdef DBG_VOICES // Enable logging of Voice handling
#define LOG_VOICES(...) AL_CORE_INFO(__VA_ARGS__)
#else
#define LOG_VOICES(...)
#endif

#if 0 // Enable logging for Events handling
#define LOG_EVENTS(...) AL_CORE_INFO(__VA_ARGS__)
#else
#define LOG_EVENTS(...)
#endif

namespace Almond
{
    using namespace Audio;

    MiniAudioEngine* MiniAudioEngine::s_Instance = nullptr;

    Audio::Stats MiniAudioEngine::s_Stats;


    void MiniAudioEngine::ExecuteOnAudioThread(AudioThreadCallbackFunction func, const char* jobID/* = "NONE"*/)
    {
        AudioThread::AddTask(hnew AudioFunctionCallback(std::move(func), jobID));
    }
   
    void MemFreeCallback(void* p, void* pUserData)
    {
        if (p == nullptr) return;

        constexpr auto offset = std::max(sizeof(int), alignof(max_align_t));

        char* buffer = static_cast<char*>(p) - offset; //get the start of the buffer

        {
            int* sizeBox = reinterpret_cast<int*>(buffer);
            const auto* alData = static_cast<AllocationCallbackData*>(pUserData);
            std::scoped_lock lock{ alData->Stats.mutex };
            if (alData->isResourceManager)
            {
                alData->Stats.MemResManager -= *sizeBox;
            }
            else
            {
                alData->Stats.MemEngine -= *sizeBox;
            }
        }

#ifdef LOG_MEMORY
        AL_CORE_INFO("Freed mem KB: {0}", *sizeBox / 1000.0f);
#endif
        ma_free(buffer, nullptr);
    }
    void* MemAllocCallback(size_t sz, void* pUserData)
    {
        constexpr auto offset = std::max(sizeof(int), alignof(max_align_t));

		char* buffer = static_cast<char*>(ma_malloc(sz + offset, nullptr)); //allocate offset extra bytes 
        if (buffer == nullptr) return nullptr; // no memory! 

        {
<<<<<<< HEAD
	        const auto* alData = static_cast<AllocationCallbackData*>(pUserData);
=======
            auto* alData = static_cast<AllocationCallbackData*>(pUserData);
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
            std::scoped_lock lock{ alData->Stats.mutex };
            if (alData->isResourceManager)
            {
                alData->Stats.MemResManager += sz;
            }
            else
            {
                alData->Stats.MemEngine += sz;
            }
        }


        int* sizeBox = reinterpret_cast<int*>(buffer);
        *sizeBox = static_cast<int>(sz); //store the size in first sizeof(int) bytes!

#ifdef LOG_MEMORY
        AL_CORE_INFO("Allocated mem KB: {0}", *sizeBox / 1000.0f);
#endif
        return buffer + offset; //return buffer after offset bytes!
    }
    void* MemReallocCallback(void* p, size_t sz, void* pUserData)
    {
		if (p == nullptr) return MemAllocCallback(sz, pUserData);

        constexpr auto offset = std::max(sizeof(int), alignof(max_align_t));

        auto* buffer = static_cast<char*>(p) - offset; //get the start of the buffer
        int* sizeBox = reinterpret_cast<int*>(buffer);

        {
            const auto* alData = static_cast<AllocationCallbackData*>(pUserData);
            std::scoped_lock lock{ alData->Stats.mutex };
            if (alData->isResourceManager)
            {
                alData->Stats.MemResManager += sz - *sizeBox;
            }
            else
            {
                alData->Stats.MemEngine += sz - *sizeBox;
            }
        }
        
        *sizeBox = static_cast<int>(sz);

        auto* newBuffer = static_cast<char*>(ma_realloc(buffer, sz, nullptr));
        if (newBuffer == nullptr) return nullptr;

#ifdef LOG_MEMORY
        AL_CORE_INFO("Reallocated mem KB: {0}", sz / 1000.0f);
#endif
        return newBuffer + offset;
    }

    void MALogCallback(void* pUserData, ma_uint32 level, const char* pMessage)
    {
        std::string message = fmt::format("{0}: {1}", std::string(ma_log_level_to_string(level)), pMessage);
        std::erase(message, '\n');

        switch (level)
        {
            case MA_LOG_LEVEL_INFO:
            {
                AL_CORE_TRACE_TAG("miniaudio", message);
                break;
            }
            case MA_LOG_LEVEL_WARNING:
            {
                AL_CORE_INFO_TAG("miniaudio", message);
                break;
            }
            case MA_LOG_LEVEL_ERROR:
            {
                AL_CORE_ERROR_TAG("miniaudio", message);
                break;
            }
            default: AL_CORE_TRACE_TAG("miniaudio", message);
        }
    }

    //==========================================================================
    MiniAudioEngine::MiniAudioEngine()
    {
        //AudioThread::BindUpdateFunction<MiniAudioEngine, &MiniAudioEngine::Update>(this);
        AudioThread::BindUpdateFunction([this](Timestep ts) { Update(ts); });
        AudioThread::Start();

        MiniAudioEngine::ExecuteOnAudioThread([this] { Initialize(); }, "InitializeAudioEngine");
    }

    MiniAudioEngine::~MiniAudioEngine()
    {
        if (bInitialized)
        {
            Uninitialize();
        }
    }

    void MiniAudioEngine::Init()
    {
        AL_CORE_ASSERT(s_Instance == nullptr, "Audio Engine already initialized.");
        MiniAudioEngine::s_Instance = hnew MiniAudioEngine();
    }

    void MiniAudioEngine::Shutdown()
    {
        AL_CORE_ASSERT(s_Instance, "Audio Engine was not initialized.");
        s_Instance->Uninitialize();
        delete s_Instance;
        s_Instance = nullptr;
    }

    bool MiniAudioEngine::Initialize()
    {
        if (bInitialized) return true;

		AL_PROFILE_FUNC();

        ma_engine_config engineConfig = ma_engine_config_init();
        // TODO: for now splitter node and custom node don't work toghether if custom periodSizeInFrames is set
        //engineConfig.periodSizeInFrames = PCM_FRAME_CHUNK_SIZE;

        ma_allocation_callbacks allocationCallbacks{ &m_EngineCallbackData, &MemAllocCallback, &MemReallocCallback, &MemFreeCallback };
        
        ma_result result = ma_log_init(&allocationCallbacks, &m_maLog);
        AL_CORE_ASSERT(result == MA_SUCCESS, "Failed to initialize miniaudio logger.");
        const ma_log_callback logCallback = ma_log_callback_init(&MALogCallback, nullptr);
        result = ma_log_register_callback(&m_maLog, logCallback);
        AL_CORE_ASSERT(result == MA_SUCCESS, "Failed to register miniaudio log callback.");
        
        engineConfig.allocationCallbacks = allocationCallbacks;
        engineConfig.pLog = &m_maLog;

        result = ma_engine_init(&engineConfig, &m_Engine);
        if (result != MA_SUCCESS)
        {
            AL_CORE_ASSERT(false, "Failed to initialize audio engine.");
            return false;
        }


        allocationCallbacks.pUserData = &m_RMCallbackData;
        m_Engine.pResourceManager->config.allocationCallbacks = allocationCallbacks;

        m_SourceManager.Initialize();
        m_MasterReverb = CreateScope<DSP::Reverb>();
        m_MasterReverb->Initialize(&m_Engine, &m_Engine.nodeGraph.endpoint);

        // Play Test sound
		/*ma_sound_init_from_file(&m_Engine, "assets/audio/LR test.wav", MA_DATA_SOURCE_FLAG_DECODE, NULL, &m_TestSound);
		ma_sound_set_spatialization_enabled(&m_TestSound, MA_FALSE);
		ma_sound_start(&m_TestSound);
		ma_sound_set_fade_in_milliseconds(&m_TestSound, 0.0f, 1.0f, 200);*/

        // TODO: get max number of sources from platform interface, or user settings
        m_NumSources = 32;
        CreateSources();

        AL_CORE_INFO(R"(Audio Engine: engine initialized.
                    -----------------------------
                    Endpoint Device Name:   {0}
                    Sample Rate:            {1}
                    Channels:               {2}
                    -----------------------------
                    Callback Buffer Size:   {3}
                    Number of Sources:      {4}
                    -----------------------------)",
                    m_Engine.pDevice->playback.name,
                    m_Engine.pDevice->sampleRate, 
                    m_Engine.pDevice->playback.channels, 
                    engineConfig.periodSizeInFrames, 
                    m_NumSources);

        {
            std::scoped_lock lock{ s_Stats.mutex };
            s_Stats.TotalSources = m_NumSources;
        }

        bInitialized = true;
        return true;
    }

    bool MiniAudioEngine::Uninitialize()
    {
        StopAll(true);

        m_SceneContext = nullptr;
        m_AudioComponentRegistry.Clear(0);

        AudioThread::Stop();

        m_SourceManager.UninitializeEffects();
        m_MasterReverb.reset();

        ma_engine_uninit(&m_Engine);

        for (auto& s : m_SoundSources)
        {
            delete s;
        }

        bInitialized = false;

        AL_CORE_INFO("Audio Engine: engine un-initialized.");

        return true;
    }


    //==================================================================================

    void MiniAudioEngine::CreateSources()
    {
		AL_PROFILE_FUNC();

        m_SoundSources.reserve(m_NumSources);
        for (int i = 0; i < m_NumSources; i++)
        {
            SoundObject* soundSource = new SoundObject();
            soundSource->m_SoundSourceID = i;
            m_SoundSources.push_back(soundSource);
            m_SourceManager.m_FreeSourcIDs.push(i);
        }
    }

    SoundObject* MiniAudioEngine::FreeLowestPrioritySource()
    {
		AL_PROFILE_FUNC();

        AL_CORE_ASSERT(m_SourceManager.m_FreeSourcIDs.empty());

        SoundObject* lowestPriStoppingSource = nullptr;
        SoundObject* lowestPriNonLoopingSource = nullptr;
        SoundObject* lowestPriSource = nullptr;

        // Compare and return lower priority Source of the two
        auto getLowerPriority = [](SoundObject* sourceToCheck, SoundObject* sourceLowest, bool checkPlaybackPos = false) -> SoundObject*
        {
            if (!sourceLowest) return sourceToCheck;

            const float a = sourceToCheck->GetPriority();
            const float b = sourceLowest->GetPriority();

            if (a < b)             return sourceToCheck;
            if (a > b)             return sourceLowest;
            if (checkPlaybackPos)  return sourceToCheck->GetPlaybackPercentage() > sourceLowest->GetPlaybackPercentage() ? sourceToCheck : sourceLowest;
            return sourceLowest;
        };

        // Run through all of the active sources and find the lowest priority source that can be stopped
        for (SoundObject* so : m_ActiveSounds)
        {
            /* TODO
                make sure only checking Sounds (Voices) (which could be the lowest level SoundWave),
                and handle, in some way, complex SoundObject graphs that may contain multiple Waves.
                Should probably keep track of Active Sources and Active Sounds separatelly (e.i. implement ActiveSound abstraction)
            */
            if(auto* source = dynamic_cast<SoundObject*> (so))
            {
                if (source->IsStopping())
                {
                    lowestPriStoppingSource = getLowerPriority(source, lowestPriStoppingSource);
                }
                else
                {
                    if (!source->IsLooping())
                    {
                        // Checking playback percentage here, in case the volume weighted prioprity is the same
                        lowestPriNonLoopingSource = getLowerPriority(source, lowestPriNonLoopingSource, true);
                    }
                    else
                    {
                        lowestPriSource = getLowerPriority(source, lowestPriSource);
                    }
                }
            }
        }

        SoundObject* releasedSoundSource;

        if      (lowestPriStoppingSource)   releasedSoundSource = lowestPriNonLoopingSource;
        else if (lowestPriNonLoopingSource) releasedSoundSource = lowestPriNonLoopingSource;
        else                                releasedSoundSource = lowestPriSource;

        AL_CORE_ASSERT(releasedSoundSource);
        
        releasedSoundSource->StopNow();

        // Need to make sure we remove released source from "starting sounds"
        // in case user tries to play more than max number of sounds in one call
        const auto startingSound = std::ranges::find_if(m_SoundsToStart,
            [releasedSoundSource](const SoundObject* sound) { return sound == releasedSoundSource; });

        if (startingSound != m_SoundsToStart.end())
        {
            m_SoundsToStart.erase(startingSound);

            LOG_VOICES("Voice released, ID {0}", releasedSoundSource->m_SoundSourceID);
        }

        ReleaseFinishedSources();

#if DBG_VOICES
        AL_CORE_ASSERT(releasedSoundSource->m_PlayState == Sound::ESoundPlayState::Stopped);
#endif
        AL_CORE_ASSERT(!m_SourceManager.m_FreeSourcIDs.empty());

        /* Other possible way: 
           1. check if any of the sources already Stopping
           2. check the lowest priority
           3. check lowes volume
           4. check the farthest distance from the listener
           5. check playback time left
        */

        return releasedSoundSource;
    }

#if OLD_API
    Sound* MiniAudioEngine::GetSoundForAudioComponent(uint64_t audioComponentID)
    {
        auto sceneID = s_Instance->m_CurrentSceneID;
        return m_ComponentSoundMap.Get(sceneID, audioComponentID).value_or(nullptr);
    }

    Sound* MiniAudioEngine::GetSoundForAudioComponent(uint64_t audioComponentID, const Ref<SoundConfig>& sourceConfig)
    {
		AL_PROFILE_FUNC();

        AL_CORE_ASSERT(AudioThread::IsAudioThread());

        /* TODO "Virtualization"
             Instead of completely releasing active source if exceeded pool limit, 
             silence one of the Active Sound Sources (check priorities).
             For this to work nicely, might need to keep the "silenced" Active Sound Source
             in some sort of "inactive" form to resume playing when other voices released.
             Or just return "Inactive" Sound Source to the component and on the main Update() loop
             start the "Inactive" sources when there are free Voices available.
         */

        auto sceneID = s_Instance->m_CurrentSceneID;

        // If component already has an active sound, return reference to the active sound
        if (auto* s = m_ComponentSoundMap.Get(sceneID, audioComponentID).value_or(nullptr)) return s;

        // TODO: For now just handling basic Sounds, more complex SoundObjects later
        Sound* sound = nullptr;

        int freeID;
        if(!m_SourceManager.GetFreeSourceId(freeID))
        {
            // Stop lowest priority source
            FreeLowestPrioritySource();
            m_SourceManager.GetFreeSourceId(freeID);
        }

        sound = m_SoundSources.at(freeID);
        // Associate Sound object with the AudioComponent
        sound->m_AudioComponentID  = audioComponentID;
        sound->m_AudioObjectID = 0;
        sound->m_EventID = 0;

        //? it is not ideal to associate sound with scene this way, but it works like a charm
        sound->m_SceneID  = sceneID;

        //? this is weird for now, because SourceManager calls back AudioEngine to init get the source by ID
        // TODO: move m_SoundSources to SourceManager
        if(!m_SourceManager.InitializeSource(freeID, sourceConfig))
        {
            // TODO: release resource if failed to initialize
            return nullptr;
        }

        m_ComponentSoundMap.Add(sceneID, audioComponentID, sound);
        m_ActiveSounds.push_back(sound);

        return sound;
    }

    //==================================================================================

    void MiniAudioEngine::SubmitSoundToPlay(uint64_t audioComponentID, const Ref<SoundConfig>& sourceConfig)
    {
		AL_PROFILE_FUNC();

        auto startSound = [this, audioComponentID, sourceConfig]
        {
            if (Sound* sound = GetSoundForAudioComponent(audioComponentID, sourceConfig))
            {
                sound->onPlaybackComplete = [this, audioComponentID]
                {
                    if (auto* ac = GetAudioComponentFromID(m_CurrentSceneID, audioComponentID))
                    {
                        ac->bMarkedForDestroy = true; //? why is this here? Should there be a check if this is a one-shot
                    }
                };

                sound->SetVolume(sourceConfig->VolumeMultiplier);
                sound->SetPitch(sourceConfig->PitchMultiplier);
                m_SoundsToStart.push_back(sound);
            }
        };
        AudioThread::IsAudioThread() ? startSound() : ExecuteOnAudioThread(startSound, "StartSound");
    }
#endif

    bool MiniAudioEngine::SubmitSoundToPlay(uint64_t audioComponentID)
    {
		AL_PROFILE_FUNC();

        if(const auto* ac = GetAudioComponentFromID(m_CurrentSceneID, audioComponentID))
        {
            if (const auto objectID = m_ComponentObjectMap.Get(m_CurrentSceneID, audioComponentID))
            {
                return PostTrigger(ac->StartCommandID, *objectID);
            }

            AL_CORE_ASSERT(false, "AudioComponent doesn't have associated AudioObject!");
            return false;
        }

        AL_CORE_ERROR("AudioComponent with ID {0} doesn't exist!", audioComponentID);
        return false;
    }

    bool MiniAudioEngine::StopActiveSoundSource(uint64_t audioComponentID)
    {
        if (!m_ComponentObjectMap.Get(m_CurrentSceneID, audioComponentID).has_value()) return false;

        auto stopSound = [this, audioComponentID] 
        {
            //=== Audio Objects API
            
            // Stop Active Sound Sources associated to the AudioComponent's AudioObject

            if (const auto objectID = m_ComponentObjectMap.Get(m_CurrentSceneID, audioComponentID))
            {
                if (const auto activeSoundIDs = m_ObjectSourceMap.GetActiveSounds(*objectID))
                {
                    for (auto& soundID : *activeSoundIDs)
<<<<<<< HEAD
                    {
	                    m_SoundSources[soundID]->Stop();
                    }
=======
                        m_SoundSources[soundID]->Stop();
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
                }
            }
        };

        AudioThread::IsAudioThread() ? stopSound() : ExecuteOnAudioThread(stopSound, "StopSound");

        return true;
    }

    bool MiniAudioEngine::PauseActiveSoundSource(uint64_t audioComponentID)
    {
        if (!m_ComponentObjectMap.Get(m_CurrentSceneID, audioComponentID).has_value()) return false;

        auto pauseSound = [this, audioComponentID]
        {
            //=== Audio Objects API

            // Pause Active Sound Sources associated to the AudioComponent's AudioObject

            if (const auto objectID = m_ComponentObjectMap.Get(m_CurrentSceneID, audioComponentID))
            {
                if (const auto activeSoundIDs = m_ObjectSourceMap.GetActiveSounds(*objectID))
                {
                    for (auto& soundID : *activeSoundIDs)
<<<<<<< HEAD
                    {
	                    m_SoundSources[soundID]->Pause();
                    }
=======
                        m_SoundSources[soundID]->Pause();
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
                }
            }
        };

        AudioThread::IsAudioThread() ? pauseSound() : ExecuteOnAudioThread(pauseSound, "PauseSound");

        return true;
    }

    bool MiniAudioEngine::ResumeActiveSoundSource(uint64_t audioComponentID)
    {
        if (!m_ComponentObjectMap.Get(m_CurrentSceneID, audioComponentID).has_value()) return false;


        auto resumeSound = [this, audioComponentID]
        {
            //=== Audio Objects API

            // Resume Active Sound Sources associated to the AudioComponent's AudioObject

            if (const auto objectID = m_ComponentObjectMap.Get(m_CurrentSceneID, audioComponentID))
            {
                if (const auto activeSoundIDs = m_ObjectSourceMap.GetActiveSounds(*objectID))
                {
                    for (auto& soundID : *activeSoundIDs)
                    {
                        const SoundObject* sound = m_SoundSources[soundID];

                        // Only re-start sound if it wasn explicitly paused
                        if (sound->GetPlayState() == ESoundPlayState::Paused)
                        {
                            sound->Play();
                        }
                    }
                }
            }
        };

        AudioThread::IsAudioThread() ? resumeSound() : ExecuteOnAudioThread(resumeSound, "PauseSound");

        return true;
    }

    bool MiniAudioEngine::StopEventID(EventID playingEvent)
    {
        if (m_EventRegistry.GetNumberOfSources(playingEvent) <= 0)
        {
            // This might be unnecesary, but for the time being is useful for debugging.
            AL_CONSOLE_LOG_WARN("Audio. Trying to stop event that's not in the active events registry.");
            return false;
        }

        auto stopEventSources = [this, playingEvent]
        {
            for (auto& sourceID : m_EventRegistry.Get(playingEvent).ActiveSources)
            {
                m_SoundSources[sourceID]->Stop();
            }
        };

        AudioThread::IsAudioThread() ? stopEventSources() : ExecuteOnAudioThread(stopEventSources, "StopEventID");

        return true;
    }

<<<<<<< HEAD
    bool MiniAudioEngine::PauseEventID(const EventID& playingEvent)
=======
    bool MiniAudioEngine::PauseEventID(EventID playingEvent)
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
    {
        if (m_EventRegistry.GetNumberOfSources(playingEvent) <= 0) return false;

        auto pauseEventSources = [this, playingEvent]
        {
            for (auto& sourceID : m_EventRegistry.Get(playingEvent).ActiveSources)
            {
                m_SoundSources[sourceID]->Pause();
            }
        };

        AudioThread::IsAudioThread() ? pauseEventSources() : ExecuteOnAudioThread(pauseEventSources, "PauseEventID");

        return true;
    }

<<<<<<< HEAD
    bool MiniAudioEngine::ResumeEventID(const EventID& playingEvent)
=======
    bool MiniAudioEngine::ResumeEventID(EventID playingEvent)
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
    {
        if (m_EventRegistry.GetNumberOfSources(playingEvent) <= 0) return false;

        auto resumeEventSources = [this, playingEvent]
        {
            for (auto& sourceID : m_EventRegistry.Get(playingEvent).ActiveSources)
            {
                const SoundObject* sound = m_SoundSources[sourceID];

                // Only re-start sound if it wasn explicitly paused
                if (sound->GetPlayState() == ESoundPlayState::Paused)
                {
                    sound->Play();
                }
            }
        };

        AudioThread::IsAudioThread() ? resumeEventSources() : ExecuteOnAudioThread(resumeEventSources, "ResumeEventID");

        return true;
    }

    bool MiniAudioEngine::IsSoundForComponentPlaying(uint64_t audioComponentID)
    {
        //=== Audio Objects API
        if (auto objectID = m_ComponentObjectMap.Get(m_CurrentSceneID, audioComponentID)) return m_ObjectEventsRegistry.GetNumberOfEvents(*objectID);

        return false;
    }


    //==================================================================================

    // TODO: move this to SourceManager
    void MiniAudioEngine::UpdateSources()
    {
        AL_PROFILE_FUNC();

        {
            // Bulk update all of the sources
            std::scoped_lock lock{ m_UpdateSourcesLock };

            // 1. Update positioning of the AudioObjects.

            // TODO: test performance of this being in a separate loop vs merged with the 2.

            for (auto& data : m_SourceUpdateData)
            {
                if (auto objectID = m_ComponentObjectMap.Get(m_CurrentSceneID, data.entityID))
                {
                    if (m_AudioObjects.contains(*objectID))
                    {
                        auto& audioObject = m_AudioObjects.at(*objectID);
                        audioObject.SetTransform(data.Transform);
                        audioObject.SetVelocity(data.Velocity);
                    }
                    else
                    {
                        //? This hits when switching scenes in the editor. Need to investigate further.
                        AL_CORE_ASSERT(false, "Invalid object ID " + std::to_string(*objectID));
                    }
                }
            }

            // 2. Update Volume, Velocity and Pitch

            for (const auto& data : m_SourceUpdateData)
            {
                // TODO: update attached objects with an offset

                if (auto objectID = m_ComponentObjectMap.Get(m_CurrentSceneID, data.entityID))
                {
                    if (auto activeSources = m_ObjectSourceMap.GetActiveSounds(*objectID))
                    {
                        for (SourceID sourceID : *activeSources)
                        {
                            const auto* sound = m_SoundSources.at(sourceID);

                            // TODO: instead of setting all of this info here, set update it from Events or Parameter controls?

                            /*auto isVelocityValid = [](const glm::vec3& velocity) {
                                auto inRange = [](auto x, auto low, auto high) {
                                    return ((x - high) * (x - low) <= 0);
                                };

                                constexpr float speedOfSound = 343.0f;
                                return !(!inRange(velocity.x, -speedOfSound, speedOfSound)
                                    || !inRange(velocity.y, -speedOfSound, speedOfSound)
                                    || !inRange(velocity.z, -speedOfSound, speedOfSound));
                            };
                           
                            if(!isVelocityValid(data.Velocity))
                            {
                                //AL_CORE_ASSERT(false);
                                AL_CORE_ERROR("[AudioEngine] Invalid Velocity from Physics actor. ({0})", sound->m_DebugName);
                                //AL_CORE_ERROR("Velocity: {0}, {1}, {2}", data.Velocity.x, data.Velocity.y, data.Velocity.z);
                            }*/

                            // order for updating the values somewhat matching order of corresponding values of their backend data source
                            sound->SetVolume(data.VolumeMultiplier);
                            sound->SetPitch(data.PitchMultiplier);
                            //sound->SetLocation(data.Position);
                        }
                    }
                    else
                    {
                        //AL_CORE_ASSERT(false, "AudioObject associated to given AudioComponent doesn't have any Active Sources.");
                    }
                }
                else
                {
                    //AL_CORE_ASSERT(false, "There's no AudioObject associated to given AudioComponent.");
                    //AL_CONSOLE_LOG_WARN("[AudioEngine] UpdateSources: There's no AudioObject associated to updating AudioComponent.");
                }
            }
        }

        // 3. Update position of the sound sources from associated AudioObjects, which can originate from AudioComponent or not.

        //ScopedTimer timer("UpdateSources");
        
        // PARALLEL
#if 1
        AL_PROFILE_FUNC("MiniAudioEngine::UpdateSources - USP Loop");

        std::for_each(std::execution::par, m_AudioObjects.begin(), m_AudioObjects.end(), [&](std::pair<const UUID, AudioObject>& IDObjectPair)
            {
                auto& [objectID, audioObject] = IDObjectPair;
                if (const auto activeSoundIDs = m_ObjectSourceMap.GetActiveSounds(objectID))
                {
                    // TODO: don't update sources that do not requre update? Although still need to update all of the sources if Listener position has changed
                    for (auto& sourceID : *activeSoundIDs)
                    {
                        m_SourceManager.m_Spatializer->UpdateSourcePosition(sourceID, audioObject.GetTransform(), audioObject.GetVelocity());
                    }
                }

            });
#else
        for (auto& [objectID, audioObject] : m_AudioObjects)
        {
            if (auto activeSoundIDs = m_ObjectSourceMap.GetActiveSounds(objectID))
            {
                // TODO: don't update sources that do not requre update? Although still need to update all of the sources if Listener position has changed
                for (auto& sourceID : *activeSoundIDs)
                {
                    Audio::Transform transform = audioObject.GetTransform();
                    m_SourceManager.m_Spatializer->UpdateSourcePosition(sourceID, transform);

                }
            }
        }
#endif // PARALLEL
    }

    void MiniAudioEngine::SubmitSourceUpdateData(std::vector<SoundSourceUpdateData> updateData)
    {
        {
            std::scoped_lock lock{ m_UpdateSourcesLock };
            m_SourceUpdateData.swap(updateData);
        }
    }

    void MiniAudioEngine::UpdateListener()
    {
        if (m_AudioListener.HasChanged(true))
        {
            const Audio::Transform transform = m_AudioListener.GetPositionDirection();
            glm::vec3 vel;
            m_AudioListener.GetVelocity(vel);
            ma_engine_listener_set_position(&m_Engine, 0, transform.Position.x, transform.Position.y, transform.Position.z);
            ma_engine_listener_set_direction(&m_Engine, 0, transform.Orientation.x, transform.Orientation.y, transform.Orientation.z);
            ma_engine_listener_set_world_up(&m_Engine, 0, transform.Up.x, transform.Up.y, transform.Up.z);
            ma_engine_listener_set_velocity(&m_Engine, 0, vel.x, vel.y, vel.z);

            auto [innerAngle, outerAngle] = m_AudioListener.GetConeInnerOuterAngles();
            const float outerGain = m_AudioListener.GetConeOuterGain();
            ma_engine_listener_set_cone(&m_Engine, 0, innerAngle, outerAngle, outerGain); //? this is not thread safe internally


            // Need to update all Spatializer sources when listener position changes
            m_SourceManager.m_Spatializer->UpdateListener(transform, vel);
        }
    }

    void MiniAudioEngine::UpdateListenerPosition(const Audio::Transform& newTransform)
    {
        if (m_AudioListener.PositionNeedsUpdate(newTransform))
        {
            m_AudioListener.SetNewPositionDirection(newTransform);
        }
    }

    void MiniAudioEngine::UpdateListenerVelocity(const glm::vec3& newVelocity)
    {
        auto isVelocityValid = [] (const glm::vec3& velocity) {
            auto inRange = [](auto x, auto low, auto high) { 
                return ((x - high) * (x - low) <= 0);
            };

            constexpr float speedOfSound = 343.0f;
            return !(!inRange(velocity.x, -speedOfSound, speedOfSound)
                  || !inRange(velocity.y, -speedOfSound, speedOfSound)
                  || !inRange(velocity.z, -speedOfSound, speedOfSound)); };

        //if (isVelocityValid(newVelocity))

        AL_CORE_ASSERT(isVelocityValid(newVelocity));

        m_AudioListener.SetNewVelocity(newVelocity);
    }

    void MiniAudioEngine::UpdateListenerConeAttenuation(float innerAngle, float outerAngle, float outerGain)
    {
        m_AudioListener.SetNewConeAngles(innerAngle, outerAngle, outerGain);
    }

    void MiniAudioEngine::ReleaseFinishedSources()
    {
        AL_PROFILE_FUNC();

        for (int i = static_cast<int>(m_ActiveSounds.size()) - 1; i >= 0; i--)
        {
            ////if (SoundObject* source = dynamic_cast<SoundObject*>(m_ActiveSounds[i]))
            ////{
            const SoundObject* source = m_ActiveSounds.at(i);
            if (source->IsFinished())
            {
                m_ActiveSounds.erase(m_ActiveSounds.begin() + i);

                // If AudioComponentID is 0, this sound is associated to an AudioObject from the new API, not to an AudioComponent
                const uint64_t objectID = source->m_AudioObjectID;
                if (objectID != 0)
                {
                    m_ObjectSourceMap.Remove(objectID, source->m_SoundSourceID);

                    // TODO: move this stuff into a Registry or a Manager class of some sort

                    // If this EventID doesn't have any more Sources playing, remove SourceID from EventsRegistry
                    if (m_EventRegistry.RemoveSource(source->m_EventID, source->m_SoundSourceID))
                    {
                        // If all Actions of the Event were handled (e.g. this Play Action was the last one),
                        // remove Event from the object registry.

                        auto info = m_EventRegistry.Get(source->m_EventID);
                        TriggerCommand& trigger = std::get<TriggerCommand>(*info.CommandState);
                        auto& actions = trigger.Actions.GetVector();

                        if (std::ranges::all_of(actions, [](const TriggerAction& action) {return action.Handled; }))
                        {
                            m_ObjectEventsRegistry.Remove(objectID, source->m_EventID);
                            m_EventRegistry.Remove(source->m_EventID);

                            std::scoped_lock lock{ s_Stats.mutex };
                            s_Stats.ActiveEvents = m_EventRegistry.Count();
                        }
                    }
            
                    // If the audio object was released by the user while associated sound was playing,
                    // we can release the object now.
                    {
                        std::scoped_lock lock{ m_ObjectsLock };
                        if (const auto* object = GetAudioObject(objectID).value_or(nullptr))
                        {
                            if (object->m_Released)
                            {
                                ReleaseAudioObject(objectID);
                            }
                        }
                    }
                }
                else
                {
                    AL_CORE_ASSERT(false, "Sound Source must have had associated ObjectID assigned!");
                }

                // Return Sound Source for reuse
                m_SourceManager.ReleaseSource(source->m_SoundSourceID);

                LOG_VOICES("FreeSourceIDs pushed ID {0}", source->m_SoundSourceID);

                {
                    std::scoped_lock lock{ s_Stats.mutex };
                    s_Stats.NumActiveSounds = static_cast<uint32_t>(m_ActiveSounds.size());
                }
            }
            ////}
        }
    }

    void MiniAudioEngine::Update(Timestep ts)
    {
        // AudioThread tasks handled before this Update function

        if(m_PlaybackState == EPlaybackState::Playing)
        {

            //---  Execute queued commands ---
            //--------------------------------

            for (int i = static_cast<int>(m_CommandQueue.size()) - 1; i >= 0; i--)
            {
                auto& [type, info] = m_CommandQueue.front();

                // Flag to add a Command back to the queue and process/complete later
                // Play Action is exception, because it's handled when the source playback is complete.
                bool commandHandled = true;

                switch (type)
                {
                case ECommandType::Trigger:
                {
                    // Get persistent state object for this Event
                    TriggerCommand& trigger = std::get<TriggerCommand>(*info.CommandState);

                    //? should this be for the whole Event, or per Action?
                    if (trigger.DelayExecution)
                        trigger.DelayExecution = false;

                    for (auto& action : trigger.Actions.GetVector())
                    {
                        if (!action.Target && action.Type != EActionType::StopAll 
                                           && action.Type != EActionType::PauseAll
                                           && action.Type != EActionType::ResumeAll
                                           && action.Type != EActionType::SeekAll)
                        {
                            AL_CORE_ERROR("One of the actions of audio trigger ({0}) doesn't have a target assigned!", trigger.DebugName);
                            action.Handled = true;
                            continue;
                        }

                        //! in the future migh want some Actions to be able to ignore this flag
                        if (trigger.DelayExecution) break;

                        // If an Action is already handled, this means we have delayed the execution of some other Action of this Event
                        // We need to process only unhandled Actions.
                        if (action.Handled) continue;


                        /* TODO:  Handle Global context type - action.Context
                                     If the context is Global, execute this Action to this target on all of the AudioObjects
                           */
                        switch (action.Type)
                        {
                        case EActionType::Play:
                            // Play action.Target on the Context object
                            //AL_CORE_ASSERT(m_ActiveSounds.size() < m_NumSources && m_SoundsToStart.size() < m_NumSources);
                            if (auto* sound = InitiateNewVoice(info.ObjectID, info.EventID, action.Target))
                            {
                                Audio::Transform spawnLocation;
                                {
                                    //? not ideal
                                    std::shared_lock lock{ m_ObjectsLock };
                                    spawnLocation = m_AudioObjects.at(info.ObjectID).GetTransform();
                                }

                                // Set spawn location
                                //sound->SetLocation(spawnLocation.Position, spawnLocation.Orientation);
                                m_SourceManager.m_Spatializer->UpdateSourcePosition(sound->m_SoundSourceID, spawnLocation);

                                m_EventRegistry.AddSource(info.EventID, sound->m_SoundSourceID);
                                m_SoundsToStart.push_back(sound);

                                LOG_EVENTS("GameObject: Source PLAY");
                            }
                            else AL_CORE_ERROR("Failed to initialize new Voice for audio object");

                            action.Handled = true;

                            break;
                        case EActionType::Pause:

                            if (action.Context == EActionContext::GameObject)
                            {
                                // Pause target on the context object
                                if (auto activeSoundIDs = m_ObjectSourceMap.GetActiveSounds(info.ObjectID))
                                {
                                    for (auto& sourceID : *activeSoundIDs)
                                    {
                                        auto* sound = m_SoundSources.at(sourceID);
                                        if (sound->m_SoundConfig == action.Target)
                                        {
                                            // If Play was called on this sound withing this Event (or within this Update),
                                            // need to remove it from Starting Sounds
                                            // TODO: wrap in a function?
                                            if (auto it = std::ranges::find(m_SoundsToStart, sound); it != m_SoundsToStart.end())
                                            {
                                                m_SoundsToStart.erase(it);
                                            }

                                            sound->Pause();
                                        }
                                        LOG_EVENTS("GameObject: Source PAUSE");
                                    }
                                }
                                else AL_CORE_ERROR("No Active Sources for object to Pause");
                            }
                            else // --- Global context
                            {
                                for (auto* sound : m_ActiveSounds)
                                {
                                    if (sound->m_SoundConfig == action.Target)
                                    {
                                        // If Play was called on this sound withing this Event (or within this Update),
                                        // need to remove it from Starting Sounds
                                        // TODO: wrap in a function?
                                        if (auto it = std::ranges::find(m_SoundsToStart, sound); it != m_SoundsToStart.end())
                                        {
                                            m_SoundsToStart.erase(it);
                                        }

                                        sound->Pause();
                                    }

                                    LOG_EVENTS("Global: Source PAUSE");
                                }
                            }

                            action.Handled = true;
                            break;
                        case EActionType::Resume:

                            if (action.Context == EActionContext::GameObject)
                            {
                                // Resume target on the context object
                                if (auto activeSoundIDs = m_ObjectSourceMap.GetActiveSounds(info.ObjectID))
                                {
                                    action.Handled = true;

                                    for (auto& sourceID : *activeSoundIDs)
                                    {
                                        auto* sound = m_SoundSources.at(sourceID);
                                        if (sound->m_SoundConfig == action.Target)
                                        {
                                            // Making sure we only re-start sound if it wasn explicitly paused
                                            if(sound->GetPlayState() == ESoundPlayState::Paused)
                                            {
                                                sound->Play();
                                            }
                                            else if (sound->GetPlayState() == ESoundPlayState::Pausing)
                                            {
                                                //? This is for testing for now, but should probably be handled in Sound object.
                                                //? In fact, the sound could just reverse fade back to its normal volume level.
                                                //? Or straight up cancel the pausing.
                                        
                                                // If the sound is Pausing, delay the Resume Action and let its stop-fade to finish
                                                action.Handled = false;
                                                commandHandled = false;
                                                trigger.DelayExecution = true;
                                            }
                                        }
                                        LOG_EVENTS("GameObject: Source RESUME");
                                    }
                                }
                                else
                                {
                                    AL_CORE_ERROR("No Active Sources for object to Resume");
                                    action.Handled = true;
                                }
                            }
                            else // --- Global context
                            {
                                action.Handled = true;

                                for (auto* sound : m_ActiveSounds)
                                {
                                    if (sound->m_SoundConfig == action.Target)
                                    {
                                        // Making sure we only re-start sound if it wasn explicitly paused
                                        if (sound->GetPlayState() == ESoundPlayState::Paused)
                                        {
                                            sound->Play();
                                        }
                                        else if (sound->GetPlayState() == ESoundPlayState::Pausing)
                                        {
                                            //? This is for testing for now, but should probably be handled in Sound object.
    
                                            //? This might not work for resuming multiple sources
                                            action.Handled = false;
                                            commandHandled = false;
                                            trigger.DelayExecution = true;
                                        }
                                    }

                                    LOG_EVENTS("Global: Source RESUME");
                                }
                            }
                        
                            break;
                        case EActionType::Stop:

                            if (action.Context == EActionContext::GameObject)
                            {
                                // Stop target on the context object
                                if (auto activeSoundIDs = m_ObjectSourceMap.GetActiveSounds(info.ObjectID))
                                {
                                    for (auto& sourceID : *activeSoundIDs)
                                    {
                                        auto* sound = m_SoundSources.at(sourceID);
                                        if (sound->m_SoundConfig == action.Target)
                                        {
                                            // If Play was called on this sound withing this Event (or within this Update),
                                            // need to remove it from Starting Sounds
                                            // TODO: wrap in a function?
                                            if(auto it = std::ranges::find(m_SoundsToStart, sound); it != m_SoundsToStart.end())
                                            {
                                                m_SoundsToStart.erase(it);
                                            }

                                            // Still calling Stop to flag it "Finished" and free resources / put it back in pool
                                            sound->Stop();
                                        }
                                        LOG_EVENTS("GameObject: Source STOP");
                                    }
                                }
                                else AL_CORE_ERROR("No Active Sources for object to Stop");
                            }
                            else // --- Global context
                            {
                                for (auto* sound : m_ActiveSounds)
                                {
                                    if (sound->m_SoundConfig == action.Target)
                                    {
                                        // If Play was called on this sound withing this Event (or within this Update),
                                        // need to remove it from Starting Sounds
                                        // TODO: wrap in a function?
                                        if (auto it = std::ranges::find(m_SoundsToStart, sound); it != m_SoundsToStart.end())
                                        {
                                            m_SoundsToStart.erase(it);
                                        }

                                        // Still calling Stop to flag it "Finished" and free resources / put it back in pool
                                        sound->Stop();
                                    }
                                    LOG_EVENTS("Global: Source STOP");
                                }
                            }

                            action.Handled = true;
                            break;
                        case EActionType::StopAll:

                            if (action.Context == EActionContext::GameObject)
                            {
                                if (auto activeSoundIDs = m_ObjectSourceMap.GetActiveSounds(info.ObjectID))
                                {
								    for (auto& sourceID : *activeSoundIDs)
								    {
									    auto* sound = m_SoundSources.at(sourceID);

                                        if (auto it = std::ranges::find(m_SoundsToStart, sound); it != m_SoundsToStart.end())
                                        {
                                            m_SoundsToStart.erase(it);
                                        }

                                        // Still calling Stop to flag it "Finished" and free resources / put it back in pool
									    sound->Stop();
								    }
                                }

                                LOG_EVENTS("GameObject: StopAll");
                            }
                            else
                            {
                                m_SoundsToStart.clear();
                                for (auto* sound : m_ActiveSounds)
                                {
                                    sound->Stop();
                                }
                                LOG_EVENTS("Global: StopAll");
                            }

                            action.Handled = true;
                            break;
                        case EActionType::PauseAll:

                            if (action.Context == EActionContext::GameObject)
                            {
                                if (auto activeSoundIDs = m_ObjectSourceMap.GetActiveSounds(info.ObjectID))
                                {
                                    for (auto& sourceID : *activeSoundIDs)
                                    {
                                        auto* sound = m_SoundSources.at(sourceID);

                                        // If Play was called on this sound withing this Event (or within this Update),
                                        // need to remove it from Starting Sounds
                                        if (auto it = std::ranges::find(m_SoundsToStart, sound); it != m_SoundsToStart.end())
                                        {
                                            m_SoundsToStart.erase(it);
                                        }

                                        sound->Pause();
                                    }
                                }

                                LOG_EVENTS("GameObject: PauseAll");
                            }
                            else
                            {
                                m_SoundsToStart.clear();
                                for (auto* sound : m_ActiveSounds)
                                {
                                    sound->Pause();
                                }
                                LOG_EVENTS("Global: PauseAll");
                            }

                            action.Handled = true;
                            break;
                        case EActionType::ResumeAll:

                            if (action.Context == EActionContext::GameObject)
                            {
                                if (auto activeSoundIDs = m_ObjectSourceMap.GetActiveSounds(info.ObjectID))
                                {
                                    action.Handled = true;

                                    for (auto& sourceID : *activeSoundIDs)
                                    {
                                        auto* sound = m_SoundSources.at(sourceID);

                                        // Making sure we only re-start sound if it wasn explicitly paused
                                        if (sound->GetPlayState() == ESoundPlayState::Paused)
                                        {
                                            sound->Play();
                                        }
                                        else if (sound->GetPlayState() == ESoundPlayState::Pausing)
                                        {
                                            //? This is for testing for now, but should probably be handled in Sound object.

                                            //? This might not work for resuming multiple sources
                                            action.Handled = false;
                                            commandHandled = false;
                                            trigger.DelayExecution = true;
                                        }
                                    }
                                }

                                LOG_EVENTS("GameObject: ResumeAll");
                            }
                            else
                            {
                                action.Handled = true;

                                for (auto* sound : m_ActiveSounds)
                                {
                                    // Making sure we only re-start sound if it wasn explicitly paused
                                    if (sound->GetPlayState() == ESoundPlayState::Paused)
                                    {
                                        sound->Play();
                                    }
                                    else if (sound->GetPlayState() == ESoundPlayState::Pausing)
                                    {
                                        //? This is for testing for now, but should probably be handled in Sound object.

                                        //? This might not work for resuming multiple sources
                                        action.Handled = false;
                                        commandHandled = false;
                                        trigger.DelayExecution = true;
                                    }
                                }
                                LOG_EVENTS("Global: ResumeAll");
                            }

                            break;
                        default:
                            action.Handled = true;
                            break;
                        }

                        /* TODO: if action.Handled == false (e.g. delayed execution, or interpolating Action)
                                    tick timer and, or push back to the queue
                            */
                    }

                    // Checking if != Play allows to push the Command back to the queue to handle later
                    // and prevent calling other Play Actions again if their sources are still playing.
                    auto& actions = trigger.Actions.GetVector();

                    // If all Actions have been handled, remove Event from the registry
                    if (std::ranges::all_of(actions, [](const TriggerAction& action) {return action.Handled && action.Type != EActionType::Play; }))
                    {
                        m_ObjectEventsRegistry.Remove(info.ObjectID, info.EventID);
                        m_EventRegistry.Remove(info.EventID);

                        std::scoped_lock lock{ s_Stats.mutex };
                        s_Stats.ActiveEvents = m_EventRegistry.Count();
                    }

                    break;
                }
                case ECommandType::Switch: break;
                case ECommandType::State: break;
                case ECommandType::Parameter: break;
                default: break;
                }

                // TODO: Events might require timestep for interpolation of some kind,
                //       or some other time tracking mechanism.
                if (!commandHandled)
                {
                    m_CommandQueue.push(m_CommandQueue.front());
                }

                m_CommandQueue.pop();
            }


            //--- AudioEngine Update ---
            //--------------------------
            UpdateListener();

            UpdateSources();

            // Start sounds requested to start
            for (auto* sound : m_SoundsToStart)
            {
                sound->Play();
                {
                    std::scoped_lock lock{ s_Stats.mutex };
                    s_Stats.NumActiveSounds = static_cast<uint32_t>(m_ActiveSounds.size());
                }
            }
            m_SoundsToStart.clear();

            for (auto* sound : m_ActiveSounds)
            {
                sound->Update(ts);
            }
        }
        else if(m_PlaybackState == EPlaybackState::Paused)
        {
            // If any sound is still stopping, or pausing, continue to Update
            if(std::ranges::any_of(m_ActiveSounds, [](const SoundObject* sound)
            {
                return (sound->GetPlayState() == ESoundPlayState::Pausing)
                    || (sound->GetPlayState() == ESoundPlayState::Stopping);
            }))
            {
                for (auto* sound : m_ActiveSounds)
                {
                    sound->Update(ts);
                }
            }
        }

        ReleaseFinishedSources();
    }

    void MiniAudioEngine::RegisterNewListener(AudioListenerComponent& listenerComponent)
    {
        // TODO
    }

    //==================================================================================

    SoundObject* MiniAudioEngine::InitiateNewVoice(UUID objectID, EventID eventID, const Ref<SoundConfig>& sourceConfig)
    {
        AL_CORE_ASSERT(AudioThread::IsAudioThread());

        auto sceneID = m_CurrentSceneID;

        // TODO: For now just handling basic Sounds, more complex SoundObjects later
        SoundObject* sound = nullptr;

        int freeID;
        if (!m_SourceManager.GetFreeSourceId(freeID))
        {
            // Stop lowest priority source
            FreeLowestPrioritySource();
            m_SourceManager.GetFreeSourceId(freeID);
            LOG_VOICES("Got released voice ID {0}", freeID);
        }

        sound = m_SoundSources.at(freeID);

        // Associate Voice with the Objcet
        sound->m_AudioObjectID = objectID;
        sound->m_EventID = eventID;

        //? it is not ideal to associate sound with scene this way, but it works like a charm
        sound->m_SceneID = sceneID;

        //? this is weird for now, because SourceManager calls back AudioEngine to init get the source by ID
        // TODO: move m_SoundSources to SourceManager
        if (!m_SourceManager.InitializeSource(freeID, sourceConfig))
        {
            // TODO: release resource if failed to initialize
            AL_CORE_ASSERT(false, "Failed to initialize sound source!");
            return nullptr;
        }

        //? not ideal, but needed to clear the active event triggered playback of this sound
        sound->m_SoundConfig = sourceConfig;

        m_ObjectSourceMap.Add(objectID, freeID);
        m_ActiveSounds.push_back(sound);

        return sound;
    }

    UUID MiniAudioEngine::InitializeAudioObject(UUID objectID, const std::string& debugName, const Audio::Transform& objectPosition /*= Audio::Transform()*/)
    {
        size_t numObjects;
        {
            //? not ideal because at the start of a scene game might request a large number of objects to be initialized,
            //? which would casue this lock to be repeatedly called over and over
            //? 200 objects will take around 5 milliseconds just locking

            std::scoped_lock lock{ m_ObjectsLock };

            auto* object = &m_AudioObjects.emplace(std::make_pair( objectID, AudioObject( objectID, debugName ) )).first->second;
            object->SetTransform(objectPosition);
            numObjects = m_AudioObjects.size();
        }

        {
            std::scoped_lock lock{ s_Stats.mutex };
            s_Stats.AudioObjects = static_cast<uint32_t>(numObjects);
        }

        return objectID;
    }

    void MiniAudioEngine::ReleaseAudioObject(UUID objectID)
    {
        auto releaseObject = [this, objectID] 
        {
            // If there is an active Event referencing object, mark the object to be release later
            if (m_ObjectEventsRegistry.GetNumberOfEvents(objectID) > 0)
            {
                m_AudioObjects.at(objectID).m_Released = true;
            }
            else
            {
                m_AudioObjects.erase(objectID);
                LOG_EVENTS("Object with ID {0} released.", objectID);
                {
                    std::scoped_lock lock{ s_Stats.mutex };
                    s_Stats.AudioObjects = static_cast<uint32_t>(m_AudioObjects.size());
                }
            }
        };

        AudioThread::IsAudioThread() ? releaseObject() : ExecuteOnAudioThread(releaseObject, "Release Object");
    }

    //? make sure this is called thread safely
    std::optional<AudioObject*> MiniAudioEngine::GetAudioObject(uint64_t objectID)
    {
        if (!m_AudioObjects.contains(objectID))
        {
            AL_CORE_ERROR("Object with ID " + std::to_string(objectID) + " was not found.");
            return {};
        }
        return &m_AudioObjects.at(objectID); // TODO: replace with safe Registry interface
    }

    bool MiniAudioEngine::SetTransform(uint64_t objectID, const Audio::Transform& objectPosition)
    {
        std::scoped_lock lock{ m_ObjectsLock };

        if (!m_AudioObjects.contains(objectID)) return false;

        m_AudioObjects.at(objectID).SetTransform(objectPosition);

        return true;
    }

    std::optional<Audio::Transform> MiniAudioEngine::GetTransform(uint64_t objectID)
    {
        std::shared_lock lock{ m_ObjectsLock };
        if (!m_AudioObjects.contains(objectID)) return {};

        return m_AudioObjects.at(objectID).GetTransform();
    }

    std::string MiniAudioEngine::GetAudioObjectInfo(uint64_t objectID)
    {
        std::shared_lock lock{ m_ObjectsLock };

        if (!m_AudioObjects.contains(objectID)) return {};

        return m_AudioObjects.at(objectID).GetDebugName();
    }

    UUID MiniAudioEngine::GetAudioObjectOfComponent(uint64_t audioComponentID)
    {
        if (const auto id = m_ComponentObjectMap.Get(m_CurrentSceneID, audioComponentID)) return *id;

        return 0;
    }

    void MiniAudioEngine::AttachObject(uint64_t audioComponentID, uint64_t audioObjectID, const glm::vec3& PositionOffset)
    {

    }

    EventID MiniAudioEngine::PostTrigger(CommandID triggerCommandID, UUID objectID)
    {
        if (triggerCommandID == 0)
        {
            AL_CORE_ERROR_TAG("Audio", "PostTrigger with empty triggerCommandID.");
            return 0;
        }

        auto& command = AudioCommandRegistry::GetCommand<TriggerCommand>(triggerCommandID);
        LOG_EVENTS("Posting audio trigger event: {0}", command.DebugName);

        // TODO: if objectID is invalid, this was intended to play as a global trigger, or a 2D sound?
        
        {
            std::shared_lock lock{ m_ObjectsLock };

            if (!GetAudioObject(objectID))
            {
                AL_CORE_ERROR_TAG("Audio", "PostTrigger. Object with ID {0} does not exist.", objectID);
                return 0;
            }
        }

        EventInfo eventInfo(triggerCommandID, objectID);

        // Add state object to the EventInfo before passing it to the registry
        eventInfo.CommandState = std::make_shared<EventInfo::StateObject>(AudioCommandRegistry::GetCommand<TriggerCommand>(triggerCommandID));

        EventID eventID = m_EventRegistry.Add(eventInfo);

        auto postTrigger = [this, triggerCommandID, objectID, eventID, eventInfo] () mutable
        {
            if (!m_ObjectEventsRegistry.Add(objectID, eventID))
            {
                // Posting Event on object that already has associated Event playing
            }

            {
                std::scoped_lock lock{ s_Stats.mutex };
                s_Stats.ActiveEvents = m_EventRegistry.Count();
            }

            // Push command to the queue.
            m_CommandQueue.push({ECommandType::Trigger, eventInfo}); // TODO: alternative option is to push playbackID and retrieve EventInfo in the Update()
        };

        AudioThread::IsAudioThread() ? postTrigger() : ExecuteOnAudioThread(postTrigger, "Post Trigger");

        return eventID;
    }

    void MiniAudioEngine::SetParameterFloat(Audio::CommandID parameterID, uint64_t objectID, float value)
    {
        if (parameterID == 0)
        {
            AL_CORE_ERROR("Audio: SetParameterFloat with empty parameterID.");
            return;
        }

        const auto setParameter = [=] 
        {
            InvokeOnActiveSounds(objectID, [=](const SoundObject* sound) { sound->SetParameter(parameterID, value); });
        };
        AudioThread::IsAudioThread() ? setParameter() : ExecuteOnAudioThread(setParameter, "Set Sound Parameter"); //? might overflow the queue
    }

    void MiniAudioEngine::SetParameterInt(Audio::CommandID parameterID, uint64_t objectID, int value)
    {
        if (parameterID == 0)
        {
            AL_CORE_ERROR("Audio: SetParameterFloat with empty parameterID.");
            return;
        }

        const auto setParameter = [=]
        {
            InvokeOnActiveSounds(objectID, [=](const SoundObject* sound) { sound->SetParameter(parameterID, value); });
        };
        AudioThread::IsAudioThread() ? setParameter() : ExecuteOnAudioThread(setParameter, "Set Sound Parameter"); //? might overflow the queue
    }

    void MiniAudioEngine::SetParameterBool(Audio::CommandID parameterID, uint64_t objectID, bool value)
    {
        if (parameterID == 0)
        {
            AL_CORE_ERROR("Audio: SetParameterFloat with empty parameterID.");
            return;
        }

        const auto setParameter = [=]
        {
            InvokeOnActiveSounds(objectID, [=](const SoundObject* sound) { sound->SetParameter(parameterID, value); });
        };
        AudioThread::IsAudioThread() ? setParameter() : ExecuteOnAudioThread(setParameter, "Set Sound Parameter"); //? might overflow the queue
    }

    void MiniAudioEngine::SetParameterFloat(Audio::CommandID parameterID, Audio::EventID playingEvent, float value)
    {
        if (m_EventRegistry.GetNumberOfSources(playingEvent) <= 0)
        {
            // This might be unnecesary, but for the time being is useful for debugging.
            AL_CONSOLE_LOG_WARN("Audio. Trying to set parameter for an event that's not in the active events registry.");
            return;
        }

        auto setParameter = [this, parameterID, playingEvent, value]
        {
            for (auto& sourceID : m_EventRegistry.Get(playingEvent).ActiveSources)
            {
                m_SoundSources[sourceID]->SetParameter(parameterID, value);
            }
        };

        AudioThread::IsAudioThread() ? setParameter() : ExecuteOnAudioThread(setParameter, "Set Sound Parameter");  //? might overflow the queue
    }

    void MiniAudioEngine::SetParameterInt(Audio::CommandID parameterID, Audio::EventID playingEvent, int value)
    {
        if (m_EventRegistry.GetNumberOfSources(playingEvent) <= 0)
        {
            // This might be unnecesary, but for the time being is useful for debugging.
            AL_CONSOLE_LOG_WARN("Audio. Trying to set parameter for an event that's not in the active events registry.");
            return;
        }

        auto setParameter = [this, parameterID, playingEvent, value]
        {
            for (auto& sourceID : m_EventRegistry.Get(playingEvent).ActiveSources)
            {
                m_SoundSources[sourceID]->SetParameter(parameterID, value);
            }
        };

        AudioThread::IsAudioThread() ? setParameter() : ExecuteOnAudioThread(setParameter, "Set Sound Parameter");  //? might overflow the queue
    }

    void MiniAudioEngine::SetParameterBool(Audio::CommandID parameterID, Audio::EventID playingEvent, bool value)
    {
        if (m_EventRegistry.GetNumberOfSources(playingEvent) <= 0)
        {
            // This might be unnecesary, but for the time being is useful for debugging.
            AL_CONSOLE_LOG_WARN("Audio. Trying to set parameter for an event that's not in the active events registry.");
            return;
        }

        auto setParameter = [this, parameterID, playingEvent, value]
        {
            for (auto& sourceID : m_EventRegistry.Get(playingEvent).ActiveSources)
            {
                m_SoundSources[sourceID]->SetParameter(parameterID, value);
            }
        };

        AudioThread::IsAudioThread() ? setParameter() : ExecuteOnAudioThread(setParameter, "Set Sound Parameter");  //? might overflow the queue
    }

    //==================================================================================

    Stats MiniAudioEngine::GetStats()
    {
        {
            std::scoped_lock lock{ s_Stats.mutex };
            s_Stats.FrameTime = AudioThread::GetFrameTime();
        }
        return MiniAudioEngine::s_Stats;
    }

    void MiniAudioEngine::StopAll(bool stopNow /*= false*/)
    {
        auto stopAll = [&, stopNow] 
        {
            m_SoundsToStart.clear();

            for (auto* sound : m_ActiveSounds) 
            {
                if (stopNow)
                {
                    dynamic_cast<Sound*>(sound)->StopNow(true, true);
                }
                else
                {
                    sound->Stop();
                }
            }
        };

        AudioThread::IsAudioThread() ? stopAll() : ExecuteOnAudioThread(stopAll, "StopAll");
    }

    void MiniAudioEngine::PauseAll()
    {
        if (m_PlaybackState != EPlaybackState::Playing)
        {
            AL_CORE_ASSERT(false, "Audio Engine is already paused.");
            return;
        }

        auto pauseAll = [&]
        {
            m_PlaybackState = EPlaybackState::Paused;

            for (const auto* sound : m_ActiveSounds)
            {
                sound->Pause();
            }
        };

        AudioThread::IsAudioThread() ? pauseAll() : ExecuteOnAudioThread(pauseAll, "PauseAudioEngine");
    }

    void MiniAudioEngine::ResumeAll()
    {
        if (m_PlaybackState != EPlaybackState::Paused)
        {
            AL_CORE_ASSERT(false, "Audio Engine is already active.");
            return;
        }

        auto resumeAll = [&]
        {
            m_PlaybackState = EPlaybackState::Playing;

            for (const auto* sound : m_ActiveSounds)
            {
                const ESoundPlayState soundPlayState = sound->GetPlayState();
                // Making sure we only re-start sound if it wasn explicitly paused
                if (soundPlayState == ESoundPlayState::Paused)
                {
                    sound->Play();
                }
                else if (soundPlayState == ESoundPlayState::Pausing)
                {
                    sound->Play();
                }
            }
        };

        AudioThread::IsAudioThread() ? resumeAll() : ExecuteOnAudioThread(resumeAll, "ResumeAudioEngine");
    }

    void MiniAudioEngine::SetSceneContext(const Ref<Scene>& scene)
    {
        auto& audioEngine = Get();

        audioEngine.StopAll();

        //? A bit of a hack to handle changing scenes in Editor context.
        //? OnSceneDestruct is not called when creating new scene, or loading a different scene.
        OnSceneDestruct(audioEngine.m_CurrentSceneID);

        audioEngine.m_SceneContext = scene;
        if (scene)
        {
           auto* newScene = audioEngine.m_SceneContext.Raw();
           const auto newSceneID = newScene->GetUUID();
           audioEngine.m_CurrentSceneID = newSceneID;

           {
              std::scoped_lock lock{ s_Stats.mutex };
              s_Stats.NumAudioComps = s_Instance->m_AudioComponentRegistry.Count(newSceneID);
           }

           const auto view = newScene->GetAllEntitiesWith<AudioComponent>();
           for (const auto entity : view)
           {
              Entity e = { entity, newScene };
              auto& audioComp = e.GetComponent<AudioComponent>();

              s_Instance->RegisterAudioComponent(e);
           }
        }
    }

    void MiniAudioEngine::OnRuntimePlaying(UUID sceneID)
    {
        auto& audioEngine = Get();

        const auto currentSceneID = audioEngine.m_CurrentSceneID;
        AL_CORE_ASSERT(currentSceneID == sceneID)

        auto newScene = Scene::GetScene(currentSceneID);

        const auto view = newScene->GetAllEntitiesWith<AudioComponent>();
        for (const auto entity : view)
        {
            Entity audioEntity = { entity, newScene.Raw() };

            auto& ac= audioEntity.GetComponent<AudioComponent>();
            if (ac.bPlayOnAwake)
            {
                auto newScene = Scene::GetScene(currentSceneID);
                // TODO: Play on awake! Duck-taped.
                //       Proper implementation requires enablement state for components.
                //       For now just checking if this component was created in Runtime scene.
                if (!newScene->IsEditorScene() && newScene->IsPlaying())
                {
                    auto translation = newScene->GetWorldSpaceTransform(audioEntity).Translation;
                    ////ac.SourcePosition = translation;
                    ////ac.SoundConfig.SpawnLocation = translation;
                    audioEngine.SubmitSoundToPlay(audioEntity.GetUUID());
                }
            }
        }

        //AL_CORE_INFO("ON RUNTIME PLAYING");
    }

    void MiniAudioEngine::OnSceneDestruct(UUID sceneID)
    {
        auto& instance = Get();

        if (auto sceneObjects = instance.m_ComponentObjectMap.Get(sceneID))
        {
            for (auto& objectID : *sceneObjects | std::views::values)
            {
                instance.ReleaseAudioObject(objectID);
            }
        }
        instance.m_ComponentObjectMap.Clear(sceneID);
        instance.m_AudioComponentRegistry.Clear(sceneID);

        //AL_CORE_INFO("ON SCENE DESTRUCT");
    }

    Ref<Scene>& MiniAudioEngine::GetCurrentSceneContext()
    {
        return Get().m_SceneContext;
    }


    //==================================================================================

    AudioComponent* MiniAudioEngine::GetAudioComponentFromID(UUID sceneID, uint64_t audioComponentID)
    {
        return m_AudioComponentRegistry.GetAudioComponent(sceneID, audioComponentID);
    }

    void MiniAudioEngine::RegisterAudioComponent(Entity audioEntity)
    {
        const auto sceneID = audioEntity.GetSceneUUID();
        m_AudioComponentRegistry.Add(sceneID, audioEntity.GetUUID(), audioEntity);
        {
            std::scoped_lock lock{ s_Stats.mutex };
            s_Stats.NumAudioComps = m_AudioComponentRegistry.Count(sceneID);
        }

        //====================================================
        //=== Audio Objects API
        const auto entityID = audioEntity.GetUUID();
        const auto objectID = UUID();

        if (m_ComponentObjectMap.Get(sceneID, entityID))
        {
            //AL_CORE_ASSERT(false, "AudioComponent already has AudioObject!");
            return;
        }

        //? GetWorldSpaceTransform doesn't work here, because it can't find any Entities by ID,
        //? which it tries to do to traverse parent hierarchy
        //auto transform = m_SceneContext->GetWorldSpaceTransform(audioEntity);
        const auto& transform = audioEntity.Transform();
        InitializeAudioObject(objectID, "AC Object", Audio::Transform { transform.Translation, transform.Rotation });

        m_ComponentObjectMap.Add(sceneID, entityID, objectID);

        //====================================================

        //=== Handle Play on Awake
        // TODO: refactor to work with Audio Objects API

        ////uint64_t entityID = audioEntity.GetUUID();
        const auto* ac = GetAudioComponentFromID(sceneID, entityID);
        if (ac->bPlayOnAwake)
        {
            auto newScene = Scene::GetScene(sceneID);
            // TODO: Play on awake! Duck-taped.
            //       Proper implementation requires enablement state for components.
            //       For now just checking if this component was created in Runtime scene.

            // This is going to be 'true' only when new AucioComponents added during play of a scene,
            // skipped when scenes are copied.
            if (!newScene->IsEditorScene() && newScene->IsPlaying())
            {
                auto translation = newScene->GetWorldSpaceTransform(audioEntity).Translation;
                ////ac->SourcePosition = translation;
                ////ac->SoundConfig.SpawnLocation = translation;
                SubmitSoundToPlay(entityID);
            }
        }
    }

    void MiniAudioEngine::UnregisterAudioComponent(UUID sceneID, UUID entityID)
    {
        bool stopPlayback = true;
        if (auto ac = m_AudioComponentRegistry.Get(sceneID, entityID))
        {
            stopPlayback = ac->GetComponent<AudioComponent>().bStopIfEntityDestroyed;
            m_AudioComponentRegistry.Remove(sceneID, entityID);
        }
        {
            std::scoped_lock lock{ s_Stats.mutex };
            s_Stats.NumAudioComps = m_AudioComponentRegistry.Count(sceneID);
        }

        if (auto objectID = m_ComponentObjectMap.Get(sceneID, entityID))
        {
            if (stopPlayback)
            {
                auto stopSources = [this, objectID]
                {
                    if (const auto activeSoundIDs = m_ObjectSourceMap.GetActiveSounds(*objectID))
                    {
                        for (auto& soundID : *activeSoundIDs)
                        {
                            m_SoundSources[soundID]->Stop();
                        }
                    }
                };

                AudioThread::IsAudioThread() ? stopSources() : ExecuteOnAudioThread(stopSources, "StopSources");
            }

            ReleaseAudioObject(*objectID);
            m_ComponentObjectMap.Remove(sceneID, entityID);
        }
    }

    void MiniAudioEngine::SerializeSceneAudio(YAML::Emitter& out, const Ref<Scene>& scene)
    {
        out << YAML::Key << "SceneAudio";
        out << YAML::BeginMap; // SceneAudio
        if (m_MasterReverb)
        {
            out << YAML::Key << "MasterReverb";
            out << YAML::BeginMap; // MasterReverb
            auto storeParameter = [this, &out](DSP::EReverbParameters type)
            {
                out << YAML::Key << m_MasterReverb->GetParameterName(type) << YAML::Value << m_MasterReverb->GetParameter(type);
            };

            storeParameter(DSP::EReverbParameters::PreDelay);
            storeParameter(DSP::EReverbParameters::RoomSize);
            storeParameter(DSP::EReverbParameters::Damp);
            storeParameter(DSP::EReverbParameters::Width);

            out << YAML::EndMap; // MasterReverb
        }
        out << YAML::EndMap; // SceneAudio
    }

    void MiniAudioEngine::DeserializeSceneAudio(YAML::Node& data)
    {
        auto masterReverb = data["MasterReverb"];

        if (masterReverb && m_MasterReverb)
        {
            auto setParam = [this, masterReverb](DSP::EReverbParameters type) 
            {
                m_MasterReverb->SetParameter(type, masterReverb[m_MasterReverb->GetParameterName(type)].as<float>());
            };

            setParam(DSP::EReverbParameters::PreDelay);
            setParam(DSP::EReverbParameters::RoomSize);
            setParam(DSP::EReverbParameters::Damp);
            setParam(DSP::EReverbParameters::Width);

        }
    }
}
