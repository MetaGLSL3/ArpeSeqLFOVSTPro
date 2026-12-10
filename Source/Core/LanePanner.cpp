#include "Core/LanePanner.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace ASL
{
double modulatedPanPosition(double centre, double depth, double curve) noexcept
{
    return std::clamp(centre + depth * (2.0 * curve - 1.0), -1.0, 1.0);
}

PanGains panGains(double position) noexcept
{
    const auto angle = (std::clamp(position, -1.0, 1.0) + 1.0) * std::numbers::pi / 4.0;
    return {std::numbers::sqrt2 * std::cos(angle), std::numbers::sqrt2 * std::sin(angle)};
}
}
