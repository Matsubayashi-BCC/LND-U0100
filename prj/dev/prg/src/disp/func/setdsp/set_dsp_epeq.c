/****************************************************************/
/*																*/
/*	機種名		：電子式遮断器用MDU「計測表示ユニット」部		*/
/*				：												*/
/*	ファイル名	：set_dsp_epeq.c								*/
/*	処理名		：設定表示プログラム(電力量設定)				*/
/*																*/
/*	作成日		：2015-02-09 三並								*/
/*																*/
/*	改定[-]		：2015-02-09 三並,壬生	 						*/
/*	改定[B]		：2015-03-11 三並,壬生	 						*/
/*																*/
/****************************************************************/
/********************************************************************/
/*	＜改定履歴＞													*/
/*	[-]：シス仕(LND-B1016、LND-B1016-A)対応							*/
/*	[-10] 流用元からの変更(表示機能)								*/
/*	[-11] シス仕改定A対応											*/
/*		(表示機能、[A3][A11][A12][A13][A14][A15][A17][A19][A20][A24])*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[B]：シス仕(LND-B1016-B)対応									*/
/*	[B021] : 表示サイクリック(スクロール)対応						*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[D]：シス仕(LND-B1016-D)対応									*/
/*	[D039] ：電力量(回生)で以下の条件が一致する場合に計測を行う		*/
/*				・アンペアフレームが400AF以上						*/
/*				・遮断器種別がNF									*/
/*																	*/
/********************************************************************/

/********************************************************************/
/*                  インクルードファイル部                        	*/
/********************************************************************/
#include	"set_dsp.h"

/********************************************************************/
/*      			外部関数宣言部                                  */
/********************************************************************/
//@ [D039] 2016-07-19 削除(三並)start
//@//@[-10][-11] 2014-10-29 追加(三並) start
//@extern	uchar	check_master_format_pnl(void);		// フォーマット判定処理(パネルカット)<COM.PNL.4>
//@//@[-10][-11] 2014-10-29 追加(三並) end
//@ [D039] 2016-07-19 削除(三並)end

/********************************************************************/
/*                  内部関数宣言部  （プロトタイプ宣言）            */
/********************************************************************/
		void	set_epeq_dsp(void);					// EP/EQ表示							<1.1.3.6>
static	void	set_epeq_menu_dsp(void);			// EP/EQメニュー表示					<1.1.3.6.1>
static	void	set_ep_mod_dsp(void);				// EP/Wh設定値変更表示					<1.1.3.6.2>
static	void	set_ep_permit_dsp(void);			// EP/Wh変更許可表示					<1.1.3.6.3>
static	void	set_epreg_mod_dsp(void);			// EP/REG_Wh設定値変更表示				<1.1.3.6.4>
static	void	set_epreg_permit_dsp(void);			// EP/REG_Wh変更許可表示				<1.1.3.6.5>
static	void	set_eq_mod_dsp(void);				// EQ/varh設定値変更表示				<1.1.3.6.6>
static	void	set_eq_permit_dsp(void);			// EQ/varh変更許可表示					<1.1.3.6.7>
static	void	set_sw_epeq(void);					// 電力量サイクリック処理				<1.1.3.6.8>
/********************************************************************/
/*					モジュール間共通データ							*/
/*					変数宣言部(設定表示機能共通)					*/
/********************************************************************/
/********************************************************************/
/*					テーブル宣言部									*/
/********************************************************************/
//----------------------
// 【MENU-8】
//----------------------
#define			SET_MENU8_NUM		(3)
static const uchar *menu8_tbl[SET_MENU8_NUM] = {
		SET_R_C_EP,			// "EP/Wh"
		SET_R_C_EPREG,		// "EP/REG_Wh"		
		SET_R_C_EQ			// "EQ/varh"	
};
//@ [D039] 2016-09-02 追加(三並)start
//----------------------
// 【MENU-8-1】
//----------------------
#define			SET_MENU8_1_NUM		(2)
static const uchar *menu8_1_tbl[SET_MENU8_1_NUM] = {
		SET_R_C_EP,			// "EP/Wh"
		SET_R_C_EQ			// "EQ/varh"	
};
//@ [D039] 2016-09-02 追加(三並)end
//----------------------
// SET-6,SET-17共通
//----------------------
//CT定格電流(250A以下)
static const NUM_DSP_TBL	set_below250a_num_tbl = {
	//	座標(縦),				座標(横),				小数点位置,	表示桁数,	文字種別,	ゼロサプレス
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
		{{6,		4},			{3,			1}},		1,			6,			FONT6,		NO		// 数値(電力量/無効電力量)
};
static const NUM_DSP_TBL	set_below250a_chg_num_tbl[SET_WH_VARH_OFS_NUM] = {
	//	座標(縦),				座標(横),				小数点位置,	表示桁数,	文字種別,	ゼロサプレス
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{0,		4},			{3,			7}},		0,			1,			FONT6,		NO	},	// 数値(1桁目)
	{	{{2,		4},			{3,			5}},		0,			1,			FONT6,		NO	},	// 数値(2桁目)
	{	{{3,		4},			{3,			4}},		0,			1,			FONT6,		NO	},	// 数値(3桁目)
	{	{{4,		4},			{3,			3}},		0,			1,			FONT6,		NO	},	// 数値(4桁目)
	{	{{5,		4},			{3,			2}},		0,			1,			FONT6,		NO	},	// 数値(5桁目)
	{	{{6,		4},			{3,			1}},		0,			1,			FONT6,		NO	}	// 数値(6桁目)
};
//CT定格電流(400A以上)
static const NUM_DSP_TBL	set_over250a_num_tbl = {
	//	座標(縦),				座標(横),				小数点位置,	表示桁数,	文字種別,	ゼロサプレス
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
		{{6,		4},			{3,			1}},		0,			6,			FONT6,		NO			// 数値(電力量/無効電力量)
};
static const NUM_DSP_TBL	set_over250a_chg_num_tbl[SET_WH_VARH_OFS_NUM] = {
	//	座標(縦),				座標(横),				小数点位置,	表示桁数,	文字種別,	ゼロサプレス
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ

	{	{{1,		4},			{3,			6}},		0,			1,			FONT6,		NO	},	// 数値(1桁目)
	{	{{2,		4},			{3,			5}},		0,			1,			FONT6,		NO	},	// 数値(2桁目)
	{	{{3,		4},			{3,			4}},		0,			1,			FONT6,		NO	},	// 数値(3桁目)
	{	{{4,		4},			{3,			3}},		0,			1,			FONT6,		NO	},	// 数値(4桁目)
	{	{{5,		4},			{3,			2}},		0,			1,			FONT6,		NO	},	// 数値(5桁目)
	{	{{6,		4},			{3,			1}},		0,			1,			FONT6,		NO	}	// 数値(6桁目)
};

// 電力量/無効電力量増減値テーブル
static const ulong			set_wh_step_tbl[SET_WH_VARH_OFS_NUM] = {
	1, 10, 100, 1000, 10000, 100000
};

//----------------------
// SET-6
//----------------------
#define		SET_SET6_NUM			(4)
static const STR_DSP_TBL	set6_tbl[SET_SET6_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{0,		6},			{4,			 8}},		SET_S_C_ARROW,		HANC,		0	},	// "→"
	{	{{5,		6},			{5,			 3}},		SET_S_C_UNIT_KWH,	HANC,		0	},	// "[kWh]"
	{	{{0,		4},			{3,			 0}},		SET_S_C_UP,			HANC,		0	},	// "Λ"
	{	{{0,		5},			{4,			 0}},		SET_S_C_DOWN,		HANC,		0	}	// "Ｖ"
};
static const STR_DSP_TBL	set6_tbl2[SET_SET6_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{0,		6},			{4,			 8}},		SET_S_C_ARROW,		HANC,		0	},	// "→"
	{	{{5,		6},			{5,			 3}},		SET_S_C_UNIT_KWH,	HANC,		0	},	// "[kWh]"
	{	{{7,		4},			{3,			 0}},		SET_S_C_RIGHT,		HANC,		0	},	// ">"
	{	{{7,		5},			{4,			 0}},		SET_S_C_LEFT,		HANC,		0	}	// "<"
};
//@[-11] 2014-11-14 追加 (壬生) start
#define		SET_OLD_FORMAT_NUM			(2)
static const STR_DSP_TBL	old_format_tbl[SET_OLD_FORMAT_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{5,		6},			{5,			3}},		SET_S_C_UNIT_KWH,	HANC,		0	},	// "[kWh]"
	{	{{6,		4},			{3,			1}},		SET_R_C_NO_ADD,		FONT6,		0	}	// "---"
};
//@[-11] 2014-11-14 追加 (壬生) end
//----------------------
// SET-17
//----------------------
#define		SET_SET17_NUM			(6)
static const STR_DSP_TBL	set17_tbl[SET_SET17_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{0,		6},			{4,			 8}},		SET_S_C_ARROW,		HANC,		0	},	// "→"
	{	{{5,		6},			{5,			 3}},		SET_S_C_LBRACKET,	HANC,		0	},	// "["
	{	{{1,		6},			{5,			 7}},		SET_S_C_RBRACKET,	HANC,		0	},	// "]"
	{	{{0,		4},			{3,			 0}},		SET_S_C_UP,			HANC,		0	},	// "Λ"
	{	{{0,		5},			{4,			 0}},		SET_S_C_DOWN,		HANC,		0	},	// "Ｖ"
	{	{{4,		6},			{5,			 4}},		SET_S_C_UNIT_KVARH,	HANC,		0	}	// "kvarh"
};
static const STR_DSP_TBL	set17_tbl2[SET_SET17_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{0,		6},			{4,			 8}},		SET_S_C_ARROW,		HANC,		0	},	// "→"
	{	{{5,		6},			{5,			 3}},		SET_S_C_LBRACKET,	HANC,		0	},	// "["
	{	{{1,		6},			{5,			 7}},		SET_S_C_RBRACKET,	HANC,		0	},	// "]"
	{	{{7,		4},			{3,			 0}},		SET_S_C_RIGHT,		HANC,		0	},	// ">"
	{	{{7,		5},			{4,			 0}},		SET_S_C_LEFT,		HANC,		0	},	// "<"
	{	{{4,		6},			{5,			 4}},		SET_S_C_UNIT_KVARH,	HANC,		0	}	// "kvarh"
};

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: EP/EQ表示													
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.6													
  機能 			: EP/EQ設定の表示および設定を行う。							
  呼出し		: void set_epeq_dsp(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_epeq_dsp(void)
{
//@ [D039] 2016-09-02 追加(三並)start
	uchar		list_pos_offset = 0;	///ローカルデータ：リスト選択(補正用)(初期値：0)
//@ [D039] 2016-09-02 追加(三並)end
	///【計測値表示以外[2]が0(非表示)の場合】
	if (OFF == dispsts.lcdset[SET_DSP_LEVEL2])
	{
		//// EP/EQメニュー表示(1.1.3.6.1)を実行する
		set_epeq_menu_dsp();
	}
	///【その他】
	else
	{
//@ [D039] 2016-09-02 追加(三並)start
//@		////【計測値表示以外[1]チェック】
//@		switch(dispsts.lcdset[SET_DSP_LEVEL1])
		////【電力量(回生)表示なし且つ項目選択位置(計測値表示以外[1])がEP/RegWhの場合】
		if ( ( chk_REGWh_disp_onoff() == DISP_NG ) && ( dispsts.lcdset[SET_DSP_LEVEL1] == SET_DSP_SET_EPREG ) )
		{
			//※EP/RegWh非表示により、EQ/varhに補正する。
			////リスト選択(補正用)へEQ/varhを格納する。
			list_pos_offset = SET_DSP_SET_EQ;
		}
		else
		{
			////リスト選択(補正用)へ項目選択位置(計測値表示以外[1])を格納する。
			list_pos_offset = dispsts.lcdset[SET_DSP_LEVEL1];
		}
		////【リスト選択(補正用)チェック】
		switch(list_pos_offset)
//@ [D039] 2016-09-02 追加(三並)end
		{
			///// EP/Wh
			case (uchar)SET_DSP_SET_EP:
				//////【計測値表示以外[3]がON】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
					/////// EP/Wh変更許可表示(1.1.3.6.3)を実行する
					set_ep_permit_dsp();
				}
				/////【その他】
				else
				{
					/////// EP/Wh設定値変更表示(1.1.3.6.2)を実行する
					set_ep_mod_dsp();
				}
				break;
			///// EP/RegWh
			case (uchar)SET_DSP_SET_EPREG:
				//////【計測値表示以外[3]がON】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
					/////// EP/RegWh変更許可表示(1.1.3.6.5)を実行する
					set_epreg_permit_dsp();
				}
				/////【その他】
				else
				{
					/////// EP/RegWh設定値変更表示(1.1.3.6.4)を実行する
					set_epreg_mod_dsp();
				}
				break;
			///// EQ/varh
			case (uchar)SET_DSP_SET_EQ:
				//////【計測値表示以外[3]がON】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
					/////// EQ/varh変更許可表示(1.1.3.6.7)を実行する
					set_eq_permit_dsp();
				}
				/////【その他】
				else
				{
					/////// EQ/varh設定値変更表示(1.1.3.6.6)を実行する
					set_eq_mod_dsp();
				}
				break;
			////その他
			default :
				////// 未処理
				break;
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: EP/EQメニュー表示											
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.6.1													
  機能 			: EP/EQメニューの表示を行う。								
  呼出し		: void set_epeq_menu_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_epeq_menu_dsp(void)
{
	int					cnt;				///ローカルデータ： ループカウンタ
	ulong				noWork = 0;			///ローカルデータ： 数値表示用ワーク
//@ [D039] 2016-09-02 追加(三並)start
	uchar				REGWh_disp_onoff;	///ローカルデータ： 電力量回生表示有無
	uchar				list_pos_offset = 0;	///ローカルデータ：リスト選択(補正用)(初期値：0)

	///電力量(回生)表示有無チェック関数を実行し電力量回生表示有無を取得する。
	REGWh_disp_onoff = chk_REGWh_disp_onoff();
//@ [D039] 2016-09-02 追加(三並)end
	///タイトル表示(SET/EPEQ/_)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x03,SET_S_C_SET,SET_S_C_EPEQ,NULL);
	
	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
//@ [D039] 2016-09-02 追加(三並)start
	//※[D039] 電力量(回生)表示有無によりリスト操作を変更する。
		////【電力量(回生)表示なしの場合】
		if ( REGWh_disp_onoff == DISP_NG)
		{
			/////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
			lcd_disp_pdmenu( 0, 10, &menu8_1_tbl[0], SET_MENU8_1_NUM, dispsts.lcdset[SET_DSP_LEVEL1]-1, NULL, lcd_set.lcd1.directin, 0);
		}
		////【電力量(回生)表示ありの場合】
		else
		{
//@ [D039] 2016-09-02 追加(三並)end
			/////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
			lcd_disp_pdmenu( 0, 10, &menu8_tbl[0], SET_MENU8_NUM, dispsts.lcdset[SET_DSP_LEVEL1]-1, NULL, lcd_set.lcd1.directin, 0);
//@ [D039] 2016-09-02 追加(三並)start
		}
//@ [D039] 2016-09-02 追加(三並)end
	}
	///【その他】
	else
	{
//@ [D039] 2016-09-02 追加(三並)start
	//※[D039] 電力量(回生)表示有無によりリスト操作を変更する。
		////【電力量(回生)表示なしの場合】
		if( REGWh_disp_onoff == DISP_NG)
		{
			/////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
			lcd_disp_pdmenu( 5, 3, &menu8_1_tbl[0], SET_MENU8_1_NUM, dispsts.lcdset[SET_DSP_LEVEL1]-1, NULL, lcd_set.lcd1.directin, 0);
		}
		////【電力量(回生)表示ありの場合】
		else
		{
//@ [D039] 2016-09-02 追加(三並)end
			/////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
			lcd_disp_pdmenu( 5, 3, &menu8_tbl[0], SET_MENU8_NUM, dispsts.lcdset[SET_DSP_LEVEL1]-1, NULL, lcd_set.lcd1.directin, 0);
//@ [D039] 2016-09-02 追加(三並)start
		}
//@ [D039] 2016-09-02 追加(三並)end
	}
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

//@ [D039] 2016-09-02 追加(三並)start
	//※[D039] 電力量(回生)表示有無によりリスト操作を変更する。
	///【電力量(回生)表示なしの場合】
	if( REGWh_disp_onoff == DISP_NG)
	{
		//※電力量(回生)表示無し時は、2要素とする。
		//※SET_DSP_SET_EPREG(2)を使用。
		//// キー操作(メニュー)(A.7)を実行する
		set_key_menu(&dispsts.lcdset[SET_DSP_LEVEL1],
					 &dispsts.lcdset[SET_DSP_LEVEL2],
					 SET_DSP_SET_EP, SET_DSP_SET_EPREG,
					 SET_DSP_SET_EPREG, SET_DSP_SET_EP);
	}
	////【電力量(回生)表示ありの場合】
	else
	{
//@ [D039] 2016-09-02 追加(三並)end
		//// キー操作(メニュー)(A.7)を実行する
		set_key_menu(&dispsts.lcdset[SET_DSP_LEVEL1],
					 &dispsts.lcdset[SET_DSP_LEVEL2],
//@[B021] 2015-02-19 壬生(変更) start
//@				 SET_DSP_SET_EP, SET_DSP_SET_EQ,
//@				 SET_DSP_SET_EP, SET_DSP_SET_EQ);
				 SET_DSP_SET_EP, SET_DSP_SET_EQ,
				 SET_DSP_SET_EQ, SET_DSP_SET_EP);
//@[B021] 2015-02-19 壬生(変更) end
//@ [D039] 2016-09-02 追加(三並)start
	}
//@ [D039] 2016-09-02 追加(三並)end
//@ [D039] 2016-09-02 変更(三並)start
//@	////【計測値表示以外[1]チェック】
//@	switch(dispsts.lcdset[SET_DSP_LEVEL1])
	///【電力量(回生)表示なし且つ項目選択位置(計測値表示以外[1])がEP/RegWhの場合】
	if ( ( REGWh_disp_onoff == DISP_NG ) && ( dispsts.lcdset[SET_DSP_LEVEL1] == SET_DSP_SET_EPREG ) )
	{
		//※EP/RegWh非表示により、EQ/varhに補正する。
		////リスト選択(補正用)へEQ/varhを格納する。
		list_pos_offset = SET_DSP_SET_EQ;
	}
	else
	{
		////リスト選択(補正用)へ項目選択位置(計測値表示以外[1])を格納する。
		list_pos_offset = dispsts.lcdset[SET_DSP_LEVEL1];
	}

	///【リスト選択(補正用)チェック】
	switch(list_pos_offset)
//@ [D039] 2016-09-02 変更(三並)end
	{
		////1番目
		case (uchar)SET_DSP_SET_EP:
			/////【CT定格電流が250A以下の場合】
			if (CT_RATIO_250A >= d_set_mon.etr.etr1.ict)
			{
				//////数値表示用ワークに(電力量現在値/100000)を格納
				noWork		= (ulong)(d_meter.mdu.wh_data / SET_ROUND_DWN_5POINT);
			}
			/////【その他】
			else
			{
				//////数値表示用ワークに(電力量現在値/1000000)を格納
				noWork		= (ulong)(d_meter.mdu.wh_data / SET_ROUND_DWN_6POINT);
			}
			break;
		////2番目
		case (uchar)SET_DSP_SET_EPREG:
//@[-11]2014-11-14 追加(壬生) start
//@ [D039] 2016-09-02 変更(三並)start
//@			/////【内部通信が旧フォーマットの場合】
//@			if(check_master_format_pnl() == OFF)
			/////【電力量(回生)表示なしの場合】
			if( REGWh_disp_onoff == DISP_NG)
//@ [D039] 2016-09-02 変更(三並)end
			{
				//////数値表示用ワークを0クリア
				noWork = 0;
			}
			/////【電力量(回生)表示ありの場合】
			else
			{
//@[-11]2014-11-14 追加(壬生) end
				//////【CT定格電流が250A以下の場合】
				if (CT_RATIO_250A >= d_set_mon.etr.etr1.ict)
				{
					///////数値表示用ワークに(電力量(回生)現在値/100000)を格納
					noWork		= (ulong)(d_meter.mdu.ext.val.regwh_data / SET_ROUND_DWN_5POINT);
				}
				//////【その他】
				else
				{
					///////数値表示用ワークに(電力量(回生)現在値/1000000)を格納
					noWork		= (ulong)(d_meter.mdu.ext.val.regwh_data / SET_ROUND_DWN_6POINT);
				}
//@[-11]2014-11-14 追加(壬生) start
			}
//@[-11]2014-11-14 追加(壬生) end
			break;
		////3番目
		case (uchar)SET_DSP_SET_EQ:
			/////【CT定格電流が250A以下の場合】
			if (CT_RATIO_250A >= d_set_mon.etr.etr1.ict)
			{
				////// 無効電力量現在値 ÷ 100000
				noWork	= (ulong)(d_meter.mdu.varh_data / SET_ROUND_DWN_5POINT);
			}
			/////【その他】
			else
			{
				////// 無効電力量現在値 ÷ 1000000
				noWork	= (ulong)(d_meter.mdu.varh_data / SET_ROUND_DWN_6POINT);
			}
			break;
		////その他
		default:
			//////無処理
			break;
	}

	///【エンターが押された場合】
	if (SW_ENTER == sw_data)
	{
		//// 変換後の電力量をワークに設定
		set_mod_work[SET_WORK_OFS_0] = noWork;
		////Loop 1 start
		for(cnt = SET_WH_VARH_OFS_0; cnt < SET_WH_VARH_OFS_NUM; ++cnt)
		{
			//// EP/EQ設定値変更用ワークに1桁づつ格納
			set_epeq_mod_work[cnt] = (uchar)(noWork % SET_ROUND_DWN_1POINT);
			noWork /= SET_ROUND_DWN_1POINT;
		}
		////Loop 1 end
		//// 設定変更桁を1桁目に設定
		set_chg_figure = SET_WH_VARH_OFS_5;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: EP/Wh設定値変更表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.6.2													
  機能 			: EP/Whの設定値変更を行う。									
  呼出し		: void set_ep_mod_dsp(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_ep_mod_dsp(void)
{
	int					cnt;			///ローカルデータ： ループカウンタ
	const STR_DSP_TBL*	pEpStrTbl;		///ローカルデータ： EP文字テーブルポインタ
	const NUM_DSP_TBL*	pEpNumTbl;		///ローカルデータ： EP数値テーブルポインタ
	const NUM_DSP_TBL*	pEpChgNumTbl;	///ローカルデータ： EP変更数値テーブルポインタ
	int					pos;			///ローカルデータ： ポジション(0:縦 1:横)

	///タイトル表示(SET/EPEQ/Wh)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_EPEQ,SET_S_C_EP);

	///ポジションを横にセット
	pos = ON;
	///EP文字テーブルにラベル単位テーブルを格納
	pEpStrTbl	= set6_tbl;
	///【表示方向が横以外】
	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
	{
		//// 縦表示
		pos = OFF;
		////EP文字テーブルにラベル単位テーブル(EP縦)を格納
		pEpStrTbl	= set6_tbl2;
	}

	/// 設定項目名,単位表示
	///Loop 1 start
	for(cnt = 0; cnt < SET_SET6_NUM; ++cnt)
	{
		////文字列セット(Z.100)を実行する
		str_set(pEpStrTbl[cnt].crdnt[pos].page, pEpStrTbl[cnt].crdnt[pos].colblk,
				pEpStrTbl[cnt].str, pEpStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
	}
	///Loop 1 end

	///【CT定格電流が250A以下の場合】
	if (CT_RATIO_250A >= d_set_mon.etr.etr1.ict)
	{
		////EP数値テーブルにEPテーブルを格納
		pEpNumTbl		= &set_below250a_num_tbl;
		////EP変更数値テーブルに変更数値テーブルを格納
		pEpChgNumTbl	= set_below250a_chg_num_tbl;
	}

	///【その他】
	else
	{
		////EP数値テーブルにEPテーブル(250A超え)を格納
		pEpNumTbl		= &set_over250a_num_tbl;
		////EP変更数値テーブルに変更数値テーブル(250A超え)を格納
		pEpChgNumTbl	= set_over250a_chg_num_tbl;
	}
	
	/// 電力量表示
	///表示数値セット()を実行する。
	set_val(pEpNumTbl,0,pos,(long)set_mod_work[SET_WORK_OFS_0],DIS_NORMAL);
	
	/// 変更対象桁表示
	///表示数値セット()を実行する。
	set_val(pEpChgNumTbl,set_chg_figure,pos,(long)set_epeq_mod_work[set_chg_figure],DIS_REVERSE);
	
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// Up
		case (ushort)SW_UP:
//@[B021] 2015-03-11 壬生(変更) start
//@			///// 【変更桁が9未満の場合】
//@			if(SET_WH_1P_MAX > set_epeq_mod_work[set_chg_figure])
//@			{
//@				////// 変更桁を更新
//@				set_epeq_mod_work[set_chg_figure]++;
//@				set_mod_work[SET_WORK_OFS_0] += set_wh_step_tbl[set_chg_figure];
//@			}
//@			break;
//@		//// Down
//@		case (ushort)SW_DOWN:
//@			///// 【変更桁が0超過の場合】
//@			if(SET_WH_1P_MIN < set_epeq_mod_work[set_chg_figure])
//@			{
//@				////// 変更桁を更新
//@				set_epeq_mod_work[set_chg_figure]--;
//@				set_mod_work[SET_WORK_OFS_0] -= set_wh_step_tbl[set_chg_figure];
//@			}
		//// Down
		case (ushort)SW_DOWN:
			/////電力量サイクリック処理()を実行する。
			set_sw_epeq();
//@[B021] 2015-03-11 壬生(変更) end
			break;
		//// メニューボタン
		case (ushort)SW_MENU:
			///// 【変更桁が最小桁の場合】
			if (SET_WH_VARH_OFS_5 <= set_chg_figure)
			{
				////// 親画面へ移行
				dispsts.lcdset[SET_DSP_LEVEL2] = OFF;
			}
			/////【その他】
			else
			{
				////// 変更桁を1桁上位へ
				set_chg_figure++;
			}
			break;
		//// Enter
		case (ushort)SW_ENTER:
			////// 【変更桁が最小桁の場合】
			if (SET_WH_VARH_OFS_0 >= set_chg_figure)
			{
				////// 次画面へ移行
				dispsts.lcdset[SET_DSP_LEVEL3] = ON;
				////// 変更選択状態をNOに設定
				set_chg_sts = NO;
			}
			/////【その他】
			else
			{
				////// 変更桁を1桁下位へ
				set_chg_figure--;
			}
			break;
		////その他
		default :
			////// 未処理
			break;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: EP/Wh変更許可表示											
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.6.3													
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_ep_permit_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_ep_permit_dsp(void)
{
	ulong		chkWk;			///ローカルデータ： 設定変更チェック用ワーク
	ullong		setWk;			///ローカルデータ： 設定値変換用ワーク

	///タイトル表示(SET/EPEQ/Wh)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_EPEQ,SET_S_C_EP);
	
	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);

	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL3);

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	/// 【Enter かつ 変更選択状態がYESの場合】
	if ((SW_ENTER == sw_data) && (YES == set_chg_sts))
	{
		//// 【CT定格電流が250A以下の場合】
		if (CT_RATIO_250A >= d_set_mon.etr.etr1.ict)
		{
			///// 電力量現在値 ÷ 100000
			chkWk	= (ulong)(d_meter.mdu.wh_data / SET_ROUND_DWN_5POINT);
			///// 電力量現在値(設定値) × 100000
			setWk	= (ullong)set_mod_work[SET_WORK_OFS_0] * SET_ROUND_DWN_5POINT;
		}
		////【その他】
		else
		{
			///// 電力量現在値 ÷ 1000000
			chkWk	= (ulong)(d_meter.mdu.wh_data / SET_ROUND_DWN_6POINT);
			///// 電力量現在値(設定値) × 1000000
			setWk	= (ullong)set_mod_work[SET_WORK_OFS_0] * SET_ROUND_DWN_6POINT;
		}
		///// 【電力量現在値が更新されている場合】
		if (set_mod_work[SET_WORK_OFS_0] != chkWk)
		{
			/////MDU設定変更要求(電力量セット)に設定値変更用ワークを格納
			d_set_req.mdu.mdu2.wh_data = setWk;
			/////MDU設定変更要求データ[MDU2]に電力量セットをセット
			d_set_req.mdu.set_chg[SET_MDU_REQ_MDU2] |= SET_MDU2_WH_DATA;
			///// "Now Setting"画面表示時間設定
			///// 汎用タイマライト<LIB.4>を実行する
			LIB_com_tim_write_1ms(D_TIM_1MS_NOW_SETTING,COM_NOW_SETTING_DSP);
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: EP/REG_Wh設定値変更表示									
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.6.4													
  機能 			: EP/REGWhの設定値変更を行う。								
  呼出し		: void set_epreg_mod_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_epreg_mod_dsp(void)
{
	int					cnt;			///ローカルデータ： ループカウンタ
	const STR_DSP_TBL*	pEpStrTbl;		///ローカルデータ： EP文字テーブルポインタ
	const NUM_DSP_TBL*	pEpNumTbl;		///ローカルデータ： EP数値テーブルポインタ
	const NUM_DSP_TBL*	pEpChgNumTbl;	///ローカルデータ： EP変更数値テーブルポインタ
	int					pos;			///ローカルデータ： ポジション(0:縦 1:横)

	///タイトル表示(SET:Wh/varh:REG_Wh)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_EPEQ,SET_S_C_EPREG);
	
	///ポジションを横にセット
	pos = ON;
	///EP文字テーブルにラベル数値テーブルを格納
	pEpStrTbl	= set6_tbl;
	///【表示方向が横以外】
	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
	{
		//// 縦表示
		pos = OFF;
		////EP文字テーブルにラベル数値テーブルを格納
		pEpStrTbl	= set6_tbl2;
	}
	
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

//@[-11] 2014-11-14 追加 (壬生) start
//@ [D039] 2016-07-19 変更(香川)start
//@	///【内部通信が旧フォーマットの場合】
//@	if(check_master_format_pnl() == OFF)
	///【電力量(回生)表示ありでない場合】
	if (chk_REGWh_disp_onoff() != DISP_OK)
//@ [D039] 2016-07-19 変更(香川)end
	{
		////EP文字テーブルにラベル数値テーブルを格納
		pEpStrTbl	= old_format_tbl;
		
		////Loop 1 start
		for(cnt = 0; cnt < SET_OLD_FORMAT_NUM; ++cnt)
		{
			/////文字列セット(Z.100)を実行する
			str_set(pEpStrTbl[cnt].crdnt[pos].page, pEpStrTbl[cnt].crdnt[pos].colblk,
					pEpStrTbl[cnt].str, pEpStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
		}
		////Loop 1 end
		
		///【スイッチ押下チェック】
		switch(sw_data)
		{
			//// Enter
			case (ushort)SW_ENTER:
			//// メニューボタン
			case (ushort)SW_MENU:
				////// 親画面へ移行
				dispsts.lcdset[SET_DSP_LEVEL2] = OFF;
				break;
			////その他
			default :
				///// 未処理
				break;
		}
	}
	else
	{
//@[-11] 2014-11-14 追加 (壬生) end
		//// 設定項目名,単位表示
		////Loop 2 start
		for(cnt = 0; cnt < SET_SET6_NUM; ++cnt)
		{
			/////文字列セット(Z.100)を実行する
			str_set(pEpStrTbl[cnt].crdnt[pos].page, pEpStrTbl[cnt].crdnt[pos].colblk,
					pEpStrTbl[cnt].str, pEpStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
		}
		////Loop 2 end
		//// 【CT定格電流が250A以下の場合】
		if (CT_RATIO_250A >= d_set_mon.etr.etr1.ict)
		{
			/////EP数値テーブルにEPテーブルを格納
			pEpNumTbl		= &set_below250a_num_tbl;
			/////EP変更数値テーブルに変更数値テーブルを格納
			pEpChgNumTbl	= set_below250a_chg_num_tbl;
		}
		////【その他】
		else
		{
			/////EP数値テーブルにEPテーブル(250A超え)を格納
			pEpNumTbl		= &set_over250a_num_tbl;
			/////EP変更数値テーブルに変更数値テーブル(250A超え)を格納
			pEpChgNumTbl	= set_over250a_chg_num_tbl;
		}
		//// 電力量表示
		////表示数値セット()を実行する。
		set_val(pEpNumTbl,0,pos,(long)set_mod_work[SET_WORK_OFS_0],DIS_NORMAL);
		
		//// 変更対象桁表示
		////表示数値セット()を実行する。
		set_val(pEpChgNumTbl,set_chg_figure,pos,(long)set_epeq_mod_work[set_chg_figure],DIS_REVERSE);

		///【スイッチ押下チェック】
		switch(sw_data)
		{
			///// Up
			case (ushort)SW_UP:
//@[B021] 2015-03-11 壬生(変更) start
//@				////// 【変更桁が9未満の場合】
//@				if(SET_WH_1P_MAX > set_epeq_mod_work[set_chg_figure])
//@				{
//@					/////// 変更桁を更新
//@					set_epeq_mod_work[set_chg_figure]++;
//@					set_mod_work[SET_WORK_OFS_0] += set_wh_step_tbl[set_chg_figure];
//@				}
//@				break;
//@			///// Down
//@			case (ushort)SW_DOWN:
//@				////// 【変更桁が0超過の場合】
//@				if(SET_WH_1P_MIN < set_epeq_mod_work[set_chg_figure])
//@				{
//@					/////// 変更桁を更新
//@					set_epeq_mod_work[set_chg_figure]--;
//@					set_mod_work[SET_WORK_OFS_0] -= set_wh_step_tbl[set_chg_figure];
//@				}
			///// Down
			case (ushort)SW_DOWN:
				//////電力量サイクリック処理()を実行する。
				set_sw_epeq();
//@[B021] 2015-03-11 壬生(変更) end
				break;
			///// メニューボタン
			case (ushort)SW_MENU:
				////// 【変更桁が最小桁の場合】
				if (SET_WH_VARH_OFS_5 <= set_chg_figure)
				{
					/////// 親画面へ移行
					dispsts.lcdset[SET_DSP_LEVEL2] = OFF;
				}
				//////【その他】
				else
				{
					/////// 変更桁を1桁上位へ
					set_chg_figure++;
				}
				break;
			///// Enter
			case (ushort)SW_ENTER:
				////// 【変更桁が最小桁の場合】
				if (SET_WH_VARH_OFS_0 >= set_chg_figure)
				{
					/////// 次画面へ移行
					dispsts.lcdset[SET_DSP_LEVEL3] = ON;
					/////// 変更選択状態をNOに設定
					set_chg_sts = NO;
				}
				//////【その他】
				else
				{
					/////// 変更桁を1桁下位へ
					set_chg_figure--;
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
  ﾓｼﾞｭｰﾙ名		: EP/REG_Wh変更許可表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.6.5													
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_epreg_permit_dsp(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_epreg_permit_dsp(void)
{
	ulong		chkWk;			///ローカルデータ： 設定変更チェック用ワーク
	ullong		setWk;			///ローカルデータ： 設定値変換用ワーク

	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);

	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL3);
	
	///タイトル表示(SET:Wh/varh:REG_Wh)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_EPEQ,SET_S_C_EPREG);

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	/// 【Enter かつ 変更選択状態がYESの場合】
	if ((SW_ENTER == sw_data) && (YES == set_chg_sts))
	{
		//// 【CT定格電流が250A以下の場合】
		if (CT_RATIO_250A >= d_set_mon.etr.etr1.ict)
		{
			///// 電力量(回生)現在値 ÷ 100000
			chkWk	= (ulong)(d_meter.mdu.ext.val.regwh_data / SET_ROUND_DWN_5POINT);
			///// 電力量現在値(設定値) × 100000
			setWk	= (ullong)set_mod_work[SET_WORK_OFS_0] * SET_ROUND_DWN_5POINT;
		}
		////【その他】
		else
		{
			///// 電力量(回生)現在値 ÷ 1000000
			chkWk	= (ulong)(d_meter.mdu.ext.val.regwh_data / SET_ROUND_DWN_6POINT);
			///// 電力量現在値(設定値) × 1000000
			setWk	= (ullong)set_mod_work[SET_WORK_OFS_0] * SET_ROUND_DWN_6POINT;
		}
		//// 電力量現在値が更新されている場合
		if (set_mod_work[SET_WORK_OFS_0] != chkWk)
		{
			/////MDU設定変更要求(電力量(回生)セット)に設定値変更用ワークを格納
			d_set_req.mdu.mdu2.regwh_data = setWk;
			d_set_req.mdu.set_chg[SET_MDU_REQ_MDU2] |= SET_MDU2_REG_WH_DATA;
			///// "Now Setting"画面表示時間設定
			///// 汎用タイマライト<LIB.4>を実行する
			LIB_com_tim_write_1ms(D_TIM_1MS_NOW_SETTING,COM_NOW_SETTING_DSP);
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: EQ/varh設定値変更表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.6.6													
  機能 			: EQ/varhの設定値変更を行う。								
  呼出し		: void set_eq_mod_dsp(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_eq_mod_dsp(void)
{
	int					cnt;			///ローカルデータ： ループカウンタ
	const STR_DSP_TBL*	pEqStrTbl;		///ローカルデータ： EQ文字テーブルポインタ
	const NUM_DSP_TBL*	pEqNumTbl;		///ローカルデータ： EQ数値テーブルポインタ
	const NUM_DSP_TBL*	pEqChgNumTbl;	///ローカルデータ： EQ変更数値テーブルポインタ
	int					pos;			///ローカルデータ： ポジション(0:縦 1:横)

	///ポジションを横にセット
	pos = ON;
	///EQ文字テーブルにラベル単位テーブルを格納
	pEqStrTbl	= set17_tbl;
	///【表示方向が横以外】
	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
	{
		//// 縦表示
		pos = OFF;
		////EQ文字テーブルにラベル単位テーブル(縦)を格納
		pEqStrTbl	= set17_tbl2;
	}
	
	/// 設定項目名,単位表示
	///Loop 1 start
	for(cnt = 0; cnt < SET_SET17_NUM; ++cnt)
	{
		//// 単位表示
		if(cnt == 5)
		{
			///// フォントデータ７セット
			font7_str_set(pEqStrTbl[cnt].crdnt[pos].page, pEqStrTbl[cnt].crdnt[pos].colblk,
							pEqStrTbl[cnt].str, (uchar)lcd_set.lcd1.directin, DIS_NORMAL, 0);
			break;
		}
		////文字列セット(Z.100)を実行する
		str_set(pEqStrTbl[cnt].crdnt[pos].page, pEqStrTbl[cnt].crdnt[pos].colblk,
				pEqStrTbl[cnt].str, pEqStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
	}
	///Loop 1 end

	//// 【CT定格電流が250A以下の場合】
	if (CT_RATIO_250A >= d_set_mon.etr.etr1.ict)
	{
		/////EQ数値テーブルにEQテーブルを格納
		pEqNumTbl		= &set_below250a_num_tbl;
		/////EQ変更数値テーブルに変更数値テーブルを格納
		pEqChgNumTbl	= set_below250a_chg_num_tbl;
	}
	////【その他】
	else
	{
		/////EQ数値テーブルにEQテーブル(250A超え)を格納
		pEqNumTbl		= &set_over250a_num_tbl;
		/////EQ変更数値テーブルに変更数値テーブル(250A超え)を格納
		pEqChgNumTbl	= set_over250a_chg_num_tbl;
	}
	//// 無効電力量表示
	///表示数値セット()を実行する。
	set_val(pEqNumTbl,0,pos,(long)set_mod_work[SET_WORK_OFS_0],DIS_NORMAL);

	//// 変更対象桁表示
	///表示数値セット()を実行する。
	set_val(pEqChgNumTbl,set_chg_figure,pos,(long)set_epeq_mod_work[set_chg_figure],DIS_REVERSE);

	////タイトル表示(SET:Wh/varh:varh)
	////設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_EPEQ,SET_S_C_EQ);

	////リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	////【スイッチ押下チェック】
	switch(sw_data)
	{
		///// Up
		case (ushort)SW_UP:
//@[B021] 2015-03-11 壬生(変更) start
//@			////// 【変更桁が9未満の場合】
//@			if(SET_WH_1P_MAX > set_epeq_mod_work[set_chg_figure])
//@			{
//@				/////// 変更桁を更新
//@				set_epeq_mod_work[set_chg_figure]++;
//@				set_mod_work[SET_WORK_OFS_0] += set_wh_step_tbl[set_chg_figure];
//@			}
//@			break;
//@		///// Down
//@		case (ushort)SW_DOWN:
//@			////// 【変更桁が0超過の場合】
//@			if(SET_WH_1P_MIN < set_epeq_mod_work[set_chg_figure])
//@			{
//@				/////// 変更桁を更新
//@				set_epeq_mod_work[set_chg_figure]--;
//@				set_mod_work[SET_WORK_OFS_0] -= set_wh_step_tbl[set_chg_figure];
//@			}
		//// Down
		case (ushort)SW_DOWN:
			/////電力量サイクリック処理()を実行する。
			set_sw_epeq();
//@[B021] 2015-03-11 壬生(変更) end
			break;
		///// メニューボタン
		case (ushort)SW_MENU:
			////// 【変更桁が最小桁の場合】
			if (SET_WH_VARH_OFS_5 <= set_chg_figure)
			{
				/////// 親画面へ移行
				dispsts.lcdset[SET_DSP_LEVEL2] = OFF;
			}
			//////【その他】
			else
			{
				/////// 変更桁を1桁上位へ
				set_chg_figure++;
			}
			break;
		///// Enter
		case (ushort)SW_ENTER:
			////// 【変更桁が最小桁の場合】
			if (SET_WH_VARH_OFS_0 >= set_chg_figure)
			{
				/////// 次画面へ移行
				dispsts.lcdset[SET_DSP_LEVEL3] = ON;
				/////// 変更選択状態をNOに設定
				set_chg_sts = NO;
			}
			//////【その他】
			else
			{
				/////// 変更桁を1桁下位へ
				set_chg_figure--;
			}
			break;
		/////その他
		default :
			////// 未処理
			break;
	
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: EQ/varh変更許可表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.6.7													
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_eq_permit_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_eq_permit_dsp(void)
{
	ulong		chkWk;			///ローカルデータ： 設定変更チェック用ワーク
	ullong		setWk;			///ローカルデータ： 設定値変換用ワーク

	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);

	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL3);

	///タイトル表示(SET:Wh/varh:varh)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_EPEQ,SET_S_C_EQ);

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	/// 【Enter かつ 変更選択状態がYESの場合】
	if ((SW_ENTER == sw_data) && (YES == set_chg_sts))
	{
		//// 【CT定格電流が250A以下の場合】
		if (CT_RATIO_250A >= d_set_mon.etr.etr1.ict)
		{
			///// 無効電力量現在値 ÷ 100000
			chkWk	= (ulong)(d_meter.mdu.varh_data / SET_ROUND_DWN_5POINT);
			///// 無効電力量現在値(設定値) × 100000
			setWk	= (ullong)set_mod_work[SET_WORK_OFS_0] * SET_ROUND_DWN_5POINT;
		}
		////【その他】
		else
		{
			///// 無効電力量現在値 ÷ 1000000
			chkWk	= (ulong)(d_meter.mdu.varh_data / SET_ROUND_DWN_6POINT);
			///// 無効電力量現在値(設定値) × 1000000
			setWk	= (ullong)set_mod_work[SET_WORK_OFS_0] * SET_ROUND_DWN_6POINT;
		}
		//// 【電力量現在値が更新されている場合】
		if (set_mod_work[SET_WORK_OFS_0] != chkWk)
		{
			/////MDU設定変更要求(無効電力量セット)に設定値変更用ワークを格納
			d_set_req.mdu.mdu2.varh_data = setWk;
			/////MDU設定変更要求データ[MDU2]に無効電力量セットをセット
			d_set_req.mdu.set_chg[SET_MDU_REQ_MDU2] |= SET_MDU2_VARH_DATA;
			///// "Now Setting"画面表示時間設定
			///// 汎用タイマライト<LIB.4>を実行する
			LIB_com_tim_write_1ms(D_TIM_1MS_NOW_SETTING,COM_NOW_SETTING_DSP);
		}
	}
}

//@[B021] 2015-03-11 壬生(追加) start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 電力量サイクリック処理									
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.6.8													
  機能 			: 電力量設定時のサイクリック処理を行う。					
  呼出し		: void set_sw_epeq(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_sw_epeq(void)
{
	///【スイッチがUP押下】
	if(sw_data == SW_UP)
	{
		//// 【変更桁が9未満の場合】
		if(SET_WH_1P_MAX > set_epeq_mod_work[set_chg_figure])
		{
			///// 変更桁を更新
			set_epeq_mod_work[set_chg_figure]++;
			set_mod_work[SET_WORK_OFS_0] += set_wh_step_tbl[set_chg_figure];
		}
		////【その他】
		else
		{
			///// 変更桁を更新
			set_epeq_mod_work[set_chg_figure] = 0;
			set_mod_work[SET_WORK_OFS_0] -= (9 * set_wh_step_tbl[set_chg_figure]);
		}
	}
	///【スイッチがDOWN押下】
	else
	{
		//// 【変更桁が0超過の場合】
		if(SET_WH_1P_MIN < set_epeq_mod_work[set_chg_figure])
		{
			///// 変更桁を更新
			set_epeq_mod_work[set_chg_figure]--;
			set_mod_work[SET_WORK_OFS_0] -= set_wh_step_tbl[set_chg_figure];
		}
		////【その他】
		else
		{
			///// 変更桁を更新
			set_epeq_mod_work[set_chg_figure] = 9;
			set_mod_work[SET_WORK_OFS_0] += (9 * set_wh_step_tbl[set_chg_figure]);
		}
	}
}
//@[B021] 2015-03-11 壬生(追加) end
