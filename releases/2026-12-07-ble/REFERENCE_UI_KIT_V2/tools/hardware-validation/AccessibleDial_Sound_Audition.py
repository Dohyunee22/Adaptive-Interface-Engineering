#!/usr/bin/env python3
"""Create a separate USB-only audio audition build from committed Receiver sources."""
import argparse
import pathlib
import subprocess
import tempfile
import shutil

HOOK = r'''
// USB-only audition; existing production sources are not modified.
struct AuditionItem { const char* name; int kind; int arg; };
static const AuditionItem auditionItems[] = {
 {"up",0,int(Sonic::Cue::Up)}, {"down",0,int(Sonic::Cue::Down)},
 {"enter",0,int(Sonic::Cue::Enter)}, {"option",0,int(Sonic::Cue::Option)},
 {"applied",0,int(Sonic::Cue::Applied)}, {"cancel",0,int(Sonic::Cue::Cancel)},
 {"warning",0,int(Sonic::Cue::Warning)}, {"minimum",1,0}, {"maximum",1,100},
 {"trout",0,int(Sonic::Cue::Trout)}, {"bauhaus",0,int(Sonic::Cue::Secret)},
 {"note0",0,int(Sonic::Cue::Note0)}, {"note1",0,int(Sonic::Cue::Note1)},
 {"note2",0,int(Sonic::Cue::Note2)}, {"note3",0,int(Sonic::Cue::Note3)},
 {"note4",0,int(Sonic::Cue::Note4)}, {"note5",0,int(Sonic::Cue::Note5)},
 {"note6",0,int(Sonic::Cue::Note6)}, {"note7",0,int(Sonic::Cue::Note7)},
 {"scale",2,0}, {"morse0",3,0}, {"morse50",3,50}, {"morse100",3,100},
 {"change",4,0}, {"base_minimum",5,0}, {"base_maximum",5,100},
 {"confirm0",6,0}, {"confirm50",6,50}, {"confirm100",6,100}
};
constexpr int auditionSize=sizeof(auditionItems)/sizeof(auditionItems[0]);
static int auditionNext=-1;
static uint32_t auditionGap=0;
static bool auditionPlaying=false;
static void auditionPlay(int i){
 const auto &a=auditionItems[i]; audio::Pattern p;
 if(a.kind==2){scaleSound();}
 else {
  switch(a.kind){
   case 0:p=Sonic::cue(Sonic::Cue(a.arg));break;
   case 1:p=Sonic::brightness(a.arg==0?1:99,a.arg);break;
   case 3:p=audio::exact(a.arg);break;
   case 4:p=audio::changed();break;
   case 5:p=audio::endpoint(a.arg);break;
   case 6:audio::append(p,261+a.arg*262/100,180);break;
  }
  play(p.notes,p.count);
 }
 Serial.printf("AUDITION PLAY %s\n",a.name);
 auditionPlaying=true;
}
static void auditionStop(){auditionNext=-1;auditionPlaying=false;silence();soundCount=0;}
static bool auditionCommand(const char* s){
 if(strncmp(s,"sound ",6))return false;
 const char* name=s+6;
 if(!strcmp(name,"list")){for(int i=0;i<auditionSize;i++)Serial.println(auditionItems[i].name);return true;}
 if(!strcmp(name,"stop")){auditionStop();Serial.println("AUDITION STOP");return true;}
 if(!buzzerAvailable){Serial.println("AUDITION ERROR buzzer unavailable");return true;}
 if(!strcmp(name,"all")){auditionStop();changeAudio=false;auditionNext=1;auditionPlay(0);return true;}
 for(int i=0;i<auditionSize;i++)if(!strcmp(name,auditionItems[i].name)){
  auditionStop();changeAudio=false;auditionPlay(i);return true;
 }
 Serial.println("AUDITION ERROR unknown sound; use sound list");return true;
}
static void serviceAudition(){
 if(auditionPlaying && !soundCount){auditionPlaying=false;auditionGap=millis();Serial.println("AUDITION END (software)");}
 if(auditionNext>=0 && !auditionPlaying && millis()-auditionGap>=650u){
  if(auditionNext==auditionSize){auditionNext=-1;Serial.println("AUDITION ALL DONE");}
  else auditionPlay(auditionNext++);
 }
}
'''


def replace_once(text, old, new):
    if text.count(old) != 1:
        raise RuntimeError(f'Unexpected source layout: {old!r}; no original files changed')
    return text.replace(old, new, 1)


def patch(receiver):
    main = receiver / 'src/main.cpp'
    ini = receiver / 'platformio.ini'
    s = main.read_text()
    s = replace_once(s, '#include "audio_feedback.h"', '#include "audio_feedback.h"\n#include "sonic_audio.h"')
    s = replace_once(s, 'void handleSerial(char* s){', HOOK+'\nvoid handleSerial(char* s){\n if(auditionCommand(s))return;')
    s = replace_once(s, ' serviceSound();', ' serviceSound();\n serviceAudition();')
    s = replace_once(s, ' networkEnabled=WIFI_SSID[0]!=0;', ' networkEnabled=false; // isolated USB audition')
    s = replace_once(s, 'void loop(){', 'void loop(){')
    config = ini.read_text()
    if '[env:esp32dev_sound_audition]' in config:
        raise RuntimeError('Audition environment already exists')
    config += '\n[env:esp32dev_sound_audition]\nextends = env:esp32dev\nbuild_flags = -D DIAL_ADAPTIVE_UX=1 -D DIAL_STUDIO_UX=1\n'
    main.write_text(s)
    ini.write_text(config)


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--repo', type=pathlib.Path, default=pathlib.Path.home()/'Desktop/GitHub/Accessible-Dial')
    p.add_argument('--port', default='/dev/cu.usbserial-A903YN03')
    p.add_argument('--upload', action='store_true', help='Upload only after successful build')
    p.add_argument('--prepare-only', action='store_true', help='Prepare sources without PlatformIO')
    a=p.parse_args()
    repo=a.repo.resolve()
    rev=subprocess.check_output(['git','-C',str(repo),'rev-parse','HEAD'],text=True).strip()
    dest=pathlib.Path(tempfile.mkdtemp(prefix='AccessibleDial_Audition_',dir=pathlib.Path.home()/'Desktop'))
    print('Committed baseline:',rev,flush=True)
    print('Temporary isolated project:',dest,flush=True)
    # Preserve repository-relative common include paths using the complete committed tree.
    with tempfile.TemporaryDirectory() as scratch:
        archive=pathlib.Path(scratch)/'source.tar'
        subprocess.run(['git','-C',str(repo),'archive','--format=tar','-o',str(archive),rev],check=True)
        subprocess.run(['tar','-xf',str(archive),'-C',str(dest)],check=True)
    receiver=dest/'hardware-handover/firmware/AccessibleDial/Receiver_v5'
    patch(receiver)
    print('Receiver audition path:',receiver,flush=True)
    if a.prepare_only:return
    pio=pathlib.Path.home()/'.platformio/penv/bin/pio'
    exe=str(pio) if pio.is_file() else shutil.which('pio')
    if not exe:raise RuntimeError('PlatformIO executable not found')
    cmd=[exe,'run','-d',str(receiver),'-e','esp32dev_sound_audition']
    subprocess.run(cmd,check=True)
    if a.upload:
        print('Only use the Kepler board on USB, with external modules, motor, driver and external power disconnected.',flush=True)
        if input('Confirm correct board/port and permission to overwrite its firmware [YES]: ').strip()!='YES':
            print('Upload canceled.');return
        subprocess.run(cmd+['-t','upload','--upload-port',a.port],check=True)
        print('Upload completed. Open serial monitor and send: sound list / sound all / sound stop',flush=True)
    else:print('Build only: board unchanged. Use --upload to build and explicitly authorize upload.')

if __name__=='__main__':main()
