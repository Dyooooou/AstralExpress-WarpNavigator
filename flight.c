#include "flight.h"
#include <math.h>
#include <assert.h>

// Pixel, detik. Arah positif sumbu y ke bawah.
static const double gravity=60, drag=0.15, mu=900000, softening=35;

const Planet defaultPlanet={PLANET_X,PLANET_Y,1};

static State slope(State s, Planet planet, int *evals, Thrust thrust) {
    (*evals)++;
    double dx=planet.x-s.x, dy=planet.y-s.y;
    double r2=dx*dx+dy*dy+softening*softening;
    double factor=planet.strength*mu/(r2*sqrt(r2));
    return (State){s.vx,s.vy,dx*factor+thrust.ax,gravity-drag*s.vy+dy*factor+thrust.ay};
}

static State advance(State s, State k, double h) {
    return (State){s.x+h*k.x, s.y+h*k.y, s.vx+h*k.vx, s.vy+h*k.vy};
}

static State step(State s, Solver method, double h, Planet planet, int *evals, Thrust thrust) {
    State k1=slope(s,planet,evals,thrust);
    if (method==EULER) return advance(s,k1,h);
    State k2=slope(advance(s,k1,h/2),planet,evals,thrust);
    State k3=slope(advance(s,k2,h/2),planet,evals,thrust);
    State k4=slope(advance(s,k3,h),planet,evals,thrust);
    State sum={k1.x+2*k2.x+2*k3.x+k4.x, k1.y+2*k2.y+2*k3.y+k4.y,
               k1.vx+2*k2.vx+2*k3.vx+k4.vx, k1.vy+2*k2.vy+2*k3.vy+k4.vy};
    return advance(s,sum,h/6);
}

// Potong langkah terakhir tepat di bidang portal. Pada rentang kontrol
// misi ini vx selalu positif, jadi hanya ada satu waktu perpotongan.
State gateStep(State s, Solver method, double *dt, Planet planet, int *evals, Thrust thrust) {
    State next=step(s,method,*dt,planet,evals,thrust);
    if (next.x<GATE_X-1e-9) return next;
    if (next.x>GATE_X+1e-9) {
        double lo=0,hi=*dt;
        for (int i=0;i<40;i++) {
            double mid=(lo+hi)/2;
            if (step(s,method,mid,planet,evals,thrust).x<GATE_X) lo=mid;
            else hi=mid;
        }
        *dt=(lo+hi)/2;
        next=step(s,method,*dt,planet,evals,thrust);
    }
    next.x=GATE_X;
    return next;
}

double referenceY(double boost, double t) {
    double terminal = gravity/drag;
    return START_Y + terminal*t + (boost+terminal)*expm1(-drag*t)/drag;
}

// Acuan gravitasi memakai RK4 dengan h=0,0025 s. Simpan satu titik
// per 0,05 s untuk tampilan, serta titik perpotongan terakhir.
static double referencePath(Flight *f, double boost, bool planet) {
    State s=f->samples[0];
    int referenceEvals=0;
    for(int i=0;i<REF_POINTS;i++){
        if(!planet) {
            double t=i*.05;
            s.x=START_X+VX*t;
            s.y=referenceY(boost,t);
        } else if(i>0) {
            for(int j=0;j<20 && s.x<GATE_X;j++){
                double dt=.0025;
                s=gateStep(s,RK4,&dt,defaultPlanet,&referenceEvals,(Thrust){0});
            }
        }
        f->reference[i].x=s.x;
        f->reference[i].y=s.y;
        f->referenceCount=i+1;
        if(s.x>=GATE_X) return s.y;
    }
    assert(0 && "Reference did not reach gate");
    return s.y;
}

Outcome classify(double y) {
    double d = fabs(y-GATE_Y);
    if (d+HALF_HEIGHT < INNER) return CLEAR;
    if (d-HALF_HEIGHT > OUTER) return MISS;
    return IMPACT;
}

Flight integrateFlight(Solver method, double h, double boost, bool planet) {
    assert(h>=.05 && h<=1);
    assert(boost>=(planet?130:100) && boost<=180);
    Flight f={.h=h};
    f.samples[0]=(State){START_X,START_Y,VX,-boost};
    while(f.samples[f.count].x<GATE_X && f.count<MAX_STEPS) {
        double dt=h;
        f.samples[f.count+1]=gateStep(f.samples[f.count],method,&dt,
            planet?defaultPlanet:(Planet){0},&f.evals,(Thrust){0});
        f.duration=f.count*h+dt;
        f.count++;
    }
    assert(f.samples[f.count].x==GATE_X);
    double y=f.samples[f.count].y;
    f.offset=y-GATE_Y;
    f.outcome=classify(y);
    return f;
}

Flight simulate(Solver method, double h, double boost, bool planet) {
    Flight f=integrateFlight(method,h,boost,planet);
    double ref=referencePath(&f,boost,planet);
    f.error=fabs(f.samples[f.count].y-ref);
    return f;
}

// Interpolasi visual mengikuti panjang langkah terakhir yang dipotong.
State stateAt(const Flight *f, double t) {
    if(t<=0) return f->samples[0];
    if(t>=f->duration) return f->samples[f->count];
    int i=(int)floor(t/f->h);
    if(i>=f->count) return f->samples[f->count];
    double dt=i+1==f->count ? f->duration-i*f->h : f->h;
    double u=(t-i*f->h)/dt;
    State a=f->samples[i],b=f->samples[i+1];
    return (State){a.x+u*(b.x-a.x),a.y+u*(b.y-a.y),
                   a.vx+u*(b.vx-a.vx),a.vy+u*(b.vy-a.vy)};
}
