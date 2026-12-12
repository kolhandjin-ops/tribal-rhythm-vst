#pragma once
#include <vector>

struct SampleDef { const char* name; const char* data; int size; const char* layerData = nullptr; int layerSize = 0; };
struct BankDef   { const char* name; std::vector<SampleDef> samples; int baseNote = 36; };

// Generated table of embedded one-shot samples (see SampleBanks.cpp)
const std::vector<BankDef>& getBanks();
