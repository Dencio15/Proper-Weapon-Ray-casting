#pragma once
bool DebugScreenPoint(CVector point,ImVec2& screen) {
    CVector projected;float width,height;
    if(!CalcScreenCoors(point,&projected,&width,&height,false,true))return false;
    if(!std::isfinite(projected.x) || !std::isfinite(projected.y))return false;
    screen={projected.x,projected.y};return true;
}
void DebugWorldLine(ImDrawList* draw,CVector from,CVector to,ImU32 colour,float thickness=2) {
    const auto delta=Sub(to,from);const float length=Length(delta);
    if(length>50)to=Add(from,Mul(delta,50/length));
    ImVec2 a,b;if(DebugScreenPoint(from,a) && DebugScreenPoint(to,b))draw->AddLine(a,b,colour,thickness);
}
void DrawObstructionDebug() {
    if(!g_cfg.debug || g_menu.open)return;
    auto* draw=ImGui::GetForegroundDrawList();
    const auto& shot=g_debugShot;
    const ImU32 red=IM_COL32(255,87,76,255),green=IM_COL32(94,225,151,255),yellow=IM_COL32(255,204,84,235),blue=IM_COL32(88,182,255,170);
    char text[256];
    snprintf(text,sizeof text,"Aim debug | %s | mode %d\n%s",g_cfg.fromMuzzle?"Muzzle":"Origin (above barrel)",CameraMode(),shot.reason);
    const ImVec2 pos{24,75},end{490,184};
    draw->AddRectFilled(pos,end,IM_COL32(12,18,23,220),5);
    draw->AddText({pos.x+12,pos.y+9},g_debugValid?(shot.blocked?red:green):yellow,text);
    if(!g_debugValid)return;
    const auto colour=shot.blocked?red:green;
    DebugWorldLine(draw,shot.start,shot.impact,colour,2.5f);
    DebugWorldLine(draw,shot.camera,shot.aimPoint,blue,1);
    if(Length(Sub(shot.start,shot.muzzle))>0.02f)DebugWorldLine(draw,shot.muzzle,shot.barrelImpact,yellow,1.5f);
    ImVec2 point;
    if(DebugScreenPoint(shot.start,point))draw->AddCircleFilled(point,4,colour);
    if(DebugScreenPoint(shot.muzzle,point))draw->AddCircle(point,5,yellow,16,1.5f);
    if(shot.hit && DebugScreenPoint(shot.impact,point)) {
        // Preview-only impact dot, not a spawned decal or a fired bullet.
        draw->AddCircleFilled(point,5,IM_COL32(12,10,9,240));draw->AddCircle(point,6,colour,20,1.5f);
        draw->AddText({point.x+10,point.y-10},colour,"predicted impact");
        DebugWorldLine(draw,shot.impact,Add(shot.impact,Mul(shot.normal,0.25f)),blue,1);
    }
    if(shot.barrelBlocked && Length(Sub(shot.start,shot.muzzle))>0.02f && DebugScreenPoint(shot.barrelImpact,point)) {
        draw->AddCircleFilled(point,4,IM_COL32(12,10,9,240));draw->AddCircle(point,6,yellow,20,2);
        draw->AddText({point.x+10,point.y+10},yellow,"barrel blocked");
    }
    const bool passThrough=shot.solidHit && Length(Sub(shot.solidImpact,shot.muzzle))+g_cfg.tolerance<Length(Sub(shot.barrelImpact,shot.muzzle));
    if(passThrough && DebugScreenPoint(shot.solidImpact,point)) {
        draw->AddCircle(point,7,IM_COL32(225,125,255,255),20,2);
        draw->AddText({point.x+10,point.y+10},IM_COL32(225,125,255,255),"bullet-pass-through surface");
    }
    snprintf(text,sizeof text,"Barrel ray: %s | impact %.2f m\nRed/green: selected shot  Yellow: barrel  Blue: aim ray%s",
        shot.barrelBlocked?"BLOCKED":"clear",Length(Sub(shot.impact,shot.start)),passThrough?"\nPurple: collision surface ignored by native bullets":"");
    draw->AddText({pos.x+12,pos.y+56},IM_COL32(218,226,230,255),text);
}
