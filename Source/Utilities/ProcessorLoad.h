#pragma once

namespace zygote
{
/** Share of the computer's processors that is busy, 0..1, over the time since the last call by the same object (at least 0.1 s; until
    then the last figure). 0 where the system does not tell. */
class ProcessorLoad
{
public:
    double measure() noexcept;

private:
    unsigned long long lastIdle = 0, lastTotal = 0;
    unsigned int lastTime = 0;
    double load = 0.0;
};

} // namespace zygote
