#include "Utilities/ProcessorLoad.h"

#if defined(_WIN32)
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
#endif

namespace zygote
{
double ProcessorLoad::measure() noexcept
{
#if defined(_WIN32)
    const unsigned int now = GetTickCount();
    if (lastTotal != 0 && now - lastTime < 100)
        return load;
    FILETIME idle, kernel, user; // kernel time includes the idle time
    if (! GetSystemTimes (&idle, &kernel, &user))
        return load;
    auto value = [] (const FILETIME& t) { return ((unsigned long long) t.dwHighDateTime << 32) | t.dwLowDateTime; };
    const unsigned long long total = value (kernel) + value (user), free = value (idle);
    if (lastTotal != 0 && total > lastTotal)
        load = 1.0 - (double) (free - lastIdle) / (double) (total - lastTotal);
    lastTotal = total;
    lastIdle = free;
    lastTime = now;
#endif
    return load;
}

} // namespace zygote
