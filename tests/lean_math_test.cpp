#include "../src/lean_math.h"
#include <cassert>

bool Near(float a, float b) { return std::fabs(a-b) < 0.0001f; }
int main() {
    const CVector forward {0,1,0}, up {0,0,1};
    CVector right = Rotate(up, forward, 1.57079632679f);
    assert(Near(right.x,1) && Near(right.y,0) && Near(right.z,0));
    CVector original = Rotate(right, forward, -1.57079632679f);
    assert(Near(original.x,0) && Near(original.z,1));
    assert(Near(Length(Rotate({1,2,3}, forward, 0.3f)), Length({1,2,3})));
    assert(UpperBodyBone(3) && UpperBodyBone(8) && UpperBodyBone(24) && UpperBodyBone(36));
    assert(!UpperBodyBone(0) && !UpperBodyBone(2) && !UpperBodyBone(41) && !UpperBodyBone(54));
    float whole = SmoothLean(0,1,0.15f,0.1f);
    float split = SmoothLean(SmoothLean(0,1,0.15f,0.05f),1,0.15f,0.05f);
    assert(Near(whole,split) && whole > 0 && whole < 1);
    assert(Near(SmoothLean(0,1,0.15f,0),0));
    assert(Near(SmoothLean(0,1,0.15f,10),whole));
    assert(SmoothLean(0.5f,0,0.15f,0.1f) < 0.5f);
    assert(Clamp(-2,0,1)==0 && Clamp(2,0,1)==1 && Clamp(0.5f,0,1)==0.5f);
    // The wrist (and its muzzle offset) follows the same transform; the pelvis/feet stay put.
    LeanMatrix bones[4] {};
    LeanNode nodes[4] {{3,0,0,nullptr},{24,1,0,nullptr},{2,2,0,nullptr},{54,3,0,nullptr}};
    for (auto& b : bones) { b.right={1,0,0}; b.forward=forward; b.up=up; b.flags=0x20003; }
    bones[0].pos={0,0,1}; bones[1].pos={0,1,2}; bones[2].pos={0,0,0.8f}; bones[3].pos={0.2f,0,0};
    LeanHierarchy h {0,4,bones,nullptr,nodes};
    const CVector muzzleOffset {0,0.2f,0.1f};
    const CVector muzzleBefore=Add(bones[1].pos,muzzleOffset);
    ApplyLeanPose(h,forward,0.3f);
    CVector muzzleAfter=Add(bones[1].pos,Add(Mul(bones[1].forward,0.2f),Mul(bones[1].up,0.1f)));
    CVector expected=Add(bones[0].pos,Rotate(Sub(muzzleBefore,bones[0].pos),forward,0.3f));
    assert(Length(Sub(muzzleAfter,expected)) < 0.0001f);
    assert(Near(bones[2].pos.z,0.8f) && Near(bones[3].pos.x,0.2f));
    assert(bones[2].flags==0x20003 && (bones[1].flags & 0x20000)==0);
    ApplyLeanPose(h,forward,-0.3f);
    assert(Near(bones[1].pos.x,0) && Near(bones[1].pos.z,2));
    assert(ShotIsBlocked(true,2,10,0.3f));
    assert(!ShotIsBlocked(false,2,10,0.3f));
    assert(!ShotIsBlocked(true,10,10,0.3f));
    assert(!ShotIsBlocked(true,9.8f,10,0.3f));
}


