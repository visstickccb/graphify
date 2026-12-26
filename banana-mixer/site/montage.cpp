// Le montage automatique de VX Optic dans le navigateur : le même cerveau (visxeur-vision/native/Montage.h), sans une ligne de plus.
// Refaire montage.wasm après un changement de Montage.h, Cut.h ou Reel.h :
//   em++ montage.cpp -o montage.wasm -std=c++17 -O3 -flto -fno-exceptions -fno-rtti --no-entry -sALLOW_MEMORY_GROWTH -sEXPORTED_FUNCTIONS=_place,_clip,_planifier,_plan,_temps,_part,_mixer,_mixe
// puis remettre son empreinte dans montage.js (VX_MONTAGE_WASM ; test-visxeur.mjs vérifie qu'elle est juste).
#include "../../visxeur-vision/native/Montage.h"

using namespace vv;
static std::vector<int16_t> son, musique_, fini;                // ce que la page vient d'écrire ; la musique depuis son départ ; la bande-son du film
static std::vector<std::vector<Moment>> moments_;
static std::vector<double> durees, lignes;
static std::vector<Shot> plans;
static std::vector<std::vector<int16_t>> parts;
static Beat rythme;

// Où écrire un son : n échantillons de 48 kHz, gauche et droite l'un après l'autre
extern "C" int16_t* place(int n) { son.assign((size_t) n * 2, 0); return son.data(); }

// Le clip suivant, son son en place ; le premier (0) efface les précédents. Rend l'instant de son moment le plus fort
extern "C" double clip(int numero, double secondes)
{
    if (numero == 0) { moments_.clear(); durees.clear(); }
    moments_.push_back(moments(son, secondes));
    durees.push_back(secondes);
    return moments_.back()[0].at;
}

// 0 : celle de Visxeur, 1 : celle qui est en place, 2 : aucune. Puis le plan : combien il y a de prises
extern "C" int planifier(int quelle, double secondes)
{
    auto trouves = moments_;
    dropTwins(trouves);
    musique_.clear();
    if (quelle == 0) musique_ = ownMusic(secondes + 8);
    if (quelle == 1) musique_ = son;
    rythme = quelle == 1 ? beatOf(musique_) : Beat { quelle == 0 ? kOwnBeat : 0.5, 0 };
    plans = planBestOf(trouves, durees, rythme.length, secondes);
    if (quelle == 1) musique_.erase(musique_.begin(), musique_.begin() + std::min((int64_t) musique_.size(), (int64_t) (dropOf(musique_, rythme, lengthOf(plans)) * kRate) * 2));
    parts.assign(plans.size(), {});
    lignes.clear();
    for (auto& p : plans) for (double x : { (double) p.clip, p.cut.start, p.cut.end, p.cut.speed, p.cut.slowFrom, p.cut.slowTo, p.cut.length() }) lignes.push_back(x);
    return (int) plans.size();
}
extern "C" double* plan() { return lignes.data(); }  // sept nombres par prise
extern "C" double temps() { return rythme.length; }

// Le son de la prise i, celui de son clip étant en place ; puis le tout, avec la musique : combien d'échantillons, et où
extern "C" void part(int i) { parts[(size_t) i] = cutSound(son, plans[(size_t) i].cut); }
extern "C" int mixer() { fini = mixBestOf(parts, musique_); return (int) (fini.size() / 2); }
extern "C" int16_t* mixe() { return fini.data(); }
