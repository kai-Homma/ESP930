



/****************************************************************************/
/*		外部宣言															*/
/****************************************************************************/
// Wi-Fi 接続関数（SSID/パスワードを指定して呼び出す）
extern void connect_wifi(void);

// Wi-Fi 切断関数
extern void disconnect_wifi(void);

extern int HTTPsendData(char *url);