/****************************************************************/
/*																*/
/*	機種名		：電子式遮断器用MDU「計測表示ユニット」部		*/
/*				：												*/
/*	ファイル名	：set_dsp_freeS.c								*/
/*	処理名		：設定表示プログラム(FREE_S設定)				*/
/*																*/
/*	作成日		：2015-02-09 三並								*/
/*																*/
/*	改定[-]		：2015-02-09 三並		 						*/
/*	改定[A]		：2015-02-09 三並,壬生	 						*/
/*	改定[B]		：2015-02-18 三並								*/
/*																*/
/*																*/
/****************************************************************/
/********************************************************************/
/*	＜改定履歴＞													*/
/*	[-]：シス仕(LND-B1016、LND-B1016-A)対応							*/
/*																	*/
/*	<組合わせ試験不具合による改定>									*/
/*	[A]：シス仕(LND-B1016-A)、外仕(LND-E1017-A)対応					*/
/*	[A108] FREE_S設定時,ITEM選択不具合修正							*/
/*		   [障害通知書番号：NS00220]								*/
/*	[A109] メニュー表示文字不具合修正								*/
/*		   [障害通知書番号：NS00221]								*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[B]：シス仕(LND-B1016-B)対応									*/
/*	[B021] : 表示サイクリック(スクロール)対応						*/
/*	[B023] : 設定画面でのISEL設定内容の表示を追加					*/
/*			 ※ITEM_S設定の仕様変更にて、ISEL設定値確認用テーブル	*/
/*			 の移動とITEM_S設定値取得関数に置換						*/
/*	[B024] ：設定画面でのFSEL設定内容の表示を追加					*/
/*			 FSELの設定内容の表示ありリストの下部に選択されている	*/
/*			 項目の内容(ITEM/PHASE/VALUE)表示を追加					*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[D]：シス仕(LND-B1016-D)対応									*/
/*		 改定番号-1についても、同じ改定番号に含む					*/
/*	[D026-1]：ITEM_S設定にFREE_S追加により、TRIP/ALARMと置き換え。	*/
/*			  ※TRIP/ALは[D036]で廃止に伴う。						*/
/*	[D035] ：高調波の総合Σを										*/
/*			 高調波電流値はTotal、含有率はTHDに変更					*/
/*	[D038] ：最大相電流デマンド現在値項目追加						*/
/*																	*/
/*	<システム試験障害による改定>									*/
/*	[F]：シス仕(LND-B1016-E)対応									*/
/*	[F032] ：最大相電流デマンド現在値選択時は、PHASEキーを無効とする*/
/*			[障害通知書番号：N00072]								*/
/*																	*/
/*																	*/
/********************************************************************/

/********************************************************************/
/*                  インクルードファイル部                        	*/
/********************************************************************/
#include	"set_dsp.h"

/********************************************************************/
/*      			外部関数宣言部                                  */
/********************************************************************/
//@ [B023] 2015-02-18 追加(三並)start
extern	uchar	get_items_onoff(uchar item);		// ITEM_S設定値取得処理					<1.1.3.7.28>
//@ [B023] 2015-02-18 追加(三並)end
/********************************************************************/
/*                  内部関数宣言部  （プロトタイプ宣言）            */
/********************************************************************/
		void	set_free_dsp(void);					// FREE_SEL表示							<1.1.3.8>
static	void	set_free_menu_dsp(void);			// FREE_SELメニュー表示					<1.1.3.8.1>
static	void	set_14pl_mod_dsp(void);				// FREE_SEL_14PL設定値変更表示			<1.1.3.8.2>
static	void	set_14pl_i_mod_dsp(void);			// FREE_SEL_14PL_ITEM設定値変更表示		<1.1.3.8.2.1>
static	void	set_14pl_p_mod_dsp(void);			// FREE_SEL_14PL_Phase設定値変更表示	<1.1.3.8.2.2>
static	void	set_14pl_v_mod_dsp(void);			// FREE_SEL_14PL_Value設定値変更表示	<1.1.3.8.2.3>
static	void	set_14pl_permit_dsp(void);			// FREE_SEL_14PL変更許可表示			<1.1.3.8.2.5>
static	void	set_itemtbl_FREES(void);			// FREES用にITEM変更用リスト設定関数	<A.10>
//@ [B024] 2015-02-18 追加(三並)start
static	void	set_frees_guidset_lcd(uchar onoff, uchar item, uchar phase, uchar value );	// FREES設定用ガイド設定関数	<A.11>
static	uchar	get_frees_valuefpos(uchar item ,uchar value);								// FREES設定用VALUEリスト位置取得関数	<A.12>
static	uchar	get_frees_itemfpos(uchar item );											// FREES設定用ITEMリスト位置取得関数	<A.13>
//@ [B024] 2015-02-18 追加(三並)end

/********************************************************************/
/*					モジュール間共通データ							*/
/*					変数宣言部(設定表示機能共通)					*/
/********************************************************************/
__no_init	uchar		set_chg_item;											// ITEM変更選択状態
__no_init	uchar		set_chg_phase;											// PHASE変更選択状態
__no_init	uchar		set_chg_value;											// VALUE変更選択状態
__no_init	uchar		set_itemmenu_tbl[SET_DSP_FREE_ITEM_MAX];				// メニュー表示用アイテムNo.格納
__no_init	const		uchar*	set_itemview_tbl[SET_DSP_FREE_ITEM_MAX];		// メニュー表示用文字列格納
__no_init	uchar		set_itemmenu_tblcnt;									// メニュー表示用アイテム数
/********************************************************************/
/*					テーブル宣言部									*/
/********************************************************************/
//----------------------
// SET-19
//----------------------
#define			SET_MENU19_NUM		(8)
//横
static const uchar *menu19_tbl[SET_MENU19_NUM] = {
		SET_S_C_14PL,		// "1/4P_L"
		SET_S_C_14PR,		// "1/4P_R"
		SET_S_C_24PL,		// "2/4P_L"
		SET_S_C_24PR,		// "2/4P_R"
		SET_S_C_34PL,		// "3/4P_L"
		SET_S_C_34PR,		// "3/4P_R"
		SET_S_C_44PL,		// "4/4P_L"
		SET_S_C_44PR		// "4/4P_R"
};
//縦
static const uchar *menu19_v_tbl[SET_MENU19_NUM] = {
		SET_S_C_14PT,		// "1/4P_T"
		SET_S_C_14PB,		// "1/4P_B"
		SET_S_C_24PT,		// "2/4P_T"
		SET_S_C_24PB,		// "2/4P_B"
		SET_S_C_34PT,		// "3/4P_T"
		SET_S_C_34PB,		// "3/4P_B"
		SET_S_C_44PT,		// "4/4P_T"
		SET_S_C_44PB		// "4/4P_B"
};

//@[A109] 2015-01-14 変更(壬生) start
//@#define			SET_FREE_NUM	(4)		//FREE選択表示(横)画面最大
#define			SET_FREE_NUM	(3)		//FREE選択表示(横)画面最大
//@[A109] 2015-01-14 変更(壬生) end

#define			SET_FREE_VNUM	(6)		//FREE選択表示(縦)画面最大

#define			SET_SET19_ITEM_NUM		(12)
static const uchar *set19_item_tbl[SET_SET19_ITEM_NUM] = {
		SET_S_C_A,			// "A"
		SET_S_C_V,			// "V"
		SET_S_C_W,			// "W"
		SET_S_C_VAR,		// "var"
		SET_S_C_EP,			// "Wh"
		SET_S_C_EPREG,		// "REG_Wh"
		SET_S_C_EQ,			// "varh"
		SET_S_C_PF,			// "PF"
		SET_S_C_HZ,			// "Hz"
		SET_S_C_HI_A,		// "HI(A)"
		SET_S_C_HI_P,		// "HI(%)"
		SET_S_C_IO			// "Ig"
};
#define			SET_SET19_PHASE_AN_NUM		(4)
static const uchar *set19_phase_an_tbl[SET_SET19_PHASE_AN_NUM] = {
		SET_S_C_FR_P_1,		// "1"
		SET_S_C_FR_P_2,		// "2"
		SET_S_C_FR_P_3,		// "3"
		SET_S_C_FR_P_N,		// "N"
};
#define			SET_SET19_PHASE_V_NUM		(4)
static const uchar *set19_phase_v_tbl[SET_SET19_PHASE_V_NUM] = {
		SET_S_C_FR_P_12,		// "1-2"
		SET_S_C_FR_P_23,		// "2-3"
		SET_S_C_FR_P_31,		// "3-1"
		SET_S_C_FR_P_AVE		// "AVE"
};
#define			SET_SET19_PHASE_VN_NUM		(7)
static const uchar *set19_phase_vn_tbl[SET_SET19_PHASE_VN_NUM] = {
		SET_S_C_FR_P_12,		// "1-2"
		SET_S_C_FR_P_23,		// "2-3"
		SET_S_C_FR_P_31,		// "3-1"
		SET_S_C_FR_P_1N,		// "1-N"
		SET_S_C_FR_P_2N,		// "2-N"
		SET_S_C_FR_P_3N,		// "3-N"
		SET_S_C_FR_P_AVE		// "AVE"
};
#define			SET_SET19_VALUE_A_NUM		(3)
static const uchar *set19_value_a_tbl[SET_SET19_VALUE_A_NUM] = {
		SET_S_C_FR_V_CU,		// "CURRENT"
		SET_S_C_FR_V_DE,		// "DEMAND"
		SET_S_C_FR_V_D_MAX		// "D_MAX"
};
#define			SET_SET19_VALUE_PF_NUM		(2)
static const uchar *set19_value_pf_tbl[SET_SET19_VALUE_PF_NUM] = {
		SET_S_C_FR_V_CU,		// "CURRENT"
		SET_S_C_FR_V_MAX		// "MAX"
};
#define			SET_SET19_VALUE_HZ_NUM		(1)
static const uchar *set19_value_hz_tbl[SET_SET19_VALUE_HZ_NUM] = {
		SET_S_C_FR_V_CU			// "CURRENT"
};
#define			SET_SET19_VALUE_HIPC_NUM		(11)
static const uchar *set19_value_hipc_tbl[SET_SET19_VALUE_HIPC_NUM] = {
		SET_S_C_FR_V_CU_ALL,		// "Σ"
		SET_S_C_FR_V_CU_1st,		// "1st"
		SET_S_C_FR_V_CU_3rd,		// "3rd"
		SET_S_C_FR_V_CU_5th,		// "5th"
		SET_S_C_FR_V_CU_7th,		// "7th"
		SET_S_C_FR_V_CU_9th,		// "9th"
		SET_S_C_FR_V_CU_11th,		// "11th"
		SET_S_C_FR_V_CU_13th,		// "13th"
		SET_S_C_FR_V_CU_15th,		// "15th"
		SET_S_C_FR_V_CU_17th,		// "17th"
		SET_S_C_FR_V_CU_19th		// "19th"
};
#define			SET_SET19_VALUE_HIPM_NUM		(10)
static const uchar *set19_value_hipm_tbl[SET_SET19_VALUE_HIPM_NUM] = {
		SET_S_C_FR_V_MA_1st,		// "M1st"
		SET_S_C_FR_V_MA_3rd,		// "M3ed"
		SET_S_C_FR_V_MA_5th,		// "M5th"
		SET_S_C_FR_V_MA_7th,		// "M7th"
		SET_S_C_FR_V_MA_9th,		// "M9th"
		SET_S_C_FR_V_MA_11th,		// "M11th"
		SET_S_C_FR_V_MA_13th,		// "M13th"
		SET_S_C_FR_V_MA_15th,		// "M15th"
		SET_S_C_FR_V_MA_17th,		// "M17th"
		SET_S_C_FR_V_MA_19th		// "M19th"
};

#define			SET_SET19_VALUE_HIPCT_NUM		(10)
static const uchar *set19_value_hipct_tbl[SET_SET19_VALUE_HIPCT_NUM] = {
//@ [D035] 2016-07-15 変更(香川)start
//@		SET_S_C_FR_V_CU_ALL,		// "Σ"
		SET_S_C_FR_V_PCT_ALL,		// "THD"
//@ [D035] 2016-07-15 変更(香川)end
		SET_S_C_FR_V_CU_3rd,		// "3rd"
		SET_S_C_FR_V_CU_5th,		// "5th"
		SET_S_C_FR_V_CU_7th,		// "7th"
		SET_S_C_FR_V_CU_9th,		// "9th"
		SET_S_C_FR_V_CU_11th,		// "11th"
		SET_S_C_FR_V_CU_13th,		// "13th"
		SET_S_C_FR_V_CU_15th,		// "15th"
		SET_S_C_FR_V_CU_17th,		// "17th"
		SET_S_C_FR_V_CU_19th		// "19th"
};

#define			SET_SET19_VALUE_IO_NUM		(6)
static const uchar *set19_value_io_tbl[SET_SET19_VALUE_IO_NUM] = {
		SET_S_C_FR_V_CU_F_ON,		// "CUR/F"
		SET_S_C_FR_V_CU_F_OFF,		// "CUR/"
		SET_S_C_FR_V_DE_F_ON,		// "DM/F"
		SET_S_C_FR_V_DE_F_OFF,		// "DM/"
		SET_S_C_FR_V_DMA_F_ON,		// "DMX/F"
		SET_S_C_FR_V_DMA_F_OFF		// "DMX/"
};

#define			SET_SET19_VALUE_NUM		(23)
static const uchar *set19_value_tbl[SET_SET19_VALUE_NUM] = {
		SET_S_C_FR_V_CU_ALL,		// "Total"
		SET_S_C_FR_V_CU_1st,		// "1st"
		SET_S_C_FR_V_CU_3rd,		// "3rd"
		SET_S_C_FR_V_CU_5th,		// "5th"
		SET_S_C_FR_V_CU_7th,		// "7th"
		SET_S_C_FR_V_CU_9th,		// "9th"
		SET_S_C_FR_V_CU_11th,		// "11th"
		SET_S_C_FR_V_CU_13th,		// "13th"
		SET_S_C_FR_V_CU_15th,		// "15th"
		SET_S_C_FR_V_CU_17th,		// "17th"
		SET_S_C_FR_V_CU_19th,		// "19th"
		SET_S_C_FR_V_DE,			// "DEMAND"
		SET_S_C_FR_V_D_MAX,			// "D_MAX"
		SET_S_C_FR_V_MA_1st,		// "M1st"
		SET_S_C_FR_V_MA_3rd,		// "M3ed"
		SET_S_C_FR_V_MA_5th,		// "M5th"
		SET_S_C_FR_V_MA_7th,		// "M7th"
		SET_S_C_FR_V_MA_9th,		// "M9th"
		SET_S_C_FR_V_MA_11th,		// "M11th"
		SET_S_C_FR_V_MA_13th,		// "M13th"
		SET_S_C_FR_V_MA_15th,		// "M15th"
		SET_S_C_FR_V_MA_17th,		// "M17th"
		SET_S_C_FR_V_MA_19th		// "M19th"
};
//@ [B023] 2015-02-18 削除(三並)start
//　　ITEM_Sでも使用するため、ITEMS側に移動
//　　ONOFF取得関数をITEM_S側から提供する。
//@//@[A108] 2015-01-14 追加(三並) start
//@//ISEL設定値確認用テーブル
//@static const ushort set_isel_chk_tbl[12]={
//@	SET_ISEL_I_STS,			// 電流表示有無
//@	SET_ISEL_V_STS,			// 電圧表示有無
//@	SET_ISEL_P_STS,			// 電力表示有無
//@	SET_ISEL_Q_STS,			// 無効電力表示有無
//@	SET_ISEL_EP_STS,		// 電力量表示有無
//@	SET_ISEL_EPREG_STS,		// 電力量(回生)表示有無
//@	SET_ISEL_EQ_STS,		// 無効電力量表示有無
//@	SET_ISEL_PF_STS,		// 力率表示有無
//@	SET_ISEL_HZ_STS,		// 周波数表示有無
//@	SET_ISEL_HI_STS,		// 高調波表示有無
//@	SET_ISEL_HP_STS,		// 高調波含有率表示有無
//@	SET_ISEL_IG_STS,		// 漏洩電流表示有無
//@};
//@[A108] 2015-01-14 追加(三並) end
//@ [B023] 2015-02-18 削除(三並) end
//@[B021] 2015-03-11 追加(三並) start
//漏洩電流VALUEリスト変換テーブル
static const uchar set_change_ig_v[LISTPOS_FREE_V_IG_MAX] = {
	LISTPOS_FREE_V_CU_F_ON,			// CURRENT_FIL_ON
	LISTPOS_FREE_V_DE_F_ON,			// DEMAND_FIL_ON
	LISTPOS_FREE_V_DMA_F_ON,		// D_MAX_FIL_ON
	LISTPOS_FREE_V_CU_F_OFF,		// CURRENT_FIL_OFF
	LISTPOS_FREE_V_DE_F_OFF,		// DEMAND_FIL_OFF
	LISTPOS_FREE_V_DMA_F_OFF		// D_MAX_FIL_OFF
};
//@[B021] 2015-03-11 追加(三並) end
//@ [D038] 2016-07-26 変更(三並)start
#define			SET_SET19_VALUE_AMP_NUM		(4)
static const uchar *set19_value_amp_tbl[SET_SET19_VALUE_AMP_NUM] = {
		SET_S_C_FR_V_CU,		// "CURRENT"
		SET_S_C_FR_V_DE,		// "DEMAND"
		SET_S_C_FR_V_D_MAX,		// "D_MAX"
		SET_S_C_FR_V_D_MAX_P	// "D_MAX_P"
};
//@ [D038] 2016-07-26 変更(三並)end

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: FREE_SEL表示												
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.8													
  機能 			: FREE_SEL設定の表示および設定を行う。						
  呼出し		: void set_free_dsp(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_free_dsp(void)
{
	/// 【計測値表示以外[2]が0(非表示)の場合】
	if (OFF == dispsts.lcdset[SET_DSP_LEVEL2])
	{
		//// ITEM_SELメニュー表示(1.1.3.8)を実行する
		set_free_menu_dsp();
	}
	///【その他】
	else
	{
		////上から何番目を選択したか
		////【計測値表示以外[1]が 最大ページ数 以下】
		if( dispsts.lcdset[SET_DSP_LEVEL1] <= SET_DSP_FREE_PAGE_MAX)
		{
			/////【ENTER押下】
			if (SET_DSP_FREE_PROC == dispsts.lcdset[SET_DSP_LEVEL3])
			{
				////// FREE_SEL_14PL変更許可表示(1.1.3.8.2.5)を実行する
				set_14pl_permit_dsp();
			}
			///// 【ITEM押下】
			else if (SET_DSP_FREE_ITEMSEL == dispsts.lcdset[SET_DSP_LEVEL3])
			{
				////// FREE_SEL_14PL_ITEM設定値変更表示(1.1.3.8.2.1)を実行する
				set_14pl_i_mod_dsp();
			}
			///// 【PHASE押下】
			else if (SET_DSP_FREE_PHASESEL == dispsts.lcdset[SET_DSP_LEVEL3])
			{
				////// FREE_SEL_14PL_Phase設定値変更表示(1.1.3.8.2.2)を実行する
				set_14pl_p_mod_dsp();
			}
			/////【VALUE押下】
			else if (SET_DSP_FREE_VALUESEL == dispsts.lcdset[SET_DSP_LEVEL3])
			{
				////// FREE_SEL_14PL_Value設定値変更表示(1.1.3.8.2.3)を実行する
				set_14pl_v_mod_dsp();
			}
			/////【その他】
			else
			{
				////// FREE_SEL_1/4PL設定値変更表示(1.1.3.8.2)を実行する
				set_14pl_mod_dsp();
			}
		}
	}
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: FREE_SELメニュー表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.8.1													
  機能 			: FREE_SELメニューの表示を行う。							
  呼出し		: void set_free_menu_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_free_menu_dsp(void)
{
	uchar list_max_cnt = 0;			///ローカルデータ： 最大リスト表示数(初期値：0)
	uchar work = 0;					///ローカルデータ：表示上のフォーカス位置(初期値：0)
	uchar option = 0x00;			///ローカルデータ：オプション内容(▼：0x01/▲：0x02/▼▲：0x03)(初期値：0)
	
	///タイトル表示(SET:F_SEL:_)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x03,SET_S_C_SET,SET_S_C_FSEL,NULL);

	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////最大リスト表示数にリスト表示できる数(横)を格納
//@ [B024] 2015-02-18 変更(三並)start
//@		list_max_cnt = LCD_PDMENU_MAX_CNT_H;
		list_max_cnt = LCD_PDMENU_MAX_CNT_H-2;
//@ [B024] 2015-02-18 変更(三並)end
	}
	///【その他】
	else
	{
		////最大リスト表示数にリスト表示できる数(縦)を格納
//@ [B024] 2015-02-18 変更(三並)start
//@		list_max_cnt = LCD_PDMENU_MAX_CNT_V; 
		list_max_cnt = LCD_PDMENU_MAX_CNT_V-2; 
//@ [B024] 2015-02-18 変更(三並)end
	}

	///【内容数 が リスト最大個数 超過】
	if((SET_DSP_FREE_44PR+1) > list_max_cnt)
	{
		//// 【(仮想フォーカス位置 - 表示開始位置) が フォーカス位置 以上】
		if(((dispsts.lcdset[SET_DSP_LEVEL1]-1) - F_pos) >=  list_max_cnt )
		{

//@ [B024] 2015-02-18 変更(三並)start
//@         /////表示開始位置を一つ上げる
//@			F_pos++;
			/////表示開始位置を上げる
			F_pos = ((dispsts.lcdset[SET_DSP_LEVEL1]-1) - list_max_cnt + 1);
//@ [B024] 2015-02-18 変更(三並)end
			/////フォーカスの位置を末尾にする
			work = (list_max_cnt -1);
		}
		//// 【表示開始位置 が 仮想フォーカス位置 超過】
		else if( F_pos > (dispsts.lcdset[SET_DSP_LEVEL1]-1) )
		{
			/////表示開始位置を一つ下げる
			F_pos--;
		
			/////フォーカスの位置を先頭にする
			work = SET_ITEM_F0;
		}
		////【その他】
		else
		{
			/////フォーカス位置は仮想フォーカスから表示開始位置を引いた値
			work = ((dispsts.lcdset[SET_DSP_LEVEL1]-1) - F_pos);
		}
		////【表示開始位置が0】
		if(F_pos == SET_ITEM_F0)
		{
			/////オプション(▼)
			option = LCD_PDMENU_OPT_DOWNGRF;
		}
		////【表示開始位置が末尾】
		else if(F_pos == ((SET_DSP_FREE_44PR+1) - list_max_cnt))
		{
			/////オプション(▲)
			option = LCD_PDMENU_OPT_UPGRF;
		}
		////【その他】
		else
		{
			/////オプション(▼▲)
			option = (LCD_PDMENU_OPT_DOWNGRF | LCD_PDMENU_OPT_UPGRF);
		}
	}
	///【その他】
	else
	{
		////メニュー用フォーカス位置に仮想フォーカス位置を代入
		work = ((dispsts.lcdset[SET_DSP_LEVEL1]-1));
		list_max_cnt = SET_DSP_FREE_PAGE_MAX;
	}
	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
		lcd_disp_pdmenu( 0, 10, &menu19_tbl[F_pos], list_max_cnt, work, NULL, lcd_set.lcd1.directin, option);
	}
	///【その他】
	else
	{
		////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
		lcd_disp_pdmenu( 5, 3, &menu19_v_tbl[F_pos], list_max_cnt, work, NULL, lcd_set.lcd1.directin, option);
	}	
	
//@ [B024] 2015-02-18 追加(三並)start
	//// ITEM変更選択状態に FSEL(FREE画面登録)[ITEM]を格納
	set_chg_item = lcd_set.lcd3.meter_free_sel[dispsts.lcdset[SET_DSP_LEVEL1]-1][SET_FREE_ITEM];
	//// PHASE変更選択状態に FSEL(FREE画面登録)[PHASE]を格納
	set_chg_phase = lcd_set.lcd3.meter_free_sel[dispsts.lcdset[SET_DSP_LEVEL1]-1][SET_FREE_PHASE];
	//// VALUE変更選択状態に FSEL(FREE画面登録)[VALUE]を格納
	set_chg_value = lcd_set.lcd3.meter_free_sel[dispsts.lcdset[SET_DSP_LEVEL1]-1][SET_FREE_VALUE];
	
	///【設定されているITEMがITEM_Sで非表示の場合】
	if(get_items_onoff(set_chg_item-1) == 0 )
	{
		//// ITEM変更選択状態を未登録にする。
		set_chg_item = 0;
		//// PHASE変更選択状態を初期値とする。
		set_chg_phase = 0;
		//// VALUE変更選択状態を初期値とする。
		set_chg_value = 0;
	}
	/// 現在の設定にてFREES設定用にガイド設定関数<A.11>を呼び出しガイド行を設定する。
	set_frees_guidset_lcd(0x07,set_chg_item,set_chg_phase,set_chg_value);
//@ [B024] 2015-02-18 追加(三並)end
	
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	/// キー操作(メニュー)(A.7)を実行する
	set_key_menu(&dispsts.lcdset[SET_DSP_LEVEL1],
				 &dispsts.lcdset[SET_DSP_LEVEL2],
//@[B021] 2015-02-19 壬生(変更) start
//@				 (SET_DSP_FREE_14PL+1), (SET_DSP_FREE_44PR+1),
//@				 (SET_DSP_FREE_14PL+1), (SET_DSP_FREE_44PR+1));
				 (SET_DSP_FREE_14PL+1), (SET_DSP_FREE_44PR+1),
				 (SET_DSP_FREE_44PR+1), (SET_DSP_FREE_14PL+1));
//@[B021] 2015-02-19 壬生(変更) end

//@[B021] 2015-02-20 壬生(追加) start
	///【UP押下】
	if(sw_data == SW_UP)
	{
		////【フォーカス位置が最下段】
		if(dispsts.lcdset[SET_DSP_LEVEL1] == (SET_DSP_FREE_44PR+1))
		{
			/////表示開始位置を最下段にする(メニュー最大数-表示可能数)
			F_pos =  (SET_DSP_FREE_44PR+1) - list_max_cnt;
		}
	}
	///【DOWN押下】
	else if(sw_data == SW_DOWN)
	{
		////【フォーカス位置が最上段】
		if(dispsts.lcdset[SET_DSP_LEVEL1] == (SET_DSP_FREE_14PL+1))
		{
			/////表示開始位置を最上段(0)にする
			F_pos = 0;
		}
	}
//@[B021] 2015-02-20 壬生(追加) end

	///【ENTER押下】
	if( sw_data == SW_ENTER )
	{
		//// ITEM変更選択状態に FSEL(FREE画面登録)[ITEM]を格納
		set_chg_item = lcd_set.lcd3.meter_free_sel[dispsts.lcdset[SET_DSP_LEVEL1]-1][SET_FREE_ITEM];
		//// PHASE変更選択状態に FSEL(FREE画面登録)[PHASE]を格納
		set_chg_phase = lcd_set.lcd3.meter_free_sel[dispsts.lcdset[SET_DSP_LEVEL1]-1][SET_FREE_PHASE];
		//// VALUE変更選択状態に FSEL(FREE画面登録)[VALUE]を格納
		set_chg_value = lcd_set.lcd3.meter_free_sel[dispsts.lcdset[SET_DSP_LEVEL1]-1][SET_FREE_VALUE];
		//// 計測値表示以外[3]を0クリア
		dispsts.lcdset[SET_DSP_LEVEL3] = 0;
//@[A108] 2015-01-14 変更(三並) start
//@		//// FREE選択を1に戻す
//@		set_work =1;
		//// FREE選択を0とし、ITEMチェックを行う。
		set_work =0;
		//// ITEMテーブル作成を呼び出す。
		set_itemtbl_FREES();
		//// Loop 1 start
		for(work = 1 ;work < set_itemmenu_tblcnt ;work++ )
		{
			/////【設定しているITEMがテーブルに格納されている場合】
			if( set_chg_item == (set_itemmenu_tbl[work]+1) )
			{
				////// FREE選択ワークへテーブルNoを格納する。
				set_work = work;
				////// Loop 1 end
				break;
			}
		}
		//// Loop 1 end
		////【設定しているITEMがテーブルにない場合】
		if(set_work == 0)
		{
			//// 非表示ITEMのため、各要素を初期化する。
			//// ITEM変更選択状態を未登録にする。
			set_chg_item = 0;
			//// PHASE変更選択状態を初期値とする。
			set_chg_phase = 0;
			//// VALUE変更選択状態を初期値とする。
			set_chg_value = 0;
		}
		//// FREE選択を1に戻す
		set_work =1;
//@[A108] 2015-01-14 変更(三並) end
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: FREE_SEL_1/4PL設定値変更表示								
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.8.2													
  機能 			: set_14pl_mod_dspの設定値変更を行う。						
  呼出し		: void set_14pl_mod_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_14pl_mod_dsp(void)
{
	///タイトル表示(SET:F_SEL:1/4P_L)
	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		///設定メニュータイトル表示(LIB.LCD.4)を実行する
		lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_FSEL,menu19_tbl[dispsts.lcdset[SET_DSP_LEVEL1]-1]);
	}
	///【その他】
	else
	{
		///設定メニュータイトル表示(LIB.LCD.4)を実行する
		lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_FSEL,menu19_v_tbl[dispsts.lcdset[SET_DSP_LEVEL1]-1]);
	}

	///1行目ガイド表示(ITEM:PHA:VAL)
//@[A108] 2015-01-14 変更(三並) start
//@	///【ITEM変更選択状態が0以外】
//@	if(set_chg_item != 0)
	///【ITEM変更選択状態が0以外且、ITEM選択可能の場合】
	if((set_chg_item != 0) && (set_itemmenu_tblcnt > 1))
	{
//@[A108] 2015-01-14 変更(三並) end
//@ [B024] 2015-02-18 変更(三並)start
//@		////【電流】
//@		if(set_chg_item == SET_DSP_ITEM_A)
//@		{
//@			/////【value変更選択状態が2(D_MAX)の時】
//@			if( set_chg_value == 2)
//@			{
//@				//////ガイド表示FSEL用(LIB.LCD.3)を実行する
//@				lcd_disp_guide_set(0x07,
//@					set19_item_tbl[set_chg_item-1],
//@					NULL,
//@					set19_value_a_tbl[set_chg_value]);
//@			}
//@			/////その他
//@			else
//@			{
//@				//////ガイド表示FSEL用(LIB.LCD.3)を実行する
//@				lcd_disp_guide_set(0x07,
//@					set19_item_tbl[set_chg_item-1],
//@					set19_phase_an_tbl[set_chg_phase],
//@					set19_value_a_tbl[set_chg_value]);
//@			}
//@		}
//@		////【電圧】
//@		else if(set_chg_item == SET_DSP_ITEM_V)
//@		{
//@			/////【value変更選択状態が0(CURRENT)の時】
//@			if(set_chg_value == 0)
//@			{
//@				//////ガイド表示FSEL用(LIB.LCD.3)を実行する
//@				lcd_disp_guide_set(0x07,
//@					set19_item_tbl[set_chg_item-1],
//@					set19_phase_vn_tbl[set_chg_phase],
//@					set19_value_pf_tbl[set_chg_value]);
//@			}
//@			/////その他
//@			else
//@			{
//@				//////ガイド表示FSEL用(LIB.LCD.3)を実行する
//@				lcd_disp_guide_set(0x07,
//@					set19_item_tbl[set_chg_item-1],
//@					NULL,
//@					set19_value_pf_tbl[set_chg_value]);
//@			}
//@		}
//@		////【電力、無効電力、電力量、電力量(回生)、無効電力量の場合】
//@		else if( (set_chg_item == SET_DSP_ITEM_W) ||
//@				 (set_chg_item == SET_DSP_ITEM_VAR) ||
//@				 (set_chg_item == SET_DSP_ITEM_EP) ||
//@				 (set_chg_item == SET_DSP_ITEM_EPREG) ||
//@				 (set_chg_item == SET_DSP_ITEM_EQ))
//@		{
//@			/////ガイド表示FSEL用(LIB.LCD.3)を実行する
//@			lcd_disp_guide_set(0x07,
//@				set19_item_tbl[set_chg_item-1],
//@				NULL,
//@				set19_value_a_tbl[set_chg_value]);
//@		}
//@		////【力率】
//@		else if(set_chg_item == SET_DSP_ITEM_PF)
//@		{
//@			/////ガイド表示FSEL用(LIB.LCD.3)を実行する
//@			lcd_disp_guide_set(0x07,
//@				set19_item_tbl[set_chg_item-1],
//@				NULL,
//@				set19_value_pf_tbl[set_chg_value]);
//@		}
//@		////【周波数】
//@		else if(set_chg_item == SET_DSP_ITEM_HZ)
//@		{
//@			/////ガイド表示FSEL用(LIB.LCD.3)を実行する
//@			lcd_disp_guide_set(0x07,
//@				set19_item_tbl[set_chg_item-1],
//@				NULL,
//@				set19_value_hz_tbl[set_chg_value]);
//@		}
//@		////【高調波】
//@		else if(set_chg_item == SET_DSP_ITEM_HI_A)
//@		{
//@			/////【VALUE変更選択状態が最大値の場合】
//@			if(set_chg_value >= SET_DSP_FREE_V_MA_1st)
//@			{
//@				//////ガイド表示FSEL用(LIB.LCD.3)を実行する
//@				lcd_disp_guide_set(0x07,
//@					set19_item_tbl[set_chg_item-1],
//@//@[A108] 2015-01-14 変更(三並) start
//@//@					set19_phase_an_tbl[set_chg_phase],
//@					NULL,
//@//@[A108] 2015-01-14 変更(三並) end
//@					set19_value_hipm_tbl[( set_chg_value - SET_DSP_FREE_V_MA_1st)]);
//@			}
//@			/////【VALUE値がCURRENT総合以上】
//@			else if(set_chg_value >= SET_DSP_FREE_V_CU_ALL)
//@			{
//@				//////ガイド表示FSEL用(LIB.LCD.3)を実行する
//@				lcd_disp_guide_set(0x07,
//@					set19_item_tbl[set_chg_item-1],
//@					set19_phase_an_tbl[set_chg_phase],
//@					set19_value_hipc_tbl[ ( set_chg_value - SET_DSP_FREE_V_CU_ALL )]);
//@			}
//@//@[A108] 2015-01-14 追加(三並) start
//@			/////【VALUE値が D_MAX】
//@			else if(set_chg_value == SET_DSP_FREE_V_DMAX)
//@			{
//@				//////ガイド表示FSEL用(LIB.LCD.3)を実行する
//@				lcd_disp_guide_set(0x07,
//@					set19_item_tbl[set_chg_item-1],
//@					NULL,
//@					set19_value_a_tbl[set_chg_value]);
//@			}
//@//@[A108] 2015-01-14 追加(三並) end
//@			else
//@			{
//@				//////ガイド表示FSEL用(LIB.LCD.3)を実行する
//@				lcd_disp_guide_set(0x07,
//@					set19_item_tbl[set_chg_item-1],
//@					set19_phase_an_tbl[set_chg_phase],
//@					set19_value_a_tbl[set_chg_value]);
//@			}
//@		}
//@		////【含有】
//@		else if(set_chg_item == SET_DSP_ITEM_HI_P)
//@		{
//@			/////ガイド表示FSEL用(LIB.LCD.3)を実行する
//@			lcd_disp_guide_set(0x07,
//@				set19_item_tbl[set_chg_item-1],
//@				set19_phase_an_tbl[set_chg_phase],
//@				set19_value_hipc_tbl[set_chg_value]);
//@		}
//@		////【漏電】
//@		else if(set_chg_item == SET_DSP_ITEM_IO)
//@		{
//@			/////【value値チェック】
//@			switch(set_chg_value)
//@			{
//@				////CURRENTフィルターON
//@				case SET_DSP_FREE_V_CU_F_ON:
//@					/////ガイド表示FSEL用(LIB.LCD.3)を実行する
//@					lcd_disp_guide_set(0x07, set19_item_tbl[set_chg_item-1], NULL, set19_value_io_tbl[LISTPOS_FREE_V_CU_F_ON]);
//@					break;
//@				////DEMANDフィルターON
//@				case SET_DSP_FREE_V_DE_F_ON:
//@					/////ガイド表示FSEL用(LIB.LCD.3)を実行する
//@					lcd_disp_guide_set(0x07, set19_item_tbl[set_chg_item-1], NULL, set19_value_io_tbl[LISTPOS_FREE_V_DE_F_ON]);
//@					break;
//@				////D_MAXフィルターON
//@				case SET_DSP_FREE_V_DMA_F_ON:
//@					/////ガイド表示FSEL用(LIB.LCD.3)を実行する
//@					lcd_disp_guide_set(0x07, set19_item_tbl[set_chg_item-1], NULL, set19_value_io_tbl[LISTPOS_FREE_V_DMA_F_ON]);
//@					break;
//@				////CURRENTフィルターOFF
//@				case SET_DSP_FREE_V_CU_F_OFF:
//@					/////ガイド表示FSEL用(LIB.LCD.3)を実行する
//@					lcd_disp_guide_set(0x07, set19_item_tbl[set_chg_item-1], NULL, set19_value_io_tbl[LISTPOS_FREE_V_CU_F_OFF]);
//@					break;
//@				////DEMANDフィルターOFF
//@				case SET_DSP_FREE_V_DE_F_OFF:
//@					/////ガイド表示FSEL用(LIB.LCD.3)を実行する
//@					lcd_disp_guide_set(0x07, set19_item_tbl[set_chg_item-1], NULL, set19_value_io_tbl[LISTPOS_FREE_V_DE_F_OFF]);
//@					break;
//@				////D_MAXフィルターOFF
//@				case SET_DSP_FREE_V_DMA_F_OFF:
//@					/////ガイド表示FSEL用(LIB.LCD.3)を実行する
//@					lcd_disp_guide_set(0x07, set19_item_tbl[set_chg_item-1], NULL, set19_value_io_tbl[LISTPOS_FREE_V_DMA_F_OFF]);
//@					break;
//@				default:
//@					//////無処理
//@					break;
//@			}
//@		}
		//// 現在の設定にてFREES設定用にガイド設定関数<A.11>を呼び出しガイド行を設定する。
		set_frees_guidset_lcd(0x07,set_chg_item,set_chg_phase,set_chg_value);
//@ [B024] 2015-02-18 変更(三並)end
	}
	///【その他】
	else
	{
		////ガイド表示FSEL用(LIB.LCD.3)を実行する
		lcd_disp_guide_set(0x07,NULL,NULL,NULL);
	}
	
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	///【スイッチ押下チェック】
	switch(sw_data)
	{
		////項目ボタン
		case SW_ITEM:
//@[A108] 2015-01-14 変更(三並) start
//@			/////計測値表示以外[3]にITEM選択画面をセット
//@			dispsts.lcdset[SET_DSP_LEVEL3] = SET_DSP_FREE_ITEMSEL;
//@			/////FREE選択に0を格納
//@			set_work =0;
//@			/////フォーカス位置を0クリア
//@			F_pos = 0;
			/////【ITEM数が1より大きい場合(未登録以外にある場合)】
			if( set_itemmenu_tblcnt > 1)
			{
				/////計測値表示以外[3]にITEM選択画面をセット
				dispsts.lcdset[SET_DSP_LEVEL3] = SET_DSP_FREE_ITEMSEL;
//@[B021] 2015-03-11 変更(三並) start
//@				/////FREE選択に0を格納
//@				set_work =0;
				///// FREES設定用ITEMリスト位置取得処理を実行結果をFREE選択にを格納する。
				set_work = get_frees_itemfpos(set_chg_item);
//@[B021] 2015-03-11 変更(三並) end
				/////フォーカス位置を0クリア
				F_pos = 0;
			}
//@[A108] 2015-01-14 変更(三並) end
			break;
		//// 相ボタン
		case SW_PHASE:
//@[A108] 2015-01-14 変更(三並) start
//@			/////【ITEM変更選択状態 が 電流・無効電流・電力量(消費)・電力量(回生)
//@			/////				無効電力量・力率・周波数・漏洩電流 のいずれかの場合】
//@			if( (set_chg_item == SET_DSP_ITEM_W)||
//@				(set_chg_item == SET_DSP_ITEM_VAR)||
//@				(set_chg_item == SET_DSP_ITEM_EP)||
//@				(set_chg_item == SET_DSP_ITEM_EPREG)||
//@				(set_chg_item == SET_DSP_ITEM_EQ)||
//@				(set_chg_item == SET_DSP_ITEM_PF)||
//@				(set_chg_item == SET_DSP_ITEM_HZ)||
//@				(set_chg_item == SET_DSP_ITEM_IO))
//@			{
//@				/////無処理
//@			}
//@			/////【その他】
//@			else
//@			{
//@				//////上記以外はPHASE選択項目有の為、PHASE選択画面へ
//@				dispsts.lcdset[SET_DSP_LEVEL3] = SET_DSP_FREE_PHASESEL;
//@				//////FREE選択に0を格納
//@				set_work =0;
//@				//////フォーカス位置を0クリア
//@				F_pos = 0;
//@			}
			/////【ITEM変更選択状態が設定されている場合】
			if( set_chg_item > 0)
			{
				//////【ITEM変更選択状態 が 電流・無効電流・電力量(消費)・電力量(回生)
				//////				無効電力量・力率・周波数・漏洩電流 のいずれかの場合】
				if( (set_chg_item == SET_DSP_ITEM_W)||
					(set_chg_item == SET_DSP_ITEM_VAR)||
					(set_chg_item == SET_DSP_ITEM_EP)||
					(set_chg_item == SET_DSP_ITEM_EPREG)||
					(set_chg_item == SET_DSP_ITEM_EQ)||
					(set_chg_item == SET_DSP_ITEM_PF)||
					(set_chg_item == SET_DSP_ITEM_HZ)||
					(set_chg_item == SET_DSP_ITEM_IO))
				{
					///////無処理
				}
//@[B021] 2015-03-11 追加(三並) start
				//////【VALUE変更選択状態 が D_MAX,MAX,D_MAX_Pの場合】
				else if( ( ( set_chg_item != SET_DSP_ITEM_HI_P) && (set_chg_value == SET_DSP_FREE_V_DMAX)  ) ||
						 ( set_chg_value >= SET_DSP_FREE_V_MA_1st ) ||
//@[F032] 2016-12-13 変更(三並) start
//@						 ( ( set_chg_item == SET_DSP_ITEM_V) && ( set_chg_value != SET_DSP_FREE_V_CU) )	)
						 ( ( set_chg_item == SET_DSP_ITEM_V) && ( set_chg_value != SET_DSP_FREE_V_CU) ) ||
						 ( ( set_chg_item == SET_DSP_ITEM_A) && ( set_chg_value >= SET_DSP_FREE_V_DMAX) ) )
//※電流時はD_MAX、D_MAX_Pの2項目はPHASEなしとなるため、D_MAX以上で判定を追加
//@[F032] 2016-12-13 変更(三並) end
				{
					///////無処理
				}
//@[B021] 2015-03-11 追加(三並) end
				//////【その他】
				else
				{
					///////上記以外はPHASE選択項目有の為、PHASE選択画面へ
					dispsts.lcdset[SET_DSP_LEVEL3] = SET_DSP_FREE_PHASESEL;
//@[B021] 2015-03-11 変更(三並) start
//@					///////FREE選択に0を格納
//@					set_work =0;
					/////// PHASE変更選択状態をFREE選択にを格納する。
					set_work = set_chg_phase;
//@[B021] 2015-03-11 変更(三並) end
					///////フォーカス位置を0クリア
					F_pos = 0;
				}
			}
//@[A108] 2015-01-14 変更(三並) end
			break;
		//// 値ボタン
		case SW_VALUE:
//@[A108] 2015-01-14 変更(三並) start
//@			/////【ITEM変更選択状態が 周波数 or 電力量(回生)】
//@			if( ( set_chg_item == SET_DSP_ITEM_HZ ) ||
//@				(set_chg_item == SET_DSP_ITEM_EPREG))
//@			{
//@				//////無処理
//@			}
//@			/////【その他】
//@			else
//@			{
//@				//////上記以外はVALUE選択項目有の為、VALUE選択画面へ
//@				dispsts.lcdset[SET_DSP_LEVEL3] = SET_DSP_FREE_VALUESEL;
//@				//////FREE選択に0を格納
//@				set_work =0;
//@				//////フォーカス位置を0クリア
//@				F_pos = 0;
//@			}
			/////【ITEM変更選択状態が設定されている場合】
			if( set_chg_item > 0)
			{
				/////【ITEM変更選択状態が 周波数 or 電力量(回生)】
				if( ( set_chg_item == SET_DSP_ITEM_HZ ) ||
					(set_chg_item == SET_DSP_ITEM_EPREG))
				{
					//////無処理
				}
				/////【その他】
				else
				{
					//////上記以外はVALUE選択項目有の為、VALUE選択画面へ
					dispsts.lcdset[SET_DSP_LEVEL3] = SET_DSP_FREE_VALUESEL;
//@[B021] 2015-03-11 変更(三並) start
//@					//////FREE選択に0を格納
//@					set_work =0;
					////// FREES設定用VALUEリスト位置取得関数実行結果をFREE選択にを格納する。
					set_work = get_frees_valuefpos(set_chg_item,set_chg_value);
//@[B021] 2015-03-11 変更(三並) end
					//////フォーカス位置を0クリア
					F_pos = 0;
				}
			}
//@[A108] 2015-01-14 変更(三並) end
			break;
		//// 確定ボタン
		case SW_ENTER:
			/////【ITEM変更選択状態・PHASE変更選択状態・VALUE変更選択状態 のいずれかが変更された場合 】
			if( ( set_chg_item  != lcd_set.lcd3.meter_free_sel[dispsts.lcdset[SET_DSP_LEVEL1]-1][SET_FREE_ITEM] ) ||
				( set_chg_phase != lcd_set.lcd3.meter_free_sel[dispsts.lcdset[SET_DSP_LEVEL1]-1][SET_FREE_PHASE] ) ||
				( set_chg_value != lcd_set.lcd3.meter_free_sel[dispsts.lcdset[SET_DSP_LEVEL1]-1][SET_FREE_VALUE] )
			)
			{
				//////変更許可画面を表示
				dispsts.lcdset[SET_DSP_LEVEL3] = SET_DSP_FREE_PROC;
				////// 変更選択状態をNOに設定
				set_chg_sts = NO;
			}
			/////【その他】
			else
			{
				//////親画面を表示
				dispsts.lcdset[SET_DSP_LEVEL2] = OFF;
				////フォーカス位置を0クリア
				F_pos = 0;
			}
			break;
		////メニューボタン
		case (ushort)SW_MENU:
			/////親画面を表示
			dispsts.lcdset[SET_DSP_LEVEL2] = OFF;
			////フォーカス位置を0クリア
			F_pos = 0;
			break;
		////その他
		default:
			/////ITEM・PHASE・VALUE画面を非表示
			dispsts.lcdset[SET_DSP_LEVEL3] = 0;
			break;
	}
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: FREE_SEL_1/4PL_ITEM設定値変更表示							
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.8.2.1												
  機能 			: set_14pl_i_mod_dspの設定値変更を行う。					
  呼出し		: void set_14pl_i_mod_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_14pl_i_mod_dsp(void)
{
	uchar list_max_cnt = 0;			///ローカルデータ: 最大リスト表示数(初期値：0)
	uchar work = 0;					///ローカルデータ: 表示上のフォーカス位置(初期値：0)
	uchar option = 0x00;			///ローカルデータ: オプション内容(▼：0x01/▲：0x02/▼▲：0x03)(初期値：0)
	
	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////最大リスト表示数にリスト表示できる数(横)を格納
		list_max_cnt = SET_FREE_NUM;
	}
	///【その他】
	else
	{
		////最大リスト表示数にリスト表示できる数(縦)を格納
		list_max_cnt = SET_FREE_VNUM;
	}
//@[A108] 2015-01-14 変更(三並) start
//@	///【内容数 が リスト最大個数 超過】
//@	if(SET_DSP_ITEM_IO > list_max_cnt)
	///【ITEM数 が リスト最大個数 超過】
	if(set_itemmenu_tblcnt > list_max_cnt)
//@[A108] 2015-01-14 変更(三並) end
	{
		////【仮想フォーカス位置 が (メニュー表示開始位置 + 最大リスト表示数 以上】
		if( set_work >= (F_pos + list_max_cnt))
		{
			/////表示開始位置を一つ上げる
			F_pos = (set_work - list_max_cnt + 1);
			/////フォーカスの位置を末尾にする
			work = (list_max_cnt - 1);
		}
		////【仮想フォーカス位置が 表示開始位置より小さい】
		else if( set_work < F_pos)
		{
			/////表示開始位置を一つ下げる
			F_pos--;
		
			/////フォーカスの位置を先頭にする
			work = 0;
		}
		////表示リストの切り替えが無くリスト内を上下する場合
		////【その他】
		else
		{
			/////フォーカス位置は仮想フォーカスから表示開始位置を引いた値
			work = (set_work - F_pos);
		}
		////【表示開始位置が0】
		if(F_pos == SET_ITEM_F0)
		{
			/////オプション(▼)
			option = LCD_PDMENU_OPT_DOWNGRF;
		}
		////【(表示開始位置 + 最大リスト表示数)が表示開始位置と同値】
//@[A108] 2015-01-14 変更(三並) start
//@		else if((F_pos + list_max_cnt) == SET_DSP_ITEM_IO)
		else if((F_pos + list_max_cnt) == set_itemmenu_tblcnt)
//@[A108] 2015-01-14 変更(三並) end
		{
			/////オプション(▲)
			option = LCD_PDMENU_OPT_UPGRF;
		}
		////【その他】
		else
		{
			/////オプション(▼▲)
			option = (LCD_PDMENU_OPT_DOWNGRF | LCD_PDMENU_OPT_UPGRF);
		}
	}
	///【その他】
	else
	{
		////メニュー用フォーカス位置に仮想フォーカス位置を代入
		work = set_work;
//@[A108] 2015-01-14 変更(三並) start
//@		////リスト最大数を漏電位置とする。
//@		list_max_cnt = SET_DSP_ITEM_IO;
		////リスト最大数をITEM数とする。
		list_max_cnt = set_itemmenu_tblcnt;
//@[A108] 2015-01-14 変更(三並) end
	}

	///タイトル表示(SET:F_SEL:選択)
	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		///設定メニュータイトル表示(LIB.LCD.4)を実行する
		lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_FSEL,menu19_tbl[dispsts.lcdset[SET_DSP_LEVEL1]-1]);
	}
	///【その他】
	else
	{
		///設定メニュータイトル表示(LIB.LCD.4)を実行する
		lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_FSEL,menu19_v_tbl[dispsts.lcdset[SET_DSP_LEVEL1]-1]);
	}

	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
//@[A108] 2015-01-14 変更(三並) start
//@		lcd_disp_pdmenu( 1, 0, &set19_item_tbl[F_pos], list_max_cnt, work, "ITEM", lcd_set.lcd1.directin, option);
		lcd_disp_pdmenu( 1, 0, &set_itemview_tbl[F_pos], list_max_cnt, work, " ITEM", lcd_set.lcd1.directin, option);
//@[A108] 2015-01-14 変更(三並) end
	}
	///【その他】
	else
	{
		////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
//@[A108] 2015-01-14 変更(三並) start
//@		lcd_disp_pdmenu( 7, 4, &set19_item_tbl[F_pos], list_max_cnt, work, "ITEM", lcd_set.lcd1.directin, option);
		lcd_disp_pdmenu( 7, 4, &set_itemview_tbl[F_pos], list_max_cnt, work, " ITEM", lcd_set.lcd1.directin, option);
//@[A108] 2015-01-14 変更(三並) end
	}
//@[B021] 2015-03-11 変更(三並) start
//@	//1行目ガイド表示(ITEM:PHA:VAL)
//@	//ガイド表示FSEL用(LIB.LCD.3)を実行する
//@	lcd_disp_guide_set(0x06,NULL,NULL,NULL);
	set_frees_guidset_lcd(0x06,set_chg_item,set_chg_phase,set_chg_value);
//@[B021] 2015-03-11 変更(三並) end
	
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	///【スイッチ押下チェック】
	switch(sw_data)
	{
		////ENTER
		case (ushort)SW_ENTER:
//@[A108] 2015-01-14 変更(三並) start
//@			/////ITEM変更選択状態に(FREE選択+1)を格納
//@			set_chg_item = (set_work+1);
			/////【選択位置が0xFF(-)の場合】
			if(set_itemmenu_tbl[set_work] == 0xFF)
			{
				////// 未登録選択Mのため、各要素を初期化する。
				////// ITEM変更選択状態を未登録にする。
				set_chg_item = 0;
				////// PHASE変更選択状態を初期値とする。
				set_chg_phase = 0;
				////// VALUE変更選択状態を初期値とする。
				set_chg_value = 0;
			}
			/////【その他】
			else
			{
				//////【ITEM変更された場合】
				if(set_chg_item != (set_itemmenu_tbl[set_work]+1))
				{
					/////// ITEM変更選択状態に(FREE選択+1)を格納
					set_chg_item = set_itemmenu_tbl[set_work]+1;
					/////// 0:1相、1-2相間をデフォルトとする。
					set_chg_phase = SET_DSP_FREE_P_1;
					///////【高調波の場合】
					if( set_chg_item == SET_DSP_ITEM_HI_A )
					{
						//////// 4：CURRENT_総合をデフォルトとする。
						set_chg_value = SET_DSP_FREE_V_CU_ALL;
					}
					///////【その他】
					else
					{
						//////// 0:CURRENTをデフォルトとする。
						set_chg_value = SET_DSP_FREE_V_CU;
					}
				}
			}
//@[A108] 2015-01-14 変更(三並) end
			/////親画面表示
			dispsts.lcdset[SET_DSP_LEVEL3] = 0;
			break;
		//// メニューボタン
		case (ushort)SW_MENU:
			/////親画面表示
			dispsts.lcdset[SET_DSP_LEVEL3] = 0;
			break;
		//// Down
		case (ushort)SW_DOWN:
			/////【FREE選択が最大アイテム数未満】
//@[A108] 2015-01-14 変更(三並) start
//@			if((set_work) < (SET_DSP_ITEM_IO-1) )
			if((set_work) < (set_itemmenu_tblcnt - 1) )
//@[A108] 2015-01-14 変更(三並) end
			{
				//////FREE画面をずらす(ｲﾝｸﾘﾒﾝﾄ)
				set_work++;
			}
//@[B021] 2015-02-19 壬生(追加) start
			/////【FREE画面が最下段】
			else
			{
				//////FREE画面を最上段に移動
				set_work = 0;
				//////メニュー表示開始位置を最上段に移動
				F_pos = 0;
			}
//@[B021] 2015-02-19 壬生(追加) end
			break;
		//// Up
		case (ushort)SW_UP:
			/////【FREE画面が0より大きい場合】
			if((set_work) > 0)
			{
				//////FREE画面をずらす(ﾃﾞｸﾘﾒﾝﾄ)
				set_work--;
			}
//@[B021] 2015-02-19 壬生(追加) start
			/////【FREE画面が0】
			else
			{
				//////FREE画面を最下段に移動
				set_work = (set_itemmenu_tblcnt - 1);
				//////【リスト最大数が表示可能メニュー数以上】
				if(list_max_cnt != set_itemmenu_tblcnt )
				{
					///////メニュー表示開始位置を最下段に移動
					F_pos = (set_work - list_max_cnt);
				}
				//////【その他】
				else
				{
					///////メニュー表示開始位置を最上段に移動
					F_pos = 0;
				}
			}
//@[B021] 2015-02-19 壬生(追加) end
			break;
		//// 相ボタン
		case (ushort)SW_PHASE:
//@[A108] 2015-01-14 変更(三並) start
//@			/////【ITEM変更選択状態 が 電流・無効電流・電力量(消費)・電力量(回生)
//@			/////				無効電力量・力率・周波数・漏洩電流 のいずれかの場合】
//@			if( (set_chg_item == SET_DSP_ITEM_W)||
//@				(set_chg_item == SET_DSP_ITEM_VAR)||
//@				(set_chg_item == SET_DSP_ITEM_EP)||
//@				(set_chg_item == SET_DSP_ITEM_EPREG)||
//@				(set_chg_item == SET_DSP_ITEM_EQ)||
//@				(set_chg_item == SET_DSP_ITEM_PF)||
//@				(set_chg_item == SET_DSP_ITEM_HZ)||
//@				(set_chg_item == SET_DSP_ITEM_IO))
//@			{
//@				/////無処理
//@			}
//@			/////【その他】
//@			else
//@			{
//@				//////PHASE選択画面表示
//@				dispsts.lcdset[SET_DSP_LEVEL3] = SET_DSP_FREE_PHASESEL;
//@				//////FREE画面を0にする
//@				set_work =0;
//@			}
			/////【ITEM変更選択状態が設定されている場合】
			if( set_chg_item > 0)
			{
				//////【ITEM変更選択状態 が 電流・無効電流・電力量(消費)・電力量(回生)
				//////				無効電力量・力率・周波数・漏洩電流 のいずれかの場合】
				if( (set_chg_item == SET_DSP_ITEM_W)||
					(set_chg_item == SET_DSP_ITEM_VAR)||
					(set_chg_item == SET_DSP_ITEM_EP)||
					(set_chg_item == SET_DSP_ITEM_EPREG)||
					(set_chg_item == SET_DSP_ITEM_EQ)||
					(set_chg_item == SET_DSP_ITEM_PF)||
					(set_chg_item == SET_DSP_ITEM_HZ)||
					(set_chg_item == SET_DSP_ITEM_IO))
				{
					///////無処理
				}
//@[B021] 2015-03-11 追加(三並) start
				//////【VALUE変更選択状態 が D_MAX,MAXの場合】
				else if( ( ( set_chg_item != SET_DSP_ITEM_HI_P) && (set_chg_value == SET_DSP_FREE_V_DMAX)  ) ||
						 ( set_chg_value >= SET_DSP_FREE_V_MA_1st ) ||
//@[F032] 2016-12-13 変更(三並) start
//@						 ( ( set_chg_item == SET_DSP_ITEM_V) && ( set_chg_value != SET_DSP_FREE_V_CU) )	)
						 ( ( set_chg_item == SET_DSP_ITEM_V) && ( set_chg_value != SET_DSP_FREE_V_CU) ) ||
						 ( ( set_chg_item == SET_DSP_ITEM_A) && ( set_chg_value >= SET_DSP_FREE_V_DMAX) ) )
//※電流時はD_MAX、D_MAX_Pの2項目はPHASEなしとなるため、D_MAX以上で判定を追加
//@[F032] 2016-12-13 変更(三並) end
				{
					///////無処理
				}
//@[B021] 2015-03-11 追加(三並) end
				//////【その他】
				else
				{
					///////PHASE選択画面表示
					dispsts.lcdset[SET_DSP_LEVEL3] = SET_DSP_FREE_PHASESEL;
//@[B021] 2015-03-11 変更(三並) start
//@					//////FREE選択に0を格納
//@					set_work =0;
					/////// PHASE変更選択状態をFREE選択にを格納する。
					set_work = set_chg_phase;
//@[B021] 2015-03-11 変更(三並) end
					///////表示開始位置を0クリア
					F_pos=0;
				}
			}
//@[A108] 2015-01-14 変更(三並) end
			break;
		//// 値ボタン
		case (ushort)SW_VALUE:
//@[A108] 2015-01-14 変更(三並) start
//@			/////【ITEM変更選択状態が 周波数 or 電力量(回生)】
//@			if( ( set_chg_item == SET_DSP_ITEM_HZ ) ||
//@				(set_chg_item == SET_DSP_ITEM_EPREG))
//@			{
//@				/////無処理
//@			}
//@			/////【その他】
//@			else
//@			{
//@				//////VALUE選択画面表示
//@				dispsts.lcdset[SET_DSP_LEVEL3] = SET_DSP_FREE_VALUESEL;
//@				//////FREE画面を0にする
//@				set_work =0;
//@			}
			/////【ITEM変更選択状態が設定されている場合】
			if( set_chg_item > 0)
			{
				//////【ITEM変更選択状態が 周波数 or 電力量(回生)】
				if( ( set_chg_item == SET_DSP_ITEM_HZ ) ||
					(set_chg_item == SET_DSP_ITEM_EPREG))
				{
					///////無処理
				}
				//////【その他】
				else
				{
					///////VALUE選択画面表示
					dispsts.lcdset[SET_DSP_LEVEL3] = SET_DSP_FREE_VALUESEL;
//@[B021] 2015-03-11 変更(三並) start
//@					//////FREE選択に0を格納
//@					set_work =0;
					////// FREES設定用VALUEリスト位置取得関数実行結果をFREE選択にを格納する。
					set_work = get_frees_valuefpos(set_chg_item,set_chg_value);
//@[B021] 2015-03-11 変更(三並) end
					/////// 表示開始位置を0クリア
					F_pos=0;
				}
			}
//@[A108] 2015-01-14 変更(三並) end
			break;
		////その他
		default:
			/////無処理
			break;
	}
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: FREE_SEL_1/4PL_Phase設定値変更表示						
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.8.2.2												
  機能 			: set_14pl_p_mod_dspの設定値変更を行う。					
  呼出し		: void set_14pl_p_mod_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_14pl_p_mod_dsp(void)
{
	uchar list_max_cnt = 0;			///ローカルデータ： 最大リスト表示数
	uchar work = 0;					///ローカルデータ： 表示上のフォーカス位置
	uchar option = 0x00;			///ローカルデータ： オプション内容(▼：0x01/▲：0x02/▼▲：0x03)
	const uchar** pMenuTbl;			///ローカルデータ： メニューテーブルポインタ
	uchar menu_list_max;			///ローカルデータ： メニューリスト最大個数

	///極数等にてN相表示があるか判定
	///【極数が3 または 機種が NF以外 または CT定格電流が250以下】
	if ((d_set_mon.etr.etr1.pole == POLE_3)
	 || ((d_set_mon.etr.etr1.btype != NF) && (d_set_mon.etr.etr1.ict <= CT_RATIO_250A)))
	{
		////N相なし
		////【ITEM変更選択状態 が 電圧】
		if(set_chg_item == SET_DSP_ITEM_V)
		{
			/////メニューテーブルに電圧テーブルを格納
			pMenuTbl = set19_phase_v_tbl;
			/////メニューリスト最大個数に最大電圧個数を格納
			menu_list_max = SET_SET19_PHASE_V_NUM;
		}
		////【その他】
		else
		{
			/////メニューテーブルに電流テーブルを格納
			pMenuTbl = set19_phase_an_tbl;
			/////メニューリスト最大個数に電流個数を格納
			menu_list_max = SET_SET19_PHASE_AN_NUM-1;
		}
	}
	///【その他】
	else
	{
		////N相あり
		////【ITEM変更選択状態が 電圧】
		if(set_chg_item == SET_DSP_ITEM_V)
		{
			/////メニューテーブルに電圧テーブル(N有)を格納
			pMenuTbl = set19_phase_vn_tbl;
			/////メニューリスト最大個数に最大電圧個数(N有)を格納
			menu_list_max = SET_SET19_PHASE_VN_NUM;
		}
		////【その他】
		else
		{
			/////メニューテーブルに電流テーブル(N有)を格納
			pMenuTbl = set19_phase_an_tbl;
			/////メニューリスト最大個数に電流個数(N有)を格納
			menu_list_max = SET_SET19_PHASE_AN_NUM;
		}
	}
	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////最大リスト表示数にFREE選択表示(横)画面最大を格納
		list_max_cnt = SET_FREE_NUM;
	}
	///【その他】
	else
	{
		////最大リスト表示数にFREE選択表示(縦)画面最大を格納
		list_max_cnt = SET_FREE_VNUM;
	}
	///(内容数 が リスト最大個数 超過)
	if(menu_list_max > list_max_cnt)
	{
		////【仮想フォーカス位置 >= (メニュー表示開始位置 + リスト最大個数)以上】
		if( set_work >= (F_pos + list_max_cnt))
		{
			/////表示開始位置を一つ上げる
			F_pos = (set_work - list_max_cnt + 1);
			/////フォーカスの位置を末尾にする
			work = (list_max_cnt - 1);
		}
		////【仮想フォーカス位置が 表示開始位置より小さい場合】
		else if( set_work < F_pos)
		{
			/////表示開始位置を一つ下げる
			F_pos--;
		
			/////フォーカスの位置を先頭にする
			work = 0;
		}
		////【その他】
		else
		{
			/////フォーカス位置は仮想フォーカスから表示開始位置を引いた値
			work = (set_work - F_pos);
		}
		////【表示開始位置が0】
		if(F_pos == SET_ITEM_F0)
		{
			/////オプション(▼)
			option = LCD_PDMENU_OPT_DOWNGRF;
		}
		////【(表示開始位置 + 最大リスト表示数)が表示開始位置と同値】
		else if((F_pos + list_max_cnt) == (menu_list_max))
		{
			/////オプション(▲)
			option = LCD_PDMENU_OPT_UPGRF;
		}
		////【その他】
		else
		{
			/////オプション(▼▲)
			option = (LCD_PDMENU_OPT_DOWNGRF | LCD_PDMENU_OPT_UPGRF);
		}
	}
	///【その他】
	else
	{
		////メニュー用フォーカス位置に仮想フォーカス位置を代入
		work = set_work;
		////リスト最大数をメニュー数とする。
		list_max_cnt = menu_list_max;
	}	

	///タイトル表示(SET:F_SEL:選択)
	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		///設定メニュータイトル表示(LIB.LCD.4)を実行する
		lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_FSEL,menu19_tbl[dispsts.lcdset[SET_DSP_LEVEL1]-1]);
	}
	///【その他】
	else
	{
		///設定メニュータイトル表示(LIB.LCD.4)を実行する
		lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_FSEL,menu19_v_tbl[dispsts.lcdset[SET_DSP_LEVEL1]-1]);
	}

	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
		lcd_disp_pdmenu( 1, 5, pMenuTbl+F_pos, list_max_cnt, work, " PHASE", lcd_set.lcd1.directin, option);
	}
	///【その他】
	else
	{
		////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
		lcd_disp_pdmenu( 7, 4, pMenuTbl+F_pos, list_max_cnt, work, " PHASE", lcd_set.lcd1.directin, option);
	}
	
	///1行目ガイド表示(ITEM:PHA:VAL)
//@ [B021] 2015-03-10 変更(三並)start
//@	/////ガイド表示FSEL用(LIB.LCD.3)を実行する
//@	lcd_disp_guide_set(0x05,
//@		set19_item_tbl[set_chg_item-1],
//@		NULL,
//@		NULL);
	/// 現在の設定にてFREES設定用にガイド設定関数<A.11>を呼び出しガイド行を設定する。
	set_frees_guidset_lcd(0x05,set_chg_item,set_chg_phase,set_chg_value);
//@ [B021] 2015-03-10 変更(三並)end
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// Enter
		case (ushort)SW_ENTER:
			/////【電圧の時】
			if(set_chg_item == SET_DSP_ITEM_V)
			{
				//////相選択の為、VALUEを初期化する。
				set_chg_value = 0;
			}
			/////【電流or高調波電流の時】
			else if((set_chg_item == SET_DSP_ITEM_A) || (set_chg_item == SET_DSP_ITEM_HI_A))
			{
//@[A108] 2015-01-14 変更(三並) start
//@				//////【D_MAXの時】
//@				if(set_chg_value == 2)
//@				{
//@					///////D_MAX時はCURRENTに変更
//@					set_chg_value = 0;
//@				}
				//////【D_MAXの時】
				if(set_chg_value == 2)
				{
//@[B021] 2015-03-11 変更(三並) start
//@					///////D_MAX時はDEMANDに変更
//@					set_chg_value = 1;
					///////【高調波電流の時】
					if(set_chg_item == SET_DSP_ITEM_HI_A)
					{
						//////// VALUE変更選択状態を総合現在値に設定する。
						set_chg_value = SET_DSP_FREE_V_CU_ALL;
					}
					else
					{
						//////// D_MAX時はCURRENTに変更
						set_chg_value = SET_DSP_FREE_V_CU;
					}
//@[B021] 2015-03-11 変更(三並) end
				}
				//////【VALUEが高調波最大値に設定されている場合】
				else if(set_chg_value >= SET_DSP_FREE_V_MA_1st)
				{
					/////// VALUE変更選択状態を総合現在値に設定する。
					set_chg_value = SET_DSP_FREE_V_CU_ALL;
				}
				//////【その他】
				else
				{
					///////処理なし
				}
//@[A108] 2015-01-14 変更(三並) end
			}
			/////【電圧 N相なしの時
			if( pMenuTbl == set19_phase_v_tbl )
			{
				//////【AVE選択時
				if((set_work) == (menu_list_max-1)){//AVE選択時は、N相ありと同じ値とする。
					///////N相ありと同じ値とする。
					set_chg_phase = SET_DSP_FREE_P_AVE;
				}
				//////【その他】
				else
				{
					///////連番なのでそのまま代入
					set_chg_phase = set_work;
				}
			}
			/////【その他】
			else
			{
				//////連番なのでそのまま代入
				set_chg_phase = set_work;
			}
			/////親画面表示
			dispsts.lcdset[SET_DSP_LEVEL3] = 0;
			break;
		//// メニューボタン
		case (ushort)SW_MENU:
			/////親画面表示
			dispsts.lcdset[SET_DSP_LEVEL3] = 0;
			break;
		//// Down
		case (ushort)SW_DOWN:
			/////【FREE選択が最大アイテム数未満】
			if(set_work < (menu_list_max -1))
			{
				//////FREE画面をずらす(ｲﾝｸﾘﾒﾝﾄ)
				set_work++;
			}
//@[B021] 2015-02-19 壬生(追加) start
			/////【FREE画面が最下段】
			else
			{
				//////FREE画面を最上段に移動
				set_work = 0;
				//////メニュー表示開始位置を最上段に移動
				F_pos = 0;
			}
//@[B021] 2015-02-19 壬生(追加) end
			break;
		//// Up
		case (ushort)SW_UP:
			/////【FREE画面が0超過】
			if(set_work > 0)
			{
				//////FREE画面をずらす(ﾃﾞｸﾘﾒﾝﾄ)
				set_work--;
			}
//@[B021] 2015-02-19 壬生(追加) start
			/////【FREE画面が0】
			else
			{
				//////FREE画面を最下段に移動
				set_work = (menu_list_max - 1);
				//////【リスト最大数が表示可能メニュー数以上】
				if(list_max_cnt != menu_list_max )
				{
					///////メニュー表示開始位置を最下段に移動
					F_pos = (set_work - list_max_cnt);
				}
				//////【その他】
				else
				{
					///////メニュー表示開始位置を最上段に移動
					F_pos = 0;
				}
			}
//@[B021] 2015-02-19 壬生(追加) end
			break;
		//// 項目ボタン
		case (ushort)SW_ITEM:
			/////ITEM選択画面表示
			dispsts.lcdset[SET_DSP_LEVEL3] = SET_DSP_FREE_ITEMSEL;
//@[B021] 2015-03-11 変更(三並) start
//@				/////FREE選択を0にする
//@				set_work =0;
				///// FREES設定用ITEMリスト位置取得処理を実行し、FREE選択にを格納する。
				set_work = get_frees_itemfpos(set_chg_item);
//@[B021] 2015-03-11 変更(三並) end
//@[A108] 2015-01-14 追加(壬生) start
			///// 表示開始位置を0クリア
			F_pos=0;
//@[A108] 2015-01-14 追加(壬生) end
			break;
		//// 値ボタン
		case (ushort)SW_VALUE:
			/////【ITEM変更選択状態が 周波数 or 電力量(回生)】
			if( ( set_chg_item == SET_DSP_ITEM_HZ ) ||
				(set_chg_item == SET_DSP_ITEM_EPREG))
			{
				//////無処理
			}
			/////【その他】
			else
			{
				//////VALUE選択画面表示
				dispsts.lcdset[SET_DSP_LEVEL3] = SET_DSP_FREE_VALUESEL;
//@[B021] 2015-03-11 変更(三並) start
//@				//////FREE選択に0を格納
//@				set_work =0;
				////// FREES設定用VALUEリスト位置取得関数実行結果をFREE選択にを格納する。
				set_work = get_frees_valuefpos(set_chg_item,set_chg_value);
//@[B021] 2015-03-11 変更(三並) end
//@[A108] 2015-01-14 追加(壬生) start
				////// 表示開始位置を0クリア
				F_pos=0;
//@[A108] 2015-01-14 追加(壬生) end
			}
			break;
		////その他
		default:
			/////無処理
			break;
	}
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: FREE_SEL_1/4PL_Value設定値変更表示						
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.8.2.3												
  機能 			: set_14pl_v_mod_dspの設定値変更を行う。					
  呼出し		: void set_14pl_v_mod_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_14pl_v_mod_dsp(void)
{
	uchar list_max_cnt = 0;			///ローカルデータ: 最大リスト表示数(初期値：0)
	uchar work = 0;					///ローカルデータ: 表示上のフォーカス位置(初期値：0)
	uchar option = 0x00;			///ローカルデータ: オプション内容(▼：0x01/▲：0x02/▼▲：0x03)(初期値：0)

	const uchar** pMenuTbl;			///ローカルデータ： メニューテーブルポインタ
	uchar menu_list_max;			///ローカルデータ： メニューリスト最大個数

	///【ITEM変更選択状態が 電圧 もしくは 力率】
	if( (set_chg_item == SET_DSP_ITEM_V) ||
		(set_chg_item == SET_DSP_ITEM_PF))
	{
		////メニューテーブルに力率テーブルを格納
		pMenuTbl = set19_value_pf_tbl;
		////メニューリスト最大個数に最大力率個数を格納
		menu_list_max = SET_SET19_VALUE_PF_NUM;
	}
	///【ITEM変更選択状態が 高調波電流】
	else if(set_chg_item == SET_DSP_ITEM_HI_A)
	{
		////メニューテーブルにVALUEテーブルを格納
		pMenuTbl = set19_value_tbl;
		////メニューリスト最大個数に最大VALUE個数を格納
		menu_list_max = SET_SET19_VALUE_NUM;
	}
	///【ITEM変更選択状態が 含有率】
	else if(set_chg_item == SET_DSP_ITEM_HI_P)
	{
		////メニューテーブルに含有率テーブルを格納
		pMenuTbl = set19_value_hipct_tbl;
		////メニューリスト最大個数に最大含有率個数を格納
		menu_list_max = SET_SET19_VALUE_HIPCT_NUM;

	}
	///【ITEM変更選択状態が 漏洩電流】
	else if(set_chg_item == SET_DSP_ITEM_IO)
	{
		////メニューテーブルに漏洩電流テーブルを格納
		pMenuTbl = set19_value_io_tbl;
		////メニューリスト最大個数に最大漏洩電流個数を格納
		menu_list_max = SET_SET19_VALUE_IO_NUM;
	}
//@ [D038] 2016-07-26 追加(三並)start
	///【ITEM変更選択状態が 電流】
	else if(set_chg_item == SET_DSP_ITEM_A)
	{
		////メニューテーブルに電流(D_MAX_P有り)テーブルを格納
		pMenuTbl = set19_value_amp_tbl;
		////メニューリスト最大個数に電流個数(D_MAX_P有り)を格納
		menu_list_max = SET_SET19_VALUE_AMP_NUM;
	}
//@ [D038] 2016-07-26 追加(三並)end
	///【その他】
	else
	{
		////上記以外は、CURRENT,DEMAND,D_MAXとする。
		////メニューテーブルに電流テーブルを格納
		pMenuTbl = set19_value_a_tbl;
		////メニューリスト最大個数に最大電流個数を格納
		menu_list_max = SET_SET19_VALUE_A_NUM;
	}
	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////最大リスト表示数にFREE選択表示(横)画面最大を格納
		list_max_cnt = SET_FREE_NUM;
	}
	///【その他】
	else
	{
		////最大リスト表示数にFREE選択表示(縦)画面最大を格納
		list_max_cnt = SET_FREE_VNUM;
	}
	///【内容数 が リスト最大個数 超過】
	if(menu_list_max > list_max_cnt)
	{
		////【仮想フォーカス位置 >= (メニュー表示開始位置 + リスト最大個数)以上】
		if( set_work >= (F_pos + list_max_cnt))
		{
			/////表示開始位置を一つ上げる
			F_pos = (set_work - list_max_cnt + 1);
			/////フォーカスの位置を末尾にする
			work = (list_max_cnt - 1);
		}
		////【仮想フォーカス位置が 表示開始位置より小さい場合】
		else if( set_work < F_pos)
		{
			/////表示開始位置を一つ下げる
			F_pos--;
		
			/////フォーカスの位置を先頭にする
			work = 0;
		}
		////【その他】
		else
		{
			/////フォーカス位置は仮想フォーカスから表示開始位置を引いた値
			work = (set_work - F_pos);
		}
		////【表示開始位置が0】
		if(F_pos == SET_ITEM_F0)
		{
			/////オプション(▼)
			option = LCD_PDMENU_OPT_DOWNGRF;
		}
		////【(表示開始位置 + 最大リスト表示数)が表示開始位置と同値】
		else if((F_pos + list_max_cnt) == (menu_list_max))
		{
			/////オプション(▲)
			option = LCD_PDMENU_OPT_UPGRF;
		}
		////【その他】
		else
		{
			/////オプション(▼▲)
			option = (LCD_PDMENU_OPT_DOWNGRF | LCD_PDMENU_OPT_UPGRF);
		}
	}
	///【その他】
	else
	{
		////メニュー用フォーカス位置に仮想フォーカス位置を代入
		work = set_work;
		////リスト最大数をメニュー数とする。
		list_max_cnt = menu_list_max;
	}	

	///タイトル表示(SET:F_SEL:選択)
	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		///設定メニュータイトル表示(LIB.LCD.4)を実行する
		lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_FSEL,menu19_tbl[dispsts.lcdset[SET_DSP_LEVEL1]-1]);
	}
	///【その他】
	else
	{
		///設定メニュータイトル表示(LIB.LCD.4)を実行する
		lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_FSEL,menu19_v_tbl[dispsts.lcdset[SET_DSP_LEVEL1]-1]);
	}

	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
		lcd_disp_pdmenu( 1, 10, pMenuTbl + F_pos, list_max_cnt, work, " VALUE", lcd_set.lcd1.directin, option);
	}
	///【その他】
	else
	{
		////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
		lcd_disp_pdmenu( 7, 4, pMenuTbl + F_pos, list_max_cnt, work, " VALUE", lcd_set.lcd1.directin, option);
	}
	
//@[B021] 2015-03-11 変更(三並) start
//@	///1行目ガイド表示(ITEM:PHA:VAL)
//@	///【電流、高調波電流 含有率の場合】
//@	if((set_chg_item == SET_DSP_ITEM_A)||
//@		(set_chg_item == SET_DSP_ITEM_HI_A)||
//@		(set_chg_item == SET_DSP_ITEM_HI_P) )
//@	{
//@//@[A108] 2015-01-14 変更(三並) start
//@//@		////ガイド表示FSEL用(LIB.LCD.3)を実行する
//@//@		lcd_disp_guide_set(0x03,
//@//@			set19_item_tbl[set_chg_item-1],
//@//@			set19_phase_an_tbl[set_chg_phase],
//@//@			NULL);
//@		////【value変更選択状態が2(D_MAX)の時】
//@		if( (set_chg_value == 2) || (set_chg_value >= SET_DSP_FREE_V_MA_1st) )
//@		{
//@			/////ガイド表示FSEL用(LIB.LCD.3)を実行する
//@			lcd_disp_guide_set(0x03,
//@				set19_item_tbl[set_chg_item-1],
//@				NULL,
//@				NULL);
//@		}
//@		////【その他】
//@		else
//@		{
//@			/////ガイド表示FSEL用(LIB.LCD.3)を実行する
//@			lcd_disp_guide_set(0x03,
//@				set19_item_tbl[set_chg_item-1],
//@				set19_phase_an_tbl[set_chg_phase],
//@				NULL);
//@		}
//@//@[A108] 2015-01-14 変更(三並) end
//@	}
//@	///【電圧の場合】
//@	else if(set_chg_item == SET_DSP_ITEM_V)
//@	{
//@//@[A108] 2015-01-14 変更(三並) start
//@//@		////ガイド表示FSEL用(LIB.LCD.3)を実行する
//@//@		lcd_disp_guide_set(0x03,
//@//@			set19_item_tbl[set_chg_item-1],
//@//@			set19_phase_vn_tbl[set_chg_phase],
//@//@			NULL);
//@		////【value変更選択状態が0(CURRENT)の時】
//@		if(set_chg_value == 0)
//@		{
//@			////ガイド表示FSEL用(LIB.LCD.3)を実行する
//@			lcd_disp_guide_set(0x03,
//@				set19_item_tbl[set_chg_item-1],
//@				set19_phase_vn_tbl[set_chg_phase],
//@				NULL);
//@		}
//@		////【その他】
//@		else
//@		{
//@			////ガイド表示FSEL用(LIB.LCD.3)を実行する
//@			lcd_disp_guide_set(0x03,
//@				set19_item_tbl[set_chg_item-1],
//@				NULL,
//@				NULL);
//@		}
//@//@[A108] 2015-01-14 変更(三並) end
//@	}
//@	///【その他】
//@	else
//@	{
//@		////ガイド表示FSEL用(LIB.LCD.3)を実行する
//@		lcd_disp_guide_set(0x03,
//@			set19_item_tbl[set_chg_item-1],
//@			NULL,
//@			NULL);
//@	}
	/// 現在の設定にてFREES設定用にガイド設定関数<A.11>を呼び出しガイド行を設定する。
	set_frees_guidset_lcd(0x03,set_chg_item,set_chg_phase,set_chg_value);
//@[B021] 2015-03-11 変更(三並) end
	
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// Enter
		case (ushort)SW_ENTER:
			/////【ITEM変更選択状態が 電圧または力率 の場合】
			if( (set_chg_item == SET_DSP_ITEM_V) ||
				(set_chg_item == SET_DSP_ITEM_PF))
			{
				//////連番なのでそのまま代入
				set_chg_value = set_work;
				//////親画面表示
				dispsts.lcdset[SET_DSP_LEVEL3] = 0;
				//////【MAX選択の場合】
				if(set_chg_value == 1)
				{
					///////相は0とする。
					set_chg_phase = 0;
				}
			}
			/////【ITEM変更選択状態が 高調波電流含有率 の場合】
			else if( set_chg_item == SET_DSP_ITEM_HI_P )
			{
				///////VALUE変更選択状態に FREE選択を格納
				set_chg_value = set_work;
				///////【選択項目が総合でない場合】
				if(set_work != 0)
				{
					////////基本高調波含有率を省くため、インクリメントする。
					set_chg_value++;
				}
				///////親画面表示
				dispsts.lcdset[SET_DSP_LEVEL3] = 0;
			}
			/////【ITEM変更選択状態が 高調波電流 の場合】
			else if( set_chg_item == SET_DSP_ITEM_HI_A)
			{
				//////【FREE選択を確認する】
				switch(set_work)
				{
					///////【CURRENT_総合の場合】
					case	LISTPOS_FREE_V_CU_ALL:
					///////【CURRENT_1次の場合】
					case	LISTPOS_FREE_V_CU_1st:
					///////【CURRENT_3次の場合】
					case	LISTPOS_FREE_V_CU_3rd:
					///////【CURRENT_5次の場合】
					case	LISTPOS_FREE_V_CU_5th:
					///////【CURRENT_7次の場合】
					case	LISTPOS_FREE_V_CU_7th:
					///////【CURRENT_9次の場合】
					case	LISTPOS_FREE_V_CU_9th:
					///////【CURRENT_11次の場合】
					case	LISTPOS_FREE_V_CU_11th:
					///////【CURRENT_13次の場合】
					case	LISTPOS_FREE_V_CU_13th:
					///////【CURRENT_15次の場合】
					case	LISTPOS_FREE_V_CU_15th:
					///////【CURRENT_17次の場合】
					case	LISTPOS_FREE_V_CU_17th:
					///////【CURRENT_19次の場合】
					case	LISTPOS_FREE_V_CU_19th:
						/////// VALUE変更選択状態に CURRENT_総合～19次を格納
						set_chg_value = ( SET_DSP_FREE_V_CU_ALL + ( set_work - LISTPOS_FREE_V_CU_ALL ) );
						break;
					///////【DEMANDの場合】
					case	LISTPOS_FREE_V_DE:
						/////// VALUE変更選択状態に DEMANDを格納
						set_chg_value = SET_DSP_FREE_V_DE;
						break;
					///////【D_MAXの場合】
					case	LISTPOS_FREE_V_DMAX:
						/////// VALUE変更選択状態に D_MAXを格納
						set_chg_value = SET_DSP_FREE_V_DMAX;
//@[A108] 2015-01-14 追加(三並) start
						/////// VALUE変更選択状態に 相はなしを格納する。
						set_chg_phase = 0;
//@[A108] 2015-01-14 追加(三並) end
						break;
					///////【MAX_1次の場合】
					case	LISTPOS_FREE_V_MA_1st:
					///////【MAX_3次の場合】
					case	LISTPOS_FREE_V_MA_3rd:
					///////【MAX_5次の場合】
					case	LISTPOS_FREE_V_MA_5th:
					///////【MAX_7次の場合】
					case	LISTPOS_FREE_V_MA_7th:
					///////【MAX_9次の場合】
					case	LISTPOS_FREE_V_MA_9th:
					///////【MAX_11次の場合】
					case	LISTPOS_FREE_V_MA_11th:
					///////【MAX_13次の場合】
					case	LISTPOS_FREE_V_MA_13th:
					///////【MAX_15次の場合】
					case	LISTPOS_FREE_V_MA_15th:
					///////【MAX_17次の場合】
					case	LISTPOS_FREE_V_MA_17th:
					///////【MAX_19次の場合】
					case	LISTPOS_FREE_V_MA_19th:
						/////// VALUE変更選択状態に MAX_1次～19次を格納
						set_chg_value = ( SET_DSP_FREE_V_MA_1st + ( set_work - LISTPOS_FREE_V_MA_1st ) );
//@[A108] 2015-01-14 追加(三並) start
						/////// VALUE変更選択状態に 相はなしを格納する。
						set_chg_phase = 0;
//@[A108] 2015-01-14 追加(三並) end
						break;
					default:
						break;
				}
				////// 親画面表示
				dispsts.lcdset[SET_DSP_LEVEL3] = 0;
				////// 表示開始位置を0クリア
				F_pos = 0;
				////// 仮想フォーカス位置に0を格納
				set_work =0;
			}
			/////【ITEM変更選択状態が 漏洩電流】
			else if( set_chg_item == SET_DSP_ITEM_IO )
			{
				//////【FREE選択を確認する】
				switch(set_work)
				{
					///////【漏洩電流現在値フィルターONの場合】
					case LISTPOS_FREE_V_CU_F_ON:
						////////漏洩電流現在値フィルターONを設定する
						set_chg_value = SET_DSP_FREE_V_CU_F_ON;
						break;
					///////【漏洩電流現在値フィルターOFFの場合】
					case LISTPOS_FREE_V_CU_F_OFF:
						////////漏洩電流現在値フィルターOFFを設定する。
						set_chg_value = SET_DSP_FREE_V_CU_F_OFF;
						break;
					///////【漏洩電流デマンド値フィルターONの場合】
					case LISTPOS_FREE_V_DE_F_ON:
						////////漏洩電流デマンド値フィルターONを設定する。
						set_chg_value = SET_DSP_FREE_V_DE_F_ON;
						break;
					///////【漏洩電流デマンド値フィルターOFFの場合】
					case LISTPOS_FREE_V_DE_F_OFF:
						////////漏洩電流デマンド値フィルターOFFを設定する。
						set_chg_value = SET_DSP_FREE_V_DE_F_OFF;
						break;
					///////【漏洩電流デマンド最大値フィルターONの場合】
					case LISTPOS_FREE_V_DMA_F_ON:
						////////漏洩電流デマンド最大値フィルターONを設定する。
						set_chg_value = SET_DSP_FREE_V_DMA_F_ON;
						break;
					///////【漏洩電流デマンド最大値フィルターOFFの場合】
					case LISTPOS_FREE_V_DMA_F_OFF:
						////////漏洩電流デマンド最大値フィルターOFFを設定する。
						set_chg_value = SET_DSP_FREE_V_DMA_F_OFF;
						break;
					default:
						break;
				}
				////// 親画面表示
				dispsts.lcdset[SET_DSP_LEVEL3] = 0;
				////// 表示開始位置を0クリア
				F_pos = 0;
				////// 仮想フォーカス位置に0を格納
				set_work =0;
			}
			/////【ITEM変更選択状態が 電流】
			else if( set_chg_item == SET_DSP_ITEM_A )
			{
				//////連番なのでそのまま代入
				set_chg_value = set_work;
				//////親画面表示
				dispsts.lcdset[SET_DSP_LEVEL3] = 0;
//@ [D038] 2016-07-26 変更(三並)start
//@				//////【D_MAX選択の場合】
//@				if( set_chg_value == 2)
				//////【D_MAX,D_MAX_P選択の場合】
				if( set_chg_value >= 2 )
//@ [D038] 2016-07-26 変更(三並)end
				{
					//////相は0とする。
					set_chg_phase = 0;
				}
			}
			/////【その他】
			else
			{
				//////連番なのでそのまま代入
				set_chg_value = set_work;
				//////親画面表示
				dispsts.lcdset[SET_DSP_LEVEL3] = 0;
			}
			break;
		//// メニューボタン
		case (ushort)SW_MENU:
			/////親画面表示
			dispsts.lcdset[SET_DSP_LEVEL3] = 0;
			break;

		//// Down
		case (ushort)SW_DOWN:
			/////【FREE画面が(メニューリスト最大個数-1)未満】
			if(set_work < (menu_list_max - 1))
			{
				//////FREE選択をずらす(ｲﾝｸﾘﾒﾝﾄ)
				set_work++;
			}
//@[B021] 2015-02-19 壬生(変更) start
			/////【FREE画面が最下段】
			else
			{
				//////FREE画面を最上段に移動
				set_work = 0;
				//////メニュー表示開始位置を最上段に移動
				F_pos = 0;
			}
//@[B021] 2015-02-19 壬生(変更) end
			break;
		//// Up
		case (ushort)SW_UP:
			////【FREE画面 が 0 超過】
			if(set_work > 0)
			{
				//////FREE選択をずらす(ﾃﾞｸﾘﾒﾝﾄ)
				set_work--;
			}
//@[B021] 2015-02-19 壬生(変更) start
			/////【FREE画面が0】
			else
			{
				//////FREE画面を最下段に移動
				set_work = (menu_list_max - 1);
				//////【リスト最大数が表示可能メニュー数以上】
				if(list_max_cnt != menu_list_max )
				{
					///////メニュー表示開始位置を最下段に移動
					F_pos = (set_work - list_max_cnt);
				}
				//////【その他】
				else
				{
					///////メニュー表示開始位置を最上段に移動
					F_pos = 0;
				}
			}
//@[B021] 2015-02-19 壬生(変更) end
			break;
		//// 項目ボタン
		case (ushort)SW_ITEM:	
			/////ITEM選択画面表示
			dispsts.lcdset[SET_DSP_LEVEL3] = SET_DSP_FREE_ITEMSEL;
//@[B021] 2015-03-11 変更(三並) start
//@			//////FREE選択に0を格納
//@			set_work =0;
			///// FREES設定用ITEMリスト位置取得処理を実行し、FREE選択にを格納する。
			set_work = get_frees_itemfpos(set_chg_item);
//@[B021] 2015-03-11 変更(三並) end
//@[A108] 2015-01-14 追加(壬生) start
			///// 表示開始位置を0クリア
			F_pos=0;
//@[A108] 2015-01-14 追加(壬生) end
			break;
		//// 相ボタン
		case (ushort)SW_PHASE:
			/////【ITEM変更選択状態 が 電力・無効電力・電力量(消費)・電力量(回生)
			/////				無効電力量・力率・周波数・漏洩電流 のいずれかの場合】
			if( (set_chg_item == SET_DSP_ITEM_W)||
				(set_chg_item == SET_DSP_ITEM_VAR)||
				(set_chg_item == SET_DSP_ITEM_EP)||
				(set_chg_item == SET_DSP_ITEM_EPREG)||
				(set_chg_item == SET_DSP_ITEM_EQ)||
				(set_chg_item == SET_DSP_ITEM_PF)||
				(set_chg_item == SET_DSP_ITEM_HZ)||
				(set_chg_item == SET_DSP_ITEM_IO))
			{
				//////無処理
			}
//@[B021] 2015-03-11 追加(三並) start
			/////【VALUE変更選択状態 が D_MAX,MAXの場合】
			else if( ( ( set_chg_item != SET_DSP_ITEM_HI_P) && (set_chg_value == SET_DSP_FREE_V_DMAX) ) ||
					 ( set_chg_value >= SET_DSP_FREE_V_MA_1st ) ||
//@[F032] 2016-12-13 変更(三並) start
//@					 ( ( set_chg_item == SET_DSP_ITEM_V) && ( set_chg_value != SET_DSP_FREE_V_CU) )	)
					 ( ( set_chg_item == SET_DSP_ITEM_V) && ( set_chg_value != SET_DSP_FREE_V_CU) )	||
					 ( ( set_chg_item == SET_DSP_ITEM_A) && ( set_chg_value >= SET_DSP_FREE_V_DMAX) ) )
//※電流時はD_MAX、D_MAX_Pの2項目はPHASEなしとなるため、D_MAX以上で判定を追加
//@[F032] 2016-12-13 変更(三並) end
			{
				//////無処理
			}
//@[B021] 2015-03-11 追加(三並) end
			/////【その他】
			else
			{
				//////PHASE選択画面表示
				dispsts.lcdset[SET_DSP_LEVEL3] = SET_DSP_FREE_PHASESEL;
//@[B021] 2015-03-11 変更(三並) start
//@				//////FREE選択に0を格納
//@				set_work =0;
				////// PHASE変更選択状態をFREE選択にを格納する。
				set_work = set_chg_phase;
				
//@[B021] 2015-03-11 変更(三並) end
//@[A108] 2015-01-14 追加(壬生) start
				////// 表示開始位置を0クリア
				F_pos=0;
//@[A108] 2015-01-14 追加(壬生) end
			}
			break;
		////その他
		default:
			/////無処理
			break;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: FREE_SEL_14PL変更許可表示									
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.8.2.5												
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_14pl_permit_dsp(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_14pl_permit_dsp(void)
{
	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);

	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL3);

	///タイトル表示(SET:F_SEL:選択)
	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		///設定メニュータイトル表示(LIB.LCD.4)を実行する
		lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_FSEL,menu19_tbl[dispsts.lcdset[SET_DSP_LEVEL1]-1]);
	}
	///【その他】
	else
	{
		///設定メニュータイトル表示(LIB.LCD.4)を実行する
		lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_FSEL,menu19_v_tbl[dispsts.lcdset[SET_DSP_LEVEL1]-1]);
	}

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	/// 【Enter押下 かつ 変更がYES の場合】
	if ((SW_ENTER == sw_data) && (set_chg_sts == YES))
	{
		//// FSEL(FREE画面登録)[ITEM]にITEM変更選択状態を格納
		lcd_set.lcd3.meter_free_sel[dispsts.lcdset[SET_DSP_LEVEL1]-1][SET_FREE_ITEM] = set_chg_item;
		//// FSEL(FREE画面登録)[PHASE]にPHASE変更選択状態を格納
		lcd_set.lcd3.meter_free_sel[dispsts.lcdset[SET_DSP_LEVEL1]-1][SET_FREE_PHASE] = set_chg_phase;
		//// FSEL(FREE画面登録)[VALUE]にVALUE変更選択状態を格納
		lcd_set.lcd3.meter_free_sel[dispsts.lcdset[SET_DSP_LEVEL1]-1][SET_FREE_VALUE] = set_chg_value;

		//// 【FREE画面登録ページが、4ページの場合】
		if((dispsts.lcdset[SET_DSP_LEVEL1]-1)> SET_DSP_FREE_34PR)
		{
			/////リクエスト情報(FRAM読書き項目)にFREE画面登録内容記憶(4ページ)をセット
			req_inf.req_detail.eeprom_rw = EEP_FREE_SET4P;
		}
		//// 【FREE画面登録ページが、3ページの場合】
		else if((dispsts.lcdset[SET_DSP_LEVEL1]-1) > SET_DSP_FREE_24PR)
		{
			/////リクエスト情報(FRAM読書き項目)にFREE画面登録内容記憶(3ページ)をセット
			req_inf.req_detail.eeprom_rw = EEP_FREE_SET3P;
		}
		//// 【FREE画面登録ページが、2ページの場合】
		else if((dispsts.lcdset[SET_DSP_LEVEL1]-1) > SET_DSP_FREE_14PR)
		{
			/////リクエスト情報(FRAM読書き項目)にFREE画面登録内容記憶(2ページ)をセット
			req_inf.req_detail.eeprom_rw = EEP_FREE_SET2P;
		}
		////その他
		else 
		{
			/////リクエスト情報(FRAM読書き項目)にFREE画面登録内容記憶(1ページ)をセット
			req_inf.req_detail.eeprom_rw = EEP_FREE_SET1P;
		}
		////リクエスト情報(FRAM書込み要求)をON
		req_inf.request.eeprom_write = ON;
		////フォーカス位置を0クリア
		F_pos = 0;
	}
//@[A108] 2015-01-14 追加(壬生) start
	///【エンター押下 かつ 変更がNO の場合】
	else if((SW_ENTER == sw_data) && (set_chg_sts == NO))
	{
		////フォーカス位置を0クリア
		F_pos = 0;
	}
//@[A108] 2015-01-14 追加(壬生) end
	///【スイッチ押下】
	else if(SW_MENU == sw_data)
	{
		////計測値表示以外[3]を0クリア
		dispsts.lcdset[SET_DSP_LEVEL3] = 0;
	}
}
//@[A108] 2015-01-14 追加(三並) start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: FREES用にITEM変更用リスト設定関数							
  ﾓｼﾞｭｰﾙ番号	: A.10														
  機能 			: FREES用にITEM_Sの設定に従い、								
  				  ITEM選択画面を共通テーブルに設定する。					
  呼出し		: void set_itemtbl(void)									
  引数			: なし														
  戻り値		: テーブルに設定した個数を返す								
  備考			: なし														
 ****************************************************************************/
void set_itemtbl_FREES(void)
{
	uchar i = 0;							///ローカルデータ：カウンタ(初期値:0)

	///先頭のメニューNoは0xFFを格納する。
	set_itemmenu_tbl[0] = 0xFF;
	///Loop 1 start
	///先頭のメニューは「-」を格納する。
	set_itemview_tbl[0] = (uchar *)SET_S_C_NON;
	///テーブルカウントを1とする。
	set_itemmenu_tblcnt = 1;

	///Loop 1 start
	for(i=0;i<(SET_DSP_ITEM_IO);i++)
	{
		////ISELが非表示に設定されている場合は、リストから外す。
		////FREE画面と検相画面は常に表示。
		////【ISELとISEL設定値確認用テーブルのマスク値が0以外 またはカウンタが検相画面 またはfree画面】
//@ [B023] 2015-02-18 変更(三並)start
//@		if( (lcd_set.lcd3.meter_view & set_isel_chk_tbl[i]) != 0 )
		if( get_items_onoff(i) != 0 )
//@ [B023] 2015-02-18 変更(三並)end
		{
			///// メニュー表示用アイテムNo.格納 にカウンタ値を格納
			set_itemmenu_tbl[set_itemmenu_tblcnt] = i;						
			///// メニュー表示用文字列格納にITEM表示文字列を格納
			set_itemview_tbl[set_itemmenu_tblcnt] = (uchar *)set19_item_tbl[i];
			/////テーブルカウンタをインクリメント
			set_itemmenu_tblcnt++;
		}
	}
	///Loop 1 end
}
//@[A108] 2015-01-14 追加(三並) end
//@ [B024] 2015-02-18 追加(三並)start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: FREES設定用ガイド設定関数									
  ﾓｼﾞｭｰﾙ番号	: A.11														
  機能 			: FREESの設定応じてガイド行をLCDへ設定する。				
  呼出し		: void set_frees_guidset_lcd(uchar onoff, uchar item, uchar phase, uchar value )
  引数			: uchar	onoff												
  				: uchar	item												
  				: uchar	phase												
  				: uchar	value												
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void set_frees_guidset_lcd(
uchar onoff,					//ガイド表示ONOFF
uchar item, 					//アイテムナンバー
uchar phase, 					//フェイズナンバー
uchar value 					//バリューナンバー
)
{
	///【item値チェック】
	switch(item)
	{
		////【電流】
		case (uchar)SET_DSP_ITEM_A:
			/////【value変更選択状態が2(D_MAX)の時】
			if( value == 2)
			{
				//////ガイド表示FSEL用(LIB.LCD.3)を実行する
				lcd_disp_guide_set(onoff, set19_item_tbl[item-1], NULL, set19_value_a_tbl[value]);
			}
//@ [D038] 2016-07-26 変更(三並)start
			/////【value変更選択状態が3(D_MAX_P)の時】
			else if( value == 3)
			{
				//////ガイド表示FSEL用(LIB.LCD.3)を実行する
				lcd_disp_guide_set(onoff, set19_item_tbl[item-1], NULL, set19_value_amp_tbl[value]);
			}
//@ [D038] 2016-07-26 変更(三並)end
			/////その他
			else
			{
				//////ガイド表示FSEL用(LIB.LCD.3)を実行する
				lcd_disp_guide_set(onoff, set19_item_tbl[item-1], set19_phase_an_tbl[phase], set19_value_a_tbl[value]);
			}
			break;
		////【電圧】
		case (uchar)SET_DSP_ITEM_V:
			/////【value変更選択状態が0(CURRENT)の時】
			if(value == 0)
			{
				//////ガイド表示FSEL用(LIB.LCD.3)を実行する
				lcd_disp_guide_set(onoff, set19_item_tbl[item-1], set19_phase_vn_tbl[phase], set19_value_pf_tbl[value]);
			}
			/////その他
			else
			{
				//////ガイド表示FSEL用(LIB.LCD.3)を実行する
				lcd_disp_guide_set(onoff, set19_item_tbl[item-1], NULL, set19_value_pf_tbl[value]);
			}
			break;
		////【電力、無効電力、電力量、電力量(回生)、無効電力量の場合】
		case (uchar)SET_DSP_ITEM_W:
		case (uchar)SET_DSP_ITEM_VAR:
		case (uchar)SET_DSP_ITEM_EP:
		case (uchar)SET_DSP_ITEM_EPREG:
		case (uchar)SET_DSP_ITEM_EQ:
			/////ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide_set(onoff, set19_item_tbl[item-1], NULL, set19_value_a_tbl[value]);
			break;
		////【力率】
		case (uchar)SET_DSP_ITEM_PF:
			/////ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide_set(onoff, set19_item_tbl[item-1], NULL, set19_value_pf_tbl[value]);
			break;
		////【周波数】
		case (uchar)SET_DSP_ITEM_HZ:
			/////ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide_set(onoff, set19_item_tbl[item-1], NULL, set19_value_hz_tbl[value]);
			break;
		////【高調波】
		case (uchar)SET_DSP_ITEM_HI_A:
			/////【VALUE変更選択状態が最大値の場合】
			if(value >= SET_DSP_FREE_V_MA_1st)
			{
				//////ガイド表示FSEL用(LIB.LCD.3)を実行する
				lcd_disp_guide_set(onoff, set19_item_tbl[item-1], NULL, set19_value_hipm_tbl[( value - SET_DSP_FREE_V_MA_1st)]);
			}
			/////【VALUE値がCURRENT総合以上】
			else if(value >= SET_DSP_FREE_V_CU_ALL)
			{
				//////ガイド表示FSEL用(LIB.LCD.3)を実行する
				lcd_disp_guide_set(onoff, set19_item_tbl[item-1], set19_phase_an_tbl[phase], set19_value_hipc_tbl[ ( value - SET_DSP_FREE_V_CU_ALL )]);
			}
			/////【VALUE値が D_MAX】
			else if(value == SET_DSP_FREE_V_DMAX)
			{
				//////ガイド表示FSEL用(LIB.LCD.3)を実行する
				lcd_disp_guide_set(onoff, set19_item_tbl[item-1], NULL, set19_value_a_tbl[value]);
			}
			/////【その他】
			else
			{
				//////ガイド表示FSEL用(LIB.LCD.3)を実行する
				lcd_disp_guide_set(onoff, set19_item_tbl[item-1], set19_phase_an_tbl[phase], set19_value_a_tbl[value]);
			}
			break;
		////【含有】
		case (uchar)SET_DSP_ITEM_HI_P:
//@ [D035] 2016-07-15 変更(香川)start
//@			/////ガイド表示FSEL用(LIB.LCD.3)を実行する
//@			lcd_disp_guide_set(onoff, set19_item_tbl[item-1], set19_phase_an_tbl[phase], set19_value_hipc_tbl[value]);
			///// 【総合高調波含有率の場合】
			if (value == 0)
			{
				//////ガイド表示FSEL用(LIB.LCD.3)を実行する
				lcd_disp_guide_set(onoff, set19_item_tbl[item-1], set19_phase_an_tbl[phase], SET_S_C_FR_V_PCT_ALL);
			}
			///// 【各次高調波含有率の場合】
			else
			{
				//////ガイド表示FSEL用(LIB.LCD.3)を実行する
				lcd_disp_guide_set(onoff, set19_item_tbl[item-1], set19_phase_an_tbl[phase], set19_value_hipc_tbl[value]);
			}
//@ [D035] 2016-07-15 変更(香川)end
			break;
		////【漏電】
		case (uchar)SET_DSP_ITEM_IO:
			/////ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide_set(onoff, set19_item_tbl[item-1], NULL, set19_value_io_tbl[set_change_ig_v[value]]);
			break;
		////【デフォルト】
		default:
			////ガイド表示FSEL用(LIB.LCD.3)を実行する
			lcd_disp_guide_set(onoff,NULL,NULL,NULL);
			/////無処理
			break;
	}
	///処理終了
}
//@ [B024] 2015-02-18 追加(三並)end
//@ [B021] 2015-03-11 追加(三並)start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: FREES設定用VALUEリスト位置取得関数						
  ﾓｼﾞｭｰﾙ番号	: A.12														
  機能 			: FREESの設定VALUEリスト位置を取得する。					
  呼出し		: void get_frees_valuefpos(uchar item, uchar value )		
  引数			: uchar	item												
  				: uchar	value												
  戻り値		: uchar	リスト位置											
  備考			: なし														
 ****************************************************************************/
uchar get_frees_valuefpos(
uchar item,					//アイテムナンバー
uchar value					//バリューナンバー
)
{
	uchar fpos = 0;				///ローカルデータ：フォーカス位置(初期値:0)

	///【item値チェック】
	switch(item)
	{
		////【高調波】
		case (uchar)SET_DSP_ITEM_HI_A:
			/////【VALUE変更選択状態が最大値の場合】
			if(value >= SET_DSP_FREE_V_MA_1st)
			{
				//////フォーカス位置を最大値の選択位置に補正
				fpos = (LISTPOS_FREE_V_MA_1st + (value - SET_DSP_FREE_V_MA_1st));
			}
			/////【VALUE値がCURRENT総合以上】
			else if(value >= SET_DSP_FREE_V_CU_ALL)
			{
				//////フォーカス位置を現在値の選択位置に補正
				fpos = (LISTPOS_FREE_V_CU_ALL + (value - SET_DSP_FREE_V_CU_ALL));
			}
			/////【VALUE値が D_MAX】
			else if(value == SET_DSP_FREE_V_DMAX)
			{
				//////フォーカス位置を、デマンド最大値に補正
				fpos = LISTPOS_FREE_V_DMAX;
			}
			/////【その他】
			else
			{
				//////フォーカス位置をデマンドに補正
				fpos = LISTPOS_FREE_V_DE;
			}
			break;
		////【含有】
		case (uchar)SET_DSP_ITEM_HI_P:
			/////value値をフォーカス位置とする。
			fpos = value;
			/////【選択項目が総合でない場合】
			if(value != 0)
			{
				////////基本高調波含有率を省くため、デクリメントする。
				fpos--;
			}
			break;
		////【漏電】
		case (uchar)SET_DSP_ITEM_IO:
			/////漏洩電流VALUEリスト変換テーブルよりフォーカス位置を取得する。
			fpos = set_change_ig_v[value];
			break;
		////【デフォルト】
		default:
			/////value値をフォーカス位置とする。
			fpos = value;
			break;
	}

	///処理終了
	///return(fpos);
	return(fpos);
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: FREES設定用ITEMリスト位置取得関数							
  ﾓｼﾞｭｰﾙ番号	: A.13														
  機能 			: FREESの設定ITEMリスト位置を取得する。						
  呼出し		: uchar get_frees_itemfpos(uchar item )						
  引数			: uchar	item												
  				: uchar	value												
  戻り値		: uchar	リスト位置											
  備考			: なし														
 ****************************************************************************/
uchar get_frees_itemfpos(
uchar item					//アイテムナンバー
)
{
	uchar fpos = 0;				///ローカルデータ：フォーカス位置(初期値:0)
	uchar i = 0;				///ローカルデータ：カウンタ(初期値:0)

//@ [D026-1] 2016-07-15 変更(三並)start
//@	///【アイテムナンバーが登録済み かつ 範囲内(トリップアラームより小さい値)の場合】
//@	if( ( item != 0 ) && ( item < SET_DSP_ITEM_TRIP_A ) )
	///【アイテムナンバーが登録済み かつ 範囲内(FREEより小さい値)の場合】
	if( ( item != 0 ) && ( item < SET_DSP_ITEM_FREE ) )
//@ [D026-1] 2016-07-15 変更(三並)end
	{
		////アイテムを配列用に変換(デクリメント)する。
		item--;
		////Loop 1 start
		for(i=1;i<(set_itemmenu_tblcnt);i++)
		{
			/////【メニュー表示用アイテムNo.格納とアイテムナンバーが一致の場合】
			if(set_itemmenu_tbl[i] == item)
			{
				////// カウンタをフォーカス位置へ格納する。
				fpos = i;
				//////Loop 1 end
				break;
			}
		}
		////Loop 1 end
	}
	///処理終了
	///return(fpos);
	return(fpos);
}
//@ [B021] 2015-02-18 追加(三並)end
