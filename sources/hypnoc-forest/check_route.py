"""Read an offline Relink console log. No game files are read or modified."""
from dataclasses import dataclass, field
from pathlib import Path
import argparse, re

FORMS={'em174_00':'眠鸟','em174_01':'苍眠鸟','em174_02':'苍白眠鸟'}
LOOP=[(7,4),(4,5),(5,7)]
TAG='[rm:hypnoc-forest] '

@dataclass
class Hunt:
    name:str
    start:int
    sent:int=0
    accepted:int=0
    declined:int=0
    missing:int=0
    timed_out:int=0
    invalid:int=0
    pending:tuple|None=None
    confirmed:bool=False
    arrivals:list=field(default_factory=list)

    def cycle(self):
        return any(self.arrivals[i:i+3]==LOOP for i in range(len(self.arrivals)-2))

def read_hunts(lines):
    sessions=[]
    hunt=None
    for no,line in enumerate(lines,1):
        if 'register_content hypnoc-forest:' in line or '[exit] code' in line:
            hunt=None
            continue
        if TAG not in line:continue
        event=line.partition(TAG)[2].strip()
        if match:=re.fullmatch(r'(em174_0[012]): active',event):
            hunt=Hunt(FORMS[match[1]],no)
            sessions.append(hunt)
            continue
        # A partial file lacking SPAWN cannot be tied to a specific bird.
        if hunt is None or not event.startswith('forest: '):continue
        msg=event[8:]
        if match:=re.fullmatch(r'request (\d+) -> (\d+)',msg):
            step=tuple(map(int,match.groups()))
            hunt.pending=step if step in LOOP else None
            hunt.confirmed=False
            if hunt.pending:hunt.sent+=1
            else:hunt.invalid+=1
        elif msg=='request accepted':
            if hunt.pending and not hunt.confirmed:
                hunt.accepted+=1
                hunt.confirmed=True
            else:hunt.invalid+=1
        elif msg=='host declined, resume hunt':
            hunt.declined+=1
            hunt.pending=None
        elif msg=='no acknowledgement, resume hunt':
            if hunt.pending:hunt.missing+=1
            else:hunt.invalid+=1
            hunt.pending=None
        elif msg=='still in original area, resume hunt':
            # A genuine arrival can still be reported during the cooldown.
            if hunt.pending:hunt.timed_out+=1
            else:hunt.invalid+=1
        elif match:=re.fullmatch(r'arrived (\d+)',msg):
            if hunt.pending and hunt.pending[1]==int(match[1]):
                # Arrival can precede acknowledgement if GU streamed the actor out.
                hunt.arrivals.append(hunt.pending)
            else:hunt.invalid+=1
            hunt.pending=None
    return sessions

def main():
    p=argparse.ArgumentParser(description='只读核对 Relink 日志中同一场狩猎的眠鸟换区记录。')
    p.add_argument('log',type=Path,help='包含 [rm:hypnoc-forest] 的完整日志')
    p.add_argument('--cycle',action='store_true',help='要求同一场完成 7 → 4 → 5 → 7')
    args=p.parse_args()
    try:
        with args.log.open('r',encoding='utf-8-sig',errors='replace') as lines:
            hunts=read_hunts(lines)
    except OSError as exc:p.error(str(exc))
    if not hunts:print('未找到眠鸟出场记录。请使用从接取任务前开始的完整日志。')
    for h in hunts:
        moves='、'.join(f'{a} → {b}' for a,b in h.arrivals) or '无'
        print(f'第 {h.start} 行起 · {h.name}　请求 {h.sent}　受理 {h.accepted}　确认抵达 {moves}')
        print(f'  拒绝 {h.declined}　无回执 {h.missing}　超时 {h.timed_out}　未匹配记录 {h.invalid}')
        if h.cycle():print('  已在本场确认 7 → 4 → 5 → 7。')
    if any(h.cycle() if args.cycle else h.arrivals for h in hunts):return 0
    if hunts:print('没有足够的抵达记录。仅受理请求不能证明实际换区。')
    return 1

if __name__=='__main__':raise SystemExit(main())
