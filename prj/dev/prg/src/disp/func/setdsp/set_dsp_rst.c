/****************************************************************/
/*																*/
/*	機種名		：電子式遮断器用MDU「計測表示ユニット」部		*/
/*				：												*/
/*	ファイル名	：set_dsp_rst.c									*/
/*	処理名		：設定表示プログラム(リセット、イレース)		*/
/*																*/
/*	作成日		：2015-02-09 三並								*/
/*																*/
/*	改定[-]		：2015-02-09 三並		 						*/
/*	改定[A]		：2015-02-09 三並,壬生		 					*/
/*	改定[B]		：2015-02-19 三並								*/
/*	改定[D]		：2016-08-10 香川								*/
/*																*/
/*																*/
/****************************************************************/
/********************************************************************/
/*	＜改定履歴＞													*/
/*	[-]：シス仕(LND-B1016、LND-B1016-A)対応							*/
/*																	*/
/*	<組合わせ試験不具合による改定>									*/
/*	[A]：シス仕(LND-B1016-A)、外仕(LND-E1017-A)対応					*/
/*	[A110] リセット画面変数初期化不具合修正							*/
/*		   [障害通知書番号：NS00222]								*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[B]：シス仕(LND-B1016-B)対応									*/
/*	[B021] : 表示サイクリック(スクロール)対応						*/
/*	[B025] ：シス仕(LND-B1016-B)対応								*/
/*			 電力消去項目をWhのみとする 							*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[D]：シス仕(LND-B1016-D)対応									*/
/*	[D034] ：メインメニューのRESETをAL_RSTに変更					*/
/*																	*/
/********************************************************************/

/********************************************************************/
/*                  インクルードファイル部                        	*/
/********************************************************************/
#include	"set_dsp.h"

/********************************************************************/
/*                  内部関数宣言部  （プロトタイプ宣言）            */
/********************************************************************/
		void	set_erase_dsp(void);				// イレース表示							<1.1.2>
static	void	set_erase_menu_dsp(void);			// イレースメニュー表示					<1.1.2.1>
static	void	set_erase_permit_dsp(void);			// イレース許可表示						<1.1.2.2>
static	void	set_reset_permit_dsp(void);			// リセット許可表示						<1.1.2.3>
//@[A110]2015-01-14 追加(壬生) start
		void	set_reset_dsp(void);				// リセット表示							<1.1.2.3.1>
static	void	set_reset_menu_dsp(void);			// リセットメニュー表示					<1.1.2.3.2>
//@[A110]2015-01-14 追加(壬生) end
/********************************************************************/
/*					テーブル宣言部									*/
/********************************************************************/
//////////////////////////
// リセット画面
//////////////////////////
//----------------------
// タイトル
//----------------------
//----------------------
// 【MENU-3】
//----------------------
//@ [B025] 2015-02-19 変更(三並)start
//@#define		SET_MENU3_BRKR_NUM			(5)
#define		SET_MENU3_BRKR_NUM			(4)
//@ [B025] 2015-02-19 変更(三並)end
#define		SET_MENU3_NOT_BRKR_NUM		(1)
static const uchar *menu3_tbl[SET_MENU3_BRKR_NUM] = {
	//	項目表示
	SET_R_C_TRIP,			//"  TRIP     "
	SET_R_C_EP,				//"  Wh       "
//@ [B025] 2015-02-19 削除(三並)start
//@	SET_R_C_EPREG,			//"  REG_Wh   "
//@ [B025] 2015-02-19 削除(三並)end
	SET_R_C_EQ,				//"  varh     "
	SET_R_C_ALL 			//"  ALL      "
};


/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: イレース表示												
  ﾓｼﾞｭｰﾙ番号	: 1.1.2														
  機能 			: イレースの表示および設定を行う。							
  呼出し		: void set_erase_dsp(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_erase_dsp(void)
{
	///【 計測値表示以外[1]が0(非表示)の場合】
	if (OFF == dispsts.lcdset[SET_DSP_LEVEL1])
	{
		///イレースメニュー表示(1.1.2.1)を実行する
		set_erase_menu_dsp();
	}
	///【その他】
	else
	{
		//// イレース許可表示(1.1.2.2)を実行する
		set_erase_permit_dsp();
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: イレースメニュー表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.2.1													
  機能 			: イレースメニューの表示を行う。							
  呼出し		: void set_erase_menu_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_erase_menu_dsp(void)
{
	int					menuNum;		///ローカルデータ： メニュー数

	/// 【非表示の場合は未処理】
	if (SET_MENU_NOTHING == dispsts.lcdset[SET_DSP_LEVEL0])
	{
		////関数を終了する
		////return
		return;
	}

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x01,SET_C_ERASE,NULL,NULL);

	///メニュー数に4を格納
	menuNum = SET_MENU3_BRKR_NUM;

	///【機種が MDUブレーカ(M)以外】
	if (MDU_BRKR != d_set_mon.etr.etr1.utype)
	{
		//// 用途種別がMDUブレーカ以外の場合はTRIPのみ
		menuNum = SET_MENU3_NOT_BRKR_NUM;
	}

	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
		lcd_disp_pdmenu( 0, 5, &menu3_tbl[0], menuNum, dispsts.lcdset[SET_DSP_LEVEL0]-1, NULL, lcd_set.lcd1.directin, 0);
	}
	///【その他】
	else
	{
		////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
		lcd_disp_pdmenu( 6, 2, &menu3_tbl[0], menuNum, dispsts.lcdset[SET_DSP_LEVEL0]-1, NULL, lcd_set.lcd1.directin, 0);
	}

	/// 【用途種別がMDUブレーカの場合】
	if (MDU_BRKR == d_set_mon.etr.etr1.utype)
	{
		//// キー操作(メニュー)(A.7)を実行する
		set_key_menu(&dispsts.lcdset[SET_DSP_LEVEL0],
					 &dispsts.lcdset[SET_DSP_LEVEL1],
//@[B021] 2015-02-19 壬生(変更) start
//@					 SET_MENU_TRIP, SET_MENU_ALL, SET_MENU_TRIP, SET_MENU_ALL);
					 SET_MENU_TRIP, SET_MENU_ALL, SET_MENU_ALL, SET_MENU_TRIP);
//@[B021] 2015-02-19 壬生(変更) end
	}
	///【その他】
	else
	{
		//// キー操作(メニュー)(A.7)を実行する
		set_key_menu(&dispsts.lcdset[SET_DSP_LEVEL0],
					 &dispsts.lcdset[SET_DSP_LEVEL1],
					 SET_MENU_TRIP, SET_MENU_TRIP, SET_MENU_TRIP, SET_MENU_TRIP);
	}

	///【エンターが押された場合】
	if (SW_ENTER == sw_data)
	{
		//// 変更選択状態をNOに設定
		set_chg_sts = NO;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: イレース許可表示											
  ﾓｼﾞｭｰﾙ番号	: 1.1.2.2													
  機能 			: イレース許可画面の表示および設定値の確定を行う。			
  呼出し		: void set_erase_permit_dsp(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_erase_permit_dsp(void)
{
	SET_USHORT_BIT 		*set_16bit_br;		///ローカルデータ： 16ビットセット(遮断器本体)
	SET_USHORT_BIT 		*set_16bit_reset;	///ローカルデータ： 16ビットセット(警報・記憶リセット)

	///【 非表示の場合は未処理】
	if (SET_MENU_NOTHING == dispsts.lcdset[SET_DSP_LEVEL0])
	{
		////関数を終了する
		////return
		return;
	}
	
	/// 16ビットセット(遮断器本体)を取得
	set_16bit_br = (SET_USHORT_BIT*)&d_set_req.mdu.mdu2.set_16bit_br;
	/// 16ビットセット(警報・記憶リセット)を取得
	set_16bit_reset = (SET_USHORT_BIT*)&d_set_req.mdu.mdu2.set_16bit_reset;

	/// リセット許可画面(Z.105)を実行する
	lcd_disp_reset((uchar)set_chg_sts);

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x03,SET_C_ERASE, menu3_tbl[dispsts.lcdset[SET_DSP_LEVEL0]-1],NULL);

	///キー操作(変更許可)(A.2)を実行する
	set_key_permit(SET_DSP_LEVEL1);

	///【エンターが押された場合】
	if (SW_ENTER == sw_data)
	{
		//// 変更許可画面を非表示
		dispsts.lcdset[SET_DSP_LEVEL1] = NO;

		//// 【変更選択状態がYESの場合】
		if (YES == set_chg_sts)
		{
			/////16ビットセット(遮断器本体:データ)を0クリア
			set_16bit_br->data = (ushort)0x0000;
			/////16ビットセット(警報・記憶リセット:データ)を0クリア
			set_16bit_reset->data = (ushort)0x0000;
			/////【計測値表示以外[0階層]チェック】
			switch(dispsts.lcdset[SET_DSP_LEVEL0])
			{
				////// TRIP
				case (uchar)SET_MENU_TRIP:
					/////// 事故情報無し
					d_trip_inf.trip_on_off = OFF;
					/////// INSTトリップ
					d_trip_inf.fault = FACT_INST;
					/////// 【送信元情報(親局)が2(MDU)の場合】
					if (SA_MDU == d_in_com_inf.sa_inf)
					{
						/////// 事故情報(原因+電流)消去
						set_16bit_br->bit.b7 = ON;
						///////変更要求データ[MDU2]に16ビットセット(遮断器本体)をセット
						d_set_req.mdu.set_chg[SET_MDU_REQ_MDU2] |= SET_MDU2_16BIT_BR;
						/////// "Now Setting"画面表示時間設定
						/////// 汎用タイマライト<LIB.4>を実行する
						LIB_com_tim_write_1ms(D_TIM_1MS_NOW_SETTING,COM_NOW_SETTING_DSP);
					}
					break;
				////// ALL
				case (uchar)SET_MENU_ALL:
					/////// 全記憶消去
					set_16bit_reset->bit.b1 = ON;
					///////変更要求データ[MDU2]に16ビットセット(警報・記憶リセット)をセット
					d_set_req.mdu.set_chg[SET_MDU_REQ_MDU2] |= SET_MDU2_16BIT_RESET;
					/////// "Now Setting"画面表示時間設定
					/////// 汎用タイマライト<LIB.4>を実行する
					LIB_com_tim_write_1ms(D_TIM_1MS_NOW_SETTING,COM_NOW_SETTING_DSP);
					break;
				////// EP/Wｈ
				case (uchar)SET_MENU_EP:
//@ [B025] 2015-02-19 削除(三並)start
//@				////// EP/RegWh 
//@				case (uchar)SET_MENU_EPREG:
//@ [B025] 2015-02-19 削除(三並)end
					/////// 電力量(積算値)消去
					set_16bit_reset->bit.b14 = ON;
					///////変更要求データ[MDU2]に16ビットセット(警報・記憶リセット)をセット
					d_set_req.mdu.set_chg[SET_MDU_REQ_MDU2] |= SET_MDU2_16BIT_RESET;
					////// 汎用タイマライト<LIB.4>を実行する
					LIB_com_tim_write_1ms(D_TIM_1MS_NOW_SETTING,COM_NOW_SETTING_DSP);
					break;
				////// EQ/varh
				case (uchar)SET_MENU_EQ:
					////// 無効電力量(積算値)消去
					set_16bit_reset->bit.b9 = ON;
					///////変更要求データ[MDU2]に16ビットセット(警報・記憶リセット)をセット
					d_set_req.mdu.set_chg[SET_MDU_REQ_MDU2] |= SET_MDU2_16BIT_RESET;
					////// "Now Setting"画面表示時間設定
					////// 汎用タイマライト<LIB.4>を実行する
					LIB_com_tim_write_1ms(D_TIM_1MS_NOW_SETTING,COM_NOW_SETTING_DSP);
					break;
				/////その他
				default :
					/////// 未処理
					break;
			}
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: リセット許可表示											
  ﾓｼﾞｭｰﾙ番号	: 1.1.2.3													
  機能 			: リセット許可画面の表示および設定値の確定を行う。			
  呼出し		: void set_reset_permit_dsp(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_reset_permit_dsp(void)
{
	SET_USHORT_BIT 		*set_16bit_br;		///ローカルデータ： 16ビットセット(遮断器本体)
	SET_USHORT_BIT 		*set_16bit_reset;	///ローカルデータ： 16ビットセット(警報・記憶リセット)

//@[A110]2015-01-14 削除(壬生) start
//@	ushort				tim_read;			///ローカルデータ： タイマリード
//@
//@	///【 非表示の場合は未処理】
//@	if (SET_MENU_NOTHING == dispsts.lcdset[SET_DSP_LEVEL0])
//@	{
//@		////関数を終了する
//@		////return
//@		return;
//@	}
//@	/// 汎用タイマリード(1ms毎)<LIB.3>を実行する
//@	tim_read = LIB_com_tim_read_1ms(D_TIM_1MS_NOW_SETTING);
//@	/// 【"Now Setting"画面表示中】
//@	if (TIME_UP < tim_read)
//@	{
//@		////NowSettin表示終了通知フラグを1
//@		set_work = 1;
//@		////関数を終了する
//@		////return
//@		return;
//@	}
//@	///【その他】
//@	else
//@	{
//@		////【NowSettin表示終了となった時】
//@		if( set_work == 1)
//@		{
//@			/////NowSetting終了してメインメニューへ遷移
//@			set_work = 0;
//@			/////計測値表示以外[0階層]をOFF
//@			dispsts.lcdset[SET_DSP_LEVEL0] = OFF;
//@			/////計測値表示以外[1階層]をOFF
//@			dispsts.lcdset[SET_DSP_LEVEL1] = OFF;
//@			////関数を終了する
//@			////return
//@			return;
//@		}
//@	}
//@	///FREE選択に 0 を格納
//@	set_work = 0;
//@[A110]2015-01-14 削除(壬生) end

	/// 16ビットセット(遮断器本体)を取得
	set_16bit_br = (SET_USHORT_BIT*)&d_set_req.mdu.mdu2.set_16bit_br;
	/// 16ビットセット(警報・記憶リセット)を取得
	set_16bit_reset = (SET_USHORT_BIT*)&d_set_req.mdu.mdu2.set_16bit_reset;

	/// リセット許可画面
	lcd_disp_reset((uchar)set_chg_sts);

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
//@ [D034] 2016-08-10 変更(香川)start
//@	lcd_disp_set_menu_title( 0x03,SET_C_RESET,SET_S_C_ALARM,NULL);
	lcd_disp_set_menu_title( 0x03,SET_C_RESET,NULL,NULL);
//@ [D034] 2016-08-10 変更(香川)end

	///キー操作(変更許可)(A.2)を実行する
	set_key_permit(SET_DSP_LEVEL1);

	///【エンターが押された場合】
	if (SW_ENTER == sw_data)
	{
		// 【変更選択状態がYESの場合】
		if (YES == set_chg_sts)
		{
			/////両16ビットセット(データ)を0クリア
			set_16bit_br->data = (ushort)0x0000;
			set_16bit_reset->data = (ushort)0x0000;
			///// ALARM
			///// 【親局がMDU以外の場合】
			if((SA_MDU != d_in_com_inf.sa_inf))
			{
				////// 警報データ1クリア
				d_alarm_inf.alarm1 = OFF;
				////// 警報データ3クリア
				d_alarm_inf.alarm3 = OFF;
				////// 表示制御(自己保持中の警報情報表示データ(警報データ1))クリア
				dispcnt.hold_al_data.alarm1 = OFF;
				////// 表示制御(自己保持中の警報情報表示データ(警報データ3))クリア
				dispcnt.hold_al_data.alarm3 = OFF;
			}
			///// 【送信元情報(親局)が2(MDU)の場合】
			if (SA_MDU == d_in_com_inf.sa_inf)
			{
				////// 遮断器警報一括リセット
				set_16bit_br->bit.b0 = ON;
				///////変更要求データ[MDU2]に16ビットセット(遮断器本体)をセット
				d_set_req.mdu.set_chg[SET_MDU_REQ_MDU2] |= SET_MDU2_16BIT_BR;
				////// "Now Setting"画面表示時間設定
				////// 汎用タイマライト<LIB.4>を実行する
				LIB_com_tim_write_1ms(D_TIM_1MS_NOW_SETTING,COM_NOW_SETTING_DSP);
//@[A110]2015-01-14 変更(壬生) start
//@				//////計測値表示以外[1階層]をON
//@				dispsts.lcdset[SET_DSP_LEVEL1] = ON;
//@				//////FREE選択に 1 を格納
//@				set_work = 1;
				/////計測値表示以外[0階層]をリセット中(2)に
				dispsts.lcdset[SET_DSP_LEVEL0] = SET_RESET_SET;
//@[A110]2015-01-14 変更(壬生) end
			}
			/////【その他】
			else
			{
				/////計測値表示以外[0階層]をOFF
				dispsts.lcdset[SET_DSP_LEVEL0] = OFF;
			}
		}
		////【その他】
		else
		{
			/////計測値表示以外[0階層]をOFF
			dispsts.lcdset[SET_DSP_LEVEL0] = OFF;
		}
	}
	///【メニューが押された場合】
	else if(SW_MENU == sw_data)
	{
		////計測値表示以外[0階層]をOFF
		dispsts.lcdset[SET_DSP_LEVEL0] = OFF;
	}
}
//@[A110]2015-01-14 追加(壬生) start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: リセット表示												
  ﾓｼﾞｭｰﾙ番号	: 1.1.2.3.1													
  機能 			: リセットの表示および設定を行う。							
  呼出し		: void set_reset_dsp(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void set_reset_dsp(void)
{
	/// 【計測値表示以外[1]が0(非表示)の場合】
	if (OFF == dispsts.lcdset[SET_DSP_LEVEL1])
	{
		//// リセットメニュー表示(1.1.2.3.2)を実行する
		set_reset_menu_dsp();
	}
//	///【その他】
//	else
//	メニューが無いため遷移時にちらつきが発生している。
//	ちらつき防止のため判定を以下のとおりとし遷移時にLCDへセットする。
	///【計測値表示以外[1]が1(表示)の場合】
	if (OFF != dispsts.lcdset[SET_DSP_LEVEL1])
	{
		//// リセット許可表示(1.1.2.3)を実行する
		set_reset_permit_dsp();
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: リセットメニュー表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.2.3.2													
  機能 			: リセットメニューの表示を行う。							
  呼出し		: void set_info_menu_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: メニューは現在ALARMしかないため							
 				  すぐにリセット許可画面へと遷移する						
 ****************************************************************************/
void	set_reset_menu_dsp(void)
{
	/// 【非表示の場合】
	if (SET_RESET_NOTHING == dispsts.lcdset[SET_DSP_LEVEL0])
	{
		////関数を終了する
		////return
		return;
	}
	///【計測値表示以外[0階層]がリセット中(2)】
	else if (dispsts.lcdset[SET_DSP_LEVEL0] == SET_RESET_SET)
	{
		////計測値表示以外[0階層]をOFF
		dispsts.lcdset[SET_DSP_LEVEL0] = OFF;
		////関数を終了する
		////return
		return;
	}
	///【その他】
	else
	{
		////【計測値表示以外[1階層]がOFF】
		if(dispsts.lcdset[SET_DSP_LEVEL1] == OFF)
		{
			///// 変更選択状態をNOに設定
			set_chg_sts = NO;
			///// 計測値表示以外[1]を ON にする
			dispsts.lcdset[SET_DSP_LEVEL1] = ON;
		}
	}
	
}
//@[A110]2015-01-14 追加(壬生) end
