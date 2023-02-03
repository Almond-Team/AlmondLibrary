#pragma once

#include "Hash.h"

#include <stdint.h>

namespace Almond
{
    class Identifier
    {
    public:
        constexpr Identifier() = default;

        constexpr Identifier(std::string_view name) noexcept
            : hash(Hash::GenerateFNVHash(name.data())), dbgName(name.data())
        {
        }

        constexpr Identifier(uint32_t hash) noexcept
            : hash(hash)
        {
        }

        constexpr bool operator==(const Identifier& other) const noexcept { return hash == other.hash; }
        constexpr bool operator!=(const Identifier& other) const noexcept { return hash != other.hash; }

        constexpr operator uint32_t() const noexcept { return hash; }
        [[nodiscard]] constexpr const char* GetDBGName() const { return dbgName; }

    private:
        friend struct std::hash<Identifier>;
        uint32_t hash = 0;
        const char* dbgName = nullptr;
    };

<<<<<<< HEAD
}
=======
} // namespace Hazel
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5


namespace std
{
    template<>
    struct hash<Almond::Identifier>
    {
        size_t operator()(const Almond::Identifier& id) const noexcept
        {
            static_assert(noexcept(hash<uint32_t>()(id.hash)), "hash fuction should not throw");
            return id.hash;
        }
    };
}