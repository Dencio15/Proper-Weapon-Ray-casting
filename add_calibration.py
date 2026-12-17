from pathlib import Path
import shutil,datetime
r=Path(r'E:\Proper-Weapon-Ray-casting-main');b=r/'backups'/('weapon-calibration-'+datetime.datetime.now().strftime('%Y%m%d-%H%M%S'));b.mkdir(parents=True)
for n in ['aimfix.cpp','menu_imgui.h']:shutil.copy2(r/'src'/n,b/n)
p=r/'src/aimfix.cpp';s=p.read_text();s=s.replace('struct Settings {','struct WeaponCalibration { CVector muzzle {}; };\nWeaponCalibration g_weaponCalibration[47] {};\n\nstruct Settings {',1)
anchor='    g_cfg.alignShots = GetPrivateProfileIntA("Aim", "AlignShots", 1, path) != 0;'
s=s.replace(anchor,anchor+'''
    for (int weapon=22; weapon<=34; ++weapon) {
        char section[32]; snprintf(section,sizeof section,"Weapon%d",weapon);
        float* components[]={&g_weaponCalibration[weapon].muzzle.x,&g_weaponCalibration[weapon].muzzle.y,&g_weaponCalibration[weapon].muzzle.z};
        const char* keys[]={"MuzzleX","MuzzleY","MuzzleZ"};
        for(int axis=0;axis<3;++axis) {
            const float v=IniFloat(path,section,keys[axis],0);
            *components[axis]=std::isfinite(v)?Clamp(v,-0.5f,0.5f):0;
        }
    }
''')
s=s.replace('    muzzle = *reinterpret_cast<const CVector*>(info + kWeaponInfoFireOffset);','''    muzzle = *reinterpret_cast<const CVector*>(info + kWeaponInfoFireOffset);
    // Calibration is local to the player's weapon; remote synced shots retain their origin.
    if (ped == FindPlayerPed(0) && type >= 22 && type <= 34)
        muzzle = Add(muzzle, g_weaponCalibration[type].muzzle);''')
p.write_text(s)
p=r/'src/menu_imgui.h';s=p.read_text();anchor='            ImGui::TextDisabled("Shows shot lines and impact points while aiming.");';s=s.replace(anchor,anchor+'''
            static int calibratedWeapon=24;
            ImGui::Separator();
            ImGui::SliderInt("Weapon ID",&calibratedWeapon,22,34);
            auto& calibration=g_weaponCalibration[calibratedWeapon];
            float values[]={calibration.muzzle.x,calibration.muzzle.y,calibration.muzzle.z};
            bool changed=ImGui::SliderFloat3("Muzzle offset (m)",values,-0.5f,0.5f,"%.3f");
            if(ImGui::Button("Reset muzzle offset")){values[0]=values[1]=values[2]=0;changed=true;}
            if(changed) {
                calibration.muzzle={values[0],values[1],values[2]};
                char section[32],value[32];snprintf(section,sizeof section,"Weapon%d",calibratedWeapon);
                const char* keys[]={"MuzzleX","MuzzleY","MuzzleZ"};
                for(int axis=0;axis<3;++axis) {
                    snprintf(value,sizeof value,"%.4f",values[axis]);
                    if(!WritePrivateProfileStringA(section,keys[axis],value,".\\\\aimfix.ini"))g_menu.saveFailed=true;
                }
            }
            ImGui::TextWrapped("Weapon-local muzzle calibration. Does not move the visible weapon or remove bullet spread. Zero preserves the original muzzle.");
''');p.write_text(s)
print(b)
