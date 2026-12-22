#pragma once
#include <filesystem>

// The folder that contains build/, src/ and saves/, no matter where the game is started from.
inline std::filesystem::path projectFolder()
{
    return std::filesystem::canonical("/proc/self/exe").parent_path().parent_path();
}
