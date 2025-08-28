#include	"at_inc.h"					/* インクルードファイル				*/
// #include "hal/ledc_ll.h"       // LL API 定義
// #include "soc/ledc_struct.h"  // LEDC レジスタ定義と LEDC 変数


QueueHandle_t s_gpio_evt_queue = NULL;

// ----------------------------------------------------------------------
//  GPIO割り込みハンドラ (ISR)
//  ここでは軽量処理のみ。Queueに通知する。
static void IRAM_ATTR gpio_isr_handler(void* arg)
{
    // 負エッジ割り込みを捉えたら、タスクに通知
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    int dummy = 0;
    xQueueSendFromISR(s_gpio_evt_queue, &dummy, &xHigherPriorityTaskWoken);

    // コンテキスト切り替え (必要なら)
    if (xHigherPriorityTaskWoken == pdTRUE) {
        portYIELD_FROM_ISR();
    }
}

static void IRAM_ATTR gpio_isr_handler1(void* arg)
{
    // 負エッジ割り込みを捉えたら、タスクに通知
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    int dummy = 1;
    xQueueSendFromISR(s_gpio_evt_queue, &dummy, &xHigherPriorityTaskWoken);

    // コンテキスト切り替え (必要なら)
    if (xHigherPriorityTaskWoken == pdTRUE) {
        portYIELD_FROM_ISR();
    }
}

static void IRAM_ATTR gpio_isr_handler2(void* arg)
{
    // 負エッジ割り込みを捉えたら、タスクに通知
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    int dummy = 2;
    xQueueSendFromISR(s_gpio_evt_queue, &dummy, &xHigherPriorityTaskWoken);

    // コンテキスト切り替え (必要なら)
    if (xHigherPriorityTaskWoken == pdTRUE) {
        portYIELD_FROM_ISR();
    }
}

static void IRAM_ATTR gpio_isr_handler3(void* arg)
{
    // 負エッジ割り込みを捉えたら、タスクに通知
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    int dummy = 3;
    xQueueSendFromISR(s_gpio_evt_queue, &dummy, &xHigherPriorityTaskWoken);


    // コンテキスト切り替え (必要なら)
    if (xHigherPriorityTaskWoken == pdTRUE) {
        portYIELD_FROM_ISR();
    }
}
static void IRAM_ATTR gpio_isr_handler4(void* arg)
{
    // 負エッジ割り込みを捉えたら、タスクに通知
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    int dummy = 4;
    xQueueSendFromISR(s_gpio_evt_queue, &dummy, &xHigherPriorityTaskWoken);

    // コンテキスト切り替え (必要なら)
    if (xHigherPriorityTaskWoken == pdTRUE) {
        portYIELD_FROM_ISR();
    }
}

static void IRAM_ATTR gpio_isr_handler5(void* arg)
{
    // 負エッジ割り込みを捉えたら、タスクに通知
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    int dummy = 5;
    xQueueSendFromISR(s_gpio_evt_queue, &dummy, &xHigherPriorityTaskWoken);


    // コンテキスト切り替え (必要なら)
    if (xHigherPriorityTaskWoken == pdTRUE) {
        portYIELD_FROM_ISR();
    }
}
// ----------------------------------------------------------------------
//  GPIO設定
void gpio_init(void)
{
    // ESP_LOGI(TAG, "Configuring static GPIO outputs...");

    // GPIO を出力設定
    //    ピンをまとめて設定するために pin_bit_mask を使用
    // uint64_t pin_mask = (1ULL << PIN_39) | (1ULL << PIN_40) | (1ULL << PIN_42) | (1ULL << PIN_47);
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << PIN_39) | (1ULL << PIN_40) | (1ULL << PIN_42) | (1ULL << PIN_47),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    ESP_ERROR_CHECK(gpio_config(&io_conf));

    // gpio_config_t exio_conf = {
    //     .intr_type = GPIO_INTR_NEGEDGE,   // 負エッジ割り込み
    //     .mode = GPIO_MODE_INPUT,
    //     .pin_bit_mask = (1ULL << 35),
    //     .pull_up_en = GPIO_PULLUP_ENABLE,   // 内部プルアップを有効に（ボタン押下でLOWになる前提）
    //     .pull_down_en = GPIO_PULLDOWN_DISABLE,
    // };
    // gpio_config(&exio_conf);

    //--------------------------------------------------------------------------------------
    //  割り込みキー設定
    gpio_config_t isr_io_conf = {
        .intr_type = GPIO_INTR_NEGEDGE,           // 負エッジ
        .pin_bit_mask = (1ULL << KEY_WT) | (1ULL << KEY_DOWN) | (1ULL << KEY_RIGHT) | (1ULL << KEY_UP) | (1ULL << KEY_MENU) | (1ULL << KEY_LEFT),   
        .mode = GPIO_MODE_INPUT,                  // 入力
        .pull_up_en = false,
        .pull_down_en = false
    };
    ESP_ERROR_CHECK(gpio_config(&isr_io_conf));

    //  ISRサービスのインストール
    ESP_ERROR_CHECK(gpio_install_isr_service(0));

    //  ハンドラを登録
    ESP_ERROR_CHECK(gpio_isr_handler_add(KEY_WT, gpio_isr_handler, NULL));
    ESP_ERROR_CHECK(gpio_isr_handler_add(KEY_DOWN, gpio_isr_handler1, NULL));
    ESP_ERROR_CHECK(gpio_isr_handler_add(KEY_RIGHT, gpio_isr_handler2, NULL));
    ESP_ERROR_CHECK(gpio_isr_handler_add(KEY_UP, gpio_isr_handler3, NULL));
    ESP_ERROR_CHECK(gpio_isr_handler_add(KEY_MENU, gpio_isr_handler4, NULL));
    ESP_ERROR_CHECK(gpio_isr_handler_add(KEY_LEFT, gpio_isr_handler5, NULL));

    //--------------------------------------------------------------------------------------    
    // 4) LEDC (PWM) で IO41 に 4MHz 出力する設定
    //    注: 4MHz はかなり高い周波数で安定しない場合があります。
    // 4-1) LEDC タイマー設定
    ledc_timer_config_t ledc_timer = {
        .speed_mode       = LEDC_TIMER_SPEED_MODE, // HIGH_SPEED_MODE
        .timer_num        = LEDC_TIMER_NUM,
        .duty_resolution  = LEDC_TIMER_2_BIT,      // 2ビット分解能
        .freq_hz          = PWM_FREQ_HZ,          // 4MHzターゲット
        .clk_cfg          = LEDC_AUTO_CLK         // ESP32-S3 では自動選択
    };
    esp_err_t err = ledc_timer_config(&ledc_timer);
    // if (err != ESP_OK) {
    //     ESP_LOGE(TAG, "ledc_timer_config failed, err=%s", esp_err_to_name(err));
    // }

    // 4-2) LEDC チャネル設定
    ledc_channel_config_t ledc_channel_cfg = {
        .gpio_num       = PIN_4MHZ,
        .speed_mode     = LEDC_TIMER_SPEED_MODE,
        .channel        = LEDC_CHANNEL,
        .timer_sel      = LEDC_TIMER_NUM,
        .duty           = 2,  // 2bit 分解能の場合 半分が2
        .hpoint         = 0,
        .intr_type      = LEDC_INTR_DISABLE
    };
    err = ledc_channel_config(&ledc_channel_cfg);
    // if (err != ESP_OK) {
    //     ESP_LOGE(TAG, "ledc_channel_config failed, err=%s", esp_err_to_name(err));
    // }

    /* LEDC タイマ・チャネル設定後に一旦停止 */
    ledc_timer_pause(LEDC_TIMER_SPEED_MODE, LEDC_TIMER_NUM);

    /* 必要なら位相 0 リセット（PWM を確実に 0→1 で始めたい場合） */
    ledc_timer_rst(LEDC_TIMER_SPEED_MODE, LEDC_TIMER_NUM);




    // ESP_LOGI(TAG, "LEDC (4MHz) configured. IO41 should now toggle at ~4MHz.");

    // 2) IO39, IO40 を Low 出力
    gpio_set_level(PIN_39, 0);
    gpio_set_level(PIN_40, 0);

    // 3) IO42 を High 出力
    gpio_set_level(PIN_42, 0);
    gpio_set_level(PIN_47, 0);

}

// static void ledc_timer_reset(ledc_mode_t speed_mode, ledc_timer_t timer_sel)
// {
//     // 1) タイマーを一旦停止
//     ledc_timer_pause(speed_mode, timer_sel);

//     // 2) タイマーのリセットビットを立てて→下ろす (内部カウンタをクリア)
//     if (speed_mode == LEDC_LOW_SPEED_MODE) {
//         LEDC.timer_group[0].timer[timer_sel].conf.timer_rst = 1;
//         LEDC.timer_group[0].timer[timer_sel].conf.timer_rst = 0;
//     } else {
//         LEDC.timer_group[1].timer[timer_sel].conf.timer_rst = 1;
//         LEDC.timer_group[1].timer[timer_sel].conf.timer_rst = 0;
//     }

//     // 3) タイマーを再開
//     ledc_timer_resume(speed_mode, timer_sel);
// }
