/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#if FELUCCA_TARGET_T3 || defined(FELUCCA_T3_HELPER_TEST)
/* Foreground only. Buffers need 24 bytes. UINT32_MAX is shown with '+' to make
 * counter saturation visible; that suffix is not an extra measured unit. */
static void t3_text(char *d,const char *s)
{ unsigned i=0;for(;i<23&&s[i];i++)d[i]=s[i];d[i]=0; }
static void t3_number(char *d,uint32_t n)
{
    char r[10];unsigned i=0,j=0;uint32_t original=n;
    do {r[i++]=(char)('0'+n%10u);n/=10u;}while(n&&i<10);
    while(i)d[j++]=r[--i];
    if(original==UINT32_MAX)d[j++]='+';
    d[j]=0;
}
static void t3_stack_text(char *s,const t2_stack_t *w,uint32_t available,uint32_t fault)
{
    if(!available)t3_text(s,"N/A");
    else if(w->invalid||fault)t3_text(s,"INVALID");
    else if(w->complete!=1)t3_text(s,w->complete==0?"PENDING":"INVALID");
    else t3_number(s,w->used);
}
static const char *t3_test_text(const t3_packet_t *p)
{
    if(!p->t1_available)return "N/A";
    if(p->t1_available!=1||p->done>1||p->phase>13)return "INVALID";
    if(p->failures||p->phase==12u)return "FAIL";
    if(p->done&&p->phase==13u)return "PASS";
    return "INCOMPLETE";
}
/* 14 rows incl. title, 16px pitch, AF_S=15px: last ink stays within 240px.
 * Separate label/value columns; UI checks actual font widths in qualification. */
static void t3_line(const t3_view_t *v,uint32_t now,unsigned page,unsigned row,char *label,char *value)
{
    const t3_packet_t *p=&v->packet;const t2_stats_t *t=&p->timing;
    t3_text(label,"");t3_text(value,"");
#if FELUCCA_PB_M1
    if(page>=3){
        const pbm_profile_t *w=&p->profile;
        if(!row){t3_text(label,page==3?"PB TRACK MAX ticks":"PB STAGE MAX ticks");return;}
        if(row==1){t3_text(label,"SNAPSHOT");t3_text(value,!v->available?"WAIT":t3_fresh(v,now)?"FRESH":"STALE VALUES");return;}
        if(row==2){t3_text(label,"AGE ms");if(v->available)t3_number(value,now-p->ms);else t3_text(value,"N/A");return;}
        const pbm_metric_t *m=0;uint32_t n=0;
        if(page==3){
            if(row>=3&&row<=10){unsigned i=row-3;static const char *names[]={"C0 G1","C0 G2","C0 G3","C0 G4","C1 G1","C1 G2","C1 G3","C1 G4"};t3_text(label,names[i]);m=&w->track[i/4][i%4];}
            if(row==11){t3_text(label,"C1 LAST JOIN");t3_text(value,!v->available?"N/A":w->c1_valid?"MATCHED":"STALE/NONE");return;}
            if(row==12){t3_text(label,"ACTUAL SHED");n=w->shed;}
            if(row==13){t3_text(label,"NEST SKEW");n=w->nested_skew;}
        }else{
            if(row>=3&&row<3+PBM_STAGES){static const char *names[]={"EVENT","DISPATCH","WAIT","C1 JOB","RECON","FX","MASTER"};t3_text(label,names[row-3]);m=&w->stage[row-3];}
            if(row==10){t3_text(label,"C1 REJECTED");n=w->rejected;}
            if(row==11){t3_text(label,"PARALLEL SUM");t3_text(value,"NOT VALID");return;}
            if(row==12){t3_text(label,"TIME CLASS");t3_text(value,"ELAPSED");return;}
            if(row==13){t3_text(label,"FULL IRQ");t3_text(value,"UNQUALIFIED");return;}
        }
        if(!v->available||(m&&!m->count))t3_text(value,"N/A");else t3_number(value,m?m->max:n);
        return;
    }
#endif
    if(!row){t3_text(label,page==0?"T3 1/3 STATE":page==1?"T3 2/3 IRQ":"T3 3/3 CPU2");return;}
    if(row==1){t3_text(label,"SNAPSHOT");t3_text(value,!v->available?"WAIT":t3_fresh(v,now)?"FRESH":"STALE VALUES");return;}
    if(row==2){t3_text(label,"AGE ms");if(v->available)t3_number(value,now-p->ms);else t3_text(value,"N/A");return;}
    if(page==0){
        switch(row){
        case 3:t3_text(label,"T1 TEST");t3_text(value,!v->available?"N/A":!t3_fresh(v,now)?"STALE":t3_test_text(p));break;
        case 4:t3_text(label,"T1 PHASE");if(v->available&&p->t1_available==1)t3_number(value,p->phase);else t3_text(value,"N/A");break;
        case 5:t3_text(label,"DONE/SEEN MASK");if(v->available&&p->t1_available==1){t3_text(value,p->done==1?"Y/":p->done==0?"N/":"?/");t3_number(value+2,p->seen);}else t3_text(value,"N/A");break;
        case 6:t3_text(label,"T1 FAILURES");if(v->available&&p->t1_available==1)t3_number(value,p->failures);else t3_text(value,"N/A");break;
        case 7:t3_text(label,"OWNERSHIP");t3_text(value,!v->available?"N/A":!t3_fresh(v,now)?"STALE":p->owner==0?"OFF":p->owner==1?"OWNED":p->owner==2?"DRAIN":"N/A");break;
        case 8:t3_text(label,"C0 USER B");t3_stack_text(value,&v->c0_user,v->available,0);break;
        case 9:t3_text(label,"C0 SUPER B");t3_stack_text(value,&v->c0_super,v->available,0);break;
        case 10:t3_text(label,"C1 USER B");t3_stack_text(value,&p->c1_user,v->available&&p->c1_available==1&&t->receipt_valid==1,p->c1_guard);break;
        case 11:t3_text(label,"C1 SUPER B");t3_stack_text(value,&p->c1_super,v->available&&p->c1_available==1&&t->receipt_valid==1,p->c1_guard);break;
        case 12:
            t3_text(label,"WM FAULT");
            if(!v->available)t3_text(value,"N/A");
            else if(v->c0_user.invalid||v->c0_super.invalid||p->c1_guard||p->c1_user.invalid||p->c1_super.invalid)t3_text(value,"YES");
            else if(!v->c0_user.complete||!v->c0_super.complete)t3_text(value,"PENDING");
            else if(p->c1_available!=1||t->receipt_valid!=1)t3_text(value,"N/A");
            else if(!p->c1_user.complete||!p->c1_super.complete)t3_text(value,"PENDING");
            else t3_text(value,"NONE SEEN");
            break;
        case 13:t3_text(label,"GUARD FAULT");t3_text(value,"UNAVAILABLE");break;
        }
    }else if(page==1){
        switch(row){
        case 3:t3_text(label,"C IRQ MAX ticks");if(v->available&&t->samples)t3_number(value,t->inclusive_max);else t3_text(value,"N/A");break;
        case 4:t3_text(label,"C IRQ MAX us");if(v->available&&t->samples)t3_number(value,t->inclusive_max/24u);else t3_text(value,"N/A");break;
        case 5:t3_text(label,"DEADLINE ticks");if(v->available&&t->deadline_ticks)t3_number(value,t->deadline_ticks);else t3_text(value,"N/A");break;
        case 6:t3_text(label,"FULL BOUND");t3_text(value,v->available&&t->calibration_valid==1?"CALIBRATED":"INVALID");break;
        case 7:t3_text(label,"FULL ticks");if(v->available&&t->samples&&t->calibration_valid==1)t3_number(value,t->bound_max);else t3_text(value,"N/A");break;
        case 8:{uint32_t c=!v->available||!t->samples?T2_UNQUALIFIED:t2_classify(t->inclusive_max,t->deadline_ticks,t->calibration_valid,t->omitted_ticks);t3_text(label,"IRQ STATUS");t3_text(value,c==T2_FAIL?"FAIL":c==T2_PASS?"PASS":c==T2_INCONCLUSIVE?"INCONCLUSIVE":"UNQUALIFIED");break;}
        case 9:t3_text(label,"MEAS OVERRUNS");if(v->available&&t->samples)t3_number(value,t->measured_overruns);else t3_text(value,"N/A");break;
        case 10:t3_text(label,"LATENESS");t3_text(value,"UNAVAILABLE");break;
        case 11:t3_text(label,"IRQ SAMPLES");if(v->available)t3_number(value,t->samples);else t3_text(value,"N/A");break;
        case 12:t3_text(label,"NEST MAX ticks");if(v->available&&t->samples)t3_number(value,t->nested_max);else t3_text(value,"N/A");break;
        case 13:t3_text(label,"C1 RECEIPT");t3_text(value,!v->available||p->c1_available!=1?"N/A":t->receipt_valid==1?"MATCHED":t->receipt_valid==0?"STALE/NONE":"INVALID");break;
        }
    }else{
        uint32_t n=0,available=v->available&&p->c1_available==1;
        switch(row){
        case 3:t3_text(label,"C1 STATE");t3_text(value,!available?"N/A":p->c1_gave_up?"GAVE UP":p->c1_on?"ON":"OFF");return;
        case 4:t3_text(label,"C1 JOBS");n=t->jobs;break;
        case 5:t3_text(label,"C1 COMPLETIONS");n=t->completions;break;
        case 6:t3_text(label,"C1 WAITS");n=t->waits;break;
        case 7:t3_text(label,"C1 WAIT POLLS");n=t->polls;break;
        case 8:t3_text(label,"WAIT MAX ticks");n=t->wait_max;available=available&&t->waits;break;
        case 9:t3_text(label,"FALLBACKS");n=t->fallback;break;
        case 10:t3_text(label,"TIMEOUTS");n=t->timeout;break;
        case 11:t3_text(label,"BAD JOBS");n=t->bad_job;break;
        case 12:t3_text(label,"RECEIPT ERR");n=t->receipt_errors;break;
        case 13:t3_text(label,"JOB OVERRUNS");n=t->job_overruns;available=available&&t->completions;break;
        }
        if(available)t3_number(value,n);else t3_text(value,"N/A");
    }
}
#endif
