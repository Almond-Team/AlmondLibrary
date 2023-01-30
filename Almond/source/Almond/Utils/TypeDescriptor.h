#pragma once

namespace Almond::Type
{
    template<typename T>
    struct TypeDescriptor;

    template<auto... MemberPointers>
    struct MemberList
    {
        template<typename T, typename F>
        constexpr static auto apply(F f, T& v)
        {
            return f(v.*MemberPointers...);
        }
    };

    template <typename, typename = void>
    struct is_specialized : std::false_type {};

    template<typename T>
    struct is_specialized < T, std::void_t<decltype(T{}) >> : std::true_type {};

    template<typename T>
    using Described = is_specialized<TypeDescriptor<T>>;

#if 0
    template<typename T>
    concept Described = requires{ TypeDescriptor<T>{}; };

    // OStream
    template<typename OStream, Described T>
    OStream& operator<<(OStream& os, const T& v)
    {
        os << '(';
        TypeDescriptor<T>::apply(
            [&os](const auto&... members)
        {
            ((os << " " << members), ...)
        }
        , v);

        os << " )";
        return os;
    }
#endif

    namespace is_array_impl
    {
        template <typename T>                   struct is_array_impl :std::false_type {};
        template <typename T, std::size_t N>	struct is_array_impl<std::array<T, N>> :std::true_type {};
        template <typename... Args>				struct is_array_impl<std::vector<Args...>> :std::true_type {};
    }

    template <typename T> struct is_array
    {
        static constexpr bool value = is_array_impl::is_array_impl<std::decay_t<T>>::value;
    };

    template<typename T>
    inline constexpr bool is_array_v = is_array<T>::value;

}
