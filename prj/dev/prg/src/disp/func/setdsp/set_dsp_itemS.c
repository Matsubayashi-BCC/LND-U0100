/****************************************************************/
/*																*/
/*	機種名		：電子式遮断器用MDU「計測表示ユニット」部		*/
/*				：												*/
/*	ファイル名	：set_dsp_itemS.c								*/
/*	処理名		：設定表示プログラム(ITEM_S設定)				*/
/*																*/
/*	作成日		：2015-02-09 三並								*/
/*																*/
/*	改定[-]		：2015-02-09 壬生		 						*/
/*	改定[B]		：2015-02-18 三並								*/
/*	改定[D]		：2016-06-24 香川								*/
/*																*/
/*																*/
/****************************************************************/
/********************************************************************/
/*	＜改定履歴＞													*/
/*	[-]：シス仕(LND-B1016、LND-B1016-A)対応							*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[B]：シス仕(LND-B1016-B)対応									*/
/*	[B021] : 表示サイクリック(スクロール)対応						*/
/*	[B023]：ISELの設定内容の表示あり リストの下部に					*/
/*			選択されている項目のON/OFF表示を追加					*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[D]：シス仕(LND-B1016-D)対応									*/
/*		 改定番号-1についても、同じ改定番号に含む					*/
/*	[D017] ：ﾒﾆｭｰ等のﾘｽﾄ表示の際に、1 頁で表示できる項目数を変更	*/
/*	[D026-1]：ITEM_S設定にFREE_S追加により、TRIP/ALARMと置き換え。	*/
/*			  ※TRIP/ALは[D036]で廃止に伴う。						*/
/*	[D027] ：ITEM_S の項目に相順(SEQ_CHK)を追加						*/
/*	[D039] ：電力量(回生)で以下の条件が一致する場合に表示を行う		*/
/*				・アンペアフレームが400AF以上						*/
/*				・遮断器種別がNF									*/
/*	[D099] ：遮断器種別がNF時、漏洩電流画面を非表示に変更			*/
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
		void	set_item_dsp(void);					// ITEM_SEL表示							<1.1.3.7>
static	void	set_item_menu_dsp(void);			// ITEM_SELメニュー表示					<1.1.3.7.1>
static	void	set_a_mod_dsp(void);				// ITEM_SEL_A設定値変更表示				<1.1.3.7.2>
static	void	set_a_permit_dsp(void);				// ITEM_SEL_A変更許可表示				<1.1.3.7.3>
static	void	set_v_mod_dsp(void);				// ITEM_SEL_V設定値変更表示				<1.1.3.7.4>
static	void	set_v_permit_dsp(void);				// ITEM_SEL_V変更許可表示				<1.1.3.7.5>
static	void	set_w_mod_dsp(void);				// ITEM_SEL_W設定値変更表示				<1.1.3.7.6>
static	void	set_w_permit_dsp(void);				// ITEM_SEL_W変更許可表示				<1.1.3.7.7>
static	void	set_var_mod_dsp(void);				// ITEM_SEL_VAR設定値変更表示			<1.1.3.7.8>
static	void	set_var_permit_dsp(void);			// ITEM_SEL_VAR変更許可表示				<1.1.3.7.9>
static	void	set_wh_mod_dsp(void);				// ITEM_SEL_Wh設定値変更表示			<1.1.3.7.10>
static	void	set_wh_permit_dsp(void);			// ITEM_SEL_Wh変更許可表示				<1.1.3.7.11>
static	void	set_reg_wh_mod_dsp(void);			// ITEM_SEL_REG_Wh設定値変更表示		<1.1.3.7.12>
static	void	set_reg_wh_permit_dsp(void);		// ITEM_SEL_REG_Wh変更許可表示			<1.1.3.7.13>
static	void	set_varh_mod_dsp(void);				// ITEM_SEL_varh設定値変更表示			<1.1.3.7.14>
static	void	set_varh_permit_dsp(void);			// ITEM_SEL_varh変更許可表示			<1.1.3.7.15>
static	void	set_pf_mod_dsp(void);				// ITEM_SEL_PF設定値変更表示			<1.1.3.7.16>
static	void	set_pf_permit_dsp(void);			// ITEM_SEL_PF変更許可表示				<1.1.3.7.17>
static	void	set_hz_mod_dsp(void);				// ITEM_SEL_Hz設定値変更表示			<1.1.3.7.18>
static	void	set_hz_permit_dsp(void);			// ITEM_SEL_Hz変更許可表示				<1.1.3.7.19>
static	void	set_hia_mod_dsp(void);				// ITEM_SEL_HI(A)設定値変更表示			<1.1.3.7.20>
static	void	set_hia_permit_dsp(void);			// ITEM_SEL_HI(A)変更許可表示			<1.1.3.7.21>
static	void	set_hip_mod_dsp(void);				// ITEM_SEL_HI(%)設定値変更表示			<1.1.3.7.22>
static	void	set_hip_permit_dsp(void);			// ITEM_SEL_HI(%)変更許可表示			<1.1.3.7.23>
static	void	set_io_mod_dsp(void);				// ITEM_SEL_IO設定値変更表示			<1.1.3.7.24>
static	void	set_io_permit_dsp(void);			// ITEM_SEL_IO変更許可表示				<1.1.3.7.25>
//@ [D026-1] 2016-07-15 変更(三並)start
//@static	void	set_trip_mod_dsp(void);				// ITEM_SEL_TRIP/AL設定値変更表示		<1.1.3.7.26>
//@static	void	set_trip_permit_dsp(void);			// ITEM_SEL_TRIP/AL変更許可表示			<1.1.3.7.27>
static	void	set_free_mod_dsp(void);				// ITEM_SEL_FREE設定値変更表示		<1.1.3.7.26>
static	void	set_free_permit_dsp(void);			// ITEM_SEL_FREE変更許可表示			<1.1.3.7.27>
//@ [D026-1] 2016-07-15 変更(三並)end
//@ [B023] 2015-02-18 追加(三並)start
		uchar	get_items_onoff(uchar item);		// ITEM_S設定値取得処理					<1.1.3.7.28>
//@ [B023] 2015-02-18 追加(三並)end
//@ [D099] 2016-06-27 追加(香川)start
		void	set_itemtbl_ITEMS(void);			// ITEMS用メニュー表示テーブル設定関数	<1.1.3.7.29>
//@ [D099] 2016-06-27 追加(香川)end
//@ [D027] 2016-07-05 追加(香川)start
static	void	set_seq_mod_dsp(void);				// ITEM_SEL_SEQ_CHK設定値変更表示		<1.1.3.7.30>
static	void	set_seq_permit_dsp(void);			// ITEM_SEL_SEQ_CHK変更許可表示			<1.1.3.7.31>
//@ [D027] 2016-07-05 追加(香川)end

/********************************************************************/
/*					モジュール間共通データ							*/
/*					変数宣言部										*/
/********************************************************************/
//@ [D099] 2016-06-27 追加(香川)start
__no_init	const	uchar*	menu18_tbl[SET_DSP_ITEM_MAX-1];			// メニュー表示用文字列格納
__no_init			uchar	set_itemsmenu_itemcnt;					// メニュー表示用アイテム数
//@ [D099] 2016-06-27 追加(香川)end

/********************************************************************/
/*					テーブル宣言部									*/
/********************************************************************/
//----------------------
// SET-18
//----------------------

//@ [D027] 2016-07-05 変更(香川)start
//@#define			SET_MENU18_NUM		(13)
#define			SET_MENU18_NUM		(14)
//@ [D027] 2016-07-05 変更(香川)end
//@ [D099] 2016-06-27 変更(香川)start
//@static const uchar *menu18_tbl[SET_MENU18_NUM] = {
static const uchar *menu18_base_tbl[SET_MENU18_NUM] = {
//@ [D099] 2016-06-27 変更(香川)end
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
		SET_S_C_IO,			// "Ig"
//@ [D027] 2016-07-05 変更(香川)start
//@		SET_S_C_TRIP_A		// "TRIP/AL"
//@ [D026-1] 2016-07-15 変更(三並)start
//@		SET_S_C_TRIP_A,		// "TRIP/AL"
		SET_S_C_FREE,		// "FREE"
//@ [D026-1] 2016-07-15 変更(三並)end
		SET_S_C_SEQ			// "SEQ_CHK"
//@ [D027] 2016-07-05 変更(香川)end
};

//----------------------
#define			SET_SET18_NUM		(2)
static const uchar *set18_tbl[SET_SET18_NUM] = {
		SET_C_ON,			// "ON"			※選択項目は連続させること
		SET_C_OFF			// "OFF"	 	※選択項目は連続させること
};
//@ [B023] 2015-02-18 追加(三並)start
static const uchar *set_check_onoff_tbl[2] = {
		SET_REF_C_ON,			// " [ON]"
		SET_REF_C_OFF			// " [OFF]"
};
//ISEL設定値確認用テーブル
//@ [D027] 2016-07-05 変更(香川)start
//@static const ushort set_isel_chk_tbl[13]={
static const ushort set_isel_chk_tbl[SET_MENU18_NUM]={
//@ [D027] 2016-07-05 変更(香川)end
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
//@ [D027] 2016-07-05 変更(香川)start
//@	SET_ISEL_TPAL_STS		// トリップアラーム表示有無
//@ [D026-1] 2016-07-15 変更(三並)start
//@	SET_ISEL_TPAL_STS,		// トリップアラーム表示有無
	SET_ISEL_FREE_STS,		// FREE表示有無
//@ [D026-1] 2016-07-15 変更(三並)end
	SET_ISEL_SEQ_STS		// 検相画面表示有無
//@ [D027] 2016-07-05 変更(香川)end
};
//@ [B023] 2015-02-18 追加(三並)end

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ITEM_SEL表示												
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7													
  機能 			: ITEM_SEL設定の表示および設定を行う。						
  呼出し		: void set_item_dsp(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_item_dsp(void)
{
//@ [D039] 2016-07-21 追加(三並)start
	uchar		select_offsetitem = 0;	///ローカルデータ：選択中アイテム(補正用)(初期値：0)
//@ [D039] 2016-07-21 追加(三並)end
	/// 計測値表示以外[2]が0(非表示)の場合
	if (OFF == dispsts.lcdset[SET_DSP_LEVEL2])
	{
		//// ITEM_SELメニュー表示(1.1.3.7.1)を実行する
		set_item_menu_dsp();
	}
	///【その他】
	else
	{
//@ [D039] 2016-07-21 追加(三並)start
//@		////【計測値表示以外[1]チェック】
//@		switch(dispsts.lcdset[SET_DSP_LEVEL1])
		select_offsetitem = dispsts.lcdset[SET_DSP_LEVEL1];
		//※リスト順に非表示判定すること。
		//※尚、最後の検相表示について、リスト数を超えてしまう為インクリメントは不要
		////【電力量(回生)表示なしの場合】
		if ( chk_REGWh_disp_onoff() == DISP_NG)
		{
			/////【選択中アイテム(補正用)が電力量(回生)以上の場合】
			if( select_offsetitem >= SET_DSP_ITEM_EPREG)
			{
				////// 選択中アイテム(補正用)をインクリメントする。
				select_offsetitem++;
			}
		}
		//// 【遮断器種別がNFの場合】
		if (d_set_mon.etr.etr1.btype == NF)
		{
			/////【選択中アイテム(補正用)が漏洩電流以上の場合】
			if( select_offsetitem >= SET_DSP_ITEM_IO)
			{
				////// 選択中アイテム(補正用)をインクリメントする。
				select_offsetitem++;
			}
		}
		////【選択中アイテム(補正用)チェック】
		switch(select_offsetitem)
//@ [D039] 2016-07-21 変更(三並)end
		{
			///// A(1)
			case (uchar)SET_DSP_ITEM_A:
				//////【計測値表示以外[3]がON】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
					/////// ITEM_SEL_A変更許可表示(1.1.3.7.3)を実行する
					set_a_permit_dsp();
				}
				/////【その他】
				else
				{
					// ITEM_SEL_A設定値変更表示(1.1.3.7.2)を実行する
					set_a_mod_dsp();
				}
				break;
			///// V(2)
			case (uchar)SET_DSP_ITEM_V:
				//////【計測値表示以外[3]がON】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
					/////// ITEM_SEL_V変更許可表示(1.1.3.7.6)を実行する
					set_v_permit_dsp();
				}
				/////【その他】
				else
				{
					/////// ITEM_SEL_V設定値変更表示(1.1.3.7.5)を実行する
					set_v_mod_dsp();
				}
				break;
			///// W(3)
			case (uchar)SET_DSP_ITEM_W:
				//////【計測値表示以外[3]がON】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
					/////// ITEM_SEL_W変更許可表示(1.1.3.7.8)を実行する
					set_w_permit_dsp();
				}
				/////【その他】
				else
				{
					/////// ITEM_SEL_W設定値変更表示(1.1.3.7.7)を実行する
					set_w_mod_dsp();
				}
				break;
			///// VAR(4)
			case (uchar)SET_DSP_ITEM_VAR:
				//////【計測値表示以外[3]がON】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
					/////// ITEM_SEL_VAR変更許可表示(1.1.3.7.10)を実行する
					set_var_permit_dsp();
				}
				/////【その他】
				else
				{
					/////// ITEM_SEL_VAR設定値変更表示(1.1.3.7.9)を実行する
					set_var_mod_dsp();
				}
				break;
			///// Wh(5)
			case (uchar)SET_DSP_ITEM_EP:
				//////【計測値表示以外[3]がON】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
					/////// ITEM_SEL_Wh変更許可表示(1.1.3.7.12)を実行する
					set_wh_permit_dsp();
				}
				/////【その他】
				else
				{
					/////// ITEM_SEL_Wh設定値変更表示(1.1.3.7.11)を実行する
					set_wh_mod_dsp();
				}
				break;
			///// REG_Wh(6)
			case (uchar)SET_DSP_ITEM_EPREG:
				//////【計測値表示以外[3]がON】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
					/////// ITEM_SEL_REG_Wh変更許可表示(1.1.3.7.14)を実行する
					set_reg_wh_permit_dsp();
				}
				/////【その他】
				else
				{
					/////// ITEM_SEL_REG_Wh設定値変更表示(1.1.3.7.13)を実行する
					set_reg_wh_mod_dsp();
				}
				break;
				
			///// varh(7)
			case (uchar)SET_DSP_ITEM_EQ:
				//////【計測値表示以外[3]がON】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
					/////// ITEM_SEL_varh変更許可表示(1.1.3.7.16)を実行する
					set_varh_permit_dsp();
				}
				/////【その他】
				else
				{
					/////// ITEM_SEL_varh設定値変更表示(1.1.3.7.15)を実行する
					set_varh_mod_dsp();
				}
				break;
			///// PF(8)
			case (uchar)SET_DSP_ITEM_PF:
				//////【計測値表示以外[3]がON】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
					/////// ITEM_SEL_PF変更許可表示(1.1.3.7.18)を実行する
					set_pf_permit_dsp();
				}
				/////【その他】
				else
				{
					/////// ITEM_SEL_PF設定値変更表示(1.1.3.7.17)を実行する
					set_pf_mod_dsp();
				}
				break;
			///// HZ(9)
			case (uchar)SET_DSP_ITEM_HZ:
				//////【計測値表示以外[3]がON】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
					/////// ITEM_SEL_Hz変更許可表示(1.1.3.7.20)を実行する
					set_hz_permit_dsp();
				}
				/////【その他】
				else
				{
					/////// ITEM_SEL_Hz設定値変更表示(1.1.3.7.19)を実行する
					set_hz_mod_dsp();
				}
				break;
			///// HI(A)(10)
			case (uchar)SET_DSP_ITEM_HI_A:
				//////【計測値表示以外[3]がON】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
					/////// ITEM_SEL_HI(A)変更許可表示(1.1.3.7.23)を実行する
					set_hia_permit_dsp();
				}
				/////【その他】
				else
				{
					/////// ITEM_SEL_HI(A)設定値変更表示(1.1.3.7.21)を実行する
					set_hia_mod_dsp();
				}
				break;
			///// HI(%)(11)
			case (uchar)SET_DSP_ITEM_HI_P:
				//////【計測値表示以外[3]がON】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
					/////// ITEM_SEL_HI(%)変更許可表示(1.1.3.7.24)を実行する
					set_hip_permit_dsp();
				}
				/////【その他】
				else
				{
					/////// ITEM_SEL_HI(%)設定値変更表示(1.1.3.7.23)を実行する
					set_hip_mod_dsp();
				}
				break;
			///// Ig(12)
			case (uchar)SET_DSP_ITEM_IO:
				//////【計測値表示以外[3]がON】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
					/////// ITEM_SEL_IO変更許可表示	(1.1.3.7.26)を実行する
					set_io_permit_dsp();
				}
				/////【その他】
				else
				{
					/////// ITEM_SEL_IO設定値変更表示(1.1.3.7.25)を実行する
					set_io_mod_dsp();
				}
				break;
//@ [D026-1] 2016-07-15 変更(三並)start
//@			///// TRIP/AL(13)
//@			case (uchar)SET_DSP_ITEM_TRIP_A:
			///// FREE(13)
			case (uchar)SET_DSP_ITEM_FREE:
//@ [D026-1] 2016-07-15 変更(三並)end
				//////【計測値表示以外[3]がON】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
//@ [D026-1] 2016-07-15 変更(三並)start
//@					/////// ITEM_SEL_TRIP変更許可表示(1.1.3.7.28)を実行する
//@					set_trip_permit_dsp();
					/////// ITEM_SEL_FREE変更許可表示(1.1.3.7.28)を実行する
					set_free_permit_dsp();
//@ [D026-1] 2016-07-15 変更(三並)end
				}
				/////【その他】
				else
				{
//@ [D026-1] 2016-07-15 変更(三並)start
//@					/////// ITEM_SEL_TRIP設定値変更表示(1.1.3.7.27)を実行する
//@					set_trip_mod_dsp();
					/////// ITEM_SEL_FREE設定値変更表示(1.1.3.7.27)を実行する
					set_free_mod_dsp();
//@ [D026-1] 2016-07-15 変更(三並)end
				}
				break;
//@ [D027] 2016-07-05 追加(香川)start
			///// SEQ_CHK(14)
			case (uchar)SET_DSP_ITEM_SEQ:
				//////【計測値表示以外[3]がON】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
					/////// ITEM_SEL_SEQ_CHK変更許可表示(1.1.3.7.31)を実行する
					set_seq_permit_dsp();
				}
				/////【その他】
				else
				{
					/////// ITEM_SEL_SEQ_CHK設定値変更表示(1.1.3.7.30)を実行する
					set_seq_mod_dsp();
				}
				break;
//@ [D027] 2016-07-05 追加(香川)end
			////その他
			default :
				////// 未処理
				break;
		}
	}
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ITEM_SELメニュー表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7.1													
  機能 			: ITEM_SELメニューの表示を行う。							
  呼出し		: void set_item_menu_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_item_menu_dsp(void)
{	
	uchar list_max_cnt = 0;			///ローカルデータ： 最大リスト表示数(初期値：0)
	uchar work = 0;					///ローカルデータ：表示上のフォーカス位置(初期値：0)
	uchar option = 0x00;			///ローカルデータ：オプション内容(▼：0x01/▲：0x02/▼▲：0x03)(初期値：0)
//@ [B023] 2015-02-18 追加(三並)start
	uchar sel_onoff = 0;			///ローカルデータ：リスト位置のONOFF設定(初期値：0)
//@ [B023] 2015-02-18 追加(三並)end
//@ [D099] 2016-06-27 追加(香川)start
	uchar select_offsetitem = 0;	///ローカルデータ：選択中アイテム(補正用)(初期値：0)
//@ [D099] 2016-06-27 追加(香川)end

//@ [D027][D099] 2016-06-27 追加(香川)start
	/// 選択中アイテム(補正用)に現在選択中のアイテムを格納する
	select_offsetitem = dispsts.lcdset[SET_DSP_LEVEL1];

	//※リスト順に非表示判定すること。
	//※尚、最後の検相表示について、リスト数を超えてしまう為インクリメントは不要
//@ [D039] 2016-07-21 追加(三並)start
	///【電力量(回生)表示なしの場合】
	if ( chk_REGWh_disp_onoff() == DISP_NG)
	{
		///【選択中アイテム(補正用)が電力量(回生)以上の場合】
		if( select_offsetitem >= SET_DSP_ITEM_EPREG)
		{
			///// 選択中アイテム(補正用)をインクリメントする。
			select_offsetitem++;
		}
	}
//@ [D039] 2016-07-21 追加(三並)end
	/// 【遮断器種別がNFの場合】
	if (d_set_mon.etr.etr1.btype == NF)
	{
		///【選択中アイテム(補正用)が漏洩電流以上の場合】
		if( select_offsetitem >= SET_DSP_ITEM_IO)
		{
			///// 選択中アイテム(補正用)をインクリメントする。
			select_offsetitem++;
		}
	}
//@ [D027][D099] 2016-06-27 追加(香川)end

	///タイトル表示(SET:I_SEL:_)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x03,SET_S_C_SET,SET_S_C_ISEL,NULL);

	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////最大リスト表示数にリスト表示できる数(横)を格納
//@ [B023] 2015-02-18 変更(三並)start
//@		list_max_cnt = LCD_PDMENU_MAX_CNT_H;
//@ [D017] 2016-07-05 変更(香川)start
//@		list_max_cnt = LCD_PDMENU_MAX_CNT_H-2;
		list_max_cnt = LCD_PDMENU_MAX_CNT_H-1;
//@ [D017] 2016-07-05 変更(香川)end
//@ [B023] 2015-02-18 変更(三並)end
	}
	///【その他】
	else
	{
		////最大リスト表示数にリスト表示できる数(縦)を格納
//@ [B023] 2015-02-18 変更(三並)start
//@		list_max_cnt = LCD_PDMENU_MAX_CNT_V; 
		list_max_cnt = LCD_PDMENU_MAX_CNT_V-2; 
//@ [B023] 2015-02-18 変更(三並)end
	}
	
	///【内容数 が リスト最大個数 超過】
//@ [D099] 2016-06-27 変更(香川)start
//@	if(SET_DSP_ITEM_TRIP_A > list_max_cnt)
	if(set_itemsmenu_itemcnt > list_max_cnt)
//@ [D099] 2016-06-27 変更(香川)end
	{
		//// 【(仮想フォーカス位置 - 表示開始位置) が フォーカス位置 以上】
		if(((dispsts.lcdset[SET_DSP_LEVEL1]-1) - F_pos) >=  list_max_cnt )
		{
//@ [D099] 2016-07-11 変更(三並)start
///			/////表示開始位置を一つ上げる
///			F_pos++;
			/////表示開始位置を上げる
			F_pos = ((dispsts.lcdset[SET_DSP_LEVEL1]-1) - list_max_cnt + 1);
//@ [D099] 2016-07-11 変更(三並)end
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
//@ [D099] 2016-06-27 変更(香川)start
//@		else if(F_pos == (SET_DSP_ITEM_TRIP_A - list_max_cnt))
		else if (F_pos == (set_itemsmenu_itemcnt - list_max_cnt))
//@ [D099] 2016-06-27 変更(香川)end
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
	}

//@ [B023] 2015-02-18 追加(三並)start
	///ITEM_S設定値取得処理を実行し、リスト位置のONOFF設定値を格納する。
//@ [D099] 2016-06-27 変更(香川)start
//@	sel_onoff = SETONOFF(get_items_onoff(dispsts.lcdset[SET_DSP_LEVEL1]-1));
	sel_onoff = SETONOFF(get_items_onoff(select_offsetitem-1));
//@ [D099] 2016-06-27 変更(香川)end
//@ [B023] 2015-02-18 追加(三並)end

	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
//@ [B023] 2015-02-18 変更(三並)start
//@		lcd_disp_pdmenu( 0, 10, &menu18_tbl[F_pos], list_max_cnt, work, NULL, lcd_set.lcd1.directin, option);
		lcd_disp_pdmenu( 0, 10, &menu18_tbl[F_pos], list_max_cnt, work, set_check_onoff_tbl[sel_onoff], lcd_set.lcd1.directin, option);
//@ [B023] 2015-02-18 変更(三並)end


	}
	///【その他】
	else
	{
		////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
//@ [B023] 2015-02-18 変更(三並)start
//@		lcd_disp_pdmenu( 5, 3, &menu18_tbl[F_pos], list_max_cnt, work, NULL, lcd_set.lcd1.directin, option);
		lcd_disp_pdmenu( 5, 3, &menu18_tbl[F_pos], list_max_cnt, work, set_check_onoff_tbl[sel_onoff], lcd_set.lcd1.directin, option);
//@ [B023] 2015-02-18 変更(三並)end
	}	
	
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	/// キー操作(メニュー)(A.7)を実行する
	set_key_menu(&dispsts.lcdset[SET_DSP_LEVEL1],
				 &dispsts.lcdset[SET_DSP_LEVEL2],
//@[B021] 2015-02-19 壬生(変更) start
//@				 SET_DSP_ITEM_A, SET_DSP_ITEM_TRIP_A,
//@				 SET_DSP_ITEM_A, SET_DSP_ITEM_TRIP_A);
//@ [D099] 2016-06-27 変更(香川)start
//@				 SET_DSP_ITEM_A, SET_DSP_ITEM_TRIP_A,
//				 SET_DSP_ITEM_TRIP_A, SET_DSP_ITEM_A);
				 SET_DSP_ITEM_A, set_itemsmenu_itemcnt,
				 set_itemsmenu_itemcnt, SET_DSP_ITEM_A);
//@ [D099] 2016-06-27 変更(香川)end
//@[B021] 2015-02-19 壬生(変更) end

//@[B021] 2015-02-20 壬生(追加) start
	///【UP押下】
	if(sw_data == SW_UP)
	{
		////【フォーカス位置が最下段】
//@ [D099] 2016-06-27 変更(香川)start
//@		if(dispsts.lcdset[SET_DSP_LEVEL1] == SET_DSP_ITEM_TRIP_A)
		if(dispsts.lcdset[SET_DSP_LEVEL1] == set_itemsmenu_itemcnt)
//@ [D099] 2016-06-27 変更(香川)end
		{
			/////表示開始位置を最下段にする(メニュー最大数-表示可能数)
//@ [D099] 2016-06-27 追加(香川)start
//@			F_pos =  SET_DSP_ITEM_TRIP_A - list_max_cnt;
			F_pos =  set_itemsmenu_itemcnt - list_max_cnt;
//@ [D099] 2016-06-27 追加(香川)end
		}
	}
	///【DOWN押下】
	else if(sw_data == SW_DOWN)
	{
		////【フォーカス位置が最上段】
		if(dispsts.lcdset[SET_DSP_LEVEL1] == SET_DSP_ITEM_A)
		{
			/////表示開始位置を最上段(0)にする
			F_pos = 0;
		}
	}
//@[B021] 2015-02-20 壬生(追加) end
	
	///【エンターが押された場合】
	if (SW_ENTER == sw_data)
	{
//@ [B023] 2015-02-18 変更(三並)start
//@		////【計測値表示以外[1]チェック】
//@		switch(dispsts.lcdset[SET_DSP_LEVEL1])
//@		{
//@			/////1番目：A
//@			case (uchar)SET_DSP_ITEM_A:
//@				////// 電流のONOFFをワークに取り出す
//@				set_mod_work[SET_WORK_OFS_0] = SETONOFF((lcd_set.lcd3.meter_view & SET_ISEL_I_STS));
//@				break;
//@			/////2番目：V
//@			case (uchar)SET_DSP_ITEM_V:
//@				////// 電圧のONOFFをワークに取り出す
//@				set_mod_work[SET_WORK_OFS_0] = SETONOFF((lcd_set.lcd3.meter_view & SET_ISEL_V_STS));
//@				break;
//@			/////3番目：W
//@			case (uchar)SET_DSP_ITEM_W:
//@				////// 電力のONOFFをワークに取り出す
//@				set_mod_work[SET_WORK_OFS_0] = SETONOFF((lcd_set.lcd3.meter_view & SET_ISEL_P_STS));
//@				break;
//@			/////4番目：var
//@			case (uchar)SET_DSP_ITEM_VAR:
//@				////// 無効電力のONOFFをワークに取り出す
//@				set_mod_work[SET_WORK_OFS_0] = SETONOFF((lcd_set.lcd3.meter_view & SET_ISEL_Q_STS));
//@				break;
//@			/////5番目：Wh
//@			case (uchar)SET_DSP_ITEM_EP:
//@				////// 電力量のONOFFをワークに取り出す
//@				set_mod_work[SET_WORK_OFS_0] = SETONOFF((lcd_set.lcd3.meter_view & SET_ISEL_EP_STS));
//@				break;
//@			/////6番目：REG
//@			case (uchar)SET_DSP_ITEM_EPREG:
//@				////// 電力量(回生)のONOFFをワークに取り出す
//@				set_mod_work[SET_WORK_OFS_0] = SETONOFF((lcd_set.lcd3.meter_view & SET_ISEL_EPREG_STS));
//@				break;
//@			/////7番目：varh
//@			case (uchar)SET_DSP_ITEM_EQ:
//@				////// 無効電力量のONOFFをワークに取り出す
//@				set_mod_work[SET_WORK_OFS_0] = SETONOFF((lcd_set.lcd3.meter_view & SET_ISEL_EQ_STS));
//@				break;
//@			/////8番目：PF
//@			case (uchar)SET_DSP_ITEM_PF:
//@				////// 力率のONOFFをワークに取り出す
//@				set_mod_work[SET_WORK_OFS_0] = SETONOFF((lcd_set.lcd3.meter_view & SET_ISEL_PF_STS));
//@				break;
//@			/////9番目：Hz
//@			case (uchar)SET_DSP_ITEM_HZ:
//@				////// 周波数のONOFFをワークに取り出す
//@				set_mod_work[SET_WORK_OFS_0] = SETONOFF((lcd_set.lcd3.meter_view & SET_ISEL_HZ_STS));
//@				break;
//@			/////10番目：HI(A)
//@			case (uchar)SET_DSP_ITEM_HI_A:
//@				////// 高調波のONOFFをワークに取り出す
//@				set_mod_work[SET_WORK_OFS_0] = SETONOFF((lcd_set.lcd3.meter_view & SET_ISEL_HI_STS));
//@				break;
//@			/////11番目：HI(%)
//@			case (uchar)SET_DSP_ITEM_HI_P:
//@				////// 含有のONOFFをワークに取り出す
//@				set_mod_work[SET_WORK_OFS_0] = SETONOFF((lcd_set.lcd3.meter_view & SET_ISEL_HP_STS));
//@				break;
//@			/////12番目：Io
//@			case (uchar)SET_DSP_ITEM_IO:
//@				////// 漏電のONOFFをワークに取り出す
//@				set_mod_work[SET_WORK_OFS_0] = SETONOFF((lcd_set.lcd3.meter_view & SET_ISEL_IG_STS));
//@				break;
//@			//13番目：TRIP/ALL
//@			case (uchar)SET_DSP_ITEM_TRIP_A:
//@				////// アラームのONOFFをワークに取り出す
//@				set_mod_work[SET_WORK_OFS_0] = SETONOFF((lcd_set.lcd3.meter_view & SET_ISEL_TPAL_STS));
//@				break;
//@			/////その他
//@			default:
//@				//////無処理
//@				break;
//@		}
		set_mod_work[SET_WORK_OFS_0] = sel_onoff;
//@ [B023] 2015-02-18 変更(三並)end

	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ITEM_SEL_A設定値変更表示									
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7.2													
  機能 			: set_a_mod_dspの設定値変更を行う。							
  呼出し		: void set_a_mod_dsp(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_a_mod_dsp(void)
{
	///タイトル表示(SET:I_SEL:A)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ISEL,SET_S_C_A);
	
	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 3, 0, &set18_tbl[0], SET_SET18_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 4, &set18_tbl[0], SET_SET18_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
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
  ﾓｼﾞｭｰﾙ名		: ITEM_SEL_A変更許可表示									
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7.3													
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_a_permit_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_a_permit_dsp(void)
{
	///タイトル表示(SET/I_SEL/A)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ISEL,SET_S_C_A);

	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);

	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL3);

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	/// 【Enter かつ 変更選択状態がYESの場合】
	if ( (SW_ENTER == sw_data) && (YES == set_chg_sts) )
	{
		//// 【ON/OFFが更新されている場合】
		if ( set_mod_work[SET_WORK_OFS_0] == (lcd_set.lcd3.meter_view & SET_ISEL_I_STS))
		{
			/////【ON選択】
			if(set_mod_work[SET_WORK_OFS_0] == 0)
			{
				//////ISEL(計測値種別毎表示ON/OFF)に電流表示有無をセット
				lcd_set.lcd3.meter_view |= SET_ISEL_I_STS;
			}
			/////【その他】
			else
			{
				//////ISEL(計測値種別毎表示ON/OFF)に電流表示有無をリセット
				lcd_set.lcd3.meter_view &= ~SET_ISEL_I_STS;
			}
			/////リクエスト情報(FRAM読書き項目)にITEM表示有無設定状態記憶値をセット
			req_inf.req_detail.eeprom_rw = EEP_ITEM_SET;
			/////リクエスト情報(FRAM書込み要求)をON
			req_inf.request.eeprom_write = ON;
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ITEM_SEL_V設定値変更表示									
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7.4													
  機能 			: set_v_mod_dspの設定値変更を行う。							
  呼出し		: void set_v_mod_dsp(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_v_mod_dsp(void)
{
	///タイトル表示(SET:I_SEL:V)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ISEL,SET_S_C_V);
	
	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 3, 0, &set18_tbl[0], SET_SET18_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 4, &set18_tbl[0], SET_SET18_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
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
  ﾓｼﾞｭｰﾙ名		: ITEM_SEL_V変更許可表示									
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7.5													
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_v_permit_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_v_permit_dsp(void)
{
	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);

	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL3);

	///タイトル表示(SET:I_SEL:V)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ISEL,SET_S_C_V);

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	/// 【Enter かつ 変更選択状態がYESの場合】
	if ( (SW_ENTER == sw_data) && (YES == set_chg_sts) )
	{
		//// 【ON/OFFが更新されている場合】
		if ( set_mod_work[SET_WORK_OFS_0] == ((lcd_set.lcd3.meter_view & SET_ISEL_V_STS)>>1))
		{
			/////【ON選択】
			if(set_mod_work[SET_WORK_OFS_0] == 0)
			{
				//////ISEL(計測値種別毎表示ON/OFF)に電圧表示有無をセット
				lcd_set.lcd3.meter_view |= SET_ISEL_V_STS;
			}
			/////【その他】
			else
			{
				//////ISEL(計測値種別毎表示ON/OFF)に電圧表示有無をリセット
				lcd_set.lcd3.meter_view &= ~SET_ISEL_V_STS;
			}
			/////リクエスト情報(FRAM読書き項目)にITEM表示有無設定状態記憶値をセット
			req_inf.req_detail.eeprom_rw = EEP_ITEM_SET;
			/////リクエスト情報(FRAM書込み要求)をON
			req_inf.request.eeprom_write = ON;
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ITEM_SEL_W設定値変更表示									
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7.6													
  機能 			: set_w_mod_dspの設定値変更を行う。							
  呼出し		: void set_w_mod_dsp(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_w_mod_dsp(void)
{
	///タイトル表示(SET:I_SEL:W)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ISEL,SET_S_C_W);
	
	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 3, 0, &set18_tbl[0], SET_SET18_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 4, &set18_tbl[0], SET_SET18_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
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
  ﾓｼﾞｭｰﾙ名		: ITEM_SEL_W変更許可表示									
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7.7													
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_w_permit_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_w_permit_dsp(void)
{
	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);

	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL3);

	///タイトル表示(SET:I_SEL:W)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ISEL,SET_S_C_W);

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	/// 【Enter かつ 変更選択状態がYESの場合】
	if ( (SW_ENTER == sw_data) && (YES == set_chg_sts) )
	{
		//// 【ON/OFFが更新されている場合】
		if ( set_mod_work[SET_WORK_OFS_0] == ((lcd_set.lcd3.meter_view & SET_ISEL_P_STS)>>2))
		{
			/////【ON選択】
			if(set_mod_work[SET_WORK_OFS_0] == 0)
			{
				//////ISEL(計測値種別毎表示ON/OFF)に電力表示有無をセット
				lcd_set.lcd3.meter_view |= SET_ISEL_P_STS;
			}
			/////【その他】
			else
			{
				//////ISEL(計測値種別毎表示ON/OFF)に電力表示有無をリセット
				lcd_set.lcd3.meter_view &= ~SET_ISEL_P_STS;
			}
			/////リクエスト情報(FRAM読書き項目)にITEM表示有無設定状態記憶値をセット
			req_inf.req_detail.eeprom_rw = EEP_ITEM_SET;
			/////リクエスト情報(FRAM書込み要求)をON
			req_inf.request.eeprom_write = ON;
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ITEM_SEL_VAR設定値変更表示								
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7.8													
  機能 			: set_var_mod_dspの設定値変更を行う。						
  呼出し		: void set_var_mod_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_var_mod_dsp(void)
{
	///タイトル表示(SET:I_SEL:VAR)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ISEL,SET_S_C_VAR);
	
	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 3, 0, &set18_tbl[0], SET_SET18_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 4, &set18_tbl[0], SET_SET18_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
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
  ﾓｼﾞｭｰﾙ名		: ITEM_SEL_VAR変更許可表示									
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7.9													
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_var_permit_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_var_permit_dsp(void)
{
	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);

	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL3);

	///タイトル表示(SET:I_SEL:VAR)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ISEL,SET_S_C_VAR);

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	/// 【Enter かつ 変更選択状態がYESの場合】
	if ( (SW_ENTER == sw_data) && (YES == set_chg_sts) )
	{
		//// 【ON/OFFが更新されている場合】
		if ( set_mod_work[SET_WORK_OFS_0] == ((lcd_set.lcd3.meter_view & SET_ISEL_Q_STS)>>3))
		{
			/////【ON選択】
			if(set_mod_work[SET_WORK_OFS_0] == 0)
			{
				//////ISEL(計測値種別毎表示ON/OFF)に無効電力表示有無をセット
				lcd_set.lcd3.meter_view |= SET_ISEL_Q_STS;
			}
			/////【その他】
			else
			{
				//////ISEL(計測値種別毎表示ON/OFF)に無効電力表示有無をリセット
				lcd_set.lcd3.meter_view &= ~SET_ISEL_Q_STS;
			}
			/////リクエスト情報(FRAM読書き項目)にITEM表示有無設定状態記憶値をセット
			req_inf.req_detail.eeprom_rw = EEP_ITEM_SET;
			/////リクエスト情報(FRAM書込み要求)をON
			req_inf.request.eeprom_write = ON;
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ITEM_SEL_Wh設定値変更表示									
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7.10												
  機能 			: set_wh_mod_dspの設定値変更を行う。						
  呼出し		: void set_wh_mod_dsp(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_wh_mod_dsp(void)
{
	///タイトル表示(SET:I_SEL:WH)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ISEL,SET_S_C_EP);
	
	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 3, 0, &set18_tbl[0], SET_SET18_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 4, &set18_tbl[0], SET_SET18_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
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
  ﾓｼﾞｭｰﾙ名		: ITEM_SEL_Wh変更許可表示									
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7.11												
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_wh_permit_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_wh_permit_dsp(void)
{
	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);

	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL3);

	///タイトル表示(SET:I_SEL:WH)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ISEL,SET_S_C_EP);

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	/// 【Enter かつ 変更選択状態がYESの場合】
	if ( (SW_ENTER == sw_data) && (YES == set_chg_sts) )
	{
		//// 【ON/OFFが更新されている場合】
		if ( set_mod_work[SET_WORK_OFS_0] == ((lcd_set.lcd3.meter_view & SET_ISEL_EP_STS)>>4))
		{
			/////【ON選択】
			if(set_mod_work[SET_WORK_OFS_0] == OFF)
			{
				//////ISEL(計測値種別毎表示ON/OFF)に電力量表示有無をセット
				lcd_set.lcd3.meter_view |= SET_ISEL_EP_STS;
			}
			/////【その他】
			else
			{
				//////ISEL(計測値種別毎表示ON/OFF)に電力量表示有無をリセット
				lcd_set.lcd3.meter_view &= ~SET_ISEL_EP_STS;
			}
			/////リクエスト情報(FRAM読書き項目)にITEM表示有無設定状態記憶値をセット
			req_inf.req_detail.eeprom_rw = EEP_ITEM_SET;
			/////リクエスト情報(FRAM書込み要求)をON
			req_inf.request.eeprom_write = ON;
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ITEM_SEL_REG_Wh設定値変更表示								
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7.12												
  機能 			: set_wh_mod_dspの設定値変更を行う。						
  呼出し		: void set_wh_mod_dsp(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_reg_wh_mod_dsp(void)
{
	///タイトル表示(SET:I_SEL:REG_WH)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ISEL,SET_S_C_EPREG);
	
	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 3, 0, &set18_tbl[0], SET_SET18_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 4, &set18_tbl[0], SET_SET18_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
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
  ﾓｼﾞｭｰﾙ名		: ITEM_SEL_REG_Wh変更許可表示								
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7.13												
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_wh_permit_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_reg_wh_permit_dsp(void)
{
	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);

	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL3);

	///タイトル表示(SET:I_SEL:REG_WH)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ISEL,SET_S_C_EPREG);

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	/// 【Enter かつ 変更選択状態がYESの場合】
	if ( (SW_ENTER == sw_data) && (YES == set_chg_sts) )
	{
		//// 【ON/OFFが更新されている場合】
		if ( set_mod_work[SET_WORK_OFS_0] == ((lcd_set.lcd3.meter_view & SET_ISEL_EPREG_STS)>>5))
		{
			/////【ON選択】
			if(set_mod_work[SET_WORK_OFS_0] == 0)
			{
				//////ISEL(計測値種別毎表示ON/OFF)に電力量(回生)表示有無をセット
				lcd_set.lcd3.meter_view |= SET_ISEL_EPREG_STS;
			}
			/////【その他】
			else
			{
				//////ISEL(計測値種別毎表示ON/OFF)に電力量(回生)表示有無をリセット
				lcd_set.lcd3.meter_view &= ~SET_ISEL_EPREG_STS;
			}
			/////リクエスト情報(FRAM読書き項目)にITEM表示有無設定状態記憶値をセット
			req_inf.req_detail.eeprom_rw = EEP_ITEM_SET;
			/////リクエスト情報(FRAM書込み要求)をON
			req_inf.request.eeprom_write = ON;
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ITEM_SEL_varh設定値変更表示								
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7.14												
  機能 			: set_varh_mod_dspの設定値変更を行う。						
  呼出し		: void set_varh_mod_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_varh_mod_dsp(void)
{
	///タイトル表示(SET:I_SEL:VARH)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ISEL,SET_S_C_EQ);
	
	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 3, 0, &set18_tbl[0], SET_SET18_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 4, &set18_tbl[0], SET_SET18_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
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
  ﾓｼﾞｭｰﾙ名		: ITEM_SEL_varh変更許可表示									
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7.15												
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_varh_permit_dsp(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_varh_permit_dsp(void)
{
	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);

	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL3);

	///タイトル表示(SET:I_SEL:VARH)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ISEL,SET_S_C_EQ);

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	/// 【Enter かつ 変更選択状態がYESの場合】
	if ( (SW_ENTER == sw_data) && (YES == set_chg_sts) )
	{
		//// 【ON/OFFが更新されている場合】
		if ( set_mod_work[SET_WORK_OFS_0] == ((lcd_set.lcd3.meter_view & SET_ISEL_EQ_STS)>>6))
		{
			/////【ON選択】
			if(set_mod_work[SET_WORK_OFS_0] == 0)
			{
				//////ISEL(計測値種別毎表示ON/OFF)に無効電力量表示有無をセット
				lcd_set.lcd3.meter_view |= SET_ISEL_EQ_STS;
			}
			/////【その他】
			else
			{
				//////ISEL(計測値種別毎表示ON/OFF)に無効電力量表示有無をリセット
				lcd_set.lcd3.meter_view &= ~SET_ISEL_EQ_STS;
			}
			/////リクエスト情報(FRAM読書き項目)にITEM表示有無設定状態記憶値をセット
			req_inf.req_detail.eeprom_rw = EEP_ITEM_SET;
			/////リクエスト情報(FRAM書込み要求)をON
			req_inf.request.eeprom_write = ON;
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ITEM_SEL_PF設定値変更表示									
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7.16												
  機能 			: set_pf_mod_dspの設定値変更を行う。						
  呼出し		: void set_pf_mod_dsp(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_pf_mod_dsp(void)
{
	///タイトル表示(SET:I_SEL:PF)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ISEL,SET_S_C_PF);
	
	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 3, 0, &set18_tbl[0], SET_SET18_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 4, &set18_tbl[0], SET_SET18_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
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
  ﾓｼﾞｭｰﾙ名		: ITEM_SEL_PF変更許可表示									
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7.17												
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_pf_permit_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_pf_permit_dsp(void)
{
	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);

	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL3);

	///タイトル表示(SET:I_SEL:PF)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ISEL,SET_S_C_PF);

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	/// 【Enter かつ 変更選択状態がYESの場合】
	if ( (SW_ENTER == sw_data) && (YES == set_chg_sts) )
	{
		//// 【ON/OFFが更新されている場合】
		if ( set_mod_work[SET_WORK_OFS_0] == ((lcd_set.lcd3.meter_view & SET_ISEL_PF_STS)>>7))
		{
			/////【ON選択】
			if(set_mod_work[SET_WORK_OFS_0] == 0)
			{
				//////ISEL(計測値種別毎表示ON/OFF)に力率表示有無をセット
				lcd_set.lcd3.meter_view |= SET_ISEL_PF_STS;
			}
			/////【その他】
			else
			{
				//////ISEL(計測値種別毎表示ON/OFF)に力率表示有無をリセット
				lcd_set.lcd3.meter_view &= ~SET_ISEL_PF_STS;
			}
			/////リクエスト情報(FRAM読書き項目)にITEM表示有無設定状態記憶値をセット
			req_inf.req_detail.eeprom_rw = EEP_ITEM_SET;
			/////リクエスト情報(FRAM書込み要求)をON
			req_inf.request.eeprom_write = ON;
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ITEM_SEL_Hz設定値変更表示									
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7.18												
  機能 			: set_hz_mod_dspの設定値変更を行う。						
  呼出し		: void set_hz_mod_dsp(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_hz_mod_dsp(void)
{
	///タイトル表示(SET:I_SEL:HZ)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ISEL,SET_S_C_HZ);
	
	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 3, 0, &set18_tbl[0], SET_SET18_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 4, &set18_tbl[0], SET_SET18_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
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
  ﾓｼﾞｭｰﾙ名		: ITEM_SEL_Hz変更許可表示									
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7.19												
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_hz_permit_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_hz_permit_dsp(void)
{
	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);

	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL3);

	///タイトル表示(SET:I_SEL:HZ)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ISEL,SET_S_C_HZ);

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	//// 【Enter かつ 変更選択状態がYESの場合】
	if ( (SW_ENTER == sw_data) && (YES == set_chg_sts) )
	{
		//// 【ON/OFFが更新されている場合】
		if ( set_mod_work[SET_WORK_OFS_0] == ((lcd_set.lcd3.meter_view & SET_ISEL_HZ_STS)>>8))
		{
			/////【ON選択】
			if(set_mod_work[SET_WORK_OFS_0] == 0)
			{
				//////ISEL(計測値種別毎表示ON/OFF)に周波数表示有無をセット
				lcd_set.lcd3.meter_view |= SET_ISEL_HZ_STS;
			}
			/////【その他】
			else
			{
				//////ISEL(計測値種別毎表示ON/OFF)に周波数表示有無をリセット
				lcd_set.lcd3.meter_view &= ~SET_ISEL_HZ_STS;
			}
			/////リクエスト情報(FRAM読書き項目)にITEM表示有無設定状態記憶値をセット
			req_inf.req_detail.eeprom_rw = EEP_ITEM_SET;
			/////リクエスト情報(FRAM書込み要求)をON
			req_inf.request.eeprom_write = ON;
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ITEM_SEL_HI(A)設定値変更表示								
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7.20												
  機能 			: set_hz_mod_dspの設定値変更を行う。						
  呼出し		: void set_hz_mod_dsp(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_hia_mod_dsp(void)
{
	///タイトル表示(SET:I_SEL:HI(A))
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ISEL,SET_S_C_HI_A);
	
	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 3, 0, &set18_tbl[0], SET_SET18_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 4, &set18_tbl[0], SET_SET18_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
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
  ﾓｼﾞｭｰﾙ名		: ITEM_SEL_HI(A)変更許可表示								
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7.21												
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_hz_permit_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_hia_permit_dsp(void)
{
	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);

	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL3);

	///タイトル表示(SET:I_SEL:HI(A))
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ISEL,SET_S_C_HI_A);

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	/// 【Enter かつ 変更選択状態がYESの場合】
	if ( (SW_ENTER == sw_data) && (YES == set_chg_sts) )
	{
		//// 【ON/OFFが更新されている場合】
		if ( set_mod_work[SET_WORK_OFS_0] == ((lcd_set.lcd3.meter_view & SET_ISEL_HI_STS)>>9))
		{
			/////【ON選択】
			if(set_mod_work[SET_WORK_OFS_0] == 0)
			{
				//////ISEL(計測値種別毎表示ON/OFF)に高調波表示有無をセット
				lcd_set.lcd3.meter_view |= SET_ISEL_HI_STS;
			}
			/////【その他】
			else
			{
				//////ISEL(計測値種別毎表示ON/OFF)に高調波表示有無をリセット
				lcd_set.lcd3.meter_view &= ~SET_ISEL_HI_STS;
			}
			/////リクエスト情報(FRAM読書き項目)にITEM表示有無設定状態記憶値をセット
			req_inf.req_detail.eeprom_rw = EEP_ITEM_SET;
			/////リクエスト情報(FRAM書込み要求)をON
			req_inf.request.eeprom_write = ON;
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ITEM_SEL_HI(%)設定値変更表示								
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7.22												
  機能 			: set_hip_moni_dspの設定値変更を行う。						
  呼出し		: void set_hip_moni_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_hip_mod_dsp(void)
{
	///タイトル表示(SET:I_SEL:HI(%))
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ISEL,SET_S_C_HI_P);
	
	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 3, 0, &set18_tbl[0], SET_SET18_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 4, &set18_tbl[0], SET_SET18_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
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
  ﾓｼﾞｭｰﾙ名		: ITEM_SEL_HI(%)変更許可表示								
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7.23												
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_hip_moni_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_hip_permit_dsp(void)
{
	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);

	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL3);

	///タイトル表示(SET:I_SEL:HI(%))
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ISEL,SET_S_C_HI_P);

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	/// 【Enter かつ 変更選択状態がYESの場合】
	if ( (SW_ENTER == sw_data) && (YES == set_chg_sts) )
	{
		//// 【ON/OFFが更新されている場合】
		if ( set_mod_work[SET_WORK_OFS_0] == ((lcd_set.lcd3.meter_view & SET_ISEL_HP_STS)>>10))
		{
			/////【ON選択】
			if(set_mod_work[SET_WORK_OFS_0] == 0)
			{
				//////ISEL(計測値種別毎表示ON/OFF)に含有率表示有無をセット
				lcd_set.lcd3.meter_view |= SET_ISEL_HP_STS;
			}
			/////【その他】
			else
			{
				//////ISEL(計測値種別毎表示ON/OFF)に含有率表示有無をリセット
				lcd_set.lcd3.meter_view &= ~SET_ISEL_HP_STS;
			}
			/////リクエスト情報(FRAM読書き項目)にITEM表示有無設定状態記憶値をセット
			req_inf.req_detail.eeprom_rw = EEP_ITEM_SET;
			/////リクエスト情報(FRAM書込み要求)をON
			req_inf.request.eeprom_write = ON;
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ITEM_SEL_IO設定値変更表示									
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7.24												
  機能 			: set_io_mod_dspの設定値変更を行う。						
  呼出し		: void set_io_mod_dsp(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_io_mod_dsp(void)
{
	///タイトル表示(SET:I_SEL:IO)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ISEL,SET_S_C_IO);
	
	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 3, 0, &set18_tbl[0], SET_SET18_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 4, &set18_tbl[0], SET_SET18_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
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
  ﾓｼﾞｭｰﾙ名		: ITEM_SEL_IO変更許可表示									
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7.25												
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_io_permit_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_io_permit_dsp(void)
{
	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);

	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL3);

	///タイトル表示(SET:I_SEL:IO)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ISEL,SET_S_C_IO);

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	/// 【Enter かつ 変更選択状態がYESの場合】
	if ( (SW_ENTER == sw_data) && (YES == set_chg_sts) )
	{
		//// 【ON/OFFが更新されている場合】
		if ( set_mod_work[SET_WORK_OFS_0] == ((lcd_set.lcd3.meter_view & SET_ISEL_IG_STS)>>11))
		{
			/////【ON選択】
			if(set_mod_work[SET_WORK_OFS_0] == 0)
			{
				//////ISEL(計測値種別毎表示ON/OFF)に漏洩電流表示有無をセット
				lcd_set.lcd3.meter_view |= SET_ISEL_IG_STS;
			}
			/////【その他】
			else
			{
				//////ISEL(計測値種別毎表示ON/OFF)に漏洩電流表示有無をリセット
				lcd_set.lcd3.meter_view &= ~SET_ISEL_IG_STS;
			}
			/////リクエスト情報(FRAM読書き項目)にITEM表示有無設定状態記憶値をセット
			req_inf.req_detail.eeprom_rw = EEP_ITEM_SET;
			/////リクエスト情報(FRAM書込み要求)をON
			req_inf.request.eeprom_write = ON;
		}
	}
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ITEM_SEL_FREE設定値変更表示							
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7.26												
  機能 			: set_free_mod_dspの設定値変更を行う。						
  呼出し		: void set_free_mod_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
//@ [D026-1] 2016-07-15 変更(三並)start
//@void	set_trip_mod_dsp(void)
void	set_free_mod_dsp(void)
//@ [D026-1] 2016-07-15 変更(三並)end
{
	///タイトル表示(SET:I_SEL:FREE)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
//@ [D026-1] 2016-07-15 変更(三並)start
//@	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ISEL,SET_S_C_TRIP_A);
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ISEL,SET_S_C_FREE);
//@ [D026-1] 2016-07-15 変更(三並)end
	
	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 3, 0, &set18_tbl[0], SET_SET18_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 4, &set18_tbl[0], SET_SET18_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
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
  ﾓｼﾞｭｰﾙ名		: ITEM_SEL_TRIP/AL変更許可表示								
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7.27												
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_trip_permit_dsp(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
//@ [D026-1] 2016-07-15 変更(三並)start
//@void	set_trip_permit_dsp(void)
void	set_free_permit_dsp(void)
//@ [D026-1] 2016-07-15 変更(三並)end
{
	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);

	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL3);

	///タイトル表示(SET:I_SEL:FREE)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
//@ [D026-1] 2016-07-15 変更(三並)start
//@	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ISEL,SET_S_C_TRIP_A);
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ISEL,SET_S_C_FREE);
//@ [D026-1] 2016-07-15 変更(三並)end

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	/// 【Enter かつ 変更選択状態がYESの場合】
	if ( (SW_ENTER == sw_data) && (YES == set_chg_sts) )
	{
		//// 【ON/OFFが更新されている場合】
//@ [D026-1] 2016-07-15 変更(三並)start
//@		if ( set_mod_work[SET_WORK_OFS_0] == ((lcd_set.lcd3.meter_view & SET_ISEL_TPAL_STS)>>12))
		if ( set_mod_work[SET_WORK_OFS_0] == ((lcd_set.lcd3.meter_view & SET_ISEL_FREE_STS)>>12))
//@ [D026-1] 2016-07-15 変更(三並)end
		{
			/////【ON選択】
			if(set_mod_work[SET_WORK_OFS_0] == 0)
			{
				//////ISEL(計測値種別毎表示ON/OFF)にFREE表示有無をセット
//@ [D026-1] 2016-07-15 変更(三並)start
//@				lcd_set.lcd3.meter_view |= SET_ISEL_TPAL_STS;
				lcd_set.lcd3.meter_view |= SET_ISEL_FREE_STS;
//@ [D026-1] 2016-07-15 変更(三並)end
			}
			/////【その他】
			else
			{
				//////ISEL(計測値種別毎表示ON/OFF)にFREE表示有無をリセット
//@ [D026-1] 2016-07-15 変更(三並)start
//@				lcd_set.lcd3.meter_view &= ~SET_ISEL_TPAL_STS;
				lcd_set.lcd3.meter_view &= ~SET_ISEL_FREE_STS;
//@ [D026-1] 2016-07-15 変更(三並)end
			}
			/////リクエスト情報(FRAM読書き項目)にITEM表示有無設定状態記憶値をセット
			req_inf.req_detail.eeprom_rw = EEP_ITEM_SET;
			/////リクエスト情報(FRAM書込み要求)をON
			req_inf.request.eeprom_write = ON;
		}
	}
}
//@ [B023] 2015-02-18 追加(三並)start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ITEM_S設定値取得処理										
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7.27												
  機能 			: ITEM_S設定値を取得する。									
  呼出し		: uchar get_items_onoff(uchar item)							
  引数			: uchar ItemNo(A～TRIP/AL 0～12)							
  戻り値		: uchar	ON/OFF(1：ON 0：OFF)								
  備考			: 														
 ****************************************************************************/
uchar get_items_onoff(
uchar item					//リスト内位置
)
{
	uchar ret;				///ローカルデータ：戻り値
	
	///戻り値に0を格納
	ret = 0;
	///【ITEMリスト内の場合】
//@ [D027] 2016-07-05 変更(香川)start
//@ if(item < SET_DSP_ITEM_TRIP_A)
	if(item < SET_DSP_ITEM_SEQ)
//@ [D027] 2016-07-05 変更(香川)end
	{
		////選択したアイテムのON/OFF情報を格納
		ret = (uchar)((lcd_set.lcd3.meter_view & set_isel_chk_tbl[item])>>item);
//@ [D039] 2016-07-21 追加(三並)start
		////【リスト内位置が電力量(回生)の場合】
		if( item == (SET_DSP_ITEM_EPREG - 1) )
		{
			if ( chk_REGWh_disp_onoff() == DISP_NG )
			{
				ret = 0;
			}
		}
		////【リスト内位置が漏洩電流の場合】
		if( item == (SET_DSP_ITEM_IO - 1) )
		{
			///// 【遮断器種別がNFの場合】
			if( d_set_mon.etr.etr1.btype == NF )
			{
				ret = 0;
			}
		}
//@ [D039] 2016-07-21 追加(三並)end
//@ [D037] 2016-07-22 追加(三並)start
		////【リスト内位置が検相の場合】
		if( item == (SET_DSP_ITEM_SEQ - 1) )
		{
			/////【検相表示ありの場合】
			if( chk_seq_disp_onoff() == DISP_NG )
			{
				ret = 0;
			}
		}
//@ [D037] 2016-07-22 追加(三並)end
	}

	///return(ret);
	return(ret);
}
//@ [B023] 2015-02-18 追加(三並)end
//@ [D099] 2016-06-27 追加(香川)start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ITEMS用メニュー表示テーブル設定関数						
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7.29												
  機能 			: 画面表示条件に従い、ITEMS画面の共通テーブルに設定する。	
  呼出し		: void set_itemtbl_ITEMS(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void set_itemtbl_ITEMS(void)
{
	uchar		i = 0;				///ローカルデータ：ループカウンタ(初期値:0)

	/// メニュー表示用文字列を初期化
	memset(&menu18_tbl[0], 0x00, sizeof(menu18_tbl));
	/// アイテムカウントを初期化
	set_itemsmenu_itemcnt = 0;

	/// Loop 1 start
	for(i = 1; i < SET_DSP_ITEM_MAX; i++)
	{
//@ [D037] 2016-07-22 追加(三並)start
		////【検相の場合】
		if( i == SET_DSP_ITEM_SEQ )
		{
			/////【検相表示ありの場合】
			if( chk_seq_disp_onoff() != DISP_NG )
			{
				////// メニュー表示用文字列格納にITEM表示文字列を格納
				menu18_tbl[set_itemsmenu_itemcnt] = (uchar *)menu18_base_tbl[i-1];
				////// テーブルカウンタをインクリメント
				set_itemsmenu_itemcnt++;
			}
		}else
//@ [D037] 2016-07-22 追加(三並)end
//@ [D039] 2016-07-21 追加(三並)start
		////【電力量(回生)の場合】
		if( i == SET_DSP_ITEM_EPREG )
		{
			/////【電力量(回生)表示なしではない場合】
			if ( chk_REGWh_disp_onoff() != DISP_NG)
			{
				////// メニュー表示用文字列格納にITEM表示文字列を格納
				menu18_tbl[set_itemsmenu_itemcnt] = (uchar *)menu18_base_tbl[i-1];
				////// テーブルカウンタをインクリメント
				set_itemsmenu_itemcnt++;
			}
		}else
//@ [D039] 2016-07-21 追加(三並)end
		//// 【漏洩電流以外 または 遮断器種別がNF以外の場合】
		if ((i != SET_DSP_ITEM_IO) || (d_set_mon.etr.etr1.btype != NF))
		{
			///// メニュー表示用文字列格納にITEM表示文字列を格納
			menu18_tbl[set_itemsmenu_itemcnt] = (uchar *)menu18_base_tbl[i-1];
			///// テーブルカウンタをインクリメント
			set_itemsmenu_itemcnt++;
		}
	}
	/// Loop 1 end
}
//@ [D099] 2016-06-27 追加(香川)end
//@ [D027] 2016-07-05 追加(香川)start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ITEM_SEL_SEQ_CHK設定値変更表示							
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7.30												
  機能 			: set_seq_mod_dspの設定値変更を行う。						
  呼出し		: void set_seq_mod_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_seq_mod_dsp(void)
{
	///タイトル表示(SET:I_SEL:SEQ_CHK)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ISEL,SET_S_C_SEQ);
	
	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 3, 0, &set18_tbl[0], SET_SET18_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 4, &set18_tbl[0], SET_SET18_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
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
  ﾓｼﾞｭｰﾙ名		: ITEM_SEL_SEQ_CHK変更許可表示								
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7.31												
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_seq_permit_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_seq_permit_dsp(void)
{
	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);

	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL3);

	///タイトル表示(SET:I_SEL:SEQ_CHK)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_ISEL,SET_S_C_SEQ);

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	/// 【Enter かつ 変更選択状態がYESの場合】
	if ( (SW_ENTER == sw_data) && (YES == set_chg_sts) )
	{
		//// 【ON/OFFが更新されている場合】
		if ( set_mod_work[SET_WORK_OFS_0] == ((lcd_set.lcd3.meter_view & SET_ISEL_SEQ_STS)>>13))
		{
			/////【ON選択】
			if(set_mod_work[SET_WORK_OFS_0] == 0)
			{
				//////ISEL(計測値種別毎表示ON/OFF)に検相画面表示有無をセット
				lcd_set.lcd3.meter_view |= SET_ISEL_SEQ_STS;
			}
			/////【その他】
			else
			{
				//////ISEL(計測値種別毎表示ON/OFF)に検相画面表示有無をリセット
				lcd_set.lcd3.meter_view &= ~SET_ISEL_SEQ_STS;
			}
			/////リクエスト情報(FRAM読書き項目)にITEM表示有無設定状態記憶値をセット
			req_inf.req_detail.eeprom_rw = EEP_ITEM_SET;
			/////リクエスト情報(FRAM書込み要求)をON
			req_inf.request.eeprom_write = ON;
		}
	}
}
//@ [D027] 2016-07-05 追加(香川)end
