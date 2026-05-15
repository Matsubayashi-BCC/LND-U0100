/****************************************************************/
/*																*/
/*	機種名		：電子式遮断器用MDU「計測表示ユニット」部		*/
/*				：												*/
/*	ファイル名	：meter_dsp_main.c								*/
/*	処理名		：計測表示プログラム(メイン処理)				*/
/*																*/
/*	作成日		：2015-02-09 三並								*/
/*	改定[-]		：2015-02-09 三並		 						*/
/*	改定[A]		：2015-01-22 三並								*/
/*	改定[B]		：2015-02-20 三並								*/
/*	改定[D]		：2016-06-14 正岡、香川							*/
/*																*/
/****************************************************************/
/********************************************************************/
/*	＜改定履歴＞													*/
/*	[-]：シス仕(LND-B1016、LND-B1016-A)対応							*/
/*																	*/
/*	<組合わせ試験不具合による改定>									*/
/*	[A]：シス仕(LND-B1016-A)、外仕(LND-E1017-A)対応					*/
/*	[A111] 計測画面 PHASE変更不具合修正								*/
/*		   [障害通知書番号：NS00223]								*/
/*	[A112] 電流表示CURRENT選択不具合修正							*/
/*		   [障害通知書番号：NS00224]								*/
/*	[A114] 停電時計測表示画面記憶不具合修正							*/
/*		   [障害通知書番号：NS00226]								*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[B]：シス仕(LND-B1016-B)対応									*/
/*	[B021] ：表示サイクリック(スクロール)対応						*/
/*	[B040] ：FRAM二重化対応											*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[D]：シス仕(LND-B1016-D)対応									*/
/*		 改定番号-1についても、同じ改定番号に含む					*/
/*	[D001] ：計測画面でITEM、PHASE、VALUEを押下した際の				*/
/*			 画面遷移を変更											*/
/*	[D001-1]：リスト表示からの再度リスト項目キー押下で戻る機能追加	*/
/*	[D002] ：メインメニュー画面でMENUを押下で計測画面に				*/
/*			 戻るように変更する										*/
/*	[D003] ：メインメニュー画面等の設定画面にて						*/
/*			 MENU長押し(2秒)すると計測画面に移行する処理の追加		*/
/*	[D004] ：メインメニューの「METER」を表示しないように変更		*/
/*	[D009] ：ITEMごとのPHASE及びVALUEの値をRAM内に一時記憶し、		*/
/*			 ITEMを変更するとき、									*/
/*			 RAM内に記憶されているPHASE及びVALUEの値を読出し、		*/
/*			 その画面に遷移する処理の追加※[D005]含めて対応			*/
/*	[D010] ：垂直表示(H_VIEW1、H_VIEW2)の上下ボタンの動作を変更		*/
/*	[D025] ：FREEをFREE1/4,FREE2/4,FREE3/4,FREE4/4に				*/
/*			 TRIP/ALをTRIP,ALARMに表示するよう変更					*/
/*	[D034] ：メインメニューのRESETをAL_RSTに変更					*/
/*	[D037] ：検相表示で以下の何れかの条件が一致する場合、			*/
/*			 POSI/NEGAを「---」に変更								*/
/*				・相線式が1P2W、1P3W								*/
/*				・1-2相電圧または2-3相電圧が0V(測定下限以下)		*/
/*	[D038] ：最大相電流デマンド現在値項目追加						*/
/*																	*/
/********************************************************************/
#define		__METERDSP_MAIN__

/********************************************************************/
/*                  インクルードファイル部                        	*/
/********************************************************************/
#include	"meter_dsp.h"

/********************************************************************/
/*      			外部関数宣言部                                  */
/********************************************************************/
//@ [B040] 2015-02-13 追加(三並)start
extern	char	i2c_com(void);					//	I2C通信								<E.2>
//@ [B040] 2015-02-13 追加(三並)end

/********************************************************************/
/*                  内部関数宣言部  （プロトタイプ宣言）            */
/********************************************************************/
		void	meter_dsp(void);										// 計測値表示メイン							<1.1>
static	void	dsp_proc_main_menu(void);								// メインメニュー表示処理					<1.1.3>
static	void	set_lcd_main_menu(void);								// LCD画面表示（メインメニュー）			<1.1.3.1>
static	void	dsp_proc_meter(void);									// 計測値表示処理							<1.1.4>
static	void	cntrl_sw_item_sel(void);								// スイッチ操作（ITEMセレクト）				<1.1.4.33>
static	void	cntrl_sw_phase_sel(void);								// スイッチ操作（PHASEセレクト）			<1.1.4.34>
static	void	cntrl_sw_value_sel(void);								// スイッチ操作（VALUEセレクト）			<1.1.4.35>
//@ [D025] 2016-06-09 削除(香川)start
//@static	void	cntrl_sw_free_disp(void);								// スイッチ操作（FREE画面）					<1.1.4.36>
//@ [D025] 2016-06-09 削除(香川)end
static	void	cntrl_sw_measure(void);									// スイッチ操作（計測画面共通）				<1.1.4.37>
//@ [B021] 2015-02-18 追加(三並)start
static	void	cntrl_sw_com(void);										// メニューフォーカス制御共通処理			<1.1.4.38>
//@ [B021] 2015-02-18 追加(三並)end
//@ [D001] 2016-06-08 追加(香川)start
static	void	update_meter_info(void);								// 計測画面情報処理（計測画面共通）			<1.1.4.39>
//@ [D001] 2016-06-08 追加(香川)end

/********************************************************************/
/*					テーブル宣言部									*/
/********************************************************************/

// ------------------------------------------------------------------
// LCD表示用文字テーブル
// ------------------------------------------------------------------
//
// メインメニュー表示項目
//
static const uchar *strtbl_menu_item[STRTBL_MENU_ITEM_MAX] = {
	//	項目表示
	" METER    ",						// 計測表示
	" PROTECT  ",						// 保護特性
	" SETTING  ",						// 設定
//@ [D034] 2016-07-15 変更(香川)start
//@	" RESET    ",						// リセット
	" AL_RST   ",						// リセット
//@ [D034] 2016-07-15 変更(香川)end
	" ERASE    ",						// イレース
	" INFO     "						// インフォメーション
};
// ------------------------------------------------------------------
// 計測値表示処理
// 計測値種別毎のLCD表示処理関数テーブル
// ------------------------------------------------------------------

static const set_lcd_func set_lcd_func_tbl[DISP_SET_NUM] =
{
	&set_lcd_I,								// LCD画面表示（電流）							<1.1.4.15>
	&set_lcd_V,								// LCD画面表示（電圧）							<1.1.4.17>
	&set_lcd_P,								// LCD画面表示（電力）							<1.1.4.18>
	&set_lcd_Q,								// LCD画面表示（無効電力）						<1.1.4.19>
	&set_lcd_I_EP,							// LCD画面表示（電力量／複合）					<1.1.4.14>
	&set_lcd_REG_Wh,		    			// LCD画面表示（電力量(回生)）					<1.1.4.26>
	&set_lcd_EQ,		    				// LCD画面表示（無効電力量）					<1.1.4.26>
	&set_lcd_PF,							// LCD画面表示（力率）							<1.1.4.20>
	&set_lcd_HZ,							// LCD画面表示（周波数）						<1.1.4.21>
	&set_lcd_HI_1,							// LCD画面表示（高調波電流：実効値）			<1.1.4.22>
	&set_lcd_HI_MAX,						// LCD画面表示（高調波電流：最大値）			<1.1.4.24>
	&set_lcd_HI_DEMD,						// LCD画面表示（高調波電流：デマンド値）		<1.1.4.25>
	&set_lcd_HI_2,							// LCD画面表示（高調波電流：含有率）			<1.1.4.23>
	&set_lcd_IG,							// LCD画面表示（漏洩電流）						<1.1.4.16>
	&set_lcd_free_disp,						// LCD画面表示（FREE画面）						<1.1.4.32>
//@ [D025] 2016-06-08 追加(香川)start
	&set_lcd_free_disp,						// LCD画面表示（FREE画面）						<1.1.4.32>
	&set_lcd_free_disp,						// LCD画面表示（FREE画面）						<1.1.4.32>
	&set_lcd_free_disp,						// LCD画面表示（FREE画面）						<1.1.4.32>
//@ [D025] 2016-06-08 追加(香川)end
	&set_lcd_trip_inf,						// LCD画面表示（事故情報発生）					<A.1>
	&set_lcd_alarm,							// LCD画面表示（警報情報発生）					<A.2.1>
	&set_lcd_seq_disp,						// LCD画面表示（検相表示）						<1.1.4.31>
	&set_lcd_item_sel,						// LCD画面表示（ITEMセレクト）					<1.1.4.28>
	&set_lcd_phase_sel,						// LCD画面表示（PHASEセレクト）					<1.1.4.29>
	&set_lcd_value_sel						// LCD画面表示（VALUEセレクト）					<1.1.4.30>
};

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 計測値表示メイン											
  ﾓｼﾞｭｰﾙ番号	: 1.1														
  機能 			: 計測値表示のメイン処理を行う。							
  呼出し		: void meter_dsp(void)										
  引数			: なし														
  戻り値		: なし														
  備考			: [D037]ITEM非表示条件に内部通信のVerを追加したため、
  						起動直後の初期化処理では内部通信の初期交信が完了して
  						いないため、正常に内部通信のVerが判定できない。
  						計測画面初期化が必要な場合は、計測画面初期化フラグを
  						クリアし、本処理実行時に初期化を行う。
 ****************************************************************************/
void meter_dsp(void)
{

//@ [D037] 2016-08-18 追加(三並)start
	//※起動時など内部通信の初期通信が完了しないと内部通信のVerが判定できず、
	//※計測表示項目非表示が正常に行えない為、ここで計測画面初期化処理を実行する。
	//※動作として、電源ON時、内部通信初期交信完了時、FRAM読込みエラー時に初期化→計測画面となる。
	/// 【計測画面初期化フラグが未初期化の場合】
	if( meter_disp_init_flg == 0 )
	{
		init_meterdsp(ON);			//// 計測画面初期化関数				<A.45>
		meter_disp_init_flg = 1;	//// 計測画面初期化フラグを初期化済
	}
//@ [D037] 2016-08-18 追加(三並)end
//@ [D010] 2016-06-15 変更(正岡) start
//@	/// 【LCD表示方向が縦方向２の場合】
//@	if (lcd_set.lcd1.directin == SET_LCD_LENG2)
	/// 【LCD表示方向が縦方向１の場合】
	if (lcd_set.lcd1.directin == SET_LCD_LENG)
//@ [D010] 2016-06-15 変更(正岡) end
	{
		////【スイッチ操作が上ボタン押下の場合】
		if( sw_data == SW_UP)
		{
			///// 下ボタン押下に変更する。
			sw_data = SW_DOWN;
		}
		////【スイッチ操作が下ボタン押下の場合】
		else if( sw_data == SW_DOWN)
		{
			///// 上ボタン押下に変更する。
			sw_data = SW_UP;
		}
		//// 【その他】
		else
		{
			//// 無処理
		}
		 
	}
	/// 【その他】
	else
	{
		//// 無処理
	}

	/// メインメニュー表示処理 <1.1.3>　実行
	dsp_proc_main_menu();
	
	/// 【表示状態(計測値表示(メインメニュー画面操作有無)) が操作なしの場合のみ
	/// 各表示に遷移する】
	if (dispsts.meter.main_work == OFF)
	{
		//// 【メインメニュー番号チェック(METER)】
		if (dispsts.meter.lcd.main_menu == MENU1_METER)
		{
			///// 計測値表示処理 <1.1.4>　実行
			dsp_proc_meter();
		}
		//// 【メインメニュー番号チェック(TRIP/ALL)】
		else if (dispsts.meter.lcd.main_menu == MENU1_TR_AL)
		{
			///// 事故／警報情報表示処理 <1.1.5>　実行
			dsp_proc_trip_al();
		}
		//// 【その他】
		else
		{
			///// 無処理
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: メインメニュー表示処理									
  ﾓｼﾞｭｰﾙ番号	: 1.1.3														
  機能 			: 計測表示(Meter)、保護特性(Protection)、事故／警報情報		
 				  (Trip/Alarm)、リセット(Reset)、設定(Setting)、設定(View)	
 				  の項目選択表示を行う。									
  呼出し		: void dsp_proc_main_menu(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void dsp_proc_main_menu(void)
{
	//// 【デモ画面非表示でない場合】
	if (demo_inf.dsp_data.dsp != DEMODSP_NONE)			
	{
		///// デモモード情報(操作データ(スイッチ検出フラグ))を一応クリア
		demo_inf.ctl_data.sw_flg = OFF;
		///// return
		return;
	}
	
	/// 【表示状態(計測値表示(LCD表示状態(計測値表示有無))) が表示無し、かつ、
	/// 表示状態(計測値表示以外[0]) が表示なしの場合 メニュー表示】
	if ((dispsts.meter.lcd.disp_on_off == OFF) && (dispsts.lcdset[0] == OFF))
	{
		//// LCD表示メニュー(1.1.3.1) を実行
		set_lcd_main_menu();

//@ [D003] 2016-06-16 追加(香川)start
		//// 【メニュースイッチを2秒長押しされた場合】
		if (LIB_chk_switch_push(SW_MENU, SW_TIMER_2S) == SW_PUSH_LONG)	//// スイッチ押下チェック処理	<LIB.SW.4>
		{
			///// メニュースイッチを長押し(2秒)も単押しも同じ動作となるため、
			///// 単押し時の処理を行う。
			sw_data = SW_MENU;				///// スイッチ押下あり（Menu）
		}
//@ [D003] 2016-06-16 追加(香川)end

		//// 【スイッチ操作
		//// スイッチ押下あり（Up）】
		if (sw_data == SW_UP)
		{
//@ [D004] 2016-06-09 変更(香川)start
//@			///// 【選択項目が 計測値表示 でない】
//@			if (dispsts.meter.lcd.main_menu != MENU1_METER)
			///// 【選択項目が 設定以降の場合】
			if (dispsts.meter.lcd.main_menu > MENU1_PROECT)
//@ [D004] 2016-06-09 変更(香川)end
			{
				////// 選択項目（反転文字）を上に移動（Top項目時は、End項目に移動）
				dispsts.meter.lcd.main_menu--;
			}
//@ [B021] 2015-02-18 追加(三並)start
			///// 【保護特性の場合】
			else
			{
				////// 選択項目（反転文字）をインフォメーションに設定する。
				dispsts.meter.lcd.main_menu = MENU1_INFO;
			}
//@ [B021] 2015-02-18 追加(三並)end
		}
		//// 【スイッチ押下あり (Down)】
		else if (sw_data == SW_DOWN)
		{
			///// 【選択項目が インフォメーション でない】
			if (dispsts.meter.lcd.main_menu != MENU1_INFO)
			{
				////// 選択項目（反転文字）を下に移動（End項目時は、Top項目に移動）
				dispsts.meter.lcd.main_menu++;
			}
//@ [B021] 2015-02-18 追加(三並)start
			///// 【インフォメーションの場合】
			else
			{
//@ [D004] 2016-06-09 変更(香川)start
//@				////// 選択項目（反転文字）を計測表示に設定する。
//@				dispsts.meter.lcd.main_menu = MENU1_METER;
				////// 選択項目（反転文字）を保護特性に設定する。
				dispsts.meter.lcd.main_menu = MENU1_PROECT;
//@ [D004] 2016-06-09 変更(香川)end
			}
//@ [B021] 2015-02-18 追加(三並)end
		}	
		//// 【スイッチ押下あり（Enter）】
		else if (sw_data == SW_ENTER)
		{
			///// 表示状態(計測値表示(メインメニュー画面操作有無)) を操作あり
			dispsts.meter.main_work = ON;
			
//@ [D004] 2016-06-09 変更(香川)start
//@			///// 【”METER”選択の場合】
//@			if (dispsts.meter.lcd.main_menu == MENU1_METER)
//@			{
//@				////// 表示状態(計測値表示(LCD表示状態(計測値表示有無))) を表示中
//@				dispsts.meter.lcd.disp_on_off = ON;
//@				
//@				////// 【用途別種別がMDUブレーカ以外の場合、計測表示はI1のみ】
//@				if (d_set_mon.etr.etr1.utype != MDU_BRKR) {
//@					/////// 計測値種別番号(電流)
//@					dispsts.meter.lcd.meter_num = DISP_I;	
//@					/////// 画面番号(0)
//@					dispsts.meter.lcd.disp_num = 0;			
//@				}
//@				////// 計測画面表示切替関数(A.38)を実行する
//@				chk_item_disp();
//@//@ [B040] 2015-02-13 追加(三並)start
//@				dispsts.meter.lcd.btype = (uchar)d_set_mon.etr.etr1.btype;	//////  遮断器種別
//@				dispsts.meter.lcd.pole  = (uchar)d_set_mon.etr.etr1.pole;	//////  極数
//@				dispsts.meter.lcd.utype = (uchar)d_set_mon.etr.etr1.utype;	//////  用途別種別
//@				////// リクエスト情報(EEPROM書込み要求)をON
//@				req_inf.request.eeprom_write = ON;
//@				////// リクエスト情報(EEPROM読書き項目)を表示状態記憶に設定
//@				req_inf.req_detail.eeprom_rw = EEP_DISPSTS;
//@//@ [B040] 2015-02-13 追加(三並)end
//@
//@			}
//@			///// 【”METER”以外を選択の場合】
//@			else
//@			{
//@				////// 表示状態(計測値表示以外[0])にTOP項目(1)を設定
//@				dispsts.lcdset[0] = 1;
//@			}
			///// 表示状態(計測値表示以外[0])にTOP項目(1)を設定
			dispsts.lcdset[0] = 1;
//@ [D004] 2016-06-09 変更(香川)end
		}
//@ [D002] 2016-06-09 追加(香川)start
		//// 【スイッチ押下あり（Menu）】
		else if (sw_data == SW_MENU)
		{
			///// 計測画面に遷移する
			///// 表示状態(計測値表示(メインメニュー画面操作有無)) を操作あり
			dispsts.meter.main_work = ON;
			///// 計測画面初期化関数	<A.45>
			init_meterdsp(OFF);
		}
//@ [D002] 2016-06-09 追加(香川)end
		//// 【その他】
		else
		{
			///// 【選択項目が インフォメーション】
			if (dispsts.meter.lcd.main_menu == MENU1_INFO)
			{
				////// 【Itemスイッチ押下時間計測(5秒以上)】
				if( (sw_last_status == SWPOS_HW_ITEM) && (sw_time >= 5) )	
				{
					/////// デモモードへ移動
					demo_inf.dsp_data.dsp = DEMODSP_MENU;
					/////// デモモードメニュー項目をデモモード終了にする
					demo_inf.dsp_data.select = DEMO_SELECT_DEMOEND;
				}
			}
		}
	}
	/// デモモード情報(操作データ(スイッチ検出フラグ))をクリア
	demo_inf.ctl_data.sw_flg = OFF;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LCD画面表示（メインメニュー）								
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.1													
  機能 			: メインメニュー画面のLCD表示を行う。						
  呼出し		: void sset_lcd_main_menu(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void set_lcd_main_menu(void)
{
//@ [D004] 2016-06-09 追加(香川)start
	/// 【選択項目が計測値表示の場合】
	if (dispsts.meter.lcd.main_menu == MENU1_METER)
	{
		//// 選択項目を保護特性に設定する。
		dispsts.meter.lcd.main_menu = MENU1_PROECT;
	}
//@ [D004] 2016-06-09 追加(香川)end

	/// 【LCD表示方向：横方向】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
//@ [D004] 2016-06-09 変更(香川)start
//@		lcd_disp_pdmenu( 0, 0, &strtbl_menu_item[0], STRTBL_MENU_ITEM_MAX, dispsts.meter.lcd.main_menu, NULL, lcd_set.lcd1.directin, 0);
		lcd_disp_pdmenu( 0, 0, &strtbl_menu_item[1], STRTBL_MENU_ITEM_MAX - 1, (uchar)(dispsts.meter.lcd.main_menu - 1), NULL, lcd_set.lcd1.directin, 0);
//@ [D004] 2016-06-09 変更(香川)end
	}
	/// 【LCD表示方向：縦方向】
	else
	{
		////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
//@ [D004] 2016-06-09 変更(香川)start
//@		lcd_disp_pdmenu( 7, 1, &strtbl_menu_item[0], STRTBL_MENU_ITEM_MAX, dispsts.meter.lcd.main_menu, NULL, lcd_set.lcd1.directin, 0);
		lcd_disp_pdmenu( 7, 1, &strtbl_menu_item[1], STRTBL_MENU_ITEM_MAX - 1, (uchar)(dispsts.meter.lcd.main_menu - 1), NULL, lcd_set.lcd1.directin, 0);
//@ [D004] 2016-06-09 変更(香川)end
	}
	/// リターン表示(LIB.LCD.6)を実行
	lcd_disp_return();
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 計測値表示処理											
  ﾓｼﾞｭｰﾙ番号	: 1.1.4														
  機能 			: 電力量/複合（電流）、各相電流、漏洩電流、各相電圧、電力、	
 				  無効電力、力率、周波数、高調波電流（実効値）、高調波電流	
 				  （含有率）、高調波電流（最大値）、高調波電流（デマンド	
 				  値）、無効電力の各計測値の表示を行う。					
  呼出し		: void dsp_proc_meter(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void dsp_proc_meter(void)
{
	/// 【表示状態(計測値表示(LCD表示状態(計測値表示有無))) が表示ありの場合のみ
	/// 計測値表示】
	if (dispsts.meter.lcd.disp_on_off == ON)
	{

		//// 【計測値種別が関数テーブル内の場合のみ関数テーブルをコールする】
		if(dispsts.meter.lcd.meter_num < DISP_SET_NUM)
		{
			///// 計測値種別に該当するLCD表示処理を行う <1.1.4.14> ～ <1.1.4.26>
			set_lcd_func_tbl[dispsts.meter.lcd.meter_num]();
		}
		//// 【計測値種別に該当するスイッチ操作を行う】
		switch(dispsts.meter.lcd.meter_num)
		{
			///// free画面は他の計測画面と同じ動きとなるため、
			///// スイッチ操作（計測画面共通）に処理を変更
//@ [D025] 2016-06-09 削除(香川)start
//@			/////  free画面
//@			case DISP_FREE:
//@				////// スイッチ操作（FREE画面）
//@				cntrl_sw_free_disp();
//@				break;
//@ [D025] 2016-06-09 削除(香川)end
			/////  ITEMセレクト
			case DISP_ITEMSEL:
				////// スイッチ操作（ITEMセレクト）
				cntrl_sw_item_sel();
				break;
			/////  PHASEセレクト
			case DISP_PHASESEL:
				////// スイッチ操作（PHASEセレクト）
				cntrl_sw_phase_sel();
				break;
			/////  VALUEセレクト
			case DISP_VALUESEL:
				////// スイッチ操作（VALUEセレクト）
				cntrl_sw_value_sel();
				break;
			///// その他
			default:
				////// スイッチ操作（計測画面共通）
				cntrl_sw_measure();
				break;
		}
//@ [D001] 2016-06-08 追加(香川)start
		////// 計測画面用ガイド選択状態を更新する
		set_measure_guide_status();
//@ [D001] 2016-06-08 追加(香川)end

//@ [B040] 2015-02-13 追加(三並)start
		////【EEPROM書込み要求がある場合】
		if( req_inf.request.eeprom_write == ON)
		{
			///// I2C通信プログラム(B.1)を実行する
			i2c_com();
//@ [D009] 2016-07-06 追加(三並)start
			//// 現在の計測項目表示内容をRAMに保持する[D009]
			set_meter_disp_num();
//@ [D009] 2016-07-06 追加(三並)end

		}
//@ [B040] 2015-02-13 追加(三並)end
	}
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: スイッチ操作（ITEMセレクト）								
  ﾓｼﾞｭｰﾙ番号	: 1.1.4.33													
  機能 			: ITEMセレクト表示におけるスイッチ操作を行う。				
  呼出し		: void cntrl_sw_item_sel(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void cntrl_sw_item_sel(void)
{
	uchar num = 0;					///ローカルデータ：ナンバー(初期値：0)
	uchar itemNo = 0;				///ローカルデータ：アイテムナンバー(初期値：0)
	
	///【計測値種別番号(バックアップ)が 高調波電流（含有率）以上】
	if(backup_meter_num >= DISP_HI_2)
	{
		////アイテムナンバーに計測値種別番号(バックアップ)-2を格納
		itemNo = backup_meter_num-2;
	}
	///【計測値種別番号(バックアップ)が 高調波電流（最大値）（デマンド値）の場合】
	else if((backup_meter_num == DISP_HI_MAX) || (backup_meter_num == DISP_HI_DEMD))
	{
		////アイテムナンバーに高調波電流を格納
		itemNo = ITEM_HI_A;
	}
	///【その他】
	else
	{
		////アイテムナンバーに計測値種別番号(バックアップ)を格納
		itemNo = backup_meter_num;
	}

	///【スイッチ押下をチェック】
	switch(sw_data)
	{
		//// 相ボタン
		case SW_PHASE:	
			/////【PHASE変更用リスト設定関数の戻り値をチェック】
			if(set_phasetbl(itemNo))
			{
				////// PHASEセレクト画面へ
				dispsts.meter.lcd.meter_num = DISP_PHASESEL;
				////// サブNoはなしとする。
				dispsts.meter.lcd.disp_num = 0;
			}
			break;
		//// 値ボタン	
		case SW_VALUE:	
			/////【VALUE変更用リスト設定関数の戻り値をチェック】
			if(set_valuetbl(itemNo))
			{
				////// VALUEセレクト画面へ
				dispsts.meter.lcd.meter_num = DISP_VALUESEL;
				////// サブNoはなしとする。
				dispsts.meter.lcd.disp_num = 0;
			}
			break;
		//// 確定ボタン	
		case SW_ENTER:	
			/////【メニュー表示用アイテムNo.格納 が 高調波電流（実効値）（最大値）（デマンド値） 以下】
			if(com_menu_tbl[com_menu_fpos] <= ITEM_HI_A)
			{
				//////【ナンバーにメニュー表示用アイテムNo.格納を格納】
				num = com_menu_tbl[com_menu_fpos];
			}
			/////【その他】
			else
			{	
				//////【ナンバーに(メニュー表示用アイテムNo.格納+2)を格納】
				num = com_menu_tbl[com_menu_fpos]+2;
//@ [D025] 2016-06-08 削除(香川)start
//@				//////【メニュー表示用アイテムNo.格納 が 検相画面】
//@				if(com_menu_tbl[com_menu_fpos] == ITEM_SEQ)
//@				{
//@					///////TRIP/ALARMが２画面分あるので、１画面プラス(ナンバーをインクリメント)
//@					num++;
//@				}
//@ [D025] 2016-06-08 削除(香川)end
			}
			/////ITEM変更確定処理
			/////【ナンバーが 高調波電流（実効値）（最大値）（デマンド値）】
			if(num == ITEM_HI_A)
			{
				//////高調波の時、高調波は現在値、最大値、デマンドと状態分けているため、
				//////３パターンで変更有無をチェックする。
				//////【計測値種別番号(バックアップ)が高調波電流（実効値）以上 かつ 高調波電流（デマンド値)以下】
				if( (DISP_HI_1 <= backup_meter_num) && (DISP_HI_DEMD >= backup_meter_num))
				{
					/////// 計測値種別番号（表示画面番号）に計測値種別番号(バックアップ)を格納
					dispsts.meter.lcd.meter_num = backup_meter_num;	
					/////// 画面番号に画面番号(バックアップ)を格納
					dispsts.meter.lcd.disp_num = backup_disp_num;	
				}
				//////【その他】
				else
				{
//@ [D009] 2016-07-08 変更(三並)start
//@					/////// 計測値種別番号（表示画面番号）にナンバーを格納
//@					dispsts.meter.lcd.meter_num = num;
//@					/////// 画面番号を0クリア
//@					dispsts.meter.lcd.disp_num = 0;
					///////【高調波電流種別が高調波電流(実効値)の場合】
					if (meter_hi_a_type == HI_A_TYPE_CUR)
					{
						//////// 計測値種別番号（表示画面番号）に高調波電流(実効値)を格納する
						dispsts.meter.lcd.meter_num = DISP_HI_1;
					}
					///////【高調波電流種別が高調波電流(最大値)の場合】
					else if (meter_hi_a_type == HI_A_TYPE_MAX)
					{
						//////// 計測値種別番号（表示画面番号）に高調波電流(最大値)を格納する
						dispsts.meter.lcd.meter_num = DISP_HI_MAX;
					}
					///////【高調波電流種別が高調波電流(デマンド値)の場合】
					else if (meter_hi_a_type == HI_A_TYPE_DMD)
					{
						//////// 計測値種別番号（表示画面番号）に高調波電流(デマンド値)を格納する
						dispsts.meter.lcd.meter_num = DISP_HI_DEMD;
					}
					///////【高調波電流種別が上記以外の場合】
					else
					{
						//※このケースは無いが例外処理として高調波はデフォルトを入れる。
						//////// 計測値種別番号（表示画面番号）に高調波電流(実効値)を格納する
						dispsts.meter.lcd.meter_num = DISP_HI_1;
					}
					/////// 画面番号に計測条件を格納する
					dispsts.meter.lcd.disp_num = meter_disp_buff[dispsts.meter.lcd.meter_num];
//@ [D009] 2016-07-08 変更(三並)end
				}
			}
			/////【ナンバーが計測値種別番号(バックアップ)以外】
			else if(num != backup_meter_num)
			{
				////// 計測値種別番号（表示画面番号）にナンバーを格納
				dispsts.meter.lcd.meter_num = num;
//@ [D009] 2016-07-08 変更(三並)start
//@				////// 画面番号を0クリア
//@				dispsts.meter.lcd.disp_num = 0;
				////// 画面番号に計測条件を格納する
				dispsts.meter.lcd.disp_num = meter_disp_buff[num];
//@ [D009] 2016-07-08 変更(三並)end
//@ [A114] 2015-01-22 削除(三並) start
//@				//////【ナンバーが free画面+2】
//@				if( num == (ITEM_FREE+2) )
//@				{
//@					///////FREE画面でのページ位置を0クリア
//@					free_page_num = 0;
//@				}
//@ [A114] 2015-01-22 削除(三並) end
			}
			/////【その他】
			else
			{
				////// 計測値種別番号（表示画面番号）に計測値種別番号(バックアップ)を格納
				dispsts.meter.lcd.meter_num = backup_meter_num;	
				////// 画面番号に画面番号(バックアップ)を格納
				dispsts.meter.lcd.disp_num = backup_disp_num;
			}
//@ [B040] 2015-02-13 追加(三並)start
			///// リクエスト情報(EEPROM書込み要求)をON
			req_inf.request.eeprom_write = ON;
			///// リクエスト情報(EEPROM読書き項目)を表示状態記憶に設定
			req_inf.req_detail.eeprom_rw = EEP_DISPSTS;
//@ [B040] 2015-02-13 追加(三並)end
			break;
//@ [B021] 2015-02-18 変更(三並)start
//@		//// メニューボタン
//@		case SW_MENU:	
//@			///// 計測値種別番号（表示画面番号）に計測値種別番号(バックアップ)を格納
//@			dispsts.meter.lcd.meter_num = backup_meter_num;
//@			///// 画面番号に画面番号(バックアップ)を格納
//@			dispsts.meter.lcd.disp_num = backup_disp_num;
//@			break;
//@		//// 上ボタン	
//@		case SW_UP:		
//@			/////【メニュー表示用フォーカス位置が0以上】
//@			if( com_menu_fpos > 0)
//@			{
//@				//////メニュー表示用フォーカス位置を1つ下げる
//@				com_menu_fpos--;
//@			}
//@			break;
//@		//// 下ボタン
//@		case SW_DOWN:	
//@			/////【メニュー表示用フォーカス位置が(メニュー表示用アイテム数-1)未満】
//@			if( com_menu_fpos < (com_menu_tblcnt-1) )
//@			{
//@				//////メニュー表示用フォーカス位置を1つあげる
//@				com_menu_fpos++;
//@			}
//@ [D001-1] 2016-07-15 追加(香川)start
		//// 項目ボタン
		case SW_ITEM:
			//※MENUボタン押下時と同じくcntrl_sw_com()内のその他(戻る)処理を実行する。
//@ [D001-1] 2016-07-15 追加(香川)end
		//// メニューボタン
		case SW_MENU:	
		//// 上ボタン
		case SW_UP:
		//// 下ボタン
		case SW_DOWN:
			/////メニューフォーカス制御共通処理<1.1.4.38>を呼び出しリスト制御を行う。
			cntrl_sw_com();
//@ [B021] 2015-02-18 変更(三並)end
			break;
		
//@ [D001-1] 2016-07-15 削除(香川)start
//@		//// 項目ボタン または
//@		case SW_ITEM:	
//@ [D001-1] 2016-07-15 削除(香川)end
		//// その他 の時
		default:
			/////無処理
			break;
	}
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: スイッチ操作（PHASEセレクト）								
  ﾓｼﾞｭｰﾙ番号	: 1.1.4.34													
  機能 			: PHASEセレクト表示におけるスイッチ操作を行う。				
  呼出し		: void cntrl_sw_phase_sel(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void cntrl_sw_phase_sel(void)
{
	uchar itemNo = 0;					///ローカルデータ：アイテムナンバー(初期値:0)

	///【計測値種別番号(バックアップ) が 高調波電流（含有率）以上】
	if(backup_meter_num >= DISP_HI_2)
	{
		////アイテムナンバーに計測値種別番号(バックアップ)-2を格納
		itemNo = backup_meter_num-2;
	}
	///【計測値種別番号(バックアップ)が 高調波電流（最大値）（デマンド値）の場合】
	else if((backup_meter_num == DISP_HI_MAX) || (backup_meter_num == DISP_HI_DEMD))
	{
		////アイテムナンバーに高調波電流を格納
		itemNo = ITEM_HI_A;
	}
	///【その他】
	else
	{
		////アイテムナンバーに計測値種別番号(バックアップ)を格納
		itemNo = backup_meter_num;
	}
	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// 項目ボタン
		case SW_ITEM:	
			/////【ITEM変更用リスト設定関数を実行する】
			if(set_itemtbl())
			{
				////// ITEMセレクト画面へ
				dispsts.meter.lcd.meter_num = DISP_ITEMSEL;
				////// サブNoはなしとする。
				dispsts.meter.lcd.disp_num = 0;
			}
			break;
		//// 値ボタン
		case SW_VALUE:	
			/////【VALUE変更用リスト設定関数を実行する】
			if(set_valuetbl(itemNo))
			{
				////// VALUEセレクト画面へ
				dispsts.meter.lcd.meter_num = DISP_VALUESEL;
				////// サブNoはなしとする
				dispsts.meter.lcd.disp_num = 0;
			}
			break;
		//// 確定ボタン
		case SW_ENTER:	
			/////PHASE変更確定処理
			///// 計測値種別番号（表示画面番号）に計測種別番号(バックアップ)を格納
			dispsts.meter.lcd.meter_num = backup_meter_num;				
			/////【アイテムナンバーチェック】
			switch(itemNo)
			{
				//////  電流
				case ITEM_I:		
//@ [D009] 2016-07-19 変更(三並) start
//@					///////【メニュー表示用アイテムNo.格納が 5("-"表示)】
//@					if(com_menu_tbl[com_menu_fpos] == 5)
//@					{
//@						//////// 画面番号に全相電流デマンド最大値を格納
//@						dispsts.meter.lcd.disp_num = A_DMD_MAX;
//@					}
//@					///////【メニュー表示用アイテムNo.格納が 4("ALL"表示)】
//@					else if(com_menu_tbl[com_menu_fpos] == 4)
					///////【メニュー表示用アイテムNo.格納が 0("ALL"表示)】
					if(com_menu_tbl[com_menu_fpos] == PHASE_ALL)
//@ [D009] 2016-07-19 変更(三並) end
					{
						////////【計測値種別番号(バックアップ)が1相電流デマンド値未満 または 各相電流現在値と同値】
						if((backup_disp_num < A_1_DMD) || (backup_disp_num == A_ALL_CUR))
						{
							///////// 画面番号に各相電流現在値を格納
							dispsts.meter.lcd.disp_num = A_ALL_CUR;
						}
						////////【その他】
						else
						{
							///////// 画面番号に各相電流デマンド値を格納
							dispsts.meter.lcd.disp_num = A_ALL_DMD;
						}
					}
					///////【その他("1"～"N"表示)】
					else
					{
//@[B021] 2015-03-11 変更(三並) start
//@						////////【計測値種別番号(バックアップ)が1相電流デマンド値未満 または 各相電流現在値と同値】
//@						if((backup_disp_num < A_1_DMD) || (backup_disp_num == A_ALL_CUR))
						////////【計測値種別番号(バックアップ)が1相電流デマンド値未満 または 各相電流現在値 または 電流デマンド最大値と同値】
						if((backup_disp_num < A_1_DMD) || (backup_disp_num == A_ALL_CUR) || (backup_disp_num == A_DMD_MAX) )
//@[B021] 2015-03-11 変更(三並) end
						{
//@ [D009] 2016-07-19 変更(三並) start
//@							///////// 画面番号に各相電流現在値を格納
//@							dispsts.meter.lcd.disp_num = com_menu_tbl[com_menu_fpos] + A_1_CUR;
							///////// 画面番号に1相電流現在値+(メニュー表示用アイテムNo.格納-1)を格納
							dispsts.meter.lcd.disp_num = A_1_CUR + ( com_menu_tbl[com_menu_fpos] - 1 );
//@ [D009] 2016-07-19 変更(三並) end
						}
						////////【その他】
						else
						{
//@ [D009] 2016-07-19 変更(三並) start
//@							///////// 画面番号に各相電流デマンド値を格納
//@							dispsts.meter.lcd.disp_num = com_menu_tbl[com_menu_fpos] + A_1_DMD;
							///////// 画面番号に1相電流デマンド値+(メニュー表示用アイテムNo.格納-1)を格納
							dispsts.meter.lcd.disp_num = A_1_DMD + ( com_menu_tbl[com_menu_fpos] - 1 );
//@ [D009] 2016-07-19 変更(三並) end
						}
					}
//@ [D009] 2016-07-19 追加(三並) start
					/////// PHASE記憶領域(電流)へ相設定値を格納する。
					meter_phase_sel[PHASE_A] = com_menu_tbl[com_menu_fpos];
//@ [D009] 2016-07-19 追加(三並) end
					break;
				//////  電圧
				case ITEM_V:	
//@ [D009] 2016-07-19 変更(三並) start
//@					///////【メニュー表示用アイテムNo.格納が 8("ALL(N)"表示)】
//@					if(com_menu_tbl[com_menu_fpos] == 8)
					///////【メニュー表示用アイテムNo.格納が 4("ALL(N)"表示)】
					if(com_menu_tbl[com_menu_fpos] == PHASE_V_ALLN)
//@ [D009] 2016-07-19 変更(三並) end
					{
						//////// 画面番号に各相間電圧現在値1-N～3-Nを格納
						dispsts.meter.lcd.disp_num = V_ALL_CUR_N;
					}
//@ [D009] 2016-07-19 変更(三並) start
//@					///////【メニュー表示用アイテムNo.格納が 7("ALL"表示)】
//@					else if(com_menu_tbl[com_menu_fpos] == 7)
					///////【メニュー表示用アイテムNo.格納が 0("ALL"表示)】
					else if(com_menu_tbl[com_menu_fpos] == PHASE_V_ALL)
//@ [D009] 2016-07-19 変更(三並) end
					{
						//////// 画面番号に各相間電圧現在値1-2～3-1を格納
						dispsts.meter.lcd.disp_num = V_ALL_CUR_123;
					}
//@ [D009] 2016-07-19 変更(三並) start
//@					///////【メニュー表示用アイテムNo.格納が 6("AVE"表示)】
//@					else if(com_menu_tbl[com_menu_fpos] == 6)
					///////【メニュー表示用アイテムNo.格納が 8("AVE"表示)】
					else if(com_menu_tbl[com_menu_fpos] == PHASE_VN_AVE)
//@ [D009] 2016-07-19 変更(三並) end
					{
						//////// 画面番号に平均電圧現在値を格納
						dispsts.meter.lcd.disp_num = V_AVG_CUR;
					}
//@ [D009] 2016-07-19 追加(三並) start
					///////【メニュー表示用アイテムNo.格納が 5～7("1-N"～"3-N"表示)】
					else if( ( com_menu_tbl[com_menu_fpos] >= PHASE_V_1N) && ( com_menu_tbl[com_menu_fpos] <= PHASE_V_3N) )
					{
						////オフセット(1-N相間電圧現在値)＋(メニュー表示用アイテムNo.格納-1-N相間)をフォーカス位置とする。
						dispsts.meter.lcd.disp_num = V_1_N_CUR + ( com_menu_tbl[com_menu_fpos] - PHASE_V_1N );
					}
//@ [D009] 2016-07-19 追加(三並) end
					///////【その他("1-2"～"3-1"表示)】
					else
					{
//@ [D009] 2016-07-19 変更(三並) start
//@						//////// 画面番号に各相間電圧現在値を格納
//@						dispsts.meter.lcd.disp_num = com_menu_tbl[com_menu_fpos] + V_1_2_CUR;
						//////// 画面番号にメニュー表示用アイテムNo.格納-1を格納
						dispsts.meter.lcd.disp_num = com_menu_tbl[com_menu_fpos] - 1;
//@ [D009] 2016-07-19 変更(三並) end
					}
//@ [D009] 2016-07-19 追加(三並) start
					/////// PHASE記憶領域(電圧)へ相設定値を格納する。
					meter_phase_sel[PHASE_V] = com_menu_tbl[com_menu_fpos];
//@ [D009] 2016-07-19 追加(三並) end
					break;
				//////  高調波電流（実効値）（最大値）（デマンド値）
				case ITEM_HI_A:		
//@ [D009] 2016-07-19 削除(三並) start
//@					///////【メニュー表示用アイテムNo.格納が 5("-"表示)】
//@					if(com_menu_tbl[com_menu_fpos] == 5)
//@					{
//@						//////// 計測値種別番号に高調波電流（デマンド値）を格納
//@						dispsts.meter.lcd.meter_num = DISP_HI_DEMD;
//@						//////// 画面番号に全相電流デマンド最大値を格納
//@						dispsts.meter.lcd.disp_num = HI_A_DMD_MAX;
//@					}
//@ [D009] 2016-07-19 削除(三並) end
//@[A111] 2015-01-19 削除(香川) start
//@					///////【メニュー表示用アイテムNo.格納が 4】
//@					else if(com_menu_tbl[com_menu_fpos] == 4)
//@					{
//@						////////【計測値種別番号(バックアップ)が高調波電流（デマンド値)】
//@						if(backup_meter_num == DISP_HI_DEMD)
//@						{
//@							///////// 画面番号に各相高調波(総合)デマンド値を格納
//@							dispsts.meter.lcd.disp_num = HI_A_ALL_DMD;
//@						}
//@						////////【計測値種別番号(バックアップ)が高調波電流（最大値）】
//@						else if(backup_meter_num == DISP_HI_MAX)
//@						{
//@							///////// 画面番号に各相高調波(総合)デマンド値を格納
//@							dispsts.meter.lcd.disp_num = HI_A_MAX_1ST;
//@						}
//@						////////【その他】
//@						else
//@						{
//@							///////// 画面番号に各相高調波(総合)デマンド値を格納
//@							dispsts.meter.lcd.disp_num = HI_A_ALL_CUR_TOTAL;
//@						}
//@					}
//@[A111] 2015-01-19 削除(香川) end
//@ [D009] 2016-07-19 削除(三並) start
//@					///////【その他】
//@					else
//@					{
//@ [D009] 2016-07-19 削除(三並) end
						switch(backup_meter_num)
						{
							////////【計測値種別番号(バックアップ)が高調波電流（デマンド値)】
							case DISP_HI_DEMD:
//@[A111] 2015-01-19 変更香川) start
//@								///////// 画面番号に各相高調波(総合)デマンド値を格納
//@								dispsts.meter.lcd.disp_num = com_menu_tbl[com_menu_fpos] + HI_A_1_DMD;
//@ [D009] 2016-07-19 変更(三並) start
//@								/////////【メニュー表示用アイテムNo.格納が 4("ALL"表示)】
//@								if(com_menu_tbl[com_menu_fpos] == 4)
								/////////【メニュー表示用アイテムNo.格納が 0("ALL"表示)】
								if(com_menu_tbl[com_menu_fpos] == PHASE_ALL)
//@ [D009] 2016-07-19 変更(三並) end
								{
									////////// 画面番号に各相高調波(総合)デマンド値を格納
									dispsts.meter.lcd.disp_num = HI_A_ALL_DMD;
								}
								/////////【その他("1"～"N"表示)】
								else
								{
//@ [D009] 2016-07-19 変更(三並) start
//@									////////// 画面番号に各相高調波(総合)デマンド値を格納
//@									dispsts.meter.lcd.disp_num = com_menu_tbl[com_menu_fpos] + HI_A_1_DMD;
									////////// 画面番号に1相高調波(総合)デマンド値+(メニュー表示用アイテムNo.格納-1)を格納
									dispsts.meter.lcd.disp_num = HI_A_1_DMD + ( com_menu_tbl[com_menu_fpos] - 1 );
//@ [D009] 2016-07-19 変更(三並) end
								}
//@[A111] 2015-01-19 変更(香川) end
								break;
//@ [D009] 2016-07-19 削除(三並) start // 高調波電流（最大値)の場合、PHASE選択不可で本ケースは通らないため、削除する
//@							////////【計測値種別番号(バックアップ)が高調波電流（最大値)】
//@							case DISP_HI_MAX:
//@								///// 計測値種別番号（表示画面番号）に高調波電流（現在値)を格納
//@								dispsts.meter.lcd.meter_num = DISP_HI_1;
//@								////////// 画面番号に各相総合高調波現在値を格納
//@								dispsts.meter.lcd.disp_num = com_menu_tbl[com_menu_fpos] * HI_A_2_CUR_TOTAL;
//@								break;
//@ [D009] 2016-07-19 削除(三並) end
							////////【計測値種別番号(バックアップ)が高調波電流（現在値)】
							default:
//@ [D009] 2016-07-19 変更(三並) start
//@								/////////【メニュー表示用アイテムNo.格納が 0("1"表示)】
//@								if(com_menu_tbl[com_menu_fpos] == 0)
//@								{
//@									////////// 画面番号に1相総合高調波現在値を格納
//@									dispsts.meter.lcd.disp_num = com_menu_tbl[com_menu_fpos]+(backup_disp_num%HI_A_2_CUR_TOTAL);
//@								}
//@								/////////【その他("2"～"N","ALL"表示)】
//@								else
//@								{
//@									////////// 画面番号に各相総合高調波現在値を格納
//@									dispsts.meter.lcd.disp_num = (com_menu_tbl[com_menu_fpos] * HI_A_2_CUR_TOTAL)+(backup_disp_num%HI_A_2_CUR_TOTAL);
//@								}
								/////////【メニュー表示用アイテムNo.格納が 0("ALL"表示)】
								if(com_menu_tbl[com_menu_fpos] == PHASE_ALL)
								{
									////////// 画面番号に各相総合高調波現在値に選択次数を足した値を格納
									//※選択次数は、画面番号(バックアップ)を2相総合高調波現在値で割った余り
									dispsts.meter.lcd.disp_num = HI_A_ALL_CUR_TOTAL + ( backup_disp_num % HI_A_2_CUR_TOTAL );
								}
								/////////【その他("1"～"N"表示)】
								else
								{
									////////// 画面番号に相毎の先頭に選択次数を足した値を格納
									//※相毎の先頭は、(メニュー表示用アイテムNo.格納-1) * 2相総合高調波現在値)で算出
									//※選択次数は、画面番号(バックアップ)を2相総合高調波現在値で割った余り
									dispsts.meter.lcd.disp_num = ( ( com_menu_tbl[com_menu_fpos] - 1 ) * HI_A_2_CUR_TOTAL ) + ( backup_disp_num % HI_A_2_CUR_TOTAL );
								}
//@ [D009] 2016-07-19 変更(三並) end
								break;
						}
//@ [D009] 2016-07-19 削除(三並) start
//@					}
//@ [D009] 2016-07-19 削除(三並) end
//@ [D009] 2016-07-19 追加(三並) start
					//////// PHASE記憶領域(高調波電流)へ相設定値を格納する。
					meter_phase_sel[PHASE_HI] = com_menu_tbl[com_menu_fpos];
//@ [D009] 2016-07-19 追加(三並) end
					break;
				//////  高調波電流（含有率）
				case ITEM_HI_PCT:	
					//////// 計測値種別番号に高調波電流（含有率）を格納
					dispsts.meter.lcd.meter_num = DISP_HI_2;
//@[A111] 2015-01-19 変更(香川) start
//@					///////【メニュー表示用アイテムNo.格納が 4】
//@					if(com_menu_tbl[com_menu_fpos] == 4)
//@					{
//@						//////// 画面番号に各相総合高調波含有率現在値を格納
//@						dispsts.meter.lcd.disp_num = HI_PCT_ALL_CUR_TOTAL;
//@					}
//@					///////【その他】
//@					else
//@					{
//@						////////【メニュー表示用アイテムNo.格納が 0】
//@						if(com_menu_tbl[com_menu_fpos] == 0)
//@						{
//@							///////// 画面番号に1相総合高調波含有率現在値を格納
//@							dispsts.meter.lcd.disp_num = com_menu_tbl[com_menu_fpos]+(backup_disp_num%HI_PCT_2_CUR_TOTAL);
//@						}
//@						////////【その他】
//@						else
//@						{
//@							///////// 画面番号に各相総合高調波含有率現在値を格納
//@							dispsts.meter.lcd.disp_num = com_menu_tbl[com_menu_fpos] * HI_PCT_2_CUR_TOTAL+(backup_disp_num%HI_PCT_2_CUR_TOTAL);
//@						}
//@					}
//@ [D009] 2016-07-19 変更(三並) start
//@					///////【メニュー表示用アイテムNo.格納が 0("1"表示)】
//@					if(com_menu_tbl[com_menu_fpos] == 0)
//@					{
//@						//////// 画面番号に1相総合高調波含有率現在値を格納
//@						dispsts.meter.lcd.disp_num = com_menu_tbl[com_menu_fpos]+(backup_disp_num%HI_PCT_2_CUR_TOTAL);
//@					}
//@					///////【その他("2"～"N","ALL"表示)】
//@					else
//@					{
//@						//////// 画面番号に各相総合高調波含有率現在値を格納
//@						dispsts.meter.lcd.disp_num = (com_menu_tbl[com_menu_fpos] * HI_PCT_2_CUR_TOTAL)+(backup_disp_num%HI_PCT_2_CUR_TOTAL);
//@					}
					///////【メニュー表示用アイテムNo.格納が 0("ALL"表示)】
					if(com_menu_tbl[com_menu_fpos] == PHASE_ALL)
					{
						//////// 画面番号に各相総合高調波含有率現在値に選択次数を足した値を格納
						//※選択次数は、画面番号(バックアップ)を2相総合高調波含有率現在値で割った余り
						dispsts.meter.lcd.disp_num = HI_PCT_ALL_CUR_TOTAL + ( backup_disp_num % HI_PCT_2_CUR_TOTAL );
					}
					///////【その他("1"～"N"表示)】
					else
					{
						//////// 画面番号に相毎の先頭に選択次数を足した値を格納
						//※相毎の先頭は、(メニュー表示用アイテムNo.格納-1) * 2相総合高調波含有率現在値)で算出
						//※選択次数は、画面番号(バックアップ)を2相総合高調波含有率現在値で割った余り
						dispsts.meter.lcd.disp_num = ( ( com_menu_tbl[com_menu_fpos] - 1 ) * HI_PCT_2_CUR_TOTAL ) + ( backup_disp_num % HI_PCT_2_CUR_TOTAL );
					}
//@ [D009] 2016-07-19 変更(三並) end
//@[A111] 2015-01-19 変更(香川) end
					break;
				//////  その他
				default:
					//無処理
					break;
			}
//@ [B040] 2015-02-13 追加(三並)start
			///// リクエスト情報(EEPROM書込み要求)をON
			req_inf.request.eeprom_write = ON;
			///// リクエスト情報(EEPROM読書き項目)を表示状態記憶に設定
			req_inf.req_detail.eeprom_rw = EEP_DISPSTS;
//@ [B040] 2015-02-13 追加(三並)end
			break;
//@ [B021] 2015-02-18 変更(三並)start
//@		//// メニューボタン
//@		case SW_MENU:	
//@			/////計測値種別番号に計測値種別番号(バックアップ)を格納
//@			dispsts.meter.lcd.meter_num = backup_meter_num;
//@			/////画面番号に画面番号(バックアップ)を格納
//@			dispsts.meter.lcd.disp_num = backup_disp_num;
//@			break;
//@		//// 上ボタン
//@		case SW_UP:		
//@			/////メニュー表示用フォーカス位置が0より大きい
//@			if( com_menu_fpos > 0)
//@			{
//@				//////メニュー表示用フォーカス位置を1つ下げる
//@				com_menu_fpos--;
//@			}
//@			break;
//@		//// 下ボタン
//@		case SW_DOWN:	
//@			/////メニュー表示用フォーカス位置が(メニュー表示用アイテム数-1)未満
//@			if( com_menu_fpos < (com_menu_tblcnt-1) )
//@			{
//@				//////メニュー表示用フォーカス位置を1つあげる
//@				com_menu_fpos++;
//@			}
//@ [D001-1] 2016-07-15 追加(香川)start
		//// 相ボタン
		case SW_PHASE:
			//※MENUボタン押下時と同じくcntrl_sw_com()内のその他(戻る)処理を実行する。
//@ [D001-1] 2016-07-15 追加(香川)end
		//// メニューボタン
		case SW_MENU:	
		//// 上ボタン
		case SW_UP:
		//// 下ボタン
		case SW_DOWN:
			/////メニューフォーカス制御共通処理<1.1.4.38>を呼び出しリスト制御を行う。
			cntrl_sw_com();
//@ [B021] 2015-02-18 変更(三並)end
			break;
			
//@ [D001-1] 2016-07-15 削除(香川)start
//@		//// 相ボタン または
//@		case SW_PHASE:
//@ [D001-1] 2016-07-15 削除(香川)end
		//// その他	の時
		default:
			//無処理
			break;
	}
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: スイッチ操作（VALUEセレクト）								
  ﾓｼﾞｭｰﾙ番号	: 1.1.4.35													
  機能 			: VALUEセレクト表示におけるスイッチ操作を行う。				
  呼出し		: void cntrl_sw_value_sel(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void cntrl_sw_value_sel(void)
{
	uchar itemNo = 0;						///ローカルデータ：アイテムナンバー(初期値：0)

	///【計測値種別番号(バックアップ)が高調波電流（含有率）以上】
	if(backup_meter_num >= DISP_HI_2)
	{
		////アイテムナンバーに計測値種別番号(バックアップ)-2を格納
		itemNo = backup_meter_num-2;
	}
	///【計測値種別番号(バックアップ)が 高調波電流（最大値）（デマンド値）の場合】
	else if((backup_meter_num == DISP_HI_MAX) || (backup_meter_num == DISP_HI_DEMD))
	{
		////アイテムナンバーに高調波電流を格納
		itemNo = ITEM_HI_A;
	}
	///【その他】
	else
	{
		////アイテムナンバーに計測値種別番号(バックアップ)を格納
		itemNo = backup_meter_num;
	}

	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// 項目ボタン
		case SW_ITEM:	
			/////【ITEM変更用リスト設定関数(A.33)を実行すること】
			if(set_itemtbl())
			{
				////// ITEMセレクト画面へ
				dispsts.meter.lcd.meter_num = DISP_ITEMSEL;	
				////// サブNoはなしとする。
				dispsts.meter.lcd.disp_num = 0;
			}
			break;
		//// 相ボタン
		case SW_PHASE:	
			/////【PHASE変更用リスト設定関数(A.34)を実行すること】
			if(set_phasetbl(itemNo))
			{
				////// PHASEセレクト画面へ
				dispsts.meter.lcd.meter_num = DISP_PHASESEL;
				////// サブNoはなしとする。
				dispsts.meter.lcd.disp_num = 0;
			}
			break;
		//// 確定ボタン
		case SW_ENTER:	
			///// VALUE変更確定処理
			/////【アイテムナンバーチェック】
			switch(itemNo)
			{
				//////  電圧
				case ITEM_V:		
					///////計測値種別番号に計測種別番号(バックアップ)を格納
					dispsts.meter.lcd.meter_num = backup_meter_num;		
					///////【メニュー表示用フォーカス位置が0】
					if(com_menu_fpos == 0)
					{
						////////【画面番号(バックアップ) が 全相間電圧最大値】
						if(backup_disp_num == V_ALL_MAX )
						{
//@ [D009] 2016-07-19 変更(三並) start
//@							/////////画面番号に1-2相間電圧現在値を格納
//@							dispsts.meter.lcd.disp_num = V_1_2_CUR;		
							///////【PHASE記憶領域(電圧)が 4("ALL(N)"表示)】
							if(meter_phase_sel[PHASE_V] == PHASE_V_ALLN)
							{
								//////// 画面番号に各相間電圧現在値1-N～3-Nを格納
								dispsts.meter.lcd.disp_num = V_ALL_CUR_N;
							}
							///////【PHASE記憶領域(電圧)が 0("ALL"表示)】
							else if(meter_phase_sel[PHASE_V] == PHASE_V_ALL)
							{
								//////// 画面番号に各相間電圧現在値1-2～3-1を格納
								dispsts.meter.lcd.disp_num = V_ALL_CUR_123;
							}
							///////【PHASE記憶領域(電圧)が 8("AVE"表示)】
							else if(meter_phase_sel[PHASE_V] == PHASE_VN_AVE)
							{
								//////// 画面番号に平均電圧現在値を格納
								dispsts.meter.lcd.disp_num = V_AVG_CUR;
							}
							///////【PHASE記憶領域(電圧)が 5～7("1-N"～"3-N"表示)】
							else if( ( meter_phase_sel[PHASE_V] >= PHASE_V_1N) && ( meter_phase_sel[PHASE_V] <= PHASE_V_3N) )
							{
								////オフセット(1-N相間電圧現在値)＋(PHASE記憶領域(電圧)-1-N相間)をフォーカス位置とする。
								dispsts.meter.lcd.disp_num = V_1_N_CUR + ( meter_phase_sel[PHASE_V] - PHASE_V_1N );
							}
							///////【その他("1-2"～"3-1"表示)】
							else
							{
								//////// 画面番号にPHASE記憶領域(電圧)-1を格納する。
								dispsts.meter.lcd.disp_num = meter_phase_sel[PHASE_V] - 1;
							}
//@ [D009] 2016-07-19 変更(三並) end
						}
						///////【その他】
						else
						{
							/////////画面番号に画面番号(バックアップ)を格納
							dispsts.meter.lcd.disp_num = backup_disp_num;
						}
					}
					///////【その他】
					else
					{
						////////画面番号に全相間電圧最大値を格納
						dispsts.meter.lcd.disp_num = V_ALL_MAX;		
					}
					break;
				//////  電流
				case ITEM_I:
					/////// 計測値種別番号に計測種別番号(バックアップ)を格納		
					dispsts.meter.lcd.meter_num = backup_meter_num;			
					/////// 【メニュー表示用フォーカス位置が0】
					if(com_menu_fpos == 0)
					{
//@ [D009] 2016-07-19 変更(三並) start
//@//@[A112] 2015-01-19 変更(香川) start
//@//@						////////【画面番号(バックアップ) が N相電流デマンド値 より大きい】
//@//@						if(backup_disp_num > A_N_DMD)
//@						////////【画面番号(バックアップ) が 全相電流デマンド最大値】
//@						if(backup_disp_num == A_DMD_MAX)
//@						{
//@							/////////画面番号に1相電流現在値を格納
//@							dispsts.meter.lcd.disp_num = A_1_CUR;
//@						}
//@						////////【画面番号(バックアップ) が N相電流デマンド値 より大きい】
//@						else if(backup_disp_num > A_N_DMD)
//@//@[A112] 2015-01-19 変更(香川) end
//@						{
//@							/////////画面番号に各相電流現在値を格納
//@							dispsts.meter.lcd.disp_num = A_ALL_CUR;		
//@						}
						////////【画面番号(バックアップ) が N相電流デマンド値 より大きい】
						if(backup_disp_num > A_N_DMD)
						{
							///////【PHASE記憶領域(電流)が 0("ALL"表示)の場合】
							if( meter_phase_sel[PHASE_A] == PHASE_ALL )
							{
								/////////画面番号に各相電流現在値を格納
								dispsts.meter.lcd.disp_num = A_ALL_CUR;
							}
							else
							{
								///////// 画面番号にPHASE記憶領域(電流)-1＋1相電流現在値の値を格納
								dispsts.meter.lcd.disp_num = ( meter_phase_sel[PHASE_A] - 1 ) + A_1_CUR;
							}
						}
//@ [D009] 2016-07-19 変更(三並) end
						////////【画面番号(バックアップ) が N相電流現在値 より大きい】
						else if(backup_disp_num > A_N_CUR)
						{
							/////////画面番号に(画面番号(バックアップ) - 各相電流現在値)を格納
							dispsts.meter.lcd.disp_num = backup_disp_num - A_1_DMD;	
						}
						////////【その他】
						else
						{
							/////////画面番号に画面番号(バックアップ)を格納
							dispsts.meter.lcd.disp_num = backup_disp_num;
						}
					}
					/////// 【メニュー表示用フォーカス位置が1】
					else if(com_menu_fpos == 1)
					{
//@ [D009] 2016-07-19 変更(三並) start
//@//@[A112] 2015-01-19 変更(香川) start
//@//@						////////【画面番号(バックアップ)が N相電流デマンド値 より大きい】
//@//@						if(backup_disp_num > A_N_DMD)
//@						////////【画面番号(バックアップ) が 全相電流デマンド最大値】
//@						if(backup_disp_num == A_DMD_MAX)
//@						{
//@							/////////画面番号に1相電流デマンド値を格納
//@							dispsts.meter.lcd.disp_num = A_1_DMD;
//@						}
//@						////////【画面番号(バックアップ)が N相電流デマンド値 より大きい】
//@						else if(backup_disp_num > A_N_DMD)
//@//@[A112] 2015-01-19 変更(香川) end
//@						{
//@							/////////画面番号に各相電流デマンド値を格納
//@							dispsts.meter.lcd.disp_num = A_ALL_DMD;			
//@						}
						////////【画面番号(バックアップ)が N相電流デマンド値 より大きい】
						if(backup_disp_num > A_N_DMD)
						{
							///////【PHASE記憶領域(電流)が 0("ALL"表示)の場合】
							if( meter_phase_sel[PHASE_A] == PHASE_ALL )
							{
								/////////画面番号に各相電流現在値を格納
								dispsts.meter.lcd.disp_num = A_ALL_DMD;
							}
							else
							{
								///////// 画面番号にPHASE記憶領域(電流)-1＋1相電流デマンド値の値を格納
								dispsts.meter.lcd.disp_num = ( meter_phase_sel[PHASE_A] - 1 ) + A_1_DMD;
							}
						}
//@ [D009] 2016-07-19 変更(三並) end
						////////【画面番号(バックアップ)が N相電流現在値 より小さい】
						else if(backup_disp_num <= A_N_CUR)
						{
							/////////画面番号に(画面番号(バックアップ) + 1相電流デマンド値)を格納
							dispsts.meter.lcd.disp_num = backup_disp_num + A_1_DMD;	
						}
						////////【その他】
						else
						{
							/////////画面番号に画面番号(バックアップ)を格納
							dispsts.meter.lcd.disp_num = backup_disp_num;
						}
					}
//@ [D038] 2016-07-19 追加(三並)start
					/////// 【メニュー表示用フォーカス位置が3】
					else if(com_menu_fpos == 3)
					{
						////////画面番号に全相間電流デマンド現在値を格納
						dispsts.meter.lcd.disp_num = A_MAX_DMD_CUR;
					}
//@ [D038] 2016-07-19 追加(三並)end
					///////【その他】
					else
					{
						////////画面番号に全相電流デマンド最大値を格納
						dispsts.meter.lcd.disp_num = A_DMD_MAX;			
						
					}
					break;
				//////  電力 または
				case ITEM_P:		
				//////  無効電力 または
				case ITEM_Q:		
				//////  電力量(消費) または
				case ITEM_I_EP:		
				//////  電力量(回生) または
				case ITEM_EPREG:	
				//////  無効電力量 または
				case ITEM_EQ:		
				//////  力率 の時
				case ITEM_PF:	
					///////計測値種別番号に計測種別番号(バックアップ)を格納
					dispsts.meter.lcd.meter_num = backup_meter_num;
					///////画面番号にメニュー表示用フォーカス位置を格納
					dispsts.meter.lcd.disp_num = com_menu_fpos;
					break;
				//////  漏洩電流
				case ITEM_IG:
					///////漏洩電流計測画面設定関数<A.37>を呼び出す。
					set_lcd_Ig_from_value(com_menu_fpos);
					break;
				//////  高調波電流（実効値）（最大値）（デマンド値）
				case ITEM_HI_A:		
					///////高調波計測画面設定関数<A.36>を呼び出す。
					set_lcd_Hi_from_value(com_menu_fpos);
					break;
				//////  高調波電流（含有率）
				case ITEM_HI_PCT:	
					///////計測値種別番号に計測種別番号(バックアップ)を格納
					dispsts.meter.lcd.meter_num = backup_meter_num;	

					///////計測値種別番号(バックアップ)が各相総合高調波含有率現在値以上】
					if (backup_disp_num >= HI_PCT_ALL_CUR_TOTAL)
					{
						//////// 画面番号に画面番号(バックアップ)+メニュー表示用フォーカス位置を格納
						dispsts.meter.lcd.disp_num = HI_PCT_ALL_CUR_TOTAL + com_menu_tbl[com_menu_fpos];
					}
					///////【計測値種別番号(バックアップ)がN相総合高調波含有率現在値以上】
					else if (backup_disp_num >= HI_PCT_N_CUR_TOTAL)
					{
						//////// 画面番号に画面番号(バックアップ)+メニュー表示用フォーカス位置を格納
						dispsts.meter.lcd.disp_num = HI_PCT_N_CUR_TOTAL + com_menu_tbl[com_menu_fpos];
					}
					///////【計測値種別番号(バックアップ)が3相総合高調波含有率現在値以上】
					else if (backup_disp_num >= HI_PCT_3_CUR_TOTAL)
					{
						//////// 画面番号に画面番号(バックアップ)+メニュー表示用フォーカス位置を格納
						dispsts.meter.lcd.disp_num = HI_PCT_3_CUR_TOTAL + com_menu_tbl[com_menu_fpos];
					}
					///////【計測値種別番号(バックアップ)が2相総合高調波含有率現在値以上】
					else if (backup_disp_num >= HI_PCT_2_CUR_TOTAL)
					{
						//////// 画面番号に画面番号(バックアップ)+メニュー表示用フォーカス位置を格納
						dispsts.meter.lcd.disp_num = HI_PCT_2_CUR_TOTAL + com_menu_tbl[com_menu_fpos];
					}
					///////【計測値種別番号(バックアップ)が1相 高調波含有率現在値】
					else
					{
						//////// 画面番号に画面番号(バックアップ)+メニュー表示用フォーカス位置を格納
						dispsts.meter.lcd.disp_num = HI_PCT_1_CUR_TOTAL + com_menu_tbl[com_menu_fpos];
					}
					break;
				//////  周波数 または
				case ITEM_HZ:
				////// その他 の時
				default:
					//無処理
					break;
			}
//@ [B040] 2015-02-13 追加(三並)start
			///// リクエスト情報(EEPROM書込み要求)をON
			req_inf.request.eeprom_write = ON;
			///// リクエスト情報(EEPROM読書き項目)を表示状態記憶に設定
			req_inf.req_detail.eeprom_rw = EEP_DISPSTS;
//@ [B040] 2015-02-13 追加(三並)end
			break;
//@ [B021] 2015-02-18 変更(三並)start
//@		//// メニューボタン
//@		case SW_MENU:	
//@			/////計測値種別番号に計測種別番号(バックアップ)を格納
//@			dispsts.meter.lcd.meter_num = backup_meter_num;
//@			/////画面番号に画面番号(バックアップ)を格納
//@			dispsts.meter.lcd.disp_num = backup_disp_num;
//@			break;
//@		//// 上ボタン
//@		case SW_UP:		
//@			/////【メニュー表示用フォーカス位置が0より大きい】
//@			if( com_menu_fpos > 0)
//@			{
//@				//////メニュー表示用フォーカス位置を1つさげる
//@				com_menu_fpos--;
//@			}
//@			break;
//@		//// 下ボタン
//@		case SW_DOWN:	
//@			//////【メニュー表示用フォーカス位置が(メニュー表示用アイテム数-1)未満】
//@			if( com_menu_fpos < (com_menu_tblcnt-1) )
//@			{
//@				//////メニュー表示用フォーカス位置を1つあげる
//@				com_menu_fpos++;
//@			}
//@			//フォーカス移動
//@ [D001-1] 2016-07-15 追加(香川)start
		//// 値ボタン
		case SW_VALUE:
			//※MENUボタン押下時と同じくcntrl_sw_com()内のその他(戻る)処理を実行する。
//@ [D001-1] 2016-07-15 追加(香川)end
		//// メニューボタン
		case SW_MENU:	
		//// 上ボタン
		case SW_UP:
		//// 下ボタン
		case SW_DOWN:
			/////メニューフォーカス制御共通処理<1.1.4.38>を呼び出しリスト制御を行う。
			cntrl_sw_com();
//@ [B021] 2015-02-18 変更(三並)end
			break;
//@ [D001-1] 2016-07-15 削除(香川)start
//@		//// 値ボタン または
//@		case SW_VALUE:	
//@ [D001-1] 2016-07-15 削除(香川)end
		//// その他
		default:
			/////無処理
			break;
	}
}
//@ [D025] 2016-06-09 削除(香川)start
//@/****************************************************************************
//@  ﾓｼﾞｭｰﾙ名		: スイッチ操作（FREE画面）									
//@  ﾓｼﾞｭｰﾙ番号	: 1.1.4.36													
//@  機能 			: VALUEセレクト表示におけるスイッチ操作を行う。				
//@  呼出し		: void cntrl_sw_VALUE_SEL(void)								
//@  引数			: なし														
//@  戻り値		: なし														
//@  備考			: なし	 													
//@ ****************************************************************************/
//@void cntrl_sw_free_disp(void)
//@{
//@	///【スイッチ押下チェック】
//@	switch(sw_data)
//@	{
//@		//// メニューボタン
//@		case SW_MENU:	
//@			/////計測値表示有無をOFF
//@			dispsts.meter.lcd.disp_on_off = OFF;
//@			/////点滅中フラグをOFF
//@			dispcnt.blink_cnt = OFF;
//@//@ [B040] 2015-02-13 追加(三並)start
//@			///// リクエスト情報(EEPROM書込み要求)をON
//@			req_inf.request.eeprom_write = ON;
//@			///// リクエスト情報(EEPROM読書き項目)を表示状態記憶に設定
//@			req_inf.req_detail.eeprom_rw = EEP_DISPSTS;
//@//@ [B040] 2015-02-13 追加(三並)end
//@			break;
//@		//// 上ボタン
//@		case SW_UP:		
//@			/////【FREE画面でのページ位置が0より大きい】
//@//@ [A114] 2015-01-22 変更(三並) start
//@//@			if( free_page_num > 0)
//@			if( dispsts.meter.lcd.disp_num > 0)
//@//@ [A114] 2015-01-22 変更(三並) end
//@			{
//@				//////前ページへ移動
//@//@ [A114] 2015-01-22 変更(三並) start
//@//@				free_page_num--;
//@				dispsts.meter.lcd.disp_num--;
//@//@ [A114] 2015-01-22 変更(三並) end
//@			}
//@			/////【その他】
//@			else
//@			{
//@				//////(FREE画面の最大ページ数-1)へ移動
//@//@ [A114] 2015-01-22 変更(三並) start
//@//@				free_page_num = (MAX_FREE_PAGE-1);
//@				dispsts.meter.lcd.disp_num = (MAX_FREE_PAGE-1);
//@//@ [A114] 2015-01-22 変更(三並) end
//@			}
//@			break;
//@		//// 下ボタン	
//@		case SW_DOWN:	
//@			/////【FREE画面でのページ位置が(FREE画面の最大ページ数-1)未満】
//@//@ [A114] 2015-01-22 変更(三並) start
//@//@			if( free_page_num < (MAX_FREE_PAGE-1))
//@			if( dispsts.meter.lcd.disp_num < (MAX_FREE_PAGE-1))
//@//@ [A114] 2015-01-22 変更(三並) end
//@			{
//@				//////次ページへ移動
//@//@ [A114] 2015-01-22 変更(三並) start
//@//@				free_page_num++;
//@				dispsts.meter.lcd.disp_num++;
//@//@ [A114] 2015-01-22 変更(三並) end
//@			}
//@			/////【その他】
//@			else
//@			{
//@				//////ページ位置を最初に戻す
//@//@ [A114] 2015-01-22 変更(三並) start
//@//@				free_page_num = 0;
//@				dispsts.meter.lcd.disp_num = 0;
//@//@ [A114] 2015-01-22 変更(三並) end
//@			}
//@			break;
//@		//// 項目ボタン
//@		case SW_ITEM:	
//@			//////計測値種別番号(バックアップ)に計測種別番号を格納
//@			backup_meter_num = dispsts.meter.lcd.meter_num;
//@			//////画面番号(バックアップ)に画面番号を格納
//@			backup_disp_num = dispsts.meter.lcd.disp_num;
//@			/////【ITEM変更用リスト設定関数(A.33)を実行する】
//@			if(set_itemtbl())
//@			{
//@				//////ITEMセレクト画面へ		
//@				dispsts.meter.lcd.meter_num = DISP_ITEMSEL;
//@				//////サブNoはなしとする。
//@				dispsts.meter.lcd.disp_num = 0;
//@			}
//@			break;
//@		//// 相ボタン または
//@		case SW_PHASE:	
//@		//// 値ボタン または
//@		case SW_VALUE:	
//@		//// 確定ボタン または
//@		case SW_ENTER:	
//@		//// その他の時
//@		default:
//@			//無処理
//@			break;
//@	}
//@}
//@ [D025] 2016-06-09 削除(香川)end
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: スイッチ操作（計測画面共通）								
  ﾓｼﾞｭｰﾙ番号	: 1.1.4.37													
  機能 			: 各種表示における共通のスイッチ操作を行う。				
  呼出し		: void cntrl_sw_measure(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void cntrl_sw_measure(void)
{
	
	uchar itemNo = 0;			///ローカルデータ：アイテムナンバー
	
	///【計測値種別番号が高調波電流（含有率）以上】
	if(dispsts.meter.lcd.meter_num >= DISP_HI_2)
	{
		////アイテムナンバーに(計測値種別番号-2)を格納
		itemNo = dispsts.meter.lcd.meter_num-2;
	}
	///【計測値種別番号(バックアップ)が 高調波電流（最大値）（デマンド値）の場合】
	else if((dispsts.meter.lcd.meter_num == DISP_HI_MAX) || (dispsts.meter.lcd.meter_num == DISP_HI_DEMD))
	{
		////アイテムナンバーに高調波電流を格納
		itemNo = ITEM_HI_A;
	}
	///【その他】
	else
	{
		////アイテムナンバーに(計測値種別番号)を格納
		itemNo = dispsts.meter.lcd.meter_num;
	}
	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// 項目ボタン
		case SW_ITEM:	
			/////計測値種別番号(バックアップ)に計測種別番号を格納
	        backup_meter_num = dispsts.meter.lcd.meter_num;
	        /////画面番号(バックアップ)に画面番号を格納
	        backup_disp_num = dispsts.meter.lcd.disp_num;
			/////【ITEM変更用リスト設定関数(A.33)を実行する】
			if(set_itemtbl())
			{
//@ [D001] 2016-06-08 追加(香川)start
				///// 【ITEM選択中の場合】
				if (measure_guide_status == MEASURE_GUIDE_ITEM)
				{
//@ [D001] 2016-06-08 追加(香川)end
					/////// ITEMセレクト画面へ
					dispsts.meter.lcd.meter_num = DISP_ITEMSEL;
					/////// サブNoはなしとする。
					dispsts.meter.lcd.disp_num = 0;
					/////// 点灯中フラグをOFF
					dispcnt.blink_cnt = OFF;
//@ [D001] 2016-06-08 追加(香川)start
				}
//@ [D001] 2016-06-08 追加(香川)end
			}
			break;
		//// 相ボタン
		case SW_PHASE:	
			/////計測値種別番号(バックアップ)に計測種別番号を格納
	        backup_meter_num = dispsts.meter.lcd.meter_num;
			/////画面番号(バックアップ)に画面番号を格納
	        backup_disp_num = dispsts.meter.lcd.disp_num;	
	        /////【PHASE変更用リスト設定関数(A.34)を実行すること】
			if(set_phasetbl(itemNo))
			{
//@ [D001] 2016-06-08 追加(香川)start
				///// 【PHASE選択中の場合】
				if (measure_guide_status == MEASURE_GUIDE_PHASE)
				{
//@ [D001] 2016-06-08 追加(香川)end
					/////// PHASEセレクト画面へ
					dispsts.meter.lcd.meter_num = DISP_PHASESEL;
					/////// サブNoはなしとする。
					dispsts.meter.lcd.disp_num = 0;
					/////// 点灯中フラグをOFF
					dispcnt.blink_cnt = OFF;
//@ [D001] 2016-06-08 追加(香川)start
				}
//@ [D001] 2016-06-08 追加(香川)end
			}
			break;
		//// 値ボタン
		case SW_VALUE:
			/////計測値種別番号(バックアップ)に計測種別番号を格納	
	        backup_meter_num = dispsts.meter.lcd.meter_num;	
	        /////画面番号(バックアップ)に画面番号を格納		
	        backup_disp_num = dispsts.meter.lcd.disp_num;	
	        /////【VALUE変更用リスト設定関数(A.35)を実行すること】
			if(set_valuetbl(itemNo))
			{
//@ [D001] 2016-06-08 追加(香川)start
				///// 【VALUE選択中の場合】
				if (measure_guide_status == MEASURE_GUIDE_VALUE)
				{
//@ [D001] 2016-06-08 追加(香川)end
					/////// VALUEセレクト画面へ
					dispsts.meter.lcd.meter_num = DISP_VALUESEL;
					/////// サブNoはなしとする。
					dispsts.meter.lcd.disp_num = 0;
					/////// 点灯中フラグをOFF
					dispcnt.blink_cnt = OFF;
//@ [D001] 2016-06-08 追加(香川)start
				}
//@ [D001] 2016-06-08 追加(香川)end
			}
			break;
		//// メニューボタン
		case SW_MENU:	
			/////メインメニューへ
//@ [D001] 2016-06-08 追加(香川)start
			///// 選択項目を保護特性に設定する
			dispsts.meter.lcd.main_menu = MENU1_PROECT;
//@ [D001] 2016-06-08 追加(香川)end
			/////計測値表示有無をOFF
			dispsts.meter.lcd.disp_on_off = OFF;
			///// 点灯中フラグをOFF
			dispcnt.blink_cnt = OFF;
//@ [D001] 2016-06-08 削除(香川)start
//@//@ [B040] 2015-02-13 追加(三並)start
//@			///// リクエスト情報(EEPROM書込み要求)をON
//@			req_inf.request.eeprom_write = ON;
//@			///// リクエスト情報(EEPROM読書き項目)を表示状態記憶に設定
//@			req_inf.req_detail.eeprom_rw = EEP_DISPSTS;
//@//@ [B040] 2015-02-13 追加(三並)end
//@ [D001] 2016-06-08 削除(香川)end
			break;
		//// 上ボタン または
		case SW_UP:	
		//// 下ボタン の時
		case SW_DOWN:	
//@ [D001] 2016-07-08 変更(三並)start
//@			/////【計測値種別番号がトリップ画面】
//@			if(dispsts.meter.lcd.meter_num == DISP_TRIP)
//@			{
//@				//////計測値種別番号にアラーム画面を格納
//@				dispsts.meter.lcd.meter_num = DISP_AL;
//@			}
//@			/////【計測値種別番号がアラーム画面】
//@			else if(dispsts.meter.lcd.meter_num == DISP_AL)
//@			{
//@				//////計測値種別番号にアラーム画面を格納
//@				dispsts.meter.lcd.meter_num = DISP_TRIP;
//@			}
			//※選択項目の切替は2項目以上ある時に有効とする。
			/////【 メニュー表示用アイテム数が2以上の場合】
			if( com_menu_tblcnt >= 2 )
			{
				////// 計測値種別番号(バックアップ)に計測種別番号を格納
			    backup_meter_num = dispsts.meter.lcd.meter_num;
			    ////// 画面番号(バックアップ)に画面番号を格納
			    backup_disp_num = dispsts.meter.lcd.disp_num;
				////// メニューフォーカス制御共通処理<1.1.4.38>を呼び出しリスト制御を行う。
				cntrl_sw_com();
				////// 計測画面情報の更新を行う
				update_meter_info();
			}
			/////【 メニュー表示用アイテム数が1以下の場合】
			else
			{
				//////切替項目が無いため無処理とする。
			}
//@ [D001] 2016-07-08 変更(三並)end
			break;
		//// 確定ボタン または
		case SW_ENTER:
		////その他 の時	
		default:
			//無処理
			break;
	}
}

//@ [B021] 2015-02-18 追加(三並)start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: メニューフォーカス制御共通処理							
  ﾓｼﾞｭｰﾙ番号	: 1.1.4.38													
  機能 			: 各種表示における共通のスイッチ操作を行う。				
  呼出し		: void cntrl_sw_com(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: リスト制御をcom_menu_fpos及びcom_menu_tblcntで			
  				  行っている場合のスイッチ操作SW_UPとSW_DOWNを共通化		
  				  SW_UPとSW_DOWN以外はSW_MENU押下として計測画面に戻る		
 ****************************************************************************/
void cntrl_sw_com(void)
{
//@ [D001] 2016-07-08 追加(三並)start
	uchar itemNo = 0;			///ローカルデータ：アイテムナンバー
//@ [D001] 2016-07-08 追加(三並)end
	/// 【上ボタンの場合】
	if( sw_data == SW_UP )
	{
		////【メニュー表示用フォーカス位置が0以上】
		if( com_menu_fpos > 0)
		{
			/////メニュー表示用フォーカス位置を1つ下げる
			com_menu_fpos--;
		}
		//// 【メニュー表示用フォーカス位置が0の場合】
		else
		{
			///// メニュー表示用フォーカス位置を最後に設定する。
			com_menu_fpos = (com_menu_tblcnt-1);
		}
	}
	/// 【下ボタンの場合】
	else if( sw_data == SW_DOWN )
	{
		////【メニュー表示用フォーカス位置が(メニュー表示用アイテム数-1)未満】
		if( com_menu_fpos < (com_menu_tblcnt-1) )
		{
			/////メニュー表示用フォーカス位置を1つあげる
			com_menu_fpos++;
		}
		//// 【メニュー表示用フォーカス位置が最後の場合】
		else
		{
			///// メニュー表示用フォーカス位置を先頭に設定する。
			com_menu_fpos = 0;
			///// 表示開始位置を0
			com_menu_viewpos = 0;
		}
	}
	///【その他】メニュー押下の処理を行う。
	else
	{
		//// 計測値種別番号（表示画面番号）に計測値種別番号(バックアップ)を格納
		dispsts.meter.lcd.meter_num = backup_meter_num;
		//// 画面番号に画面番号(バックアップ)を格納
		dispsts.meter.lcd.disp_num = backup_disp_num;
//@ [D001] 2016-07-08 追加(三並)start
		//※リスト画面からキャンセルされた時に、フォーカス位置が合わないので、リスト再構築する。
		//※設定時はその位置で問題ない
		///【計測値種別番号が高調波電流（含有率）以上】
		if(dispsts.meter.lcd.meter_num >= DISP_HI_2)
		{
			////アイテムナンバーに(計測値種別番号-2)を格納
			itemNo = dispsts.meter.lcd.meter_num-2;
		}
		///【計測値種別番号(バックアップ)が 高調波電流（最大値）（デマンド値）の場合】
		else if((dispsts.meter.lcd.meter_num == DISP_HI_MAX) || (dispsts.meter.lcd.meter_num == DISP_HI_DEMD))
		{
			////アイテムナンバーに高調波電流を格納
			itemNo = ITEM_HI_A;
		}
		///【その他】
		else
		{
			////アイテムナンバーに(計測値種別番号)を格納
			itemNo = dispsts.meter.lcd.meter_num;
		}

		////【ガイドのフォーカス位置】
		switch(measure_guide_status)
		{
			//// ITEM選択中
			case MEASURE_GUIDE_ITEM:
				///// ITEM変更用リスト設定関数を実行する
				set_itemtbl();
				break;
			//// PHASE選択中
			case MEASURE_GUIDE_PHASE:
				///// PHASE変更用リスト設定関数を実行する
				set_phasetbl(itemNo);
				break;
			//// VALUE選択中
			case MEASURE_GUIDE_VALUE:
				///// VALUE変更用リスト設定関数を実行する
				set_valuetbl(itemNo);
				break;
			////その他
			default:
				///// 無処理で終了
				break;
		}
//@ [D001] 2016-07-08 追加(三並)end
	}
}
//@ [B021] 2015-02-18 追加(三並)end
//@ [D001] 2016-06-08 追加(香川)start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 計測画面情報更新処理（計測画面共通）						
  ﾓｼﾞｭｰﾙ番号	: 1.1.4.39													
  機能 			: 計測画面における計測値種別番号、画面番号の更新処理を行う。
  呼出し		: void update_meter_info(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: 各表示項目移動時はリスト表示時と同じ仮想リストを使用してい
  				: るので、各リスト表示時のENTER押下(スイッチデータ)処理を呼出
  				: 計測画面情報を更新する。
 ****************************************************************************/
void update_meter_info( void )
{
	ushort	us_sw_data_bk;				///ローカルデータ：スイッチデータ退避用

	///スイッチデータ退避用にスイッチデータを退避する。
	us_sw_data_bk = sw_data;

	///スイッチデータをENTER押下に変更する。
	sw_data = SW_ENTER;

	///【計測画面用ガイド選択状態チェック】
	switch(measure_guide_status)
	{
		//// ITEM選択中
		case MEASURE_GUIDE_ITEM:
			///// スイッチ操作（ITEMセレクト）処理をENTER押下(スイッチデータ)で呼出
			cntrl_sw_item_sel();
			break;
		//// PHASE選択中
		case MEASURE_GUIDE_PHASE:
			///// スイッチ操作（PHASEセレクト）処理をENTER押下(スイッチデータ)で呼出
			cntrl_sw_phase_sel();
			break;
		//// VALUE選択中
		case MEASURE_GUIDE_VALUE:
			///// スイッチ操作（VALUEセレクト）処理をENTER押下(スイッチデータ)で呼出
			cntrl_sw_value_sel();
			break;
		////その他
		default:
			///// 無処理で終了
			break;
	}
	///スイッチデータ退避用をスイッチデータに戻す。
	sw_data = us_sw_data_bk;

}
//@ [D001] 2016-06-08 追加(香川)end
