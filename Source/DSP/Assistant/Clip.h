#pragma once

#include <atomic>
#include <cmath>
#include <thread>
#include <vector>

namespace zygote::stereo::assistant
{
/** A stretch of sound to work on (not owned). */
struct Clip
{
    double sampleRate = 48000.0;
    const float* left = nullptr;
    const float* right = nullptr;
    int samples = 0;

    [[nodiscard]] double seconds() const noexcept { return samples / sampleRate; }
};

/** What the assistant has heard. The memory is taken before the recording starts; written grows while the audio thread fills it
    and everything before it can be read at any time. */
struct Take
{
    Take (double rate, int capacity) : sampleRate (rate), left ((std::size_t) capacity, 0.0f), right ((std::size_t) capacity, 0.0f) {}

    double sampleRate;
    std::vector<float> left, right;
    std::atomic<int> written { 0 };

    [[nodiscard]] int capacity() const noexcept { return (int) left.size(); }
    [[nodiscard]] double seconds() const noexcept { return written.load (std::memory_order_acquire) / sampleRate; }
    [[nodiscard]] Clip clip() const noexcept { return { sampleRate, left.data(), right.data(), written.load (std::memory_order_acquire) }; }
};

/** Records what the plug-in receives into a Take. One writer, the audio thread, which never waits; the message thread arms and
    disarms. Pauses are left out: 0.4 s after the last sample above -55 dBFS (from 10 Hz up: a constant offset is not a sound) the
    recording stops, and it goes on with the next sound, whatever the host's block size. */
class ClipRecorder
{
public:
    /** Message thread. Goes on from what the take holds already. */
    void arm (Take& take) noexcept
    {
        disarm();
        hold = 0;
        fresh = true;
        slow = 1.0 - std::exp (-62.8 / take.sampleRate);
        target.store (&take);
    }

    /** Message thread. When it returns, the audio thread no longer touches the take. */
    void disarm() noexcept
    {
        target.store (nullptr);
        while (busy.load())
            std::this_thread::yield(); // at most the copy of one block
    }

    [[nodiscard]] bool isArmed() const noexcept { return target.load() != nullptr; }
    /** The last block had something to record. */
    [[nodiscard]] bool isHearing() const noexcept { return hearing.load (std::memory_order_relaxed); }

    /** Audio thread. */
    void push (const float* l, const float* r, int n) noexcept
    {
        if (target.load (std::memory_order_relaxed) == nullptr)
            return;
        // Announced first, looked up afterwards: either disarm() sees the announcement, or this sees that it has disarmed.
        busy.store (true);
        if (Take* take = target.load())
        {
            constexpr double threshold = 0.0017782794;
            const int holdSamples = (int) (0.4 * take->sampleRate);
            int at = take->written.load (std::memory_order_relaxed);
            const int before = at, end = take->capacity();
            for (int i = 0; i < n; ++i)
            {
                const float a = std::isfinite (l[i]) ? l[i] : 0.0f, b = std::isfinite (r[i]) ? r[i] : 0.0f;
                if (fresh)
                {
                    offsetL = a;
                    offsetR = b;
                    fresh = false;
                }
                offsetL += slow * (a - offsetL);
                offsetR += slow * (b - offsetR);
                if (std::abs (a - offsetL) > threshold || std::abs (b - offsetR) > threshold)
                    hold = holdSamples;
                if (hold <= 0)
                    continue;
                --hold;
                if (at >= end)
                    break;
                take->left[(std::size_t) at] = a;
                take->right[(std::size_t) at] = b;
                ++at;
            }
            take->written.store (at, std::memory_order_release);
            hearing.store (at > before, std::memory_order_relaxed);
        }
        busy.store (false);
    }

private:
    std::atomic<Take*> target { nullptr };
    std::atomic<bool> busy { false }, hearing { false };
    // written by arm() while disarmed, otherwise by the audio thread
    int hold = 0;
    bool fresh = true;
    double offsetL = 0.0, offsetR = 0.0, slow = 0.0;
};

} // namespace zygote::stereo::assistant
