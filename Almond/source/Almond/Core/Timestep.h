#pragma once

namespace Almond {

	class Timestep
	{
	public:
		explicit Timestep(const float time = 0.0f)
			: m_Time(time)
		{
		}

		explicit operator float() const { return m_Time; }

		[[nodiscard]] float GetSeconds() const { return m_Time; }
		[[nodiscard]] float GetMilliseconds() const { return m_Time * 1000.0f; }
	private:
		float m_Time;
	};

}