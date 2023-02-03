#pragma once

#include <array>

namespace Almond::Audio
{
	// TODO: typename NumChannels and handle push/pop by multiple values at the same time, or keep counters for a single channel, but increment read position by NumChannels
	template<typename T, size_t size>
	class CircularBuffer final
	{
	public:
		CircularBuffer() = default;

		void Clear() noexcept
		{
			m_avail = 0;
			m_readpos = 0;
			m_writepos = 0;
			std::fill(m_buf.begin(), m_buf.end(), T(0));
		}

		void Push(T x) noexcept
		{
			m_buf[m_writepos] = x;
			++m_writepos;
			++m_avail;
			if (m_writepos >= m_buf.size()) // TODO: if m_writepos >= m_readpos -> m_readpos = m_writepos + 1 % m_buf.size()
				m_writepos = 0;
		}

		T Get() noexcept
		{
			AL_CORE_ASSERT(m_avail > 0);
			T x = m_buf[m_readpos];
			++m_readpos;
			--m_avail;
			if (m_readpos >= m_buf.size())
				m_readpos = 0;
			return x;
		}

		[[nodiscard]] int Available() const noexcept { return m_avail; }

		/*int GetMultiple(T* buf, int len) noexcept
		{
			AL_CORE_ASSERT(m_avail > 0);
			if (len > m_avail)
			{
				len = m_avail;
			}
			for (int i = 0; i < len; ++i)
			{
				buf[i] = get();
			}
			return len;
		}*/

		void PushMultiple(const T* buf, int len) noexcept
		{
			const int free = m_buf.size() - m_writepos;

			if (const int overflow = len - free; overflow > 0)
			{
				std::memcpy(&m_buf[m_writepos], buf, free * sizeof(T));
				std::memcpy(&m_buf[0], buf + free, overflow * sizeof(T));

				m_writepos = overflow;
			}
			else
			{
				std::memcpy(&m_buf[m_writepos], buf, len * sizeof(T));

				m_writepos += len;
				if (m_writepos >= m_buf.size()) // m_writepos > m_buf.size() technically is not possible
				{
					m_writepos = 0;
				}
			}

			m_avail += len;

			AL_CORE_ASSERT(m_avail < m_buf.size());
		}

		// Fast version without checking how many available
		template<unsigned int count>
		void GetMultiple(T* dest)
		{
			AL_CORE_ASSERT(m_avail >= static_cast<int>(count));

			std::memcpy(dest, &m_buf[m_readpos], count * sizeof(T));

			m_readpos += count;
			m_avail -= count;

			if (m_readpos >= m_buf.size())
			{
				m_readpos = m_readpos - m_buf.size();
			}
		}

		[[nodiscard]] constexpr size_t GetSize() const noexcept { return m_buf.size(); }

	private:
		int m_writepos = 0;
		int m_readpos = 0;
		int m_avail = 0;
		std::array<T, size> m_buf{ T(0) };
	};

<<<<<<< HEAD
}
=======
} // namespace Hazel::Audio
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
