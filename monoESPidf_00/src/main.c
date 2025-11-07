#include <stdio.h>
#include <stddef.h>					/* 共通定義							*/
#include <string.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "freertos/queue.h"
// #include "esp_log.h"
// #include "esp_err.h"
// #include "esp_adc/adc_continuous.h"
// #include "driver/gpio.h"
// #include "driver/ledc.h"
// #include "driver/i2c.h"

#include "at_inc.h"					/* インクルードファイル				*/
// #include "i2c-lcd1602.h"

// #include "rom/uart.h"
// #include "smbus.h"
// #include "i2c-lcd1602.h"


const char *TAG = "EXAMPLE";
extern const char url;

union	ADC_T	ADC;					/* ADC情報							*/
struct	HSRAM_T	HSRAM;					/* 高速ＲＡＭ情報					*/
struct	MEAS_T	MEAS;					/* 測定情報							*/

// struct	MTR_T	MTR;					/* 監視情報							*/
union	SYS_T	SYS;					/* システム情報						*/
union	FUNC_T	FUNC;					/* ファンクション情報				*/

// 割り込みイベント用のキュー
extern QueueHandle_t s_gpio_evt_queue;
// static QueueHandle_t s_gpio_evt_queue2 = NULL;
// ADCドライバのハンドル
// adc_continuous_handle_t s_adc_handle = NULL;
// extern i2c_lcd1602_info_t *lcd_info;

// ディープスリープ移行タスク
void deep_sleep_task(void *arg)
{
    uint32_t io_num;
    // キューからボタン押下イベントを待つ
    if (xQueueReceive(s_gpio_evt_queue, &io_num, portMAX_DELAY)) {
        // ESP_LOGI(TAG, "GPIO%d が負エッジで検出されました。ディープスリープ準備開始", io_num);
        // ※ ディープスリープのウェイクアップはext0によるレベル検出で行います。
        gpio_set_level(PIN_47, 0);
        vTaskDelay(pdMS_TO_TICKS(200));  // ログ出力等のために少し待つ
        //     ここでは、ボタンが押されている（LOWになっている）状態でウェイクアップする設定です。
        esp_sleep_enable_ext0_wakeup(KEY_WT, 0);  // 0: LOWレベルでウェイクアップ
        ESP_LOGI(TAG, "ext0ウェイクアップを設定しました。数百ミリ秒待ってからディープスリープに入ります。");
        vTaskDelay(pdMS_TO_TICKS(200));  // ログ出力等のために少し待つ

        ESP_LOGI(TAG, "ディープスリープに入ります");
        esp_deep_sleep_start();
    }
    vTaskDelay(pdMS_TO_TICKS(500));
    vTaskDelete(NULL);  // 念のためタスク終了
    
}

// // ディープスリープ移行タスク
// void deep_sleep(void)
// {

//     // ESP_LOGI(TAG, "GPIO%d が負エッジで検出されました。ディープスリープ準備開始", io_num);
//     // ※ ディープスリープのウェイクアップはext0によるレベル検出で行います。
//     gpio_set_level(PIN_47, 0);
//     vTaskDelay(pdMS_TO_TICKS(200));  // ログ出力等のために少し待つ
//     //     ここでは、ボタンが押されている（LOWになっている）状態でウェイクアップする設定です。
//     esp_sleep_enable_ext0_wakeup(KEY_WT, 0);  // 0: LOWレベルでウェイクアップ
//     ESP_LOGI(TAG, "ext0ウェイクアップを設定しました。数百ミリ秒待ってからディープスリープに入ります。");
//     vTaskDelay(pdMS_TO_TICKS(200));  // ログ出力等のために少し待つ

//     ESP_LOGI(TAG, "ディープスリープに入ります");
//     esp_deep_sleep_start();

// }

void app_main(void)
{
    vTaskDelay(pdMS_TO_TICKS(5000));
    
    //割り込み通知キューを作成
    s_gpio_evt_queue = xQueueCreate(10, sizeof(int));
    // xTaskCreate(deep_sleep_task, "deep_sleep_task", 2048, NULL, 5, NULL);
    
    // LCD_init();
    // ESP_LOGI(TAG, "lcdOK");
    // IMP_GPIO設定
    gpio_init();
    // vTaskDelay(pdMS_TO_TICKS(500));
    ESP_LOGI(TAG, "gpioOK");
    // GPIO割り込み設定 (IO15 負エッジ)
    // setup_gpio_trigger();

    //LCD
    // xTaskCreate(&lcd1602_task, "lcd1602_task", 4096, NULL, 5, NULL);

    // HSRAM.ADC.ucSTS = ADC_IMP;
    HSRAM.ADC.ucSTS = ADC_IMP_5;
    // ADC連続サンプリングドライバ 初期化
    adc_continuous_init();

    // while (1) {
    //     adc_capture();
    // }

    // deep_sleep();


    // タスク起動
    xTaskCreate(weight_capture_task, "adc_capture_task", 8192, NULL, 6, NULL);
}
