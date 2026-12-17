#pragma once
struct PreviewPoint { float x, y; };
PreviewPoint PreviewRotate(PreviewPoint p, PreviewPoint pivot, float radians) {
    const float c = std::cos(radians), s = std::sin(radians);
    const float x = p.x-pivot.x, y=p.y-pivot.y;
    return {pivot.x+x*c-y*s, pivot.y+x*s+y*c};
}
float PreviewFraction(float value, float min, float max) {
    return max > min ? Clamp((value-min)/(max-min),0.0f,1.0f) : 0.0f;
}
// Returns the first vertical cover crossing for the sample shot, or its target if clear.
PreviewPoint PreviewImpact(PreviewPoint from, PreviewPoint target, float coverX, float top, float bottom) {
    const float dx=target.x-from.x;
    if (std::fabs(dx)<0.001f) return target;
    const float t=(coverX-from.x)/dx;
    const float y=from.y+(target.y-from.y)*t;
    return t>=0 && t<=1 && y>=top && y<=bottom ? PreviewPoint{coverX,y} : target;
}

struct PreviewQuad { PreviewPoint p[4]; };
PreviewQuad PreviewLineQuad(PreviewPoint a,PreviewPoint b,float width) {
    const float dx=b.x-a.x,dy=b.y-a.y,len=std::sqrt(dx*dx+dy*dy);
    const float nx=len>0.01f?-dy/len*width*0.5f:0,ny=len>0.01f?dx/len*width*0.5f:0;
    // GTA's polygon helper places its arguments in vertex order 3, 4, 2, 1.
    return {{{a.x+nx,a.y+ny},{a.x-nx,a.y-ny},{b.x+nx,b.y+ny},{b.x-nx,b.y-ny}}};
}

CVector PreviewViewPoint(CVector point,float yaw,float cameraX,float cameraZ,float distance) {
    return {point.x*std::cos(yaw)-point.y*std::sin(yaw)-cameraX,point.z-cameraZ,
            point.x*std::sin(yaw)+point.y*std::cos(yaw)+distance};
}
