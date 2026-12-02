/* SPDX-License-Identifier: GPL-2.0-only */
#include "frf_bt_hci.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
struct mock{uint8_t in[4096],out[512];unsigned n,r,w,cap,fail,seen;};
static int get(void *p,uint8_t *c){struct mock *m=p;if(m->fail)return -1;if(m->r==m->n)return 0;*c=m->in[m->r++];return 1;}
static int put(void *p,uint8_t c){struct mock *m=p;if(m->w==m->cap)return 0;m->out[m->w++]=c;return 1;}
static void other(void *p,uint8_t t,const uint8_t *d,unsigned n){struct mock *m=p;(void)t;(void)d;assert(n>=2);m->seen++;}
static void add(struct mock *m,const uint8_t *d,unsigned n){assert(m->n+n<=sizeof m->in);memcpy(m->in+m->n,d,n);m->n+=n;}
int main(void){
 struct frf_bt_hci s;struct mock m={0};struct frf_bt_io io={&m,get,put};
 const uint8_t ok[]={4,0x0e,4,1,3,12,0},wrong[]={4,0x0e,4,1,1,16,0},status[]={4,0x0f,4,0,1,3,12},error[]={4,0x0e,4,1,3,12,12};
 for(unsigned split=0;split<=sizeof ok;split++){
  frf_bt_hci_init(&s);memset(&m,0,sizeof m);
  assert(frf_bt_hci_begin(&s,0x0c03,0,0,100,1000));
  assert(!frf_bt_hci_begin(&s,1,0,0,100,1000));
  frf_bt_hci_poll(&s,&io,101,256,other,&m);assert(s.state==FRF_BT_TX&&!m.w);
  m.cap=2;frf_bt_hci_poll(&s,&io,102,256,other,&m);assert(m.w==2&&s.state==FRF_BT_TX);
  m.cap=512;frf_bt_hci_poll(&s,&io,103,256,other,&m);assert(s.state==FRF_BT_WAIT&&m.w==4&&!memcmp(m.out,"\x01\x03\x0c\x00",4));
  add(&m,wrong,sizeof wrong);add(&m,status,sizeof status);
  frf_bt_hci_poll(&s,&io,104,256,other,&m);assert(s.state==FRF_BT_WAIT&&m.seen==2);
  add(&m,ok,split);frf_bt_hci_poll(&s,&io,105,256,other,&m);if(split<sizeof ok)assert(s.state==FRF_BT_WAIT);
  add(&m,ok+split,sizeof ok-split);frf_bt_hci_poll(&s,&io,106,256,other,&m);
  assert(s.state==FRF_BT_DONE&&s.reply_len==1&&!s.status);
 }
 frf_bt_hci_init(&s);memset(&m,0,sizeof m);m.cap=512;assert(frf_bt_hci_begin(&s,0x0c03,0,0,0,100));
 frf_bt_hci_poll(&s,&io,1,256,0,0);add(&m,error,sizeof error);frf_bt_hci_poll(&s,&io,2,256,0,0);assert(s.state==FRF_BT_FAILED&&s.status==12);
 assert(frf_bt_hci_begin(&s,0x0c03,0,0,3,100));frf_bt_hci_poll(&s,&io,103,256,0,0);assert(s.state==FRF_BT_TIMEOUT);
 assert(!frf_bt_hci_begin(&s,0x0c03,0,0,104,100));
 frf_bt_hci_init(&s);m.fail=1;frf_bt_hci_poll(&s,&io,1,256,0,0);assert(s.state==FRF_BT_IOERR);
 frf_bt_hci_init(&s);memset(&m,0,sizeof m);
 uint8_t big[]={2,1,0,1,4};add(&m,big,sizeof big);
 for(unsigned i=0;i<1025;i++){uint8_t c=4;add(&m,&c,1);}
 add(&m,ok,sizeof ok);while(m.r<m.n)frf_bt_hci_poll(&s,&io,1,17,other,&m);
 assert(s.rx.oversize==1&&s.rx.packets==1&&m.seen==1);
 /* zero length event and bounded work */
 const uint8_t event[]={4,0xff,0};add(&m,event,sizeof event);
 unsigned before=m.r;frf_bt_hci_poll(&s,&io,1,1,other,&m);assert(m.r==before+1);
 frf_bt_hci_poll(&s,&io,1,256,other,&m);assert(m.seen==2);
 puts("PASS R159C: H4 fragmentation, ACL oversized drain, command encoding, credits, wrong-opcode rejection, command status, errors, timeout lockout, UART backpressure and bounded polling");
}
