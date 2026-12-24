#pragma once
#include <algorithm>
#include <cmath>
#include <complex>

namespace vx {

constexpr double kPi = 3.14159265358979323846;

// RBJ cookbook biquad (0 low shelf, 1 peak, 2 high shelf, 3 high-pass, 4 low-pass), transposed direct form II (same as scipy sosfilt).
struct Biquad {
    double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0, z1 = 0.0, z2 = 0.0;

    void set(int kind, double f0, double gainDb, double fs, double q = 1.0)
    {
        f0 = std::min(f0, fs * 0.45);  // a headset at 16 kHz: above half its rate, the filter would run away
        const double A = std::pow(10.0, gainDb / 40.0);
        const double w0 = 2.0 * kPi * f0 / fs;
        const double cw = std::cos(w0), sw = std::sin(w0);
        double b[3], a[3];
        if (kind >= 3) {  // high-pass, low-pass (gain ignored)
            const double al = sw / (2.0 * q), s = kind == 3 ? -1.0 : 1.0;
            b[0] = b[2] = (1 - s * cw) / 2; b[1] = s * (1 - s * cw);
            a[0] = 1 + al; a[1] = -2 * cw; a[2] = 1 - al;
        } else if (kind == 1) {
            const double al = sw / (2.0 * q);
            b[0] = 1 + al * A; b[1] = -2 * cw; b[2] = 1 - al * A;
            a[0] = 1 + al / A; a[1] = -2 * cw; a[2] = 1 - al / A;
        } else {
            const double al = sw / 2.0 * std::sqrt(2.0);  // shelf slope S = 1
            const double sa = 2.0 * std::sqrt(A) * al;
            if (kind == 0) {
                b[0] = A * ((A + 1) - (A - 1) * cw + sa); b[1] = 2 * A * ((A - 1) - (A + 1) * cw); b[2] = A * ((A + 1) - (A - 1) * cw - sa);
                a[0] = (A + 1) + (A - 1) * cw + sa; a[1] = -2 * ((A - 1) + (A + 1) * cw); a[2] = (A + 1) + (A - 1) * cw - sa;
            } else {
                b[0] = A * ((A + 1) + (A - 1) * cw + sa); b[1] = -2 * A * ((A - 1) + (A + 1) * cw); b[2] = A * ((A + 1) + (A - 1) * cw - sa);
                a[0] = (A + 1) - (A - 1) * cw + sa; a[1] = 2 * ((A - 1) - (A + 1) * cw); a[2] = (A + 1) - (A - 1) * cw - sa;
            }
        }
        b0 = b[0] / a[0]; b1 = b[1] / a[0]; b2 = b[2] / a[0];
        a1 = a[1] / a[0]; a2 = a[2] / a[0];
    }

    double process(double x)
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

    // Response in dB at one frequency, for drawing the EQ curve
    double magnitudeDb(double hz, double fs) const
    {
        const double w = 2.0 * kPi * hz / fs;
        const std::complex<double> z = std::polar(1.0, -w), z2 = z * z;
        const auto h = (b0 + b1 * z + b2 * z2) / (1.0 + a1 * z + a2 * z2);
        return 20.0 * std::log10(std::abs(h) + 1e-12);
    }
};

} // namespace vx
