#pragma once
#include <cmath>
#include <cstdint>

struct CVector {
    float x, y, z;
};

CVector Add(const CVector& a, const CVector& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
CVector Sub(const CVector& a, const CVector& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
CVector Mul(const CVector& a, float s) { return {a.x * s, a.y * s, a.z * s}; }
float Dot(const CVector& a, const CVector& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
float Length(const CVector& a) { return std::sqrt(Dot(a, a)); }

CVector Cross(const CVector& a, const CVector& b) {
    return {a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x};
}
CVector Rotate(const CVector& v, const CVector& axis, float radians) {
    const float c = std::cos(radians), s = std::sin(radians);
    return Add(Add(Mul(v, c), Mul(Cross(axis, v), s)), Mul(axis, Dot(axis, v)*(1.0f-c)));
}
float Clamp(float value, float low, float high) {
    return value < low ? low : (value > high ? high : value);
}
float SmoothLean(float current, float target, float seconds, float dt) {
    return current + (target-current) * (1.0f-std::exp(-Clamp(dt, 0.0f, 0.1f)/seconds));
}
bool UpperBodyBone(int id) {
    return (id >= 3 && id <= 8) || (id >= 21 && id <= 26) || (id >= 31 && id <= 36);
}

struct LeanMatrix {
    CVector right; uint32_t flags;
    CVector forward; uint32_t pad1;
    CVector up; uint32_t pad2;
    CVector pos; uint32_t pad3;
};
struct LeanNode { int id, index, flags; void* frame; };
struct LeanHierarchy {
    int flags, count;
    LeanMatrix* matrices;
    void* unaligned;
    LeanNode* nodes;
};
static_assert(sizeof(LeanMatrix) == 64, "RenderWare matrix layout");
static_assert(sizeof(LeanNode) == 16, "RenderWare node layout");

void ApplyLeanPose(LeanHierarchy& hierarchy, const CVector& axis, float angle) {
    auto* h = &hierarchy;
    int spine = -1;
    for (int i = 0; i < h->count; ++i) if (h->nodes[i].id == 3) { spine = i; break; }
    if (spine < 0) return;
    const CVector pivot = h->matrices[spine].pos;
    for (int i = 0; i < h->count; ++i) {
        if (!UpperBodyBone(h->nodes[i].id)) continue;
        auto& m = h->matrices[i];
        m.right = Rotate(m.right, axis, angle);
        m.forward = Rotate(m.forward, axis, angle);
        m.up = Rotate(m.up, axis, angle);
        m.pos = Add(pivot, Rotate(Sub(m.pos, pivot), axis, angle));
        m.flags &= ~0x20000u;  // no longer an identity matrix
    }
}

bool ShotIsBlocked(bool hit,float impactDistance,float aimDistance,float tolerance) {
    return hit && impactDistance<aimDistance-tolerance;
}
