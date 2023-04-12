#pragma once

namespace Almond
{
    template<typename TEnum, typename TUnderlying = int>
    class EnumFlags
    {
    public:
        EnumFlags() = default;
        EnumFlags(TEnum value)
            : m_Value(static_cast<TUnderlying>(value)) {}
        EnumFlags(const EnumFlags& other)
            : m_Value(other.m_Value) {}
        explicit EnumFlags(TUnderlying value)
            : m_Value(value) {}

        void Set(TEnum value, bool isSet)
        {
            if (isSet)
            {
                m_Value |= static_cast<TUnderlying>(value);
            }
            else
            {
                m_Value &= ~static_cast<TUnderlying>(value);
            }
        }

        bool IsSet(TEnum value) const { return m_Value & static_cast<TUnderlying>(value); }

        bool operator==(const EnumFlags& other) const { return m_Value == other.m_Value; }
        bool operator!=(const EnumFlags& other) const { return m_Value != other.m_Value; }

        EnumFlags& operator=(const EnumFlags& other) { m_Value = other.m_Value; return *this; }
        EnumFlags& operator=(TEnum value) { m_Value = value; return *this; }

        operator TUnderlying() const { return static_cast<TUnderlying>(m_Value); }

    private:
        TUnderlying m_Value = 0;
    };
}
