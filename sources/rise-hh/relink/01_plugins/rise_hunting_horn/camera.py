"""W12 and wire motion camera keys. Preserve source time and interpolation."""
from source import task,sa
import sys

CHANNELS={'CameraOffset_Trigger':0,'TargetOffset_Trigger':1,'FOV_Trigger':2}
EASING={'Linear':0,'InOutSine':1,'OutSine':2,'OutQuad':3}

def track(node):
    byframe={}
    def visit(p,path=''):
        if p.keys:
            label=(path+p.name).replace('_','')
            for k in p.keys:
                if int(k.frame)!=k.frame:raise ValueError((label,k.frame))
                vals=byframe.setdefault(int(k.frame),{})
                if label in vals:raise ValueError((label,k.frame))
                vals[label]=k.value
        for child in p.children:visit(child,path+p.name+'.')
    for p in node.properties:visit(p)
    return sorted(byframe.items())

class Camera:
    def __init__(self):
        self.keys=[];self.pulses=[]
    def add(self,mid,node):
        kind=node.name.split('PlayerMotionCameraTrack_')[-1]
        if kind not in CHANNELS and kind not in ('CameraVibration','CameraVibration_A'):return
        for tick,values in track(node):
            v=values.__getitem__
            if not v('Enable') or v('IsAimModeOnly') or v('IsNoAimModeOnly'):raise ValueError((mid,tick,kind))
            near=v('CheckGroundCancelLength')*100 if v('IsNearGroundCancel') else 0
            if kind in CHANNELS:
                lane=CHANNELS[kind]
                if lane==2:
                    end=(v('FovAdd'),0,0)
                else:
                    name='TargetOfsAdd.' if lane else 'CameraOfsAdd.'
                    end=[100*v(name+k) for k in 'xyz']
                self.keys.append((mid,tick,lane,EASING[v('CurveType')],v('Time'),near,*end))
            else:
                prefix=('ParamPosition.','ParamRoll.')
                if v('Priority')!='Normal' or near:raise ValueError(kind)
                for p in prefix:
                    if not v(p+'IsUse') or v(p+'StartTime') or v(p+'CurveType')!='Linear':
                        raise ValueError((mid,p))
                control=[(v(p+'EndTime'),v(p+'Frequency')) for p in prefix]
                if control[0]!=control[1]:raise ValueError(control)
                self.pulses.append((mid,tick,*control[0],
                   *(v('ParamPosition.Amplitude.'+n) for n in 'xyz'),v('ParamRoll.RollDegree')))
    def save(self,d):
        self.keys.sort();self.pulses.sort()
        if {m for m,*_ in self.keys}!={152,158,159,162,163,166,170,171,173,366,1062,1063}:
            raise ValueError('Camera motions changed')
        if [(m,t) for m,t,*_ in self.pulses]!=[(103,90),(105,57),(106,55),(144,84),(145,53),(162,107),(168,98),(169,98)]:
            raise ValueError('Camera pulse keys changed')
        sa.table(d/'view_keys.csv','mot frame lane curve span near x y z',self.keys)
        sa.table(d/'view_pulses.csv','mot frame span hz x y z roll',self.pulses)
        def row(data,ints):
            return '{'+','.join([*(str(int(i)) for i in data[:ints]),
                *('%.7ff'%x for x in data[ints:])])+'}'
        with (d/'view_keys.h').open('w',encoding='utf8') as out:
            for sig,rows,ints in [('ViewKey view_keys',self.keys,4),('PulseKey pulse_keys',self.pulses,2)]:
                print('static const struct '+sig+'[]={',file=out)
                for r in rows:print(row(r,ints)+',',file=out)
                print('};',file=out)
        print('W12 lens',len(self.keys),'camera/target/FOV keys,',len(self.pulses),'pulses')

if __name__=='__main__':
    from timeline import scan
    scan(task(sys.argv[1]))
