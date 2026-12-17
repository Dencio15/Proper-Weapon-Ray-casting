#include "../src/lean_math.h"
#include "../src/recoil_math.h"
#include <cassert>
int main(){
 SprayPattern a,b;
 for(int i=0;i<15;++i){a.Fire(1,1);b.Fire(1,1);a.Step(.1f,18);b.Step(.1f,18);assert(a.pitch==b.pitch&&a.yaw==b.yaw);}
 assert(a.pitch>6&&a.yaw!=0);float held=a.pitch;a.Step(.1f,18);assert(a.pitch==held);
 for(int i=0;i<100;++i)a.Step(.02f,18);
 assert(a.pitch<held*.01f);a.Fire(1,1);assert(a.shot==1);
 SprayPattern c;c.Fire(0,0);assert(c.pitch==0&&c.yaw==0);
}
