#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

// Limitador estéreo enlazado con lookahead (picos de muestra).
// Latencia fija = 5 ms, así mover LOOKAHEAD nunca cambia el PDC del DAW.
// Cadena: ganancia requerida -> mínimo en ventana (L+1) -> release -> media móvil (L+1).
class LimiterDSP
{
public:
    void prepare (double sampleRate)
    {
        fs = sampleRate;
        delaySamples = (int) std::lround (fs * 0.005);
        size = delaySamples + 2;
        for (auto& d : delay) d.assign ((size_t) size, 0.0f);
        required.assign ((size_t) size, 1.0f);
        held.assign ((size_t) size, unity);
        queueValue.assign ((size_t) size, 1.0f);
        queueTime.assign ((size_t) size, 0);
        reset();
    }

    void reset()
    {
        for (auto& d : delay) std::fill (d.begin(), d.end(), 0.0f);
        std::fill (required.begin(), required.end(), 1.0f);
        std::fill (held.begin(), held.end(), unity);
        head = tail = 0;
        now = 0;
        envelope = 1.0f;
        window = 0;
    }

    int getLatency() const { return delaySamples; }

    // Llamar una vez por bloque.
    void setParameters (float lookaheadMs, float releaseMs, bool softKneeOn)
    {
        const int look = std::clamp ((int) std::lround (fs * lookaheadMs * 0.001), 0, delaySamples);
        releaseCoeff = (float) std::exp (-1.0 / (fs * releaseMs * 0.001));
        softKnee = softKneeOn;

        if (look + 1 != window)
        {
            window = look + 1;
            sum = 0;
            for (int i = 1; i <= window; ++i)
                sum += held[index (now - i)];
        }
    }

    // left/right: muestra con la ganancia de entrada ya aplicada. ceiling: lineal.
    void process (float& left, float& right, float ceiling)
    {
        const auto w = index (now);
        delay[0][w] = left;
        delay[1][w] = right;
        required[w] = gainFor (std::max (std::abs (left), std::abs (right)), ceiling);

        // La detección se retrasa (D - L) para que la rampa dure exactamente L.
        const float in = required[index (now - (delaySamples - (window - 1)))];

        while (head != tail && queueValue[(size_t) prev (tail)] >= in) tail = prev (tail);
        queueValue[(size_t) tail] = in;
        queueTime[(size_t) tail] = now;
        tail = next (tail);
        while (queueTime[(size_t) head] <= now - window) head = next (head);
        const float minimum = queueValue[(size_t) head];

        envelope = minimum < envelope ? minimum
                                      : minimum + releaseCoeff * (envelope - minimum);

        // Suma en punto fijo: sin deriva por redondeo.
        const auto value = (int64_t) ((double) envelope * (double) unity);
        sum += value - held[index (now - window)];
        held[w] = value;
        const float gain = (float) ((double) sum / ((double) unity * window));

        const auto r = index (now - delaySamples);
        left  = std::clamp (delay[0][r] * gain, -ceiling, ceiling); // red de seguridad
        right = std::clamp (delay[1][r] * gain, -ceiling, ceiling);
        ++now;
    }

private:
    static constexpr int64_t unity = int64_t (1) << 30;

    float gainFor (float peak, float ceiling) const
    {
        if (peak <= 0.0f) return 1.0f;
        const float over = 20.0f * std::log10 (peak / ceiling);
        constexpr float knee = 3.0f;
        float reduction = std::max (0.0f, over);
        if (softKnee && std::abs (over) < knee * 0.5f)
            reduction = (over + knee * 0.5f) * (over + knee * 0.5f) / (2.0f * knee);
        return reduction > 0.0f ? std::pow (10.0f, -reduction / 20.0f) : 1.0f;
    }

    size_t index (int64_t t) const { return (size_t) (((t % size) + size) % size); }
    int next (int i) const { return (i + 1) % size; }
    int prev (int i) const { return (i + size - 1) % size; }

    double fs = 44100.0;
    int delaySamples = 0, size = 1, window = 0, head = 0, tail = 0;
    int64_t now = 0, sum = 0;
    float envelope = 1.0f, releaseCoeff = 0.0f;
    bool softKnee = true;
    std::array<std::vector<float>, 2> delay;
    std::vector<float> required, queueValue;
    std::vector<int64_t> held, queueTime;
};
