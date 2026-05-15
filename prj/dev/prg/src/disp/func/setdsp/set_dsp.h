/****************************************************************/
/*																*/
/*	機種名		：電子式遮断器用MDU「計測表示ユニット」部		*/
/*				：												*/
/*	ファイル名	：set_dsp.h										*/
/*	処理名		：設定表示機能ヘッダファイル					*/
/*																*/
/*	作成日		：2015-02-09 三並								*/
/*																*/
/*	改定[-]		：2015-02-09 三並		 						*/
/*	改定[B]		：2015-02-18 三並		 						*/
/*	改定[D]		：2016-06-09 正岡、香川							*/
/*	改定[F]		：2016-12-13 吉井		 						*/
/*	改定[K]		：2018-06-26 三並								*/
/*																*/
/****************************************************************/
/********************************************************************/
/*	＜改定履歴＞													*/
/*	[-]：シス仕(LND-B1016、LND-B1016-A)対応							*/
/*	[-11] シス仕改定A対応											*/
/*		(表示機能、[A3][A11][A12][A13][A14][A15][A17][A19][A20][A24])*/
/*																	*/
/*	<組合わせ試験不具合による改定>									*/
/*	[A]：シス仕(LND-B1016-A)、外仕(LND-E1017-A)対応					*/
/*	[A108] FREE_S設定時,ITEM選択不具合修正							*/
/*		   [障害通知書番号：NS00220]								*/
/*	[A109] メニュー表示文字不具合修正								*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[B]：シス仕(LND-B1016-B)対応									*/
/*	[B020] ：保護特性設定画面の設定不可項目に大形/小形の対応を追加	*/
/*	[B023] ：設定画面でのISEL設定内容の表示を追加					*/
/*	[B025] ：電力消去項目をWhのみとする 							*/
/*	[B028] ：モデル表示 NF時はI0rは「---」表示 						*/
/*	[B031] ：縦横表示仕様変更										*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[D]：シス仕(LND-B1016-D)対応									*/
/*	[D003] ：メインメニュー画面等の設定画面にて						*/
/*			 MENU長押し(2秒)すると計測画面に移行する処理の追加		*/
/*	[D006] ：LCDの反転表示機能を追加								*/
/*	[D008] ：漏洩電流の表記をIoからIgへ変更							*/
/*	[D011] ：操作方向表示の文字ﾌｫﾝﾄを変更							*/
/*	[D012] ：漏電最大定格感度電流値の表記をI0rからI⊿nMAXに変更		*/
/*	[D017] ：ﾒﾆｭｰ等のﾘｽﾄ表示の際に、1 頁で表示できる項目数を変更	*/
/*	[D027] ：ITEM_S の項目に相順(SEQ_CHK)を追加						*/
/*	[D030] ：STD ﾋﾟｯｸｱｯﾌﾟ電流Is、STD 動作時間Ts の表記変更			*/
/*	[D032] ：インフォメーションの表示項目をMODEL、ADDRESSから		*/
/*			 MODEL(ADDRESSを含む)、PROTECT、ALARM、MEASUREに変更し、*/
/*			 それぞれの設定内容を表示する							*/
/*	[D033] ：警報バックライト設定を追加								*/
/*	[D034] ：メインメニューのRESETをAL_RSTに変更					*/
/*	[D035] ：高調波の総合Σを										*/
/*			 高調波電流値はTotal、含有率はTHDに変更					*/
/*	[D038] ：最大相電流デマンド現在値項目追加						*/
/*	[D039] ：電力量(回生)で以下の条件が一致する場合に計測を行う		*/
/*				・アンペアフレームが400AF以上						*/
/*				・遮断器種別がNF									*/
/*	[D041] ：項目(ITEM)の表記を内蔵表示と統一するために変更する。	*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[F]：シス仕(LND-B1016-E)対応									*/
/*	[F001] ：「SETTING→MEASURE」メニューの並びを、					*/
/*			 「INFO→MEASURE」画面内項目の並びに統一。				*/
/*	[F002] ：「SETTING→ALARM」メニューの並びを、					*/
/*			 「INFO→ALARM」画面内項目の並びに統一。				*/
/*																	*/
/*	[K]：シス仕(LND-B1016-K)対応									*/
/*	[K031]：個別仕様対応有無が見分けられるよう、					*/
/*			メーカー判別コード毎に記号を付与する。					*/
/*																	*/
/********************************************************************/
#ifndef	_SET_DSP_H_
#define	_SET_DSP_H_
/********************************************************************/
/*                  インクルードファイル部                        	*/
/********************************************************************/
#include	"../../../extern.h"
#include	"../../fonts/Lcd_font.h"
#include	"../../lib/lib_lcd.h"
//@ [D039] 2016-07-21 変更(三並)start
#include	"../meterdsp/meter_dsp.h"
//@ [D039] 2016-07-21 変更(三並)end
/********************************************************************/
/*					マクロ宣言部									*/
/********************************************************************/

// 表示状態(計測値表示以外)オフセット
enum {
	SET_DSP_LEVEL0 = 0,			// [0]
	SET_DSP_LEVEL1,				// [1]
	SET_DSP_LEVEL2,				// [2]
	SET_DSP_LEVEL3,				// [3]
	SET_DSP_LEVEL4,				// [4]
	SET_DSP_LEVEL5,				// [5]
	SET_DSP_LEVEL6,				// [6]
	SET_DSP_LEVEL7				// [7]
};

// 設定値変更用ワークオフセット
enum {
	SET_WORK_OFS_0 = 0,			// [0]
	SET_WORK_OFS_1,				// [1]
	SET_WORK_OFS_2,				// [2]
	SET_WORK_OFS_NUM			// ワーク数
};

// 電力量変更用オフセット
enum {
	SET_WH_VARH_OFS_0 = 0,		// [0]
	SET_WH_VARH_OFS_1,			// [1]
	SET_WH_VARH_OFS_2,			// [2]
	SET_WH_VARH_OFS_3,			// [3]
	SET_WH_VARH_OFS_4,			// [4]
	SET_WH_VARH_OFS_5,			// [5]
	SET_WH_VARH_OFS_NUM			// 電力量桁数
};

#define	SET_WH_VARH_POINT	((ulong)6)	// 電力量桁数

// 相線式
enum {
	SET_1P2W = 0,				// 1P2W
	SET_1P3W,					// 1P3W
	SET_3P3W,					// 3P3W
	SET_3P4W,					// 3P4W
	SET_PHASE_NUM				// 相線式種別数
};
// パルス単位
enum {
	SET_PLS_1 = 0,				// 1
	SET_PLS_10,					// 10
	SET_PLS_100,				// 100
	SET_PLS_1000,				// 1000
	SET_PLS_10000,				// 10000
	SET_PULSE_NUM				// パルス単位種別数
};


//
// 保護特性表示
//
// 保護特性表示メニュー
enum {
	SET_MENU_NOTHING = 0,		// 非表示
	SET_MENU_LTD,				// LTD
	SET_MENU_STD,				// STD/INST
	SET_MENU_ER					// ER
};
// LTDメニュー
enum {
	SET_DSP_NOTHING = 0,		// 非表示
	SET_DSP_IR,					// Ir ⇒ In
	SET_DSP_TL,					// TL
	SET_DSP_NP					// NP
};
// STD/INSTメニュー
enum {
	SET_DSP_IS = 1,				// Is
	SET_DSP_TS,					// Ts
	SET_DSP_II					// Ii
};
// ERメニュー
enum {
	SET_DSP_IN = 1,				// I⊿n
	SET_DSP_TE					// Te
};
//
// リセット
//
// リセットメニュー
enum {
	SET_RESET_NOTHING = 0,		// 非表示
	SET_RESET_DSP,	    		// メニュー(今回は表示無し)
	SET_RESET_SET				// NowSetting中
};
//
// イレース
//
// イレースメニュー
enum {
	SET_MENU_TRIP = 1,			// TRIP
	SET_MENU_EP,				// EP/Wh
//@ [B025] 2015-02-19 削除(三並)start
//@	SET_MENU_EPREG,				// EP/RegWh
//@ [B025] 2015-02-19 削除(三並)end
	SET_MENU_EQ,				// EQ/varh
	SET_MENU_ALL				// ALL
};
//
// インフォメーション
//
// インフォメーションメニュー
enum {
	SET_MENU_MODEL = 1,			// MODEL
//@ [D032] 2016-07-19 変更(香川) start
//@	SET_MENU_ADDRESS			// ADDRESS
	SET_MENU_PROTECT,			// PROTECT
	SET_MENU_ALARM,				// ALARM
	SET_MENU_MEASURE			// MEASURE
//@ [D032] 2016-07-19 変更(香川) end
};
// 機種
enum {
	SET_MENU_TNF = 0,			// NF
	SET_MENU_TNV,				// NV
	SET_MENU_TNF_Z,				// NF_Z
	SET_MENU_TMAX				// 最大
};
// アンペアフレーム
enum {
	SET_MENU_250AF0 = 0,		// 250AF
	SET_MENU_32AF,				// 32AF
	SET_MENU_63AF,				// 63AF
	SET_MENU_100AF,				// 100AF
	SET_MENU_125AF,				// 125AF
	SET_MENU_160AF,				// 160AF
	SET_MENU_225AF,				// 225AF
	SET_MENU_250AF,				// 250AF
	SET_MENU_400AF,				// 400AF
	SET_MENU_600AF,				// 600AF
	SET_MENU_630AF,				// 630AF
	SET_MENU_800AF,				// 800AF
	SET_MENU_1000AF,			// 1000AF
	SET_MENU_1200AF,			// 1200AF
	SET_MENU_1250AF,			// 1250AF
	SET_MENU_1600AF,			// 1600AF
	SET_MENU_AFMAX				// 最大
};
// 漏電
enum {
	SET_MENU_30MA = 0,			// 30mA
	SET_MENU_30MA2,				// 30mA
	SET_MENU_50MA,				// 50mA
	SET_MENU_500MA,				// 500mA
	SET_MENU_1000MA,			// 1000mA
	SET_MENU_IOMAX				// 最大
};
// 極数
enum {
	SET_MENU_3P = 0,			// 3P
	SET_MENU_4P,				// 4P
	SET_MENU_PMAX				// 最大
};

//@ [D032] 2016-07-19 追加(香川) start
// 伝送種別
enum {
	SET_MENU_NON = 0,			// 伝送無し
	SET_MENU_BNET,				// B/NET伝送
	SET_MENU_CCLINK,			// CC-Link伝送
	SET_MENU_MODBUS,			// Modbus伝送
	SET_MENU_WHPLS,				// 電力量パルス出力
	SET_MENU_COMMAX				// 最大
};

// インフォメーション画面
enum {
	SET_INFO_PAGE1 = 1,			// インフォメーション画面(1頁目)
	SET_INFO_PAGE2,				// インフォメーション画面(2頁目)
	SET_INFO_PAGE3,				// インフォメーション画面(3頁目)
	SET_INFO_PAGE4,				// インフォメーション画面(4頁目)
	SET_INFO_PAGEMAX			// 最大
};
//@ [D032] 2016-07-19 追加(香川) end

//
// 設定
//
// 設定メニュー
enum {
	SET_MENU_SET_MEASURE = 1,	// Measure
	SET_MENU_SET_ALARM,			// Alarm
	SET_MENU_SET_LCD,			// LCD
	SET_MENU_SET_DATE,			// Date
	SET_MENU_SET_EPEQ,			// EP/EQ
	SET_MENU_SET_ISEL,			// ITEM_S
	SET_MENU_SET_FSEL			// FREE_S
};
// Measureメニュー
enum {
	SET_DSP_LINESYS = 1,		// Phase （LineSysから名称変更 ただしﾃﾞﾌｧｲﾝ名は変更しない E11）
//@ [F001] 2016-12-13 変更(吉井) start
//@	SET_DSP_DEMAND,				// Demand
//@	SET_DSP_PHASE,				// LineSys（Phaseから名称変更 ただしﾃﾞﾌｧｲﾝ名は変更しない  E13）
	SET_DSP_PHASE,				// LineSys（Phaseから名称変更 ただしﾃﾞﾌｧｲﾝ名は変更しない  E13）
	SET_DSP_DEMAND,				// Demand
//@ [F001] 2016-12-13 変更(吉井) end
	SET_DSP_PULSE				// Pulse
};
// Alarmメニュー
enum {
//@ [F002] 2016-12-13 変更(吉井) start
//@	SET_DSP_EPAL = 1,			// EPAL
//@	SET_DSP_AL_HOLD,			// AL_Hold
//@	SET_DSP_PAL,				// PAL
//@	SET_DSP_IDM_AL,				// IDM_AL
//@	SET_DSP_ILA_AL,				// ILA_AL
//@	SET_DSP_IUB_AL				// IUB_AL
	SET_DSP_PAL = 1,			// PAL
	SET_DSP_EPAL,				// EPAL
	SET_DSP_IDM_AL,				// IDM_AL
	SET_DSP_ILA_AL,				// ILA_AL
	SET_DSP_IUB_AL,				// IUB_AL
	SET_DSP_AL_HOLD				// AL_Hold
//@ [F002] 2016-12-13 変更(吉井) end
};

enum {
//@ [F002] 2016-12-13 変更(吉井) start
//@	SET_DSP2_NF_AL_HOLD = 1,	// AL_Hold
//@	SET_DSP_NF_PAL,				// PAL
//@	SET_DSP2_NF_IDM_AL,			// IDM_AL
//@	SET_DSP2_NF_ILA_AL,			// ILA_AL
//@	SET_DSP2_NF_IUB_AL			// IUB_AL
	SET_DSP_NF_PAL = 1,			// PAL
	SET_DSP2_NF_IDM_AL,			// IDM_AL
	SET_DSP2_NF_ILA_AL,			// ILA_AL
	SET_DSP2_NF_IUB_AL,			// IUB_AL
	SET_DSP2_NF_AL_HOLD			// AL_Hold
//@ [F002] 2016-12-13 変更(吉井) end
};

enum {
	SET_DSP_LCD_BL = 1,			// LCD-BL
	SET_DSP_CONTRAST,			// Contrast
	SET_DSP_BRT_W,				// BRT_W
	SET_DSP_BRT_R,				// BRT_R
	SET_DSP_VIEW,				// VIEW
//@ [D006] 2016-06-09 追加(正岡) start
	SET_DSP_REV_BW				// REV_B/W
//@ [D006] 2016-06-09 追加(正岡) end
//@ [D033] 2016-07-19 追加(三並) start
	,SET_DSP_AL_BL				// AL_BL
//@ [D033] 2016-07-19 追加(三並) end
};

enum {
	SET_DSP_AUT = 1,			// AUTOOFF
	SET_DSP_ON,					// ON
	SET_DSP_OFF					// OFF
};
//@[B031] 2015-03-03 変更(三並) start
//@enum {
//@	SET_DSP_HVIEW = 1,			// H_VIEW
//@	SET_DSP_VVIEWL,				// V_VIEW
//@	SET_DSP_VVIEWR				// V_VIEW
//@};
enum {
	SET_DSP_VVIEW = 0,			// V_VIEW
	SET_DSP_HVIEW1,				// H_VIEW1
	SET_DSP_HVIEW2				// H_VIEW2
};
//@[B031] 2015-03-03 変更(三並) end

//@ [D006] 2016-06-09 追加(正岡) start
enum {
	SET_DSP_NORMAL = 0,			// NORMAL
	SET_DSP_INVERSE				// INVERS
};
//@ [D006] 2016-06-09 追加(正岡) end
//@ [D033] 2016-07-19 追加(三並) start
enum {
	SET_DSP_LIGHT = 0,			// LIGHT
	SET_DSP_BLINK				// BLINK
};
//@ [D033] 2016-07-19 追加(三並) end

//@ EP/EQメニュー
enum {
	SET_DSP_SET_EP = 1,			// EP/Wh
	SET_DSP_SET_EPREG,			// EP/RegWh
	SET_DSP_SET_EQ				// EQ/varh
};
enum {
	SET_DSP_ITEM_A = 1,			// A
	SET_DSP_ITEM_V,				// V
	SET_DSP_ITEM_W,				// W
	SET_DSP_ITEM_VAR,			// var
	SET_DSP_ITEM_EP,			// Wh
	SET_DSP_ITEM_EPREG,			// REG_Wh
	SET_DSP_ITEM_EQ,			// varh
	SET_DSP_ITEM_PF,			// PF
	SET_DSP_ITEM_HZ,			// HZ
	SET_DSP_ITEM_HI_A,			// HI(A)
	SET_DSP_ITEM_HI_P,			// HI(%)
	SET_DSP_ITEM_IO,			// Ig
//@ [D027] 2016-07-05 変更(香川)start
//@	SET_DSP_ITEM_TRIP_A			// TRIP/AL
//@ [D026-1] 2016-07-15 変更(三並)start
//@	SET_DSP_ITEM_TRIP_A,		// TRIP/AL
	SET_DSP_ITEM_FREE,			// FREE
//@ [D026-1] 2016-07-15 変更(三並)end
	SET_DSP_ITEM_SEQ,			// SEQ_CHK
	SET_DSP_ITEM_MAX			// ITEMSメニュー最大数
//@ [D027] 2016-07-05 変更(香川)end
};
enum {
	SET_DSP_FREE_ITEMSEL = 1,	//ITEM選択画面
	SET_DSP_FREE_PHASESEL,		//PHASE選択画面
	SET_DSP_FREE_VALUESEL,		//VALUE選択画面
	SET_DSP_FREE_PROC			//変更許可画面
};

//ITEM用(計測種別)
enum {
	SET_DSP_FREE_ITEM_NOTHING = 0,	// -
	SET_DSP_FREE_ITEM_A,			// A
	SET_DSP_FREE_ITEM_V,			// V
	SET_DSP_FREE_ITEM_W,			// W
	SET_DSP_FREE_ITEM_VAR,			// var
	SET_DSP_FREE_ITEM_EP,			// Wh
	SET_DSP_FREE_ITEM_EPREG,		// REG_Wh
	SET_DSP_FREE_ITEM_EQ,			// varh
	SET_DSP_FREE_ITEM_PF,			// PF
	SET_DSP_FREE_ITEM_HZ,			// HZ
	SET_DSP_FREE_ITEM_HI_A,			// HI(A)
	SET_DSP_FREE_ITEM_HI_P,			// HI(%)
	SET_DSP_FREE_ITEM_IO,			// Ig
	SET_DSP_FREE_ITEM_MAX			// ITEM選択画面最大数
};


//PHASE用(電流・高調波電流)
enum {
	SET_DSP_FREE_P_1 = 0,		// 1
	SET_DSP_FREE_P_2,			// 2
	SET_DSP_FREE_P_3,			// 3
	SET_DSP_FREE_P_N,			// N
	SET_DSP_FREE_P_NOP			// -
};
//PHASE用(電圧Ｎ相あり)
enum {
	SET_DSP_FREE_P_12 = 0,		// 1-2
	SET_DSP_FREE_P_23,			// 2-3
	SET_DSP_FREE_P_31,			// 3-1
	SET_DSP_FREE_P_1N,			// 1-N
	SET_DSP_FREE_P_2N,			// 2-N
	SET_DSP_FREE_P_3N,			// 3-N
	SET_DSP_FREE_P_AVE			// AVE
};

//VALUE用(HI_A: CU 1-4/総合 5-15/1次 16-25/FIL_ON 26-28/FIL_OFF 29-31)
enum {
	SET_DSP_FREE_V_CU = 0,		// CURRENT
	SET_DSP_FREE_V_DE,			// DEMAND
	SET_DSP_FREE_V_DMAX,		// D_MAX
	SET_DSP_FREE_V_MAX,			// MAX,MAX_P(I)
	SET_DSP_FREE_V_CU_ALL,		// CURRENT_総合
	SET_DSP_FREE_V_CU_1st,		// 1次
	SET_DSP_FREE_V_CU_3rd,		// 3次
	SET_DSP_FREE_V_CU_5th,		// 5次
	SET_DSP_FREE_V_CU_7th,		// 7次
	SET_DSP_FREE_V_CU_9th,		// 9次
	SET_DSP_FREE_V_CU_11th,		// 11次
	SET_DSP_FREE_V_CU_13th,		// 13次
	SET_DSP_FREE_V_CU_15th,		// 15次
	SET_DSP_FREE_V_CU_17th,		// 17次
	SET_DSP_FREE_V_CU_19th,		// 19次
	SET_DSP_FREE_V_MA_1st,		// MAX_1次
	SET_DSP_FREE_V_MA_3rd,		// 3次
	SET_DSP_FREE_V_MA_5th,		// 5次
	SET_DSP_FREE_V_MA_7th,		// 7次
	SET_DSP_FREE_V_MA_9th,		// 9次
	SET_DSP_FREE_V_MA_11th,		// 11次
	SET_DSP_FREE_V_MA_13th,		// 13次
	SET_DSP_FREE_V_MA_15th,		// 15次
	SET_DSP_FREE_V_MA_17th,		// 17次
	SET_DSP_FREE_V_MA_19th		// 19次
};

//VALUELISTPOS(HI)
enum {
	LISTPOS_FREE_V_CU_ALL = 0,	// CURRENT_総合
	LISTPOS_FREE_V_CU_1st,		// 1次
	LISTPOS_FREE_V_CU_3rd,		// 3次
	LISTPOS_FREE_V_CU_5th,		// 5次
	LISTPOS_FREE_V_CU_7th,		// 7次
	LISTPOS_FREE_V_CU_9th,		// 9次
	LISTPOS_FREE_V_CU_11th,		// 11次
	LISTPOS_FREE_V_CU_13th,		// 13次
	LISTPOS_FREE_V_CU_15th,		// 15次
	LISTPOS_FREE_V_CU_17th,		// 17次
	LISTPOS_FREE_V_CU_19th,		// 19次
	LISTPOS_FREE_V_DE,			// DEMAND
	LISTPOS_FREE_V_DMAX,		// D_MAX
	LISTPOS_FREE_V_MA_1st,		// MAX_1次
	LISTPOS_FREE_V_MA_3rd,		// 3次
	LISTPOS_FREE_V_MA_5th,		// 5次
	LISTPOS_FREE_V_MA_7th,		// 7次
	LISTPOS_FREE_V_MA_9th,		// 9次
	LISTPOS_FREE_V_MA_11th,		// 11次
	LISTPOS_FREE_V_MA_13th,		// 13次
	LISTPOS_FREE_V_MA_15th,		// 15次
	LISTPOS_FREE_V_MA_17th,		// 17次
	LISTPOS_FREE_V_MA_19th		// 19次
};

//VALUE用(IG)
enum {
	SET_DSP_FREE_V_CU_F_ON = 0,		// CURRENT_FIL_ON
	SET_DSP_FREE_V_DE_F_ON,			// DEMAND_FIL_ON
	SET_DSP_FREE_V_DMA_F_ON,		// D_MAX_FIL_ON
	SET_DSP_FREE_V_CU_F_OFF,		// CURRENT_FIL_OFF
	SET_DSP_FREE_V_DE_F_OFF,		// DEMAND_FIL_OFF
	SET_DSP_FREE_V_DMA_F_OFF		// D_MAX_FIL_OFF
};

//VALUELISTPOS(IG)
enum {
	LISTPOS_FREE_V_CU_F_ON = 0,		// CURRENT_FIL_ON
	LISTPOS_FREE_V_CU_F_OFF,		// CURRENT_FIL_OFF
	LISTPOS_FREE_V_DE_F_ON,			// DEMAND_FIL_ON
	LISTPOS_FREE_V_DE_F_OFF,		// DEMAND_FIL_OFF
	LISTPOS_FREE_V_DMA_F_ON,		// D_MAX_FIL_ON
	LISTPOS_FREE_V_DMA_F_OFF		// D_MAX_FIL_OFF
//@[B024] 2015-03-11 追加(三並) start
	,LISTPOS_FREE_V_IG_MAX			// リスト最大数
//@[B024] 2015-03-11 追加(三並) end

};

enum {
	SET_DSP_MENU_NO_OPT = 0,		// オプション不要
	SET_DSP_MENU_UPDOWN_OPT,		// 選択矢印
	SET_DSP_MENU_NEXT_PAGE_OPT,		// 次ページ矢印
	SET_DSP_MENU_ALL_OPT			// 全て付与
};
//////////////////////////
// 共通画面データ
//////////////////////////
#define		SET_C_ON				("ON ")
#define		SET_C_OFF				("OFF")
#define		SET_C_CHANGE			("CHANGE?")
#define		SET_C_TRIANGLE			("\x02")		// ▲横向
#define		SET_C_CIRCLE			("\x03")		// ●

#define		SET_C_UNIT_S			("[s]")
#define		SET_C_UNIT_MA			("[mA]")

//@ [D034] 2016-07-15 変更(香川)start
//@#define		SET_C_RESET				(" RESET    ")	// リセット
#define		SET_C_RESET				(" AL_RST   ")	// リセット
//@ [D034] 2016-07-15 変更(香川)end
#define		SET_C_ERASE				(" ERASE    ")	// イレース
//@ [K031] 2018-07-13 変更(三並) start
//@#define		SET_C_INFO				(" INFO	    ")	// インフォメーション
#define		SET_C_INFO				(" INFO     ")	// インフォメーション
//@ [K031] 2018-07-13 変更(三並) end
//////////////////////////
// 保護特性画面データ
//////////////////////////
#define		SET_P_C_P				("Ｐ")
#define		SET_P_C_ROTECT			("ROTECT")
#define		SET_P_C_PROTECT			(" PROTECT  ")
#define		SET_P_C_LTD				(" LTD      ")
#define		SET_P_C_STDINST			(" STD/INST ")
#define		SET_P_C_ER				(" ER       ")
#define		SET_P_C_LTD_IN			("In")
#define		SET_P_C_IR				("Ir")
#define		SET_P_C_TL				("TL")
#define		SET_P_C_NP				("NP")
//@ [D030] 2016-07-15 変更(香川) start
//@#define		SET_P_C_IS				("IS")
//@#define		SET_P_C_TS				("TS")
#define		SET_P_C_IS				("Is")
#define		SET_P_C_TS				("Ts")
//@ [D030] 2016-07-15 変更(香川) end
#define		SET_P_C_II				("Ii")
#define		SET_P_C_IN				("\x22")		// I⊿n
#define		SET_P_C_TE				("Te")
#define		SET_P_C_UNIT_A			("[A]")
#define		SET_P_C_UNIT_XIN		("[xIn]")
#define		SET_P_C_UNIT_XIR		("[xIr]")
//@[-11] 2014-11-04 変更(壬生) start
//@#define		SET_P_C_UNIT_AT			("at   \x25")	// at   %
#define		SET_P_C_UNIT_AT			("at")	// at
#define		SET_P_C_UNIT_PER		("[\x25]")		// %
//@[-11] 2014-11-04 変更(壬生) end
#define		SET_P_C_I6T				("\x21")
#define		SET_P_C_I2T				("\x20")
#define		SET_P_C_NOT_NP			("--")

//////////////////////////
// リセット画面データ
//////////////////////////
#define		SET_R_C_TRIP			(" TRIP     ")
#define		SET_R_C_ALL				(" ALL      ")
//@ [D041] 2016-08-05 変更(三並) start
//@#define		SET_R_C_EP				(" Wh       ")
//@#define		SET_R_C_EPREG			(" REG_Wh   ")
//@#define		SET_R_C_EQ				(" varh     ")
#define		SET_R_C_EP				(" EP       ")
#define		SET_R_C_EPREG			(" EPr      ")
#define		SET_R_C_EQ				(" EQ       ")
//@ [D041] 2016-08-05 変更(三並) end

//////////////////////////
// インフォメーション画面データ
//////////////////////////
#define		SET_R_C_MODEL			(" MODEL    ")
//@ [D032] 2016-07-19 削除(香川) start
//@#define		SET_R_C_ADDRESS			(" ADDRESS  ")
//@ [D032] 2016-07-19 削除(香川) end

//@ [D012][D032] 2016-07-19 変更(香川) start
//@#define		SET_R_C_TYPE			("TYPE/")
//@#define		SET_R_C_AF				("AF  /")
//@#define		SET_R_C_IO				("IOr /")
//@#define		SET_R_C_POLE			("POLE/")
#define		SET_R_C_TYPE			("TYPE   /")
#define		SET_R_C_AF				("AF     /")
#define		SET_R_C_IO				("I$nMAX /")		// I⊿nMAX
#define		SET_R_C_POLE			("POLE   /")
#define		SET_R_C_COM				("COM    /")
#define		SET_R_C_ADDRESS			("ADDRESS/")
//@ [D012][D032] 2016-07-19 変更(香川) end

#define		SET_R_C_TNF				("NF")
#define		SET_R_C_TNV				("NV")
//@ [D032] 2016-07-19 変更(香川) start
//@#define		SET_R_C_TNFZ			("NF_Z")
#define		SET_R_C_TNFZ			("NF-Z")
//@ [D032] 2016-07-19 変更(香川) end
//@ [K031] 2018-06-26 追加(三並)start
#define		SET_R_C_TNF_T				("NF T")		//トヨタ対応品NF
#define		SET_R_C_TNV_T				("NV T")		//トヨタ対応品NV
#define		SET_R_C_TNFZ_T				("NF-Z T")		//トヨタ対応品NF-Z
//@ [K031] 2018-06-26 追加(三並)end

#define		SET_R_C_250AF			("250AF")
#define		SET_R_C_32AF			("32AF")
#define		SET_R_C_63AF			("63AF")
#define		SET_R_C_100AF			("100AF")
#define		SET_R_C_125AF			("125AF")
#define		SET_R_C_160AF			("160AF")
#define		SET_R_C_225AF			("225AF")
#define		SET_R_C_250AF			("250AF")
#define		SET_R_C_400AF			("400AF")
#define		SET_R_C_600AF			("600AF")
#define		SET_R_C_630AF			("630AF")
#define		SET_R_C_800AF			("800AF")
#define		SET_R_C_1000AF			("1000AF")
#define		SET_R_C_1200AF			("1200AF")
#define		SET_R_C_1250AF			("1250AF")
#define		SET_R_C_1600AF			("1600AF")

#define		SET_R_C_30MA			("30mA")
#define		SET_R_C_50MA			("50mA")
#define		SET_R_C_500MA			("500mA")
#define		SET_R_C_1000MA			("1000mA")
//@[B028] 2015-02-19 追加(三並) start
#define		SET_R_C_BAR_MA			("----mA")
//@[B028] 2015-02-19 追加(三並) end

#define		SET_R_C_3P				("3P")
#define		SET_R_C_4P				("4P")

#define		SET_R_C_NO_ADD			("---")

//@ [D032] 2016-07-19 追加(香川) start
#define		SET_I_MDL_C_BNET		("B/NET")
#define		SET_I_MDL_C_CCLINK		("CC-Link")
#define		SET_I_MDL_C_MODBUS		("MODBUS")
#define		SET_I_MDL_C_PULSE		("PULSE")
#define		SET_I_MDL_C_NO_COM		("---")

#define		SET_I_PRT_C_LTD			("LTD    /")
#define		SET_I_PRT_C_LTD_IN		("In  :")
#define		SET_I_PRT_C_LTD_IR		("Ir  :")
#define		SET_I_PRT_C_LTD_TL		("TL  :")
#define		SET_I_PRT_C_LTD_at		("at  :")
#define		SET_I_PRT_C_LTD_I6T		("\x21")			// I6t

#define		SET_I_PRT_C_STD			("STD    /")
#define		SET_I_PRT_C_STD_IS		("Is  :")
#define		SET_I_PRT_C_STD_TS		("Ts  :")
#define		SET_I_PRT_C_STD_I2T		("\x20")			// I2t

#define		SET_I_PRT_C_INST		("INST   /")
#define		SET_I_PRT_C_INST_II		("Ii  :")

#define		SET_I_PRT_C_ER			("ER     /")
#define		SET_I_PRT_C_ER_IDN		("I$n :")			// I⊿n :
#define		SET_I_PRT_C_ER_TE		("Te  :")

#define		SET_I_AL_C_PAL			("PAL    /")
#define		SET_I_AL_C_EPAL			("EPAL   /")
#define		SET_I_AL_C_IDMAL		("IDM_AL /")
#define		SET_I_AL_C_ECA			("ECA    /")
#define		SET_I_AL_C_NLA			("NLA    /")
#define		SET_I_AL_C_ILAAL		("ILA_AL /")
#define		SET_I_AL_C_IUBAL		("IUB_AL /")
#define		SET_I_AL_C_ALHOLD		("AL_HOLD/")
#define		SET_I_AL_C_PU			("PU  :")
#define		SET_I_AL_C_TIME			("TIME:")

#define		SET_I_MEA_C_PHASE		("PHASE  /")
#define		SET_I_MEA_C_LINES		("LINE_S /")
#define		SET_I_MEA_C_DEMAND		("DEMAND /")
#define		SET_I_MEA_C_DATE		("DATE   /")
#define		SET_I_MEA_C_PULSE		("PULSE  /")

#define		SET_I_C_V				("Ｖ")
#define		SET_I_C_ERSION			("ERSION")

#define		SET_I_C_UNIT_MA			("[mA]")
#define		SET_I_C_UNIT_A			("[A]")
#define		SET_I_C_UNIT_PER		("[%]")
#define		SET_I_C_UNIT_S			("[s]")
#define		SET_I_C_UNIT_XIN		("[xIn]")
#define		SET_I_C_UNIT_MIN		("[min]")
#define		SET_I_C_UNIT_KWH		("[kWh]")
#define		SET_I_C_SLASH			("/")
#define		SET_I_C_COLON			(":")
#define		SET_I_C_SPACE			(" ")
#define		SET_I_C_ARROW_UP		("\x08")
#define		SET_I_C_ARROW_DOWN		("\x09")
#define		SET_I_C_ON				(" ON")

#define		SET_I_C_NON_PHASE		(" ---")
#define		SET_I_C_NON_PULSE		("-----")
//@ [D032] 2016-07-19 追加(香川) end

//////////////////////////
// 設定画面データ
//////////////////////////
#define		SET_S_C_PHASE			(" LINE_S   ")	// Phaseから名称変更 ただしﾃﾞﾌｧｲﾝ名は変更しない  E13
#define		SET_S_C_SET				(" SETTING  ")
#define		SET_S_C_MEASURE			(" MEASURE  ")
#define		SET_S_C_ALARM			(" ALARM    ")
#define		SET_S_C_LCD				(" LCD      ")
#define		SET_S_C_DATE			(" DATE     ")
//@ [D041] 2016-08-05 変更(三並) start
//@#define		SET_S_C_EPEQ			(" Wh/varh  ")
#define		SET_S_C_EPEQ			(" EP/EQ    ")
//@ [D041] 2016-08-05 変更(三並) end
#define		SET_S_C_LINESYS			(" PHASE    ")
#define		SET_S_C_DEMAND			(" DEMAND   ")
#define		SET_S_C_LINE_S			(" LINE_S   ")
#define		SET_S_C_PULSE			(" PULSE    ")
#define		SET_S_C_ISEL			(" ITEM_S   ")
#define		SET_S_C_FSEL			(" FREE_S   ")
#define		SET_S_C_PAL				(" PAL      ")
#define		SET_S_C_IDMAL			(" IDM_AL   ")
#define		SET_S_C_ILAAL			(" ILA_AL   ")
#define		SET_S_C_IUBAL			(" IUB_AL   ")
//@[A109] 2015-01-14 変更(壬生) start
//@#define		SET_S_C_ALHOLD			(" AL_Hold  ")
#define		SET_S_C_ALHOLD			(" AL_HOLD  ")
//@[A109] 2015-01-14 変更(壬生) end
#define		SET_S_C_EPAL			(" EPAL     ")

#define		SET_S_C_LCDBL			(" BACK_L   ")
#define		SET_S_C_CONTRAST		(" CTRST    ")
#define		SET_S_C_BRT_W			(" BRT_W    ")
#define		SET_S_C_BRT_R			(" BRT_R    ")
#define		SET_S_C_VIEW			(" VIEW     ")
//@ [D006] 2016-06-09 追加(正岡) start
#define		SET_S_C_REV_BW			(" REV_B/W  ")
//@ [D006] 2016-06-09 追加(正岡) end
//@ [D033] 2016-07-19 追加(三並) start
#define		SET_S_C_AL_BL			(" AL_BL    ")
//@ [D033] 2016-07-19 追加(三並) end

#define		SET_S_C_ARROW			("*")
//@ [D011] 2016-07-01 変更(香川) start
//@#define		SET_S_C_UP				(",")
//@#define		SET_S_C_DOWN			("@")
//@#define		SET_S_C_RIGHT			(">")
//@#define		SET_S_C_LEFT			("<")
#define		SET_S_C_UP				("\x08")
#define		SET_S_C_DOWN			("\x09")
#define		SET_S_C_RIGHT			("\x08")
#define		SET_S_C_LEFT			("\x09")
//@ [D011] 2016-07-01 変更(香川) end
#define		SET_S_C_MIDP			("・")
#define		SET_S_C_UNIT_MIN		("\x16")
#define		SET_S_C_UNIT_KWH		("[kWh]")
#define		SET_S_C_UNIT_KVARH		("kvarh")
#define		SET_S_C_UNIT_PER		("[%]")
#define		SET_S_C_1P2W			("1P2W")
#define		SET_S_C_1P3W			("1P3W")
#define		SET_S_C_3P3W			("3P3W")
#define		SET_S_C_3P4W			("3P4W")
#define		SET_S_C_NORMAL			("NORMAL")
#define		SET_S_C_INVERSE			("INVERS")
#define		SET_S_C_1				("    1")
#define		SET_S_C_10				("   10")
#define		SET_S_C_100				("  100")
#define		SET_S_C_1000			(" 1000")
#define		SET_S_C_10000			("10000")
#define		SET_S_C_AUTORES			("AUTO")
#define		SET_S_C_HOLDING			("HOLD")
#define		SET_S_C_AUTOOFF			("AUTO")
#define		SET_S_C_BL_ON			("ON  ")
#define		SET_S_C_BL_OFF			("OFF ")
#define		SET_S_C_PU				("PU")
#define		SET_S_C_TIME			("TIME")
#define		SET_S_C_NOT_VALUE		("---")
#define		SET_S_C_12_SPACE		("     ")
#define		SET_S_C_S1_DATE			("DATE")
#define		SET_S_C_S1_TIME			("TIME")
#define		SET_S_C_S2_DEMAND		("Demand")
#define		SET_S_C_S2_TIME			("Time")
#define		SET_S_C_S3_PHASE		("LineSys")			// Phaseから名称変更 ただしﾃﾞﾌｧｲﾝ名は変更しない  E11
#define		SET_S_C_S4_LINESYS		("Phase  ")			// LineSysから名称変更 ただしﾃﾞﾌｧｲﾝ名は変更しない  E13
#define		SET_S_C_S5_PULSE		("Pulse")
#define		SET_S_C_S6_EP			("EP")
#define		SET_S_C_S7_PAL			("PAL")
#define		SET_S_C_S8_IDMAL		("IDM_AL")
#define		SET_S_C_S9_ILAAL		("ILA_AL")
#define		SET_S_C_S10_IUBAL		("IUB_AL")
#define		SET_S_C_S11_EPAL		("EPAL")
#define		SET_S_C_S12_ALHOLD		("AL_Hold")
#define		SET_S_C_S15_ON			("ON     ")
#define		SET_S_C_S15_OFF			("OFF    ")
#define		SET_S_C_S16_DIRECTN		("\x1C\x1D\x1E")
//@[B031] 2015-03-03 変更(三並) start
//@#define		SET_S_C_S15_HVIEW		("H_VIEW ")
//@#define		SET_S_C_S15_VVIEWL		("V_VIEWL")
//@#define		SET_S_C_S15_VVIEWR		("V_VIEWR")
#define		SET_S_C_S15_VVIEW		("V_VIEW ")
#define		SET_S_C_S15_HVIEW1		("H_VIEW1")
#define		SET_S_C_S15_HVIEW2		("H_VIEW2")
//@[B031] 2015-03-03 変更(三並) end
//@ [D033] 2016-07-19 追加(三並) start
#define		SET_S_C_LIGHT			("LIGHT")
#define		SET_S_C_BLINK			("BLINK")
//@ [D033] 2016-07-19 追加(三並) end

#define		SET_S_C_S17_EQ			("EQ")
//@ [D041] 2016-08-05 変更(三並) start
//@#define		SET_S_C_EP				(" Wh       ")
//@#define		SET_S_C_EPREG			(" REG_Wh   ")
//@#define		SET_S_C_EQ				(" varh     ")
//@#define		SET_S_C_A				(" A        ")
#define		SET_S_C_EP				(" EP       ")
#define		SET_S_C_EPREG			(" EPr      ")
#define		SET_S_C_EQ				(" EQ       ")
#define		SET_S_C_A				(" I        ")
//@ [D041] 2016-08-05 変更(三並) end
#define		SET_S_C_V				(" V        ")
//@ [D041] 2016-08-05 変更(三並) start
//@#define		SET_S_C_W				(" W        ")
//@#define		SET_S_C_VAR				(" var      ")
#define		SET_S_C_W				(" P        ")
#define		SET_S_C_VAR				(" Q        ")
//@ [D041] 2016-08-05 変更(三並) end
#define		SET_S_C_PF				(" PF       ")
#define		SET_S_C_HZ				(" Hz       ")
#define		SET_S_C_HI_A			(" HI(A)    ")
#define		SET_S_C_HI_P			(" HI(%)    ")
//@ [D008] 2016-06-13 変更(正岡) start
//@#define		SET_S_C_IO				(" Io       ")
#define		SET_S_C_IO				(" Ig       ")
//@ [D008] 2016-06-13 変更(正岡) end
#define		SET_S_C_FREE			(" FREE     ")
#define		SET_S_C_TRIP_A			(" TRIP/AL  ")
#define		SET_S_C_SEQ				(" SEQ_CHK  ")
//@[A108] 2015-01-14 追加(三並) start
#define		SET_S_C_NON				(" -        ")
//@[A108] 2015-01-14 追加(三並) end
#define		SET_S_C_14PL			(" 1/4P_L   ")
#define		SET_S_C_14PR			(" 1/4P_R   ")
#define		SET_S_C_24PL			(" 2/4P_L   ")
#define		SET_S_C_24PR			(" 2/4P_R   ")
#define		SET_S_C_34PL			(" 3/4P_L   ")
#define		SET_S_C_34PR			(" 3/4P_R   ")
#define		SET_S_C_44PL			(" 4/4P_L   ")
#define		SET_S_C_44PR			(" 4/4P_R   ")

#define		SET_S_C_14PT			(" 1/4P_T   ")
#define		SET_S_C_14PB			(" 1/4P_B   ")
#define		SET_S_C_24PT			(" 2/4P_T   ")
#define		SET_S_C_24PB			(" 2/4P_B   ")
#define		SET_S_C_34PT			(" 3/4P_T   ")
#define		SET_S_C_34PB			(" 3/4P_B   ")
#define		SET_S_C_44PT			(" 4/4P_T   ")
#define		SET_S_C_44PB			(" 4/4P_B   ")

#define		SET_S_C_ITEM			(" ITEM     ")
#define		SET_S_C_PHA				(" PHASE    ")
#define		SET_S_C_VAL				(" VALUE    ")
//@ [D041] 2016-08-05 変更(三並) start
//@#define		SET_S_C_FR_I_A			(" A        ")
#define		SET_S_C_FR_I_A			(" I        ")
//@ [D041] 2016-08-05 変更(三並) end
#define		SET_S_C_FR_I_V			(" V        ")
//@ [D041] 2016-08-05 変更(三並) start
//@#define		SET_S_C_FR_I_W			(" W        ")
//@#define		SET_S_C_FR_I_VAR		(" var      ")
//@#define		SET_S_C_FR_I_WH			(" Wh       ")
//@#define		SET_S_C_FR_I_REG		(" REG_Wh   ")
//@#define		SET_S_C_FR_I_VARH		(" varh     ")
#define		SET_S_C_FR_I_W			(" P        ")
#define		SET_S_C_FR_I_VAR		(" Q        ")
#define		SET_S_C_FR_I_WH			(" EP       ")
#define		SET_S_C_FR_I_REG		(" EPr      ")
#define		SET_S_C_FR_I_VARH		(" EQ       ")
//@ [D041] 2016-08-05 変更(三並) end
#define		SET_S_C_FR_I_PF			(" PF       ")
#define		SET_S_C_FR_I_HZ			(" Hz       ")
#define		SET_S_C_FR_I_HI_A		(" HI(A)    ")
#define		SET_S_C_FR_I_HI_P		(" HI(%)    ")
//@ [D008] 2016-06-13 変更(正岡) start
//@#define		SET_S_C_FR_I_IO			(" Io       ")
#define		SET_S_C_FR_I_IO			(" Ig       ")
//@ [D008] 2016-06-13 変更(正岡) end
#define		SET_S_C_FR_I_FREE		(" free     ")
#define		SET_S_C_FR_I_TRIP_A		(" TRIP/AL  ")
#define		SET_S_C_FR_I_SEQ		(" SEQ_CHK  ")

#define		SET_S_C_FR_P_1			(" 1        ")
#define		SET_S_C_FR_P_2			(" 2        ")
#define		SET_S_C_FR_P_3			(" 3        ")
#define		SET_S_C_FR_P_N			(" N        ")
#define		SET_S_C_FR_P_12			(" 1-2      ")
#define		SET_S_C_FR_P_23			(" 2-3      ")
#define		SET_S_C_FR_P_31			(" 3-1      ")
#define		SET_S_C_FR_P_1N			(" 1-N      ")
#define		SET_S_C_FR_P_2N			(" 2-N      ")
#define		SET_S_C_FR_P_3N			(" 3-N      ")

#define		SET_S_C_FR_V_CU			(" CURRENT  ")
#define		SET_S_C_FR_V_DE			(" DEMAND   ")
#define		SET_S_C_FR_V_D_MAX		(" D_MAX    ")
//@ [D038] 2016-07-26 変更(三並)start
#define		SET_S_C_FR_V_D_MAX_P	(" D_MAX_P  ")
//@ [D038] 2016-07-26 変更(三並)end
#define		SET_S_C_FR_V_MAX		(" MAX      ")
//@ [D035] 2016-07-15 変更(香川)start
//@#define		SET_S_C_FR_V_CU_ALL		(" @        ")
#define		SET_S_C_FR_V_CU_ALL		(" Total    ")
//@ [D035] 2016-07-15 変更(香川)end
#define		SET_S_C_FR_V_CU_1st		(" 1st      ")
#define		SET_S_C_FR_V_CU_3rd		(" 3rd      ")
#define		SET_S_C_FR_V_CU_5th		(" 5th      ")
#define		SET_S_C_FR_V_CU_7th		(" 7th      ")
#define		SET_S_C_FR_V_CU_9th		(" 9th      ")
#define		SET_S_C_FR_V_CU_11th	(" 11th     ")
#define		SET_S_C_FR_V_CU_13th	(" 13th     ")
#define		SET_S_C_FR_V_CU_15th	(" 15th     ")
#define		SET_S_C_FR_V_CU_17th	(" 17th     ")
#define		SET_S_C_FR_V_CU_19th	(" 19th     ")
#define		SET_S_C_FR_V_MA_ALL		(" M@       ")
#define		SET_S_C_FR_V_MA_1st		(" M1st     ")
#define		SET_S_C_FR_V_MA_3rd		(" M3rd     ")
#define		SET_S_C_FR_V_MA_5th		(" M5th     ")
#define		SET_S_C_FR_V_MA_7th		(" M7th     ")
#define		SET_S_C_FR_V_MA_9th		(" M9th     ")
#define		SET_S_C_FR_V_MA_11th	(" M11th    ")
#define		SET_S_C_FR_V_MA_13th	(" M13th    ")
#define		SET_S_C_FR_V_MA_15th	(" M15th    ")
#define		SET_S_C_FR_V_MA_17th	(" M17th    ")
#define		SET_S_C_FR_V_MA_19th	(" M19th    ")
#define		SET_S_C_FR_V_CU_F_ON	(" CUR/F    ")
#define		SET_S_C_FR_V_DE_F_ON	(" DM/F     ")
#define		SET_S_C_FR_V_DMA_F_ON	(" D_MAX/F  ")
#define		SET_S_C_FR_V_CU_F_OFF	(" CUR/     ")
#define		SET_S_C_FR_V_DE_F_OFF	(" DM/      ")
#define		SET_S_C_FR_V_DMA_F_OFF	(" D_MAX/   ")
//@ [D035] 2016-07-15 追加(香川)start
#define		SET_S_C_FR_V_PCT_ALL	(" THD      ")
//@ [D035] 2016-07-15 追加(香川)end

#define		SET_S_C_FR_P_AL			(" ALL      ")
#define		SET_S_C_FR_P_AVE		(" AVE      ")
#define		SET_S_C_FR_P_NOP		(" -        ")

#define		SET_S_C_LBRACKET		("[")
#define		SET_S_C_RBRACKET		("]")

//@ [B023] 2015-02-18 追加(三並)start
#define		SET_REF_C_ON		(" [ON]")
#define		SET_REF_C_OFF		(" [OFF]")
//@ [B023] 2015-02-18 追加(三並)end


//////////////////////////
// デモ画面データ
//////////////////////////
#define		SET_DEMO_R				("Ｄ")
#define		SET_DEMO_ESET			("EMO")
#define		SET_DEMO_MODE0			("PTN1")
#define		SET_DEMO_MODE1			("PTN2")
#define		SET_DEMO_DEMO_END		("END")

// アンペアフレーム境界値
#define		SET_ANPFLM_BORDER		((ushort)0x07)
#define		SET_IS_MIN				(20)			//最小値
#define		SET_IS_BORDER			(40)			//境界値(40)
#define		SET_IS_MAX				(100)			//最大値

// Is加減算値
#define		SET_IS_STEP1_NUM		(5)				//変化加減算値(5)
#define		SET_IS_STEP2_NUM		(10)			//変化加減算値(10)

// Ts最大/最小値
//@[B022] 2015-02-17 追加(壬生) start
#define		SET_TS_MON_MIN			(0)				//最小値(小型：表示は0.06とする)
//@[B022] 2015-02-17 追加(壬生) end
#define		SET_TS_MIN				(1)				//最小値
#define		SET_TS_MAX				(3)				//最大値

// IDM_PU最大/最小
#define		SET_IDMPU_MIN			(50)			//最小値
#define		SET_IDMPU_MAX			(100)			//最大値

// IDM_T境界値
#define		SET_IDMT_MIN			(1)				//最小値
#define		SET_IDMT_BORDER			(10)			//境界値(10)
#define		SET_IDMT_MAX			(30)			//最大値

// IDM_T加減算値
#define		SET_IDMT_STEP_NUM		(5)				//変化加減算値(5)

// EPAL_PU境界値
#define		SET_EPALPU_MIN			(5)				//最小値
#define		SET_EPALPU_BORDER1		(20)			//境界値(20)
#define		SET_EPALPU_BORDER2		(100)			//境界値(100)
#define		SET_EPALPU_MAX			(1000)			//最大値

// EPAL_PU加減算値
#define		SET_EPALPU_STEP1_NUM	(5)				//変化加減算値(5)
#define		SET_EPALPU_STEP2_NUM	(10)			//変化加減算値(10)
#define		SET_EPALPU_STEP3_NUM	(100)			//変化加減算値(100)

// EPAL_T最大/最小
#define		SET_EPALT_MIN			(1)				//最小値
#define		SET_EPALT_BORDER		(10)			//境界値(10)
#define		SET_EPALT_MAX			(100)			//最大値

// EPAL_T加減算値
#define		SET_EPALT_STEP_NUM		(10)			//変化加減算値(10)

// 年最大/最小
#define		SET_YEAR_MIN			(0)				//最小値
#define		SET_YEAR_MAX			(99)			//最大値

// 月最大/最小
#define		SET_MONTH_MIN			(1)				//最小値
#define		SET_MONTH_MAX			(12)			//最大値

// 日最大/最小
#define		SET_DAY_MIN				(1)				//最小値
#define		SET_DAY_MAX				(31)			//最大値

// 時最大/最小
#define		SET_HOUR_MIN			(0)				//最小値
#define		SET_HOUR_MAX			(23)			//最大値

// 分最大/最小
#define		SET_MINUTE_MIN			(0)				//最小値
#define		SET_MINUTE_MAX			(59)			//最大値


// 四捨五入加算値
#define		SET_ROUND_OFF_1POINT	(5)				//四捨五入加算値
#define		SET_ROUND_OFF_2POINT	(50)			//四捨五入加算値
#define		SET_ROUND_OFF_3POINT	(500)			//四捨五入加算値
// 切捨て除算値
#define		SET_ROUND_DWN_1POINT	(10)			// 切捨て除算値
#define		SET_ROUND_DWN_2POINT	(100)			// 切捨て除算値
#define		SET_ROUND_DWN_3POINT	(1000)			// 切捨て除算値
#define		SET_ROUND_DWN_4POINT	(10000)			// 切捨て除算値
#define		SET_ROUND_DWN_5POINT	(100000)		// 切捨て除算値
#define		SET_ROUND_DWN_6POINT	(1000000)		// 切捨て除算値

// デマンド時限範囲外値
#define		SET_DM_OUT_RANGE		(2)				// 2min
// デマンド上限値値
#define		SET_DM_MIN				(0)				//デマンド上限最小値
#define		SET_DM_MAX				(15)			//デマンド上限最大値
#define		SET_DM_MAX_HEX			((ushort)0x0014)

// 項目選択幅(SET縦)
#define		SET_V_SEL_LEN			(2)				// 項目選択幅(SET縦)

//2月	
#define		SET_FEB					(2)				//2月	
// 閏年の2月末尾
#define		SET_LEAP_DAY			(29)			// 閏年の2月末尾
// 年補正値
#define		SET_ADD_YEAR			(2000)			// 年補正値

// 閏年判定値
#define		SET_LEAP_4				(4)				// 閏年判定値
#define		SET_LEAP_100			(100)			// 閏年判定値
#define		SET_LEAP_400			(400)			// 閏年判定値

// 電力量1桁最大/最小値
#define		SET_WH_1P_MIN			(0)				//電力量1桁最小値
#define		SET_WH_1P_MAX			(9)				//電力量1桁最大値


#define		SET_ALARM_ON			(0)				// アラーム設定値ON
#define		SET_ALARM_OFF			(1)				// アラーム設定値OFF

#define		EPAL_ON					(0)				// EPAL設定値ON
#define		EPAL_OFF				(1)				// EPAL設定値OFF

#define		SET_ITEM_F0				(0)				//実フォーカスの最小

//@[B020] 2015-02-24 壬生(追加) start
#define		SET_MONI_IN				(0x00)			//In(設定可能)
#define		SET_MONI_I6T			(0x01)			//I6t(設定可能)
#define		SET_MONI_NP				(0x02)			//NP(設定可能)
#define		SET_MONI_IS				(0x00)			//IS(設定可能)
#define		SET_MONI_TS				(0x01)			//TS(設定可能)
#define		SET_MONI_I2T			(0x02)			//I2t(設定可能)
#define		SET_MONI_II				(0x03)			//Ii(設定不可)
#define		SET_MOD_PRT				(0x10)			//モニタ/設定判断フラグ
//@[B020] 2015-02-24 壬生(追加) end
//
// マクロ
//
#define		BCD2BIN(a)		(uchar)(((((a) & 0xf0) >> 4) * 10) + ((a) & 0x0f))	// BCD2BIN 変換範囲：00h～99h

#define		BIN2BCD(a)		(uchar)((((a) / 10) << 4) | ((a) % 10))				// BIN2BCD 変換範囲：0～99

#define		SETONOFF(a)		(uchar)((a)?0:1)

/****************************************/
/*	内部変数構造体						*/
/****************************************/
typedef struct _CRD_TBL 		// 座標指定構造体
{
	uchar			page;		// ページアドレス
	uchar			colblk;		// カラムブロック
} CRD_TBL;

typedef struct _STR_DSP_TBL		// 文字列表示テーブル構造体
{
	CRD_TBL			crdnt[2];	// 座標
	uchar 			*str;		// データポインタ
	uchar			chrtype;	// 文字種別
	uchar			reserve;	// 予備
} STR_DSP_TBL;

typedef struct _NUM_DSP_TBL 	// 数値表示テーブル構造体
{
	CRD_TBL			crdnt[2];	// 座標
	uchar			db;			// 小数点位置
	uchar			len;		// 表示桁数
	uchar			chrtype;	// 文字種別
	uchar			atr;		// ゼロサプレス
} NUM_DSP_TBL;

typedef struct _DATE_DSP_TBL 	// 日付時刻表示テーブル構造体
{
	CRD_TBL			crdnt[2];	// 座標
	uchar			chrtype;	// 文字種別
	uchar			reserve;	// 予備
} DATE_DSP_TBL;

typedef struct	_SET_BIT_DEF 	// ushortビット定義
{
	ushort	b0:1;				// 変更データ0ビット目
	ushort	b1:1;				// 変更データ1ビット目
	ushort	b2:1;				// 変更データ2ビット目
	ushort	b3:1;				// 変更データ3ビット目
	ushort	b4:1;				// 変更データ4ビット目
	ushort	b5:1;				// 変更データ5ビット目
	ushort	b6:1;				// 変更データ6ビット目
	ushort	b7:1;				// 変更データ7ビット目
	ushort	b8:1;				// 変更データ8ビット目
	ushort	b9:1;				// 変更データ9ビット目
	ushort	b10:1;				// 変更データ10ビット目
	ushort	b11:1;				// 変更データ11ビット目
	ushort	b12:1;				// 変更データ12ビット目
	ushort	b13:1;				// 変更データ13ビット目
	ushort	b14:1;				// 変更データ14ビット目
	ushort	b15:1;				// 変更データ15ビット目
} SET_BIT_DEF;

typedef	union	_SET_USHORT_BIT //各種変更データテーブル構造体
{
	SET_BIT_DEF		bit;		//変更データ
	ushort			data;		//データバイト
} SET_USHORT_BIT;

//@ [D003] 2016-08-01 追加(香川) start
typedef struct _SET_LCD_BACKUP_TBL{			// LCD設定値バックアップ構造体定義
	uchar		bk_flg;						// バックアップフラグ
	ushort		contrast;					// コントラスト調整値（0～4）
	ushort		lcdbl;						// バックライト点灯方式（0～2）
	ushort		br_w;						// 白色LED輝度調整値（1～7）
	ushort		br_r;						// 赤色LED輝度調整値（1～7）
} SET_LCD_BACKUP_TBL;
//@ [D003] 2016-08-01 追加(香川) end
/********************************************************************/
/*					プログラム間共通データ							*/
/********************************************************************/
/********************************************************************/
/*					モジュール間共通データ							*/
/*					変数宣言部(設定表示機能共通)					*/
/********************************************************************/
#ifdef __SETDSP_MAIN__
#define GLOBALSETDSP	__no_init
#else
#define GLOBALSETDSP	extern
#endif	/* #ifdef __SETDSP_MAIN__ */
GLOBALSETDSP	ulong		set_mod_work[SET_WORK_OFS_NUM];							// 設定変更用ワーク
GLOBALSETDSP	ushort		set_chg_figure;											// 設定変更桁
GLOBALSETDSP	ushort		set_chg_sts;											// 変更選択状態
GLOBALSETDSP	uchar		set_work;   											// FREE選択
GLOBALSETDSP	uchar		F_pos;   												// FREE 表示開始位置
GLOBALSETDSP	TIME_DATA	set_mod_time;											// 設定値変更用時刻
GLOBALSETDSP	uchar		set_epeq_mod_work[SET_WH_VARH_OFS_NUM];					// EP/EQ設定値変更用ワーク
//@ [D003] 2016-08-01 追加(香川) start
GLOBALSETDSP	SET_LCD_BACKUP_TBL	set_lcd_data_bak;								// LCD設定値(バックアップ)
//@ [D003] 2016-08-01 追加(香川) end
//@ [D017] 2016-08-09 追加(三並)start
GLOBALSETDSP	uchar		set_disp_l_pos;											//設定メニューリストの表示開始位置
//@ [D017] 2016-08-09 追加(三並)end
/********************************************************************/
/*      			外部関数宣言部                                  */
/********************************************************************/
													// 文字列セット							<Z.100>
extern	void str_set(uchar page, uchar colblk, const uchar *str,
					 uchar chrtype, uchar pos,uchar image);
													// 数値セット							<Z.101>
extern	void	num_set( NUM_SETD *nsdp );
													// 年月日表示							<Z.102>
extern	void lcd_disp_Date (uchar page, uchar colblk,TIME_DATA val,
							uchar chrtype, uchar pos, uchar imag);
													// 時刻表示								<Z.103>
extern	void lcd_disp_time( uchar page, uchar colblk, TIME_DATA val,
							uchar chrtype, uchar pos, uchar imag );
extern	void lcd_disp_change (uchar sel);			// 変更許可画面							<Z.104>
extern	void lcd_disp_reset (uchar sel);			// リセット許可画面						<Z.105>
extern	void lcd_disp_setting(void);				// 処理中画面							<Z.106>
extern	void lcd_contrast(uchar contrast);			// コントラスト調整出力					<Z.112>
extern	void lcd_directn(uchar dire);				// 表示方向設定処理						<Z.113>
extern	void lcd_disp_demo_transit (uchar sel);		// デモモード移行許可画面				<Z.117>
extern	void lcd_disp_demo_st_end (uchar sel);		// デモモード開始/終了許可画面			<Z.118>
extern	void font7_str_set( uchar page, uchar colblk, const uchar *str, 
							uchar pos, uchar imag, uchar updown);
													//フォントデータ７セット				<A.10>

//@[-90] 2014-10-24 追加(吉川) start
extern	char 	i2c_com(void);						// I2C通信プログラム					<1.1>
//@[-90] 2014-10-24 追加(吉川) end

//@extern	ushort	LIB_d_com_tim_read_1ms(uchar pos);					// 汎用タイマリード(1ms毎)	<Z.1>
//@extern	void	LIB_d_com_tim_write_1ms(uchar pos, ushort value);	// 汎用タイマライト(1ms毎)	<Z.2>


//@[-10][-11] 2014-10-29 追加(三並) start
													//メニュー表示(プルダウン)	<LIB.LCD.1>
extern	void lcd_disp_pdmenu(uchar page, uchar colblk, const uchar **str,
							 uchar max_cnt, uchar fpos, const uchar *title,
							 uchar directin, uchar opt);
													//ガイド表示				<LIB.LCD.2>
extern	void lcd_disp_guide(uchar guide_onoff,const uchar * str_guide_item,
							const uchar *str_guide_phase,
							const uchar *str_guide_value);
													//ガイド表示FSEL用			<LIB.LCD.3>
extern	void lcd_disp_guide_set(uchar guide_onoff,const uchar * str_guide_item,
								const uchar * str_guide_phase,
								const uchar * str_guide_value);
													//設定メニュータイトル表示	<LIB.LCD.4>
extern	void lcd_disp_set_menu_title(uchar title_onoff,const uchar * str_title1, 
										const uchar * str_title2,
										const uchar *str_title3);
													//設定メニュー表示			<LIB.LCD.5>
extern	void lcd_disp_set_menu(uchar page, uchar colblk, const uchar **str, 
								uchar max_cnt, uchar fpos, uchar directin, uchar opt);

extern	void lcd_disp_return(void);					//リターン表示				<LIB.LCD.6>
													// インジケータ調整表示画面	<LIB.LCD.10>
extern	void lcd_indicator_disp(uchar maxcnt,uchar fpos);
extern	uchar	check_master_format_pnl(void);		// フォーマット判定処理(パネルカット)<COM.PNL.4>
//@[-10][-11] 2014-10-29 追加(三並) end

/********************************************************************/
/*                  内部関数宣言部  （プロトタイプ宣言）            */
/********************************************************************/
#ifdef __SETDSP_MAIN__
//@ 各設定画面よりメイン処理へ提供関数
extern	void	set_protect_dsp(void);										// 保護特性表示							<1.1.1>
extern	void	set_erase_dsp(void);										// イレース表示							<1.1.2>
extern	void	set_reset_dsp(void);										// リセット表示							<1.1.2.3.1>
extern	void	set_info_dsp(void);											// インフォメーション表示				<1.1.2.4>
extern	void	set_measure_dsp(void);										// Measure表示							<1.1.3.2>
extern	void	set_alarm_dsp(void);										// Alarm表示							<1.1.3.3>
extern	void	set_lcd_dsp(void);											// LCD表示								<1.1.3.4>
extern	void	set_date_dsp(void);											// Date表示								<1.1.3.5>
extern	void	set_epeq_dsp(void);											// EP/EQ表示							<1.1.3.6>
extern	void	set_item_dsp(void);											// ITEM_SEL表示							<1.1.3.7>
extern	void	set_free_dsp(void);											// FREE_SEL表示							<1.1.3.8>
extern	void	set_demo_dsp(void);											// デモ表示								<1.1.4>
#else
//@ 共通関数
																			// キー操作(2者択一)					<A.1>
extern	void	set_key_alternative(ulong* sel_data, uchar* now_dsp, uchar* child_dsp);
extern	void	set_key_permit(uchar dsprank);								// キー操作(変更許可)					<A.2>
extern	void	set_key_set_permit(uchar dsprank);							// キー操作(変更許可(設定用))			<A.3>
																			// キー操作(データステップ1)			<A.4>
extern	void	set_key_1step(uchar* now_dsp, uchar* child_dsp, ulong* updata,
							 	ulong dwnlimit, ulong uplimit, ulong dwnlimit_set,
							 	ulong uplimit_set);
																			// キー操作(メニュー)					<A.5>
extern	void	set_key_menu(uchar* now_dsp, uchar* child_dsp,
								uchar dwnlimit, uchar uplimit,
								uchar dwnlimit_set, uchar uplimit_set);
																			// キー操作(データステップ1(UP/DWN逆))	<A.6>
extern	void	set_key_1step_rev(uchar* now_dsp, uchar* child_dsp, ulong* updata,
								ulong dwnlimit, ulong uplimit, ulong dwnlimit_set,
								ulong uplimit_set);
																			//キー操作(データインクリメント)	<A.7>
extern	void	__updata_increment(ulong* updata,ulong uplimit,ulong uplimit_set);
																			//キー操作(データデクリメント)	<A.8>
extern	void	__updata_decrement(ulong* updata,ulong dwnlimit,ulong dwnlimit_set);
																			// 表示数値セット	<A.9>
extern	void	set_val(const NUM_DSP_TBL* NumTbl,uchar Tblpos,uchar pos,long val,uchar image);
//@ [D017] 2016-07-11 追加(三並)start
													// プルダウンメニューリスト再構築処理	<A.10>
extern	uchar	pdmenu_renew_list( uchar list_sel, 	uchar list_max_cnt, uchar disp_max_cnt, uchar *list_pos, uchar *list_cnt, uchar *list_cursor );
//@ [D017] 2016-07-11 追加(三並)end
#endif	/* #ifndef __SETDSP_MAIN__ */

#endif	/* #ifndef _SET_DSP_H_ */
