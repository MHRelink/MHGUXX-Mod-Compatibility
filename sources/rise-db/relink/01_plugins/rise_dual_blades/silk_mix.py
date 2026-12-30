"""Short, conditional gameplay cues. Local Sunbreak SFX only.

These are edits for the GU contact and evasion callbacks. They do not
represent extra WEL events. Never feed in a game recording or a BGM bank.
"""
from pathlib import Path
import io, subprocess, wave
import numpy as np
from scipy import signal
from stage_rise_audio import AUDIO_TOOLS
import source

HZ=48000
# Source starts and lengths are in milliseconds. For each stem use a
# bounded take, tune, filter and fade before balancing the DSP result.
#               bank key, begin, length, offset, cents, HP, LP, level, in, out
CUES={
 'vault':[
  ('wp15', 51,299,  0, 290,2100,16800, .85,  1,110),
  ('bug9', 49,252,  2,-340, 180, 8400, .65,  4, 96),
  ('bug15',116,430, 21, 170,4300,15600, .52,  9,207)],
 'lift':[
  ('bug15', 58,596,  0, 120,3400,16800, .89, 16,216),
  ('bug32',168,455,  3, 350, 475, 6100, .28, 38,117)],
 'bite':[
  ('wp15', 65,200,  0,-270, 354,10000, .79,  1,100),
  ('bug9',  9,210,  0, 510,1750,13900, .49,  3, 76),
  ('bug15',223,343, 37,-150,3100,17850, .41, 16,146)],
 'pluck':[
  ('bug9', 44, 90,  1, 395,4600,14800, .47,  2, 53),
  ('wp15', 93,144,  0, 430,2800,14100, .88,  1, 68)],
 'snap':[
  ('bug9',  0,461,  0,-370,  90,14900, .93,  2,199),
  ('bug32',123,480, 17,-520,  75, 5300, .69, 15,208),
  ('wp15', 73,328, 66,-120,1250,16500, .53,  2,160),
  ('bug15', 74,520,133,-420,3000,14700, .57,  8,240)],
 'hone':[
  ('ef4',176,452,  0, 220, 700,16200, .92,  3,112),
  ('ef8',674,716, 48, 240,4100,17200, .53, 18,323)],
 'bore':[
  ('ef9',118,573,  0,-455, 116,12400, .83,  8,150),
  ('bug32', 62,465,  0,-150,  76, 1600, .63, 12,161),
  ('wp15', 79,186,  0,-360,1530,12200, .71,  1,115),
  ('bug9', 42,141,  4,-205,3240,14900, .55,  3, 73)],
 'part':[
  ('ef9',449,617,  0, 380, 600,14400, .94,  2,229),
  ('wp15', 62,346,  1,-460, 260,12200, .72,  2,113)],
}
# Stable order keeps the original 56 plays and four stop requests intact.
LEVEL={'vault':(-20,-9),'lift':(-27,-13),'bite':(-21,-9),'pluck':(-27,-13),
       'snap':(-21,-9),'hone':(-22,-10),'bore':(-22,-10),'part':(-22,-10)}

def prepare(run,media,notes):
    d=run/'fx_raw'/'silk'
    d.mkdir(exist_ok=True)
    refs={tag:(ev,wem) for _,tag,ev,wem,_ in notes}
    pcm={}
    def read(tag):
        if tag not in pcm:
            _,wem=refs[tag]
            src=d/f'{wem}.wem';dst=d/f'{wem}.wav'
            src.write_bytes(media[wem])
            subprocess.run([AUDIO_TOOLS/'vgmstream-r2168/vgmstream-cli.exe','-i','-D','1','-o',dst,src],
                           check=True,capture_output=True)
            with wave.open(str(dst),'rb')as w:
                if (w.getframerate(),w.getsampwidth(),w.getnchannels())!=(HZ,2,1):raise ValueError(tag)
                pcm[tag]=np.frombuffer(w.readframes(w.getnframes()),'<i2').astype(float)/32768
        return pcm[tag]
    report=[]
    for k,(cue,parts) in enumerate(CUES.items()):
        # Kept outside Wwise's 32-bit space, used as local file names only.
        local=5000000000+k
        if local in media:raise ValueError(cue)
        mix=np.zeros(HZ)
        end=0
        for tag,ms,dur,offset,cents,lo,hi,level,on,off in parts:
            event,wem=refs[tag]
            a=read(tag)[48*ms:48*(ms+dur)]
            if len(a)!=dur*48:raise ValueError((cue,tag,len(a)))
            b=signal.resample_poly(a,1000,round(1000*2**(cents/1200)))
            sos=signal.butter(2,[lo,hi],btype='bandpass',fs=HZ,output='sos')
            b=signal.sosfilt(sos,b)
            u=np.arange(len(b))/48.
            b*=np.sin(.5*np.pi*np.minimum(1,np.minimum(u/on,u[::-1]/off)))**2
            if cue=='bore' and tag in ('ef9','bug32'):
                # Two blade passes per turn. Match the 14-frame ramp
                # in twist() without retriggering a sample at every hit.
                f=u*.06
                turn=(4950*f+1320*np.where(f<14,f*f/28,f-7))/65536
                b*=.72+.28*np.cos(4*np.pi*turn)
            start=offset*48
            end=max(end,start+len(b))
            mix[start:start+len(b)]+=b*(level/max(.0001,np.max(np.abs(b))))
            report.append([cue,local,tag,event,wem,ms,dur,offset,cents,lo,hi,level,on,off])
        y=mix[:end]
        if not np.isfinite(y).all() or max(abs(y))<.1:raise ValueError(cue)
        out=io.BytesIO()
        with wave.open(out,'wb')as w:
            w.setparams((1,2,HZ,len(y),'NONE',''))
            w.writeframes(np.rint(y*(26100/np.max(np.abs(y)))).astype('<i2').tobytes())
        media[local]=out.getvalue()
        yield cue,local
    source.s.table(run/'db_silk_mix.csv','cue local_file source event wem begin_ms length_ms delay_ms cents highpass lowpass weight attack_ms release_ms',report)
