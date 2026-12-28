// Les voix de Visxeur Audio dans le navigateur : le même moteur (native/Voice.h), sans une ligne de plus.
// Refaire voix.wasm après un changement de Voice.h :
//   em++ voix.cpp -o voix.wasm -std=c++17 -O3 -flto -fno-exceptions -fno-rtti --no-entry -sALLOW_MEMORY_GROWTH -sEXPORTED_FUNCTIONS=_place,_changer
// puis remettre son empreinte dans voix.js (VX_VOIX_WASM ; test-visxeur.mjs vérifie qu'elle est juste).
#include "../native/Voice.h"

static std::vector<float> entree, sortie;

// Où écrire la phrase : n échantillons, silence de fin compris (l'écho et la salle s'y éteignent)
extern "C" float* place(int n) { entree.assign((size_t) n, 0.0f); sortie.assign((size_t) n, 0.0f); return entree.data(); }

// La phrase avec la voix numéro kind ; rend l'adresse du résultat, la phrase d'origine reste en place
extern "C" float* changer(int kind, double fs)
{
    const auto& c = vx::characters()[(size_t) kind];
    vx::Voice v;
    v.prepare(fs);
    for (size_t i = 0; i < entree.size(); ++i) {
        if (i % 256 == 0) v.set(kind, c.semis, c.timbre);
        sortie[i] = (float) v.process(entree[i]);
    }
    return sortie.data();
}
