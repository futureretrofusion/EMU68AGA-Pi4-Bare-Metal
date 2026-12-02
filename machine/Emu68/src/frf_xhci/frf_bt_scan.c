/* SPDX-License-Identifier: GPL-2.0-only
 * LE legacy advertising report parsing and bounded active discovery.
 * Informed by AGA-STORM 1.124 tools/agaboot/bt.c scan/adv_report;
 * independently adapted for the native FRF HCI transaction engine. */
#include "frf_bt_scan.h"
#include <string.h>
static int parse_ad(struct frf_bt_device *d,const uint8_t *p,unsigned n)
{
 for(unsigned i=0;i<n;){
  unsigned l=p[i++];
  if(!l){for(;i<n;i++)if(p[i])return 0;break;}
  if(l>n-i)return 0;
  unsigned t=p[i],k=l-1;const uint8_t *v=p+i+1;
  if((t==8||t==9)&&k&&d){
   unsigned q=t==9?2:1;
   if(q>=d->name_quality){
    unsigned j=0;for(;j<k&&j<31;j++){unsigned c=v[j];d->name[j]=(c>=32&&c<127)?(char)c:'?';}
    d->name[j]=0;d->name_quality=q;
   }
  }
  if(t==0x19){if(k!=2)return 0;if(d)d->appearance=v[0]|((uint16_t)v[1]<<8);}
  if(t==2||t==3){
   if(k&1)return 0;
   if(d)for(unsigned j=0;j<k;j+=2)if(v[j]==0x12&&v[j+1]==0x18)d->hid=1;
  }
  i+=l;
 }
 return 1;
}
int frf_bt_scan_event(struct frf_bt_catalogue *c,const uint8_t *p,unsigned n)
{
 if(!c||!p||n<3||p[0]!=0x3e||p[2]!=2)return 0;
 if(n<4||n!=(unsigned)p[1]+2||!p[3]||p[3]>25)goto malformed;
 unsigned reports=p[3],at=4;
 /* Validate the complete event before updating any record. */
 for(unsigned i=0;i<reports;i++){
  if(at+10>n||p[at]>4||p[at+1]>1)goto malformed;
  unsigned l=p[at+8];
  if(l>31||at+10+l>n||!parse_ad(0,p+at+9,l))goto malformed;
  at+=10+l;
 }
 if(at!=n)goto malformed;
 at=4;
 for(unsigned i=0;i<reports;i++){
  const uint8_t *r=p+at;unsigned l=r[8];at+=10+l;
  unsigned k=0;
  for(;k<c->count;k++)if(c->device[k].address_type==r[1]&&!memcmp(c->device[k].address,r+2,6))break;
  if(k==c->count){
   if(k>=FRF_BT_SCAN_MAX){c->dropped++;continue;}
   struct frf_bt_device *d=&c->device[c->count++];memset(d,0,sizeof *d);
   d->address_type=r[1];memcpy(d->address,r+2,6);
  }
  struct frf_bt_device *d=&c->device[k];
  if(r[0]!=4)d->connectable=r[0]<=1;
  unsigned signal=r[9+l];d->rssi=(int8_t)(signal>=128?(int)signal-256:(int)signal);
  if(d->reports!=UINT32_MAX)d->reports++;
  parse_ad(d,r+9,l);
 }
 return (int)reports;
malformed:c->malformed++;return -1;
}
static int issue(struct frf_bt_scan *s,uint16_t op,const uint8_t *p,unsigned n,uint64_t now,unsigned state)
{
 if(!frf_bt_hci_begin(&s->hci,op,p,n,now,s->command_timeout)){s->state=FRF_BT_SCAN_ERROR;return 0;}
 s->state=state;return 1;
}
int frf_bt_scan_start(struct frf_bt_scan *s,uint64_t now,uint64_t duration,uint64_t command_timeout)
{
 if(!s||!duration||!command_timeout)return 0;
 /* Caller must own a clean idle controller and initialize a fresh context.
  * Active/uncertain scans cannot be restarted by this entry point. */
 if(s->state!=FRF_BT_SCAN_IDLE&&s->state!=FRF_BT_SCAN_DONE)return 0;
 memset(s,0,sizeof *s);frf_bt_hci_init(&s->hci);
 s->duration=duration;s->command_timeout=command_timeout;
 /* General HCI event mask enables LE Meta (bit 61) and standard events.
  * This is a discovery-only context following controller reset. */
 static const uint8_t mask[]={0xff,0xff,0xfb,0xff,0x07,0xf8,0xbf,0x3d};
 return issue(s,0x0c01,mask,sizeof mask,now,FRF_BT_SCAN_EVENT_MASK);
}
void frf_bt_scan_cancel(struct frf_bt_scan *s){if(s)s->cancel=1;}
static void incoming(void *ptr,uint8_t type,const uint8_t *p,unsigned n)
{
 struct frf_bt_scan *s=ptr;
 if(type==FRF_H4_EVENT&&(s->state==FRF_BT_SCAN_ACTIVE||
 (s->state==FRF_BT_SCAN_ENABLE&&s->hci.state==FRF_BT_DONE)))frf_bt_scan_event(&s->catalogue,p,n);
}
void frf_bt_scan_poll(struct frf_bt_scan *s,const struct frf_bt_io *io,uint64_t now,unsigned budget)
{
 if(!s||s->state==FRF_BT_SCAN_IDLE||s->state>=FRF_BT_SCAN_DONE)return;
 if(s->state==FRF_BT_SCAN_ACTIVE&&(s->cancel||now-s->active_start>=s->duration)){
  static const uint8_t off[]={0,0};
  if(!issue(s,0x200c,off,sizeof off,now,FRF_BT_SCAN_DISABLE)){s->needs_reset=1;return;}
 }
 frf_bt_hci_poll(&s->hci,io,now,budget,incoming,s);
 if(s->hci.state==FRF_BT_FAILED||s->hci.state==FRF_BT_TIMEOUT||s->hci.state==FRF_BT_IOERR){
  /* An enable/disable timeout or I/O loss leaves hardware state uncertain. */
  s->needs_reset=s->hci.state==FRF_BT_TIMEOUT||s->hci.state==FRF_BT_IOERR||
   s->state==FRF_BT_SCAN_ACTIVE||s->state==FRF_BT_SCAN_DISABLE;
  s->state=FRF_BT_SCAN_ERROR;return;
 }
 if(s->hci.state!=FRF_BT_DONE)return;
 if(s->hci.reply_len!=1){s->needs_reset=s->state>=FRF_BT_SCAN_ENABLE;s->state=FRF_BT_SCAN_ERROR;return;}
 switch(s->state){
 case FRF_BT_SCAN_EVENT_MASK:
  if(s->cancel){s->state=FRF_BT_SCAN_DONE;break;}
  {static const uint8_t mask[]={2,0,0,0,0,0,0,0};issue(s,0x2001,mask,sizeof mask,now,FRF_BT_SCAN_LE_MASK);}break;
 case FRF_BT_SCAN_LE_MASK:
  if(s->cancel){s->state=FRF_BT_SCAN_DONE;break;}
  {static const uint8_t params[]={1,0x10,0,0x10,0,0,0};issue(s,0x200b,params,sizeof params,now,FRF_BT_SCAN_PARAMS);}break;
 case FRF_BT_SCAN_PARAMS:
  if(s->cancel){s->state=FRF_BT_SCAN_DONE;break;}
  {static const uint8_t on[]={1,1};issue(s,0x200c,on,sizeof on,now,FRF_BT_SCAN_ENABLE);}break;
 case FRF_BT_SCAN_ENABLE:s->active_start=now;s->state=FRF_BT_SCAN_ACTIVE;break;
 case FRF_BT_SCAN_DISABLE:s->state=FRF_BT_SCAN_DONE;break;
 default:break;
 }
}
