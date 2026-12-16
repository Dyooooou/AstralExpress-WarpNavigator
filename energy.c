#include "energy.h"
#include <math.h>

// Game model: auxiliary load plus speed-dependent propulsion in kW.
static double powerKW(State s) {
    return 4.0 + .0004*(s.vx*s.vx+s.vy*s.vy);
}

// Two equal half-intervals per solver step, even on the clipped gate step.
// Both quadratures use the same three power samples. kW * seconds = kJ.
Energy integratePower(double start, double mid, double end, double dt) {
    return (Energy){dt*(start+2*mid+end)/4, dt*(start+4*mid+end)/6};
}

static Energy accumulate(Energy sum, Energy delta) {
    return (Energy){sum.trap+delta.trap,sum.simpson+delta.simpson};
}

EnergyProfile energyProfile(const Flight *f) {
    EnergyProfile e={0};
    e.power[0]=powerKW(f->samples[0]);
    for(int i=1;i<=f->count;i++) {
        double start=(i-1)*f->h;
        double end=i==f->count?f->duration:i*f->h;
        e.power[i]=powerKW(f->samples[i]);
        // Interpolate velocity before computing power, not the other way around.
        e.midPower[i]=powerKW(stateAt(f,(start+end)/2));
        Energy delta=integratePower(e.power[i-1],e.midPower[i],e.power[i],end-start);
        e.cumulative[i]=accumulate(e.cumulative[i-1],delta);
    }
    return e;
}

// Recompute the partial interval from simulation time, independent of frame rate.
Energy energyAt(const Flight *f, const EnergyProfile *e, double t) {
    if(t<=0) return (Energy){0};
    if(t>=f->duration) return e->cumulative[f->count];
    int i=(int)floor(t/f->h);
    if(i>=f->count) return e->cumulative[f->count];
    double start=i*f->h;
    double mid=powerKW(stateAt(f,(start+t)/2));
    Energy delta=integratePower(e->power[i],mid,powerKW(stateAt(f,t)),t-start);
    return accumulate(e->cumulative[i],delta);
}
