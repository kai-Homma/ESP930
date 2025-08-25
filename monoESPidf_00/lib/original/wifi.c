#include	"at_inc.h"					// インクルードファイル		

#include "esp_system.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_http_client.h"

#include "esp_crt_bundle.h"  // ルート証明書

extern const char *TAG;

const char url[] = "https://script.google.com/macros/s/AKfycbwPHVn0namiSAglEq98h_R583__Nf1k_Uw_fOTFBfYwEnTJV_Y5sMIeNwESs32xmptldQ/exec";

const char WIFI_SSID[] = "0024A5C5E306";
const char homeWIFI_SSID[] = "242325309187";
const char WIFI_PASSWORD[] = "vvQRqQ0xJ1BUCr8H";
const char homeWIFI_PASSWORD[] = "41437958";

static EventGroupHandle_t s_wifi_event_group;

// 接続完了を示すビット
#define WIFI_CONNECTED_BIT BIT0
// 切断などを示すビット (必要に応じて追加)
#define WIFI_FAIL_BIT      BIT1

static void wifi_event_handler(void* arg, esp_event_base_t event_base,
    int32_t event_id, void* event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
    // STA開始時 → 接続を試みる
    esp_wifi_connect();
    ESP_LOGI(TAG, "Wi-Fi start: connecting...");
    }
    else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
    // 切断時 → 再接続
    ESP_LOGW(TAG, "Disconnected from AP, retrying...");
    esp_wifi_connect();

    // 必要に応じて接続ビットをクリアする
    xEventGroupClearBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
    }
    else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
    // IP取得完了 (接続完了)
    ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
    ESP_LOGI(TAG, "Got IP: " IPSTR, IP2STR(&event->ip_info.ip));

    // 接続ビットをセット
    xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
}
}

// Wi-Fi 接続関数（SSID/パスワードを指定して呼び出す）
void connect_wifi()
{
    // グローバルの Event Group を作成
    s_wifi_event_group = xEventGroupCreate();
    
    
    const char *ssid = WIFI_SSID;
    const char *password = WIFI_PASSWORD;
    
    // NVS（永続ストレージ）の初期化
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        // NVS の領域が壊れている場合などは消去して再初期化
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // ネットワークインターフェースの初期化
    ESP_ERROR_CHECK(esp_netif_init());

    // デフォルトイベントループの作成
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    // STA 用のネットワークインターフェースを作成
    esp_netif_create_default_wifi_sta();

    // Wi-Fi ドライバの初期化
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    // イベントハンドラの登録
    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        WIFI_EVENT,
        ESP_EVENT_ANY_ID,
        &wifi_event_handler,
        NULL,
        NULL
    ));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        IP_EVENT,
        IP_EVENT_STA_GOT_IP,
        &wifi_event_handler,
        NULL,
        NULL
    ));

    // STA モード設定
    wifi_config_t wifi_config = {};
    strncpy((char*)wifi_config.sta.ssid, ssid, sizeof(wifi_config.sta.ssid));
    strncpy((char*)wifi_config.sta.password, password, sizeof(wifi_config.sta.password));

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));

    // Wi-Fi スタート
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_LOGI(TAG, "Wi-Fi init finished. (STA mode)");

    // ★ ここで「接続 (IP取得) が完了するまで待つ」
    EventBits_t bits = xEventGroupWaitBits(
        s_wifi_event_group,
        WIFI_CONNECTED_BIT,  // 待ちたいビット
        pdFALSE,             // 待ったあとビットをクリアしない
        pdTRUE,              // すべての指定ビットがセットされるまで待つ
        portMAX_DELAY        // タイムアウト (無制限待ち)
    );

    if (bits & WIFI_CONNECTED_BIT) {
        ESP_LOGI(TAG, "Wi-Fi connected (event group).");
    } else {
        ESP_LOGW(TAG, "Failed to connect within timeout...");
        // 必要なら再チャレンジ処理など
    }
}

// Wi-Fi 切断関数
void disconnect_wifi()
{
    // 接続解除
    ESP_ERROR_CHECK(esp_wifi_disconnect());

    // ドライバ停止
    ESP_ERROR_CHECK(esp_wifi_stop());

    // ドライバ解放
    ESP_ERROR_CHECK(esp_wifi_deinit());

    ESP_LOGI(TAG, "Wi-Fi disconnected and deinitialized.");
}

int HTTPsendData(char *url)
{
    // HTTPクライアントの設定
    esp_http_client_config_t config = {
        .url = url,
        .method = HTTP_METHOD_GET,
        .crt_bundle_attach = esp_crt_bundle_attach, // ルート証明書
        .timeout_ms = 5000,               // タイムアウト[ms]
        // .disable_auto_redirect = false, // リダイレクトを許可したい場合、必要に応じて
        // .max_redirection_count = 5,     // リダイレクトの最大回数を指定
    };

    // HTTPクライアントのハンドル作成
    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (client == NULL) {
        ESP_LOGE(TAG, "Failed to init HTTP client");
        return -1;
    }

    // リクエスト送信
    esp_err_t err = esp_http_client_perform(client);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "HTTP GET request failed: %s", esp_err_to_name(err));
        esp_http_client_cleanup(client);
        return -1;
    }

    // ステータスコードの取得
    int status_code = esp_http_client_get_status_code(client);
    ESP_LOGI(TAG, "HTTP Status Code: %d", status_code);

    // レスポンス内容の取得
    int content_length = esp_http_client_get_content_length(client);
    if (content_length < 0) {
        // Content-Lengthが不明な場合があるので、その場合は適当にバッファを確保する
        content_length = 1024; 
    }

    char *buffer = (char *)malloc(content_length + 1);
    if (buffer == NULL) {
        ESP_LOGE(TAG, "Failed to allocate memory for response buffer");
        esp_http_client_cleanup(client);
        return status_code;
    }

    // バッファを0クリア
    memset(buffer, 0, content_length + 1);

    // レスポンス本体を読み取り (content_lengthバイト or 実際に受信したサイズ)
    int data_read = esp_http_client_read(client, buffer, content_length);
    if (data_read >= 0) {
        // 読み取れた分だけ文字列になっているので表示
        ESP_LOGI(TAG, "Payload: %s", buffer);
    } else {
        ESP_LOGE(TAG, "Failed to read response");
    }

    free(buffer);
    esp_http_client_cleanup(client);
    return status_code;
}
