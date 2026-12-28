#include "../radio/uart_timing.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(int argc,char **argv){
    const char *path=argc>1?argv[1]:"uart-latency.json";
    if(argc>2){
        fprintf(stderr,"usage: %s [output.json]\n",argv[0]);
        return 2;
    }
    struct jr_uart_timing t;
    jr_uart_timing_init(&t,50);
    assert(jr_uart_timing_observe(&t,JR_UART_CHANNEL_UART,0x42,1000,1020,1)==1);
    assert(jr_uart_timing_observe(&t,JR_UART_CHANNEL_SCIF,0x43,2000,2050,1)==1);
    assert(jr_uart_timing_observe(&t,JR_UART_CHANNEL_UART,0x44,3000,3051,1)==0);
    assert(jr_uart_timing_observe(&t,JR_UART_CHANNEL_SCIF,0x45,4000,4100,0)==0);
    assert(jr_uart_timing_observe(&t,JR_UART_CHANNEL_SCIF,0x46,0xfffffff0u,10,1)==1);

    assert(t.events==5);
    assert(t.rows[0].elapsed_ms==20 && t.rows[0].accepted==1 &&
           t.rows[0].reason==JR_UART_REASON_NONE);
    assert(t.rows[1].elapsed_ms==50 && t.rows[1].accepted==1 &&
           t.rows[1].reason==JR_UART_REASON_NONE);
    assert(t.rows[2].elapsed_ms==51 && t.rows[2].accepted==0 &&
           t.rows[2].reason==JR_UART_REASON_LATE);
    assert(t.rows[3].elapsed_ms==100 && t.rows[3].accepted==0 &&
           t.rows[3].reason==JR_UART_REASON_NO_RESPONSE);
    assert(t.rows[4].elapsed_ms==26 && t.rows[4].accepted==1 &&
           t.rows[4].reason==JR_UART_REASON_NONE);
    assert(!strcmp(jr_uart_timing_channel_name(JR_UART_CHANNEL_UART),"uart"));
    assert(!strcmp(jr_uart_timing_channel_name(JR_UART_CHANNEL_SCIF),"scif"));
    assert(!strcmp(jr_uart_timing_reason_name(JR_UART_REASON_LATE),"late"));
    assert(!strcmp(jr_uart_timing_reason_name(JR_UART_REASON_NO_RESPONSE),
                   "no-response"));

    char json[4096];
    int n=jr_uart_timing_json(&t,json,sizeof json);
    assert(n>0 && (size_t)n<sizeof json);
    assert(strstr(json,"\"channel\":\"uart\",\"command\":66,"
                        "\"start_ms\":1000,\"response_ms\":1020,"
                        "\"elapsed_ms\":20,\"budget_ms\":50,"
                        "\"accepted\":true,\"reason\":\"none\""));
    assert(strstr(json,"\"command\":68,\"start_ms\":3000,\"response_ms\":3051,"
                        "\"elapsed_ms\":51,\"budget_ms\":50,"
                        "\"accepted\":false,\"reason\":\"late\""));
    assert(strstr(json,"\"command\":69,\"start_ms\":4000,\"response_ms\":4100,"
                        "\"elapsed_ms\":100,\"budget_ms\":50,"
                        "\"accepted\":false,\"reason\":\"no-response\""));
    FILE *out=fopen(path,"w");
    if(!out){perror(path);return 1;}
    assert(fwrite(json,1,(size_t)n,out)==(size_t)n);
    if(fclose(out)){perror(path);return 1;}
    puts("PASS UART/SCIF command timing: 3 accepted, 2 rejected with reasons in uart-latency.json");
    return 0;
}
