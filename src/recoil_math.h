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

// Authored repeatable pattern, not a copy of any game's weapon data.
struct SprayPattern {
    unsigned shot=0;
    float idle=1, pitch=0, yaw=0;
    void Fire(float strength,float horizontal) {
        if(idle>=0.30f)shot=0;
        idle=0;
        static const float side[]={0,0,0,0,0.2f,0.4f,0.65f,0.85f,1,1,0.6f,0.2f,-0.4f,-0.8f,-1,-1,-0.7f,-0.2f,0.4f,0.8f};
        unsigned index=shot<20?shot:8+(shot-20)%12;
        pitch=Clamp(pitch+strength*(shot<6?1.0f:0.55f),0,35);
        yaw=Clamp(yaw+strength*side[index]*horizontal,-15,15);
        ++shot;
    }
    void Step(float dt,float recovery) {
        if(!std::isfinite(dt)||dt<=0)return;
        const float step=Clamp(dt,0,0.1f);
        idle+=step;
        const float recoveryDt=Clamp(idle-0.30f,0,step);
        if(recoveryDt>0) {
            const float decay=std::exp(-recovery*0.25f*recoveryDt);
            pitch*=decay;yaw*=decay;
        }
    }
};
