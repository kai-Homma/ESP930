/****************************************************************************/
/*																			*/
/*						＜体組成計・ＢＣ３３３＞							*/
/*																			*/
/*		ファイル名		：	weight.c										*/
/*																			*/
/*		モジュール名称	：	荷重処理										*/
/*																			*/
/*		作成年月日		：	2020/ 4/10	小山		BC766_V30ベース			*/
/*																			*/
/*		変更履歴		：	2020/  /										*/
/*																			*/
/*					Copyright 2014-2020 TANITA Corporation					*/
/*																			*/
/****************************************************************************/

#include	"at_inc.h"					/* インクルードファイル				*/

extern const char *TAG;

/****************************************************************************/
/*		ＲＯＭ																*/
/****************************************************************************/
const_uc	ZeroP_Tbl[] =				/* 0点調整テーブル					*/
{						/*			   7   6   5   4   3   2   1   0 bit位置*/
						/*				  PM		:		P		  P種別	*/
						/*			  XXX .0  .1  .2:  XXX .0  .1  .2 対応P	*/
	0x88,				/* 10001000B  XXX 出  出  出:  XXX  0   0   0   00h	*/
	0x99,				/* 10011001B  XXX 出  出  入:  XXX  0   0   X   01h	*/
	0x89,				/* 10001001B  XXX 出  出  出:  XXX  0   0   1   02h	*/
	0xAA,				/* 10101010B  XXX 出  入  出:  XXX  0   X   0   03h	*/
	0xBB,				/* 10111011B  XXX 出  入  入:  XXX  0   X   X   04h	*/
	0xAB,				/* 10101011B  XXX 出  入  出:  XXX  0   X   1   05h	*/
	0x8A,				/* 10001010B  XXX 出  出  出:  XXX  0   1   0   06h	*/
	0x9B,				/* 10011011B  XXX 出  出  入:  XXX  0   1   X   07h	*/
	0x8B,				/* 10001011B  XXX 出  出  出:  XXX  0   1   1   08h	*/
	0xCC,				/* 11001100B  XXX 入  出  出:  XXX  X   0   0   09h	*/
	0xDD,				/* 11011101B  XXX 入  出  入:  XXX  X   0   X   0Ah	*/
	0xCD,				/* 11001101B  XXX 入  出  出:  XXX  X   0   1   0Bh	*/
	0xEE,				/* 11101110B  XXX 入  入  出:  XXX  X   X   0   0Ch	*/
	0xFF,				/* 11111111B  XXX 入  入  入:  XXX  X   X   X   0Dh	*/
	0xEF,				/* 11101111B  XXX 入  入  出:  XXX  X   X   1   0Eh	*/
	0xCE,				/* 11001110B  XXX 入  出  出:  XXX  X   1   0   0Fh	*/
	0xDF,				/* 11011111B  XXX 入  出  入:  XXX  X   1   X   10h	*/
	0xCF,				/* 11001111B  XXX 入  出  出:  XXX  X   1   1   11h	*/
	0x8C,				/* 10001100B  XXX 出  出  出:  XXX  1   0   0   12h	*/
	0x9D,				/* 10011101B  XXX 出  出  入:  XXX  1   0   X   13h	*/
	0x8D,				/* 10001101B  XXX 出  出  出:  XXX  1   0   1   14h	*/
	0xAE,				/* 10101110B  XXX 出  入  出:  XXX  1   X   0   15h	*/
	0xBF,				/* 10111111B  XXX 出  入  入:  XXX  1   X   X   16h	*/
	0xAF,				/* 10101111B  XXX 出  入  出:  XXX  1   X   1   17h	*/
	0x8E,				/* 10001110B  XXX 出  出  出:  XXX  1   1   0   18h	*/
	0x9F,				/* 10011111B  XXX 出  出  入:  XXX  1   1   X   19h	*/
	0x8F,				/* 10001111B  XXX 出  出  出:  XXX  1   1   1   1Ah	*/
	0					/* ※ワーニング対策									*/
};

										/* 荷重丸めテーブル					*/
// const	struct	WTROUND_TBL_T	WtRound_Tbl[UNIT_MAX] =
// {										/* 単位		範囲		目量		*/
// 	{	WEIT_100KG,		{ROUND_KG_LO,	ROUND_KG_MID,	ROUND_KG_HI}, 0},
// 										/* kg:		＜100kg		50/100g		*/
// 										/*			100kg≦		100/200g	*/
// 	{	WEIT_200LB,		{ROUND_LB_LO,	ROUND_LB_MID,	ROUND_LB_HI}, 0},
// 										/* lb:		＜200lb		0.1/0.2lb	*/
// 										/*			200lb≦		0.2/0.5lb	*/
// 	{	WEIT_15ST,		{ROUND_LB_LO,	ROUND_LB_MID,	ROUND_LB_HI}, 0}
// 										/* st-lb:	＜15st		0.1/0.2lb	*/
// 										/*			15st≦		0.2/0.5lb	*/
// };

										/* 荷重最大値チェックテーブル		*/
const_us	WtMaxChk_Tbl[WT_RESOL_MAX][WT_RANGE_MAX] =
{
	{	WEIT_150KG_50G_MAX,				/*	最大値			150kg	50g		*/
		WEIT_150KG_100G_MAX,			/*							100g	*/
		WEIT_150KG_200G_MAX	},			/*							200g	*/
	{	WEIT_200KG_50G_MAX,				/*					200kg	50g		*/
		WEIT_200KG_100G_MAX,			/*							100g	*/
		WEIT_200KG_200G_MAX	}			/*							200g	*/
};

										/* 荷重ＯＬチェックテーブル			*/
const_us	WtOlChk_Tbl[WT_RESOL_MAX][WT_RANGE_MAX] =
{
	{	WEIT_150KG_50G_OL,				/*	オーバーロード	150kg	50g		*/
		WEIT_150KG_100G_OL,				/*							100g	*/
		WEIT_150KG_200G_OL	},			/*							200g	*/
	{	WEIT_200KG_50G_OL,				/*					200kg	50g		*/
		WEIT_200KG_100G_OL,				/*							100g	*/
		WEIT_200KG_200G_OL	}			/*							200g	*/
};

// 										/* 荷重表示テーブル					*/
// const	struct	WTDSP_TBL_T	WtDsp_Tbl[UNIT_MAX] =
// {
// 	{	&DSP.cFONT[1],					/*	kg:	ﾏｲﾅｽ表示位置「 -***」		*/
// 		WT_MIN_OL_KG,					/*	-OL表示≦-10kg＜ﾏｲﾅｽ表示＜0kg	*/
// 		WEIT_10G					},	/*	0.01kg単位						*/
// 	{	&DSP.cFONT[1],					/*	lb:	ﾏｲﾅｽ表示位置「 -**.*」		*/
// 		WT_MIN_OL_LB,					/*	-OL表示≦-20lb＜ﾏｲﾅｽ表示＜0lb	*/
// 		WEIT_01LB					},	/*	0.1lb単位						*/
// 	{	&DSP.cFONT[0],					/*	st:	ﾏｲﾅｽ表示位置「-*.**.*」		*/
// 		WT_MIN_OL_ST,					/*	-OL表示≦-1st0lb＜ﾏｲﾅｽ表示＜0lb	*/
// 		WEIT_01LB					}	/*	0.1lb単位						*/
// };

const_us	WtHalfChk_Tbl[UNIT_MAX] =
{
	WEIT_HALF_KG,						/* 100kg							*/
	WEIT_HALF_LB,						/* 200lb							*/
	WEIT_HALF_ST						/* 15st								*/
};

										/* 重力加速度テーブル				*/
const_us	WtGravty_Tbl[AREA_MAX] =
{
	GRAV_A0,							/*	Ａ０							*/
	GRAV_A1,							/*	Ａ１							*/
	GRAV_A2,							/*	Ａ２							*/
	GRAV_A3,							/*	Ａ３							*/
	GRAV_A4,							/*	Ａ４							*/
	GRAV_A5,							/*	Ａ５							*/
	GRAV_A6,							/*	Ａ６							*/
	GRAV_A7,							/*	Ａ７							*/
	GRAV_A8,							/*	Ａ８							*/
	GRAV_A9								/*	Ａ９							*/
};


const_us	WtGravty_Jp_Tbl[AREA_MAX_JP] =
{
	GRAV_HOKKAIDO,						/*	北海道	9.8050m/s2(98050-65536)	*/
	GRAV_TOHOKU,						/*	東北	9.8010m/s2(98010-65536)	*/
	GRAV_TOKYO,							/*	東京	9.7975m/s2(97975-65536)	*/
	GRAV_KYUSYU,						/*	九州	9.7940m/s2(97940-65536)	*/
	GRAV_OKINAWA						/*	沖縄	9.7905m/s2(97905-65536)	*/
};


/****************************************************************************/
/*		プロトタイプ宣言													*/
/****************************************************************************/
void	ConvWtTemp(void);				/* 荷重温度補正						*/
// norec void	SetWtSts(void);				/* 荷重状態設定						*/
void	ChkWtStable(void);				/* 荷重安定チェック					*/
void	OffsetWt(void);					/* 荷重ゼロトラック/目つぶし		*/
char	CalbWtLin(void);				/* 荷重調整直線性補正				*/
char	CalbWtSpan(void);				/* 荷重調整スパン補正				*/
void	CalbWt3p(void);					/* 荷重調整3点補正					*/


/****************************************************************************/
/*																			*/
/*		関数名			：	FixWt											*/
/*																			*/
/*		関数名称		：	荷重データ確定									*/
/*																			*/
/*		作成年月日		：	2009/ 5/14	小山								*/
/*																			*/
/*		単体試験履歴	：	2012/ 7/30	小山								*/
/*																			*/
/****************************************************************************/
// void	FixWt()
// {
// 	ushort	usMax;						/* 最大値							*/

// 	usMax = GetWtMax();					/* 秤量と目量から最大値を取得		*/

// 	if(MEAS.ulWEIT > (ulong)usMax)		/* 上限を超える場合					*/
// 	{
// 		PSINF.usWEIT = usMax;			/* 最大値で丸める					*/
// 	}
// 	else								/* 範囲内の場合						*/
// 	{
// 		PSINF.usWEIT = (ushort)MEAS.ulWEIT;
// 										/* そのまま設定						*/
// 	}
// }
// 

/****************************************************************************/
/*																			*/
/*		関数名			：	MeasWtInit										*/
/*																			*/
/*		関数名称		：	荷重測定初期化									*/
/*																			*/
/*		作成年月日		：	2009/ 5/14	小山								*/
/*																			*/
/*		単体試験履歴	：	2013/ 5/ 8	小山								*/
/*																			*/
/****************************************************************************/
void	MeasWtInit()
{
	s_memset(&ADC, (uchar)0, sizeof(ADC));
										/* ＡＤＣ情報初期化					*/

	MEAS.ulZERO = (ulong)0;				/* 0点初期化						*/
	MEAS.ulLAST = (ulong)0;				/* 前回値初期化						*/
	MEAS.ulWEIT = (ulong)0;				/* 荷重初期化						*/
	MEAS.ucSTS = (uchar)0;				/* 状態初期化						*/
	MEAS.ucAVGCNT = (uchar)0;			/* 平均回数初期化					*/
	MEAS.ucSTBCNT = (uchar)0;			/* 安定回数初期化					*/
}


/****************************************************************************/
/*																			*/
/*		関数名			：	MeasWt											*/
/*																			*/
/*		関数名称		：	荷重測定										*/
/*																			*/
/*		作成年月日		：	2009/ 5/14	小山								*/
/*																			*/
/*		単体試験履歴	：	2010/12/ 8	深田								*/
/*																			*/
/****************************************************************************/
enum EVT_ID	MeasWt()
{

	if(StoreData(HSRAM.ADC.WT.ulDATA, &ADC.WT.ulSTORE[0],
					&ADC.WT.ulSTORE[ADC_STORE_MAX - 1]) == OK)
	{									/* カウントデータ蓄積完了の場合		*/
		StoreData(SumData(ADC_STORE_MAX, &ADC.WT.ulSTORE[0]),
					&ADC.WT.ulAVG[0], &ADC.WT.ulAVG[ADC_AVG_MAX - 1]);
										/* 荷重データ積算＆蓄積				*/
		MEAS.ulWEIT = AvgData(ADC_ROUND_NONE);//ADC_ROUND);
										/* 荷重データ平均					*/
		MEAS.ulSTPWEIT = MEAS.ulWEIT;	/* 比較用に退避						*/
		// ESP_LOGI(TAG, "ulWEIT = %i", (int)(MEAS.ulWEIT)); 
		ConvWt();						/* 荷重補正							*/
		ChkWtStable();					/* 荷重安定チェック					*/
		// OffsetWt();						/* 荷重ゼロトラック/目つぶし		*/
		// ESP_LOGI(TAG, "ulWEIT = %i", (int)(MEAS.ulWEIT)); 
		return(EVT_WEIT);				/* 有効イベント						*/
	}

	return(EVT_NOP);					/* 未完了の場合は無効イベント		*/
}


/****************************************************************************/
/*																			*/
/*		関数名			：	CalbWt											*/
/*																			*/
/*		関数名称		：	荷重調整										*/
/*																			*/
/*		作成年月日		：	2009/ 5/14	小山								*/
/*																			*/
/*		単体試験履歴	：	2010/12/ 8	深田								*/
/*																			*/
/****************************************************************************/
char	CalbWt()
{
	char	cRet;						/* リターンコード					*/

	cRet = CalbWtLin();					/* 荷重調整直線性補正				*/

	if(cRet == OK)//ERR_NONE)				/* 調整正常の場合					*/
	{
		cRet = CalbWtSpan();			/* 荷重調整スパン補正				*/

		if(cRet == OK)//ERR_NONE)			/* 調整正常の場合					*/
		{
			CalbWt3p();					/* 荷重調整3点調整					*/
		}
	}

	return(cRet);						/* リターンコード返却				*/
}


/****************************************************************************/
/*																			*/
/*		関数名			：	ConvWt											*/
/*																			*/
/*		関数名称		：	荷重補正										*/
/*																			*/
/*		作成年月日		：	2009/ 5/14	小山								*/
/*																			*/
/*		単体試験履歴	：	2010/12/ 8	深田								*/
/*																			*/
/****************************************************************************/
void	ConvWt()
{
	long	lWeit;						/* 荷重データ						*/

	// ConvWtTemp();						/* 荷重温度補正						*/

	MEAS.ucSTS = MEAS_STS_WT_ZERO;		/* 測定状態初期化(0kg≦負荷＜2kg)	*/

	if(MEAS.ulZERO)						/* 0点荷重取得済みの場合			*/
	{
		lWeit = (long)((long)MEAS.ulWEIT - (long)MEAS.ulZERO);
										/* 0点荷重を引く					*/
		MEAS.ulWEIT = (ulong)lWeit;		/* 荷重設定							*/

		if(lWeit < (long)0)				/* マイナス荷重の場合				*/
		{
			MEAS.ucSTS = MEAS_STS_WT_MIN;
										/* 測定状態設定(負荷＜0kg)			*/
			MEAS.ulWEIT = (ulong)-lWeit;/* 荷重の絶対値を設定				*/
		}

		// if((MTR.MSTS != MSTS_ADJ) || (MTR.SSTS == SSTS_ADJ_ALLWT_FIX))
		// {								/* 調整モード以外、又は、			*/
										/* 調整モード秤量確定の場合			*/
		 	ConvWtLin();				/* 荷重直線性補正					*/
			ConvWtSpan();				/* 荷重スパン補正					*/
			ConvWt3p();					/* 荷重3点補正						*/
		// 	ConvWtGrav();				/* 荷重重力補正						*/
		// 	SetWtSts();					/* 荷重状態設定						*/
		// }
	}
}


// /****************************************************************************/
// /*																			*/
// /*		関数名			：	ConvWtTemp										*/
// /*																			*/
// /*		関数名称		：	荷重温度補正									*/
// /*																			*/
// /*		作成年月日		：	2009/ 5/14	小山								*/
// /*																			*/
// /*		単体試験履歴	：	2010/12/ 8	深田								*/
// /*																			*/
// /*			WTtmp =	WT + K*(Tm-Ta)*WT / 0x800000							*/
// /*				  =	WT + ((WT * K / 0x100) * (Tm-Ta)) / 0x8000				*/
// /*																			*/
// /*			※対応範囲		温度補正	±1900ppm/℃	-16000 < K < 16000	*/
// /*							荷重		0～180kg		0 < WT < 90000		*/
// /*							温度		±100℃			-380 < Tm-Ta < 380	*/
// /*																			*/
// /****************************************************************************/
// void	ConvWtTemp()
// {
// 	long	lVal;						/* ローカルバッファ					*/

// 	if((MTR.MSTS != MSTS_ADJ) && (SYS.INF.usTEMPADJ))
// 	{									/* 調整モード以外で調整済の場合		*/
// 		lVal = DivRoundSL(((long)MEAS.ulWEIT * (long)SYS.INF.sTEMPCOEF),
// 							(long)256);/* 温度補正計算						*/
// 		MEAS.ulWEIT += DivRoundSL(
// 			((long)((short)MEAS.usTEMP - (short)SYS.INF.usTEMPADJ) * lVal),
// 			(long)32768);
// 	}
// }
// 

/****************************************************************************/
/*																			*/
/*		関数名			：	ConvWtLin										*/
/*																			*/
/*		関数名称		：	荷重直線性補正									*/
/*																			*/
/*		作成年月日		：	2009/ 5/14	小山								*/
/*																			*/
/*		単体試験履歴	：	2018/12/ 4	小山								*/
/*																			*/
/*			WTlin =	WT + (WT*WT/0x10000)*Δ/0x10000							*/
/*				  =	WT + WT*WT*Δ/0x100000000								*/
/*																			*/
/*			※対応範囲		荷重		0～163.8kg		0 < WT < 65535		*/
/*																			*/
/****************************************************************************/
void	ConvWtLin()
{
	long	lWork;						/* ワーク							*/

	lWork = SYS.INF.sLIN < (short)0 ? -32768L : 32768L;

	MEAS.ulWEIT = (ulong)((long)MEAS.ulWEIT
						+ ((((long)((MEAS.ulWEIT * MEAS.ulWEIT)
							/ (ulong)0x10000) * (long)SYS.INF.sLIN)
								+ lWork) / (long)0x10000));
										/* 直線性補正計算(四捨五入)			*/
}


/****************************************************************************/
/*																			*/
/*		関数名			：	ConvWtSpan										*/
/*																			*/
/*		関数名称		：	荷重スパン補正									*/
/*																			*/
/*		作成年月日		：	2009/ 5/14	小山								*/
/*																			*/
/*		単体試験履歴	：	2010/12/ 8	深田								*/
/*																			*/
/*			WTs = WT*Ｓ/0x10000												*/
/*																			*/
/****************************************************************************/
void	ConvWtSpan()
{
	if(SYS.INF.usSPAN >= (ushort)WT_SPAN_MIN)
	{									/* スパン補正値が最小値以上の場合	*/
										/* ※最大値は0xFFFFの為、判定省略	*/
		MEAS.ulWEIT = (ulong)(((MEAS.ulWEIT * (ulong)SYS.INF.usSPAN)
								+ (ulong)(WT_SPAN_MAX / 2)) / WT_SPAN_MAX);
										/* スパン補正計算(四捨五入)			*/
	}
}


/****************************************************************************/
/*																			*/
/*		関数名			：	ConvWt3p										*/
/*																			*/
/*		関数名称		：	荷重3点補正										*/
/*																			*/
/*		作成年月日		：	2009/ 5/14	小山								*/
/*																			*/
/*		単体試験履歴	：	2018/12/ 4	小山								*/
/*																			*/
/*			WT3p = WT+3P/(1or2or4)											*/
/*																			*/
/****************************************************************************/
void	ConvWt3p()
{
	ushort	usWork;						/* 符号無し整数ワーク				*/

	if(SYS.INF.cCALBWT3P)
	{									/* 3点調整の場合					*/
										/* 注)既存機種と同様にマイナス負荷に*/
										/*    対しても補正をかける			*/
		usWork = (ushort)((short)WEIT_25KG - (short)SYS.INF.cCALBWT3P);
										/* 25kg地点の荷重を取得				*/

		if(usWork < (ushort)MEAS.ulWEIT)/* 基準からの差の絶対値を計算		*/
		{
			usWork = (ushort)((ushort)MEAS.ulWEIT - usWork);
		}
		else
		{
			usWork = (ushort)(usWork - (ushort)MEAS.ulWEIT);
		}

		if(usWork < WT_3P_RANGE_MAX)	/* 補正範囲内の場合					*/
		{
			MEAS.ulWEIT = (ulong)((long)MEAS.ulWEIT
								+ (long)(SYS.INF.cCALBWT3P
								/ (char)((uchar)1
									<< (uchar)(usWork / WT_3P_RANGE_MIN))));
										/* 3点補正計算						*/
		}
	}
}


// /****************************************************************************/
// /*																			*/
// /*		関数名			：	ConvWtGrav										*/
// /*																			*/
// /*		関数名称		：	荷重重力補正									*/
// /*																			*/
// /*		作成年月日		：	2009/ 5/14	小山								*/
// /*																			*/
// /*		単体試験履歴	：	2018/12/ 4	小山								*/
// /*																			*/
// /*			WTg = WT * G / 0x8000	※WT最大=218kg							*/
// /*																			*/
// /****************************************************************************/
// norec void	ConvWtGrav()
// {
// 	ulong	ulGrav;						/* 仕向地重力加速度					*/

// 	if((SYS.INF.ucMODE == MODE_NORMAL)
// 		&& (SYS.INF.usGRAV >= GRAV_MIN) && (SYS.INF.usGRAV <= GRAV_MAX)
// 		&& (MEAS.ulWEIT < WEIT_MAX))
// 	{									/* 通常モード、かつ、範囲内の場合	*/
// 		if(SYS.INF.COUNTRY == COUNTRY_JP)
// 		{								/* 日本向けの場合					*/
// 			if(SYS.INF.ucAREA < AREA_MAX_JP)
// 			{							/* 地域が正常の場合					*/
// 				ulGrav = (ulong)WtGravty_Jp_Tbl[SYS.INF.ucAREA];
// 										/* 仕向地重力加速度					*/
// 			}
// 			else						/* 地域が異常の場合					*/
// 			{
// 				return;					/* 処理中断（重力補正無し）			*/
// 			}
// 		}
// 		else							/* 海外向けの場合					*/
// 		{
// 			if(SYS.INF.ucAREA < AREA_MAX)
// 			{							/* 地域が正常の場合					*/
// 				ulGrav = (ulong)WtGravty_Tbl[SYS.INF.ucAREA];
// 										/* 仕向地重力加速度					*/
// 			}
// 			else						/* 地域が異常の場合					*/
// 			{
// 				return;					/* 処理中断（重力補正無し）			*/
// 			}
// 		}

// 		ulGrav += (ulong)0x10000;		/* 仕向地重力加速度					*/
// 		MEAS.ulWEIT = (ulong)(
// 			((MEAS.ulWEIT * (ulong)((ulong)SYS.INF.usGRAV + (ulong)0x10000))
// 				+ (ulong)(ulGrav / 2)) / ulGrav);
// 										/* 重力補正計算(四捨五入)			*/
// 										/* WTg = WT * 調整地 / 仕向地		*/
// 	}
// }
// 

// /****************************************************************************/
// /*																			*/
// /*		関数名			：	SetWtSts										*/
// /*																			*/
// /*		関数名称		：	荷重状態設定									*/
// /*																			*/
// /*		作成年月日		：	2009/ 5/14	小山								*/
// /*																			*/
// /*		単体試験履歴	：	2018/12/ 4	小山								*/
// /*																			*/
// /****************************************************************************/
// norec void	SetWtSts()
// {
// 	ulong ulComp;						/* 比較値							*/

// 	ulComp = (ulong)WEIT_MIN;			/* 負荷の最小値設定					*/
// 	if(BLE.ucTARE == ON)				/* 風袋測定中の場合					*/
// 	{
// 		ulComp += (ulong)(PSINF.usTARE * WEIT_TARE_CONV);
// 										/* 風袋量加算						*/
// 	}

// 	if((MEAS.ucSTS != MEAS_STS_WT_MIN) && (MEAS.ulWEIT >= ulComp))
// 	{									/* 負荷の場合						*/
// 		MEAS.ucSTS = MEAS_STS_WT_RIDE;	/* 荷重状態 2kg≦負荷＜半秤量		*/
// 		if(MEAS.ulWEIT >= (ulong)WtHalfChk_Tbl[SYS.INF.UNIT])
// 		{								/* 半秤量以上の場合					*/
// 			MEAS.ucSTS = MEAS_STS_WT_HALF;
// 										/* 荷重状態 半秤量≦負荷＜ＯＬ		*/
// 			if(MEAS.ulWEIT >= (ulong)
// 				WtOlChk_Tbl[SYS.INF.SPECB.BIT.WT_200KG][SYS.INF.SPECB.BIT.WT_100G + SYS.INF.SPECB.BIT.WT_DUAL])
// 			{							/* ＯＬ≦負荷の場合					*/
// 				MEAS.ucSTS = MEAS_STS_WT_OL;
// 										/* 荷重状態 ＯＬ					*/
// 			}
// 		}
// 	}
// }
// 

/****************************************************************************/
/*																			*/
/*		関数名			：	ChkWtStable										*/
/*																			*/
/*		関数名称		：	荷重安定チェック								*/
/*																			*/
/*		作成年月日		：	2009/ 5/14	小山								*/
/*																			*/
/*		単体試験履歴	：	2013/ 3/28	小山								*/
/*																			*/
/****************************************************************************/
void	ChkWtStable()
{
	ulong	ulThis;						/* 今回荷重							*/
	long	lSub;						/* 前回荷重と今回荷重の差			*/
	uchar	ucStb;						/* 安定範囲							*/

	ulThis = (ulong)((long)MEAS.ulZERO
				+ (long)((MEAS.ucSTS == MEAS_STS_WT_MIN)
							? -MEAS.ulWEIT : MEAS.ulWEIT));
										/* 0点が足された今回値を取得		*/
	lSub = (long)((long)MEAS.ulLAST - (long)ulThis);
	if(lSub < (long)0)					/* 前回値との差の絶対値を取得		*/
	{
		lSub = -lSub;
	}

	if((SYS.INF.SPECB.BIT.WT_100G && (lSub > (long)WEIT_AVG_100G))
			|| (!SYS.INF.SPECB.BIT.WT_100G && (lSub > (long)WEIT_AVG_50G)))
										/* 平均範囲外の場合					*/
	{
		MEAS.ucAVGCNT = (uchar)0;		/* 平均回数初期化					*/
		MEAS.ucSTBCNT = (uchar)0;		/* 安定回数初期化					*/
	}
	else								/* 平均範囲内の場合					*/
	{
		if((MEAS.ucAVGCNT < MEAS_AVGCNT_MAX))
			// && !((MTR.MSTS == MSTS_ADJ) && (MTR.SSTS == SSTS_ADJ_ZERO_PORT)))
		{								/* 平均回数最大値未満、かつ、		*/
										/* 調整モード0点ポート設定状態		*/
										/* 以外の場合						*/
			MEAS.ucAVGCNT++;			/* 平均回数+1						*/
		}

		ucStb = (uchar)(SYS.INF.SPECB.BIT.WT_100G
							? WEIT_STB_HALF_100G : WEIT_STB_HALF_50G);
										/* 安定範囲設定						*/
		if(MEAS.ucSTS < MEAS_STS_WT_HALF)
		{
			ucStb = (uchar)(SYS.INF.SPECB.BIT.WT_100G
							? WEIT_STB_ZERO_100G : WEIT_STB_ZERO_50G);
		}

		if(lSub > (long)ucStb)			/* 安定範囲外の場合					*/
		{								/* ※ﾀｯﾁｷｰの場合ｷｰON状態は無視		*/
			MEAS.ucSTBCNT = (uchar)0;	/* 安定回数初期化					*/
		}
		else							/* その他の場合						*/
		{
			if(MEAS.ucSTBCNT < MEAS_STBCNT_MAX)
			{							/* 安定回数最大値未満の場合			*/
				MEAS.ucSTBCNT++;		/* 安定回数+1						*/
			}

			if(!MEAS.ulZERO
				&& (MEAS.ucSTBCNT >= MEAS_STBCNT))
				// && !((MTR.MSTS == MSTS_ADJ)
				// 	&& (MTR.SSTS == SSTS_ADJ_ZERO_PORT))
				// && !((MTR.MSTS == MSTS_CNT)
				// 	&& (MTR.SSTS == SSTS_CNT_WT_ZERO)))
			{							/* 0点未取得、かつ、安定満了、かつ、*/
										/* 調整モード0点ポート設定以外、	*/
										/* かつ、カウントモード荷重0点以外	*/
										/* の場合							*/
				MEAS.ulZERO = ulThis;	/* 0点取得							*/
				MEAS.ulWEIT = (ulong)0;	/* 荷重初期化						*/
				// StpRenewInf();			/* ステップ情報更新					*/
			}
		}
	}

	MEAS.ulLAST = ulThis;				/* 前回荷重更新						*/
}


// /****************************************************************************/
// /*																			*/
// /*		関数名			：	OffsetWt										*/
// /*																			*/
// /*		関数名称		：	荷重ゼロトラック/目つぶし						*/
// /*																			*/
// /*		作成年月日		：	2009/ 5/14	小山								*/
// /*																			*/
// /*		単体試験履歴	：	2013/ 3/28	小山								*/
// /*																			*/
// /****************************************************************************/
// void	OffsetWt()
// {
// 	ulong ulTrk;						/* ゼロトラ/目潰し範囲				*/

// 	ulTrk = (ulong)(SYS.INF.SPECB.BIT.WT_100G
// 						? WEIT_TRK_ZERO_100G : WEIT_TRK_ZERO_50G);
// 										/* ゼロトラ/目潰し範囲設定			*/
// 	if(SYS.INF.ucPARAM == PARAM_SET_STPON)
// 	{									/* ステップＯＮの場合				*/
// 		ulTrk *= (ulong)4;				/* 範囲４倍							*/
// 	}

// 	if(((MTR.MSTS == MSTS_WEIT) || (MTR.MSTS == MSTS_ISCAN))
// 			&& MEAS.ulZERO
// 			&& (MEAS.ulWEIT <= ulTrk))
// 										/* 体重(体組成)測定、かつ、0点取得済*/
// 	{									/* でゼロトラ/目潰し範囲内の場合	*/
// 		if(MEAS.ucSTBCNT >= (MEAS_STBCNT + MEAS_STBCNT_TRKZERO))
// 		{								/* ゼロトラ時間満了の場合			*/
// 			MEAS.ucSTBCNT = MEAS_STBCNT;/* 安定回数初期化					*/
// 			MEAS.ulWEIT = AvgData(ADC_ROUND);
// 										/* 荷重データ平均					*/
// 			ConvWtTemp();				/* 荷重温度補正						*/
// 			MEAS.ulLAST = MEAS.ulWEIT;	/* 前回荷重更新						*/
// 			MEAS.ulZERO = MEAS.ulLAST;	/* 0点更新							*/
// 			if(SYS.INF.ucPARAM != PARAM_SET_STPON)
// 			{							/* ステップＯＮ以外の場合			*/
// 				StpRenewInf();			/* ステップ情報更新					*/
// 			}
// 		}
// 		MEAS.ucSTS = MEAS_STS_WT_ZERO;	/* 測定状態初期化(0kg≦負荷＜2kg)	*/
// 		MEAS.ulWEIT = (ulong)0;			/* 荷重初期化						*/
// 	}
// }
// 

/****************************************************************************/
/*																			*/
/*		関数名			：	CalbWtLin										*/
/*																			*/
/*		関数名称		：	荷重調整直線性補正								*/
/*																			*/
/*		作成年月日		：	2009/ 5/14	小山								*/
/*																			*/
/*		単体試験履歴	：	2018/12/ 4	小山								*/
/*																			*/
/*	Δ = (2*HALF - ALL)*0x10000 / (ALL*ALL/0x10000 - 2*HALF*HALF/0x10000)	*/
/*	   = 0x100000000 * (2*HALF - ALL) / (ALL*ALL - 2*HALF*HALF) 			*/
/*																			*/
/****************************************************************************/
char	CalbWtLin()
{
	long	lWorkA;						/* 符号有り整数ワークＡ				*/
	long	lWorkB;						/* 符号有り整数ワークＢ				*/
	// char	cSign;						/* 符号								*/
	int		cSign;						/* 符号								*/

	SYS.INF.sLIN = (short)0;			/* 直線性補正値初期化(補正無し)		*/

	lWorkA = (long)((long)(FUNC.ADJ.CALB.WT.usHALF * 2)
							- (long)FUNC.ADJ.CALB.WT.usALL);
										/* 直線性補正値分子計算				*/
	lWorkB = (long)((long)((((ulong)FUNC.ADJ.CALB.WT.usALL
								* (ulong)FUNC.ADJ.CALB.WT.usALL)
								+ (ulong)0x8000) / (ulong)0x10000)
							- (long)((((ulong)FUNC.ADJ.CALB.WT.usHALF
								* (ulong)FUNC.ADJ.CALB.WT.usHALF * 2)
								+ (ulong)0x8000) / (ulong)0x10000));
										/* 直線性補正値分母計算(四捨五入)	*/

	ESP_LOGI(TAG, "ret2 = %ld", lWorkA);
	ESP_LOGI(TAG, "ret2 = %ld", lWorkB);									
	if(lWorkB < (long)0)				/* 分母がマイナスの場合				*/
	{
		return((char)5);//ERR_5);					/* エラー5							*/
	}

	if((lWorkB != (long)0) && (lWorkA != (long)0))
	{									/* 分子と分母がともに0以外の場合	*/

		cSign = 1;//(char)1;				/* 符号取得							*/
		if(lWorkA < (long)0)
		{
			lWorkA = -lWorkA;
			cSign = -1;//(char)-1;
		}

		lWorkB = (long)DivRoundL(
				(ulong)((ulong)lWorkA * (ulong)0x10000), (ulong)lWorkB);
										/* 直線性補正値計算					*/
		if(lWorkB >= WT_LIN_MAX)		/* 直線性補正値が範囲外の場合		*/
		{
			ESP_LOGI(TAG, "ret2 = %lu", lWorkB);
			return((char)4);//ERR_5);				/* エラー5							*/
		}

		SYS.INF.sLIN = (short)lWorkB;
		if(cSign == -1)//< (char)0)				/* 直線性補正値設定					*/
		{
			SYS.INF.sLIN = (short)-lWorkB;
		}

		ConvWtLin();					/* 荷重直線性補正					*/
	}

	return(OK);//ERR_NONE);					/* エラー無し返却					*/
}


/****************************************************************************/
/*																			*/
/*		関数名			：	CalbWtSpan										*/
/*																			*/
/*		関数名称		：	荷重調整スパン補正								*/
/*																			*/
/*		作成年月日		：	2009/ 5/14	小山								*/
/*																			*/
/*		単体試験履歴	：	2010/12/ 8	深田								*/
/*																			*/
/*			Ｓ = 0x10000 * BASE / ALL										*/
/*																			*/
/****************************************************************************/
char	CalbWtSpan()
{
	ESP_LOGI(TAG, "spanchk = %i", (int)(MEAS.ulWEIT));
	if(FUNC.ADJ.CALB.WT.usMIN >= (ushort)MEAS.ulWEIT+10000)
	{									/* スパン補正値が最大値を越える場合	*/
										/* ※本条件でスパン補正値計算の		*/
										/* 　分母≠0チェックも完了			*/
										/* 　なお、本来であればスパン補正値	*/
										/* 　の結果に対して最大値チェックを	*/
										/* 　すべきだが、スパンの最大値は	*/
										/* 　65536*30000/30001=65534の為	*/
										/* 　問題なし						*/
										/* 　但し、今後の機種でカウントの	*/
										/* 　分解能が現状の4倍以上になった	*/
										/* 　場合は、ＲＯＭを節約せずに結果	*/
										/* 　に対してチェックした方が安全	*/
		return(NG);//ERR_9);					/* エラー9							*/
	}

	// SYS.INF.usSPAN = (ushort)DivRoundL(
	// 					(ulong)((ulong)FUNC.ADJ.CALB.WT.usMIN * WT_SPAN_MAX),
	// 															FUNC.ADJ.CALB.WT.usMAX);

	SYS.INF.usSPAN = (ushort)DivRoundL(
						(ulong)((ulong)FUNC.ADJ.CALB.WT.usMIN * WT_SPAN_MAX),
																MEAS.ulWEIT);
										/* スパン補正値計算					*/

	if(SYS.INF.usSPAN < WT_SPAN_MIN)	/* スパン補正値が最小値未満の場合	*/
	{
		return(NG);//ERR_6);					/* エラー6							*/
	}

	return(OK);//ERR_NONE);					/* エラー無し返却					*/
}


/****************************************************************************/
/*																			*/
/*		関数名			：	CalbWt3p										*/
/*																			*/
/*		関数名称		：	荷重調整3点補正									*/
/*																			*/
/*		作成年月日		：	2009/ 5/14	小山								*/
/*																			*/
/*		単体試験履歴	：	2018/12/ 4	小山								*/
/*																			*/
/*			Δ3P = BASE - 3P		※	-128≦Δ3P≦127cnt					*/
/*																			*/
/****************************************************************************/
void	CalbWt3p()
{
	short	sWork;						/* 符号有り整数ワーク				*/

	SYS.INF.cCALBWT3P = (char)0;		/* 3点調整値初期化(補正無し)		*/

	if(FUNC.ADJ.CALB.WT.us3P)
	{									/* 3点調整荷重が有る場合			*/
		MEAS.ulWEIT = (ulong)FUNC.ADJ.CALB.WT.us3P;
										/* 3点調整荷重をワークに設定		*/
		ConvWtLin();					/* 荷重直線性補正					*/
		ConvWtSpan();					/* 荷重スパン補正					*/

		sWork = (short)((short)WEIT_25KG - (short)MEAS.ulWEIT);
										/* 3点調整荷重の基準との差を計算	*/

		if(sWork < (short)WT_3P_MIN)
		{								/* 3点調整荷重が最小値未満の場合	*/
			SYS.INF.cCALBWT3P = WT_3P_MIN;
		}								/* 最小値設定						*/
		else if(sWork > (short)WT_3P_MAX)
		{								/* 3点調整荷重が最大値より大きい場合*/
			SYS.INF.cCALBWT3P = WT_3P_MAX;
		}								/* 最大値設定						*/
		else
		{								/* 3点調整荷重が範囲内の場合		*/
			SYS.INF.cCALBWT3P = (char)sWork;
		}								/* そのまま設定						*/
	}
}

