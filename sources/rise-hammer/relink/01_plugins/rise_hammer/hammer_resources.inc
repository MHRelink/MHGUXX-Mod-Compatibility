/* Aligned ARM reads cover each literal including its terminator. GU may
   store slashes either way. The W02 paths here have at most one
   separator in any aligned group of four bytes. */
static inline __attribute__((always_inline)) bool hammer_path(Word p,const char *s,unsigned n){
#pragma GCC unroll 7
    for(unsigned i=0;i<n;i+=4){
        Word normal=0,backslash=0,mask=0;
#pragma GCC unroll 4
        for(unsigned j=0;j<4;j++)if(i+j<n){
            Word ch=(unsigned char)s[i+j];
            normal|=ch<<(8*j);
            backslash|=(ch=='/'?'\\':ch)<<(8*j);
            mask|=255u<<(8*j);
        }
        Word chunk=U(p,8+i)&mask;
        if(chunk!=normal&&chunk!=backslash)return false;
    }
    return true;
}
#define HM_RESOURCE_NAME(p,s) hammer_path(p,s,sizeof(s))
#define HM_ARCHIVE(p,s) ((p)&&U(p,0)==base+0x1792808&&HM_RESOURCE_NAME(p,s))
#define HM_STRIP(p,s) ((p)&&U(p,0)==base+0x1793aa4&&HM_RESOURCE_NAME(p,s))
