#pragma once

#include "Core/ModulationEngine.h"
#include "Core/TripleBuffer.h"

namespace ASL
{
class SnapshotBridge
{
public:
    void publish(const EngineSnapshot& snapshot) noexcept
    {
        buffer.writeSlot() = snapshot;
        buffer.publish();
    }

    EngineSnapshot latest() noexcept
    {
        return buffer.read();
    }

private:
    TripleBuffer<EngineSnapshot> buffer;
};
}
