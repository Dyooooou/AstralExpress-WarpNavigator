#include "pilot.h"
#include <math.h>

Pilot pilotStart(double vx, double lift) {
    return (Pilot){.s={START_X,START_Y,vx,-lift},.planet=defaultPlanet,.reserve=RESERVE_KJ};
}

Pilot planetStart(Planet planet) {
    Pilot p=pilotStart(VX,135);
    p.planet=planet;
    p.solidPlanet=true;
    return p;
}

// The locomotive is drawn horizontally with its nose at (x,y).
static bool touchesPlanet(State s, Planet planet) {
    const double length=296;
    double dx=fmax(0,fmax(planet.x-s.x,s.x-length-planet.x));
    double dy=fmax(0,fabs(planet.y-s.y)-HALF_HEIGHT);
    return dx*dx+dy*dy<=PLANET_RADIUS*PLANET_RADIUS;
}

bool pilotDone(const Pilot *p) {
    return p->outside || p->planetHit || p->s.x>=GATE_X;
}

// Cruise power and the finite maneuvering battery are separate systems.
void pilotStep(Pilot *p, Thrust command) {
    if(pilotDone(p)) return;
    double dt=1.0/PILOT_HZ;
    double load=.12*hypot(command.ax,command.ay);
    if(load*dt>p->reserve) {
        double ratio=p->reserve/(load*dt);
        command.ax*=ratio;
        command.ay*=ratio;
        load=p->reserve/dt;
    }
    State a=p->s;
    int evals=0;
    State b=gateStep(a,RK4,&dt,p->planet,&evals,command);
    State mid={.vx=(a.vx+b.vx)/2,.vy=(a.vy+b.vy)/2};
    p->cruiseKJ+=integratePower(powerKW(a),powerKW(mid),powerKW(b),dt).simpson;
    p->reserve=fmax(0,p->reserve-load*dt);
    if(p->reserve<1e-9) p->reserve=0;
    p->s=b;
    p->planetHit=p->solidPlanet && touchesPlanet(b,p->planet);
    p->time+=dt;
    p->outside=b.y<CEILING_Y || b.y>FLOOR_Y || b.x<START_X-1 || p->time>=9;
}
