"""Build four seamless-edged, irregular vapor patches for the Relink scene atlas."""
from math import floor, sqrt
from functools import cache

SIDE=128

def sat(n):
    return min(1.,max(0.,n))

def ease(x):
    x=sat(x)
    return x*x*(3-2*x)

@cache
def value(seed,x,y):
    # A deterministic value lattice, independent of the user's random state.
    n=(seed*911+x*1123+y*1913)&0x7fffffff
    n=(1103515245*n+12345)&0x7fffffff
    n=(n^(n>>11))*48271%2147483647
    return n/1073741824.-1.

def noise(seed,x,y):
    i,j=floor(x),floor(y)
    fx,fy=ease(x-i),ease(y-j)
    a=value(seed,i,j)*(1-fx)+fx*value(seed,i+1,j)
    b=value(seed,i,j+1)*(1-fx)+fx*value(seed,i+1,j+1)
    return (1-fy)*a+fy*b

def patch(seed,x,y):
    # Warp the density field as well as its outline. The outer two pixels
    # are clear to avoid bleeding when the GPU linearly samples adjacent tiles.
    u=x+.17*noise(seed,2*x,2*y)+.065*noise(seed+1,5*x,5*y)
    v=y+.17*noise(seed+2,2*x,2*y)+.065*noise(seed+3,5*x,5*y)
    density=.59
    for i,(freq,w) in enumerate(((2,.30),(4,.22),(8,.14),(16,.075),(32,.04))):
        density+=w*noise(seed+4+i,freq*u,freq*v)
    edge=ease((.96-sqrt(u*u+v*v))/.57)
    rim=ease((.96-max(abs(x),abs(y)))/.18)
    return round(255*edge*rim*ease((density-.06)/.94))

@cache
def atlas():
    def coord(v):
        return (v%SIDE+.5)*2/SIDE-1
    alpha=bytes(patch(33+57*(x//SIDE+2*(y//SIDE)),coord(x),coord(y))
                for y in range(2*SIDE) for x in range(2*SIDE))
    return alpha

def header():
    data=atlas()
    lines=[','.join(map(str,data[i:i+64])) for i in range(0,len(data),64)]
    return (f'enum {{ MIST_SIDE={2*SIDE} }};\n'
            'static const unsigned char vapor[MIST_SIDE*MIST_SIDE]={\n'+',\n'.join(lines)+'\n};\n')
