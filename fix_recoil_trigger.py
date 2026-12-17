from pathlib import Path
import shutil,datetime
r=Path(r'E:\Proper-Weapon-Ray-casting-main');b=r/'backups'/('recoil-trigger-'+datetime.datetime.now().strftime('%Y%m%d-%H%M%S'));b.mkdir(parents=True)
for n in ['aimfix.cpp','recoil.h']:shutil.copy2(r/'src'/n,b/n)
p=r/'src/recoil.h';s=p.read_text();start=s.index('template<int Axis> int __cdecl RecoilRandom');end=s.index('const void* const g_recoilHorizontal',start);block=s[start:end];body=block[block.index('        const int slot'):block.index('    return 64;')];body=body[:body.rfind('    }')]
s=s[:start]+'''void NotifyAimedShot(uint8_t* shooter) {
    if(!RecoilAllowed(shooter))return;
'''+body+'''
    static unsigned shots=0;
    if(shots++<5)Log("recoil: normal aimed shot queued (weapon %d)",g_recoilWeapon);
}
template<int Axis> int __cdecl RecoilRandom(uint8_t* shooter) {
    const int original=g_recoilRandom[Axis]();
    if(!RecoilAllowed(shooter))return original;
    if constexpr(Axis==1)NotifyAimedShot(shooter);
    return 64;
}
'''+s[end:];p.write_text(s)
p=r/'src/aimfix.cpp';s=p.read_text();s=s.replace('bool UltimateFirstPerson();','bool UltimateFirstPerson();\nvoid NotifyAimedShot(uint8_t* shooter);',1);needle='    g_chainedCamTarget(camera, range, source, camSource, target);';assert s.count(needle)==1;s=s.replace(needle,needle+'\n    if(camSource && target)NotifyAimedShot(g_shooter);',1);p.write_text(s)
