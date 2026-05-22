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
#include <zephyr/drivers/adc.h>
#include <zephyr/sys/printk.h>

#define ADC_NODE DT_NODELABEL(adc)

LOG_MODULE_REGISTER(main, LOG_LEVEL_DBG);

#define LED_PIN 17
#define DEV_ID 07

/* ================= ADC CONFIG ================= */

/*
   Change ADC_CHANNEL_ID according to your analog pin

   Example for nRF52840:
   AIN0 = 0
   AIN1 = 1
   AIN2 = 2
*/

#define ADC_CHANNEL_ID     0
#define ADC_RESOLUTION     12
#define ADC_GAIN           ADC_GAIN_1_6
#define ADC_REFERENCE      ADC_REF_INTERNAL
#define ADC_ACQUISITION_TIME ADC_ACQ_TIME_DEFAULT

static int16_t sample_buffer;

/* ADC channel configuration */
static struct adc_channel_cfg channel_cfg = {
    .gain             = ADC_GAIN,
    .reference        = ADC_REFERENCE,
    .acquisition_time = ADC_ACQUISITION_TIME,
    .channel_id       = ADC_CHANNEL_ID,
#if defined(CONFIG_ADC_NRFX_SAADC)
    .input_positive   = NRF_SAADC_INPUT_AIN0,
#endif
};

static struct adc_sequence sequence = {
    .channels    = BIT(ADC_CHANNEL_ID),
    .buffer       = &sample_buffer,
    .buffer_size  = sizeof(sample_buffer),
    .resolution   = ADC_RESOLUTION,
};

/* ================================================= */

int main(void)
{
    const struct device *dev;
    const struct device *gpio0;
    const struct device *adc_dev;

    usb_enable(NULL);

    /* GPIO init */
    gpio0 = DEVICE_DT_GET(DT_NODELABEL(gpio0));
    if (!device_is_ready(gpio0)) {
        return 0;
    }

    gpio_pin_configure(gpio0, LED_PIN, GPIO_OUTPUT);

    /* ADC init */
    adc_dev = DEVICE_DT_GET(ADC_NODE);

    if (!device_is_ready(adc_dev)) {
        LOG_ERR("ADC device not ready");
        return 0;
    }

    if (adc_channel_setup(adc_dev, &channel_cfg) < 0) {
        LOG_ERR("ADC channel setup failed");
        return 0;
    }

    /* Console check */
    dev = DEVICE_DT_GET(DT_CHOSEN(zephyr_console));
    if (!device_is_ready(dev)) {
        return 0;
    }

    k_sleep(K_SECONDS(2));

    char *data;
    char us[256];
    bool firstrun = true;

    ConfigureLora();

    while (true)
    {
        LOG_INF("Waiting to receive data...");

        /* RX indication */
        for (int i = 0; i < 5; i++) {
            gpio_pin_toggle(gpio0, LED_PIN);
            k_msleep(200);
        }

        data = receiveData();

        LOG_INF("Data received: %s", data);

        /* ================= BATTERY VOLTAGE READ ================= */

        int ret = adc_read(adc_dev, &sequence);

        if (ret == 0) {

            /*
               Convert raw ADC value to millivolts

               nRF52840 internal reference = 0.6V
               Gain = 1/6

               Full scale = 3.6V
            */

            int32_t mv = sample_buffer;

            mv = mv * 3600 / 4095;

            LOG_INF("Battery Voltage: %d mV", mv);

            printk("Battery Voltage = %d mV\n", mv);
        }
        else {
            LOG_ERR("ADC read failed");
        }

        /* ======================================================= */

        if ((data[0] & 0xF0) == (us[0] & 0xF0))
        {
            LOG_INF("duplicate data received, skipping transmission");
        }
        else
        {
            strcpy(us, data);
            firstrun = false;

            LOG_INF("New data received, transmitting...");

            /* TX indication */
            for (int i = 0; i < 3; i++) {
                gpio_pin_toggle(gpio0, LED_PIN);
                k_msleep(800);
            }

            k_sleep(K_SECONDS(5));

            sendData(data);

            LOG_INF("Data transmitted: %s", data);
        }
    }

    return 0;
}