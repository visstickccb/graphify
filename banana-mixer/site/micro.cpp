// Le « Réglage magique » de Visxeur Audio dans le navigateur : le même moteur (native/Magic.h, Dsp.h) et le même antibruit (RNNoise).
// Refaire micro.wasm après un changement de ces fichiers ($RN : RNNoise v0.1.1, comme native/CMakeLists.txt) :
//   emcc -c -O3 -flto -I$RN/include $RN/src/{celt_lpc,denoise,kiss_fft,pitch,rnn,rnn_data,rnn_reader}.c
//   em++ micro.cpp *.o -I$RN/include -o micro.wasm -std=c++17 -O3 -flto -fno-exceptions -fno-rtti --no-entry -sSTACK_SIZE=2MB -sALLOW_MEMORY_GROWTH -sEXPORTED_FUNCTIONS=_place,_regler,_apres
// puis remettre son empreinte dans micro.js (VX_MICRO_WASM ; test-visxeur.mjs vérifie qu'elle est juste).
#include "../native/Magic.h"

static std::vector<float> x, y;
static double dit[8];

extern "C" float* place(int n) { x.assign((size_t) n, 0.0f); return x.data(); }
extern "C" float* apres() { return y.data(); }

// x : le micro tel quel, en silence pendant les premières secondes (calme). Rend : entendu, volume de la voix (dB), bruit (dB sous la voix), les deux
// mêmes avec Visxeur Audio dans sa version gratuite, part d'échantillons écrasés, aigus (dB de 9 à 14 kHz contre 3,5 à 7 kHz), encore trop bas
extern "C" double* regler(double fs, double calme)
{
    std::fill(std::begin(dit), std::end(dit), 0.0);
    const vx::Tuned t = vx::tune(x, fs, calme, vx::Strip(), false, false);
    int colle = 0, ecrases = 0;
    for (float v : x) { colle = std::abs(v) > 0.985f ? colle + 1 : 0; ecrases += colle >= 3; }
    dit[0] = t.heard; dit[1] = t.before + 3.0; dit[2] = t.noiseBefore; dit[3] = t.after; dit[4] = t.noiseAfter; dit[5] = (double) ecrases / (double) x.size(); dit[7] = t.weak;
    if (!t.heard) return dit;
    vx::Strip s;
    s.nrOn.store(t.nr);
    s.nrAmount.store(t.nrAmount);
    t.apply(s);
    y = vx::magic::run(s, x, fs);
    for (float& v : y) v = std::clamp(v * (float) vx::dbToLin(-3.0), -0.98f, 0.98f);

    // Un casque Bluetooth en mode appel n'envoie plus rien au-dessus de 8 kHz : les aigus des « s » les plus forts, contre ceux d'en dessous
    constexpr int N = 1024;
    std::vector<double> haut, bas;
    for (size_t de = (size_t) (calme * fs); de + N <= x.size(); de += N) {
        const auto force = [&](double f0, double f1) {
            double e = 1e-12;
            for (double f = f0; f < std::min(f1, fs * 0.45); f += fs / N) {
                const double w = 2.0 * vx::kPi * f / fs, c = 2.0 * std::cos(w);
                double a = 0.0, b = 0.0;  // Goertzel, sous une fenêtre de Hann
                for (int i = 0; i < N; ++i) { const double v = x[de + (size_t) i] * (0.5 - 0.5 * std::cos(2.0 * vx::kPi * i / N)) + c * a - b; b = a; a = v; }
                e += a * a + b * b - c * a * b;
            }
            return 10.0 * std::log10(e);
        };
        haut.push_back(force(9000.0, 14000.0)); bas.push_back(force(3500.0, 7000.0));
    }
    dit[6] = vx::magic::part(haut, 0.95) - vx::magic::part(bas, 0.95);
    return dit;
}
