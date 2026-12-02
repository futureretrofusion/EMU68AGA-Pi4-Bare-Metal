/* SPDX-License-Identifier: GPL-2.0-only */
#include "frf_bt_probe.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
struct mock {uint8_t tx[16],rx[32];unsigned w,n,r,commands,mode;};
static int put(void *v,uint8_t c){
 struct mock *m=v;assert(m->w<sizeof m->tx);m->tx[m->w++]=c;
 if(m->w==4){
  static const uint16_t expected[]={0x0c03,0x1001,0x1009,0x1005};
  static const uint8_t payload[][9]={{0},{0,9,0x34,0x12,9,15,0,0x78,0x56},{0,1,2,3,4,5,6},{0,0x00,0x04,0,8,0,0,0}};
  static const unsigned sizes[]={1,9,7,8};
  unsigned i=m->commands++;
  assert(i<4&&m->tx[0]==1&&!m->tx[3]&&(m->tx[1]|m->tx[2]<<8)==expected[i]);
  m->w=0;m->r=0;m->n=0;
  if(m->mode==1)return 1;
  unsigned n=sizes[i];if(m->mode==2&&i==1)n=2;
  m->rx[0]=4;m->rx[1]=0x0e;m->rx[2]=n+3;m->rx[3]=1;m->rx[4]=expected[i];m->rx[5]=expected[i]>>8;
  memcpy(m->rx+6,payload[i],n);m->n=n+6;
  if(m->mode==3&&i==2)m->rx[6]=0x0c;
 }
 return 1;
}
static int get(void *v,uint8_t *c){struct mock *m=v;if(m->r==m->n)return 0;*c=m->rx[m->r++];return 1;}
int main(void){
 for(unsigned mode=0;mode<4;mode++)for(unsigned budget=1;budget<=16;budget++){
  struct mock m={0};m.mode=mode;struct frf_bt_io io={&m,get,put};struct frf_bt_probe p;
  assert(frf_bt_probe_start(&p,100,500,100));
  for(uint64_t now=101;now<601&&p.stage<FRF_BT_PROBE_READY;now++)frf_bt_probe_poll(&p,&io,now,budget);
  if(!mode){assert(p.stage==FRF_BT_PROBE_READY&&m.commands==4);assert(p.hci_version==9&&p.manufacturer==15&&p.revision==0x1234&&p.subversion==0x5678);assert(p.address[0]==1&&p.address[5]==6&&p.acl_mtu==1024&&p.acl_count==8);}
  else assert(p.stage==FRF_BT_PROBE_ERROR);
 }
 puts("PASS R159D: 64 simulated controller identification sequences, response fragmentation, silence, truncated version and rejected address command");
}
