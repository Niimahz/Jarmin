#include "usb_probe.h"
static unsigned le16(const uint8_t*p){return p[0]|((unsigned)p[1]<<8);}
int jarmin_usb_candidates(const uint8_t *p,size_t n,struct jarmin_usb_candidate *out,size_t cap){
 if(!p||(!out&&cap)||n<9||p[0]!=9||p[1]!=2||le16(p+2)!=n)return -1;
 struct jarmin_usb_candidate c={0}; unsigned active=0,seen=0,expected=0,mask=0,ambiguous=0; size_t count=0;
 for(size_t i=9;;){
  if(i==n || (n-i>=2&&p[i+1]==4)){
   if(active){if(seen!=expected)return -1;if(c.bulk_in&&c.bulk_out&&!ambiguous){if(count>=cap)return -2;out[count++]=c;}}
   if(i==n)break;
  }
  if(n-i<2||p[i]<2||p[i]>n-i)return -1;
  const uint8_t*d=p+i;
  if(d[1]==4){if(d[0]<9)return -1;c=(struct jarmin_usb_candidate){.interface_number=d[2],.alternate=d[3]};active=1;seen=mask=ambiguous=0;expected=d[4];}
  else if(d[1]==5){if(!active||d[0]<7||++seen>expected)return -1;unsigned ep=d[2],num=ep&15,bit=num+((ep&128)?16:0);if(!num||(ep&112)||(mask&(1u<<bit)))return -1;mask|=1u<<bit;
   if((d[3]&3)==2){unsigned packet=le16(d+4);if(!packet||packet>1024)return -1;if(ep&128){if(c.bulk_in)ambiguous=1;c.bulk_in=ep;c.in_packet=packet;}else{if(c.bulk_out)ambiguous=1;c.bulk_out=ep;c.out_packet=packet;}}
  }else if(d[1]==2)return -1;
  i+=d[0];
 }
 return (int)count;
}

