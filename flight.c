#include "flight.h"
#include <math.h>
#include <assert.h>

// Pixel, detik. Arah positif sumbu y ke bawah.
static const double gravity=60, drag=0.15;

static State slope(State s) {
    return (State){s.v, gravity - drag*s.v};
}

static State advance(State s, State k, double h) {
    return (State){s.y + h*k.y, s.v + h*k.v};
}

static State step(State s, Solver method, double h) {
    State k1 = slope(s);
    if (method == EULER) return advance(s,k1,h);
    State k2 = slope(advance(s,k1,h/2));
    State k3 = slope(advance(s,k2,h/2));
    State k4 = slope(advance(s,k3,h));
    State sum = {k1.y + 2*k2.y + 2*k3.y + k4.y,
                 k1.v + 2*k2.v + 2*k3.v + k4.v};
    return advance(s,sum,h/6);
}

double referenceY(double boost, double t) {
    double terminal = gravity/drag;
    return START_Y + terminal*t + (boost+terminal)*expm1(-drag*t)/drag;
}

Outcome classify(double y) {
    double d = fabs(y-GATE_Y);
    if (d+HALF_HEIGHT < INNER) return CLEAR;
    if (d-HALF_HEIGHT > OUTER) return MISS;
    return IMPACT; // Menyentuh batas cincin juga dihitung tabrakan.
}

Flight simulate(Solver method, double h, double boost) {
    // Semua opsi h membagi waktu tempuh secara bulat.
    assert(h>0);
    int n = (int)lround(DURATION/h);
    assert(n>0 && n<=MAX_STEPS && fabs(n*h-DURATION)<1e-9);
    Flight f = {.h=h, .count=n};
    f.samples[0] = (State){START_Y,-boost};
    for (int i=0; i<n; i++) f.samples[i+1]=step(f.samples[i],method,h);
    double y=f.samples[n].y;
    f.error=fabs(y-referenceY(boost,DURATION));
    f.offset=y-GATE_Y;
    f.outcome=classify(y);
    return f;
}

// Interpolasi hanya untuk menggambar di antara dua langkah solver.
double heightAt(const Flight *f, double t) {
    if (t<=0) return START_Y;
    if (t>=DURATION) return f->samples[f->count].y;
    double u=t/f->h;
    int i=(int)floor(u);
    if (i>=f->count) return f->samples[f->count].y;
    return f->samples[i].y + (u-i)*(f->samples[i+1].y-f->samples[i].y);
}
