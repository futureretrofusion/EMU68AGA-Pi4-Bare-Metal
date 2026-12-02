/* SPDX-License-Identifier: GPL-2.0-only */
#include "frf_bt_scan.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned report(uint8_t *p,unsigned type,unsigned addr_type,unsigned addr,const uint8_t *ad,unsigned l){
 p[0]=type;p[1]=addr_type;memset(p+2,0,6);p[2]=addr;p[8]=l;
 if(l)memcpy(p+9,ad,l);
 p[9+l]=0xd6;return 10+l;
}
static unsigned event(uint8_t *p,unsigned type,unsigned addr_type,unsigned addr,const uint8_t *ad,unsigned l){
 p[0]=0x3e;p[2]=2;p[3]=1;unsigned n=4+report(p+4,type,addr_type,addr,ad,l);p[1]=n-2;return n;
}
struct mock{uint8_t tx[32],rx[512];unsigned t,w,r,n,cmd,mode;};
static void add(struct mock *m,const uint8_t *p,unsigned n){assert(m->n+n<=sizeof m->rx);memcpy(m->rx+m->n,p,n);m->n+=n;}
static int put(void *v,uint8_t c){
 struct mock *m=v;m->tx[m->t++]=c;assert(m->t<=sizeof m->tx);
 if(m->t>=4&&m->t==4u+m->tx[3]){
  unsigned op=m->tx[1]|m->tx[2]<<8;
  assert(m->tx[0]==1);
  if(!m->cmd){assert(op==0x0c01&&m->t==12&&(m->tx[11]&0x20));}
  else if(m->cmd==1){assert(op==0x2001&&m->t==12&&m->tx[4]==2);}
  else if(m->cmd==2){assert(op==0x200b&&m->t==11&&m->tx[4]==1);}
  else {assert(op==0x200c&&m->t==6&&m->tx[4]==(m->cmd==3));}
  m->cmd++;
  uint8_t reply[]={4,0x0e,4,1,(uint8_t)op,(uint8_t)(op>>8),0};
  if(m->mode==2&&m->cmd==4)reply[6]=0x0c;
  if(!((m->mode==1&&m->cmd==5)||(m->mode==5&&m->cmd==4)))add(m,reply,sizeof reply);
  m->t=0;
 }
 return 1;
}
static int get(void *v,uint8_t *c){struct mock *m=v;if(m->r==m->n){m->r=m->n=0;return 0;}*c=m->rx[m->r++];return 1;}
int main(void){
 struct frf_bt_catalogue c={0},old;uint8_t p[260];
 const uint8_t ad[]={4,8,'P','a','d',3,0x19,0xc4,3,3,3,0x12,0x18};
 const uint8_t full[]={5,9,'P','a','d','1'};
 unsigned n=event(p,0,0,1,ad,sizeof ad);
 assert(frf_bt_scan_event(&c,p,n)==1&&c.count==1&&c.device[0].hid&&c.device[0].appearance==0x3c4&&c.device[0].rssi==-42);
 assert(!strcmp(c.device[0].name,"Pad")&&c.device[0].connectable);
 n=event(p,4,0,1,full,sizeof full);assert(frf_bt_scan_event(&c,p,n)==1&&!strcmp(c.device[0].name,"Pad1")&&c.device[0].reports==2&&c.device[0].connectable);
 n=event(p,0,0,1,ad,sizeof ad);frf_bt_scan_event(&c,p,n);assert(!strcmp(c.device[0].name,"Pad1"));
 n=event(p,0,1,1,ad,sizeof ad);frf_bt_scan_event(&c,p,n);assert(c.count==2);
 for(unsigned i=2;i<40;i++){n=event(p,0,0,i,0,0);assert(frf_bt_scan_event(&c,p,n)==1);}
 assert(c.count==32&&c.dropped==8);
 old=c;p[0]=0x3e;p[2]=2;p[3]=2;n=4+report(p+4,0,0,1,ad,sizeof ad);
 n+=report(p+n,0,0,2,full,sizeof full);p[1]=n-2;
 p[n-2]=0; /* embedded NUL in name is sanitized, not malformed */
 assert(frf_bt_scan_event(&c,p,n)==2&&c.device[0].reports==old.device[0].reports+1);
 old=c;for(unsigned i=3;i<n;i++){assert(frf_bt_scan_event(&c,p,i)==-1);assert(!memcmp(c.device,old.device,sizeof c.device));}
 const uint8_t bad[]={9,9,1};n=event(p,0,0,1,bad,sizeof bad);assert(frf_bt_scan_event(&c,p,n)==-1);
 for(unsigned mode=0;mode<6;mode++)for(unsigned budget=1;budget<=16;budget++){
  struct mock m={0};m.mode=mode;struct frf_bt_io io={&m,get,put};struct frf_bt_scan s={0};
  assert(frf_bt_scan_start(&s,0,100,200));
  unsigned supplied=0;
  if(mode==3)frf_bt_scan_cancel(&s);
  for(uint64_t t=1;t<1000&&s.state<FRF_BT_SCAN_DONE;t++){
   frf_bt_scan_poll(&s,&io,t,budget);
   if(s.state==FRF_BT_SCAN_ACTIVE&&!supplied){
    uint8_t h4=4;add(&m,&h4,1);n=event(p,0,0,1,ad,sizeof ad);add(&m,p,n);supplied=1;
    if(mode==4)frf_bt_scan_cancel(&s);
   }
  }
  if(mode==0||mode==4){assert(s.state==FRF_BT_SCAN_DONE&&m.cmd==5&&(mode==4||s.catalogue.count==1)&&!s.needs_reset);}
  if(mode==1){assert(s.state==FRF_BT_SCAN_ERROR&&s.needs_reset&&m.cmd==5);}
  if(mode==2){assert(s.state==FRF_BT_SCAN_ERROR&&!s.needs_reset&&m.cmd==4);}
  if(mode==3){assert(s.state==FRF_BT_SCAN_DONE&&m.cmd==1);}
  if(mode==5){assert(s.state==FRF_BT_SCAN_ERROR&&s.needs_reset&&m.cmd==4);}
 }
 puts("PASS R159F: 96 discovery transactions, scan cancellation and timeout, bounded catalogue, duplicate/address-type isolation, complete names, HID UUID/appearance, malformed event atomic rejection");
}
