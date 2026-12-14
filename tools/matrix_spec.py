"""Append the v0.14 matrix API after the frozen 0.4.2 parameter table."""
from pathlib import Path
import json
ROOT=Path(__file__).resolve().parents[1]
SOURCES=['Off','LFO','Env','Accent','Key','Random','Cutoff','Env+']
DESTS=['Cutoff','Volume','Pitch','Pulse Width','Resonance','Overdrive','Filter FM','Env Mod','Decay','Accent','Waveform','LFO Rate','LFO Depth','Filter Morph']
def generate():
    path=ROOT/'params.json';data=json.loads(path.read_text());params=data['params']
    assert len(params)==588,'sequence API changed: review append-only matrix offsets'
    first=len(params);defs=[]
    def add(key,name,lo=0,hi=1,default=0,options=None,**kw):
        p=dict(key=key,name=name,min=lo,max=hi,default=default,**kw)
        if options:p['options']=options
        defs.append((key,len(params)));params.append(p)
    add('matrixDest1','Slot 1 Destination',0,13,0,DESTS)
    add('matrixDest2','Slot 2 Destination',0,13,0,DESTS)
    add('matrixAmount2','Slot 2 Amount',-1,1,0,dynamic_display=True)
    for slot in (3,4):
        add(f'matrixSource{slot}',f'Slot {slot} Source',0,7,0,SOURCES)
        add(f'matrixDest{slot}',f'Slot {slot} Destination',0,13,0,DESTS)
        add(f'matrixAmount{slot}',f'Slot {slot} Amount',-1,1,0,dynamic_display=True)
    add('matrixStatus','Matrix Status',0,2,0,['Legacy: LFO only','MODS Off','Active'],live=True)
    add('matrixSource1','Slot 1 Source',0,0,0,display='string',live=True,poll=False)
    add('matrixSource2','Slot 2 Source',0,0,0,display='string',live=True,poll=False)
    add('seqStartMode','Start Mode',0,2,0,['Host Transport','Note Gate/Hold','Note Trigger'])
    add('seqTriggerStatus','Sequencer Start Status',0,4,0,['Sequencer Off','Host Transport','Waiting for Note','Note Gate Running','Note Trigger Running'],live=True)
    add('seqTriggerStop','Stop Note Sequencer',0,1,0,['Off','Stop'],momentary=True,debounce_ms=250)
    for key,name in [('circuitEnabled','Circuit Mods'),('oscModsEnabled','Oscillator Mods'),('filterModsEnabled','Filter Mods'),*[(f'modSlot{i}Enabled',f'Matrix Slot {i}') for i in range(1,5)]]:
        add(key,name,0,1,0,['Off','On'])
    add('lfoPhase014','LFO Start Phase',0,1,0,dynamic_display=True)
    add('lfoSync014','LFO Key Sync',0,1,0,['Off','On'])
    add('lfoContour014','LFO Contour',-1,1,0,dynamic_display=True)
    add('accentSweep014','Accent Sweep',0,1,0,dynamic_display=True)
    add('reverseGate014','Reverse Gate',0,1,0,dynamic_display=True)
    add('drivePreVca','Drive Position',0,1,0,['Post VCA','Pre VCA'])
    add('driveDisperse','Drive Disperse',0,1,0,dynamic_display=True)
    add('driveRoutingStatus','Drive Routing Status',0,3,3,['Post VCA','Pre VCA','Legacy: Post VCA','Drive Off'],live=True)
    add('presetInfoBanner','Preset Info Banner',0,1,1,['Off','On'])
    add('uiPreferenceStatus','UI Preference',0,2,0,['Saved','Saving...','Not saved'],live=True)
    add('patternSlot','Recall Slot',1,16,0,display='int')
    add('patternStoreTarget','Store To Slot',1,16,0,display='int')
    add('patternStore','Store Current Pattern',0,1,0,['Off','Store'],momentary=True,debounce_ms=350)
    add('patternLearn','MIDI Learn',0,1,0,['Off','Learning'])
    add('patternForget','Clear MIDI Assignment',0,1,0,['Off','Clear'],momentary=True,debounce_ms=350)
    add('patternMidiInfo','Learned MIDI Controller',0,0,0,display='string',live=True)
    add('patternBankInfo','Pattern Bank Status',0,0,0,display='string',live=True)
    for i in range(1,17):add(f'patternRecall{i}',f'Recall Pattern {i:02}',0,1,0,['Off','Recall'],momentary=True,debounce_ms=200)
    for i in range(1,17):add(f'patternView{i}',f'Pattern {i:02} Status',0,2,0,['Empty','Stored','Selected'],live=True)
    add('patternSaveStatus','Pattern Storage',0,2,0,['Saved','Saving...','Not saved'],live=True)
    add('patternReload','Recall Selected Slot',0,1,0,['Off','Recall'],momentary=True,debounce_ms=200)
    add('patternLearnNext','Learn Next Button',0,1,0,['Off','Listening'])
    add('patternLearnPrev','Learn Previous Button',0,1,0,['Off','Listening'])
    add('patternMode','Pattern Action',0,2,0,['Recall','Store','Learn Slot'])
    for i in range(1,17):add(f'patternTouch{i}',f'Pattern Slot {i:02}',0,1,0,['Off','Select'],momentary=True,debounce_ms=200)
    add('patternLearningSlot','MIDI Learning Slot',0,16,0,display='int',live=True)
    path.write_text(json.dumps(data,indent=2)+'\n')
    (ROOT/'params.lock').write_text('\n'.join(p['key'] for p in params)+'\n')
    lines=['#pragma once','namespace matrixparam {',f'constexpr int First={first}, Count=9, End={first+12};']
    lines += [f'constexpr int {key}={index};' for key,index in defs]
    lines+=['}'];(ROOT/'src/MatrixParams.h').write_text('\n'.join(lines)+'\n')
    (ROOT/'src/ModSettings.h').write_text('#pragma once\nnamespace pageparam { constexpr int First=603, Count=7, End=610; }\nnamespace extmod { constexpr int First=610, Count=5, End=615; }\n')
    (ROOT/'src/DriveFxParams.h').write_text('#pragma once\nnamespace drivefx { constexpr int First=615, Count=2, PreVca=615, Disperse=616, Status=617, End=618; }\n')
    (ROOT/'src/RunModeParams.h').write_text('#pragma once\nnamespace runparam { constexpr int Mode=600, Status=601, Stop=602; }\n')
