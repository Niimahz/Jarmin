#include "../radio/pnd_session.h"
#include "../radio/pnd_timing.h"
#include "../radio/radio_io_wire.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int send_read(struct jr_pnd_session *s){
    uint8_t msg[20]={'J','I','O','1',JR_READ,1,129},out[36];
    jr_put(msg+8,7);
    return jr_pnd_forward(s,7,out,sizeof out,msg,sizeof msg);
}

static void write_record(uint8_t w[37],uint32_t gen,uint32_t tx,
                         uint8_t payload){
    memset(w,0,37);
    w[0]=20;w[4]=0x52;w[5]=0x4a;w[8]=25;
    jr_put(w+12,tx);jr_put(w+16,0x4a494f31);
    w[20]=JR_WRITE;w[21]=1;w[22]=2;
    jr_put(w+24,gen);jr_put(w+32,1);w[36]=payload;
}

int main(int argc,char **argv){
    const char *path=argc>1?argv[1]:"pnd-timing.json";
    if(argc>2){
        fprintf(stderr,"usage: %s [output.json]\n",argv[0]);
        return 2;
    }
    struct jr_pnd_session pnd={.generation=7,.epoch=11,.state=2};
    assert(send_read(&pnd)==36);
    assert(pnd.state==5 && pnd.sequence==1 && pnd.pending==36);

    struct jr_pnd_timing timing;
    jr_pnd_timing_init(&timing,50);
    assert(jr_pnd_timing_observe(&timing,JR_PND_FRAME_OUT,1,36,
                                 1000,1020,1)==1);
    assert(jr_pnd_forward_done(&pnd,7,1,36,1)==0 && pnd.state==2);
    assert(send_read(&pnd)==36 && pnd.sequence==2 && pnd.pending==36);
    assert(jr_pnd_timing_observe(&timing,JR_PND_FRAME_OUT,2,36,
                                 2000,2051,1)==0);
    assert(pnd.state==5 && pnd.sequence==2 && pnd.pending==36);

    struct jr_pnd_session ws={.generation=7,.epoch=11,.state=2};
    uint8_t w[37],dst=0;
    write_record(w,7,1,42);
    assert(jr_pnd_take_write(&ws,7,&dst,1,w,sizeof w)==1 && dst==42);
    assert(jr_pnd_timing_observe(&timing,JR_PND_FRAME_PHONE_OUT,1,1,
                                 3000,3020,1)==1);
    assert(jr_pnd_written(&ws,7,1,1,1)==0 && ws.state==2);
    write_record(w,7,2,43);
    assert(jr_pnd_take_write(&ws,7,&dst,1,w,sizeof w)==1 && dst==43);
    assert(jr_pnd_timing_observe(&timing,JR_PND_FRAME_PHONE_OUT,2,1,
                                 4000,4100,0)==0);
    assert(ws.state==4 && ws.tx==2 && ws.pending==1);

    assert(timing.events==4);
    assert(timing.rows[0].accepted==1 && timing.rows[0].elapsed_ms==20 &&
           timing.rows[0].reason==JR_PND_TIMING_NONE);
    assert(timing.rows[1].accepted==0 && timing.rows[1].elapsed_ms==51 &&
           timing.rows[1].reason==JR_PND_TIMING_LATE);
    assert(timing.rows[2].accepted==1 && timing.rows[2].elapsed_ms==20);
    assert(timing.rows[3].accepted==0 && timing.rows[3].elapsed_ms==100 &&
           timing.rows[3].reason==JR_PND_TIMING_NO_RESPONSE);
    assert(!strcmp(jr_pnd_timing_reason_name(JR_PND_TIMING_LATE),"late"));
    assert(!strcmp(jr_pnd_timing_reason_name(JR_PND_TIMING_NO_RESPONSE),
                   "no-response"));

    char json[4096];
    int n=jr_pnd_timing_json(&timing,&pnd,json,sizeof json);
    assert(n>0 && (size_t)n<sizeof json);
    assert(strstr(json,
        "\"pnd_session\":{\"state\":\"PND_OUT\",\"state_code\":5,"
        "\"generation\":7,\"epoch\":11,\"sequence\":2,\"consumed\":0,"
        "\"tx\":0,\"pending\":36,\"irq_packet\":0}"));
    assert(strstr(json,
        "\"direction\":\"pnd-out\",\"sequence\":1,\"bytes\":36,"
        "\"start_ms\":1000,\"response_ms\":1020,\"elapsed_ms\":20,"
        "\"budget_ms\":50,\"accepted\":true,\"reason\":\"none\""));
    assert(strstr(json,
        "\"direction\":\"pnd-out\",\"sequence\":2,\"bytes\":36,"
        "\"start_ms\":2000,\"response_ms\":2051,\"elapsed_ms\":51,"
        "\"budget_ms\":50,\"accepted\":false,\"reason\":\"late\""));
    assert(strstr(json,
        "\"direction\":\"phone-out\",\"sequence\":2,\"bytes\":1,"
        "\"start_ms\":4000,\"response_ms\":4100,\"elapsed_ms\":100,"
        "\"budget_ms\":50,\"accepted\":false,\"reason\":\"no-response\""));
    FILE *out=fopen(path,"w");
    if(!out){perror(path);return 1;}
    assert(fwrite(json,1,(size_t)n,out)==(size_t)n);
    if(fclose(out)){perror(path);return 1;}
    printf("PASS PND frame timing: accepted=2 rejected=2 report=%s\n",path);
    return 0;
}
