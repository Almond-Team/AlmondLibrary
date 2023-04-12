#pragma once

namespace Almond
{
    void AllocationCallback(uint64_t size);
    void DeallocationCallback(uint64_t size);
}

namespace Almond::Audio
{
    template<typename T>
    class Allocator : public std::allocator<T>
    {
    private:
        using Base = std::allocator<T>;
        using Pointer = typename std::allocator_traits<Base>::pointer;
        using SizeType = typename std::allocator_traits<Base>::size_type;

    public:
        Allocator() = default;

        template<typename U>
        Allocator(const Allocator<U>& other)
                : Base(other) {}

        template<typename U>
        struct rebind { using other = Allocator<U>; };

        Pointer allocate(SizeType n)
        {
            AllocationCallback(n * sizeof(T));
            return Base::allocate(n);
        }

        void deallocate(Pointer p, SizeType n)
        {
            DeallocationCallback(n * sizeof(T));
            Base::deallocate(p, n);
        }
    };
}
