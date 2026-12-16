#include "flight.h"
#include <math.h>
#include <stdio.h>
#include <assert.h>

int main(void) {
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
