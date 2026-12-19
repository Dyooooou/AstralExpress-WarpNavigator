#ifndef PILOT_H
#define PILOT_H
#include "energy.h"

enum { PILOT_HZ=120, RESERVE_KJ=30, CEILING_Y=114, FLOOR_Y=513 };
typedef struct {
    State s;
    Planet planet;
    double time, cruiseKJ, reserve;
    bool outside;
} Pilot;

Pilot pilotStart(double vx, double lift);
void pilotStep(Pilot *p, Thrust command);
bool pilotDone(const Pilot *p);
#endif
