// JChoir - imageur stereo (largeur, rotation, basses en mono), dans l'esprit du S1 Imager de Waves
#pragma once
#include "Common.h"
#include "Filters.h"

namespace jchoir
{
class StereoImager
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        smooth = 1.0f - std::exp (-1.0f / (float) (sr * 0.02));
        width = widthT = 1.0f; rot = rotT = 0.0f; reset();
    }
    void reset() { hp1.reset(); hp2.reset(); }

    // width : 0 (mono) .. 2 (tres large), 1 = inchange ; rotationDeg : -45..45 ; bassMonoHz : 0 = inactif, sinon frequence de coupure
    void setParams (float widthAmount, float rotationDeg, float bassMonoHz)
    {
        widthT = std::clamp (widthAmount, 0.0f, 2.0f);
        rotT = std::clamp (rotationDeg, -90.0f, 90.0f) * kPi / 180.0f;
        const bool on = bassMonoHz >= 20.0f;
        if (on != bassOn || (on && std::fabs (bassMonoHz - bassHz) > 0.5f))
        {
            bassOn = on; bassHz = bassMonoHz;
            if (on) { hp1.setHighPass (sr, (double) bassMonoHz, 0.7071); hp2.setHighPass (sr, (double) bassMonoHz, 0.7071); }   // filtre Linkwitz-Riley 24 dB/oct
        }
    }

    bool isNeutral() const { return std::fabs (widthT - 1.0f) < 1e-4f && std::fabs (width - 1.0f) < 1e-4f && std::fabs (rotT) < 1e-5f && std::fabs (rot) < 1e-5f && ! bassOn; }

    void process (float* l, float* r, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            width += smooth * (widthT - width);
            rot += smooth * (rotT - rot);
            float m = 0.5f * (l[i] + r[i]), s = 0.5f * (l[i] - r[i]);
            if (bassOn) s = hp2.process (hp1.process (s));        // sous la frequence de coupure, la partie "cote" est supprimee : basses en mono
            s *= width;
            if (std::fabs (rot) > 1e-6f)
            {
                const float c = std::cos (rot), sn = std::sin (rot);
                const float m2 = m * c - s * sn, s2 = m * sn + s * c;
                m = m2; s = s2;
            }
            l[i] = m + s; r[i] = m - s;
        }
    }

private:
    double sr = 48000.0;
    float smooth = 0.001f, width = 1.0f, widthT = 1.0f, rot = 0.0f, rotT = 0.0f, bassHz = 0.0f;
    bool bassOn = false;
    Biquad hp1, hp2;
};
} // namespace jchoir
