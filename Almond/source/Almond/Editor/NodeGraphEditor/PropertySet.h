#pragma once

#include "containers/choc_Value.h"

namespace Almond::Utils
{
    //==============================================================================
    /** A set of named properties. The value of each item is a Value object. */
    struct PropertySet
    {
        PropertySet() = default;
        ~PropertySet() = default;
        PropertySet(const PropertySet&);
        PropertySet(PropertySet&&) = default;
        PropertySet& operator= (const PropertySet&);
        PropertySet& operator= (PropertySet&&) = default;

        struct Property
        {
            std::string name;
            choc::value::Value value;
        };

        [[nodiscard]] bool IsEmpty() const;
        [[nodiscard]] size_t Size() const;

        [[nodiscard]] choc::value::Value GetValue(const std::string& name) const;
        [[nodiscard]] choc::value::Value GetValue(const std::string& name, const choc::value::Value& defaultReturnValue) const;
        [[nodiscard]] bool HasValue(std::string_view name) const;

        [[nodiscard]] bool GetBool(const std::string& name, bool defaultValue = false) const;
        [[nodiscard]] float GetFloat(const std::string& name, float defaultValue = 0.0f) const;
        [[nodiscard]] double GetDouble(const std::string& name, double defaultValue = 0.0) const;
        [[nodiscard]] int32_t GetInt(const std::string& name, int32_t defaultValue = 0) const;
        [[nodiscard]] int64_t GetInt64(const std::string& name, int64_t defaultValue = 0) const;
        [[nodiscard]] std::string GetString(const std::string& name, const std::string& defaultValue = {}) const;

	    // TODO: change const std::string& to std::string_view
        void Set(const std::string& name, int32_t value);
        void Set(const std::string& name, int64_t value);
        void Set(const std::string& name, float value);
        void Set(const std::string& name, double value);
        void Set(const std::string& name, bool value);
        void Set(const std::string& name, const char* value);
        void Set(const std::string& name, const std::string& value);
        void Set(const std::string& name, choc::value::Value newValue);
        void Set(const std::string& name, const choc::value::ValueView& value);

        void Remove(const std::string& name);

        [[nodiscard]] std::vector<std::string> GetNames() const;

        //choc::value::Value toExternalValue() const;
        static PropertySet FromExternalValue(const choc::value::ValueView& v);

        // TODO
        //static PropertySet FromYAMLValue(const choc::value::ValueView& v);

        [[nodiscard]] std::string ToJSON() const;
        // TODO
        //std::string ToYAML() const;

    private:
        std::unique_ptr<std::vector<Property>> properties;

        void Set(const std::string& name, const void* value) = delete;
        void SetInternal(const std::string& name, choc::value::Value newValue);
    };
}

