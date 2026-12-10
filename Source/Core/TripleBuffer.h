#pragma once

#include <array>
#include <atomic>
#include <cstdint>

namespace ASL
{
template <typename Value>
class TripleBuffer
{
public:
    Value& writeSlot() noexcept
    {
        return slots[writeIndex];
    }

    void publish() noexcept
    {
        writeIndex = shared.exchange(writeIndex | freshFlag, std::memory_order_acq_rel) & indexMask;
    }

    const Value& read() noexcept
    {
        if ((shared.load(std::memory_order_relaxed) & freshFlag) != 0)
            readIndex = shared.exchange(readIndex, std::memory_order_acq_rel) & indexMask;

        return slots[readIndex];
    }

private:
    static constexpr std::uint32_t indexMask = 3;
    static constexpr std::uint32_t freshFlag = 4;
    static_assert(std::atomic<std::uint32_t>::is_always_lock_free);

    std::array<Value, 3> slots{};
    std::uint32_t writeIndex = 0;
    std::uint32_t readIndex = 1;
    std::atomic<std::uint32_t> shared{2};
};
}
