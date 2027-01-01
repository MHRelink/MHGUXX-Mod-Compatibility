"""Map GU tone triples to three existing, reachable GU buff rows.
The R self buff is independent. No audio or event sequences are generated."""
import sqlite3, csv, json
from source import ROOT, task, sys

# Ascending colors except cyan/yellow. Reverse A and X+A for the other
# instrument of each pair. Favor the horn's strongest distinguishing effects.
PALETTES=[
    (9,2,21),(10,6,22),(31,2,25),(33,7,26),
    (38,2,36),(39,8,37),(46,2,58),(47,5,58),
    (13,21,28),(16,22,29),(11,21,23),(14,22,42),
    (12,21,52),(15,22,20),(40,25,30),(41,26,27),
    (32,25,50),(56,26,34),(57,43,45),(57,44,45),
    (60,74,59),(61,64,63),(66,26,65),(68,69,67),(73,71,72)]
EN={
 0:'Self-Improvement',1:'Attack S',2:'Attack L',3:'Defense S',4:'Defense L',5:'Health S',7:'Health L',
 10:'Windproof',11:'Stamina S',12:'Stamina L',13:'Psychoserum',14:'Heal S',16:'Heal L',
 17:'Heal M / Deodorize',18:'Heal S / Antidote',19:'Heal M / Antidote',20:'Recovery S',21:'Recovery L',
 22:'Divine Protection',23:'Cold Res',24:'Heat Res',25:'Earplugs S',26:'Earplugs L',27:'Stun Res',
 28:'Paralysis Res',29:'Tremor Res',30:'Element Up',31:'Fire Res S',32:'Fire Res L',35:'Thunder Res S',
 37:'Ice Res S',41:'Sonic Waves',42:'Extend Melodies',43:'Knockbacks Off',44:'Attack / Defense S',
 45:'Affinity / Heal S',46:'Status Atk Up',47:'Status Immunity',49:'Blight Res',50:'Earplugs / Wind'}

# GU 1.4.0 +2aff84 writes up to two (timer index, minimum grade)
# pairs. A larger song covers a weaker one. The +2858 flags are not
# indexed by the timers, and are updated separately by the hunter tick.
TIMED={
 0:((0,1),),1:((1,1),),2:((1,5),),3:((2,1),),4:((2,5),),
 5:((3,30),),7:((3,50),),10:((4,5),),11:((5,1),),12:((5,5),),
 13:((6,1),),20:((7,1),),21:((7,5),),22:((8,1),),23:((9,1),),
 24:((10,1),),25:((11,1),),26:((11,5),),27:((12,1),),28:((13,1),),
 29:((14,1),),30:((15,1),),31:((16,1),),32:((16,5),),35:((18,1),),
 37:((19,1),),42:((26,1),),43:((21,1),),44:((1,1),(2,1)),
 45:((22,1),),46:((23,1),),47:((27,1),),49:((25,1),),50:((4,3),(11,1))}
INSTANT={14,16,17,18,19,41}

def build(d):
    con=sqlite3.connect((ROOT/'05_reference/MHGU数据图鉴/atlas.sqlite').as_uri()+'?mode=ro',uri=True)
    rows={int(s[0]):s[1:] for s in con.execute('select score_index,effect_id,effect_name,tone0,tone1,tone2,tone3 from player_horn_scores')}
    assert [i for i,row in rows.items() if row[0]==41]==[58]
    instruments=con.execute('select cast(tone_set as int),tone0,tone1,tone2 from player_horn_tone_sets order by 1').fetchall()
    assert len(instruments)==len(PALETTES)*2==50
    levels=con.execute('select weapon_level_key,tone_set,tone0,tone1,tone2,name from player_horn_weapon_tones').fetchall()
    con.close()
    for key,i,*colors,name in levels:
        assert instruments[int(i)]==(int(i),*colors),(key,i,colors)
    assert len({int(row[1]) for row in levels})==len(instruments)
    print('Checked GU tone sets for',len(levels),'weapon levels')
    out=['#pragma once','static const uint8_t tone_table[][6]={']
    selected=set()
    labels={}
    with (d/'scores.csv').open('w',encoding='utf-8-sig',newline='') as f:
        w=csv.writer(f)
        w.writerow(['GU','tone X','tone A','tone XA','X','A','XA','X效果','A效果','XA效果'])
        for i,x,y,z in instruments:
            triple=PALETTES[i//2]
            if i&1:
                assert instruments[i-1][1:]==(x,z,y)
                triple=(triple[0],triple[2],triple[1])
            selected.update(triple)
            labels[i]=tuple(rows[s][1] for s in triple)
            assert len({rows[s][0] for s in triple})==3
            for s in triple:assert set(rows[s][2:])<={x,y,z,0},(i,s,rows[s])
            w.writerow([i,x,y,z,*triple,*(rows[s][1] for s in triple)])
            out.append('{'+','.join(map(str,(x,y,z,*triple)))+'},')
    # Audit GU's full effect list separately from the three button assignments.
    with (d/'horn_levels.csv').open('w',encoding='utf-8-sig',newline='') as f:
        w=csv.writer(f)
        w.writerow(['武器与等级','X','A','X+A','GU 另有的效果（未选入三键）','武器等级 ID','音色组'])
        for key,i,*colors,name in sorted(levels,key=lambda row:tuple(map(int,row[0].split('/')[1:]))):
            choices=labels[int(i)]
            available={title for effect,title,*notes in rows.values()
                       if effect and set(notes)<=set(colors)|{0}}
            assert set(choices)<=available
            w.writerow([name,*choices,'、'.join(sorted(available-set(choices))),key,i])
    out.append('};\nstatic const char *const title_by_song[75][2]={')
    for s in sorted(selected):
        effect,title=rows[s][:2]
        # Keep the exact GU equipment label, including grade and compound effects.
        out.append('[%d]={%s,"%s"},'%(s,json.dumps(title,ensure_ascii=False),EN[effect]))
    out.append('};\nstatic const uint8_t song_clock[75][2][2]={')
    for s in sorted(selected|{0,1}):
        effect=rows[s][0]
        if effect in INSTANT:continue
        parts=TIMED[effect]
        assert 1<=len(parts)<=2 and all(0<=i<29 and grade>0 for i,grade in parts)
        out.append('[%d]={%s},'%(s,','.join('{%d,%d}'%part for part in parts)))
    out.append('};\nstatic const uint8_t attack_rank[75]={')
    for s,(effect,*_) in rows.items():
        if effect in (1,2,44):out.append('[%d]=%d,'%(s,2 if effect==2 else 1))
    out.append('};')
    (d/'songs.h').write_text('\n'.join(out)+'\n',encoding='utf8')
    print('GU',len(instruments),'tone sets,',len(selected),'compatible native scores')
if __name__=='__main__':build(task(sys.argv[1]))
