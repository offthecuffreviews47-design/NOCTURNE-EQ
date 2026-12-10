#pragma once
#include <array>
#include <atomic>
#include <cstdint>

// Process-local, lock-free publication for the Nocturne multi-instance spectrum view.
// Audio threads only publish fixed-size atomic samples; editors poll them on the message thread.
class NocturneMixRegistry final
{
public:
    static constexpr int maxInstances = 16;
    static constexpr int spectrumBins = 1024;

    struct Handle { int slot = -1; std::uint32_t id = 0; };

    static Handle registerInstance() noexcept
    {
        const auto id = nextId().fetch_add(1, std::memory_order_relaxed) + 1;
        for (int i = 0; i < maxInstances; ++i)
        {
            std::uint32_t empty = 0;
            if (slots()[(size_t) i].id.compare_exchange_strong(empty, id, std::memory_order_acq_rel))
                return { i, id };
        }
        return {};
    }

    static void unregisterInstance(Handle h) noexcept
    {
        if (!valid(h)) return;
        auto expected = h.id;
        slots()[(size_t) h.slot].id.compare_exchange_strong(expected, 0, std::memory_order_acq_rel);
    }

    static void publish(Handle h, const std::array<float, spectrumBins>& values) noexcept
    {
        if (!valid(h) || slots()[(size_t) h.slot].id.load(std::memory_order_acquire) != h.id) return;
        auto& slot = slots()[(size_t) h.slot];
        for (int i = 0; i < spectrumBins; ++i)
            slot.spectrum[(size_t) i].store(values[(size_t) i], std::memory_order_relaxed);
    }

    static std::uint32_t instanceId(int slot) noexcept
    {
        if (slot < 0 || slot >= maxInstances) return 0;
        return slots()[(size_t) slot].id.load(std::memory_order_acquire);
    }

    static float spectrumAt(int slot, int bin) noexcept
    {
        if (slot < 0 || slot >= maxInstances || bin < 0 || bin >= spectrumBins) return 0.0f;
        return slots()[(size_t) slot].spectrum[(size_t) bin].load(std::memory_order_relaxed);
    }

private:
    struct Slot
    {
        std::atomic<std::uint32_t> id { 0 };
        std::array<std::atomic<float>, spectrumBins> spectrum {};
    };

    static bool valid(Handle h) noexcept { return h.slot >= 0 && h.slot < maxInstances && h.id != 0; }
    static std::array<Slot, maxInstances>& slots() noexcept
    {
        static std::array<Slot, maxInstances> value {};
        return value;
    }
    static std::atomic<std::uint32_t>& nextId() noexcept
    {
        static std::atomic<std::uint32_t> value { 0 };
        return value;
    }
};
