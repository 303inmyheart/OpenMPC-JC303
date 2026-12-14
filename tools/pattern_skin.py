#!/usr/bin/env python3
"""Touch-only user pattern slots; rotary mappings come from navigation.py."""
import json,os,sys
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(Path(os.environ.get('MPC_VST',ROOT.parent/'mpc-vst-plugins'))/'tools'))
import shadow_skin as s
cfg=json.loads((ROOT/'vst.json').read_text());skin=ROOT/'build/skin'/f"{cfg['vendor']} - VST - {cfg['name']}"/'Plugin Skins'
params=json.loads((ROOT/'params.json').read_text())['params'];ids={p['key']:i for i,p in enumerate(params)}
p=skin/'TUI.json';doc=json.loads(p.read_text());pd=doc['pageData'];definitions=pd['componentDefinitions']['localComponentDefinitions'];defs={d['key']:d['value'] for d in definitions}
main=defs[next(t['componentName'] for t in pd['tabs'] if t['tabName']=='PATTERNS')]['componentsData']
# A momentary native button owns touch input; read-only view images own selection.
Image.new('RGBA',(132,56),(0,0,0,1)).save(skin/'pattern_hit.png')
d=s._local('jc303 pattern slot',[s._action('Mouse Down','Toggle Switch'),s._action('Enter Pressed','Toggle Switch')],[s._button('pattern_hit.png','pattern_hit.png',1,1,132,56)])
d['value']['hideQLinkBounds']=True;definitions.append(d)
for i in range(16):
    x=76+(i%8)*142;y=140+(i//8)*76
    for state,(colour,ink,label) in enumerate([('#344331','#EAF0E2','EMPTY'),('#26381D','#C6F35B','STORED'),('#C6F35B','#152015','LAST LOADED')]):
        im=Image.new('RGB',(264,112),colour);draw=ImageDraw.Draw(im)
        draw.rounded_rectangle((1,1,262,110),radius=10,outline='#849870',width=3)
        for yy,text,size in [(34,f'{i+1:02}',28),(86,label,12)]:
            draw.text((132,yy),text,font=ImageFont.truetype(str(ROOT/'art/DejaVuSans.ttf'),size*2),fill=ink,anchor='mm')
        name=f'pattern_{i+1:02}_{state}.png';im.resize((132,56),Image.Resampling.LANCZOS).save(skin/name)
        image=s._sub('Image',{'version':2,'imageType':'Regular','colour':'0','image':name},s._bounds(x,y,132,56),'Pattern slot artwork')
        if state:image['bounds']['additionalInvalidatingHandles']=[f'IndexedEnabling/{state}/3/Parameter {ids[f"patternView{i+1}"]}']
        main.append(image)
    # Learning is independent of the last loaded slot: show one amber target
    # over its normal state, below the existing transparent touch hit region.
    image=Image.new('RGB',(264,112),'#4A3521');draw=ImageDraw.Draw(image)
    draw.rounded_rectangle((2,2,261,109),radius=10,outline='#F5BE66',width=5)
    for yy,text,size in [(34,f'{i+1:02}',28),(86,'MIDI LEARN',12)]:
        draw.text((132,yy),text,font=ImageFont.truetype(str(ROOT/'art/DejaVuSans.ttf'),size*2),fill='#FFE1A8',anchor='mm')
    filename=f'pattern_{i+1:02}_learning.png';image.resize((132,56),Image.Resampling.LANCZOS).save(skin/filename)
    marker=s._sub('Image',{'version':2,'imageType':'Regular','colour':'0','image':filename},s._bounds(x,y,132,56),f'Learning target {i+1}')
    marker['bounds']['additionalInvalidatingHandles']=[f'IndexedEnabling/{i+1}/17/Parameter {ids["patternLearningSlot"]}']
    main.append(marker)
    main.append(s._placed('jc303 pattern slot',f'Pattern slot {i+1:02}',ids[f'patternTouch{i+1}'],x,y+86,132,56,focus='No'))
# Persistent learning state is shown as a rectangular illuminated button.
# Parent only selects; the child owns the native toggle (avoid double toggling).
for key,label in [('patternLearn','LEARN KNOB'),('patternLearnNext','LEARN NEXT'),('patternLearnPrev','LEARN PREV')]:
    component=next(c for c in main if any(m['value']==f'Parameter {ids[key]}' for m in c.get('handle remapping',{}).get('map',[]) if m['key']=='Data'))
    name='jc303 '+key+' armed button'
    for state,colour,ink in [('off','#344331','#EAF0E2'),('on','#C6F35B','#152015')]:
        im=Image.new('RGB',(420,88),colour);draw=ImageDraw.Draw(im)
        draw.rounded_rectangle((1,1,418,86),radius=10,outline='#849870' if state=='off' else '#F0FFD0',width=3)
        caption=label if state=='off' else 'LISTENING...'
        draw.text((210,44),caption,font=ImageFont.truetype(str(ROOT/'art/DejaVuSans.ttf'),18*2),fill=ink,anchor='mm')
        im.resize((210,44),Image.Resampling.LANCZOS).save(skin/f'{key}_{state}.png')
    definition=s._local(name,[s._action('Mouse Down','Q-Link'),s._action('Enter Pressed','Toggle Switch')],[s._button(f'{key}_on.png',f'{key}_off.png',1,1,210,44)])
    definition['value']['hideQLinkBounds']=True;definitions.append(definition)
    component['componentData']['type']=name;component['bounds']['acceptsHWFocus']='No'

# Draw mode illumination from explicit indexed visibility. The native grouped
# Button still owns input, but its on/off artwork is transparent: this avoids
# hosts showing the same Boolean illumination on every nonzero enum value.
Image.new('RGBA',(300,48),(0,0,0,1)).save(skin/'pattern_mode_hit.png')
for component in list(main):
    if not any(m['key']=='Data' and m['value']==f'Parameter {ids["patternMode"]}' for m in component.get('handle remapping',{}).get('map',[])):continue
    component['bounds']['acceptsHWFocus']='No'
    definition=defs[component['componentData']['type']]
    definition['hideQLinkBounds']=True;definition['actions']=[]
    button=next(part for part in definition['componentsData'] if part['componentData']['type']=='Button')
    data=button['componentData']['data'];mode=data['buttonId'];label=('RECALL','STORE','LEARN SLOT')[mode]
    images=[]
    for active in (False,True):
        image=Image.new('RGB',(600,96),'#C6F35B' if active else '#20291F');draw=ImageDraw.Draw(image)
        draw.rounded_rectangle((1,1,598,94),radius=10,outline='#EDFFCB' if active else '#52604B',width=3)
        draw.ellipse((26,38,46,58),fill='#F4FFD8' if active else '#34402F')
        draw.text((316,48),label,font=ImageFont.truetype(str(ROOT/'art/DejaVuSans.ttf'),38),fill='#152015' if active else '#A6B09D',anchor='mm')
        filename=f'pattern_mode_{mode}_{"on" if active else "off"}.png'
        image.resize((300,48),Image.Resampling.LANCZOS).save(skin/filename)
        x,y,w,h=map(int,component['bounds']['bounds'].split())
        part=s._sub('Image',{'version':2,'imageType':'Regular','colour':'0','image':filename},s._bounds(x,y,w,h),f'Pattern mode {mode} '+('active' if active else 'inactive'))
        if active:part['bounds']['additionalInvalidatingHandles']=[f'IndexedEnabling/{mode}/3/Parameter {ids["patternMode"]}']
        images.append(part)
    data['onImage']=data['offImage']='pattern_mode_hit.png'
    definition['componentsData']=[button]
    position=main.index(component);main[position:position]=images

# Instruction stays outside all native controls and Q-Link bounds.
im=Image.new('RGBA',(1100*2,24*2));draw=ImageDraw.Draw(im)
draw.text((1100,24),'CHOOSE RECALL, STORE OR LEARN SLOT  /  THEN TAP A NUMBER',font=ImageFont.truetype(str(ROOT/'art/DejaVuSans.ttf'),14*2),fill='#344331',anchor='mm')
im.resize((1100,24),Image.Resampling.LANCZOS).save(skin/'pattern_instruction.png')
main.append(s._sub('Image',{'version':2,'imageType':'Regular','colour':'0','image':'pattern_instruction.png'},s._bounds(90,108,1100,24),'Pattern bank instructions'))
p.write_text(json.dumps(doc,indent=2)+'\n')
print('User pattern bank: sixteen touch slots, symmetric Recall/Store/Learn modes, one rotary control, MIDI Learn/Clear; no fixed CC.')
