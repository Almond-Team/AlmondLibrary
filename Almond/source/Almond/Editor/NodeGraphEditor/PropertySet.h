#pragma once

#include "containers/choc_Value.h"

namespace Almond::Utils
{
//==============================================================================
/** A set of named properties. The value of each item is a Value object. */
    struct PropertySet
    {
        PropertySet();
        ~PropertySet();
        PropertySet(const PropertySet&);
        PropertySet(PropertySet&&);
        PropertySet& operator= (const PropertySet&);
        PropertySet& operator= (PropertySet&&);

        struct Property
        {
            std::string name;
            choc::value::Value value;
        };

        [[nodiscard]] bool IsEmpty() const;
        [[nodiscard]] size_t Size() const;

	    // TODO: JP. maybe we should return ValueView, or have a version that returns ValueView?
        [[nodiscard]] choc::value::Value GetValue(std::string_view name) const;
	    [[nodiscard]] choc::value::Value GetValue(std::string_view name, const choc::value::Value& defaultReturnValue) const;
        [[nodiscard]] bool HasValue(std::string_view name) const;

        [[nodiscard]] bool GetBool(std::string_view name, bool defaultValue = false) const;
        [[nodiscard]] float GetFloat(std::string_view name, float defaultValue = 0.0f) const;
        [[nodiscard]] double GetDouble(std::string_view name, double defaultValue = 0.0) const;
        [[nodiscard]] int32_t GetInt(std::string_view name, int32_t defaultValue = 0) const;
        [[nodiscard]] int64_t GetInt64(std::string_view name, int64_t defaultValue = 0) const;
        [[nodiscard]] std::string GetString(std::string_view name, std::string_view defaultValue = {}) const;

        void Set(std::string_view name, int32_t value);
        void Set(std::string_view name, int64_t value);
        void Set(std::string_view name, float value);
        void Set(std::string_view name, double value);
        void Set(std::string_view name, bool value);
        void Set(std::string_view name, const char* value);
        void Set(std::string_view name, std::string_view value);
        void Set(std::string_view name, choc::value::Value newValue);
        void Set(std::string_view name, const choc::value::ValueView& value);

        void Remove(std::string_view name);

        [[nodiscard]] std::vector<std::string> GetNames() const;

        [[nodiscard]] choc::value::Value ToExternalValue() const;
        static PropertySet FromExternalValue(const choc::value::ValueView& deserialized);

	    //? DEPRECATED
        [[nodiscard]] std::string ToJSON() const;
	    //? DEPRECATED
        static PropertySet FromJSON(const choc::value::ValueView& parsedJSON);

    private:
        std::unique_ptr<std::vector<Property>> properties;

        void Set(std::string_view name, const void* value) = delete;
        void SetInternal(std::string_view name, choc::value::Value newValue);
    };
}
