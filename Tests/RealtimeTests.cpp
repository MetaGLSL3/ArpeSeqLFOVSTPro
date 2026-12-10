#include "QualityFixture.h"

#include <catch2/catch_test_macros.hpp>

#ifndef __SANITIZE_ADDRESS__

#include <cstdlib>
#include <malloc.h>
#include <new>

namespace
{
thread_local bool guardArmed = false;
thread_local int guardedOperations = 0;

void countOperation() noexcept
{
    if (guardArmed)
        ++guardedOperations;
}

void* allocate(std::size_t size)
{
    countOperation();

    if (auto* memory = std::malloc(size == 0 ? 1 : size))
        return memory;

    throw std::bad_alloc();
}

void* allocateAligned(std::size_t size, std::align_val_t alignment)
{
    countOperation();

    if (auto* memory = _aligned_malloc(size == 0 ? 1 : size, static_cast<std::size_t>(alignment)))
        return memory;

    throw std::bad_alloc();
}

void release(void* memory) noexcept
{
    if (memory != nullptr)
        countOperation();

    std::free(memory);
}

void releaseAligned(void* memory) noexcept
{
    if (memory != nullptr)
        countOperation();

    _aligned_free(memory);
}
}

void* operator new(std::size_t size)
{
    return allocate(size);
}

void* operator new[](std::size_t size)
{
    return allocate(size);
}

void* operator new(std::size_t size, std::align_val_t alignment)
{
    return allocateAligned(size, alignment);
}

void* operator new[](std::size_t size, std::align_val_t alignment)
{
    return allocateAligned(size, alignment);
}

void operator delete(void* memory) noexcept
{
    release(memory);
}

void operator delete[](void* memory) noexcept
{
    release(memory);
}

void operator delete(void* memory, std::size_t) noexcept
{
    release(memory);
}

void operator delete[](void* memory, std::size_t) noexcept
{
    release(memory);
}

void operator delete(void* memory, std::align_val_t) noexcept
{
    releaseAligned(memory);
}

void operator delete[](void* memory, std::align_val_t) noexcept
{
    releaseAligned(memory);
}

void operator delete(void* memory, std::size_t, std::align_val_t) noexcept
{
    releaseAligned(memory);
}

void operator delete[](void* memory, std::size_t, std::align_val_t) noexcept
{
    releaseAligned(memory);
}

TEST_CASE("The audio callback never allocates or frees memory", "[realtime]")
{
    const juce::ScopedJuceInitialiser_GUI juceRuntime;
    const auto processor = processorWithEveryLane();
    constexpr int largestBlock = 512;
    processor->prepareToPlay(48000.0, largestBlock);

    guardArmed = true;
    delete new int(0);
    guardArmed = false;
    REQUIRE(guardedOperations == 2);
    guardedOperations = 0;

    std::minstd_rand generator(21);
    std::uniform_int_distribution<int> blockSize(1, largestBlock);
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);
    juce::AudioBuffer<float> storage(2, largestBlock);
    juce::MidiBuffer midi;
    const auto& all = processor->getParameters();

    for (int block = 0; block < 20000; ++block)
    {
        all[static_cast<int>(generator() % static_cast<unsigned>(all.size()))]->setValueNotifyingHost(unit(generator));
        juce::AudioBuffer<float> buffer(storage.getArrayOfWritePointers(), 2, blockSize(generator));
        fillWithNoise(buffer, generator);

        guardArmed = true;
        processor->processBlock(buffer, midi);
        guardArmed = false;
    }

    REQUIRE(guardedOperations == 0);
}

#endif
