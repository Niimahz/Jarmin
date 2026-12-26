#ifndef RHB_BRIDGE_H
#define RHB_BRIDGE_H
#include "net_contract.h"
#include "media_device.h"
/* ABI owned by this receiver, not Garmin OEM. All strings NUL terminated.
 * No callback may throw. Handles must remain safe for concurrent close/read.
 * 1 success, 0 failure, unless specified. Provider owns physical arbitration. */
struct rhb_phone { uint16_t vid,pid; uint8_t bus,address,mux; int config; char serial[128]; };
struct rhb_ncm { char ifname[64],mac[32],ipv6[80]; };
struct rhb_event { unsigned kind,phase,pointer; float x,y; };
struct rhb_bridge_v1 {
 uint32_t version,size; void *ctx;
 const char *state_dir; int width,height,fps;
 struct rhb_net net; struct rhb_identity identity;
 int (*preflight)(void*);
 void *(*usb_open)(void*,unsigned,int,struct rhb_phone*);
 int (*usb_read)(void*,void*,uint8_t*,size_t,int);
 int (*usb_write)(void*,void*,const uint8_t*,size_t);
 void (*usb_close)(void*,void*);
 int (*ncm_prepare)(void*,const struct rhb_phone*,const char*,struct rhb_ncm*);
 int (*network_mac)(void*,const char*,uint8_t[6]);
 int (*network_ipv6)(void*,const char*,char*,size_t);
 void *(*mdns_start)(void*,const char*,uint16_t,const char*const*,size_t);
 void (*mdns_stop)(void*,void*);
 int (*display_allowed)(void*); void (*display_restore)(void*);
 int (*poll)(void*,struct rhb_event*,unsigned); void (*state)(void*,unsigned,const char*);
 int (*video_config)(void*,int,int,int,const uint8_t*,size_t);
 int (*video_frame)(void*,const uint8_t*,size_t);
 void (*video_reset)(void*); void (*video_flush)(void*);
 int (*audio_config)(void*,int,int,int); void (*audio_frame)(void*,const uint8_t*,size_t,uint32_t); void (*audio_reset)(void*);
};
struct rhb_bridge_v2 { struct rhb_bridge_v1 base; struct rhb_media_device media; };
#ifdef __cplusplus
extern "C" {
#endif
int rhb_bridge_valid(const struct rhb_bridge_v1*);
int rhb_bridge_run(const struct rhb_bridge_v1*);
#ifdef __cplusplus
}
#endif
#endif

