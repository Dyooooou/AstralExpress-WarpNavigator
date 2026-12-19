#ifndef ENERGY_H
#define ENERGY_H
#include "flight.h"

enum { CAPACITY_KJ=100 };
typedef struct { double trap, simpson; } Energy;
typedef struct {
    double power[MAX_STEPS+1], midPower[MAX_STEPS+1];
    Energy cumulative[MAX_STEPS+1];
} EnergyProfile;

double powerKW(State s);
Energy integratePower(double start, double mid, double end, double dt);
EnergyProfile energyProfile(const Flight *flight);
Energy energyAt(const Flight *flight, const EnergyProfile *profile, double time);
#endif
