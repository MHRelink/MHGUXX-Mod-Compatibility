#pragma once
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef _Bool bool;
#define true 1
#define false 0
#define NULL ((void*)0)
#define PUBLIC __attribute__((visibility("default")))
#define VFP __attribute__((pcs("aapcs-vfp")))
typedef struct { void *target,*detour,*original,*context; void **ctx_cell; bool has_ctx; } Hook;
typedef struct { u16 major,minor,patch; char name[64]; } PluginInitParam;
typedef struct { float x,y; } Vec2;
extern u32 forge_mem_getMainTextAddr(void);
extern u32 forge_mem_getMainRodataAddr(void);
extern Hook forge_hook_create(void*,void*,void**);
extern void forge_log(int,const char*,...);
extern bool forge_fs_mountSaveData(void);
extern void forge_fs_unmountSaveData(void);
extern void igTextUnformatted(const char*,const char*);
extern bool igSliderFloat(const char*,float*,float,float,const char*,int);
extern bool igCheckbox(const char*,bool*);
extern bool igButton(const char*,Vec2);
extern void igSeparator(void);
extern void *fopen(const char*,const char*);
extern u32 fread(void*,u32,u32,void*);
extern u32 fwrite(const void*,u32,u32,void*);
extern int fclose(void*);
extern u32 sync_code(u32);
