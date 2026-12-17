#include <cmath>
#include <cassert>
#include "../src/lean_math.h"
#include "../src/recoil_math.h"
int main() {
    assert(WeaponRecoilDegrees(24)>WeaponRecoilDegrees(22));
    assert(WeaponRecoilDegrees(30)>WeaponRecoilDegrees(31));
    assert(WeaponRecoilDegrees(0)==0 && WeaponRecoilDegrees(34)==0);
    RecoilSpring a,b;a.Kick(1,18);b=a;
    for(int n=0;n<6;++n)a.Step(1.0f/120,18);
    b.Step(0.05f,18);
    assert(std::fabs(a.position-b.position)<0.00001f && a.position>0.9f);
    float previous=a.position;
    for(int n=0;n<500;++n){a.Step(1.0f/120,18);assert(a.position>=0);if(n>2)assert(a.position<=previous);previous=a.position;}
    assert(a.position==0 && a.velocity==0);
    RecoilSpring burst;
    for(int n=0;n<1000;++n){burst.Kick(6,18);burst.Step(1.0f/60,18);assert(std::isfinite(burst.position) && std::fabs(burst.velocity)<=400);}
    for(int n=0;n<600;++n)burst.Step(1.0f/60,18);
    assert(burst.position==0);
    RecoilSpring yaw;yaw.Kick(-0.2f,18);yaw.Step(0.05f,18);assert(yaw.position<0);
}
