#include "GraphicsCard.h"
#include <cstdlib>
#include <filesystem>

void useFastGraphicsCard()
{
    constexpr int KeepExisting = 0;
    if (std::filesystem::exists("/proc/driver/nvidia/version")) // NVIDIA's own driver is running
    {
        setenv("__NV_PRIME_RENDER_OFFLOAD", "1", KeepExisting);
        setenv("__GLX_VENDOR_LIBRARY_NAME", "nvidia", KeepExisting);
    }
    else
        setenv("DRI_PRIME", "1", KeepExisting); // all other drivers. Ignored if there is only one card
}
