/* SPDX-License-Identifier: GPL-3.0-only */
/* UI-only parameter models. No audio buffers, measured response or new controls. */
#if FELUCCA_NATIVE_LAB
static int fx_lab_page(void)
{
    return !ui.home && palette_cur()==10u && cur_page()->fam==FAM_FX;
}
static void fx_lab_caption(const char *scope,const char *detail)
{
    cv_text(10,1,&AF_S,scope,T_TEXT);
    cv_text_r(230,1,&AF_S,"MODEL",T_MID,T_SURF);
    cv_text_in(10,105,220,&AF_S,detail,T_MID,T_SURF);
}
static void fx_lab_insert(const track_t *t)
{
    unsigned type=(unsigned)clamp(t->p[P_ITYPE],0,IT_N-1);
    cv_oy=25;graph_ht=64;
    if(type==IT_CRUSH) {
        /* Bounded staircase schematic, not ins_shape's quantized audio curve. */
        unsigned steps=2u+((unsigned)clamp(t->p[P_IA],0,127)>>3);
        for(unsigned i=0;i<steps;i++) {
            int x=20+(int)i*200/(int)steps,y=54-(int)i*48/(int)steps;
            cv_line(x,y,x+200/(int)steps,y,t->p[P_IMIX]?T_THEME:T_DIM);
            if(i+1u<steps)cv_line(x+200/(int)steps,y,x+200/(int)steps,y-48/(int)steps,T_THEME);
        }
    } else graph_insert(t,T_THEME); /* Existing transfer/sweep graph, unchanged. */
    graph_ht=100;cv_oy=0;
    const char *state=!type?"SET OFF / TRANSITIONS KEPT":!t->p[P_IMIX]?"MIX 0 / DRY REQUEST":
        type<IT_CRUSH?"DRIVE > TONE / MIX":type==IT_CRUSH?"BITS / HOLD > LPF / MIX":"RATE / DEPTH / FDBK / MIX";
    fx_lab_caption("TRACK / INSERT",state);
}
static void fx_lab_delay(void)
{
    unsigned spacing=15u+delay_samples()*12u/DLY_LEN;
    int height=54;
    cv_line(16,91,224,91,T_RAISE);
    for(unsigned i=0;i<7u;i++) {
        int x=24+(int)(i*spacing);
        cv_rect(x,91-height,4,height,T_THEME);
        height=height*clamp(song.g[G_DFDBK],0,120)*230/32768;
        if(height<1)height=1;
    }
    cv_line(33,31,206,31,T_LINE);cv_line(206,31,206,46,T_LINE);cv_line(202,42,206,46,T_LINE);
    fx_lab_caption("GLOBAL / DELAY",song.g[G_DMIX]?"SHARED RETURN / TIME + FDBK":"RETURN MIX 0 / TAILS KEPT");
}
static void fx_lab_reverb(void)
{
    unsigned type=(unsigned)clamp(song.g[G_RTYPE],0,2);
    int size=clamp(song.g[G_RSIZE],0,127),damp=clamp(song.g[G_RDAMP],0,127);
    for(unsigned i=0;i<8u;i++) {
        int x=25+(int)i*26,h=(18+size*38/127)*(8-(int)i)/8;
        uint16_t ink=i<(unsigned)(8-damp*5/127)?T_THEME:T_DIM;
        if(type==1u) {
            cv_line(x,70-h/2,x+10,70+h/2,ink);cv_line(x+10,70+h/2,x+22,70-h/2,ink);
        } else {
            cv_line(x,94-h,x,94,ink);
            if(type==2u&&i<7u)cv_line(x,94-h,x+26,45+(int)i*4,T_LINE);
        }
    }
    fx_lab_caption("GLOBAL / REVERB",type==1u?"SPRING / SIZE + DAMP":type==2u?"HALL / STEREO RETURN":"ROOM / SIZE + DAMP");
}
static void fx_lab_chorus(void)
{
    int depth=clamp(song.g[G_CDEPTH],0,127),cycles=1+clamp(song.g[G_CRATE],0,127)/32;
    int previous[2]={64,64};
    for(unsigned i=0;i<64u;i++)for(unsigned lane=0;lane<2u;lane++) {
        uint32_t phase=(uint32_t)i*(0xffffffffu/64u)*(unsigned)cycles+lane*0x40000000u;
        int y=64+osc_sine(phase)*depth/127/1400;
        if(i)cv_line(16+((int)i-1)*208/63,previous[lane],16+(int)i*208/63,y,lane?T_MID:T_THEME);
        previous[lane]=y;
    }
    fx_lab_caption("GLOBAL / CHORUS","SHARED RETURN / RATE + DEPTH");
}
static void graph_fx_lab(const page_t *pg,const track_t *t)
{
    if(pg->graph==GR_FX) {
        cv_oy=12;graph_fx(t,T_THEME);cv_oy=0;
        fx_lab_caption("TRACK / DIST + SENDS","DIST LOCAL / CHO DLY REV SENDS");
    } else if(pg->graph==GR_SLCR) {
        cv_oy=16;graph_slicer(t,T_THEME);cv_oy=0;
        fx_lab_caption("TRACK / SLICER",t->p[P_SLCR]==SL_OFF?"SET OFF":t->p[P_SLCR]==SL_STUT?"STUT / EXISTING STEP INDICATOR":"GATE / EXISTING STEP INDICATOR");
    } else if(pg->graph==GR_INS)fx_lab_insert(t);
    else if(pg->id[0]==G_DTIME)fx_lab_delay();
    else if(pg->id[0]==G_RTYPE)fx_lab_reverb();
    else fx_lab_chorus();
}
#endif
