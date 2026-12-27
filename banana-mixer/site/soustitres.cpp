// Le moteur de la page « Sous-titres » : whisper.cpp 1.9.1 (MIT) dans le navigateur. Fabriqué par soustitres.sh.
#include "whisper.cpp"   // le source entier : garder les mêmes fils d'un calcul au suivant demande d'entrer dans son état
#include "ggml-cpu.h"
#include <emscripten.h>
#include <cstdlib>
#include <string>
#include <thread>

static whisper_context* moteur = nullptr;
static std::string rendu;

static void dire(int quoi, const char* texte = nullptr) { MAIN_THREAD_ASYNC_EM_ASM({ Module["dire"]($0, $1 ? UTF8ToString($1) : ""); }, quoi, texte); }   // sans texte : l'avance (elle dépasse 100 sur un clip court) ; avec : fini ; -1 : raté

extern "C" {
EMSCRIPTEN_KEEPALIVE void* place(int octets) { return malloc((size_t) octets); }

// Le modèle « base » entier en mémoire. Les moments de chaque mot viennent de l'attention du modèle (DTW).
EMSCRIPTEN_KEEPALIVE int ouvrir(void* modele, int octets)
{
    whisper_log_set([](ggml_log_level, const char*, void*) {}, nullptr);
    auto c = whisper_context_default_params();
    c.use_gpu = false; c.flash_attn = false; c.dtw_token_timestamps = true; c.dtw_aheads_preset = WHISPER_AHEADS_BASE; c.dtw_mem_size = 64 << 20;
    moteur = whisper_init_from_buffer_with_params_no_state(modele, (size_t) octets, c);
    free(modele);   // recopié : autant de mémoire en moins sur un téléphone
    return moteur != nullptr && (moteur->state = whisper_init_state(moteur)) != nullptr;
}

// 16 kHz mono, dans un fil à part : la page qui appelle doit rester libre pour prêter ses ouvriers.
// Donne "#langue" puis une ligne par mot : "sûreté;début;fin;mot" (sur 100, puis en centièmes de seconde)
EMSCRIPTEN_KEEPALIVE void ecrire(const float* son, int n, const char* langue, const char* souffle, int fils)
{
  std::thread([=]
  {
    static ggml_threadpool* equipe = nullptr;
    if (equipe == nullptr)
    {
        auto e = ggml_threadpool_params_default(fils); equipe = ggml_threadpool_new(&e);
        for (auto* b : moteur->state->backends) if (ggml_backend_is_cpu(b)) ggml_backend_cpu_set_threadpool(b, equipe);
    }
    auto p = whisper_full_default_params(WHISPER_SAMPLING_BEAM_SEARCH);
    p.beam_search.beam_size = p.greedy.best_of = 3; p.temperature_inc = 0.4f; p.n_threads = fils; p.language = langue; p.initial_prompt = souffle; p.carry_initial_prompt = true;
    p.token_timestamps = true; p.no_context = true; p.suppress_nst = true;
    p.print_progress = p.print_realtime = p.print_timestamps = p.print_special = false;
    p.progress_callback = [](whisper_context*, whisper_state*, int pc, void*) { dire(pc); };
    rendu.clear();
    if (whisper_full(moteur, p, son, n) != 0) return dire(-1);
    rendu = std::string("#") + whisper_lang_str(whisper_full_lang_id(moteur)) + "\n";
    // Le moment d'un morceau est celui où il finit de se dire : un mot commence donc quand le morceau d'avant finit, et la ponctuation ne le rallonge pas
    std::string mot; int64_t avant = 0, debut = 0, fin = 0; float sur = 1;
    const auto poser = [&] { if (!mot.empty()) rendu += std::to_string((int) (sur * 100)) + ";" + std::to_string(debut) + ";" + std::to_string(fin) + ";" + mot + "\n"; mot.clear(); };
    for (int s = 0; s < whisper_full_n_segments(moteur); ++s)
        for (int k = 0; k < whisper_full_n_tokens(moteur, s); ++k)
        {
            const auto t = whisper_full_get_token_data(moteur, s, k);
            const std::string bout = whisper_full_get_token_text(moteur, s, k);
            if (t.id >= whisper_token_eot(moteur) || bout.empty()) continue;
            const bool signe = bout.find_first_not_of(" .,!?;:-") == std::string::npos;
            if (bout[0] == ' ' && !signe) { poser(); debut = std::max(avant, t.t_dtw - 30); sur = 1; }
            if (!signe) { fin = t.t_dtw; sur = std::min(sur, t.p); }
            mot += bout; avant = t.t_dtw;
        }
    poser();
    dire(101, rendu.c_str());
  }).detach();
}
}
