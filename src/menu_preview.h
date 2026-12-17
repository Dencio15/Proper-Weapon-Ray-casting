#pragma once
#include "preview_math.h"

struct MenuCanvas {
    float scale,ox,oy;
    ImDrawList* draw;
    const CRGBA ink {224,231,234,255},muted {143,161,170,255},accent {228,180,92,255};
    static ImU32 Colour(CRGBA c) {return IM_COL32(c.r,c.g,c.b,c.a);}
    ImVec2 Point(PreviewPoint p) const {return {ox+p.x*scale,oy+p.y*scale};}
    void Rect(float x,float y,float w,float h,CRGBA c) const {draw->AddRectFilled(Point({x,y}),Point({x+w,y+h}),Colour(c));}
    void Line(PreviewPoint a,PreviewPoint b,float width,CRGBA c) const {draw->AddLine(Point(a),Point(b),Colour(c),width*scale);}
    void Dotted(PreviewPoint a,PreviewPoint b,CRGBA c) const {
        for(int i=0;i<18;i+=2) {const float t=i/18.0f,u=(i+1)/18.0f;Line({a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t},{a.x+(b.x-a.x)*u,a.y+(b.y-a.y)*u},1,c);}
    }
    void Circle(PreviewPoint p,float r,float width,CRGBA c) const {draw->AddCircle(Point(p),r*scale,Colour(c),0,width*scale);}
    void Disc(PreviewPoint p,float r,CRGBA c) const {draw->AddCircleFilled(Point(p),r*scale,Colour(c));}
    void Cross(PreviewPoint p,float r,CRGBA c) const {Line({p.x-r,p.y-r},{p.x+r,p.y+r},2.5f,c);Line({p.x-r,p.y+r},{p.x+r,p.y-r},2.5f,c);}
    void Poly(const PreviewPoint* p,int count,CRGBA c) const {
        ImVec2 points[8]; if(count>8)return;for(int i=0;i<count;++i)points[i]=Point(p[i]);
        draw->AddConvexPolyFilled(points,count,Colour(c));
    }
    void Text(float x,float y,const char* text,CRGBA c,float size=0.35f,float maxWidth=0) const {
        float pixels=size*43*scale;
        if(maxWidth>0) {const float width=ImGui::GetFont()->CalcTextSizeA(pixels,FLT_MAX,0,text).x;if(width>maxWidth*scale)pixels*=maxWidth*scale/width;}
        draw->AddText(ImGui::GetFont(),pixels,Point({x,y}),Colour(c),text);
    }
};

const char* kPreviewHelp[][2] = {
    {"Tilt your upper body and weapon while aiming.","Feet and the player's collision capsule stay in place."},
    {"Hold this key to lean left while aiming.","Press Enter to assign a keyboard key or mouse button."},
    {"Hold this key to lean right while aiming.","Press Enter to assign a keyboard key or mouse button."},
    {"How far the body and weapon tilt to either side.","Use Left, Centre and Right to compare poses."},
    {"Moves the aiming camera sideways as you lean.","The camera frame shows the configured offset."},
    {"Tilts the camera horizon during a lean.","Body angle is adjusted separately."},
    {"Controls how quickly you lean and return to centre.","Lower values respond faster; higher values ease in."},
    {"Aim from the weapon toward the crosshair target.","Cover in front of the barrel stops the shot."},
    {"Muzzle starts at the barrel. Origin sits higher.","The sample shows how low cover changes the shot."},
    {"Show an X where cover blocks the weapon.","A clear shot does not need an obstruction marker."},
    {"Hide the crosshair when the blocking X is shown.","The crosshair returns when the shot is clear."},
    {"Sets the marker's size in world metres.","Minimum and maximum pixels also limit its size."},
    {"Keeps a distant marker large enough to see.","The sample is scaled to fit this preview."},
    {"Stops a nearby marker from filling the screen.","The sample is scaled to fit this preview."},
    {"Hide the marker beyond this camera distance.","Adjust the sample distance below the preview."},
    {"Ignore tiny differences between target and impact.","The sample target is 0.5 metres behind cover."},
    {"Controls how quickly the X follows a moving impact.","Press Replay. Higher values follow the impact faster."},
    {"Controls the X fading between blocked and clear.","Use Blocked / Clear to compare the two states."},
    {"Adjust the red channel of the obstruction marker.","The X uses the current colour and opacity."},
    {"Adjust the green channel of the obstruction marker.","The X uses the current colour and opacity."},
    {"Adjust the blue channel of the obstruction marker.","The X uses the current colour and opacity."},
    {"Controls how transparent the marker appears.","The background remains visible through a faint X."},
    {"Show a line from the weapon to each bullet impact.","Press Replay to fire one sample shot."},
    {"Include tracers from other players' weapons.","The lower firing lane represents another player."},
    {"Sets the thickness of each bullet tracer.","The demonstration enlarges the line for comparison."},
    {"How long a tracer remains after a shot.","Press Replay and watch the sample line disappear."},
    {"Controls how transparent bullet tracers appear.","Lifetime and thickness are adjusted separately."},
};
static_assert(sizeof(kPreviewHelp)/sizeof(kPreviewHelp[0])==kMenuCount,"Every setting needs a preview description");

struct MenuPreview {
    ULONGLONG last=0,started=0;
    int row=-1;
    float lean=0,markerX=0,markerY=0,alpha=0;
    int direction=1;
    bool blocked=true;
    float distance=45;
} g_preview;

void DrawShotPreview(const MenuCanvas& c,float t,float dt,int row) {
    const bool marker=row>=9 && row<=21;
    const bool tracer=row>=22;
    const bool moving=row==16;
    const float shift=moving?(t<0.45f?-20.0f:20.0f):0;
    const PreviewPoint camera {569,199},gun {604,295},origin {591,268},target {854,222};
    const float coverX=744+shift,top=g_preview.blocked?247.0f:339.0f;
    c.Line({544,355},{874,355},1,{57,73,82,255});
    c.Rect(coverX,top,36,355-top,{61,76,84,255});
    c.Rect(coverX+5,top-6,36,6,{89,105,112,255});
    c.Line({coverX,top},{coverX+36,top},2,{135,147,153,255});
    c.Text(coverX-2,362,"Cover",c.muted,0.28f);
    c.Rect(555,188,26,17,{85,111,126,255});
    c.Line({581,191},{589,186},2,{85,111,126,255});
    c.Line({589,186},{589,207},2,{85,111,126,255});
    c.Line({589,207},{581,202},2,{85,111,126,255});
    c.Text(540,163,"View",c.muted,0.32f);
    c.Line({561,323},{577,280},12,{93,118,132,255});
    c.Disc({580,253},10,{168,187,191,255});
    c.Line({574,283},{594,297},7,{168,187,191,255});
    c.Line({591,295},gun,6,c.accent);
    c.Text(539,332,"Barrel",c.muted,0.32f);
    c.Text(822,190,"Target",c.muted,0.3f);
    c.Dotted(camera,target,{86,128,149,180});
    PreviewPoint from=g_cfg.alignShots?(g_cfg.fromMuzzle?gun:origin):camera;
    // Marker/tracer pages always demonstrate an obstruction, independent of the aim options.
    if (marker || tracer) from=gun;
    const PreviewPoint hit=g_preview.blocked?PreviewImpact(from,target,coverX,top,355):target;
    bool blocked=std::fabs(hit.x-target.x)>1;
    float distance=45;
    if (row==14) distance=g_preview.distance;
    bool show=blocked && g_cfg.marker && distance<=g_cfg.maxDistance;
    if (row==15 && g_cfg.tolerance>=0.5f) show=false;
    if (!g_preview.blocked) {show=false;blocked=false;}
    if (!tracer) {
        c.Line(from,hit,2,blocked?CRGBA{202,129,101,230}:CRGBA{139,188,163,230});
        if (g_cfg.alignShots && !marker) c.Circle(from,5,1,c.accent);
    } else {
        const float age=t,life=g_cfg.tracerMs/1000.0f;
        if (g_cfg.tracer && age<life) {
            const auto alpha=static_cast<uint8_t>(g_cfg.tracerAlpha*(1-age/life));
            c.Line(gun,hit,Clamp(g_cfg.tracerRadius*120,0.6f,12),{242,206,143,alpha});
            if (g_cfg.tracerOthers) c.Line({575,343},{851,315},Clamp(g_cfg.tracerRadius*120,0.6f,12),{242,206,143,alpha});
        }
        c.Text(550,373,g_cfg.tracerOthers?"Your shot + another player's shot":"Your shot",c.muted,0.28f,310);
        show=false;
    }
    if (marker) {
        if (!g_preview.markerX) {g_preview.markerX=hit.x;g_preview.markerY=hit.y;}
        const float k=1-std::exp(-g_cfg.smoothing*dt);
        g_preview.markerX+=(hit.x-g_preview.markerX)*k;
        g_preview.markerY+=(hit.y-g_preview.markerY)*k;
        g_preview.alpha=Clamp(g_preview.alpha+(show?1.0f:-1.0f)*g_cfg.fade*dt,0,1);
        if (moving) c.Circle(hit,10,1,{137,158,169,150});
        if (g_preview.alpha>0) {
            CRGBA colour=g_cfg.colour;colour.a=static_cast<uint8_t>(colour.a*g_preview.alpha);
            float size=Clamp(g_cfg.size*110,g_cfg.minPx,g_cfg.maxPx)*0.5f;
            if (row==12) size=Clamp(2,g_cfg.minPx,g_cfg.maxPx)*0.5f;
            if (row==13) size=Clamp(180,g_cfg.minPx,g_cfg.maxPx)*0.5f;
            c.Cross({g_preview.markerX,g_preview.markerY},size,colour);
        }
        char caption[70];
        if (row==14) snprintf(caption,sizeof caption,"Cover: %.0f m / limit: %.0f m",distance,g_cfg.maxDistance);
        else if (row==15) snprintf(caption,sizeof caption,"Target gap: 0.5 m / tolerance: %.2g m",g_cfg.tolerance);
        else snprintf(caption,sizeof caption,"%s",show?"Weapon blocked":(g_cfg.marker?"Marker hidden / fading":"Marker disabled"));
        c.Text(544,389,caption,c.muted,0.28f,338);
    } else if (!tracer) {
        c.Text(544,389,blocked?"Stopped by cover":"Shot clears cover",blocked?CRGBA{224,160,136,255}:CRGBA{139,188,163,255},0.3f);
    }
    if (!(marker && show && g_cfg.hideCrosshair)) {
        c.Line({target.x-7,target.y},{target.x-2,target.y},1.5f,c.ink);
        c.Line({target.x+2,target.y},{target.x+7,target.y},1.5f,c.ink);
        c.Line({target.x,target.y-7},{target.x,target.y-2},1.5f,c.ink);
        c.Line({target.x,target.y+2},{target.x,target.y+7},1.5f,c.ink);
    }
    c.Circle(target,15,1,{78,102,115,150});
}

void DrawSettingPreview(const MenuCanvas& c) {
    const ULONGLONG now=GetTickCount64();
    if (g_preview.row!=g_menu.row) {const int direction=g_preview.direction;const bool blocked=g_preview.blocked;const float distance=g_preview.distance;g_preview={now,now,g_menu.row,0,0,0,0,direction,blocked,distance};}
    const float dt=Clamp(static_cast<float>(now-g_preview.last)/1000,0,0.1f);
    const float t=static_cast<float>(now-g_preview.started)/1000;
    g_preview.last=now;
    DrawShotPreview(c,t,dt,g_menu.row);
}
