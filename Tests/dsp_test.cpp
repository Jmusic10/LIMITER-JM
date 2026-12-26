#include "../Source/LimiterDSP.h"
#include <cstdio>
#include <cstdlib>

int main()
{
    int failures = 0;
    for (double fs : { 44100.0, 48000.0, 96000.0, 192000.0 })
        for (float look : { 0.0f, 1.0f, 5.0f })
            for (bool knee : { false, true })
            {
                LimiterDSP dsp;
                dsp.prepare (fs);
                dsp.setParameters (look, 60.0f, knee);
                const float ceiling = 0.9885f;
                float peak = 0.0f;
                std::srand (1);
                for (int i = 0; i < 100000; ++i)
                {
                    float l = (std::rand() / (float) RAND_MAX - 0.5f) * ((i / 3000) % 2 ? 16.0f : 0.5f);
                    float r = -0.5f * l;
                    dsp.process (l, r, ceiling);
                    peak = std::max ({ peak, std::abs (l), std::abs (r) });
                }
                if (peak > ceiling + 1.0e-6f) ++failures;

                // Señal baja: debe salir idéntica y retrasada exactamente la latencia.
                dsp.reset();
                dsp.setParameters (look, 60.0f, knee);
                for (int i = 0; i <= dsp.getLatency(); ++i)
                {
                    float l = i == 0 ? 0.25f : 0.0f, r = l;
                    dsp.process (l, r, ceiling);
                    const float expected = i == dsp.getLatency() ? 0.25f : 0.0f;
                    if (std::abs (l - expected) > 1.0e-6f) ++failures;
                }

                // La rampa (no el recorte) debe controlar un pico aislado.
                dsp.reset();
                dsp.setParameters (look, 60.0f, false);
                float out = 0.0f;
                for (int i = 0; i <= dsp.getLatency(); ++i)
                {
                    float l = i == 0 ? 4.0f : 0.0f, r = l * 0.5f, rr;
                    dsp.process (l, r, ceiling);
                    rr = r;
                    if (i == dsp.getLatency()) out = l / std::max (rr, 1.0e-9f);
                }
                if (std::abs (out - 2.0f) > 1.0e-3f) ++failures; // relación L/R intacta = sin clip
            }
    std::printf (failures ? "FALLOS: %d\n" : "DSP OK (%d fallos)\n", failures);
    return failures != 0;
}
