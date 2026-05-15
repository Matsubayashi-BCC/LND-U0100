/****************************************************************/
/*																*/
/*	機種名		：電子式遮断器用MDU「計測表示ユニット」部		*/
/*				：												*/
/*	ファイル名	：set_dsp_alm.c									*/
/*	処理名		：設定表示プログラム(ALARM設定)					*/
/*																*/
/*	作成日		：2015-02-09 三並								*/
/*																*/
/*	改定[-]		：2015-02-09 壬生		 						*/
/*	改定[B]		：2015-02-20 壬生								*/
/*	改定[F]		：2016-12-13 吉井								*/
/*																*/
/****************************************************************/
/********************************************************************/
/*	＜改定履歴＞													*/
/*	[-]：シス仕(LND-B1016、LND-B1016-A)対応							*/
/*	[-11] シス仕改定A対応											*/
/*		(表示機能、[A3][A11][A12][A13][A14][A15][A17][A19][A20][A24])*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[B]：シス仕(LND-B1016-B)対応									*/
/*	[B021] : 表示サイクリック(スクロール)対応						*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[F]：シス仕(LND-B1016-E)対応									*/
/*	[F002] ：「SETTING→ALARM」メニューの並びを、					*/
/*			 「INFO→ALARM」画面内項目の並びに統一。				*/
/*	[F022] ：次ページ矢印の表示位置を統一							*/
/*																	*/
/********************************************************************/

/********************************************************************/
/*                  インクルードファイル部                        	*/
/********************************************************************/
#include	"set_dsp.h"

/********************************************************************/
/*      			外部関数宣言部                                  */
/********************************************************************/
/********************************************************************/
/*                  内部関数宣言部  （プロトタイプ宣言）            */
/********************************************************************/
		void	set_alarm_dsp(void);				// Alarm表示							<1.1.3.3>
static	void	set_alarm_menu_dsp(void);			// Alarmメニュー表示					<1.1.3.3.1>
//@[-11]2014-11-13 追加(壬生) start
static	void	set_pal_onoff_dsp(void);			// PAL ON/OFFモニタ表示					<1.1.3.3.2>
//@[-11]2014-11-13 追加(壬生) end
static	void	set_pal_moni_dsp(void);				// PAL設定値モニタ表示					<1.1.3.3.3>
static	void	set_idmal_mod_dsp(void);			// IDM_AL設定変更表示(IDM_AL)			<1.1.3.3.4>
static	void	set_idmpu_mod_dsp(void);			// IDM_AL設定値変更表示(IDM_PU)			<1.1.3.3.5>
static	void	set_idmt_dsp(void);					// IDM_AL設定値変更表示(IDM_T)			<1.1.3.3.6>
static	void	set_idmal_permit_dsp(void);			// IDM_AL変更許可表示					<1.1.3.3.7>
static	void	set_ilaal_mod_dsp(void);			// ILA_AL設定変更表示					<1.1.3.3.8>
static	void	set_ilaal_permit_dsp(void);			// ILA_AL変更許可表示					<1.1.3.3.9>
static	void	set_iubal_mod_dsp(void);			// IUB_AL設定変更表示					<1.1.3.3.10>
static	void	set_iubal_permit_dsp(void);			// IUB_AL変更許可表示					<1.1.3.3.11>
static	void	set_alhold_mod_dsp(void);			// AL_Hold設定変更表示					<1.1.3.3.12>
static	void	set_alhold_permit_dsp(void);		// AL_Hold変更許可表示					<1.1.3.3.13>
static	void	set_epal_mod_dsp(void);				// EPAL設定変更表示(EPAL)				<1.1.3.3.14>
static	void	set_epalpu_mod_dsp(void);			// EPAL設定値変更表示(EPAL_PU)			<1.1.3.3.15>
static	void	set_epalt_mod_dsp(void);			// EPAL設定値変更表示(EPAL_T)			<1.1.3.3.16>
static	void	set_epal_permit_dsp(void);			// EPAL変更許可表示						<1.1.3.3.17>
/********************************************************************/
/*					モジュール間共通データ							*/
/*					変数宣言部										*/
/********************************************************************/
/********************************************************************/
/*					テーブル宣言部									*/
/********************************************************************/
//----------------------
// 【MENU-6】
//----------------------
#define			SET_MENU6_NOT_NF_NUM	(6)
static const uchar *menu6_tbl[SET_MENU6_NOT_NF_NUM] = {
//@ [F002] 2016-12-13 変更 (吉井) start
//@		SET_S_C_EPAL,		// " EPAL"		
//@		SET_S_C_ALHOLD,		// " AL_Hold"	
//@		SET_S_C_PAL,		// " PAL"		
//@		SET_S_C_IDMAL,		// " IDM_AL"		
//@		SET_S_C_ILAAL,		// " ILA_AL"		
//@		SET_S_C_IUBAL		// " IUB_AL"
		SET_S_C_PAL,		// " PAL"		
		SET_S_C_EPAL,		// " EPAL"		
		SET_S_C_IDMAL,		// " IDM_AL"		
		SET_S_C_ILAAL,		// " ILA_AL"		
		SET_S_C_IUBAL,		// " IUB_AL"
		SET_S_C_ALHOLD		// " AL_Hold"	
//@ [F002] 2016-12-13 変更 (吉井) end
};		

#define			SET_MENU6_NF_NUM	(5)
static const uchar *menu6_tbl_nf[SET_MENU6_NF_NUM] = {
//@ [F002] 2016-12-13 変更 (吉井) start
//@		SET_S_C_ALHOLD,		// " AL_Hold"	
//@		SET_S_C_PAL,		// " PAL"		
//@		SET_S_C_IDMAL,		// " IDM_AL"		
//@		SET_S_C_ILAAL,		// " ILA_AL"		
//@		SET_S_C_IUBAL		// " IUB_AL"
		SET_S_C_PAL,		// " PAL"		
		SET_S_C_IDMAL,		// " IDM_AL"		
		SET_S_C_ILAAL,		// " ILA_AL"		
		SET_S_C_IUBAL,		// " IUB_AL"
		SET_S_C_ALHOLD		// " AL_Hold"	
//@ [F002] 2016-12-13 変更 (吉井) end
};		

//----------------------
// SET-7,SET-8,SET-11共通
//----------------------
//@[-11] 2014-11-11 追加 (壬生) start
//@ [F022] 2016-12-13 変更(吉井) start
//@#define		SET_P_T_NO_NUM			(7)
#define			SET_P_T_NO_NUM			(8)
//@ [F022] 2016-12-13 変更(吉井) end

static const STR_DSP_TBL	p_t_no_tbl[SET_P_T_NO_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{6,		7},			{2,			6}},		SET_S_C_TIME,		HANC,		0	},	// "TIME"
	{	{{6,		3},			{2,			1}},		SET_S_C_PU,			HANC,		0	},	// "PU"
	{	{{6,		6},			{5,			2}},		SET_S_C_UNIT_PER,	HANC,		0	},	// "[%]"
	{	{{6,		10},		{5,			7}},		SET_C_UNIT_S,		HANC,		0	},	// "[s]"
	{	{{6,		4},			{3,			1}},		SET_R_C_NO_ADD,		FONT6,		0	},	// "---"
	{	{{6,		8},			{3,			6}},		SET_R_C_NO_ADD,		FONT6,		0	},	// "---"
//@ [F022] 2016-12-13 変更(吉井) start
//@	{	{{2,		5},			{4,			5}},		SET_S_C_ARROW,		HANC,		0	}	// "→"
	{	{{3,		4},			{3,			4}},		SET_S_C_ARROW,		HANC,		0	},	// "→"
	{	{{3,		5},			{4,			4}},		SET_S_C_ARROW,		HANC,		0	}	// "→"
//@ [F022] 2016-12-13 変更(吉井) end
};
#define		SET_NUM_P_T_NUM	(2)
static const NUM_DSP_TBL	p_t_num_tbl[SET_NUM_P_T_NUM] = {
	//	座標(縦),				座標(横),				小数点位置,	表示桁数,	文字種別,	ゼロサプレス
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{6,		 4},		{3,			 1}},		0,			3,			FONT6,		YES		},	// 数値(ピックアップ電流,電流デマンド)
	{	{{6,		 8},		{3,			 6}},		1,			2,			FONT6,		YES		}	// 数値(動作時間,電流デマンド時限 5ms～99ms)
};
//@[-11] 2014-11-11 追加 (壬生) end
#define		SET_NUM_SET7_SET8_NUM	(2)
static const NUM_DSP_TBL	set7_set8_num_tbl[SET_NUM_SET7_SET8_NUM] = {
	//	座標(縦),				座標(横),				小数点位置,	表示桁数,	文字種別,	ゼロサプレス
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
//@[-11] 2014-11-13 変更 (壬生) start
//@	{	{{6,		 4},		{3,			 1}},		1,			4,			FONT6,		YES		},	// 数値(ピックアップ電流,電流デマンド)
//@	{	{{6,		 8},		{3,			 7}},		1,			4,			FONT6,		YES		}	// 数値(動作時間,電流デマンド時限)
	{	{{6,		 4},		{3,			 1}},		0,			3,			FONT6,		YES		},	// 数値(ピックアップ電流,電流デマンド)
	{	{{6,		 8},		{3,			 6}},		0,			3,			FONT6,		YES		}	// 数値(動作時間,電流デマンド時限)
//@[-11] 2014-11-13 変更 (壬生) end
};

#define			SET_SET7_NUM	(2)
static const uchar *set7_tbl[SET_SET7_NUM] = {
		SET_C_ON,		// "ON"			※選択項目は連続させること
		SET_C_OFF		// "OFF"		※選択項目は連続させること
};

#define			SET_SET8_IDM_NUM	(15)
//数値以外表示用
static const STR_DSP_TBL	set8_tbl_idm[SET_SET8_IDM_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{6,		7},			{2,			 6}},		SET_S_C_TIME,		HANC,		0	},	// "TIME"
	{	{{6,		3},			{2,			 1}},		SET_S_C_PU,			HANC,		0	},	// "PU"
	{	{{6,		6},			{5,			 2}},		SET_S_C_UNIT_PER,	HANC,		0	},	// "[%]"
	{	{{5,		10},		{5,			 7}},		SET_S_C_UNIT_MIN,	SYMBOL,		0	},	// "min"
	{	{{6,		10},		{5,			 6}},		SET_S_C_LBRACKET,	HANC,		0	},	// "["
	{	{{3,		10},		{5,			 9}},		SET_S_C_RBRACKET,	HANC,		0	},	// "]"
	{	{{2,		9},			{4,			 10}},		SET_S_C_ARROW,		HANC,		0	},	// "→"
	{	{{7,		4},			{3,			 0}},		SET_S_C_UP,			HANC,		0	},	// "Λ"PU
	{	{{7,		5},			{4,			 0}},		SET_S_C_DOWN,		HANC,		0	},	// "Ｖ"PU
	{	{{7,		4},			{3,			 5}},		SET_S_C_UP,			HANC,		0	},	// "Λ"TIME
	{	{{7,		5},			{4,			 5}},		SET_S_C_DOWN,		HANC,		0	},	// "Ｖ"TIME
	{	{{7,		4},			{3,			 5}},		SET_S_C_RIGHT,		HANC,		0	},	// ">"PU
	{	{{7,		5},			{4,			 5}},		SET_S_C_LEFT,		HANC,		0	},	// "<"PU
	{	{{7,		8},			{3,			 5}},		SET_S_C_RIGHT,		HANC,		0	},	// ">"TIME
	{	{{7,		9},			{4,			 5}},		SET_S_C_LEFT,		HANC,		0	}	// "<"TIME
};

#define			SET_SET8_NUM	(2)
static const uchar *set8_tbl[SET_SET8_NUM] = {
		SET_C_ON,		// "ON"			※選択項目は連続させること
		SET_C_OFF		// "OFF"		※選択項目は連続させること
};

#define			SET_SET9_NUM	(2)
static const uchar *set9_tbl[SET_SET9_NUM] = {
		SET_C_ON,		// "ON"			※選択項目は連続させること
		SET_C_OFF		// "OFF"		※選択項目は連続させること
};

#define			SET_SET10_NUM	(2)
static const uchar *set10_tbl[SET_SET10_NUM] = {
		SET_C_ON,		// "ON"			※選択項目は連続させること
		SET_C_OFF		// "OFF"		※選択項目は連続させること
};
//----------------------
// SET-12
//----------------------
#define			SET_SET12_NUM	(2)
static const uchar *set12_tbl[SET_SET12_NUM] = {
		SET_S_C_AUTORES,	// "AutoRes"		※選択項目は連続させること
		SET_S_C_HOLDING		// "Holding"		※選択項目は連続させること
};
//----------------------
// SET-11
//----------------------
#define			SET_SET11_NUM	(2)
static const uchar *set11_tbl[SET_SET11_NUM] = {
		SET_C_ON,		// "ON"			※選択項目は連続させること
		SET_C_OFF		// "OFF"		※選択項目は連続させること
};
#define			SET_SET11_EPAL_NUM	(13)
//(PU＜＞)
static const STR_DSP_TBL	set11_tbl_epal[SET_SET11_EPAL_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{6,		7},			{2,			 6}},		SET_S_C_TIME,		HANC,		0	},	// "TIME"
	{	{{6,		3},			{2,			 1}},		SET_S_C_PU,			HANC,		0	},	// "PU"
	{	{{6,		6},			{5,			 1}},		SET_C_UNIT_MA,		HANC,		0	},	// "[mA]"
	{	{{6,		10},		{5,			 7}},		SET_C_UNIT_S,		HANC,		0	},	// "[s]"
	{	{{2,		9},			{4,			 10}},		SET_S_C_ARROW,		HANC,		0	},	// "→"
	{	{{7,		4},			{3,			 0}},		SET_S_C_UP,			HANC,		0	},	// "Λ"PU
	{	{{7,		5},			{4,			 0}},		SET_S_C_DOWN,		HANC,		0	},	// "Ｖ"PU
	{	{{7,		4},			{3,			 5}},		SET_S_C_UP,			HANC,		0	},	// "Λ"TIME
	{	{{7,		5},			{4,			 5}},		SET_S_C_DOWN,		HANC,		0	},	// "Ｖ"TIME
	{	{{7,		4},			{3,			 5}},		SET_S_C_RIGHT,		HANC,		0	},	// ">"PU
	{	{{7,		5},			{4,			 5}},		SET_S_C_LEFT,		HANC,		0	},	// "<"PU
	{	{{7,		8},			{3,			 5}},		SET_S_C_RIGHT,		HANC,		0	},	// ">"TIME
	{	{{7,		9},			{4,			 5}},		SET_S_C_LEFT,		HANC,		0	}	// "<"TIME
};
#define		SET_NUM_SET11_NUM		(2)
static const NUM_DSP_TBL	set11_num_tbl[SET_NUM_SET11_NUM] = {
	//	座標(縦),				座標(横),				小数点位置,	表示桁数,	文字種別,	ゼロサプレス
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{6,		4},			{3,			1}},		0,			4,			FONT6,		YES		},	// 数値(EPAL感度電流)
	{	{{6,		8},			{3,			6}},		1,			3,			FONT6,		YES		}	// 数値(EPAL動作時間)
};

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Alarm表示													
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.3													
  機能 			: Alarm設定の表示および設定を行う。							
  呼出し		: void set_alarm_dsp(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_alarm_dsp(void)
{
	uchar	dsp_level1;					///ローカルデータ：押下位置記憶用ワーク

	/// 【計測値表示以外[2]が0(非表示)の場合】
	if (OFF == dispsts.lcdset[SET_DSP_LEVEL2])
	{
		//// Alarmメニュー表示(1.1.3.3.1)を実行する
		set_alarm_menu_dsp();
	}
	///【その他】
	else
	{
		////押下位置をワークに記憶
		dsp_level1 = dispsts.lcdset[SET_DSP_LEVEL1];
		//// 遮断器種別がNF
		if (NF == d_set_mon.etr.etr1.btype)
		{
//@ [F002] 2016-12-13 変更(吉井) start
//@			/////EPALが無いので、押下位置を1つずらす(EPAL→AL_HOLD / AL_HOLD→PAL…)
//@			dsp_level1 = (dispsts.lcdset[SET_DSP_LEVEL1] +1);
			///// PAL以降
			if (dsp_level1 > SET_DSP_NF_PAL)
			{
				////// EPALが無いので押下位置を1つずらす(ex.SET_DSP2_NF_IDM_AL→SET_DSP_IDM_AL…)
				////// ※以降の処理はSET_DSP_xxxの定義で作成されているため、コンバートする。
				dsp_level1 = dsp_level1 + 1;
			}
//@ [F002] 2016-12-13 変更(吉井) end
		}
		////押された位置によってそれぞれの関数を呼び出す
		////【押下記憶ワークチェック】
		switch(dsp_level1)
		{
			///// EPAL(1)
			case (uchar)SET_DSP_EPAL:
				//////【5項目】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL5])
				{
					/////// EPAL変更許可表示(1.1.3.3.19)を実行する
					set_epal_permit_dsp();
				}
				//////【4項目】
				else if (ON == dispsts.lcdset[SET_DSP_LEVEL4])
				{
					/////// EPAL設定値変更表示(EPAL_T)(1.1.3.3.18)を実行する
					set_epalt_mod_dsp();
				}
				//////【3項目】
				else if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
					/////// EPAL設定値変更表示(EPAL_PU)(1.1.3.3.17)を実行する
					set_epalpu_mod_dsp();
				}
				//////【その他】
				else
				{
					/////// EPAL設定変更表示(EPAL)(1.1.3.3.16)を実行する
					set_epal_mod_dsp();
				}
				break;
			///// AL_Hold(2)
			case (uchar)SET_DSP_AL_HOLD:
				//////【3項目】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
					/////// AL_Hold変更許可表示(1.1.3.3.15)を実行する
					set_alhold_permit_dsp();
				}
				//////【その他】
				else
				{
					/////// AL_Hold設定変更表示(1.1.3.3.14)を実行する
					set_alhold_mod_dsp();
				}
				break;
			///// PAL(3)
			case (uchar)SET_DSP_PAL:
//@[-11]2014-11-13 削除(壬生) start
//@				//////【5項目】
//@				if (ON == dispsts.lcdset[SET_DSP_LEVEL5])
//@				{
//@					/////// PAL変更許可表示(1.1.3.3._)を実行する
//@					set_pal_permit_dsp();
//@				}
//@				//////【4項目】
//@				else if (ON == dispsts.lcdset[SET_DSP_LEVEL4])
//@				{
//@					/////// PAL設定値変更表示(PAL_T)(1.1.3.3.6)を実行する
//@					set_palt_dsp();
//@				}
//@[-11]2014-11-13 削除(壬生) start
				//////【3項目】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
					/////// PAL設定値モニタ表示(1.1.3.3.3)を実行する
					set_pal_moni_dsp();
				}
				//////【その他】
				else
				{
					////// PAL_ON/OFF表示(1.1.3.3.3)を実行する
					set_pal_onoff_dsp();
				}
				break;
			///// IDM_AL(4)
			case (uchar)SET_DSP_IDM_AL:	
				//////【5項目】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL5])
				{
					/////// IDM_AL変更許可表示(1.1.3.3.9)を実行する
					set_idmal_permit_dsp();
				}
				//////【4項目】
				else if (ON == dispsts.lcdset[SET_DSP_LEVEL4])
				{
					/////// IDM_AL設定値変更表示(IDM_T)(1.1.3.3.8)を実行する
					set_idmt_dsp();
				}
				//////【3項目】
				else if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
					/////// IDM_AL設定値変更表示(IDM_PU)(1.1.3.3.7)を実行する
					set_idmpu_mod_dsp();
				}
				//////【その他】
				else
				{
					/////// IDM_AL設定変更表示(IDM_AL)(1.1.3.3.6)を実行する
					set_idmal_mod_dsp();
				}
				break;
			///// ILA_AL(5)			
			case (uchar)SET_DSP_ILA_AL:
				//////【3項目】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
					/////// ILA_AL変更許可表示(1.1.3.3.11)を実行する
					set_ilaal_permit_dsp();
				}
				//////【その他】
				else
				{
					/////// ILA_AL設定変更表示(1.1.3.3.10)を実行する
					set_ilaal_mod_dsp();
				}
				break;
			///// IUB_AL(6)
			case (uchar)SET_DSP_IUB_AL:	
				//////【3項目】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
					/////// IUB_AL変更許可表示(1.1.3.3.13)を実行する
					set_iubal_permit_dsp();
				}
				//////【その他】
				else
				{
					/////// IUB_AL設定変更表示(1.1.3.3.12)を実行する
					set_iubal_mod_dsp();
				}
				break;
			/////その他
			default :
				////// 未処理
				break;
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Alarmメニュー表示											
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.3.1													
  機能 			: Alarmメニューの表示を行う。								
  呼出し		: void set_alarm_menu_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_alarm_menu_dsp(void)
{
	const uchar **		pMenuTbl;		///ローカルデータ： メニューテーブルポインタ
	int					menuNum;		///ローカルデータ： メニュー数
	SET_USHORT_BIT 		al_sel;			///ローカルデータ： アラ－ム設定情報

	/// アラ－ム設定情報を取得
	al_sel.data = d_set_mon.etr.etr5.al_sel;
	
	///【遮断器種別がNFの場合】
	if (NF == d_set_mon.etr.etr1.btype)
	{
		////メニューテーブルにアラームテーブル(EPAL無)を格納
		pMenuTbl	= menu6_tbl_nf;
	}
	///【その他】
	else
	{
		////メニューテーブルにアラームテーブルを格納
		pMenuTbl	= menu6_tbl;
	}
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x03,SET_S_C_SET,SET_S_C_ALARM,NULL);
	
	///メニュー数に6を格納
	menuNum = SET_MENU6_NOT_NF_NUM;
	
	///【遮断器種別がNFの場合】
	if (NF == d_set_mon.etr.etr1.btype)
	{
		//// メニュー数に5を格納
		menuNum = SET_MENU6_NF_NUM;
	}
	
	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
		lcd_disp_pdmenu( 0, 10, pMenuTbl, menuNum, dispsts.lcdset[SET_DSP_LEVEL1]-1, NULL, lcd_set.lcd1.directin, 0);
	}
	///【その他】
	else
	{
		////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
		lcd_disp_pdmenu( 5, 3, pMenuTbl, menuNum, dispsts.lcdset[SET_DSP_LEVEL1]-1, NULL, lcd_set.lcd1.directin, 0);
	}
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	/// 【遮断器種別がNFの場合】
	if (NF == d_set_mon.etr.etr1.btype)
	{
		//// キー操作(メニュー)(A.7)を実行する
		set_key_menu(&dispsts.lcdset[SET_DSP_LEVEL1],
					 &dispsts.lcdset[SET_DSP_LEVEL2],
//@[B021] 2015-02-19 壬生(変更) start
//@					 SET_DSP2_NF_AL_HOLD, SET_DSP2_NF_IUB_AL,
//@					 SET_DSP2_NF_AL_HOLD, SET_DSP2_NF_IUB_AL);
//@ [F002] 2016-12-13 変更(吉井) start
//@					 SET_DSP2_NF_AL_HOLD, SET_DSP2_NF_IUB_AL,
//@					 SET_DSP2_NF_IUB_AL, SET_DSP2_NF_AL_HOLD);
					 SET_DSP_NF_PAL,		SET_DSP2_NF_AL_HOLD,
					 SET_DSP2_NF_AL_HOLD,	SET_DSP_NF_PAL);
//@ [F002] 2016-12-13 変更(吉井) end
//@[B021] 2015-02-19 壬生(変更) end
					 
		////【エンターが押された場合】
		if (SW_ENTER == sw_data)
		{
			/////押された位置によってそれぞれの関数を呼び出す
			/////【計測値表示以外[1]チェック】
			switch(dispsts.lcdset[SET_DSP_LEVEL1])
			{
				////// AL_HOLD
				case SET_DSP2_NF_AL_HOLD:
					/////// 警報保持方式をワークに取り出す
					set_mod_work[SET_WORK_OFS_0] = (ulong)d_set_mon.mdu.alarm_type;
					break;
				////// PAL
				case SET_DSP_NF_PAL:
					/////// PAL_ON_OFFをワークに取り出す
					set_mod_work[SET_WORK_OFS_0] = (ulong)al_sel.bit.b3;
					/////// PAL感度電流をワークに取り出す
					set_mod_work[SET_WORK_OFS_1] = (ulong)d_set_mon.etr.etr5.tal_pu_set;
					/////// PAL動作時間をワークに取り出す()
					set_mod_work[SET_WORK_OFS_2] = (ulong)d_set_mon.etr.etr5.t_tal;
					break;
				////// IDM_AL
				case SET_DSP2_NF_IDM_AL:
					/////// 電流デマンドON/OFFをワークに取り出す
					set_mod_work[SET_WORK_OFS_0] = (ulong)al_sel.bit.b0;
					/////// 電流デマンド設定値をワークに取り出す
					set_mod_work[SET_WORK_OFS_1] = (ulong)d_set_mon.etr.etr5.ide_al_pu_set;
					/////// 電流デマンド時限設定をワークに取り出す
					set_mod_work[SET_WORK_OFS_2] = (ulong)d_set_mon.etr.etr5.t_ide;
					break;
				////// ILA_AL
				case SET_DSP2_NF_ILA_AL:
					/////// I_LAL(電流欠相アラーム)をワークに取り出す
					set_mod_work[SET_WORK_OFS_0] = (ulong)al_sel.bit.b2;
					break;
				////// IUB_AL
				case SET_DSP2_NF_IUB_AL:
					/////// IUB_AL_ON_OFFをワークに取り出す
					set_mod_work[SET_WORK_OFS_0] = (ulong)al_sel.bit.b1;
					break;
				//////その他
				default:
					///////無処理
					break;
			}
		}
	}
	///【その他】
	else
	{
		//// キー操作(メニュー)(A.7)を実行する
		set_key_menu(&dispsts.lcdset[SET_DSP_LEVEL1],
					 &dispsts.lcdset[SET_DSP_LEVEL2],
//@ [B021] 2015-02-19 壬生(変更) start
//@					 SET_DSP_EPAL, SET_DSP_IUB_AL,
//@					 SET_DSP_EPAL, SET_DSP_IUB_AL);
//@ [F002] 2016-12-13 変更(吉井) start
//@					 SET_DSP_EPAL, SET_DSP_IUB_AL,
//@					 SET_DSP_IUB_AL, SET_DSP_EPAL);
					 SET_DSP_PAL,		SET_DSP_AL_HOLD,
					 SET_DSP_AL_HOLD,	SET_DSP_PAL);
//@ [F002] 2016-12-13 変更(吉井) end
//@ [B021] 2015-02-19 壬生(変更) end

		////【エンターが押された場合】
		if (SW_ENTER == sw_data)
		{
			/////押された位置によってそれぞれの関数を呼び出す
			/////【計測値表示以外[1]チェック】
			switch(dispsts.lcdset[SET_DSP_LEVEL1])
			{
				////// EPAL
				case (uchar)SET_DSP_EPAL:
					/////// EPAL_ON_OFFをワークに取り出す
					set_mod_work[SET_WORK_OFS_0] = (ulong)al_sel.bit.b8;
					/////// EPAL感度電流をワークに取り出す
					set_mod_work[SET_WORK_OFS_1] = (ulong)d_set_mon.etr.etr5.ie_pal;
					/////// EPAL動作時間をワークに取り出す
					set_mod_work[SET_WORK_OFS_2] = (ulong)d_set_mon.etr.etr5.te_pal;
					break;
				////// AL_HOLD
				case (uchar)SET_DSP_AL_HOLD:
					/////// 警報保持方式をワークに取り出す
					set_mod_work[SET_WORK_OFS_0] = (ulong)d_set_mon.mdu.alarm_type;
					break;
				////// PAL
				case (uchar)SET_DSP_PAL:
					/////// PAL_ON_OFFをワークに取り出す
					set_mod_work[SET_WORK_OFS_0] = (ulong)al_sel.bit.b3;
					/////// PAL感度電流をワークに取り出す
					set_mod_work[SET_WORK_OFS_1] = (ulong)d_set_mon.etr.etr5.tal_pu_set;
					/////// PAL動作時間をワークに取り出す()
					set_mod_work[SET_WORK_OFS_2] = (ulong)d_set_mon.etr.etr5.t_tal;
					break;
				////// IDM_AL
				case (uchar)SET_DSP_IDM_AL:
					/////// デマンド_ON_OFFをワークに取り出す
					set_mod_work[SET_WORK_OFS_0] = (ulong)al_sel.bit.b0;
					/////// 電流デマンド設定値をワークに取り出す
					set_mod_work[SET_WORK_OFS_1] = (ulong)d_set_mon.etr.etr5.ide_al_pu_set;
					/////// 電流デマンド時限設定をワークに取り出す
					set_mod_work[SET_WORK_OFS_2] = (ulong)d_set_mon.etr.etr5.t_ide;
					break;
				////// ILA_AL
				case (uchar)SET_DSP_ILA_AL:
					/////// I_LAL(電流欠相アラーム)をワークに取り出す
					set_mod_work[SET_WORK_OFS_0] = (ulong)al_sel.bit.b2;
					break;
				////// IUB_AL
				case (uchar)SET_DSP_IUB_AL:
					////// IUB_AL_ON_OFFをワークに取り出す
					set_mod_work[SET_WORK_OFS_0] = (ulong)al_sel.bit.b1;
					break;
				//////その他
				default:
					///////無処理
					break;
			}
		}
	}
}
//@[-11] 2014-11-13 追加(壬生) start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: PAL ON/OFFモニタ表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.3.2													
  機能 			: PALのON/OFF表示を行う。									
  呼出し		: void set_pal_mod_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_pal_onoff_dsp(void)
{
	int					cnt;			///ローカルデータ： ループカウンタ
	const STR_DSP_TBL*	pPalStrTbl;		///ローカルデータ： PAL文字テーブルポインタ
	int					pos;			///ローカルデータ： ポジション(0:縦 1:横)
	SET_USHORT_BIT 		pal_sel;		///ローカルデータ： プレアラ－ム設定情報
	
	/// プレアラ－ム設定情報を取得
	pal_sel.data = d_set_mon.etr.etr3.pal_sel;
	
	///タイトル表示(SET:ALARM:PAL)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ALARM,SET_S_C_PAL);

	///ポジションを横にセット
	pos = ON;
	///PAL文字テーブルにラベル単位テーブルを追加
	pPalStrTbl	= p_t_no_tbl;
	
	///【表示方向が横以外】
	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
	{
		//// 縦表示
		pos = OFF;
	}
	///【ON設定場合】
	if (ON == pal_sel.bit.b0)
	{
		////Loop 1 start
		for(cnt = 6; cnt < SET_P_T_NO_NUM ; ++cnt)
		{
			/////文字列セット(Z.100)を実行する
			str_set(pPalStrTbl[cnt].crdnt[pos].page, pPalStrTbl[cnt].crdnt[pos].colblk,
					pPalStrTbl[cnt].str, pPalStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
		}
		////Loop 1 end
	}

	///ON/OFFメニューの黒塗り部分を設定変更用ワークに格納
	set_mod_work[SET_WORK_OFS_0] = pal_sel.bit.b0;

	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 3, 0, &set7_tbl[0], SET_SET7_NUM, SETONOFF(set_mod_work[SET_WORK_OFS_0]), lcd_set.lcd1.directin, SET_DSP_MENU_NO_OPT);
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 4, &set7_tbl[0], SET_SET7_NUM, SETONOFF(set_mod_work[SET_WORK_OFS_0]), lcd_set.lcd1.directin, SET_DSP_MENU_NO_OPT);
	}
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// メニューボタン
		case (ushort)SW_MENU:
			///// 親画面を表示
			dispsts.lcdset[SET_DSP_LEVEL2] = OFF;
			break;
		//// Enter
		case (ushort)SW_ENTER:
			/////【表示がONの場合】
			if(pal_sel.bit.b0 == ON)
			{
				///// 子画面を表示
				dispsts.lcdset[SET_DSP_LEVEL3] = ON;
			}
			/////【OFFの場合】
			else
			{
				///// 親画面を表示
				dispsts.lcdset[SET_DSP_LEVEL2] = OFF;
			}
			break;
		////その他
		default:
			///// 未処理
			break;
	}
}
//@[-11] 2014-11-13 追加(壬生) end
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: PAL設定値モニタ表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.3.3													
  機能 			: PALの設定値を変更する。									
  呼出し		: void set_pal_mod_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_pal_moni_dsp(void)
{
//@[-11] 2014-11-11 追加(壬生) start
	int					cnt;			///ローカルデータ： ループカウンタ
	const STR_DSP_TBL*	pPalStrTbl;		///ローカルデータ： PAL文字テーブルポインタ
	const NUM_DSP_TBL*	pPalNumTbl;		///ローカルデータ： PAL数値テーブルポインタ
	ulong				noWork[2];		///ローカルデータ： 数値表示用ワーク
	int					pos;			///ローカルデータ： ポジション(0:縦 1:横)
	SET_USHORT_BIT 		pal_sel;		///ローカルデータ： プレアラ－ム設定情報
	
	/// プレアラ－ム設定情報を取得
	pal_sel.data = d_set_mon.etr.etr3.pal_sel;
	
	///タイトル表示(SET:ALARM:PAL)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ALARM,SET_S_C_PAL);

	///ポジションを横にセット
	pos = ON;
	///PAL文字テーブルにラベル単位テーブルを追加
	pPalStrTbl	= p_t_no_tbl;
	///PAL数値テーブルにPALテーブルを格納
	pPalNumTbl	= p_t_num_tbl;
	///【表示方向が横以外】
	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
	{
		//// 縦表示
		pos = OFF;
	}
	///【OFF設定場合】
	if (OFF == pal_sel.bit.b0)
	{
		////Loop 1 start
//@ [F022] 2016-12-13 変更(吉井) start
//@ 	for(cnt = 0; cnt < (SET_P_T_NO_NUM -1) ; ++cnt)
		for(cnt = 0; cnt < (SET_P_T_NO_NUM - 2) ; ++cnt)
//@ [F022] 2016-12-13 変更(吉井) end
		{
			/////文字列セット(Z.100)を実行する
			str_set(pPalStrTbl[cnt].crdnt[pos].page, pPalStrTbl[cnt].crdnt[pos].colblk,
					pPalStrTbl[cnt].str, pPalStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
		}
		////Loop 1 end
	}
	///【その他】
	else
	{
		//// 項目,単位表示
		////Loop 2 start
//@ [F022] 2016-12-13 変更(吉井) start
//@		for(cnt = 0; cnt < (SET_P_T_NO_NUM - 3); ++cnt)
		for(cnt = 0; cnt < (SET_P_T_NO_NUM - 4); ++cnt)
//@ [F022] 2016-12-13 変更(吉井) end
		{
			/////文字列セット(Z.100)を実行する
			str_set(pPalStrTbl[cnt].crdnt[pos].page, pPalStrTbl[cnt].crdnt[pos].colblk,
					pPalStrTbl[cnt].str, pPalStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
		}
		////Loop 2 end
		
		/// PAL_T = LTD動作時間設定値 ÷ 2　(TL連動の場合)
		noWork[1] = (ulong)d_set_mon.etr.etr4.tl >> 1;
		
		/// 【PAL1/2切替がPAL1の場合】
		if (OFF == pal_sel.bit.b1)
		{
			//// PAL_PU = PAL1ピックアップ電流
			noWork[0] = (ulong)d_set_mon.etr.etr3.ip1;
			//// 【TL連動でない場合】
			if (OFF == pal_sel.bit.b10)
			{
				///// PAL_T = PAL1動作時間
				noWork[1] = (ulong)d_set_mon.etr.etr3.tp1;
			}
		}
		///【その他】
		else
		{
			//// PAL_PU = PAL2ピックアップ電流
			noWork[0] = (ulong)d_set_mon.etr.etr3.ip2;
			//// 【TL連動でない場合】
			if (OFF == pal_sel.bit.b10)
			{
				///// PAL_T = PAL2動作時間
				noWork[1] = (ulong)d_set_mon.etr.etr3.tp2;
			}
		}
		/// 【動作時間が100ms以上の場合】
		if(noWork[1] >= 100)
		{
			////PAL数値テーブルにPALテーブルを格納
			pPalNumTbl = set7_set8_num_tbl;
			////動作時間 / 10
			noWork[1] /= 10;
		}
		/// 数値表示
		///Loop 4 start
		for(cnt = 0; cnt < SET_NUM_P_T_NUM; ++cnt)
		{
			/////表示数値セット()を実行する。
			set_val(pPalNumTbl,cnt,pos,(long)noWork[cnt],DIS_NORMAL);
		}
		///Loop 4 end
	}
//@[-11] 2014-11-11 追加(壬生) end

//@[-11] 2014-11-13 削除(壬生) start
//@	///【表示方向が横】
//@	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
//@	{
//@		////設定メニュー表示(LIB.LCD.5)を実行する
//@		lcd_disp_set_menu( 3, 12, &set7_tbl[0], SET_SET7_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_NO_OPT);
//@	}
//@	///【その他】
//@	else
//@	{
//@		////設定メニュー表示(LIB.LCD.5)を実行する
//@		lcd_disp_set_menu( 7, 12, &set7_tbl[0], SET_SET7_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_NO_OPT);
//@	}
//@[-11] 2014-11-13 削除(壬生) end

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
						
//@[-11] 2014-11-11 変更(壬生) start
//@	/// キー操作(2者択一)(A.1)を実行する
//@	set_key_alternative(&set_mod_work[SET_WORK_OFS_0],
//@						&dispsts.lcdset[SET_DSP_LEVEL2],
//@						&dispsts.lcdset[SET_DSP_LEVEL2]);
//@	///【エンターが押された場合】
//@	if (SW_ENTER == sw_data)
//@	{
//@		//// 変更選択状態をNOに設定
//@		set_chg_sts = NO;
//@	}
//@	
	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// メニューボタン
		case (ushort)SW_MENU:
			///// メニュー画面を表示
			dispsts.lcdset[SET_DSP_LEVEL3] = OFF;
			break;
		//// Enter
		case (ushort)SW_ENTER:
			///// メニュー画面を表示
			dispsts.lcdset[SET_DSP_LEVEL2] = OFF;
			dispsts.lcdset[SET_DSP_LEVEL3] = OFF;
			break;
		////その他
		default:
			///// 未処理
			break;
	}
//@[-11] 2014-11-11 変更(壬生) end
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: IDM_AL設定変更表示(IDM_AL)								
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.3.4													
  機能 			: IDM_ALの設定値変更を行う。								
  呼出し		: void set_idmal_mod_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_idmal_mod_dsp(void)
{
//@[B021] 2015-03-11 壬生(削除) start
//@	SET_USHORT_BIT 		al_sel;			///ローカルデータ： アラ－ム設定情
//@	/// アラ－ム設定情報を取得
//@	al_sel.data = d_set_mon.etr.etr5.al_sel;
//@[B021] 2015-03-11 壬生(削除) end
	///タイトル表示(SET:ALARM:IDM_AL)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ALARM,SET_S_C_IDMAL);
		
	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 3, 0, &set8_tbl[0], SET_SET8_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 4, &set8_tbl[0], SET_SET8_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
	}
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	/// キー操作(2者択一)(A.1)を実行する
	set_key_alternative(&set_mod_work[SET_WORK_OFS_0],
						&dispsts.lcdset[SET_DSP_LEVEL2],
						&dispsts.lcdset[SET_DSP_LEVEL3]);

	/// 【Enter かつ 設定値変更用ワーク[0]が1の場合】
	if ((SW_ENTER == sw_data) && (SET_ALARM_OFF == set_mod_work[SET_WORK_OFS_0]))
	{
//@[B021] 2015-03-11 壬生(削除) start
//@		////設定変更用ワーク[0]にアラーム設定情報のビット0を格納
//@		set_mod_work[SET_WORK_OFS_0] = (ulong)al_sel.bit.b0;
//@[B021] 2015-03-11 壬生(削除) end
		//// 変更許可画面へ移行
		dispsts.lcdset[SET_DSP_LEVEL3] = OFF;
		dispsts.lcdset[SET_DSP_LEVEL5] = ON;

		//// 変更選択状態をNOに設定
		set_chg_sts = NO;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: IDM_AL設定値変更表示(IDM_PU)								
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.3.5													
  機能 			: IDM_PUの設定値変更を行う。								
  呼出し		: void set_idmpu_mod_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_idmpu_mod_dsp(void)
{
	int					cnt;			///ローカルデータ： ループカウンタ
	const STR_DSP_TBL*	pIdmStrTbl;		///ローカルデータ： IDM_PU文字テーブルポインタ
	const NUM_DSP_TBL*	pIdmNumTbl;		///ローカルデータ： IDM_PU数値テーブルポインタ
	ulong				noWork[2];		///ローカルデータ： 数値表示用ワーク
	uchar				atrWork[2];		///ローカルデータ： イメージ反転表示用ワーク
	int					pos;			///ローカルデータ： ポジション(0:縦 1:横)

	//タイトル表示(SET:ALARM:IDM_AL)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ALARM,SET_S_C_IDMAL);

	///ポジションを横にセット
	pos = ON;
	///IDM文字テーブルにラベル単位テーブルを格納
	pIdmStrTbl	= set8_tbl_idm;
	///IDM数値テーブルにIDMPUテーブルを格納
	pIdmNumTbl	= set7_set8_num_tbl;
	
	///【表示方向が横以外】
	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
	{
		//// 縦表示
		pos = OFF;
		////IDM文字テーブルにIDMPUテーブルを格納
		pIdmStrTbl	= set8_tbl_idm;
	}

	///【ポジションが縦】
	if(pos == OFF)
	{
		//// 項目,単位表示
		////Loop 1 start
		for(cnt = 0; cnt < (SET_SET8_IDM_NUM - 2); ++cnt)
		{
			/////【カウンタが矢印を表示する値】
			if(cnt == 7)
			{
				//////上下矢印用に値を+4
				cnt += 4;
			}
			/////文字列セット(Z.100)を実行する
			str_set(pIdmStrTbl[cnt].crdnt[pos].page, pIdmStrTbl[cnt].crdnt[pos].colblk,
					pIdmStrTbl[cnt].str, pIdmStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
		}
		////Loop 1 end
	}
	///【その他】
	else
	{
		//// 項目,単位表示
		////Loop 2 start
		for(cnt = 0; cnt < (SET_SET8_IDM_NUM - 6); ++cnt)
		{
			/////文字列セット(Z.100)を実行する
			str_set(pIdmStrTbl[cnt].crdnt[pos].page, pIdmStrTbl[cnt].crdnt[pos].colblk,
					pIdmStrTbl[cnt].str, pIdmStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
		}
		////Loop 2 end
	}

//@[-11] 2014-11-13 変更 (壬生) start
//@	/// IDM_PU = 電流デマンド設定値 × 10
//@	noWork[0] = set_mod_work[SET_WORK_OFS_1] * 10;
//@	/// IDM_T = 電流デマンド時限設定 × 10
//@	noWork[1] = set_mod_work[SET_WORK_OFS_2] * 10;
	/// IDM_PU = 電流デマンド設定値
	noWork[0] = set_mod_work[SET_WORK_OFS_1];
	/// IDM_T = 電流デマンド時限設定
	noWork[1] = set_mod_work[SET_WORK_OFS_2];
//@[-11] 2014-11-13 変更 (壬生) end

	/// IDM_PUを反転表示に設定
	atrWork[0] = DIS_REVERSE;
	/// IDM_TIMEを通常表示に設定
	atrWork[1] = DIS_NORMAL;

	/// 数値表示
	for(cnt = 0; cnt < SET_NUM_SET7_SET8_NUM; ++cnt)
	{
		////表示数値セット()を実行する。
		set_val(pIdmNumTbl,cnt,pos,(long)noWork[cnt],atrWork[cnt]);
	}
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	/// キー操作(データステップ1)(A.5)を実行する
	set_key_1step(&dispsts.lcdset[SET_DSP_LEVEL3],
				  &dispsts.lcdset[SET_DSP_LEVEL4],
				  &set_mod_work[SET_WORK_OFS_1],
//@[B021] 2015-02-19 壬生(変更) start
//@				  SET_IDMPU_MIN, SET_IDMPU_MAX, SET_IDMPU_MIN, SET_IDMPU_MAX);
				  SET_IDMPU_MIN, SET_IDMPU_MAX, SET_IDMPU_MAX, SET_IDMPU_MIN);
//@[B021] 2015-02-19 壬生(変更) end
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: IDM_AL設定値変更表示(IDM_T)								
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.3.6													
  機能 			: IDM_Tの設定値変更を行う。									
  呼出し		: void set_idmt_dsp(void)									
  引数			: なし														
  戻り値		: なし														
  備考			:															
 ****************************************************************************/
void	set_idmt_dsp(void)
{
	int					cnt;			///ローカルデータ： ループカウンタ
	const STR_DSP_TBL*	pIdmStrTbl;		///ローカルデータ： IDM_T文字テーブルポインタ
	const NUM_DSP_TBL*	pIdmNumTbl;		///ローカルデータ： IDM_T数値テーブルポインタ
	ulong				noWork[2];		///ローカルデータ： 数値表示用ワーク
	uchar				atrWork[2];		///ローカルデータ： イメージ反転表示用ワーク
	int					pos;			///ローカルデータ： ポジション(0:縦 1:横)

	///タイトル表示(SET:ALARM:IDM_AL)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ALARM,SET_S_C_IDMAL);
	
	///ポジションを横にセット
	pos = ON;
	///IDM_T文字テーブルにラベル単位テーブルを格納
	pIdmStrTbl	= set8_tbl_idm;
	///IDM_T数値テーブルにIDM_Tテーブルを格納
	pIdmNumTbl	= set7_set8_num_tbl;
	///【表示方向が横以外】
	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
	{
		//// 縦表示
		pos = OFF;
	}
	
	///【ポジションが縦】
	if(pos == OFF)
	{
		//// 項目,単位表示
		////Loop 1 start
		for(cnt = 0; cnt < SET_SET8_IDM_NUM; ++cnt)
		{
			/////【カウンタが矢印を表示する値】
			if(cnt == 7)
			{
				//////左右矢印用に値を+6
				cnt += 6;
			}
			/////文字列セット(Z.100)を実行する
			str_set(pIdmStrTbl[cnt].crdnt[pos].page, pIdmStrTbl[cnt].crdnt[pos].colblk,
					pIdmStrTbl[cnt].str, pIdmStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
		}
	}
	///【その他】
	else
	{
		//// 項目,単位表示
		////Loop 2 start
		for(cnt = 0; cnt < (SET_SET8_IDM_NUM - 4); ++cnt)
		{
			/////【カウンタが矢印を表示する値】
			if(cnt == 7)
			{
				//上下矢印用に値を+2
				cnt += 2;
			}
			/////文字列セット(Z.100)を実行する
			str_set(pIdmStrTbl[cnt].crdnt[pos].page, pIdmStrTbl[cnt].crdnt[pos].colblk,
					pIdmStrTbl[cnt].str, pIdmStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
		}
	}

	/// IDM_PU = 電流デマンド設定値
	noWork[0] = set_mod_work[SET_WORK_OFS_1];
	/// IDM_T = 電流デマンド時限設定
	noWork[1] = set_mod_work[SET_WORK_OFS_2];
	/// IDM_PUを通常表示に設定
	atrWork[0] = DIS_NORMAL;
	/// IDM_Tを反転表示
	atrWork[1] = DIS_REVERSE;

	/// 数値表示
	///Loop 3 start
	for(cnt = 0; cnt < SET_NUM_SET7_SET8_NUM; ++cnt)
	{
		////表示数値セット()を実行する。
		set_val(pIdmNumTbl,cnt,pos,(long)noWork[cnt],atrWork[cnt]);
	}

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// Up
		case (ushort)SW_UP:
			///// 【IDM_Tが10minまで】
			if (SET_IDMT_BORDER > set_mod_work[SET_WORK_OFS_2])
			{
				//////設定変更用ワーク[2]+1
				set_mod_work[SET_WORK_OFS_2]++;
			}
			/////【その他】
			else
			{
				////// 【IDM_Tが10min以上】
				if (SET_IDMT_MAX > set_mod_work[SET_WORK_OFS_2])
				{
					//////設定変更用ワーク[2]+5
					set_mod_work[SET_WORK_OFS_2] += SET_IDMT_STEP_NUM;
				}
//@[B021] 2015-02-24 壬生(追加) start
				////// 【最大値】
				else if (SET_IDMT_MAX == set_mod_work[SET_WORK_OFS_2])
				{
					///////最小値に補正
					set_mod_work[SET_WORK_OFS_2] = SET_IDMT_MIN;
				}
//@[B021] 2015-02-24 壬生(追加) end
				////// 【最大値超過】
				if (SET_IDMT_MAX < set_mod_work[SET_WORK_OFS_2])
				{
					///////最大値に補正
					set_mod_work[SET_WORK_OFS_2] = SET_IDMT_MAX;
				}
			}
			break;
		//// Down
		case (ushort)SW_DOWN:
			///// 【IDM_Tが10minまで】
			if (SET_IDMT_BORDER < set_mod_work[SET_WORK_OFS_2])
			{
				//////設定変更用ワーク[2]-5
				set_mod_work[SET_WORK_OFS_2] -= SET_IDMT_STEP_NUM;
			}
			///// 【IDM_Tが1minまで】
			else if (SET_IDMT_MIN < set_mod_work[SET_WORK_OFS_2])
			{
				//////設定変更用ワーク[2]-1
				set_mod_work[SET_WORK_OFS_2]--;
			}
//@[B021] 2015-02-24 壬生(変更) start
//@			/////【その他】
//@			else
//@			{
//@				//////無処理
//@			}
			/////【その他】
			else
			{
				//////最大値に補正
				set_mod_work[SET_WORK_OFS_2] = SET_IDMT_MAX;
			}
			///// 【最小値超過】
			if (set_mod_work[SET_WORK_OFS_2] < SET_IDMT_MIN)
			{
				//////最小値に補正
				set_mod_work[SET_WORK_OFS_2] = SET_IDMT_MIN;
			}
//@[B021] 2015-02-24 壬生(変更) end
			break;
		//// メニューボタン
		case (ushort)SW_MENU:
			///// 親画面に戻る
			dispsts.lcdset[SET_DSP_LEVEL4] = OFF;
			break;
		//// Enter
		case (ushort)SW_ENTER:
			///// 子画面に移行
			dispsts.lcdset[SET_DSP_LEVEL5] = ON;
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
  ﾓｼﾞｭｰﾙ名		: IDM_AL変更許可表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.3.7													
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_idmal_permit_dsp(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_idmal_permit_dsp(void)
{
	SET_USHORT_BIT 		al_sel;			///ローカルデータ： アラ－ム設定情報(設定値モニタ)
	SET_USHORT_BIT 		*req_al_sel;	///ローカルデータ： アラ－ム設定情報(設定要求)

	/// アラ－ム設定情報を取得
	al_sel.data = d_set_mon.etr.etr5.al_sel;
	req_al_sel	= (SET_USHORT_BIT*)&d_set_req.etr.etr5.al_sel;

	///タイトル表示(SET:ALARM:IDM_AL)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ALARM,SET_S_C_IDMAL);
	
	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);

	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL5);

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	/// 【Enter かつ 変更選択状態がYESの場合】
	if ((SW_ENTER == sw_data) && (YES == set_chg_sts))
	{
		//// 【IMD_AL_ON_OFFが変更されている場合】
		if (set_mod_work[SET_WORK_OFS_0] != (ulong)al_sel.bit.b0)
		{
			////アラ－ム設定情報(要求：データ)にアラーム設定情報(モニタ：データ)を格納
			req_al_sel->data = al_sel.data;
			
			////アラ－ム設定情報(要求)のビット0に設定変更用ワーク[0]を格納
			req_al_sel->bit.b0 = set_mod_work[SET_WORK_OFS_0];
			////変更要求データ[ETR5]にアラーム設定情報 をセット
			d_set_req.etr.set_chg[SET_ETR_REQ_ETR5] |= SET_ETR5_AL_SEL;
			///// "Now Setting"画面表示時間設定
			///// 汎用タイマライト<LIB.4>を実行する
			LIB_com_tim_write_1ms(D_TIM_1MS_NOW_SETTING,COM_NOW_SETTING_DSP);
		}
		//// 【電流デマンド設定値が変更されている場合】
		if (set_mod_work[SET_WORK_OFS_1] != (ulong)d_set_mon.etr.etr5.ide_al_pu_set)
		{
			////設定変更要求データ(電流デマンド設定値)に設定変更用ワーク[1]を格納
			d_set_req.etr.etr5.ide_al_pu_set = (ushort)set_mod_work[SET_WORK_OFS_1];
			////変更要求データ[ETR5]に電流デマンド設定値をセット
			d_set_req.etr.set_chg[SET_ETR_REQ_ETR5] |= SET_ETR5_IDE;
			// "Now Setting"画面表示時間設定
			///// 汎用タイマライト<LIB.4>を実行する
			LIB_com_tim_write_1ms(D_TIM_1MS_NOW_SETTING,COM_NOW_SETTING_DSP);
		}
		////【電流デマンド時限設定が変更されている場合】
		if (set_mod_work[SET_WORK_OFS_2] != (ulong)d_set_mon.etr.etr5.t_ide)
		{
			////設定変更要求データ(電流デマンド時限設定)に設定変更用ワーク[2]を格納
			d_set_req.etr.etr5.t_ide = (ushort)set_mod_work[SET_WORK_OFS_2];
			/////変更要求データ[ETR5]に電流デマンド時限設定をセット
			d_set_req.etr.set_chg[SET_ETR_REQ_ETR5] |= SET_ETR5_IDET;
			///// "Now Setting"画面表示時間設定
			///// 汎用タイマライト<LIB.4>を実行する
			LIB_com_tim_write_1ms(D_TIM_1MS_NOW_SETTING,COM_NOW_SETTING_DSP);
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ILA_AL設定変更表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.3.8													
  機能 			: ILA_ALの設定値変更を行う。								
  呼出し		: void set_ilaal_mod_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_ilaal_mod_dsp(void)
{
	///タイトル表示(SET:ALARM:ILA_AL)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ALARM,SET_S_C_ILAAL);

	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 3, 0, &set9_tbl[0], SET_SET9_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 4, &set9_tbl[0], SET_SET9_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
	}
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	/// キー操作(2者択一)(A.1)を実行する
	set_key_alternative(&set_mod_work[SET_WORK_OFS_0],
						&dispsts.lcdset[SET_DSP_LEVEL2],
						&dispsts.lcdset[SET_DSP_LEVEL3]);

	///【エンターが押された場合】
	if (SW_ENTER == sw_data)
	{
		// 変更選択状態をNOに設定
		set_chg_sts = NO;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ILA_AL変更許可表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.3.9													
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_ilaal_permit_dsp(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_ilaal_permit_dsp(void)
{
	SET_USHORT_BIT 		al_sel;			///ローカルデータ： アラ－ム設定情報(設定値モニタ)
	SET_USHORT_BIT 		*req_al_sel;	///ローカルデータ： アラ－ム設定情報(設定要求)

	/// アラ－ム設定情報を取得
	al_sel.data = d_set_mon.etr.etr5.al_sel;
	req_al_sel	= (SET_USHORT_BIT*)&d_set_req.etr.etr5.al_sel;

	///タイトル表示(SET:ALARM:ILA_AL)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ALARM,SET_S_C_ILAAL);

	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL3);

	/// 【Enter かつ 変更選択状態がYESの場合】
	if ((SW_ENTER == sw_data) && (YES == set_chg_sts))
	{
		//// 【I_LAL(電流欠相アラーム)が変更されている場合】
		if (set_mod_work[SET_WORK_OFS_0] != (ulong)al_sel.bit.b2)
		{
			/////アラ－ム設定情報(要求：データ)にアラ－ム設定情報(モニタ：データ)を格納
			req_al_sel->data = al_sel.data;
			/////アラ－ム設定情報(要求)のビット2に設定変更用ワーク[0]を格納
			req_al_sel->bit.b2 = set_mod_work[SET_WORK_OFS_0];
			////変更要求データ[ETR5]にアラーム設定情報 をセット
			d_set_req.etr.set_chg[SET_ETR_REQ_ETR5] |= SET_ETR5_AL_SEL;
			///// "Now Setting"画面表示時間設定
			///// 汎用タイマライト<LIB.4>を実行する
			LIB_com_tim_write_1ms(D_TIM_1MS_NOW_SETTING,COM_NOW_SETTING_DSP);
		}
	}
}


/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: IUB_AL設定変更表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.3.10												
  機能 			: IUB_ALの設定値変更を行う。								
  呼出し		: void set_iubal_mod_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_iubal_mod_dsp(void)
{
	///タイトル表示(SET:ALARM:IUB_AL)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ALARM,SET_S_C_IUBAL);
	
	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 3, 0, &set10_tbl[0], SET_SET10_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 4, &set10_tbl[0], SET_SET10_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
	}
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	/// キー操作(2者択一)(A.1)を実行する
	set_key_alternative(&set_mod_work[SET_WORK_OFS_0],
						&dispsts.lcdset[SET_DSP_LEVEL2],
						&dispsts.lcdset[SET_DSP_LEVEL3]);

	///【エンターが押された場合】
	if (SW_ENTER == sw_data)
	{
		//// 変更選択状態をNOに設定
		set_chg_sts = NO;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: IUB_AL変更許可表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.3.11												
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_iubal_permit_dsp(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_iubal_permit_dsp(void)
{
	SET_USHORT_BIT 		al_sel;			///ローカルデータ： アラ－ム設定情報(設定値モニタ)
	SET_USHORT_BIT 		*req_al_sel;	///ローカルデータ： アラ－ム設定情報(設定要求)

	/// アラ－ム設定情報を取得
	al_sel.data = d_set_mon.etr.etr5.al_sel;
	req_al_sel	= (SET_USHORT_BIT*)&d_set_req.etr.etr5.al_sel;

	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);

	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL3);

	///タイトル表示(SET:ALARM:IUB_AL)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ALARM,SET_S_C_IUBAL);

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	/// 【Enter かつ 変更選択状態がYESの場合】
	if ((SW_ENTER == sw_data) && (YES == set_chg_sts))
	{
		//// 【IUB_AL_ON_OFFが変更されている場合】
		if (set_mod_work[SET_WORK_OFS_0] != (ulong)al_sel.bit.b1)
		{
			////アラ－ム設定情報(要求：データ)にアラーム設定情報(モニタ：データ)を格納
			req_al_sel->data = al_sel.data;

			////アラ－ム設定情報(要求)のビット1に設定変更用ワーク[0]を格納
			req_al_sel->bit.b1 = set_mod_work[SET_WORK_OFS_0];
			////変更要求データ[ETR5]に電流デマンド設定値をセット
			d_set_req.etr.set_chg[SET_ETR_REQ_ETR5] |= SET_ETR5_AL_SEL;
			///// "Now Setting"画面表示時間設定
			///// 汎用タイマライト<LIB.4>を実行する
			LIB_com_tim_write_1ms(D_TIM_1MS_NOW_SETTING,COM_NOW_SETTING_DSP);
		}
	}
}


/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: AL_Hold設定変更表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.3.12												
  機能 			: AL_Holdの設定値変更を行う。								
  呼出し		: void set_alhold_mod_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_alhold_mod_dsp(void)
{
	///タイトル表示(SET:ALARM:AL_HOLD)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ALARM,SET_S_C_ALHOLD);
	
	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 3, 0, &set12_tbl[0], SET_SET12_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 4, &set12_tbl[0], SET_SET12_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
	}
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
		
	/// キー操作(2者択一)(A.1)を実行する
	set_key_alternative(&set_mod_work[SET_WORK_OFS_0],
						&dispsts.lcdset[SET_DSP_LEVEL2],
						&dispsts.lcdset[SET_DSP_LEVEL3]);
						
	///【エンターが押された場合】
	if (SW_ENTER == sw_data)
	{
		//// 変更選択状態をNOに設定
		set_chg_sts = NO;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: AL_Hold変更許可表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.3.13												
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_alhold_permit_dsp(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_alhold_permit_dsp(void)
{
	///タイトル表示(SET:ALARM:AL_HOLD)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ALARM,SET_S_C_ALHOLD);

	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);

	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL3);

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	/// 【Enter かつ 変更選択状態がYESの場合】
	if ((SW_ENTER == sw_data) && (YES == set_chg_sts))
	{
		//// 【警報保持方式が更新されている場合】
		if (set_mod_work[SET_WORK_OFS_0] != (ulong)d_set_mon.mdu.alarm_type)
		{
			///// 【送信元情報(親局)が2(MDU)の場合】
			if (SA_MDU == d_in_com_inf.sa_inf)
			{
				////// 警報保持方式更新
				d_set_req.mdu.mdu1.alarm_type = (ushort)set_mod_work[SET_WORK_OFS_0];
				//////設定変更要求データ[MDU1]に 警報保持方式をセット
				d_set_req.mdu.set_chg[SET_MDU_REQ_MDU1] |= SET_MDU1_ALARM;
				////// "Now Setting"画面表示時間設定
				////// 汎用タイマライト<LIB.4>を実行する
				LIB_com_tim_write_1ms(D_TIM_1MS_NOW_SETTING,COM_NOW_SETTING_DSP);
			}
			/////【その他】
			else
			{
				////// 警報保持方式更新
				d_set_mon.mdu.alarm_type = (ushort)set_mod_work[SET_WORK_OFS_0];
				//////【警報保持方式が自己保持】
				if (d_set_mon.mdu.alarm_type == SELF_HOLD)
				{
					/////// 警報保持方式が自己保持の場合（自動リセット→自己保持に設定変更）
					/////// 表示制御(自己保持中の警報情報表示データ(警報データ1))に警報データ(警報データ1)をコピー
					dispcnt.hold_al_data.alarm1 = d_alarm_inf.alarm1;
					/////// 表示制御(自己保持中の警報情報表示データ(警報データ3))に警報データ(警報データ3)をコピー
					dispcnt.hold_al_data.alarm3 = d_alarm_inf.alarm3;
				}
			}
		}
	}
}


/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: EPAL設定変更表示(EPAL)									
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.3.14												
  機能 			: EPALの設定値変更を行う。									
  呼出し		: void set_epal_mod_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_epal_mod_dsp(void)
{
	///タイトル表示(SET:ALARM:EPAL)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ALARM,SET_S_C_EPAL);

	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 3, 0, &set11_tbl[0], SET_SET11_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 4, &set11_tbl[0], SET_SET11_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
	}
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
			
	/// キー操作(2者択一)(A.1)を実行する
	set_key_alternative(&set_mod_work[SET_WORK_OFS_0],
						&dispsts.lcdset[SET_DSP_LEVEL2],
						&dispsts.lcdset[SET_DSP_LEVEL3]);

	/// 【Enter かつ 設定値変更用ワーク[0]が1の場合】
	if ((SW_ENTER == sw_data) && (EPAL_OFF == set_mod_work[SET_WORK_OFS_0]))
	{
		//// 変更許可画面へ移行
		dispsts.lcdset[SET_DSP_LEVEL3] = OFF;
		dispsts.lcdset[SET_DSP_LEVEL5] = ON;
		//// 変更選択状態をNOに設定
		set_chg_sts = NO;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: EPAL設定値変更表示(EPAL_PU)								
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.3.15												
  機能 			: EPAL_PUの設定値変更を行う。								
  呼出し		: void set_epalpu_mod_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_epalpu_mod_dsp(void)
{
	int					cnt;			///ローカルデータ： ループカウンタ
	const STR_DSP_TBL*	pEpalStrTbl;	///ローカルデータ： EPAL_PU文字テーブルポインタ
	const NUM_DSP_TBL*	pEpalNumTbl;	///ローカルデータ： EPAL_PU数値テーブルポインタ
	uchar				atrWork[2];		///ローカルデータ： イメージ反転表示用ワーク
	int					pos;			///ローカルデータ： ポジション(0:縦 1:横)

	///タイトル表示(SET:ALARM:EPAL)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ALARM,SET_S_C_EPAL);

	///ポジションを横にセット
	pos = ON;
	///EPAL_PU数値テーブルに EPALテーブルを格納
	pEpalNumTbl	= set11_num_tbl;
	///EPAL_PU文字テーブルにラベル単位テーブルを格納
	pEpalStrTbl	= set11_tbl_epal;
	
	///【表示方向が横以外】
	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
	{
		//// 縦表示
		pos = OFF;
	}

	///【ポジションが縦】
	if(pos == OFF)
	{
		//// 項目,単位表示
		////Loop 1 start
		for(cnt = 0; cnt < (SET_SET11_EPAL_NUM - 2); ++cnt)
		{
			/////【カウンタが矢印を表示する値】
			if(cnt == 5)
			{
				//////上下矢印用に値を+4
				cnt += 4;
			}
			/////文字列セット(Z.100)を実行する
			str_set(pEpalStrTbl[cnt].crdnt[pos].page, pEpalStrTbl[cnt].crdnt[pos].colblk,
					pEpalStrTbl[cnt].str, pEpalStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
		}
		////Loop 1 end
	}
	///【その他】
	else
	{
		//// 項目,単位表示
		//// Loop 2 start
		for(cnt = 0; cnt < (SET_SET11_EPAL_NUM - 6); ++cnt)
		{
			/////文字列セット(Z.100)を実行する
			str_set(pEpalStrTbl[cnt].crdnt[pos].page, pEpalStrTbl[cnt].crdnt[pos].colblk,
					pEpalStrTbl[cnt].str, pEpalStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
		}
		////Loop 2 end
	}

	/// IDM_PUを反転表示に設定
	atrWork[0] = DIS_REVERSE;
	/// IDM_Tを通常表示に設定
	atrWork[1] = DIS_NORMAL;
	/// 数値表示
	///Loop 3 start
	for(cnt = 0; cnt < SET_NUM_SET11_NUM; ++cnt)
	{
		////表示数値セット()を実行する。
		set_val(pEpalNumTbl,cnt,pos,(long)set_mod_work[SET_WORK_OFS_1 + cnt],atrWork[cnt]);
	}
	///Loop 3 end
	
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// Up
		case (ushort)SW_UP:	
			/////【 EPAL_PUが20mAまで】
			if (SET_EPALPU_BORDER1 > set_mod_work[SET_WORK_OFS_1])
			{
				//////設定変更用ワーク[1]+5
				set_mod_work[SET_WORK_OFS_1] += SET_EPALPU_STEP1_NUM;
			}
			/////【その他】
			else
			{
				////// 【EPAL_PUが100mAまで】
				if (SET_EPALPU_BORDER2 > set_mod_work[SET_WORK_OFS_1])
				{
					///////設定変更用ワーク[1]+10
					set_mod_work[SET_WORK_OFS_1] += SET_EPALPU_STEP2_NUM;
				}
				//////【その他】
				else
				{
					///////【 EPAL_PUが100mA以上】
					if (SET_EPALPU_MAX > set_mod_work[SET_WORK_OFS_1])
					{
						///////設定変更用ワーク[1]+100
						set_mod_work[SET_WORK_OFS_1] += SET_EPALPU_STEP3_NUM;
					}
//@[B021] 2015-02-23 壬生(追加) start
					/////// 【最大値】
					else if (SET_EPALPU_MAX == set_mod_work[SET_WORK_OFS_1])
					{
						////////最小値に補正
						set_mod_work[SET_WORK_OFS_1] = SET_EPALPU_MIN;
					}
//@[B021] 2015-02-23 壬生(追加) end
					/////// 【最大値超過】
					if (SET_EPALPU_MAX < set_mod_work[SET_WORK_OFS_1])
					{
						////////最大値に補正
						set_mod_work[SET_WORK_OFS_1] = SET_EPALPU_MAX;
					}
				}
			}
			break;
		//// Down
		case (ushort)SW_DOWN:
			///// 【EPAL_PUが100mAまで】
			if (SET_EPALPU_BORDER2 < set_mod_work[SET_WORK_OFS_1])
			{
				//////設定変更用ワーク[1]-100
				set_mod_work[SET_WORK_OFS_1] -= SET_EPALPU_STEP3_NUM;
			}
			///// 【EPAL_PUが20mAまで】
			else if (SET_EPALPU_BORDER1 < set_mod_work[SET_WORK_OFS_1])
			{
				//////設定変更用ワーク[1]-10
				set_mod_work[SET_WORK_OFS_1] -= SET_EPALPU_STEP2_NUM;
			}
			///// 【EPAL_PUが5mAまで】
			else if (SET_EPALPU_MIN < set_mod_work[SET_WORK_OFS_1])
			{
				//////設定変更用ワーク[1]-5
				set_mod_work[SET_WORK_OFS_1] -= SET_EPALPU_STEP1_NUM;
			}
			//////【その他】
			else
			{
//@[B021] 2015-02-23 壬生(追加) start
				//////最大値に補正
				set_mod_work[SET_WORK_OFS_1] = SET_EPALPU_MAX;
//@[B021] 2015-02-23 壬生(追加) end
			}
			/////【 最小値未満】
			if (SET_EPALPU_MIN > set_mod_work[SET_WORK_OFS_1])
			{
				//////最小値に補正
				set_mod_work[SET_WORK_OFS_1] = SET_EPALPU_STEP1_NUM;
			}
			break;
		//// メニューボタン
		case (ushort)SW_MENU:
			///// 親画面に戻る
			dispsts.lcdset[SET_DSP_LEVEL3] = OFF;
			break;
		//// Enter
		case (ushort)SW_ENTER:
			///// 子画面に移行
			dispsts.lcdset[SET_DSP_LEVEL4] = ON;
			break;
		////その他
		default :
			///// 未処理
			break;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: EPAL設定値変更表示(EPAL_T)								
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.3.16												
  機能 			: EPAL_Tの設定値変更を行う。								
  呼出し		: void set_epalt_mod_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_epalt_mod_dsp(void)
{
	int					cnt;			///ローカルデータ： ループカウンタ
	const STR_DSP_TBL*	pEpalStrTbl;	///ローカルデータ： EPAL_T文字テーブルポインタ
	const NUM_DSP_TBL*	pEpalNumTbl;	///ローカルデータ： EPAL_T数値テーブルポインタ
	uchar				atrWork[2];		///ローカルデータ： イメージ反転表示用ワーク
	int					pos;			///ローカルデータ： ポジション(0:縦 1:横)

	///タイトル表示(SET:ALARM:EPAL)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ALARM,SET_S_C_EPAL);

	///ポジションを横にセット
	pos = ON;
	///EPAL_T数値テーブルにEPAL_Tテーブルを格納
	pEpalNumTbl	= set11_num_tbl;
	///EPAL_T文字テーブルにラベル単位テーブルを格納
	pEpalStrTbl	= set11_tbl_epal;
	
	///【表示方向が横以外】
	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
	{
		//// 縦表示
		pos = OFF;
	}

	///【ポジションが縦】
	if(pos == OFF)
	{
		//// 項目,単位表示
		////Loop 1 start
		for(cnt = 0; cnt < SET_SET11_EPAL_NUM; ++cnt)
		{
			/////【カウンタが矢印を表示する値】
			if(cnt == 5)
			{
				//////上下矢印用に値を+6
				cnt += 6;
			}
			/////文字列セット(Z.100)を実行する
			str_set(pEpalStrTbl[cnt].crdnt[pos].page, pEpalStrTbl[cnt].crdnt[pos].colblk,
				pEpalStrTbl[cnt].str, pEpalStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
		}
		////Loop 1 end
	}
	///【その他】
	else
	{
		//// 項目,単位表示
		////Loop 2 start
		for(cnt = 0; cnt < (SET_SET11_EPAL_NUM - 4); ++cnt)
		{
			/////【カウンタが矢印を表示する値】
			if(cnt == 5)
			{
				///////左右矢印用に値を+2
				cnt += 2;
			}
			/////文字列セット(Z.100)を実行する
			str_set(pEpalStrTbl[cnt].crdnt[pos].page, pEpalStrTbl[cnt].crdnt[pos].colblk,
				pEpalStrTbl[cnt].str, pEpalStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
		}
		////Loop 2 end
	}

	/// IDM_Tを通常表示に設定
	atrWork[0] = DIS_NORMAL;
	/// IDM_Tを反転表示に設定
	atrWork[1] = DIS_REVERSE;
	
	/// 数値表示
	///Loop 3 start
	for(cnt = 0; cnt < SET_NUM_SET11_NUM; ++cnt)
	{
		////表示数値セット()を実行する。
		set_val(pEpalNumTbl,cnt,pos,(long)set_mod_work[SET_WORK_OFS_1 + cnt],atrWork[cnt]);
	}
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// Up
		case (ushort)SW_UP:
			//// 【最小値未満の場合】
			if (SET_EPALT_BORDER > set_mod_work[SET_WORK_OFS_2])
			{
				//////最小値を設定する
				set_mod_work[SET_WORK_OFS_2] = SET_EPALT_BORDER;
			}
			/////【その他】
			else
			{
				////// 【EPAL_Tが10.0s以上】
				if (SET_EPALT_MAX > set_mod_work[SET_WORK_OFS_2])
				{
					///////設定変更用ワーク[2]+10
					set_mod_work[SET_WORK_OFS_2] += SET_EPALT_STEP_NUM;
				}
//@[B021] 2015-02-24 壬生(追加) start
				////// 【最大値】
				else if (SET_EPALT_MAX == set_mod_work[SET_WORK_OFS_2])
				{
					///////最大値に補正
					set_mod_work[SET_WORK_OFS_2] = SET_EPALT_BORDER;
				}
//@[B021] 2015-02-24 壬生(追加) end
				////// 【最大値超過】
				if (SET_EPALT_MAX < set_mod_work[SET_WORK_OFS_2])
				{
					///////最大値に補正
					set_mod_work[SET_WORK_OFS_2] = SET_EPALT_MAX;
				}
			}
			break;
		//// Down
		case (ushort)SW_DOWN:
			///// 【EPAL_Tが10.0sまで】
			if (SET_EPALT_BORDER < set_mod_work[SET_WORK_OFS_2])
			{
				//////設定変更用ワーク[2]-10
				set_mod_work[SET_WORK_OFS_2] -= SET_EPALT_STEP_NUM;
			}
			/////【その他】
			else
			{
//@[B021] 2015-02-24 壬生(変更) start
//@				//////無処理
				//////最大値に補正
				set_mod_work[SET_WORK_OFS_2] = SET_EPALT_MAX;
//@[B021] 2015-02-24 壬生(変更) end
			}
			break;
		//// メニューボタン
		case (ushort)SW_MENU:
			///// 親画面に戻る
			dispsts.lcdset[SET_DSP_LEVEL4] = OFF;
			break;
		//// Enter
		case (ushort)SW_ENTER:
			///// 子画面に移行
			dispsts.lcdset[SET_DSP_LEVEL5] = ON;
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
  ﾓｼﾞｭｰﾙ名		: EPAL変更許可表示											
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.3.17												
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_epal_permit_dsp(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_epal_permit_dsp(void)
{
	SET_USHORT_BIT 		al_sel;			///ローカルデータ： アラ－ム設定情報(設定値モニタ)
	SET_USHORT_BIT 		*req_al_sel;	///ローカルデータ： アラ－ム設定情報(設定要求)

	/// アラ－ム設定情報を取得
	al_sel.data = d_set_mon.etr.etr5.al_sel;
	req_al_sel	= (SET_USHORT_BIT*)&d_set_req.etr.etr5.al_sel;

	///タイトル表示(SET:AKARM:EPAL)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ALARM,SET_S_C_EPAL);

	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);

	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL5);
	
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	/// 【Enter かつ 変更選択状態がYESの場合】
	if ((SW_ENTER == sw_data) && (YES == set_chg_sts))
	{
		//// 【EPAL_ON_OFFが変更されている場合】
		if (set_mod_work[SET_WORK_OFS_0] != (ulong)al_sel.bit.b8)
		{
			////アラ－ム設定情報(要求：データ)にアラーム設定情報(モニタ：データ)を格納
			req_al_sel->data = al_sel.data;
			
			////アラ－ム設定情報(要求)のビット8に設定変更用ワーク[0]を格納
			req_al_sel->bit.b8 = set_mod_work[SET_WORK_OFS_0];
			////変更要求データ[ETR5]にアラーム設定情報 をセット
			d_set_req.etr.set_chg[SET_ETR_REQ_ETR5] |= SET_ETR5_AL_SEL;
			// "Now Setting"画面表示時間設定
			///// 汎用タイマライト<LIB.4>を実行する
			LIB_com_tim_write_1ms(D_TIM_1MS_NOW_SETTING,COM_NOW_SETTING_DSP);
		}
		//// 【EPAL感度電流が変更されている場合】
		if (set_mod_work[SET_WORK_OFS_1] != (ulong)d_set_mon.etr.etr5.ie_pal)
		{
			////設定変更要求データ(EPAL感度電流)に設定変更用ワーク[1]を格納
			d_set_req.etr.etr5.ie_pal = (ushort)set_mod_work[SET_WORK_OFS_1];
			////変更要求データ[ETR5]にEPAL感度電流 をセット
			d_set_req.etr.set_chg[SET_ETR_REQ_ETR5] |= SET_ETR5_EPAL;
			// "Now Setting"画面表示時間設定
			///// 汎用タイマライト<LIB.4>を実行する
			LIB_com_tim_write_1ms(D_TIM_1MS_NOW_SETTING,COM_NOW_SETTING_DSP);
		}
		//// 【EPAL動作時間が変更されている場合】
		if (set_mod_work[SET_WORK_OFS_2] != (ulong)d_set_mon.etr.etr5.te_pal)
		{
			////設定変更要求データ(EPAL動作時間)に設定変更用ワーク[2]を格納
			d_set_req.etr.etr5.te_pal = (ushort)set_mod_work[SET_WORK_OFS_2];
			/////変更要求データ[ETR5]にEPAL動作時間をセット
			d_set_req.etr.set_chg[SET_ETR_REQ_ETR5] |= SET_ETR5_TEPAL;
			///// "Now Setting"画面表示時間設定
			///// 汎用タイマライト<LIB.4>を実行する
			LIB_com_tim_write_1ms(D_TIM_1MS_NOW_SETTING,COM_NOW_SETTING_DSP);
		}
	}
}

