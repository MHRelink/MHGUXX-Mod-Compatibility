"""Reject unrelated, unpaired or partial messages when checking live route logs."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from check_route import read_hunts, TAG, LOOP

def session(n=0):
    return [f'[12:03:04.010] {TAG}em174_0{n}: active\r\n']

def msgs(*lines):
    return ['[12:04:05.002] '+TAG+'forest: '+s+'\r\n' for s in lines]

def run():
    events=session(1)
    for src,dst in LOOP:
        events+=msgs(f'request {src} -> {dst}','request accepted',f'arrived {dst}')
    a,=read_hunts(events)
    assert a.cycle() and a.name=='苍眠鸟' and a.arrivals==LOOP and a.sent==a.accepted==3
    assert not read_hunts(events[1:])
    a,b=read_hunts(events[:7]+session(2)+events[7:])
    assert a.arrivals==LOOP[:2] and b.arrivals==LOOP[2:] and not a.cycle() and not b.cycle()
    a,=read_hunts(session()+msgs('request 7 -> 4','request accepted','still in original area, resume hunt'))
    assert not a.arrivals and a.timed_out==a.accepted==1
    a,=read_hunts(session()+msgs('request 7 -> 4','request accepted','still in original area, resume hunt','arrived 4'))
    assert a.arrivals==[(7,4)] and a.timed_out==1
    a,=read_hunts(session()+msgs('request 7 -> 4','arrived 4','arrived 4'))
    assert a.arrivals==[(7,4)] and a.accepted==0 and a.invalid==1
    for failure in ['no acknowledgement, resume hunt','host declined, resume hunt','arrived 5']:
        a,=read_hunts(session()+msgs('request 7 -> 4',failure,'arrived 4'))
        assert not a.arrivals and a.invalid
    a,b=read_hunts(session()+msgs('request 7 -> 4')+session(2)+msgs('arrived 4'))
    assert not a.arrivals and not b.arrivals
    for line in ['[rm:other] forest: arrived 4','[exit] code 0 (closed normally)','register_content hypnoc-forest: registered (rc=0)']:
        lines=session()+msgs('request 7 -> 4','request accepted')+[line]
        if not line.startswith('[rm:other]'):lines+=msgs('arrived 4')
        a,=read_hunts(lines)
        assert not a.arrivals
    print('PASS: log reader distinguishes accepted, declined, late, missing, unrelated and confirmed routes')

if __name__=='__main__':run()
