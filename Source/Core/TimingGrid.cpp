#include "Core/TimingGrid.h"

#include <algorithm>
#include <array>

namespace ASL
{
namespace
{
constexpr std::array<double, subdivisionCount> subdivisionBeats{
    1.0, 1.0 / 2.0, 3.0 / 4.0, 1.0 / 3.0, 1.0 / 4.0, 3.0 / 8.0, 1.0 / 6.0, 1.0 / 5.0, 1.0 / 7.0, 1.0 / 8.0};
}

double beatsPerStep(std::size_t subdivisionIndex) noexcept
{
    return subdivisionBeats[std::min(subdivisionIndex, subdivisionCount - 1)];
}
}
