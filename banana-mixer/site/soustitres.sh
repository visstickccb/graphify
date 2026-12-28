#!/bin/sh
# Fabrique soustitres.wasm et soustitres-moteur.js : sh soustitres.sh <dossier de whisper.cpp 1.9.1> (emscripten 4 et cmake dans le PATH)
set -e
ici=$(cd "$(dirname "$0")" && pwd); w=$(cd "$1" && pwd); b=${TMPDIR:-/tmp}/soustitres-build
# EMSCRIPTEN_SYSTEM_PROCESSOR=wasm : sans lui, les calculs écrits pour le navigateur sont laissés de côté et l'écoute dure deux fois plus longtemps
emcmake cmake -S "$w" -B "$b" -DCMAKE_BUILD_TYPE=Release -DEMSCRIPTEN_SYSTEM_PROCESSOR=wasm -DWHISPER_BUILD_EXAMPLES=OFF -DWHISPER_BUILD_TESTS=OFF -DGGML_OPENMP=OFF -DCMAKE_C_FLAGS="-msimd128 -pthread" -DCMAKE_CXX_FLAGS="-msimd128 -pthread"
cmake --build "$b" -j 4 --target ggml
em++ -std=c++17 -O3 -msimd128 -pthread -DWHISPER_VERSION='"1.9.1"' -I"$w/include" -I"$w/ggml/include" -I"$w/src" "$ici/soustitres.cpp" $(find "$b/ggml" -name 'lib*.a') -o "$ici/soustitres-moteur.js" \
  -Wl,--allow-multiple-definition -sPTHREAD_POOL_SIZE='Module["fils"]' -sINITIAL_MEMORY=256MB -sALLOW_MEMORY_GROWTH=1 -sMAXIMUM_MEMORY=1GB -sSTACK_SIZE=1MB -sENVIRONMENT=worker -sMODULARIZE=1 -sEXPORT_NAME=Moteur \
  -sEXPORTED_RUNTIME_METHODS=UTF8ToString,stringToNewUTF8,HEAPU8,HEAPF32 -sFILESYSTEM=0 -Wno-pthreads-mem-growth
mv "$ici/soustitres-moteur.wasm" "$ici/soustitres.wasm"
