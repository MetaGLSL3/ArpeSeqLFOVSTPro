#pragma once

#include <cstddef>

namespace ASL
{
inline constexpr std::size_t subdivisionCount = 10;

double beatsPerStep(std::size_t subdivisionIndex) noexcept;
}
