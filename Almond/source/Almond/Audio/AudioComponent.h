#pragma once

#include "Sound.h"
#include "AudioEvents/CommandID.h"

namespace Almond
{
	struct SoundSourceUpdateData
	{
		uint64_t entityID;
		Audio::Transform Transform;
		glm::vec3 Velocity;
		float VolumeMultiplier;
		float PitchMultiplier;
	};


	/*  =========================================================================
		Entity Component, contains data to initialize playback instances

		Playback of Sound Sources controlled via association with AudioComponent
		------------------------------------------------------------------------
	*/
	struct AudioComponent
	{
		UUID ParentHandle;

		std::string StartEvent;
		Audio::CommandID StartCommandID{}; // Internal

		/* If set to 'true', AudioEngine will initialize and play SoundObject for this AudioComponent
		   when the AudioComponent gets enabled (temp: when a scene containing instance of this AC starts).
		*/
		bool bPlayOnAwake = false;
		bool bStopIfEntityDestroyed = true;
		
		////bool bLooping = false;

		/* Overrides muliplier of the SoundConfig. */
		float VolumeMultiplier = 1.0f;
		float PitchMultiplier = 1.0f;

		/* Used for "one-shots". If set to 'true', owning entity is destroyed when playback finished! */
		bool bAutoDestroy = false; // TODO: remove this and delegate One-Shots to "free" Audio Objects

		//? Need to auto destroy entities whose audio component's sound finished playback ("one-shots").
		//? For now marking them for destroy from Audio Thread and destroying from Game Thread in scene update.
		std::atomic<bool> bMarkedForDestroy = false;

		AudioComponent() = default;
		AudioComponent(const AudioComponent& other)
			: ParentHandle(other.ParentHandle), StartEvent(other.StartEvent), StartCommandID(other.StartCommandID)
			, bPlayOnAwake(other.bPlayOnAwake), bStopIfEntityDestroyed(other.bStopIfEntityDestroyed), VolumeMultiplier(other.VolumeMultiplier)
			, PitchMultiplier(other.PitchMultiplier), bAutoDestroy(other.bAutoDestroy)
		{
			bMarkedForDestroy = other.bMarkedForDestroy.load();
		}

		AudioComponent& operator=(const AudioComponent& other)
		{
			ParentHandle = other.ParentHandle;
			StartEvent = other.StartEvent;
			StartCommandID = other.StartCommandID;
			bAutoDestroy = other.bAutoDestroy;
			bStopIfEntityDestroyed = other.bStopIfEntityDestroyed;
			bPlayOnAwake = other.bPlayOnAwake;
			VolumeMultiplier = other.VolumeMultiplier;
			PitchMultiplier = other.PitchMultiplier;
			bMarkedForDestroy = other.bMarkedForDestroy.load();
			return *this;
		}

		AudioComponent(const UUID& parent)
			: ParentHandle(parent) {}
	};

<<<<<<< HEAD
}
=======
} // namespace Hazel
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5

