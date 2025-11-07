/****************************************************************************/
/*																			*/
/*						＜体組成計・ＢＣ３３３＞							*/
/*																			*/
/*		ファイル名		：	weight.h										*/
/*																			*/
/*		モジュール名称	：	荷重ヘッダ										*/
/*																			*/
/*		作成年月日		：	2020/ 4/10	小山		BC766_V30ベース			*/
/*																			*/
/*		変更履歴		：	2020/  /										*/
/*																			*/
/*					Copyright 2014-2020 TANITA Corporation					*/
/*																			*/
/****************************************************************************/

/****************************************************************************/
/*		定数定義															*/
/****************************************************************************/
#define	WEIT_GPC		(ushort)5		/*		1カウントあたり5g			*/
#define	WEIT_CPL		(ushort)100		/*		1カウントあたり0.01lb		*/
										/*		(100cnt/lb)					*/

#define	LB_PER_ST		(ushort)14		/*	14lb/st		14ポンド＝1ストーン	*/
										/*						＝約6350.3g	*/

#define CNT_PER_G_DSP		(ushort)2	/*	2cnt/10g	1cnt＝5g			*/
#define CNT_PER_100G_DSP	(ushort)10	/*	100cnt/kg	1cnt＝0.01kg		*/
#define CNT_PER_10G_DSP		(ushort)100	/*	100cnt/kg	1cnt＝0.01kg		*/
#define CNT_PER_LB_DSP		(ushort)10	/*	10cnt/lb	1cnt＝0.1lb			*/
#define CNT_PER_ST_DSP		(ushort)(LB_PER_ST * CNT_PER_LB_DSP)
										/*	140cnt/st	140カウント＝1st	*/

#define	G_TO_LB_CPL		(ushort)59453	/*	453.59237g/lb * 65536 /50g/cnt	*/
										/*				= 59453cnt/0.1lb	*/
#define	LB_TO_G_CAL		(float)4.536E-1F/*	lb換算値（0.45359237）			*/

#define	TEMPCOEF_DEF	(short)0		/* 温度補正係数デフォルト			*/
										/* ※メイヤーロードセルを想定		*/
#define	TEMPCOEF_MIN	(short)-1049	/*				最小	-1000ppm/℃	*/
#define	TEMPCOEF_MAX	(short)1049		/*				最大	1000ppm/℃	*/

										/* 重力加速度（国内）				*/
#define	GRAV_HOKKAIDO	(ushort)32514	/*		北海道	98050-65536			*/
#define	GRAV_TOHOKU		(ushort)32474	/*		東北	98010-65536			*/
#define	GRAV_TOKYO		(ushort)32439	/*		東京	97975-65536			*/
#define	GRAV_KYUSYU		(ushort)32404	/*		九州	97940-65536			*/
#define	GRAV_OKINAWA	(ushort)32369	/*		沖縄	97905-65536			*/
#define	GRAV_EU			(ushort)32584	/*		ＥＵ	98120-65536			*/
#define	GRAV_US			(ushort)32484	/*		ＵＳＡ	98020-65536			*/
#define	GRAV_IN			(ushort)32384	/*		インド	97920-65536			*/
#define	GRAV_AS			(ushort)32354	/*		アジア	97890-65536			*/
#define	GRAV_SHANGHAI	(ushort)32412	/*		上海	97948-65536			*/

										/* 重力加速度（海外）				*/
#define	GRAV_A0			(ushort)32690	/*		Ａ０	98226-65536			*/
#define	GRAV_A1			(ushort)32640	/*		Ａ１	98176-65536			*/
#define	GRAV_A2			(ushort)32593	/*		Ａ２	98129-65536			*/
#define	GRAV_A3			(ushort)32544	/*		Ａ３	98080-65536			*/
#define	GRAV_A4			(ushort)32493	/*		Ａ４	98029-65536			*/
#define	GRAV_A5			(ushort)32445	/*		Ａ５	97981-65536			*/
#define	GRAV_A6			(ushort)32396	/*		Ａ６	97932-65536			*/
#define	GRAV_A7			(ushort)32347	/*		Ａ７	97883-65536			*/
#define	GRAV_A8			(ushort)32299	/*		Ａ８	97835-65536			*/
#define	GRAV_A9			(ushort)32264	/*		Ａ９	97800-65536			*/

#define	GRAV_AKITA		(ushort)32479	/*		秋田	98015-65536			*/
#define	GRAV_CHINA		(ushort)32349	/*		中国	97885-65536			*/

#define	GRAV_MIN		(ushort)32164	/*		最小	97700-65536			*/
#define	GRAV_MAX		(ushort)32764	/*		最大	98300-65536			*/
										/* ※赤道上:97799、南極北極:98300	*/
#define	GRAV_DEF		GRAV_CHINA		/* 調整値重力加速度デフォルト 中国	*/

										/* 地域（国内）						*/
#define	AREA_HOKKAIDO	(uchar)0		/*		北海道						*/
#define	AREA_TOHOKU		(uchar)1		/*		東北						*/
#define	AREA_TOKYO		(uchar)2		/*		東京						*/
#define	AREA_KYUSYU		(uchar)3		/*		九州						*/
#define	AREA_OKINAWA	(uchar)4		/*		沖縄						*/
#define	AREA_MAX_JP		(uchar)5		/*		地域数						*/
#define	AREA_DEF		AREA_TOKYO		/*		デフォルト値				*/
#define	AREA_INIT		(uchar)0xFF		/*		工場出荷値					*/
#define	AREA_3_MASK		(uchar)0xFE		/*		3地域仕様へのマスク			*/

										/* 地域（海外）						*/
#define	AREA_A0			(uchar)0		/*		Ａ０						*/
#define	AREA_A1			(uchar)1		/*		Ａ１						*/
#define	AREA_A2			(uchar)2		/*		Ａ２						*/
#define	AREA_A3			(uchar)3		/*		Ａ３						*/
#define	AREA_A4			(uchar)4		/*		Ａ４						*/
#define	AREA_A5			(uchar)5		/*		Ａ５						*/
#define	AREA_A6			(uchar)6		/*		Ａ６						*/
#define	AREA_A7			(uchar)7		/*		Ａ７						*/
#define	AREA_A8			(uchar)8		/*		Ａ８						*/
#define	AREA_A9			(uchar)9		/*		Ａ９						*/
#define	AREA_MAX		(uchar)10		/*		地域数						*/

#define	AREA_EU			AREA_A2			/*		ＥＵ（フランクフルト）		*/
#define	AREA_US			AREA_A4			/*		ＵＳＡ（シカゴ）			*/
#define	AREA_AS			AREA_A7			/*		アジア（香港）				*/

#define	ZEROP_MAX		(uchar)0x1A		/* 0点ポート最大値					*/
										/*		0x00	カウント大			*/
										/*		 ～							*/
										/*		0x1A	カウント小			*/

#define	WT_SPAN_MIN		(ulong)0x8000	/* スパン補正	最小値(50％)		*/
#define	WT_SPAN_MAX		(ulong)0x10000	/*				最大値(100％)		*/

#define	WT_LIN_MAX		(long)6144//4096		/* 直線性補正最大値					*/

#define	WT_3P_MIN		(char)-128		/*		3点調整最小値(-640g)		*/
#define	WT_3P_MAX		(char)127		/*		3点調整最大値(635g)			*/
#define	WT_3P_RANGE_MIN	(ushort)(5120 / WEIT_GPC)
										/*		3点調整1/2補正範囲(5120g)	*/
#define	WT_3P_RANGE_MAX	(ushort)(WT_3P_RANGE_MIN * 3)
										/*		3点調整1/8補正範囲(15360g)	*/

#define	ADC_STORE_MAX		(uchar)5	/* 蓄積回数最大						*/
#define	ADC_AVG_MAX			(uchar)8	/* 平均回数最大						*/

#define	ADC_ROUND			(uchar)16	/* カウント丸め値(16分の1)			*/
#define	ADC_ROUND_NONE		(uchar)1	/* カウント丸め無し(1分の1)			*/

										/* 状態								*/
#define	MEAS_STS_WT_MIN		(uchar)0	/*				負荷＜0kg			*/
#define	MEAS_STS_WT_ZERO	(uchar)1	/*		0kg	  ≦負荷＜2kg			*/
#define	MEAS_STS_WT_RIDE	(uchar)2	/*		2kg	  ≦負荷＜半秤量		*/
#define	MEAS_STS_WT_HALF	(uchar)3	/*		半秤量≦負荷＜オーバーロード*/
#define	MEAS_STS_WT_OL		(uchar)4	/*		オーバーロード≦負荷		*/
#define	MEAS_STS_IMP_ADJ_1	(uchar)0	/*		インピ調整1(内部)			*/
#define	MEAS_STS_IMP_ADJ_2	(uchar)1	/*		インピ調整2(外部)			*/
#define	MEAS_STS_IMP_ADJ_3	(uchar)2	/*		インピ調整3(内部)			*/

#define	MEAS_AVGCNT_MAX		(uchar)255	/* 平均回数最大						*/

										/* 安定回数							*/
#define	MEAS_STBCNT			(uchar)12	/*		通常安定検出回数			*/
#define	MEAS_STBCNT_ZERO	(uchar)2	/*		0点ポート安定検出回数		*/
#define	MEAS_STBCNT_TRKZERO	(uchar)44	/*		ゼロトラ時間(安定から4s後)	*/
#define	MEAS_STBCNT_MAX		(uchar)255	/*		最大						*/

enum	WT_RANGE						/* 目量								*/
{
	WT_RANGE_50G,						/*		50g							*/
	WT_RANGE_100G,						/*		100g						*/
	WT_RANGE_200G,						/*		200g						*/
	WT_RANGE_MAX						/*		最大						*/
};

enum	WT_RESOL						/* 秤量								*/
{
	WT_RESOL_150KG,						/*		150kg						*/
	WT_RESOL_200KG,						/*		200kg						*/
	WT_RESOL_MAX						/*		最大						*/
};

										/* 荷重								*/
#define	WEIT_10G			(ushort)(10 / WEIT_GPC)
#define	WEIT_20G			(ushort)(20 / WEIT_GPC)
#define	WEIT_40G			(ushort)(40 / WEIT_GPC)
#define	WEIT_50G			(ushort)(50 / WEIT_GPC)
#define	WEIT_75G			(ushort)(75 / WEIT_GPC)
#define	WEIT_80G			(ushort)(80 / WEIT_GPC)
#define	WEIT_100G			(ushort)(100 / WEIT_GPC)
#define	WEIT_200G			(ushort)(200 / WEIT_GPC)
#define	WEIT_300G			(ushort)(300 / WEIT_GPC)
#define	WEIT_500G			(ushort)(500 / WEIT_GPC)
#define	WEIT_600G			(ushort)(600 / WEIT_GPC)
#define	WEIT_1KG			(ushort)(1000 / WEIT_GPC)
#define	WEIT_2KG			(ushort)(2000 / WEIT_GPC)
#define	WEIT_4KG			(ushort)(4000 / WEIT_GPC)
#define	WEIT_5KG			(ushort)(5000 / WEIT_GPC)
#define	WEIT_6KG			(ushort)(6000 / WEIT_GPC)
#define	WEIT_10KG			(ushort)(10000 / WEIT_GPC)
#define	WEIT_20KG			(ushort)(20000 / WEIT_GPC)
#define	WEIT_25KG			(ushort)(25000 / WEIT_GPC)
#define	WEIT_60KG			(ushort)(60000 / WEIT_GPC)
#define	WEIT_75KG			(ushort)(75000 / WEIT_GPC)
#define	WEIT_100KG			(ushort)(100000 / WEIT_GPC)
#define	WEIT_120KG			(ushort)(120000 / WEIT_GPC)
#define	WEIT_125KG			(ushort)(125000 / WEIT_GPC)
#define	WEIT_150KG			(ushort)(150000 / WEIT_GPC)
#define	WEIT_150KG_50G_MAX	(ushort)(150400 / WEIT_GPC)
#define	WEIT_150KG_100G_MAX	(ushort)(150800 / WEIT_GPC)
#define	WEIT_150KG_200G_MAX	(ushort)(151600 / WEIT_GPC)
#define	WEIT_150KG_50G_OL	(ushort)(150425 / WEIT_GPC)
#define	WEIT_150KG_100G_OL	(ushort)(150850 / WEIT_GPC)
#define	WEIT_150KG_200G_OL	(ushort)(151700 / WEIT_GPC)
#define	WEIT_200KG			(ushort)(200000 / WEIT_GPC)
#define	WEIT_200KG_50G_MAX	(ushort)(200400 / WEIT_GPC)
#define	WEIT_200KG_100G_MAX	(ushort)(200800 / WEIT_GPC)
#define	WEIT_200KG_200G_MAX	(ushort)(201600 / WEIT_GPC)
#define	WEIT_200KG_50G_OL	(ushort)(200425 / WEIT_GPC)
#define	WEIT_200KG_100G_OL	(ushort)(200850 / WEIT_GPC)
#define	WEIT_200KG_200G_OL	(ushort)(201700 / WEIT_GPC)
#define	WEIT_01LB			(ushort)(WEIT_CPL / 10)
#define	WEIT_02LB			(ushort)(WEIT_CPL / 5)
#define	WEIT_05LB			(ushort)(WEIT_CPL / 2)
#define	WEIT_200LB			(ushort)(200 * WEIT_CPL)
#define	WEIT_15ST			(ushort)(15 * LB_PER_ST * WEIT_CPL)
#define	WT_CNT_01LB			(uchar)9	/* 0.1lb * 453.59237g/lb / 5g/cnt	*/
#define	WT_CNT_02LB			(uchar)18	/* 0.2lb * 453.59237g/lb / 5g/cnt	*/

#define	WEIT_MIN		WEIT_2KG		/* 最小値							*/
#define	WEIT_HALF_KG	WEIT_100KG		/* 荷重表示目切替点		100kg		*/
#define	WEIT_HALF_LB	(ushort)18144	/*						200lb		*/
#define	WEIT_HALF_ST	(ushort)19051	/*						15st		*/
#define	WEIT_MAX		(ulong)((4294967295 - (((ulong)GRAV_MAX + 65536) / 2)) / (ulong)(GRAV_MAX + 65536))
										/* 最大値							*/

#define	WEIT_STB_ZERO_50G	(uchar)WEIT_10G
										/* 安定範囲	半秤量未満		50g		*/
#define	WEIT_STB_HALF_50G	(uchar)WEIT_20G
										/*			半秤量以上		50g		*/
#define	WEIT_AVG_50G		WEIT_STB_HALF_50G
										/* 平均範囲					50g		*/
#define	WEIT_TRK_ZERO_50G	(ulong)WEIT_40G
										/* ゼロトラ/目潰し範囲		50g		*/
#define	WEIT_STB_ZERO_100G	(uchar)WEIT_20G
										/* 安定範囲	半秤量未満		100g	*/
#define	WEIT_STB_HALF_100G	(uchar)WEIT_40G
										/*			半秤量以上		100g	*/
#define	WEIT_AVG_100G		WEIT_STB_HALF_100G
										/* 平均範囲					100g	*/
#define	WEIT_TRK_ZERO_100G	(ulong)WEIT_80G
										/* ゼロトラ/目潰し範囲		100g	*/
#define	WEIT_ON				(ulong)WEIT_10KG
										/* ON荷重							*/
#define	WEIT_COMP_50G		(uchar)WEIT_50G
										/* 荷重比較許容値			 50g	*/
#define	WEIT_COMP_100G		(uchar)WEIT_100G
										/* 							100g	*/
#define	WEIT_COMP_200G		(uchar)WEIT_200G
										/* 							200g	*/
#define	WEIT_COMP_300G		(uchar)WEIT_300G
										/* 							300g	*/
#define	WEIT_COMP_600G		(uchar)WEIT_600G
										/* 							600g	*/

#define	WT_ZERO_MIN			(ulong)700	/* 0点調整	最小値					*/
#define	WT_ZERO_MAX			(ulong)1500	/*			最大値					*/

#define	WT_MIN_OL_KG		(ushort)(10 * CNT_PER_10G_DSP)
										/* マイナスオーバ－ロード荷重 -10kg	*/
#define	WT_MIN_OL_LB		(ushort)(20 * CNT_PER_LB_DSP)
										/*		-20lb						*/
#define	WT_MIN_OL_ST	(ushort)(1 * CNT_PER_ST_DSP)
										/*		-1st						*/
#define	ROUND_KG_LO		(uchar)WEIT_50G	/*			50g						*/
#define	ROUND_KG_MID	(uchar)WEIT_100G/*			100g					*/
#define	ROUND_KG_HI		(uchar)WEIT_200G/*			200g					*/
#define	ROUND_LB_LO		(uchar)WEIT_01LB/*			0.1lb					*/
#define	ROUND_LB_MID	(uchar)WEIT_02LB/*			0.2lb					*/
#define	ROUND_LB_HI		(uchar)WEIT_05LB/*			0.5lb					*/

										/* 調整荷重カウント					*/
#define	WT_CALB_136_1P		WEIT_100KG	/*	136kg秤量1点調整	  (100kg)	*/
#define	WT_CALB_136_3P_MIN	(ushort)3000/*			 3点調整最小値(20kg付近)*/
#define	WT_CALB_136_3P_HALF	WEIT_60KG	/*					半秤量(60kg)	*/
#define	WT_CALB_136_3P_ALL	WEIT_120KG	/*					秤量  (120kg)	*/
#define	WT_CALB_150_1P		WEIT_125KG	/*	150kg秤量1点調整	  (125kg)	*/
#define	WT_CALB_150_3P_MIN	(ushort)4000/*			 3点調整最小値(25kg付近)*/
#define	WT_CALB_150_3P_HALF	WEIT_75KG	/*					半秤量(75kg)	*/
#define	WT_CALB_150_3P_ALL	WEIT_150KG	/*					秤量  (150kg)	*/

										/* 調整荷重テーブルインデックス		*/
#define	WTCALB_TBL_1P_150	(uchar)0	/*		1点調整						*/
#define	WTCALB_TBL_3P_150	(uchar)1	/*		3点調整						*/
#define	WTCALB_TBL_MAX		(uchar)2	/*		最大						*/

										/* 風袋荷重							*/
#define	WEIT_TARE_CONV	(ushort)2		/*		変換値						*/
#define	WEIT_TARE_MAX	(ushort)(WEIT_2KG / WEIT_TARE_CONV)
										/*		最大値						*/


/****************************************************************************/
/*		テーブル定義														*/
/****************************************************************************/
struct	WTROUND_TBL_T					/* 荷重丸めテーブル					*/
{
	ushort	usBORDER;					/*	目量切替の境界値				*/
	uchar	ucROUND[WT_RANGE_MAX];		/*	丸め値							*/
	uchar	ucDUMMY;					/*	空き							*/
};

struct	WTDSP_TBL_T						/* 荷重表示テーブル					*/
{
	char	*pDSPMIN;					/*	マイナス符号表示アドレス		*/
	ushort	usVALMIN;					/*	最小値							*/
	ushort	usFIGMIN;					/*	最小桁							*/
};


/****************************************************************************/
/*		外部宣言															*/
/****************************************************************************/
extern	const_uc	ZeroP_Tbl[];		/* 0点調整テーブル					*/
extern	const	struct	WTROUND_TBL_T	WtRound_Tbl[UNIT_MAX];
										/* 荷重丸めテーブル					*/
extern	const_us	WtMaxChk_Tbl[WT_RESOL_MAX][WT_RANGE_MAX];
										/* 荷重最大値チェックテーブル		*/
extern	const	struct	WTDSP_TBL_T	WtDsp_Tbl[UNIT_MAX];
										/* 荷重表示テーブル					*/

extern	void	FixWt(void);			/* 荷重データ確定					*/
extern	void	MeasWtInit(void);		/* 荷重測定初期化					*/
extern	enum EVT_ID	MeasWt(void);		/* 荷重測定							*/
extern	char	CalbWt(void);			/* 荷重調整							*/
extern	void	ConvWt(void);			/* 荷重補正							*/
extern	void	ConvWtLin(void);		/* 荷重直線性補正					*/
extern	void	ConvWtSpan(void);
										/* 荷重スパン補正					*/
extern	void	ConvWt3p(void);			/* 荷重3点補正						*/
extern	void	ConvWtGrav(void);
										/* 荷重重力補正						*/
extern	char	CalbWtLin(void);
										/* 荷重直線性調整(追加)					*/
extern	char	CalbWtSpan(void);
										/* 荷重スパン調整(追加)					*/
extern	void	CalbWt3p(void);
										/* 荷重3点調整(追加)					*/



