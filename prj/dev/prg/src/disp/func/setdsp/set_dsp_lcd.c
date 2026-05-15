/****************************************************************/
/*																*/
/*	機種名		：電子式遮断器用MDU「計測表示ユニット」部		*/
/*				：												*/
/*	ファイル名	：set_dsp_lcd.c									*/
/*	処理名		：設定表示プログラム(LCD設定)					*/
/*																*/
/*	作成日		：2015-02-09 三並								*/
/*																*/
/*	改定[-]		：2015-02-09 三並		 						*/
/*	改定[A]		：2015-02-09 三並,壬生	 						*/
/*	改定[B]		：2015-02-20 三並								*/
/*	改定[D]		：2016-06-09 正岡								*/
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
/*	[A106] 次ページ記号が表示されない不具合修正						*/
/*		   [障害通知書番号：NS00218]								*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[B]：シス仕(LND-B1016-B)対応									*/
/*	[B021] : 表示サイクリック(スクロール)対応						*/
/*	[B031] ：縦横表示仕様変更										*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[D]：シス仕(LND-B1016-D)対応									*/
/*	[D003] ：メインメニュー画面等の設定画面にて						*/
/*			 MENU長押し(2秒)すると計測画面に移行する処理の追加		*/
/*	[D006] ：LCDの反転表示機能を追加								*/
/*	[D017] ：ﾒﾆｭｰ等のﾘｽﾄ表示の際に、1 頁で表示できる項目数を変更	*/
/*	[D033] ：警報バックライト設定を追加								*/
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
		void	set_lcd_dsp(void);					// LCD表示								<1.1.3.4>
static	void	set_lcd_menu_dsp(void);				// LCDメニュー表示						<1.1.3.4.1>
static	void	set_lcdbl_mod_dsp(void);			// LCD-BL設定変更表示					<1.1.3.4.2>
static	void	set_lcdbl_permit_dsp(void);			// LCD-BL変更許可表示					<1.1.3.4.3>
static	void	set_contrast_mod_dsp(void);			// Contrast設定変更表示					<1.1.3.4.4>
static	void	set_contrast_permit_dsp(void);		// Contrast変更許可表示					<1.1.3.4.5>
static	void	set_directin_mod_dsp(void);			// Directin設定変更表示					<1.1.3.4.6>
static	void	set_directin_permit_dsp(void);		// Directin変更許可表示					<1.1.3.4.7>
static	void	set_brt_w_mod_dsp(void);			// BRT_W設定変更表示					<1.1.3.4.8>
static	void	set_brt_w_permit_dsp(void);			// BRT_W変更許可表示					<1.1.3.4.9>
static	void	set_brt_r_mod_dsp(void);			// BRT_R設定変更表示					<1.1.3.4.10>
static	void	set_brt_r_permit_dsp(void);			// BRT_R変更許可表示					<1.1.3.4.11>
//@ [D006] 2016-06-09 追加(正岡) start
static	void	set_rev_bw_mod_dsp(void);			// REV_B/W設定変更表示					<1.1.3.4.12>
static	void	set_rev_bw_permit_dsp(void);		// REV_B/W変更許可表示					<1.1.3.4.13>
//@ [D006] 2016-06-09 追加(正岡) end
//@ [D033] 2016-07-19 追加(三並) start
static	void	set_al_bl_mod_dsp(void);			// AL_BL設定変更表示					<1.1.3.4.14>
static	void	set_al_bl_permit_dsp(void);			// AL_BL変更許可表示					<1.1.3.4.15>
//@ [D033] 2016-07-19 追加(三並) end
/********************************************************************/
/*					モジュール間共通データ							*/
/*					変数宣言部(設定表示機能共通)					*/
/********************************************************************/

/********************************************************************/
/*					テーブル宣言部									*/
/********************************************************************/
//----------------------
// 【MENU-7】
//----------------------
//@ [D006] 2016-06-09 変更(正岡) start
//@#define			SET_MENU7_NUM		(5)
//@ [D033] 2016-07-19 変更(三並) start
//@#define			SET_MENU7_NUM		(6)
#define			SET_MENU7_NUM		(7)
//@ [D033] 2016-07-19 変更(三並) end
//@ [D006] 2016-06-09 変更(正岡) end
#define			SET_MENU7_N_NUM		(2)
static const uchar *menu7_tbl[SET_MENU7_NUM] = {
		SET_S_C_LCDBL,			// " BACK_L  "	
		SET_S_C_CONTRAST,		// " CTRST   "
		SET_S_C_BRT_W,			// " BRT_W   "
		SET_S_C_BRT_R,			// " BRT_R   "
		SET_S_C_VIEW,			// " VIEW    "
//@ [D006] 2016-06-09 追加(正岡) start
		SET_S_C_REV_BW			// " REV_B/W "
//@ [D006] 2016-06-09 追加(正岡) end
//@ [D033] 2016-07-19 追加(三並) start
		,SET_S_C_AL_BL			// " AL_BL   "
//@ [D033] 2016-07-19 追加(三並) end
};
//----------------------
// SET-15
//----------------------
#define			SET_SET15_NUM		(3)
static const uchar *set15_tbl[SET_SET15_NUM] = {
		SET_S_C_AUTOOFF,		// "AutoOFF" 	※選択項目は連続させること
		SET_S_C_BL_ON,			// "ON"			※選択項目は連続させること
		SET_S_C_BL_OFF			// "OFF"	 	※選択項目は連続させること
};
//----------------------
// SET-13
//----------------------
//光調整インジケータの個数
#define			SET_SET13_MIN		(1)		//最小インジケータ
#define			SET_SET13_NUM		(5)		//最大インジケータ(コントラスト)
#define			SET_SET13_BRT_NUM	(7)		//最大インジケータ(白赤)
//----------------------
// SET-16
//----------------------
#define			SET_SET16_NUM		(3)
static const uchar *set16_tbl[SET_SET16_NUM] = {
//@[B031] 2015-03-03 変更(三並) start
//@		SET_S_C_S15_HVIEW,			// "H_VIEW"
//@		SET_S_C_S15_VVIEWR,			// "V_VIEW"
//@		SET_S_C_S15_VVIEWL			// "V_VIEW"
		SET_S_C_S15_VVIEW,			// "V_VIEW"
		SET_S_C_S15_HVIEW1,			// "H_VIEW1"
		SET_S_C_S15_HVIEW2			// "H_VIEW2"
//@[B031] 2015-03-03 変更(三並) end
};

//@ [D006] 2016-06-09 追加(正岡) start
//----------------------
// SET-20
//----------------------
#define			SET_SET20_NUM		(2)
static const uchar *set20_tbl[SET_SET20_NUM] = {
		SET_S_C_NORMAL,			// "NORMAL"
		SET_S_C_INVERSE			// "INVERS"
};
//@ [D006] 2016-06-09 追加(正岡) end
//@ [D033] 2016-07-19 追加(三並) start
//----------------------
// SET-21
//----------------------
#define			SET_SET21_NUM		(2)
static const uchar *set21_tbl[SET_SET21_NUM] = {
		SET_S_C_LIGHT,			// "LIGHT"
		SET_S_C_BLINK			// "BLINK"
};
//@ [D033] 2016-07-19 追加(三並) end

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LCD表示													
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.4													
  機能 			: LCD設定の表示および設定を行う。							
  呼出し		: void set_lcd_dsp(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_lcd_dsp(void)
{
	/// 【計測値表示以外[2]が0(非表示)の場合】
	if (OFF == dispsts.lcdset[SET_DSP_LEVEL2])
	{
//@ [D003] 2016-08-01 追加(香川) start
		////【エンターが押された場合】
		if (SW_ENTER == sw_data)
		{
			///// LCD設定値をバックアップ
			///// バックアップフラグをON
			set_lcd_data_bak.bk_flg = ON;
			///// コントラスト調整値
			set_lcd_data_bak.contrast = lcd_set.lcd1.contrast;
			///// バックライト点灯方式
			set_lcd_data_bak.lcdbl = lcd_set.lcd1.lcdbl;
			///// 白色LED輝度調整値
			set_lcd_data_bak.br_w = lcd_set.lcd2.br_w;
			///// 赤色LED輝度調整値
			set_lcd_data_bak.br_r = lcd_set.lcd2.br_r;
		}
		else
		{
			///// バックアップフラグをOFF
			set_lcd_data_bak.bk_flg = OFF;
		}
//@ [D003] 2016-08-01 追加(香川) end
		//// LCDメニュー表示(1.1.3.4.1)を実行する
		set_lcd_menu_dsp();
	}
	///【その他】
	else
	{
		////押された位置によってそれぞれの関数を呼び出す
		////【計測値表示以外[1]チェック】
		switch(dispsts.lcdset[SET_DSP_LEVEL1])
		{
			//// LCD-BL
			case (uchar)SET_DSP_LCD_BL:		
				////// 【3項目】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
					/////// LCD-BL変更許可表示(1.1.3.4.3)を実行する
					set_lcdbl_permit_dsp();
				}
				/////【その他】
				else
				{
					/////// LCD-BL設定変更表示(1.1.3.4.2)を実行する
					set_lcdbl_mod_dsp();
				}
				break;
			///// Contrast
			case (uchar)SET_DSP_CONTRAST:
				////// 【3項目】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
					/////// Contrast変更許可表示(1.1.3.4.5)を実行する
					set_contrast_permit_dsp();
				}
				/////【その他】
				else
				{
					/////// Contrast設定変更表示(1.1.3.4.4)を実行する
					set_contrast_mod_dsp();
				}
				break;
			///// BRT_W
			case (uchar)SET_DSP_BRT_W:
				////// 【3項目】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
					/////// BRT_W変更許可表示(1.1.3.4.9)を実行する
					set_brt_w_permit_dsp();
				}
				/////【その他】
				else
				{
					/////// BRT_W設定変更表示(1.1.3.4.8)を実行する
					set_brt_w_mod_dsp();
				}
				break;
			///// BRT_R
			case (uchar)SET_DSP_BRT_R:	
				////// 【3項目】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
					/////// BRT_R変更許可表示(1.1.3.4.11)を実行する
					set_brt_r_permit_dsp();
				}
				/////【その他】
				else
				{
					/////// BRT_R設定変更表示(1.1.3.4.10)を実行する
					set_brt_r_mod_dsp();
				}
				break;
			///// VIEW		
			case (uchar)SET_DSP_VIEW:		
				////// 【3項目】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
					/////// VIEW変更許可表示(1.1.3.4.7)を実行する
					set_directin_permit_dsp();
				}
				/////【その他】
				else
				{
					// VIEW設定変更表示(1.1.3.4.6)を実行する
					set_directin_mod_dsp();
				}
				break;
//@ [D006] 2016-06-09 追加(正岡) start
			///// REV_B/W
			case (uchar)SET_DSP_REV_BW:
				////// 【3項目】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
					/////// REV_B/W変更許可表示(1.1.3.4.13)を実行する
					set_rev_bw_permit_dsp();
				}
				/////【その他】
				else
				{
					// REV_B/W設定変更表示(1.1.3.4.12)を実行する
					set_rev_bw_mod_dsp();
				}
				break;
//@ [D006] 2016-06-09 追加(正岡) end
//@ [D033] 2016-07-19 追加(三並) start
			///// AL_BL
			case (uchar)SET_DSP_AL_BL:
				////// 【3項目】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
					/////// AL_BL変更許可表示(1.1.3.4.15)を実行する
					set_al_bl_permit_dsp();
				}
				/////【その他】
				else
				{
					// AL_BL設定変更表示(1.1.3.4.14)を実行する
					set_al_bl_mod_dsp();
				}
				break;
//@ [D033] 2016-07-19 追加(三並) end
			////その他
			default :
				////// 未処理
				break;
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LCDメニュー表示											
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.4.1													
  機能 			: LCDメニューの表示を行う。									
  呼出し		: void set_lcd_menu_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_lcd_menu_dsp(void)
{
//@ [D033] 2016-07-19 追加(三並)start
	uchar				list_max_cnt = 0;	///ローカルデータ：リスト表示数(初期値0)
	uchar				work = 0;			///ローカルデータ：表示上のフォーカス位置(初期値：0)
	uchar				cursor = 0;			///ローカルデータ：オプション(初期値0)
	uchar				menuNum;			///ローカルデータ： メニュー数

	////計測メニューでリスト表示できる数を代入
	/// 【LCD表示方向：横方向】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////メニューでリスト表示できる数(6)を代入
		list_max_cnt = LCD_PDMENU_MAX_CNT_H;
	}
	else
	{
		////計測メニューでリスト表示できる数(6)を代入
		list_max_cnt = LCD_PDMENU_MAX_CNT_V;
	}
	menuNum = SET_MENU7_NUM;
	/// プルダウンメニューリスト再構築処理を実行し、プルダウンメニュー表示要素を更新する。
	work = pdmenu_renew_list( (dispsts.lcdset[SET_DSP_LEVEL1]-1),	//選択位置(全リストからのリスト位置)
							  list_max_cnt,							//全リストの最大数
							  menuNum,								//リスト表示(画面内)の最大数
							  &F_pos,								//リスト表示開始位置
							  &menuNum,								//リスト表示数
							  &cursor								//カーソルの表示状態
							);
//@ [D033] 2016-07-19 追加(三並)end
	///タイトル表示(SET:LCD:_)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x03,SET_S_C_SET,SET_S_C_LCD,NULL);
	
	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
//@ [D033] 2016-07-19 変更(三並)start
//@		lcd_disp_pdmenu( 0, 10, &menu7_tbl[0], SET_MENU7_NUM, dispsts.lcdset[SET_DSP_LEVEL1]-1, NULL, lcd_set.lcd1.directin, 0);
		lcd_disp_pdmenu( 0, 10, &menu7_tbl[F_pos], menuNum, work, NULL, lcd_set.lcd1.directin, cursor);
//@ [D033] 2016-07-19 変更(三並)end
	}
	///【その他】
	else
	{
		////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
//@ [D033] 2016-07-19 変更(三並)start
//@		lcd_disp_pdmenu( 5, 3, &menu7_tbl[0], SET_MENU7_NUM, dispsts.lcdset[SET_DSP_LEVEL1]-1, NULL, lcd_set.lcd1.directin, 0);
		lcd_disp_pdmenu( 5, 3, &menu7_tbl[F_pos], menuNum, work, NULL, lcd_set.lcd1.directin, cursor);
//@ [D033] 2016-07-19 変更(三並)end
	}

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	//// キー操作(メニュー)(A.7)を実行する
	set_key_menu(&dispsts.lcdset[SET_DSP_LEVEL1],
				 &dispsts.lcdset[SET_DSP_LEVEL2],
//@[B021] 2015-02-19 壬生(変更) start
//@				 SET_DSP_LCD_BL, SET_DSP_VIEW,
//@				 SET_DSP_LCD_BL, SET_DSP_VIEW);
//@ [D006] 2016-06-09 変更(正岡) start
//@				 SET_DSP_LCD_BL, SET_DSP_VIEW,
//@				 SET_DSP_VIEW, SET_DSP_LCD_BL);
//@ [D033] 2016-07-19 変更(三並) start
//@				 SET_DSP_LCD_BL, SET_DSP_REV_BW,
//@				 SET_DSP_REV_BW, SET_DSP_LCD_BL);
				 SET_DSP_LCD_BL, SET_DSP_AL_BL,
				 SET_DSP_AL_BL, SET_DSP_LCD_BL);
//@ [D033] 2016-07-19 変更(三並) end
//@ [D006] 2016-06-09 変更(正岡) end
//@[B021] 2015-02-19 壬生(変更) end
	
	////【エンターが押された場合】
	if (SW_ENTER == sw_data)
	{
		/////押された位置によってそれぞれの関数を呼び出す
		////【計測値表示以外[1]チェック】
		switch(dispsts.lcdset[SET_DSP_LEVEL1])
		{
			//////1番目：LCD_BL
			case (uchar)SET_DSP_LCD_BL:
				///// バックライト点灯方式をワークに取り出す
				set_mod_work[SET_WORK_OFS_0] = (ulong)lcd_set.lcd1.lcdbl;
				break;
			//////2番目：CNTRST
			case (uchar)SET_DSP_CONTRAST:
				///// コントラストをワークに取り出す
				set_mod_work[SET_WORK_OFS_0] = (ulong)lcd_set.lcd1.contrast;
				set_mod_work[SET_WORK_OFS_2] = (ulong)lcd_set.lcd1.contrast;
				break;
			//////3番目：BRT_W
			case (uchar)SET_DSP_BRT_W:
				/////// ブライト白の強さをワークに取り出す
				set_mod_work[SET_WORK_OFS_0] = (ulong)lcd_set.lcd2.br_w -1;
				set_mod_work[SET_WORK_OFS_2] = (ulong)lcd_set.lcd2.br_w ;
//@[-11] 2014-10-29 変更(三並) start
				/////// バックライト点灯処理を退避させ、常時ONとする。
				set_work = lcd_set.lcd1.lcdbl;
				lcd_set.lcd1.lcdbl = SET_LCD_BK_ON;
//@[-11] 2014-10-29 変更(三並) end
				break;
			//////4番目：BRT_R
			case (uchar)SET_DSP_BRT_R:
				/////// ブライト赤の強さをワークに取り出す					
				set_mod_work[SET_WORK_OFS_0] = (ulong)lcd_set.lcd2.br_r -1;
				set_mod_work[SET_WORK_OFS_2] = (ulong)lcd_set.lcd2.br_r;
				///////ブライト赤を設定するために赤色設定フラグを立てる
				lcd_set.lcd2.r_setflg = ON;
				break;
			//////5番目：VIEW
			case (uchar)SET_DSP_VIEW:
//@[B031] 2015-03-03 変更(三並) start
//@				/////// 表示方向をワークに取り出す
//@				set_mod_work[SET_WORK_OFS_0] = (ulong)lcd_set.lcd1.directin;
				/////【表示方向設定値]が横方向の場合】
				if(lcd_set.lcd1.directin == SET_LCD_CORSS)
				{
					//////設定変更用ワーク[0]へV_VIEWを格納
					set_mod_work[SET_WORK_OFS_0] = (ushort)SET_DSP_VVIEW;
				}
				/////【表示方向設定値が縦方向2の場合】
				else if(lcd_set.lcd1.directin == SET_LCD_LENG2)
				{
					//////設定変更用ワーク[0]へH_VIEW1を格納
					set_mod_work[SET_WORK_OFS_0] = (ushort)SET_DSP_HVIEW1;
				}
				/////【その他 表示方向設定値が縦方向1の場合】
				else
				{
					//////設定変更用ワーク[0]へH_VIEW2を格納
					set_mod_work[SET_WORK_OFS_0] = (ushort)SET_DSP_HVIEW2;
				}
//@[B031] 2015-03-03 変更(三並) end
				break;
//@ [D006] 2016-06-09 追加(正岡) start
			//////6番目：REV_B/W
			case (uchar)SET_DSP_REV_BW:
				///// LCD反転表示設定値をワークに取り出す
				set_mod_work[SET_WORK_OFS_0] = (ulong)lcd_set.lcd1.rev_bw;
				break;
//@ [D006] 2016-06-09 追加(正岡) end
//@ [D033] 2016-07-19 追加(三並) start
			//////7番目：AL_BL
			case (uchar)SET_DSP_AL_BL:
				///// 警報バックライト設定値をワークに取り出す
				set_mod_work[SET_WORK_OFS_0] = (ulong)lcd_set.lcd2.al_bl;
				break;
//@ [D033] 2016-07-19 追加(三並) end
			//////その他
			default:
				///////無処理
				break;
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LCD-BL設定変更表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.4.2													
  機能 			: LCD-BLの設定値変更を行う。								
  呼出し		: void set_lcdbl_mod_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_lcdbl_mod_dsp(void)
{
	///タイトル表示(SET:LCD:BACK_L)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_LCD,SET_S_C_LCDBL);
	
	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 3, 0, &set15_tbl[0], SET_SET15_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 4, &set15_tbl[0], SET_SET15_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
	}
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	/// キー操作(データステップ1(UP/DWN逆))(A.7)を実行する
	set_key_1step_rev(&dispsts.lcdset[SET_DSP_LEVEL2],
					  &dispsts.lcdset[SET_DSP_LEVEL3],
					  &set_mod_work[SET_WORK_OFS_0],
//@[B021] 2015-02-19 壬生(変更) start
//@					  (SET_DSP_AUT-1), (SET_DSP_OFF-1), (SET_DSP_AUT-1), (SET_DSP_OFF-1));
					  (SET_DSP_AUT-1), (SET_DSP_OFF-1), (SET_DSP_OFF-1), (SET_DSP_AUT-1));
//@[B021] 2015-02-19 壬生(変更) end

	///【エンターが押された場合】
	if (SW_ENTER == sw_data)
	{
		//// 変更選択状態をNOに設定
		set_chg_sts = NO;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LCD-BL変更許可表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.4.3													
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_lcdbl_permit_dsp(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_lcdbl_permit_dsp(void)
{
	///タイトル表示(SET:LCD:BACK_L)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_LCD,SET_S_C_LCDBL);

	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);
	
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL3);

	/// 【Enter かつ 変更選択状態がYESの場合】
	if ((SW_ENTER == sw_data) && (YES == set_chg_sts))
	{
		//// 【バックライト点灯方式が更新されている場合】
		if (set_mod_work[SET_WORK_OFS_0] != (ulong)lcd_set.lcd1.lcdbl)
		{
			/////バックライト点灯方式に設定変更用ワークを格納
			lcd_set.lcd1.lcdbl = (ushort)set_mod_work[SET_WORK_OFS_0];
			///// EEPROMへのLCD設定値書込み要求
			req_inf.req_detail.eeprom_rw = EEP_LCD_SET;
			/////リクエスト情報(FRAM書込み要求)をON
			req_inf.request.eeprom_write = ON;
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Contrast設定変更表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.4.4													
  機能 			: Contrastの設定値変更を行う。								
  呼出し		: void set_contrast_mod_dsp(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_contrast_mod_dsp(void)
{
	///タイトル表示(SET:LCD:CTRST)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_LCD,SET_S_C_CONTRAST);

	///インジケータ表示(5段・初期位置3段目)(LIB.LCD.10)を実行する
	lcd_indicator_disp(SET_SET13_NUM,((SET_SET13_NUM-1)-set_mod_work[SET_WORK_OFS_0]));
	
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
    //LCDに仮の濃度を表示する
	lcd_set.lcd1.contrast = (ushort)set_mod_work[SET_WORK_OFS_0];
				 
	/// キー操作(データステップ1)(A.5)を実行する
	set_key_1step(&dispsts.lcdset[SET_DSP_LEVEL2],
				  &dispsts.lcdset[SET_DSP_LEVEL3],
				  &set_mod_work[SET_WORK_OFS_0],
//@[B021] 2015-02-19 壬生(変更) start
//@				  (SET_SET13_MIN-1), (SET_SET13_NUM-1), (SET_SET13_MIN-1), (SET_SET13_NUM-1));
				  (SET_SET13_MIN-1), (SET_SET13_NUM-1), (SET_SET13_NUM-1), (SET_SET13_MIN-1));
//@[B021] 2015-02-19 壬生(変更) end
	///【エンターが押された場合】
	if (SW_ENTER == sw_data)
	{
		//// 変更選択状態をNOに設定
		set_chg_sts = NO;
	}
	/// 【メニューボタン】
	else if (SW_MENU == sw_data)
	{
		////コントラスト調整値に設定変更用ワーク[2]を格納
		lcd_set.lcd1.contrast = set_mod_work[SET_WORK_OFS_2];
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Contrast変更許可表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.4.5													
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_contrast_permit_dsp(void)						
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_contrast_permit_dsp(void)
{
	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	///タイトル表示(SET:LCD:CTRST)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_LCD,SET_S_C_CONTRAST);

	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL3);

	/// 【Enter かつ 変更選択状態がYESの場合】
	if ((SW_ENTER == sw_data) && (YES == set_chg_sts))
	{
		//// 【コントラストが更新されている場合】
		if (set_mod_work[SET_WORK_OFS_2] != (ulong)lcd_set.lcd1.contrast)
		{
			/////コントラスト調整値に 設定変更用ワーク[0]を格納
			lcd_set.lcd1.contrast = (ushort)set_mod_work[SET_WORK_OFS_0];
			///// EEPROMへのLCD設定値書込み要求
			req_inf.req_detail.eeprom_rw = EEP_LCD_SET;
			/////リクエスト情報(FRAM書込み要求)をON
			req_inf.request.eeprom_write = ON;
		}
	}
	///【エンター押下 かつ 変更選択状態がNo の場合】
	else if ((SW_ENTER == sw_data) && (NO == set_chg_sts))
	{
		////コントラスト調整値に設定変更用ワーク[2]を格納
		lcd_set.lcd1.contrast = set_mod_work[SET_WORK_OFS_2];
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Directin設定変更表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.4.6													
  機能 			: Directinの設定値変更を行う。								
  呼出し		: void set_directin_mod_dsp(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_directin_mod_dsp(void)
{
	///タイトル表示(SET:LCD:VIEW)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_LCD,SET_S_C_VIEW);
	
	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 3, 0, &set16_tbl[0], SET_SET16_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
//@[A106] 2015-01-14 変更(三並) start
//@		lcd_disp_set_menu( 7, 4, &set16_tbl[0], SET_SET16_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
		lcd_disp_set_menu( 7, 4, &set16_tbl[0], SET_SET16_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, (SET_DSP_MENU_ALL_OPT|LCD_MENU_OPT_FONT7));
//@[A106] 2015-01-14 変更(三並) end
	}

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	/// キー操作(データステップ1(UP/DWN逆))(A.7)を実行する
	set_key_1step_rev(&dispsts.lcdset[SET_DSP_LEVEL2],
					  &dispsts.lcdset[SET_DSP_LEVEL3],
					  &set_mod_work[SET_WORK_OFS_0],
//@[B031] 2015-03-03 変更(三並) start
//@					  (SET_DSP_HVIEW-1), (SET_DSP_VVIEWR-1), (SET_DSP_HVIEW-1), (SET_DSP_VVIEWR-1));
					  (SET_DSP_VVIEW), (SET_DSP_HVIEW2), (SET_DSP_HVIEW2), (SET_DSP_VVIEW));
//@[B031] 2015-03-03 変更(三並) end

	///【エンターが押された場合】
	if (SW_ENTER == sw_data)
	{
		// 変更選択状態をNOに設定
		set_chg_sts = NO;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Directin変更許可表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.4.7													
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_directin_permit_dsp(void)						
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_directin_permit_dsp(void)
{
	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	///タイトル表示(SET:LCD:VIEW)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_LCD,SET_S_C_VIEW);

	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL3);

	/// 【Enter かつ 変更選択状態がYESの場合】
	if ((SW_ENTER == sw_data) && (YES == set_chg_sts))
	{
		//// 【表示方向が更新されている場合】
//@[B031] 2015-03-03 変更(三並) start
//@		if (set_mod_work[SET_WORK_OFS_0] != (ulong)lcd_set.lcd1.directin)
		if(	((set_mod_work[SET_WORK_OFS_0] == SET_DSP_VVIEW) && (lcd_set.lcd1.directin != SET_LCD_CORSS))||
			((set_mod_work[SET_WORK_OFS_0] == SET_DSP_HVIEW1) && (lcd_set.lcd1.directin != SET_LCD_LENG2))||
			((set_mod_work[SET_WORK_OFS_0] == SET_DSP_HVIEW2) && (lcd_set.lcd1.directin != SET_LCD_LENG)) )
//@[B031] 2015-03-03 変更(三並) end
		{

//@[B031] 2015-03-03 変更(三並) start
//@			/////表示方向に設定変更用ワーク[0]を格納
//@			lcd_set.lcd1.directin = (ushort)set_mod_work[SET_WORK_OFS_0];
//@			///// 表示方向設定処理
			/////【設定変更用ワーク[0]がV_VIEWの場合】
			if(set_mod_work[SET_WORK_OFS_0] == SET_DSP_VVIEW)
			{
				//////表示方向設定値へ横方向を格納
				lcd_set.lcd1.directin = (ushort)SET_LCD_CORSS;
			}
			/////【設定変更用ワーク[0]がH_VIEW1の場合】
			else if(set_mod_work[SET_WORK_OFS_0] == SET_DSP_HVIEW1)
			{
				//////表示方向設定値へ縦方向2を格納
				lcd_set.lcd1.directin = (ushort)SET_LCD_LENG2;
			}
			/////【その他 設定変更用ワーク[0]がH_VIEW2の場合】
			else
			{
				//////表示方向設定値へ縦方向1を格納
				lcd_set.lcd1.directin = (ushort)SET_LCD_LENG;
			}
//@[B031] 2015-03-03 変更(三並) end
			/////表示方向設定処理(Z.113)を実行する
			lcd_directn(lcd_set.lcd1.directin);
			// EEPROMへのLCD設定値書込み要求
			req_inf.req_detail.eeprom_rw = EEP_LCD_SET;
			/////リクエスト情報(FRAM書込み要求)をON
			req_inf.request.eeprom_write = ON;
//@ [D017] 2016-08-18 追加(三並)start
			///// 設定メニューリストの表示開始位置の初期化
			F_pos = 0;
			set_disp_l_pos = 0;
//@ [D017] 2016-08-18 追加(三並)end
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: BRT_W設定変更表示											
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.4.8													
  機能 			: BRT_Wの設定値変更を行う。									
  呼出し		: void set_brt_w_mod_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_brt_w_mod_dsp(void)
{
	///タイトル表示(SET:LCD:BRT_W)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_LCD,SET_S_C_BRT_W);

	///インジケータ表示(7段・初期位置4段目)(LIB.LCD.10)を実行する
	lcd_indicator_disp(SET_SET13_BRT_NUM,((SET_SET13_BRT_NUM-1)-set_mod_work[SET_WORK_OFS_0]));
   
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	///白色LED輝度調整値に 設定用ワーク[0]+1を格納
	lcd_set.lcd2.br_w = (ushort)set_mod_work[SET_WORK_OFS_0] + 1;

	/// キー操作(データステップ1)(A.5)を実行する
	set_key_1step(&dispsts.lcdset[SET_DSP_LEVEL2],
				  &dispsts.lcdset[SET_DSP_LEVEL3],
				  &set_mod_work[SET_WORK_OFS_0],
//@[B021] 2015-02-19 壬生(変更) start
//@				  (SET_SET13_MIN-1), (SET_SET13_BRT_NUM - 1), (SET_SET13_MIN-1), (SET_SET13_BRT_NUM-1));
				  (SET_SET13_MIN-1), (SET_SET13_BRT_NUM - 1), (SET_SET13_BRT_NUM-1), (SET_SET13_MIN-1));
//@[B021] 2015-02-19 壬生(変更) end

	///【エンターが押された場合】
	if (SW_ENTER == sw_data)
	{
		//// 変更選択状態をNOに設定
		set_chg_sts = NO;
	}
	///【メニューボタン押下】
	else if (SW_MENU == sw_data)
	{
		////白色LED輝度調整値に設定用ワーク[2]を格納
		lcd_set.lcd2.br_w = set_mod_work[SET_WORK_OFS_2];
//@[-11] 2014-10-29 変更(三並) start
		////バックライト点灯処理にワークを格納。
        lcd_set.lcd1.lcdbl = set_work;
//@[-11] 2014-10-29 変更(三並) end
	}
//@[-11] 2014-10-29 変更(三並) start
	/// バックライト点灯を再設定する必要があるので、要求フラグをONにする。
	dispcnt.backled_w_req_flg = ON;
//@[-11] 2014-10-29 変更(三並) end
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: BRT_W変更許可表示											
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.4.9													
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_brt_w_permit_dsp(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_brt_w_permit_dsp(void)
{
	///タイトル表示(SET:LCD:BRT_W)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_LCD,SET_S_C_BRT_W);

	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL3);

	///【エンターが押された場合】
	if (SW_ENTER == sw_data) 
	{
		////【変更選択状態がYES】
		if(YES == set_chg_sts)
		{
			///// 【ブライト白が更新されている場合】
			if (set_mod_work[SET_WORK_OFS_2] != (ulong)lcd_set.lcd2.br_w)
			{
				//////白色LED光度調整値に設定変更用ワーク[0]+1を格納
				lcd_set.lcd2.br_w = (ushort)set_mod_work[SET_WORK_OFS_0]+1;

				////// EEPROMへのLCD設定値書込み要求
				req_inf.req_detail.eeprom_rw = EEP_LCD_BR;
				//////リクエスト情報(FRAM書込み要求)をON
				req_inf.request.eeprom_write = ON;
			}
		}
		////【その他】
		else
		{
			/////白色LED光度調整値に設定変更用ワーク[2]を格納
			lcd_set.lcd2.br_w = set_mod_work[SET_WORK_OFS_2];
		}
//@[-11] 2014-10-29 変更(三並) start
		//// バックライト点灯を再設定するため、要求フラグをONにする。
		dispcnt.backled_w_req_flg = ON;
		//// バックライト点灯処理を退避させたので戻す。
		lcd_set.lcd1.lcdbl = set_work;
//@[-11] 2014-10-29 変更(三並) end
	}
}
 
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: BRT_R設定変更表示											
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.4.10												
  機能 			: BRT_Rの設定値変更を行う。									
  呼出し		: void set_brt_r_mod_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_brt_r_mod_dsp(void)
{
	///タイトル表示(SET:LCD:BRT_R)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_LCD,SET_S_C_BRT_R);

	///インジケータ表示(7段・初期位置4段目)(LIB.LCD.10)を実行する
	lcd_indicator_disp(SET_SET13_BRT_NUM,((SET_SET13_BRT_NUM-1)-set_mod_work[SET_WORK_OFS_0]));

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();	
	
	///白色LED光度調整値に設定変更用ワーク[0]+1を格納
    lcd_set.lcd2.br_r = (ushort)set_mod_work[SET_WORK_OFS_0] + 1;

	/// キー操作(データステップ1)(A.5)を実行する
	set_key_1step(&dispsts.lcdset[SET_DSP_LEVEL2],
				  &dispsts.lcdset[SET_DSP_LEVEL3],
				  &set_mod_work[SET_WORK_OFS_0],
//@[B021] 2015-02-19 壬生(変更) start
//@				  (SET_SET13_MIN-1), (SET_SET13_BRT_NUM-1), (SET_SET13_MIN-1), (SET_SET13_BRT_NUM-1));
				  (SET_SET13_MIN-1), (SET_SET13_BRT_NUM-1), (SET_SET13_BRT_NUM-1), (SET_SET13_MIN-1));
//@[B021] 2015-02-19 壬生(変更) end

	///【エンターが押された場合】
	if (SW_ENTER == sw_data)
	{
		//// 変更選択状態をNOに設定
		set_chg_sts = NO;
	}
	/// メニューボタン
	else if (SW_MENU == sw_data)
	{
		////赤色LED輝度調整値に設定変更用ワーク[2]を格納
		lcd_set.lcd2.br_r = set_mod_work[SET_WORK_OFS_2];
		////ブライト赤を設定するために赤色設定フラグをおろす
		lcd_set.lcd2.r_setflg = OFF;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: BRT_R変更許可表示											
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.4.11												
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_brt_r_permit_dsp(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_brt_r_permit_dsp(void)
{
	///タイトル表示(SET:LCD:BRT_R)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_LCD,SET_S_C_BRT_R);

	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);
		
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL3);

	/// 【Enter かつ 変更選択状態がYESの場合】
	if ((SW_ENTER == sw_data) && (YES == set_chg_sts))
	{
		//// 【ブライト赤が更新されている場合】
		if (set_mod_work[SET_WORK_OFS_2] != (ulong)lcd_set.lcd2.br_r)
		{
			/////赤色LED輝度調整値に設定変更用ワーク[0]+1を格納
			lcd_set.lcd2.br_r = (ushort)set_mod_work[SET_WORK_OFS_0]+1;
			///// EEPROMへのLCD設定値書込み要求
			req_inf.req_detail.eeprom_rw = EEP_LCD_BR;
			/////リクエスト情報(FRAM書込み要求)をON
			req_inf.request.eeprom_write = ON;
		}
		////ブライト赤を設定するために赤色設定フラグをおろす
		lcd_set.lcd2.r_setflg = OFF;
	}
	///【エンター押下 かつ 選択変更状態がNO】
	else if ((SW_ENTER == sw_data) && (NO == set_chg_sts))
	{
		////赤色LED輝度調整値に設定変更用ワーク[2]を格納
		lcd_set.lcd2.br_r = set_mod_work[SET_WORK_OFS_2];
		////ブライト赤を設定するために赤色設定フラグをおろす
		lcd_set.lcd2.r_setflg = OFF;
	}
}

//@ [D006] 2016-06-09 追加(正岡) start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: REV_B/W設定変更表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.4.12												
  機能 			: REV_B/Wの設定値変更を行う。								
  呼出し		: void set_rev_bw_mod_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: 本モジュールの入出力範囲は下記の通り	[D006]				
  				: [IN]:lcd_set.lcd1.directin 				LCD表示方向		
  				:		= 0～2 	【0:横方向, 1,2:縦方向】					
  				: [IN]:sw_data 								スイッチ判定値	
  				:		= 0～7	【5:SW_ENTER(Enter), 5以外:その他】			
  				: [OUT]:set_chg_sts 						変更選択状態	
  				:		= 0～1	【0:NO, 1:YES】								
 ****************************************************************************/
void	set_rev_bw_mod_dsp(void)
{
	///タイトル表示(SET:LCD:REV_B/W)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_LCD,SET_S_C_REV_BW);

	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 3, 0, &set20_tbl[0], SET_SET20_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 4, &set20_tbl[0], SET_SET20_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
	}

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	/// キー操作(データステップ1(UP/DWN逆))(A.7)を実行する
	set_key_1step_rev(&dispsts.lcdset[SET_DSP_LEVEL2],
					  &dispsts.lcdset[SET_DSP_LEVEL3],
					  &set_mod_work[SET_WORK_OFS_0],
					  (SET_DSP_NORMAL), (SET_DSP_INVERSE), (SET_DSP_INVERSE), (SET_DSP_NORMAL));

	///【エンターが押された場合】
	if (SW_ENTER == sw_data)
	{
		// 変更選択状態をNOに設定
		set_chg_sts = NO;
	}
}

/************************************************************************************
  ﾓｼﾞｭｰﾙ名		: REV_B/W変更許可表示												
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.4.13														
  機能 			: 変更許可画面の表示および設定値の確定を行う。						
  呼出し		: void set_rev_bw_permit_dsp(void)									
  引数			: なし																
  戻り値		: なし																
  備考			: 本モジュールの入出力範囲は以下の通り	[D006]						
  				: [IN]:set_chg_sts 								変更選択状態		
  				:		= 0～1		【0:NO, 1:YES】									
  				: [IN]:sw_data 									スイッチ判定値		
  				:		= 0～7		【5:SW_ENTER(Enter), 5以外:その他】				
  				: [IN]:set_mod_work[0] 							設定変更用ワーク	
  				:		= 0～1		【0:NORMAL(通常), 1:INVERCE(反転)】				
  				: [IN/OUT]:lcd_set.lcd1.rev_bw 					LCD反転表示設定値	
  				:		= 0～1		【0:NORMAL(通常), 1:INVERCE(反転)】				
  				: [OUT]:req_inf.req_detail.eeprom_rw 			FRAM読書き項目		
  				:		= 0～10		【0:EEP_LCD_SET(LCD設定値), 0以外:その他】		
  				: [OUT]:req_inf.request.eeprom_write 			FRAM書込み要求		
  				:		= 0～1		【0:OFF, 1:ON】									
 ***********************************************************************************/
void	set_rev_bw_permit_dsp(void)
{
	///タイトル表示(SET:LCD:REV_B/W)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_LCD,SET_S_C_REV_BW);

	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);
		
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL3);

	/// 【Enter かつ 変更選択状態がYESの場合】
	if ((SW_ENTER == sw_data) && (YES == set_chg_sts))
	{
		//// 【LCD反転表示設定値が更新されている場合】
		if (set_mod_work[SET_WORK_OFS_0] != (ulong)lcd_set.lcd1.rev_bw)
		{
			/////LCD反転表示設定値に設定変更用ワーク[0]を格納
			lcd_set.lcd1.rev_bw = (ushort)set_mod_work[SET_WORK_OFS_0];
			// EEPROMへのLCD設定値書込み要求
			req_inf.req_detail.eeprom_rw = EEP_LCD_SET;
			/////リクエスト情報(FRAM書込み要求)をON
			req_inf.request.eeprom_write = ON;
		}
	}
}
//@ [D006] 2016-06-09 追加(正岡) end
//@ [D033] 2016-07-19 追加(三並) start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: AL_BL設定変更表示											
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.4.14												
  機能 			: AL_BLの設定値変更を行う。									
  呼出し		: void set_al_bl_mod_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: 本モジュールの入出力範囲は下記の通り	[D033]				
  				: [IN]:lcd_set.lcd1.directin 				LCD表示方向		
  				:		= 0～2 	【0:横方向, 1,2:縦方向】					
  				: [IN]:sw_data 								スイッチ判定値	
  				:		= 0～7	【5:SW_ENTER(Enter), 5以外:その他】			
  				: [OUT]:set_chg_sts 						変更選択状態	
  				:		= 0～1	【0:NO, 1:YES】								
 ****************************************************************************/
void	set_al_bl_mod_dsp(void)
{
	///タイトル表示(SET:LCD:AL_BL)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_LCD,SET_S_C_AL_BL);

	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 3, 0, &set21_tbl[0], SET_SET21_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 4, &set21_tbl[0], SET_SET21_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
	}

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	/// キー操作(データステップ1(UP/DWN逆))(A.7)を実行する
	set_key_1step_rev(&dispsts.lcdset[SET_DSP_LEVEL2],
					  &dispsts.lcdset[SET_DSP_LEVEL3],
					  &set_mod_work[SET_WORK_OFS_0],
					  (SET_DSP_LIGHT), (SET_DSP_BLINK), (SET_DSP_BLINK), (SET_DSP_LIGHT));

	///【エンターが押された場合】
	if (SW_ENTER == sw_data)
	{
		// 変更選択状態をNOに設定
		set_chg_sts = NO;
	}
}

/************************************************************************************
  ﾓｼﾞｭｰﾙ名		: AL_BL変更許可表示												
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.4.15														
  機能 			: 変更許可画面の表示および設定値の確定を行う。						
  呼出し		: void set_al_bl_permit_dsp(void)									
  引数			: なし																
  戻り値		: なし																
  備考			: 本モジュールの入出力範囲は以下の通り	[D033]						
  				: [IN]:set_chg_sts 								変更選択状態		
  				:		= 0～1		【0:NO, 1:YES】									
  				: [IN]:sw_data 									スイッチ判定値		
  				:		= 0～7		【5:SW_ENTER(Enter), 5以外:その他】				
  				: [IN]:set_mod_work[0] 							設定変更用ワーク	
  				:		= 0～1		【0:LIGHT(点灯), 1:BLINK(点滅)】				
  				: [IN/OUT]:lcd_set.lcd2.al_bl 				警報バックライト設定値	
  				:		= 0～1		【0:LIGHT(点灯), 1:BLINK(点滅)】				
  				: [OUT]:req_inf.req_detail.eeprom_rw 			FRAM読書き項目		
  				:		= 0～10		【0:EEP_LCD_BR(LED輝度調整値), 0以外:その他】	
  				: [OUT]:req_inf.request.eeprom_write 			FRAM書込み要求		
  				:		= 0～1		【0:OFF, 1:ON】									
 ***********************************************************************************/
void	set_al_bl_permit_dsp(void)
{
	///タイトル表示(SET:LCD:AL_BL)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_LCD,SET_S_C_AL_BL);

	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);
		
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL3);

	/// 【Enter かつ 変更選択状態がYESの場合】
	if ((SW_ENTER == sw_data) && (YES == set_chg_sts))
	{
		//// 【警報バックライト設定値が更新されている場合】
		if (set_mod_work[SET_WORK_OFS_0] != (ulong)lcd_set.lcd2.al_bl)
		{
			/////警報バックライト設定値に設定変更用ワーク[0]を格納
			lcd_set.lcd2.al_bl = (ushort)set_mod_work[SET_WORK_OFS_0];
			// EEPROMへLED輝度調整値書込み要求
			req_inf.req_detail.eeprom_rw = EEP_LCD_BR;
			/////リクエスト情報(FRAM書込み要求)をON
			req_inf.request.eeprom_write = ON;
		}
	}
}
//@ [D033] 2016-07-19 追加(三並) end
