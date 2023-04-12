#pragma once

#include "Sound.h"
#include "ResourceManager.h"

#include <queue>

namespace Almond
{
    class MiniAudioEngine;
    class SoundGraphCache;

    namespace Audio
    {
        class ResourceManager;
    }

    namespace Audio::DSP
    {
        class Spatializer;
    }

    /* ===========================================================
        Sound Source Manager
    
        Handles lifetime of sound sources, source parameter changes
        Building and updating effect chains
        -----------------------------------------------------------
    */
    class SourceManager
    {
    public:
        SourceManager(MiniAudioEngine& audioEngine, Audio::ResourceManager& resourceManager);
        ~SourceManager();

        void Initialize();
        void UninitializeEffects();

        bool InitializeSource(uint32_t sourceID, const Ref<SoundConfig>& sourceConfig);
        void ReleaseSource(uint32_t sourceID);

        bool GetFreeSourceId(int& sourceIdOut);

        static void SetMasterReverbSendForSource(uint32_t sourceID, float sendLevel);
        static void SetMasterReverbSendForSource(const SoundObject* source, float sendLevel);

        static float GetMasterReverbSendForSource(SoundObject* source);

    private:
        friend class MiniAudioEngine;
        MiniAudioEngine& m_AudioEngine;
        Audio::ResourceManager& m_ResourceManager;

        std::queue<int> m_FreeSourcIDs;

        Scope<Audio::DSP::Spatializer> m_Spatializer = nullptr;
        Scope<SoundGraphCache> m_SoundGraphCache = nullptr; // TODO: reaplace this with RuntimeCache which can hold graphs in memory
    };

    void AllocationCallback(uint64_t size);
    void DeallocationCallback(uint64_t size);
}
