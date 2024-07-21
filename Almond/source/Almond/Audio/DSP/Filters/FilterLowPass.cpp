#include <alpch.h>
#include "FilterLowPass.h"

namespace Almond::Audio::DSP

{
    void lpf_node_process_pcm_frames(ma_node* pNode, const float** ppFramesIn, ma_uint32* pFrameCountIn,
                                     float** ppFramesOut, ma_uint32* pFrameCountOut)
    {
        const float* pFramesIn_0 = ppFramesIn[0]; // Input bus @ index 0.
        const float* pFramesIn_1 = ppFramesIn[1]; // Input bus @ index 1.
        float* pFramesOut_0 = ppFramesOut[0]; // Output bus @ index 0.

        auto* node = static_cast<LowPassFilter::lpf_node*>(pNode);

        ma_lpf1_process_pcm_frames(&node->filter, pFramesOut_0, pFramesIn_0, *pFrameCountOut);
    }

    // TODO: use second input bus for Bypass functionality?
    //       Or it can be used for a modulator signal!
    static ma_node_vtable low_pass_filter_vtable = {
        lpf_node_process_pcm_frames,
        nullptr,
        2, // 2 input buses.
        1, // 1 output bus.
        0 // Default flags.
    };


    //===========================================================================
    static ma_allocation_callbacks allocation_callbacks;

    LowPassFilter::LowPassFilter()
    {
    }

    LowPassFilter::~LowPassFilter()
    {
        Uninitialize();
    }

    void LowPassFilter::Uninitialize()
    {
        if (m_Initialized)
        {
            if (reinterpret_cast<ma_node_base*>(&m_Node)->vtable != nullptr)
                ma_node_uninit(&m_Node, &allocation_callbacks);
        }

        m_Initialized = false;
    }


    bool LowPassFilter::Initialize(ma_engine* engine, ma_node_base* nodeToInsertAfter)
    {
        AL_CORE_ASSERT(!m_Initialized);

        auto abortIfFailed = [&](ma_result result, const char* errorMessage)
        {
            if (result != MA_SUCCESS)
            {
                AL_CORE_ASSERT(false && errorMessage);
                Uninitialize();
                return true;
            }

            return false;
        };

        m_SampleRate = ma_engine_get_sample_rate(engine);
        uint8_t numChannels = ma_node_get_output_channels(nodeToInsertAfter, 0);

        ma_uint32 inChannels[2]{numChannels, numChannels};
        ma_uint32 outChannels[1]{numChannels};
        ma_node_config nodeConfig = ma_node_config_init();
        nodeConfig.vtable = &low_pass_filter_vtable;
        nodeConfig.pInputChannels = inChannels;
        nodeConfig.pOutputChannels = outChannels;
        nodeConfig.initialState = ma_node_state_started;

        allocation_callbacks = engine->pResourceManager->config.allocationCallbacks;
        ma_result result = ma_node_init(&engine->nodeGraph, &nodeConfig, &allocation_callbacks, &m_Node);
        if (abortIfFailed(result, "Node Init failed"))
            return false;

        ma_lpf1_config config = ma_lpf1_config_init(ma_format_f32, numChannels, static_cast<ma_uint32>(m_SampleRate),
                                                    m_CutoffMultiplier.load());
        result = ma_lpf1_init(&config, &m_Node.filter);
        if (abortIfFailed(result, "Filter Init failed"))
            return false;

        auto* output = nodeToInsertAfter->pOutputBuses[0].pInputNode;

        // attach to the output of the node that this filter is connected to
        result = ma_node_attach_output_bus(&m_Node, 0, output, 0);
        if (abortIfFailed(result, "Node attach failed"))
            return false;

        // attach passed in node to the filter
        result = ma_node_attach_output_bus(nodeToInsertAfter, 0, &m_Node, 0);
        if (abortIfFailed(result, "Node attach failed"))
            return false;

        m_Initialized = true;

        return m_Initialized;
    }

    // TODO: check for the "zipper" noise artefacts
    void LowPassFilter::SetCutoffFrequency(double frequency)
    {
        if (m_CutoffMultiplier == frequency)
            return;

        m_CutoffMultiplier = frequency;

        ma_lpf1_config config = ma_lpf1_config_init(m_Node.filter.format, m_Node.filter.channels,
                                                    static_cast<ma_uint32>(m_SampleRate), frequency);

        // TODO: make sure this thread safe, e.i. using atomic operation to update the values
        ma_lpf1_reinit(&config, &m_Node.filter);
    }

    void LowPassFilter::SetCutoffValue(const double cutofNormilized)
    {
        double cutoffFrequency = cutofNormilized * 20000.0;
        if (m_CutoffMultiplier == cutoffFrequency)
            return;

        m_CutoffMultiplier = cutoffFrequency;

        ma_lpf1_config config = ma_lpf1_config_init(m_Node.filter.format, m_Node.filter.channels,
                                                    static_cast<ma_uint32>(m_SampleRate), cutoffFrequency);

        // TODO: make sure this thread safe, e.i. using atomic operation to update the values
        ma_lpf1_reinit(&config, &m_Node.filter);
    }

    void LowPassFilter::SetParameter(uint8_t parameterIdx, float value)
    {
        if (parameterIdx == CutOffFrequency)
        {
            m_CutoffMultiplier = value;
            SetCutoffValue(m_CutoffMultiplier.load()); // TODO: call this from update loop
        }
    }

    float LowPassFilter::GetParameter(uint8_t parameterIdx) const
    {
        if (parameterIdx == CutOffFrequency)
            return static_cast<float>(m_CutoffMultiplier.load());
        return -1.0f;
    }

    const char* LowPassFilter::GetParameterLabel(uint8_t parameterIdx) const
    {
        if (parameterIdx == CutOffFrequency)
            return "Hz";
        return "Unkonw parameter index";
    }

    std::string LowPassFilter::GetParameterDisplay(uint8_t parameterIdx) const
    {
        if (parameterIdx == CutOffFrequency)
            return std::to_string(m_CutoffMultiplier.load());
        return "Unkonw parameter index";
    }

    const char* LowPassFilter::GetParameterName(uint8_t parameterIdx) const
    {
        if (parameterIdx == CutOffFrequency)
            return "Cut-Off Frequency";
        return "Unkonw parameter index";
    }

    uint8_t LowPassFilter::GetNumberOfParameters() const
    {
        return 1;
    }
} // namespace Almond::Audio::DSP
