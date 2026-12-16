#ifndef FLIGHT_H
#define FLIGHT_H

enum { START_X=320, START_Y=425, GATE_X=1040, GATE_Y=340, VX=180,
       INNER=103, OUTER=144, HALF_HEIGHT=33, DURATION=4, MAX_STEPS=80 };
typedef enum { EULER, RK4 } Solver;
typedef enum { CLEAR, IMPACT, MISS } Outcome;
typedef struct { double y, v; } State;
typedef struct {
    State samples[MAX_STEPS+1];
    int count;
    double h, error, offset;
    Outcome outcome;
} Flight;

double referenceY(double boost, double t);
Outcome classify(double y);
Flight simulate(Solver method, double h, double boost);
double heightAt(const Flight *flight, double t);
#endif
