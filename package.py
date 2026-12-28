import json
import os
import subprocess
from pathlib import Path
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

def revision(directory):
    return subprocess.check_output(['git', '-C', directory, 'rev-parse', 'HEAD'], text=True).strip()

commit = revision('.')
version = '0.1.0-' + commit[:8]
buttons = ['P1 '+b for b in 'Up Down Left Right B C A Start Z Y X Mode'.split()]+['Fast Forward']
controller = 'Little Planet'
config = dict(coreName='Little Planet', kind='game', systemId='LittlePlanet',
    systemNames={'LittlePlanet':'Sonic CD (Mega-CD)'}, author='Carlos Ramírez, TempestWay',
    url='https://github.com/TempestWay/chimera-core-littleplanet',version=version,
    runsOn=['windows-x86_64','linux-x86_64'],romFile='rom',deterministic=False,
    memoryLayoutMiB=[384,4,8,4,512],
    video=dict(drawEveryFrame=True,width=1792,height=960,vsyncNumerator=53693175,
               vsyncDenominator=896040,getBgra='GetVideoBgra'),
    audio=dict(samplesPerFrame=4096,channels=2,rate=48000,get='GetAudio'),
    input=dict(name=controller,buttons=buttons,axes=[],
        mnemonics=dict(zip([b.removeprefix('P1 ') for b in buttons],'UDLRBCASZYXMF'))),
    settings=[],firmware=[])
texts={'disc':'Sonic CD','disc.help':'Select the CUE beside its BIN tracks.',
       'intro':'intro.mkv (optional)','intro.help':'Little Planet VP9/Opus opening by @LuanUP. Leave empty for original video.'}
files={'waterbox.config':config,
    'build.json':dict(version=version,source=dict(commit=commit,origin=config['url'],dirty=False),
            guestKit=dict(name='miniBox',commit=revision('kit')),
            upstream=dict(name='Little Planet',pin=revision('upstream'))),
    'file_slots.json':{'slots':[dict(id=k,title=k,min=m,max=1,formats=[ext],help=k+'.help')
                        for k,m,ext in [('disc',1,'cue'),('intro',0,'mkv')]]},
    'languages/en.json':{'texts':texts},
    'default_keybinds.json':{'AllTrollers':{controller:dict(zip(buttons,'Up Down Left Right X C Z Enter D S A Q Tab'.split()))}}}

def setting(name, label, help_text, default, choices=None):
    key = 'setting.' + name
    texts[key] = label
    texts[key + '.about'] = help_text
    entry = dict(name=name, display=key, description=key + '.about', default=default,
                 type='enum' if choices else 'bool')
    if choices:
        assert default in choices
        entry['options'] = list(choices)
        entry['optionLabels'] = {k: key + '.' + k for k in choices}
        for k, title in choices.items():
            texts[entry['optionLabels'][k]] = title
    config['settings'].append(entry)

def select(name,label,values,default=0,help_text=None):
    setting(name,label,help_text or label,str(default),{str(i):v for i,v in enumerate(values)})

select('filter','Filter',['Sharp','Smooth','Scale4x','CRT'])
select('mask','CRT mask',['Grille','Shadow','Slot'])
levels=[str(i*10)+'%' for i in range(11)]
select('scan','Scanlines',levels,7)
select('glow','Glow',levels,4)
setting('curve','Curvature','Curve the CRT image.',True)
select('aspect','Aspect',['4:3','16:9 blur-fill','True16:9'],2)
select('fill','4:3 screens',['Black bars','Blur-fill'],1)
setting('integer','Integer scale','Use whole vertical multiples inside the output frame.',True)
select('sound','Sound',['Accurate','Clean'],1)
select('volume','Volume',levels,10)
setting('fps','Show FPS','Display the emulated frame rate.',False)
select('speed','Fast-forward',[f'{i}x' for i in range(2,9)],2)
select('introMode','Intro',['Remastered','Original'],0,'Remastered requires the separate intro.mkv by @LuanUP.')
select('pad','Controller',['3 button','6 button'])

with ZipFile('build/littleplanet.chimeraCore','w') as archive:
    def add(name, data):
        archive.writestr(ZipInfo(name), data, compress_type=ZIP_DEFLATED)
    for name, data in files.items():
        add(name, json.dumps(data, indent=2))
    add('core.wbx', Path('build/core.wbx').read_bytes())
    add('LICENSES.md', '\n\n'.join(Path(p).read_text() for p in ['upstream/LICENSE','kit/LICENSE','kit/NOTICE','upstream/third_party/ymfm/LICENSE','upstream/third_party/libchdr/LICENSE.txt','upstream/third_party/dr_libs/LICENSE','upstream/third_party/stb/LICENSE','ff/LICENSE.txt']))



