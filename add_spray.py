from pathlib import Path
import shutil,datetime
r=Path(r'E:\Proper-Weapon-Ray-casting-main');b=r/'backups'/('spray-pattern-'+datetime.datetime.now().strftime('%Y%m%d-%H%M%S'));b.mkdir(parents=True)
for n in ['aimfix.cpp','recoil.h','recoil_math.h','menu_imgui.h']:shutil.copy2(r/'src'/n,b/n)
p=r/'src/recoil_math.h';s=p.read_text();s+='''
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
        const float step=Clamp(dt,0,0.1f),before=idle;
        idle+=step;
        const float recoveryDt=Clamp(idle-0.30f,0,step);
        if(recoveryDt>0) {
            const float decay=std::exp(-recovery*0.25f*recoveryDt);
            pitch*=decay;yaw*=decay;
        }
    }
};
''';s=s.replace(',before=idle','');p.write_text(s)
p=r/'src/aimfix.cpp';s=p.read_text().replace('    bool recoil=true;','    bool patternRecoil=true;\n    bool recoil=true;',1);s=s.replace('    g_cfg.recoil=GetPrivateProfileIntA', '    g_cfg.patternRecoil=GetPrivateProfileIntA("Recoil","Pattern",1,path)!=0;\n    g_cfg.recoil=GetPrivateProfileIntA',1);p.write_text(s)
p=r/'src/recoil.h';s=p.read_text().replace('RecoilSpring g_recoilPitch,g_recoilYaw;','RecoilSpring g_recoilPitch,g_recoilYaw;\nSprayPattern g_spray;');s=s.replace('    g_recoilPitch={};g_recoilYaw={};g_recoilWeapon=-1;','    g_recoilPitch={};g_recoilYaw={};g_recoilWeapon=-1;g_spray={};');s=s.replace('    g_recoilPitch.Step(dt,g_cfg.recoilRecovery);','    g_spray.Step(dt,g_cfg.recoilRecovery);\n    g_recoilPitch.Step(dt,g_cfg.recoilRecovery);');s=s.replace('const float pitch=Clamp(', 'const float pitch=g_cfg.patternRecoil?g_spray.pitch*0.01745329252f:Clamp(');s=s.replace('const float yaw=Clamp(', 'const float yaw=g_cfg.patternRecoil?g_spray.yaw*0.01745329252f:Clamp(');s=s.replace('        g_recoilSeed^=g_recoilSeed<<13;', '''        if(g_cfg.patternRecoil) {
            g_spray.Fire(kick,g_cfg.recoilSideways*3.0f);
            return;
        }
        g_recoilSeed^=g_recoilSeed<<13;''',1);p.write_text(s)
p=r/'src/menu_imgui.h';s=p.read_text().replace('        if(group==4) {','''        if(group==4) {
            if(ImGui::Checkbox("Repeatable spray pattern",&g_cfg.patternRecoil)) {
                ResetRecoil();
                WritePrivateProfileStringA("Recoil","Pattern",g_cfg.patternRecoil?"1":"0",".\\\\aimfix.ini");
            }
            ImGui::TextWrapped("Pattern climbs then sways. Counter with your mouse. Recovery starts 300 ms after the last shot; direction mode below applies only with patterns off.");
''',1);p.write_text(s)
