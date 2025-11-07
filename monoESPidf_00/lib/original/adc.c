#include	"at_inc.h"					/* インクルードファイル				*/
#include <string.h>

#include "esp_log.h"
#include "freertos/task.h"
#include "esp_adc/adc_continuous.h"
#include "freertos/FreeRTOS.h"

#include "driver/gptimer.h"
#include "hal/adc_hal.h"     // LL
#include "soc/gpio_reg.h" 

#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"

// #include "hal/ledc_ll.h"       // LL API 定義
// #include "soc/ledc_struct.h"  // LEDC レジスタ定義と LEDC 変数

// static bool use_this_frame = false;   // 片方のバンクを無視する用

#define ADC_VFS_MV   3000
#define ADC_MAX_CODE 4095

extern const char *TAG;
extern const char url;
adc_continuous_handle_t s_adc_handle;
extern QueueHandle_t s_gpio_evt_queue;

static adc_cali_handle_t s_adc_cali = NULL;   // ユニット×減衰×bit幅で1つ

static gptimer_handle_t gptimer;


static inline void IRAM_ATTR gpio_fast_set_high(uint32_t gpio_num)
{
    if (gpio_num < 32) {
        REG_WRITE(GPIO_OUT_W1TS_REG, 1UL << gpio_num);           // GPIO0‑31
    } else {
        REG_WRITE(GPIO_OUT1_W1TS_REG, 1UL << (gpio_num - 32));   // GPIO32‑63
    }
}

//タイマー割り込みでタイミングを合わせて、正弦波生成とADC開始のタイミングを合わせる
static bool IRAM_ATTR on_timer_alarm(gptimer_handle_t timer,
                                     const gptimer_alarm_event_data_t *edata,
                                     void *user_ctx)
{
    ledc_timer_resume(LEDC_TIMER_SPEED_MODE, LEDC_TIMER_NUM);
    gpio_fast_set_high(PIN_42);  // GPIO High（最小ジッタ）        
    // gpio_set_level(PIN_42, 1);
    adc_hal_digi_enable(true);        // ② ADC デジタル部を有効
    // adc_hal_digi_connect(true);       //    DMA へ流し始める

    // ノンブロッキング & IRAMだけを呼ぶ。ログ禁止。
    return true; // trueで再スケジュールを要求（IDF仕様）
}

void timer_init(void)
{
    gptimer_config_t cfg = {
        .clk_src       = GPTIMER_CLK_SRC_APB,
        .direction     = GPTIMER_COUNT_UP,
        .resolution_hz = 40 * 1000 * 1000,   // 40MHz
    };
    ESP_ERROR_CHECK(gptimer_new_timer(&cfg, &gptimer));

    gptimer_event_callbacks_t cbs = {
        .on_alarm = on_timer_alarm,
    };
    ESP_ERROR_CHECK(gptimer_register_event_callbacks(gptimer, &cbs, NULL));

    gptimer_alarm_config_t alarm = {
        .alarm_count = 500,                 // 12.5us
        .reload_count = 0,
        .flags.auto_reload_on_alarm = false,
    };
    ESP_ERROR_CHECK(gptimer_set_alarm_action(gptimer, &alarm));
    ESP_ERROR_CHECK(gptimer_enable(gptimer));
}

// ----------------------------------------------------------------------
// ADC連続サンプリングドライバを初期化
void adc_continuous_init(void)
{
    // 1) Handle用の設定
    adc_continuous_handle_cfg_t handle_cfg = {
        .max_store_buf_size = ADC_IMP_STORE_MAX * IMP_DATA_NUM * 4,     // DMAバッファサイズ(要調整)
        .conv_frame_size = ADC_IMP_STORE_MAX * IMP_DATA_NUM,         // 一度に読み取るフレームサイズ(要調整)
    };
    ESP_ERROR_CHECK(adc_continuous_new_handle(&handle_cfg, &s_adc_handle));

    // 2) チャネル設定
    adc_continuous_config_t config = {0};
    if (HSRAM.ADC.ucSTS == ADC_IMP){
        config.sample_freq_hz = EXAMPLE_SAMPLE_FREQ;     // 連続サンプリング周波数(目標値)
    }else {
        config.sample_freq_hz = EXAMPLE_SAMPLE_FREQ_5Hz;     // 連続サンプリング周波数(目標値)
    }
    config.conv_mode = ADC_CONV_SINGLE_UNIT_1;
    config.format = ADC_DIGI_OUTPUT_FORMAT_TYPE2;

    // 連続サンプリングで使用するチャネル配列 (ここでは1つだけ)
    adc_digi_pattern_config_t pattern = {0};
    pattern.unit = 0;   // ADC1 => "0" (ADC_UNIT_2は index=1)
    pattern.channel = 8;//EXAMPLE_ADC_CHANNEL; // 9→IO10　8→IO9？
    pattern.bit_width = SOC_ADC_DIGI_MAX_BITWIDTH; // 12bit
    pattern.atten = ADC_ATTEN_DB_12; // 入力ATTENを12dBに (必要に応じてDB_11などに)

    config.pattern_num = 1;
    config.adc_pattern = &pattern;
    

    ESP_ERROR_CHECK(adc_continuous_config(s_adc_handle, &config));

    adc_cali_curve_fitting_config_t cfg = {
        .unit_id  = ADC_UNIT_1,
        .atten    = pattern.atten,
        .bitwidth = pattern.bit_width,              // ADC_BITWIDTH_DEFAULT でもOK
    };
    ESP_ERROR_CHECK(adc_cali_create_scheme_curve_fitting(&cfg, &s_adc_cali));

}

static inline uint16_t adc_code_from_raw_cali(adc_cali_handle_t h, uint16_t raw)
{
    int mv = 0;
    if (adc_cali_raw_to_voltage(h, raw, &mv) != ESP_OK) return 0;  // 失敗時の扱いは任意
    if (mv < 0) mv = 0;
    if (mv > ADC_VFS_MV) mv = ADC_VFS_MV;                          // クリップ
    // 0..VFS[mV] → 0..4095 を整数でスケーリング（丸め込み）
    return (uint16_t)(((uint64_t)mv * ADC_MAX_CODE + (ADC_VFS_MV/2)) / ADC_VFS_MV);
}

// ディープスリープ移行タスク
void deep_sleep(void)
{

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


void imp_calib(void)
{
    FUNC.ADJ.CALB.IMP[IMP_BASE_H][IMP_OBJ_IN].lIM =     -661023;
    FUNC.ADJ.CALB.IMP[IMP_BASE_H][IMP_OBJ_IN].lRE =     -190809;
    FUNC.ADJ.CALB.IMP[IMP_BASE_H][IMP_OBJ_OUT].lIM =    -645542;
    FUNC.ADJ.CALB.IMP[IMP_BASE_H][IMP_OBJ_OUT].lRE =    -188594;
    FUNC.ADJ.CALB.IMP[IMP_BASE_L][IMP_OBJ_IN].lIM =     -660509;
    FUNC.ADJ.CALB.IMP[IMP_BASE_L][IMP_OBJ_IN].lRE =     -199823;
    FUNC.ADJ.CALB.IMP[IMP_BASE_L][IMP_OBJ_OUT].lIM =    -162825;
    FUNC.ADJ.CALB.IMP[IMP_BASE_L][IMP_OBJ_OUT].lRE =    -49872;
    AdjImp(&SYS.INF.IMPCALB,
							&FUNC.ADJ.CALB.IMP[IMP_BASE_H][IMP_OBJ_IN],
							&FUNC.ADJ.CALB.IMP[IMP_BASE_L][IMP_OBJ_IN]);

    FUNC.ADJ.CALB.IMP[IMP_BASE_H][IMP_OBJ_IN].lIM =     314849;
    FUNC.ADJ.CALB.IMP[IMP_BASE_H][IMP_OBJ_IN].lRE =     148016;
    FUNC.ADJ.CALB.IMP[IMP_BASE_H][IMP_OBJ_OUT].lIM =    307991;
    FUNC.ADJ.CALB.IMP[IMP_BASE_H][IMP_OBJ_OUT].lRE =    144635;
    FUNC.ADJ.CALB.IMP[IMP_BASE_L][IMP_OBJ_IN].lIM =     315714;
    FUNC.ADJ.CALB.IMP[IMP_BASE_L][IMP_OBJ_IN].lRE =     148540;
    FUNC.ADJ.CALB.IMP[IMP_BASE_L][IMP_OBJ_OUT].lIM =    76756;
    FUNC.ADJ.CALB.IMP[IMP_BASE_L][IMP_OBJ_OUT].lRE =    36035;
    AdjImp(&SYS.INF.IMPCALB_5,
                            &FUNC.ADJ.CALB.IMP[IMP_BASE_H][IMP_OBJ_IN],
                            &FUNC.ADJ.CALB.IMP[IMP_BASE_L][IMP_OBJ_IN]);

    SYS.INF.IMPCONV.usCOEFA = IMPCOEF_CR_DEF;
    SYS.INF.IMPCONV.sCOEFB = IMPCOEF_CX_DEF;
    SYS.INF.IMPCONV_5.usCOEFA = IMPCOEF_CR_DEF_5;
    SYS.INF.IMPCONV_5.sCOEFB = IMPCOEF_CX_DEF_5;
    SYS.INF.IMPCALB.sCR = SYS.INF.IMPCALB.sCR;
    SYS.INF.IMPCALB.sCX = SYS.INF.IMPCALB.sCX;
    SYS.INF.IMPCALB.sOSR = SYS.INF.IMPCALB.sOSR;
    SYS.INF.IMPCALB.sOSX = SYS.INF.IMPCALB.sOSX;

    SYS.INF.ucIMPCONVSTS = ON;
}

//3点調整。ADCの補正で不要となった
void imp_calib_3point(void)
{
    //50khz
    FUNC.ADJ.CALB.IMP[IMP_BASE_H][IMP_OBJ_IN].lIM = -413470;
    FUNC.ADJ.CALB.IMP[IMP_BASE_H][IMP_OBJ_IN].lRE = 110000;
    FUNC.ADJ.CALB.IMP[IMP_BASE_H][IMP_OBJ_OUT].lIM = -808981;
    FUNC.ADJ.CALB.IMP[IMP_BASE_H][IMP_OBJ_OUT].lRE = 210986;

    FUNC.ADJ.CALB.IMP[IMP_BASE_M][IMP_OBJ_IN].lIM = -417009;
    FUNC.ADJ.CALB.IMP[IMP_BASE_M][IMP_OBJ_IN].lRE = 99024;
    FUNC.ADJ.CALB.IMP[IMP_BASE_M][IMP_OBJ_OUT].lIM = -604363;
    FUNC.ADJ.CALB.IMP[IMP_BASE_M][IMP_OBJ_OUT].lRE = 141089;
    FUNC.ADJ.Z_600orm_50k =  GetImpZ(FUNC.ADJ.CALB.IMP[IMP_BASE_M][IMP_OBJ_OUT].lIM, FUNC.ADJ.CALB.IMP[IMP_BASE_M][IMP_OBJ_OUT].lRE)/GetImpZ(FUNC.ADJ.CALB.IMP[IMP_BASE_M][IMP_OBJ_IN].lIM, FUNC.ADJ.CALB.IMP[IMP_BASE_M][IMP_OBJ_IN].lRE);

    FUNC.ADJ.CALB.IMP[IMP_BASE_L][IMP_OBJ_IN].lIM = -417425;
    FUNC.ADJ.CALB.IMP[IMP_BASE_L][IMP_OBJ_IN].lRE = 98352;
    FUNC.ADJ.CALB.IMP[IMP_BASE_L][IMP_OBJ_OUT].lIM = -201578;
    FUNC.ADJ.CALB.IMP[IMP_BASE_L][IMP_OBJ_OUT].lRE = 45933;

    //2区間直線補正
    // AdjImp_3point(&SYS.INF.IMPCALB_L,&SYS.INF.IMPCALB_H,
	// 						&FUNC.ADJ.CALB.IMP[IMP_BASE_H][IMP_OBJ_IN],
    //                         &FUNC.ADJ.CALB.IMP[IMP_BASE_M][IMP_OBJ_IN],
	// 						&FUNC.ADJ.CALB.IMP[IMP_BASE_L][IMP_OBJ_IN]);

    //2次曲線補正
    AdjImp_3pointQuad(&SYS.INF.IMPCALB,
							&FUNC.ADJ.CALB.IMP[IMP_BASE_H][IMP_OBJ_IN],
                            &FUNC.ADJ.CALB.IMP[IMP_BASE_M][IMP_OBJ_IN],
							&FUNC.ADJ.CALB.IMP[IMP_BASE_L][IMP_OBJ_IN]);

    SYS.INF.IMPCONV.usCOEFA = IMPCOEF_CR_DEF;
    SYS.INF.IMPCONV.sCOEFB = IMPCOEF_CX_DEF;
    SYS.INF.IMPCONV_5.usCOEFA = IMPCOEF_CR_DEF_5;
    SYS.INF.IMPCONV_5.sCOEFB = IMPCOEF_CX_DEF_5;

    SYS.INF.ucIMPCONVSTS = ON;
}


// ----------------------------------------------------------------------
//  トリガを待って => 連続サンプリング160回 => 結果出力 => 停止
void weight_capture_task(void *arg)
{
    // long a;
    // long b;
    // long c;
    // long d;
    int offset = 4;
    int total_samples = 400;
    int decimation = 6;
    // float R;
    // float X;
    // float Z;
    // adc_continuous_evt_data_t info;

   
    ESP_LOGI(TAG, "adc_capture_task start");

    int sample_index = 0;

    char	cRet;						/* リターンコード					*/
    ESP_LOGI(TAG, "lin = %i", (int)(SYS.INF.sLIN));
    ESP_LOGI(TAG, "span = %i", (int)(SYS.INF.usSPAN));
    MEAS.ulWEIT= 30884;            //150-0 実測値
    FUNC.ADJ.CALB.WT.usMIN = 30000;//150-0 理論値
    FUNC.ADJ.CALB.WT.usMAX = 30884;//150-0 実測値 今回は使わず
    FUNC.ADJ.CALB.WT.us3P  = 5089; //25-0  実測値
    FUNC.ADJ.CALB.WT.usHALF= 15209;//75-0  実測値
    FUNC.ADJ.CALB.WT.usALL = 30884;//150-0 実測値
    cRet = CalbWt();

    // //無理やり計算
    // int i;
    // MEAS.ulZERO = 16596;
    // ESP_LOGI(TAG, "0point = %i", (int)(MEAS.ulZERO));
    // HSRAM.ADC.WT.ulDATA= 4337;
    // for (i=0;i<30;i++)MeasWt();
    // ESP_LOGI(TAG, "25kg = %i", (int)(MEAS.ulWEIT));
    // HSRAM.ADC.WT.ulDATA= 5349;
    // for (i=0;i<30;i++)MeasWt();
    // ESP_LOGI(TAG, "50kg = %i", (int)(MEAS.ulWEIT));
    // HSRAM.ADC.WT.ulDATA= 6361;
    // for (i=0;i<30;i++)MeasWt();
    // ESP_LOGI(TAG, "75kg = %i", (int)(MEAS.ulWEIT));
    // HSRAM.ADC.WT.ulDATA= 7391;
    // for (i=0;i<30;i++)MeasWt();
    // ESP_LOGI(TAG, "100kg = %i", (int)(MEAS.ulWEIT));
    // HSRAM.ADC.WT.ulDATA= 8437;
    // for (i=0;i<30;i++)MeasWt();
    // ESP_LOGI(TAG, "125kg = %i", (int)(MEAS.ulWEIT));
    // HSRAM.ADC.WT.ulDATA= 9496;
    // for (i=0;i<30;i++)MeasWt();
    // ESP_LOGI(TAG, "150kg = %i", (int)(MEAS.ulWEIT));
    // HSRAM.ADC.WT.ulDATA= 10762;
    // for (i=0;i<30;i++)MeasWt();
    // ESP_LOGI(TAG, "180kg = %i", (int)(MEAS.ulWEIT));
    

    // cRet = CalbWtLin();
    // ESP_LOGI(TAG, "ret1 = %d", (int)cRet);
    // cRet = CalbWtSpan();
    // ESP_LOGI(TAG, "ret2 = %d", (int)cRet);
    // CalbWt3p();
    
    MEAS.ulWEIT= 0;
    ESP_LOGI(TAG, "ret = %d", (int)cRet);
    ESP_LOGI(TAG, "lin = %i", (int)(SYS.INF.sLIN));
    ESP_LOGI(TAG, "span = %i", (int)(SYS.INF.usSPAN));
    // char urlFinal[250];
    vTaskDelay(pdMS_TO_TICKS(1000));
    // gpio_set_level(PIN_47, 1);
    // ESP_ERROR_CHECK(adc_continuous_start(s_adc_handle));
    // gpio_set_level(PIN_42, 1); //NT1000スタート時の波形の位相は初期化される
    // gpio_set_level(PIN_47, 0);
    while (1) {
        
            gpio_set_level(PIN_47, 1);  //アナログ電源ON→少し待つ
            timer_init();
            vTaskDelay(pdMS_TO_TICKS(2000));


            adc_continuous_start(s_adc_handle);   // ドライバ側フラグを true にする
            adc_hal_digi_enable(false);                            // ハード側をすぐ OFF
            adc_continuous_flush_pool(s_adc_handle);
            adc_hal_digi_reset();
            // adc_hal_digi_connect(false);                           //     （DMA も切る）


            // 同時起動
            gptimer_start(gptimer);
            vTaskDelay(pdMS_TO_TICKS(3000));

            // /* -------- 割り込み禁止開始 -------- */
            // // portENTER_CRITICAL(&sync_mux);
            

            // vTaskDelay(pdMS_TO_TICKS(1000));
            // adc_continuous_start(s_adc_handle); //ここ起動が位相がそろう。理由は謎
            
            // gpio_set_level(PIN_42, 1); //NT1000スタート時の波形の位相は初期化される

            /* -------- 割り込み禁止終了 -------- */
            // portEXIT_CRITICAL(&sync_mux);


            // 必要なら20µs×200=約4ms程度で終了する想定(誤差あり)
            // 読み取り用バッファ
            uint8_t result_buffer[2048];
            // int start_offset = 0;

            // LCD_3num(8888, 8888, 8888);

            //0点
            int cycle = 0;
            int mv = 0;
            MEAS.ucOBJ = 0;
            MEAS.ucSTBCNT = 0;
            MEAS.ucAVGCNT = 0;
            MeasImpInit();
            MeasWtInit();
            // gpio_set_level(PIN_42, 1);
            
            memset(&ADC.IMP.STORE, (uchar)0, sizeof(struct ADC_IMP_STORE_T));
            // 初期データをフラッシュ（読み取って捨てる）
            while (cycle < 5) {
                uint32_t flush_ret_num = 0;
                esp_err_t flush_ret = adc_continuous_read(
                    s_adc_handle,
                    result_buffer,
                    sizeof(result_buffer),
                    &flush_ret_num,
                    100 // タイムアウト [ms]
                );
                if (flush_ret == ESP_OK && flush_ret_num > 0) {
                    // ESP_LOGI(TAG, "Initial ADC data flushed");
                } else if (flush_ret == ESP_ERR_TIMEOUT) {
                    ESP_LOGW(TAG, "Initial ADC flush read timeout");
                } else {
                    ESP_LOGE(TAG, "ADC flush read error: %s", esp_err_to_name(flush_ret));
                    // 必要に応じてエラーハンドリング
                }
                cycle++;
            }
            // total 200サンプル (25 x 8バースト)

            memset(ADC.IMP.SUM.ulDATA, 0, sizeof(ADC.IMP.SUM.ulDATA));
            while (!MEAS.ulZERO) {
                sample_index = 0;
                float result = 0;
                while (sample_index < total_samples) {
                    uint32_t ret_num = 0;
                    esp_err_t ret = adc_continuous_read(
                        s_adc_handle,
                        result_buffer,
                        ADC_IMP_STORE_MAX * IMP_DATA_NUM,
                        &ret_num,
                        1000 // timeout [ms]
                    );
                    if (ret == ESP_OK && ret_num > 0) {
                        // NORMALフォーマット: 1サンプル4バイト
                        //  下位2バイト: RAW (12bit)
                        //  上位バイト: channel etc.
                        int idx = 0;
                                             
                        while (idx < ret_num && sample_index < total_samples) {
                            uint16_t raw_val = result_buffer[idx] |
                                            (result_buffer[idx+1] << 8);
                            raw_val &= 0x0FFF; 
                            // channel = result_buffer[idx+2]; など
                            // sample_data[sample_index] = ((raw_val>>= 4) & 0xFFF); // 12bit 2bitつぶし
                            adc_cali_raw_to_voltage(s_adc_cali, raw_val, &mv); //直線性補正
                            // sample_data[0] = mv;
                            // sample_data[sample_index] = ((mv>>= 2) & 0xFFF);
                            // sample_data[sample_index] = (raw_val & 0xFFF) ; // 12bit
                            result += mv;
                            sample_index++; 

                            idx += offset; // 次へ
                        }
                        
                        
                    } else if (ret == ESP_ERR_TIMEOUT) {
                        ESP_LOGW(TAG, "adc_continuous_read timeout");
                        break;
                    } else {
                        ESP_LOGE(TAG, "adc_continuous_read error: %s", esp_err_to_name(ret));
                        break;
                    }

                }
                // for (int i = 0; i < total_samples; i++) {
                //    ESP_LOGI(TAG, "sample[%03d] = %lu", i, sample_data[i]);
                // }

                // for (int i = 0; i < IMP_DATA_NUM; i++) {
                //    result += ADC.IMP.SUM.ulDATA[i];
                // }
                HSRAM.ADC.WT.ulDATA = result/(total_samples/decimation);
                // MeasImp();
                
                MeasWt();
                ESP_LOGI(TAG, "count = %i", (int)(MEAS.ulWEIT)); 
                // ESP_LOGI(TAG, "lIM = %ld, lRE = %ld", ADC.IMP.THIS[MEAS.ucOBJ].lIM, ADC.IMP.THIS[MEAS.ucOBJ].lRE); 
            }
            // ESP_LOGI(TAG, "lIM = %ld, lRE = %ld, ZZZ = %ld", a, b, GetImpZ(a, b)); 
            // for (int i = 0; i < total_samples; i++) {
            //     ESP_LOGI(TAG, "sample[%03d] = %d", i, sample_data[i]);
            // }
            ESP_LOGI(TAG, "0point = %i", (int)(MEAS.ulZERO));
            // LCD_3num(0, 0, 0);

            //測定
            MEAS.ucOBJ = 1;
            MEAS.ucSTBCNT = 0;
            MEAS.ucAVGCNT = 0;
            
            MeasImpInit();
            // 初期データをフラッシュ（読み取って捨てる）
            cycle = 0;
            while (cycle < 5) {
                uint32_t flush_ret_num = 0;
                esp_err_t flush_ret = adc_continuous_read(
                    s_adc_handle,
                    result_buffer,
                    sizeof(result_buffer),
                    &flush_ret_num,
                    100 // タイムアウト [ms]
                );
                if (flush_ret == ESP_OK && flush_ret_num > 0) {
                    // ESP_LOGI(TAG, "Initial ADC data flushed");
                } else if (flush_ret == ESP_ERR_TIMEOUT) {
                    ESP_LOGW(TAG, "Initial ADC flush read timeout");
                } else {
                    ESP_LOGE(TAG, "ADC flush read error: %s", esp_err_to_name(flush_ret));
                    // 必要に応じてエラーハンドリング
                }
                cycle++;
            }
            // total 200サンプル (25 x 8バースト)

            cycle = 0;
            memset(ADC.IMP.SUM.ulDATA, 0, sizeof(ADC.IMP.SUM.ulDATA));
            int gpio_num;
            while (1) {
                if (xQueueReceive(s_gpio_evt_queue, &gpio_num, 0) == pdTRUE) {
                    ESP_LOGI(TAG, "key pressed on GPIO %d → break", gpio_num);
                    break;
                }
                sample_index = 0;
                float result = 0;
                while (sample_index < total_samples) {
                    uint32_t ret_num = 0;
                    esp_err_t ret = adc_continuous_read(
                        s_adc_handle,
                        result_buffer,
                        ADC_IMP_STORE_MAX * IMP_DATA_NUM,
                        &ret_num,
                        1000 // timeout [ms]
                    );
                    if (ret == ESP_OK && ret_num > 0) {
                        // NORMALフォーマット: 1サンプル4バイト
                        //  下位2バイト: RAW (12bit)
                        //  上位バイト: channel etc.
                        int idx = 0;
                                             
                        while (idx < ret_num && sample_index < total_samples) {
                            uint16_t raw_val = result_buffer[idx] |
                                            (result_buffer[idx+1] << 8);
                            raw_val &= 0x0FFF; 
                            // channel = result_buffer[idx+2]; など
                            // sample_data[sample_index] = ((raw_val>>= 4) & 0xFFF); // 12bit 2bitつぶし
                            adc_cali_raw_to_voltage(s_adc_cali, raw_val, &mv); //直線性補正
                            // sample_data[0] = mv;
                            // sample_data[sample_index] = ((mv>>= 2) & 0xFFF);
                            // sample_data[sample_index] = (raw_val & 0xFFF) ; // 12bit
                            result += mv;
                            sample_index++; 

                            idx += offset; // 次へ
                        }
                        
                        
                    } else if (ret == ESP_ERR_TIMEOUT) {
                        ESP_LOGW(TAG, "adc_continuous_read timeout");
                        break;
                    } else {
                        ESP_LOGE(TAG, "adc_continuous_read error: %s", esp_err_to_name(ret));
                        break;
                    }

                }
                // for (int i = 0; i < total_samples; i++) {
                //    ESP_LOGI(TAG, "sample[%03d] = %lu", i, sample_data[i]);
                // }

                // for (int i = 0; i < IMP_DATA_NUM; i++) {
                //    result += ADC.IMP.SUM.ulDATA[i];
                // }
                HSRAM.ADC.WT.ulDATA = result/(total_samples/decimation);
                // MeasImp();
                MeasWt();
                // LCD_3num(MEAS.ulSTPWEIT, 0, MEAS.ulSTPWEIT);
                ESP_LOGI(TAG, "data = %i,count = %i ", (int)(HSRAM.ADC.WT.ulDATA), (int)( MEAS.ulWEIT)); 
            }
            

            // 規定数(200)サンプル読み取り完了 -> 停止
            ESP_ERROR_CHECK(adc_continuous_stop(s_adc_handle));
            ESP_ERROR_CHECK(adc_continuous_deinit(s_adc_handle));
            gpio_set_level(PIN_42, 0);
            gpio_set_level(PIN_47, 0);

        vTaskDelay(pdMS_TO_TICKS(500));
        deep_sleep();
        
    }
}

// ----------------------------------------------------------------------
//  トリガを待って => 連続サンプリング160回 => 結果出力 => 停止
void imp_capture_task(void *arg)
{
    long a;
    long b;
    long c;
    long d;
    int offset;
    int total_samples;
    float R;
    float X;
    float Z;
    // adc_continuous_evt_data_t info;

    //周波数
    // HSRAM.ADC.ucSTS = ADC_IMP;
    // HSRAM.ADC.ucSTS = ADC_IMP_5;
    if (HSRAM.ADC.ucSTS == ADC_IMP){
        gpio_set_level(PIN_40, 0);
        total_samples = ADC_IMP_STORE_MAX * IMP_DATA_NUM;
        offset = 4;
    }else {
        gpio_set_level(PIN_40, 1);
        total_samples = ADC_IMP_STORE_MAX * IMP_DATA_NUM;
        offset = 4;
    }
    
    ESP_LOGI(TAG, "adc_capture_task start");

    int sample_index = 0;
    uint32_t sample_data[total_samples];

    char urlFinal[250];
    vTaskDelay(pdMS_TO_TICKS(1000));
    // gpio_set_level(PIN_47, 1);
    // ESP_ERROR_CHECK(adc_continuous_start(s_adc_handle));
    // gpio_set_level(PIN_42, 1); //NT1000スタート時の波形の位相は初期化される
    // gpio_set_level(PIN_47, 0);
    while (1) {
        
            gpio_set_level(PIN_47, 1);  //アナログ電源ON→少し待つ
            timer_init();
            vTaskDelay(pdMS_TO_TICKS(2000));


            adc_continuous_start(s_adc_handle);   // ドライバ側フラグを true にする
            adc_hal_digi_enable(false);                            // ハード側をすぐ OFF
            adc_continuous_flush_pool(s_adc_handle);
            adc_hal_digi_reset();
            // adc_hal_digi_connect(false);                           //     （DMA も切る）


            // 同時起動
            gptimer_start(gptimer);
            vTaskDelay(pdMS_TO_TICKS(3000));

            // /* -------- 割り込み禁止開始 -------- */
            // // portENTER_CRITICAL(&sync_mux);
            

            // vTaskDelay(pdMS_TO_TICKS(1000));
            // adc_continuous_start(s_adc_handle); //ここ起動が位相がそろう。理由は謎
            
            // gpio_set_level(PIN_42, 1); //NT1000スタート時の波形の位相は初期化される

            /* -------- 割り込み禁止終了 -------- */
            // portEXIT_CRITICAL(&sync_mux);


            // 必要なら20µs×200=約4ms程度で終了する想定(誤差あり)
            // 読み取り用バッファ
            uint8_t result_buffer[2048];
            // int start_offset = 0;

            //内部
            int cycle = 0;
            int mv = 0;
            MEAS.ucOBJ = 0;
            MEAS.ucSTBCNT = 0;
            MEAS.ucAVGCNT = 0;
            MeasImpInit();
            // gpio_set_level(PIN_42, 1);
            
            gpio_set_level(PIN_39, 0);
            memset(&ADC.IMP.STORE, (uchar)0, sizeof(struct ADC_IMP_STORE_T));
            // 初期データをフラッシュ（読み取って捨てる）
            while (cycle < 5) {
                uint32_t flush_ret_num = 0;
                esp_err_t flush_ret = adc_continuous_read(
                    s_adc_handle,
                    result_buffer,
                    sizeof(result_buffer),
                    &flush_ret_num,
                    100 // タイムアウト [ms]
                );
                if (flush_ret == ESP_OK && flush_ret_num > 0) {
                    // ESP_LOGI(TAG, "Initial ADC data flushed");
                } else if (flush_ret == ESP_ERR_TIMEOUT) {
                    ESP_LOGW(TAG, "Initial ADC flush read timeout");
                } else {
                    ESP_LOGE(TAG, "ADC flush read error: %s", esp_err_to_name(flush_ret));
                    // 必要に応じてエラーハンドリング
                }
                cycle++;
            }
            // total 200サンプル (25 x 8バースト)

            memset(ADC.IMP.SUM.ulDATA, 0, sizeof(ADC.IMP.SUM.ulDATA));
            while (MEAS.ucSTBCNT < IMP_STB_MEAS) {
                sample_index = 0;
                
                while (sample_index < total_samples) {
                    uint32_t ret_num = 0;
                    esp_err_t ret = adc_continuous_read(
                        s_adc_handle,
                        result_buffer,
                        ADC_IMP_STORE_MAX * IMP_DATA_NUM,
                        &ret_num,
                        1000 // timeout [ms]
                    );
                    if (ret == ESP_OK && ret_num > 0) {
                        // NORMALフォーマット: 1サンプル4バイト
                        //  下位2バイト: RAW (12bit)
                        //  上位バイト: channel etc.
                        int idx = 0;
                        
                        while (idx < ret_num && sample_index < total_samples) {
                            uint16_t raw_val = result_buffer[idx] |
                                            (result_buffer[idx+1] << 8);
                            raw_val &= 0x0FFF; 
                            // channel = result_buffer[idx+2]; など
                            // sample_data[sample_index] = ((raw_val>>= 4) & 0xFFF); // 12bit 2bitつぶし
                            adc_cali_raw_to_voltage(s_adc_cali, raw_val, &mv); //直線性補正
                            sample_data[sample_index] = mv;
                            // sample_data[sample_index] = ((mv>>= 2) & 0xFFF);
                            // sample_data[sample_index] = (raw_val & 0xFFF) ; // 12bit
                            ADC.IMP.SUM.ulDATA[sample_index % IMP_DATA_NUM] += sample_data[sample_index]/4; //÷4は分解能と精度によって変えていいと思う。
                            sample_index++; 

                            idx += offset; // 次へ
                        }
                        
                        
                    } else if (ret == ESP_ERR_TIMEOUT) {
                        ESP_LOGW(TAG, "adc_continuous_read timeout");
                        break;
                    } else {
                        ESP_LOGE(TAG, "adc_continuous_read error: %s", esp_err_to_name(ret));
                        break;
                    }

                }
                // for (int i = 0; i < total_samples; i++) {
                //    ESP_LOGI(TAG, "sample[%03d] = %lu", i, sample_data[i]);
                // }
                MeasImp();
                // ESP_LOGI(TAG, "lIM = %ld, lRE = %ld", ADC.IMP.THIS[MEAS.ucOBJ].lIM, ADC.IMP.THIS[MEAS.ucOBJ].lRE); 
            }
            a = ADC.IMP.THIS[MEAS.ucOBJ].lIM;
            b = ADC.IMP.THIS[MEAS.ucOBJ].lRE;
            ESP_LOGI(TAG, "lIM = %ld, lRE = %ld, ZZZ = %ld", a, b, GetImpZ(a, b)); 
            // for (int i = 0; i < total_samples; i++) {
            //     ESP_LOGI(TAG, "sample[%03d] = %d", i, sample_data[i]);
            // }

            //外部
            MEAS.ucOBJ = 1;
            MEAS.ucSTBCNT = 0;
            MEAS.ucAVGCNT = 0;
            
            gpio_set_level(PIN_39, 1);
            MeasImpInit();
            // 初期データをフラッシュ（読み取って捨てる）
            cycle = 0;
            while (cycle < 5) {
                uint32_t flush_ret_num = 0;
                esp_err_t flush_ret = adc_continuous_read(
                    s_adc_handle,
                    result_buffer,
                    sizeof(result_buffer),
                    &flush_ret_num,
                    100 // タイムアウト [ms]
                );
                if (flush_ret == ESP_OK && flush_ret_num > 0) {
                    // ESP_LOGI(TAG, "Initial ADC data flushed");
                } else if (flush_ret == ESP_ERR_TIMEOUT) {
                    ESP_LOGW(TAG, "Initial ADC flush read timeout");
                } else {
                    ESP_LOGE(TAG, "ADC flush read error: %s", esp_err_to_name(flush_ret));
                    // 必要に応じてエラーハンドリング
                }
                cycle++;
            }
            // total 200サンプル (25 x 8バースト)

            cycle = 0;
            memset(ADC.IMP.SUM.ulDATA, 0, sizeof(ADC.IMP.SUM.ulDATA));
            while (MEAS.ucSTBCNT < IMP_STB_MEAS) {
                sample_index = 0;
                while (sample_index < total_samples) {
                    uint32_t ret_num = 0;
                    esp_err_t ret = adc_continuous_read(
                        s_adc_handle,
                        result_buffer,
                        ADC_IMP_STORE_MAX * IMP_DATA_NUM,
                        &ret_num,
                        1000 // timeout [ms]
                    );
                    if (ret == ESP_OK && ret_num > 0) {
                        // use_this_frame = !use_this_frame;  // A→B→A→B…
                        // if (!use_this_frame) continue;     // B は無視
                        // NORMALフォーマット: 1サンプル4バイト
                        //  下位2バイト: RAW (12bit)
                        //  上位バイト: channel etc.
                        int idx = 0;
                        // ESP_LOGI(TAG, "ret_num = %ld", ret_num); 
                        while (idx < ret_num && sample_index < total_samples) {
                            uint16_t raw_val = result_buffer[idx] |
                                            (result_buffer[idx+1] << 8);
                            raw_val &= 0x0FFF; 
                            // channel = result_buffer[idx+2]; など
                            // sample_data[sample_index] = ((raw_val>>= 4) & 0xFFF); // 12bit 2bitつぶし
                            adc_cali_raw_to_voltage(s_adc_cali, raw_val, &mv); //直線性補正
                            sample_data[sample_index] = mv;
                            // sample_data[sample_index] = ((mv>>= 2) & 0xFFF);
                            // sample_data[sample_index] = (raw_val & 0xFFF) ; // 12bit
                            ADC.IMP.SUM.ulDATA[sample_index % IMP_DATA_NUM] += sample_data[sample_index]/4; //÷4は分解能と精度によって変えていいと思う。
                            sample_index++; 

                            idx += offset; // 次へ
                        }
                        
                        
                    } else if (ret == ESP_ERR_TIMEOUT) {
                        ESP_LOGW(TAG, "adc_continuous_read timeout");
                    } else {
                        ESP_LOGE(TAG, "adc_continuous_read error: %s", esp_err_to_name(ret));
                        break;
                    }
                    
                }
                MeasImp();
                // ESP_LOGI(TAG, "lIM = %ld, lRE = %ld", ADC.IMP.THIS[MEAS.ucOBJ].lIM, ADC.IMP.THIS[MEAS.ucOBJ].lRE); 
            }
            c = ADC.IMP.THIS[MEAS.ucOBJ].lIM;
            d = ADC.IMP.THIS[MEAS.ucOBJ].lRE;
            ESP_LOGI(TAG, "lIM = %ld, lRE = %ld, Z = %ld", c, d, GetImpZ(c, d)); 
            // 規定数(200)サンプル読み取り完了 -> 停止
            ESP_ERROR_CHECK(adc_continuous_stop(s_adc_handle));
            ESP_ERROR_CHECK(adc_continuous_deinit(s_adc_handle));
            gpio_set_level(PIN_42, 0);
            gpio_set_level(PIN_47, 0);

            // ledc_stop(LEDC_LOW_SPEED_MODE, LEDC_TIMER_NUM, 0);
            // gpio_set_level(PIN_42, 0);

            // 波形確認 (デバッグ用)
            //  20サンプル×8バーストなど分割してもOK
            // for (int i = 0; i < total_samples; i++) {
            //     ESP_LOGI(TAG, "sample[%03d] = %lu", i, sample_data[i]);
            // }

            //　調整値確認 (デバッグ用)
            // ESP_LOGI(TAG, "sCS = %d, sCX = %d, sOCS = %d, sOCX = %d", SYS.INF.IMPCALB.sCR,SYS.INF.IMPCALB.sCX,SYS.INF.IMPCALB.sOSR,SYS.INF.IMPCALB.sOSX );
            
            //補正
            imp_calib();

            //3点補正
            // imp_calib_3point();

            //2区間直線補正用
            // if(HSRAM.ADC.ucSTS == ADC_IMP){
            //     if(GetImpZ(c, d)/GetImpZ(a, b)>FUNC.ADJ.Z_600orm_50k){
            //         SYS.INF.IMPCALB=SYS.INF.IMPCALB_H;
            //         ESP_LOGI(TAG, "600以上");
            //     }else{
            //         SYS.INF.IMPCALB=SYS.INF.IMPCALB_L;
            //     }
            // }else{
            //     if(GetImpZ(c, d)/GetImpZ(a, b)>FUNC.ADJ.Z_600orm_5k){
            //         SYS.INF.IMPCALB_5=SYS.INF.IMPCALB_5_H;
            //     }else{
            //         SYS.INF.IMPCALB_5=SYS.INF.IMPCALB_5_L;
            //     }
            // }

            ConvImp();

            if (HSRAM.ADC.ucSTS == ADC_IMP){
                R = (float)MEAS.IMP[IMP_FREQ_50KHZ].sRDT;
                X = (float)MEAS.IMP[IMP_FREQ_50KHZ].sXDT;
                Z = (float)MEAS.IMP[IMP_FREQ_50KHZ].usZDT;
            }else{                
                R = (float)MEAS.IMP[IMP_FREQ_5KHZ].sRDT;
                X = (float)MEAS.IMP[IMP_FREQ_5KHZ].sXDT;
                Z = (float)MEAS.IMP[IMP_FREQ_5KHZ].usZDT;
            }

            // LCD_3num(R/10.0f, X/10.0f, Z/10.0f);
            // ESP_LOGI(TAG, "R = %d, X = %d, Z = %d", MEAS.IMPSRC[IMP_FREQ_50KHZ].sRDT, MEAS.IMPSRC[IMP_FREQ_50KHZ].sXDT, MEAS.IMPSRC[IMP_FREQ_50KHZ].usZDT);
            ESP_LOGI(TAG, "R = %d, X = %d, Z = %d", (int)R, (int)X, (int)Z);
            // ESP_LOGI(TAG, "fRe = %lu, fIm = %lu, fIm = %d", ADC.IMP.SUM.ulDATA[0], ADC.IMP.SUM.ulDATA[1], SYS.INF.IMPCALB.sCR);
            
            // --- 次の割り込みトリガを待つ ---
        // }
        // deep_sleep();

        connect_wifi();
        // strcat(urlFinal, "&para1=");
        snprintf(urlFinal, sizeof(urlFinal),
        "https://script.google.com/macros/s/AKfycbwPHVn0namiSAglEq98h_R583__Nf1k_Uw_fOTFBfYwEnTJV_Y5sMIeNwESs32xmptldQ/exec?para1=%.2f&para2=%.2f&para3=%.2f&para4=%.ld&para5=%.ld&para6=%.ld&para7=%.ld",
        R, X, Z, a, b, c, d);
        ESP_LOGI(TAG, "urlFinal = %s", urlFinal);
        HTTPsendData(urlFinal);
        disconnect_wifi();
        
        vTaskDelay(pdMS_TO_TICKS(500));
        deep_sleep();
        
    }
}