// La page « Tube » : une phrase devient une chanson, dans le navigateur (native/Tube.h).
// Refaire tube.wasm après un changement de Tube.h ou Voice.h :
//   em++ tube.cpp -o tube.wasm -std=c++17 -O3 -flto -fno-exceptions -fno-rtti --no-entry -sALLOW_MEMORY_GROWTH -sEXPORTED_FUNCTIONS=_place,_chanter,_gauche,_droite,_notes,_suiteNotes,_drop,_fin,_battement
// puis remettre son empreinte dans tube.js (VX_TUBE_WASM ; test-visxeur.mjs vérifie qu'elle est juste).
#include "../native/Tube.h"

static std::vector<float> phrase;
static vx::tube::Song tube;
static std::vector<double> suite;

// Où écrire la phrase : n échantillons
extern "C" float* place(int n) { phrase.assign((size_t) n, 0.0f); return phrase.data(); }

// La chanson de la phrase : sa longueur en échantillons, 0 quand rien n'est dit
extern "C" int chanter(int style, double fs)
{
    tube = vx::tube::make(phrase.data(), (int) phrase.size(), fs, style);
    suite.clear();
    for (const auto& n : tube.notes) { suite.push_back(n.at); suite.push_back(n.lasts); suite.push_back(n.pitch); suite.push_back(n.who); }
    return (int) tube.left.size();
}
extern "C" float* gauche() { return tube.left.data(); }
extern "C" float* droite() { return tube.right.data(); }
extern "C" int notes() { return (int) tube.notes.size(); }
extern "C" double* suiteNotes() { return suite.data(); }
extern "C" double drop() { return tube.drop; }
extern "C" double fin() { return tube.last; }
extern "C" double battement() { return tube.beat; }
