#pragma once

#include "miniaudio_incl.h"

#include "Almond/Core/Timer.h"
#include "Almond/Scene/Scene.h"

#include "Audio.h"
#include "SourceManager.h"
#include "Sound.h"
#include "AudioObject.h"
#include "EntityIDMaps.h"
#include "AudioEvents/AudioCommands.h"
#include "AudioEvents/CommandID.h"
#include "AudioComponent.h"
#include "Almond/Scene/Components.h"

#include "AudioPlayback.h"

#include <optional>
#include <queue>
#include <shared_mutex>

#include <glm/glm.hpp>

namespace YAML
{
    class Emitter;
    class Node;
}

namespace Almond
{

    class SourceManager;
    class Sound;
    //class SoundSource;
    struct AudioComponent;
    class AudioObject;

    namespace Audio::DSP 
    {
        struct Reverb;
    }

    namespace Audio
    {
        struct Stats
        {
            Stats() = default;
            Stats(const Stats& other)
            {
                std::shared_lock lock{ other.mutex };
                AudioObjects = other.AudioObjects;
                ActiveEvents = other.ActiveEvents;
                NumActiveSounds = other.NumActiveSounds;
                TotalSources = other.TotalSources;
                MemEngine = other.MemEngine;
                MemResManager = other.MemResManager;
                FrameTime = other.FrameTime;
                NumAudioComps = other.NumAudioComps;
            }

            uint32_t AudioObjects = 0;
            uint32_t ActiveEvents = 0;
            uint32_t NumActiveSounds = 0;
            uint32_t TotalSources = 0;
            uint64_t MemEngine = 0;
            uint64_t MemResManager = 0;
            float FrameTime = 0.0f;
            uint64_t NumAudioComps = 0;

            mutable std::shared_mutex mutex;
        };
    

        /* ----------------------------------------------------------------
            For now just a flag to pass into the memory allocation callback
            to sort allocation stats accordingly to the source of operation
            ---------------------------------------------------------------
        */
        struct AllocationCallbackData // TODO: hide this into Source Manager?
        {
            bool isResourceManager = false;
            Stats& Stats;
        };

    } // namespace Audio

	/*  =================================================================
	    Object representing current state of the Audio Listener

	    Updated from Game Thead, checked and updated to from Audio Thread
	    -----------------------------------------------------------------
	*/
    struct AudioListener
    {
        bool PositionNeedsUpdate(const Audio::Transform& newTransform) const
        {
            std::shared_lock lock{ m_Mutex };
            //return newPosition != m_LastPosition || newDirection != m_LastDirection;
            return m_Transform != newTransform;
        }

        void SetNewPositionDirection(const Audio::Transform& newTransform)
        {
            std::unique_lock lock{ m_Mutex };
            //m_LastPosition = newPosition;
            //m_LastDirection = newDirection;
            m_Transform = newTransform;
            m_Changed = true;
        }

        void SetNewVelocity(const glm::vec3& newVelocity)
        {
            std::unique_lock lock{ m_Mutex };
            m_Changed = newVelocity != m_LastVelocity;
            m_LastVelocity = newVelocity;
        }

        void SetNewConeAngles(float innerAngle, float outerAngle, float outerGain)
        {
            m_InnerAngle.store(innerAngle);
            m_OuterAngle.store(outerAngle);
            m_OuterGain.store(outerGain);
            m_Changed = true;
        }

        [[nodiscard]] std::pair<float, float> GetConeInnerOuterAngles() const
        {
            return { m_InnerAngle.load(), m_OuterAngle.load() };
        }

        [[nodiscard]] float GetConeOuterGain() const
        {
            return m_OuterGain.load();
        }

        void GetVelocity(glm::vec3& velocity) const
        {
            std::shared_lock lock{ m_Mutex };
            velocity = m_LastVelocity;
        }

        Audio::Transform GetPositionDirection() const
        {
            std::shared_lock lock{ m_Mutex };
            //position = m_LastPosition;
            //direction = m_LastDirection;
            return m_Transform;
        }

        bool HasChanged(bool resetFlag) const 
        {
            const bool changed = m_Changed.load();
            if (resetFlag)
            {
                m_Changed.store(false);
            }
            return changed;
        }
    private:
        mutable std::shared_mutex m_Mutex;
        //glm::vec3 m_LastPosition{ 0.0f, 0.0f, 0.0f };
        //glm::vec3 m_LastDirection{ 0.0f, 0.0f, -1.0f };
        glm::vec3 m_LastVelocity{ 0.0f, 0.0f, 0.0f };
        Audio::Transform m_Transform;
        mutable std::atomic<bool> m_Changed = false;

        std::atomic<float> m_InnerAngle{ 6.283185f }, m_OuterAngle{ 6.283185f }, m_OuterGain{ 0.0f };
    };

    /* ========================================
	   Generic Audio operations

	   Hardware Initialization, main Update hub
	   ----------------------------------------
    */
    class MiniAudioEngine
    {
    public:
        MiniAudioEngine();
        ~MiniAudioEngine();

        /* Initialize Instance */
        static void Init();

        /* Shutdown AudioEngine and tear down hardware initialization */
        static void Shutdown();

        static inline MiniAudioEngine& Get() { return *s_Instance; }
        static ma_engine* GetMiniaudioEngine() { return &s_Instance->m_Engine; }

        static void SetSceneContext(const Ref<Scene>& scene);
        static Ref<Scene>& GetCurrentSceneContext();
        static void OnRuntimePlaying(UUID sceneID);
        static void OnSceneDestruct(UUID sceneID);

        void SerializeSceneAudio(YAML::Emitter& out, const Ref<Scene>& scene);
        void DeserializeSceneAudio(YAML::Node& data);

        static Audio::Stats GetStats();

		/* Initializes AudioEngine and hardware. This is called from AudioEngine instance construct. 
            Executed on Audio Thread.

		   @returns true - if initialization succeeded, or if AudioEngine already initialized
		*/
        bool Initialize();

        /* Tear down hardware initialization. This is called from Shutdown(). Or AudioEngine deconstruct
            
		   @returns true - if initialization succeeded, or if AudioEngine already initialized
		*/
        bool Uninitialize();


        //==================================================================================

		void StopAll(bool stopNow = false);
		void PauseAll();
		void ResumeAll();

		/* Stop all Active Sounds
		   @param stopNow - stop immediately if set 'true', otherwise apply "stop-fade" 
		*/
        static void StopAllSounds(bool stopNow = false) { s_Instance->StopAll(stopNow); }

        /* Pause Audio Engine. E.g. when game minimized. */
        static void Pause() { s_Instance->PauseAll(); } // TODO: just pause audio rendering callback, as well as Updates
        /* Resume paused Audio Engine. E.g. when game window restored from minimized state. */
        static void Resume() { s_Instance->ResumeAll(); }

        // Playback stated used to pause, or resume all of the audio globaly when game minimized.
        enum class EPlaybackState
        {
            Playing,
            Paused
        } m_PlaybackState{ EPlaybackState::Playing }; // Could add in "Initialized" state as well in the future.

        SourceManager& GetSourceManager() { return m_SourceManager; }
        const SourceManager& GetSourceManager() const { return m_SourceManager; }

        Audio::DSP::Reverb* GetMasterReverb() const { return m_MasterReverb.get(); }


        //==================================================================================

        /* Main Audio Thread tick update function */
        void Update(Timestep ts);

        /* Submit data to update Sound Sources from Game Thread.
		   @param updateData - updated data submitted on scene update
		*/
        void SubmitSourceUpdateData(std::vector<SoundSourceUpdateData> updateData);

        /* Update Audio Listener position from game Entity owning active AudioListenerComponent.
            Called from Game Thread.

		   @param newTranslation - new position to check Audio Listener against and to update from if changed
		   @param newDirection - new facing direction to check Audio Listener against and to update from if changed
		*/
        void UpdateListenerPosition(const Audio::Transform& newTransform);

        /* Update Audio Listener velocity from game Entity owning active AudioListenerComponent.
            Called from Game Thread.

		   @param newVelocity - new velocity to update Audio Listener from. This doesn't check if changed.
		*/
        void UpdateListenerVelocity(const glm::vec3& newVelocity);

        void UpdateListenerConeAttenuation(float innerAngle, float outerAngle, float outerGain);

        // TODO
        void RegisterNewListener(AudioListenerComponent& listenerComponent);

        
        //==================================================================================

        UUID InitializeAudioObject(UUID objectID, const std::string& debugName, const Audio::Transform& objectPosition = Audio::Transform());
        void ReleaseAudioObject(UUID objectID);
        std::optional<AudioObject*> GetAudioObject(uint64_t objectID);
        std::string GetAudioObjectInfo(uint64_t objectID);
        UUID GetAudioObjectOfComponent(uint64_t audioComponentID);

        //? TEMP. This is not ideal, but thread safe
        bool SetTransform(uint64_t objectID, const Audio::Transform& objectPosition);
        std::optional<Audio::Transform> GetTransform(uint64_t objectID);

        // TODO
        void AttachObject(uint64_t audioComponentID, uint64_t audioObjectID, const glm::vec3& PositionOffset);

        Audio::EventID PostTrigger(Audio::CommandID triggerCommandID, UUID objectID);

        // TODO
        void SetSwitch(Audio::SwitchCommand switchCommand, Audio::CommandID valueID);
        void SetState(Audio::StateCommand switchCommand, Audio::CommandID valueID);
        void SetParameter(Audio::ParameterCommand parameter, double value);

        
        SoundObject* InitiateNewVoice(UUID objectID, Audio::EventID playbackID, const Ref<SoundConfig>& sourceConfig);

        //==================================================================================
        /// Sound Object Parameter Interface
    private:
        // Utility
        template<typename Function>
        void InvokeOnActiveSounds(uint64_t objectID, Function functionToInvoke)
        {
            std::shared_lock lock{ m_ObjectsLock }; //? This is going to be a hot lock, try to remove the need for it
            const auto audioObject = GetAudioObject(objectID);
            if (!audioObject)
            {
                AL_CORE_ERROR("Audio: PostTrigger. Object with ID {0} does not exist.", objectID);
                return;
            }

            if (const auto activeSoundIDs = m_ObjectSourceMap.GetActiveSounds(objectID))
            {
                for (auto& sourceID : *activeSoundIDs)
                {
                    auto* sound = m_SoundSources.at(sourceID);
                    functionToInvoke(sound);
                }
            }
        }
        
    public:
        void SetParameterFloat(Audio::CommandID parameterID, uint64_t objectID, float value);
        void SetParameterInt(Audio::CommandID parameterID, uint64_t objectID, int value);
        void SetParameterBool(Audio::CommandID parameterID, uint64_t objectID, bool value);

        void SetParameterFloat(Audio::CommandID parameterID, Audio::EventID playingEvent, float value);
        void SetParameterInt(Audio::CommandID parameterID, Audio::EventID playingEvent, int value);
        void SetParameterBool(Audio::CommandID parameterID, Audio::EventID playingEvent, bool value);

        //==================================================================================

        // TODO: add blocking vs async versions
        /* Execute arbitrary function on Audio Thread. Used to synchronize updates between Game Thread and Audio Thread */
        static void ExecuteOnAudioThread(Audio::AudioThreadCallbackFunction func, /*void* parameter, */const char* jobID = "NONE");

        /* Add AudioComponent to AudioComponentRegistry for easy access from AudioEngine. */
        void RegisterAudioComponent(Entity entity);

        /* Remove AudioComponent from AudioComponentRegistry. */
        void UnregisterAudioComponent(UUID sceneID, UUID entityID);

    private:
        AudioComponent* GetAudioComponentFromID(UUID sceneID, uint64_t audioComponentID);

        /* Pre-initialize pool of Sound Sources */
        void CreateSources();

        /* Release sources that finished their playback back into pool */
        void ReleaseFinishedSources();

        /* Update back-end audio listener from AudioListener state object */
        void UpdateListener();

        /* Internal function call to update sound sources to new values recieved from Game Thread */
        void UpdateSources();

#if OLD_API
		/* This attempts to find ActiveSound for the AudioComponent.
        
            @returns nullptr - if there is no ActiveSound associated to supplied audioComponentID
		*/
        //? Should be deprected with new Events API
        Sound* GetSoundForAudioComponent(uint64_t audioComponentID);

		/* This attempts to find ActiveSound for the AudioComponent first. If failed, 
            it attempts to initialize new sound source. When the sound source is obtaint, 
            it is added to ActiveSounds list.

            @param audioComponentID - AudioComponent to get sound for
            @param sourceConfig - configuration to initialize new sound source from

		   @returns nullptr - if there is no ActiveSound associated to supplied audioComponentID
		*/
        Sound* GetSoundForAudioComponent(uint64_t audioComponentID, const Ref<SoundConfig>& sourceConfig);

#endif

        /* This is called when there is no free source available in pool for new playback start request. */
        SoundObject* FreeLowestPrioritySource();


        //==================================================================================
        //=== Playback interface. In most cases these functions are called from Game Thread.

#if OLD_API
		/*  Internal version of "Play" command. Attempts to GetSoundForAudioComponent()
		    and submit it for the playback.

		    @param audioComponentID - AudioComponent to associate sound with
		    @param sourceConfig - configuration to initialize new sound source from
		*/
        void SubmitSoundToPlay(uint64_t audioComponentID, const SoundConfig& sourceConfig);
#endif

		/*  Internal version of "Play" command. Posts Audio Event assigned to AudioComponent.

		    @param audioComponentID - AudioComponent to associate new sound with
		    @returns false - if failed to find audioComponentID in AudioComponentRegistry
		*/
        bool SubmitSoundToPlay(uint64_t audioComponentID);

		/*  Internal version of "Stop" command. Attempts to stop Active Sources
		    initiated by playing events on AudioComponent.

		    @returns false - if failed to post event, or if audioComponentID is invalid
		*/
        bool StopActiveSoundSource(uint64_t audioComponentID);

        /*  Internal version of "Pause" command. Attempts to pause Active Sources
		    initiated by playing events on AudioComponent.

		    @returns false - if failed to find audioComponentID in AudioComponentRegistry
		*/
        bool PauseActiveSoundSource(uint64_t audioComponentID);

        /*  Internal version of "Resume" command. Attempts to resume Active Sources
             initiated by playing events on AudioComponent.

             @returns false - if failed to find audioComponentID in AudioComponentRegistry
         */
        bool ResumeActiveSoundSource(uint64_t audioComponentID);
        
        bool StopEventID(Audio::EventID playingEvent);
<<<<<<< HEAD
        bool PauseEventID(const Audio::EventID& playingEvent);
        bool ResumeEventID(const Audio::EventID& playingEvent);
=======
        bool PauseEventID(Audio::EventID playingEvent);
        bool ResumeEventID(Audio::EventID playingEvent);
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5

        /*  Check if AudioComponent has Active Sources associated to active Events

		    @returns false - if there is no ActiveSound associated to the audioComponentID
		*/
        bool IsSoundForComponentPlaying(uint64_t audioComponentID);

    private:
        friend class SourceManager;
        friend class Sound;
        friend class AudioPlayback;

        ma_engine m_Engine;
        ma_log m_maLog;
        bool bInitialized = false;
        ma_sound m_TestSound;

        Scope<Audio::DSP::Reverb> m_MasterReverb = nullptr;

        SourceManager m_SourceManager{ *this };

        AudioListener m_AudioListener;
        Ref<Scene> m_SceneContext;
        UUID m_CurrentSceneID;

		/* Maximum number of sources availble due to platform limitation, or user settings.
			(for now this is just an arbitrary number)
		*/
        int m_NumSources = 0;
        std::vector<SoundObject*> m_SoundSources;
        std::vector<SoundObject*> m_ActiveSounds;
        std::vector<SoundObject*> m_SoundsToStart;

        ////EntityIDMap<Sound*> m_ComponentSoundMap;
        EntityIDMap<UUID> m_ComponentObjectMap;
        AudioComponentRegistry m_AudioComponentRegistry;

        std::mutex m_UpdateSourcesLock;
        std::vector<SoundSourceUpdateData> m_SourceUpdateData;

        std::shared_mutex m_ObjectsLock;
        std::unordered_map<UUID, AudioObject> m_AudioObjects;

        std::queue< std::pair<Audio::ECommandType, Audio::EventInfo> > m_CommandQueue;

        // Map of Objects and associated active Sources
        Audio::ObjectSourceRegistry m_ObjectSourceMap;
        // Map of all active Events
        Audio::EventRegistry m_EventRegistry;
        // Map of Events active on Objects
        Audio::ObjectEventRegistry m_ObjectEventsRegistry;

        //==============================================
        static MiniAudioEngine* s_Instance;

        static Audio::Stats s_Stats;
        Audio::AllocationCallbackData m_EngineCallbackData{false, s_Stats};
        Audio::AllocationCallbackData m_RMCallbackData{true, s_Stats};

    };
}

