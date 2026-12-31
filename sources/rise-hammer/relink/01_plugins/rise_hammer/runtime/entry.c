#if defined(HM_TRACE_CLOCKS) && defined(HM_EXIT_FIXTURE)
#include HM_EXIT_FIXTURE
#else
#include "../hammer.c"
#endif
EXPORT unsigned init(void){
    forge_onInit();
    forge_onUpdate(0.f);
    return native_floor && original_place && original_raw && native_collision && native_push && native_fee && arts_ready &&
           U(base+VT,0x320)==(Word)tick && U(base+VT,0x2f8)==(Word)allow;
}
EXPORT void hm_update(void){forge_onUpdate(0.f);}
EXPORT void render(void){forge_onImGuiFreeRender();}
EXPORT void hm_editor(Word opening){
    /* The subpanel may close without F1 closing. A save already accepted
       by the UI still belongs to the next actor-checked update. */
    if(opening&&!draft.commit)draft.opened=failed=false;
    forge_onImGuiRender();
}
