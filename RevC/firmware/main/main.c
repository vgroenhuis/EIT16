// ESP-IDF 5.5+ / ESP32-C5. Engineering bring-up only. Floating passive loads.
#include <string.h>
#include <stdio.h>
#include "sdkconfig.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_timer.h"
#include "esp_rom_sys.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "nvs_flash.h"
#include "lwip/sockets.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#if CONFIG_EIT_FREQ != 1000 && CONFIG_EIT_FREQ != 2000
#error Choose 1000 or 2000 Hz
#endif
enum { DIS=24, LAT=23, SY=8, RA=4, RB=5, SAMPLES=64 };
static spi_device_handle_t a,b,dds,sr;
static QueueHandle_t q;
static volatile bool online;
typedef struct {
    uint32_t magic,seq,us;
    uint16_t hz;
    uint8_t drive,flags;
    uint8_t pair[SAMPLES][60];
} burst;
static burst data;
static unsigned drops;
static void event(void *arg,esp_event_base_t base,int32_t id,void *info){
    if(base==IP_EVENT){online=true;return;}
    if(id==WIFI_EVENT_STA_START||id==WIFI_EVENT_STA_DISCONNECTED){
        online=false;esp_wifi_connect();
    }
}
static void network(void){
    if(!CONFIG_EIT_SSID[0])return;
    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();
    wifi_init_config_t init=WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT,ESP_EVENT_ANY_ID,event,NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT,IP_EVENT_STA_GOT_IP,event,NULL));
    wifi_config_t cfg={0};
    strlcpy((char*)cfg.sta.ssid,CONFIG_EIT_SSID,sizeof(cfg.sta.ssid));
    strlcpy((char*)cfg.sta.password,CONFIG_EIT_KEY,sizeof(cfg.sta.password));
    cfg.sta.threshold.authmode=WIFI_AUTH_WPA2_PSK;
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_band_mode(WIFI_BAND_MODE_5G_ONLY));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA,&cfg));
    ESP_ERROR_CHECK(esp_wifi_start());
}
static void writer(void *unused){
    static burst d;
    uint8_t packet[978];
    int fd=CONFIG_EIT_SSID[0]?socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP):-1;
    struct sockaddr_in dst={.sin_family=AF_INET,.sin_port=htons(5055)};
    dst.sin_addr.s_addr=inet_addr(CONFIG_EIT_DEST);
    for(;;){
        xQueueReceive(q,&d,portMAX_DELAY);
        if(!online){
            if(!(d.seq%16))printf("group %lu flags=%u queue_drops=%u shunt_first=%02x%02x%02x\n",
                (unsigned long)d.seq,d.flags,drops,d.pair[0][54],d.pair[0][55],d.pair[0][56]);
            continue;
        }
        memcpy(packet,&d,16);
        for(int i=0;i<4;i++){
            packet[16]=i;packet[17]=4;
            memcpy(packet+18,&d.pair[16*i],960);
            if(sendto(fd,packet,sizeof(packet),0,(struct sockaddr*)&dst,sizeof(dst))<0)break;
        }
    }
}
static spi_device_handle_t add(int mode,int cs,int hz){
    spi_device_handle_t h;
    spi_device_interface_config_t c={.clock_speed_hz=hz,.mode=mode,.spics_io_num=cs,.queue_size=1,.cs_ena_posttrans=2};
    ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST,&c,&h));return h;
}
static void io(spi_device_handle_t h,const uint8_t *tx,uint8_t *rx,int count){
    spi_transaction_t t={.length=count*8,.tx_buffer=tx,.rx_buffer=rx};
    ESP_ERROR_CHECK(spi_device_polling_transmit(h,&t));
}
static void sine(uint16_t word){
    uint8_t t[2]={word>>8,word&255};io(dds,t,NULL,2);
}
static void setup(void){
    gpio_set_level(DIS,1);gpio_set_direction(DIS,GPIO_MODE_OUTPUT);
    gpio_set_direction(LAT,GPIO_MODE_OUTPUT);gpio_set_level(LAT,0);
    gpio_set_level(SY,1);gpio_set_direction(SY,GPIO_MODE_OUTPUT);
    gpio_set_direction(RA,GPIO_MODE_INPUT);gpio_set_direction(RB,GPIO_MODE_INPUT);
    spi_bus_config_t bus={.mosi_io_num=7,.miso_io_num=2,.sclk_io_num=6,.quadwp_io_num=-1,.quadhd_io_num=-1};
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST,&bus,SPI_DMA_DISABLED));
    a=add(1,10,16000000);b=add(1,9,16000000);
    dds=add(2,0,2000000);sr=add(0,-1,2000000);
    uint32_t f=((uint64_t)CONFIG_EIT_FREQ<<28)/8192000;
    sine(0x2100);sine(0x4000|(f&16383));sine(0x4000|(f>>14));sine(0xc000);sine(0x2000);
    gpio_set_level(SY,0);esp_rom_delay_us(1000);gpio_set_level(SY,1);vTaskDelay(pdMS_TO_TICKS(500));
    // CLOCK: high resolution, 512 OSR, external CMOS clock, internal reference.
    uint8_t w[30]={0x61,0x80,0,0xff,0x8a,0};
    io(a,w,NULL,30);io(b,w,NULL,30);
}
static bool ready(void){
    int64_t until=esp_timer_get_time()+1200;
    while(gpio_get_level(RA)||gpio_get_level(RB))
        if(esp_timer_get_time()>until)return false;
    return true;
}
static void acquire(void){
    static const uint8_t zero[30]={0};
    uint8_t addr=data.drive;
    gpio_set_level(DIS,1);io(sr,&addr,NULL,1);
    gpio_set_level(LAT,1);esp_rom_delay_us(1);gpio_set_level(LAT,0);
    gpio_set_level(DIS,0);
    esp_rom_delay_us(1800);
    // Flush stale conversions, synchronize, discard initial filter outputs.
    for(int j=0;j<2;j++){io(a,zero,NULL,30);io(b,zero,NULL,30);}
    gpio_set_level(SY,0);esp_rom_delay_us(2);gpio_set_level(SY,1);
    int64_t last=0;
    for(int i=-6;i<SAMPLES;i++){
        if(!ready()){data.flags|=1;break;}
        int64_t now=esp_timer_get_time();
        if(i==0)data.us=(uint32_t)now;
        if(i>0&&(now-last<90||now-last>160))data.flags|=2;
        last=now;
        uint8_t *p=data.pair[i<0?0:i];
        io(a,zero,p,30);io(b,zero,p+30,30);
        if(i>=0 && esp_timer_get_time()-now>=120)data.flags|=4;
    }
    gpio_set_level(DIS,1);
}
static void scan(void *arg){
    data.magic=0x43363145;data.hz=CONFIG_EIT_FREQ;
    for(;;){
        unsigned i=data.seq%16;
        data.drive=i|(((i+1)%16)<<4);data.flags=0;
        memset(data.pair,0,sizeof data.pair);
        acquire();
        if(xQueueSend(q,&data,0)!=pdTRUE)drops++;
        data.seq++;
        vTaskDelay(1);
    }
}
void app_main(void){
    setup();network();
    q=xQueueCreate(8,sizeof(burst));configASSERT(q);
    xTaskCreate(writer,"send",6144,NULL,4,NULL);
    xTaskCreate(scan,"sample",6144,NULL,18,NULL);
}
