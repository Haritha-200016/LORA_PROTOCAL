#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/logging/log.h>
#include <zephyr/device.h>
#include <zephyr/drivers/spi.h>
#include "llcc68_driver.h"
#include <zephyr/shell/shell.h>
#include <zephyr/version.h>
#include <ctype.h>
#include <stdlib.h>
#include <zephyr/drivers/uart.h>
#include "radio_driver.h"
#include <zephyr/usb/usb_device.h>
#include <zephyr/usb/usbd.h>
#include <zephyr/drivers/sensor.h>
#include <hal/nrf_ficr.h>
#include <stdio.h>
 
LOG_MODULE_REGISTER(main, LOG_LEVEL_DBG);
 
#define LED_PIN 17
#define DEV_ID 0x0007
#define UID 0xFFFF77C7CC
 
#define INA219_NODE DT_NODELABEL(ina219)
uint16_t p_hdr = 0x0307;
float bat_v;
char *data;
char us[256] = {0};


void print_device_id(void)  
{
    uint32_t id0 = NRF_FICR->DEVICEID[0];
    uint32_t id1 = NRF_FICR->DEVICEID[1];
 
    printf("Device ID: %08X%08X\n", id1, id0);
}
 
 void retx() {
        if ((data[0] & 0x07) == (us[0] & 0x07) && data[1] == us[1])
        {
          LOG_INF("duplicate data received, skipping transmission");
          return;
        }
        else
        {
            strcpy(us, data);
 
            LOG_INF("New data received, transmitting...");
 
            sendData(data);
 
            LOG_INF("Data transmitted: %s", data);
            return;
        }
    }


void ch_hlth ( *data) {
    
   uint64_t   chh;
   memcpy(&chh, &str[2], sizeof(uint64_t));

   chh |= (1ULL << (DEV_ID & 0x3F));
   memcpy(&str[2], &chh, sizeof(uint64_t));
   sendData(data);
   return;
}

uint16_t pld_cnt () {
    p_id = p_id + 0x0100;
    if (p_id > 0x0700) {
        p_id = 0x0100;
    }
    return p_id;
}

uint16_t header_builder ( uint16_t cmd_t, uint16_t pld = pld_cnt()) {
    uint16_t hdr = cmd_t + pld + DEV_ID;
    return hdr;
}
void dev_hlth () {
     char[64] dev_rpt ;
     
}

 
int main(void)
{
    usb_enable(NULL);
 
    /* ================= GPIO ================= */
 
    gpio0 = DEVICE_DT_GET(DT_NODELABEL(gpio0));
 
    if (!device_is_ready(gpio0)) {
        LOG_ERR("GPIO device not ready");
        return 0;
    }
 
    gpio_pin_configure(gpio0, LED_PIN, GPIO_OUTPUT);
 
    /* ================= INA219 ================= */
 
   
 
    /* ================= Console ================= */
 
    dev = DEVICE_DT_GET(DT_CHOSEN(zephyr_console));
 
    if (!device_is_ready(dev)) {
        return 0;
    }
 
    k_sleep(K_SECONDS(2));
 
 
    print_device_id();

    gpio_pin_toggle(gpio0, LED_PIN);
 
    ConfigureLora();
 
    while (true)
    {
        LOG_INF("Waiting to receive data...");
 
        /* ================= RECEIVE ================= */
 
        data = receiveData();
 
        LOG_INF("Data received: %s", data);
 
        /* ===================================================== */
        /* ================= BATTERY MONITOR =================== */
        /* ===================================================== */
        
       
 
        /* ===================================================== */
        switch (data[0] & 0xF0) {
            case 0x00 :
                retx();
                break;
            case 0x10 :
                ch_hlth();
                break;
            case 0x30 :   
                dev_hlth();
                break;
        }
       
    }


    return 0;
}
