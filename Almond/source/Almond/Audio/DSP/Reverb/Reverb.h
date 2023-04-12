#pragma once

#include "miniaudio.h"
#include "miniaudio_engine.h"

#include <memory>

class revmodel;

namespace Almond::Audio::DSP
{
    class DelayLine;

    enum EReverbParameters
    {
        PreDelay, Mode, RoomSize, Damp, Width, Wet, Dry,
        NumParams
    };

    struct reverb_node
    {
        ma_node_base base; // <-- This must always the first member.
        DelayLine* delayLine;
        revmodel* reverb;
    };

    struct Reverb
    {
    public:
        Reverb();
        ~Reverb();

        bool Initialize(ma_engine* engine, ma_node_base* nodeToAttachTo);
        void Uninitialize();
        ma_node_base* GetNode() { return &m_Node.base; }

        // TODO: put this into an EffectInterface
        void SetParameter(EReverbParameters parameter, float value);
        [[nodiscard]] float GetParameter(EReverbParameters parameter) const;
        [[nodiscard]] const char* GetParameterLabel(EReverbParameters parameter) const;
        [[nodiscard]] std::string GetParameterDisplay(EReverbParameters parameter) const;
        [[nodiscard]] const char* GetParameterName(EReverbParameters parameter) const;

    private:
        // --- Internal members
        bool m_Initialized = false;

        const float m_MaxPreDelay = 1000.0f;

        reverb_node m_Node;
        // ~ End of internal members

        std::unique_ptr<revmodel> m_RevModel = nullptr;
        std::unique_ptr<DelayLine> m_DelayLine = nullptr;

        //=================================
        //? Currently not used.
        void Suspend();
        void Resume();
    };
} 
