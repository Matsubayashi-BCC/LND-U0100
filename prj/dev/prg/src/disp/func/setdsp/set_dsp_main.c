/****************************************************************/
/*																*/
/*	機種名		：電子式遮断器用MDU「計測表示ユニット」部		*/
/*				：												*/
/*	ファイル名	：set_dsp_main.c								*/
/*	処理名		：設定表示プログラム(メイン部)					*/
/*	※本ファイルについて										*/
/*	※主に各機能のメニュー表示までの階層処理を行う。			*/
/*	※尚、各設定の共通処理はここで行うこととする。				*/
/*																*/
/*	作成日		：2015-02-09 三並								*/
/*																*/
/*	改定[-]		：2015-02-09 三並		 						*/
/*	改定[A]		：2015-02-09 三並,壬生	 						*/
/*	改定[B]		：2015-02-20 三並								*/
/*	改定[D]		：2016-06-14 香川								*/
/*																*/
/*																*/
/****************************************************************/
/********************************************************************/
/*	＜改定履歴＞													*/
/*	[-]：シス仕(LND-B1016、LND-B1016-A)対応							*/
/*	[-90] 流用元からの変更(I2C通信)									*/
/*																	*/
/*	<組合わせ試験不具合による改定>									*/
/*	[A]：シス仕(LND-B1016-A)、外仕(LND-E1017-A)対応					*/
/*	[A110] リセット画面変数初期化不具合修正							*/
/*		   [障害通知書番号：NS00222]								*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[B]：シス仕(LND-B1016-B)対応									*/
/*	[B021] : 表示サイクリック(スクロール)対応						*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[D]：シス仕(LND-B1016-D)対応									*/
/*	[D003] ：メインメニュー画面等の設定画面にて						*/
/*			 MENU長押し(2秒)すると計測画面に移行する処理の追加		*/
/*	[D017] ：ﾒﾆｭｰ等のﾘｽﾄ表示の際に、1 頁で表示できる項目数を変更	*/
/*	[D033] ：警報バックライト設定を追加によるリスト表示初期化追加	*/
/*	[D099] ：遮断器種別がNF時、漏洩電流画面を非表示に変更			*/
/*																	*/
/********************************************************************/

#define		__SETDSP_MAIN__
/********************************************************************/
/*                  インクルードファイル部                        	*/
/********************************************************************/
#include	"set_dsp.h"

/********************************************************************/
/*      			外部関数宣言部                                  */
/********************************************************************/
//@[-90] 2014-10-24 追加(吉川) start
extern	char 	i2c_com(void);						// I2C通信プログラム					<1.1>
//@[-90] 2014-10-24 追加(吉川) end
//@ [D003] 2016-06-21 追加(香川)start
extern	void	init_meterdsp(uchar powerupflg);	// 計測画面初期化関数					<A.45>
//@ [D003] 2016-06-21 追加(香川)end
//@ [D099] 2016-06-27 追加(香川)start
extern	void	set_itemtbl_ITEMS(void);			// ITEMS用メニュー表示テーブル設定関数	<1.1.3.7.29>
//@ [D099] 2016-06-27 追加(香川)end

/********************************************************************/
/*                  内部関数宣言部  （プロトタイプ宣言）            */
/********************************************************************/
		void	set_dsp(void);						// 設定表示プログラム					<1.1>
static	void	set_setting_dsp(void);				// 設定表示								<1.1.3>
static	void	set_setting_menu_dsp(void);			// 設定メニュー表示						<1.1.3.1>
		void	ini_set_dsp(void);					// 設定表示イニシャル					<1.2>

//【共通関数】
													// キー操作(2者択一)					<A.1>
void	set_key_alternative(ulong* sel_data, uchar* now_dsp, uchar* child_dsp);
void	set_key_permit(uchar dsprank);				// キー操作(変更許可)					<A.2>
void	set_key_set_permit(uchar dsprank);			// キー操作(変更許可(設定用))			<A.3>
													// キー操作(データステップ1)			<A.4>
void	set_key_1step(uchar* now_dsp, uchar* child_dsp, ulong* updata,
							 	ulong dwnlimit, ulong uplimit, ulong dwnlimit_set,
							 	ulong uplimit_set);
													// キー操作(メニュー)					<A.5>
void	set_key_menu(uchar* now_dsp, uchar* child_dsp,
								uchar dwnlimit, uchar uplimit,
								uchar dwnlimit_set, uchar uplimit_set);
													// キー操作(データステップ1(UP/DWN逆))	<A.6>
void	set_key_1step_rev(uchar* now_dsp, uchar* child_dsp, ulong* updata,
								ulong dwnlimit, ulong uplimit, ulong dwnlimit_set,
								ulong uplimit_set);
													//キー操作(データインクリメント)	<A.7>
void	__updata_increment(ulong* updata,ulong uplimit,ulong uplimit_set);
													//キー操作(データデクリメント)	<A.8>
void	__updata_decrement(ulong* updata,ulong dwnlimit,ulong dwnlimit_set);
													// 表示数値セット	<A.9>
void	set_val(const NUM_DSP_TBL* NumTbl,uchar Tblpos,uchar pos,long val,uchar image);
//@ [D017] 2016-07-11 追加(三並)start
													// プルダウンメニューリスト再構築処理	<A.10>
uchar	pdmenu_renew_list( uchar list_sel, 	uchar list_max_cnt, uchar disp_max_cnt, uchar *list_pos, uchar *list_cnt, uchar *list_cursor );
//@ [D017] 2016-07-11 追加(三並)end
/********************************************************************/
/*					テーブル宣言部									*/
/********************************************************************/

//////////////////////////
// 設定メニュー画面
//////////////////////////
//----------------------
// タイトル
//----------------------
//----------------------
// 【MENU-4】
//----------------------
#define		SET_MENU4_BRKR_NUM			(7)
#define		SET_MENU4_NOT_BRKR_NUM		(3)
static const uchar *menu4_tbl[SET_MENU4_BRKR_NUM] = {
	//	項目表示
	SET_S_C_MEASURE,				// " Measure"
	SET_S_C_ALARM,					// " Alarm"
	SET_S_C_LCD,					// " LCD"
	SET_S_C_DATE,					// " Date"
	SET_S_C_EPEQ,					// " EP/EQ"
	SET_S_C_ISEL,					// " ITEM_S"
	SET_S_C_FSEL					// " FREE_S"
};
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 設定表示プログラム										
  ﾓｼﾞｭｰﾙ番号	: 1.1														
  機能 			: 設定時の表示を行う。										
  呼出し		: void set_dsp(void)										
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_dsp(void)
{
	ushort			tim_read;		///ローカルデータ：タイマリード

	/// 【事故情報発生表示中または警報情報発生表示中の場合】
	if ((ON == dispcnt.tr_disp) || (ON == dispcnt.al_disp))
	{
		////関数を終了する
		////return
		return;
	}

	///	【メインメニュー画面操作時】
	if (ON == dispsts.meter.main_work)
	{
		////関数を終了する
		////return
		return;
	}

	/// 【デモ画面非表示でない場合】
	if (demo_inf.dsp_data.dsp != DEMODSP_NONE)
	{
		//// デモ表示(1.1.4)を実行する
		set_demo_dsp();
	}
	///【その他】
	else
	{
		//// 汎用タイマリード(1ms毎)<LIB.3>を実行する
		tim_read = LIB_com_tim_read_1ms(D_TIM_1MS_NOW_SETTING);
		//// 【設定変更ありかつ"Now Setting"画面表示中】
		if ((ON == d_set_req.etr_req) || (ON == d_set_req.mdu_req) || (TIME_UP < tim_read))
		{
			///// 処理中画面表示(Z.106)を実行する
			lcd_disp_setting();
		}
		////【その他】
		else
		{
//@ [D003] 2016-06-13 追加(香川)start
			///// 【計測画面以外、メインメニュー画面以外の各個別設定画面の場合】
			if (((dispsts.meter.lcd.disp_on_off == OFF) && (dispsts.lcdset[SET_DSP_LEVEL0] != OFF))
			&& ((dispsts.meter.lcd.main_menu >= MENU1_PROECT) && (dispsts.meter.lcd.main_menu <= MENU1_INFO)))
			{
				////// 【メニュースイッチを2秒長押しされた場合】
				if (LIB_chk_switch_push(SW_MENU, SW_TIMER_2S) == SW_PUSH_LONG)	////// スイッチ押下チェック処理	<LIB.SW.4>
				{
					////// 計測画面に遷移する
					////// 表示状態(計測値表示(メインメニュー画面操作有無)) を操作あり
					dispsts.meter.main_work = ON;
					////// 計測画面初期化関数	<A.45>
					init_meterdsp(OFF);
					////// 計測値表示以外を0(非表示)にする
					memset(dispsts.lcdset,0,sizeof(dispsts.lcdset));
//@ [D003] 2016-08-01 追加(香川) start
					////// 【バックアップ用フラグをONの場合】
					if (set_lcd_data_bak.bk_flg == ON)
					{
						/////// 各LCD設定値を変更前に戻す
						/////// バックアップ用フラグをOFF
						set_lcd_data_bak.bk_flg = OFF;
						/////// コントラスト調整値
						lcd_set.lcd1.contrast = set_lcd_data_bak.contrast;
						/////// バックライト点灯方式
						lcd_set.lcd1.lcdbl = set_lcd_data_bak.lcdbl;
						/////// 白色LED輝度調整値
						lcd_set.lcd2.br_w = set_lcd_data_bak.br_w;
						/////// 赤色LED輝度調整値
						lcd_set.lcd2.br_r = set_lcd_data_bak.br_r;
						/////// 赤色LED設定用フラグ
						lcd_set.lcd2.r_setflg = OFF;
						/////// バックライト点灯を再設定する必要があるので、要求フラグをONにする。
						dispcnt.backled_w_req_flg = ON;
					}
//@ [D003] 2016-08-01 追加(香川) end
//@ [D017] 2016-08-09 追加(三並)start
					////// 設定メニューリストの表示開始位置を先頭(0)にする。
					set_disp_l_pos = 0;
//@ [D017] 2016-08-09 追加(三並)end
					////// return
					return;
				}
			}
//@ [D003] 2016-06-13 追加(香川)end
			/////【メインメニューチェック】
			switch(dispsts.meter.lcd.main_menu)
			{
				////// 保護特性表示
				case (uchar)MENU1_PROECT:
					/////// 保護特性表示(1.1.1)を実行する
					set_protect_dsp();
					break;
				////// リセット
				case (uchar)MENU1_RESET:
//@[A110]2015-01-14 変更(壬生) start
//@					/////// リセット許可表示(1.1.2.3)を実行する
//@					set_reset_permit_dsp();
					/////// リセット表示(1.1.2.3.1)を実行する
					set_reset_dsp();
//@[A110]2015-01-14 変更(壬生) end
					break;
				////// 設定
				case (uchar)MENU1_SET:
					/////// 設定表示(1.1.3)を実行する
					set_setting_dsp();
					break;
				////// イレース
				case (uchar)MENU1_ERASE:
					/////// イレース表示(1.1.2.2)を実行する
					set_erase_dsp();
					break;
				////// インフォメーション
				case (uchar)MENU1_INFO:
					/////// インフォメーション表示(1.1.2.4)を実行する
					set_info_dsp();
					break;
				//////その他
				default :
					break;
			}
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 設定表示													
  ﾓｼﾞｭｰﾙ番号	: 1.1.3														
  機能 			: 各設定項目の表示および設定を行う。						
  呼出し		: void set_setting_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_setting_dsp(void)
{
	/// 【計測値表示以外[1]が0(非表示)の場合】
	if (OFF == dispsts.lcdset[SET_DSP_LEVEL1])
	{
		//// 設定メニュー表示(1.1.3.1)を実行する
		set_setting_menu_dsp();
	}
	///【その他】
	else
	{
		////【計測値表示以外[0階層]チェック】
		switch(dispsts.lcdset[SET_DSP_LEVEL0])
		{
			///// Measure
			case (uchar)SET_MENU_SET_MEASURE:
				// Measure表示(1.1.3.2)を実行する
				set_measure_dsp();
				break;
			///// Alarm
			case (uchar)SET_MENU_SET_ALARM:
				// Alarm表示(1.1.3.3)を実行する
				set_alarm_dsp();
				break;
			///// LCD
			case (uchar)SET_MENU_SET_LCD:
				// LCD表示(1.1.3.4)を実行する
				set_lcd_dsp();
				break;
			///// Date
			case (uchar)SET_MENU_SET_DATE:
				// Date表示(1.1.3.5)を実行する
				set_date_dsp();
				break;
			///// EP/EQ
			case (uchar)SET_MENU_SET_EPEQ:
				// EP/EQ表示(1.1.3.6)を実行する
				set_epeq_dsp();
				break;
			///// ITEM_S
			case (uchar)SET_MENU_SET_ISEL:
				// ITEM_S表示(1.1.3.7)を実行する
				set_item_dsp();
				break;
			///// FREE_S
			case (uchar)SET_MENU_SET_FSEL:
				// FREE_S表示(1.1.3.8)を実行する
				set_free_dsp();
				break;
			////その他
			default :
				// 未処理
				break;
			}
//@[-90] 2014-10-24 追加(三並) start
			/////【EEPROM書込み要求がある場合】
			if( req_inf.request.eeprom_write == ON)
			{
				////// I2C通信プログラム(B.1)を実行する
				i2c_com();
//@ [D003] 2016-08-01 追加(香川) start
				////// バックアップフラグをOFF
				set_lcd_data_bak.bk_flg = OFF;
//@ [D003] 2016-08-01 追加(香川) end
			}
//@[-90] 2014-10-24 追加(三並) end
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 設定メニュー表示											
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.1													
  機能 			: 設定メニューの表示を行う。								
  呼出し		: void set_setting_menu_dsp(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_setting_menu_dsp(void)
{
//@ [D017] 2016-06-24 変更(香川)start
//@	int					menuNum;		///ローカルデータ： メニュー数
	uchar				menuNum;		///ローカルデータ： メニュー数
	uchar				list_max_cnt = 0;	///ローカルデータ：リスト表示数(初期値0)
	uchar				work = 0;		///ローカルデータ：表示上のフォーカス位置(初期値：0)
	uchar				cursor = 0;		///ローカルデータ：オプション(初期値0)
//@ [D017] 2016-06-24 変更(香川)end

	/// 【非表示の場合は未処理】
	if (SET_MENU_NOTHING == dispsts.lcdset[SET_DSP_LEVEL0])
	{
		////関数を終了する
		////return
		return;
	}
	///メニュー数に7を格納
	menuNum = SET_MENU4_BRKR_NUM;
	///【機種が MDUブレーカ(M)以外】
	if (MDU_BRKR != d_set_mon.etr.etr1.utype)
	{
		////Measure,Alarm,LCDのみ表示
		////メニュー数に3を格納
		menuNum = SET_MENU4_NOT_BRKR_NUM;
	}

	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x01,SET_S_C_SET,NULL,NULL);

//@ [D017] 2016-06-24 追加(香川)start
	////計測メニューでリスト表示できる数を代入
	list_max_cnt = menuNum;
	/// 【LCD表示方向：横方向】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////計測メニューでリスト表示できる数(6)を代入
		list_max_cnt = LCD_PDMENU_MAX_CNT_H;
	}
	/// プルダウンメニューリスト再構築処理を実行し、プルダウンメニュー表示要素を更新する。
	work = pdmenu_renew_list( (dispsts.lcdset[SET_DSP_LEVEL0]-1),	//選択位置(全リストからのリスト位置)
							  list_max_cnt,							//全リストの最大数
							  menuNum,								//リスト表示(画面内)の最大数
							  &set_disp_l_pos,						//リスト表示開始位置
							  &menuNum,								//リスト表示数
							  &cursor								//カーソルの表示状態
							);
//@ [D017] 2016-06-24 追加(香川)end

	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
//@ [D017] 2016-06-24 変更(香川)start
//@		lcd_disp_pdmenu( 0, 5, &menu4_tbl[0], menuNum, dispsts.lcdset[SET_DSP_LEVEL0]-1, NULL, lcd_set.lcd1.directin, 0);
		lcd_disp_pdmenu( 0, 5, &menu4_tbl[set_disp_l_pos], menuNum, work, NULL, lcd_set.lcd1.directin, cursor);
//@ [D017] 2016-06-24 変更(香川)end
	}
	///【その他】
	else
	{
		////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
//@ [D017] 2016-06-24 変更(香川)start
//@		lcd_disp_pdmenu( 6, 2, &menu4_tbl[0], menuNum, dispsts.lcdset[SET_DSP_LEVEL0]-1, NULL, lcd_set.lcd1.directin, 0);
		lcd_disp_pdmenu( 6, 2, &menu4_tbl[set_disp_l_pos], menuNum, work, NULL, lcd_set.lcd1.directin, cursor);
//@ [D017] 2016-06-24 変更(香川)end
	}

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	/// 【用途種別がMDUブレーカの場合】
	if (MDU_BRKR == d_set_mon.etr.etr1.utype)
	{
		//// キー操作(メニュー)(A.7)を実行する
		set_key_menu(&dispsts.lcdset[SET_DSP_LEVEL0],
					 &dispsts.lcdset[SET_DSP_LEVEL1],
//@[B021] 2015-02-19 壬生(変更) start
//@					 SET_MENU_SET_MEASURE, SET_MENU_SET_FSEL,
//@					 SET_MENU_SET_MEASURE, SET_MENU_SET_FSEL);
					 SET_MENU_SET_MEASURE, SET_MENU_SET_FSEL,
					 SET_MENU_SET_FSEL, SET_MENU_SET_MEASURE);
//@[B021] 2015-02-19 壬生(変更) end

		////【エンターが押された場合】
		if (SW_ENTER == sw_data)
		{
			/////押された位置によってそれぞれの関数を呼び出す
			/////【計測値表示以外[0階層]チェック】
			switch(dispsts.lcdset[SET_DSP_LEVEL0]-1)
			{
			/////3番目：Date
			case 3:
				///// 現在時刻をワークに取り出す
				memcpy((uchar*)&set_mod_time, (uchar*)&d_meter.mdu.time_data, (uchar)sizeof(TIME_DATA));
				/////設定値変更用時刻(秒)を0クリア
				set_mod_time.sec = 0x00;
				break;
			/////5番目：ITEM_S
			case 5:
//@ [D099] 2016-06-27 追加(香川)start
				////フォーカス位置を0クリア
				F_pos = 0;
				///// ITEMS用にメニュー表示テーブルを設定する
				set_itemtbl_ITEMS();
				break;
//@ [D099] 2016-06-27 追加(香川)end
			/////6番目：FREE_S
			case 6:
				////フォーカス位置を0クリア
				F_pos = 0;
				break;
			/////その他
			default:
				//////無処理
				break;
			}
		}
	}
	///【その他】
	else
	{
		//// キー操作(メニュー)(A.7)を実行する
		set_key_menu(&dispsts.lcdset[SET_DSP_LEVEL0],
					 &dispsts.lcdset[SET_DSP_LEVEL1],
//@[B021] 2015-02-19 壬生(変更) start
//@					 SET_MENU_SET_MEASURE, SET_MENU_SET_LCD,
//@					 SET_MENU_SET_MEASURE, SET_MENU_SET_LCD);
					 SET_MENU_SET_MEASURE, SET_MENU_SET_LCD,
					 SET_MENU_SET_LCD, SET_MENU_SET_MEASURE);
//@[B021] 2015-02-19 壬生(変更) end
	}
//@ [D033] 2016-08-09 追加(三並)start
	///【エンターが押された場合】
	if ( SW_ENTER == sw_data )
	{
		////【選択された項目が、LCD設定の場合】
		if ( dispsts.lcdset[SET_DSP_LEVEL0] == SET_MENU_SET_LCD )
		{
			/////フォーカス位置を0クリア
			F_pos = 0;
		}
		////【その他】
		else
		{
			/////無処理
		}
	}
//@ [D017] 2016-08-09 追加(三並)start
	///【メニューボタンが押された場合】
	else if ( SW_MENU == sw_data )
	{
		//// 設定メニューリストの表示開始位置を先頭(0)にする。
		set_disp_l_pos = 0;
	}
//@ [D017] 2016-08-09 追加(三並)end
	///【その他】
	else
	{
		////無処理
	}
//@ [D033] 2016-08-09 追加(三並)end
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 設定表示イニシャル										
  ﾓｼﾞｭｰﾙ番号	: 1.2														
  機能 			: 共通データの初期化を行う。								
  呼出し		: void ini_set_dsp(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	ini_set_dsp(void)
{
	/// モジュール間共通データを初期化
	///設定変更用ワークを0クリア
	memset((uchar*)set_mod_work, 0, sizeof(set_mod_work));
	/// 設定値変更用時刻を0クリア
	memset((uchar*)&set_mod_time, 0, sizeof(set_mod_time));
	///EP/EQ設定値変更用ワークを0クリア
	memset((uchar*)set_epeq_mod_work, 0, sizeof(set_epeq_mod_work));
	///設定変更桁を0クリア
	set_chg_figure = 0;
	///変更選択状態をNOにする
	set_chg_sts = NO;
//@ [D003] 2016-08-01 追加(香川) start
	/// LCD設定値(バックアップ)を0クリア
	memset((uchar*)&set_lcd_data_bak, 0, sizeof(set_lcd_data_bak));
//@ [D003] 2016-08-01 追加(香川) end
//@ [D017] 2016-08-09 追加(三並)start
	///設定メニューリストの表示開始位置を先頭(0)にする。
	set_disp_l_pos = 0;
//@ [D017] 2016-08-09 追加(三並)end

}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: キー操作(2者択一)											
  ﾓｼﾞｭｰﾙ番号	: A.1														
  機能 			: 2者択一画面でのキー操作による処理を行う。					
  呼出し		: void set_key_alternative(ulong* sel_data,					
 				:						 uchar* now_dsp, uchar* child_dsp)	
  引数			: 選択データ												
 				: 現画面表示状態											
 					・OFF	: 非表示										
 					・ON	: 表示											
 				: 子画面表示状態											
 					・OFF	: 非表示										
 					・ON	: 表示											
  戻り値		: なし														
  備考			:															
 ****************************************************************************/
void	set_key_alternative(
ulong* sel_data, 					//選択データ
uchar* now_dsp, 					//現画面表示状態
uchar* child_dsp					//子画面表示状態
)
{
	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// Up または
		case (ushort)SW_UP:
		//// Down の時
		case (ushort)SW_DOWN:
			///// 選択データを反転する
			/////【選択データがONの場合】
			if (ON == *sel_data)
			{
				//////選択データをOFFにする
				*sel_data = OFF;
			}
			/////【その他】
			else
			{
				//////選択データをONにする
				*sel_data = ON;
			}
			break;
		//// メニューボタン
		case (ushort)SW_MENU:
			///// 現画面表示状態を非表示
			*now_dsp = OFF;
			break;
		//// Enter
		case (ushort)SW_ENTER:
			///// 子画面表示状態を表示
			*child_dsp = ON;
			break;
		////その他
		default:
			///// 未処理
			break;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: キー操作(変更許可)										
  ﾓｼﾞｭｰﾙ番号	: A.2														
  機能 			: 変更許可画面でのキー操作による処理を行う。				
  呼出し		: void set_key_permit(uchar dsprank)						
  引数			: 計測値表示以外の配列ポインタ								
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_key_permit(
uchar dsprank				//計測値表示以外の配列ポインタ
)
{
	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// Up または
		case (ushort)SW_UP:
		//// Down の時
		case (ushort)SW_DOWN:
			///// 変更選択状態を反転する
			/////【変更選択状態がNOの場合】
			if (NO == set_chg_sts)
			{
				//////変更選択状態をYESにする
				set_chg_sts = YES;
			}
			/////【その他】
			else
			{
				//////変更選択状態をNOにする
				set_chg_sts = NO;
			}
			break;
		//// Enter
		case (ushort)SW_ENTER:
			///// 表示状態(計測値表示以外[1～6])を非表示
			memset(&dispsts.lcdset[SET_DSP_LEVEL1], 0, (SET_DSP_LEVEL7 - SET_DSP_LEVEL1));
			break;
		//// メニューボタン
		case (ushort)SW_MENU:
			/////計測値表示以外[配列ポインタ]をOFFにする
			dispsts.lcdset[dsprank] = OFF;
			break;
		////その他
		default:
			///// 未処理
			break;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: キー操作(変更許可(設定用))								
  ﾓｼﾞｭｰﾙ番号	: A.3														
  機能 			: Date以外の設定にて変更許可画面での						
 					キー操作による処理を行う。								
  呼出し		: void set_key_set_permit(uchar dsprank)					
  引数			: 計測値表示以外の配列ポインタ								
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_key_set_permit(
uchar dsprank					//計測値表示以外の配列ポインタ	
)
{
	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// Up または
		case (ushort)SW_UP:
		//// Down の時
		case (ushort)SW_DOWN:
			///// 変更選択状態を反転する
			/////【変更選択状態がNOの場合】
			if (NO == set_chg_sts)
			{
				//////変更選択状態をYESにする
				set_chg_sts = YES;
			}
			/////【その他】
			else
			{
				//////変更選択状態をNOにする
				set_chg_sts = NO;
			}
			break;
		//// Enter
		case (ushort)SW_ENTER:
			///// 表示状態(計測値表示以外[2～6])を非表示
			memset(&dispsts.lcdset[SET_DSP_LEVEL2], 0, (SET_DSP_LEVEL7 - SET_DSP_LEVEL2));
			break;
		//// メニューボタン
		case (ushort)SW_MENU:
			/////計測値表示以外[配列ポインタ]をOFFにする
			dispsts.lcdset[dsprank] = OFF;
			break;
		////その他
		default:
			///// 未処理
			break;
	}
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: キー操作(データステップ1)									
  ﾓｼﾞｭｰﾙ番号	: A.4														
  機能 			: ±１づつデータ更新を行う画面でのキー操作による処理を行う。
  呼出し		: void set_key_1step(										
 				:		uchar* now_dsp, uchar* child_dsp, ulong* updata,	
 				:		ulong dwnlimit, ulong uplimit, ulong dwnlimit_set,	
 				:		ulong uplimit_set)									
  引数			: 現画面表示状態											
 					・OFF	: 非表示										
 					・ON	: 表示											
 				: 子画面表示状態											
 				: 更新データ												
 				: 下限値													
 				: 上限値													
 				: 下限範囲外設定値											
 				: 上限範囲外設定値											
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_key_1step(
uchar* now_dsp, 					//現画面表示状態
uchar* child_dsp, 					//子画面表示状態
ulong* updata,						//更新データ
ulong dwnlimit, 					//下限値
ulong uplimit, 						//上限値
ulong dwnlimit_set,					//下限値範囲外設定値
ulong uplimit_set					//上限値範囲外設定値
)
{
	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// Up
		case (ushort)SW_UP:
			/////キー操作(データインクリメント)(A.7)を実効する。
			__updata_increment(updata,uplimit,uplimit_set);
			break;
		//// Down
		case (ushort)SW_DOWN:
			/////キー操作(データデクリメント)(A.8)を実効する。
			__updata_decrement(updata,dwnlimit,dwnlimit_set);
			break;
		//// メニューボタン
		case (ushort)SW_MENU:
			///// 現画面を非表示
			*now_dsp = OFF;
			break;
		//// Enter
		case (ushort)SW_ENTER:
			///// 子画面を表示
			*child_dsp = ON;
			break;
		////その他
		default:
			////// 未処理
			break;
	}
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: キー操作(メニュー)										
  ﾓｼﾞｭｰﾙ番号	: A.5														
  機能 			: メニュー画面でのキー操作による処理を行う。				
  呼出し		: void set_key_menu(										
 				:		uchar* now_dsp, uchar* child_dsp,					
 				:		ulong dwnlimit, ulong uplimit, ulong dwnlimit_set,	
 				:		ulong uplimit_set)									
  引数			: 現画面表示状態											
 					・OFF	: 非表示										
 					・ON	: 表示											
 				: 子画面表示状態											
 				: 下限値													
 				: 上限値													
 				: 下限範囲外設定値											
 				: 上限範囲外設定値											
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_key_menu(
uchar* now_dsp, 				// 現画面表示状態
uchar* child_dsp,				//子画面表示状態
uchar dwnlimit, 				//下限値
uchar uplimit,					//上限値
uchar dwnlimit_set, 			//下限範囲外設定値
uchar uplimit_set				//上限範囲外設定値
)
{
	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// Up
		case (ushort)SW_UP:
			///// 【下限値超過】
			if (*now_dsp > dwnlimit)
			{
				//////更新データをデクリメント
				(*now_dsp)--;
			}
			/////【その他】
			else
			{
				///// 下限範囲外設定値をセット
				*now_dsp = dwnlimit_set;
			}
			break;
		//// Down
		case (ushort)SW_DOWN:
			/////【上限値未満】
			if (*now_dsp < uplimit)
			{
				//////更新データをインクリメント
				(*now_dsp)++;
			}
			/////【その他】
			else
			{
				////// 上限範囲外設定値をセット
				*now_dsp = uplimit_set;
			}
			break;
		//// メニューボタン
		case (ushort)SW_MENU:
			///// 現画面を非表示
			*now_dsp = OFF;
			break;
		//// Enter
		case (ushort)SW_ENTER:
			/// 子画面を表示
			*child_dsp = ON;
			break;
		////その他
		default:
			// 未処理
			break;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: キー操作(データステップ1(UP/DWN逆))						
  ﾓｼﾞｭｰﾙ番号	: A.6														
  機能 			: ±１づつデータ更新を行う画面でのキー操作による処理を行う。
  呼出し		: void set_key_1step_rev(									
 				:		uchar* now_dsp, uchar* child_dsp, ulong* updata,	
 				:		ulong dwnlimit, ulong uplimit, ulong dwnlimit_set,	
 				:		ulong uplimit_set)									
  引数			: 現画面表示状態											
 					・OFF	: 非表示										
 					・ON	: 表示											
 				: 子画面表示状態											
 				: 更新データ												
 				: 下限値													
 				: 上限値													
 				: 下限範囲外設定値											
 				: 上限範囲外設定値											
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_key_1step_rev(
uchar* now_dsp, 			//現画面表示状態
uchar* child_dsp, 			//子画面表示状態
ulong* updata,				//更新データ
ulong dwnlimit, 			//下限値
ulong uplimit, 				//上限値
ulong dwnlimit_set,			//下限範囲外設定値
ulong uplimit_set			//上限範囲外設定値
 )
{
	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// Up
		case (ushort)SW_UP:
			/////キー操作(データデクリメント)(A.8)を実効する。
			__updata_decrement(updata,dwnlimit,dwnlimit_set);
			break;
		//// Down
		case (ushort)SW_DOWN:
			/////キー操作(データインクリメント)(A.7)を実効する。
			__updata_increment(updata,uplimit,uplimit_set);
			break;
		//// メニューボタン
		case (ushort)SW_MENU:
			///// 現画面を非表示
			*now_dsp = OFF;
			break;
		//// Enter
		case (ushort)SW_ENTER:
			///// 子画面を表示
			*child_dsp = ON;
			break;
		////その他
		default:
			///// 未処理
			break;
	}
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: キー操作(データインクリメント)							
  ﾓｼﾞｭｰﾙ番号	: A.7														
  機能 			: +１づつデータ更新を行う。									
  呼出し		: void __updata_increment(									
 				:		ulong* updata, ulong uplimit, ulong uplimit_set)	
  引数			: 更新データ												
 				: 上限値													
 				: 上限範囲外設定値											
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void __updata_increment(
ulong* updata,				//更新データ
ulong uplimit, 				//上限値
ulong uplimit_set			//上限範囲外設定値
 )
{
	/////【上限値未満】
	if (*updata < uplimit)
	{
		//////更新データをインクリメント
		(*updata)++;
	}
	/////【その他】
	else
	{
		////// 上限範囲外設定値をセット
		*updata = uplimit_set;
	}
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: キー操作(データデクリメント)								
  ﾓｼﾞｭｰﾙ番号	: A.8														
  機能 			: -１づつデータ更新を行う。									
  呼出し		: void __updata_decrement(									
 				:		ulong* updata, ulong dwnlimit, ulong dwnlimit_set)	
  引数			: 更新データ												
 				: 下限値													
 				: 下限範囲外設定値											
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void __updata_decrement(
ulong* updata,				//更新データ
ulong dwnlimit, 			//下限値
ulong dwnlimit_set			//下限範囲外設定値
 )
{
	///// 【下限値超過】
	if (*updata > dwnlimit)
	{
		//////更新データをデクリメント
		(*updata)--;
	}
	/////【その他】
	else
	{
		////// 下限範囲外設定値をセット
		*updata = dwnlimit_set;
	}
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 表示数値セット											
  ﾓｼﾞｭｰﾙ番号	: A.9														
  機能 			: 数値をセットし表示する。									
  呼出し		: void set_val(												
 				:		const NUM_DSP_TBL* NumTbl, uchar Tblpos,			
 				:		uchar pos, long val, uchar image)					
  引数			: 表示・変更テーブル										
 				: テーブルの番号											
 				: テーブル内縦横判定										
 				: 表示・変更値												
 				: 反転(0:通常　1:反転)										
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void set_val(
const NUM_DSP_TBL*	NumTbl,			//表示・変更テーブル
uchar				Tblpos,			//テーブルの番号
uchar				pos,			//縦横判定
long				val,			//値
uchar				image			//反転(0:通常　1:反転)
)
{
	///数値表示(ページ)に表示・変更テーブル(ページ)を格納
	num_setd.page		= NumTbl[Tblpos].crdnt[pos].page;
	///数値表示(カラムブロック)に表示・変更テーブル(カラムブロック)を格納
	num_setd.colblk		= NumTbl[Tblpos].crdnt[pos].colblk;
	///数値表示(値)に値を格納
	num_setd.val		= val;
	///数値表示(小数点)に表示・変更テーブル(小数点)を格納
	num_setd.db			= NumTbl[Tblpos].db;
	///数値表示(表示桁数)に表示・変更テーブル(表示桁数)を格納
	num_setd.len		= NumTbl[Tblpos].len;
	///数値表示(文字種)に表示・変更テーブル(文字種)を格納
	num_setd.chrtype	= NumTbl[Tblpos].chrtype;
	///数値表示(セット方向)に方向を格納
	num_setd.pos		= (uchar)lcd_set.lcd1.directin;
	///数値表示(反転表示)に反転表示を格納
	num_setd.image		= image;
	///数値表示(ｾﾞﾛｻﾌﾟﾚｽ)に表示・変更テーブル(ｾﾞﾛｻﾌﾟﾚｽ)を格納
	num_setd.atr		= NumTbl[Tblpos].atr;
	/// 数値セット(Z.101)を実行する
	num_set( &num_setd );
}
//@ [D017] 2016-07-11 追加(三並)start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: プルダウンメニューリスト再構築処理						
  ﾓｼﾞｭｰﾙ番号	: A.10														
  機能 			: プルダウンメニュー表示の画面に収まらないリスト数の場合	
  				: 可変リストとして、再構築を行う。							
  呼出し		: pdmenu_renew_list											
  引数			: 	uchar list_sel		選択位置(全リストのリスト選択位置)	
  				: 	uchar list_max_cnt	リスト表示の最大数					
  				: 	uchar disp_max_cnt	全選択項目数						
  				: 	uchar *list_pos		全選択項目のリスト表示開始位置		
  				: 	uchar *list_cnt		リスト表示数						
  				: 	uchar *list_cursor	カーソルの表示状態(0x01：(▼)、0x02：(▲)、0x03(▼)(▲)
  戻り値		: uchar		フォーカス位置									
  備考			: なし														
 ****************************************************************************/
uchar pdmenu_renew_list(
	uchar list_sel,					//選択位置(全リストのリスト選択位置)
	uchar list_max_cnt,				//リスト表示の最大数
	uchar disp_max_cnt,				//全選択項目数
	uchar *list_pos,				//全選択項目のリスト表示開始位置
	uchar *list_cnt,				//リスト表示数
	uchar *list_cursor				//カーソルの表示状態
)
{
	uchar		ret;				///ローカルデータ：戻り値

	/// 【全選択項目数 > リスト表示の最大数の場合】
	if( disp_max_cnt > list_max_cnt )
	{
		//// リスト表示数をリスト表示の最大数とする。
		( *list_cnt ) = list_max_cnt;
		//// 【選択位置(全リストのリスト選択位置)がリスト表示の最大数を超えた場合】
		if( list_sel >= ( ( *list_pos ) + list_max_cnt ) )
		{
			//// 表示開始位置を選択位置(全リストのリスト選択位置) - リスト表示の最大数+1を設定する。
			( *list_pos ) = ( ( list_sel - list_max_cnt ) + 1 );
			//// 戻り値(フォーカス位置)へリスト表示の最大数-1を設定する。
			ret = ( list_max_cnt - 1 );
		}
		//// 【表示開始位置 が 選択位置(全リストのリスト選択位置)より小さい場合】
		else if( list_sel < ( *list_pos ) )
		{
			/////表示開始位置を選択位置(全リストのリスト選択位置)にする。
			( *list_pos ) = list_sel;
			/////戻り値(フォーカス位置)を先頭にする
			ret = 0;
		}
		//// 【設定メニューがリスト以下の場合】
		else
		{
			//// 戻り値(フォーカス位置)へ選択位置(全リストのリスト選択位置)-1から全選択項目のリスト表示開始位置を除いた位置にセットする。
			ret = ( list_sel - ( *list_pos ) );
		}
		////【全選択項目のリスト表示開始位置が0の場合】
		if( ( *list_pos ) == 0 )
		{
			/////カーソルの表示状態に0x01を代入(▼)
			( *list_cursor ) = LCD_PDMENU_OPT_DOWNGRF;
		}
		////【選択位置(全リストのリスト選択位置)が全選択項目数の場合】
		else if( ( *list_pos ) == ( ( disp_max_cnt ) - list_max_cnt ) )
		{
			/////カーソルの表示状態に0x02を代入(▲)
			( *list_cursor ) = LCD_PDMENU_OPT_UPGRF;
		}
		////【その他】
		else
		{
			/////カーソルの表示状態に0x03を代入(▼▲)
			( *list_cursor ) = LCD_PDMENU_OPT_UPGRF | LCD_PDMENU_OPT_DOWNGRF;
		}
	}                                     
	/// 【全選択項目数 ≦ リスト表示の最大数の場合】
	else
	{
		//// リスト表示数を全選択項目数とする。
		( *list_cnt ) = disp_max_cnt;
		//// 戻り値(フォーカス位置)へ選択位置(全リストのリスト選択位置)をセットする。
		ret = list_sel;
	}

///	return  戻り値(フォーカス位置)
	return( ret );
}
//@ [D017] 2016-07-11 追加(三並)end

