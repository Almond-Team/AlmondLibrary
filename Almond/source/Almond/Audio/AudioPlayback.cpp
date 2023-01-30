#include "alpch.h"
#include "AudioPlayback.h"

#include "AudioEngine.h"
#include "Almond/Scene/Components.h"
#include "Almond/Audio/AudioEvents/AudioCommandRegistry.h"

#include "Almond/Scene/Scene.h"

#include "Almond/Debug/Profiler.h"

namespace Almond
{
    using namespace Audio;

    // TODO: in the future get active instance of AudioEngine from "World", or from a Game Instance,
    //       get "World" or a Game Instance from passed in Entity / caller

    bool AudioPlayback::Play(uint64_t audioComponentID, float startTime)
    {
        AL_PROFILE_FUNC();

        auto& engine = MiniAudioEngine::Get();
        return engine.SubmitSoundToPlay(audioComponentID);
    }

    bool AudioPlayback::StopActiveSound(uint64_t audioComponentID)
    {
        AL_PROFILE_FUNC();

        auto& engine = MiniAudioEngine::Get();
        return engine.StopActiveSoundSource(audioComponentID);
    }

    bool AudioPlayback::PauseActiveSound(uint64_t audioComponentID)
    {
        AL_PROFILE_FUNC();

        auto& engine = MiniAudioEngine::Get();
        return engine.PauseActiveSoundSource(audioComponentID);
    }

    bool AudioPlayback::Resume(uint64_t audioComponentID)
    {
        AL_PROFILE_FUNC();

        auto& engine = MiniAudioEngine::Get();
        return engine.ResumeActiveSoundSource(audioComponentID);
    }

    bool AudioPlayback::IsPlaying(uint64_t audioComponentID)
    {
        AL_PROFILE_FUNC();

        auto& engine = MiniAudioEngine::Get();
        return engine.IsSoundForComponentPlaying(audioComponentID);
    }

#if OLD_API
    void AudioPlayback::SetMasterReverbSend(uint64_t audioComponetnID, float sendLevel)
    {
        AL_PROFILE_FUNC();

        auto& engine = MiniAudioEngine::Get();

        if (auto* sound = engine.GetSoundForAudioComponent(audioComponetnID))
        {
            SourceManager::SetMasterReverbSendForSource(sound, sendLevel);
    
            //? Don't need to change anything for the Ref<SoundConfig> at runtime
            //if (auto* audioComponent = engine.GetAudioComponentFromID(engine.m_CurrentSceneID, audioComponetnID))
            //audioComponent->SoundConfig.MasterReverbSend = sendLevel;
        }
    }

    float AudioPlayback::GetMasterReverbSend(uint64_t audioComponetnID)
    {
        AL_PROFILE_FUNC();

        auto& engine = MiniAudioEngine::Get();
        if (auto* sound = engine.GetSoundForAudioComponent(audioComponetnID))
        {
            return SourceManager::GetMasterReverbSendForSource(sound);

            //if (auto* audioComponent = engine.GetAudioComponentFromID(engine.m_CurrentSceneID, audioComponetnID))
            //return audioComponent->SoundConfig.MasterReverbSend;
        }

        return -1.0f;
    }
#endif

    uint32_t AudioPlayback::PostTrigger(CommandID triggerCommandID, uint64_t audioObjectID)
    {
        if (AudioCommandRegistry::DoesCommandExist<TriggerCommand>(triggerCommandID))
        {
            auto& engine = MiniAudioEngine::Get();
        
            return engine.PostTrigger(triggerCommandID, audioObjectID);
        }
    
        AL_CORE_ERROR("Audio command with ID {0} does not exist!", triggerCommandID);
        return 0;
    }

    uint32_t AudioPlayback::PostTriggerFromAC(Audio::CommandID triggerCommandID, uint64_t audioComponentID)
    {
        if (AudioCommandRegistry::DoesCommandExist<TriggerCommand>(triggerCommandID))
        {
            auto& engine = MiniAudioEngine::Get();
        
            UUID objectID = engine.GetAudioObjectOfComponent(audioComponentID);

            if(objectID == 0)
            {
                AL_CORE_ERROR("Object for AudioComponent ID {0} does not exist!", audioComponentID);
                return 0;
            }

            return engine.PostTrigger(triggerCommandID, objectID);
        }

        AL_CORE_ERROR("Audio command with ID {0} does not exist!", triggerCommandID);
        return 0;
    }

    uint32_t AudioPlayback::PostTriggerAtLocation(Audio::CommandID triggerID, const Audio::Transform& location)
    {
        if (AudioCommandRegistry::DoesCommandExist<TriggerCommand>(triggerID))
        {
            auto& engine = MiniAudioEngine::Get();

            const auto objectID = UUID();
            engine.InitializeAudioObject(objectID, "One-Shot 3D", location);

            const uint32_t eventID = engine.PostTrigger(triggerID, objectID);

            engine.ReleaseAudioObject(objectID);

            return eventID;
        }

        return 0;
    }

    void AudioPlayback::SetParameterFloat(Audio::CommandID parameterID, uint64_t audioObjectID, float value)
    {
        auto& engine = MiniAudioEngine::Get();
        engine.SetParameterFloat(parameterID, audioObjectID, value);
    }

    void AudioPlayback::SetParameterInt(Audio::CommandID parameterID, uint64_t audioObjectID, int value)
    {
        auto& engine = MiniAudioEngine::Get();
        engine.SetParameterInt(parameterID, audioObjectID, value);
    }

    void AudioPlayback::SetParameterBool(Audio::CommandID parameterID, uint64_t audioObjectID, bool value)
    {
        auto& engine = MiniAudioEngine::Get();
        engine.SetParameterBool(parameterID, audioObjectID, value);
    }

    void AudioPlayback::SetParameterFloatForAC(Audio::CommandID parameterID, uint64_t audioComponentID, float value)
    {
        auto& engine = MiniAudioEngine::Get();

        UUID objectID = engine.GetAudioObjectOfComponent(audioComponentID);

        if (objectID == 0)
        {
            AL_CORE_ERROR("Object for AudioComponent ID {0} does not exist!", audioComponentID);
            return;
        }

        return engine.SetParameterFloat(parameterID, objectID, value);
    }

    void AudioPlayback::SetParameterIntForAC(Audio::CommandID parameterID, uint64_t audioComponentID, int value)
    {
        auto& engine = MiniAudioEngine::Get();

        UUID objectID = engine.GetAudioObjectOfComponent(audioComponentID);

        if (objectID == 0)
        {
            AL_CORE_ERROR("Object for AudioComponent ID {0} does not exist!", audioComponentID);
            return;
        }

        return engine.SetParameterInt(parameterID, objectID, value);
    }

    void AudioPlayback::SetParameterBoolForAC(Audio::CommandID parameterID, uint64_t audioComponentID, bool value)
    {
        auto& engine = MiniAudioEngine::Get();

        UUID objectID = engine.GetAudioObjectOfComponent(audioComponentID);

        if (objectID == 0)
        {
            AL_CORE_ERROR("Object for AudioComponent ID {0} does not exist!", audioComponentID);
            return;
        }

        return engine.SetParameterBool(parameterID, objectID, value);
    }

    void AudioPlayback::SetParameterFloat(Audio::CommandID parameterID, uint32_t eventID, float value)
    {
        auto& engine = MiniAudioEngine::Get();
        engine.SetParameterFloat(parameterID, static_cast<Audio::EventID>(eventID), value);
    }

    void AudioPlayback::SetParameterInt(Audio::CommandID parameterID, uint32_t eventID, int value)
    {
        auto& engine = MiniAudioEngine::Get();
        engine.SetParameterFloat(parameterID, static_cast<Audio::EventID>(eventID), value);
    }

    void AudioPlayback::SetParameterBool(Audio::CommandID parameterID, uint32_t eventID, bool value)
    {
        auto& engine = MiniAudioEngine::Get();
        engine.SetParameterFloat(parameterID, static_cast<Audio::EventID>(eventID), value);
    }

    uint64_t AudioPlayback::InitializeAudioObject(const std::string& debugName, const Audio::Transform& objectPosition)
    {
        auto& engine = MiniAudioEngine::Get();
        return engine.InitializeAudioObject(UUID(), debugName, objectPosition);
    }

    void AudioPlayback::ReleaseAudioObject(uint64_t objectID)
    {
        auto& engine = MiniAudioEngine::Get();
        engine.ReleaseAudioObject(objectID);
    }

    std::optional<std::string> AudioPlayback::FindObject(uint64_t objectID)
    {
        auto& engine = MiniAudioEngine::Get();
        if (const auto* object = engine.GetAudioObject(objectID).value_or(nullptr))
        {
            return object->GetDebugName();
        }
        return std::optional<std::string>();
    }

    bool AudioPlayback::StopEventID(uint32_t playingEvent)
    {
        auto& engine = MiniAudioEngine::Get();
        return engine.StopEventID(playingEvent);
    }

    bool AudioPlayback::PauseEventID(uint32_t playingEvent)
    {
        auto& engine = MiniAudioEngine::Get();
        return engine.PauseEventID(playingEvent);
    }

    bool AudioPlayback::ResumeEventID(uint32_t playingEvent)
    {
        auto& engine = MiniAudioEngine::Get();
        return engine.ResumeEventID(playingEvent);
    }
}