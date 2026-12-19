#ifndef FLIGHT_H
#define FLIGHT_H
#include <stdbool.h>

enum { START_X=320, START_Y=425, GATE_X=1040, GATE_Y=340, VX=180,
       INNER=103, OUTER=144, HALF_HEIGHT=33, DURATION=4, MAX_STEPS=100,
       PLANET_X=680, PLANET_Y=435, PLANET_RADIUS=45, REF_POINTS=81 };
typedef enum { EULER, RK4 } Solver;
typedef enum { CLEAR, IMPACT, MISS } Outcome;
typedef struct { double x, y, vx, vy; } State;
typedef struct { double ax, ay; } Thrust;
typedef struct { double x, y, strength; } Planet;
extern const Planet defaultPlanet;
State gateStep(State s, Solver method, double *dt, Planet planet, int *evals, Thrust thrust);
typedef struct {
    State samples[MAX_STEPS+1];
    struct { double x, y; } reference[REF_POINTS];
    int count, referenceCount, evals;
    double h, duration, error, offset;
    Outcome outcome;
} Flight;

double referenceY(double boost, double t);
Outcome classify(double y);
// Integrasi saja untuk pengukuran biaya, tanpa acuan dan galat.
Flight integrateFlight(Solver method, double h, double boost, bool planet);
Flight simulate(Solver method, double h, double boost, bool planet);
State stateAt(const Flight *flight, double t);
#endif
