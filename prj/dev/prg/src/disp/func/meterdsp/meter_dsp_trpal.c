/****************************************************************/
/*																*/
/*	機種名		：電子式遮断器用MDU「計測表示ユニット」部		*/
/*				：												*/
/*	ファイル名	：meter_dsp_trpal.c								*/
/*	処理名		：計測表示プログラム(事故/警報)					*/
/*																*/
/*	作成日		：2015-02-10 三並								*/
/*																*/
/*	改定[-]		：2015-02-10 三並		 						*/
/*	改定[D]		：2016-06-14 香川		 						*/
/*																*/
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
/*	[D]：シス仕(LND-B1016-D)対応									*/
/*	[D001] ：計測画面でITEM、PHASE、VALUEを押下した際の				*/
/*			 画面遷移を変更											*/
/*	[D019] ：警報表示 PALの点灯条件を変更							*/
/*	[D025] ：FREEをFREE1/4,FREE2/4,FREE3/4,FREE4/4に				*/
/*			 TRIP/ALをTRIP,ALARMに表示するよう変更					*/
/*	[D028] ：相線式が1P3W以外の時、NLAをバー表示とするよう変更		*/
/*	[D045] ：電流欠相ｱﾗｰﾑの表記をILA_ALとする						*/
/*																	*/
/********************************************************************/
#define		__METERDSP_TRPAL__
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
		uchar	dsp_proc_trip_inf(void);								// 事故発生イベント表示処理					<1.1.1>
		uchar	dsp_proc_alarm_inf(void);								// 警報発生イベント表示処理					<1.1.2>
		void	dsp_proc_trip_al(void);									// 事故／警報情報表示処理					<1.1.5>
		void	ini_meter_dsp(void);									// 計測値表示イニシャル						<1.2>
		void	set_lcd_trip_inf(void);									// LCD画面表示（事故情報発生）				<A.1>
static	void	set_lcd_alarm_inf(ushort alarm_type);					// LCD画面表示（警報情報発生）				<A.2>
//@[-10] 2014-10-10 追加(三並) start
		void	set_lcd_alarm(void);									// LCD画面表示（警報情報発生）				<A.2.1>
//@[-10] 2014-10-10 追加(三並) end
/********************************************************************/
/*					プログラム間共通データ							*/
/********************************************************************/


/********************************************************************/
/*					モジュール間共通データ							*/
/********************************************************************/
__no_init	static	ulong	lcddsp_alarm_bit[STRTBL_ALARM_TITLE_MAX];	// 警報データ表示項目（ビット対応）

/********************************************************************/
/*					テーブル宣言部									*/
/********************************************************************/
//
// 事故情報発生表示項目
//
static const uchar strtbl_trip_inf[STRTBL_TRIP_INF_FAULT_MAX][2][5] = {
	//	事故原因	単位
	{	"INST",		" [A]"		},		// INSTトリップ
	{	"STD",		" [A]"		},		// STDトリップ
	{	"GFR",		" [A]"		},		// GFRトリップ
	{	"LTD",		" [A]"		},		// LTDトリップ
	{	"ER",		"[mA]"		},		// 漏電トリップ
	{	"NLAR",		" [-]"		},		// 欠相トリップ
	{	"TMR",		" [-]"		},		// タイマトリップ
	{	"IGR",		" [-]"		},		// IGRトリップ
	{	"   ",		" [-]"		}		// 事故発生なし
};

//
// 警報情報表示項目
//
static const uchar *strtbl_alarm_title[STRTBL_ALARM_TITLE_MAX] = {
	// 表示項目
	"PAL",						// PAL1(プレアラーム1)
	NULL,						// PAL2(プレアラーム2)
	"OVER",						// OVER(過電流警報)
	"EPAL",						// EPAL(漏電プレアラーム)
	"ECA",						// ECA(漏電アラーム)
	"NLA",						// 中性線欠相アラーム
	"IDM_AL",					// 電流デマンドアラーム
//@ [D045] 2016-09-09 変更(三並)start
//@	"IL_AL",					// 電流欠相アラーム
	"ILA_AL",					// 電流欠相アラーム
//@ [D045] 2016-08-09 変更(三並)end
	"IUB_AL",					// 電流不平衡アラーム
	NULL
};
// 表示項目（該当なし）
static const uchar strtbl_alarm_notitle[4] = "---";

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 事故発生イベント表示処理									
  ﾓｼﾞｭｰﾙ番号	: 1.1.1														
  機能 			: 事故が発生した場合の事故情報発生表示を行う。				
  呼出し		: uchar dsp_proc_trip_inf(void)								
  引数			: なし														
  戻り値		: 非表示(OFF)／表示中(ON)									
  備考			: なし														
 ****************************************************************************/
uchar dsp_proc_trip_inf(void)
{
//@ [D001] 2016-09-08 追加(三並)start
	uchar	bk_measure_guide_status;			///ローカルデータ：ガイド状態バックアップ用
//@ [D001] 2016-09-08 追加(三並)end
	/// 【事故発生の有無チェック(OFFの場合)】
	if (d_trip_inf.trip_on_off == OFF)
	{
		//// 事故発生無であれば表示なし
		//// return(OFF)
		return (OFF);
	}
	
	/// 【事故情報発生表示中チェック(OFFの場合)】
	if (dispcnt.tr_disp == OFF)
	{
		//// 事故情報発生表示中ではない
		//// return(OFF)
		return (OFF);
	}
	
//@ [D001] 2016-09-08 追加(三並)start
	/// ガイド状態バックアップ用へ計測画面用ガイド選択状態をコピーする。
	bk_measure_guide_status = measure_guide_status;
	/// 計測画面用ガイド選択状態を選択なしにする。
	measure_guide_status = MEASURE_GUIDE_NON;
//@ [D001] 2016-09-08 追加(三並)end
	/// LCD画面表示（事故情報発生）(A.1)
	set_lcd_trip_inf();
//@ [D001] 2016-09-08 追加(三並)start
	/// 計測画面用ガイド選択状態をガイド状態バックアップ用に戻す。
	measure_guide_status = bk_measure_guide_status;
//@ [D001] 2016-09-08 追加(三並)end
	
	/// 【スイッチ押下あり】
	if (sw_data != SW_IDL)
	{
		//// 事故情報発生表示を解除
		dispcnt.tr_disp = OFF;
		//// スイッチデータにキーデータなしを格納
		sw_data = 0;
	}
	/// 表示中を返す
	/// return(ON)
	return (ON);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 警報発生イベント表示処理									
  ﾓｼﾞｭｰﾙ番号	: 1.1.2														
  機能 			: 警報が発生した場合の警報情報発生表示を行う。				
  呼出し		: uchar dsp_proc_alarm_inf(void)							
  引数			: なし														
  戻り値		: 非表示(OFF)／表示中(ON)									
  備考			: なし														
 ****************************************************************************/
uchar dsp_proc_alarm_inf(void)
{
	ushort	alarmA_1 = 0;				/// ローカルデータ：警報発生データA（警報データ1）
	ushort	alarmA_3 = 0;				/// ローカルデータ：警報発生データA（警報データ3）
	ushort	alarmB_1 = 0;				/// ローカルデータ：警報発生データB（警報データ1）
	ushort	alarmB_3 = 0;				/// ローカルデータ：警報発生データB（警報データ3）
	ushort	alarm_type = AUTO_RESET;	/// ローカルデータ：警報保持方式　初期値：自動リセット
	//  送信元がMDUの場合に表示側は電文の内容に従い、
	//  表示側では保持せず自動リセット動作とするため、初期値を自動リセットに設定。
//@ [D001] 2016-09-08 追加(三並)start
	uchar	bk_measure_guide_status;			///ローカルデータ：ガイド状態バックアップ用
//@ [D001] 2016-09-08 追加(三並)end

	/// 【警報保持方式をチェック
	/// 内部通信情報(送信元情報)がMDU以外の場合】
	if (d_in_com_inf.sa_inf != SA_MDU)
	{
		//// 設定値モニタデータの警報保持方式を参照
		alarm_type = d_set_mon.mdu.alarm_type;
	}

	/// 警報データ1, 3の警報保持対象ビットのみマスク
	///   警報発生データA：警報情報データ
	///   警報発生データB：表示制御(前回警報情報データ)
	alarmA_1 = d_alarm_inf.alarm1 & ALARM1_CHKBIT;
	alarmA_3 = d_alarm_inf.alarm3 & ALARM3_CHKBIT;
	alarmB_1 = dispcnt.al_disp_data.alarm1 & ALARM1_CHKBIT;
	alarmB_3 = dispcnt.al_disp_data.alarm3 & ALARM3_CHKBIT;
	
	/// 【警報保持方式が自動リセット】
	if (alarm_type == AUTO_RESET)
	{
		//// 警報情報データ(警報データ1, 3)と表示制御(前回警報情報データ(警報データ1, 3))を比較
		if ((alarmA_1 == alarmB_1) && (alarmA_3 == alarmB_3))
		{
			///// 警報保持対象のビットが更新されていなければ警報情報発生表示なし
			dispcnt.al_disp = OFF;
			///// return(OFF)
			return (OFF);
		}
		//// その他
		else
		{
			///// 警報情報発生表示中とする
			dispcnt.al_disp = ON;
			
			///// 表示制御(前回警報情データ(警報データ1, 3)) クリア
			dispcnt.al_disp_data.alarm1 = OFF;
			dispcnt.al_disp_data.alarm3 = OFF;
		}
	}
	/// 【警報保持方式がその他】
	else
	{
		//// 【警報情報発生表示中チェック
		//// 警報情報発生表示中でない場合】
		if (dispcnt.al_disp == OFF)
		{
			///// 【警報情報データ(警報データ1, 3)と表示制御(前回警報情報データ(警報データ1, 3))を比較】
			if ((alarmA_1 == alarmB_1) && (alarmA_3 == alarmB_3))
			{
				////// 警報保持対象のビットが更新されていなければ警報情報発生表示なし
				////// return(OFF)
				return (OFF);
			}
		}
		
		//// 自己保持中の警報情報表示データに警報情報データの警報をOR設定
		//// 但し、OVER警報は警報情報データの警報内容をそのまま設定
		dispcnt.hold_al_data.alarm1 &= ~ALARM_OVER;
		dispcnt.hold_al_data.alarm1 |= alarmA_1;
		dispcnt.hold_al_data.alarm3 |= alarmA_3;
		
		//// 【警報保持対象の警報発生チェック】
		if ((dispcnt.hold_al_data.alarm1 == 0) &&
			(dispcnt.hold_al_data.alarm3 == 0))
		{
			
			///// 警報情報発生表示なし
			dispcnt.al_disp = OFF;
			///// return(OFF)
			return (OFF);
		}
		//// 警報情報発生表示中とする
		dispcnt.al_disp = ON;
	}
//@ [D001] 2016-09-08 追加(三並)start
	/// ガイド状態バックアップ用へ計測画面用ガイド選択状態をコピーする。
	bk_measure_guide_status = measure_guide_status;
	/// 計測画面用ガイド選択状態を選択なしにする。
	measure_guide_status = MEASURE_GUIDE_NON;
//@ [D001] 2016-09-08 追加(三並)end
	/// LCD画面表示（警報情報発生） (A.2)
	set_lcd_alarm_inf(alarm_type);
//@ [D001] 2016-09-08 追加(三並)start
	/// 計測画面用ガイド選択状態をガイド状態バックアップ用に戻す。
	measure_guide_status = bk_measure_guide_status;
//@ [D001] 2016-09-08 追加(三並)end
	/// 【スイッチ押下あり】
	if (sw_data != SW_IDL)
	{
		//// 警報情報発生表示を解除
		dispcnt.al_disp = OFF;
		
		//// 表示制御(前回警報情データ(警報データ1, 3))に警報情報データ(警報データ1, 3)の内容を設定
		dispcnt.al_disp_data.alarm1 = d_alarm_inf.alarm1;
		dispcnt.al_disp_data.alarm3 = d_alarm_inf.alarm3;

		//// スイッチデータにキーデータなしを格納
		sw_data = 0;						
	}
	
	/// 表示中を返す
	/// return(ON)
	return (ON);
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 事故／警報情報表示処理									
  ﾓｼﾞｭｰﾙ番号	: 1.1.5														
  機能 			: メインメニュー番号が“事故/警報情報”が設定されている場合	
 				  事故・警報表示を行う。									
  呼出し		: void dsp_proc_trip_al(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void dsp_proc_trip_al(void)
{
	ushort	alarm_type = AUTO_RESET;	///ローカルデータ： 警報保持方式　初期値：自動リセット
    
	///【表示状態(計測値表示以外[0]) が事故情報表示の場合】
	if (dispsts.lcdset[0] == LCD_TR_AL_TRIP)
	{		
		//// LCD画面表示（事故情報発生）(A.1)
		set_lcd_trip_inf();
		
		//// 【スイッチ押下あり（Up）または (Down)】
		if ((sw_data == SW_UP) || (sw_data == SW_DOWN))
		{
			//// 警報情報表示に遷移
			//// ・表示状態（計測値表示以外[0]） ← 警報情報表示
			dispsts.lcdset[0] = LCD_TR_AL_ALARM;
		}
		////【スイッチ押下あり（Menu)】
		else if (sw_data == SW_MENU)
		{
			///// メインメニュー画面表示に遷移
			///// ・表示状態（計測値表示以外[0]） ← 表示なし
			dispsts.lcdset[0] = LCD_TR_AL_NON;
		}
		////【その他】
		else
		{
			///// 無処理
		}
	}
	///【表示状態(計測値表示以外[0]) が警報情報表示の場合】
	else if (dispsts.lcdset[0] == LCD_TR_AL_ALARM)
	{
		//// 【内部通信情報(送信元情報)がMDU以外の場合】
		if (d_in_com_inf.sa_inf != SA_MDU)
		{
			///// 設定値モニタデータの警報保持方式を参照
			alarm_type = d_set_mon.mdu.alarm_type;
		}
		//// LCD画面表示（警報情報発生） (A.2)
		set_lcd_alarm_inf(alarm_type);
		
		//// 【スイッチ押下あり（Up）または (Down)】
		if ((sw_data == SW_UP) || (sw_data == SW_DOWN))
		{
			// 事故情報表示に遷移
			// ・表示状態（計測値表示以外[0]） ← 事故情報表示
			dispsts.lcdset[0] = LCD_TR_AL_TRIP;
		}
		////【スイッチ押下あり（Menu)】
		else if (sw_data == SW_MENU)
		{
			// メインメニュー画面表示に遷移
			// ・表示状態（計測値表示以外[0]） ← 表示なし
			dispsts.lcdset[0] = LCD_TR_AL_NON;
		}
		////【その他】
		else
		{
			///// 無処理
		}
	}
	///【その他】
	else
	{
		//// 無処理
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 計測値表示イニシャル										
  ﾓｼﾞｭｰﾙ番号	: 1.2														
  機能 			: 計測値表示のイニシャル処理を行う。						
  呼出し		: void meter_dsp(void)										
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void ini_meter_dsp(void)
{
	/// モジュール間共通データの初期設定
	/// 警報データ（上位：警報1、下位：警報3）の該当ビットを表示項目並びで設定
//@ [D019] 2016-07-07 変更(三並)start
//@	/// PAL1(プレアラーム1)、PAL2(プレアラーム2)共通
//@	lcddsp_alarm_bit[0]  = ((ulong)ALARM_PAL1 | (ulong)ALARM_PAL2)	 << 16;
	//※PAL1のみ表示に変更。
	lcddsp_alarm_bit[0]  = (ulong)ALARM_PAL1 			 << 16;
//@ [D019] 2016-07-07 変更(三並)end
	/// 未使用
	lcddsp_alarm_bit[1]  = (ulong)0x0000;
	/// OVER(過電流警報)
	lcddsp_alarm_bit[2]  = (ulong)ALARM_OVER			 << 16;
	/// EPAL(漏電プレアラーム)
	lcddsp_alarm_bit[3]  = (ulong)ALARM_EPAL			 << 16;
	/// ECA(漏電アラーム)
	lcddsp_alarm_bit[4]  = (ulong)ALARM_ECA				 << 16;

	/// 中性線欠相アラーム
	lcddsp_alarm_bit[5]  = (ulong)ALARM_NEUTRAL_CUT;
	/// 電流デマンドアラーム
	lcddsp_alarm_bit[6]  = (ulong)ALARM_I_DEMAND		 << 16;
	/// 電流欠相アラーム
	lcddsp_alarm_bit[7]  = (ulong)ALARM_I_CUT			 << 16;
	/// 電流不平衡アラーム
	lcddsp_alarm_bit[8] = (ulong)ALARM_I_NOT_BALANCE	 << 16;
	/// 温度アラーム
	lcddsp_alarm_bit[9] = (ulong)ALARM_TEMP				 << 16;
}
//@[-10] 2014-09-30 追加 (三並) start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LCD画面表示（事故情報発生）								
  ﾓｼﾞｭｰﾙ番号	: A.1														
  機能 			: 事故情報発生画面のLCD表示を行う。							
  呼出し		: void set_lcd_trip_inf(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void set_lcd_trip_inf(void)
{
	long	val = 0;								///ローカルデータ： 表示値（事故電流）
	uchar	db = 0;									///ローカルデータ： 小数点位置（事故電流）
	uchar	is_val = OFF;							///ローカルデータ： 表示用データ判定
	uchar	is_signal = OFF;						///ローカルデータ： 点滅判定
	const 	uchar *pfault = strtbl_trip_inf[0][0];	///ローカルデータ： 事故原因　表示文字
	const 	uchar *punit = strtbl_trip_inf[0][1];	///ローカルデータ： 単位　表示文字

	uchar	len = 0;								///ローカルデータ： データ長

	/// 【事故発生無し】
	if (d_trip_inf.trip_on_off == OFF)
	{
		//// 事故原因と単位に事故発生なしを格納
		pfault = strtbl_trip_inf[STRTBL_TRIP_INF_FAULT_MAX - 1][0];
		punit  = strtbl_trip_inf[STRTBL_TRIP_INF_FAULT_MAX - 1][1];
		
	}
	/// 【事故発生あり】
	else
	{
		/// 【事故原因が8以下】
		if (d_trip_inf.fault < (STRTBL_TRIP_INF_FAULT_MAX - 1))
		{
			//// 事故原因と単位に事故発生なしを格納
			pfault = strtbl_trip_inf[d_trip_inf.fault][0];
			punit  = strtbl_trip_inf[d_trip_inf.fault][1];
		}
		// 【事故原因：INST／STD／GFR／LTDトリップ】
		if ((d_trip_inf.fault == FACT_INST) ||
			(d_trip_inf.fault == FACT_STD)  ||
			(d_trip_inf.fault == FACT_GFR)  ||
			(d_trip_inf.fault == FACT_LTD))
		{
			///// 　表示用データ表示あり
			is_val = ON;
			/////【事故電流算出データが 10000以下】
			if (d_trip_inf.ifault_calc < 10000)
			{
				////// 表示値に事故電力算出データを格納
				val = (long)d_trip_inf.ifault_calc;
				/////小数点位置を1にする
				db = 1;
			}
			/////【その他】
			else
			{
				////// 表示値に事故電力算出データを格納
				////// 表示用データ 1000A～ : 1A単位
				val = ((long)d_trip_inf.ifault_calc + 5) / 10;
				/////小数点位置を0にする
				db = 0;
			}
			/////【事故電流算出データが16000以上】
			if (d_trip_inf.ifault >= 16000)
			{
				//////点滅表示
				is_signal = ON;
			}
		}
		////【事故原因：漏電トリップ】
		else if (d_trip_inf.fault == FACT_ER)
		{
			///// 表示用データ表示あり
			is_val = ON;
			/////【事故電流算出データが10000未満】
			if (d_trip_inf.ifault_calc < 10000)
			{
				////// 表示値に事故電力算出データを格納
				////// 表示用データ 0.0mA～999.9mA : 0.1mA単位
				val = (long)d_trip_inf.ifault_calc;
				/////小数点位置を1にする
				db = 1;
			}
			/////【その他】
			else
			{
				////// 表示用データ 上限値を1000mAとする : 1mA単位
				val = 1000;
				//////小数点を0にする
				db = 0;
				// 点滅表示
				is_signal = ON;
			}
		}
		////【その他】
		else
		{
			/////無処理
		}
		
		//// 点滅制御 (A.4)
		cntrl_blink(is_signal);

	}
	///punitのデータ長を格納
	len = strlen((char *)punit);
	/// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@ [D001] 2016-06-09 変更(香川)start
//@	lcd_disp_guide( 0x07,METER_STR_TRIPAL,NULL,NULL);
	lcd_disp_guide( 0x07,strtbl_item[ITEM_TRIP],NULL,NULL);
//@ [D001] 2016-06-09 変更(香川)end
	///【LCD表示：横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{		
//@[-11] 2014-12-12 追加(三並) start
//@		//// 文字列セット(Z.100)を実行する
//@		//// 半角"TRIP"
//@		str_set(1,  1, "TRIP  @,",  HANC, lcd_set.lcd1.directin, DIS_NORMAL);
//@ [D025] 2016-06-14 削除(香川)start
//@		//// 【事故情報発生表示中チェック(OFFの場合)】
//@		if (dispcnt.tr_disp == OFF)
//@		{
//@			///// 文字列セット(Z.100)を実行する
//@			///// 半角"TRIP 上下矢印"
//@			str_set(1,  1, METER_STR_TRIP_UPDOWN_H,  HANC, lcd_set.lcd1.directin, DIS_NORMAL);
//@		}
//@		//// 【事故情報発生表示中の場合】
//@		else
//@		{
//@ [D025] 2016-06-14 削除(香川)end
		//// 文字列セット(Z.100)を実行する
		//// 半角"TRIP"
		str_set(1,  1, METER_STR_TRIP,  HANC, lcd_set.lcd1.directin, DIS_NORMAL);
//@ [D025] 2016-06-14 削除(香川)start
//@		}
//@ [D025] 2016-06-14 削除(香川)end
//@[-11] 2014-12-12 追加(三並) end
		//// 文字列セット(Z.100)を実行する
		//// 半角：事故原因
		str_set(2,  1, pfault, HANC, lcd_set.lcd1.directin, DIS_NORMAL);
		//// 文字列セット(Z.100)を実行する
		//// 半角：単位"
		str_set( 0, (16 - len), punit, HANC, lcd_set.lcd1.directin,DIS_NORMAL);

		////【表示用データ判定がON】
		if (is_val == ON)
		{					
			/////【点灯】
			if (dispcnt.blink_sts == ON)
			{
				////// 数値セット (Z.101)
				////// 細身半文字：事故電流
				num_setd.page		= 2;
				num_setd.colblk		= 5;
				num_setd.val		= val;
				num_setd.db			= db;
				num_setd.len		= 5-db;
				num_setd.chrtype	= FONT4;
				num_setd.pos		= lcd_set.lcd1.directin;
				num_setd.image		= DIS_NORMAL;
				num_setd.atr		= ON;
				num_set( &num_setd );
			}
		}
	}
	///【LCD表示方向：縦方向】
	else
	{
//@[-11] 2014-12-12 追加(三並) start
//@		//// 文字列セット(Z.100)を実行する
//@		//// 半角"TRIP"
//@		str_set(7,  2, "TRIP  <>",  HANC, SET_LCD_LENG, DIS_NORMAL);
//@ [D025] 2016-06-14 削除(香川)start
//@		//// 【事故情報発生表示中チェック(OFFの場合)】
//@		if (dispcnt.tr_disp == OFF)
//@		{
//@			///// 文字列セット(Z.100)を実行する
//@			///// 半角"TRIP <>"
//@			str_set(7,  2, METER_STR_TRIP_UPDOWN_V,  HANC, SET_LCD_LENG, DIS_NORMAL);
//@		}
//@		//// 【事故情報発生表示中の場合】
//@		else
//@		{
//@ [D025] 2016-06-14 削除(香川)end
		//// 文字列セット(Z.100)を実行する
		//// 半角"TRIP"
		str_set(7,  2, METER_STR_TRIP,  HANC, SET_LCD_LENG, DIS_NORMAL);
//@ [D025] 2016-06-14 削除(香川)start
//@		}
//@ [D025] 2016-06-14 削除(香川)end
//@[-11] 2014-12-12 追加(三並) end
		//// 文字列セット(Z.100)を実行する
		//// 半角：事故原因
		str_set(6,  3, pfault, HANC, SET_LCD_LENG, DIS_NORMAL);
		//// 文字列セット(Z.100)を実行する
		//// 半角：単位"
		str_set((len-1), 0, punit,  HANC, SET_LCD_LENG, DIS_NORMAL);

		////【表示用データ判定がON】
		if (is_val == ON)
		{	
			/////【点灯】
			if (dispcnt.blink_sts == ON)
			{		
				////// 数値セット (Z.101)
				////// 細身半文字：事故電流
				num_setd.page		= 5;
				num_setd.colblk		= 4;
				num_setd.val		= val;
				num_setd.db			= db;
				num_setd.len		= 5-db;
				num_setd.chrtype	= SLIMHANC;
				num_setd.pos		= SET_LCD_LENG;
				num_setd.image		= DIS_NORMAL;
				num_setd.atr		= ON;
				num_set( &num_setd );
			}
		}
	}
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LCD画面表示（警報情報発生）								
  ﾓｼﾞｭｰﾙ番号	: A.2														
  機能 			: 警報情報発生画面のLCD表示を行う。							
  呼出し		: void set_lcd_alarm_inf(ushort alarm_type)					
  引数			: 警報保持方式　自動リセット／警報保持						
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void set_lcd_alarm_inf(ushort alarm_type)
{
	ulong	alarm = 0;					///ローカルデータ： 警報データ（上位：警報1、下位：警報3）
	ulong	alarm_dsplcd = 0;			///ローカルデータ： 警報データ　警報名表示対象ビット
	uchar	i;							///ローカルデータ： カウンタ
	uchar	cnt;						///ローカルデータ： カウンタ2
    
	/// 警報名表示対象を警報データのビット構成で設定
	///
	/// 【設定モニタデータ(ETR3(プレアラーム設定情報))をチェック
	/// 　b0 - 「PAL ON/OFF」	ON(1)   / OFF(0)】
	if ((d_set_mon.etr.etr3.pal_sel & (ushort)0x0001) != 0)
	{
//@ [D019] 2016-07-07 変更(三並)start
//@		//// 【PAL_ON_OFF=ONかつPAL1/2切替情報により選択したPALのみ有効とする】
//@		if ((d_set_mon.etr.etr3.pal_sel & (ushort)0x0002) != 0)
//@		{
//@			///// PAL2選択
//@			alarm_dsplcd |= (ulong)ALARM_PAL2 << 16;
//@		}
//@		else
//@		{
//@			///// PAL1選択
//@			alarm_dsplcd |= (ulong)ALARM_PAL1 << 16;
//@		}
		//※PAL1のみ表示に変更。
		//// PAL1選択
		alarm_dsplcd |= (ulong)ALARM_PAL1 << 16;
//@ [D019] 2016-07-07 変更(三並)end
	}
	/// 【設定モニタデータ(ETR5(アラーム設定情報))をチェック
	/// 　b0 - 「電流デマンドアラーム」	ON(0)   / OFF(1)】
	if ((d_set_mon.etr.etr5.al_sel & (ushort)0x0001) == 0)
	{
		////警報データに、電流デマンドアラームを16ビット左にシフトして代入
		alarm_dsplcd |= (ulong)ALARM_I_DEMAND << 16;
	}
	/// 【設定モニタデータ(ETR5(アラーム設定情報))をチェック
	/// 　b1 - 「電流不平衡アラーム」	ON(0)   / OFF(1)】
	if ((d_set_mon.etr.etr5.al_sel & (ushort)0x0002) == 0)
	{
		////警報データに、電流不平衡アラームを16ビット左にシフトして代入
		alarm_dsplcd |= (ulong)ALARM_I_NOT_BALANCE << 16;
	}
	/// 【設定モニタデータ(ETR5(アラーム設定情報))をチェック
	/// 　b2 - 「電流欠相アラーム」		ON(0)   / OFF(1)】
	if ((d_set_mon.etr.etr5.al_sel & (ushort)0x0004) == 0)
	{
		////警報データに、電流欠相アラームを16ビット左にシフトして代入
		alarm_dsplcd |= (ulong)ALARM_I_CUT << 16;
	}
	/// 【設定モニタデータ(ETR5(アラーム設定情報))をチェック
	/// 　b3 - 「温度アラーム」			ON(0)   / OFF(1)】
	if ((d_set_mon.etr.etr5.al_sel & (ushort)0x0008) == 0)
	{
		////警報データに、温度アラームを16ビット左にシフトして代入
		alarm_dsplcd |= (ulong)ALARM_TEMP << 16;
	}
	/// 【設定モニタデータ(ETR5(アラーム設定情報))をチェック
	/// 　b8 - 「EPAL」					ON(0)   / OFF(1)】
	if ((d_set_mon.etr.etr5.al_sel & (ushort)0x0100) == 0)
	{
		////警報データに、EPAL(漏電プレアラーム)を16ビット左にシフトして代入
		alarm_dsplcd |= (ulong)ALARM_EPAL << 16;
	}
	/// 【遮断器種別がNFZ】
	if (d_set_mon.etr.etr1.btype == NFZ)
	{
		//// 【設定モニタデータ(ETR5(アラーム設定情報))をチェック
		//// 　b9 - 「ECA」					ON(0)   / OFF(1)】
		if ((d_set_mon.etr.etr5.al_sel & (ushort)0x0200) == 0)
		{
			/////警報データに、ECA(漏電アラーム)を16ビット左にシフトして代入
			alarm_dsplcd |= (ulong)ALARM_ECA << 16;
		}
	}
	/// 【設定値モニタデータ(ETR1(ETR機能有無))をチェック
	/// ETR機能“有り”の場合】
	if (d_set_mon.etr.etr1.etrsw == OFF)
	{
		////警報データに、OVER(過電流警報)を16ビット左にシフトして代入
		alarm_dsplcd |= (ulong)ALARM_OVER << 16;
	}
	/// 【設定値モニタデータ(ETR1(用途別種別))をチェック
	/// 【MDUブレーカの場合】
	if (d_set_mon.etr.etr1.utype == MDU_BRKR)
	{
//@ [D028] 2016-07-07 追加(香川)start
		//// 【相線式が1P3Wの場合】
		if (d_set_mon.mdu.phase == PHASE_1P3W)
		{
//@ [D028] 2016-07-07 追加(香川)end
			/////警報データに、「電流デマンド上限警報」「電流デマンド下限警報」「中性線欠相アラーム」ON
			alarm_dsplcd |= (ulong)ALARM_NEUTRAL_CUT;
//@ [D028] 2016-07-07 追加(香川)start
		}
//@ [D028] 2016-07-07 追加(香川)end
	}

	///【アラームタイプが自動リセット】
	if (alarm_type == AUTO_RESET)
	{
		//// 警報データ1,3として警報情報データを参照
		alarm = (ulong)d_alarm_inf.alarm1 << 16;
		alarm |= (ulong)d_alarm_inf.alarm3;
	}
	///【警報保持】
	else
	{
		//// 警報データ1,3として自己保持中の警報情報表示データを参照
		alarm = (ulong)dispcnt.hold_al_data.alarm1 << 16;
		alarm |= (ulong)dispcnt.hold_al_data.alarm3;
	}
//@ [D019] 2016-08-23 追加(三並)start
	///【PAL2設定されている場合】
	if ((d_set_mon.etr.etr3.pal_sel & (ushort)0x0002) != 0)
	{
		////警報データのPAL1を警報無とする。
		alarm &= ~((ulong)ALARM_PAL1 << 16);
	}
//@ [D019] 2016-08-23 追加(三並)end
	/// ガイド表示FSEL用(LIB.LCD.3)を実行する
//@ [D001] 2016-06-09 変更(香川)start
//@	lcd_disp_guide( 0x07,METER_STR_TRIPAL,NULL,NULL);
	lcd_disp_guide( 0x07,strtbl_item[ITEM_ALARM],NULL,NULL);
//@ [D001] 2016-06-09 変更(香川)end

	/// 【LCD表示方向：横方向】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
//@[-11] 2014-12-12 追加(三並) start
//@		//// 文字列セット(Z.100)を実行する
//@		//// 半角"ALARM  "
//@		str_set(1,  1, "ALARM  @,", HANC, lcd_set.lcd1.directin, DIS_NORMAL);	
//@ [D025] 2016-06-14 削除(香川)start
//@		//// 警報情報発生表示中でない場合】
//@		if (dispcnt.al_disp == OFF)
//@		{
//@			///// 文字列セット(Z.100)を実行する
//@			///// 半角"ALARM  上下矢印"
//@			str_set(1,  1, METER_STR_ALM_UPDOWN_H, HANC, lcd_set.lcd1.directin, DIS_NORMAL);
//@		}
//@		//// 警報情報発生表示中の場合】
//@		else
//@		{
//@ [D025] 2016-06-14 削除(香川)end
		//// 文字列セット(Z.100)を実行する
		//// 半角"ALARM"
		str_set(1,  1, METER_STR_ALM, HANC, lcd_set.lcd1.directin, DIS_NORMAL);
//@ [D025] 2016-06-14 削除(香川)start
//@		}
//@ [D025] 2016-06-14 削除(香川)end
//@[-11] 2014-12-12 追加(三並) end
		
		// 警報（PAL1／PAL2／OVER／EPAL／ECA1）の表示処理
		////Loop 1 start
		for (i = 0,cnt = 0; i < 5; i++)
		{
			///【警報情報表示項目がNULL以外】
			if(strtbl_alarm_title[i] != NULL)
			{
				//////【警報データと警報データ表示項目のマスク値が0以外】
				if ((alarm_dsplcd & lcddsp_alarm_bit[i]) != 0)
				{
					///////【アラームと警報データ表示項目のマスク値が0以外】
					if ((alarm & lcddsp_alarm_bit[i]) != 0)
					{
						//////// 項目表示あり　半角：警報名　反転
						//////// 文字列セット(Z.100)を実行する
						str_set(cnt+2, 2, strtbl_alarm_title[i], HANC, lcd_set.lcd1.directin, DIS_REVERSE);
					}
					//////【その他】
					else
					{
						/////// 項目表示あり　半角：警報名
						//////// 文字列セット(Z.100)を実行する
						str_set(cnt+2, 2, strtbl_alarm_title[i], HANC, lcd_set.lcd1.directin, DIS_NORMAL);
					}
				}
				//////【その他】
				else
				{
					/////// 項目表示なし　半角："---"
					/////// 文字列セット(Z.100)を実行する
					str_set(cnt+2, 2, strtbl_alarm_notitle, HANC, lcd_set.lcd1.directin, DIS_NORMAL);
				}
				//////カウンタ2をインクリメント
				cnt++;
			}
		}
		////Loop 1 end
		
		// 警報（NLA／IDAL／ILAL／IUBAL／TAL）の表示処理
		////Loop 2 start
		for (i = 0,cnt = 0; i < 5; i++)
		{
			///【警報情報表示項目の5以上の項目がNULL以外】
			if(strtbl_alarm_title[i+5] != NULL)
			{
				//////【警報データと警報データ表示項目のマスク値が0以外】
				if ((alarm_dsplcd & lcddsp_alarm_bit[i+5]) != 0)
				{
					///////【アラームと警報データ表示項目のマスク値が0以外】
					if ((alarm & lcddsp_alarm_bit[i+5]) != 0)
					{
						//////// 項目表示あり　半角：警報名 反転
						//////// 文字列セット(Z.100)を実行する
						str_set(cnt+2, 9, strtbl_alarm_title[i+5], HANC, lcd_set.lcd1.directin, DIS_REVERSE);
					}
					///////【その他】
					else
					{
						//////// 項目表示あり　半角：警報名
						//////// 文字列セット(Z.100)を実行する
						str_set(cnt+2, 9, strtbl_alarm_title[i+5], HANC, lcd_set.lcd1.directin, DIS_NORMAL);
					}
				}
				//////【その他】
				else
				{
					// 項目表示なし　半角："---"
					/////// 文字列セット(Z.100)を実行する
					str_set(cnt+2, 9, strtbl_alarm_notitle, HANC, lcd_set.lcd1.directin, DIS_NORMAL);
				}
				//////カウンタ2をインクリメント
				cnt++;
			}
		}
	}
	///【LCD表示方向：縦方向】
	else
	{
//@[-11] 2014-12-12 追加(三並) start
//@		//// 文字列セット(Z.100)を実行する
//@		//// 半角"ALARM  "
//@		str_set(7,  2, "ALARM <>", HANC, lcd_set.lcd1.directin, DIS_NORMAL);
//@ [D025] 2016-06-14 削除(香川)start
//@		//// 警報情報発生表示中でない場合】
//@		if (dispcnt.al_disp == OFF)
//@		{
//@			///// 文字列セット(Z.100)を実行する
//@			///// 半角"ALARM  <>"
//@			str_set(7,  2, METER_STR_ALM_UPDOWN_V, HANC, lcd_set.lcd1.directin, DIS_NORMAL);
//@		}
//@		//// 警報情報発生表示中の場合】
//@		else
//@		{
//@ [D025] 2016-06-14 削除(香川)end
		//// 文字列セット(Z.100)を実行する
		//// 半角"ALARM"
		str_set(7,  2, METER_STR_ALM, HANC, lcd_set.lcd1.directin, DIS_NORMAL);
//@ [D025] 2016-06-14 削除(香川)start
//@		}
//@ [D025] 2016-06-14 削除(香川)end
//@[-11] 2014-12-12 追加(三並) end
		//// 警報（PAL1／PAL2／OVER／EPAL／ECA1）の表示処理
		//// 警報（NLA／IDAL／ILAL／IUBAL／TAL）の表示処理
		////Loop 3 start
		for (i = 0,cnt = 0; i < 10; i++)
		{
			///【警報情報表示項目がNULL以外】
			if(strtbl_alarm_title[i] != NULL)
			{
				//////【警報データと警報データ表示項目のマスク値が0以外】
				if ((alarm_dsplcd & lcddsp_alarm_bit[i]) != 0)
				{
					///////【アラームと警報データ表示項目のマスク値が0以外】
					if ((alarm & lcddsp_alarm_bit[i]) != 0)
					{
						//////// 項目表示あり　半角：警報名
						//////// 文字列セット(Z.100)を実行する
						str_set(6, cnt+3, strtbl_alarm_title[i], HANC, SET_LCD_LENG, DIS_REVERSE);
					}
					///////【その他】
					else
					{
						//////// 項目表示あり　半角：警報名
						//////// 文字列セット(Z.100)を実行する
						str_set(6, cnt+3, strtbl_alarm_title[i], HANC, SET_LCD_LENG, DIS_NORMAL);
					}
				}
				//////【その他】
				else
				{
					// 項目表示なし　半角："---"
					/////// 文字列セット(Z.100)を実行する
					str_set(6, cnt+3, strtbl_alarm_notitle, HANC, SET_LCD_LENG, DIS_NORMAL);
				}
				//////カウンタ2をインクリメント
				cnt++;
			}
		}
		////Loop 3 end
	}
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LCD画面表示（警報情報）									
  ﾓｼﾞｭｰﾙ番号	: A.2.1														
  機能 			: 警報情報発生画面のLCD表示を行う							
  呼出し		: void set_lcd_alarm(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void set_lcd_alarm(void)
{
	ushort	alarm_type = AUTO_RESET;	///ローカルデータ： 警報保持方式　初期値：自動リセット
	
	/// 【内部通信情報(送信元情報)がMDU以外の場合】
	if (d_in_com_inf.sa_inf != SA_MDU)
	{
		//// 設定値モニタデータの警報保持方式を参照
		alarm_type = d_set_mon.mdu.alarm_type;
	}
	/// LCD画面表示（警報情報発生） (A.2)
	set_lcd_alarm_inf(alarm_type);
}
//@[-10] 2014-09-30 追加 (三並) end
