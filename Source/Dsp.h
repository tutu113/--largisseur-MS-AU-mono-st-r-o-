#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

// Génère le signal latéral S : 4 passe-tout de Schroeder puis un passe-haut.
class SideGenerator
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        const double ms[4] = { 3.1, 5.3, 8.9, 13.7 };
        for (int i = 0; i < 4; ++i)
        {
            line[i].assign ((size_t) std::max (1, (int) (sr * ms[i] / 1000.0)), 0.0f);
            pos[i] = 0;
        }
        z1 = z2 = 0.0;
        setCutoff (cutoff);
    }

    // Butterworth du 2e ordre
    void setCutoff (double hz)
    {
        cutoff = hz;
        const double w = 2.0 * 3.14159265358979323846 * hz / sr;
        const double c = std::cos (w), alpha = std::sin (w) / std::sqrt (2.0);
        const double a0 = 1.0 + alpha;
        b0 = (1.0 + c) / (2.0 * a0);
        b1 = -2.0 * b0;
        a1 = -2.0 * c / a0;
        a2 = (1.0 - alpha) / a0;
    }

    float process (float x)
    {
        constexpr float g = 0.6f;
        for (int i = 0; i < 4; ++i)
        {
            const float delayed = line[i][pos[i]];
            const float v = x + g * delayed;
            line[i][pos[i]] = v;
            pos[i] = (pos[i] + 1) % line[i].size();
            x = delayed - g * v;
        }
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b0 * x - a2 * y;
        return (float) y;
    }

private:
    double sr = 48000.0, cutoff = 250.0;
    double b0 = 1, b1 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    std::vector<float> line[4];
    size_t pos[4] = {};
};
