/* Only the dedicated file is written, and only by an explicit Save.
 * No edits to system, equipment or quest data. The main updater owns I/O. */
typedef struct {
    u32 magic, version;
    float size, flow;
    u32 hidden, disabled;
    float offsets[15][3];
} Settings;
_Static_assert(sizeof(Settings)==204,"original settings layout");
/* Keep the first 204 bytes compatible with v1.0. Older builds ignore the
 * optional trailing value, and their saves default to the reference glow. */
typedef struct {Settings original; float glow;} Saved;
_Static_assert(sizeof(Saved)==208,"extended settings layout");
static const char data_file[]="savedata:/guild_medal_v1.bin";
static const char *notice;
static u32 hidden, request, loads;
static bool adjust;
static bool bounded(float val,float limit){return val>=-limit&&val<=limit;}
static bool valid(const Settings *s){
    if(s->magic!=0x34393147||s->version!=1||s->disabled>1||s->hidden>=32768||
       !(s->size>=.25f&&s->size<=1.f&&s->flow>=0&&s->flow<=1.5f))return false;
    for(int w=0;w<15;w++)for(int i=0;i<3;i++)
        if(!bounded(s->offsets[w][i],80.f))return false;
    return true;
}
static void preferences(bool save){
    if(!forge_fs_mountSaveData()){
        if(save)notice="无法访问配置目录 / Settings unavailable";
        return;
    }
    loads=4;
    Settings s;
    void *file=fopen(data_file,save?"wb":"rb");
    if(save){
        s=(Settings){.magic=0x34393147,.version=1,.size=size,.flow=flow,.hidden=hidden,.disabled=!enabled};
        memcpy(s.offsets,fine,sizeof(fine));
        Saved data={s,glow};
        bool ok=file&&fwrite(&data,1,sizeof(data),file)==sizeof(data);
        if(file&&fclose(file)!=0)ok=false;
        notice=ok?"已保存 / Saved":"保存失败 / Save failed";
        NOTE("settings save %u",ok);
    }else if(file){
        Saved data={.glow=1};
        u32 count=fread(&data,1,sizeof(data),file);
        s=data.original;
        bool ok=(count==sizeof(s)||count==sizeof(data))&&valid(&s)&&data.glow>=.5f&&data.glow<=1.30f;
        fclose(file);
        if(ok){
            size=s.size;flow=s.flow;glow=data.glow;hidden=s.hidden;enabled=!s.disabled;
            memcpy(fine,s.offsets,sizeof(fine));
            NOTE("settings loaded, glow %u%%",(u32)(glow*100+.5f));
        }else notice="忽略无效配置 / Invalid settings ignored";
    }
    forge_fs_unmountSaveData();
}
static void user_interface(void){
    static const char *const names[]={
        "大剑 / Great Sword##gm194","片手剑 / Sword and Shield##gm194","大锤 / Hammer##gm194",
        "长枪 / Lance##gm194","重弩 / Heavy Bowgun##gm194","折弦刃 / Foldstring Blade##gm194","轻弩 / Light Bowgun##gm194",
        "太刀 / Long Sword##gm194","斩斧 / Switch Axe##gm194","铳枪 / Gunlance##gm194","弓 / Bow##gm194",
        "双刀 / Dual Blades##gm194","狩猎笛 / Hunting Horn##gm194","操虫棍 / Insect Glaive##gm194","盾斧 / Charge Blade##gm194"
    };
    igTextUnformatted("公会奖章 · 救世的猎人 / Savior's Guild Crystal",NULL);
    bool edit=igCheckbox("总开关 / Enabled##gm194",&enabled);
    edit|=igSliderFloat("大小 / Size##gm194",&size,.25f,1.0f,"%.2f",0);
    edit|=igSliderFloat("飘动 / Breeze##gm194",&flow,0,1.5f,"%.2f",0);
    edit|=igSliderFloat("柔光 / Glow##gm194",&glow,.50f,1.30f,"%.2f",0);
    if(current<15){
        u32 w=current;
        igSeparator();
        bool show=!(hidden&(1u<<w));
        if(igCheckbox(names[w],&show)){
            if(show)hidden&=~(1u<<w);else hidden|=1u<<w;
            edit=true;
        }
        igCheckbox("微调挂点 / Adjust position##gm194",&adjust);
        if(adjust){
            for(int i=0;i<3;i++){
                const char *label=i==0?"X##gm194":i==1?"Y##gm194":"Z##gm194";
                edit|=igSliderFloat(label,&fine[w][i],-80,80,"%.1f",0);
            }
            if(igButton("还原挂点 / Reset position##gm194",(Vec2){0,0})){
                memset(fine[w],0,12);edit=true;
            }
        }
    }
    if(edit){notice="本次生效 / Session only";loads=4;}
    if(igButton("保存设置 / Save settings##gm194",(Vec2){0,0}))request=1;
    if(notice)igTextUnformatted(notice,NULL);
}
