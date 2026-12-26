#include <stdlib.h>
#include <string.h>
#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_attr.h"
#include "esp_err.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_io_spi.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_timer.h"
#include "gallery.h"

typedef struct { uint32_t offset; uint16_t w,h; } Photo;
#include "album.h"
#if PRIVATE_ALBUM && (CONFIG_EFUSE_VIRTUAL || !CONFIG_SECURE_BOOT_V2_ENABLED || !CONFIG_SECURE_FLASH_ENCRYPTION_MODE_RELEASE || !CONFIG_SECURE_FLASH_ENC_ENABLED || !CONFIG_SECURE_DISABLE_ROM_DL_MODE || CONFIG_SECURE_BOOT_INSECURE || CONFIG_SECURE_FLASH_UART_BOOTLOADER_ALLOW_ENC)
#error "Private album requires Secure Boot V2, release flash encryption and disabled ROM downloads. Read README before provisioning."
#endif

enum { W=170, H=320, ROWS=16, PREV=0, NEXT=28, BL=25 };
static const int count = sizeof(album)/sizeof(album[0]);
extern const uint8_t pixels[] asm("_binary_gallery_bin_start");
static DMA_ATTR uint8_t stripe[ROWS*W*2];
static SemaphoreHandle_t done;
static esp_lcd_panel_handle_t screen;

static bool sent(esp_lcd_panel_io_handle_t io, esp_lcd_panel_io_event_data_t *event, void *ctx)
{
    (void)io; (void)event; (void)ctx;
    BaseType_t wake = pdFALSE;
    xSemaphoreGiveFromISR(done, &wake);
    return wake == pdTRUE;
}

static void init_display(void)
{
    gpio_config_t keys = {
        .pin_bit_mask=(1ULL<<PREV)|(1ULL<<NEXT), .mode=GPIO_MODE_INPUT,
        .pull_up_en=GPIO_PULLUP_ENABLE
    };
    ESP_ERROR_CHECK(gpio_config(&keys));
    ESP_ERROR_CHECK(gpio_set_direction(BL, GPIO_MODE_OUTPUT));
    ESP_ERROR_CHECK(gpio_set_level(BL,0));
    done = xSemaphoreCreateBinary();
    if (!done) abort();
    spi_bus_config_t bus = {
        .sclk_io_num=7, .mosi_io_num=9, .miso_io_num=-1,
        .quadwp_io_num=-1, .quadhd_io_num=-1, .max_transfer_sz=sizeof(stripe)
    };
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST,&bus,SPI_DMA_CH_AUTO));
    esp_lcd_panel_io_handle_t io;
    esp_lcd_panel_io_spi_config_t cfg = {
        .cs_gpio_num=26, .dc_gpio_num=8, .spi_mode=0,
        .pclk_hz=40000000, .trans_queue_depth=1,
        .lcd_cmd_bits=8, .lcd_param_bits=8, .on_color_trans_done=sent
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(SPI2_HOST,&cfg,&io));
    esp_lcd_panel_dev_config_t panel = {
        .reset_gpio_num=23, .rgb_ele_order=LCD_RGB_ELEMENT_ORDER_RGB, .bits_per_pixel=16
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(io,&panel,&screen));
    ESP_ERROR_CHECK(esp_lcd_panel_reset(screen));
    ESP_ERROR_CHECK(esp_lcd_panel_init(screen));
    ESP_ERROR_CHECK(esp_lcd_panel_invert_color(screen,true));
    ESP_ERROR_CHECK(esp_lcd_panel_set_gap(screen,35,0));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(screen,true));
}

static void draw(const Photo *p, int x, int y)
{
    for (int row=0; row<H; row+=ROWS) {
        for (int j=0; j<ROWS; ++j) {
            const uint8_t *src = pixels+p->offset+2*((y+row+j)*p->w+x);
            memcpy(stripe+j*W*2,src,W*2);
        }
        ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(screen,0,row,W,row+ROWS,stripe));
        if (xSemaphoreTake(done,pdMS_TO_TICKS(500)) != pdTRUE) abort();
    }
}

void app_main(void)
{
    init_display();
    int old=-1, last_pos=-1;
    Gallery gallery={0};
    int64_t start=esp_timer_get_time()/1000;
    for (;;) {
        int64_t now=esp_timer_get_time()/1000;
        if (gallery_input(&gallery, !gpio_get_level(PREV), !gpio_get_level(NEXT),
                          now, PRIMARY_COUNT, count)) start=now;
        int index=gallery.index;
        const Photo *p=&album[index];
        int pos=position((p->w-W)+(p->h-H),now-start);
        if (old!=index || pos!=last_pos) {
            draw(p,p->w>W?pos:0,p->h>H?pos:0);
            if (old<0) ESP_ERROR_CHECK(gpio_set_level(BL,1));
            old=index;
            last_pos=pos;
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
