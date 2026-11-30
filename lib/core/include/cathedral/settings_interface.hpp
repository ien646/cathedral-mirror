#pragma once

#include <cathedral/settings.hpp>
#include <memory>

namespace cathedral
{
    template <typename TSettingsEnum>
        requires(std::is_enum_v<TSettingsEnum>)
    setting_type get_setting_type(TSettingsEnum e) = delete;

    template <typename TSettingsEnum>
        requires(std::is_enum_v<TSettingsEnum>)
    std::optional<setting_value> get_default_value([[maybe_unused]] TSettingsEnum e) = delete;

    template <typename TSettingsEnum>
        requires(std::is_enum_v<TSettingsEnum>)
    class settings_interface
    {
    public:
        explicit settings_interface(std::shared_ptr<settings> settings, std::string prefix)
            : _settings(MOVE(settings))
            , _prefix(MOVE(prefix))
        {
            auto check = [this](const TSettingsEnum setting, const setting_type type) {
                const auto& value = get(setting);
                if (value.type() != type)
                {
                    log_error(
                        std::format(
                            "Invalid setting type '{}' for key '{}'. Expected type '{}'. Replacing with default."
                            "value.",
                            enum_name(value.type()),
                            enum_name(setting),
                            enum_name(type)));
                    auto default_value = get_default_value(setting);
                    if (default_value)
                    {
                        set(setting, MOVE(*default_value));
                    }
                }
            };

            for (const auto& value : enum_values<TSettingsEnum>())
            {
                check(value, get_setting_type(value));
            }
        }

        setting_value get(TSettingsEnum key) const
        {
            const auto str_key = _prefix + std::string{ std::string{ enum_name(key) } };
            const auto val = _settings->get(str_key);

            if (!val.has_value())
            {
                auto value = get_default_value(key);

                if (!value.has_value())
                {
                    CRITICAL_ERROR(std::format("Unhandled setting key '{}'", static_cast<int>(key)));
                }

                set(key, *value);
                return *value;
            }

            if (val->type() != get_setting_type(key))
            {
                log_error(
                    std::format(
                        "Setting '{}', has invalid type '{}' (expected type '{}'). Resetting to default value.",
                        enum_name(key),
                        enum_name(val->type()),
                        enum_name(get_setting_type(key))));
                auto value = get_default_value(key);

                if (!value.has_value())
                {
                    CRITICAL_ERROR(std::format("Unhandled setting key '{}'", static_cast<int>(key)));
                }

                set(key, *value);
                return *value;
            }

            return *val;
        }

        void set(const TSettingsEnum key, setting_value value) const
        {
            const auto str_key = _prefix + std::string{ enum_name(key) };
            _settings->set(str_key, MOVE(value));
        }

        void erase(const TSettingsEnum key) const
        {
            const auto str_key = _prefix + std::string{ enum_name(key) };
            _settings->erase(str_key);
        }

        std::string get_setting_key(const TSettingsEnum setting) const
        {
            return _prefix + std::string{ enum_name(setting) };
        }

        [[nodiscard]] std::unique_ptr<settings::subscription> subscribe(
            TSettingsEnum setting,
            std::function<void(const setting_value&)> call) const
        {
            const auto str_key = _prefix + std::string{ enum_name(setting) };
            return _settings->subscribe(str_key, MOVE(call));
        }

    private:
        std::shared_ptr<settings> _settings;
        std::string _prefix;
    };
} // namespace cathedral