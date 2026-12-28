#include "../radio/early_usb.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Replay recorded front USB packets through the event/front path without
 * hardware. The recording is line-oriented; packet responses are consumed by
 * the front callbacks in the order the recorded session supplied them. */
struct replay {
    struct jr_manual_usb mode;
    struct jarmin_radio_state remote;
    uint8_t probes[32][64];
    size_t probe_len[32];
    unsigned probe_head,probe_tail;
    uint8_t descs[32][32];
    size_t desc_len[32];
    unsigned desc_head,desc_tail;
    unsigned drains,resumes,events,checks;
    int last_route;
};

static int nibble(char c){
    if(c>='0'&&c<='9')return c-'0';
    if(c>='a'&&c<='f')return c-'a'+10;
    if(c>='A'&&c<='F')return c-'A'+10;
    return -1;
}

static int decode_hex(const char *s,uint8_t *out,size_t cap){
    size_t n=strlen(s);
    if(!n||(n&1)||n/2>cap)return -1;
    for(size_t i=0;i<n;i+=2){
        int a=nibble(s[i]),b=nibble(s[i+1]);
        if(a<0||b<0)return -1;
        out[i/2]=(uint8_t)(a<<4|b);
    }
    return (int)(n/2);
}

static int replay_probe(void *ctx,const uint8_t *q,size_t n,uint8_t *r,
                        size_t cap,size_t *used){
    struct replay *c=ctx;
    if(!c||!q||!r||!used)return -1;
    *used=0;
    if(c->probe_head>=c->probe_tail)return -1;
    size_t len=c->probe_len[c->probe_head];
    if(n==JR_ATTACH_BYTES && len!=JR_SETUP_REPLY_BYTES)return -1;
    if(n==JR_PROBE_BYTES && len!=JR_DECISION_BYTES)return -1;
    if(n!=JR_ATTACH_BYTES&&n!=JR_PROBE_BYTES)return -1;
    if(len>cap)return -1;
    memcpy(r,c->probes[c->probe_head++],len);
    *used=len;
    return 0;
}

static int replay_read(void *ctx,uint32_t key,const uint8_t setup[8],
                       uint8_t *d,size_t cap,size_t *used){
    struct replay *c=ctx;
    if(!c||!key||!setup||!d||!used)return -1;
    *used=0;
    if(setup[0]!=0x80||setup[1]!=6)return -1;
    if(c->desc_head>=c->desc_tail)return -1;
    size_t len=c->desc_len[c->desc_head];
    if(len!=18||len>cap)return -1;
    memcpy(d,c->descs[c->desc_head++],len);
    *used=len;
    return 0;
}

static int send_event(void *ctx,const uint8_t *p,size_t n){
    struct replay *c=ctx;
    if(jarmin_radio_decode(&c->remote,p,n))return -1;
    c->events++;
    return 0;
}

static int replay_step(void *ctx,uint32_t key){
    struct replay *c=ctx;
    if(!c||!key||key!=c->mode.attachment)return -1;
    return 0;
}

static int replay_drain(void *ctx,uint32_t key){
    if(replay_step(ctx,key))return -1;
    ((struct replay *)ctx)->drains++;
    return 0;
}

static int replay_resume(void *ctx,uint32_t key){
    if(replay_step(ctx,key))return -1;
    ((struct replay *)ctx)->resumes++;
    return 0;
}

static int parse_route(const char *s){
    if(!strcmp(s,"WAIT"))return JR_FRONT_WAIT;
    if(!strcmp(s,"STOCK"))return JR_FRONT_STOCK;
    if(!strcmp(s,"NEGOTIATE"))return JR_FRONT_NEGOTIATE;
    if(!strcmp(s,"CARPLAY"))return JR_FRONT_CARPLAY;
    if(!strcmp(s,"AUTH"))return JR_FRONT_AUTH;
    return -99;
}

int main(int argc,char **argv){
    if(argc!=2){
        fprintf(stderr,"usage: %s <front-session.replay>\n",argv[0]);
        return 2;
    }
    FILE *f=fopen(argv[1],"r");
    if(!f){perror(argv[1]);return 1;}
    struct replay c={0};
    char line[1024];
    while(fgets(line,sizeof line,f)){
        char *cmd=strtok(line," \t\r\n");
        if(!cmd||cmd[0]=='#')continue;
        if(!strcmp(cmd,"button")){
            jr_usb_button_pressed(&c.mode);
        }else if(!strcmp(cmd,"packet")){
            char *kind=strtok(NULL," \t\r\n");
            char *hex=strtok(NULL," \t\r\n");
            if(!kind||!hex){fprintf(stderr,"bad packet line\n");fclose(f);return 1;}
            if(!strcmp(kind,"probe")){
                if(c.probe_tail>=32){fprintf(stderr,"probe queue full\n");fclose(f);return 1;}
                int n=decode_hex(hex,c.probes[c.probe_tail],sizeof c.probes[0]);
                if(n<0){fprintf(stderr,"bad probe hex\n");fclose(f);return 1;}
                c.probe_len[c.probe_tail++]=(size_t)n;
            }else if(!strcmp(kind,"desc")){
                if(c.desc_tail>=32){fprintf(stderr,"desc queue full\n");fclose(f);return 1;}
                int n=decode_hex(hex,c.descs[c.desc_tail],sizeof c.descs[0]);
                if(n!=18){fprintf(stderr,"bad descriptor length\n");fclose(f);return 1;}
                c.desc_len[c.desc_tail++]=(size_t)n;
            }else{fprintf(stderr,"unknown packet kind %s\n",kind);fclose(f);return 1;}
        }else if(!strcmp(cmd,"key")){
            char *arg=strtok(NULL," \t\r\n");
            if(!arg){fprintf(stderr,"missing key\n");fclose(f);return 1;}
            char *end=NULL;
            unsigned long key=strtoul(arg,&end,0);
            if(!*arg||*end||key>UINT32_MAX){fprintf(stderr,"bad key\n");fclose(f);return 1;}
            c.last_route=jr_manual_front_changed(&c.mode,(uint32_t)key,replay_probe,
                                                 replay_read,send_event,&c);
        }else if(!strcmp(cmd,"service")){
            char *arg=strtok(NULL," \t\r\n");
            if(!arg){fprintf(stderr,"missing service result\n");fclose(f);return 1;}
            int ok=!strcmp(arg,"ok");
            if(!ok&&strcmp(arg,"fail")){fprintf(stderr,"bad service result\n");fclose(f);return 1;}
            c.last_route=jr_front_service_result(&c.mode,c.mode.attachment,
                ok?0:-1,replay_drain,replay_resume,&c);
        }else if(!strcmp(cmd,"auth")){
            char *arg=strtok(NULL," \t\r\n");
            if(!arg){fprintf(stderr,"missing auth result\n");fclose(f);return 1;}
            int ok=!strcmp(arg,"ok");
            if(!ok&&strcmp(arg,"fail")){fprintf(stderr,"bad auth result\n");fclose(f);return 1;}
            c.last_route=jr_front_auth_result(&c.mode,c.mode.attachment,
                ok?0:-1,replay_drain,replay_resume,&c);
        }else if(!strcmp(cmd,"return")){
            c.last_route=jr_manual_return_stock(&c.mode,c.mode.attachment,
                                                replay_drain,replay_resume,&c);
        }else if(!strcmp(cmd,"expect")){
            char *arg=strtok(NULL," \t\r\n");
            int expected=arg?parse_route(arg):-99;
            if(expected==-99){fprintf(stderr,"bad expectation\n");fclose(f);return 1;}
            if(c.last_route!=expected||c.mode.route!=expected){
                fprintf(stderr,"expect %s got last=%d route=%d\n",arg,c.last_route,c.mode.route);
                fclose(f);
                return 1;
            }
            c.checks++;
        }else{
            fprintf(stderr,"unknown command %s\n",cmd);
            fclose(f);
            return 1;
        }
    }
    fclose(f);
    if(c.probe_head!=c.probe_tail||c.desc_head!=c.desc_tail){
        fprintf(stderr,"unconsumed recorded packets\n");
        return 1;
    }
    if(!c.checks||!c.drains||!c.resumes||!c.events||c.mode.route!=JR_FRONT_STOCK){
        fprintf(stderr,"incomplete replay: checks=%u drains=%u resumes=%u events=%u route=%d\n",
                c.checks,c.drains,c.resumes,c.events,c.mode.route);
        return 1;
    }
    printf("PASS replay front session: checks=%u probes=%u descs=%u drain=%u resume=%u events=%u\n",
           c.checks,c.probe_tail,c.desc_tail,c.drains,c.resumes,c.events);
    return 0;
}
