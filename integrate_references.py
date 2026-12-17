from pathlib import Path
import shutil,datetime
r=Path(r'E:\Proper-Weapon-Ray-casting-main');b=r/'backups'/('spread-recoil-'+datetime.datetime.now().strftime('%Y%m%d-%H%M%S'));b.mkdir(parents=True)
for n in ['aimfix.cpp','recoil.h','menu_imgui.h']:shutil.copy2(r/'src'/n,b/n)
p=r/'src/aimfix.cpp';s=p.read_text().replace('    bool recoil=true;','    int spreadMode=1, recoilMode=0;\n    float spreadScale=1.0f;\n    bool recoil=true;',1)
a='    g_cfg.recoil=GetPrivateProfileIntA("Recoil","Enabled",1,path)!=0;';s=s.replace(a,a+'''
    g_cfg.spreadMode=static_cast<int>(Clamp(static_cast<float>(GetPrivateProfileIntA("Spread","Mode",1,path)),0,2));
    g_cfg.recoilMode=static_cast<int>(Clamp(static_cast<float>(GetPrivateProfileIntA("Recoil","Mode",0,path)),0,2));
    const float spreadScale=IniFloat(path,"Spread","Scale",1);
    g_cfg.spreadScale=std::isfinite(spreadScale)?Clamp(spreadScale,0,2):1;
''');s=s.replace('void InstallRuntimeHooks() {','#include "spread.h"\n\nvoid InstallRuntimeHooks() {').replace('    InstallRecoilHooks();','    InstallRecoilHooks();\n    InstallSpreadHook();');p.write_text(s)
p=r/'src/recoil.h';s=p.read_text().replace('Clamp(g_recoilPitch.position,0,8)','Clamp(g_recoilPitch.position,g_cfg.recoilMode==2?-8.0f:0.0f,8)');s=s.replace('        const float sideways=', '        float sideways=');s=s.replace('        g_recoilPitch.Kick(kick,g_cfg.recoilRecovery);','''        float vertical=kick;
        if(g_cfg.recoilMode==1)sideways=0;
        if(g_cfg.recoilMode==2 && (g_recoilSeed&0x10000))vertical=-vertical;
        g_recoilPitch.Kick(vertical,g_cfg.recoilRecovery);''');p.write_text(s)
p=r/'src/menu_imgui.h';s=p.read_text();a='            ImGui::Separator();ImGui::Checkbox("Obstruction debug",&g_cfg.debug);';s=s.replace(a,a+'''
            bool spreadChanged=ImGui::Combo("Spread mode",&g_cfg.spreadMode,"Original\\0Distributed\\0Zero spread\\0");
            spreadChanged|=ImGui::SliderFloat("Spread scale",&g_cfg.spreadScale,0,2,"%.2f");
            if(spreadChanged){char v[32];snprintf(v,sizeof v,"%d",g_cfg.spreadMode);WritePrivateProfileStringA("Spread","Mode",v,".\\\\aimfix.ini");snprintf(v,sizeof v,"%.3f",g_cfg.spreadScale);WritePrivateProfileStringA("Spread","Scale",v,".\\\\aimfix.ini");}
''');a='        if(group==4) {';s=s.replace(a,a+'''
            if(ImGui::Combo("Recoil directions",&g_cfg.recoilMode,"Up and sideways\\0Up only\\0All directions\\0")){char v[16];snprintf(v,sizeof v,"%d",g_cfg.recoilMode);WritePrivateProfileStringA("Recoil","Mode",v,".\\\\aimfix.ini");}
''');p.write_text(s)
