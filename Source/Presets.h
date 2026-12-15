#pragma once

// Presets de fabrica de PARTICULA.
// Pensados para una mezcla que pica entre -6 y -3 dBFS en el master.
// INPUT es "cuanto empujas": subilo hasta llegar al LUFS que buscas.
struct ParticulaPreset
{
    const char* category;
    const char* name;
    float drive;    // dB
    float low;      // dB  (shelf 90 Hz)
    float mid;      // dB  (presencia 2.5 kHz)
    float air;      // dB  (shelf 11 kHz)
    float glue;     // 0..100
    float tight;    // 0..100  control de graves (<120 Hz)
    float sat;      // 0..100
    float width;    // %
    bool  bassMono;
    float ceiling;  // dBFS
};

static const ParticulaPreset particulaPresets[] =
{
    { "Init",      "Neutro",                 0.0f,  0.0f,  0.0f,  0.0f,  0.f,  0.f,  0.f, 100.f, false, -1.0f },

    { "Generos",   "Trap - Fuerte",          9.5f,  2.5f,  0.5f,  2.0f, 35.f, 45.f, 35.f, 115.f, true,  -1.0f },
    { "Generos",   "Drill - Oscuro",        10.0f,  3.0f,  1.0f,  1.5f, 40.f, 55.f, 40.f, 105.f, true,  -1.0f },
    { "Generos",   "Rap / Boom Bap",         7.5f,  1.5f,  1.0f,  1.0f, 45.f, 30.f, 50.f, 100.f, true,  -1.0f },
    { "Generos",   "Reggaeton",              9.5f,  3.0f,  0.5f,  2.0f, 40.f, 50.f, 30.f, 110.f, true,  -1.0f },
    { "Generos",   "Pop - Brillante",        8.0f,  1.0f,  1.0f,  3.0f, 30.f, 25.f, 20.f, 120.f, true,  -1.0f },
    { "Generos",   "R&B - Calido",           6.5f,  2.0f, -0.5f,  1.5f, 30.f, 25.f, 40.f, 110.f, true,  -1.0f },
    { "Generos",   "Rock",                   8.0f,  1.0f,  1.5f,  1.5f, 45.f, 30.f, 45.f, 110.f, true,  -1.0f },

    { "Destino",   "Streaming (-14 LUFS)",   4.0f,  0.5f,  0.0f,  1.0f, 20.f, 15.f, 15.f, 105.f, true,  -1.0f },
    { "Destino",   "Transparente",           3.0f,  0.0f,  0.0f,  0.0f, 15.f,  0.f,  0.f, 100.f, false, -0.5f },
    { "Destino",   "Club / Maximo",         13.0f,  2.5f,  1.0f,  2.0f, 50.f, 50.f, 55.f, 110.f, true,  -0.3f },
};

static constexpr int numParticulaPresets = (int) (sizeof (particulaPresets) / sizeof (particulaPresets[0]));
