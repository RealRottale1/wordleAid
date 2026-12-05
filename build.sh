#!/bin/sh
# Compiles helper.cpp + words.txt into extension/engine.js (WASM inlined).
set -e
cd "$(dirname "$0")"
em++ -O3 -std=c++17 helper.cpp -o extension/engine.js \
  -sMODULARIZE -sEXPORT_NAME=createEngine \
  -sSINGLE_FILE -sENVIRONMENT=worker -sDYNAMIC_EXECUTION=0 \
  -sALLOW_MEMORY_GROWTH \
  --embed-file words.txt@words.txt \
  -sEXPORTED_FUNCTIONS=_wa_init,_wa_apply,_wa_best,_wa_free \
  -sEXPORTED_RUNTIME_METHODS=cwrap
echo "Built extension/engine.js"
