#pragma once
// Perfiles ORIGINALES de carácter aproximado. No son mediciones de micrófonos reales: ajústalos de oído.
// shape: 0 condensador, 1 dinámico broadcast, 2 de mano, 3 condensador de válvulas
struct MicModel {
    const char* name; const char* info; unsigned int colour; int shape;
    double hpf, lowHz, lowDb, bodyHz, bodyDb, bodyQ, presHz, presDb, presQ, resHz, resDb, airHz, airDb, lpf;
    double drive, bias, iron, transient, proximity;
    double ringHz1, ringHz2, ringAmt;
};
static const MicModel kModels[] = {
 {"87 WARM","Vocal cálida y completa",    0xffd8dde5,0, 30,160, 1.5, 500, 0.8,0.7, 4500,2.0,0.8, 8500, 1.5,11000, 1.0,19000, 1.3,0.03,0.30, 0.05, 7, 3000, 8000,0.040},
 {"7 RADIO","Cercana, íntima, urbana",    0xffffb347,1, 55,170, 2.0, 400,-1.5,0.9, 3000,2.0,0.8, 5000, 1.5,10000,-1.0,16000, 1.7,0.05,0.40,-0.15,11, 1900, 4600,0.045},
 {"414 CLEAR","Brillo y claridad",        0xff7fd8ff,0, 35,130,-0.5, 350,-1.5,1.0, 5000,2.5,1.0,10000, 2.0,13000, 3.0,21000, 1.0,0.01,0.08, 0.20, 6, 4800,10500,0.025},
 {"800 SILK","Seda y brillo extremo",     0xffc9a6ff,3, 35,200, 1.0, 300,-1.0,0.9, 7000,2.0,0.8,11000, 2.5,12500, 5.0,21000, 1.8,0.15,0.15, 0.10, 7, 5600,11500,0.030},
 {"47 VINTAGE","Cuerpo y calidez clásica",0xffe8c060,3, 28,200, 2.5, 600, 1.0,0.6, 3800,2.0,0.7, 7000, 1.0,11000, 0.5,17000, 2.3,0.22,0.45,-0.08, 9, 2300, 6300,0.055},
 {"58 STAGE","Directo y presente",        0xffff6b6b,2, 80,200,-1.0, 700,-1.0,0.9, 3500,3.5,1.0, 6000, 3.0,10000,-2.5,14500, 1.6,0.04,0.25,-0.22, 9, 3800, 5800,0.055},
 {"NT CLEAN","Transparente y detallado",  0xff6fe3a1,0, 25,120, 0.0, 300,-0.8,1.0, 6000,1.0,1.0,11000, 1.0,13000, 2.0,21000, 0.7,0.00,0.02, 0.15, 6, 5200,11000,0.015},
 {"147 SOFT","Suave y enfocado",          0xff9fb4ff,3, 32,170, 1.0, 350,-1.0,0.8, 3200,2.0,0.9, 7500,-1.0,12000, 1.5,18500, 1.5,0.12,0.20,-0.05, 8, 2700, 7000,0.035}
};
static constexpr int kNumModels = 8;
