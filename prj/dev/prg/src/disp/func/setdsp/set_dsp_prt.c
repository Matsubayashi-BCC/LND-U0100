/****************************************************************/
/*																*/
/*	機種名		：電子式遮断器用MDU「計測表示ユニット」部		*/
/*				：												*/
/*	ファイル名	：set_dsp_prt.c									*/
/*	処理名		：設定表示プログラム(保護特性設定)				*/
/*																*/
/*	作成日		：2015-02-09 三並								*/
/*																*/
/*	改定[-]		：2015-02-09 三並		 						*/
/*	改定[A]		：2015-02-09 三並,壬生	 						*/
/*	改定[B]		：2015-02-23 三並,壬生	 						*/
/*	改定[D]		：2016-06-13 三並		 						*/
/*	改定[F]		：2016-12-16 吉井		 						*/
/*	改定[J]		：2018-04-16 三並								*/
/*																*/
/****************************************************************/
/********************************************************************/
/*	＜改定履歴＞													*/
/*	[-]：シス仕(LND-B1016、LND-B1016-A)対応							*/
/*	[-11] シス仕改定A対応											*/
/*		(表示機能、[A3][A11][A12][A13][A14][A15][A17][A19][A20][A24])*/
/*																	*/
/*	<組合せ試験不具合による改定>									*/
/*	[A]：組合せ試験不具合対応。外仕(LND-E1017-A)					*/
/*	[A109] メニュー表示文字不具合修正								*/
/*		   [障害通知書番号：NS00221]								*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[B]：シス仕(LND-B1016-B)対応									*/
/*	[B020]	:	保護特性設定画面の設定不可項目に					*/
/*				大形/小形の対応を追加								*/
/*	[B021]	:	表示サイクリック(スクロール)対応					*/
/*	[B022]	:	Ts設定値　0の追加									*/
/*	[B029]	:	In設定値丸め込み									*/
/*	[@B01]	:	ソースコードの可読性向上(仕様変更外のため、@改定とした)*/
/*																	*/
/*	<システム試験障害による改定>									*/
/*	[D]：シス仕(LND-B1016-C)、外仕(LND-E1017-D)対応					*/
/*	[D032] ：インフォメーションの表示項目をMODEL、ADDRESSから		*/
/*			 MODEL(ADDRESSを含む)、PROTECT、ALARM、MEASUREに変更し、*/
/*			 それぞれの設定内容を表示する							*/
/*	[D047] ：定格電流値 Ict=630A、Ir=50の場合、In=315Aと表記する	*/
/*	[D102] ：設定電流(Ir)に小数点が表示されない不具合修正			*/
/*			 [障害通知書番号：N00061]								*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[F]：シス仕(LND-B1016-E)対応									*/
/*	[F022] ：次ページ矢印の表示位置を統一							*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[J]：シス仕(LND-B1016-H)対応									*/
/*	[J40]：CT定格250A時の表示を0.1A単位に変更。						*/
/*																	*/
/********************************************************************/

/********************************************************************/
/*                  インクルードファイル部                        	*/
/********************************************************************/
#include	"set_dsp.h"

/********************************************************************/
/*                  内部関数宣言部  （プロトタイプ宣言）            */
/********************************************************************/
		void	set_protect_dsp(void);				// 保護特性表示							<1.1.1>
static	void	set_protect_menu_dsp(void);			// 保護特性メニュー表示					<1.1.1.1>
static	void	set_ltd_mod_dsp(void);				// TL設定値変更表示						<1.1.1.2.1>
static	void	set_ltd_onoff_dsp(void);			// TL ON/OFF変更表示					<1.1.1.2.2>
static	void	set_np_onoff_dsp(void);				// NP ON/OFF変更表示					<1.1.1.2.3>
static	void	set_np_permit_dsp(void);			// NP変更許可表示						<1.1.1.2.4>
static	void	set_is_mod_dsp(void);				// Is設定値変更表示						<1.1.1.3.1>
static	void	set_ts_mod_dsp(void);				// Ts設定値変更表示						<1.1.1.3.2>
static	void	set_ts_onoff_dsp(void);				// Ts ON/OFF変更表示					<1.1.1.3.3>
static	void	set_ii_moni_dsp(void);				// Ii設定値モニタ表示					<1.1.1.3.4>
static	void	set_ts_permit_dsp(void);			// Ts変更許可表示						<1.1.1.3.5>
static	void	set_er_moni_dsp(void);				// ER設定値モニタ表示					<1.1.1.4.1>
//@[B020] 2015-02-24 壬生(追加) start
static	void	set_ltd_moni_dsp(void);				// LTD設定値表示						<1.1.1.2.5>
static	void	set_ltd_onoff_moni_dsp(void);		// LTD ON/OFF表示						<1.1.1.2.6>
static	void	set_std_moni_dsp(void);				// STD/INST設定値表示					<1.1.1.3.6>
static	void	set_std_ii_moni_dsp(void);			// Ii設定値表示							<1.1.1.3.7>
//@[B020] 2015-02-24 壬生(追加) end
//@[@B01] 2015-02-24 壬生(追加) start
//@ [D032] 2016-07-19 変更(香川)start
//@static	long	cal_ltd(uchar *decimal);			// LTD表示値計算						<1.1.1.5.1>
//@static	long	cal_std(uchar *decimal);			// STD表示値計算						<1.1.1.5.2>
		long	cal_ltd(uchar *decimal);			// LTD表示値計算						<1.1.1.5.1>
		long	cal_std(uchar *decimal);			// STD表示値計算						<1.1.1.5.2>
//@ [D032] 2016-07-19 変更(香川)end
													// LTDラベル表示						<1.1.1.5.3>
static	void	set_ltd_str(const STR_DSP_TBL* pLTDStrTbl,uchar no);
													// STDラベル表示						<1.1.1.5.4>
static	void	set_std_str(const STR_DSP_TBL* pSTDStrTbl,uchar no);
//@[@B01] 2015-02-24 壬生(追加) end

/********************************************************************/
/*					テーブル宣言部									*/
/********************************************************************/
// CT定格電流変換テーブル
static	const	ulong 	set_ict_a_tbl[CT_SET_NUM] = {
	250, 32, 63, 100, 125, 160, 225, 250, 400, 600, 630, 800, 1000, 1200, 1250, 1600
};

//////////////////////////
// 保護特性画面
//////////////////////////
//----------------------
// タイトル
//----------------------
//----------------------
// 【MENU-2】
//----------------------
#define		SET_MENU2_NUM			(3)
static const uchar *menu2_tbl[SET_MENU2_NUM] = {
	//	項目表示
	SET_P_C_LTD,					// LTD
	SET_P_C_STDINST,				// STD/INST
	SET_P_C_ER						// ER
};

//----------------------
// PRT-1～PRT-8 共通
//----------------------
// IR数値(小数点なし)
static const NUM_DSP_TBL	prt_num_not_period_tbl = {
	//	座標(縦),				座標(横),				小数点位置,	表示桁数,	文字種別,	ゼロサプレス
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
//@[-11]2014-11-13 変更(壬生) start
//@		{{6,		4},			{3,			 0}},		0,			5,			FONT6,		YES
		{{6,		4},			{3,			 1}},		0,			4,			FONT6,		YES
//@[-11]2014-11-13 変更(壬生) end
};
//@[-11]2014-12-01 追加(壬生) start
// Ii数値(小数点なし)
static const NUM_DSP_TBL	prt_num_five_len_tbl = {
	//	座標(縦),				座標(横),				小数点位置,	表示桁数,	文字種別,	ゼロサプレス
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
		{{7,		4},			{3,			 0}},		0,			5,			FONT6,		YES
};
//@[-11]2014-12-01 追加(壬生) end
// IR数値(小数点あり)
static const NUM_DSP_TBL	prt_num_period_2_tbl = {
	//	座標(縦),				座標(横),				小数点位置,	表示桁数,	文字種別,	ゼロサプレス
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
		{{6,		4},			{3,			1}},		1,			3,			FONT6,		YES
};

//@ [J40] 2018-04-16 三並(追加) start
// 数値(小数点あり[2桁目右下])
static const NUM_DSP_TBL	prt_num_period_2_tbl_CT250 = {
	//	座標(縦),				座標(横),				小数点位置,	表示桁数,	文字種別,	ゼロサプレス
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
		{{7,		4},			{3,			0}},		1,			4,			FONT6,	YES
};
//@ [J40] 2018-04-16 三並(追加) end

// IR数値(小数点あり[2桁目右下])
static const NUM_DSP_TBL	prt_num_is_tbl = {
	//	座標(縦),				座標(横),				小数点位置,	表示桁数,	文字種別,	ゼロサプレス
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
		{{6,		4},			{3,			1}},		1,			3,			FONT6,		YES
};

//@[B022] 2015-02-23 壬生(変更) start
//@static const NUM_DSP_TBL	prt_num_ts_tbl = {
//@	//	座標(縦),				座標(横),				小数点位置,	表示桁数,	文字種別,	ゼロサプレス
//@	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
//@		{{6,		8},			{3,			6}},		1,			2,			FONT6,		YES
//@};

#define		SET_PRT1_TS			(2)
#define		SET_MONI_TS_0		(6)
// Ts数値(1～3：小型　0～3：大型)
static const NUM_DSP_TBL	prt_num_ts_tbl[SET_PRT1_TS] = {
	//	座標(縦),				座標(横),				小数点位置,	表示桁数,	文字種別,	ゼロサプレス
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{6,		8},			{3,			6}},		1,			2,			FONT6,		YES		},
	{	{{6,		8},			{3,			6}},		2,			3,			FONT6,		YES		}
};
//@[B022] 2015-02-23 壬生(変更) end
//----------------------
// PRT-1～PRT-3 共通部
//----------------------
//----------------------
// PRT-1
//----------------------
//----------------------
// PRT-2
//----------------------
//@[-11] 2014-10-31 変更 (壬生) start
//@#define		SET_PRT2_NUM			(13)
//@#define		SET_PRT2_NP				(12)
//@#define		SET_NUM_PRT2_NUM		(2)
//@//ラベル・単位
//@static const STR_DSP_TBL	prt2_tbl[SET_PRT2_NUM] = {
//@	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
//@	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
//@	{	{{5,		 6},		{5,			 2}},		SET_P_C_UNIT_A,		HANC,		0	},	// "[A]"
//@	{	{{5,		10},		{5,			 7}},		SET_C_UNIT_S,		HANC,		0	},	// "[S]"
//@	{	{{6,		 3},		{2,			 1}},		SET_P_C_LTD_IN,		HANC,		0	},	// "In"
//@	{	{{6,		 7},		{2,			 6}},		SET_P_C_TL,			HANC,		0	},	// "TL"
//@	{	{{6,		11},		{2,			11}},		SET_P_C_I6T,		HANC,		0	},	// "I6t"
//@	{	{{2,		 9},		{4,			10}},		SET_S_C_ARROW,		HANC,		0	},	// "→"
//@	{	{{6,		12},		{3,			11}},		SET_C_ON,			HANC,		0	},	// "ON" 
//@	{	{{6,		13},		{4,			11}},		SET_C_OFF,			HANC,		0	},	// "OFF" 
//@	{	{{7,		 8},		{3,			 5}},		SET_S_C_UP,			HANC,		0	},	// "Λ"TL
//@	{	{{7,		 9},		{4,			 5}},		SET_S_C_DOWN,		HANC,		0	},	// "Ｖ"TL
//@	{	{{7,		 8},		{3,			 5}},		SET_S_C_RIGHT,		HANC,		0	},	// ">"TL
//@	{	{{7,		 9},		{4,			 5}},		SET_S_C_LEFT,		HANC,		0	},	// "<"TL
//@	{	{{6,		 3},		{2,			 1}},		SET_P_C_NP,			HANC,		0	}	// "NP"
//@};	

#define		SET_PRT2_NUM			(12)
#define		SET_PRT2_NUM2			(2)
#define		SET_PRT2_NP				(1)

//@[B020] 2015-02-20 壬生(追加) start
#define		SET_PRT2_MONI			(8)
#define		SET_PRT2_UDLR			(2)
#define		SET_PRT2_UD_TLARROW		(8)
#define		SET_PRT2_LR_TLARROW		(10)
//@[B020] 2015-02-20 壬生(追加) end

//ラベル・単位
static const STR_DSP_TBL	prt2_tbl[SET_PRT2_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{6,		 3},		{2,			 1}},		SET_P_C_LTD_IN,		HANC,		0	},	// "In"
	{	{{6,		 3},		{2,			 1}},		SET_P_C_IR,			HANC,		0	},	// "Ir"
	{	{{6,		 7},		{2,			 6}},		SET_P_C_TL,			HANC,		0	},	// "TL"
	{	{{6,		11},		{2,			11}},		SET_P_C_UNIT_AT,	HANC,		0	},	// "at"
	{	{{5,		14},		{5,			12}},		SET_P_C_UNIT_PER,	HANC,		0	},	// "[%]"
	{	{{5,		 6},		{5,			 2}},		SET_P_C_UNIT_A,		HANC,		0	},	// "[A]"
	{	{{5,		10},		{5,			 7}},		SET_C_UNIT_S,		HANC,		0	},	// "[S]"
	{	{{2,		13},		{4,			15}},		SET_S_C_ARROW,		HANC,		0	},	// "→"
	{	{{7,		 8},		{3,			 5}},		SET_S_C_UP,			HANC,		0	},	// "Λ"TL
	{	{{7,		 9},		{4,			 5}},		SET_S_C_DOWN,		HANC,		0	},	// "Ｖ"TL
	{	{{7,		 8},		{3,			 5}},		SET_S_C_RIGHT,		HANC,		0	},	// ">"TL
	{	{{7,		 9},		{4,			 5}},		SET_S_C_LEFT,		HANC,		0	}	// "<"TL
};	
static const STR_DSP_TBL	prt2_tbl2[SET_PRT2_NUM2] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{6,		 3},		{2,			 1}},		SET_P_C_I6T,		SYMBOL,		0	},	// "I6t"
	{	{{6,		 7},		{2,			 6}},		SET_P_C_NP,			HANC,		0	}	// "NP"
};
//@[-11] 2014-10-31 変更 (壬生) end

#define		SET_NUM_PRT2_NUM		(2)
//値
static const NUM_DSP_TBL	prt2_num_tbl[SET_NUM_PRT2_NUM] = {
	//	座標(縦),				座標(横),				小数点位置,	表示桁数,	文字種別,	ゼロサプレス
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
//@[-11] 2014-11-13 変更 (壬生) start
//@	{	{{6,		12},		{3,			11}},		0,			3,			FONT6,		YES		},	// 数値(LTD設定電流値)
//@	{	{{6,		8},			{3,			6}},		1,			4,			FONT6,		YES		}	// 数値(LTD動作時間設定値)
	{	{{6,		12},		{3,			11}},		0,			3,			FONT6,		YES		},	// 数値(LTD設定電流値)
	{	{{6,		8},			{3,			6}},		0,			3,			FONT6,		YES		}	// 数値(LTD動作時間設定値)
//@[-11] 2014-11-13 変更 (壬生) end
};

//----------------------
// PRT-3
//----------------------
#define			SET_PRT3_ON_OFS	(2)
static const uchar *prt3_tbl[SET_PRT3_ON_OFS] = {
		SET_C_ON,		// "ON"			※選択項目は連続させること
		SET_C_OFF		// "OFF"		※選択項目は連続させること
};

#define		SET_PRT3_TLSET_TBLNUM_IAFS	(4)		// TL設定テーブル数(アンペアフレーム32～250)
#define		SET_PRT3_TLSET_TBLNUM_IAFL	(5)		// TL設定テーブル数(アンペアフレーム400～1600)

static const ulong	prt3_tl_set_tbl[SET_PRT3_TLSET_TBLNUM_IAFL] = {
	120,	//  12.0
	600,	//  60.0
	800,	//  80.0
	1000,	// 100.0
	1500	// 150.0
};
//----------------------
// PRT-4～PRT-6 共通部
//----------------------
//@ [F022] 2016-12-16 変更(吉井) start
//@#define	SET_PRT4_PRT6_COM_NUM		(15)
#define		SET_PRT4_PRT6_COM_NUM		(16)
//@ [F022] 2016-12-16 変更(吉井) end

//@[B020] 2015-02-20 壬生(変更) start
//@#define		SET_PRT4_PRT6_IS_SIDE		(6)
//@#define		SET_PRT4_PRT6_IS_VRT		(2)
//@#define		SET_PRT4_PRT6_TS_SIDE		(4)
#define		SET_PRT4_PRT6_UDLR			(2)
//@ [F022] 2016-12-16 変更(吉井) start
//@ #define		SET_PRT4_PRT6_UD_INARROW	(7)
//@ #define		SET_PRT4_PRT6_UD_TSARROW	(9)
//@ #define		SET_PRT4_PRT6_LR_INARROW	(11)
//@ #define		SET_PRT4_PRT6_LR_TSARROW	(13)
#define		SET_PRT4_PRT6_ARROW			(8)
#define		SET_PRT4_PRT6_UD_INARROW	(SET_PRT4_PRT6_COM_NUM - SET_PRT4_PRT6_ARROW)
#define		SET_PRT4_PRT6_UD_TSARROW	(SET_PRT4_PRT6_UD_INARROW + SET_PRT4_PRT6_UDLR)
#define		SET_PRT4_PRT6_LR_INARROW	(SET_PRT4_PRT6_UD_TSARROW + SET_PRT4_PRT6_UDLR)
#define		SET_PRT4_PRT6_LR_TSARROW	(SET_PRT4_PRT6_LR_INARROW + SET_PRT4_PRT6_UDLR)
//@ [F022] 2016-12-16 変更(吉井) end
//@[B020] 2015-02-20 壬生(変更) end
//@ [F022] 2016-12-16 削除(吉井) start
//#define		SET_PRT4_PRT6_ARROW			(7)
//@ [F022] 2016-12-16 削除(吉井) end

static const STR_DSP_TBL	prt4_prt6_com_tbl[SET_PRT4_PRT6_COM_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{7,		 6},		{5,			 0}},		SET_P_C_UNIT_XIN,	HANC,		0	},	// "[xIn]"
	{	{{7,		 6},		{5,			 0}},		SET_P_C_UNIT_XIR,	HANC,		0	},	// "[xIr]"
	{	{{5,		10},		{5,			 7}},		SET_C_UNIT_S,		HANC,		0	},	// "[S]"
	{	{{6,		 3},		{2,			 1}},		SET_P_C_IS,			HANC,		0	},	// "Is"
	{	{{6,		 7},		{2,			 6}},		SET_P_C_TS,			HANC,		0	},	// "Ts"
	{	{{6,		11},		{2,			11}},		SET_P_C_I2T,		SYMBOL,		0	},	// "I2t"
	{	{{3,		12},		{3,			14}},		SET_S_C_ARROW,		HANC,		0	},	// "→"
//@ [F022] 2016-12-16 追加(吉井) start
	{	{{3,		13},		{4,			14}},		SET_S_C_ARROW,		HANC,		0	},	// "→"
//@ [F022] 2016-12-16 追加(吉井) end
	{	{{7,		 4},		{3,			 0}},		SET_S_C_UP,			HANC,		0	},	// "Λ"In
	{	{{7,		 5},		{4,			 0}},		SET_S_C_DOWN,		HANC,		0	},	// "Ｖ"In
	{	{{7,		 8},		{3,			 5}},		SET_S_C_UP,			HANC,		0	},	// "Λ"Ts
	{	{{7,		 9},		{4,			 5}},		SET_S_C_DOWN,		HANC,		0	},	// "Ｖ"Ts
	{	{{7,		 4},		{3,			 0}},		SET_S_C_RIGHT,		HANC,		0	},	// ">"In
	{	{{7,		 5},		{4,			 0}},		SET_S_C_LEFT,		HANC,		0	},	// "<"In
	{	{{7,		 8},		{3,			 5}},		SET_S_C_RIGHT,		HANC,		0	},	// ">"Ts
	{	{{7,		 9},		{4,			 5}},		SET_S_C_LEFT,		HANC,		0	}	// "<"Ts
};

#define		SET_PRT6_COM_NUM		(3)
//@[@B01] 2015-02-24 壬生(追加) start
#define		SET_PRT6_COM_NUM_STR	(1)
#define		SET_PRT6_COM_NUM_ARROW	(2)
//@[@B01] 2015-02-24 壬生(追加) end
static const STR_DSP_TBL	prt6_com_tbl[SET_PRT6_COM_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{5,		 6},		{5,			 2}},		SET_P_C_UNIT_A,		HANC,		0	},	// "[A]"
	{	{{6,		 3},		{2,			 1}},		SET_P_C_II,			HANC,		0	},	// "Ii"
	{	{{2,		 5},		{4,			 5}},		SET_S_C_ARROW,		HANC,		0	}	// "→"
};


//----------------------
// PRT-5
//----------------------
//----------------------
// PRT-6
//----------------------

//@[B020] 2015-02-24 壬生(変更) start
//@#define		SET_PRT7_PRT8_COM_NUM		(7)
#define		SET_PRT7_PRT8_COM_NUM		(6)
#define		SET_PRT7_PRT8_COM_VER		(2)
//@[B020] 2015-02-24 壬生(変更) end

static const STR_DSP_TBL	prt7_prt8_com_tbl[SET_PRT7_PRT8_COM_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{6,		 6},		{5,			 1}},		SET_C_UNIT_MA,		HANC,		0	},	// "[mA]"
	{	{{5,		10},		{5,			 7}},		SET_C_UNIT_S,		HANC,		0	},	// "[s]"
//@[B020] 2015-02-24 壬生(削除) start
//@	{	{{2,		 9},		{4,			10}},		SET_S_C_ARROW,		HANC,		0	},	// "→"
//@[B020] 2015-02-24 壬生(削除) end
	{	{{6,		 3},		{2,			 1}},		SET_P_C_IN,			SYMBOL,		0	},	// "I⊿n"
	{	{{6,		 7},		{2,			 6}},		SET_P_C_TE,			HANC,		0	},	// "Te"
	{	{{6,		 3},		{2,			 1}},		SET_P_C_NOT_NP,		HANC,		0	},	// "--"
	{	{{6,		 7},		{2,			 6}},		SET_P_C_NOT_NP,		HANC,		0	}	// "--"
};

//----------------------
// PRT-7
//----------------------
//----------------------
// PRT-8
//----------------------
static const NUM_DSP_TBL	prt8_num_tbl = {
	//	座標(縦),				座標(横),				小数点位置,	表示桁数,	文字種別,	ゼロサプレス
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
		{{6,		8},			{3,			6}},		2,			3,			FONT6,		YES			// 数値(漏電動作時間設定値)
};


/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 保護特性表示												
  ﾓｼﾞｭｰﾙ番号	: 1.1.1														
  機能 			: 保護特性の表示および設定を行う。							
  呼出し		: void set_protect_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_protect_dsp(void)
{
	///【計測値表示以外[1]が0(非表示)の場合】
	if (OFF == dispsts.lcdset[SET_DSP_LEVEL1])
	{
		//// 保護特性メニュー表示(1.1.1.1)を実行する
		set_protect_menu_dsp();
	}
	///【その他】
	else
	{
		////【メインメニューで選択された場所チェック
		////【計測値表示以外[0階層]チェック
		switch(dispsts.lcdset[SET_DSP_LEVEL0])
		{
		//// LTD
		case (uchar)SET_MENU_LTD:
//@[B020] 2015-02-19 壬生(追加) start
			/////【AFが400以上の場合】
			if(SET_MENU_400AF <= (d_set_mon.etr.etr1.iaf & 0x0F))
			{
				//////【2項目目】
				if(ON == dispsts.lcdset[SET_DSP_LEVEL2])
				{
					///////LTD ON/OFF表示(1.1.1.2.6)を実行する
					set_ltd_onoff_moni_dsp();
				}
				//////【1項目目】
				else
				{
					///////LTD設定値表示(1.1.1.2.5)を実行する
					set_ltd_moni_dsp();
				}
				break;
			}
//@[B020] 2015-02-19 壬生(追加) end
			/////【4項目】
			if (ON == dispsts.lcdset[SET_DSP_LEVEL4])
			{
				//////NP変更許可表示(1.1.1.2.4)を実行する
				set_np_permit_dsp();
			}
			/////【3項目】
			else if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
			{
				//////NP ON/OFF変更表示(1.1.1.2.3)を実行する
				set_np_onoff_dsp();
			}
			/////【2項目】
			else if (ON == dispsts.lcdset[SET_DSP_LEVEL2])
			{
				//////TL ON/OFF変更表示(1.1.1.2.2)を実行する
				set_ltd_onoff_dsp();
			}
			/////【1項目】
			else
			{
				////// TL設定値変更表示(1.1.1.2.1)を実行する
				set_ltd_mod_dsp();
			}
			break;
		//// STD/INST
		case (uchar)SET_MENU_STD:
//@[B020] 2015-02-19 壬生(追加) start
			/////【AFが400以上の場合】
			if(SET_MENU_400AF <= (d_set_mon.etr.etr1.iaf & 0x0F))
			{
				//////【2項目目】
				if(ON == dispsts.lcdset[SET_DSP_LEVEL2])
				{
					///////Ii設定値モニタ表示(AF400未満)(1.1.1.3.7)を実行する
					set_std_ii_moni_dsp();
				}
				//////【1項目目】
				else
				{
					///////STD/INST設定値表示(1.1.1.3.6)を実行する
					set_std_moni_dsp();
				}
				break;
			}
//@[B020] 2015-02-19 壬生(追加) end
			/////【5項目】
			if (ON == dispsts.lcdset[SET_DSP_LEVEL5])
			{
				//////変更許可表示(1.1.1.3.5)を実行する
				set_ts_permit_dsp();
			}
			/////【4項目】
			else if (ON == dispsts.lcdset[SET_DSP_LEVEL4])
			{
				//////Ii設定値モニタ表示(1.1.1.3.4)を実行する
				set_ii_moni_dsp();
			}
			/////【3項目】
			else if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
			{
				//////ON/OFF変更表示(1.1.1.3.3)を実行する
				set_ts_onoff_dsp();
			}
			/////【2項目】
			else if (ON == dispsts.lcdset[SET_DSP_LEVEL2])
			{
				//////Ts設定値変更表示(1.1.1.3.2)を実行する
				set_ts_mod_dsp();
			}
			/////【1項目】
			else
			{
				//////IS設定値変更表示(1.1.1.3.1)を実行する
				set_is_mod_dsp();
			}
			break;
		//// ER
		case (uchar)SET_MENU_ER:
			///// ER設定値モニタ表示(1.1.1.4.1)を実行する
			set_er_moni_dsp();
			break;
		//// その他
		default :
			///// 未処理
			break;
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 保護特性メニュー表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.1.1													
  機能 			: 保護特性メニューの表示を行う。							
  呼出し		: void set_protect_menu_dsp(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_protect_menu_dsp(void)
{
//@[A109] 2015-01-14 変更(壬生) start
//@	SET_USHORT_BIT 		*req_trip_sel;	///ローカルデータ： 過電流引きはずし設定情報(設定要求)
//@
//@	/// 過電流引きはずし設定情報(ローカルデータ)に過電流引きはずし設定情報を取得
//@	req_trip_sel  = (SET_USHORT_BIT*)&d_set_req.etr.etr4.trip_sel;
	SET_USHORT_BIT 		*trip_sel;	///ローカルデータ： 過電流引きはずし設定情報

	/// 過電流引きはずし設定情報(ローカルデータ)に過電流引きはずし設定情報を取得
	trip_sel  = (SET_USHORT_BIT*)&d_set_mon.etr.etr4.trip_sel;
//@[A109] 2015-01-14 変更(壬生) end

	///【 非表示の場合】
	if (SET_MENU_NOTHING == dispsts.lcdset[SET_DSP_LEVEL0])
	{
		////関数を終了する
		////return
		return;
	}

	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x01,SET_P_C_PROTECT,NULL,NULL);

	///【横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
		lcd_disp_pdmenu( 0, 5, &menu2_tbl[0], SET_MENU2_NUM, dispsts.lcdset[SET_DSP_LEVEL0]-1, NULL, lcd_set.lcd1.directin, 0);
	}
	///【その他】
	else
	{
		////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
		lcd_disp_pdmenu( 6, 2, &menu2_tbl[0], SET_MENU2_NUM, dispsts.lcdset[SET_DSP_LEVEL0]-1, NULL, lcd_set.lcd1.directin, 0);
	}

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	/// キー操作(メニュー)(A.7)を実行する
	set_key_menu(&dispsts.lcdset[SET_DSP_LEVEL0],
				 &dispsts.lcdset[SET_DSP_LEVEL1],
//@[B021] 2015-02-19 壬生(変更) start
//@				 SET_MENU_LTD, SET_MENU_ER, SET_MENU_LTD, SET_MENU_ER);
				 SET_MENU_LTD, SET_MENU_ER, SET_MENU_ER, SET_MENU_LTD);
//@[B021] 2015-02-19 壬生(変更) end

	///【エンターが押された場合】
	if (SW_ENTER == sw_data)
	{
		////押された位置によってそれぞれの関数を呼び出す
		////【計測値表示以外[0階層]チェック】
		switch(dispsts.lcdset[SET_DSP_LEVEL0])
		{
			/////1番目：LTD
			case (uchar)SET_MENU_LTD:
				//////設定変更用ワーク[0]～[2]に LT設定電流値・I6t・NP 取得
				set_mod_work[SET_WORK_OFS_0] = d_set_mon.etr.etr4.tl;
//@[A109] 2015-01-14 変更(壬生) start
//@				set_mod_work[SET_WORK_OFS_1] = req_trip_sel->bit.b4;
//@				set_mod_work[SET_WORK_OFS_2] = req_trip_sel->bit.b3;
				set_mod_work[SET_WORK_OFS_1] = trip_sel->bit.b4;
				set_mod_work[SET_WORK_OFS_2] = trip_sel->bit.b3;
//@[A109] 2015-01-14 変更(壬生) end
				break;
			/////2番目：STD
			case (uchar)SET_MENU_STD:
				//////設定変更用ワーク[0]～[2]に IS・TL・I2t 取得
				set_mod_work[SET_WORK_OFS_0] = d_set_mon.etr.etr4.is;
				set_mod_work[SET_WORK_OFS_1] = d_set_mon.etr.etr4.ts;
//@[A109] 2015-01-14 変更(壬生) start
//@				set_mod_work[SET_WORK_OFS_2] = req_trip_sel->bit.b1;
				set_mod_work[SET_WORK_OFS_2] = trip_sel->bit.b1;
//@[A109] 2015-01-14 変更(壬生) end
				break;
			/////3番目：ER
			case (uchar)SET_MENU_ER:
				//////無処理
				break;
			//////その他
			default:
				//////無処理
				break;
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: TL設定値変更表示											
  ﾓｼﾞｭｰﾙ番号	: 1.1.1.2.1													
  機能 			: LTD動作時間の設定変更時の表示を行う。						
  呼出し		: void set_ltd_mod_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_ltd_mod_dsp(void)
{
	const NUM_DSP_TBL*	pIrNumTbl;		///ローカルデータ： Ir数値テーブルポインタ
	const STR_DSP_TBL*	pTlStrTbl;		///ローカルデータ： TL文字テーブルポインタ
	const NUM_DSP_TBL*	pTlNumTbl;		///ローカルデータ： TL数値テーブルポインタ
	long				noWork[2];		///ローカルデータ： 数値表示用ワーク(0:Ir/1:LTD設定電流)
	int					pos;			///ローカルデータ： ポジション(0:縦 1:横)
	uchar 				nowSelIdx;		///ローカルデータ： 現在選択中インデックス(0xFFは範囲外の値)
	uchar 				tblNum;			///ローカルデータ： テーブル数
	uchar 				idx;			///ローカルデータ： ワークインデックス
//@[@B01] 2015-02-20 壬生(削除) start
//@	ushort				mod;			///ローカルデータ： 割り算端数
//@	uchar				work;			///ローカルデータ： 一時格納ワーク
//@[@B01] 2015-02-20 壬生(削除) end
//@[@B01] 2015-02-20 壬生(追加) start
	uchar				decimal;		///ローカルデータ： 小数点表示情報（OFF(0)：小数点なし／ON(1)：小数点あり）
//@[@B01] 2015-02-20 壬生(追加) end

	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x03,SET_P_C_PROTECT,SET_P_C_LTD,NULL);
	
	///ポジションを横にセット
	pos = ON;
	///TL文字テーブルに ラベル・数値テーブルをセット
	pTlStrTbl	= prt2_tbl;
	///TL数値テーブルに 数値テーブルをセット
	pTlNumTbl	= prt2_num_tbl;

	/// Ir数値テーブルポインタに小数点無し数値テーブルをセット
	pIrNumTbl	= &prt_num_not_period_tbl;
	
	///【表示が横以外】
	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
	{
		//// 縦表示
		pos = OFF;
	}
	/// 数値表示ワーク[1]にLTD設定電流値取得
	noWork[1] = (long)d_set_mon.etr.etr4.il;

//@[@B01] 2015-02-20 壬生(変更) start
//@	/// 数値表示ワーク[0]に (CT定格電流 × 設定電流Ir) を格納
//@	noWork[0] = set_ict_a_tbl[d_set_mon.etr.etr1.ict] * (ulong)d_set_mon.etr.etr2.ir;
//@
//@	///【CT定格電流＝32Aの場合】
//@	if (d_set_mon.etr.etr1.ict == CT_RATIO_32A)
//@	{
//@		//// ① ICT×IR÷10を算出(0.1A単位)(A)
//@		noWork[0] = noWork[0] / SET_ROUND_DWN_1POINT;
//@
//@		//// ② ICT×IR÷10の余り(1A未満の端数)算出
//@		mod = noWork[0] % 10;
//@		
//@		//// ③ Aの内、1A未満の端数を除去
//@		noWork[0] = noWork[0] - mod;
//@		
//@		//// ④ 端数より、二捨三入、七捨八入用の加算処理を行う。
//@		////【余りが3未満】
//@		if (mod < 3)
//@		{
//@			///// 無処理			// 加算値 0
//@		}
//@		////【8未満】
//@		else if (mod < 8)
//@		{
//@			///// 加算値 5
//@			noWork[0] = noWork[0] + 5;
//@		}
//@		////【その他】
//@		else
//@		{
//@			///// 加算値 10
//@			noWork[0] = noWork[0] + 10;
//@		}
//@		////一時格納ワークに数値表示ワーク[0]の切り捨て除算を格納
//@		work = noWork[0] % SET_ROUND_DWN_1POINT;
//@		////【一時格納ワークが0】
//@		if (work == 0)
//@		{
//@			/////数値表示ワーク[0]を1/10にする
//@			noWork[0] = noWork[0] / SET_ROUND_DWN_1POINT;
//@		}
//@//@[-11] 2014-11-20 追加(壬生) start
//@		////【その他】
//@		else
//@		{
//@			///// 小数点ありテーブルを格納
//@			pIrNumTbl = &prt_num_period_2_tbl;
//@		}
//@[-11] 2014-11-20 追加(壬生) end
//@	}
//@	/// 【CT定格電流＝250Aの場合】
//@	else if ((d_set_mon.etr.etr1.ict == CT_RATIO_NONE) || (d_set_mon.etr.etr1.ict == CT_RATIO_250A))
//@	{
//@		//// 1桁目四捨五入
//@		noWork[0] = (noWork[0] + SET_ROUND_OFF_1POINT) / SET_ROUND_DWN_1POINT;
//@		////数値表示ワークの割り算端数を格納
//@		mod = noWork[0] % SET_ROUND_DWN_1POINT;
//@		////【割り算端数が0】
//@		if (mod == 0)
//@		{
//@			/////数値表示ワーク[0]を1/10にする
//@			noWork[0] = noWork[0] / SET_ROUND_DWN_1POINT;
//@		}
//@[-11] 2014-11-20 追加(壬生) start
//@		////小数点有で数値が4桁以上になる場合
//@		////【数値表示ワーク[0]の値が1000以上】
//@		else if(noWork[0] >= 1000)
//@		{
//@			///// 加算値 5
//@			noWork[0] = noWork[0] + 5;
//@			/////数値表示ワーク[0]を1/10にする
//@			noWork[0] = noWork[0] / SET_ROUND_DWN_1POINT;
//@		}
//@		////【その他】
//@		else
//@		{
//@			///// 小数点ありテーブルを格納
//@			pIrNumTbl = &prt_num_period_2_tbl;
//@		}
//@[-11] 2014-11-20 追加(壬生) end
//@	}
//@	///【その他】
//@	else
//@	{
//@		//// 2桁目四捨五入
//@		noWork[0] = (noWork[0] + SET_ROUND_OFF_2POINT) / SET_ROUND_DWN_2POINT;
//@	}
	
	///LTD表示値計算(1.1.1.5.1)を実行する
	///設定数値ワークに戻り値を格納
	noWork[0] = cal_ltd(&decimal);
	
	///【小数点情報があり】
	if(decimal == ON)
	{
//@ [J40] 2018-04-16 三並(変更) start
//@		//// 小数点ありテーブルを格納
//@		pIrNumTbl = &prt_num_period_2_tbl;
		//// 【CT定格電流＝250Aの場合】
		if ((d_set_mon.etr.etr1.ict == CT_RATIO_NONE) || (d_set_mon.etr.etr1.ict == CT_RATIO_250A))
		{
			///// 小数点ありテーブルを格納
			pIrNumTbl = &prt_num_period_2_tbl_CT250;
		}
		else
		{
			///// 小数点ありテーブルを格納
			pIrNumTbl = &prt_num_period_2_tbl;
		}
//@ [J40] 2018-04-16 三並(変更) end
	}
//@[@B01] 2015-02-20 壬生(変更) end

//@[@B01] 2015-02-20 壬生(変更) start
//@	///【ポジションが縦】
//@	if(pos == OFF)
//@	{
//@		//// ラベル,単位表示
//@		////Loop 1 start
//@		for(cnt = 0; cnt < SET_PRT2_NUM ; ++cnt)
//@		{
//@			///// 【"Ir"表示の場合】
//@			if (lcd_set.lcd2.InIr_chg == SET_LCD_IR_DSP)
//@			{
//@				//////【cntがΛに来たとき】
//@				if(cnt == 7)
//@				{
//@					///////cntを><表示に移動(cnt+2)
//@					cnt +=2;
//@				}
//@				//////【cntが最後を表示し終えていたなら】
//@				if(cnt < 11)
//@				{
//@					///////ラベル,単位表示
//@					///////文字列セット(Z.100)を実行する
//@					str_set(pTlStrTbl[cnt+1].crdnt[pos].page, pTlStrTbl[cnt+1].crdnt[pos].colblk,
//@							pTlStrTbl[cnt+1].str, pTlStrTbl[cnt+1].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
//@				}
//@			}
//@			/////【"In"表示の場合】
//@			else
//@			{
//@				//////【cntがIrのとき】
//@				if(cnt == 1)
//@				{
//@					///////Irを飛ばす
//@					cnt++;
//@				}
//@				//////【cntがΛに来たとき】
//@				else if(cnt == 8)
//@				{
//@					///////cntを><表示に移動(cnt+2)
//@					cnt +=2;
//@				}
//@				//////ラベル,単位表示
//@				//////文字列セット(Z.100)を実行する
//@				str_set(pTlStrTbl[cnt].crdnt[pos].page, pTlStrTbl[cnt].crdnt[pos].colblk,
//@						pTlStrTbl[cnt].str, pTlStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
//@			}
//@		}
//@	}
//@	///【横】
//@	else
//@	{
//@		//// ラベル,単位表示
//@		////Loop 2 start
//@		for(cnt = 0; cnt < (SET_PRT2_NUM - 2); ++cnt)
//@		{
//@			/////【"Ir"表示の場合】
//@			if (lcd_set.lcd2.InIr_chg == SET_LCD_IR_DSP)
//@			{
//@				//////cntが>に来たときは表示を書き込まない
//@				//////【cntが9未満】
//@				if(cnt < 9)
//@				{
//@					///////ラベル,単位表示
//@					///////文字列セット(Z.100)を実行する
//@					str_set(pTlStrTbl[cnt+1].crdnt[pos].page, pTlStrTbl[cnt+1].crdnt[pos].colblk,
//@							pTlStrTbl[cnt+1].str, pTlStrTbl[cnt+1].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
//@				}
//@			}
//@			///// 【"In"表示の場合】
//@			else
//@			{
//@				//////【cntがIrのとき】
//@				if(cnt == 1)
//@				{
//@					///////Irを飛ばす
//@					cnt++;
//@				}
//@				//////ラベル,単位表示
//@				//////文字列セット(Z.100)を実行する
//@				str_set(pTlStrTbl[cnt].crdnt[pos].page, pTlStrTbl[cnt].crdnt[pos].colblk,
//@						pTlStrTbl[cnt].str, pTlStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
//@			}
//@		}
//@		////Loop 2 end
//@	}

	///LTDラベル表示(1.1.1.5.3)を実行する
	set_ltd_str(pTlStrTbl,(SET_MONI_IN | SET_MOD_PRT));
//@[@B01] 2015-02-20 壬生(変更) end

//@[B020] 2015-02-23 壬生(変更) start
//@	///【アンペアフレームが32～250の場合】
//@	if (d_set_mon.etr.etr1.iaf <= SET_ANPFLM_BORDER)
//@	{
//@		//// テーブル数(4)
//@		tblNum = SET_PRT3_TLSET_TBLNUM_IAFS;
//@	}
//@	/// 【アンペアフレームが400～1600の場合】
//@	else
//@	{
//@		//// テーブル数(5)
//@		tblNum = SET_PRT3_TLSET_TBLNUM_IAFL;
//@	}
	/// テーブル数(4)
	tblNum = SET_PRT3_TLSET_TBLNUM_IAFS;
//@[B020] 2015-02-23 壬生(変更) end
	
	/// 現在選択中インデックス取得 （デフォルト 0x00）
	nowSelIdx = 0xFF;
	///Loop 1 start
	for (idx = 0; idx < tblNum; idx++)
	{
		////【設定変更用ワーク[0]がTL設定テーブルと一致】
		if (set_mod_work[SET_WORK_OFS_0] == prt3_tl_set_tbl[idx])
		{
			///// 現在選択中インデックスにワークインデックスを格納
			nowSelIdx = idx;
		}
	}
	///Loop 1 end

	/// In表示
	///表示数値セット()を実行する。
	set_val(pIrNumTbl,0,pos,noWork[0],DIS_NORMAL);
	
	/// TL反転表示
	///表示数値セット()を実行する。
	set_val(pTlNumTbl,1,pos,(set_mod_work[SET_WORK_OFS_0]/10),DIS_REVERSE);

	/// ILt表示
	///表示数値セット()を実行する。
	set_val(pTlNumTbl,0,pos,noWork[1],DIS_NORMAL);

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// Up
		case (ushort)SW_UP:
			/////【現在表示インデックスが0xFF】
			if (nowSelIdx == 0xFF)
			{
				////// 操作前に範囲外の場合は最小値とする
				nowSelIdx = 0;
			}
			/////【現在表示インデックスが(テーブル数 - 1)未満】
			else if (nowSelIdx < (tblNum - 1))
			{
				////// 最大値でない場合は、カウントアップする
				nowSelIdx++;
			}
			/////【その他】
			else
			{
//@[B021] 2015-02-19 壬生(変更) start
//@				////// 最大値以上の場合は、最大値とする
//@				nowSelIdx = (tblNum - 1);
				////// 操作前に範囲外の場合は最小値とする
				nowSelIdx = 0;
//@[B021] 2015-02-19 壬生(変更) end
			}
			/////設定変更用ワーク[0]にTL設定テーブルの値を格納
			set_mod_work[SET_WORK_OFS_0] = prt3_tl_set_tbl[nowSelIdx];
			break;
		//// Down
		case (ushort)SW_DOWN:
			/////【現在表示インデックスが0xFF】
			if (nowSelIdx == 0xFF)
			{
				////// 操作前に範囲外の場合は最大値とする
				nowSelIdx = (tblNum - 1);
			}
			/////【現在表示インデックスが 0 超過】
			else if (nowSelIdx > 0)
			{
				////// 0でない場合は、カウントダウンする
				nowSelIdx--;
			}
			/////【その他】
			else
			{
//@[B021] 2015-02-19 壬生(変更) start
//@				////// 0の場合は、無処理
				////// 最小値以上の場合は、最大値とする
				nowSelIdx = (tblNum - 1);
//@[B021] 2015-02-19 壬生(変更) end
			}
			/////設定変更用ワーク[0]にTL設定テーブルの値を格納
			set_mod_work[SET_WORK_OFS_0] = prt3_tl_set_tbl[nowSelIdx];
			break;
		//// メニューボタン
		case (ushort)SW_MENU:
			///// 親画面に戻る
			dispsts.lcdset[SET_DSP_LEVEL1] = OFF;
			break;
		//// Enter
		case (ushort)SW_ENTER:
			///// 子画面に移行
			dispsts.lcdset[SET_DSP_LEVEL2] = ON;
			break;
		////その他
		default :
			///// 未処理
			break;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: TL ON/OFF変更表示											
  ﾓｼﾞｭｰﾙ番号	: 1.1.1.2.2													
  機能 			: I6t設定変更を行う。										
  呼出し		: void set_ltd_onoff_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_ltd_onoff_dsp(void)
{
	const STR_DSP_TBL*	pTlStrTbl;		///ローカルデータ： TL文字テーブルポインタ
//@[@B01] 2015-02-20 壬生(追加) start
	uchar				opt;			///ローカルデータ： オプション
//@[@B01] 2015-02-20 壬生(追加) end

	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x03,SET_P_C_PROTECT,SET_P_C_LTD,NULL);

//@[@B01] 2015-02-20 壬生(削除) start
//@	///ポジションを横にセット
//@	pos = ON;
//@[@B01] 2015-02-20 壬生(削除) end
    
	///TL文字テーブルに ラベル・単位テーブルを格納
	pTlStrTbl	= prt2_tbl2;
//@[-11] 2014-10-31 削除(壬生) start
//@	pTlNumTbl	= prt2_num_tbl;
//@[-11] 2014-10-31 削除(壬生) end
//@[@B01] 2015-02-20 壬生(削除) start
//@	///【横以外】
//@	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
//@	{
//@		//// 縦表示
//@		pos = OFF;
//@	}
//@[@B01] 2015-02-20 壬生(削除) end
	
//@[-11] 2014-10-31 削除(壬生) start
//@	decimal = ON;		// 小数点あり
//@	// CT定格電流 × 設定電流Ir
//@	noWork = set_ict_a_tbl[d_set_mon.etr.etr1.ict] * (ulong)d_set_mon.etr.etr2.ir;
//@	// CT定格電流＝32Aの場合
//@	if (d_set_mon.etr.etr1.ict == CT_RATIO_32A)
//@	{
//@		// ① ICT×IR÷10を算出(0.1A単位)(A)
//@		noWork = noWork / SET_ROUND_DWN_1POINT;
//@		// ② ICT×IR÷10の余り(1A未満の端数)算出
//@		mod = noWork % 10;
//@		
//@		// ③ Aの内、1A未満の端数を除去
//@		noWork = noWork - mod;
//@		
//@		// ④ 端数より、二捨三入、七捨八入用の加算処理を行う。
//@		if (mod < 3)				// 0～2
//@		{
//@			// 無処理			// 加算値 0
//@		}
//@		else if (mod < 8)			// 3～7
//@		{
//@			noWork = noWork + 5;		// 加算値 5
//@		}
//@		else						// 8～9
//@		{
//@			noWork = noWork + 10;		// 加算値 10
//@		}
//@		work = noWork % SET_ROUND_DWN_1POINT;
//@		if (work == 0)
//@		{
//@			noWork = noWork / SET_ROUND_DWN_1POINT;
//@			decimal = OFF;		// 小数点なし
//@		}
//@	}
//@	// CT定格電流＝250Aの場合
//@	else if ((d_set_mon.etr.etr1.ict == CT_RATIO_NONE) || (d_set_mon.etr.etr1.ict == CT_RATIO_250A))
//@	{
//@		// 1桁目四捨五入
//@		noWork = (noWork + SET_ROUND_OFF_1POINT) / SET_ROUND_DWN_1POINT;
//@		mod = noWork % SET_ROUND_DWN_1POINT;
//@		if (mod == 0)
//@		{
//@			noWork = noWork / SET_ROUND_DWN_1POINT;
//@			decimal = OFF;		// 小数点なし
//@		}
//@	}
//@	else
//@	{
//@		// 2桁目四捨五入
//@		noWork = (noWork + SET_ROUND_OFF_2POINT) / SET_ROUND_DWN_2POINT;
//@		decimal = OFF;		// 小数点なし
//@	}
//@	// In(Ir)数値表示
//@	// 	小数点表示ありの場合
//@	if (decimal == ON)
//@	{
//@		// In(Ir)表示（0.1A単位）
//@		pIrNumTbl	= &prt_num_period_2_tbl;
//@	}
//@[-11] 2014-10-31 削除(壬生) end

//@[-11] 2014-10-31 変更(壬生) start	
//@	//// 項目,単位表示(I6t)
//@	for(cnt = 0; cnt < (SET_PRT2_NUM - 9); ++cnt)
//@	{
//@		str_set(pTlStrTbl[cnt].crdnt[pos].page, pTlStrTbl[cnt].crdnt[pos].colblk,
//@				pTlStrTbl[cnt].str, pTlStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
//@	}

//@[@B01] 2015-02-24 壬生(変更) start
//@	/// 【NF以外または4P以外の場合】
//@	if ((NF != d_set_mon.etr.etr1.btype) || (POLE_4 != d_set_mon.etr.etr1.pole))
//@	{			
//@		//// 項目,単位表示(I6tのみ)
//@		////Loop 1 start
//@		for(cnt = 0; cnt < SET_PRT2_NP; ++cnt)
//@		{
//@			/////文字列セット(Z.100)を実行する
//@			str_set(pTlStrTbl[cnt].crdnt[pos].page, pTlStrTbl[cnt].crdnt[pos].colblk,
//@					pTlStrTbl[cnt].str, pTlStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
//@		////Loop 1 end
//@		}
//@		//// I6tメニュー表示
//@		////【LCD表示方向：横方向】
//@		if (lcd_set.lcd1.directin == SET_LCD_CORSS)
//@		{
//@			/////設定メニュー表示(LIB.LCD.5)を実行する
//@			lcd_disp_set_menu( 3, 0, &prt3_tbl[0], SET_PRT3_ON_OFS, SETONOFF(set_mod_work[SET_WORK_OFS_1]), lcd_set.lcd1.directin,SET_DSP_MENU_ALL_OPT);
//@		}
//@		////【その他】
//@		else
//@		{
//@			/////設定メニュー表示(LIB.LCD.5)を実行する
//@			lcd_disp_set_menu( 7, 4, &prt3_tbl[0], SET_PRT3_ON_OFS, SETONOFF(set_mod_work[SET_WORK_OFS_1]), lcd_set.lcd1.directin,SET_DSP_MENU_ALL_OPT);
//@		}
//@	}
//@	///【その他】
//@	else
//@	{
//@		//// 項目,単位表示(I6tとNP)
//@		////Loop 2 start
//@		for(cnt = 0; cnt < SET_PRT2_NUM2; ++cnt)
//@		{
//@			/////文字列セット(Z.100)を実行する
//@			str_set(pTlStrTbl[cnt].crdnt[pos].page, pTlStrTbl[cnt].crdnt[pos].colblk,
//@					pTlStrTbl[cnt].str, pTlStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
//@		////Loop 2 end
//@		}
//@		//// I6tメニュー表示
//@		////【LCD表示方向：横方向】
//@		if (lcd_set.lcd1.directin == SET_LCD_CORSS)
//@		{
//@			/////設定メニュー表示(LIB.LCD.5)を実行する
//@			lcd_disp_set_menu( 3, 0, &prt3_tbl[0], SET_PRT3_ON_OFS, SETONOFF(set_mod_work[SET_WORK_OFS_1]), lcd_set.lcd1.directin,SET_DSP_MENU_UPDOWN_OPT);
//@		}
//@		////【その他】
//@		else
//@		{
//@			/////設定メニュー表示(LIB.LCD.5)を実行する
//@			lcd_disp_set_menu( 7, 4, &prt3_tbl[0], SET_PRT3_ON_OFS, SETONOFF(set_mod_work[SET_WORK_OFS_1]), lcd_set.lcd1.directin,SET_DSP_MENU_UPDOWN_OPT);
//@		}
//@		//// NPメニュー表示
//@		////【LCD表示方向：横方向】
//@		if (lcd_set.lcd1.directin == SET_LCD_CORSS)
//@		{
//@			/////設定メニュー表示(LIB.LCD.5)を実行する
//@			lcd_disp_set_menu( 3, 5, &prt3_tbl[0], SET_PRT3_ON_OFS, SETONOFF(set_mod_work[SET_WORK_OFS_2]), lcd_set.lcd1.directin,LCD_MENU_OPT_NEXT_PAGEGRF);
//@		}
//@		////【その他】
//@		else
//@		{
//@			/////設定メニュー表示(LIB.LCD.5)を実行する
//@			lcd_disp_set_menu( 7, 8, &prt3_tbl[0], SET_PRT3_ON_OFS, SETONOFF(set_mod_work[SET_WORK_OFS_2]), lcd_set.lcd1.directin,LCD_MENU_OPT_NEXT_PAGEGRF);
//@		}
//@	}

	///LTDラベル表示(1.1.1.5.3)を実行する
	set_ltd_str(pTlStrTbl,(SET_MONI_I6T | SET_MOD_PRT));

	///オプションに全オプションを設定
	opt = SET_DSP_MENU_ALL_OPT;

	/// 【NF かつ 4Pの場合】
	if ((NF == d_set_mon.etr.etr1.btype) && (POLE_4 == d_set_mon.etr.etr1.pole))
	{
		////オプションに選択オプションを設定
		opt = SET_DSP_MENU_UPDOWN_OPT;
		
		//// NPメニュー表示
		////【LCD表示方向：横方向】
		if (lcd_set.lcd1.directin == SET_LCD_CORSS)
		{
			/////設定メニュー表示(LIB.LCD.5)を実行する
			lcd_disp_set_menu( 3, 5, &prt3_tbl[0], SET_PRT3_ON_OFS, SETONOFF(set_mod_work[SET_WORK_OFS_2]), lcd_set.lcd1.directin,LCD_MENU_OPT_NEXT_PAGEGRF);
		}
		////【その他】
		else
		{
			/////設定メニュー表示(LIB.LCD.5)を実行する
			lcd_disp_set_menu( 7, 8, &prt3_tbl[0], SET_PRT3_ON_OFS, SETONOFF(set_mod_work[SET_WORK_OFS_2]), lcd_set.lcd1.directin,LCD_MENU_OPT_NEXT_PAGEGRF);
		}
	}
	/// I6tメニュー表示
	///【LCD表示方向：横方向】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 3, 0, &prt3_tbl[0], SET_PRT3_ON_OFS, SETONOFF(set_mod_work[SET_WORK_OFS_1]), lcd_set.lcd1.directin,opt);
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 4, &prt3_tbl[0], SET_PRT3_ON_OFS, SETONOFF(set_mod_work[SET_WORK_OFS_1]), lcd_set.lcd1.directin,opt);
	}
//@[@B01] 2015-02-24 壬生(変更) end
//@[-11] 2014-10-31 変更(壬生) end

//@[-11] 2014-10-31 削除(壬生) start
//@	// In表示
//@	num_setd.page		= pTlNumTbl[0].crdnt[pos].page;
//@	num_setd.colblk		= pTlNumTbl[0].crdnt[pos].colblk;
//@	num_setd.val		= noWork;
//@	num_setd.db			= pTlNumTbl[0].db;
//@	num_setd.len		= pTlNumTbl[0].len;
//@	num_setd.chrtype	= pTlNumTbl[0].chrtype;
//@	num_setd.pos		= (uchar)lcd_set.lcd1.directin;
//@	num_setd.image		= DIS_NORMAL;
//@	num_setd.atr		= pTlNumTbl[0].atr;
//@	num_set( &num_setd );
//@	// TL表示
//@	num_setd.page		= pTlNumTbl[1].crdnt[pos].page;
//@	num_setd.colblk		= pTlNumTbl[1].crdnt[pos].colblk;
//@	num_setd.val		= (long)set_mod_work[SET_WORK_OFS_0];
//@	num_setd.db			= pTlNumTbl[1].db;
//@	num_setd.len		= pTlNumTbl[1].len;
//@	num_setd.chrtype	= pTlNumTbl[1].chrtype;
//@	num_setd.pos		= (uchar)lcd_set.lcd1.directin;
//@	num_setd.image		= DIS_NORMAL;
//@	num_setd.atr		= pTlNumTbl[1].atr;
//@	num_set( &num_setd );
//@[-11] 2014-10-31 削除(壬生) end

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	/// キー操作(2者択一)(A.1)を実行する
	set_key_alternative(&set_mod_work[SET_WORK_OFS_1],
						&dispsts.lcdset[SET_DSP_LEVEL2],
						&dispsts.lcdset[SET_DSP_LEVEL3]);

	///【エンターが押された場合】
	if (SW_ENTER == sw_data)
	{
		//// 【NF以外または4P以外の場合】
		if ((NF != d_set_mon.etr.etr1.btype) || (POLE_4 != d_set_mon.etr.etr1.pole))
		{
			///// 変更許可画面へ移行
			dispsts.lcdset[SET_DSP_LEVEL3] = OFF;
			dispsts.lcdset[SET_DSP_LEVEL4] = ON;
		}
		//// 変更選択状態をNOに設定
		set_chg_sts = NO;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: NP ON/OFF変更表示											
  ﾓｼﾞｭｰﾙ番号	: 1.1.1.2.3													
  機能 			: NP過電流引きはずしの設定変更時の表示を行う。				
  呼出し		: void set_np_onoff_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_np_onoff_dsp(void)
{
	const STR_DSP_TBL*	pTlStrTbl;		///ローカルデータ： TL文字テーブルポインタ

	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x03,SET_P_C_PROTECT,SET_P_C_LTD,NULL);
	///TL文字テーブルにラベル単位テーブルを格納
	pTlStrTbl	= prt2_tbl2;
//@[@B01] 2015-02-20 壬生(削除) start
//@	/// 横表示
//@	///ポジションを横にセット
//@	pos = ON;
//@	///【横以外】
//@	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
//@	{
//@		//// 縦表示
//@		pos = OFF;
//@	}
//@[@B01] 2015-02-20 壬生(削除) end

//@[@B01] 2015-02-20 壬生(変更) start
//@	/// 項目,単位表示(I6tとNP表示)
//@	///Loop 1 start
//@	for(cnt = 0; cnt < SET_PRT2_NUM2; ++cnt)
//@	{
//@		////文字列セット(Z.100)を実行する
//@		str_set(pTlStrTbl[cnt].crdnt[pos].page, pTlStrTbl[cnt].crdnt[pos].colblk,
//@				pTlStrTbl[cnt].str, pTlStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
//@	}
//@	///Loop 1 end
	
	///LTDラベル表示(1.1.1.5.3)を実行する
	set_ltd_str(pTlStrTbl,(SET_MONI_NP | SET_MOD_PRT));
//@[@B01] 2015-02-20 壬生(変更) end
	
//@[-11] 2014-10-31 追加 (壬生) start
//@	// メニュー表示
//@	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
//@	{
//@		// LCD表示方向：横方向
//@		lcd_disp_set_menu( 3, 0, &prt3_tbl[0], SET_PRT3_ON_OFS, set_mod_work[SET_WORK_OFS_2], lcd_set.lcd1.directin);
//@	}
//@	else
//@	{
//@		// LCD表示方向：縦方向
//@		lcd_disp_set_menu( 4, 7, &prt3_tbl[0], SET_PRT3_ON_OFS, set_mod_work[SET_WORK_OFS_2], lcd_set.lcd1.directin);
//@	}

	/// NPメニュー表示
	///【横方向】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 3, 5, &prt3_tbl[0], SET_PRT3_ON_OFS, SETONOFF(set_mod_work[SET_WORK_OFS_2]), lcd_set.lcd1.directin,SET_DSP_MENU_ALL_OPT);
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 8, &prt3_tbl[0], SET_PRT3_ON_OFS, SETONOFF(set_mod_work[SET_WORK_OFS_2]), lcd_set.lcd1.directin,SET_DSP_MENU_ALL_OPT);
	}		
	/// I6tメニュー表示
	///【LCD表示方向：横方向】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 3, 0, &prt3_tbl[0], SET_PRT3_ON_OFS, SETONOFF(set_mod_work[SET_WORK_OFS_1]), lcd_set.lcd1.directin,SET_DSP_MENU_NO_OPT);
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 4, &prt3_tbl[0], SET_PRT3_ON_OFS, SETONOFF(set_mod_work[SET_WORK_OFS_1]), lcd_set.lcd1.directin,SET_DSP_MENU_NO_OPT);
	}
//@[-11] 2014-10-31 追加 (壬生) end

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	/// キー操作(2者択一)(A.1)を実行する
	set_key_alternative(&set_mod_work[SET_WORK_OFS_2],
						&dispsts.lcdset[SET_DSP_LEVEL3],
						&dispsts.lcdset[SET_DSP_LEVEL4]);

	///【エンターが押された場合】
	if (SW_ENTER == sw_data)
	{
		//// 変更選択状態をNOに設定
		set_chg_sts = NO;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: NP変更許可表示												
  ﾓｼﾞｭｰﾙ番号	: 1.1.1.2.4													
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_np_permit_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_np_permit_dsp(void)
{
	SET_USHORT_BIT 		trip_sel;		///ローカルデータ： 過電流引きはずし設定情報(設定値モニタ)
	SET_USHORT_BIT 		*req_trip_sel;	///ローカルデータ： 過電流引きはずし設定情報(設定要求)

	/// 過電流引きはずし設定情報をそれぞれ取得
	trip_sel.data = d_set_mon.etr.etr4.trip_sel;
	req_trip_sel  = (SET_USHORT_BIT*)&d_set_req.etr.etr4.trip_sel;

	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x03,SET_P_C_PROTECT,SET_P_C_LTD,NULL);

	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);
	
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	///キー操作(変更許可)(A.2)を実行する
	set_key_permit(SET_DSP_LEVEL4);

	///【Enter かつ 変更選択状態がYESの場合】
	if ((SW_ENTER == sw_data) && (YES == set_chg_sts))
	{
		////【各種設定値が更新されている場合】
		if ((set_mod_work[SET_WORK_OFS_0] != (ulong)d_set_mon.etr.etr4.tl) ||
			(set_mod_work[SET_WORK_OFS_1] != (ulong)trip_sel.bit.b4)	   ||
			(set_mod_work[SET_WORK_OFS_2] != (ulong)trip_sel.bit.b3))
		{
			/////過電流引きはずし設定要求に設定値モニタデータを格納
			req_trip_sel->data = trip_sel.data;
			
			/////LTD動作時間設定値に設定変更用ワーク[0]を格納
			d_set_req.etr.etr4.tl = (ushort)set_mod_work[SET_WORK_OFS_0];
			/////ETR変更要求データ[ﾃﾞｰﾀ4]にLTD動作時間をセット
			d_set_req.etr.set_chg[SET_ETR_REQ_ETR4] |= SET_ETR4_TL;

			/////過電流引きはずし設定情報(設定要求)の4ビット目に設定変更用ワーク[1]を格納
			req_trip_sel->bit.b4 = set_mod_work[SET_WORK_OFS_1];
			/////ETR変更要求データ[ﾃﾞｰﾀ4]に過電流引きはずし設定情報をセット
			d_set_req.etr.set_chg[SET_ETR_REQ_ETR4] |= SET_ETR4_TRIP_SEL;
			
			/////過電流引きはずし設定情報(設定要求)の3ビット目に設定変更用ワーク[2]を格納
			req_trip_sel->bit.b3 = set_mod_work[SET_WORK_OFS_2];
			/////ETR変更要求データ[ﾃﾞｰﾀ4]に過電流引きはずし設定情報をセット
			d_set_req.etr.set_chg[SET_ETR_REQ_ETR4] |= SET_ETR4_TRIP_SEL;
			///// "Now Setting"画面表示時間設定
			///// 汎用タイマライト<LIB.4>を実行する
			LIB_com_tim_write_1ms(D_TIM_1MS_NOW_SETTING,COM_NOW_SETTING_DSP);
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Is設定値変更表示											
  ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.1													
  機能 			: STDピックアップ電流の設定変更時の表示を行う。				
  呼出し		: void set_is_mod_dsp(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_is_mod_dsp(void)
{
	const STR_DSP_TBL*	pIsStrTbl;		///ローカルデータ： Is文字テーブルポインタ
	const NUM_DSP_TBL*	pIsNumTbl;		///ローカルデータ： Is数値テーブルポインタ
	const NUM_DSP_TBL*	pTsNumTbl;		///ローカルデータ： Ts数値テーブルポインタ
	int					pos;			///ローカルデータ： ポジション(0:縦 1:横)
	
	/// 横表示
	///ポジションを横にセット
	pos = ON;
	///Is文字テーブルに ラベル単位テーブルをセット
	pIsStrTbl	= prt4_prt6_com_tbl;
	///Is数値テーブルに小数点2桁テーブルをセット
	pIsNumTbl	= &prt_num_is_tbl;
	///Ts数値テーブルに TSテーブルをセット
//@[@B01] 2015-02-20 壬生(変更) start
//@	pTsNumTbl	= &prt_num_ts_tbl;
	pTsNumTbl	= prt_num_ts_tbl;
//@[@B01] 2015-02-20 壬生(変更) end

	///【横以外】
	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
	{
		//// 縦表示
		pos = OFF;
	}
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x03,SET_P_C_PROTECT,SET_P_C_STDINST,NULL);

//@[@B01] 2015-02-20 壬生(変更) start
//@	///【横】
//@	if(pos == ON)
//@	{
//@		//// ラベル,単位表示
//@		////Loop 1 start
//@		for(cnt = 0; cnt < (SET_PRT4_PRT6_COM_NUM - SET_PRT4_PRT6_IS_SIDE); cnt++)
//@		{
//@			/////【"Ir"表示の場合】
//@			if (lcd_set.lcd2.InIr_chg == SET_LCD_IR_DSP)
//@			{
//@				/////【カウンタが0の場合】
//@				if(cnt == 0)
//@				{
//@					///////カウンタ+1(Ir表示)
//@					cnt = 1;
//@				}
//@			}
//@
//@			/////ラベル,単位表示
//@			/////文字列セット(Z.100)を実行する
//@			str_set(pIsStrTbl[cnt].crdnt[pos].page, pIsStrTbl[cnt].crdnt[pos].colblk,
//@					pIsStrTbl[cnt].str, pIsStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
//@
//@			/////【"In"表示の場合】
//@			if (lcd_set.lcd2.InIr_chg != SET_LCD_IR_DSP)
//@			{
//@				/////【カウンタが0の場合】
//@				if(cnt == 0)
//@				{
//@					///////カウンタ+1(Ir非表示)
//@					cnt = 1;
//@				}
//@			}
//@		}
//@		////Loop 1 end
//@	}
//@	///【縦】
//@	else
//@	{
//@		//// ラベル,単位表示
//@		////Loop 2 start
//@		for(cnt = 0; cnt < (SET_PRT4_PRT6_COM_NUM - SET_PRT4_PRT6_IS_VRT); cnt++)
//@		{
//@			/////【カウンタが7の場合】
//@			if(cnt == SET_PRT4_PRT6_ARROW)
//@			{
//@				//////カウンタ+4(＜表示に移動)
//@				cnt += 4;
//@			}
//@			/////【"Ir"表示の場合】
//@			if (lcd_set.lcd2.InIr_chg == SET_LCD_IR_DSP)
//@			{
//@				/////【カウンタが0の場合】
//@				if(cnt == 0)
//@				{
//@					///////カウンタ = 1(Ir表示)
//@					cnt = 1;
//@				}
//@			}
//@
//@			/////ラベル,単位表示
//@			/////文字列セット(Z.100)を実行する
//@			str_set(pIsStrTbl[cnt].crdnt[pos].page, pIsStrTbl[cnt].crdnt[pos].colblk,
//@					pIsStrTbl[cnt].str, pIsStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
//@
//@			/////【"In"表示の場合】
//@			if (lcd_set.lcd2.InIr_chg != SET_LCD_IR_DSP)
//@			{
//@				//////【カウンタが0の場合】
//@				if(cnt == 0)
//@				{
//@					///////カウンタ = 1(Ir非表示)
//@					cnt = 1;
//@				}
//@			}
//@		}
//@		////Loop 2 end
//@	}

	///STDラベル表示(1.1.1.5.3)を実行する
	set_std_str(pIsStrTbl,(SET_MONI_IS | SET_MOD_PRT));
//@[@B01] 2015-02-20 壬生(変更) end

	/// Is反転表示
	///表示数値セット()を実行する。
	set_val(pIsNumTbl,0,pos,(long)set_mod_work[SET_WORK_OFS_0],DIS_REVERSE);
	
	/// Ts反転表示
	///表示数値セット()を実行する。
	set_val(pTsNumTbl,0,pos,(long)set_mod_work[SET_WORK_OFS_1],DIS_NORMAL);

	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 3, 10, &prt3_tbl[0], SET_PRT3_ON_OFS, SETONOFF(set_mod_work[SET_WORK_OFS_2]), lcd_set.lcd1.directin,SET_DSP_MENU_NO_OPT);
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 12, &prt3_tbl[0], SET_PRT3_ON_OFS, SETONOFF(set_mod_work[SET_WORK_OFS_2]), lcd_set.lcd1.directin,SET_DSP_MENU_NO_OPT);
	}

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// Up
		case (ushort)SW_UP:
			/////【設定変更用ワーク[0]が最小未満】
			if (SET_IS_MIN > set_mod_work[SET_WORK_OFS_0])
			{
				////// 操作前に最小値未満は最小値とする
				set_mod_work[SET_WORK_OFS_0] = SET_IS_MIN;
			}
			/////【その他】
			else
			{
				////// 操作前に最小値以上はUp操作を行う
				//////【設定変更用ワーク[0]が40未満】
				if (SET_IS_BORDER > set_mod_work[SET_WORK_OFS_0])
				{
					//////// Isが4.0xIrまでは+5
					set_mod_work[SET_WORK_OFS_0] += SET_IS_STEP1_NUM;
				}
				//////【その他】
				else 
				{
					///////【設定変更用ワーク[0]が100未満】
					if (SET_IS_MAX > set_mod_work[SET_WORK_OFS_0])
					{
						/////////Isが4.0xIr以上は+10
						set_mod_work[SET_WORK_OFS_0] += SET_IS_STEP2_NUM;
					}
//@[B021] 2015-02-23 壬生(追加) start
					///////【設定変更用ワーク[0]が100】
					else if (SET_IS_MAX == set_mod_work[SET_WORK_OFS_0])
					{
						//////// 最大値超過は最小値に補正
						set_mod_work[SET_WORK_OFS_0] = SET_IS_MIN;
					}
//@[B021] 2015-02-23 壬生(追加) end
					///////【設定変更用ワーク[0]が100超過】
					if (SET_IS_MAX < set_mod_work[SET_WORK_OFS_0])
					{
						//////// 最大値超過は最大値に補正
						set_mod_work[SET_WORK_OFS_0] = SET_IS_MAX;
					}
				}
			}
			break;
		//// Down
		case (ushort)SW_DOWN:
			///////【設定変更用ワーク[0]が20未満】
			if (SET_IS_MIN > set_mod_work[SET_WORK_OFS_0])
			{
				////// 操作前に最小値未満は最大値とする
				set_mod_work[SET_WORK_OFS_0] = SET_IS_MAX;
			}
			/////【その他】
			else
			{
				////// 操作前に最小値以上はDown操作を行う
				////// 【Isが4.0xIrまでは】
				if (SET_IS_BORDER < set_mod_work[SET_WORK_OFS_0])
				{
					///////設定変更用ワーク[0] -10
					set_mod_work[SET_WORK_OFS_0] -= SET_IS_STEP2_NUM;
				}
				//////【その他】
				else
				{
					///////【Isが4.0xIr以下】
					if (SET_IS_MIN < set_mod_work[SET_WORK_OFS_0])
					{
						///////設定変更用ワーク[0] -5
						set_mod_work[SET_WORK_OFS_0] -= SET_IS_STEP1_NUM;
					}
//@[B021] 2015-02-23 壬生(追加) start
					///////【最小値】
					else if (SET_IS_MIN == set_mod_work[SET_WORK_OFS_0])
					{
						////////最大値に補正
						set_mod_work[SET_WORK_OFS_0] = SET_IS_MAX;
					}
//@[B021] 2015-02-23 壬生(追加) end
					///////【最小値未満】
					if (SET_IS_MIN > set_mod_work[SET_WORK_OFS_0])
					{
						////////最小値に補正
						set_mod_work[SET_WORK_OFS_0] = SET_IS_MIN;
					}
				}
			}
			break;
		//// メニューボタン
		case (ushort)SW_MENU:
			///// 親画面に戻る
			dispsts.lcdset[SET_DSP_LEVEL1] = OFF;
			break;
		//// Enter
		case (ushort)SW_ENTER:
			///// 子画面に移行
			dispsts.lcdset[SET_DSP_LEVEL2] = ON;
			///// 変更選択状態をNOに設定
			set_chg_sts = NO;
			break;
		////その他
		default :
			///// 未処理
			break;
	}
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Ts設定値変更表示											
  ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.2													
  機能 			: STD動作時間の設定変更時の表示を行う。						
  呼出し		: void set_ts_mod_dsp(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_ts_mod_dsp(void)
{
	const STR_DSP_TBL*	pIsStrTbl;		///ローカルデータ： Is文字テーブルポインタ
	const NUM_DSP_TBL*	pIsNumTbl;		///ローカルデータ： Is数値テーブルポインタ
	const NUM_DSP_TBL*	pTsNumTbl;		///ローカルデータ： Ts数値テーブルポインタ
	int					pos;			///ローカルデータ： ポジション(0:縦 1:横)

	///ポジションを横にセット
	pos = ON;
	
	///Is文字テーブルポインタにラベル単位テーブルをセット
	pIsStrTbl	= prt4_prt6_com_tbl;
	///Is数値テーブルポインタに 小数点2桁数値テーブルをセット
	pIsNumTbl	= &prt_num_is_tbl;
	///Ts数値テーブルポインタに Tsテーブルをセット
//@[@B01] 2015-02-20 壬生(変更) start
//@	pTsNumTbl	= &prt_num_ts_tbl;
	pTsNumTbl	= prt_num_ts_tbl;
//@[@B01] 2015-02-20 壬生(変更) end
	
	///【表示方向が横以外】
	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
	{
		//// 縦表示
		pos = OFF;
	}

	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x03,SET_P_C_PROTECT,SET_P_C_STDINST,NULL);

//@[@B01] 2015-02-20 壬生(変更) start
//@	///【横】
//@	if(pos == ON)
//@	{
//@		//// ラベル,単位表示
//@		////Loop 1 start
//@		for(cnt = 0; cnt < (SET_PRT4_PRT6_COM_NUM - SET_PRT4_PRT6_TS_SIDE); cnt++)
//@		{
//@			/////【カウンタが7の場合】
//@			if(cnt == SET_PRT4_PRT6_ARROW)
//@			{
//@				//////カウンタ+2(Λ表示に移動)
//@				cnt += 2;
//@			}
//@			/////【"Ir"表示の場合】
//@			if (lcd_set.lcd2.InIr_chg == SET_LCD_IR_DSP)
//@			{
//@				/////【カウンタが0の場合】
//@				if(cnt == 0)
//@				{
//@					///////カウンタ = 1(Ir表示)
//@					cnt = 1;
//@				}
//@			}
//@
//@			/////ラベル,単位表示
//@			/////文字列セット(Z.100)を実行する
//@			str_set(pIsStrTbl[cnt].crdnt[pos].page, pIsStrTbl[cnt].crdnt[pos].colblk,
//@					pIsStrTbl[cnt].str, pIsStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
//@
//@			/////【"In"表示の場合】
//@			if (lcd_set.lcd2.InIr_chg != SET_LCD_IR_DSP)
//@			{
//@				/////【カウンタが0の場合】
//@				if(cnt == 0)
//@				{
//@					///////カウンタ = 1(Ir非表示)
//@					cnt = 1;
//@				}
//@			}
//@		}
//@		////Loop 1 end
//@	}
//@	///【縦】
//@	else
//@	{
//@		//// ラベル,単位表示
//@		////Loop 2 start
//@		for(cnt = 0; cnt < SET_PRT4_PRT6_COM_NUM; cnt++)
//@		{
//@			/////【カウンタが7の場合】
//@			if(cnt == SET_PRT4_PRT6_ARROW)
//@			{
//@				//////カウンタ+6(＜表示に移動)
//@				cnt += 6;
//@			}
//@			/////【"Ir"表示の場合】
//@			if (lcd_set.lcd2.InIr_chg == SET_LCD_IR_DSP)
//@			{
//@				//////【カウンタが0の場合】
//@				if(cnt == 0)
//@				{
//@					///////カウンタ = 1(Ir表示)
//@					cnt = 1;
//@				}
//@			}
//@
//@			/////ラベル,単位表示
//@			/////文字列セット(Z.100)を実行する
//@			str_set(pIsStrTbl[cnt].crdnt[pos].page, pIsStrTbl[cnt].crdnt[pos].colblk,
//@					pIsStrTbl[cnt].str, pIsStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
//@
//@			/////【"In"表示の場合】
//@			if (lcd_set.lcd2.InIr_chg != SET_LCD_IR_DSP)
//@			{
//@				//////【カウンタが0の場合】
//@				if(cnt == 0)
//@				{
//@					///////カウンタ = 1(Ir非表示)
//@					cnt = 1;
//@				}
//@			}
//@		}
//@		////Loop 2 end
//@	}
	
	///STDラベル表示(1.1.1.5.3)を実行する
	set_std_str(pIsStrTbl,(SET_MONI_TS | SET_MOD_PRT));
//@[@B01] 2015-02-20 壬生(変更) end
	
	/// Is反転表示
	///表示数値セット()を実行する。
	set_val(pIsNumTbl,0,pos,(long)set_mod_work[SET_WORK_OFS_0],DIS_NORMAL);
	
	/// Ts反転表示
	///表示数値セット()を実行する。
	set_val(pTsNumTbl,0,pos,(long)set_mod_work[SET_WORK_OFS_1],DIS_REVERSE);

	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 3, 10, &prt3_tbl[0], SET_PRT3_ON_OFS, SETONOFF(set_mod_work[SET_WORK_OFS_2]), lcd_set.lcd1.directin,SET_DSP_MENU_NO_OPT);
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 12, &prt3_tbl[0], SET_PRT3_ON_OFS, SETONOFF(set_mod_work[SET_WORK_OFS_2]), lcd_set.lcd1.directin,SET_DSP_MENU_NO_OPT);
	}

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	/// キー操作(データステップ1)(A.5)を実行する
	set_key_1step(&dispsts.lcdset[SET_DSP_LEVEL2],
				  &dispsts.lcdset[SET_DSP_LEVEL3],
				  &set_mod_work[SET_WORK_OFS_1],
//@[B021] 2015-02-19 壬生(変更) start
//@				  SET_TS_MIN, SET_TS_MAX, SET_TS_MIN, SET_TS_MAX);
				  SET_TS_MIN, SET_TS_MAX, SET_TS_MAX, SET_TS_MIN);
//@[B021] 2015-02-19 壬生(変更) end
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Ts ON/OFF変更表示											
  ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.3													
  機能 			: Ts過電流引きはずしの設定変更時の表示を行う。				
  呼出し		: void set_ts_onoff_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_ts_onoff_dsp(void)
{
	const STR_DSP_TBL*	pIsStrTbl;		///ローカルデータ： Is文字テーブルポインタ
	const NUM_DSP_TBL*	pIsNumTbl;		///ローカルデータ： Is数値テーブルポインタ
	const NUM_DSP_TBL*	pTsNumTbl;		///ローカルデータ： Ts数値テーブルポインタ
	int					pos;			///ローカルデータ： ポジション(0:縦 1:横)

	///ポジションを横にセット
	pos = ON;
	///Is文字テーブルにラベル単位テーブルをセット
	pIsStrTbl	= prt4_prt6_com_tbl;
	///Is数値テーブルに小数点2桁数値テーブルをセット
	pIsNumTbl	= &prt_num_is_tbl;
	///Ts数値テーブルにTsテーブルをセット
//@[@B01] 2015-02-23 壬生(変更) start
//@	pTsNumTbl	= &prt_num_ts_tbl;
	pTsNumTbl	= prt_num_ts_tbl;
//@[@B01] 2015-02-23 壬生(変更) end

	///【表示方向が横以外】
	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
	{
		//// 縦表示
		pos = OFF;
	}
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x03,SET_P_C_PROTECT,SET_P_C_STDINST,NULL);

//@[@B01] 2015-02-20 壬生(変更) start
//@	//// ラベル,単位表示
//@	////Loop 1 start
//@	for(cnt = 0; cnt < (SET_PRT4_PRT6_COM_NUM-8); cnt++)
//@	{
//@		/////【"Ir"表示の場合】
//@		if (lcd_set.lcd2.InIr_chg == SET_LCD_IR_DSP)
//@		{
//@			if(cnt == 0)
//@			{
//@				cnt = 1;
//@			}
//@		}
//@
//@		///////ラベル,単位表示
//@		///////文字列セット(Z.100)を実行する
//@		str_set(pIsStrTbl[cnt].crdnt[pos].page, pIsStrTbl[cnt].crdnt[pos].colblk,
//@				pIsStrTbl[cnt].str, pIsStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
//@
//@		/////【"In"表示の場合】
//@		if (lcd_set.lcd2.InIr_chg != SET_LCD_IR_DSP)
//@		{
//@			if(cnt == 0)
//@			{
//@				cnt = 1;
//@			}
//@		}
//@	}
//@	////Loop 1 end
	
	///STDラベル表示(1.1.1.5.3)を実行する
	set_std_str(pIsStrTbl,(SET_MONI_I2T | SET_MOD_PRT));
//@[@B01] 2015-02-20 壬生(変更) end
	
	/// Is反転表示
	///表示数値セット()を実行する。
	set_val(pIsNumTbl,0,pos,(long)set_mod_work[SET_WORK_OFS_0],DIS_NORMAL);
	
	/// Ts反転表示
	///表示数値セット()を実行する。
	set_val(pTsNumTbl,0,pos,(long)set_mod_work[SET_WORK_OFS_1],DIS_NORMAL);

	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 3, 10, &prt3_tbl[0], SET_PRT3_ON_OFS, SETONOFF(set_mod_work[SET_WORK_OFS_2]), lcd_set.lcd1.directin,SET_DSP_MENU_ALL_OPT);
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 12, &prt3_tbl[0], SET_PRT3_ON_OFS, SETONOFF(set_mod_work[SET_WORK_OFS_2]), lcd_set.lcd1.directin,SET_DSP_MENU_ALL_OPT);
	}

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	/// キー操作(2者択一)(A.1)を実行する
	set_key_alternative(&set_mod_work[SET_WORK_OFS_2],
						&dispsts.lcdset[SET_DSP_LEVEL3],
						&dispsts.lcdset[SET_DSP_LEVEL4]);
	///【エンターが押された場合】
	if (SW_ENTER == sw_data)
	{
		//// 変更選択状態をNOに設定
		set_chg_sts = NO;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Ii設定値モニタ表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.4													
  機能 			: 瞬時引きはずし電流の設定値の表示を行う。					
  呼出し		: void set_ii_moni_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			:															
 ****************************************************************************/
void	set_ii_moni_dsp(void)
{
	const STR_DSP_TBL*	pIiStrTbl;		///ローカルデータ： NP文字テーブルポインタ
	const NUM_DSP_TBL*	pIiNumTbl;		///ローカルデータ： NP数値テーブルポインタ
	ulong				noWork;			///ローカルデータ： 数値表示用ワーク
	int					pos;			///ローカルデータ： ポジション(0:縦 1:横)
//@[@B01] 2015-02-20 壬生(削除) start
//@	ushort				mod;			///ローカルデータ： 除算余り
//@[@B01] 2015-02-20 壬生(削除) end
	uchar				decimal;		///ローカルデータ： 小数点表示情報（ダミー）
	
	///ポジションを横にセット
	pos = ON;
	///NP文字テーブルにラベル単位テーブルをセット
	pIiStrTbl	= prt6_com_tbl;
	/// NP数値テーブルポインタに小数点無し数値テーブルをセット
	pIiNumTbl	= &prt_num_five_len_tbl;
	
	///【表示方向が横以外】
	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
	{
		//// 縦表示
		pos = OFF;
	}

	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x03,SET_P_C_PROTECT,SET_P_C_STDINST,NULL);

//@[@B01] 2015-02-20 壬生(変更) start
//@	/// 小数点あり
//@	decimal = ON;
//@
//@	///【INST基準値が100】
//@	if( d_set_mon.etr.etr2.inst_ir == 100 )
//@	{
//@		////数値表示用ワークに(CT定格電流 × 瞬時引きはずし電流Ii × INST基準値)を格納
//@		noWork = set_ict_a_tbl[d_set_mon.etr.etr1.ict]
//@					* (ulong)d_set_mon.etr.etr2.ii * (ulong)d_set_mon.etr.etr2.inst_ir;
//@		//// 3桁目四捨五入
//@		noWork = (noWork  + SET_ROUND_OFF_3POINT) / SET_ROUND_DWN_3POINT;
//@	}
//@	///【その他】
//@	else
//@	{
//@		////設定電流値Ir_A（数値）：CT定格電流(ICT) × 設定電流(Ir) の1/100(小数点以下四捨五入)を表示（1A単位）
//@		////数値表示用ワークに (CT定格電流変換テーブル × 設定電流(Ir))を格納
//@		noWork = set_ict_a_tbl[d_set_mon.etr.etr1.ict] * (ulong)d_set_mon.etr.etr2.ir;
//@
//@		//// 【CT定格電流＝32Aの場合】
//@		if(d_set_mon.etr.etr1.ict == CT_RATIO_32A)
//@		{
//@			///// ① ICT×IR÷10を算出(0.1A単位)(A)
//@			noWork = noWork / SET_ROUND_DWN_1POINT;
//@
//@			///// ② ICT×IR÷10の余り(1A未満の端数)算出
//@			mod = noWork % 10;
//@			
//@			///// ③ Aの内、1A未満の端数を除去
//@			noWork = noWork - mod;
//@				
//@			///// ④ 端数より、二捨三入、七捨八入用の加算処理を行う。
//@			/////【除算余りが0～2】
//@			if (mod < 3)
//@			{
//@				////// 無処理			// 加算値 0
//@			}
//@			/////【除算余りが3～7】
//@			else if (mod < 8)
//@			{
//@				////// 加算値 5	
//@				noWork = noWork + 5;
//@			}
//@			/////【その他】
//@			else
//@			{
//@				////// 加算値 10
//@				noWork = noWork + 10;
//@			}
//@			///// 【小数以下が0】
//@			if((noWork % SET_ROUND_DWN_1POINT) == 0)
//@			{
//@				////1A単位表示
//@				////数値表示用ワークを1/10する
//@				noWork = noWork / SET_ROUND_DWN_1POINT;
//@				////小数点情報を無しにする
//@				decimal = OFF;
//@			}
//@		}
//@		////【CT定格電流＝250Aの場合】
//@		else if((d_set_mon.etr.etr1.ict == CT_RATIO_NONE) || (d_set_mon.etr.etr1.ict == CT_RATIO_250A))
//@		{
//@			///// 設定電流値Ir_A（数値）：CT定格電流(ICT) × 設定電流(Ir) の1/10(小数点以下２位四捨五入)を表示（0.1A単位）
//@			/////数値表示用ワークに 5を加算したものを1/10する
//@			noWork = (noWork + SET_ROUND_OFF_1POINT) / SET_ROUND_DWN_1POINT;
//@			/////数値表示用ワークを1/10にしたあまりを除算余りに格納
//@			mod = noWork % SET_ROUND_DWN_1POINT;
//@			/////【除算余りが0】
//@			if (mod == 0)
//@			{
//@				//////数値表示用ワークを1/10する
//@				noWork = noWork / SET_ROUND_DWN_1POINT;
//@				////小数点情報を無しにする
//@				decimal = OFF;
//@			}
//@		}
//@		////【その他】
//@		else
//@		{
//@			///// 2桁目四捨五入
//@			noWork = (noWork  + SET_ROUND_OFF_2POINT) / SET_ROUND_DWN_2POINT;
//@			///// 小数点なし
//@			decimal = OFF;
//@		}
//@			
//@		///【小数点がある場合】
//@		if(decimal != OFF)
//@		{
//@			//// 設定電流値 Ir_A 又は Ir_A' が小数点有りなら演算結果を100で割る（小数点以下四捨五入、1A単位）
//@			noWork = ((noWork * (ulong)d_set_mon.etr.etr2.ii) + SET_ROUND_OFF_2POINT) / SET_ROUND_DWN_2POINT;
//@		}
//@		////【その他】
//@		else
//@		{
//@			/// 設定電流値 Ir_A 又は Ir_A' が小数点無しなら演算結果を10で割る（小数点以下四捨五入、1A単位）
//@			noWork = ((noWork * (ulong)d_set_mon.etr.etr2.ii) + SET_ROUND_OFF_1POINT) / SET_ROUND_DWN_1POINT;
//@		}
//@	}

	///STD表示値計算(1.1.1.5.2)を実行する
	///数値表示用ワークにその戻り値を格納。
	noWork = cal_std(&decimal);
//@[@B01] 2015-02-20 壬生(変更) end

//@[@B01] 2015-02-20 壬生(変更) start
//@	/// ラベル,単位表示
//@	///Loop 1 start
//@	for(cnt = 0; cnt < SET_PRT6_COM_NUM; ++cnt)
//@	{
//@		////文字列セット(Z.100)を実行する
//@		str_set(pIiStrTbl[cnt].crdnt[pos].page, pIiStrTbl[cnt].crdnt[pos].colblk,
//@				pIiStrTbl[cnt].str, pIiStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
//@	}
//@	///Loop 1 end

	///STDラベル表示(1.1.1.5.3)を実行する
	set_std_str(pIiStrTbl,(SET_MONI_II | SET_MOD_PRT));
//@[@B01] 2015-02-20 壬生(変更) end
		
	/// Ii表示
	///表示数値セット()を実行する。
	set_val(pIiNumTbl,0,pos,(long)noWork,DIS_NORMAL);
	
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// メニューボタン
		case (ushort)SW_MENU:
			///// 親画面に戻る
			dispsts.lcdset[SET_DSP_LEVEL4] = OFF;
			break;
		//// Enter
		case (ushort)SW_ENTER:
			///// 子画面に移行
			dispsts.lcdset[SET_DSP_LEVEL5] = ON;
			break;
		////その他
		default :
			///// 未処理
			break;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Ts変更許可表示											
  ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.5													
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_ts_permit_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_ts_permit_dsp(void)
{
	SET_USHORT_BIT 		trip_sel;		///ローカルデータ： 過電流引きはずし設定情報(設定値モニタ)
	SET_USHORT_BIT 		*req_trip_sel;	///ローカルデータ： 過電流引きはずし設定情報(設定要求)

	/// 過電流引きはずし設定情報を取得
	trip_sel.data = d_set_mon.etr.etr4.trip_sel;
	req_trip_sel  = (SET_USHORT_BIT*)&d_set_req.etr.etr4.trip_sel;

	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x03,SET_P_C_PROTECT,SET_P_C_STDINST,NULL);
	
	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	///キー操作(変更許可)(A.2)を実行する
	set_key_permit(SET_DSP_LEVEL5);

	/// 【Enter かつ 変更選択状態がYESの場合】
	if ((SW_ENTER == sw_data) && (YES == set_chg_sts))
	{
		////【 各種設定値が更新されている場合】
		if ((set_mod_work[SET_WORK_OFS_0] != (ulong)d_set_mon.etr.etr4.is) ||
			(set_mod_work[SET_WORK_OFS_1] != (ulong)d_set_mon.etr.etr4.ts) ||
			(set_mod_work[SET_WORK_OFS_2] != (ulong)trip_sel.bit.b1))
		{
			/////過電流引きはずし設定情報(設定要求:データ)に過電流引きはずし設定情報(設定値モニタ:データ)を格納
			req_trip_sel->data = trip_sel.data;
			
			/////STDピックアップ電流を更新
			d_set_req.etr.etr4.is = (ushort)set_mod_work[SET_WORK_OFS_0];
			/////変更要求データ[変更要求データETR4] にSTDピックアップ電流 をセット
			d_set_req.etr.set_chg[SET_ETR_REQ_ETR4] |= SET_ETR4_IS;
			
			///// STD動作時間設定値を更新
			d_set_req.etr.etr4.ts = (ushort)set_mod_work[SET_WORK_OFS_1];
			/////変更要求データ[変更要求データETR4] にSTD動作時間 をセット
			d_set_req.etr.set_chg[SET_ETR_REQ_ETR4] |= SET_ETR4_TS;
			
			/////過電流引きはずし設定情報を更新
			req_trip_sel->bit.b1 = set_mod_work[SET_WORK_OFS_2];
			/////変更要求データ[変更要求データETR4] に過電流引きはずし設定情報 をセット
			d_set_req.etr.set_chg[SET_ETR_REQ_ETR4] |= SET_ETR4_TRIP_SEL;
		
			///// "Now Setting"画面表示時間設定
			///// 汎用タイマライト<LIB.4>を実行する
			LIB_com_tim_write_1ms(D_TIM_1MS_NOW_SETTING,COM_NOW_SETTING_DSP);
		}
	}
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ER設定値モニタ表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.1.4.1													
  機能 			: ERメニューの表示を行う。									
  呼出し		: void set_er_moni_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_er_moni_dsp(void)
{
	int					cnt;			///ローカルデータ： ループカウンタ
	const STR_DSP_TBL*	pComTbl;		///ローカルデータ： 共通部テーブルポインタ
	const NUM_DSP_TBL*	pInNumTbl;		///ローカルデータ： I⊿n数値テーブルポインタ
	const NUM_DSP_TBL*	pTeNumTbl;		///ローカルデータ： Te数値テーブルポインタ
	ulong				noWork;			///ローカルデータ： 数値表示用ワーク
	int					pos;			///ローカルデータ： ポジション(0:縦 1:横)

	///ポジションを横にセット
	pos = ON;
	///共通部テーブルにラベル単位テーブルをセット
	pComTbl		= prt7_prt8_com_tbl;
	///I⊿n数値テーブルに小数点無テーブルをセット
	pInNumTbl	= &prt_num_not_period_tbl;
	///Te数値テーブルポインタにTeテーブルをセット
	pTeNumTbl	= &prt8_num_tbl;
	
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x03,SET_P_C_PROTECT,SET_P_C_ER,NULL);
	
	///【表示方向が横以外】
	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
	{
		//// 縦表示
		pos = OFF;
	}

	///【 NFの場合】
	if (NF == d_set_mon.etr.etr1.btype)
	{
		//// ラベル・単位表示[--]
		////Loop 1 start
//@[@B01] 2015-02-24 壬生(変更) start
//@		for(cnt = 5; cnt < SET_PRT7_PRT8_COM_NUM; ++cnt)
//@		{
//@			/////文字列セット(Z.100)を実行する
//@			str_set(pComTbl[cnt].crdnt[pos].page, pComTbl[cnt].crdnt[pos].colblk,
//@					pComTbl[cnt].str, pComTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
//@		}
		for(cnt = (SET_PRT7_PRT8_COM_NUM - SET_PRT7_PRT8_COM_VER); cnt < SET_PRT7_PRT8_COM_NUM; ++cnt)
		{
			/////文字列セット(Z.100)を実行する
			str_set(pComTbl[cnt].crdnt[pos].page, pComTbl[cnt].crdnt[pos].colblk,
					pComTbl[cnt].str, pComTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
		}
//@[@B01] 2015-02-24 壬生(変更) end
		////Loop 1 end
	}
	///【その他】
	else
	{
		//// ラベル・単位表示
		////Loop 2 start
//@[@B01] 2015-02-24 壬生(変更) start
//@		for(cnt = 0; cnt < (SET_PRT7_PRT8_COM_NUM-2); ++cnt)
//@		{
//@			/////文字列セット(Z.100)を実行する
//@			str_set(pComTbl[cnt].crdnt[pos].page, pComTbl[cnt].crdnt[pos].colblk,
//@					pComTbl[cnt].str, pComTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
//@		}
		for(cnt = 0; cnt < (SET_PRT7_PRT8_COM_NUM - SET_PRT7_PRT8_COM_VER); ++cnt)
		{
			/////文字列セット(Z.100)を実行する
			str_set(pComTbl[cnt].crdnt[pos].page, pComTbl[cnt].crdnt[pos].colblk,
					pComTbl[cnt].str, pComTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
		}
//@[@B01] 2015-02-24 壬生(変更) end
		////Loop 2 end
		
		//// I⊿n表示
		////表示数値セット()を実行する。
		set_val(pInNumTbl,0,pos,(long)d_set_mon.etr.etr2.idn,DIS_NORMAL);
		
		//// 2桁目切捨て
		noWork = (ulong)d_set_mon.etr.etr2.te / SET_ROUND_DWN_1POINT;
		
		//// Te表示
		////表示数値セット()を実行する。
		set_val(pTeNumTbl,0,pos,(long)noWork,DIS_NORMAL);
	}

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// メニューボタン
		case (ushort)SW_MENU:
		//// Enter
		case (ushort)SW_ENTER:
			///// 親画面を表示
			dispsts.lcdset[SET_DSP_LEVEL1] = OFF;
			break;
		////その他
		default:
			///// 未処理
			break;
	}
}

//@[B020] 2015-02-24 壬生(追加) start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LTD設定値表示												
  ﾓｼﾞｭｰﾙ番号	: 1.1.1.2.5													
  機能 			: LTD動作時間の表示を行う。									
  呼出し		: void set_ltd_moni_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_ltd_moni_dsp(void)
{
	const NUM_DSP_TBL*	pIrNumTbl;		///ローカルデータ： Ir数値テーブルポインタ
	const STR_DSP_TBL*	pTlStrTbl;		///ローカルデータ： TL文字テーブルポインタ
	const NUM_DSP_TBL*	pTlNumTbl;		///ローカルデータ： TL数値テーブルポインタ
	long				noWork[2];		///ローカルデータ： 数値表示用ワーク(0:Ir/1:LTD設定電流)
	uchar				pos;			///ローカルデータ： ポジション(0:縦 1:横)
	uchar				decimal;		///ローカルデータ： 小数点表示情報（OFF(0)：小数点なし／ON(1)：小数点あり）

	///ポジションを横にセット
	pos = ON;
	///TL文字テーブルに ラベル・数値テーブルをセット
	pTlStrTbl	= prt2_tbl;
	/// Ir数値テーブルポインタに小数点無し数値テーブルをセット
	pIrNumTbl	= &prt_num_not_period_tbl;
	///TL数値テーブルに 数値テーブルをセット
	pTlNumTbl	= prt2_num_tbl;

	///【表示が横以外】
	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
	{
		//// 縦表示
		pos = OFF;
	}
	
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x03,SET_P_C_PROTECT,SET_P_C_LTD,NULL);

	/// 数値表示ワーク[1]にLTD設定電流値取得
	noWork[1] = (long)d_set_mon.etr.etr4.il;

	///LTD表示値計算(1.1.1.5.1)を実行する
	///設定数値ワークに戻り値を格納
	noWork[0] = cal_ltd(&decimal);
	
	///LTDラベル表示(1.1.1.5.3)を実行する
	set_ltd_str(pTlStrTbl,SET_MONI_IN);

//@ [D102] 2016-06-14 三並(追加) start
	//※実際に使用されるケースは無いが、過去機種に合わせて小数点を付与する処理を追加。
	//※本処理はアンペアフレームが400以上の場合であり、小数点表示はなしとなるが、
	//※アンペアフレーム以下のCT定格が設定された場合、小数点が表示されない。
	///【小数点情報があり】
	if(decimal == ON)
	{
//@ [J40] 2018-04-16 三並(変更) start
//@		//// 小数点ありテーブルを格納
//@		pIrNumTbl = &prt_num_period_2_tbl;
		//// 【CT定格電流＝250Aの場合】
		if ((d_set_mon.etr.etr1.ict == CT_RATIO_NONE) || (d_set_mon.etr.etr1.ict == CT_RATIO_250A))
		{
			///// 小数点ありテーブルを格納
			pIrNumTbl = &prt_num_period_2_tbl_CT250;
		}
		else
		{
			///// 小数点ありテーブルを格納
			pIrNumTbl = &prt_num_period_2_tbl;
		}
//@ [J40] 2018-04-16 三並(変更) end
	}
//@ [D102] 2016-06-14 三並(追加) end

	/// In表示
	///表示数値セット()を実行する。
	set_val(pIrNumTbl,0,pos,noWork[0],DIS_NORMAL);
	
	/// TL反転表示
	///表示数値セット()を実行する。
	set_val(pTlNumTbl,1,pos,(d_set_mon.etr.etr4.tl/10),DIS_NORMAL);

	/// ILt表示
	///表示数値セット()を実行する。
	set_val(pTlNumTbl,0,pos,noWork[1],DIS_NORMAL);

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// メニューボタン
		case (ushort)SW_MENU:
			///// 親画面に戻る
			dispsts.lcdset[SET_DSP_LEVEL1] = OFF;
			break;
		//// Enter
		case (ushort)SW_ENTER:
			///// 子画面に移行
			dispsts.lcdset[SET_DSP_LEVEL2] = ON;
			break;
		////その他
		default :
			///// 未処理
			break;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LTD ON/OFF表示											
  ﾓｼﾞｭｰﾙ番号	: 1.1.1.2.6													
  機能 			: I6t NP の表示を行う。										
  呼出し		: void set_ltd_onoff_moni_dsp(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_ltd_onoff_moni_dsp(void)
{

	const STR_DSP_TBL*	pTlStrTbl;		///ローカルデータ： TL文字テーブルポインタ
	SET_USHORT_BIT 		*trip_sel;		///ローカルデータ： 過電流引きはずし設定情報

	/// 過電流引きはずし設定情報(ローカルデータ)に過電流引きはずし設定情報を取得
	trip_sel  = (SET_USHORT_BIT*)&d_set_mon.etr.etr4.trip_sel;
	
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x03,SET_P_C_PROTECT,SET_P_C_LTD,NULL);

	///TL文字テーブルに ラベル・単位テーブルを格納
	pTlStrTbl	= prt2_tbl2;

	///LTDラベル表示(1.1.1.5.3)を実行する
	set_ltd_str(pTlStrTbl,SET_MONI_I6T);

	/// 【NF かつ 4Pの場合】
	if ((NF == d_set_mon.etr.etr1.btype) && (POLE_4 == d_set_mon.etr.etr1.pole))
	{
		//// NPメニュー表示
		////【LCD表示方向：横方向】
		if (lcd_set.lcd1.directin == SET_LCD_CORSS)
		{
			/////設定メニュー表示(LIB.LCD.5)を実行する
			lcd_disp_set_menu( 3, 5, &prt3_tbl[0], SET_PRT3_ON_OFS, SETONOFF(trip_sel->bit.b3), lcd_set.lcd1.directin,SET_DSP_MENU_NO_OPT);
		}
		////【その他】
		else
		{
			/////設定メニュー表示(LIB.LCD.5)を実行する
			lcd_disp_set_menu( 7, 8, &prt3_tbl[0], SET_PRT3_ON_OFS, SETONOFF(trip_sel->bit.b3), lcd_set.lcd1.directin,SET_DSP_MENU_NO_OPT);
		}
	}	
	/// I6tメニュー表示
	///【LCD表示方向：横方向】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 3, 0, &prt3_tbl[0], SET_PRT3_ON_OFS, SETONOFF(trip_sel->bit.b4), lcd_set.lcd1.directin,SET_DSP_MENU_NO_OPT);
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 4, &prt3_tbl[0], SET_PRT3_ON_OFS, SETONOFF(trip_sel->bit.b4), lcd_set.lcd1.directin,SET_DSP_MENU_NO_OPT);
	}

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	///【エンターが押された場合】
	if (SW_ENTER == sw_data)
	{
		//// メニュー画面へ移行
		dispsts.lcdset[SET_DSP_LEVEL1] = OFF;
		dispsts.lcdset[SET_DSP_LEVEL2] = OFF;
	}
	///【メニューが押された場合】
	else if(SW_MENU == sw_data)
	{
		//// LTD設定表示画面へ移行
		dispsts.lcdset[SET_DSP_LEVEL2] = OFF;
	}
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: STD/INST設定値表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.6													
  機能 			: STD/INSTの設定表示を行う。								
  呼出し		: void set_is_moni_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_std_moni_dsp(void)
{
	const STR_DSP_TBL*	pIsStrTbl;		///ローカルデータ： Is文字テーブルポインタ
	const NUM_DSP_TBL*	pIsNumTbl;		///ローカルデータ： Is数値テーブルポインタ
	const NUM_DSP_TBL*	pTsNumTbl;		///ローカルデータ： Ts数値テーブルポインタ
	uchar				pos;			///ローカルデータ： ポジション(0:縦 1:横)

	SET_USHORT_BIT 		*trip_sel;		///ローカルデータ： 過電流引きはずし設定情報

	/// 過電流引きはずし設定情報(ローカルデータ)に過電流引きはずし設定情報を取得
	trip_sel  = (SET_USHORT_BIT*)&d_set_mon.etr.etr4.trip_sel;
	
	/// 横表示
	///ポジションを横にセット
	pos = ON;
	///Is文字テーブルに ラベル単位テーブルをセット
	pIsStrTbl	= prt4_prt6_com_tbl;
	///Is数値テーブルに小数点2桁テーブルをセット
	pIsNumTbl	= &prt_num_is_tbl;
	///Ts数値テーブルに TSテーブルをセット
	pTsNumTbl	= prt_num_ts_tbl;

	///【表示が横以外】
	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
	{
		//// 縦表示
		pos = OFF;
	}
	
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x03,SET_P_C_PROTECT,SET_P_C_STDINST,NULL);
	
	///STDラベル表示(1.1.1.5.3)を実行する
	set_std_str(pIsStrTbl,SET_MONI_IS);

	/// Is表示
	///表示数値セット()を実行する。
	set_val(pIsNumTbl,0,pos,(long)(d_set_mon.etr.etr4.is),DIS_NORMAL);

	/// Ts表示
	///【STD動作時間が0の場合】
	if(d_set_mon.etr.etr4.ts == SET_TS_MON_MIN)
	{
		////表示数値セット()を実行する。
		set_val(pTsNumTbl,1,pos,(long)(SET_MONI_TS_0),DIS_NORMAL);
	}
	///【その他】
	else
	{
		////表示数値セット()を実行する。
		set_val(pTsNumTbl,0,pos,(long)(d_set_mon.etr.etr4.ts),DIS_NORMAL);
	}

	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 3, 10, &prt3_tbl[0], SET_PRT3_ON_OFS, SETONOFF(trip_sel->bit.b1), lcd_set.lcd1.directin,SET_DSP_MENU_NO_OPT);
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 12, &prt3_tbl[0], SET_PRT3_ON_OFS, SETONOFF(trip_sel->bit.b1), lcd_set.lcd1.directin,SET_DSP_MENU_NO_OPT);
	}

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// メニューボタン
		case (ushort)SW_MENU:
			///// 親画面に戻る
			dispsts.lcdset[SET_DSP_LEVEL1] = OFF;
			break;
		//// Enter
		case (ushort)SW_ENTER:
			///// 子画面に移行
			dispsts.lcdset[SET_DSP_LEVEL2] = ON;
			break;
		////その他
		default :
			///// 未処理
			break;
	}
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Ii設定値表示												
  ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.7													
  機能 			: 瞬時引きはずし電流の設定値の表示を行う。					
  呼出し		: void set_std_ii_moni_dsp(void)							
  引数			: なし														
  戻り値		: なし														
  備考			:															
 ****************************************************************************/
void	set_std_ii_moni_dsp(void)
{
	const STR_DSP_TBL*	pIiStrTbl;		///ローカルデータ： NP文字テーブルポインタ
	const NUM_DSP_TBL*	pIiNumTbl;		///ローカルデータ： NP数値テーブルポインタ
	ulong				noWork;			///ローカルデータ： 数値表示用ワーク
	uchar				pos;			///ローカルデータ： ポジション(0:縦 1:横)
	uchar				decimal = 0;	///ローカルデータ： 小数点表示情報（ダミー）
	
	///ポジションを横にセット
	pos = ON;
	///NP文字テーブルにラベル単位テーブルをセット
	pIiStrTbl	= prt6_com_tbl;
	/// NP数値テーブルポインタに小数点無し数値テーブルをセット
	pIiNumTbl	= &prt_num_five_len_tbl;
	///【表示が横以外】
	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
	{
		//// 縦表示
		pos = OFF;
	}
	
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x03,SET_P_C_PROTECT,SET_P_C_STDINST,NULL);

	///STD表示値計算(1.1.1.5.2)を実行する
	///数値表示用ワークにその戻り値を格納。
	noWork = cal_std(&decimal);

	///STDラベル表示(1.1.1.5.3)を実行する
	set_std_str(pIiStrTbl,SET_MONI_II);
	
	/// Ii表示
	///表示数値セット()を実行する。
	set_val(pIiNumTbl,0,pos,(long)noWork,DIS_NORMAL);
	
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// メニューボタン
		case (ushort)SW_MENU:
			///// 親画面に戻る
			dispsts.lcdset[SET_DSP_LEVEL2] = OFF;
			break;
		//// Enter
		case (ushort)SW_ENTER:
			///// 子画面に移行
			dispsts.lcdset[SET_DSP_LEVEL1] = OFF;
			dispsts.lcdset[SET_DSP_LEVEL2] = OFF;
			break;
		////その他
		default :
			///// 未処理
			break;
	}
}
//@[B020] 2015-02-24 壬生(追加) end
//@[@B01] 2015-02-24 壬生(追加) start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LTD表示値計算												
  ﾓｼﾞｭｰﾙ番号	: 1.1.1.5.1													
  機能 			: LTDで表示する設定値の計算を行う。							
  呼出し		: long cal_ltd(uchar decimal)								
  引数			: 小数点情報												
  戻り値		: TL計算結果												
  					noWork			TL表示数値								
  備考			: なし														
 ****************************************************************************/
long	cal_ltd(
uchar *decimal							//小数点情報
)
{
	long				noWork;			///ローカルデータ：数値表示ワーク(戻り値)
	ushort				mod;			///ローカルデータ： 割り算端数
	uchar				work;			///ローカルデータ： 一時格納ワーク
	
	/// 小数点なし
	*decimal = OFF;

	/// 数値表示ワークに (CT定格電流 × 設定電流Ir) を格納
	noWork = set_ict_a_tbl[d_set_mon.etr.etr1.ict] * (ulong)d_set_mon.etr.etr2.ir;

	///【CT定格電流＝32Aの場合】
	if (d_set_mon.etr.etr1.ict == CT_RATIO_32A)
	{
		//// ① ICT×IR÷10を算出(0.1A単位)(A)
		noWork = (noWork / SET_ROUND_DWN_1POINT);

		//// ② ICT×IR÷10の余り(1A未満の端数)算出
		mod = (noWork % 10);
		
		//// ③ Aの内、1A未満の端数を除去
		noWork = (noWork - mod);
		
		//// ④ 端数より、二捨三入、七捨八入用の加算処理を行う。
		////【余りが3未満】
		if (mod < 3)
		{
			///// 無処理			// 加算値 0
		}
		////【8未満】
		else if (mod < 8)
		{
			///// 加算値 5
			noWork = noWork + 5;
		}
		////【その他】
		else
		{
			///// 加算値 10
			noWork = noWork + 10;
		}
		////一時格納ワークに数値表示ワークの切り捨て除算を格納
		work = (noWork % SET_ROUND_DWN_1POINT);
		////【一時格納ワークが0】
		if (work == 0)
		{
			/////数値表示ワークを1/10にする
			noWork = (noWork / SET_ROUND_DWN_1POINT);
		}
		////【その他】
		else
		{
			///// 小数点あり
			*decimal = ON;
		}
	}
	/// 【CT定格電流＝250Aの場合】
	else if ((d_set_mon.etr.etr1.ict == CT_RATIO_NONE) || (d_set_mon.etr.etr1.ict == CT_RATIO_250A))
	{
		//// 1桁目四捨五入
		noWork = (noWork + SET_ROUND_OFF_1POINT) / SET_ROUND_DWN_1POINT;
		////数値表示ワークの割り算端数を格納
		mod = (noWork % SET_ROUND_DWN_1POINT);
		////【割り算端数が0】
		if (mod == 0)
		{
			/////数値表示ワークを1/10にする
			noWork = (noWork / SET_ROUND_DWN_1POINT);
		}
//@ [J40] 2018-04-16 三並(削除) start
//@		////小数点有で数値が4桁以上になる場合
//@		////【数値表示ワークの値が1000以上】
//@		else if(noWork >= 1000)
//@		{
//@			///// 加算値 5
//@			noWork = (noWork + 5);
//@			/////数値表示ワークを1/10にする
//@			noWork = (noWork / SET_ROUND_DWN_1POINT);
//@		}
//@ [J40] 2018-04-16 三並(削除) end
		////【その他】
		else
		{
			///// 小数点あり
			*decimal = ON;
		}
	}
//@[B029] 2015-02-24 壬生(追加) start
	///【CT定格電流＝400Aの場合】
	else if(d_set_mon.etr.etr1.ict == CT_RATIO_400A)
	{
		//// 数値表示ワークを1/50する
		noWork = (noWork / SET_ROUND_OFF_2POINT);
		////数値表示ワークの割り算端数を格納
		mod = (noWork % SET_ROUND_DWN_1POINT);
		////【余りが5未満】
		if (mod < 5)
		{
			/////端数切捨て
			noWork = (noWork - mod);
		}
		////【その他】
		else
		{
			///// 1桁目をくりあげ
			noWork = (noWork + (10 - mod));
		}
		////数値表示ワークを1/2する
		noWork = (noWork / 2);
	}
	///【CT定格電流>=630Aの場合】
	else if(d_set_mon.etr.etr1.ict >= CT_RATIO_630A)
	{
		//// 数値表示ワークを1/100する
		noWork = (noWork / SET_ROUND_DWN_2POINT);
		////数値表示ワークの割り算端数を格納
		mod = (noWork % SET_ROUND_DWN_1POINT);
//@[D047] 2016-08-29 三並(追加) start
		////【CT定格電流=630A且つIr=50の場合】
		if( (d_set_mon.etr.etr1.ict == CT_RATIO_630A) && (d_set_mon.etr.etr2.ir == 50 ) )
		{
			///// In=315Aとするため、四捨五入しない。
		}
		else
//@[D047] 2016-08-29 三並(追加) end
		////【余りが5未満】
		if (mod < 5)
		{
			/////端数切捨て
			noWork = (noWork - mod);
		}
		////【その他】
		else
		{
			///// 1桁目をくりあげ
			noWork = (noWork + (10 - mod));
		}
	}
//@[B029] 2015-02-24 壬生(追加) end
	///【その他】
	else
	{
		//// 2桁目四捨五入
		noWork = (noWork + SET_ROUND_OFF_2POINT) / SET_ROUND_DWN_2POINT;
	}
	///return(noWork)
	return(noWork);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: STD表示値計算												
  ﾓｼﾞｭｰﾙ番号	: 1.1.1.5.2													
  機能 			: STDで表示する設定値の計算を行う。							
  呼出し		: long cal_std(uchar *decimal)								
  引数			: 小数点情報												
  戻り値		: Ii計算結果												
  					noWork			Ii表示数値								
  備考			: cal_ltdと形を合わせるため小数点情報を引数としている。		
 ****************************************************************************/
long	cal_std(
uchar *decimal							//小数点情報
)
{
	long				noWork;			///ローカルデータ： 数値表示用ワーク(戻り値)
	ushort				mod;			///ローカルデータ： 除算余り
	
	/// 小数点あり
	*decimal = ON;

	///【INST基準値が100】
	if( d_set_mon.etr.etr2.inst_ir == 100 )
	{
		////数値表示用ワークに(CT定格電流 × 瞬時引きはずし電流Ii × INST基準値)を格納
		noWork = set_ict_a_tbl[d_set_mon.etr.etr1.ict]
					* (ulong)d_set_mon.etr.etr2.ii * (ulong)d_set_mon.etr.etr2.inst_ir;
		//// 3桁目四捨五入
		noWork = (noWork  + SET_ROUND_OFF_3POINT) / SET_ROUND_DWN_3POINT;
	}
	///【その他】
	else
	{
		////設定電流値Ir_A（数値）：CT定格電流(ICT) × 設定電流(Ir) の1/100(小数点以下四捨五入)を表示（1A単位）
		////数値表示用ワークに (CT定格電流変換テーブル × 設定電流(Ir))を格納
		noWork = set_ict_a_tbl[d_set_mon.etr.etr1.ict] * (ulong)d_set_mon.etr.etr2.ir;

		//// 【CT定格電流＝32Aの場合】
		if(d_set_mon.etr.etr1.ict == CT_RATIO_32A)
		{
			///// ① ICT×IR÷10を算出(0.1A単位)(A)
			noWork = (noWork / SET_ROUND_DWN_1POINT);

			///// ② ICT×IR÷10の余り(1A未満の端数)算出
			mod = (noWork % 10);
			
			///// ③ Aの内、1A未満の端数を除去
			noWork = (noWork - mod);
				
			///// ④ 端数より、二捨三入、七捨八入用の加算処理を行う。
			/////【除算余りが0～2】
			if (mod < 3)
			{
				////// 無処理			// 加算値 0
			}
			/////【除算余りが3～7】
			else if (mod < 8)
			{
				////// 加算値 5	
				noWork = (noWork + 5);
			}
			/////【その他】
			else
			{
				////// 加算値 10
				noWork = (noWork + 10);
			}
			///// 【小数以下が0】
			if((noWork % SET_ROUND_DWN_1POINT) == 0)
			{
				////1A単位表示
				////数値表示用ワークを1/10する
				noWork = (noWork / SET_ROUND_DWN_1POINT);
				////小数点情報を無しにする
				*decimal = OFF;
			}
		}
		////【CT定格電流＝250Aの場合】
		else if((d_set_mon.etr.etr1.ict == CT_RATIO_NONE) || (d_set_mon.etr.etr1.ict == CT_RATIO_250A))
		{
			///// 設定電流値Ir_A（数値）：CT定格電流(ICT) × 設定電流(Ir) の1/10(小数点以下２位四捨五入)を表示（0.1A単位）
			/////数値表示用ワークに 5を加算したものを1/10する
			noWork = (noWork + SET_ROUND_OFF_1POINT) / SET_ROUND_DWN_1POINT;
			/////数値表示用ワークを1/10にしたあまりを除算余りに格納
			mod = (noWork % SET_ROUND_DWN_1POINT);
			/////【除算余りが0】
			if (mod == 0)
			{
				//////数値表示用ワークを1/10する
				noWork = (noWork / SET_ROUND_DWN_1POINT);
				////小数点情報を無しにする
				*decimal = OFF;
			}
		}
//@[B029] 2015-02-26 壬生(追加) start
		////【CT定格電流＝400Aの場合】
		else if(d_set_mon.etr.etr1.ict == CT_RATIO_400A)
		{
			///// 数値表示ワークを1/50する
			noWork = (noWork / SET_ROUND_OFF_2POINT);
			/////数値表示ワークの割り算端数を格納
			mod = (noWork % SET_ROUND_DWN_1POINT);
			////【余りが5未満】
			if (mod < 5)
			{
				//////端数切捨て
				noWork = (noWork - mod);
			}
			/////【その他】
			else
			{
				////// 1桁目をくりあげ
				noWork = (noWork + (10 - mod));
			}
			/////数値表示ワークを1/2する
			noWork = (noWork / 2);
			///小数点情報を無しにする
			*decimal = OFF;
		}
		////【CT定格電流>=630Aの場合】
		else if(d_set_mon.etr.etr1.ict >= CT_RATIO_630A)
		{
			///// 数値表示ワークを1/100する
			noWork = (noWork / SET_ROUND_DWN_2POINT);
			/////数値表示ワークの割り算端数を格納
			mod = (noWork % SET_ROUND_DWN_1POINT);
//@[D047] 2016-08-29 三並(追加) start
			/////【CT定格電流=630A且つIr=50の場合】
			if( (d_set_mon.etr.etr1.ict == CT_RATIO_630A) && (d_set_mon.etr.etr2.ir == 50 ) )
			{
				////// In=315Aとするため、四捨五入しない。
			}
			else
//@[D047] 2016-08-29 三並(追加) end
			/////【余りが5未満】
			if (mod < 5)
			{
				//////端数切捨て
				noWork = (noWork - mod);
			}
			/////【その他】
			else
			{
				////// 1桁目をくりあげ
				noWork = (noWork + (10 - mod));
			}
			///小数点情報を無しにする
			*decimal = OFF;
		}
//@[B029] 2015-02-26 壬生(追加) end
		////【その他】
		else
		{
			///// 2桁目四捨五入
			noWork = (noWork  + SET_ROUND_OFF_2POINT) / SET_ROUND_DWN_2POINT;
			///// 小数点なし
			*decimal = OFF;
		}
			
		////【小数点がある場合】
		if(*decimal != OFF)
		{
			///// 設定電流値 Ir_A 又は Ir_A' が小数点有りなら演算結果を100で割る（小数点以下四捨五入、1A単位）
			noWork = ((noWork * (ulong)d_set_mon.etr.etr2.ii) + SET_ROUND_OFF_2POINT) / SET_ROUND_DWN_2POINT;
		}
		////【その他】
		else
		{
			///// 設定電流値 Ir_A 又は Ir_A' が小数点無しなら演算結果を10で割る（小数点以下四捨五入、1A単位）
			noWork = ((noWork * (ulong)d_set_mon.etr.etr2.ii) + SET_ROUND_OFF_1POINT) / SET_ROUND_DWN_1POINT;
		}
	}
	///return(noWork)
	return(noWork);
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LTDラベル表示												
  ﾓｼﾞｭｰﾙ番号	: 1.1.1.5.3													
  機能 			: LTDのラベル単位表示を行う。								
  呼出し		: void set_ltd_str(const STR_DSP_TBL* pLTDStrTbl,			
  									uchar no)								
  引数			:   const STR_DSP_TBL* pLTDStrTbl,			ラベルテーブル	
  					uchar no								選択番号		
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_ltd_str(
const STR_DSP_TBL* pLTDStrTbl,			//ラベルテーブル
uchar no								//選択番号(下位4ビット:番号 /上位4ビット:モニタ(0)設定(1))
)
{
	uchar		cnt;					///ローカルデータ： ループカウンタ
	uchar		pos;					///ローカルデータ： ポジション(0:縦 1:横)
	uchar		s_no;					///ローカルデータ： セレクトナンバー(0:IN /1:I6t /2:NP)

	uchar 		offset[2] = {SET_PRT2_LR_TLARROW,SET_PRT2_UD_TLARROW};		///ローカルデータ：選択矢印表示 {IN縦,IN横}

	///ポジションを横にセット
	pos = ON;
	///セレクトナンバーに選択番号を格納(no & 0x0F)
	s_no = no & 0x0F;
	
	///【表示が横以外】
	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
	{
		//// 縦表示
		pos = OFF;
	}

	///【セレクトナンバーチェック】
	switch(s_no)
	{
		////【In】
		case SET_MONI_IN:
			/////【"In"表示の場合】
			if (lcd_set.lcd2.InIr_chg != SET_LCD_IR_DSP)
			{
				//////文字列セット(Z.100)を実行する
				str_set(pLTDStrTbl[0].crdnt[pos].page, pLTDStrTbl[0].crdnt[pos].colblk,
						pLTDStrTbl[0].str, pLTDStrTbl[0].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
			}
			/////【"Ir"表示の場合】
			else
			{
				//////文字列セット(Z.100)を実行する
				str_set(pLTDStrTbl[1].crdnt[pos].page, pLTDStrTbl[1].crdnt[pos].colblk,
						pLTDStrTbl[1].str, pLTDStrTbl[1].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
			}
			/////Loop 1 start
			for(cnt = 2; cnt < SET_PRT2_MONI; cnt++)
			{
				//////文字列セット(Z.100)を実行する
				str_set(pLTDStrTbl[cnt].crdnt[pos].page, pLTDStrTbl[cnt].crdnt[pos].colblk,
						pLTDStrTbl[cnt].str, pLTDStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
			}
			/////Loop 1 end

			/////【設定の場合】
			if((no & SET_MOD_PRT) == SET_MOD_PRT)
			{
				//////Loop 2 start
				for(cnt = 0; cnt < SET_PRT2_UDLR ; ++cnt)
				{
					///////文字列セット(Z.100)を実行する
					str_set(pLTDStrTbl[cnt+offset[pos]].crdnt[pos].page, pLTDStrTbl[cnt+offset[pos]].crdnt[pos].colblk,
							pLTDStrTbl[cnt+offset[pos]].str, pLTDStrTbl[cnt+offset[pos]].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
				}
				//////Loop 2 end
			}
			break;
		////【I6t、NP】
		case SET_MONI_I6T:
		case SET_MONI_NP:
			///// 項目,単位表示(I6tのみ)
			/////文字列セット(Z.100)を実行する
			str_set(pLTDStrTbl[0].crdnt[pos].page, pLTDStrTbl[0].crdnt[pos].colblk,
					pLTDStrTbl[0].str, pLTDStrTbl[0].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);

			///// 【NF かつ 4Pの場合】
			if ((NF == d_set_mon.etr.etr1.btype) && (POLE_4 == d_set_mon.etr.etr1.pole))
			{
				//////文字列セット(Z.100)を実行する
				str_set(pLTDStrTbl[1].crdnt[pos].page, pLTDStrTbl[1].crdnt[pos].colblk,
						pLTDStrTbl[1].str, pLTDStrTbl[1].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
			}
			break;
		////【その他】
		default:
			/////無処理
			break;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: STDラベル表示												
  ﾓｼﾞｭｰﾙ番号	: 1.1.1.5.4													
  機能 			: STDのラベル単位表示を行う。								
  呼出し		: void set_std_str(const STR_DSP_TBL* pSTDStrTbl,			
  									uchar no)								
  引数			:   const STR_DSP_TBL* pSTDStrTbl,	ラベルテーブル			
  					uchar no						選択番号				
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_std_str(
const STR_DSP_TBL*	pSTDStrTbl,			//ラベルテーブル
uchar no								//選択番号(下位4ビット:番号 /上位4ビット:モニタ(0)設定(1))
)
{
	uchar		cnt;			///ローカルデータ： ループカウンタ
	uchar		pos;			///ローカルデータ： ポジション(0:縦 1:横)
	uchar		s_no;			///ローカルデータ： セレクトナンバー(0:IS /1:TS /2:I2t /3:Ii)

	uchar 		offset[2][2] = {{ SET_PRT4_PRT6_LR_INARROW,SET_PRT4_PRT6_UD_INARROW},		///ローカルデータ：選択矢印表示 {{IS縦,IS横},{TS縦,TS横}}
								{ SET_PRT4_PRT6_LR_TSARROW,SET_PRT4_PRT6_UD_TSARROW}};

	///ポジションを横にセット
	pos = ON;
	///セレクトナンバーに選択番号を格納(no & 0x0F)
	s_no = no & 0x0F;
	
	///【表示が横以外】
	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
	{
		//// 縦表示
		pos = OFF;
	}
	///【セレクトナンバーチェック】
	switch(s_no)
	{
		////【IS、TS、I2t】
		case SET_MONI_IS:
		case SET_MONI_TS:
		case SET_MONI_I2T:
			/////【"In"表示の場合】
			if (lcd_set.lcd2.InIr_chg != SET_LCD_IR_DSP)
			{
				//////文字列セット(Z.100)を実行する
				str_set(pSTDStrTbl[0].crdnt[pos].page, pSTDStrTbl[0].crdnt[pos].colblk,
						pSTDStrTbl[0].str, pSTDStrTbl[0].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
			}
			/////【"Ir"表示の場合】
			else
			{
				//////文字列セット(Z.100)を実行する
				str_set(pSTDStrTbl[1].crdnt[pos].page, pSTDStrTbl[1].crdnt[pos].colblk,
						pSTDStrTbl[1].str, pSTDStrTbl[1].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
			}
			/////Loop 1 start
			for(cnt = 2; cnt < SET_PRT4_PRT6_ARROW; cnt++)
			{
				//////文字列セット(Z.100)を実行する
				str_set(pSTDStrTbl[cnt].crdnt[pos].page, pSTDStrTbl[cnt].crdnt[pos].colblk,
						pSTDStrTbl[cnt].str, pSTDStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
			}
			/////Loop 1 end

			/////【設定の場合(I2t以外)】
			if(((no & SET_MOD_PRT) == SET_MOD_PRT) && (s_no != SET_MONI_I2T))
			{
				//////Loop 2 start
				for(cnt = 0; cnt < SET_PRT4_PRT6_UDLR; cnt++)
				{
					///////文字列セット(Z.100)を実行する
					str_set(pSTDStrTbl[cnt+offset[s_no][pos]].crdnt[pos].page, pSTDStrTbl[cnt+offset[s_no][pos]].crdnt[pos].colblk,
							pSTDStrTbl[cnt+offset[s_no][pos]].str, pSTDStrTbl[cnt+offset[s_no][pos]].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
				}
			}
			break;
		////【Ii】
		case (SET_MONI_II):
			/////Loop 1 start
			for(cnt = 0; cnt < (SET_PRT6_COM_NUM - SET_PRT6_COM_NUM_STR); ++cnt)
			{
				//////文字列セット(Z.100)を実行する
				str_set(pSTDStrTbl[cnt].crdnt[pos].page, pSTDStrTbl[cnt].crdnt[pos].colblk,
						pSTDStrTbl[cnt].str, pSTDStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
			}
			/////Loop 1 end
			/////【設定の場合】
			if((no & SET_MOD_PRT) == SET_MOD_PRT)
			{
				//////文字列セット(Z.100)を実行する
				str_set(pSTDStrTbl[SET_PRT6_COM_NUM_ARROW].crdnt[pos].page, pSTDStrTbl[SET_PRT6_COM_NUM_ARROW].crdnt[pos].colblk,
						pSTDStrTbl[SET_PRT6_COM_NUM_ARROW].str, pSTDStrTbl[SET_PRT6_COM_NUM_ARROW].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
			}
			break;
		////【その他】
		default:
			/////無処理
			break;
	}
}
//@[@B01] 2015-02-24 壬生(追加) end
