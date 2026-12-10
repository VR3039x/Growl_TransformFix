#pragma once

namespace Settings
{
    struct Data
    {
        // master switch, off ships Growl's behaviour exactly
        std::atomic<bool>         allowVampireTransform{ false };
        // 0 quiet, 1 one block per attempt, 2 also logs operands
        std::atomic<std::int32_t> logLevel{ 1 };
    };

    Data& Get();

    // absolute path to the INI that sits next to this DLL
    std::filesystem::path IniPath();

    // reads IniPath() once. On any failure the defaults stay.
    void Load();
}