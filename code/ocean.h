#if !defined(OCEAN_H)

#define MAX_WAVE_COUNT 16

struct game_ocean
{
    grid planeGrid;

//    m4 oceanModelMat;
    r32 time;

    //wave init stuff
    r32 amplitudes[MAX_WAVE_COUNT];
    r32 frequencies[MAX_WAVE_COUNT];
    r32 phases[MAX_WAVE_COUNT];
    r32 directions[MAX_WAVE_COUNT];
};


#define OCEAN_H
#endif
