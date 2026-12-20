// Pico 2 only. J5 physically arms the switches. No clinical use.
#include <stdio.h>
#include <math.h>
#include "pico/stdlib.h"
#include "hardware/adc.h"
#include "hardware/dma.h"
#include "hardware/pwm.h"
#include "hardware/clocks.h"
#include "scan.h"
enum { WAVE=16, DIS=17, LED=25, N=62500 };
static uint32_t wave[N];
static uint16_t raw[1600], frame[208][200], test[200];
static uint8_t flags[208];
static uint32_t stamps[208];
static int tx,rx;
static uint slice;
static void setup(void) {
    gpio_init(DIS); gpio_put(DIS,1); gpio_set_dir(DIS,GPIO_OUT);
    gpio_init(LED); gpio_set_dir(LED,GPIO_OUT);
    for(int i=0;i<16;i++){gpio_init(i);gpio_set_dir(i,GPIO_OUT);}
    if(clock_get_hz(clk_sys)!=150000000 || clock_get_hz(clk_adc)!=48000000)
        panic("Check system and ADC clocks");
    for(unsigned i=0;i<N;i++)
        wave[i]=300+(int)lround(180*sin(6.283185307179586*(i%250)/250.0));
    slice=pwm_gpio_to_slice_num(WAVE);
    pwm_config pc=pwm_get_default_config();
    pwm_config_set_wrap(&pc,599);
    pwm_init(slice,&pc,false);
    pwm_set_gpio_level(WAVE,300);
    gpio_set_function(WAVE,GPIO_FUNC_PWM);
    pwm_set_enabled(slice,true);
    adc_init(); adc_gpio_init(26); adc_gpio_init(27);
    adc_set_clkdiv(239.0f);
    adc_fifo_setup(true,true,1,true,false);
    tx=dma_claim_unused_channel(true); rx=dma_claim_unused_channel(true);
    dma_channel_config t=dma_channel_get_default_config(tx);
    channel_config_set_transfer_data_size(&t,DMA_SIZE_32);
    channel_config_set_read_increment(&t,true);
    channel_config_set_write_increment(&t,false);
    channel_config_set_dreq(&t,pwm_get_dreq(slice));
    dma_channel_configure(tx,&t,&pwm_hw->slice[slice].cc,wave,N,false);
    dma_channel_config r=dma_channel_get_default_config(rx);
    channel_config_set_transfer_data_size(&r,DMA_SIZE_16);
    channel_config_set_read_increment(&r,false);
    channel_config_set_write_increment(&r,true);
    channel_config_set_dreq(&r,DREQ_ADC);
    dma_channel_configure(rx,&r,raw,&adc_hw->fifo,1600,false);
    sleep_ms(500);
}
static void begin_drive(uint16_t word) {
    gpio_put(DIS,1); gpio_put_masked(0xffffu,word); sleep_us(20);
    gpio_put(DIS,0);
    dma_channel_set_read_addr(tx,wave,true);
    sleep_ms(100);
}
static int capture(uint16_t word,uint16_t *out,uint32_t *stamp) {
    gpio_put_masked(0xff00u,word & 0xff00u);
    sleep_ms(2);
    adc_fifo_drain(); adc_select_input(0); adc_set_round_robin(3);
    adc_hw->fcs |= ADC_FCS_OVER_BITS | ADC_FCS_UNDER_BITS;
    dma_channel_set_write_addr(rx,raw,true);
    *stamp=time_us_32();
    adc_run(true);
    dma_channel_wait_for_finish_blocking(rx);
    adc_run(false);
    while(!(adc_hw->cs & ADC_CS_READY_BITS)) tight_loop_contents();
    int status=fold(raw,out);
    if(adc_hw->fcs & ADC_FCS_OVER_BITS) status|=4;
    if(!dma_channel_is_busy(tx)) status|=8;
    return status;
}
static void end_drive(void) {
    dma_channel_wait_for_finish_blocking(tx);
    pwm_set_gpio_level(WAVE,300); gpio_put(DIS,1);
}
static void emit(uint16_t word,uint32_t time,int err,const uint16_t *bins){
    printf("%04x,%lu,%d",(unsigned)word,(unsigned long)time,err);
    for(int i=0;i<200;i++) printf(",%u",(unsigned)bins[i]);
    printf("\n");
}
int main(void){
    stdio_init_all(); setup();
    unsigned idx=0; bool ready=false;
    for(;;){
        int cmd=getchar_timeout_us(0);
        if(cmd=='t'){
            uint32_t stamp;
            begin_drive(0x2130);
            int err=capture(0x2130,test,&stamp);
            end_drive();
            emit(0x2130,stamp,err,test);
        } else if(cmd=='f'){
            if(ready){
                for(unsigned j=0;j<208;j++){
                    unsigned i=(idx+j)%208;
                    emit(state_word(i),stamps[i],flags[i],frame[i]);
                }
                puts("END");
            } else puts("BUSY");
        } else if(cmd=='s'){
            idx=0;ready=false;
        }
        begin_drive(state_word(idx));
        for(unsigned j=0;j<13;j++){
            unsigned i=idx+j;
            flags[i]=capture(state_word(i),frame[i],&stamps[i]);
        }
        end_drive();
        idx+=13;
        if(idx==208){idx=0;ready=true;}
        gpio_put(LED,(idx/13)&1);
    }
}
