#include "flight.h"
#include "pilot.h"
#include "energy.h"
#include <math.h>
#include <stdio.h>
#include <assert.h>

static void testEnergy(void) {
    Energy constant=integratePower(7,7,7,.3);
    assert(fabs(constant.trap-2.1)<1e-12 && fabs(constant.simpson-2.1)<1e-12);
    Energy cubic=integratePower(0,1,8,2); // t^3 on [0,2]
    assert(cubic.trap==5 && cubic.simpson==4);
    // v_x = 100 t through a shortened final interval: P(t) = 4 + 4 t^2.
    Flight toy={.count=2,.h=1,.duration=1.5};
    toy.samples[1].vx=100;
    toy.samples[2].vx=150;
    EnergyProfile e=energyProfile(&toy);
    assert(fabs(e.cumulative[2].simpson-10.5)<1e-12);
    assert(fabs(e.cumulative[2].trap-10.6875)<1e-12);
    Energy partial=energyAt(&toy,&e,1.25);
    assert(fabs(partial.simpson-(5+4*pow(1.25,3)/3))<1e-12);
    assert(energyAt(&toy,&e,-1).trap==0 && energyAt(&toy,&e,2).simpson==10.5);

    const double h[]={1,.5,.25,.125,.05};
    for(int planet=0;planet<=1;planet++) for(int m=0;m<2;m++)
    for(int lift=planet?130:100;lift<=180;lift+=5) for(int k=0;k<5;k++){
        Flight f=simulate(m,h[k],lift,planet);
        EnergyProfile p=energyProfile(&f);
        Energy total=p.cumulative[f.count];
        assert(total.trap<CAPACITY_KJ && total.simpson<CAPACITY_KJ);
        for(int i=1;i<=f.count;i++) {
            double t=i==f.count?f.duration:i*f.h;
            Energy at=energyAt(&f,&p,t);
            assert(at.trap>p.cumulative[i-1].trap && at.simpson>p.cumulative[i-1].simpson);
            assert(fabs(at.trap-p.cumulative[i].trap)<1e-9);
            assert(fabs(at.simpson-p.cumulative[i].simpson)<1e-9);
        }
        if(lift==160 && planet && m==RK4)
            printf("h=%.3f trap=%.8f simpson=%.8f kJ\n",f.h,total.trap,total.simpson);
    }
}

static Pilot runPlanet(Planet planet) {
    Pilot p=planetStart(planet);
    while(!pilotDone(&p)) pilotStep(&p,(Thrust){0});
    return p;
}

static void testPlanetSweep(void) {
    // The zero-strength limit has an analytic solution even with vertical drag.
    Pilot freeFlight=runPlanet((Planet){840,165,0});
    assert(fabs(freeFlight.time-DURATION)<1e-9);
    assert(fabs(freeFlight.s.y-referenceY(135,DURATION))<1e-7);

    const int xs[]={420,540,680,790,900};
    const int ys[]={165,180,240,300,380,460};
    int hits=0,arrivals=0,exits=0;
    double worst=0;
    for(int i=0;i<5;i++) for(int j=0;j<6;j++) for(int k=1;k<=8;k++) {
        Planet q={xs[i],ys[j],.25*k};
        Pilot p=runPlanet(q);
        assert(isfinite(p.cruiseKJ) && p.cruiseKJ>0 && p.time<9.01);
        if(p.planetHit) { hits++; continue; }
        if(p.outside) { exits++; continue; }
        arrivals++;
        assert(p.s.x==GATE_X);
        // Compare gate height with a four-times finer RK4 integration.
        State ref=planetStart(q).s;
        int evals=0;
        for(int n=0;n<10*4*PILOT_HZ && ref.x<GATE_X;n++) {
            double dt=1.0/(4*PILOT_HZ);
            ref=gateStep(ref,RK4,&dt,q,&evals,(Thrust){0});
        }
        assert(ref.x==GATE_X && isfinite(ref.y));
        worst=fmax(worst,fabs(ref.y-p.s.y));
    }
    printf("Planet sweep: %d contacts, %d exits, %d at gate, max |dy| %.9g px\n",
           hits,exits,arrivals,worst);
    assert(hits>0 && arrivals>0 && worst<1e-5);
}

static void testPlanet(void) {
    Pilot low=runPlanet((Planet){680,180,.5});
    Pilot high=runPlanet((Planet){680,180,1});
    Pilot shifted=runPlanet((Planet){840,190,1});
    assert(!low.planetHit && low.s.x==GATE_X && classify(low.s.y)==CLEAR);
    assert(fabs(low.s.y-345.437489)<1e-5);
    assert(high.planetHit && high.s.x>high.planet.x+PLANET_RADIUS);
    assert(!shifted.planetHit && shifted.s.x==GATE_X && classify(shifted.s.y)==CLEAR);
    assert(runPlanet(defaultPlanet).planetHit);
    assert(runPlanet((Planet){680,300,1}).planetHit);
    printf("Planet at (680,180): 0.5x y=%.6f energy=%.4f kJ, 1x contact at %.4f s\n",
           low.s.y,low.cruiseKJ,high.time);
    Pilot stopped=high;
    pilotStep(&stopped,(Thrust){0});
    assert(stopped.time==high.time && stopped.cruiseKJ==high.cruiseKJ);
    Pilot classic=pilotStart(VX,135);
    while(!pilotDone(&classic)) pilotStep(&classic,(Thrust){0});
    assert(!classic.planetHit && classic.planet.strength==1 && classic.planet.y==PLANET_Y);
}

static void testPilot(void) {
    Pilot aim=pilotStart(180,160);
    while(!pilotDone(&aim)) pilotStep(&aim,(Thrust){0});
    assert(!aim.outside && classify(aim.s.y)==CLEAR);
    assert(fabs(aim.s.y-399.145669)<.00001);
    assert(fabs(aim.cruiseKJ-81.014)<.01 && aim.reserve==RESERVE_KJ);
    Pilot coast=pilotStart(180,145), steer=coast;
    for(int i=0;i<24;i++) pilotStep(&steer,(Thrust){0,-100});
    while(!pilotDone(&steer)) pilotStep(&steer,(Thrust){0});
    while(!pilotDone(&coast)) pilotStep(&coast,(Thrust){0});
    printf("Thruster coast y=%.4f, W 0.2s y=%.4f reserve=%.2f\n",coast.s.y,steer.s.y,steer.reserve);
    assert(coast.outside || classify(coast.s.y)!=CLEAR);
    assert(!steer.outside && classify(steer.s.y)==CLEAR);
    assert(fabs(steer.reserve-27.6)<1e-8);
    Pilot boost=pilotStart(180,145),brake=boost;
    pilotStep(&boost,(Thrust){155,0});
    pilotStep(&brake,(Thrust){-75,100});
    assert(boost.s.vx>brake.s.vx && brake.s.vy>boost.s.vy);
    boost.reserve=.01;
    pilotStep(&boost,(Thrust){155,0});
    assert(boost.reserve==0);
    Pilot empty=boost;
    pilotStep(&empty,(Thrust){155,-100});
    pilotStep(&boost,(Thrust){0});
    assert(empty.s.vx==boost.s.vx && empty.s.vy==boost.s.vy);
    for(int x=140;x<=240;x+=5) for(int y=110;y<=195;y+=5) {
        Pilot p=pilotStart(x,y);
        while(!pilotDone(&p)) pilotStep(&p,(Thrust){0});
        assert(isfinite(p.cruiseKJ) && p.time<9.01 && (p.outside || p.s.x==GATE_X));
    }
}

int main(void) {
    testPlanetSweep();
    testPlanet();
    testPilot();
    testEnergy();
    assert(START_X+VX*DURATION==GATE_X);
    assert(fabs(referenceY(160,4)-340.5634414177)<1e-8);
    for (int sign=-1;sign<=1;sign+=2) {
        assert(classify(GATE_Y+sign*69)==CLEAR);
        assert(classify(GATE_Y+sign*70)==IMPACT);
        assert(classify(GATE_Y+sign*177)==IMPACT);
        assert(classify(GATE_Y+sign*178)==MISS);
    }
    assert(simulate(EULER,1,160,false).outcome==IMPACT);
    assert(simulate(EULER,.5,160,false).outcome==CLEAR);
    assert(simulate(RK4,1,160,false).outcome==CLEAR);
    assert(simulate(RK4,1,120,false).outcome==IMPACT);
    assert(simulate(RK4,1,100,false).outcome==MISS);
    for (int m=0; m<=1; m++) {
        double previous=1000;
        for (int i=1;i<=8;i*=2) {
            Flight f=simulate(m,1.0/i,160,false);
            printf("%s h=%.3f y=%.7f error=%.9f\n",m?"RK4":"Euler",f.h,stateAt(&f,4).y,f.error);
            assert(f.evals==f.count*(m==RK4?4:1));
            assert(f.error<previous);
            if(i>1) assert(previous/f.error>(m?15:1.9));
            previous=f.error;
            assert(stateAt(&f,0).y==START_Y);
            assert(stateAt(&f,4.1).y==f.samples[f.count].y);
        }
    }
    Flight f=simulate(EULER,1,160,false);
    assert(stateAt(&f,.5).y==345);
    assert(f.samples[1].y==265 && f.samples[1].vy==-76);
    const double steps[]={1,.5,.25,.125,.05};
    for(int m=0;m<=1;m++){
        double previous=1000;
        for(int i=0;i<5;i++){
            Flight p=simulate(m,steps[i],160,true);
            printf("Planet %s h=%.3f t=%.6f y=%.7f error=%.9f\n",
                m?"RK4":"Euler",p.h,p.duration,p.samples[p.count].y,p.error);
            assert(p.error<previous);
            previous=p.error;
            for(int lift=130;lift<=180;lift+=5){
                Flight g=simulate(m,steps[i],lift,true);
                // 40 langkah bagi dua dan satu integrasi ulang di titik potong.
                assert(g.evals==(g.count+41)*(m==RK4?4:1));
                Flight timed=integrateFlight(m,steps[i],lift,true);
                assert(timed.referenceCount==0 && timed.evals==g.evals);
                assert(timed.duration==g.duration && timed.offset==g.offset);
                assert(g.duration<DURATION && g.duration>(g.count-1)*g.h);
                assert(g.duration<=g.count*g.h+1e-9);
                assert(isfinite(g.error) && stateAt(&g,g.duration).x==GATE_X);
                for(int j=1;j<=g.count;j++){
                    assert(g.samples[j].x>g.samples[j-1].x);
                    assert(g.samples[j].vx>0);
                }
                State last=g.samples[g.count-1];
                State mid=stateAt(&g,((g.count-1)*g.h+g.duration)/2);
                assert(fabs(mid.x-(last.x+GATE_X)/2)<1e-8);
            }
        }
    }
    Flight flyby=simulate(RK4,.05,160,true);
    State near=stateAt(&flyby,2);
    assert(near.vx>VX && near.vx>flyby.samples[flyby.count].vx);
    assert(near.y>referenceY(160,2));
    assert(flyby.error<1e-4 && flyby.offset>55 && flyby.offset<65);
    assert(simulate(EULER,1,160,true).outcome==IMPACT);
    assert(simulate(EULER,.5,160,true).outcome==CLEAR);
    assert(simulate(RK4,1,160,true).outcome==CLEAR);
    assert(simulate(RK4,.05,150,true).outcome==IMPACT);
    assert(simulate(RK4,.05,150,false).outcome==CLEAR);
    assert(simulate(RK4,.05,130,true).outcome==MISS);
    puts("OK");
}
