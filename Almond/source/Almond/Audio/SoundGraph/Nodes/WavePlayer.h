#pragma once
#include "Almond/Audio/SoundGraph/NodeProcessor.h"
#include "Almond/Audio/SoundGraph/WaveSource.h"

#include <random>
#include <chrono>
#include <array>
#include <type_traits>

#define LOG_DBG_MESSAGES 0

#if LOG_DBG_MESSAGES
#define DBG(...) AL_CORE_WARN(__VA_ARGS__)
#else
#define DBG(...)
#endif

#define DECLARE_ID(name) static constexpr Identifier name{ #name }

namespace Almond::SoundGraph
{
	//==============================================================================
	struct WavePlayer : NodeProcessor
	{
		struct IDs // TODO: could replace this with simple enum
		{
			DECLARE_ID(Play);
			DECLARE_ID(Stop);
			DECLARE_ID(StartTime);
			DECLARE_ID(Loop);
			DECLARE_ID(NumberofLoops);
			DECLARE_ID(WaveAsset);

			DECLARE_ID(OutLeft);
			DECLARE_ID(OutRight);
			DECLARE_ID(PlaybackPosition);

			DECLARE_ID(OnPlay);
			DECLARE_ID(OnFinish);
			DECLARE_ID(OnLooped);
		private:
			IDs() = delete;
		};

		explicit WavePlayer(const char* dbgName, UUID id) : NodeProcessor(dbgName, id)
		{
			// Inputs
			AddInEvent(IDs::Play, [this](float v) { Play(v); });
			AddInEvent(IDs::Stop, [this](float v) { Stop(v); });

			AddInStream(IDs::WaveAsset);
			AddInStream(IDs::StartTime);
			AddInStream(IDs::Loop);
			AddInStream(IDs::NumberofLoops);

			// Outputs 
			AddOutStream(IDs::OutLeft, outputs_raw[0]);
			AddOutStream(IDs::OutRight, outputs_raw[1]);
			AddOutStream(IDs::PlaybackPosition, out_PlaybackPosition_Raw);
		}

		NodeProcessor* MakeEmptyCopy() override { return new WavePlayer(dbgName.c_str(), ID); }

		// TODO: maybe non-pointer variables for these could be updated at the beginning of every buffer callback
		//		to avoid constant access for pointers
		int64_t* in_WaveAsset_Raw = nullptr; // This should be pointing to some external data
		float* in_StartTime_Raw = nullptr;
		bool* in_Loop_Raw = nullptr;
		int* in_NumberOfLoops_Raw = nullptr;

		float outputs_raw[2]{ 0.0f };
		float out_PlaybackPosition_Raw{ 0.0f };

		OutputEvent& out_OnPlay{ AddOutEvent(IDs::OnPlay) };
		OutputEvent& out_OnFinish{ AddOutEvent(IDs::OnFinish) };
		OutputEvent& out_OnLooped{ AddOutEvent(IDs::OnLooped) };

		//==============================================================================
		// Internal

		//! additionals in C++
		double sampleRate = 48000.0;

		uint64_t waveAsset = 0; // CONST_WaveAsset

		// TODO:
		//DataStructs::Buffer nextBuffer;
		//DataStructs::Buffer currentBuffer;
		Audio::WaveSource buffer; //? Should this be a pointer? This needs to be filled up externally

		// State variables
		bool isInitialized = false;
		bool swapOnInit = false;

		// Compile time constants
		//x float startTime = 0.0f;
		//x bool looping = false;
		//x int numLoops = -1;


		bool playing = false;

		// Dynamic members
		int64_t totalFrames = 0;
		int64_t frameNumber = 0;
		//int64_t readPosition = 0;

		int64_t startSample = 0;
		int loopCount = 0;

		double framePlaybackFraction = 0.0;

		// TODO
		/*void SwapBuffer()
		{
			currentBuffer = nextBuffer;
			readPosition = 0;
		}*/

		void Play(float)
		{
			DBG("PLAY EVENT");
			StartPlayback();
		}

		void Stop(float)
		{
			DBG("STOP EVENT");
			StopPlayback(true);
		}

#if 0
		void StartTime(float time)
		{
			startTime = time;
		}

		void Loop(float shouldLoop)
		{
			looping = (bool)shouldLoop;
		}

		void NumberOfLoops(float num) //? for some reason this is still an event
		{
			numLoops = num;
		}
#endif

	private:
		//=============================================================================
		/// Internal
		void StartPlayback()
		{
			if (!isInitialized)
			{
				AL_CORE_WARN("!WavePlayer::Play() - Wave Player is not initialized.");
				return;
			}

			startSample = static_cast<int64_t>(*in_StartTime_Raw * sampleRate /*currentBuffer.sampleRate*/);
			AL_CORE_ASSERT(startSample >= 0);

			loopCount = 0; // TODO: might not want to reset loopCount in some cases
			frameNumber = startSample;

			// Getting updated wave asset to play when starting playback
			/// When Play is triggered, it should be able play new sound immediately
			// If Wave Asset was changed while playing, need to refill the buffer now
			UpdateWaveSourceIfNeeded();

			if (!buffer.WaveHandle)
			{
				// TODO: error handling
				// TODO: proper console out

				AL_CORE_WARN("!WavePlayer::Play() - invalid wave source id."); // TODO: log macros should be sending to output message queue, for thread safety
				assert(false);
				return;
			}

			// If was already playing, need to fill the buffer from starting position
			if (playing)
			{
				ForceRefillBuffer();
			}

			playing = true;
			out_OnPlay << (2.0f);
		}

		void StopPlayback(bool notifyOnFinish)
		{
			playing = false;
			loopCount = 0;
			frameNumber = startSample;
			buffer.ReadPosition = frameNumber;

			UpdateWaveSourceIfNeeded();

			if (notifyOnFinish)
			{
				out_OnFinish << (2.0f);
			}
		}

	public:
		void Init() final
		{
			// Initialize input pointers
			in_WaveAsset_Raw = static_cast<int64_t*>(InValue(IDs::WaveAsset).getRawData());

			in_StartTime_Raw = static_cast<float*>(InValue(IDs::StartTime).getRawData());
			in_Loop_Raw = static_cast<bool*>(InValue(IDs::Loop).getRawData());
			in_NumberOfLoops_Raw = static_cast<int*>(InValue(IDs::NumberofLoops).getRawData());

			// TODO: take a snapshot of the initial values and restore it when new graph is initialized, or copied (?)

			// State variables
			isInitialized = false;
			swapOnInit = false;
			playing = false;

			// Dynamic members
			totalFrames = 0;
			frameNumber = 0;
			//readPosition = 0;

			startSample = 0;
			loopCount = 0;

			UpdateWaveSourceIfNeeded();

			isInitialized = true;
		}

		virtual void Process() final
		{
			//DBG("NODE {} ::Process()", ID);

			if (playing) //? this is quite hot check, need to optimize it, possibly remove it
			{
				// Need to do this check on the next frame after the last to read 
				// to allow seamless chaining of sound waves
				if (frameNumber >= buffer.TotalFrames)
				{
					if (*in_Loop_Raw)
					{
						++loopCount;
						out_OnLooped << (2.0f);//++loopCount;

						// Stop playback if previous sample was the last one of the last loop
						if (*in_NumberOfLoops_Raw >= 0 && loopCount > *in_NumberOfLoops_Raw)
						{
							StopPlayback(true);
							OutputSilence();
						}
						else
						{
							// If we still have loops to play, read the next frame of data
							// and increment the counters from the 'startSample'

							buffer.Channels.GetMultiple<2>(outputs_raw);

							frameNumber = startSample;
							buffer.ReadPosition = ++frameNumber;
						}
					}
					else
					{
						// This is the next frame after the last one to read,
						// now we can send OnFinsh event and proceed the execution
						// on this current frame.
						StopPlayback(true);
						OutputSilence();
					}
				}
				else
				{
					// make sure we read in the right order of interleaved channels
					buffer.Channels.GetMultiple<2>(outputs_raw);

					buffer.ReadPosition = ++frameNumber;
				}

				out_PlaybackPosition_Raw = static_cast<float>(static_cast<double>(frameNumber) * framePlaybackFraction);
			}
			else
			{
				OutputSilence();
			}
			//advance();
		}

	private:
		void UpdateWaveSourceIfNeeded()
		{
			waveAsset = /*(uint64_t)*/ (*in_WaveAsset_Raw);

			if (buffer.WaveHandle != waveAsset)
			{
				buffer.Clear();
				buffer.StartPosition = startSample;
				buffer.ReadPosition = frameNumber;
				buffer.WaveHandle = waveAsset;

				const bool refilled = buffer.Refill();
				AL_CORE_ASSERT(refilled);

				totalFrames = buffer.TotalFrames;
				framePlaybackFraction = 1.0 / static_cast<double>(totalFrames);
				isInitialized = static_cast<bool>(waveAsset) && refilled;
			}
		}

		void ForceRefillBuffer()
		{
			AL_CORE_ASSERT(waveAsset)
			
			buffer.ReadPosition = frameNumber;
			const bool refilled = buffer.Refill();
			AL_CORE_ASSERT(refilled);
		}

		void OutputSilence() noexcept
		{
			memset(outputs_raw, 0.0f, sizeof(outputs_raw));
		}
	};

<<<<<<< HEAD
} 
=======
} // Hazel::SoundGraph
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5

#undef DECLARE_ID
#undef LOG_DBG_MESSAGES
#undef DBG
