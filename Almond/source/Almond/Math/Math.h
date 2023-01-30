#pragma once

#include <glm/glm.hpp>

namespace Almond
{
	namespace Math
	{
		bool DecomposeTransform(const glm::mat4& transform, glm::vec3& translation, glm::vec3& rotation, glm::vec3& scale);

		template<typename T>
		requires (std::is_integral_v<T> == true)
		static T DivideAndRoundUp(T dividend, T divisor)
		{
			return (dividend + divisor - 1) / divisor;
		}

		// Only integers are allowed
		template<typename T, typename DivisorT>
		requires (std::is_same_v<T, glm::uvec2>&& std::is_integral_v<DivisorT> == true)
		static T DivideAndRoundUp(T dividend, DivisorT divisor)
		{
			return { DivideAndRoundUp(dividend.x, divisor), DivideAndRoundUp(dividend.y, divisor) };
		}
	}
}
