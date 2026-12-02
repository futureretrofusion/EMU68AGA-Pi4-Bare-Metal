/* SPDX-License-Identifier: GPL-2.0-only
 * Report mapping approach informed by Astair86's AGA-STORM 1.124 aga_bt.c.
 * Standalone adapter with bounds checks and transactional report decoding. */
#include "frf_bt_hid.h"
#include <string.h>
static int field_value(const struct frf_bt_field *f,const uint8_t *p,unsigned n,int64_t *out)
{
    if(!f->bits||f->bits>32||n>1024u||(unsigned)f->bit+f->bits>n*8u)return 0;
    uint32_t v=0;
    for(unsigned i=0;i<f->bits;i++){
        unsigned k=f->bit+i;
        v|=(uint32_t)((p[k/8u]>>(k%8u))&1u)<<i;
    }
    *out=v;
    if(f->is_signed&&(v&(1u<<(f->bits-1))))*out-=(int64_t)1<<f->bits;
    return 1;
}
static int axis_number(unsigned kind)
{
    switch(kind){case FRF_BT_X:return 0;case FRF_BT_Y:return 1;case FRF_BT_Z:return 2;
    case FRF_BT_RZ:return 3;case FRF_BT_RX:return 4;case FRF_BT_RY:return 5;default:return -1;}
}
void frf_bt_hid_reset(struct frf_bt_input *s)
{
    if(s){memset(s,0,sizeof *s);s->hat=-1;}
}
int frf_bt_hid_decode(unsigned kind,const struct frf_bt_field *f,unsigned count,
                     uint8_t id,const uint8_t *p,unsigned n,struct frf_bt_input *s)
{
    if(!f||!p||!s||!count||count>40||!n||n>1024||
       (kind!=FRF_BT_MOUSE&&kind!=FRF_BT_PAD))return 0;
    struct frf_bt_input next=*s;
    next.dx=next.dy=next.wheel=0;
    unsigned matched=0;
    for(unsigned i=0;i<count;i++){
        if(f[i].id!=id)continue;
        int64_t v;
        if(!field_value(&f[i],p,n,&v))return 0;
        matched++;
        unsigned k=f[i].kind;
        if(k==FRF_BT_BUTTON){
            if(f[i].index>=32)return 0;
            uint32_t mask=1u<<f[i].index;
            if(v)next.buttons|=mask;else next.buttons&=~mask;
        }else if(kind==FRF_BT_MOUSE&&(k==FRF_BT_X||k==FRF_BT_Y||k==FRF_BT_WHEEL)){
            /* Keep the complete signed motion; a future input adapter must
             * drain larger movements in chunks, never silently discard them. */
            if(v>INT32_MAX||v<INT32_MIN)return 0;
            if(k==FRF_BT_X)next.dx=(int32_t)v;
            else if(k==FRF_BT_Y)next.dy=(int32_t)v;
            else next.wheel=(int32_t)v;
        }else if(k==FRF_BT_HAT){
            int64_t d=v-(int64_t)f[i].min;
            next.hat=d>=0&&d<8&&v<=f[i].max?(int8_t)d:-1;
        }else{
            int a=axis_number(k);
            if(a>=0&&kind==FRF_BT_PAD){
                int64_t lo=f[i].min,hi=f[i].max;
                if(hi<=lo)return 0;
                if(v<lo)v=lo;
                if(v>hi)v=hi;
                next.axis[a]=(int16_t)((v-lo)*254/(hi-lo)-127);
            }
        }
    }
    if(!matched)return 0;
    *s=next;
    return 1;
}
