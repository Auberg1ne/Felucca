/* SPDX-License-Identifier: GPL-3.0-only */
/* Parameter schematics only: no grain position, voice-liveness or RNG telemetry. */
#if FELUCCA_NATIVE_LAB
static int ui_lab_body(void) { return palette_cur() == 10u; }
static unsigned ui_lab_type(const track_t *t) { return (unsigned)clamp(t->p[P_GTYPE],0,3); }
static void ui_lab_pattern(unsigned type,int x,int y,int w,int h,unsigned value)
{
    unsigned n=(value>127u?127u:value)*12u/127u;
    uint16_t accent=ui_lab_personality(type);
    for(unsigned i=0;i<12u;i++) {
        int px=x+(int)i*(w-4)/12,cy=y+h/2;
        uint16_t ink=i<n?accent:T_LINE;
        if(type==0u) { /* Spatially distributed, static cloud schematic. */
            int py=y+1+(int)((i*7u+i*i)%((unsigned)h-2u));cv_rect(px,py,2,2,ink);
        } else if(type==1u) { /* Suspended crystal, not a latched source-head claim. */
            int d=h>8?3:1;
            cv_line(px,cy-d,px+2,cy,ink);cv_line(px+2,cy,px,cy+d,ink);
            cv_line(px,cy+d,px-2,cy,ink);cv_line(px-2,cy,px,cy-d,ink);
        } else if(type==2u) { /* Regular segmentation: amount, never clock activity. */
            cv_rect(px,y+1,2+(int)(i&1u),h-2,ink);
        } else { /* Ascending layers: categorical harmonic schematic. */
            int py=y+h-2-(int)(i%4u)*(h-3)/3;
            cv_line(px,py,px+3,py,ink);
        }
    }
}
static void ui_lab_home_field(unsigned c,unsigned dx,unsigned dy)
{
    const track_t *t=&trk[c];unsigned type=ui_lab_type(t);
    /* DENS controls the count; POS/SIZE/PTCH remain editable values, not live grains. */
    ui_lab_pattern(type,dx+5,dy+2,80,24,(unsigned)clamp(t->p[P_E3],0,127));
    cv_text_in(dx+4,dy+28,82,&AF_S,N_GTYPE[type],T_TEXT,T_BG);
    cv_text_in(dx+4,dy+40,82,&AF_S,"DENS MODEL",T_MID,T_BG);
}
#else
#define ui_lab_body() 0
#endif
