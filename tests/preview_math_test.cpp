#include "../src/lean_math.h"
#include "../src/preview_math.h"
#include <cassert>
int main() {
    auto p=PreviewRotate({10,0},{0,0},1.57079632679f);
    assert(std::fabs(p.x)<0.0001f && std::fabs(p.y-10)<0.0001f);
    auto left=PreviewRotate({0,-10},{0,0},-0.3f);
    assert(left.x<0);
    auto blocked=PreviewImpact({604,295},{854,222},744,247,355);
    assert(blocked.x==744 && blocked.y>=247 && blocked.y<=355);
    auto clear=PreviewImpact({569,199},{854,222},744,247,355);
    assert(clear.x==854 && clear.y==222);
    auto raised=PreviewImpact({591,268},{854,222},744,247,355);
    assert(raised.x==854);  // elevated origin clears low cover; muzzle cannot
    assert(PreviewFraction(5,0,10)==0.5f && PreviewFraction(-5,0,10)==0);
    assert(PreviewFraction(5,5,5)==0 && PreviewFraction(50,0,10)==1);
    auto quad=PreviewLineQuad({0,0},{10,0},2);
    int order[]={2,3,1,0};float area=0;
    for (int i=0;i<4;++i) {
        auto a=quad.p[order[i]],b=quad.p[order[(i+1)%4]];
        area+=a.x*b.y-a.y*b.x;
    }
    assert(std::fabs(std::fabs(area)*0.5f-20)<0.0001f);
    auto faceRight=PreviewViewPoint({1,0,1},0.45f,0,1,3);
    assert(faceRight.x>0 && faceRight.z>0);
    auto sideLean=PreviewViewPoint({0,0.3f,1},0.45f,0,1,3);
    assert(sideLean.x<0); // side-on aiming lean remains visible from the three-quarter view
}


