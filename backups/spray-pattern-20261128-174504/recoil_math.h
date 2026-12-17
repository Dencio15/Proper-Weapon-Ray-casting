#pragma once
struct RecoilSpring {
    float position=0,velocity=0;
    void Step(float dt,float speed) {
        if(!std::isfinite(dt) || dt<=0)return;
        dt=Clamp(dt,0,0.1f);
        const float c=velocity+speed*position,e=std::exp(-speed*dt);
        velocity=(velocity-speed*c*dt)*e;
        position=(position+c*dt)*e;
        if(std::fabs(position)<0.00001f && std::fabs(velocity)<0.00001f){position=0;velocity=0;}
    }
    void Kick(float degrees,float speed) {
        velocity=Clamp(velocity+degrees*speed*2.71828183f,-400,400);
    }
};
float WeaponRecoilDegrees(int type) {
    switch(type) {
    case 22:return 0.8f; case 23:return 0.65f; case 24:return 1.8f;
    case 25:return 2.3f; case 26:return 1.7f; case 27:return 1.4f;
    case 28:return 0.35f; case 29:return 0.4f; case 30:return 0.65f;
    case 31:return 0.45f; case 32:return 0.3f;
    case 33:return 1.3f; default:return 0;
    }
}
