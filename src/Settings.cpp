#include "pch.h"
#include "Settings.h"

namespace
{
    // The DLL lives in Data/SKSE/Plugins, so its own folder is the plugin folder.
    // Deriving it from the module beats relying on the process working directory.
    std::filesystem::path ModuleDir()
    {
        HMODULE self = nullptr;
        ::GetModuleHandleExW(
            GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(&ModuleDir),
            &self);

        wchar_t buffer[MAX_PATH]{};
        ::GetModuleFileNameW(self, buffer, MAX_PATH);
        return std::filesystem::path(buffer).parent_path();
    }

    std::string Trim(std::string a_s)
    {
        const auto visible = [](unsigned char c) { return std::isspace(c) == 0; };
        a_s.erase(a_s.begin(), std::find_if(a_s.begin(), a_s.end(), visible));
        a_s.erase(std::find_if(a_s.rbegin(), a_s.rend(), visible).base(), a_s.end());
        return a_s;
    }

    std::string Lower(std::string a_s)
    {
        std::ranges::transform(a_s, a_s.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return a_s;
    }

    bool AsBool(const std::string& a_value)
    {
        const auto v = Lower(Trim(a_value));
        return v == "1" || v == "true" || v == "yes" || v == "on";
    }

    std::int32_t AsInt(const std::string& a_value)
    {
        try {
            return std::stoi(Trim(a_value));
        } catch (...) {
            return 0;
        }
    }
}

namespace Settings
{
    Data& Get()
    {
        static Data data;
        return data;
    }

    std::filesystem::path IniPath()
    {
        return ModuleDir() / "Growl_transformFix.ini";
    }

    void Load()
    {
        auto& data = Get();
        const auto path = IniPath();

        std::ifstream in(path);
        if (!in) {
            logger::warn("[cfg] {} not found, using defaults", path.string());
            return;
        }

        std::string line;
        while (std::getline(in, line)) {
            if (const auto cut = line.find_first_of(";#"); cut != std::string::npos) {
                line.erase(cut);
            }
            line = Trim(line);
            if (line.empty() || line.front() == '[') {
                continue;
            }

            const auto eq = line.find('=');
            if (eq == std::string::npos) {
                continue;
            }

            const auto key = Lower(Trim(line.substr(0, eq)));
            const auto value = line.substr(eq + 1);

            if (key == "ballowvampiretransform") {
                data.allowVampireTransform.store(AsBool(value), std::memory_order_relaxed);
            } else if (key == "iloglevel") {
                data.logLevel.store(AsInt(value), std::memory_order_relaxed);
            }
        }

        logger::info("[cfg] {}  allowVampireTransform={} logLevel={}",
            path.string(),
            data.allowVampireTransform.load(std::memory_order_relaxed),
            data.logLevel.load(std::memory_order_relaxed));
    }
}