#pragma once

namespace ASL
{
struct PanGains
{
    double left = 1.0;
    double right = 1.0;
};

double modulatedPanPosition(double centre, double depth, double curve) noexcept;

PanGains panGains(double position) noexcept;
}
