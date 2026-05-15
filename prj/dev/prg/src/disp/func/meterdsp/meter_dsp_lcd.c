/****************************************************************/
/*																*/
/*	機種名		：電子式遮断器用MDU「計測表示ユニット」部		*/
/*				：												*/
/*	ファイル名	：meter_dsp_lcd.c								*/
/*	処理名		：計測表示プログラム(計測表示部)				*/
/*																*/
/*	作成日		：2015-02-09 三並								*/
/*																*/
/*	改定[-]		：2015-02-09 三並		 						*/
/*	改定[A]		：2015-02-09 壬生、香川、三並					*/
/*	改定[B]		：2015-02-19 三並								*/
/*	改定[D]		：2016-06-10 香川								*/
/*	改定[J]		：2018-04-16 三並								*/
/*																*/
/****************************************************************/
/********************************************************************/
/*	＜改定履歴＞													*/
/*	[-]：シス仕(LND-B1016、LND-B1016-A)対応							*/
/*	[-10] 流用元からの変更(表示機能)								*/
/*	[-11] シス仕改定A対応											*/
/*		(表示機能、[A3][A11][A12][A13][A14][A15][A17][A19][A20][A24])*/
/*																	*/
/*	<組合わせ試験不具合による改定>									*/
/*	[A]：シス仕(LND-B1016-A)、外仕(LND-E1017-A)対応					*/
/*	[A109] メニュー表示文字不具合修正								*/
/*		   [障害通知書番号：NS00221]								*/
/*	[A111] 計測画面 PHASE変更不具合修正								*/
/*		   [障害通知書番号：NS00223]								*/
/*	[A113] FREE画面点滅表示不具合修正								*/
/*		   [障害通知書番号：NS00225]								*/
/*	[A114] 停電時計測表示画面記憶不具合修正							*/
/*		   [障害通知書番号：NS00226]								*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[B]：シス仕(LND-B1016-B)対応									*/
/*	[B021] ：表示サイクリック(スクロール)対応						*/
/*	[B026] ：デマンド時限設定表示個所の変更							*/
/*	[B030] ：電力、無効電力の上下限値の変更							*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[D]：シス仕(LND-B1016-D)対応									*/
/*	[D001] ：計測画面でITEM、PHASE、VALUEを押下した際の				*/
/*			 画面遷移を変更											*/
/*	[D017] ：ﾒﾆｭｰ等のﾘｽﾄ表示の際に、1 頁で表示できる項目数を変更	*/
/*	[D035] ：高調波の総合Σを										*/
/*			 高調波電流値はTotal、含有率はTHDに変更					*/
/*	[D037] ：検相表示で以下の何れかの条件が一致する場合、			*/
/*			 POSI/NEGAを「---」に変更								*/
/*				・相線式が1P2W、1P3W								*/
/*				・1-2相電圧または2-3相電圧が0V(測定下限以下)		*/
/*	[D038] ：最大相電流デマンド現在値項目追加						*/
/*	[D039] ：電力量(回生)で以下の条件が一致する場合、計測値を表示	*/
/*				・アンペアフレームが400AF以上						*/
/*				・遮断器種別がNF									*/
/*	[D040] ：Ver1の内部通信時、電力量(回生)の単位を表示するよう変更	*/
/*	[D042] ：電流、電圧の各相個別表示のとき、相(PHASE)を表記する。	*/
/*			 高調波電流、高調波含有率のとき、相(PHASE)、値(VALUE)を	*/
/*			 表記する。												*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[J]：シス仕(LND-B1016-H)対応)、外仕(LND-E1017-J)対応			*/
/*	[J20]：電圧上限値を変更(W&WSシリーズに統一)。					*/
/*	[J21]：電力・無効電力上下限値を変更(W&WSシリーズに統一)。		*/
/*																	*/
/********************************************************************/
#define		__METERDSP_LCD__

/********************************************************************/
/*                  インクルードファイル部                        	*/
/********************************************************************/
#include	"meter_dsp.h"

/********************************************************************/
/*					マクロ宣言部									*/
/********************************************************************/

/********************************************************************/
/*                  内部関数宣言部  （プロトタイプ宣言）            */
/********************************************************************/
		void	set_lcd_I_EP(void);										// LCD画面表示（電力量／複合）				<1.1.4.14>
		void	set_lcd_I(void);										// LCD画面表示（電流）						<1.1.4.15>
		void	set_lcd_IG(void);										// LCD画面表示（漏洩電流）					<1.1.4.16>
		void	set_lcd_V(void);										// LCD画面表示（電圧）						<1.1.4.17>
		void	set_lcd_P(void);										// LCD画面表示（電力）						<1.1.4.18>
		void	set_lcd_Q(void);										// LCD画面表示（無効電力）					<1.1.4.19>
		void	set_lcd_PF(void);										// LCD画面表示（力率）						<1.1.4.20>
		void	set_lcd_HZ(void);										// LCD画面表示（周波数）					<1.1.4.21>
		void	set_lcd_HI_1(void);										// LCD画面表示（高調波電流：実効値）		<1.1.4.22>
		void	set_lcd_HI_2(void);										// LCD画面表示（高調波電流：含有率）		<1.1.4.23>
		void	set_lcd_HI_MAX(void);									// LCD画面表示（高調波電流：最大値）		<1.1.4.24>
		void	set_lcd_HI_DEMD(void);									// LCD画面表示（高調波電流：デマンド値）	<1.1.4.25>
		void	set_lcd_EQ(void);										// LCD画面表示（無効電力量）				<1.1.4.26>
		void	set_lcd_REG_Wh(void);									// LCD画面表示（電力量(回生)）				<1.1.4.27>
		void	set_lcd_item_sel(void);									// LCD画面表示（ITEMセレクト）				<1.1.4.28>
		void	set_lcd_phase_sel(void);								// LCD画面表示（PHASEセレクト）				<1.1.4.29>
		void	set_lcd_value_sel(void);								// LCD画面表示（VALUEセレクト）				<1.1.4.30>
		void	set_lcd_seq_disp(void);									// LCD画面表示（検相表示）					<1.1.4.31>
		void	set_lcd_free_disp(void);								// LCD画面表示（FREE画面）					<1.1.4.32>
																		// LCD画面表示（電力、無効電力共通）		<A.3>
static	void	set_lcd_P_or_Q(llong* pdata, llong* pdmdata, MAX_DLL* pdmmax, uchar kind);
static	void	chg_dspData_I(ushort amp, long *pdspdat, uchar *pdb);	// 表示データ変換（電流）					<A.7>
static	void	chg_dspData_IG(ushort amp, long *pdspdat, uchar *pdb);	// 表示データ変換（漏洩電流）				<A.8>
static	void	chg_dspData_V(ushort vlt, long *pdspdat, uchar *pdb);	// 表示データ変換（電圧）					<A.9>
static	void	chg_dspData_P(llong wdat, long *pdspdat, uchar *pdb);	// 表示データ変換（電力）					<A.10>
static	uchar	chg_dspData_PF(short pf, long *pdspdat, uchar *pdb);	// 表示データ変換（力率）					<A.11>
static	void	chg_dspData_HI(ushort amp, long *pdspdat, uchar *pdb);	// 表示データ変換（高調波電流）				<A.12>
static	void	chg_dspData_HIpct(ushort pct, long *pdspdat, uchar *pdb); // 表示データ変換（高調波電流含有率）		<A.13>
static	uchar	chk_blink_I(long val, uchar db);						// 点滅判定（電流）							<A.14>
static	uchar	chk_blink_IG(long val, uchar db);						// 点滅判定（漏洩電流）						<A.15>
static	uchar	chk_blink_V(long val, uchar db);						// 点滅判定（電圧）							<A.16>
//@[-11]2014-11-19 変更(三並) start
static	long	get_max_V(void);										// 電圧上限値取得							<A.16.1>
//@[-11]2014-11-19 変更(三並) end
static	uchar	chk_blink_P(long val, uchar db);						// 点滅判定（電力）							<A.17>
//@[-11]2014-11-19 変更(三並) start
static	long	get_max_P(void);										// 電力/無効電力上限値取得					<A.17.1>
static	long	get_min_P(void);										// 電力/無効電力下限値取得					<A.17.2>
static	uchar	chk_blink_P_IorV(void);									// 点滅判定（電力）電流電圧判定				<A.17.3>
//@[-11]2014-11-19 変更(三並) end
static	uchar	chk_blink_HI(long val, uchar db);						// 点滅判定（高調波電流）					<A.18>
static	void	get_lcd_EP(uchar num,long *val, uchar *db,TIME_DATA **pmaxtime,uchar *is_signal);		// FREE画面表示データ取得（電力量）		<A.19>
static	void	get_lcd_I(uchar num,long *val,uchar *db,TIME_DATA **pmaxtime,uchar *is_signal);			// FREE画面表示データ取得（電流）		<A.20>
static	void	get_lcd_IG(uchar num,long *val,uchar *db,TIME_DATA **pmaxtime,uchar *is_signal);		// FREE画面表示データ取得（漏洩電流）	<A.21>
static	void	get_lcd_V(uchar num,long *val,uchar *db,TIME_DATA **pmaxtime,uchar *is_signal);			// FREE画面表示データ取得（電圧）		<A.22>
static	void	get_lcd_P(uchar num,long *val,uchar *db,TIME_DATA **pmaxtime,uchar *is_signal);			// FREE画面表示データ取得（電力）		<A.23>
static	void	get_lcd_Q(uchar num,long *val,uchar *db,TIME_DATA **pmaxtime,uchar *is_signal);			// FREE画面表示データ取得（無効電力）	<A.24>
static	void	get_lcd_PF(uchar num,long *val,uchar *db,TIME_DATA **pmaxtime,uchar *is_signal);		// FREE画面表示データ取得（力率）		<A.25>
static	void	get_lcd_HZ(uchar num,long *val,uchar *db,TIME_DATA **pmaxtime,uchar *is_signal);		// FREE画面表示データ取得（周波数		<A.26>
static	void	get_lcd_HI_1(uchar num,long *val,uchar *db,TIME_DATA **pmaxtime,uchar *is_signal);		// FREE画面表示データ取得（高調波電流：実効値）<A.27>
static	void	get_lcd_HI_2(uchar num,long *val,uchar *db,TIME_DATA **pmaxtime,uchar *is_signal);		// FREE画面表示データ取得（高調波電流：含有率）<A.28>
static	void	get_lcd_HI_MAX(uchar num,long *val,uchar *db,TIME_DATA **pmaxtime,uchar *is_signal);	// FREE画面表示データ取得（高調波電流：最大値）<A.29>
static	void	get_lcd_HI_DEMD(uchar num,long *val,uchar *db,TIME_DATA **pmaxtime,uchar *is_signal);	// FREE画面表示データ取得（高調波電流：デマンド値）<A.30>
static	void	get_lcd_EQ(uchar num,long *val,uchar *db,TIME_DATA **pmaxtime,uchar *is_signal);		// FREE画面表示データ取得（無効電力量）<A.31>
//@[-10] 2014-10-25 追加(三並) start
static	void	get_lcd_REG_Wh(uchar num,long *val,uchar *db,TIME_DATA **pmaxtime,uchar *is_signal);	// FREE画面表示データ取得（電力量(回生)）<A.32>
//@[-10] 2014-10-25 追加(三並) end
//@[B021] 2015-03-11 追加(三並) start
static	void	set_lcd_measure_guide(uchar meternum, uchar dispnum,uchar onoff);						// 計測画面メニュー表示中のガイド行設定処理 <A.33>
static	void	set_lcd_I_guide(uchar dispnum,uchar onoff);												// 計測画面メニュー表示中のガイド行設定処理(電流)<A.34>	
static	void	set_lcd_V_guide(uchar dispnum,uchar onoff);												// 計測画面メニュー表示中のガイド行設定処理(電圧)<A.35>	
static	void	set_lcd_PF_guide(uchar dispnum,uchar onoff);											// 計測画面メニュー表示中のガイド行設定処理(力率)<A.36>	
static	void	set_lcd_HI_1_guide(uchar dispnum,uchar onoff);											// 計測画面メニュー表示中のガイド行設定処理(高調波現在値)<A.37>	
static	void	set_lcd_HI_DEMD_guide(uchar dispnum,uchar onoff);										// 計測画面メニュー表示中のガイド行設定処理(高調波デマンド値)<A.38>	
static	void	set_lcd_HI_2_guide(uchar dispnum,uchar onoff);											// 計測画面メニュー表示中のガイド行設定処理(高調波含有率)<A.39>	
//@[B021] 2015-03-11 追加(三並) end

/********************************************************************/
/*					プログラム間共通データ							*/
/********************************************************************/
/********************************************************************/
/*					モジュール間共通データ							*/
/********************************************************************/
__no_init	static	long	com_value[4];								// 表示値（各計測値）
__no_init	static	uchar	com_db[4];									// 小数点位置（各計測値）
__no_init	static	long*	com_value_lcd[4];							// 表示値LCD表示用（各計測値）
__no_init	static	uchar	com_menu_fpos_work;							// メニュー表示用フォーカス位置(リスト個数が最大表示より多い時使用) 

/********************************************************************/
/*					テーブル宣言部									*/
/********************************************************************/

// ダミー参照用時刻
static	TIME_DATA	dummy_time = { 0, 0, 0, 0, 0, 0 };

// ------------------------------------------------------------------
//	CT定格電流値　数値テーブル（実数）
// ------------------------------------------------------------------

static const double ict_double_tbl[CT_SET_NUM] =
{
	//	1A単位データ
	250,			// 250A(サーマルの場合)
	32,				// 32A
	63,				// 63A
	100,			// 100A
	125,			// 125A
	160,			// 160A
	225,			// 225A
	250,			// 250A
	400,			// 400A
	600,			// 600A
	630,			// 630A
	800,			// 800A
	1000,			// 1000A
	1200,			// 1200A
	1250,			// 1250A
	1600			// 1600A
};

// ------------------------------------------------------------------
//	CT定格電流値×2　数値テーブル
// ------------------------------------------------------------------

static const long ict_mul2_tbl[CT_SET_NUM] =
{
	//	0.1A単位データ
	5000,			// 250A(サーマルの場合)
	640,			// 32A
	1260,			// 63A
	2000,			// 100A
	2500,			// 125A
	3200,			// 160A
	4500,			// 225A
	5000,			// 250A
	8000,			// 400A
	12000,			// 600A
	12600,			// 630A
	16000,			// 800A
	20000,			// 1000A
	24000,			// 1200A
	25000,			// 1250A
	32000			// 1600A
};

// ------------------------------------------------------------------
//	電力・無効電力上下限値　数値テーブル
// ------------------------------------------------------------------

//@[J21]2018-04-16 削除(三並) start
//@ 690V用のテーブルは未使用のため削除。
//@static const long w_var_max_min_tbl[CT_SET_NUM][2] =
//@{
//@	// 上限値	下限値　（0.1kW、0.1kvar単位）
//@	{  5976,	 -5976 },			// CT定格電流値　250A(サーマルの場合)
//@	{   764,	  -764 },			// 　　　　　　　32A
//@	{  1506,	 -1506 },			// 　　　　　　　63A
//@	{  2390,	 -2390 },			// 　　　　　　　100A
//@	{  2988,	 -2988 },			// 　　　　　　　125A
//@	{  3824,	 -3824 },			// 　　　　　　　160A
//@	{  5378,	 -5378 },			// 　　　　　　　225A
//@	{  5976,	 -5976 },			// 　　　　　　　250A
//@	{  9561,	 -9561 },			// 　　　　　　　400A
//@	{ 14340,	-14340 },			// 　　　　　　　600A
//@	{ 15060,	-15060 },			// 　　　　　　　630A
//@	{ 19120,	-19120 },			// 　　　　　　　800A
//@	{ 23900,	-23900 },			// 　　　　　　　1000A
//@	{ 28680,	-28680 },			// 　　　　　　　1200A
//@	{ 29880,	-29880 },			// 　　　　　　　1250A
//@	{ 38240,	-38240 }			// 　　　　　　　1600A
//@};
//@[J21]2018-04-16 削除(三並) end

//@[-11]2014-11-19 変更(三並) start
static const long w_var_max_min_tbl_v759[CT_SET_NUM][2] =
{
	// 上限値	下限値　（0.1kW、0.1kvar単位）
//@[B030]2015-02-25 変更(三並) start
//@	{  6574,	 -6574 },			// CT定格電流値　250A(サーマルの場合)         切り捨て
//@	{   840,	  -840 },			// 　　　　　　　32A      76.4 * 1.1 = 84.04  (840)
//@	{  1656,	 -1656 },			// 　　　　　　　63A     150.6 * 1.1 = 165.66 (1656)
//@	{  2629,	 -2629 },			// 　　　　　　　100A    239.0 * 1.1 = 262.9  (2629)
//@	{  3286,	 -3286 },			// 　　　　　　　125A    298.8 * 1.1 = 328.68 (3286)
//@	{  4206,	 -4206 },			// 　　　　　　　160A    382.4 * 1.1 = 420.64 (4206)
//@	{  5915,	 -5915 },			// 　　　　　　　225A    537.8 * 1.1 = 591.58 (5915)
//@	{  6573,	 -6573 },			// 　　　　　　　250A    597.6 * 1.1 = 657.36 (6573)
//@	{ 10510,	-10510 },			// 　　　　　　　400A    956.1 * 1.1 = 1051.7 (10510)
//@	{ 15770,	-15770 },			// 　　　　　　　600A   1434.0 * 1.1 = 1577.4 (15770)
//@	{ 16560,	-16560 },			// 　　　　　　　630A   1506.0 * 1.1 = 1656.6 (16560)
//@	{ 21030,	-21030 },			// 　　　　　　　800A   1912.0 * 1.1 = 2103.2 (21030)
//@	{ 26290,	-26290 },			// 　　　　　　　1000A  2390.0 * 1.1 = 2629.0 (26290)
//@	{ 31540,	-31540 },			// 　　　　　　　1200A  2868.0 * 1.1 = 3154.8 (31540)
//@	{ 32860,	-32860 },			// 　　　　　　　1250A  2988.0 * 1.1 = 3286.8 (32860)
//@	{ 42060,	-42060 }			// 　　　　　　　1600A  3824.0 * 1.1 = 4206.4 (42060)
	{  6573,	 -6573 },			// CT定格電流値　250A(サーマルの場合)								切り捨て
	{   841,	  -841 },			// 　　　　　　　  32A    32 * 2 * 690 * 1.1 * √3 /1000 = 84.136	(841)
	{  1656,	 -1656 },			// 　　　　　　　  63A    63 * 2 * 690 * 1.1 * √3 /1000 = 165.643	(1656)
	{  2629,	 -2629 },			// 　　　　　　　 100A   100 * 2 * 690 * 1.1 * √3 /1000 = 262.925	(2629)
	{  3286,	 -3286 },			// 　　　　　　　 125A   125 * 2 * 690 * 1.1 * √3 /1000 = 328.657	(3286)
	{  4206,	 -4206 },			// 　　　　　　　 160A   160 * 2 * 690 * 1.1 * √3 /1000 = 420.681	(4206)
	{  5915,	 -5915 },			// 　　　　　　　 225A   225 * 2 * 690 * 1.1 * √3 /1000 = 591.5826	(5915)
	{  6573,	 -6573 },			// 　　　　　　　 250A   250 * 2 * 690 * 1.1 * √3 /1000 = 657.3136	(6573)
//@[J21]2018-04-16 変更(三並) start
//@	{ 10510,	-10510 },			// 　　　　　　　 400A   400 * 2 * 690 * 1.1 * √3 /1000 = 1051.701	(10510)
	{ 10520,	-10520 },			// 　　　　　　　 400A   400 * 2 * 690 * 1.1 * √3 /1000 = 1051.701	(10520)切り上げ
//@[J21]2018-04-16 変更(三並) end
	{ 15770,	-15770 },			// 　　　　　　　 600A   600 * 2 * 690 * 1.1 * √3 /1000 = 1577.552	(15770)
	{ 16560,	-16560 },			// 　　　　　　　 630A   630 * 2 * 690 * 1.1 * √3 /1000 = 1656.429	(16560)
	{ 21030,	-21030 },			// 　　　　　　　 800A   800 * 2 * 690 * 1.1 * √3 /1000 = 2103.403	(21030)
	{ 26290,	-26290 },			// 　　　　　　　1000A  1000 * 2 * 690 * 1.1 * √3 /1000 = 2629.253	(26290)
	{ 31550,	-31550 },			// 　　　　　　　1200A  1200 * 2 * 690 * 1.1 * √3 /1000 = 3155.104	(31550)
	{ 32860,	-32860 },			// 　　　　　　　1250A  1250 * 2 * 690 * 1.1 * √3 /1000 = 3286.566	(32860)
	{ 42060,	-42060 }			// 　　　　　　　1600A  1600 * 2 * 690 * 1.1 * √3 /1000 = 4206.805	(42060)
//@[B030]2015-02-25 変更(三並) end
};
//@[-11]2014-11-19 変更(三並) end

// ------------------------------------------------------------------
//	高調波電流上限値　数値テーブル
// ------------------------------------------------------------------

static const long ict_HImax_tbl[CT_SET_NUM] =
{
	//	0.1A単位データ
	2500,			// 250A(サーマルの場合)
	320,			// 32A
	630,			// 63A
	1000,			// 100A
	1250,			// 125A
	1600,			// 160A
	2250,			// 225A
	2500,			// 250A
	4000,			// 400A
	6000,			// 600A
	6300,			// 630A
	8000,			// 800A
	10000,			// 1000A
	12000,			// 1200A
	12500,			// 1250A
	16000			// 1600A
};

// ------------------------------------------------------------------
//	最大定格感度電流×2　数値テーブル
// ------------------------------------------------------------------

static const long emax_rat_mul2_tbl[SENSE_SET_NUM] =
{
	//	0.1mA単位データ
	600,			// 30mA(漏電なしの場合)
	600,			// 30mA
	1000,			// 50mA
	10000,			// 500mA
	20000			// 1000mA
};

// ------------------------------------------------------------------
// FREE画面計測値表示処理
// 計測値種別毎の表示データ取得関数テーブル
// ------------------------------------------------------------------

static const get_lcd_data get_lcd_func_tbl[GET_LCD_DATA_MAX] =
{
	&get_lcd_I,				// FREE画面表示データ取得（電流）					<A.20>
	&get_lcd_V,				// FREE画面表示データ取得（電圧）					<A.22>
	&get_lcd_P,				// FREE画面表示データ取得（電力）					<A.23>
	&get_lcd_Q,				// FREE画面表示データ取得（無効電力）				<A.24>
	&get_lcd_EP,			// FREE画面表示データ取得（電力量）					<A.19>
	&get_lcd_REG_Wh,		// FREE画面表示データ取得（電力量(回生)）			<A.32>
	&get_lcd_EQ,			// FREE画面表示データ取得（無効電力量）				<A.31>
	&get_lcd_PF,			// FREE画面表示データ取得（力率）					<A.25>
	&get_lcd_HZ,			// FREE画面表示データ取得（周波数					<A.26>
	&get_lcd_HI_1,			// FREE画面表示データ取得（高調波電流：実効値）		<A.27>
	&get_lcd_HI_MAX,		// FREE画面表示データ取得（高調波電流：最大値）		<A.29>
	&get_lcd_HI_DEMD,		// FREE画面表示データ取得（高調波電流：デマンド値）	<A.30>
	&get_lcd_HI_2,			// FREE画面表示データ取得（高調波電流：含有率）		<A.28>
	&get_lcd_IG 			// FREE画面表示データ取得（漏洩電流）				<A.21>
};

// ------------------------------------------------------------------
// n次高調波電流最大値参照先テーブル
// ------------------------------------------------------------------

static const MDUMAX_HI_DATA pmdumax_HI_ptr_tbl[MDUMAX_HI_DATA_NUM] = {
	{ &d_meter.mdu_max.i1h_max.data,	&d_meter.mdu_max.i1h_max.time  },		// 基本波電流最大値
	{ &d_meter.mdu_max.i3h_max.data,	&d_meter.mdu_max.i3h_max.time  },		// 3次高調波電流最大値
	{ &d_meter.mdu_max.i5h_max.data,	&d_meter.mdu_max.i5h_max.time  },		// 5次高調波電流最大値
	{ &d_meter.mdu_max.i7h_max.data,	&d_meter.mdu_max.i7h_max.time  },		// 7次高調波電流最大値
	{ &d_meter.mdu_max.i9h_max.data,	&d_meter.mdu_max.i9h_max.time  },		// 9次高調波電流最大値
	{ &d_meter.mdu_max.i11h_max.data,	&d_meter.mdu_max.i11h_max.time },		// 11次高調波電流最大値
	{ &d_meter.mdu_max.i13h_max.data,	&d_meter.mdu_max.i13h_max.time },		// 13次高調波電流最大値
	{ &d_meter.mdu_max.i15h_max.data,	&d_meter.mdu_max.i15h_max.time },		// 15次高調波電流最大値
	{ &d_meter.mdu_max.i17h_max.data,	&d_meter.mdu_max.i17h_max.time },		// 17次高調波電流最大値
	{ &d_meter.mdu_max.i19h_max.data,	&d_meter.mdu_max.i19h_max.time }		// 19次高調波電流最大値
};

// ------------------------------------------------------------------
// LCD表示用文字テーブル
// ------------------------------------------------------------------
//unit 表示文字列
static const uchar *strtbl_unit[12] = {
	"[A]",
	"[V]",
	"[W]",
	"[kW]",
	"[var]",
	"[kvar]",
	"[kWh]",
	"[varh]",
	"[kvarh]",
	"[%]",
	"[Hz]",
	"[mA]"
};

//FREE画面ページ数 表示文字列
static const uchar *strtbl_page[MAX_FREE_PAGE] = {
	"1/4 PAGE",
	"2/4 PAGE",
	"3/4 PAGE",
	"4/4 PAGE"
};

//検相表示文字列
static const uchar *strtbl_seq[4] = {
	"SEQ",
	"POSI",
	"NEGA",
	"----"
};

//@ [D042] 2016-08-09 追加(三並) start
//電流計測画面 PHASE表示文字列
static const uchar *strtbl_phase_disp_I[ENM_ASPECT_AMP_MAX] = {
	"I1",
	"I2",
	"I3",
	"IN",
};
//電圧計測画面 PHASE表示文字列
static const uchar *strtbl_phase_disp_V[ENM_ASPECT_VOL_MAX] = {
	"V1-2",
	"V2-3",
	"V3-1",
	"V1-N",
	"V2-N",
	"V3-N",
};
//高調波電流計測画面 PHASE表示文字列
static const uchar *strtbl_phase_disp_HI[ENM_ASPECT_AMP_MAX] = {
	"HI1",
	"HI2",
	"HI3",
	"HIN",
};

//高調波電流(現在値)計測画面 VALUE表示文字列
static const uchar *strtbl_value_disp_HI[(HI_A_1_CUR_19TH+1)] = {
	"Total",
	"1st",
	"3rd",
	"5th",
	"7th",
	"9th",
	"11th",
	"13th",
	"15th",
	"17th",
	"19th"
};

//高調波電流(最大値)計測画面 VALUE表示文字列
static const uchar *strtbl_value_disp_HI_max[(HI_A_MAX_19TH+1)] = {
	"M1st",
	"M3rd",
	"M5th",
	"M7th",
	"M9th",
	"M11th",
	"M13th",
	"M15th",
	"M17th",
	"M19th"
};

//高調波電流(含有率)計測画面 VALUE表示文字列
static const uchar *strtbl_value_disp_HI_PCT = {
	"THD"
};

//@ [D042]  2016-08-09 追加(三並) end

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LCD画面表示（電力量／複合）								
  ﾓｼﾞｭｰﾙ番号	: 1.1.4.14													
  機能 			: 電力量現在値、最大相電流デマンド現在値各計測値のLCD表示を	
 				  行う。													
  呼出し		: void set_lcd_I_EP(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void set_lcd_I_EP(void)
{
	TIME_DATA	*pmaxtime = &dummy_time;		/// ローカルデータ：１時間電力量最大値　発生時刻
	
	///小数点位置を0にする
	com_db[0] = 0;

	/// 【CT定格 250A以下の場合 0.1kWh単位】
	if (d_set_mon.etr.etr1.ict <= CT_RATIO_250A)
	{
		//// 【VALUE毎に表示用データを算出】
		switch (dispsts.meter.lcd.disp_num)
		{
			///// 現在値
			case W_CURRENT:
				////// 表示値LCD表示[0] = 電力量現在値
				com_value[0] = (long)(d_meter.mdu.wh_data / 100000LL);				
				break;
			///// デマンド値
			case W_DEMAND:
				////// 表示値LCD表示[0] = 最新１時間電力量
				com_value[0] = (long)(d_meter.mdu_max.wh1_data / 100000LL);		
				break;
			///// デマンド最大値
			case W_DMD_MAX:
				////// 表示値LCD表示[0] = １時間電力量最大値
				com_value[0] = (long)(d_meter.mdu_max.wh1max_data / 100000LL);		
				// １時間電力量最大値発生時刻を取得
				pmaxtime = &d_meter.mdu_max.wh1max_time;
				break;
			///// その他
			default:
				////// 処理なし
				break;
		}
		////小数点位置を1にする
		com_db[0] = 1;
	}
	/// 【CT定格 400A以上の場合 1kWh単位】
	else
	{
		//// 【表示番号毎に表示用データを算出】
		switch (dispsts.meter.lcd.disp_num)
		{
			///// 現在値
			case W_CURRENT:
				////// 表示値LCD表示[0] = 電力量現在値
				com_value[0] = (long)(d_meter.mdu.wh_data / 1000000LL);			
				break;
			///// デマンド値
			case W_DEMAND:
				////// 表示値LCD表示[0] = 最新１時間電力量
				com_value[0] = (long)(d_meter.mdu_max.wh1_data / 1000000LL);	
				break;
			///// デマンド最大値
			case W_DMD_MAX:
				////// 表示値LCD表示[0] = １時間電力量最大値
				com_value[0] = (long)(d_meter.mdu_max.wh1max_data / 1000000LL);	
				// １時間電力量最大値発生時刻を取得
				pmaxtime = &d_meter.mdu_max.wh1max_time;
				break;
			///// その他
			default:
				////// 処理なし
				break;
		}
		////小数点位置を0にする
		com_db[0] = 0;
	}

	/// 【各計測種別毎に計測値をセットする。】
	switch(dispsts.meter.lcd.disp_num)
	{
		//// 現在値
		case W_CURRENT:		
			///// 計測表示パターン1(LIB.LCD.7)を実行する
			lcd_disp_measure_set(NULL, strtbl_unit[6], &com_value[0], com_db[0], NULL);
			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( 0x07,strtbl_item[4],NULL,strtbl_value[0]);
			break;
		//// デマンド値
		case W_DEMAND:		
			///// 計測表示パターン1(LIB.LCD.7)を実行する
			lcd_disp_measure_set(NULL, strtbl_unit[6], &com_value[0], com_db[0], NULL);
			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( 0x07,strtbl_item[4],NULL,strtbl_value[1]);
			break;
		//// デマンド最大値
		case W_DMD_MAX:		
			///// 計測表示パターン1(LIB.LCD.7)を実行する
			lcd_disp_measure_set(NULL, strtbl_unit[6], &com_value[0], com_db[0], pmaxtime);
			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( 0x07,strtbl_item[4],NULL,strtbl_value[2]);
			break;
		//// その他
		default:
			break;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LCD画面表示（電流）										
  ﾓｼﾞｭｰﾙ番号	: 1.1.4.15													
  機能 			: 各相電流現在値、各相電流デマンド値、電流デマンド最大値、	
 				  デマンド時限各計測値のLCD表示を行う。						
  呼出し		: void set_lcd_I(void)										
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void set_lcd_I(void)
{
	TIME_DATA	*pmaxtime = &dummy_time;		/// ローカルデータ：全相電流デマンド最大値　発生時刻
	uchar		*pdmtm = NULL;					/// ローカルデータ：デマンド時限　表示文字
	uchar		is_signal[4];					/// ローカルデータ：点滅判定　初期値：点滅なし
	ushort		pole_max = 4;					/// ローカルデータ：極数　　　初期値：4
	ushort		i_data;							/// ローカルデータ：電流現在値
	ushort		i;								/// ローカルデータ：カウンタ
	ulong		sdi2Work[4];					/// ローカルデータ：相切替対応I2現在値用ワーク
	
	/// 表示用データ確保領域クリア
	memset((uchar*)&com_value, 0, sizeof(long) << 2);
	memset(com_db, 0, 4);
	memset(is_signal, OFF, 4);
	/// 相切替対応I2現在値用ワーク領域クリア
	memset((uchar*)sdi2Work, 0, sizeof(ulong) << 2);

	/// 表示用受け渡しバッファ(NULLで非表示)初期化
	com_value_lcd[0] = NULL;
	com_value_lcd[1] = NULL;
	com_value_lcd[2] = NULL;
	com_value_lcd[3] = NULL;
	
	/// 【以下のいずれかの場合、N相の表示なしとする。
	///     ・設定値モニタデータ（ETR1（極数））=3の場合
	///     ・遮断器種別=”NF“以外で、かつCT定格電流が250以下の場合】
	if ((d_set_mon.etr.etr1.pole == POLE_3)
	 || ((d_set_mon.etr.etr1.btype != NF) && (d_set_mon.etr.etr1.ict <= CT_RATIO_250A)))
	{
		//// 極数を3にする
		pole_max = 3;
	}

	///【 各相電流現在値を表示用データに変換】
	if ((dispsts.meter.lcd.disp_num <= A_N_CUR) || (dispsts.meter.lcd.disp_num == A_ALL_CUR))
	{
		//// 【用途別種別がMDUブレーカの場合】
		if (d_set_mon.etr.etr1.utype == MDU_BRKR) 
		{
			///// Loop 1 start
			for (i = 0 ; i < pole_max; i++)
			{
				////// 表示データ変換（電流）(A.7)を実行する
				chg_dspData_I(d_meter.mdu.i_data[i], &com_value[i], &com_db[i]);
				////// 点滅判定（電流）(A.14)を実行し、点滅判定に格納
				is_signal[i] = chk_blink_I(com_value[i], com_db[i]);
			}
			///// Loop 1 end
		}
		//// 【用途別種別がMDUブレーカ以外の場合】
		else
		{
			///// 【相切替ありの場合】
			if ( ON == d_set_mon.mdu.set_phase )
			{
				////// データを入れ替えてワークへセット
				sdi2Work[0] = d_meter.etr.sdi2_m_ave[2];
				sdi2Work[1] = d_meter.etr.sdi2_m_ave[1];
				sdi2Work[2] = d_meter.etr.sdi2_m_ave[0];
				sdi2Work[3] = d_meter.etr.sdi2_m_ave[3];
			}
			///// 【相切替なしの場合】
			else
			{
				////// データをそのままワークへセット
				sdi2Work[0] = d_meter.etr.sdi2_m_ave[0];
				sdi2Work[1] = d_meter.etr.sdi2_m_ave[1];
				sdi2Work[2] = d_meter.etr.sdi2_m_ave[2];
				sdi2Work[3] = d_meter.etr.sdi2_m_ave[3];
			}

			///// Loop 2 start
			for (i = 0 ; i < pole_max; i++)
			{
				////// ETR n相Ｉ2乗現在値より電流現在値を求める
				////// 1.パーセント値算出（0.1%単位の値）
				//////   1/5×√(2×ETR n相Ｉ2乗現在値)
				////// 2.CT定格電流値の上記パーセンテージが電流現在値となる
				i_data = (ushort)((sqrt((double)(sdi2Work[i] << 1)) / (double)500.0)
								  * ict_double_tbl[d_set_mon.etr.etr1.ict]);
								  
				////// 表示データ変換（電流）(A.7)を実行する
				chg_dspData_I(i_data, &com_value[i], &com_db[i]);
				////// 点滅判定（電流）(A.14)を実行し、点滅判定に格納
				is_signal[i] = chk_blink_I(com_value[i], com_db[i]);
			}
			///// Loop 2 end
		}
	}
	/// 【各相電流デマンド値を表示用データに変換】
	else if (((dispsts.meter.lcd.disp_num >= A_1_DMD) && (dispsts.meter.lcd.disp_num < A_ALL_CUR) )
			|| (dispsts.meter.lcd.disp_num == A_ALL_DMD))
	{
		//// Loop 3 start
		for (i = 0 ; i < pole_max; i++)
		{
			///// 表示データ変換（電流）(A.7)を実行する
			chg_dspData_I(d_meter.mdu.id_data[i], &com_value[i], &com_db[i]);
			///// 点滅判定（電流）(A.14)を実行し、点滅判定に格納
			is_signal[i] = chk_blink_I(com_value[i], com_db[i]);
		}
		//// Loop 3 end
	}
	/// 【MDU最大値計測データ(全相電流デマンド最大値)を表示用データに変換】
	else if (dispsts.meter.lcd.disp_num == A_DMD_MAX)
	{
		//// 表示データ変換（電流）(A.7)を実行する
		chg_dspData_I(d_meter.mdu_max.id_max.data, &com_value[0], &com_db[0]);
		//// 点滅判定（電流）(A.14)を実行し、点滅判定に格納
		is_signal[0] = chk_blink_I(com_value[0], com_db[0]);
		//// 発生時刻取得
		pmaxtime = &d_meter.mdu_max.id_max.time;
	}

//@ [D038] 2016-07-15 変更(三並)start
	/// 【MDU現在値計測データ(最大相電流デマンド現在値)を表示用データに変換】
	else if (dispsts.meter.lcd.disp_num == A_MAX_DMD_CUR)
	{
		//// 最大相電流デマンド現在値を表示用データに変換
		//// 表示データ変換（電流）(A.7)を実行する
		chg_dspData_I(d_meter.mdu.iapd_max_data, &com_value[0], &com_db[0]);
		//// 点滅判定（電流）(A.14)を実行し、点滅判定に格納
		is_signal[0] = chk_blink_I(com_value[0], com_db[0]);
	}
//@ [D038] 2016-07-15 変更(三並)end
	/// 【その他】
	else
	{
		//// 無処理
	}
//@ [B026] 2015-02-19 変更(三並)start
//@	//@ 電流表示時は必ずデマンド時限表示を行う。
//@	//// 表示文字取得（デマンド時限）(A.6)
//@	pdmtm = (uchar *)get_dspData_DM();
	///【計測表示データが1～N相及びALLの現在表示以外の場合】
	if((dispsts.meter.lcd.disp_num > A_N_CUR)&&(dispsts.meter.lcd.disp_num != A_ALL_CUR))
	{
		//// 表示文字取得（デマンド時限）(A.6)
		pdmtm = (uchar *)get_dspData_DM();
	}
	
//@ [B026] 2015-02-19 変更(三並)end
	
	/// 点滅制御 (A.4)
	cntrl_blink(is_signal[0] | is_signal[1] | is_signal[2] | is_signal[3]);
	
	/// Loop 4 start
	for (i = 0 ; i < pole_max; i++)
	{
		//// 点灯時
		if ((dispcnt.blink_sts == ON) || (is_signal[i] == OFF))
		{
			///// 表示用バッファへポインタをセットする。
			///// 初期値にNULLとしており、ここでセットしない場合は、非表示となる。
			com_value_lcd[i] = &com_value[i];
		}
	}
	/// Loop 4 end

	/// 【各計測種別毎に計測値をセットする。】
	switch(dispsts.meter.lcd.disp_num)
	{
		////1相電流現在値 または
		case A_1_CUR:
		////2相電流現在値 または
		case A_2_CUR:
		////3相電流現在値 または
		case A_3_CUR:
		////N相電流現在値 の時
		case A_N_CUR:
			///// 計測表示パターン1(LIB.LCD.7)を実行する
			lcd_disp_measure_set(pdmtm, strtbl_unit[0], com_value_lcd[dispsts.meter.lcd.disp_num], com_db[dispsts.meter.lcd.disp_num], NULL);
			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( 0x07,strtbl_item[0],strtbl_phase[dispsts.meter.lcd.disp_num],strtbl_value[0]);
//@ [D042] 2016-08-09 追加(三並) start
			//////【横】
			if (lcd_set.lcd1.directin == SET_LCD_CORSS)
			{
				/////// 文字列セット(Z.100)を実行する
				str_set(1, 1, strtbl_phase_disp_I[dispsts.meter.lcd.disp_num], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	/////// PHASE(I1～IN)表示
			}
			//////【縦】
			else
			{
				/////// 文字列セット(Z.100)を実行する
				str_set(7, 2, strtbl_phase_disp_I[dispsts.meter.lcd.disp_num], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	/////// PHASE(I1～IN)表示
			}
//@ [D042] 2016-08-09 追加(三並) end
			break;
		////1相電流デマンド値 または
		case A_1_DMD:
		////2相電流デマンド値 または
		case A_2_DMD:
		////3相電流デマンド値 または
		case A_3_DMD:
		////N相電流デマンド値 の時
		case A_N_DMD:
			///// 計測表示パターン1(LIB.LCD.7)を実行する
			lcd_disp_measure_set(pdmtm, strtbl_unit[0], com_value_lcd[dispsts.meter.lcd.disp_num-A_1_DMD], com_db[dispsts.meter.lcd.disp_num-A_1_DMD], NULL);
			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( 0x07,strtbl_item[0],strtbl_phase[dispsts.meter.lcd.disp_num-A_1_DMD],strtbl_value[1]);
//@ [D042] 2016-08-09 追加(三並) start
			//////【横】
			if (lcd_set.lcd1.directin == SET_LCD_CORSS)
			{
				/////// 文字列セット(Z.100)を実行する
				str_set(1, 1, strtbl_phase_disp_I[dispsts.meter.lcd.disp_num-A_1_DMD], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	/////// PHASE(I1～IN)表示
			}
			//////【縦】
			else
			{
				/////// 文字列セット(Z.100)を実行する
				str_set(7, 2, strtbl_phase_disp_I[dispsts.meter.lcd.disp_num-A_1_DMD], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	/////// PHASE(I1～IN)表示
			}
//@ [D042] 2016-08-09 追加(三並) end
			break;
		////各相電流現在値	
		case A_ALL_CUR:	
			///// 計測表示パターン1(LIB.LCD.7)を実行する
			lcd_disp_measure_all_set(pdmtm, (uchar*)strtbl_unit[0], 1, com_value_lcd, com_db, pole_max);
			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( 0x07,strtbl_item[0],strtbl_phase[4],strtbl_value[0]);
			break;
		////各相電流デマンド値
		case A_ALL_DMD:	
			///// 計測表示パターン1(LIB.LCD.7)を実行する
			lcd_disp_measure_all_set(pdmtm, (uchar*)strtbl_unit[0], 1, com_value_lcd, com_db, pole_max);
			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( 0x07,strtbl_item[0],strtbl_phase[4],strtbl_value[1]);
			break;
		////電流デマンド最大値
		case A_DMD_MAX:	
			///// 計測表示パターン1(LIB.LCD.7)を実行する
			lcd_disp_measure_set(pdmtm, strtbl_unit[0], com_value_lcd[0], com_db[0], pmaxtime);
			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( 0x07,strtbl_item[0],NULL,strtbl_value[2]);
			break;
//@ [D038] 2016-07-15 追加(三並)start
		////最大相電流デマンド現在値
		case A_MAX_DMD_CUR:	
			///// 計測表示パターン1(LIB.LCD.7)を実行する
			lcd_disp_measure_set(pdmtm, strtbl_unit[0], com_value_lcd[0], com_db[0], NULL);
			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( 0x07,strtbl_item[0],NULL,strtbl_value[VALUE_CHR_DMXP_A]);
			break;
//@ [D038] 2016-07-15 追加(三並)end
		//// その他
		default:
			break;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LCD画面表示（漏洩電流）									
  ﾓｼﾞｭｰﾙ番号	: 1.1.4.16													
  機能 			: 漏洩電流現在値、高調波含有漏洩電流現在値、漏洩電流デマンド
 				  現在値、高調波含有漏洩電流デマンド現在値、漏洩電流デマンド
 				  最大値、高調波含有漏洩電流デマンド最大値、デマンド時限	
 				  各計測値のLCD表示を行う。									
  呼出し		: void set_lcd_IG(void)										
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void set_lcd_IG(void)
{
	TIME_DATA	*pmaxtime = &dummy_time;		/// ローカルデータ：漏洩電流デマンド最大値　発生時刻
	uchar		is_signal[2];					/// ローカルデータ：点滅判定　初期値：点滅なし
//@ [B026] 2015-02-19 追加(三並)start
	uchar		*pdmtm = NULL;					/// ローカルデータ：デマンド時限　表示文字
//@ [B026] 2015-02-19 追加(三並)end
	
	/// 表示用データ確保領域クリア
	memset(is_signal, OFF, 2);
	/// 表示値設定（漏洩電流）
	memset((uchar*)&com_value, 0, sizeof(long) << 2);
	/// 小数点位置設定（漏洩電流）
	memset(com_db, 0, 4);
	
	// 表示用受け渡しバッファ(NULLで非表示)初期化
	com_value_lcd[0] = NULL;
	com_value_lcd[1] = NULL;
	com_value_lcd[2] = NULL;
	com_value_lcd[3] = NULL;

	/// 【漏洩電流現在値、高調波含有漏洩電流現在値を表示用データに変換】
	if ((dispsts.meter.lcd.disp_num == IO_CURRENT) || (dispsts.meter.lcd.disp_num == IO_CURRENT_F_OFF) )
	{
		//// 表示データ変換（漏洩電流）(A.8)を実行する
		chg_dspData_IG(d_meter.mdu.ig_data, &com_value[0], &com_db[0]);
		//// 点滅判定（漏洩電流）(A.15)を実行する
		is_signal[0] = chk_blink_IG(com_value[0], com_db[0]);
		//// 表示データ変換（漏洩電流）(A.8)を実行する
		chg_dspData_IG(d_meter.mdu.igh_data, &com_value[1], &com_db[1]);
		////点滅判定（漏洩電流)(A.15)を実行する
		is_signal[1] = chk_blink_IG(com_value[1], com_db[1]);
	}
	/// 【漏洩電流デマンド現在値、高調波含有漏洩電流デマンド現在値を表示用データに変換】
	else if ((dispsts.meter.lcd.disp_num == IO_DEMAND) || (dispsts.meter.lcd.disp_num == IO_DEMAND_F_OFF))
	{
		//// 表示データ変換（漏洩電流）(A.8)を実行する
		chg_dspData_IG(d_meter.mdu.igd_data, &com_value[0], &com_db[0]);
		//// 点滅判定（漏洩電流）(A.15)を実行する
		is_signal[0] = chk_blink_IG(com_value[0], com_db[0]);
		//// 表示データ変換（漏洩電流）(A.8)を実行する
		chg_dspData_IG(d_meter.mdu.ighd_data, &com_value[1], &com_db[1]);
		////点滅判定（漏洩電流)(A.15)を実行する
		is_signal[1] = chk_blink_IG(com_value[1], com_db[1]);
	}
	/// 【漏洩電流デマンド最大値を表示用データに変換】
	else if (dispsts.meter.lcd.disp_num == IO_DMD_MAX)
	{
		//// 表示データ変換（漏洩電流）(A.8)を実行する
		chg_dspData_IG(d_meter.mdu_max.igd_max.data, &com_value[0], &com_db[0]);
		//// 点滅判定（漏洩電流）(A.15)を実行する
		is_signal[0] = chk_blink_IG(com_value[0], com_db[0]);
		//// 発生時刻取得
		pmaxtime = &d_meter.mdu_max.igd_max.time;
	}
	/// 【高調波含有漏洩電流デマンド最大値を表示用データに変換】
	else if (dispsts.meter.lcd.disp_num == IO_DMD_MAX_F_OFF)
	{
		//// 表示データ変換（漏洩電流）(A.8)を実行する
		chg_dspData_IG(d_meter.mdu_max.ighd_max.data, &com_value[0], &com_db[0]);
		//// 点滅判定（漏洩電流）(A.15)を実行する
		is_signal[0] = chk_blink_IG(com_value[0], com_db[0]);
		//// 発生時刻取得
		pmaxtime = &d_meter.mdu_max.ighd_max.time;
	}
	/// 【その他】
	else
	{
		//// 無処理
	}
//@ [B026] 2015-02-19 追加(三並)start
	///【計測表示データが漏洩電流現在値、高調波含有漏洩電流現在値以外の場合】
	if((dispsts.meter.lcd.disp_num != IO_CURRENT)&&(dispsts.meter.lcd.disp_num != IO_CURRENT_F_OFF))
	{
		//// 表示文字取得（デマンド時限）(A.6)
		pdmtm = (uchar *)get_dspData_DM();
	}
//@ [B026] 2015-02-19 追加(三並)end
	
	/// 点滅制御(A.4)
	cntrl_blink(is_signal[0] | is_signal[1]);

	/// 【点灯(最大値)】
	if ((dispcnt.blink_sts == ON) || (is_signal[0] == OFF))
	{
		/// 表示用受け渡しバッファに表示値格納
		com_value_lcd[0] = &com_value[0];
	}
	/// 【点灯(現在値)】
	if ((dispcnt.blink_sts == ON) || (is_signal[1] == OFF))
	{
		/// 表示用受け渡しバッファに表示値格納
		com_value_lcd[1] = &com_value[1];
	}
	/// 【各計測種別毎に計測値をセットする。】
	switch(dispsts.meter.lcd.disp_num)
	{
		////漏電フィルターON現在値
		case IO_CURRENT:			
			///// 計測表示パターン1	(LIB.LCD.7)を実行する
			lcd_disp_measure_set(NULL, strtbl_unit[11], com_value_lcd[0], com_db[0], NULL);
			/////ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( 0x07,strtbl_item[11],NULL,strtbl_value[VALUE_CHR_CUF_IG]);
			break;
		////漏電フィルターONデマンド値
		case IO_DEMAND:	
			///// 計測表示パターン1	(LIB.LCD.7)を実行する
//@ [B026] 2015-02-19 変更(三並)start
//@			lcd_disp_measure_set(NULL, strtbl_unit[11], com_value_lcd[0], com_db[0], NULL);
			lcd_disp_measure_set(pdmtm, strtbl_unit[11], com_value_lcd[0], com_db[0], NULL);
//@ [B026] 2015-02-19 変更(三並)end
			/////ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( 0x07,strtbl_item[11],NULL,strtbl_value[VALUE_CHR_DMF_IG]);
			break;
		////漏電フィルターONデマンド最大値
		case IO_DMD_MAX:			
			///// 計測表示パターン1	(LIB.LCD.7)を実行する
//@ [B026] 2015-02-19 変更(三並)start
//@			lcd_disp_measure_set(NULL, strtbl_unit[11], com_value_lcd[0], com_db[0], pmaxtime);
			lcd_disp_measure_set(pdmtm, strtbl_unit[11], com_value_lcd[0], com_db[0], pmaxtime);
//@ [B026] 2015-02-19 変更(三並)end
			/////ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( 0x07,strtbl_item[11],NULL,strtbl_value[VALUE_CHR_DMXF_IG]);
			break;
		////漏電フィルターOFF現在値
		case IO_CURRENT_F_OFF:		
			///// 計測表示パターン1	(LIB.LCD.7)を実行する
			lcd_disp_measure_set(NULL, strtbl_unit[11], com_value_lcd[1], com_db[1], NULL);
			/////ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( 0x07,strtbl_item[11],NULL,strtbl_value[VALUE_CHR_CU_IG]);
			break;
		////漏電フィルターOFFデマンド値
		case IO_DEMAND_F_OFF:		
			///// 計測表示パターン1	(LIB.LCD.7)を実行する
//@ [B026] 2015-02-19 変更(三並)start
//@			lcd_disp_measure_set(NULL, strtbl_unit[11], com_value_lcd[1], com_db[1], NULL);
			lcd_disp_measure_set(pdmtm, strtbl_unit[11], com_value_lcd[1], com_db[1], NULL);
//@ [B026] 2015-02-19 変更(三並)end
			/////ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( 0x07,strtbl_item[11],NULL,strtbl_value[VALUE_CHR_DM_IG]);
			break;
		////漏電フィルターOFFデマンド最大値
		case IO_DMD_MAX_F_OFF:		
			///// 計測表示パターン1	(LIB.LCD.7)を実行する
//@ [B026] 2015-02-19 変更(三並)start
//@			lcd_disp_measure_set(NULL, strtbl_unit[11], com_value_lcd[0], com_db[0], pmaxtime);
			lcd_disp_measure_set(pdmtm, strtbl_unit[11], com_value_lcd[0], com_db[0], pmaxtime);
//@ [B026] 2015-02-19 変更(三並)end
			/////ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( 0x07,strtbl_item[11],NULL,strtbl_value[VALUE_CHR_DMX_IG]);
			break;
		//// その他
		default:
			///// 無処理
			break;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LCD画面表示（電圧）										
  ﾓｼﾞｭｰﾙ番号	: 1.1.4.17													
  機能 			: 1-2相間電圧、2-3相間電圧、3-1相間電圧、電圧現在平均値、	
 				  1-N相間電圧、2-N相間電圧、3-N相間電圧、電圧最大値			
 				  各計測値のLCD表示を行う。									
  呼出し		: void set_lcd_V(void)										
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void set_lcd_V(void)
{
	TIME_DATA	*pmaxtime = &dummy_time;		/// ローカルデータ： 全線間電圧最大値　発生時刻
	uchar		is_signal[4];					/// ローカルデータ： 点滅判定　初期値：点滅なし
	ushort		i;								/// ローカルデータ： カウンタ

	/// 表示用データ確保領域クリア
	memset((uchar*)com_value, 0, sizeof(long) << 2);
	memset(com_db, 0, 4);
	memset(is_signal, OFF, 4);

	/// 表示用受け渡しバッファ(NULLで非表示)初期化
	com_value_lcd[0] = NULL;
	com_value_lcd[1] = NULL;
	com_value_lcd[2] = NULL;
	com_value_lcd[3] = NULL;
	
	/// 【1-2相間電圧、2-3相間電圧、3-1相間電圧、電圧現在平均値を表示用データに変換】
	if ((dispsts.meter.lcd.disp_num <= V_3_1_CUR) || 
		(dispsts.meter.lcd.disp_num == V_ALL_CUR_123) ||
		(dispsts.meter.lcd.disp_num == V_AVG_CUR) )
	{
		//// Loop 1 start
		for (i = 0 ; i < 3; i++)
		{
			///// 表示データ変換（電圧）(A.9)を実行する
			chg_dspData_V(d_meter.mdu.v_data[i+3], &com_value[i], &com_db[i]);
			///// 点滅判定（電圧）(A.16)を実行する
			is_signal[i] = chk_blink_V(com_value[i], com_db[i]);
		}
		//// Loop 1 end
		//// 表示データ変換（電圧）(A.9)を実行する
		chg_dspData_V(d_meter.mdu.v_avr_data, &com_value[3], &com_db[3]);
		//// 点滅判定（電圧）(A.16)を実行する
		is_signal[3] = chk_blink_V(com_value[3], com_db[3]);
	}
//@[-11] 2014-10-25 追加(三並) start
	/// 【1-N相間電圧、2-N相間電圧、3-N相間電圧を表示用データに変換】
	else if (((dispsts.meter.lcd.disp_num >= V_1_N_CUR) && (dispsts.meter.lcd.disp_num <=V_3_N_CUR)) ||
				(dispsts.meter.lcd.disp_num == V_ALL_CUR_N))
	{
		//// Loop 2 start
		for (i = 0 ; i < 3; i++)
		{
			//// 表示データ変換（電圧）(A.9)を実行する
			chg_dspData_V(d_meter.mdu.v_data[i], &com_value[i], &com_db[i]);
			///// 点滅判定（電圧）(A.16)を実行する
			is_signal[i] = chk_blink_V(com_value[i], com_db[i]);
		}
		//// Loop 2 end
	}
//@[-11] 2014-10-25 追加(三並) end
	/// 【全線間電圧最大値を表示用データに変換】
	else if (dispsts.meter.lcd.disp_num == V_ALL_MAX)
	{
		//// 表示データ変換（電圧）(A.9)を実行すること
		chg_dspData_V(d_meter.mdu_max.vi_max.data, &com_value[0], &com_db[0]);
		//// 点滅判定（電圧）(A.16)を実行すること
		is_signal[0] = chk_blink_V(com_value[0], com_db[0]);
		//// 発生時刻取得
		pmaxtime = &d_meter.mdu_max.vi_max.time;
	}
	/// 【その他】
	else
	{
		// 無処理
	}
	
	/// 点滅制御 (A.4)を実行すること
	cntrl_blink(is_signal[0] | is_signal[1] | is_signal[2] | is_signal[3]);
	
	///Loop 3 start
	for (i = 0 ; i < 4; i++)
	{
		//// 【点灯】
		if ((dispcnt.blink_sts == ON) || (is_signal[i] == OFF))
		{
			///// 点灯時は、表示用バッファへポインタをセットする。
			///// 初期値にNULLとしており、ここでセットしない場合は、非表示となる。
			com_value_lcd[i] = &com_value[i];
		}
	}
	/// Loop 3 end

	///【各計測種別毎に計測値をセットする。】
	switch(dispsts.meter.lcd.disp_num)
	{
//@[-11] 2014-10-25 追加(三並) start
		////1-2相間電圧現在値 または
		case V_1_2_CUR:				
		////1-N相間電圧現在値 の時
		case V_1_N_CUR:	
			///// 計測表示パターン1	(LIB.LCD.7)を実行する
			lcd_disp_measure_set( NULL,strtbl_unit[1], com_value_lcd[0],com_db[0], NULL);
			
			///// 【表示アイテムが1-2相間電圧現在値】
			if(dispsts.meter.lcd.disp_num == V_1_2_CUR)
			{
				///// ガイド表示FSEL用(LIB.LCD.3)を実行する
				lcd_disp_guide( 0x07,strtbl_item[1],strtbl_phase[5],strtbl_value[0]);
			}
			///// 【その他】
			else
			{
				///// ガイド表示FSEL用(LIB.LCD.3)を実行する
				lcd_disp_guide( 0x07,strtbl_item[1],strtbl_phase[8],strtbl_value[0]);
			}
			break;
			
		////2-3相間電圧現在値 または
		case V_2_3_CUR:				
		////2-N相間電圧現在値 の時
		case V_2_N_CUR:		
			///// 計測表示パターン1	(LIB.LCD.7)を実行する
			lcd_disp_measure_set( NULL,strtbl_unit[1], com_value_lcd[1],com_db[1], NULL);
			///// 【表示アイテムが2-3相間電圧現在値】
			if(dispsts.meter.lcd.disp_num == V_2_3_CUR)
			{
				///// ガイド表示FSEL用(LIB.LCD.3)を実行する
				lcd_disp_guide( 0x07,strtbl_item[1],strtbl_phase[6],strtbl_value[0]);
			}
			/////【その他】
			else
			{
				///// ガイド表示FSEL用(LIB.LCD.3)を実行する
				lcd_disp_guide( 0x07,strtbl_item[1],strtbl_phase[9],strtbl_value[0]);
			}
			break;
			
		////3-1相間電圧現在値 または
		case V_3_1_CUR:				
		////3-N相間電圧現在値 の時
		case V_3_N_CUR:				
			///// 計測表示パターン1	(LIB.LCD.7)を実行する
			lcd_disp_measure_set( NULL,strtbl_unit[1], com_value_lcd[2],com_db[2], NULL);
			///// 【表示アイテムが3-1相間電圧現在値】
			if(dispsts.meter.lcd.disp_num == V_3_1_CUR)
			{
				///// ガイド表示FSEL用(LIB.LCD.3)を実行する
				lcd_disp_guide( 0x07,strtbl_item[1],strtbl_phase[7],strtbl_value[0]);
			}
			/////【その他】
			else
			{
				///// ガイド表示FSEL用(LIB.LCD.3)を実行する
				lcd_disp_guide( 0x07,strtbl_item[1],strtbl_phase[10],strtbl_value[0]);
			}
			break;
			
		////各相間電圧現在値1-2～3-1 または
		case V_ALL_CUR_123:			
		////各相間電圧現在値1-N～3-N の時
		case V_ALL_CUR_N:			
			///// 【表示アイテムがALL1-2～3-1相間電圧現在値】
			if(dispsts.meter.lcd.disp_num == V_ALL_CUR_123)
			{
				////// 計測表示パターン3(LIB.LCD.9)を実行すること
				lcd_disp_measure_all_set(NULL, (uchar*)strtbl_unit[1], 2, com_value_lcd, com_db, 3);
				////// ガイド表示FSEL用(LIB.LCD.3)を実行する
				lcd_disp_guide( 0x07,strtbl_item[1],strtbl_phase[4],strtbl_value[0]);
			}
			///// 【その他】
			else
			{
				////// 計測表示パターン3(LIB.LCD.9)を実行すること				
				lcd_disp_measure_all_set(NULL, (uchar*)strtbl_unit[1], 3, com_value_lcd, com_db, 3);
				////// ガイド表示FSEL用(LIB.LCD.3)を実行する
				lcd_disp_guide( 0x07,strtbl_item[1],strtbl_phase[12],strtbl_value[0]);
			}
			break;
//@[-11] 2014-10-25 追加(三並) end
		////平均電圧現在値
		case V_AVG_CUR:
			///// 計測表示パターン1	(LIB.LCD.7)を実行する
			lcd_disp_measure_set( NULL,strtbl_unit[1], com_value_lcd[3],com_db[3], NULL);
			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( 0x07,strtbl_item[1],strtbl_phase[11],strtbl_value[0]);
			break;
			
		////全相間電圧最大値
		case V_ALL_MAX:
			///// 計測表示パターン1	(LIB.LCD.7)を実行する
			lcd_disp_measure_set(NULL, strtbl_unit[1], com_value_lcd[0] , com_db[0], pmaxtime);
			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( 0x07,strtbl_item[1],NULL,strtbl_value[3]);
			break;
		////【その他】
		default:
			break;
	}
//@ [D042] 2016-08-09 追加(三並) start
	///【計測種別が3-N相間電圧現在値までの場合】
	if( dispsts.meter.lcd.disp_num <= V_3_N_CUR )
	{
		////※現在値(1相表示)は相を表示する。
		////【横】
		if (lcd_set.lcd1.directin == SET_LCD_CORSS)
		{
			///// 文字列セット(Z.100)を実行する
			str_set(1, 1, strtbl_phase_disp_V[dispsts.meter.lcd.disp_num], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	////// PHASE(V1-2～V3-N)表示
		}
		////【縦】
		else
		{
			///// 文字列セット(Z.100)を実行する
			str_set(7, 2, strtbl_phase_disp_V[dispsts.meter.lcd.disp_num], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	////// PHASE(V1-2～V3-N)表示
		}
	}
	///【その他】
	else
	{
		//※相表示なし
		////無処理
	}
//@ [D042] 2016-08-09 追加(三並) end
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LCD画面表示（電力）										
  ﾓｼﾞｭｰﾙ番号	: <1.1.4.18>												
  機能 			: 電力現在値、電力デマンド現在値、電力デマンド最大値、		
 				  デマンド時限各計測値のLCD表示を行う。						
  呼出し		: void set_lcd_P(void)										
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void set_lcd_P(void)
{
	/// LCD画面表示（電力、無効電力共通)(A.3)を実行すること
	/// 電力現在値
	/// 電力デマンド現在値
	/// 電力デマンド最大値
	/// 種別：電力
	set_lcd_P_or_Q(
		&d_meter.mdu.w_data,
		&d_meter.mdu.wd_data,
		&d_meter.mdu_max.wd_max,
		DISP_P);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LCD画面表示（無効電力）									
  ﾓｼﾞｭｰﾙ番号	: 1.1.4.19													
  機能 			: 無効電力現在値、無効電力デマンド現在値、無効電力デマンド	
 				  最大値、デマンド時限各計測値のLCD表示を行う。				
  呼出し		: void set_lcd_Q(void)										
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void set_lcd_Q(void)
{
	/// LCD画面表示（電力、無効電力共通）(A.3)
	/// 無効電力現在値
	/// 無効電力デマンド現在値
	/// 無効電力デマンド最大値
	/// 種別：無効電力
	set_lcd_P_or_Q(
		&d_meter.mdu.var_data,
		&d_meter.mdu.vard_data,
		&d_meter.mdu_max.vard_max,
		DISP_Q);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LCD画面表示（力率）										
  ﾓｼﾞｭｰﾙ番号	: 1.1.4.20													
  機能 			: 力率現在値、力率最大値各計測値のLCD表示を行う。			
  呼出し		: void set_lcd_PF(void)										
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void set_lcd_PF(void)
{
	uchar		is_signal = OFF;				/// ローカルデータ：点滅判定　初期値：点滅なし
	TIME_DATA	*pmaxtime = &dummy_time;		/// ローカルデータ：力率最大値　発生時刻
	uchar		sign = 0;						/// ローカルデータ：表示データ格納

	com_value[0] = 0;						/// 表示値（力率）※符号なしのデータ
	com_db[0] = 0;							/// 小数点位置（力率）
	com_value_lcd[0] = NULL;				/// 表示用受け渡しバッファ(NULLで非表示)

	
	/// 【力率現在値を表示用データに変換】
	if (dispsts.meter.lcd.disp_num == PF_CURRENT)
	{
		//// 表示データ変換（力率）(A.11)
		sign = chg_dspData_PF(d_meter.mdu.pf_data, &com_value[0], &com_db[0]);
	}
	/// 【力率最大値を表示用データに変換】
	else if (dispsts.meter.lcd.disp_num == PF_MAX)
	{
		//// 表示データ変換（力率）(A.11)
		sign = chg_dspData_PF(d_meter.mdu_max.ph_max.data, &com_value[0], &com_db[0]);
		//// 発生時刻取得
		pmaxtime = &d_meter.mdu_max.ph_max.time;
	}
	///【その他】
	else
	{
		///// 無処理
	}
	
	///【-50.0Hz～50.0Hz範囲外（-50.0Hz、50.0Hzも含む）の場合】
	if (com_value[0] <= 500L)
	{
		////力率データ点滅表示
		is_signal = ON;
		com_value[0] = 500L;
	}
	
	/// 点滅制御 (A.4)
	cntrl_blink(is_signal);
	
	///【点灯】
	if((dispcnt.blink_sts == ON) || (is_signal == OFF))
	{
		////表示用受け渡しバッファに表示値格納
		com_value_lcd[0] = &com_value[0];
	}

	///【各計測種別毎に計測値をセットする。】
	switch(dispsts.meter.lcd.disp_num)
	{
		////現在値
		case PF_CURRENT:			
			///// 計測表示パターン1	(LIB.LCD.7)を実行する
			lcd_disp_measure_set( NULL,strtbl_unit[9], com_value_lcd[0],com_db[0], NULL);
			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( 0x07,strtbl_item[7],NULL,strtbl_value[0]);
			break;
		////最大値
		case PF_MAX:	
			///// 計測表示パターン1	(LIB.LCD.7)を実行する				
			lcd_disp_measure_set( NULL,strtbl_unit[9], com_value_lcd[0],com_db[0], pmaxtime);
			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( 0x07,strtbl_item[7],NULL,strtbl_value[3]);
			break;
		////その他
		default:
			break;
	}
//@[-11] 2014-10-25 追加(三並) start
	///LEAD/LAG 表示追加
	
	///【横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////【表示データが1】
		if (sign == PF_LEAD)
		{
			///// 文字列セット(Z.100)を実行する
//@[A109] 2015-01-14 変更(壬生) start
//@			str_set(2, 1, "LEAD", HANC, lcd_set.lcd1.directin, DIS_NORMAL);				// 半角"LEAD"
			str_set(1, 1, SET_PF_LEAD, HANC, lcd_set.lcd1.directin, DIS_NORMAL);		// 半角"LEAD"	
//@[A109] 2015-01-14 変更(壬生) end
		}
		////【表示データが2】
		else if (sign == PF_LAG)
		{
			///// 文字列セット(Z.100)を実行する
//@[A109] 2015-01-14 変更(壬生) start
//@			str_set(2, 1, "LAG", HANC, lcd_set.lcd1.directin, DIS_NORMAL);				// 半角"LAG"
			str_set(1, 1, SET_PF_LAG, HANC, lcd_set.lcd1.directin, DIS_NORMAL);			// 半角"LAG"
//@[A109] 2015-01-14 変更(壬生) end
		}
		////【その他】
		else
		{
			///// 無処理
		}
	}
	///【縦】
	else
	{
		////【表示データが1】
		if (sign == PF_LEAD)
		{
			///// 文字列セット(Z.100)を実行する
//@[A109] 2015-01-14 変更(壬生) start
//@			str_set(7, 3, "LEAD", HANC, lcd_set.lcd1.directin, DIS_NORMAL);				// 半角"LEAD"
			str_set(7, 2, SET_PF_LEAD, HANC, lcd_set.lcd1.directin, DIS_NORMAL);		// 半角"LEAD"
//@[A109] 2015-01-14 変更(壬生) end
		}
		////【表示データが2】
		else if (sign == PF_LAG)
		{
			///// 文字列セット(Z.100)を実行する
//@[A109] 2015-01-14 変更(壬生) start
//@			str_set(7, 3, "LAG", HANC, lcd_set.lcd1.directin, DIS_NORMAL);				// 半角"LAG"
			str_set(7, 2, SET_PF_LAG, HANC, lcd_set.lcd1.directin, DIS_NORMAL);			// 半角"LAG"
//@[A109] 2015-01-14 変更(壬生) end
		}
		////【その他】
		else
		{
			///// 無処理
		}
	}
//@[-11] 2014-10-25 追加(三並) end
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LCD画面表示（周波数）										
  ﾓｼﾞｭｰﾙ番号	: 1.1.4.21													
  機能 			: 周波数計測値のLCD表示を行う。								
  呼出し		: void set_lcd_HZ(void)										
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void set_lcd_HZ(void)
{
	uchar		is_signal = OFF;				///ローカルデータ： 点滅判定　初期値：点滅なし

	/// 周波数現在値を表示用データに変換 0.1Hz単位
	/// 表示値（周波数）※0.1Hz単位
	com_value[0] = d_meter.mdu.freq;
	/// 小数点位置（周波数）
	com_db[0] = 1;
	/// 表示用受け渡しバッファ(NULLで非表示)
	com_value_lcd[0] = NULL;

	///【45.0Hz及び65.0Hzの場合】
	if ((com_value[0] == 450) || (com_value[0] == 650))
	{
		////点滅表示
		is_signal = ON;
	}
	
	/// 点滅制御 (A.4)
	cntrl_blink(is_signal);

	/// 【点灯】
	if((dispcnt.blink_sts == ON) || (is_signal == OFF))
	{
		////表示用受け渡しバッファに表示値格納
		com_value_lcd[0] = &com_value[0];
	}
	/// 計測表示パターン1	(LIB.LCD.7)を実行する
	lcd_disp_measure_set( NULL,strtbl_unit[10], com_value_lcd[0],com_db[0], NULL);
	
	/// ガイド表示FSEL用(LIB.LCD.3)を実行する
	lcd_disp_guide( 0x07,strtbl_item[8],NULL,strtbl_value[0]);
}

/****************************************************************************
 * ﾓｼﾞｭｰﾙ名		: LCD画面表示（高調波電流：実効値）							*
 * ﾓｼﾞｭｰﾙ番号	: <1.1.4.22>												*
 * 機能 		: 1～N相総合高調波電流現在値、1～N相高調波電流現在値		*
 *				  （各次数）各計測値のLCD表示を行う。						*
 * 呼出し		: void set_lcd_HI_1(void)									*
 * 引数			: なし														*
 * 戻り値		: なし														*
 * 備考			: 相別の次数などの算出に画面番号/10を使用しているが			*
 *				  実際の堺は11画面となっている。							*
 *				  切り捨てにて問題は無いため、画面数変更時に統一する。		*
 ****************************************************************************/
void set_lcd_HI_1(void)
{
	uchar		is_signal[4];					///ローカルデータ： 点滅判定　初期値：点滅なし
	ushort		pole_max = 4;					///ローカルデータ： 極数　　　初期値：4
	ushort		i;
	
	/// 表示用データ確保領域クリア
	memset((uchar*)&com_value, 0, sizeof(long) << 2);
	memset(com_db, 0, 4);
	memset(is_signal, OFF, 4);

	/// 表示用受け渡しバッファ(NULLで非表示)初期化
	com_value_lcd[0] = NULL;
	com_value_lcd[1] = NULL;
	com_value_lcd[2] = NULL;
	com_value_lcd[3] = NULL;
	
	/// 【以下のいずれかの場合、N相の表示なしとする。
	///     ・設定値モニタデータ（ETR1（極数））=3の場合
	///     ・遮断器種別=”NF“以外で、かつCT定格電流が250以下の場合】
	if ((d_set_mon.etr.etr1.pole == POLE_3)
	 || ((d_set_mon.etr.etr1.btype != NF) && (d_set_mon.etr.etr1.ict <= CT_RATIO_250A)))
	{
		////極数を3にする
		pole_max = 3;
	}
	///【表示アイテムが 各相総合高調波現在値】
	if (dispsts.meter.lcd.disp_num == HI_A_ALL_CUR_TOTAL)
	{ 
		////Loop 1 start
		for (i = 0 ; i < pole_max; i++)
		{
			///// 表示データ変換（高調波電流）(A.12)を実行する
			chg_dspData_HI(d_meter.mdu.iah_data[i], &com_value[i], &com_db[i]);
			/////点滅判定（高調波電流）(A.18)を実行する
			is_signal[i] = chk_blink_HI(com_value[i], com_db[i]);
		}
		////Loop 1 end

	}
	/// 【表示アイテムが 1・2･3･N相総合高調波現在値のどれか】
	else if((dispsts.meter.lcd.disp_num == HI_A_1_CUR_TOTAL) ||
			(dispsts.meter.lcd.disp_num == HI_A_2_CUR_TOTAL) ||
			(dispsts.meter.lcd.disp_num == HI_A_3_CUR_TOTAL) ||
			(dispsts.meter.lcd.disp_num == HI_A_N_CUR_TOTAL) )
	{
		////【1相総合高調波現在値】
		if(dispsts.meter.lcd.disp_num == HI_A_1_CUR_TOTAL)
		{
			///// 表示データ変換（高調波電流）(A.12)を実行する
			chg_dspData_HI(d_meter.mdu.iah_data[0], &com_value[0], &com_db[0]);
			/////点滅判定（高調波電流）(A.18)を実行する
			is_signal[0] = chk_blink_HI(com_value[0], com_db[0]);
		}
		////【その他】
		else
		{
			///// 表示データ変換（高調波電流）(A.12)を実行する
			chg_dspData_HI(d_meter.mdu.iah_data[dispsts.meter.lcd.disp_num/10], &com_value[0], &com_db[0]);
			/////点滅判定（高調波電流）(A.18)を実行する
			is_signal[0] = chk_blink_HI(com_value[0], com_db[0]);
		}
		////極数を1にする
		pole_max = 1;
	}
	/// 【表示アイテムが 各相基本～各相19次高調波現在値】
	else if((dispsts.meter.lcd.disp_num >= HI_A_ALL_CUR_1ST) && 
			(dispsts.meter.lcd.disp_num <= HI_A_ALL_CUR_19TH) )
	{
		////Loop 2 start
		for (i = 0 ; i < pole_max; i++)
		{
			///// 表示データ変換（高調波電流）(A.12)を実行する
			chg_dspData_HI(d_meter.mdu.ih_data[i][dispsts.meter.lcd.disp_num-HI_A_ALL_CUR_1ST], &com_value[i], &com_db[i]);
			/////点滅判定（高調波電流）(A.18)を実行する
			is_signal[i] = chk_blink_HI(com_value[i], com_db[i]);
		}
		////Loop 2 end 
	}
	///【表示アイテムが 1相基本～1相19次高調波現在値 】
	else if((dispsts.meter.lcd.disp_num >= HI_A_1_CUR_1ST) && 
			(dispsts.meter.lcd.disp_num <= HI_A_1_CUR_19TH) )
	{
		//// 表示データ変換（高調波電流）(A.12)を実行する
		chg_dspData_HI(d_meter.mdu.ih_data[0][dispsts.meter.lcd.disp_num-HI_A_1_CUR_1ST], &com_value[0], &com_db[0]);
		////点滅判定（高調波電流）(A.18)を実行する
		is_signal[0] = chk_blink_HI(com_value[0], com_db[0]);
		////極数を1にする
		pole_max = 1;
	}
	///【表示アイテムが 2相基本～2相19次高調波現在値 】
	else if((dispsts.meter.lcd.disp_num >= HI_A_2_CUR_1ST) && 
			(dispsts.meter.lcd.disp_num <= HI_A_2_CUR_19TH) )
	{
		//// 表示データ変換（高調波電流）(A.12)を実行する
		chg_dspData_HI(d_meter.mdu.ih_data[1][dispsts.meter.lcd.disp_num-HI_A_2_CUR_1ST], &com_value[0], &com_db[0]);
		////点滅判定（高調波電流）(A.18)を実行する
		is_signal[0] = chk_blink_HI(com_value[0], com_db[0]);
		////極数を1にする
		pole_max = 1;
	}
	///【表示アイテムが 3相基本～3相19次高調波現在値 】
	else if((dispsts.meter.lcd.disp_num >= HI_A_3_CUR_1ST) && 
			(dispsts.meter.lcd.disp_num <= HI_A_3_CUR_19TH) )
	{
		//// 表示データ変換（高調波電流）(A.12)を実行する
		chg_dspData_HI(d_meter.mdu.ih_data[2][dispsts.meter.lcd.disp_num-HI_A_3_CUR_1ST], &com_value[0], &com_db[0]);
		////点滅判定（高調波電流）(A.18)を実行する
		is_signal[0] = chk_blink_HI(com_value[0], com_db[0]);
		////極数を1にする		
		pole_max = 1;
	}
	///【表示アイテムが N相基本～N相19次高調波現在値 】
	else if((dispsts.meter.lcd.disp_num >= HI_A_N_CUR_1ST) && 
			(dispsts.meter.lcd.disp_num <= HI_A_N_CUR_19TH) )
	{//N相x次高調波電流現在値(x次別)
		//// 表示データ変換（高調波電流）(A.12)を実行する
		chg_dspData_HI(d_meter.mdu.ih_data[3][dispsts.meter.lcd.disp_num-HI_A_N_CUR_1ST], &com_value[0], &com_db[0]);
		////点滅判定（高調波電流）(A.18)を実行する
		is_signal[0] = chk_blink_HI(com_value[0], com_db[0]);
		////極数を1にする
		pole_max = 1;
	}
	///【その他】
	else
	{ 
		//// return
		return;
	}
	
	/// 点滅制御 (A.4)
	cntrl_blink(is_signal[0] | is_signal[1] | is_signal[2] | is_signal[3]);
	
	/// Loop 3 start
	for (i = 0 ; i < pole_max; i++)
	{
		////【点灯】
		if ((dispcnt.blink_sts == ON) || (is_signal[i] == OFF))
		{
			/////表示用バッファへポインタをセットする。
			/////初期値にNULLとしており、ここでセットしない場合は、非表示となる。
			com_value_lcd[i] = &com_value[i];
		}
	}
	/// Loop 3 end

	///【各相総合高調波電流現在値】
	if (dispsts.meter.lcd.disp_num == HI_A_ALL_CUR_TOTAL)
	{ 
		//// 計測表示パターン3(LIB.LCD.9)を実行すること
		lcd_disp_measure_all_set(NULL, (uchar*)strtbl_unit[0], 1, com_value_lcd, com_db, pole_max);
		//// ガイド表示FSEL用(LIB.LCD.3)を実行する
		lcd_disp_guide( 0x07,strtbl_item[9],strtbl_phase[4],strtbl_value[4]);
//@ [D042] 2016-08-09 追加(三並) start
		//※VALUE項目表示追加
		////【横】
		if (lcd_set.lcd1.directin == SET_LCD_CORSS)
		{
			///// 文字列セット(Z.100)を実行する
			str_set(1, 1, strtbl_value_disp_HI[0], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	////// VALUE(Total)表示
		}
		////【縦】
		else
		{
			///// 文字列セット(Z.100)を実行する
			str_set(7, 3, strtbl_value_disp_HI[0], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	////// VALUE(Total)表示
		}
//@ [D042] 2016-08-09 追加(三並) end
	}
	///【各相総合高調波電流現在値(x次別)】
	else if((dispsts.meter.lcd.disp_num == HI_A_1_CUR_TOTAL) ||
			(dispsts.meter.lcd.disp_num == HI_A_2_CUR_TOTAL) ||
			(dispsts.meter.lcd.disp_num == HI_A_3_CUR_TOTAL) ||
			(dispsts.meter.lcd.disp_num == HI_A_N_CUR_TOTAL) )
	{
		////【表示アイテムが 1相総合高調波現在値】
		if(dispsts.meter.lcd.disp_num == HI_A_1_CUR_TOTAL)
		{
			///// 計測表示パターン1	(LIB.LCD.7)を実行する
			lcd_disp_measure_set(NULL, strtbl_unit[0], com_value_lcd[0], com_db[0], NULL);
			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( 0x07,strtbl_item[9],strtbl_phase[0],strtbl_value[4]);
//@ [D042] 2016-08-09 追加(三並) start
			//※PHASE、VALUE項目表示追加
			/////【横】
			if (lcd_set.lcd1.directin == SET_LCD_CORSS)
			{
				////// 文字列セット(Z.100)を実行する
				str_set(1, 1, strtbl_phase_disp_HI[0], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	/////// PHASE(HI1)表示
				////// 文字列セット(Z.100)を実行する
				str_set(1, 5, strtbl_value_disp_HI[0], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	/////// VALUE(Total)表示
			}
			/////【縦】
			else
			{
				////// 文字列セット(Z.100)を実行する
				str_set(7, 2, strtbl_phase_disp_HI[0], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	/////// PHASE(HI1)表示
				////// 文字列セット(Z.100)を実行する
				str_set(7, 3, strtbl_value_disp_HI[0], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	/////// VALUE(Total)表示
			}
//@ [D042] 2016-08-09 追加(三並) end
		}
		////【その他】
		else
		{
			///// 計測表示パターン1	(LIB.LCD.7)を実行する
			lcd_disp_measure_set(NULL, strtbl_unit[0], com_value_lcd[0], com_db[0], NULL);
			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( 0x07,strtbl_item[9],strtbl_phase[dispsts.meter.lcd.disp_num/10],strtbl_value[4]);
//@ [D042] 2016-08-09 追加(三並) start
			//※PHASE、VALUE項目表示追加
			/////【横】
			if (lcd_set.lcd1.directin == SET_LCD_CORSS)
			{
				////// 文字列セット(Z.100)を実行する
				str_set(1, 1, strtbl_phase_disp_HI[dispsts.meter.lcd.disp_num/10], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	/////// PHASE(HI2～HIN)表示
				////// 文字列セット(Z.100)を実行する
				str_set(1, 5, strtbl_value_disp_HI[0], HANC, lcd_set.lcd1.directin, DIS_NORMAL);								/////// VALUE(Total)表示
			}
			/////【縦】
			else
			{
				////// 文字列セット(Z.100)を実行する
				str_set(7, 2, strtbl_phase_disp_HI[dispsts.meter.lcd.disp_num/10], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	/////// PHASE(HI2～HIN)表示
				////// 文字列セット(Z.100)を実行する
				str_set(7, 3, strtbl_value_disp_HI[0], HANC, lcd_set.lcd1.directin, DIS_NORMAL);								/////// VALUE(Total)表示
			}
//@ [D042] 2016-08-09 追加(三並) end
		}
	}
	///【表示アイテムが 各相基本～各相19次高調波現在値 】
	else if((dispsts.meter.lcd.disp_num >= HI_A_ALL_CUR_1ST) && 
			(dispsts.meter.lcd.disp_num <= HI_A_ALL_CUR_19TH) )
	{
		//// 計測表示パターン3(LIB.LCD.9)を実行すること
		lcd_disp_measure_all_set(NULL, (uchar*)strtbl_unit[0], 1, com_value_lcd, com_db, pole_max);
		//// ガイド表示FSEL用(LIB.LCD.3)を実行する
		lcd_disp_guide( 0x07,strtbl_item[9],strtbl_phase[4],strtbl_value[dispsts.meter.lcd.disp_num - HI_A_ALL_CUR_1ST +5]);
//@ [D042] 2016-08-09 追加(三並) start
		//※VALUE項目表示追加
		//////【横】
		if (lcd_set.lcd1.directin == SET_LCD_CORSS)
		{
			/////// 文字列セット(Z.100)を実行する
			str_set(1, 1, strtbl_value_disp_HI[(dispsts.meter.lcd.disp_num - HI_A_ALL_CUR_TOTAL)], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	/////// VALUE(1st～19th)表示
		}
		//////【縦】
		else
		{
			/////// 文字列セット(Z.100)を実行する
			str_set(7, 3, strtbl_value_disp_HI[(dispsts.meter.lcd.disp_num - HI_A_ALL_CUR_TOTAL)], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	/////// VALUE(1st～19th)表示
		}
//@ [D042] 2016-08-09 追加(三並) end
	}
	///【表示アイテムが 1相基本～1相19次高調波現在値 】
	else if((dispsts.meter.lcd.disp_num >= HI_A_1_CUR_1ST) && 
			(dispsts.meter.lcd.disp_num <= HI_A_1_CUR_19TH) )
	{
		//// 計測表示パターン1	(LIB.LCD.7)を実行する
		lcd_disp_measure_set(NULL, strtbl_unit[0], com_value_lcd[0], com_db[0], NULL);
		//// ガイド表示FSEL用(LIB.LCD.3)を実行する
		lcd_disp_guide( 0x07,strtbl_item[9],strtbl_phase[0],strtbl_value[dispsts.meter.lcd.disp_num - HI_A_1_CUR_1ST +5]);
//@ [D042] 2016-08-09 追加(三並) start
		//※PHASE、VALUE項目表示追加
		////【横】
		if (lcd_set.lcd1.directin == SET_LCD_CORSS)
		{
			///// 文字列セット(Z.100)を実行する
			str_set(1, 1, strtbl_phase_disp_HI[0], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	////// PHASE(HI1)表示
			///// 文字列セット(Z.100)を実行する
			str_set(1, 5, strtbl_value_disp_HI[(dispsts.meter.lcd.disp_num - HI_A_1_CUR_TOTAL)], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	////// VALUE(1st～19th)表示
		}
		////【縦】
		else
		{
			///// 文字列セット(Z.100)を実行する
			str_set(7, 2, strtbl_phase_disp_HI[0], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	////// PHASE(HI1)表示
			///// 文字列セット(Z.100)を実行する
			str_set(7, 3, strtbl_value_disp_HI[(dispsts.meter.lcd.disp_num - HI_A_1_CUR_TOTAL)], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	////// VALUE(1st～19th)表示
		}
//@ [D042] 2016-08-09 追加(三並) end
	}
	///【表示アイテムが 2相基本～2相19次高調波現在値 】
	else if((dispsts.meter.lcd.disp_num >= HI_A_2_CUR_1ST) && 
			(dispsts.meter.lcd.disp_num <= HI_A_2_CUR_19TH) )
	{
		///// 計測表示パターン1	(LIB.LCD.7)を実行する
		lcd_disp_measure_set(NULL, strtbl_unit[0], com_value_lcd[0], com_db[0], NULL);
		//// ガイド表示FSEL用(LIB.LCD.3)を実行する
		lcd_disp_guide( 0x07,strtbl_item[9],strtbl_phase[1],strtbl_value[dispsts.meter.lcd.disp_num - HI_A_2_CUR_1ST +5]);
//@ [D042] 2016-08-09 追加(三並) start
		//※PHASE、VALUE項目表示追加
		////【横】
		if (lcd_set.lcd1.directin == SET_LCD_CORSS)
		{
			///// 文字列セット(Z.100)を実行する
			str_set(1, 1, strtbl_phase_disp_HI[1], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	////// PHASE(HI2)表示
			///// 文字列セット(Z.100)を実行する
			str_set(1, 5, strtbl_value_disp_HI[(dispsts.meter.lcd.disp_num - HI_A_2_CUR_TOTAL)], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	////// VALUE(1st～19th)表示
		}
		////【縦】
		else
		{
			///// 文字列セット(Z.100)を実行する
			str_set(7, 2, strtbl_phase_disp_HI[1], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	////// PHASE(HI2)表示
			///// 文字列セット(Z.100)を実行する
			str_set(7, 3, strtbl_value_disp_HI[(dispsts.meter.lcd.disp_num - HI_A_2_CUR_TOTAL)], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	////// VALUE(1st～19th)表示
		}
//@ [D042] 2016-08-09 追加(三並) end
	}
	///【表示アイテムが 3相基本～3相19次高調波現在値 】
	else if((dispsts.meter.lcd.disp_num >= HI_A_3_CUR_1ST) && 
			(dispsts.meter.lcd.disp_num <= HI_A_3_CUR_19TH) )
	{
		///// 計測表示パターン1	(LIB.LCD.7)を実行する
		lcd_disp_measure_set(NULL, strtbl_unit[0], com_value_lcd[0], com_db[0], NULL);
		//// ガイド表示FSEL用(LIB.LCD.3)を実行する
		lcd_disp_guide( 0x07,strtbl_item[9],strtbl_phase[2],strtbl_value[dispsts.meter.lcd.disp_num - HI_A_3_CUR_1ST +5]);
//@ [D042] 2016-08-09 追加(三並) start
		//※PHASE、VALUE項目表示追加
		////【横】
		if (lcd_set.lcd1.directin == SET_LCD_CORSS)
		{
			///// 文字列セット(Z.100)を実行する
			str_set(1, 1, strtbl_phase_disp_HI[2], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	////// PHASE(HI3)表示
			///// 文字列セット(Z.100)を実行する
			str_set(1, 5, strtbl_value_disp_HI[(dispsts.meter.lcd.disp_num - HI_A_3_CUR_TOTAL)], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	////// VALUE(1st～19th)表示
		}
		////【縦】
		else
		{
			///// 文字列セット(Z.100)を実行する
			str_set(7, 2, strtbl_phase_disp_HI[2], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	////// PHASE(HI3)表示
			///// 文字列セット(Z.100)を実行する
			str_set(7, 3, strtbl_value_disp_HI[(dispsts.meter.lcd.disp_num - HI_A_3_CUR_TOTAL)], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	////// VALUE(1st～19th)表示
		}
//@ [D042] 2016-08-09 追加(三並) end
	}
	///【表示アイテムが N相基本～N相19次高調波現在値 】
	else if((dispsts.meter.lcd.disp_num >= HI_A_N_CUR_1ST) && 
			(dispsts.meter.lcd.disp_num <= HI_A_N_CUR_19TH) )
	{
		///// 計測表示パターン1	(LIB.LCD.7)を実行する
		lcd_disp_measure_set(NULL, strtbl_unit[0], com_value_lcd[0], com_db[0], NULL);
		//// ガイド表示FSEL用(LIB.LCD.3)を実行する
		lcd_disp_guide( 0x07,strtbl_item[9],strtbl_phase[3],strtbl_value[dispsts.meter.lcd.disp_num - HI_A_N_CUR_1ST +5]);
//@ [D042] 2016-08-09 追加(三並) start
		//※PHASE、VALUE項目表示追加
		////【横】
		if (lcd_set.lcd1.directin == SET_LCD_CORSS)
		{
			///// 文字列セット(Z.100)を実行する
			str_set(1, 1, strtbl_phase_disp_HI[3], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	////// PHASE(HIN)表示
			///// 文字列セット(Z.100)を実行する
			str_set(1, 5, strtbl_value_disp_HI[(dispsts.meter.lcd.disp_num - HI_A_N_CUR_TOTAL)], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	////// VALUE(1st～19th)表示
		}
		////【縦】
		else
		{
			///// 文字列セット(Z.100)を実行する
			str_set(7, 2, strtbl_phase_disp_HI[3], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	////// PHASE(HIN)表示
			///// 文字列セット(Z.100)を実行する
			str_set(7, 3, strtbl_value_disp_HI[(dispsts.meter.lcd.disp_num - HI_A_N_CUR_TOTAL)], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	////// VALUE(1st～19th)表示
		}
//@ [D042] 2016-08-09 追加(三並) end
	}
	///【その他】
	else
	{
		////無処理
	}

}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LCD画面表示（高調波電流：含有率）							
  ﾓｼﾞｭｰﾙ番号	: 1.1.4.23													
  機能 			: 1～N相総合高調波電流現在値、1～N相高調波電流現在値		
 				  （各次数）の基本波電流現在値に対する含有率を算出し		
 				  LCD表示を行う。											
  呼出し		: void set_lcd_HI_2(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void set_lcd_HI_2(void)
{
	ushort		pole_max = 4;					///ローカルデータ： 極数　　　初期値：4
	ushort		percent;						///ローカルデータ： 含有率
	ushort		i;								///ローカルデータ： カウンタ

	/// 表示用データ確保領域クリア
	memset((uchar*)&com_value, 0, sizeof(long) << 2);
	memset(com_db, 0, 4);
	
	/// 表示用受け渡しバッファ(NULLで非表示)初期化
	com_value_lcd[0] = NULL;
	com_value_lcd[1] = NULL;
	com_value_lcd[2] = NULL;
	com_value_lcd[3] = NULL;
    
      
	/// 【以下のいずれかの場合、N相の表示なしとする。
	///     ・設定値モニタデータ（ETR1（極数））=3の場合
	///     ・遮断器種別=”NF“以外で、かつCT定格電流が250以下の場合】
	if ((d_set_mon.etr.etr1.pole == POLE_3)
	 || ((d_set_mon.etr.etr1.btype != NF) && (d_set_mon.etr.etr1.ict <= CT_RATIO_250A)))
	{
		////極数を3にする
		pole_max = 3;
	}
	///【表示アイテムが 各相総合高調波含有率現在値 】
	if (dispsts.meter.lcd.disp_num == HI_PCT_ALL_CUR_TOTAL)
	{ 
		////Loop 1 start
		for (i = 0 ; i < pole_max; i++)
		{
			/////含有率を0にする
			percent = 0;
			/////【1～N相高調波電流現在値 が 0以外】
			if (d_meter.mdu.ih_data[i][0] != 0)
			{
				////// 総合含有率を算出
				////// = (総合高調波電流現在値 ÷ 基本波電流現在値) × 1000
				percent = (ushort)(((double)d_meter.mdu.iah_data[i] / (double)d_meter.mdu.ih_data[i][0])
								  * (double)1000);
			}
			///// 表示データ変換（高調波電流）(A.12)を実行する
			chg_dspData_HIpct(percent, &com_value[i], &com_db[i]);
		}
		////Loop 1 end
	}
	///【表示アイテムが 1～N総合高調波含有率現在値 】
	else if((dispsts.meter.lcd.disp_num == HI_PCT_1_CUR_TOTAL) ||
			(dispsts.meter.lcd.disp_num == HI_PCT_2_CUR_TOTAL) ||
			(dispsts.meter.lcd.disp_num == HI_PCT_3_CUR_TOTAL) ||
			(dispsts.meter.lcd.disp_num == HI_PCT_N_CUR_TOTAL) )
	{
		////含有率を0にする
		percent = 0;
		////【表示アイテムが 1相総合高調波含有率現在値】
		if(dispsts.meter.lcd.disp_num == HI_PCT_1_CUR_TOTAL)
		{
			/////カウンタクリア
			i = 0;
		}
		////【その他】
		else
		{
			/////カウンタに 1相総合高調波含有率現在値/10 を代入
			i = dispsts.meter.lcd.disp_num/10;
		}
		////【1～N相高調波電流現在値 が 0以外】
		if (d_meter.mdu.ih_data[i][0] != 0)
		{
			///// 総合含有率を算出
			///// = (総合高調波電流現在値 ÷ 基本波電流現在値) × 1000
			percent = (ushort)(((double)d_meter.mdu.iah_data[i] / (double)d_meter.mdu.ih_data[i][0])
							  * (double)1000);
		}
		//// 表示データ変換（高調波電流）(A.12)を実行する
		chg_dspData_HIpct(percent, &com_value[0], &com_db[0]);
		////極数を1にする
		pole_max = 1;
	}
	///【表示アイテムが 各相x次高調波含有率現在値 】
	else if((dispsts.meter.lcd.disp_num >= HI_PCT_ALL_CUR_1ST) && 
			(dispsts.meter.lcd.disp_num <= HI_PCT_ALL_CUR_19TH) )
	{
		// 1～N相各次含有率を表示用データに変換
		////Loop 2 start
		for (i = 0 ; i < pole_max; i++)
		{
			////含有率を0にする
			percent = 0;
			/////【1～N相高調波電流現在値 が 0以外】
			if (d_meter.mdu.ih_data[i][0] != 0)
			{
				////// 各次含有率を算出
				////// = (各次高調波電流現在値 ÷ 基本波電流現在値) × 1000
				percent = (ushort)(((double)d_meter.mdu.ih_data[i][dispsts.meter.lcd.disp_num-HI_PCT_ALL_CUR_1ST] /
									(double)d_meter.mdu.ih_data[i][0])
								  * (double)1000);
			}
			///// 表示データ変換（高調波電流）(A.12)を実行する
			chg_dspData_HIpct(percent, &com_value[i], &com_db[i]);
		}
		////Loop 2 end
	}
	/// 【表示アイテムが 1相x次高調波含有率現在値】
	else if((dispsts.meter.lcd.disp_num >= HI_PCT_1_CUR_1ST) && 
			(dispsts.meter.lcd.disp_num <= HI_PCT_1_CUR_19TH) )
	{
		///含有率を0にする
		percent = 0;
		////【1～N相高調波電流現在値 が 0以外】
		if (d_meter.mdu.ih_data[0][0] != 0)
		{
			///// 各次含有率を算出
			///// = (各次高調波電流現在値 ÷ 基本波電流現在値) × 1000
			percent = (ushort)(((double)d_meter.mdu.ih_data[0][dispsts.meter.lcd.disp_num-HI_PCT_1_CUR_1ST] /
								(double)d_meter.mdu.ih_data[0][0])
							  * (double)1000);
		}
		//// 表示データ変換（高調波電流）(A.12)を実行する
		chg_dspData_HIpct(percent, &com_value[0], &com_db[0]);
		////極数を1にする
		pole_max = 1;
	}
	/// 【表示アイテムが 2相x次高調波含有率現在値】
	else if((dispsts.meter.lcd.disp_num >= HI_PCT_2_CUR_1ST) && 
			(dispsts.meter.lcd.disp_num <= HI_PCT_2_CUR_19TH) )
	{
		///含有率を0にする
		percent = 0;
		////【1～N相高調波電流現在値 が 0以外】
		if (d_meter.mdu.ih_data[1][0] != 0)
		{
			///// 各次含有率を算出
			///// = (各次高調波電流現在値 ÷ 基本波電流現在値) × 1000
			percent = (ushort)(((double)d_meter.mdu.ih_data[1][dispsts.meter.lcd.disp_num-HI_PCT_2_CUR_1ST] /
								(double)d_meter.mdu.ih_data[1][0])
							  * (double)1000);
		}
		//// 表示データ変換（高調波電流）(A.12)を実行する
		chg_dspData_HIpct(percent, &com_value[0], &com_db[0]);
		////極数を1にする
		pole_max = 1;
	}
	/// 【表示アイテムが 3相x次高調波含有率現在値】	
	else if((dispsts.meter.lcd.disp_num >= HI_PCT_3_CUR_1ST) && 
			(dispsts.meter.lcd.disp_num <= HI_PCT_3_CUR_19TH) )
	{
		///含有率を0にする
		percent = 0;
		////【1～N相高調波電流現在値 が 0以外】
		if (d_meter.mdu.ih_data[2][0] != 0)
		{
			// 各次含有率を算出
			// = (各次高調波電流現在値 ÷ 基本波電流現在値) × 1000
			percent = (ushort)(((double)d_meter.mdu.ih_data[2][dispsts.meter.lcd.disp_num-HI_PCT_3_CUR_1ST] /
								(double)d_meter.mdu.ih_data[2][0])
							  * (double)1000);
		}
		//// 表示データ変換（高調波電流）(A.12)を実行する
		chg_dspData_HIpct(percent, &com_value[0], &com_db[0]);
		////極数を1にする
		pole_max = 1;
	}
	/// 【表示アイテムが N相x次高調波含有率現在値】	
	else if((dispsts.meter.lcd.disp_num >= HI_PCT_N_CUR_1ST) && 
			(dispsts.meter.lcd.disp_num <= HI_PCT_N_CUR_19TH) )
	{
		///含有率を0にする
		percent = 0;
		////【1～N相高調波電流現在値 が 0以外】
		if (d_meter.mdu.ih_data[3][0] != 0)
		{
			// 各次含有率を算出
			// = (各次高調波電流現在値 ÷ 基本波電流現在値) × 1000
			percent = (ushort)(((double)d_meter.mdu.ih_data[3][dispsts.meter.lcd.disp_num-HI_PCT_N_CUR_1ST] /
								(double)d_meter.mdu.ih_data[3][0])
							  * (double)1000);
		}
		//// 表示データ変換（高調波電流）(A.12)を実行する
		chg_dspData_HIpct(percent, &com_value[0], &com_db[0]);
		////極数を1にする
		pole_max = 1;
	}
	///【その他】 
	else
	{ 
		////return
		return;
	}
	///Loop 3 start
	for (i = 0 ; i < pole_max; i++)
	{
		////表示用バッファへポインタをセットする。
		com_value_lcd[i] = &com_value[i];
	}
	///Loop 3 end

	/// 【表示アイテムが 各相総合高調波含有率現在値】
	if (dispsts.meter.lcd.disp_num == HI_PCT_ALL_CUR_TOTAL)
	{ 
		//// 計測表示パターン3(LIB.LCD.9)を実行すること
		lcd_disp_measure_all_set(NULL, (uchar*)strtbl_unit[9], 1, com_value_lcd, com_db, pole_max);
//@ [D035] 2016-07-15 変更(香川)start
//@		//// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@		lcd_disp_guide( 0x07,strtbl_item[10],strtbl_phase[4],strtbl_value[4]);
		//// ガイド表示FSEL用(LIB.LCD.3)を実行する
		lcd_disp_guide( 0x07,strtbl_item[10],strtbl_phase[4],METER_STR_HI_PCT_TOTAL);
//@ [D035] 2016-07-15 変更(香川)end
//@ [D042] 2016-08-09 追加(三並) start
		//※VALUE項目表示追加
		////【横】
		if (lcd_set.lcd1.directin == SET_LCD_CORSS)
		{
			///// 文字列セット(Z.100)を実行する
			str_set(1, 1, strtbl_value_disp_HI_PCT, HANC, lcd_set.lcd1.directin, DIS_NORMAL);	////// VALUE(THD)表示
		}
		////【縦】
		else
		{
			///// 文字列セット(Z.100)を実行する
			str_set(7, 3, strtbl_value_disp_HI_PCT, HANC, lcd_set.lcd1.directin, DIS_NORMAL);	////// VALUE(THD)表示
		}
//@ [D042] 2016-08-09 追加(三並) end
	}
	///【表示アイテムが 1～N総合高調波含有率現在値 】
	else if((dispsts.meter.lcd.disp_num == HI_PCT_1_CUR_TOTAL) ||
			(dispsts.meter.lcd.disp_num == HI_PCT_2_CUR_TOTAL) ||
			(dispsts.meter.lcd.disp_num == HI_PCT_3_CUR_TOTAL) ||
			(dispsts.meter.lcd.disp_num == HI_PCT_N_CUR_TOTAL) )
	{
		//// 【表示アイテムが 1相総合高調波含有率現在値】	
		if(dispsts.meter.lcd.disp_num == HI_PCT_1_CUR_TOTAL)
		{
			///// 計測表示パターン1	(LIB.LCD.7)を実行する
			lcd_disp_measure_set(NULL, strtbl_unit[9], com_value_lcd[0], com_db[0], NULL);
//@ [D035] 2016-07-15 変更(香川)start
//@			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@			lcd_disp_guide( 0x07,strtbl_item[10],strtbl_phase[0],strtbl_value[4]);
			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( 0x07,strtbl_item[10],strtbl_phase[0],METER_STR_HI_PCT_TOTAL);
//@ [D035] 2016-07-15 変更(香川)end
//@ [D042] 2016-08-09 追加(三並) start
			//※PHASE、VALUE項目表示追加
			/////【横】
			if (lcd_set.lcd1.directin == SET_LCD_CORSS)
			{
				////// 文字列セット(Z.100)を実行する
				str_set(1, 1, strtbl_phase_disp_HI[0], HANC, lcd_set.lcd1.directin, DIS_NORMAL);		/////// PHASE(HI1)表示
				////// 文字列セット(Z.100)を実行する
				str_set(1, 5, strtbl_value_disp_HI_PCT, HANC, lcd_set.lcd1.directin, DIS_NORMAL);	/////// VALUE(THD)表示
			}
			/////【縦】
			else
			{
				////// 文字列セット(Z.100)を実行する
				str_set(7, 2, strtbl_phase_disp_HI[0], HANC, lcd_set.lcd1.directin, DIS_NORMAL);		/////// PHASE(HI1)表示
				////// 文字列セット(Z.100)を実行する
				str_set(7, 3, strtbl_value_disp_HI_PCT, HANC, lcd_set.lcd1.directin, DIS_NORMAL);	/////// VALUE(THD)表示
			}
//@ [D042] 2016-08-09 追加(三並) end
		}
		////【その他】
		else
		{
			///// 計測表示パターン1	(LIB.LCD.7)を実行する
			lcd_disp_measure_set(NULL, strtbl_unit[9], com_value_lcd[0], com_db[0], NULL);
//@ [D035] 2016-07-15 変更(香川)start
//@			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@			lcd_disp_guide( 0x07,strtbl_item[10],strtbl_phase[dispsts.meter.lcd.disp_num/10],strtbl_value[4]);
			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( 0x07,strtbl_item[10],strtbl_phase[dispsts.meter.lcd.disp_num/10],METER_STR_HI_PCT_TOTAL);
//@ [D035] 2016-07-15 変更(香川)end
//@ [D042] 2016-08-09 追加(三並) start
			//※PHASE、VALUE項目表示追加
			/////【横】
			if (lcd_set.lcd1.directin == SET_LCD_CORSS)
			{
				////// 文字列セット(Z.100)を実行する
				str_set(1, 1, strtbl_phase_disp_HI[dispsts.meter.lcd.disp_num/10], HANC, lcd_set.lcd1.directin, DIS_NORMAL);		/////// PHASE(HI2～HIN)表示
				////// 文字列セット(Z.100)を実行する
				str_set(1, 5, strtbl_value_disp_HI_PCT, HANC, lcd_set.lcd1.directin, DIS_NORMAL);								/////// VALUE(THD)表示
			}
			/////【縦】
			else
			{
				////// 文字列セット(Z.100)を実行する
				str_set(7, 2, strtbl_phase_disp_HI[dispsts.meter.lcd.disp_num/10], HANC, lcd_set.lcd1.directin, DIS_NORMAL);		/////// PHASE(HI2～HIN)表示
				////// 文字列セット(Z.100)を実行する
				str_set(7, 3, strtbl_value_disp_HI_PCT, HANC, lcd_set.lcd1.directin, DIS_NORMAL);								/////// VALUE(THD)表示
			}
//@ [D042] 2016-08-09 追加(三並) end
		}
	}
	///【表示アイテムが 各相x次高調波電流現在値 】
	else if((dispsts.meter.lcd.disp_num >= HI_PCT_ALL_CUR_1ST) && 
			(dispsts.meter.lcd.disp_num <= HI_PCT_ALL_CUR_19TH) )
	{
		//// 計測表示パターン3(LIB.LCD.9)を実行すること
		lcd_disp_measure_all_set(NULL, (uchar*)strtbl_unit[9], 1, com_value_lcd, com_db, pole_max);
		///// ガイド表示FSEL用(LIB.LCD.3)を実行する
		lcd_disp_guide( 0x07,strtbl_item[10],strtbl_phase[4],strtbl_value[dispsts.meter.lcd.disp_num - HI_PCT_ALL_CUR_1ST +5]);
//@ [D042] 2016-08-09 追加(三並) start
		//※VALUE項目表示追加
		////【横】
		if (lcd_set.lcd1.directin == SET_LCD_CORSS)
		{
			///// 文字列セット(Z.100)を実行する
			str_set(1, 1, strtbl_value_disp_HI[(dispsts.meter.lcd.disp_num - HI_PCT_ALL_CUR_TOTAL)], HANC, lcd_set.lcd1.directin, DIS_NORMAL);		////// VALUE(1st～19th)表示
		}
		////【縦】
		else
		{
			///// 文字列セット(Z.100)を実行する
			str_set(7, 3, strtbl_value_disp_HI[(dispsts.meter.lcd.disp_num - HI_PCT_ALL_CUR_TOTAL)], HANC, lcd_set.lcd1.directin, DIS_NORMAL);		////// VALUE(1st～19th)表示
		}
//@ [D042] 2016-08-09 追加(三並) end
	}
	///【表示アイテムが 1相x次高調波電流現在値(x次別) 】
	else if((dispsts.meter.lcd.disp_num >= HI_PCT_1_CUR_1ST) && 
			(dispsts.meter.lcd.disp_num <= HI_PCT_1_CUR_19TH) )
	{
		//// 計測表示パターン1	(LIB.LCD.7)を実行する
		lcd_disp_measure_set(NULL, strtbl_unit[9], com_value_lcd[0], com_db[0], NULL);
		//// ガイド表示FSEL用(LIB.LCD.3)を実行する
		lcd_disp_guide( 0x07,strtbl_item[10],strtbl_phase[0],strtbl_value[dispsts.meter.lcd.disp_num - HI_PCT_1_CUR_1ST +5]);
//@ [D042] 2016-08-09 追加(三並) start
		//※PHASE、VALUE項目表示追加
		////【横】
		if (lcd_set.lcd1.directin == SET_LCD_CORSS)
		{
			///// 文字列セット(Z.100)を実行する
			str_set(1, 1, strtbl_phase_disp_HI[0], HANC, lcd_set.lcd1.directin, DIS_NORMAL);															////// PHASE(HI1)表示
			///// 文字列セット(Z.100)を実行する
			str_set(1, 5, strtbl_value_disp_HI[(dispsts.meter.lcd.disp_num - HI_PCT_1_CUR_TOTAL)], HANC, lcd_set.lcd1.directin, DIS_NORMAL);		////// VALUE(1st～19th)表示
		}
		////【縦】
		else
		{
			///// 文字列セット(Z.100)を実行する
			str_set(7, 2, strtbl_phase_disp_HI[0], HANC, lcd_set.lcd1.directin, DIS_NORMAL);															////// PHASE(HI1)表示
			///// 文字列セット(Z.100)を実行する
			str_set(7, 3, strtbl_value_disp_HI[(dispsts.meter.lcd.disp_num - HI_PCT_1_CUR_TOTAL)], HANC, lcd_set.lcd1.directin, DIS_NORMAL);		////// VALUE(1st～19th)表示
		}
//@ [D042] 2016-08-09 追加(三並) end
	}
	///【表示アイテムが 2相x次高調波電流現在値(x次別) 】
	else if((dispsts.meter.lcd.disp_num >= HI_PCT_2_CUR_1ST) && 
			(dispsts.meter.lcd.disp_num <= HI_PCT_2_CUR_19TH) )
	{
		///// 計測表示パターン1	(LIB.LCD.7)を実行する
		lcd_disp_measure_set(NULL, strtbl_unit[9], com_value_lcd[0], com_db[0], NULL);
		///// ガイド表示FSEL用(LIB.LCD.3)を実行する
		lcd_disp_guide( 0x07,strtbl_item[10],strtbl_phase[1],strtbl_value[dispsts.meter.lcd.disp_num - HI_PCT_2_CUR_1ST +5]);
//@ [D042] 2016-08-09 追加(三並) start
		//※PHASE、VALUE項目表示追加
		////【横】
		if (lcd_set.lcd1.directin == SET_LCD_CORSS)
		{
			///// 文字列セット(Z.100)を実行する
			str_set(1, 1, strtbl_phase_disp_HI[1], HANC, lcd_set.lcd1.directin, DIS_NORMAL);															////// PHASE(HI2)表示
			///// 文字列セット(Z.100)を実行する
			str_set(1, 5, strtbl_value_disp_HI[(dispsts.meter.lcd.disp_num - HI_PCT_2_CUR_TOTAL)], HANC, lcd_set.lcd1.directin, DIS_NORMAL);		////// VALUE(1st～19th)表示
		}
		////【縦】
		else
		{
			///// 文字列セット(Z.100)を実行する
			str_set(7, 2, strtbl_phase_disp_HI[1], HANC, lcd_set.lcd1.directin, DIS_NORMAL);															////// PHASE(HI2)表示
			///// 文字列セット(Z.100)を実行する
			str_set(7, 3, strtbl_value_disp_HI[(dispsts.meter.lcd.disp_num - HI_PCT_2_CUR_TOTAL)], HANC, lcd_set.lcd1.directin, DIS_NORMAL);		////// VALUE(1st～19th)表示
		}
//@ [D042] 2016-08-09 追加(三並) end
	}
	///【表示アイテムが 3相x次高調波電流現在値(x次別) 】
	else if((dispsts.meter.lcd.disp_num >= HI_PCT_3_CUR_1ST) && 
			(dispsts.meter.lcd.disp_num <= HI_PCT_3_CUR_19TH) )
	{
		///// 計測表示パターン1	(LIB.LCD.7)を実行する
		lcd_disp_measure_set(NULL, strtbl_unit[9], com_value_lcd[0], com_db[0], NULL);
		///// ガイド表示FSEL用(LIB.LCD.3)を実行する
		lcd_disp_guide( 0x07,strtbl_item[10],strtbl_phase[2],strtbl_value[dispsts.meter.lcd.disp_num - HI_PCT_3_CUR_1ST +5]);
//@ [D042] 2016-08-09 追加(三並) start
		//※PHASE、VALUE項目表示追加
		////【横】
		if (lcd_set.lcd1.directin == SET_LCD_CORSS)
		{
			///// 文字列セット(Z.100)を実行する
			str_set(1, 1, strtbl_phase_disp_HI[2], HANC, lcd_set.lcd1.directin, DIS_NORMAL);															////// PHASE(HI3)表示
			///// 文字列セット(Z.100)を実行する
			str_set(1, 5, strtbl_value_disp_HI[(dispsts.meter.lcd.disp_num - HI_PCT_3_CUR_TOTAL)], HANC, lcd_set.lcd1.directin, DIS_NORMAL);		////// VALUE(1st～19th)表示
		}
		////【縦】
		else
		{
			///// 文字列セット(Z.100)を実行する
			str_set(7, 2, strtbl_phase_disp_HI[2], HANC, lcd_set.lcd1.directin, DIS_NORMAL);															////// PHASE(HI3)表示
			///// 文字列セット(Z.100)を実行する
			str_set(7, 3, strtbl_value_disp_HI[(dispsts.meter.lcd.disp_num - HI_PCT_3_CUR_TOTAL)], HANC, lcd_set.lcd1.directin, DIS_NORMAL);		////// VALUE(1st～19th)表示
		}
//@ [D042] 2016-08-09 追加(三並) end
	}
	///【表示アイテムが N相x次高調波電流現在値(x次別) 】
	else if((dispsts.meter.lcd.disp_num >= HI_PCT_N_CUR_1ST) && 
			(dispsts.meter.lcd.disp_num <= HI_PCT_N_CUR_19TH) )
	{
		///// 計測表示パターン1	(LIB.LCD.7)を実行する
		lcd_disp_measure_set(NULL, strtbl_unit[9], com_value_lcd[0], com_db[0], NULL);
		///// ガイド表示FSEL用(LIB.LCD.3)を実行する
		lcd_disp_guide( 0x07,strtbl_item[10],strtbl_phase[3],strtbl_value[dispsts.meter.lcd.disp_num - HI_PCT_N_CUR_1ST +5]);
//@ [D042] 2016-08-09 追加(三並) start
		//※PHASE、VALUE項目表示追加
		////【横】
		if (lcd_set.lcd1.directin == SET_LCD_CORSS)
		{
			///// 文字列セット(Z.100)を実行する
			str_set(1, 1, strtbl_phase_disp_HI[3], HANC, lcd_set.lcd1.directin, DIS_NORMAL);															////// PHASE(HIN)表示
			///// 文字列セット(Z.100)を実行する
			str_set(1, 5, strtbl_value_disp_HI[(dispsts.meter.lcd.disp_num - HI_PCT_N_CUR_TOTAL)], HANC, lcd_set.lcd1.directin, DIS_NORMAL);		////// VALUE(1st～19th)表示
		}
		////【縦】
		else
		{
			///// 文字列セット(Z.100)を実行する
			str_set(7, 2, strtbl_phase_disp_HI[3], HANC, lcd_set.lcd1.directin, DIS_NORMAL);															////// PHASE(HIN)表示
			///// 文字列セット(Z.100)を実行する
			str_set(7, 3, strtbl_value_disp_HI[(dispsts.meter.lcd.disp_num - HI_PCT_N_CUR_TOTAL)], HANC, lcd_set.lcd1.directin, DIS_NORMAL);		////// VALUE(1st～19th)表示
		}
//@ [D042] 2016-08-09 追加(三並) end
	}
	///【その他】
	else
	{
		////無処理
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LCD画面表示（高調波電流：最大値）							
  ﾓｼﾞｭｰﾙ番号	: 1.1.4.24>													
  機能 			: 基本波電流最大値、各次高調波電流最大値各計測値のLCD表示を	
 				  行う。													
  呼出し		: void set_lcd_HI_MAX(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void set_lcd_HI_MAX(void)
{
	uchar		is_signal = OFF;				///ローカルデータ： 点滅判定　初期値：点滅なし
	ushort		himax = 0;						///ローカルデータ： n次高調波電流最大値　データ
	TIME_DATA	*pmaxtime = &dummy_time;		///ローカルデータ： n次高調波電流最大値　発生時刻
    
	/// 表示用データ確保領域クリア
	/// 表示値（高調波電流)
	com_value[0] = 0;
	/// 小数点位置（高調波電流）
	com_db[0] = 0;
	/// 表示用受け渡しバッファ(NULLで非表示)初期化
	com_value_lcd[0] = NULL;
    
	/// 各次高調波電流最大値を表示用データに変換
	/// 表示データ変換（高調波電流）<A.12>、点滅判定（高調波電流）<A.18>
	himax = *(pmdumax_HI_ptr_tbl[dispsts.meter.lcd.disp_num].pData);
	/// 表示データ変換（高調波電流）(A.12)を実行する
	chg_dspData_HI(himax, &com_value[0], &com_db[0]);
	///点滅判定（高調波電流）(A.18)を実行する
	is_signal = chk_blink_HI(com_value[0], com_db[0]);
	/// 発生時刻取得
	pmaxtime = pmdumax_HI_ptr_tbl[dispsts.meter.lcd.disp_num].pTime;
	
	/// 点滅制御 (A.4)
	cntrl_blink(is_signal);
	
	///【点灯】
	if((dispcnt.blink_sts == ON) || (is_signal == OFF))
	{
		////表示用受け渡しバッファに表示値格納
		com_value_lcd[0] = &com_value[0];
	}
	/// 計測表示パターン1	(LIB.LCD.7)を実行する
	lcd_disp_measure_set( NULL,strtbl_unit[0], com_value_lcd[0],com_db[0], pmaxtime);
	/// ガイド表示FSEL用(LIB.LCD.3)を実行する
	lcd_disp_guide( 0x07,strtbl_item[9],NULL,strtbl_value[dispsts.meter.lcd.disp_num+16]);
//@ [D042] 2016-08-09 追加(三並) start
	//※VALUE項目表示追加
	/////【横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////// 文字列セット(Z.100)を実行する
		str_set(1, 1, strtbl_value_disp_HI_max[dispsts.meter.lcd.disp_num], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	/////// VALUE(M1st～M19th)表示
	}
	/////【縦】
	else
	{
		////// 文字列セット(Z.100)を実行する
		str_set(7, 3, strtbl_value_disp_HI_max[dispsts.meter.lcd.disp_num], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	/////// VALUE(M1st～M19th)表示
	}
//@ [D042] 2016-08-09 追加(三並) end
}

/****************************************************************************
 * ﾓｼﾞｭｰﾙ名		: LCD画面表示（高調波電流：デマンド値）						*
 * ﾓｼﾞｭｰﾙ番号	: <1.1.4.25>												*
 * 機能 		: 1～N相総合高調波電流デマンド現在値、総合高調波電流デマンド*
 *				  最大値各計測値のLCD表示を行う。							*
 * 呼出し		: void set_lcd_HI_DEMD(void)								*
 * 引数			: なし														*
 * 戻り値		: なし														*
 * 備考			:															*
 ****************************************************************************/
void set_lcd_HI_DEMD(void)
{
	TIME_DATA	*pmaxtime = &dummy_time;		///ローカルデータ： 高調波電流デマンド最大値　発生時刻
	uchar		is_signal[4];					///ローカルデータ： 点滅判定　初期値：点滅なし
	ushort		pole_max = 4;					///ローカルデータ： 極数　　　初期値：4
	ushort		i;								///ローカルデータ： カウンタ
//@ [B026] 2015-02-19 追加(三並)start
	uchar		*pdmtm = NULL;					/// ローカルデータ：デマンド時限　表示文字
//@ [B026] 2015-02-19 追加(三並)end
   
	/// 表示用データ確保領域クリア
	/// 表示値（高調波電流）
	memset((uchar*)&com_value, 0, sizeof(long) << 2);
	/// 小数点位置（高調波電流）
	memset(com_db, 0, 4);
	memset(is_signal, OFF, 4);

	/// 表示用受け渡しバッファ(NULLで非表示)初期化
	com_value_lcd[0] = NULL;
	com_value_lcd[1] = NULL;
	com_value_lcd[2] = NULL;
	com_value_lcd[3] = NULL;    
    
	/// 【以下のいずれかの場合、N相の表示なしとする。
	///     ・設定値モニタデータ（ETR1（極数））=3の場合
	///     ・遮断器種別=”NF“以外で、かつCT定格電流が250以下の場合】
	if ((d_set_mon.etr.etr1.pole == POLE_3)
	 || ((d_set_mon.etr.etr1.btype != NF) && (d_set_mon.etr.etr1.ict <= CT_RATIO_250A)))
	{
		////極数を3にする
		pole_max = 3;
	}
	///【表示アイテムが N相高調波(総合)デマンド値以下 または 各相高調波(総合)デマンド値】
	if ((dispsts.meter.lcd.disp_num <= HI_A_N_DMD) || (dispsts.meter.lcd.disp_num == HI_A_ALL_DMD))
	{
		///Loop 1 start
		for (i = 0 ; i < pole_max; i++)
		{
			///// 表示データ変換（高調波電流）(A.12)を実行する
			chg_dspData_HI(d_meter.mdu.iahd_data[i], &com_value[i], &com_db[i]);
			/////点滅判定（高調波電流）(A.18)を実行する
			is_signal[i] = chk_blink_HI(com_value[i], com_db[i]);
		}
		///Loop 1 end
	}
	///【その他】
	else
	{
		///// 表示データ変換（高調波電流）(A.12)を実行する
		chg_dspData_HI(d_meter.mdu_max.iah_max.data, &com_value[0], &com_db[0]);
		////点滅判定（高調波電流）(A.18)を実行する
		is_signal[0] = chk_blink_HI(com_value[0], com_db[0]);
		/// 発生時刻取得
		pmaxtime = &d_meter.mdu_max.iah_max.time;
		///極数を1にする
		pole_max = 1;
	}
//@ [B026] 2015-02-19 追加(三並)start
	/// 表示文字取得（デマンド時限）(A.6)
	pdmtm = (uchar *)get_dspData_DM();
//@ [B026] 2015-02-19 追加(三並)end

	/// 点滅制御 (A.4)
	cntrl_blink(is_signal[0] | is_signal[1] | is_signal[2] | is_signal[3]);

	///Loop 2 start
	for (i = 0 ; i < pole_max; i++)
	{
		////【点灯】
		if ((dispcnt.blink_sts == ON) || (is_signal[i] == OFF))
		{
			/////点灯時は、表示用バッファへポインタをセットする。
			/////初期値にNULLとしており、ここでセットしない場合は、非表示となる。
			com_value_lcd[i] = &com_value[i];
		}
	}
	///Loop 2 end

	///【各計測種別毎に計測値をセットする。】
	switch(dispsts.meter.lcd.disp_num)
	{
		////1相高調波(総合)デマンド値または
		case HI_A_1_DMD:		
		////2相高調波(総合)デマンド値または
		case HI_A_2_DMD:		
		////3相高調波(総合)デマンド値または
		case HI_A_3_DMD:		
		////N相高調波(総合)デマンド値の時
		case HI_A_N_DMD:		
			///// 計測表示パターン1	(LIB.LCD.7)を実行する
//@ [B026] 2015-02-19 変更(三並)start
//@			lcd_disp_measure_set(NULL, strtbl_unit[0], com_value_lcd[dispsts.meter.lcd.disp_num], com_db[dispsts.meter.lcd.disp_num], NULL);
			lcd_disp_measure_set(pdmtm, strtbl_unit[0], com_value_lcd[dispsts.meter.lcd.disp_num], com_db[dispsts.meter.lcd.disp_num], NULL);
//@ [B026] 2015-02-19 変更(三並)end
			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( 0x07,strtbl_item[9],strtbl_phase[dispsts.meter.lcd.disp_num],strtbl_value[1]);
//@ [D042] 2016-08-09 追加(三並) start
			//※PHASE項目表示追加
			/////【横】
			if (lcd_set.lcd1.directin == SET_LCD_CORSS)
			{
				////// 文字列セット(Z.100)を実行する
				str_set(1, 1, strtbl_phase_disp_HI[dispsts.meter.lcd.disp_num], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	/////// PHASE(HI1～HIN)表示
			}
			/////【縦】
			else
			{
				////// 文字列セット(Z.100)を実行する
				str_set(7, 2, strtbl_phase_disp_HI[dispsts.meter.lcd.disp_num], HANC, lcd_set.lcd1.directin, DIS_NORMAL);	/////// PHASE(HI1～HIN)表示
			}
//@ [D042] 2016-08-09 追加(三並) end
			break;
		////各相高調波(総合)デマンド値
		case HI_A_ALL_DMD:		
			///// 計測表示パターン3(LIB.LCD.9)を実行すること
//@ [B026] 2015-02-19 変更(三並)start
//@			lcd_disp_measure_all_set(NULL, (uchar*)strtbl_unit[0], 1, com_value_lcd, com_db, pole_max);
			lcd_disp_measure_all_set(pdmtm, (uchar*)strtbl_unit[0], 1, com_value_lcd, com_db, pole_max);
//@ [B026] 2015-02-19 変更(三並)end
			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( 0x07,strtbl_item[9],strtbl_phase[4],strtbl_value[1]);
			break;
		////全相高調波(総合)デマンド最大値
		case HI_A_DMD_MAX:	
			///// 計測表示パターン1	(LIB.LCD.7)を実行する
//@ [B026] 2015-02-19 変更(三並)start
//@			lcd_disp_measure_set(NULL, strtbl_unit[0], com_value_lcd[0], com_db[0], pmaxtime);
			lcd_disp_measure_set(pdmtm, strtbl_unit[0], com_value_lcd[0], com_db[0], pmaxtime);
//@ [B026] 2015-02-19 変更(三並)end
			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( 0x07,strtbl_item[9],NULL,strtbl_value[2]);
			break;
		////【その他】
		default:
			break;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LCD画面表示（無効電力量）									
  ﾓｼﾞｭｰﾙ番号	: 1.1.4.26													
  機能 			: 無効電力量計測値のLCD表示を行う。							
  呼出し		: void set_lcd_EQ(void)										
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void set_lcd_EQ(void)
{
	TIME_DATA	*pmaxtime = &dummy_time;		///ローカルデータ： １時間無効電力量最大値　発生時刻

	///小数点位置を0にする
	com_db[0] = 0;
    
	/// 【CT定格 250A以下の場合換】
	if (d_set_mon.etr.etr1.ict <= CT_RATIO_250A)
	{
		////【各計測種別毎に計測値をセットする。】
		switch (dispsts.meter.lcd.disp_num)
		{
			// 現在値
			case W_CURRENT:
				// 無効電力量現在値を 1/100,000する　（0.1kWh、0.1kvarh単位）
				com_value[0] = (long)(d_meter.mdu.varh_data / (llong)100000);
				break;
			// デマンド値
			case W_DEMAND:
				// 最新１時間無効電力量を1/100,000する　（0.1kWh、0.1kvarh単位）
				com_value[0] = (long)(d_meter.mdu_max.varh1_data / (llong)100000);
				break;
			// デマンド最大値
			case W_DMD_MAX:
				// １時間無効電力量最大値を1/100,000する　（0.1kWh、0.1kvarh単位）
				com_value[0] = (long)(d_meter.mdu_max.varh1max_data / (llong)100000);
				////// １時間無効電力量最大値発生時刻を取得
				pmaxtime = &d_meter.mdu_max.varh1max_time;
				break;
			// その他
			default:
				// 処理なし
				break;
		}
		////小数点位置を1にする
		com_db[0] = 1;
	}
	///【CT定格 400A以上の場合】
	else
	{
		// VALUE毎に表示用データを算出
		switch (dispsts.meter.lcd.disp_num)
		{
			///// 現在値
			case W_CURRENT:
				////// 無効電力量現在値を1/1,000,000する　（1kWh、1kvarh単位）
				com_value[0] = (long)(d_meter.mdu.varh_data / (llong)1000000);
				break;
			///// デマンド値
			case W_DEMAND:
				////// 最新１時間無効電力量を1/1,000,000する　（1kWh、1kvarh単位）
				com_value[0] = (long)(d_meter.mdu_max.varh1_data / (llong)1000000);
				break;
			///// デマンド最大値
			case W_DMD_MAX:
				////// １時間無効電力量最大値を1/1,000,000する　（1kWh、1kvarh単位）
				com_value[0] = (long)(d_meter.mdu_max.varh1max_data / (llong)1000000);
				////// １時間無効電力量最大値発生時刻を取得
				pmaxtime = &d_meter.mdu_max.varh1max_time;
				break;
			///// その他
			default:
				////// 処理なし
				break;
		}
		////小数点位置を0にする
		com_db[0] = 0;
	}
	
	///【各計測種別毎に計測値をセットする。】
	switch(dispsts.meter.lcd.disp_num)
	{
		////無効電力量現在値
		case W_CURRENT:				
			///// 計測表示パターン1	(LIB.LCD.7)を実行する
			lcd_disp_measure_set(NULL, strtbl_unit[8], &com_value[0], com_db[0], NULL);
			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( 0x07,strtbl_item[6],NULL,strtbl_value[0]);
			break;
		////最新１時間無効電力量
		case W_DEMAND:		
			///// 計測表示パターン1	(LIB.LCD.7)を実行する
			lcd_disp_measure_set(NULL, strtbl_unit[8], &com_value[0], com_db[0], NULL);
			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( 0x07,strtbl_item[6],NULL,strtbl_value[1]);
			break;
		////１時間無効電力量最大値
		case W_DMD_MAX:	
			///// 計測表示パターン1	(LIB.LCD.7)を実行する
			lcd_disp_measure_set(NULL, strtbl_unit[8], &com_value[0], com_db[0], pmaxtime);
			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( 0x07,strtbl_item[6],NULL,strtbl_value[2]);
			break;
		////【その他】
		default:
			break;
	}
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LCD画面表示（電力量(回生)）								
  ﾓｼﾞｭｰﾙ番号	: 1.1.4.2													
  機能 			: 電力量(回生)計測値のLCD表示を行う。						
  呼出し		: void set_lcd_REG_Wh(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void set_lcd_REG_Wh(void)
{

	///小数点を0にする
	com_db[0] = 0;

	/// 【CT定格 250A以下の場合】
	if (d_set_mon.etr.etr1.ict <= CT_RATIO_250A)
	{
		//// 電力量現在値(回生)を1/100,000する　（0.1kWh、0.1kvarh単位）
		com_value[0] = (long)(d_meter.mdu.ext.val.regwh_data / (llong)100000);	
		////小数点を1にする		
		com_db[0] = 1;
	}
	///【CT定格 400A以上の場合】
	else
	{
		//// 電力量現在値(回生)を1/1,000,000する　（1kWh、1kvarh単位）
		com_value[0] = (long)(d_meter.mdu.ext.val.regwh_data / (llong)1000000);			
		////小数点を0にする
		com_db[0] = 0;
	}
//@[-11] 2014-10-25 追加(三並) start
//@ [D039] 2016-07-15 変更(香川)start
//@	///【内部通信が旧フォーマットの場合】
//@	if(check_master_format_pnl() == OFF)
	///【電力量(回生)表示ありでない場合】
	if (chk_REGWh_disp_onoff() != DISP_OK)
//@ [D039] 2016-07-15 変更(香川)end
	{
		//// 計測表示パターン1	(LIB.LCD.7)を実行する
//@ [D040] 2016-08-22 変更(三並)start
//@		lcd_disp_measure_set(NULL, NULL, NULL, 0, NULL);
		lcd_disp_measure_set(NULL, strtbl_unit[6], NULL, 0, NULL);
		////計測値を「-------」で表示する。
		/////【横】
		if (lcd_set.lcd1.directin == SET_LCD_CORSS)
		{
			///// 文字列セット(Z.100)を実行する
			str_set(2, 2, "-------", FONT4, DIS_SIDE, DIS_NORMAL);
		}
		/////【縦】
		else
		{
			///// 文字列セット(Z.100)を実行する
			str_set(6, 4, "-------", SLIMHANC, lcd_set.lcd1.directin, DIS_NORMAL);
		}
//@ [D040] 2016-08-22 変更(三並)end
		//// ガイド表示FSEL用(LIB.LCD.3)を実行する
		lcd_disp_guide( 0x07,strtbl_item[5],NULL,strtbl_value[0]);
	}
	///【内部通信が新フォーマットの場合】
	else
	{
		//// 計測表示パターン1	(LIB.LCD.7)を実行する
		lcd_disp_measure_set(NULL, strtbl_unit[6], &com_value[0], com_db[0], NULL);
		//// ガイド表示FSEL用(LIB.LCD.3)を実行する
		lcd_disp_guide( 0x07,strtbl_item[5],NULL,strtbl_value[0]);
	}
//@[-11] 2014-10-25 追加(三並) end
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LCD画面表示（電力、無効電力共通）							
  ﾓｼﾞｭｰﾙ番号	: A.3														
  機能 			: 電力及び無効電力の現在値、デマンド現在値、デマンド最大値、
 				  デマンド時限各計測値のLCD表示を行う。						
  呼出し		: set_lcd_P_or_Q(llong* pdata, llong* pdmdata, 				
 											MAX_DLL* pdmmax, uchar kind)	
  引数			: 現在値（電力、無効電力）									
 				  デマンド現在値（電力、無効電力）							
 				  デマンド最大値（電力、無効電力）							
 				  計測値種別番号（電力、無効電力）							
  戻り値		: なし														
  備考			:															
 ****************************************************************************/
void set_lcd_P_or_Q(
llong* pdata, 			//現在値（電力、無効電力）
llong* pdmdata, 		//デマンド現在値（電力、無効電力)
MAX_DLL* pdmmax, 		//デマンド最大値（電力、無効電力）
uchar kind				//計測値種別番号（電力、無効電力）	
)
{
	TIME_DATA	*pmaxtime = &dummy_time;		///ローカルデータ： 電力、無効電力デマンド最大値　発生時刻
	uchar		is_signal = OFF;				///ローカルデータ： 点滅判定　初期値：点滅なし
//@ [B026] 2015-02-19 追加(三並)start
	uchar		*pdmtm = NULL;					/// ローカルデータ：デマンド時限　表示文字
//@ [B026] 2015-02-19 追加(三並)end

	///表示値LCD表示用にNULLを代入
	com_value_lcd[0] = NULL;
	///小数点位置を0にする
	com_db[0] = 0;

	/// 【画面番号が現在値】
	if (dispsts.meter.lcd.disp_num == W_CURRENT)
	{
		////現在値（電力、無効電力）を表示用データに変換
		//// 表示データ変換（電力）(A.10)
		chg_dspData_P(*pdata, &com_value[0], &com_db[0]);
		////点滅判定（電力）(A.17)
		is_signal = chk_blink_P(com_value[0], com_db[0]);
	}
	/// 【画面番号がデマンド値】
	else if (dispsts.meter.lcd.disp_num == W_DEMAND)
	{
		//// デマンド現在値（電力、無効電力）を表示用データに変換
		//// 表示データ変換（電力）(A.10)
		chg_dspData_P(*pdmdata, &com_value[0], &com_db[0]);
		////点滅判定（電力）(A.17)
		is_signal = chk_blink_P(com_value[0], com_db[0]);
	}
	/// 【画面番号がデマンド最大値】
	else if (dispsts.meter.lcd.disp_num == W_DMD_MAX)
	{
		//// デマンド最大値（電力、無効電力）を表示用データに変換
		//// 表示データ変換（電力）(A.10)
		chg_dspData_P(pdmmax->data, &com_value[0], &com_db[0]);
		////点滅判定（電力）(A.17)
		is_signal = chk_blink_P(com_value[0], com_db[0]);
		// 発生時刻取得
		pmaxtime = &(pdmmax->time);
	}
	///【その他】
	else
	{
		//// 無処理
	}
	///【点滅判定がOFF(点滅無)の場合】
	if(is_signal == OFF)
	{
		////電流、電圧上限値での点滅判定を行う。
		is_signal = chk_blink_P_IorV();
	}
	
//@ [B026] 2015-02-19 追加(三並)start
	///【計測表示データが現在値以外の場合】
	if(dispsts.meter.lcd.disp_num != W_CURRENT)
	{
		//// 表示文字取得（デマンド時限）(A.6)
		pdmtm = (uchar *)get_dspData_DM();
	}
//@ [B026] 2015-02-19 追加(三並)end
	/// 点滅制御 (A.4)
	cntrl_blink(is_signal);

	///【点灯】
	if ((dispcnt.blink_sts == ON) || (is_signal == OFF))
	{
		////点灯時は、表示用バッファへポインタをセットする。
		////初期値にNULLとしており、ここでセットしない場合は、非表示となる。
		com_value_lcd[0] = &com_value[0];
	}

	/// 【画面番号をチェック】
	switch(dispsts.meter.lcd.disp_num)
	{
		////現在値
		case W_CURRENT:		
			/////【計測値種別番号が電力】
			if (kind == DISP_P)
			{
				////// 計測表示パターン1	(LIB.LCD.7)を実行する
				lcd_disp_measure_set(NULL, strtbl_unit[3], com_value_lcd[0], com_db[0], NULL);
				////// ガイド表示FSEL用(LIB.LCD.3)を実行する
				lcd_disp_guide( 0x07,strtbl_item[2],NULL,strtbl_value[0]);
			}
			/////【その他】
			else
			{
				////// 計測表示パターン1	(LIB.LCD.7)を実行する
				lcd_disp_measure_set(NULL, strtbl_unit[5], com_value_lcd[0], com_db[0], NULL);
				////// ガイド表示FSEL用(LIB.LCD.3)を実行する
				lcd_disp_guide( 0x07,strtbl_item[3],NULL,strtbl_value[0]);
			}
			break;
		////デマンド値
		case W_DEMAND:	
			/////【計測値種別番号が電力】	
			if (kind == DISP_P)
			{
				////// 計測表示パターン1	(LIB.LCD.7)を実行する
//@ [B026] 2015-02-19 変更(三並)start
//@				lcd_disp_measure_set(NULL, strtbl_unit[3], com_value_lcd[0], com_db[0], NULL);
				lcd_disp_measure_set(pdmtm, strtbl_unit[3], com_value_lcd[0], com_db[0], NULL);
//@ [B026] 2015-02-19 変更(三並)end
				////// ガイド表示FSEL用(LIB.LCD.3)を実行する
				lcd_disp_guide( 0x07,strtbl_item[2],NULL,strtbl_value[1]);
			}
			/////【その他】
			else
			{
				////// 計測表示パターン1	(LIB.LCD.7)を実行する
//@ [B026] 2015-02-19 変更(三並)start
//@				lcd_disp_measure_set(NULL, strtbl_unit[5], com_value_lcd[0], com_db[0], NULL);
				lcd_disp_measure_set(pdmtm, strtbl_unit[5], com_value_lcd[0], com_db[0], NULL);
//@ [B026] 2015-02-19 変更(三並)end
				////// ガイド表示FSEL用(LIB.LCD.3)を実行する
				lcd_disp_guide( 0x07,strtbl_item[3],NULL,strtbl_value[1]);
			}
			break;
		////デマンド最大値
		case W_DMD_MAX:	
			/////【計測値種別番号が電力】
			if (kind == DISP_P)
			{
				////// 計測表示パターン1	(LIB.LCD.7)を実行する
//@ [B026] 2015-02-19 変更(三並)start
//@				lcd_disp_measure_set(NULL, strtbl_unit[3], com_value_lcd[0], com_db[0], pmaxtime);
				lcd_disp_measure_set(pdmtm, strtbl_unit[3], com_value_lcd[0], com_db[0], pmaxtime);
//@ [B026] 2015-02-19 変更(三並)end
				////// ガイド表示FSEL用(LIB.LCD.3)を実行する
				lcd_disp_guide( 0x07,strtbl_item[2],NULL,strtbl_value[2]);
			}
			/////【その他】
			else
			{
				////// 計測表示パターン1	(LIB.LCD.7)を実行する
//@ [B026] 2015-02-19 変更(三並)start
//@				lcd_disp_measure_set(NULL, strtbl_unit[5], com_value_lcd[0], com_db[0], pmaxtime);
				lcd_disp_measure_set(pdmtm, strtbl_unit[5], com_value_lcd[0], com_db[0], pmaxtime);
//@ [B026] 2015-02-19 変更(三並)end
				////// ガイド表示FSEL用(LIB.LCD.3)を実行する
				lcd_disp_guide( 0x07,strtbl_item[3],NULL,strtbl_value[2]);
			}
			break;
		////その他
		default:
			/////無処理
			break;
	}
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 表示データ変換（電流）									
  ﾓｼﾞｭｰﾙ番号	: A.7														
  機能 			: 電流値を表示データに変換する。							
  呼出し		: void chg_dspData_I(ushort amp, long *pdspdat, uchar *pdb)	
  引数			: 電流値（入力）											
  				  表示用データ（出力）										
  				  小数点位置（出力）										
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void chg_dspData_I(
ushort amp, 			//電流値（入力)
long *pdspdat, 			//表示用データ（出力）
uchar *pdb				//小数点位置（出力）
)
{
	/// 【電流値が10000以下】
	if (amp < 10000)
	{
		//// 表示用データ 0.0A～999.9A : 0.1A単位
		////表示用データに電流値を格納
		*pdspdat = (long)amp;
		////小数点位置を1にする
		*pdb = 1;
	}
	///【その他】
	else
	{
		//// 表示用データ 1000A～ : 1A単位
		////表示用データに((電流値+5)/10)を格納
		*pdspdat = ((long)amp + 5) / 10;
		//// 小数点位置を0にする
		*pdb = 0;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 表示データ変換（漏洩電流）								
  ﾓｼﾞｭｰﾙ番号	: A.8														
  機能 			: 漏洩電流値を表示データに変換する。						
  呼出し		: void chg_dspData_IG(ushort amp, long *pdspdat, uchar *pdb)
  引数			: 漏洩電流値（入力）										
  				  表示用データ（出力）										
  				  小数点位置（出力）										
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void chg_dspData_IG(
ushort amp, 				//漏洩電流値（入力）
long *pdspdat,				//表示用データ（出力）
uchar *pdb					//小数点位置（出力）
)
{
	/// 漏洩電流を表示用データに変換
	/// 【電流値が10000未満】
	if (amp < 10000)
	{
		//// 表示用データ 0.0mA～999.9mA : 0.1mA単位
		////表示用データに電流値を格納
		*pdspdat = (long)amp;
		////小数点位置を1にする
		*pdb = 1;
	}
	///【その他】
	else
	{
		// 表示用データ 1000mA～ : 1mA単位
		////表示用データに((電流値+5)/10)を格納
		*pdspdat = ((long)amp + 5) / 10;
		//// 小数点位置を0にする
		*pdb = 0;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 表示データ変換（電圧）									
  ﾓｼﾞｭｰﾙ番号	: A.9														
  機能 			: 電圧値を表示データに変換する。							
  呼出し		: void chg_dspData_V(ushort vlt, long *pdspdat, uchar *pdb)	
  引数			: 電圧値（入力）											
  				  表示用データ（出力）										
  				  小数点位置（出力）										
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void chg_dspData_V(
ushort vlt, 					//電圧値（入力）
long *pdspdat,					//表示用データ（出力）
uchar *pdb						//小数点位置（出力）
)
{
	///【電圧値が1000未満】
	if (vlt < 1000)
	{
		//// 電圧値を表示用データに変換
		//// 表示用データ 0.0V～99.9V : 0.1V単位
		////表示用データに 電圧値を格納
		*pdspdat = (long)((ulong)vlt);
		////小数点位置を1にする
		*pdb = 1;
	}
	///【その他】	
	else
	{
		// 電圧値を表示用データに変換
		// 表示用データ 100V～759V : 1V単位
		////表示用データに((電圧値+5)/10)を格納
		*pdspdat = (long)((ulong)(vlt + 5) / 10 );
		//// 小数点位置を0にする
		*pdb = 0;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 表示データ変換（電力）									
  ﾓｼﾞｭｰﾙ番号	: A.10														
  機能 			: 電力値を表示データに変換する。							
  呼出し		: void chg_dspData_P(llong wdat, long *pdspdat, uchar *pdb)	
  引数			: 電力値（入力）											
  				  表示用データ（出力）										
  				  小数点位置（出力）										
  戻り値		: なし														
  備考			:															
 ****************************************************************************/
void chg_dspData_P(
llong wdat, 				//電力値（入力）
long *pdspdat, 				//表示用データ（出力）
uchar *pdb					//小数点位置（出力）
)
{
	llong	work = 50000LL;			///ローカルデータ：電力ワーク(初期値50000LL)
	
	///【電力値がマイナス】
	if (wdat < 0) 
	{
		////電力ワークに-50000LLを代入
		work = -50000LL;
	}
	
	/// 電力値を表示用データに変換
	/// 表示用データ 0.1kW単位
	/// 表示用データに((電力値＋電力ワーク) / 100000LL) を格納
	*pdspdat = (long)((wdat + work) / 100000LL);

	///【表示用データが 10000LL 以上 または -10000LL 以下】
	if ((*pdspdat >= 10000LL) || (*pdspdat <= -10000LL))
	{
		////電力ワークに5LL を格納
		work = 5LL;
		////【電力値が0未満】
		if (wdat < 0)
		{
			/////電力ワークに -5LL を格納
			work = -5LL;
		}
		//// 表示用データを再変換する。
		//// 表示用データ 1.0kW単位
		//// 表示用データに(((電力値＋電力ワーク) / 10LL) * 10) を格納
		*pdspdat = (long)(((*pdspdat + work) / 10LL) * 10);
	}
	///小数点位置を1にする
	*pdb = 1;
}
//@[-10] 2014-09-30 追加 (三並) start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 表示データ変換（力率）									
  ﾓｼﾞｭｰﾙ番号	: A.11														
  機能 			: 力率値を表示データに変換する。							
  呼出し		: uchar chg_dspData_PF(short pf, long *pdspdat, uchar *pdb)	
  引数			: 力率値（入力）											
  				  表示用データ（出力）										
  				  小数点位置（出力）										
  戻り値		: なし(0)／LEAD(-1)／LAG(1)									
  備考			:															
 ****************************************************************************/
uchar chg_dspData_PF(
short pf, 						//力率値（入力）
long *pdspdat, 					//表示用データ（出力）
uchar *pdb						//小数点位置（出力）
)
{
//@[-11] 2014-10-25 追加(三並) start
	uchar	sign = 0;			///ローカルデータ：力率ワーク
//@[-11] 2014-10-25 追加(三並) end
	
	///【力率値が1000】
	if (pf == 1000)
	{
		//// 表示用データ 100.0% :0.1%単位 符号なし
//@[-11] 2014-10-25 追加(三並) start
		//// 力率ワークに0を格納
		sign = PF_NON;
//@[-11] 2014-10-25 追加(三並) end
		////表示用データに力率値を格納
		*pdspdat = (long)(pf);
	}
	///【力率値がマイナス】
	else if (pf < 0)
	{
		//// 表示用データ 50.0% ～ 99.9% :0.1%単位  LEAD：負数
//@[-11] 2014-10-25 追加(三並) start
		//// 力率ワークに1を格納		
		sign = PF_LEAD;
//@[-11] 2014-10-25 追加(三並) end
		////表示用データに(力率値 * -1)を格納		
		*pdspdat = (long)(pf * -1);
	}
	///【その他】
	else
	{
		//// 表示用データ 50.0% ～ 99.9% :0.1%単位  LAG：正数
//@[-11] 2014-10-25 追加(三並) start
		//// 力率ワークに2を格納
		sign = PF_LAG;
//@[-11] 2014-10-25 追加(三並) end
		////表示用データに力率値を格納
		*pdspdat = (long)(pf);
	}
	///小数点位置を1にする
	*pdb = 1;
	
	///return(sign)
	return (sign);
}
//@[-10] 2014-09-30 追加 (三並) end

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 表示データ変換（高調波電流）								
  ﾓｼﾞｭｰﾙ番号	: A.12														
  機能 			: 高調波電流値を表示データに変換する。						
  呼出し		: void chg_dspData_HI(ushort amp, long *pdspdat, uchar *pdb)
  引数			: 高調波電流値（入力）										
  				  表示用データ（出力）										
  				  小数点位置（出力）										
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void chg_dspData_HI(
ushort amp, 				//高調波電流値（入力）
long *pdspdat, 				//表示用データ（出力）
uchar *pdb					//小数点位置（出力）
)
{
	///【高調波電流値が1000未満】
	if (amp < 1000)
	{
		//// 表示用データ 0.0A～99.9A : 0.1A単位
		////表示用データに高調波電流値を格納
		*pdspdat = (long)amp;
		//// 小数点位置を1にする
		*pdb = 1;
	}
	///【その他】
	else
	{
		//// 表示用データ 100A～ : 1A単位
		//// 表示用データに((高調波電流値+5)/10)を格納
		*pdspdat = ((long)amp + 5) / 10;
		////小数点位置を0にする
		*pdb = 0;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 表示データ変換（高調波電流含有率）						
  ﾓｼﾞｭｰﾙ番号	: A.13													
  機能 			: 高調波電流含有率を表示データに変換する。					
  呼出し		: void chg_dspData_HIpct(ushort pct, long *pdspdat, uchar *pdb)
  引数			: 高調波電流含有率（入力）									
  				  表示用データ（出力）									
  				  小数点位置（出力）										
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void chg_dspData_HIpct(
ushort pct, 				//高調波電流含有率（入力）
long *pdspdat, 				//表示用データ（出力）
uchar *pdb					//小数点位置（出力）
)
{
	///【高調波電流含有率が1000未満】
	if (pct < 1000)
	{
		/// 表示用データ 0.0%～99.9% : 0.1%単位
		/// 表示用データに高調波電流含有率を格納
		*pdspdat = (long)pct;
		////小数点位置を1にする
		*pdb = 1;
	}
	///【その他】
	else
	{
		//// 表示用データ 100%～ :1%単位
		/// 表示用データに((高調波電流含有率)+5/10)を格納
		*pdspdat = ((long)pct + 5) / 10;
		////小数点位置を0にする
		*pdb = 0;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 点滅判定（電流）											
  ﾓｼﾞｭｰﾙ番号	: A.14														
  機能 			: 電流値が点滅条件を満たすか判定する。						
  呼出し		: uchar chk_blink_I(long val, uchar db)						
  引数			: 表示用データ（入力）										
  				  小数点位置（入力）										
  戻り値		: 点滅あり(ON)／点滅なし(OFF)								
  備考			: なし														
 ****************************************************************************/
uchar chk_blink_I(
long val, 					//表示用データ（入力）
uchar db					//小数点位置（入力）
)
{
	uchar	is_signal = OFF;					///ローカルデータ： 点滅判定
	
	/// 電流値がCT定格電流値×2　以上の場合点滅表示とする
	/// 0.1A単位の値で比較する
	////小数点位置が0
	if (db == 0)
	{
		////表示用データを10倍する
		val *= 10;
	}
	///【表示用データがCT定格電流以上】
	if (val >= ict_mul2_tbl[d_set_mon.etr.etr1.ict])
	{
		////点滅判定をONにする
		is_signal = ON;
	}
	///return(is_signal)
	return (is_signal);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 点滅判定（漏洩電流）										
  ﾓｼﾞｭｰﾙ番号	: A.15														
  機能 			: 漏洩電流値が点滅条件を満たすか判定する。					
  呼出し		: uchar chk_blink_IG(long val, uchar db)					
  引数			: 表示用データ（入力）										
  				  小数点位置（入力）										
  戻り値		: 点滅あり(ON)／点滅なし(OFF)								
  備考			: なし														
 ****************************************************************************/
uchar chk_blink_IG(
long val, 					//表示用データ（入力）
uchar db					//小数点位置（入力）
)
{
	uchar	is_signal = OFF;					///ローカルデータ： 点滅判定
	
	/// 漏洩電流値が漏電最大定格感度電流値×2　以上の場合点滅表示とする
	/// 0.1mA単位の値で比較する
	////小数点位置が0
	if (db == 0)
	{
		////表示用データを10倍する
		val *= 10;
	}
	///【表示用データが漏電最大定格感度電流以上】
	if (val >= emax_rat_mul2_tbl[d_set_mon.etr.etr1.emax_rat])
	{
		////点滅判定をONにする
		is_signal = ON;
	}
	///return(is_signal)
	return (is_signal);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 点滅判定（電圧）											
  ﾓｼﾞｭｰﾙ番号	: A.16														
  機能 			: 電圧値が点滅条件を満たすか判定する。						
  呼出し		: uchar chk_blink_V(long val, uchar db)						
  引数			: 表示用データ（入力）										
  				  小数点位置（入力）										
  戻り値		: 点滅あり(ON)／点滅なし(OFF)								
  備考			: なし														
 ****************************************************************************/
uchar chk_blink_V(
long val, 					//表示用データ（入力）
uchar db					//小数点位置（入力）
)
{
	uchar	is_signal = OFF;					///ローカルデータ： 点滅判定
//@[-11]2014-11-19 変更(三並) start
	long	v_max;								///ローカルデータ： 電圧上限値	
//@[-11]2014-11-19 変更(三並) end

	/// NF:759V(旧690V)、NV:484V、NFZ:484V 以上の場合点滅表示とする
	/// 1V単位の値で比較する
	///小数点位置が0
	if (db == 0)
	{
		////【機種がNF】
		if (d_set_mon.etr.etr1.btype == NF)
		{

//@[-11]2014-11-19 変更(三並) start
//@			/////【表示用データが690以上】
//@			if (val >= 690)
			/////電圧上限値取得(A.16.1)を実行する。
			v_max = get_max_V();
			/////【表示用データが電圧上限値以上】
			if (val >= v_max)
//@[-11]2014-11-19 変更(三並) end
			{
				////点滅判定をONにする
				is_signal = ON;
			}
		}
		////【その他】
		else
		{
			/////【表示用データが484以上】
			if (val >= 484)
			{
				////点滅判定をONにする
				is_signal = ON;
			}
		}
	}
	/// return (is_signal)
	return (is_signal);
}
//@[-11]2014-11-19 変更(三並) start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 電圧上限値取得											
  ﾓｼﾞｭｰﾙ番号	: A.16.1													
  機能 			: 電圧値の上限値を取得する。								
  呼出し		: long get_max_V(void)										
  引数			: なし														
  戻り値		: 電圧上限値												
  備考			: なし														
 ****************************************************************************/
long get_max_V(void)
{
	long	ret_v;								///ローカルデータ： 電圧上限値

//@[J20]2018-04-16 変更(三並) start
//@	///【内部通信が旧フォーマットの場合】
//@	if(check_master_format_pnl() == OFF)
//@	{
//@		////電圧上限値を690Vとする。
//@		ret_v = 690;
//@	}
//@	///【内部通信が新フォーマットの場合】
//@	else
//@	{
//@		////電圧上限値を759Vとする。
//@		ret_v = 759;
//@	}
	///電圧上限値を759Vとする。
	ret_v = 759;
//@[J20]2018-04-16 変更(三並) end

	/// return (ret_v)
	return(ret_v);
}
//@[-11]2014-11-19 変更(三並) end
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 点滅判定（電力）											
  ﾓｼﾞｭｰﾙ番号	: A.17														
  機能 			: 電力値が点滅条件を満たすか判定する。						
  呼出し		: uchar chk_blink_P(long val, uchar db)						
  引数			: 表示用データ（入力）										
  				  小数点位置（入力）										
  戻り値		: 点滅あり(ON)／点滅なし(OFF)								
  備考			: なし														
 ****************************************************************************/
uchar chk_blink_P(
long val, 					//表示用データ（入力）
uchar db					//小数点位置（入力）
)
{
	uchar	is_signal = OFF;					///ローカルデータ： 点滅判定
//@[-11]2014-11-19 変更(三並) start
	long	p_max;								///ローカルデータ： 電力/無効電力上限値
	long	p_min;								///ローカルデータ： 電力/無効電力下限値
//@[-11]2014-11-19 変更(三並) end

	/// 上限以上、下限以下の場合点滅表示とする
	/// 0.1kW、0.1kvar単位の値で比較する
	/// 小数点位置が1
	if (db == 1)
	{
//@[-11]2014-11-19 変更(三並) start
//@		////【表示用データが電力・無効電力上限値以上 または 電力・無効電力下限値以下】
//@		if ((val >= w_var_max_min_tbl[d_set_mon.etr.etr1.ict][0]) ||
//@			(val <= w_var_max_min_tbl[d_set_mon.etr.etr1.ict][1]))
		////電力/無効電力上限値取得(A.17.1)を実行する。
		p_max = get_max_P();
		////電力/無効電力下限値取得(A.17.2)を実行する。
		p_min = get_min_P();
		////【表示用データが電力・無効電力上限値以上 または 電力・無効電力下限値以下】
		if ((val >= p_max) ||(val <= p_min))
//@[-11]2014-11-19 変更(三並) end
		{
			/////点滅判定をONにする
			is_signal = ON;
		}
	}
	///return (is_signal)
	return (is_signal);
}


//@[-11]2014-11-19 変更(三並) start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 電力/無効電力上限値取得									
  ﾓｼﾞｭｰﾙ番号	: A.17.1													
  機能 			: 電力/無効電力値の上限値を取得する。						
  呼出し		: long get_max_P(void)										
  引数			: なし														
  戻り値		: 電力/無効電力上限値										
  備考			: なし														
 ****************************************************************************/
long get_max_P(void)
{
	long	ret_p;								///ローカルデータ： 電力/無効電力上限値

//@[J21]2018-04-16 変更(三並) start
//@	///【内部通信が旧フォーマットの場合】
//@	if(check_master_format_pnl() == OFF)
//@	{
//@		////電力/無効電力下限値を電圧690Vテーブルより取得する。
//@		ret_p = w_var_max_min_tbl[d_set_mon.etr.etr1.ict][0];
//@	}
//@	///【内部通信が新フォーマットの場合】
//@	else
//@	{
//@		////電力/無効電力下限値を電圧759Vテーブルより取得する。
//@		ret_p = w_var_max_min_tbl_v759[d_set_mon.etr.etr1.ict][0];
//@	}
	///電力/無効電力下限値を電圧759Vテーブルより取得する。
	ret_p = w_var_max_min_tbl_v759[d_set_mon.etr.etr1.ict][0];
//@[J21]2018-04-16 変更(三並) end
	/// return (ret_p)
	return(ret_p);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 電力/無効電力下限値取得									
  ﾓｼﾞｭｰﾙ番号	: A.17.2													
  機能 			: 電力/無効電力値の下限値を取得する。						
  呼出し		: long get_min_P(void)										
  引数			: なし														
  戻り値		: 電力/無効電力下限値										
  備考			: なし														
 ****************************************************************************/
long get_min_P(void)
{
	long	ret_p;								///ローカルデータ： 電力/無効電力下限値
//@[J21]2018-04-16 変更(三並) start
//@	///【内部通信が旧フォーマットの場合】
//@	if(check_master_format_pnl() == OFF)
//@	{
//@		////電力/無効電力下限値を電圧690Vテーブルより取得する。
//@		ret_p = w_var_max_min_tbl[d_set_mon.etr.etr1.ict][1];
//@	}
//@	///【内部通信が新フォーマットの場合】
//@	else
//@	{
//@		////電力/無効電力下限値を電圧759Vテーブルより取得する。
//@		ret_p = w_var_max_min_tbl_v759[d_set_mon.etr.etr1.ict][1];
//@	}
	///電力/無効電力下限値を電圧759Vテーブルより取得する。
	ret_p = w_var_max_min_tbl_v759[d_set_mon.etr.etr1.ict][1];
//@[J21]2018-04-16 変更(三並) end
	/// return (ret_p)
	return(ret_p);
}
//@[-11]2014-11-19 変更(三並) end
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 点滅判定（電力）電流電圧判定								
  ﾓｼﾞｭｰﾙ番号	: A.17.3													
  機能 			: 電力値が点滅条件を満たすか判定する。						
  呼出し		: uchar chk_blink_P_IorV(void)								
  引数			: なし														
  戻り値		: 点滅あり(ON)／点滅なし(OFF)								
  備考			: なし														
 ****************************************************************************/
uchar chk_blink_P_IorV(void)
{
	long		val_work;							///ローカルデータ： 表示値　　　※点滅チェック用
	uchar		db_work;							///ローカルデータ： 小数点位置　※点滅チェック用
	uchar		is_signal = OFF;					///ローカルデータ： 点滅判定
	ushort		i;									///ローカルデータ： ループ用カウンタ

	/// 負荷電流、線間電圧を対象として点滅判定を行う
	/// 1相、2相、3相電流現在値
	/// 1-2相間電圧、2-3相間電圧、3-1相間電圧
	for (i = 0 ; i < 3; i++)
	{
		//// 表示データ変換（電流）(A.7)
		chg_dspData_I(d_meter.mdu.i_data[i], &val_work, &db_work);
		//// 点滅判定（電流）(A.14)
		is_signal |= chk_blink_I(val_work, db_work);
		
		//// 表示データ変換（電圧)(A.9)
		chg_dspData_V(d_meter.mdu.v_data[i+3], &val_work, &db_work);
		////点滅判定（電圧）(A.16)
		is_signal |= chk_blink_V(val_work, db_work);
	}
	/// 【以下のいずれかの場合、N相の確認なし
	///     ・設定値モニタデータ（ETR1（極数））=3の場合
	///     ・遮断器種別=”NF“以外で、かつCT定格電流が250以下の場合】
	if ((d_set_mon.etr.etr1.pole == POLE_3)
	 || ((d_set_mon.etr.etr1.btype != NF) && (d_set_mon.etr.etr1.ict <= CT_RATIO_250A)))
	{
		//// N相の確認なし
	}
	///【その他】
	else
	{
		//// 表示データ変換（電流）(A.7)
		chg_dspData_I(d_meter.mdu.i_data[3], &val_work, &db_work);
		//// 点滅判定（電流）(A.14)
		is_signal |= chk_blink_I(val_work, db_work);

		//// 1-N相間電圧、2-N相間電圧、3-N相間電圧
		////Loop 1 start
		for (i = 0 ; i < 3; i++)
		{
			///// 表示データ変換（電圧)(A.9)
			chg_dspData_V(d_meter.mdu.v_data[i], &val_work, &db_work);
			/////点滅判定（電圧）(A.16)
			is_signal |= chk_blink_V(val_work, db_work);
		}
		////Loop 1 end
	}

	///	return(is_signal);
	return(is_signal);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 点滅判定（高調波電流）									
  ﾓｼﾞｭｰﾙ番号	: A.18														
  機能 			: 高調波電流値が点滅条件を満たすか判定する。				
  呼出し		: uchar chk_blink_HI(long val, uchar db)					
  引数			: 表示用データ（入力）										
  				  小数点位置（入力）										
  戻り値		: 点滅あり(ON)／点滅なし(OFF)								
  備考			: なし														
 ****************************************************************************/
uchar chk_blink_HI(
long val, 					//表示用データ（入力）	
uchar db					//小数点位置（入力）
)
{
	uchar	is_signal = OFF;					///ローカルデータ： 点滅判定
	
	/// 高調波電流値がCT定格電流値によって定められた高調波電流最大値以上の場合
	/// 点滅表示とする
	///小数点位置が0
	if (db == 0)
	{
		////表示用データを10倍する
		val *= 10;
	}
	///【表示用データが高調波電流上限値以上】
	if (val >= ict_HImax_tbl[d_set_mon.etr.etr1.ict])
	{
		////点滅判定をONにする
		is_signal = ON;
	}
	///return (is_signal)
	return (is_signal);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LCD画面表示（ITEMセレクト）								
  ﾓｼﾞｭｰﾙ番号	: 1.1.4.28													
  機能 			: 計測ITEM選択画面											
  呼出し		: void set_lcd_item_sel(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: ITEM変更時は各計測表示はデフォルトとする。				
 ****************************************************************************/
void set_lcd_item_sel(void)
{
	uchar max_cnt = com_menu_tblcnt;			///ローカルデータ：max_cnt(初期値：仮想フォーカス)
	uchar list_max_cnt = 0;						///ローカルデータ：list_max_cnt(初期値0)
	uchar cursor = 0;							///ローカルデータ：オプション(初期値0)
	com_menu_fpos_work = 0;						///ローカルデータ：メニュー用フォーカス位置(初期値0)

	/// 【LCD表示方向：横方向】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
//@ [D017] 2016-07-04 変更(香川)start
//@		////計測メニューでリスト表示できる数(5)を代入
//@		list_max_cnt = 5;
		////計測メニューでリスト表示できる数(6-2)を代入
		list_max_cnt = LCD_PDMENU_MAX_CNT_H-2;
//@ [D017] 2016-07-04 変更(香川)end
	}
	/// 【LCD表示方向：縦方向】
	else
	{
		////計測メニューでリスト表示できる数(10)を代入
		list_max_cnt = LCD_PDMENU_MAX_CNT_V; 
	}

	///内容数 > リスト最大個数
	if(com_menu_tblcnt >list_max_cnt)
	{
		////表示内容をリスト最大個数行にする
		max_cnt = list_max_cnt;
		
		////仮想フォーカス位置 >= (メニュー表示開始位置 + list_max_cnt)
		if( com_menu_fpos >= (com_menu_viewpos + max_cnt))
		{
			/////表示開始位置を上げる
			com_menu_viewpos = (com_menu_fpos - max_cnt + 1);
			/////メニュー用フォーカス位置を末尾(6)へ
			com_menu_fpos_work = (max_cnt-1);
		}
		////仮想フォーカス位置が 表示開始位置より小さい
		else if( com_menu_fpos < com_menu_viewpos)
		{
			/////表示開始位置を下げる
			com_menu_viewpos--;
			/////メニュー用フォーカス位置を先頭へ
			com_menu_fpos_work = 0;
		}
		////リスト内を上下(切替なし)
		else
		{
			/////メニュー用フォーカス位置に 仮想フォーカスから表示開始位置を引いて代入
			com_menu_fpos_work = com_menu_fpos - com_menu_viewpos;
		}
		
		////表示開始位置が0
		if(com_menu_viewpos == 0)
		{
			/////オプションに0x01を代入(▼)
			cursor = LCD_PDMENU_OPT_DOWNGRF;
		}
		////表示開始位置が末尾
		else if((com_menu_viewpos + max_cnt) == (com_menu_tblcnt))
		{
			/////オプションに0x02を代入(▲)
			cursor = LCD_PDMENU_OPT_UPGRF;
		}
		////その他
		else
		{
			/////オプションに0x03を代入(▼▲)
			cursor = LCD_PDMENU_OPT_UPGRF | LCD_PDMENU_OPT_DOWNGRF;
		}
	}
	///内容数がリスト最大個数未満
	else
	{
		////メニュー用フォーカス位置に仮想フォーカス位置を代入
		com_menu_fpos_work = com_menu_fpos;
	}

	/// LCD表示方向：横方向
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
		lcd_disp_pdmenu( 0, 0, &com_view_tbl[com_menu_viewpos], max_cnt, com_menu_fpos_work, " ITEM", lcd_set.lcd1.directin, cursor);
	}
	/// LCD表示方向：縦方向
	else
	{
		////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
		lcd_disp_pdmenu( 7, 0, &com_view_tbl[com_menu_viewpos], max_cnt, com_menu_fpos_work, " ITEM", lcd_set.lcd1.directin, cursor);
	}

//@[B021] 2015-03-11 変更(三並) start
//@	///選択中は「-」表示。
//@	/// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@	lcd_disp_guide( 0x06,NULL,NULL,NULL);
	/// 計測画面メニュー表示中のガイド行設定処理を実行する。
	set_lcd_measure_guide(backup_meter_num,backup_disp_num,0x06);
//@[B021] 2015-03-11 変更(三並) end

}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LCD画面表示（PHASEセレクト）								
  ﾓｼﾞｭｰﾙ番号	: 1.1.4.29													
  機能 			: 計測PHASE選択画面											
  呼出し		: void set_lcd_phase_sel(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: ITEMにより選択できるPHASEを変更する						
 ****************************************************************************/
void set_lcd_phase_sel(void)
{	
	uchar max_cnt = com_menu_tblcnt;			///ローカルデータ：max_cnt(初期値：仮想フォーカス)
	uchar list_max_cnt = 0;						///ローカルデータ：list_max_cnt(初期値0)
	uchar cursor = 0;							///ローカルデータ：オプション(初期値0)
	com_menu_fpos_work = 0;						///ローカルデータ：メニュー用フォーカス位置(初期値0)

	/// 【LCD表示方向：横方向】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////計測メニューでリスト表示できる数(6-2)を代入		
		list_max_cnt = LCD_PDMENU_MAX_CNT_H-2;
	}
	/// 【LCD表示方向：縦方向】
	else
	{
//@ [D017] 2016-07-04 変更(香川)start
//@		////計測メニューでリスト表示できる数(10-1)を代入
//@		list_max_cnt = LCD_PDMENU_MAX_CNT_V-1; 
		////計測メニューでリスト表示できる数10を代入
		list_max_cnt = LCD_PDMENU_MAX_CNT_V;
//@ [D017] 2016-07-04 変更(香川)end
	}

	///内容数 > リスト最大個数
	if(com_menu_tblcnt >list_max_cnt)
	{
		////表示内容をリスト最大個数行にする
		max_cnt = list_max_cnt;
		
		////仮想フォーカス位置 >= (メニュー表示開始位置 + list_max_cnt)
		if( com_menu_fpos >= (com_menu_viewpos + max_cnt))
		{
			/////表示開始位置を上げる
			com_menu_viewpos = (com_menu_fpos - max_cnt + 1);
			/////メニュー用フォーカス位置を末尾(6)へ
			com_menu_fpos_work = (max_cnt-1);
		}
		////仮想フォーカス位置が 表示開始位置より小さい
		else if( com_menu_fpos < com_menu_viewpos)
		{
			/////表示開始位置を下げる
			com_menu_viewpos--;
			/////メニュー用フォーカス位置を先頭へ
			com_menu_fpos_work = 0;
		}
		////リスト内を上下(切替なし)
		else
		{
			/////メニュー用フォーカス位置に 仮想フォーカスから表示開始位置を引いて代入
			com_menu_fpos_work = com_menu_fpos - com_menu_viewpos;
		}
		
		////表示開始位置が0
		if(com_menu_viewpos == 0)
		{
			/////オプションに0x01を代入(▼)
			cursor = LCD_PDMENU_OPT_DOWNGRF;
		}
		////表示開始位置が末尾
		else if((com_menu_viewpos + max_cnt) == (com_menu_tblcnt))
		{
			/////オプションに0x02を代入(▲)
			cursor = LCD_PDMENU_OPT_UPGRF;
		}
		////その他
		else
		{
			/////オプションに0x03を代入(▼▲)
			cursor = LCD_PDMENU_OPT_UPGRF | LCD_PDMENU_OPT_DOWNGRF;
		}
	}
	///内容数がリスト最大個数未満
	else
	{
		////メニュー用フォーカス位置に仮想フォーカス位置を代入
		com_menu_fpos_work = com_menu_fpos;
	}

	///【LCD表示方向：横方向】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
		lcd_disp_pdmenu( 0, 5, &com_view_tbl[com_menu_viewpos], max_cnt, com_menu_fpos_work, " PHASE", lcd_set.lcd1.directin, cursor);
	}
	///【LCD表示方向：縦方向】
	else
	{
		////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
		lcd_disp_pdmenu( 7, 0, &com_view_tbl[com_menu_viewpos], max_cnt, com_menu_fpos_work, " PHASE", lcd_set.lcd1.directin, cursor);
	}

//@[B021] 2015-03-11 変更(三並) start
//@	///選択中は「-」表示。
//@	///【計測値種別番号(バックアップ) が 高調波電流（最大値）以上】
//@	if(backup_meter_num >= DISP_HI_2)
//@	{
//@		///【計測値種別番号(バックアップ) が アラーム画面以上】
//@		if(backup_meter_num >= DISP_AL)
//@		{
//@			//// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@			lcd_disp_guide( 0x05,strtbl_item[backup_meter_num-3],NULL,NULL);
//@		}
//@		else
//@		{
//@			//// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@			lcd_disp_guide( 0x05,strtbl_item[backup_meter_num-2],NULL,NULL);
//@		}
//@	}
//@	///【計測値種別番号(バックアップ) が 高調波電流（実効値）以上 かつ 高調波電流（最大値）未満】
//@	else if((backup_meter_num >= DISP_HI_1) && (backup_meter_num < DISP_HI_2))
//@	{
//@		//// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@		lcd_disp_guide( 0x05,strtbl_item[ITEM_HI_A],NULL,NULL);
//@	}
//@	///【その他】
//@	else
//@	{
//@		//// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@		lcd_disp_guide( 0x05,strtbl_item[backup_meter_num],NULL,NULL);
//@	}
	/// 計測画面メニュー表示中のガイド行設定処理を実行する。
	set_lcd_measure_guide(backup_meter_num,backup_disp_num,0x05);
//@[B021] 2015-03-11 変更(三並) end
}
/****************************************************************************
 * ﾓｼﾞｭｰﾙ名		: LCD画面表示（VALUEセレクト）								*
 * ﾓｼﾞｭｰﾙ番号	: <1.1.4.30>												*
 * 機能 		: 計測VALUE選択画面											*
 * 呼出し		: void set_lcd_value_sel(void)								*
 * 引数			: なし														*
 * 戻り値		: なし														*
 * 備考			: ITEM,PHASEにより選択できるVALUEを変更する					*
 ****************************************************************************/
void set_lcd_value_sel(void)
{
	uchar max_cnt = com_menu_tblcnt;			///ローカルデータ：max_cnt(初期値：仮想フォーカス)
	uchar list_max_cnt = 0;						///ローカルデータ：list_max_cnt(初期値0)
	uchar cursor = 0;							///ローカルデータ：オプション(初期値0)
	com_menu_fpos_work = 0;						///ローカルデータ：メニュー用フォーカス位置(初期値0)

	///【LCD表示方向：横方向】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////計測メニューでリスト表示できる数(6-2)を代入		
		list_max_cnt = LCD_PDMENU_MAX_CNT_H-2;
	}
	///【LCD表示方向：縦方向】
	else
	{
		////計測メニューでリスト表示できる数10を代入
		list_max_cnt = LCD_PDMENU_MAX_CNT_V;
	}

	///内容数 > リスト最大個数
	if(com_menu_tblcnt >list_max_cnt)
	{
		////表示内容をリスト最大個数行にする
		max_cnt = list_max_cnt;
		
		////仮想フォーカス位置 >= (メニュー表示開始位置 + list_max_cnt)
		if( com_menu_fpos >= (com_menu_viewpos + max_cnt))
		{
			/////表示開始位置を上げる
			com_menu_viewpos = (com_menu_fpos - max_cnt + 1);
			/////メニュー用フォーカス位置を末尾(6)へ
			com_menu_fpos_work = (max_cnt-1);
		}
		////仮想フォーカス位置が 表示開始位置より小さい
		else if( com_menu_fpos < com_menu_viewpos)
		{
			/////表示開始位置を下げる
			com_menu_viewpos--;
			/////メニュー用フォーカス位置を先頭へ
			com_menu_fpos_work = 0;
		}
		////リスト内を上下(切替なし)
		else
		{
			/////メニュー用フォーカス位置に 仮想フォーカスから表示開始位置を引いて代入
			com_menu_fpos_work = com_menu_fpos - com_menu_viewpos;
		}
		
		////表示開始位置が0
		if(com_menu_viewpos == 0)
		{
			/////オプションに0x01を代入(▼)
			cursor = LCD_PDMENU_OPT_DOWNGRF;
		}
		////表示開始位置が末尾
		else if((com_menu_viewpos + max_cnt) == (com_menu_tblcnt))
		{
			/////オプションに0x02を代入(▲)
			cursor = LCD_PDMENU_OPT_UPGRF;
		}
		////その他
		else
		{
			/////オプションに0x03を代入(▼▲)
			cursor = LCD_PDMENU_OPT_UPGRF | LCD_PDMENU_OPT_DOWNGRF;
		}
	}
	///内容数がリスト最大個数未満
	else
	{
		////メニュー用フォーカス位置に仮想フォーカス位置を代入
		com_menu_fpos_work = com_menu_fpos;
	}
	
	/// 【LCD表示方向：横方向】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
		lcd_disp_pdmenu( 0, 10, &com_view_tbl[com_menu_viewpos], max_cnt, com_menu_fpos_work, " VALUE", lcd_set.lcd1.directin, cursor);
	}
	/// 【LCD表示方向：縦方向】
	else
	{
		////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
		lcd_disp_pdmenu( 7, 0, &com_view_tbl[com_menu_viewpos], max_cnt, com_menu_fpos_work, " VALUE", lcd_set.lcd1.directin, cursor);
	}
//@[B021] 2015-03-11 変更(三並) start
//@	///【計測値種別番号(バックアップ)が (電力以上 かつ 周波数以下) または 漏洩電流以上】
//@	if( ((backup_meter_num >= DISP_P) && (backup_meter_num <= DISP_HZ)) ||
//@		(backup_meter_num >= DISP_IG) )
//@	{
//@		////電力～周波数、漏電は、PHASEは「-」表示
//@		////【計測値種別番号(バックアップ)が 漏洩電流以上】
//@		if(backup_meter_num >= DISP_IG)
//@		{
//@			////【計測値種別番号(バックアップ)が アラーム画面以上】
//@			if(backup_meter_num >= DISP_AL)
//@			{
//@				///// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@				lcd_disp_guide( 0x03,strtbl_item[backup_meter_num-3],NULL,NULL);
//@			}
//@			else
//@			{
//@				///// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@				lcd_disp_guide( 0x03,strtbl_item[backup_meter_num-2],NULL,NULL);
//@			}
//@		}
//@		////【その他】
//@		else
//@		{
//@			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@			lcd_disp_guide( 0x03,strtbl_item[backup_meter_num],NULL,NULL);
//@		}
//@	}
//@	///【その他】
//@	else
//@	{
//@		////【計測値種別番号(バックアップ)が電流】
//@		if(backup_meter_num == DISP_I)
//@		{
//@			/////【計測値種別番号(バックアップ)をチェック】
//@			switch(backup_disp_num)
//@			{
//@				//////1相電流現在値または
//@				case A_1_CUR:		
//@				//////2相電流現在値または
//@				case A_2_CUR:		
//@				//////3相電流現在値または
//@				case A_3_CUR:		
//@				//////N相電流現在値の時
//@				case A_N_CUR:		
//@					/////// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@					lcd_disp_guide( 0x03,strtbl_item[0],strtbl_phase[backup_disp_num],NULL);
//@					break;
//@				//////1相電流デマンド値または
//@				case A_1_DMD:		
//@				//////2相電流デマンド値または
//@				case A_2_DMD:		
//@				//////3相電流デマンド値または
//@				case A_3_DMD:		
//@				//////N相電流デマンド値の時
//@				case A_N_DMD:		
//@					/////// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@					lcd_disp_guide( 0x03,strtbl_item[0],strtbl_phase[backup_disp_num-A_1_DMD],NULL);
//@					break;
//@				//////各相電流現在値
//@				case A_ALL_CUR:		
//@					//現在値 ALL
//@					/////// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@					lcd_disp_guide( 0x03,strtbl_item[0],strtbl_phase[4],NULL);
//@					break;
//@				//////各相電流デマンド値
//@				case A_ALL_DMD:		
//@					/////// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@					lcd_disp_guide( 0x03,strtbl_item[0],strtbl_phase[4],NULL);
//@					break;
//@				//////電流デマンド最大値
//@				case A_DMD_MAX:		
//@					/////// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@					lcd_disp_guide( 0x03,strtbl_item[0],NULL,NULL);
//@					break;
//@				//////【その他】
//@				default:
//@					break;
//@			}
//@		}
//@		////【計測値種別番号が電圧】
//@		else if(backup_meter_num == DISP_V)
//@		{
//@			/////【計測値種別番号(バックアップ)をチェック】
//@			switch(backup_disp_num)
//@			{
//@				//////1-2相間電圧現在値または
//@				case V_1_2_CUR:			
//@				//////2-3相間電圧現在値または
//@				case V_2_3_CUR:				
//@				//////3-1相間電圧現在値または
//@				case V_3_1_CUR:				
//@				//////1-N相間電圧現在値または
//@				case V_1_N_CUR:				
//@				//////2-N相間電圧現在値または
//@				case V_2_N_CUR:				
//@				//////3-N相間電圧現在値の時
//@				case V_3_N_CUR:				
//@					/////// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@					lcd_disp_guide( 0x03,strtbl_item[1],strtbl_phase[backup_disp_num+5],NULL);
//@					break;
//@					
//@				//////各相間電圧現在値1-2～3-1または
//@				case V_ALL_CUR_123:			
//@					/////// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@					lcd_disp_guide( 0x03,strtbl_item[1],strtbl_phase[4],NULL);
//@					break;
//@					
//@				//////各相間電圧現在値1-N～3-Nの時
//@				case V_ALL_CUR_N:			
//@					/////// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@					lcd_disp_guide( 0x03,strtbl_item[1],strtbl_phase[12],NULL);
//@					break;
//@					
//@				//////平均電圧現在値
//@				case V_AVG_CUR:
//@					/////// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@					lcd_disp_guide( 0x03,strtbl_item[1],strtbl_phase[11],NULL);
//@					break;
//@					
//@				//////全相間電圧最大値
//@				case V_ALL_MAX:
//@					/////// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@					lcd_disp_guide( 0x03,strtbl_item[1],NULL,NULL);
//@					break;
//@					
//@				//////【その他】
//@				default:
//@					break;
//@			}
//@		}
//@		////【計測値種別番号(バックアップ)が高調波電流（実効値）】
//@		else if(backup_meter_num == DISP_HI_1)   
//@		{
//@			/////【計測値種別番号(バックアップ)が各相総合高調波電流現在値】
//@			if (backup_disp_num == HI_A_ALL_CUR_TOTAL)
//@			{
//@				////// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@				lcd_disp_guide( 0x03,strtbl_item[9],strtbl_phase[4],NULL);
//@			}
//@			/////【計測値種別番号(バックアップ)が 1～N相総合高調波現在値】
//@			else if((backup_disp_num == HI_A_1_CUR_TOTAL) ||
//@					(backup_disp_num == HI_A_2_CUR_TOTAL) ||
//@					(backup_disp_num == HI_A_3_CUR_TOTAL) ||
//@					(backup_disp_num == HI_A_N_CUR_TOTAL) )
//@			{
//@				//////【計測値種別番号(バックアップ)が 1相総合高調波現在値】
//@				if(backup_disp_num == HI_A_1_CUR_TOTAL)
//@				{
//@					/////// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@					lcd_disp_guide( 0x03,strtbl_item[9],strtbl_phase[0],NULL);
//@				}
//@				//////【その他】
//@				else
//@				{
//@					/////// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@					lcd_disp_guide( 0x03,strtbl_item[9],strtbl_phase[backup_disp_num/10],NULL);
//@				}
//@			}
//@			/////【計測値種別番号(バックアップ)が 各相x次高調波電流現在値】
//@			else if((backup_disp_num >= HI_A_ALL_CUR_1ST) && 
//@					(backup_disp_num <= HI_A_ALL_CUR_19TH) )
//@			{
//@				////// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@				lcd_disp_guide( 0x03,strtbl_item[9],strtbl_phase[4],NULL);
//@			}
//@			/////【計測値種別番号(バックアップ)が 1相x次高調波電流現在値】
//@			else if((backup_disp_num >= HI_A_1_CUR_1ST) && 
//@					(backup_disp_num <= HI_A_1_CUR_19TH) )
//@			{
//@				////// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@				lcd_disp_guide( 0x03,strtbl_item[9],strtbl_phase[0],NULL);
//@			}
//@			/////【計測値種別番号(バックアップ)が 2相x次高調波電流現在値】
//@			else if((backup_disp_num >= HI_A_2_CUR_1ST) && 
//@					(backup_disp_num <= HI_A_2_CUR_19TH) )
//@			{
//@				////// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@				lcd_disp_guide( 0x03,strtbl_item[9],strtbl_phase[1],NULL);
//@			}
//@			/////【計測値種別番号(バックアップ)が 3相x次高調波電流現在値】
//@			else if((backup_disp_num >= HI_A_3_CUR_1ST) && 
//@					(backup_disp_num <= HI_A_3_CUR_19TH) )
//@			{
//@				////// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@				lcd_disp_guide( 0x03,strtbl_item[9],strtbl_phase[2],NULL);
//@			}
//@			/////【計測値種別番号(バックアップ)が N相x次高調波電流現在値】
//@			else if((backup_disp_num >= HI_A_N_CUR_1ST) && 
//@					(backup_disp_num <= HI_A_N_CUR_19TH) )
//@			{
//@				////// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@				lcd_disp_guide( 0x03,strtbl_item[9],strtbl_phase[3],NULL);
//@			}
//@			/////【その他】
//@			else
//@			{
//@				//無処理
//@			}
//@		}
//@		//// 【計測値種別番号(バックアップ)が 高調波電流（最大値）】
//@		else if(backup_meter_num == DISP_HI_MAX)
//@		{
//@			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@			lcd_disp_guide( 0x03,strtbl_item[9],NULL,NULL);
//@		}
//@		//// 【計測値種別番号(バックアップ)が 高調波電流（デマンド値）】
//@		else if(backup_meter_num == DISP_HI_DEMD)  
//@		{
//@			//// 【計測値種別番号(バックアップ)をチェック】
//@			switch(backup_disp_num)
//@			{
//@				//////1相高調波(総合)デマンド値または
//@				case HI_A_1_DMD:	
//@				//////2相高調波(総合)デマンド値または
//@				case HI_A_2_DMD:		
//@				//////3相高調波(総合)デマンド値または
//@				case HI_A_3_DMD:	
//@				//////N相高調波(総合)デマンド値の時
//@				case HI_A_N_DMD:	
//@					/////// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@					lcd_disp_guide( 0x03,strtbl_item[9],strtbl_phase[backup_disp_num],NULL);
//@					break;
//@				//////各相高調波(総合)デマンド値
//@				case HI_A_ALL_DMD:		
//@					/////// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@					lcd_disp_guide( 0x03,strtbl_item[9],strtbl_phase[4],NULL);
//@					break;
//@				//////全相高調波(総合)デマンド最大値
//@				case HI_A_DMD_MAX:	
//@					/////// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@					lcd_disp_guide( 0x03,strtbl_item[9],NULL,NULL);
//@					break;
//@				//////【その他】
//@				default:
//@					break;
//@			}
//@		}
//@		//// 【計測値種別番号(バックアップ)が 高調波電流（含有率）】
//@		else if(backup_meter_num == DISP_HI_2)  
//@		{
//@			/////【計測値種別番号(バックアップ)が各相総合高調波含有率現在値以上】
//@			if (backup_disp_num >= HI_PCT_ALL_CUR_TOTAL)
//@			{
//@				////// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@				lcd_disp_guide( 0x03,strtbl_item[backup_meter_num-2],strtbl_phase[4],NULL);
//@			}
//@			/////【計測値種別番号(バックアップ)がN相総合高調波含有率現在値以上】
//@			else if (backup_disp_num >= HI_PCT_N_CUR_TOTAL)
//@			{
//@				////// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@				lcd_disp_guide( 0x03,strtbl_item[backup_meter_num-2],strtbl_phase[3],NULL);
//@			}
//@			/////【計測値種別番号(バックアップ)が3相総合高調波含有率現在値以上】
//@			else if (backup_disp_num >= HI_PCT_3_CUR_TOTAL)
//@			{
//@				////// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@				lcd_disp_guide( 0x03,strtbl_item[backup_meter_num-2],strtbl_phase[2],NULL);
//@			}
//@			/////【計測値種別番号(バックアップ)が2相総合高調波含有率現在値以上】
//@			else if (backup_disp_num >= HI_PCT_2_CUR_TOTAL)
//@			{
//@				////// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@				lcd_disp_guide( 0x03,strtbl_item[backup_meter_num-2],strtbl_phase[1],NULL);
//@			}
//@			/////【計測値種別番号(バックアップ)が1相 高調波含有率現在値】
//@			else
//@			{
//@				////// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@				lcd_disp_guide( 0x03,strtbl_item[backup_meter_num-2],strtbl_phase[0],NULL);
//@			}
//@		}
//@		////【その他】
//@		else
//@		{
//@			/////無処理
//@		}
//@	}
	/// 計測画面メニュー表示中のガイド行設定処理を実行する。
	set_lcd_measure_guide(backup_meter_num,backup_disp_num,0x03);
//@[B021] 2015-03-11 変更(三並) end

}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LCD画面表示（検相表示）									
  ﾓｼﾞｭｰﾙ番号	: 1.1.4.31													
  機能 			: 検相表示画面												
  呼出し		: void set_lcd_seq_disp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void set_lcd_seq_disp(void)
{
	///【LCD表示方向：横方向】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		//// 文字列セット(Z.100)を実行する
		str_set(1, 1, strtbl_seq[0], HANC, SET_LCD_CORSS, DIS_NORMAL);
		
//@[-11] 2014-10-25 追加(三並) start
//@ [D037] 2016-07-15 変更(香川)start
//@		////【内部通信が旧フォーマットの場合】
//@		if(check_master_format_pnl() == OFF)
		////【検相表示ありでない場合】
		if( chk_seq_disp_onoff() != DISP_OK )
//@ [D037] 2016-07-15 変更(香川)end
		{
			///// 文字列セット(Z.100)を実行する
			str_set(2, 2, strtbl_seq[3], HANC, SET_LCD_CORSS, DIS_NORMAL);
			///// 文字列セット(Z.100)を実行する
			str_set(3, 2, strtbl_seq[3], HANC, SET_LCD_CORSS, DIS_NORMAL);
		}
		////【相順情報が0】
		else if(d_meter.mdu.ext.val.linec_sts == 0)
		{
			///// 文字列セット(Z.100)を実行する
			str_set(2, 2, strtbl_seq[1], HANC, SET_LCD_CORSS, DIS_REVERSE);
			///// 文字列セット(Z.100)を実行する
			str_set(3, 2, strtbl_seq[2], HANC, SET_LCD_CORSS, DIS_NORMAL);
		}
		////【その他】
		else
		{
			///// 文字列セット(Z.100)を実行する
			str_set(2, 2, strtbl_seq[1], HANC, SET_LCD_CORSS, DIS_NORMAL);
			///// 文字列セット(Z.100)を実行する
			str_set(3, 2, strtbl_seq[2], HANC, SET_LCD_CORSS, DIS_REVERSE);
		}
//@[-11] 2014-10-25 追加(三並) end
	}
	///【LCD表示方向：縦方向】
	else
	{
		//// 文字列セット(Z.100)を実行する
		str_set(6, 2, strtbl_seq[0], HANC, lcd_set.lcd1.directin, DIS_NORMAL);
//@[-11] 2014-10-25 追加(三並) start
//@ [D037] 2016-07-15 変更(香川)start
//@		////【内部通信が旧フォーマットの場合】
//@		if(check_master_format_pnl() == OFF)
		////【検相表示ありでない場合】
		if( chk_seq_disp_onoff() != DISP_OK )
//@ [D037] 2016-07-15 変更(香川)end
		{
			///// 文字列セット(Z.100)を実行する
			str_set(5, 3, strtbl_seq[3], HANC, lcd_set.lcd1.directin, DIS_NORMAL);
			///// 文字列セット(Z.100)を実行する
			str_set(5, 4, strtbl_seq[3], HANC, lcd_set.lcd1.directin, DIS_NORMAL);
		}
		////【相順情報が0】
		else if(d_meter.mdu.ext.val.linec_sts == 0)
		{
			///// 文字列セット(Z.100)を実行する
			str_set(5, 3, strtbl_seq[1], HANC, lcd_set.lcd1.directin, DIS_REVERSE);
			///// 文字列セット(Z.100)を実行する
			str_set(5, 4, strtbl_seq[2], HANC, lcd_set.lcd1.directin, DIS_NORMAL);
		}
		////【その他】
		else
		{
			///// 文字列セット(Z.100)を実行する
			str_set(5, 3, strtbl_seq[1], HANC, lcd_set.lcd1.directin, DIS_NORMAL);
			///// 文字列セット(Z.100)を実行する
			str_set(5, 4, strtbl_seq[2], HANC, lcd_set.lcd1.directin, DIS_REVERSE);
		}
//@[-11] 2014-10-25 追加(三並) end
	}
	/// ガイド表示FSEL用(LIB.LCD.3)を実行する
	lcd_disp_guide( 0x07,strtbl_item[ITEM_SEQ],NULL,NULL);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LCD画面表示（FREE画面）									
  ﾓｼﾞｭｰﾙ番号	: 1.1.4.32													
  機能 			: 計測FREE画面												
  呼出し		: void set_lcd_free_disp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void set_lcd_free_disp(void)
{
	uchar item = 0xFF;					///ローカルデータ：アイテム(初期値:0xFF)
	uchar phase = 0xFF;					///ローカルデータ：フェイズ(初期値:0xFF)
	uchar value = 0xFF;					///ローカルデータ：バリュー(初期値:0xFF)
	uchar dmt = 0;						///ローカルデータ：デマンド値(初期値:0)
	TIME_DATA *occur = NULL;			///ローカルデータ：テーブル(初期値:NULL)
	const uchar *unit = NULL;			///ローカルデータ：ユニット(初期値:NULL)
//	uchar is_signal = 0;				///ローカルデータ：点滅判定(初期値:0)
	uchar is_signal[2] = {0,0};			///ローカルデータ：点滅判定(初期値:0)
	uchar itemNum = 0xFF;				///ローカルデータ：計測値取得(初期値:0xFF)
	uchar itemNo = 0xFF;				///ローカルデータ：アイテム計測値(初期値:0xFF)
	uchar i;							///ローカルデータ：カウンタ
    
	///表示値を0クリア
	com_value[0] = 0;
	///小数点位置を0クリア
	com_db[0] = 0;
	///表示値LCD表示用を0クリア
	com_value_lcd[0] = NULL;
  
	///【LCD表示方向：横方向】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		//// 文字列セット(Z.100)を実行する
//@ [A114] 2015-01-22 変更(三並) start
//@		str_set(0, 6, strtbl_page[free_page_num], HANC, SET_LCD_CORSS, DIS_NORMAL);
//@ [D001] 2016-06-09 変更(香川)start
//@		str_set(0, 6, strtbl_page[dispsts.meter.lcd.disp_num], HANC, SET_LCD_CORSS, DIS_NORMAL);
		str_set(0, 6, strtbl_page[dispsts.meter.lcd.meter_num-DISP_FREE_1], HANC, SET_LCD_CORSS, DIS_NORMAL);
//@ [D001] 2016-06-09 変更(香川)end
//@ [A114] 2015-01-22 変更(三並) end
//@ [D001] 2016-06-14 削除(香川)start
//@		//// 文字列セット(Z.100)を実行する
//@		str_set(0, 14, "@,", HANC, SET_LCD_CORSS, DIS_NORMAL);
//@ [D001] 2016-06-14 削除(香川)end
	}
	///【LCD表示方向：縦方向】
	else
	{
		//// 文字列セット(Z.100)を実行する
//@ [A114] 2015-01-22 変更(三並) start
//@		str_set(7, 0, strtbl_page[free_page_num], HANC, lcd_set.lcd1.directin, DIS_NORMAL);
//@ [D001] 2016-06-09 変更(香川)start
//@		str_set(7, 0, strtbl_page[dispsts.meter.lcd.disp_num], HANC, lcd_set.lcd1.directin, DIS_NORMAL);
		str_set(7, 0, strtbl_page[dispsts.meter.lcd.meter_num-DISP_FREE_1], HANC, lcd_set.lcd1.directin, DIS_NORMAL);
//@ [D001] 2016-06-09 変更(香川)end
//@ [A114] 2015-01-22 変更(三並) end
//@ [D001] 2016-06-14 削除(香川)start
//@		//// 文字列セット(Z.100)を実行する
//@		str_set(1, 1, "<>", HANC, lcd_set.lcd1.directin, DIS_NORMAL);
//@ [D001] 2016-06-14 削除(香川)end
	}

	/// 計測値種別に該当するLCD表示処理を行う
	///Loop 1 start
	for(i = 0;i<2;i++)
	{
		////【FREE画面でのページ位置をチェック】
//@ [A114] 2015-01-22 変更(三並) start
//@		switch(free_page_num)
//@ [D001] 2016-06-09 変更(香川)start
//@		switch(dispsts.meter.lcd.disp_num)
		switch(dispsts.meter.lcd.meter_num)
//@ [D001] 2016-06-09 変更(香川)end
//@ [A114] 2015-01-22 変更(三並) end
		{
			///// 1/4 PAGE(14)
//@ [D001] 2016-06-09 変更(香川)start
//@			case 0:
			case DISP_FREE_1:
//@ [D001] 2016-06-09 変更(香川)end
				//////アイテムにFREE画面登録(ITEM)を格納
				item = lcd_set.lcd3.meter_free_sel[i][SET_FREE_ITEM];
				//////フェイズにFREE画面登録(PHASE)を格納
				phase = lcd_set.lcd3.meter_free_sel[i][SET_FREE_PHASE];
				//////バリューにFREE画面登録(VALUE)を格納
				value = lcd_set.lcd3.meter_free_sel[i][SET_FREE_VALUE];
				break;
			///// 2/4 PAGE(15)
//@ [D001] 2016-06-09 変更(香川)start
//@			case 1:
			case DISP_FREE_2:
//@ [D001] 2016-06-09 変更(香川)end
				//////アイテムにFREE画面登録(ITEM)を格納			
				item = lcd_set.lcd3.meter_free_sel[i+2][SET_FREE_ITEM];
				//////フェイズにFREE画面登録(PHASE)を格納				
				phase = lcd_set.lcd3.meter_free_sel[i+2][SET_FREE_PHASE];
				//////バリューにFREE画面登録(VALUE)を格納				
				value = lcd_set.lcd3.meter_free_sel[i+2][SET_FREE_VALUE];
				break;
			///// 3/4 PAGE(16)	
//@ [D001] 2016-06-09 変更(香川)start
//@			case 2:
			case DISP_FREE_3:
//@ [D001] 2016-06-09 変更(香川)end
				//////アイテムにFREE画面登録(ITEM)を格納			
				item = lcd_set.lcd3.meter_free_sel[i+4][SET_FREE_ITEM];
				//////フェイズにFREE画面登録(PHASE)を格納				
				phase = lcd_set.lcd3.meter_free_sel[i+4][SET_FREE_PHASE];
				//////バリューにFREE画面登録(VALUE)を格納				
				value = lcd_set.lcd3.meter_free_sel[i+4][SET_FREE_VALUE];
				break;
			///// 4/4 PAGE(17)
//@ [D001] 2016-06-09 変更(香川)start
//@			case 3:
			case DISP_FREE_4:
//@ [D001] 2016-06-09 変更(香川)end
				//////アイテムにFREE画面登録(ITEM)を格納			
				item = lcd_set.lcd3.meter_free_sel[i+6][SET_FREE_ITEM];
				//////フェイズにFREE画面登録(PHASE)を格納				
				phase = lcd_set.lcd3.meter_free_sel[i+6][SET_FREE_PHASE];
				//////バリューにFREE画面登録(VALUE)を格納				
				value = lcd_set.lcd3.meter_free_sel[i+6][SET_FREE_VALUE];
				break;
			/////【その他】
			default:
				//////無処理
				break;
		}

		///設定されているかチェックする。
		///【アイテムが設定なし】
		if( item != SET_FREE_NOTHING)
		{
			/////アイテムを配列用に変換(デクリメント)する。
			item--;
//@ [D026] 2016-07-05 変更(香川)start
//@			/////【計測値種別毎表示ON/OFFをISEL設定値確認用テーブルでマスクした値が0以外】
//@			if((lcd_set.lcd3.meter_view & isel_chk_tbl[item]) != 0)
			/////【ITEM表示有無がONの場合】
			if (chk_item_disp_onoff(item) != OFF)
//@ [D026] 2016-07-05 変更(香川)end
			{
				//////【アイテムが高調波電流（含有率)以上】
				if(item >= ITEM_HI_PCT)
				{
					///////高調波、デマンド値、最大値のステータス分＋する。
					itemNo=item + 2;
				}
				//////【その他】
				else
				{
					///////そのまま。
					itemNo = item;
				}
				//////【アイテムをチェック】
				switch(item)
				{
					///////  電流
					case ITEM_I:	
//@ [B026] 2015-02-19 削除(三並)start
//@						/////////DEMANDありをセットする。
//@						dmt = 1;
//@ [B026] 2015-02-19 削除(三並)end
						////////【バリューがCURRENT】
						if(value == 0)
						{
							/////////計測値取得用変数へ代入
							itemNum = (A_1_CUR + phase);
						}
						////////【バリューがDEMAND】	
						else if(value == 1)
						{
							/////////計測値取得用変数へ代入
							itemNum = (A_1_DMD + phase);
							
						}
//@ [D038] 2016-07-26 変更(三並)start
						////////【バリューがD_MAXP】	
						else if(value == 3)
						{
							/////////計測値取得用変数へ代入
							itemNum = A_MAX_DMD_CUR;
							/////////表示用に変換(フェイズに11格納、バリューに33格納)
							phase = 11;
							value = 33;
						}
//@ [D038] 2016-07-26 変更(三並)end
						////////【バリューがD_MAX】
						else
						{
							/////////計測値取得用変数へ代入
							itemNum = A_DMD_MAX;
							/////////表示用に変換(フェイズに11格納、バリューに2格納)
							phase = 11;
							value = 2;
						}
						////////【ユニットに表示文字列[A]を格納】
						unit = strtbl_unit[0];
						break;
					///////電圧
					case ITEM_V:	
						/////////【バリューがMAX】
						if(value == 1)
						{
							/////////計測値取得用変数へ代入
							itemNum = (V_ALL_MAX);
							/////////表示用に変換(フェイズに10格納、バリューに0格納)
							phase = 11;
							value = 3;
						}
						/////////【フェイズがAVG】
						else if(phase == 6)
						{
							/////////計測値取得用変数へ代入
							itemNum = (V_AVG_CUR);
							/////////表示用に変換(フェイズに10格納、バリューに0格納)
							phase = 10;
							value = 0;
						}
						/////////【各相間電圧】
						else
						{
							//////////計測値取得用変数へ代入
							itemNum = (V_1_2_CUR + phase);
							//////////表示用に変換(フェイズに+4)
							phase = phase+4;
						}
						/////////【ユニットに表示文字列[V]を格納】
						unit = strtbl_unit[1];
						break;
					///////力率	
					case ITEM_PF:		
						////////【バリューがCURRENT】	
						if(value == PF_CURRENT)
						{
							/////////計測値取得用変数へ代入
							itemNum = PF_CURRENT;
							/////////表示用に変換(フェイズに11格納、バリューに0格納))
							phase = 11;
							value = 0;
						}
						////////【その他】
						else
						{
							/////////計測値取得用変数へ代入
							itemNum = PF_MAX;
							/////////表示用に変換(フェイズに11格納、バリューに3格納)
							phase = 11;
							value = 3;
						}
						/////////【ユニットに表示文字列[%]を格納】
						unit = strtbl_unit[9];
						break;
					///////高調波電流（実効値）（最大値）（デマンド値）
					case ITEM_HI_A:	
						////////【バリューがCURRENT】
//@[A111] 2015-01-19 変更(香川) start
//@						if(value == 0)
//@						{
//@							/////////計測値取得用変数へ代入
//@							itemNum = ( phase * HI_A_2_CUR_TOTAL ) + value;
//@							/////////表示用に変換(バリューに+5)
//@							value = value + 5;
//@						}
						////////【VALUE値が4の場合】
						if(value == 4)
						{
							/////////計測値取得用変数へ代入
							itemNum = ( phase * HI_A_2_CUR_TOTAL );
						}
//@[A111] 2015-01-19 変更(香川) end
						////////【バリューがDEMAND または D_MAX】
						else if((value == 1) || (value == 2))
						{
							/////////高調波は３つに分かれているので、デマンド値取得用itemNoに変更する。
							itemNo = itemNo + 2;
							/////////【バリューがDEMAND】
							if(value == 1)
							{
								//////////計測値取得用変数へ代入
								itemNum = HI_A_1_DMD + phase;
							}
							/////////【その他】
							else
							{
								//////////計測値取得用変数へ代入
								itemNum = HI_A_DMD_MAX;
								//////////表示用に変換(フェイズに11格納、バリューに2格納)
								phase = 11;
								value = 2;
							}
						}
//@[A111] 2015-01-19 追加(香川) start
						////////【バリューが現在値】
						else if((value > 4) && (value <= 14))
						{
							////////計測値取得用変数へ代入
							itemNum = ( phase * HI_A_2_CUR_TOTAL ) + ( value - 4 );
						}
						////////【バリューが最大値】
						else if((value >= 15) && (value <= 24))
						{
							/////////高調波は３つに分かれているので、最大値取得用itemNoに変更する。
							itemNo = itemNo + 1;
							////////計測値取得用変数へ代入
							itemNum = value - 15;
							/////////表示用に変換(フェイズに11格納、バリューに+1)
							value = value + 1;
							phase = 11;
						}
//@[A111] 2015-01-19 追加(香川) end
						////////【その他】	
						else
						{
//@[A111] 2015-01-19 変更(香川) start
//@							/////////高調波は３つに分かれているので、最大値取得用itemNoに変更する。
//@							itemNo = itemNo + 1;
//@							////////計測値取得用変数へ代入
//@							itemNum = value - 3;
//@							/////////表示用に変換(フェイズに11格納、バリューに+14)
//@							value = value + 14;
//@							phase = 11;
							/////////計測値取得用変数へ代入
							itemNum = 0;
							/////////表示用に変換(フェイズに0格納、バリューに4格納)
							value = 4;
							phase = 0;
//@[A111] 2015-01-19 変更(香川) end
						}
						////////【ユニットに表示文字列[A]を格納】
						unit = strtbl_unit[0];
						break;
					///////高調波電流（含有率）
					case ITEM_HI_PCT:
						////////計測値取得用変数へ代入
						itemNum = ( phase * HI_PCT_2_CUR_TOTAL ) + value;
//@[A111] 2015-01-19 変更(香川) start
//@						////////表示用に変換(バリューに+5)
//@						value = value + 5;
						////////表示用に変換(バリューに+4)
						value = value + 4;
//@[A111] 2015-01-19 変更(香川) end
						////////【ユニットに表示文字列[%]を格納】
						unit = strtbl_unit[9];
						break;
					///////漏洩電流
					case ITEM_IG:	
						////////表示用に変換(フェイズに11格納)
						phase = 11;
						////////計測値取得用変数へ代入
						itemNum = value;
						////////【計測値取得用変数をチェック】
						switch(itemNum)
						{
							/////////漏電フィルターON現在値
							case IO_CURRENT:			
								//////////表示用に変換(バリューに26を格納)
								value = 26;
								break;
							/////////漏電フィルターONデマンド値
							case IO_DEMAND:				
								//////////表示用に変換(バリューに28を格納)
								value = 28;
								break;
							/////////漏電フィルターONデマンド最大値
							case IO_DMD_MAX:			
								//////////表示用に変換(バリューに30を格納)
								value = 30;
								break;
							/////////漏電フィルターOFF現在値
							case IO_CURRENT_F_OFF:		
								//////////表示用に変換(バリューに27を格納)
								value = 27;
								break;
							/////////漏電フィルターOFFデマンド値
							case IO_DEMAND_F_OFF:		
								//////////表示用に変換(バリューに29を格納)
								value = 29;
								break;
							/////////漏電フィルターOFFデマンド最大値
							case IO_DMD_MAX_F_OFF:		
								//////////表示用に変換(バリューに31を格納)
								value = 31;
								break;
							///////
							default:
								//////////無処理
								break;
						}
						////////【ユニットに表示文字列[mA]を格納】
						unit = strtbl_unit[11];
						break;
					///////【その他】
					default:
						////////計測値取得用変数へ代入
						itemNum = value;
						////////表示用に変換(フェイズに11を格納)
						phase = 11;
						////////  電力
						if( ITEM_P == item)
						{
							/////////【ユニットに表示文字列[kW]を格納】
							unit = strtbl_unit[3];
						}
						////////  無効電力
						else if( ITEM_Q == item) 
						{
							/////////【ユニットに表示文字列[kvar]を格納】
							unit = strtbl_unit[5];
						}
						////////  電力量(消費)
						else if( ITEM_I_EP == item)
						{
							/////////【ユニットに表示文字列[kWh]を格納】
							unit = strtbl_unit[6];
						}
						////////  電力量(回生)
						else if( ITEM_EPREG == item)
						{
							/////////【ユニットに表示文字列[kWh]を格納】
							unit = strtbl_unit[6];
						}
						////////  無効電力量
						else if( ITEM_EQ == item)
						{
							/////////【ユニットに表示文字列[kvarh]を格納】
							unit = strtbl_unit[8];
						}
						////////  周波数
						else
						{
							/////////【ユニットに表示文字列[Hz]を格納】
							unit = strtbl_unit[10];
						}
						break;
				}
//@ [B026] 2015-02-19 追加(三並)start
				//////【バリューがDEMAND または D_MAXまたは DM/F(漏電フィルターONデマンド値)以上の場合】
				if((value == 1) || (value == 2) || (value >=28))
				{
					///////DEMAND時限表示ありをセットする。
					dmt = 1;
				}
				else
				{
					///////DEMAND時限表示なしをセットする。
					dmt = 0;
				}
//@ [B026] 2015-02-19 追加(三並)end
				//////【アイテムが関数テーブル内の場合のみ関数テーブルをコールする】
				if(itemNo < GET_LCD_DATA_MAX)
				{
					///////FREE画面計測値表示処理
//					get_lcd_func_tbl[itemNo](itemNum,&com_value[0],&com_db[0],occur,&is_signal);
					get_lcd_func_tbl[itemNo](itemNum,&com_value[0],&com_db[0],&occur,&is_signal[i]);
				}
//@[-11] 2014-10-25 追加(三並) start
				//////力率の場合は、is_signalを「LEAD」「LAG」表示有無に使用するので、
				//////ここで点滅判定する。
				//////【アイテム計測値が力率】
				if(itemNo == ITEM_PF)
				{
					////////デマンド時限を間借りして表示する。
					dmt = is_signal[i]+2;
					/////// -50.0%～50.0% 範囲外（-50.0%、50.0%も含む）の場合、力率データ点滅表示
					///////【表示値LCD表示用が500L以下】
					if (com_value[0] <= 500L)
					{
						////////点滅判定がON
						is_signal[i] = ON;
						////////表示値LCD表示用に500Lを格納
						com_value[0] = 500L;
					}
//@[A113] 2015-01-22 追加(壬生) start
					///////【その他】
					else
					{
						////////点滅判定がOFF
						is_signal[i] = OFF;
					}
//@[A113] 2015-01-22 追加(壬生) end
				}
//@[-11] 2014-10-25 追加(三並) end
//@[A113] 2015-01-22 変更(壬生) start
//@				if((i == 0) || (is_signal[0] == OFF))
//@				{
//@					////// 点滅制御 (A.4)
//@					cntrl_blink(is_signal[i]);
//@				}
				//////【FREE画面の右(下)表示設定の場合】
				if(i == 1)
				{
					/////// 点滅制御 (A.4)
					cntrl_blink(is_signal[0] | is_signal[1]);
				}
				//////【その他】
				else
				{
					///////【FREE画面の左(上)表示が点滅有の場合】
					if(is_signal[0] == ON)
					{
						//////// 点滅制御 (A.4)
						cntrl_blink(is_signal[0]);
					}
				}
//@[A113] 2015-01-22 変更(壬生) end

				//////【点灯】
				if ((dispcnt.blink_sts == ON) || (is_signal[i] == OFF))
				{
					///////表示用バッファへポインタをセットする。
					///////初期値にNULLとしており、ここでセットしない場合は、非表示となる。
					com_value_lcd[0] = &com_value[0];
				}
//@[-11] 2014-10-25 追加(三並) start
				//////【アイテム計測値が電力量(回生)】	
				if( itemNo == ITEM_EPREG)
				{
//@ [D039] 2016-07-15 変更(香川)start
//@					///////【内部通信が旧フォーマットの場合】
//@					if(check_master_format_pnl() == OFF)
					///////【電力量(回生)表示有でない場合】
					if (chk_REGWh_disp_onoff() != DISP_OK)
//@ [D039] 2016-07-15 変更(香川)end
					{
						////////ユニットにNULLを格納
						unit = NULL;
						////////表示値LCD表示用にNULLを格納
						com_value_lcd[0] = NULL;
						////////テーブルにNULLを格納
						occur = NULL;
					}
				}
//@[-11] 2014-10-25 追加(三並) end
//@ [D035] 2016-07-26 変更(三並)start
				//////【アイテム計測値が高調波電流（含有率）】	
				if( itemNo == DISP_HI_2)
				{
					//////【バリューが総合の場合】	
					if(value == 4)
					{
						////THD表示の為、バリューをTHD(32)に変更する。
						value = 32;
					}
				}
//@ [D035] 2016-07-26 変更(三並)end
				//////取得した内容でLCDへ設定する。
				////// 計測表示パターン3(LIB.LCD.9)を実行すること
				lcd_disp_measure_free_set( item, phase, value, dmt, unit, com_value_lcd[0], com_db[0], occur,i);
			}
			/////【その他】
			else
			{
				//////非表示設定となっているので「-」表示を行う。
				////// 計測表示パターン3(LIB.LCD.9)を実行すること
				lcd_disp_measure_free_set( 0xFF, 0xFF, 0xFF, 0xFF, NULL, NULL, 0, NULL,i);
			}
		}
		////【その他】
		else
		{
			/////FREE画面未設定のため「-」表示を行う。
			///// 計測表示パターン3(LIB.LCD.9)を実行すること
			lcd_disp_measure_free_set( 0xFF, 0xFF, 0xFF, 0xFF, NULL, NULL, 0, NULL,i);
		}
		////デマンドを初期化する。
		dmt = 0;
		////ユニットにNULLを格納
		unit = NULL;
		////表示値LCD表示用にNULLを格納
		com_value_lcd[0] = NULL;
		////テーブルにNULLを格納
		occur = NULL;
	}
	///Loop 1 end
//@ [D001] 2016-06-09 変更(香川)start
//@	/// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@	lcd_disp_guide( 0x07,(uchar *)" FREE     ",NULL,NULL);
	lcd_disp_guide( 0x07,strtbl_item[ITEM_FREE_1+(dispsts.meter.lcd.meter_num-DISP_FREE_1)],NULL,NULL);
//@ [D001] 2016-06-09 変更(香川)end
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: FREE画面表示データ取得（電力量）							
  ﾓｼﾞｭｰﾙ番号	: A.19													
  機能 			: 電力量現在値、最大相電流デマンド現在値各計測値を取得する	
  呼出し		: void get_lcd_EP(uchar num,long *val,uchar *db,			
 									TIME_DATA	**pmaxtime,uchar *is_signal)	
  引数			: uchar num				表示種別指定		（入力）		
 				: long *val				表示用計測値格納	（出力）		
 				: uchar *db				小数点有無格納		（出力）		
 				: TIME_DATA	**pmaxtime	発生時刻格納		（出力）		
 				: uchar *is_signal		点滅表示有無格納	（出力）		
  戻り値		: なし														
  備考			:															
 ****************************************************************************/
void get_lcd_EP(
uchar num,						//表示種別指定		（入力）
long *val, 						//表示用計測値格納	（出力)
uchar *db,						//小数点有無格納	（出力）
TIME_DATA **pmaxtime,			//発生時刻格納		（出力）
uchar *is_signal				//点滅表示有無格納	（出力）	
)
{
	///【発生時刻がNULLでない場合】
	if(*pmaxtime != NULL)
	{
		//// 表示しないを初期値とする。
		*pmaxtime = NULL;
	}
	///点滅しないを初期値とする。
	*is_signal = 0;		

	/// 電力量現在値を表示用データに変換
	///【CT定格電流が250A以下】
	if (d_set_mon.etr.etr1.ict <= CT_RATIO_250A)
	{
		//// CT定格 250A以下の場合 0.1kWh単位
		//// VALUE毎に表示用データを算出
		////【表示種別指定チェック】
		switch (num)
		{
			///// 現在値
			case W_CURRENT:
				//////表示用計測値格納に(電力量現在値/100000LL)を格納
				*val = (long)(d_meter.mdu.wh_data / 100000LL);	
				break;
			///// デマンド値
			case W_DEMAND:
				//////表示用計測値格納に(最新１時間電力量/100000LL)を格納
				*val = (long)(d_meter.mdu_max.wh1_data / 100000LL);		
				break;
			///// デマンド最大値
			case W_DMD_MAX:
				//////表示用計測値格納に(１時間電力量最大値/100000LL)を格納
				*val = (long)(d_meter.mdu_max.wh1max_data / 100000LL);	
				////// １時間電力量最大値発生時刻を取得
				*pmaxtime = &d_meter.mdu_max.wh1max_time;
				break;
			///// その他
			default:
				////// 処理なし
				break;
		}
		////小数点有にする
		*db = 1;
	}
	///【その他】
	else
	{
		//// CT定格 400A以上の場合 1kWh単位
		//// VALUE毎に表示用データを算出
		////【表示種別指定チェック】
		switch (num)
		{
			///// 現在値
			case W_CURRENT:
			//////表示用計測値格納に(電力量現在値/1000000LL)を格納
				*val = (long)(d_meter.mdu.wh_data / 1000000LL);		
				break;
			///// デマンド値
			case W_DEMAND:
				//////表示用計測値格納に(最新１時間電力量/1000000LL)を格納
				*val = (long)(d_meter.mdu_max.wh1_data / 1000000LL);		
				break;
			///// デマンド最大値
			case W_DMD_MAX:
				//////表示用計測値格納に(１時間電力量最大値/1000000LL)を格納
				*val = (long)(d_meter.mdu_max.wh1max_data / 1000000LL);	
				////// １時間電力量最大値発生時刻を取得
				*pmaxtime = &d_meter.mdu_max.wh1max_time;
				break;
			///// その他
			default:
				////// 処理なし
				break;
		}
		////小数点無にする
		*db = 0;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: FREE画面表示データ取得（電流）							
  ﾓｼﾞｭｰﾙ番号	: A.20														
  機能 			: 各相電流現在値、各相電流デマンド値、電流デマンド最大値、	
 				  デマンド時限各計測値を取得する。							
  呼出し		: void get_lcd_I(uchar num,long *val,uchar *db,				
 									TIME_DATA	**pmaxtime,uchar *is_signal)	
  引数			: uchar num				表示種別指定		（入力）		
 				: long *val				表示用計測値格納	（出力）		
 				: uchar *db				小数点有無格納		（出力）		
 				: TIME_DATA	**pmaxtime	発生時刻格納		（出力）		
 				: uchar *is_signal		点滅表示有無格納	（出力）		
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void get_lcd_I(
uchar num,						//表示種別指定		（入力）
long *val,						//表示用計測値格納	（出力）
uchar *db,						//小数点有無格納	（出力）
TIME_DATA **pmaxtime,			//発生時刻格納		（出力）
uchar *is_signal				//点滅表示有無格納	（出力）
)
{

	ushort		i_data;							///ローカルデータ： 電流現在値
	ulong		sdi2Work[4];					///ローカルデータ： 相切替対応I2現在値用ワーク

	/// 相切替対応I2現在値用ワーク領域クリア
	memset((uchar*)sdi2Work, 0, sizeof(ulong) << 2);

	///【発生時刻がNULLでない場合】
	if(*pmaxtime != NULL)
	{
		//// 表示しないを初期値とする。
		*pmaxtime = NULL;
	}
	/// 点滅しないを初期値とする。
	*is_signal = 0;			

	/// 各相電流現在値を表示用データに変換
	///【表示種別指定がN相電流現在値以下】
	if (num <= A_N_CUR)
	{
		////【機種がMDUブレーカ(M)】
		if (d_set_mon.etr.etr1.utype == MDU_BRKR)
		{
			///// 表示データ変換（電流）(A.7)
			chg_dspData_I(d_meter.mdu.i_data[num], val, db);
			///// 点滅判定（電流）(A.14)
			*is_signal = chk_blink_I(*val, *db);
		}
		////【その他】
		else
		{
			///// 【相切替ありの場合】
			if ( ON == d_set_mon.mdu.set_phase )
			{
				////// データを入れ替えてワークへセット
				sdi2Work[0] = d_meter.etr.sdi2_m_ave[2];
				sdi2Work[1] = d_meter.etr.sdi2_m_ave[1];
				sdi2Work[2] = d_meter.etr.sdi2_m_ave[0];
				sdi2Work[3] = d_meter.etr.sdi2_m_ave[3];
			}
			/////【相切替なしの場合】
			else
			{
				////// データをそのままワークへセット
				sdi2Work[0] = d_meter.etr.sdi2_m_ave[0];
				sdi2Work[1] = d_meter.etr.sdi2_m_ave[1];
				sdi2Work[2] = d_meter.etr.sdi2_m_ave[2];
				sdi2Work[3] = d_meter.etr.sdi2_m_ave[3];
			}
			///// ETR n相Ｉ2乗現在値より電流現在値を求める
			///// 1.パーセント値算出（0.1%単位の値）
			/////   1/5×√(2×ETR n相Ｉ2乗現在値)
			///// 2.CT定格電流値の上記パーセンテージが電流現在値となる
			i_data = (ushort)((sqrt((double)(sdi2Work[num] << 1)) / (double)500.0)
							  * ict_double_tbl[d_set_mon.etr.etr1.ict]);
							  
			///// 表示データ変換（電流）(A.7)
			chg_dspData_I(i_data, val, db);
			///// 点滅判定（電流）(A.14)
			*is_signal = chk_blink_I(*val, *db);
		}
	}
	/// 各相電流デマンド値を表示用データに変換
	///【表示種別指定が 1相電流デマンド値以上 かつ 各相電流現在値未満】
	else if ((num >= A_1_DMD) && (num < A_ALL_CUR) )
	{
		//// 表示データ変換（電流）(A.7)
		chg_dspData_I(d_meter.mdu.id_data[num-A_1_DMD], val, db);
		//// 点滅判定（電流）(A.14)
		*is_signal = chk_blink_I(*val, *db);
	}
	/// MDU最大値計測データ(全相電流デマンド最大値)を表示用データに変換
	///【表示種別指定が全相電流デマンド最大値】
	else if (num == A_DMD_MAX)
	{
		//// 表示データ変換（電流）(A.7)
		chg_dspData_I(d_meter.mdu_max.id_max.data, val, db);
		//// 点滅判定（電流）(A.14)
		*is_signal = chk_blink_I(*val, *db);
		//// 発生時刻取得
		*pmaxtime = &d_meter.mdu_max.id_max.time;
	}
//@ [D038] 2016-07-26 追加(三並)start
	///【表示種別指定が最大相電流デマンド現在値】
	else if (num == A_MAX_DMD_CUR)
	{
		//// 最大相電流デマンド現在値を表示用データに変換
		//// 表示データ変換（電流）(A.7)を実行する
		chg_dspData_I(d_meter.mdu.iapd_max_data, val, db);
		//// 点滅判定（電流）(A.14)
		*is_signal = chk_blink_I(*val, *db);
	}
//@ [D038] 2016-07-26 追加(三並)end
	///【その他】
	else
	{
		//// 無処理
	}
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: FREE画面表示データ取得（漏洩電流）						
  ﾓｼﾞｭｰﾙ番号	: A.21														
  機能 			: 漏洩電流現在値、高調波含有漏洩電流現在値、漏洩電流デマンド
 				  現在値、高調波含有漏洩電流デマンド現在値、漏洩電流デマンド
 				  最大値、高調波含有漏洩電流デマンド最大値、デマンド時限	
 				  各計測値を取得する。										
  呼出し		: void get_lcd_IG(uchar num,long *val,uchar *db,			
 									TIME_DATA	**pmaxtime,uchar *is_signal)	
  引数			: uchar num				表示種別指定		（入力）		
 				: long *val				表示用計測値格納	（出力）		
 				: uchar *db				小数点有無格納		（出力）		
 				: TIME_DATA	**pmaxtime	発生時刻格納		（出力）		
 				: uchar *is_signal		点滅表示有無格納	（出力）		
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void get_lcd_IG(
uchar num,						//表示種別指定		（入力）	
long *val,						//表示用計測値格納	（出力）
uchar *db,						//小数点有無格納	（出力）
TIME_DATA **pmaxtime,			//発生時刻格納		（出力）
uchar *is_signal				//点滅表示有無格納	（出力）
)
{
	///【発生時刻がNULLでない場合】
	if(*pmaxtime != NULL)
	{
		//// 表示しないを初期値とする。
		*pmaxtime = NULL;
	}
	/// 点滅しないを初期値とする。
	*is_signal = 0;			
	
	/// 漏洩電流現在値、高調波含有漏洩電流現在値を表示用データに変換
	///【表示種別指定が漏電フィルターON現在値】
	if (num == IO_CURRENT )
	{
		//// 漏洩電流現在値
		//// 表示データ変換（漏洩電流）(A.8)	
		chg_dspData_IG(d_meter.mdu.ig_data, val, db);
		//// 点滅判定（漏洩電流）(A.15)
		*is_signal = chk_blink_IG(*val, *db);
	}
	///【表示種別指定が漏電フィルターOFF現在値】
	else if ( num == IO_CURRENT_F_OFF )
	{
		//// 高調波含有漏洩電流現在値
		//// 表示データ変換（漏洩電流）(A.8)
		chg_dspData_IG(d_meter.mdu.igh_data, val, db);
		//// 点滅判定（漏洩電流）(A.15)
		*is_signal = chk_blink_IG(*val, *db);
	}
	/// 漏洩電流デマンド現在値、高調波含有漏洩電流デマンド現在値を表示用データに変換
	///【表示種別指定が漏電フィルターONデマンド値】
	else if (num == IO_DEMAND)
	{
		//// 漏洩電流デマンド現在値
		//// 表示データ変換（漏洩電流）(A.8)
		chg_dspData_IG(d_meter.mdu.igd_data, val, db);
		//// 点滅判定（漏洩電流）(A.15)
		*is_signal = chk_blink_IG(*val, *db);
	}
	///【表示種別指定が漏電フィルターOFFデマンド値】
	else if ( num == IO_DEMAND_F_OFF)
	{
		//// 高調波含有漏洩電流デマンド現在値
		//// 表示データ変換（漏洩電流）(A.8)
		chg_dspData_IG(d_meter.mdu.ighd_data, val, db);
		//// 点滅判定（漏洩電流）(A.15)
		*is_signal = chk_blink_IG(*val, *db);
	}
	/// 漏洩電流デマンド最大値を表示用データに変換
	///【表示種別指定が漏電フィルターONデマンド最大値】
	else if (num == IO_DMD_MAX)
	{
		//// 表示データ変換（漏洩電流）(A.8)
		chg_dspData_IG(d_meter.mdu_max.igd_max.data, val, db);
		//// 点滅判定（漏洩電流）(A.15)
		*is_signal = chk_blink_IG(*val, *db);
		//// 発生時刻取得
		*pmaxtime = &d_meter.mdu_max.igd_max.time;
	}
	/// 高調波含有漏洩電流デマンド最大値を表示用データに変換
	///【表示種別指定が漏電フィルターOFFデマンド最大値】
	else if (num == IO_DMD_MAX_F_OFF)
	{
		//// 表示データ変換（漏洩電流）(A.8)
		chg_dspData_IG(d_meter.mdu_max.ighd_max.data, val, db);
		//// 点滅判定（漏洩電流）(A.15)
		*is_signal = chk_blink_IG(*val, *db);
		//// 発生時刻取得
		*pmaxtime = &d_meter.mdu_max.ighd_max.time;
	}
	///【その他】
	else
	{
		//// 無処理
	}

}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: FREE画面表示データ取得（電圧）							
  ﾓｼﾞｭｰﾙ番号	: A.22														
  機能 			: 1-2相間電圧、2-3相間電圧、3-1相間電圧、電圧現在平均値、	
 				  1-N相間電圧、2-N相間電圧、3-N相間電圧、電圧最大値			
 				  各計測値を取得する。										
  呼出し		: void get_lcd_V(uchar num,long *val,uchar *db,				
 									TIME_DATA	**pmaxtime,uchar *is_signal)	
  引数			: uchar num				表示種別指定		（入力）		
 				: long *val				表示用計測値格納	（出力）		
 				: uchar *db				小数点有無格納		（出力）		
 				: TIME_DATA	**pmaxtime	発生時刻格納		（出力）		
 				: uchar *is_signal		点滅表示有無格納	（出力）		
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void get_lcd_V(
uchar num,					//表示種別指定		（入力）
long *val,					//表示用計測値格納	（出力）
uchar *db,					//小数点有無格納	（出力）
TIME_DATA **pmaxtime,		//発生時刻格納		（出力）
uchar *is_signal			//点滅表示有無格納	（出力）
)
{
	///【発生時刻がNULLでない場合】
	if(*pmaxtime != NULL)
	{
		//// 表示しないを初期値とする。
		*pmaxtime = NULL;
	}
	/// 点滅しないを初期値とする。
	*is_signal = 0;		
	
	///1-2相間電圧、2-3相間電圧、3-1相間電圧 表示用データに変換
	///【表示種別指定が3-1相間電圧現在値】
	if (num <= V_3_1_CUR)
	{
		//// 表示データ変換（電圧)(A.9)
		chg_dspData_V(d_meter.mdu.v_data[num+3], val, db);
		////点滅判定（電圧）(A.16)
		*is_signal = chk_blink_V(*val, *db);
	}
	/// 電圧現在平均値 表示用データに変換
	///【表示種別指定が平均電圧現在値】
	else if(num == V_AVG_CUR )
	{
		//// 表示データ変換（電圧)(A.9)
		chg_dspData_V(d_meter.mdu.v_avr_data, val, db);
		////点滅判定（電圧）(A.16)
		*is_signal = chk_blink_V( *val, *db);
	}
	/// 1-N相間電圧、2-N相間電圧、3-N相間電圧 表示用データに変換
	///【表示種別指定が 1-N相間電圧現在値以上 かつ 3-N相間電圧現在値以下】
	else if ((num >= V_1_N_CUR) && (num <=V_3_N_CUR))
	{
		//// 表示データ変換（電圧)(A.9)
		chg_dspData_V(d_meter.mdu.v_data[num - V_1_N_CUR], val, db);
		////点滅判定（電圧）(A.16)
		*is_signal = chk_blink_V(*val, *db);
	}
	/// 全線間電圧最大値を表示用データに変換
	///【表示種別指定が全相間電圧最大値】
	else if (num == V_ALL_MAX)
	{
		//// 表示データ変換（電圧)(A.9)
		chg_dspData_V(d_meter.mdu_max.vi_max.data, val, db);
		////点滅判定（電圧）(A.16)
		*is_signal = chk_blink_V( *val, *db);
		//// 発生時刻取得
		*pmaxtime = &d_meter.mdu_max.vi_max.time;
	}
	///【その他】
	else
	{
		//// 無処理
	}
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: FREE画面表示データ取得（電力）							
  ﾓｼﾞｭｰﾙ番号	: A.23														
  機能 			: 電力現在値、電力デマンド現在値、電力デマンド最大値、		
 				  デマンド時限各計測値を取得する。							
  呼出し		: void get_lcd_P(uchar num,long *val,uchar *db,				
 									TIME_DATA	**pmaxtime,uchar *is_signal)	
  引数			: uchar num				表示種別指定		（入力）		
 				: long *val				表示用計測値格納	（出力）		
 				: uchar *db				小数点有無格納		（出力）		
 				: TIME_DATA	**pmaxtime	発生時刻格納		（出力）		
 				: uchar *is_signal		点滅表示有無格納	（出力）		
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void get_lcd_P(
uchar num,					//表示種別指定		（入力）
long *val,					//表示用計測値格納	（出力）
uchar *db,					//小数点有無格納	（出力）
TIME_DATA **pmaxtime,		//発生時刻格納		（出力）
uchar *is_signal			//点滅表示有無格納	（出力）
)
{
	///【発生時刻がNULLでない場合】
	if(*pmaxtime != NULL)
	{
		//// 表示しないを初期値とする。
		*pmaxtime = NULL;
	}
	/// 点滅しないを初期値とする。
	*is_signal = 0;			


	/// 現在値（電力、無効電力）を表示用データに変換
	/// 【表示種別指定 が 現在値】
	if (num == W_CURRENT)
	{
		//// 表示データ変換（電力）(A.10)
		chg_dspData_P(d_meter.mdu.w_data, val, db);
		////点滅判定（電力）(A.17)
		*is_signal = chk_blink_P(*val, *db);
	}
	/// デマンド現在値（電力、無効電力）を表示用データに変換
	/// 【表示種別指定 が デマンド値】
	else if (num == W_DEMAND)
	{
		//// 表示データ変換（電力）(A.10)
		chg_dspData_P(d_meter.mdu.wd_data, val, db);
		////点滅判定（電力）(A.17)
		*is_signal = chk_blink_P(*val, *db);
	}
	/// デマンド最大値（電力、無効電力）を表示用データに変換
	/// 【表示種別指定 が デマンド最大値】
	else if (num == W_DMD_MAX)
	{
		//// 表示データ変換（電力）(A.10)
		chg_dspData_P(d_meter.mdu_max.wd_max.data, val, db);
		////点滅判定（電力）(A.17)
		*is_signal = chk_blink_P(*val, *db);
		//// 発生時刻取得
		*pmaxtime = &(d_meter.mdu_max.wd_max.time);
	}
	///【その他】
	else
	{
		//// 無処理
	}
	///【点滅判定がOFF(点滅無)の場合】
	if(*is_signal == OFF)
	{
		////電流、電圧上限値での点滅判定を行う。
		*is_signal = chk_blink_P_IorV();
	}

}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: FREE画面表示データ取得（無効電力）						
  ﾓｼﾞｭｰﾙ番号	: A.24														
  機能 			: 無効電力現在値、無効電力デマンド現在値、無効電力デマンド	
 				  最大値、デマンド時限各計測値を取得する。					
  呼出し		: void get_lcd_Q(uchar num,long *val,uchar *db,				
 									TIME_DATA	**pmaxtime,uchar *is_signal)	
  引数			: uchar num				表示種別指定		（入力）		
 				: long *val				表示用計測値格納	（出力）		
 				: uchar *db				小数点有無格納		（出力）		
 				: TIME_DATA	**pmaxtime	発生時刻格納		（出力）		
 				: uchar *is_signal		点滅表示有無格納	（出力）		
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void get_lcd_Q(
uchar num,					//表示種別指定		（入力）
long *val,					//表示用計測値格納	（出力）
uchar *db,					//小数点有無格納	（出力）
TIME_DATA **pmaxtime,		//発生時刻格納		（出力）
uchar *is_signal			//点滅表示有無格納	（出力）
)
{
	///【発生時刻がNULLでない場合】
	if(*pmaxtime != NULL)
	{
		//// 表示しないを初期値とする。
		*pmaxtime = NULL;
	}
	/// 点滅しないを初期値とする。
	*is_signal = 0;			

	/// 現在値（電力、無効電力）を表示用データに変換
	/// 【表示種別指定 が 現在値】
	if (num == W_CURRENT)
	{
		//// 表示データ変換（電力）(A.10)
		chg_dspData_P(d_meter.mdu.var_data, val, db);
		////点滅判定（電力）(A.17)
		*is_signal = chk_blink_P(*val, *db);
	}
	/// デマンド現在値（電力、無効電力）を表示用データに変換
	/// 【表示種別指定 が デマンド値】	
	else if (num == W_DEMAND)
	{
		//// 表示データ変換（電力）(A.10)
		chg_dspData_P(d_meter.mdu.vard_data, val, db);
		////点滅判定（電力）(A.17)
		*is_signal = chk_blink_P(*val, *db);
	}
	/// デマンド最大値（電力、無効電力）を表示用データに変換
	/// 【表示種別指定 が デマンド最大値】	
	else if (num == W_DMD_MAX)
	{
		//// 表示データ変換（電力）(A.10)
		chg_dspData_P(d_meter.mdu_max.vard_max.data, val, db);
		////点滅判定（電力）(A.17)
		*is_signal = chk_blink_P(*val, *db);
		//// 発生時刻取得
		*pmaxtime = &(d_meter.mdu_max.vard_max.time);
	}
	///【その他】
	else
	{
		//// 無処理
	}
	///【点滅判定がOFF(点滅無)の場合】
	if(*is_signal == OFF)
	{
		////電流、電圧上限値での点滅判定を行う。
		*is_signal = chk_blink_P_IorV();
	}

}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: FREE画面表示データ取得（力率）							
  ﾓｼﾞｭｰﾙ番号	: A.25														
  機能 			: 力率現在値、力率最大値各計測値を取得する。				
  呼出し		: void get_lcd_PF(uchar num,long *val,uchar *db,			
 									TIME_DATA	**pmaxtime,uchar *is_signal)	
  引数			: uchar num				表示種別指定		（入力）		
 				: long *val				表示用計測値格納	（出力）		
 				: uchar *db				小数点有無格納		（出力）		
 				: TIME_DATA	**pmaxtime	発生時刻格納		（出力）		
 				: uchar *is_signal		点滅表示有無格納	（出力）		
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void get_lcd_PF(
uchar num,					//表示種別指定		（入力）
long *val,					//表示用計測値格納	（出力）
uchar *db,					//小数点有無格納	（出力）
TIME_DATA **pmaxtime,		//発生時刻格納		（出力）
uchar *is_signal			//点滅表示有無格納	（出力）
)
{
	///【発生時刻がNULLでない場合】
	if(*pmaxtime != NULL)
	{
		//// 表示しないを初期値とする。
		*pmaxtime = NULL;
	}
	/// 点滅しないを初期値とする。
	*is_signal = 0;			

	/// 力率現在値を表示用データに変換
	/// 【表示種別指定 が 現在値】	
	if (num == PF_CURRENT)
	{
		//// 表示データ変換（力率）(A.11)
		*is_signal = chg_dspData_PF(d_meter.mdu.pf_data, val, db);
	}
	/// 力率最大値を表示用データに変換
	/// 【表示種別指定 が 最大値】
	else if (num == PF_MAX)
	{
		//// 表示データ変換（力率）(A.11)
		*is_signal = chg_dspData_PF(d_meter.mdu_max.ph_max.data, val, db);
		//// 発生時刻取得
		*pmaxtime = &d_meter.mdu_max.ph_max.time;
	}
	///【その他】
	else
	{
		//// 無処理
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: FREE画面表示データ取得（周波数）							
  ﾓｼﾞｭｰﾙ番号	: A.26														
  機能 			: 周波数計測値を取得する。									
  呼出し		: void get_lcd_HZ(uchar num,long *val,uchar *db,			
 									TIME_DATA	**pmaxtime,uchar *is_signal)	
  引数			: uchar num				表示種別指定		（入力）		
 				: long *val				表示用計測値格納	（出力）		
 				: uchar *db				小数点有無格納		（出力）		
 				: TIME_DATA	**pmaxtime	発生時刻格納		（出力）		
 				: uchar *is_signal		点滅表示有無格納	（出力）		
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void get_lcd_HZ(
uchar num,					//表示種別指定		（入力）
long *val,					//表示用計測値格納	（出力）
uchar *db,					//小数点有無格納	（出力）
TIME_DATA **pmaxtime,		//発生時刻格納		（出力）
uchar *is_signal			//点滅表示有無格納	（出力）
)
{
	///【発生時刻がNULLでない場合】
	if(*pmaxtime != NULL)
	{
		//// 表示しないを初期値とする。
		*pmaxtime = NULL;
	}
	/// 点滅しないを初期値とする。
	*is_signal = 0;			
	
	/// 周波数現在値を表示用データに変換 0.1Hz単位
	/// 表示用計測値格納 に 周波数現在値を格納
	*val = d_meter.mdu.freq;
	/// 小数点有にする
	*db = 1;							

	/// 【表示用計測値が 45.0Hz及び65.0Hzの場合】
	if ((*val == 450) || (*val == 650))
	{
		////点灯状態にする
		*is_signal = ON;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: FREE画面表示データ取得（高調波電流：実効値）				
  ﾓｼﾞｭｰﾙ番号	: A.27														
  機能 			: 1～N相総合高調波電流現在値、1～N相高調波電流現在値		
 				  （各次数）各計測値を取得する。							
  呼出し		: void get_lcd_HI_1(uchar num,long *val,uchar *db,			
 									TIME_DATA	**pmaxtime,uchar *is_signal)	
  引数			: uchar num				表示種別指定		（入力）		
 				: long *val				表示用計測値格納	（出力）		
 				: uchar *db				小数点有無格納		（出力）		
 				: TIME_DATA	**pmaxtime	発生時刻格納		（出力）		
 				: uchar *is_signal		点滅表示有無格納	（出力）		
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void get_lcd_HI_1(
uchar num,					//表示種別指定		（入力）
long *val,					//表示用計測値格納	（出力）
uchar *db,					//小数点有無格納	（出力）
TIME_DATA **pmaxtime,		//発生時刻格納		（出力）
uchar *is_signal			//点滅表示有無格納	（出力）
)
{
	///【発生時刻がNULLでない場合】
	if(*pmaxtime != NULL)
	{
		//// 表示しないを初期値とする。
		*pmaxtime = NULL;
	}
	/// 点滅しないを初期値とする。
	*is_signal = 0;			
	
	///【表示種別指定が 1相x次高調波電流現在値(x次別)】
	if((num >= HI_A_1_CUR_1ST) && (num <= HI_A_1_CUR_19TH) )
	{
		//// 表示データ変換（高調波電流）(A.12)を実行する
		chg_dspData_HI(d_meter.mdu.ih_data[0][num-HI_A_1_CUR_1ST], val, db);
		////点滅判定（高調波電流）(A.18)を実行する
		*is_signal = chk_blink_HI(*val, *db);
	}
	///【表示種別指定が 2相x次高調波電流現在値(x次別)】
	else if((num >= HI_A_2_CUR_1ST) && (num <= HI_A_2_CUR_19TH) )
	{//
		//// 表示データ変換（高調波電流）(A.12)を実行する
		chg_dspData_HI(d_meter.mdu.ih_data[1][num-HI_A_2_CUR_1ST], val, db);
		////点滅判定（高調波電流）(A.18)を実行する
		*is_signal = chk_blink_HI(*val, *db);
	}
	///【表示種別指定が 3相x次高調波電流現在値(x次別)】
	else if((num >= HI_A_3_CUR_1ST) && (num <= HI_A_3_CUR_19TH) )
	{
		//// 表示データ変換（高調波電流）(A.12)を実行する
		chg_dspData_HI(d_meter.mdu.ih_data[2][num-HI_A_3_CUR_1ST], val, db);
		////点滅判定（高調波電流）(A.18)を実行する
		*is_signal = chk_blink_HI(*val, *db);
	}
	///【表示種別指定が N相x次高調波電流現在値(x次別)】
	else if((num >= HI_A_N_CUR_1ST) && (num <= HI_A_N_CUR_19TH) )
	{
		//// 表示データ変換（高調波電流）(A.12)を実行する
		chg_dspData_HI(d_meter.mdu.ih_data[3][num-HI_A_N_CUR_1ST], val, db);
		////点滅判定（高調波電流）(A.18)を実行する
		*is_signal = chk_blink_HI(*val, *db);
	}
	///【表示種別指定が 各相総合高調波電流現在値(x次別)】
	else if((num == HI_A_1_CUR_TOTAL) ||
			(num == HI_A_2_CUR_TOTAL) ||
			(num == HI_A_3_CUR_TOTAL) ||
			(num == HI_A_N_CUR_TOTAL) )
	{
		////【1相総合高調波現在値】
		if(num == HI_A_1_CUR_TOTAL)
		{
			///// 表示データ変換（高調波電流）(A.12)を実行する
			chg_dspData_HI(d_meter.mdu.iah_data[0], val, db);
			////点滅判定（高調波電流）(A.18)を実行する
			*is_signal = chk_blink_HI(*val, *db);
		}
		////【その他】
		else
		{
			///// 表示データ変換（高調波電流）(A.12)を実行する
			chg_dspData_HI(d_meter.mdu.iah_data[num/10], val, db);
			////点滅判定（高調波電流）(A.18)を実行する
			*is_signal = chk_blink_HI(*val, *db);
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: FREE画面表示データ取得（高調波電流：含有率）				
  ﾓｼﾞｭｰﾙ番号	: A.28														
  機能 			: 1～N相総合高調波電流現在値、1～N相高調波電流現在値		
 				  （各次数）の基本波電流現在値に対する含有率を算出し		
 				  取得する。												
  呼出し		: void get_lcd_HI_2(uchar num,long *val,uchar *db,			
 									TIME_DATA	**pmaxtime,uchar *is_signal)
  引数			: uchar num				表示種別指定		（入力）		
 				: long *val				表示用計測値格納	（出力）		
 				: uchar *db				小数点有無格納		（出力）		
 				: TIME_DATA	**pmaxtime	発生時刻格納		（出力）		
 				: uchar *is_signal		点滅表示有無格納	（出力）		
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void get_lcd_HI_2(
uchar num,					//表示種別指定		（入力）	
long *val,					//表示用計測値格納	（出力）	
uchar *db,					//小数点有無格納	（出力）
TIME_DATA **pmaxtime,		//発生時刻格納		（出力）	
uchar *is_signal			//点滅表示有無格納	（出力）
)
{
	
	ushort		percent;				///ローカルデータ： 含有率
	uchar		i;						///ローカルデータ： カウンタ

	///【発生時刻がNULLでない場合】
	if(*pmaxtime != NULL)
	{
		//// 表示しないを初期値とする。
		*pmaxtime = NULL;
	}
	/// 点滅しないを初期値とする。
	*is_signal = 0;			

	///【表示種別指定が各相総合高調波電流含有率(x次別)】
	if(	(num == HI_PCT_1_CUR_TOTAL) || (num == HI_PCT_2_CUR_TOTAL) ||
		(num == HI_PCT_3_CUR_TOTAL) || (num == HI_PCT_N_CUR_TOTAL) )
	{
		////含有率を0クリア
		percent = 0;
		////【表示種別指定が 1相総合高調波含有率現在値】
		if(num == HI_PCT_1_CUR_TOTAL)
		{
			/////カウンタを0に
			i = 0;
		}
		////【その他】
		else
		{
			/////カウンタを(表示種別指定/10)に
			i = num/10;
		}

		///【1～N相高調波電流現在値 が0以外】
		if (d_meter.mdu.ih_data[i][0] != 0)
		{
			/// 総合含有率を算出
			/// = (総合高調波電流現在値 ÷ 基本波電流現在値) × 1000
			percent = (ushort)(((double)d_meter.mdu.iah_data[i] / (double)d_meter.mdu.ih_data[i][0])
							  * (double)1000);
		}
		//// 表示データ変換（高調波電流）(A.12)を実行する
		chg_dspData_HIpct(percent, val, db);
	}
	///【表示種別指定が 1相x次高調波電流含有率(x次別)】
	else if((num >= HI_PCT_1_CUR_1ST) && 
			(num <= HI_PCT_1_CUR_19TH) )
	{
		////含有率を0クリア
		percent = 0;
		///【1～N相高調波電流現在値 が0以外】
		if (d_meter.mdu.ih_data[0][0] != 0)
		{
			///// 各次含有率を算出
			///// = (各次高調波電流現在値 ÷ 基本波電流現在値) × 1000
			percent = (ushort)(((double)d_meter.mdu.ih_data[0][num-HI_PCT_1_CUR_1ST] /
								(double)d_meter.mdu.ih_data[0][0])
							  * (double)1000);
		}
		//// 表示データ変換（高調波電流）(A.12)を実行する
		chg_dspData_HIpct(percent, val, db);
	}
	///【表示種別指定が 2相x次高調波電流含有率(x次別)】
	else if((num >= HI_PCT_2_CUR_1ST) && 
			(num <= HI_PCT_2_CUR_19TH) )
	{
		////含有率を0クリア
		percent = 0;
		///【1～N相高調波電流現在値 が0以外】		
		if (d_meter.mdu.ih_data[1][0] != 0)
		{
			///// 各次含有率を算出
			///// = (各次高調波電流現在値 ÷ 基本波電流現在値) × 1000
			percent = (ushort)(((double)d_meter.mdu.ih_data[1][num-HI_PCT_2_CUR_1ST] /
								(double)d_meter.mdu.ih_data[1][0])
							  * (double)1000);
		}
		//// 表示データ変換（高調波電流）(A.12)を実行する
		chg_dspData_HIpct(percent, val, db);
	}
	///【表示種別指定が 3相x次高調波電流現在値(x次別)】	
	else if((num >= HI_PCT_3_CUR_1ST) && 
			(num <= HI_PCT_3_CUR_19TH) )
	{
		////含有率を0クリア
		percent = 0;
		///【1～N相高調波電流現在値 が0以外】
		if (d_meter.mdu.ih_data[2][0] != 0)
		{
			///// 各次含有率を算出
			///// = (各次高調波電流現在値 ÷ 基本波電流現在値) × 1000
			percent = (ushort)(((double)d_meter.mdu.ih_data[2][num-HI_PCT_3_CUR_1ST] /
								(double)d_meter.mdu.ih_data[2][0])
							  * (double)1000);
		}
		//// 表示データ変換（高調波電流）(A.12)を実行する
		chg_dspData_HIpct(percent, val, db);
	}
	///【表示種別指定が N相x次高調波電流現在値(x次別)】	
	else if((num >= HI_PCT_N_CUR_1ST) && 
			(num <= HI_PCT_N_CUR_19TH) )
	{
		////含有率を0クリア
		percent = 0;
		///【1～N相高調波電流現在値 が0以外】
		if (d_meter.mdu.ih_data[3][0] != 0)
		{
			///// 各次含有率を算出
			///// = (各次高調波電流現在値 ÷ 基本波電流現在値) × 1000
			percent = (ushort)(((double)d_meter.mdu.ih_data[3][num-HI_PCT_N_CUR_1ST] /
								(double)d_meter.mdu.ih_data[3][0])
							  * (double)1000);
		}
		//// 表示データ変換（高調波電流）(A.12)を実行する
		chg_dspData_HIpct(percent, val, db);
	}
	///【その他】
	else
	{ 
		////無処理
		return;
	}

}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: FREE画面表示データ取得（高調波電流：最大値）				
  ﾓｼﾞｭｰﾙ番号	: A.29														
  機能 			: 基本波電流最大値、各次高調波電流最大値各計測値を取得する。
  呼出し		: void get_lcd_HI_MAX(uchar num,long *val,uchar *db,		
 									TIME_DATA	**pmaxtime,uchar *is_signal)
  引数			: uchar num				表示種別指定		（入力）		
 				: long *val				表示用計測値格納	（出力）		
 				: uchar *db				小数点有無格納		（出力）		
 				: TIME_DATA	**pmaxtime	発生時刻格納		（出力）		
 				: uchar *is_signal		点滅表示有無格納	（出力）		
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void get_lcd_HI_MAX(
uchar num,					//表示種別指定		（入力）
long *val,					//表示用計測値格納	（出力）
uchar *db,					//小数点有無格納	（出力）
TIME_DATA **pmaxtime,		//発生時刻格納		（出力）
uchar *is_signal			//点滅表示有無格納	（出力）
)
{
	ushort		himax = 0;			/// ローカルデータ：n次高調波電流最大値　データ(初期値:0)
	
	///【発生時刻がNULLでない場合】
	if(*pmaxtime != NULL)
	{
		//// 表示しないを初期値とする。
		*pmaxtime = NULL;
	}
	/// 点滅しないを初期値とする。
	*is_signal = 0;			
	
	/// 各次高調波電流最大値を表示用データに変換
	himax = *(pmdumax_HI_ptr_tbl[num].pData);
	/// 表示データ変換（高調波電流）(A.12)を実行する
	chg_dspData_HI(himax, val, db);
	////点滅判定（高調波電流）(A.18)を実行する
	*is_signal = chk_blink_HI(*val, *db);
	/// 発生時刻取得
	*pmaxtime = pmdumax_HI_ptr_tbl[num].pTime;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: FREE画面表示データ取得（高調波電流：デマンド値）			
  ﾓｼﾞｭｰﾙ番号	: A.30														
  機能 			: 1～N相総合高調波電流デマンド現在値、総合高調波電流デマンド
 				  最大値各計測値を取得する。								
  呼出し		: void get_lcd_HI_DEMD(uchar num,long *val,uchar *db,		
 									TIME_DATA	**pmaxtime,uchar *is_signal)
  引数			: uchar num				表示種別指定		（入力）		
 				: long *val				表示用計測値格納	（出力）		
 				: uchar *db				小数点有無格納		（出力）		
 				: TIME_DATA	**pmaxtime	発生時刻格納		（出力）		
 				: uchar *is_signal		点滅表示有無格納	（出力）		
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void get_lcd_HI_DEMD(
uchar num,					//表示種別指定		（入力）
long *val,					//表示用計測値格納	（出力）
uchar *db,					//小数点有無格納		（出力）
TIME_DATA **pmaxtime,		//発生時刻格納		（出力）
uchar *is_signal			//点滅表示有無格納	（出力）
)
{	
	///【発生時刻がNULLでない場合】
	if(*pmaxtime != NULL)
	{
		//// 表示しないを初期値とする。
		*pmaxtime = NULL;
	}
	/// 点滅しないを初期値とする。
	*is_signal = 0;			

	///【表示種別指定が N相高調波(総合)デマンド値以下】	
	if (num <= HI_A_N_DMD )
	{
		//// 表示データ変換（高調波電流）(A.12)を実行する
		chg_dspData_HI(d_meter.mdu.iahd_data[num - HI_A_1_DMD], val, db);
		////点滅判定（高調波電流）(A.18)を実行する
		*is_signal = chk_blink_HI( *val, *db);
	}
	///【表示種別指定が 全相高調波(総合)デマンド最大値】	
	else if( num == HI_A_DMD_MAX )
	{
		//// 表示データ変換（高調波電流）(A.12)を実行する
		chg_dspData_HI(d_meter.mdu_max.iah_max.data, val, db);
		////点滅判定（高調波電流）(A.18)を実行する
		*is_signal = chk_blink_HI( *val, *db);
		// 発生時刻取得
		*pmaxtime = &d_meter.mdu_max.iah_max.time;
	}
	///【その他】
	else
	{
		////無処理
	}

}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: FREE画面表示データ取得（無効電力量）						
  ﾓｼﾞｭｰﾙ番号	: A.31														
  機能 			: 無効電力量計測値を取得する。								
  呼出し		: void get_lcd_EQ(uchar num,long *val,uchar *db,			
 									TIME_DATA	**pmaxtime,uchar *is_signal)
  引数			: uchar num				表示種別指定		（入力）		
 				: long *val				表示用計測値格納	（出力）		
 				: uchar *db				小数点有無格納		（出力）		
 				: TIME_DATA	**pmaxtime	発生時刻格納		（出力）		
 				: uchar *is_signal		点滅表示有無格納	（出力）		
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void get_lcd_EQ(
uchar num,					//表示種別指定		（入力）
long *val,					//表示用計測値格納	（出力）
uchar *db,					//小数点有無格納	（出力）
TIME_DATA **pmaxtime,		//発生時刻格納		（出力）
uchar *is_signal			//点滅表示有無格納	（出力）
)
{
	///【発生時刻がNULLでない場合】
	if(*pmaxtime != NULL)
	{
		//// 表示しないを初期値とする。
		*pmaxtime = NULL;
	}
	/// 点滅しないを初期値とする。
	*is_signal = 0;			
	
	/// 無効電力量現在値を表示用データに変換
	/// 【CT定格 250A以下の場合】
	if (d_set_mon.etr.etr1.ict <= CT_RATIO_250A)
	{
		//// 1/100,000する　（0.1kWh、0.1kvarh単位）
		//// 表示毎に表示用データを算出
		////【表示種別指定チェック】
		switch (num)
		{
			///// 現在値
			case W_CURRENT:
				//////表示用計測値に(無効電力量現在値/100000)を格納
				*val = (long)(d_meter.mdu.varh_data / (llong)100000);
				break;
			///// デマンド値
			case W_DEMAND:
				//////表示用計測値に(最新１時間無効電力量/100000)を格納
				*val = (long)(d_meter.mdu_max.varh1_data / (llong)100000);	
				break;
			///// デマンド最大値
			case W_DMD_MAX:
				//////表示用計測値に(１時間無効電力量最大値/100000)を格納
				*val = (long)(d_meter.mdu_max.varh1max_data / (llong)100000);	
				// １時間無効電力量最大値発生時刻を取得
				*pmaxtime = &d_meter.mdu_max.varh1max_time;
				break;
			///// その他
			default:
				////// 処理なし
				break;
		}
		////小数点有にする
		*db = 1;
	}
	///【その他】
	else
	{
		//// 1/1,000,000する　（1kWh、1kvarh単位）
		//// 表示毎に表示用データを算出
		////【表示種別指定チェック】
		switch (num)
		{
			///// 現在値
			case W_CURRENT:
				//////表示用計測値に(無効電力量現在値/1000000)を格納
				*val = (long)(d_meter.mdu.varh_data / (llong)1000000);		
				break;
			///// デマンド値
			case W_DEMAND:
				//////表示用計測値に(最新１時間無効電力量/100000)を格納
				*val = (long)(d_meter.mdu_max.varh1_data / (llong)1000000);		
				break;
			///// デマンド最大値
			case W_DMD_MAX:
				//////表示用計測値に(１時間無効電力量最大値/100000)を格納
				*val = (long)(d_meter.mdu_max.varh1max_data / (llong)1000000);	
				// １時間無効電力量最大値発生時刻を取得
				*pmaxtime = &d_meter.mdu_max.varh1max_time;
				break;
			///// その他
			default:
				////// 処理なし
				break;
		}
		////小数点無にする
		*db = 0;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: FREE画面表示データ取得（電力量(回生)）					
  ﾓｼﾞｭｰﾙ番号	: A.32														
  機能 			: 電力量(回生)計測値を取得する。							
  呼出し		: void get_lcd_REG_Wh(uchar num,long *val,uchar *db,		
 									TIME_DATA	**pmaxtime,uchar *is_signal)
  引数			: uchar num				表示種別指定		（入力）		
 				: long *val				表示用計測値格納	（出力）		
 				: uchar *db				小数点有無格納		（出力）		
 				: TIME_DATA	**pmaxtime	発生時刻格納		（出力）		
 				: uchar *is_signal		点滅表示有無格納	（出力）		
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void get_lcd_REG_Wh(
uchar num,					//表示種別指定		（入力）
long *val,					//表示用計測値格納	（出力）
uchar *db,					//小数点有無格納	（出力）
TIME_DATA **pmaxtime,		//発生時刻格納		（出力）
uchar *is_signal			//点滅表示有無格納	（出力）
)
{
	///【発生時刻がNULLでない場合】
	if(*pmaxtime != NULL)
	{
		//// 表示しないを初期値とする。
		*pmaxtime = NULL;
	}
	/// 点滅しないを初期値とする。
	*is_signal = 0;		
	
	/// 電力量(回生)現在値を表示用データに変換
	/// 【CT定格 250A以下の場合】
	if (d_set_mon.etr.etr1.ict <= CT_RATIO_250A)
	{
		//// 表示用計測値に (電力量現在値(回生)/100,000)を格納する　（0.1kWh、0.1kvarh単位）
		*val = (long)(d_meter.mdu.ext.val.regwh_data / (llong)100000);		
		////小数点有にする
		*db = 1;
	}
	///【その他】
	else
	{
		//// 表示用計測値に (電力量現在値(回生)/1,000,000)を格納する 　（1kWh、1kvarh単位）
		*val = (long)(d_meter.mdu.ext.val.regwh_data / (llong)1000000);		
		////小数点無にする
		*db = 0;
	}
}
//@[B021] 2015-03-11 追加(三並) start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 計測画面メニュー表示中のガイド行設定処理					
  ﾓｼﾞｭｰﾙ番号	: A.33														
  機能 			: 計測画面メニュー表示中のガイド行を設定する。				
  呼出し		: void set_lcd_measure_guide(uchar meternum,uchar dispnum,uchar onoff)	
  引数			: uchar meternum											
  				: uchar dispnum												
  				: uchar onoff												
  戻り値		: なし														
  備考			: 															
 ****************************************************************************/
void set_lcd_measure_guide(
uchar meternum,				//計測値種別番号
uchar dispnum,				//画面番号
uchar onoff					//表示オプション
)
{
	///【計測値種別番号よりガイド行を設定する】
	switch(meternum)
	{
		///【計測値種別番号が電流】
		case DISP_I:
			/////計測画面メニュー表示中のガイド行設定処理(電流)を実行する
			set_lcd_I_guide(dispnum,onoff);
			break;
		///【計測値種別番号が電圧】
		case DISP_V:
			/////計測画面メニュー表示中のガイド行設定処理(電圧)を実行する
			set_lcd_V_guide(dispnum,onoff);
			break;
		///【計測値種別番号が力率】
		case DISP_PF:
			/////計測画面メニュー表示中のガイド行設定処理(力率)を実行する
			set_lcd_PF_guide(dispnum,onoff);
			break;
		///【高調波電流（実効値）】
		case DISP_HI_1:
			/////計測画面メニュー表示中のガイド行設定処理(高調波現在値)を実行する
			set_lcd_HI_1_guide(dispnum,onoff);
			break;
		///【高調波電流（デマンド値）】
		case DISP_HI_DEMD:
			/////計測画面メニュー表示中のガイド行設定処理(高調波デマンド値)を実行する
			set_lcd_HI_DEMD_guide(dispnum,onoff);
			break;
		///【高調波電流（最大値）】
		case DISP_HI_MAX:
			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( onoff,strtbl_item[ITEM_HI_A],NULL,strtbl_value[VALUE_CHR_1ST_MX + dispnum]);
			break;
		///【高調波電流（含有率）】
		case DISP_HI_2:
			/////計測画面メニュー表示中のガイド行設定処理(高調波含有率)を実行する
			set_lcd_HI_2_guide(dispnum,onoff);
			break;
		///【漏洩電流】
		case DISP_IG:
			/////ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( onoff,strtbl_item[ITEM_IG],NULL,strtbl_value[(VALUE_CHR_CUF_IG+change_ig_v[dispnum])]);
			break;
		///【free画面】
//@ [D001] 2016-06-09 変更(香川)start
//@		case DISP_FREE:
//@			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@			lcd_disp_guide( onoff,strtbl_item[ITEM_FREE],NULL,NULL);
		case DISP_FREE_1:
		case DISP_FREE_2:
		case DISP_FREE_3:
		case DISP_FREE_4:
			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( onoff,strtbl_item[ITEM_FREE_1+(dispsts.meter.lcd.meter_num-DISP_FREE_1)],NULL,NULL);
			break;
//@ [D001] 2016-06-09 変更(香川)end
			break;
		///【トリップ画面】
		case DISP_TRIP:
//@ [D001] 2016-06-09 追加(香川)start
			lcd_disp_guide( onoff,strtbl_item[ITEM_TRIP],NULL,NULL);
			break;
//@ [D001] 2016-06-09 追加(香川)end
		///【アラーム画面】
		case DISP_AL:
			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@ [D001] 2016-06-09 変更(香川)start
//@			lcd_disp_guide( onoff,strtbl_item[ITEM_TRIP_AL],NULL,NULL);
			lcd_disp_guide( onoff,strtbl_item[ITEM_ALARM],NULL,NULL);
//@ [D001] 2016-06-09 変更(香川)end
			break;
		///【検相画面】
		case DISP_SEQ:
			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( onoff,strtbl_item[ITEM_SEQ],NULL,NULL);
			break;
		///【その他】
		//@ 電力,無効電力,電力量(消費),電力量(回生),無効電力量,周波数
		default:
			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( onoff,strtbl_item[meternum],NULL,strtbl_value[dispnum]);
			break;
	}
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 計測画面メニュー表示中のガイド行設定処理(電流)			
  ﾓｼﾞｭｰﾙ番号	: A.34														
  機能 			: 計測画面メニュー表示中のガイド行を設定する。				
  呼出し		: void set_lcd_I_guide(uchar dispnum,uchar onoff)	
  引数			: uchar dispnum												
  				: uchar onoff												
  戻り値		: なし														
  備考			: 															
 ****************************************************************************/
void set_lcd_I_guide(
uchar dispnum,			//画面番号
uchar onoff				//表示オプション
)
{
	///【画面番号がN相電流現在値以下の場合】
	if(dispnum <= A_N_CUR)
	{
		//// ガイド表示FSEL用(LIB.LCD.3)を実行する
		lcd_disp_guide( onoff,strtbl_item[ITEM_I],strtbl_phase[dispnum],strtbl_value[VALUE_CHR_CURRENT]);
	}
	///【画面番号が各相電流現在値の場合】
	else if(dispnum == A_ALL_CUR)
	{
		//// ガイド表示FSEL用(LIB.LCD.3)を実行する
		lcd_disp_guide( onoff,strtbl_item[ITEM_I],strtbl_phase[4],strtbl_value[VALUE_CHR_CURRENT]);
	}
	///【画面番号がN相電流デマンド値以下の場合】
	else if(dispnum <= A_N_DMD)
	{
		//// ガイド表示FSEL用(LIB.LCD.3)を実行する
		lcd_disp_guide( onoff,strtbl_item[ITEM_I],strtbl_phase[dispnum-A_1_DMD],strtbl_value[VALUE_CHR_DEMAND]);
	}
	///【画面番号が各相電流デマンド値の場合】
	else if(dispnum == A_ALL_DMD)
	{
		//// ガイド表示FSEL用(LIB.LCD.3)を実行する
		lcd_disp_guide( onoff,strtbl_item[ITEM_I],strtbl_phase[4],strtbl_value[VALUE_CHR_DEMAND]);
	}
//@ [D038] 2016-07-15 追加(三並)start
	///【画面番号が全相間電流デマンド現在値の場合】
	else if(dispnum == A_MAX_DMD_CUR)
	{
		///// ガイド表示FSEL用(LIB.LCD.3)を実行する
		lcd_disp_guide( onoff,strtbl_item[ITEM_I],NULL,strtbl_value[VALUE_CHR_DMXP_A]);
	}
//@ [D038] 2016-07-15 追加(三並)end
	///【その他】
	else
	{
		//// ガイド表示FSEL用(LIB.LCD.3)を実行する
		lcd_disp_guide( onoff,strtbl_item[ITEM_I],NULL,strtbl_value[VALUE_CHR_D_MAX]);
	}
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 計測画面メニュー表示中のガイド行設定処理(電圧)			
  ﾓｼﾞｭｰﾙ番号	: A.35														
  機能 			: 計測画面メニュー表示中のガイド行を設定する。				
  呼出し		: void set_lcd_V_guide(uchar dispnum,uchar onoff)	
  引数			: uchar dispnum												
  				: uchar onoff												
  戻り値		: なし														
  備考			: 															
 ****************************************************************************/
void set_lcd_V_guide(
uchar dispnum,			//画面番号
uchar onoff				//表示オプション
)
{
	///【画面番号が全相間電圧最大値の場合】
	if(dispnum == V_ALL_MAX)
	{
		//// ガイド表示FSEL用(LIB.LCD.3)を実行する
		lcd_disp_guide( onoff,strtbl_item[ITEM_V],NULL,strtbl_value[VALUE_CHR_MAX]);				
	}
	///【画面番号が平均電圧現在値の場合】
	else if(dispnum == V_AVG_CUR)
	{
		//// ガイド表示FSEL用(LIB.LCD.3)を実行する
		lcd_disp_guide( onoff,strtbl_item[ITEM_V],strtbl_phase[11],strtbl_value[VALUE_CHR_CURRENT]);				
	}
	///【画面番号が各相間電圧現在値1-N～3-Nの場合】
	else if(dispnum == V_ALL_CUR_N)
	{
		//// ガイド表示FSEL用(LIB.LCD.3)を実行する
		lcd_disp_guide( onoff,strtbl_item[ITEM_V],strtbl_phase[12],strtbl_value[VALUE_CHR_CURRENT]);				
	}
	///【画面番号が各相間電圧現在値1-2～3-1の場合】
	else if(dispnum == V_ALL_CUR_123)
	{
		//// ガイド表示FSEL用(LIB.LCD.3)を実行する
		lcd_disp_guide( onoff,strtbl_item[ITEM_V],strtbl_phase[4],strtbl_value[VALUE_CHR_CURRENT]);				
	}
	///【その他】
	else
	{
		//// ガイド表示FSEL用(LIB.LCD.3)を実行する
		lcd_disp_guide( onoff,strtbl_item[ITEM_V],strtbl_phase[(dispnum + 5)],strtbl_value[VALUE_CHR_CURRENT]);				
	}
	
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 計測画面メニュー表示中のガイド行設定処理(力率)			
  ﾓｼﾞｭｰﾙ番号	: A.36														
  機能 			: 計測画面メニュー表示中のガイド行を設定する。				
  呼出し		: void set_lcd_PF_guide(uchar dispnum,uchar onoff)	
  引数			: uchar dispnum												
  				: uchar onoff												
  戻り値		: なし														
  備考			: 															
 ****************************************************************************/
void set_lcd_PF_guide(
uchar dispnum,			//画面番号
uchar onoff				//表示オプション
)
{
	///【画面番号が最大値の場合】
	if(dispnum == PF_MAX)
	{
		//// ガイド表示FSEL用(LIB.LCD.3)を実行する
		lcd_disp_guide( onoff,strtbl_item[ITEM_PF],NULL,strtbl_value[VALUE_CHR_MAX]);				
	}
	///【その他】
	else
	{
		//// ガイド表示FSEL用(LIB.LCD.3)を実行する
		lcd_disp_guide( onoff,strtbl_item[ITEM_PF],NULL,strtbl_value[VALUE_CHR_CURRENT]);				
	}
	
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 計測画面メニュー表示中のガイド行設定処理(高調波現在値)	
  ﾓｼﾞｭｰﾙ番号	: A.37														
  機能 			: 計測画面メニュー表示中のガイド行を設定する。				
  呼出し		: void set_lcd_HI_1_guide(uchar dispnum,uchar onoff)	
  引数			: uchar dispnum												
  				: uchar onoff												
  戻り値		: なし														
  備考			: 															
 ****************************************************************************/
void set_lcd_HI_1_guide(
uchar dispnum,			//画面番号
uchar onoff				//表示オプション
)
{
	///【画面番号が2相総合高調波現在値より小さい場合】
	if(dispnum < HI_A_2_CUR_TOTAL)
	{
		//// ガイド表示FSEL用(LIB.LCD.3)を実行する
		lcd_disp_guide( onoff,strtbl_item[ITEM_HI_A],strtbl_phase[0],strtbl_value[VALUE_CHR_TOTAL_CU+(dispnum % HI_A_2_CUR_TOTAL)]);
	}
	else
	{
		//// ガイド表示FSEL用(LIB.LCD.3)を実行する
		lcd_disp_guide( onoff,strtbl_item[ITEM_HI_A],strtbl_phase[dispnum/HI_A_2_CUR_TOTAL],strtbl_value[VALUE_CHR_TOTAL_CU+(dispnum % HI_A_2_CUR_TOTAL)]);
	}
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 計測画面メニュー表示中のガイド行設定処理(高調波デマンド値)
  ﾓｼﾞｭｰﾙ番号	: A.38														
  機能 			: 計測画面メニュー表示中のガイド行を設定する。				
  呼出し		: void set_lcd_HI_DEMD_guide(uchar dispnum,uchar onoff)	
  引数			: uchar dispnum												
  				: uchar onoff												
  戻り値		: なし														
  備考			: 															
 ****************************************************************************/
void set_lcd_HI_DEMD_guide(
uchar dispnum,			//画面番号
uchar onoff				//表示オプション
)
{
	///【画面番号が全相高調波(総合)デマンド最大値より小さい場合】
	if(dispnum < HI_A_DMD_MAX)
	{
		//// ガイド表示FSEL用(LIB.LCD.3)を実行する
		lcd_disp_guide( onoff,strtbl_item[ITEM_HI_A],strtbl_phase[dispnum],strtbl_value[VALUE_CHR_DEMAND]);
	}
	///【その他】
	else
	{
		//// ガイド表示FSEL用(LIB.LCD.3)を実行する
		lcd_disp_guide( onoff,strtbl_item[ITEM_HI_A],NULL,strtbl_value[VALUE_CHR_D_MAX]);
	}
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 計測画面メニュー表示中のガイド行設定処理(高調波含有率)	
  ﾓｼﾞｭｰﾙ番号	: A.39														
  機能 			: 計測画面メニュー表示中のガイド行を設定する。				
  呼出し		: void set_lcd_HI_2_guide(uchar dispnum,uchar onoff)		
  引数			: uchar dispnum												
  				: uchar onoff												
  戻り値		: なし														
  備考			: 															
 ****************************************************************************/
void set_lcd_HI_2_guide(
uchar dispnum,			//画面番号
uchar onoff				//表示オプション
)
{
//@ [D035] 2016-07-15 追加(香川)start
	uchar	valuepos = 0;		/// ローカルデータ：VALUE表示位置
//@ [D035] 2016-07-15 追加(香川)end

	///【画面番号が2相総合高調波含有率現在値より小さい場合】
	if(dispnum < HI_PCT_2_CUR_TOTAL)
	{
//@ [D035] 2016-07-15 変更(香川)start
//@		//// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@		lcd_disp_guide( onoff,strtbl_item[ITEM_HI_PCT],strtbl_phase[0],strtbl_value[VALUE_CHR_TOTAL_CU + dispnum]);
		//// 画面番号からVALUEの表示文字列の位置を取得する
		valuepos = VALUE_CHR_TOTAL_CU + dispnum;
		//// 【総合高調波含有率の場合】
		if (valuepos == VALUE_CHR_TOTAL_CU)
		{
			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( onoff,strtbl_item[ITEM_HI_PCT],strtbl_phase[0],METER_STR_HI_PCT_TOTAL);
		}
		//// 【各次高調波含有率の場合】
		else
		{
			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( onoff,strtbl_item[ITEM_HI_PCT],strtbl_phase[0],strtbl_value[valuepos]);
		}
//@ [D035] 2016-07-15 変更(香川)end
	}
	///【その他】
	else
	{
//@ [D035] 2016-07-15 変更(香川)start
//@		//// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@		lcd_disp_guide( onoff,strtbl_item[ITEM_HI_PCT],strtbl_phase[dispnum/HI_PCT_2_CUR_TOTAL],strtbl_value[VALUE_CHR_TOTAL_CU + (dispnum%HI_PCT_2_CUR_TOTAL)]);
		//// 画面番号からVALUEの表示文字列の位置を取得する
		valuepos = VALUE_CHR_TOTAL_CU + (dispnum % HI_PCT_2_CUR_TOTAL);
		//// 【総合高調波含有率の場合】
		if (valuepos == VALUE_CHR_TOTAL_CU)
		{
			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( onoff,strtbl_item[ITEM_HI_PCT],strtbl_phase[dispnum/HI_PCT_2_CUR_TOTAL],METER_STR_HI_PCT_TOTAL);
		}
		//// 【各次高調波含有率の場合】
		else
		{
			///// ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide( onoff,strtbl_item[ITEM_HI_PCT],strtbl_phase[dispnum/HI_PCT_2_CUR_TOTAL],strtbl_value[valuepos]);
		}
//@ [D035] 2016-07-15 変更(香川)end
	}
}
//@[B021] 2015-03-11 追加(三並) end

