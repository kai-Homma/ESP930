
/****************************************************************************/
/*		外部宣言															*/
/****************************************************************************/
extern	void adc_continuous_init(void);	    	    /* ADC初期化		    */
extern	void imp_calib(void);                /* 3個の数字を表示		 */
extern	void imp_calib_3point(void);                /* 3個の数字を表示		 */
extern	void imp_calib_3point_5(void);                /* 3個の数字を表示		 */
extern  void weight_capture_task(void *arg);     /* 測り測定		*/
extern  void imp_capture_task(void *arg);     /* インピ測定		*/
extern  void adc_capture(void);     /* 3個の数字を表示		*/