/****************************************************************/
/*																*/
/*	機種名		：電子式遮断器用MDU「計測表示ユニット」部		*/
/*				：												*/
/*	ファイル名	：meter_dsp.h									*/
/*	処理名		：計測表示プログラムヘッダファイル				*/
/*																*/
/*	作成日		：2015-02-09 三並								*/
/*																*/
/*	改定[-]		：2015-02-09 三並		 						*/
/*	改定[B]		：2015-03-11 三並		 						*/
/*	改定[C]		：2015-07-13 吉井		 						*/
/*	改定[D]		：2015-06-14 正岡、香川	 						*/
/*																*/
/****************************************************************/
/********************************************************************/
/*	＜改定履歴＞													*/
/*	[-]：シス仕(LND-B1016、LND-B1016-A)対応							*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[B]：シス仕(LND-B1016-B)対応									*/
/*	[B021] ：表示サイクリック(スクロール)対応						*/
/*																	*/
/*	<システム試験障害・組合せ試験障害による改定>					*/
/*	[C]：シス仕(LND-B1016-C)対応									*/
/*	[C104] 計測画面【TRIP/AL】の縦表示時、ALARMの文言が表示されない	*/
/*		   [障害通知書番号：NS00238]								*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[D]：シス仕(LND-B1016-D)対応									*/
/*	[D001] ：計測画面でITEM、PHASE、VALUEを押下した際の				*/
/*			 画面遷移を変更											*/
/*	[D002] ：メインメニュー画面でMENUを押下で						*/
/*			 計測画面に戻るように変更								*/
/*	[D008] ：漏洩電流の表記をIoからIgへ変更							*/
/*	[D009] ：ITEMごとのPHASE及びVALUEの値をRAM内に一時記憶し、		*/
/*			 ITEMを変更するとき、									*/
/*			 RAM内に記憶されているPHASE及びVALUEの値を読出し、		*/
/*			 その画面に遷移する処理の追加							*/
/*	[D025] ：FREEをFREE1/4,FREE2/4,FREE3/4,FREE4/4に				*/
/*			 TRIP/ALをTRIP,ALARMに表示するよう変更					*/
/*	[D026] ：ITEM_S の項目にFREEを追加								*/
/*	[D035] ：高調波の総合Σを										*/
/*			 高調波電流値はTotal、含有率はTHDに変更					*/
/*	[D037] ：検相表示で以下の何れかの条件が一致する場合、			*/
/*			 POSI/NEGAを「---」に変更								*/
/*				・相線式が1P2W、1P3W								*/
/*				・1-2相電圧または2-3相電圧が0V(測定下限以下)		*/
/*	[D038] ：最大相電流デマンド現在値項目追加						*/
/*	[D041] ：項目(ITEM)の表記を内蔵表示と統一するために変更する。	*/
/*																	*/
/********************************************************************/
#ifndef	_METER_DSP_H_
#define	_METER_DSP_H_

/********************************************************************/
/*                  インクルードファイル部                        	*/
/********************************************************************/
#include	"../../../extern.h"
#include	"../../fonts/Lcd_font.h"
#include	"../../lib/lib_lcd.h"

/********************************************************************/
/*					マクロ宣言部									*/
/********************************************************************/

// ------------------------------------------------------------------
// 共通
// ------------------------------------------------------------------

// 警報データ1の警報保持対象ビット
// 		PAL1(プレアラーム1)
// 		PAL2(プレアラーム2)
// 		OVER(過電流警報)
// 		EPAL(漏電プレアラーム)
// 		ECA(漏電アラーム)
// 		電流デマンドアラーム
// 		電流不平衡アラーム
// 		電流欠相アラーム
// 		温度アラーム
#define	ALARM1_CHKBIT	(ALARM_PAL1				|	\
						 ALARM_PAL2				|	\
						 ALARM_OVER				|	\
						 ALARM_EPAL				|	\
						 ALARM_ECA				|	\
						 ALARM_I_DEMAND			|	\
						 ALARM_I_NOT_BALANCE	|	\
						 ALARM_I_CUT			|	\
						 ALARM_TEMP)

#define	ALARM3_CHKBIT	(ALARM_NEUTRAL_CUT)		// 中性線欠相アラーム

// 力率 符号
//@[-11] 2014-10-25 追加(三並) start
#define PF_NON			(0)						// なし
#define PF_LEAD			(1)						// LEAD
#define PF_LAG			(2)						// LAG
//@[-11] 2014-10-25 追加(三並) end

//@[A109] 2015-01-14 変更(壬生) start
#define		SET_PF_LEAD				("LEAD")
#define		SET_PF_LAG				("LAG")
//@[A109] 2015-01-14 変更(壬生) end

// 計測値種別毎のLCD表示処理関数
typedef void (*set_lcd_func)(void);

// 計測値種別毎の表示データ取得関数
typedef void (*get_lcd_data)(uchar num,long *val, uchar *db,TIME_DATA **pmaxtime,uchar *is_signal);

#define MDUMAX_HI_DATA_NUM			10	// n次高調波電流最大値参照先テーブル項目数
	
#define STRTBL_TRIP_INF_FAULT_MAX	9	// 事故情報発生表示項目数

#define STRTBL_ALARM_TITLE_MAX		10	// 警報情報表示項目数

#define STRTBL_MENU_ITEM_MAX		6	// メインメニュー表示項目数

#define STRTBL_HI_TITLE_MAX			11	// 高調波電流表示項目数

#define GET_LCD_DATA_MAX			14	// 計測値取得関数テーブル最大数

//@ [D001] 2016-06-08 追加(香川)start
// 計測画面用ガイド選択状態
#define MEASURE_GUIDE_NON		(0x07)	// 選択なし
#define MEASURE_GUIDE_ITEM		(0x06)	// ITEM選択
#define MEASURE_GUIDE_PHASE		(0x05)	// PHASE選択
#define MEASURE_GUIDE_VALUE		(0x03)	// VALUE選択
//@ [D001] 2016-06-08 追加(香川)end

//表示アイテムリスト (ITEMセレクト)
enum {						//表示アイテム
	ITEM_I = 0,				//  電流
	ITEM_V,					//  電圧
	ITEM_P,					//  電力
	ITEM_Q,					//  無効電力
	ITEM_I_EP,				//  電力量(消費)
	ITEM_EPREG,				//  電力量(回生)
	ITEM_EQ,				//  無効電力量
	ITEM_PF,				//  力率
	ITEM_HZ,				//  周波数
	ITEM_HI_A,				//  高調波電流（実効値）（最大値）（デマンド値）
	ITEM_HI_PCT,			//  高調波電流（含有率）
	ITEM_IG,				//  漏洩電流
//@ [D025] 2016-06-09 変更(香川)start
//@	ITEM_FREE,				//  free画面
//@	ITEM_TRIP_AL,			//  トリップ/アラーム画面
	ITEM_FREE_1,			//  free1画面
	ITEM_FREE_2,			//  free2画面
	ITEM_FREE_3,			//  free3画面
	ITEM_FREE_4,			//  free4画面
	ITEM_TRIP,				//  トリップ画面
	ITEM_ALARM,				//  アラーム画面
//@ [D025] 2016-06-09 変更(香川)end
	ITEM_SEQ,				//  検相画面
	ITEM_MAX				//  最大値
};

//表示アイテムリスト (電流)
enum {						//電流表示アイテム
	A_1_CUR = 0,			//1相電流現在値
	A_2_CUR,				//2相電流現在値
	A_3_CUR,				//3相電流現在値
	A_N_CUR,				//N相電流現在値
	A_1_DMD,				//1相電流デマンド値
	A_2_DMD,				//2相電流デマンド値
	A_3_DMD,				//3相電流デマンド値
	A_N_DMD,				//N相電流デマンド値
	A_ALL_CUR,				//各相電流現在値
	A_ALL_DMD,				//各相電流デマンド値
	A_DMD_MAX,				//全相電流デマンド最大値
//@ [D038] 2016-07-15 追加(三並)start
	A_MAX_DMD_CUR			//最大相電流デマンド現在値
//@ [D038] 2016-07-15 追加(三並)end
};
//@ [D009] 2016-07-15 追加(三並)start
//※並び変更により追加
//PHASE表示リスト（電流、高調波電流、高調波含有率）
enum {						//電流PHASE表示アイテム
	PHASE_ALL = 0,			//各相
	PHASE_1,				//1相
	PHASE_2,				//2相
	PHASE_3,				//3相
	PHASE_N					//N相
};
//@ [D009] 2016-07-15 追加(三並)end
//表示アイテムリスト (電圧)
enum {						//電圧表示アイテム
	V_1_2_CUR = 0,			//1-2相間電圧現在値
	V_2_3_CUR,				//2-3相間電圧現在値
	V_3_1_CUR,				//3-1相間電圧現在値
//@[-11] 2014-10-25 追加(三並) start
	V_1_N_CUR,				//1-N相間電圧現在値
	V_2_N_CUR,				//2-N相間電圧現在値
	V_3_N_CUR,				//3-N相間電圧現在値
//@[-11] 2014-10-25 追加(三並) end
	V_ALL_CUR_123,			//各相間電圧現在値1-2～3-1
//@[-11] 2014-10-25 追加(三並) start
	V_ALL_CUR_N,			//各相間電圧現在値1-N～3-N
//@[-11] 2014-10-25 追加(三並) end
	V_AVG_CUR,				//平均電圧現在値
	V_ALL_MAX,				//全相間電圧最大値
};
//@ [D009] 2016-07-15 追加(三並)start
//※並び変更により追加
//ｿｰｽ上の直値の並びは1-2相(0)、2-3相(1)、3-1相(2)、1-N(3)、2-N(4)、3-N(5)、AVE(6)、ALL(7)、ALL(N)8
//PHASE表示リスト（電圧）
enum {						//電圧PHASE表示アイテム
	PHASE_V_ALL = 0,		//各相間
	PHASE_V_12,				//1-2相間
	PHASE_V_23,				//2-3相間
	PHASE_V_31,				//3-1相間
	PHASE_V_AVE				//AVE
};
//PHASE表示リスト（電圧(N相あり)）
enum {						//電圧PHASE表示アイテム
	PHASE_V_ALLN = PHASE_V_AVE,		//各相間(N)
	PHASE_V_1N,						//1-N相間
	PHASE_V_2N,						//2-N相間
	PHASE_V_3N,						//3-N相間
	PHASE_VN_AVE					//AVE
};
//@ [D009] 2016-07-15 追加(三並)end
//PHASE表示文字列リスト最大数
#define PHASE_CHR_LISTMAX	(13)		// PHASE表示文字列リスト最大数

//@[B021] 2015-03-11 追加(三並) start
#define PHASE_FPOS_ERR	(0xFF)		// PHASEリストフォーカスエラー
//@[B021] 2015-03-11 追加(三並) end

//表示アイテムリスト (電力、電力量 共通)
enum {						//表示アイテム
	W_CURRENT = 0,			//現在値
	W_DEMAND,				//デマンド値
	W_DMD_MAX				//デマンド最大値
};

//表示アイテムリスト (力率)
enum {						//表示アイテム
	PF_CURRENT = 0,			//現在値
	PF_MAX					//最大値
};

//表示アイテムリスト (周波数)
//１項目 0固定

//表示アイテムリスト (高調波　現在値)
enum {						//表示アイテム
	HI_A_1_CUR_TOTAL = 0,	//1相総合高調波現在値
	HI_A_1_CUR_1ST,			//1相基本高調波現在値
	HI_A_1_CUR_3RD,			//1相3次高調波現在値
	HI_A_1_CUR_5TH,			//1相5次高調波現在値
	HI_A_1_CUR_7TH,			//1相7次高調波現在値
	HI_A_1_CUR_9TH,			//1相9次高調波現在値
	HI_A_1_CUR_11TH,		//1相11次高調波現在値
	HI_A_1_CUR_13TH,		//1相13次高調波現在値
	HI_A_1_CUR_15TH,		//1相15次高調波現在値
	HI_A_1_CUR_17TH,		//1相17次高調波現在値
	HI_A_1_CUR_19TH,		//1相19次高調波現在値
	HI_A_2_CUR_TOTAL,		//2相総合高調波現在値
	HI_A_2_CUR_1ST,			//2相基本高調波現在値
	HI_A_2_CUR_3RD,			//2相3次高調波現在値
	HI_A_2_CUR_5TH,			//2相5次高調波現在値
	HI_A_2_CUR_7TH,			//2相7次高調波現在値
	HI_A_2_CUR_9TH,			//2相9次高調波現在値
	HI_A_2_CUR_11TH,		//2相11次高調波現在値
	HI_A_2_CUR_13TH,		//2相13次高調波現在値
	HI_A_2_CUR_15TH,		//2相15次高調波現在値
	HI_A_2_CUR_17TH,		//2相17次高調波現在値
	HI_A_2_CUR_19TH,		//2相19次高調波現在値
	HI_A_3_CUR_TOTAL,		//3相総合高調波現在値
	HI_A_3_CUR_1ST,			//3相基本高調波現在値
	HI_A_3_CUR_3RD,			//3相3次高調波現在値
	HI_A_3_CUR_5TH,			//3相5次高調波現在値
	HI_A_3_CUR_7TH,			//3相7次高調波現在値
	HI_A_3_CUR_9TH,			//3相9次高調波現在値
	HI_A_3_CUR_11TH,		//3相11次高調波現在値
	HI_A_3_CUR_13TH,		//3相13次高調波現在値
	HI_A_3_CUR_15TH,		//3相15次高調波現在値
	HI_A_3_CUR_17TH,		//3相17次高調波現在値
	HI_A_3_CUR_19TH,		//3相19次高調波現在値
	HI_A_N_CUR_TOTAL,		//N相総合高調波現在値
	HI_A_N_CUR_1ST,			//N相基本高調波現在値
	HI_A_N_CUR_3RD,			//N相3次高調波現在値
	HI_A_N_CUR_5TH,			//N相5次高調波現在値
	HI_A_N_CUR_7TH,			//N相7次高調波現在値
	HI_A_N_CUR_9TH,			//N相9次高調波現在値
	HI_A_N_CUR_11TH,		//N相11次高調波現在値
	HI_A_N_CUR_13TH,		//N相13次高調波現在値
	HI_A_N_CUR_15TH,		//N相15次高調波現在値
	HI_A_N_CUR_17TH,		//N相17次高調波現在値
	HI_A_N_CUR_19TH,		//N相19次高調波現在値
	HI_A_ALL_CUR_TOTAL,		//各相総合高調波現在値
	HI_A_ALL_CUR_1ST,		//各相基本高調波現在値
	HI_A_ALL_CUR_3RD,		//各相3次高調波現在値
	HI_A_ALL_CUR_5TH,		//各相5次高調波現在値
	HI_A_ALL_CUR_7TH,		//各相7次高調波現在値
	HI_A_ALL_CUR_9TH,		//各相9次高調波現在値
	HI_A_ALL_CUR_11TH,		//各相11次高調波現在値
	HI_A_ALL_CUR_13TH,		//各相13次高調波現在値
	HI_A_ALL_CUR_15TH,		//各相15次高調波現在値
	HI_A_ALL_CUR_17TH,		//各相17次高調波現在値
	HI_A_ALL_CUR_19TH		//各相19次高調波現在値
};

//表示アイテムリスト (高調波　最大値)
enum {						//表示アイテム
	HI_A_MAX_1ST = 0,	//総合基本高調波最大値
	HI_A_MAX_3RD,		//総合3次高調波最大値
	HI_A_MAX_5TH,		//総合5次高調波最大値
	HI_A_MAX_7TH,		//総合7次高調波最大値
	HI_A_MAX_9TH,		//総合9次高調波最大値
	HI_A_MAX_11TH,		//総合11次高調波最大値
	HI_A_MAX_13TH,		//総合13次高調波最大値
	HI_A_MAX_15TH,		//総合15次高調波最大値
	HI_A_MAX_17TH,		//総合17次高調波最大値
	HI_A_MAX_19TH		//総合19次高調波最大値
};

//表示アイテムリスト (高調波)
enum {						//表示アイテム
	HI_A_1_DMD = 0,			//1相高調波(総合)デマンド値
	HI_A_2_DMD,				//2相高調波(総合)デマンド値
	HI_A_3_DMD,				//3相高調波(総合)デマンド値
	HI_A_N_DMD,				//N相高調波(総合)デマンド値
	HI_A_ALL_DMD,			//各相高調波(総合)デマンド値
	HI_A_DMD_MAX,			//全相高調波(総合)デマンド最大値
};

//表示アイテムリスト (高調波含有率　現在値)
enum {						//表示アイテム
	HI_PCT_1_CUR_TOTAL = 0,	//1相総合高調波含有率現在値
	HI_PCT_1_CUR_1ST,		//1相基本高調波含有率現在値
	HI_PCT_1_CUR_3RD,		//1相3次高調波含有率現在値
	HI_PCT_1_CUR_5TH,		//1相5次高調波含有率現在値
	HI_PCT_1_CUR_7TH,		//1相7次高調波含有率現在値
	HI_PCT_1_CUR_9TH,		//1相9次高調波含有率現在値
	HI_PCT_1_CUR_11TH,		//1相11次高調波含有率現在値
	HI_PCT_1_CUR_13TH,		//1相13次高調波含有率現在値
	HI_PCT_1_CUR_15TH,		//1相15次高調波含有率現在値
	HI_PCT_1_CUR_17TH,		//1相17次高調波含有率現在値
	HI_PCT_1_CUR_19TH,		//1相19次高調波含有率現在値
	HI_PCT_2_CUR_TOTAL,		//2相総合高調波含有率現在値
	HI_PCT_2_CUR_1ST,		//2相基本高調波含有率現在値
	HI_PCT_2_CUR_3RD,		//2相3次高調波含有率現在値
	HI_PCT_2_CUR_5TH,		//2相5次高調波含有率現在値
	HI_PCT_2_CUR_7TH,		//2相7次高調波含有率現在値
	HI_PCT_2_CUR_9TH,		//2相9次高調波含有率現在値
	HI_PCT_2_CUR_11TH,		//2相11次高調波含有率現在値
	HI_PCT_2_CUR_13TH,		//2相13次高調波含有率現在値
	HI_PCT_2_CUR_15TH,		//2相15次高調波含有率現在値
	HI_PCT_2_CUR_17TH,		//2相17次高調波含有率現在値
	HI_PCT_2_CUR_19TH,		//2相19次高調波含有率現在値
	HI_PCT_3_CUR_TOTAL,		//3相総合高調波含有率現在値
	HI_PCT_3_CUR_1ST,		//3相基本高調波含有率現在値
	HI_PCT_3_CUR_3RD,		//3相3次高調波含有率現在値
	HI_PCT_3_CUR_5TH,		//3相5次高調波含有率現在値
	HI_PCT_3_CUR_7TH,		//3相7次高調波含有率現在値
	HI_PCT_3_CUR_9TH,		//3相9次高調波含有率現在値
	HI_PCT_3_CUR_11TH,		//3相11次高調波含有率現在値
	HI_PCT_3_CUR_13TH,		//3相13次高調波含有率現在値
	HI_PCT_3_CUR_15TH,		//3相15次高調波含有率現在値
	HI_PCT_3_CUR_17TH,		//3相17次高調波含有率現在値
	HI_PCT_3_CUR_19TH,		//3相19次高調波含有率現在値
	HI_PCT_N_CUR_TOTAL,		//N相総合高調波含有率現在値
	HI_PCT_N_CUR_1ST,		//N相基本高調波含有率現在値
	HI_PCT_N_CUR_3RD,		//N相3次高調波含有率現在値
	HI_PCT_N_CUR_5TH,		//N相5次高調波含有率現在値
	HI_PCT_N_CUR_7TH,		//N相7次高調波含有率現在値
	HI_PCT_N_CUR_9TH,		//N相9次高調波含有率現在値
	HI_PCT_N_CUR_11TH,		//N相11次高調波含有率現在値
	HI_PCT_N_CUR_13TH,		//N相13次高調波含有率現在値
	HI_PCT_N_CUR_15TH,		//N相15次高調波含有率現在値
	HI_PCT_N_CUR_17TH,		//N相17次高調波含有率現在値
	HI_PCT_N_CUR_19TH,		//N相19次高調波含有率現在値
	HI_PCT_ALL_CUR_TOTAL,	//各相総合高調波含有率現在値
	HI_PCT_ALL_CUR_1ST,		//各相基本高調波含有率現在値
	HI_PCT_ALL_CUR_3RD,		//各相3次高調波含有率現在値
	HI_PCT_ALL_CUR_5TH,		//各相5次高調波含有率現在値
	HI_PCT_ALL_CUR_7TH,		//各相7次高調波含有率現在値
	HI_PCT_ALL_CUR_9TH,		//各相9次高調波含有率現在値
	HI_PCT_ALL_CUR_11TH,	//各相11次高調波含有率現在値
	HI_PCT_ALL_CUR_13TH,	//各相13次高調波含有率現在値
	HI_PCT_ALL_CUR_15TH,	//各相15次高調波含有率現在値
	HI_PCT_ALL_CUR_17TH,	//各相17次高調波含有率現在値
	HI_PCT_ALL_CUR_19TH		//各相19次高調波含有率現在値
};

//表示アイテムリスト (漏電)
enum {						//表示アイテム
	IO_CURRENT = 0,			//漏電フィルターON現在値
	IO_DEMAND,				//漏電フィルターONデマンド値
	IO_DMD_MAX,				//漏電フィルターONデマンド最大値
	IO_CURRENT_F_OFF,		//漏電フィルターOFF現在値
	IO_DEMAND_F_OFF,		//漏電フィルターOFFデマンド値
	IO_DMD_MAX_F_OFF,		//漏電フィルターOFFデマンド最大値
	IO_MAX					//漏電計測表示最大値
};

//value表示文字列リスト
enum {
	VALUE_CHR_CURRENT = 0,	//現在値
	VALUE_CHR_DEMAND,		//デマンド値
	VALUE_CHR_D_MAX,		//デマンド最大値
	VALUE_CHR_MAX,			//最大値
	VALUE_CHR_TOTAL_CU,		//総合現在値
	VALUE_CHR_1ST_CU,		//基本波現在値
	VALUE_CHR_3RD_CU,		//3次現在値
	VALUE_CHR_5TH_CU,		//5次現在値
	VALUE_CHR_7TH_CU,		//7次現在値
	VALUE_CHR_9TH_CU,		//9次現在値
	VALUE_CHR_11TH_CU,		//11次現在値
	VALUE_CHR_13TH_CU,		//13次現在値
	VALUE_CHR_15TH_CU,		//15次現在値
	VALUE_CHR_17TH_CU,		//17次現在値
	VALUE_CHR_19TH_CU,		//19次現在値
	VALUE_CHR_TOTAL_MX,		//総合最大値
	VALUE_CHR_1ST_MX,		//基本波最大値
	VALUE_CHR_3RD_MX,		//3次最大値
	VALUE_CHR_5TH_MX,		//5次最大値
	VALUE_CHR_7TH_MX,		//7次最大値
	VALUE_CHR_9TH_MX,		//9次最大値
	VALUE_CHR_11TH_MX,		//11次最大値
	VALUE_CHR_13TH_MX,		//13次最大値
	VALUE_CHR_15TH_MX,		//15次最大値
	VALUE_CHR_17TH_MX,		//17次最大値
	VALUE_CHR_19TH_MX,		//19次最大値
	VALUE_CHR_CUF_IG,		//漏電現在値フィルターON
	VALUE_CHR_CU_IG,		//漏電現在値フィルターOFF
	VALUE_CHR_DMF_IG,		//漏電デマンド値フィルターON
	VALUE_CHR_DM_IG,		//漏電デマンド値フィルターOFF
	VALUE_CHR_DMXF_IG,		//漏電デマンド最大値フィルターON
	VALUE_CHR_DMX_IG,		//漏電デマンド最大値フィルターOFF
//@ [D038] 2016-07-15 追加(三並)start
	VALUE_CHR_DMXP_A,		//最大相電流デマンド現在値項目追加
//@ [D038] 2016-07-15 追加(三並)end
	VALUE_CHR_LISTMAX		//value表示文字列最大数
};

//高調波VALUEリスト
enum {
	VALUE_HI_TOTAL_CU = 0,	//総合現在値
	VALUE_HI_1ST_CU,		//基本波現在値
	VALUE_HI_3RD_CU,		//3次現在値
	VALUE_HI_5TH_CU,		//5次現在値
	VALUE_HI_7TH_CU,		//7次現在値
	VALUE_HI_9TH_CU,		//9次現在値
	VALUE_HI_11TH_CU,		//11次現在値
	VALUE_HI_13TH_CU,		//13次現在値
	VALUE_HI_15TH_CU,		//15次現在値
	VALUE_HI_17TH_CU,		//17次現在値
	VALUE_HI_19TH_CU,		//19次現在値
	VALUE_HI_DEMAND,		//デマンド値
	VALUE_HI_D_MAX,			//デマンド最大値
	VALUE_HI_1ST_MX,		//基本波最大値
	VALUE_HI_3RD_MX,		//3次最大値
	VALUE_HI_5TH_MX,		//5次最大値
	VALUE_HI_7TH_MX,		//7次最大値
	VALUE_HI_9TH_MX,		//9次最大値
	VALUE_HI_11TH_MX,		//11次最大値
	VALUE_HI_13TH_MX,		//13次最大値
	VALUE_HI_15TH_MX,		//15次最大値
	VALUE_HI_17TH_MX,		//17次最大値
	VALUE_HI_19TH_MX,		//19次最大値
	VALUE_HI_MAX			//高調波VALUEリスト最大数
};
//漏洩電流VALUEリスト
enum {
	VALUE_IG_CU_F_ON = 0,	//漏電現在値フィルターON
	VALUE_IG_CU_F_OFF,		//漏電現在値フィルターOFF
	VALUE_IG_DM_F_ON,		//漏電デマンド値フィルターON
	VALUE_IG_DM_F_OFF,		//漏電デマンド値フィルターOFF
	VALUE_IG_DMX_F_ON,		//漏電デマンド最大値フィルターON
	VALUE_IG_DMX_F_OFF		//漏電デマンド最大値フィルターOFF
};

//@ [D009] 2016-06-20 追加(香川) start
// 計測項目高調波電流種別
enum {
	HI_A_TYPE_CUR = 0,		//高調波電流(実効値)
	HI_A_TYPE_MAX,			//高調波電流（最大値）
	HI_A_TYPE_DMD			//高調波電流（デマンド値）
};
//@ [D009] 2016-06-20 追加(香川) end

#define MAX_FREE_PAGE	(4)		// FREE画面の最大ページ数

// 事故警報画面ガイド文字列
#define METER_STR_TRIPAL			" TRIP/AL  "
// 事故情報画面表示文字列
#define METER_STR_TRIP_UPDOWN_H		"TRIP  @,"
#define METER_STR_TRIP_UPDOWN_V		"TRIP  <>"
#define METER_STR_TRIP				"TRIP"
// 警報情報画面表示文字列
//@[C104]2015-07-13 変更(吉井) start
//@#define METER_STR_ALM_UPDOWN_H		"ALARM  @,"
//@#define METER_STR_ALM_UPDOWN_V		"ALARM  <>"
#define METER_STR_ALM_UPDOWN_H		"ALARM @,"
#define METER_STR_ALM_UPDOWN_V		"ALARM <>"
//@[C104]2015-07-13 変更(吉井) end
#define METER_STR_ALM				"ALARM"

//@ [D035] 2016-07-15 追加(香川)start
#define METER_STR_HI_PCT_TOTAL		" THD      "
//@ [D035] 2016-07-15 追加(香川)end

typedef	struct	_MDUMAX_HI_DATA 	//n次高調波電流最大値参照先テーブル構造体
{
	ushort*		pData;				// データ
	TIME_DATA*	pTime;				// 発生時刻
}MDUMAX_HI_DATA;

//@ [D009] 2016-06-14 追加(三並) start
//PHASE有効リスト
enum {
	PHASE_A = 0,					//電流
	PHASE_V,						//電圧
	PHASE_HI,						//高調波電流
	PHASE_MAX						//PHASE有効リスト最大数
};
//@ [D009] 2016-06-14 追加(三並) end
//@ [D037] 2016-07-20 追加(三並)start
//表示チェック関数の戻り
enum {
	DISP_OK = 0,					//通常表示
	DISP_NG,						//非表示
	DISP_BAR						//「---」表示
};
//@ [D037] 2016-07-20 追加(三並) end

/********************************************************************/
/*      			外部関数宣言部                                  */
/********************************************************************/
																		// 文字列セット								<Z.100>
extern	void	str_set(uchar page, uchar colblk, const uchar *str, uchar chrtype, uchar pos,uchar image);
																		// 数値セット								<Z.101>
extern	void	num_set( NUM_SETD *nsdp );
																		// 年月日表示								<Z.102>
extern	void	lcd_disp_Date (uchar page, uchar colblk,TIME_DATA val, uchar chrtype, uchar pos, uchar imag);
																		// 時刻表示									<Z.103>
extern	void	lcd_disp_time( uchar page, uchar colblk, TIME_DATA val, uchar chrtype, uchar pos, uchar imag );
																		//メニュー表示(プルダウン)					<LIB.LCD.1>
extern	void	lcd_disp_pdmenu(uchar page, uchar colblk, const uchar **str, uchar max_cnt, uchar fpos, const uchar *title, uchar directin, uchar opt);
																		//ガイド表示								<LIB.LCD.2>
extern	void	lcd_disp_guide(uchar guide_onoff,const uchar * str_guide_item, const uchar *str_guide_phase,const uchar *str_guide_value);
																		//ガイド表示FSEL用							<LIB.LCD.3>
extern	void	lcd_disp_set_menu_title(uchar title_onoff,const uchar * str_title1, const uchar * str_title2 ,const uchar *str_title3);
extern	void	lcd_disp_return(void);									//リターン表示								<LIB.LCD.6>
extern	void	lcd_disp_measure_set(uchar *dmt, const uchar *unit, long *measure, uchar db_pos, TIME_DATA *occur);			// 計測表示パターン1		<LIB.LCD.7>
																		// 計測表示パターン2						<LIB.LCD.8>
extern	void	lcd_disp_measure_all_set(uchar *dmt, const uchar *unit,uchar phase, long **measure, uchar *db_pos, uchar max_cnt);
																		// 計測表示パターン3						<LIB.LCD.9>
extern	void	lcd_disp_measure_free_set(uchar item,uchar phase,uchar value,uchar dmt, const uchar *unit, long *measure, uchar db_pos,TIME_DATA *occur,uchar setpos);	
extern	uchar	check_master_format_pnl(void);							// フォーマット判定処理(パネルカット)<COM.PNL.4>

#ifndef __METERDSP_SUB__
extern	void	cntrl_blink(uchar is_signal);							// 点滅表示制御								<A.4>
extern	const	uchar *get_dspData_DM(void);							// 表示文字取得（デマンド時限）				<A.6>
extern	const	uchar *get_dspData_DM_free(void);						// 表示文字取得（デマンド時限）FREE画面用	<A.6.1>※外部提供
extern	uchar	set_itemtbl(void);										// ITEM変更用リスト設定関数					<A.33>
extern	uchar	set_itemtbl(void);										// ITEM変更用リスト設定関数					<A.33>
extern	uchar	set_phasetbl(uchar item);								// PHASE変更用リスト設定関数				<A.34>
extern	uchar	set_valuetbl(uchar item);								// VALUE変更用リスト設定関数				<A.35>
extern	void	set_lcd_Hi_from_value( uchar pos);						// 高調波計測画面設定関数					<A.36>
extern	void	set_lcd_Ig_from_value( uchar pos);						// 漏洩電流計測画面設定関数					<A.37>
extern	void	chk_item_disp(void);									// 計測画面表示切替関数						<A.38>
//@ [A114] 2015-01-22 追加(三並) start
extern	void	set_lcdsts_teiden(void);								// 計測画面番号補正処理						<A.39>
//@ [A114] 2015-01-22 追加(三並) end
//@ [D001] 2016-06-08 追加(香川)start
extern	void	set_measure_guide_status(void);							// 計測画面用ガイド選択状態更新関数			<A.44>
//@ [D001] 2016-06-08 追加(香川)end
//@ [D002][D009] 2016-06-08 追加(香川)start
extern	void	init_meterdsp(uchar powerupflg);						// 計測画面初期化関数						<A.45>※外部提供
//@ [D002][D009] 2016-06-08 追加(香川)end
//@ [D009] 2016-06-15 追加(香川)start
extern	void	init_meter_disp_buff(void);								// 計測項目表示内容初期化関数				<A.46>※外部提供
extern	void	set_meter_disp_num(void);								// 計測項目表示内容設定関数					<A.47>
extern	void	get_meter_disp_num(uchar meter_num);					// 計測項目表示内容取得関数					<A.48>
//@ [D009] 2016-06-15 追加(香川)end
//@ [D002] 2016-06-21 追加(香川)start
extern	void	init_dispsts_meter_lcd(void);							// LCD表示状態初期化関数					<A.49>※外部提供
//@ [D002] 2016-06-21 追加(香川)end
//@ [D026] 2016-07-05 追加(香川)start
extern	ushort	chk_item_disp_onoff(uchar itemnum);						// FREES登録有無チェック関数				<A.50>
//@ [D026] 2016-07-05 追加(香川)end
//@ [D037] 2016-07-15 追加(香川)start
extern	uchar	chk_seq_disp_onoff(void);								// 検相表示有無チェック関数					<A.51>
//@ [D037] 2016-07-15 追加(香川)end
//@ [D039] 2016-07-15 追加(香川)start
extern	uchar	chk_REGWh_disp_onoff(void);								// 電力量(回生)表示有無チェック関数			<A.52>※外部提供
//@ [D039] 2016-07-15 追加(香川)end
//@ [D037] 2016-08-18 追加(三並)start
extern	void	meter_disp_init_flg_clr(void);							// 計測画面初期化フラグクリア処理			<A.54>※外部提供
//@ [D037] 2016-08-18 追加(三並)end
#endif	/*__METERDSP_SUB__*/

#ifndef __METERDSP_LCD__
extern	void	set_lcd_I_EP(void);										// LCD画面表示（電力量／複合）				<1.1.4.14>
extern	void	set_lcd_I(void);										// LCD画面表示（電流）						<1.1.4.15>
extern	void	set_lcd_IG(void);										// LCD画面表示（漏洩電流）					<1.1.4.16>
extern	void	set_lcd_V(void);										// LCD画面表示（電圧）						<1.1.4.17>
extern	void	set_lcd_P(void);										// LCD画面表示（電力）						<1.1.4.18>
extern	void	set_lcd_Q(void);										// LCD画面表示（無効電力）					<1.1.4.19>
extern	void	set_lcd_PF(void);										// LCD画面表示（力率）						<1.1.4.20>
extern	void	set_lcd_HZ(void);										// LCD画面表示（周波数）					<1.1.4.21>
extern	void	set_lcd_HI_1(void);										// LCD画面表示（高調波電流：実効値）		<1.1.4.22>
extern	void	set_lcd_HI_2(void);										// LCD画面表示（高調波電流：含有率）		<1.1.4.23>
extern	void	set_lcd_HI_MAX(void);									// LCD画面表示（高調波電流：最大値）		<1.1.4.24>
extern	void	set_lcd_HI_DEMD(void);									// LCD画面表示（高調波電流：デマンド値）	<1.1.4.25>
extern	void	set_lcd_EQ(void);										// LCD画面表示（無効電力量）				<1.1.4.26>
extern	void	set_lcd_REG_Wh(void);									// LCD画面表示（電力量(回生)）				<1.1.4.27>
extern	void	set_lcd_item_sel(void);									// LCD画面表示（ITEMセレクト）				<1.1.4.28>
extern	void	set_lcd_phase_sel(void);								// LCD画面表示（PHASEセレクト）				<1.1.4.29>
extern	void	set_lcd_value_sel(void);								// LCD画面表示（VALUEセレクト）				<1.1.4.30>
extern	void	set_lcd_seq_disp(void);									// LCD画面表示（検相表示）					<1.1.4.31>
extern	void	set_lcd_free_disp(void);								// LCD画面表示（FREE画面）					<1.1.4.32>
#endif	/*__METERDSP_LCD__*/

#ifndef __METERDSP_TRPAL__
extern	uchar	dsp_proc_trip_inf(void);								// 事故発生イベント表示処理					<1.1.1>
extern	uchar	dsp_proc_alarm_inf(void);								// 警報発生イベント表示処理					<1.1.2>
extern	void	dsp_proc_trip_al(void);									// 事故／警報情報表示処理					<1.1.5>
extern	void	ini_meter_dsp(void);									// 計測値表示イニシャル						<1.2>
extern	void	set_lcd_trip_inf(void);									// LCD画面表示（事故情報発生）				<A.1>
//@[-10] 2014-10-10 追加(三並) start
extern	void	set_lcd_alarm(void);									// LCD画面表示（警報情報発生）				<A.2.1>
//@[-10] 2014-10-10 追加(三並) end
#endif	/*__METERDSP_TRPAL__*/

/********************************************************************/
/*					プログラム間共通データ							*/
/********************************************************************/
/********************************************************************/
/*					モジュール間共通データ							*/
/********************************************************************/
#ifdef __METERDSP_MAIN__
#define GLOBALMETERDSP	__no_init
#else
#define GLOBALMETERDSP	extern
#endif	/* #ifdef __SETDSP_MAIN__ */

GLOBALMETERDSP	uchar	backup_meter_num;							// 計測値種別番号（表示画面番号）
GLOBALMETERDSP	uchar	backup_disp_num;							// 画面番号
GLOBALMETERDSP	uchar	com_menu_tbl[VALUE_HI_MAX];				    // メニュー表示用アイテムNo.格納
GLOBALMETERDSP	const	uchar*	com_view_tbl[VALUE_HI_MAX];	    	// メニュー表示用文字列格納
GLOBALMETERDSP	uchar	com_menu_tblcnt;							// メニュー表示用アイテム数
GLOBALMETERDSP	uchar	com_menu_fpos;								// メニュー表示用フォーカス位置
GLOBALMETERDSP	uchar	com_menu_viewpos;							// メニュー表示用表示開始位置(リスト個数が最大表示より多い時使用) 
//@ [D001] 2016-06-08 追加(香川)start
GLOBALMETERDSP	uchar	measure_guide_status;						// 計測画面用ガイド選択状態
//@ [D001] 2016-06-08 追加(香川)end
//@ [D009] 2016-06-14 追加(香川) start
GLOBALMETERDSP	uchar	meter_disp_buff[DISP_SET_NUM];				// 計測値種別毎画面番号
																	// ※記憶する計測画面の最大数はdispsts(表示状態)の最大数。
GLOBALMETERDSP	uchar	meter_hi_a_type;							// 高調波電流種別
GLOBALMETERDSP	uchar	meter_phase_sel[PHASE_MAX];					// PHASE記憶領域(0：電流、1：電圧、2：高調波、3：含有率)
//@ [D009] 2016-06-14 追加(香川) end
//@ [D037] 2016-08-18 追加(三並)start
GLOBALMETERDSP	uchar	meter_disp_init_flg;						// 計測画面初期化フラグ(1：初期化済、0：未初期化)
//@ [D037] 2016-08-18 追加(三並)end
/********************************************************************/
/*					テーブル宣言部									*/
/********************************************************************/
#ifdef __METERDSP_MAIN__
//ITEM 表示文字列 
const uchar *strtbl_item[ITEM_MAX] = {
//@ [D041] 2016-08-05 変更(三並) start
//@	" A        ",
	" I        ",
//@ [D041] 2016-08-05 変更(三並) end
	" V        ",
//@ [D041] 2016-08-05 変更(三並) start
//@	" W        ",
//@	" var      ",
//@	" Wh       ",
//@	" REG_Wh   ",
//@	" varh     ",
	" P        ",
	" Q        ",
	" EP       ",
	" EPr      ",
	" EQ       ",
//@ [D041] 2016-08-05 変更(三並) end
	" PF       ",
	" Hz       ",
	" HI(A)    ",
	" HI(%)    ",
//@ [D008] 2016-06-13 変更(正岡)start
//@	" Io       ",
	" Ig       ",
//@ [D008] 2016-06-13 変更(正岡)end
//@ [D025] 2016-06-09 変更(香川)start
//@	" FREE     ",
//@	" TRIP/AL  ",
	" FREE1/4  ",
	" FREE2/4  ",
	" FREE3/4  ",
	" FREE4/4  ",
	" TRIP     ",
	" ALARM    ",
//@ [D025] 2016-06-09 変更(香川)end
	" SEQ_CHK  "
};

//PHASE 表示文字列 
const uchar *strtbl_phase[PHASE_CHR_LISTMAX] = {
	" 1        ",
	" 2        ",
	" 3        ",
	" N        ",
	" ALL      ",
	" 1-2      ",
	" 2-3      ",
	" 3-1      ",
//@[-11] 2014-10-25 追加(三並) start
	" 1-N      ",
	" 2-N      ",
	" 3-N      ",
//@[-11] 2014-10-25 追加(三並) end
	" AVE      ",
//@	" -        "
	" ALL(N)   "
};

//VALUE 表示文字列 
const uchar *strtbl_value[VALUE_CHR_LISTMAX] = {
	" CURRENT  ",
	" DEMAND   ",
	" D_MAX    ",
	" MAX      ",
//@ [D035] 2016-07-15 変更(香川)start
//@	" @        ",
	" Total    ",
//@ [D035] 2016-07-15 変更(香川)end
	" 1st      ",
	" 3rd      ",
	" 5th      ",
	" 7th      ",
	" 9th      ",
	" 11th     ",
	" 13th     ",
	" 15th     ",
	" 17th     ",
	" 19th     ",
	" M@       ",
	" M1st     ",
	" M3rd     ",
	" M5th     ",
	" M7th     ",
	" M9th     ",
	" M11th    ",
	" M13th    ",
	" M15th    ",
	" M17th    ",
	" M19th    ",
	" CUR/F    ",
	" CUR/     ",
	" DM/F     ",
	" DM/      ",
	" D_MAX/F  ",
	" D_MAX/   "
//@ [D038] 2016-07-15 追加(三並)start
	," D_MAX_P  "
//@ [D038] 2016-07-15 追加(三並)end
	
};
//ISEL設定値確認用テーブル
//@ [D025] 2016-06-09 変更(香川)start
//@const ushort isel_chk_tbl[15]={
const ushort isel_chk_tbl[ITEM_MAX]={
//@ [D025] 2016-06-09 変更(香川)end
	SET_ISEL_I_STS,			// 電流表示有無
	SET_ISEL_V_STS,			// 電圧表示有無
	SET_ISEL_P_STS,			// 電力表示有無
	SET_ISEL_Q_STS,			// 無効電力表示有無
	SET_ISEL_EP_STS,		// 電力量表示有無
	SET_ISEL_EPREG_STS,		// 電力量(回生)表示有無
	SET_ISEL_EQ_STS,		// 無効電力量表示有無
	SET_ISEL_PF_STS,		// 力率表示有無
	SET_ISEL_HZ_STS,		// 周波数表示有無
	SET_ISEL_HI_STS,		// 高調波表示有無
	SET_ISEL_HP_STS,		// 高調波含有率表示有無
	SET_ISEL_IG_STS,		// 漏洩電流表示有無
	SET_ISEL_FREE_STS,		// FREE画面表示有無
//@ [D025] 2016-06-09 追加(香川)start
	SET_ISEL_FREE_STS,		// FREE画面表示有無
	SET_ISEL_FREE_STS,		// FREE画面表示有無
	SET_ISEL_FREE_STS,		// FREE画面表示有無
//@ [D025] 2016-06-09 追加(香川)end
	SET_ISEL_TPAL_STS,		// トリップアラーム表示有無
//@ [D025] 2016-06-09 追加(香川)start
	SET_ISEL_TPAL_STS,		// トリップアラーム表示有無
//@ [D025] 2016-06-09 追加(香川)end
	SET_ISEL_SEQ_STS		// 検相画面表示有無
};
//@[B021] 2015-03-11 追加(三並) start
//漏洩電流VALUEリスト変換テーブル
const uchar change_ig_v[IO_MAX] = {
	VALUE_IG_CU_F_ON,		//漏電現在値フィルターON
	VALUE_IG_DM_F_ON,		//漏電デマンド値フィルターON
	VALUE_IG_DMX_F_ON,		//漏電デマンド最大値フィルターON
	VALUE_IG_CU_F_OFF,		//漏電現在値フィルターOFF
	VALUE_IG_DM_F_OFF,		//漏電デマンド値フィルターOFF
	VALUE_IG_DMX_F_OFF		//漏電デマンド最大値フィルターOFF
};
//@[B021] 2015-03-11 追加(三並) end

#else
extern	const	uchar	*strtbl_item[ITEM_MAX];				//ITEM 表示文字列 
extern	const	uchar	*strtbl_phase[PHASE_CHR_LISTMAX];	//PHASE 表示文字列 
extern	const	uchar	*strtbl_value[VALUE_CHR_LISTMAX];	//VALUE 表示文字列 
extern	const	ushort	isel_chk_tbl[ITEM_MAX];				//ISEL設定値確認用テーブル
//@[B021] 2015-03-11 追加(三並) start
extern	const	uchar	change_ig_v[IO_MAX];				//漏洩電流VALUEリスト変換テーブル
//@[B021] 2015-03-11 追加(三並) end
#endif

#endif	/*_METER_DSP_H_*/

