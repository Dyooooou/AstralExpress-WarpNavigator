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
    assert(simulate(EULER,1,160).outcome==IMPACT);
    assert(simulate(EULER,.5,160).outcome==CLEAR);
    assert(simulate(RK4,1,160).outcome==CLEAR);
    assert(simulate(RK4,1,120).outcome==IMPACT);
    assert(simulate(RK4,1,100).outcome==MISS);
    for (int m=0; m<=1; m++) {
        double previous=1000;
        for (int i=1;i<=8;i*=2) {
            Flight f=simulate(m,1.0/i,160);
            printf("%s h=%.3f y=%.7f error=%.9f\n",m?"RK4":"Euler",f.h,heightAt(&f,4),f.error);
            assert(f.error<previous);
            if(i>1) assert(previous/f.error>(m?15:1.9));
            previous=f.error;
            assert(heightAt(&f,0)==START_Y);
            assert(heightAt(&f,4.1)==f.samples[f.count].y);
        }
    }
    Flight f=simulate(EULER,1,160);
    assert(heightAt(&f,.5)==345);
    assert(f.samples[1].y==265 && f.samples[1].v==-76);
    puts("OK");
}
