/****************************************************************/
/*																*/
/*	機種名		：電子式遮断器用MDU「計測表示ユニット」部		*/
/*				：												*/
/*	ファイル名	：meter_dsp_com.c								*/
/*	処理名		：計測表示プログラム(共通処理)					*/
/*																*/
/*	作成日		：2015-02-09 三並								*/
/*																*/
/*	改定[-]		：2015-02-09 三並		 						*/
/*	改定[A]		：2015-02-09 三並,香川	 						*/
/*	改定[B]		：2015-02-20 三並								*/
/*	改定[D]		：2016-06-16 香川								*/
/*	改定[H]		：2017-04-18 三並								*/
/*																*/
/****************************************************************/
/********************************************************************/
/*	＜改定履歴＞													*/
/*	[-]：シス仕(LND-B1016、LND-B1016-A)対応							*/
/*	[-10] 流用元からの変更(表示機能)								*/
/*																	*/
/*	<組合わせ試験不具合による改定>									*/
/*	[A]：シス仕(LND-B1016-A)、外仕(LND-E1017-A)対応					*/
/*	[A114] 停電時計測表示画面記憶不具合修正							*/
/*		   [障害通知書番号：NS00226]								*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[B]：シス仕(LND-B1016-B)対応									*/
/*	[B021] ：表示サイクリック(スクロール)対応						*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[D]：シス仕(LND-B1016-D)対応									*/
/*		 改定番号-1についても、同じ改定番号に含む					*/
/*	[D001] ：計測画面でITEM、PHASE、VALUEを押下した際の				*/
/*			 画面遷移を変更											*/
/*	[D002] ：メインメニュー画面でMENUを押下で						*/
/*			 計測画面に戻るように変更								*/
/*	[D005] ：電流、電圧、高調波電流のPHASEの初期値をALLに変更		*/
/*	[D005-1]：PHASEリストの並びをALLからに変更						*/
/*	[D009] ：ITEMごとのPHASE及びVALUEの値をRAM内に一時記憶し、		*/
/*			 ITEMを変更するとき、									*/
/*			 RAM内に記憶されているPHASE及びVALUEの値を読出し、		*/
/*			 その画面に遷移する処理の追加							*/
/*	[D025] ：FREEをFREE1/4,FREE2/4,FREE3/4,FREE4/4に				*/
/*			 TRIP/ALをTRIP,ALARMに表示するよう変更					*/
/*	[D026] ：ITEM_S の項目にFREEを追加								*/
/*	[D026-1]：ITEM_S設定にFREE_S追加による判定追加					*/
/*	[D027] ：ITEM_S の項目に相順(SEQ_CHK)を追加						*/
/*	[D035] ：高調波の総合Σを										*/
/*			 高調波電流値はTotal、含有率はTHDに変更					*/
/*	[D036] ：TRIP/ALARMは常に表示に変更。							*/
/*	[D037] ：検相表示で以下の何れかの条件が一致する場合、			*/
/*			 POSI/NEGAを「---」に変更								*/
/*				・相線式が1P2W、1P3W								*/
/*				・1-2相電圧または2-3相電圧が0V(測定下限以下)		*/
/*	[D038] ：最大相電流デマンド現在値項目追加						*/
/*	[D039] ：電力量(回生)で以下の条件が一致する場合に計測を行う		*/
/*				・アンペアフレームが400AF以上						*/
/*				・遮断器種別がNF									*/
/*	[D040] ：電力量(回生)は対応機種以外選択不可(非表示)とする。		*/
/*	[D046] ：用途種別がMDUブレーカ以外の時、電流以外選択不可とする。*/
/*	[D099] ：遮断器種別がNF時、漏洩電流画面を非表示に変更			*/
/*																	*/
/*	<組合わせ試験不具合による改定>									*/
/*	[E]：シス仕(LND-B1016-D)、外仕(LND-E1017-E)対応					*/
/*	[E001] MDUブレーカー以外の場合、記憶した画面表示内容が表示され	*/
/*		   ていなかったため修正										*/
/*		   [障害通知書番号：NS00260]								*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[H]：シス仕(LND-B1016-G)対応)、外仕(LND-E1017-H)対応			*/
/*	[H001]：EP/EQ設定メニュー画面 EPrメニューを表示しない			*/
/*	[H002]：ITEM_Sから電力量(回生)を削除							*/
/*																	*/
/********************************************************************/
#define		__METERDSP_SUB__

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
		void	cntrl_blink(uchar is_signal);							// 点滅表示制御								<A.4>
		const	uchar *get_dspData_DM(void);							// 表示文字取得（デマンド時限）				<A.6>
		const	uchar *get_dspData_DM_free(void);						// 表示文字取得（デマンド時限）FREE画面用	<A.6.1>※外部提供
		uchar	set_itemtbl(void);										// ITEM変更用リスト設定関数					<A.33>
		uchar	set_phasetbl(uchar item);								// PHASE変更用リスト設定関数				<A.34>
		uchar	set_valuetbl(uchar item);								// VALUE変更用リスト設定関数				<A.35>
		void	set_lcd_Hi_from_value( uchar pos);						// 高調波計測画面設定関数					<A.36>
		void	set_lcd_Ig_from_value( uchar pos);						// 漏洩電流計測画面設定関数					<A.37>
		void	chk_item_disp(void);									// 計測画面表示切替関数						<A.38>
//@ [A114] 2015-01-22 追加(三並) start
		void	set_lcdsts_teiden(void);								// 計測画面番号補正処理						<A.39>
//@ [A114] 2015-01-22 追加(三並) end
//@[B021] 2015-03-11 追加(三並) start
static	uchar	get_phase_fpos_i( uchar dispnum, uchar tblcnt);			//PHASEリストフォーカス位置取得関数(電流)		<A.40>
																		//PHASEリストフォーカス位置取得関数(高調波電流)	<A.41>
static	uchar	get_phase_fpos_hi( uchar meternum, uchar dispnum, uchar tblcnt);
static	uchar	get_phase_fpos_hp( uchar dispnum, uchar tblcnt);		//PHASEリストフォーカス位置取得関数(高調波電流(含有率))<A.42>
static	uchar	get_phase_fpos_v( uchar dispnum, uchar tblcnt);			//PHASEリストフォーカス位置取得関数(電圧)<A.43>
//@[B021] 2015-03-11 追加(三並) end
//@ [D001] 2016-06-08 追加(香川)start
		void	set_measure_guide_status(void);							// 計測画面用ガイド選択状態更新関数			<A.44>
//@ [D001] 2016-06-08 追加(香川)end
//@ [D002][D009] 2016-06-08 追加(香川)start
		void	init_meterdsp(uchar powerupflg);						// 計測画面初期化関数						<A.45>※外部提供
//@ [D002][D009] 2016-06-08 追加(香川)end
//@ [D009] 2016-06-15 追加(香川)start
		void	init_meter_disp_buff(void);								// 計測項目表示内容初期化関数				<A.46>※外部提供
		void	set_meter_disp_num(void);								// 計測項目表示内容設定関数					<A.47>
		void	get_meter_disp_num(uchar meter_num);					// 計測項目表示内容取得関数					<A.48>
//@ [D009] 2016-06-15 追加(香川)end
//@ [D002] 2016-06-08 追加(香川)start
		void	init_dispsts_meter_lcd(void);							// LCD表示状態初期化関数					<A.49>※外部提供
//@ [D002] 2016-06-08 追加(香川)end
//@ [D026] 2016-07-05 追加(香川)start
		ushort	chk_item_disp_onoff(uchar itemnum);						// FREES登録有無チェック関数				<A.50>
//@ [D026] 2016-07-05 追加(香川)end
//@ [D037] 2016-07-15 追加(香川)start
		uchar	chk_seq_disp_onoff(void);								// 検相表示有無チェック関数					<A.51>
//@ [D037] 2016-07-15 追加(香川)end
//@ [D039] 2016-07-15 追加(香川)start
		uchar	chk_REGWh_disp_onoff(void);								// 電力量(回生)表示有無チェック関数			<A.52>※外部提供
//@ [D039] 2016-07-15 追加(香川)end
//@ [D009] 2016-07-21 追加(三並)start
static	void	set_meter_phase_sel(void);								//	PHASE記憶領域選択PHASE設定処理			<A.53>
//@ [D009] 2016-07-21 追加(三並)end
//@ [D037] 2016-08-18 追加(三並)start
		void	meter_disp_init_flg_clr(void);							// 計測画面初期化フラグクリア処理			<A.54>※外部提供
//@ [D037] 2016-08-18 追加(三並)end

/********************************************************************/
/*					プログラム間共通データ							*/
/********************************************************************/
/********************************************************************/
/*					モジュール間共通データ							*/
/********************************************************************/
/********************************************************************/
/*					テーブル宣言部									*/
/********************************************************************/
//
// デマンド時限項目表示
//
static const uchar *strtbl_dmtm[DM_SET_NUM] = {
	//	デマンド時限項目表示
	"DT=  0",					// 0秒
	"DT=  2",					// 10秒		（範囲外）
	"DT=  2",					// 20秒		（範囲外）
	"DT=  2",					// 30秒		（範囲外）
	"DT=  2",					// 40秒		（範囲外）
	"DT=  2",					// 50秒		（範囲外）
	"DT=  1",					// 60秒		／ 1分
	"DT=  2",					// 120秒	／ 2分
	"DT=  3",					// 180秒	／ 3分
	"DT=  4",					// 240秒	／ 4分
	"DT=  5",					// 300秒	／ 5分
	"DT=  6",					// 360秒	／ 6分
	"DT=  7",					// 420秒	／ 7分
	"DT=  8",					// 480秒	／ 8分
	"DT=  9",					// 540秒	／ 9分
	"DT= 10",					// 600秒	／ 10分
	"DT= 11",					// 660秒	／ 11分
	"DT= 12",					// 720秒	／ 12分
	"DT= 13",					// 780秒	／ 13分
	"DT= 14",					// 840秒	／ 14分
	"DT= 15",					// 900秒	／ 15分
	"DT=  2",					// 1200秒	（範囲外）
	"DT=  2",					// 1500秒	（範囲外）
	"DT=  2"					// 1800秒	（範囲外）
};

static const uchar *strtbl_dmtm_free[DM_SET_NUM] = {
	//	デマンド時限項目表示
	" 0min",					// 0秒
	" 2min",					// 10秒		（範囲外）
	" 2min",					// 20秒		（範囲外）
	" 2min",					// 30秒		（範囲外）
	" 2min",					// 40秒		（範囲外）
	" 2min",					// 50秒		（範囲外）
	" 1min",					// 60秒		／ 1分
	" 2min",					// 120秒	／ 2分
	" 3min",					// 180秒	／ 3分
	" 4min",					// 240秒	／ 4分
	" 5min",					// 300秒	／ 5分
	" 6min",					// 360秒	／ 6分
	" 7min",					// 420秒	／ 7分
	" 8min",					// 480秒	／ 8分
	" 9min",					// 540秒	／ 9分
	"10min",					// 600秒	／ 10分
	"11min",					// 660秒	／ 11分
	"12min",					// 720秒	／ 12分
	"13min",					// 780秒	／ 13分
	"14min",					// 840秒	／ 14分
	"15min",					// 900秒	／ 15分
	" 2min",					// 1200秒	（範囲外）
	" 2min",					// 1500秒	（範囲外）
	" 2min"						// 1800秒	（範囲外）
};
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 点滅表示制御												
  ﾓｼﾞｭｰﾙ番号	: A.4														
  機能 			: 点滅表示項目の点滅制御を行う。							
  呼出し		: void cntrl_blink(uchar is_signal)							
  引数			: 点滅表示項目の有無										
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void cntrl_blink(
uchar is_signal		//点滅表示項目の有無
)
{
	/// 【点滅制御がON】
	if (is_signal == ON)
	{
		//// 【点滅なし】
		if (dispcnt.blink_cnt == OFF)
		{
			///// 点滅制御中
			dispcnt.blink_cnt = ON;
			///// 【汎用タイマリード(1ms毎) <LIB.3>が0】
			if (LIB_com_tim_read_1ms(D_TIM_1MS_DISP_BLNK) == 0)
			{
				////// タイマカウンタ（表示点滅用）が動作していないことを確認し点灯
				dispcnt.blink_sts = ON;
			}
			///// タイマカウンタ（表示点滅用）← 500ms
			///// 汎用タイマライト(1ms毎) <LIB.4>
			LIB_com_tim_write_1ms(D_TIM_1MS_DISP_BLNK, 500);
		}
		////【点滅制御中】
		else
		{
			///// 【汎用タイマリード(1ms毎) <LIB.3>が0】
			if (LIB_com_tim_read_1ms(D_TIM_1MS_DISP_BLNK) == 0)	
			{
				////// タイマカウンタ（表示点滅用）のカウントアップで点灯／消灯を切替
				if (dispcnt.blink_sts == ON)
				{
					///////消灯
					dispcnt.blink_sts = OFF;
				}
				//////【その他】
				else
				{
					///////点灯
					dispcnt.blink_sts = ON;
				}
				////// タイマカウンタ（表示点滅用）← 500ms
				////// 汎用タイマライト(1ms毎) <LIB.4>
				LIB_com_tim_write_1ms(D_TIM_1MS_DISP_BLNK, 500);
			}
		}
	}
	///【点滅なし】
	else
	{
		//// 点滅制御なし
		dispcnt.blink_cnt = OFF;
		//// 点灯
		dispcnt.blink_sts = ON;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 表示文字取得（デマンド時限）								
  ﾓｼﾞｭｰﾙ番号	: A.6														
  機能 			: デマンド時限の設定値に該当する表示文字列を返す。			
  呼出し		: const uchar *get_dspData_DM(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
const uchar *get_dspData_DM(void)
{
	ushort	dm;				///ローカルデータ：デマンド値  
	/// 設定値モニタデータ(MDU設定データ(デマンド時限))から値を読込む
	dm = d_set_mon.mdu.dm;
	///【設定値モニタデータがデマンド時限設定数以上】
	if (dm >= DM_SET_NUM) 
	{
		////デマンド値に120秒を格納
		dm = DM_TM_120S;
	}
	///return(strtbl_dmtm[dm])
	return (strtbl_dmtm[dm]);
}
//@[-10] 2014-09-30 追加 (三並) start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 表示文字取得（デマンド時限）								
  ﾓｼﾞｭｰﾙ番号	: A.6.1														
  機能 			: デマンド時限の設定値に該当する表示文字列を返す。			
  呼出し		: const uchar *get_dspData_DM_free(void)					
  引数			: なし														
  戻り値		: なし														
  備考			: FREE画面用文字列取得										
 ****************************************************************************/
const uchar *get_dspData_DM_free(void)
{
	ushort	dm;				///ローカルデータ：デマンド値 	
	// 設定値モニタデータ(MDU設定データ(デマンド時限))から値を読込む
	dm = d_set_mon.mdu.dm;
	///【設定値モニタデータがデマンド時限設定数以上】
	if (dm >= DM_SET_NUM) 
	{
		////デマンド値に120秒を格納
		dm = DM_TM_120S;
	}
	///return(strtbl_dmtm_free[dm])
	return (strtbl_dmtm_free[dm]);
}
//@[-10] 2014-09-30 追加 (三並) end
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ITEM変更用リスト設定関数									
  ﾓｼﾞｭｰﾙ番号	: A.33														
  機能 			: ISELの設定に従い、ITEM選択画面を共通テーブルに設定する。	
  呼出し		: uchar set_itemtbl(void)									
  引数			: なし														
  戻り値		: テーブルに設定した個数を返す								
  備考			: なし														
 ****************************************************************************/
uchar set_itemtbl(void)
{
	uchar tblcnt = 0;						///ローカルデータ：テーブルカウンタ(初期値:0)
	uchar fpos = 0;							///ローカルデータ：フォーカス位置(初期値:0)
	uchar i = 0;							///ローカルデータ：カウンタ(初期値:0)
	uchar itemnum = backup_meter_num;		///ローカルデータ：アイテムメニュー(初期値:計測値種別番号(バックアップ))

	///【アイテムメニューチェック】
	switch(itemnum)
	{
		////  高調波電流（最大値) または
		case DISP_HI_MAX:		
		////  高調波電流（デマンド値）の時
		case DISP_HI_DEMD:		
			/////アイテムメニューに高調波電流（最大値）（デマンド値）を格納
			itemnum = ITEM_HI_A;
			break;
		////  高調波電流（含有率）
		case DISP_HI_2:			
			/////アイテムメニューに高調波電流（含有率）を格納	
			itemnum = ITEM_HI_PCT;
			break;
		////  漏洩電流
		case DISP_IG:			
			/////アイテムメニューに漏洩電流を格納
			itemnum = ITEM_IG;
			break;
//@ [D025] 2016-06-09 変更(香川)start
//@		////  free画面
//@		case DISP_FREE:			
//@			/////アイテムメニューにfree画面を格納
//@			itemnum = ITEM_FREE;
		////  free1画面
		case DISP_FREE_1:
			/////アイテムメニューにfree1画面を格納
			itemnum = ITEM_FREE_1;
			break;
		////  free2画面
		case DISP_FREE_2:
			/////アイテムメニューにfree2画面を格納
			itemnum = ITEM_FREE_2;
			break;
		////  free3画面
		case DISP_FREE_3:
			/////アイテムメニューにfree3画面を格納
			itemnum = ITEM_FREE_3;
			break;
		////  free4画面
		case DISP_FREE_4:
			/////アイテムメニューにfree4画面を格納
			itemnum = ITEM_FREE_4;
//@ [D025] 2016-06-09 変更(香川)end
			break;
		////  トリップ画面 または
		case DISP_TRIP:		
		////  アラーム画面 の時
//@ [D025] 2016-06-09 追加(香川)start
			/////アイテムメニューにトリップ画面を格納	
			itemnum = ITEM_TRIP;
			break;
//@ [D025] 2016-06-09 追加(香川)end
		case DISP_AL:		
//@ [D025] 2016-06-09 変更(香川)start
//@			/////アイテムメニューにトリップ/アラーム画面を格納	
//@			itemnum = ITEM_TRIP_AL;
			/////アイテムメニューにアラーム画面を格納	
			itemnum = ITEM_ALARM;
//@ [D025] 2016-06-09 変更(香川)end
			break;
		////  検相画面
		case DISP_SEQ:			
			/////アイテムメニューに検相画面を格納
			itemnum = ITEM_SEQ;
			break;
		////【その他】
		default:
			/////無処理
			break;
	}

	///Loop 1 start
	for(i=0;i<(ITEM_MAX);i++)
	{
//@ [D026][D027] 2016-07-05 変更(香川)start
//@		//// ISELが非表示に設定されている場合は、リストから外す。
//@		//// FREE画面は2項目の何れかに登録がある場合、表示する。
//@		////【ISELとISEL設定値確認用テーブルのマスク値が0以外 または free画面の2項目何れかに登録がある場合】
//@		if( ( (lcd_set.lcd3.meter_view & isel_chk_tbl[i]) != 0 ) ||
//@			( i == ITEM_SEQ ) || (i == ITEM_FREE) )
		////【ITEM表示有無がONの場合】
		if (chk_item_disp_onoff(i) != OFF)
//@ [D026][D027] 2016-07-05 変更(香川)end
		{
			/////【アイテムメニューがカウンタ値】
			if(itemnum == i)
			{
				//フォーカス位置をテーブルカウンタに設定
				fpos = tblcnt;
			}
			///// メニュー表示用アイテムNo.格納 にカウンタ値を格納
			com_menu_tbl[tblcnt] = i;						
			///// メニュー表示用文字列格納にITEM表示文字列を格納
			com_view_tbl[tblcnt] = (uchar *)strtbl_item[i];
			/////テーブルカウンタをインクリメント
			tblcnt++;
		}
	}
	///Loop 1 end
	///【テーブルカウンタ】
	if(tblcnt)
	{
		////メニュー表示用アイテム数にテーブルカウンタを代入
		com_menu_tblcnt = tblcnt;
		////メニュー表示用フォーカス位置にフォーカス位置を代入
		com_menu_fpos = fpos;
		////メニュー表示開始位置を0クリア
		com_menu_viewpos = 0;
	}
	///return(tblcnt)
	return(tblcnt);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: PHASE変更用リスト設定関数									
  ﾓｼﾞｭｰﾙ番号	: A.34														
  機能 			: ITEMによるPHASE選択画面を共通テーブルに設定する。			
  呼出し		: uchar set_phasetbl(uchar item)							
  引数			: uchar item itemNo											
  戻り値		: テーブルに設定した個数を返す								
  備考			: なし														
 ****************************************************************************/
uchar set_phasetbl(
uchar item					//アイテムナンバー
)
{
	uchar tblcnt = 0;				///ローカルデータ：テーブルカウンタ(初期値:0)
	uchar i = 0;					///ローカルデータ：カウンタ(初期値:0)
	uchar maxcnt = 0;				///ローカルデータ：マックスカウンタ(初期値:0)
//@[B021] 2015-03-11 追加(三並) start
	uchar fpos = 0;					///ローカルデータ：フォーカス位置(初期値:0)
//@[B021] 2015-03-11 追加(三並) end

	///【極数が3 または (機種がNF かつ CT定格電流が250以下)】
	if ((d_set_mon.etr.etr1.pole == POLE_3)
	 || ((d_set_mon.etr.etr1.btype != NF) && (d_set_mon.etr.etr1.ict <= CT_RATIO_250A)))
	{
		////【アイテムナンバーが 電圧】
		if(item == ITEM_V)
		{
			/////マックスカウンタを5にする
			maxcnt = 5;
		}
		////【その他】
		else
		{
			/////マックスカウンタを4にする
			maxcnt = 4;
		}
	}
	///【その他】
	else
	{
		////【アイテムナンバーが 電圧】
		if(item == ITEM_V)
		{
			/////マックスカウンタを9にする
			maxcnt = 9;
		}
		else
		////【その他】
		{
			/////マックスカウンタを5にする
			maxcnt = 5;
		}
		
	}
	
	///【アイテムナンバーチェック】
	switch(item)
	{
		////  電流
		case ITEM_I:	
		////  高調波電流（実効値）（最大値）（デマンド値）		
		case ITEM_HI_A:		
		////  高調波電流（含有率）
		case ITEM_HI_PCT:	
//@[B021] 2015-03-11 追加(三並) start
			////【アイテムナンバーが電流の場合】
			if(item == ITEM_I)
			{
				////// PHASEリスト位置取得関数(電流)を実行する。
				fpos = get_phase_fpos_i(backup_disp_num,maxcnt);
			}
			////【アイテムナンバーが高調波電流の場合】
			else if(item == ITEM_HI_A)
			{
				////// PHASEリストフォーカス位置取得関数(高調波電流)を実行する。
				fpos = get_phase_fpos_hi(backup_meter_num,backup_disp_num,maxcnt);
			}
			////【その他】
			else
			{
				////// PHASEリストフォーカス位置取得関数(高調波電流(含有率))を実行する
				fpos = get_phase_fpos_hp(backup_disp_num,maxcnt);
			}
			////【フォーカス位置がPHASEリストフォーカスエラーの場合】
			if(fpos == PHASE_FPOS_ERR)
			{
				//////相選択不可の為、テーブルカウンタを0にする。
				maxcnt = 0;
			}
//@[B021] 2015-03-11 追加(三並) end

			/////Loop 1 start
			for(i=0;i<maxcnt;i++)
			{
//@ [D005-1] 2016-07-15 変更(香川)start
//@				//////【カウンタが(マックスカウンタ-1)】
//@				if(i==(maxcnt -1))
				//////【全相の場合】
				if (i == 0)
//@ [D005-1] 2016-07-15 変更(香川)end
				{
//@ [D009] 2016-07-15 変更(三並)start
//@					/////// メニュー表示用アイテムNo.格納にALL(4)を格納	
//@					com_menu_tbl[tblcnt] = 4;
					/////// メニュー表示用アイテムNo.格納にALL(0)を格納	
					com_menu_tbl[tblcnt] = PHASE_ALL;
//@ [D009] 2016-07-15 変更(三並)end
					/////// メニュー表示用文字列格納に"ALL"を格納	
					com_view_tbl[tblcnt] = strtbl_phase[4];
				}
				//////【1～N相の場合】
				else
				{
					/////// メニュー表示用アイテムNo.格納に1～3を格納	
					com_menu_tbl[tblcnt] = i;		
					/////// メニュー表示用文字列格納にPHASE表示文字列の文字列をを格納	
//@ [D005-1] 2016-07-15 変更(香川)start
//@					com_view_tbl[tblcnt] = strtbl_phase[i];
					com_view_tbl[tblcnt] = strtbl_phase[i - 1];
//@ [D005-1] 2016-07-15 変更(香川)end
				}
				//////テーブルカウンタをインクリメント
				tblcnt++;
			}
			/////Loop 1 end
			break;
		////電圧
		case ITEM_V:	
//@[B021] 2015-03-11 追加(三並) start
			///// PHASEリストフォーカス位置取得関数(電圧)を実行する
			fpos = get_phase_fpos_v(backup_disp_num,maxcnt);
			////【フォーカス位置がPHASEリストフォーカスエラーの場合】
			if(fpos == PHASE_FPOS_ERR)
			{
				//////相選択不可の為、テーブルカウンタを0にする。
				maxcnt = 0;
			}
//@[B021] 2015-03-11 追加(三並) end
			/////Loop 2 start	
			for(i=0;i<maxcnt;i++)
			{
				//////【マックスカウンタが9の時(N相表示あり)】
				if(maxcnt == V_ALL_MAX)
				{
//@ [D005-1] 2016-07-15 変更(香川)start
//@					////////【カウンタが(マックスカウンタ-3)】
//@					if(i == (maxcnt-3))
					////////【平均の場合】
					if (i == (maxcnt - 1))
//@ [D005-1] 2016-07-15 変更(香川)end
					{//" AVE      ",
//@ [D009] 2016-07-15 変更(三並)start
//@						///////// メニュー表示用アイテムNo.格納にAVE(6)を格納	
//@						com_menu_tbl[tblcnt] = 6;		
						///////// メニュー表示用アイテムNo.格納にAVE(8)を格納	
						com_menu_tbl[tblcnt] = PHASE_VN_AVE;		
//@ [D009] 2016-07-15 変更(三並)end
						///////// メニュー表示用文字列格納に"AVE"を格納	
						com_view_tbl[tblcnt] = strtbl_phase[11];
					}
//@ [D005-1] 2016-07-15 変更(香川)start
//@					////////【カウンタが(マックスカウンタ-2)】
//@					else if(i==(maxcnt-2))
					////////【全相の場合】
					else if (i == 0)
//@ [D005-1] 2016-07-15 変更(香川)end
					{
//@ [D009] 2016-07-15 変更(三並)start
//@						///////// メニュー表示用アイテムNo.格納にALL(7)を格納
//@						com_menu_tbl[tblcnt] = 7;	
						///////// メニュー表示用アイテムNo.格納にALL(0)を格納
						com_menu_tbl[tblcnt] = PHASE_V_ALL;	
//@ [D009] 2016-07-15 変更(三並)end
						///////// メニュー表示用文字列格納に"ALL"を格納	
						com_view_tbl[tblcnt] = strtbl_phase[4];
					}
//@ [D005-1] 2016-07-15 変更(香川)start
//@					////////【カウンタが(マックスカウンタ-1)】
//@					else if(i==(maxcnt-1))
					////////【全相(N)の場合】
					else if (i == PHASE_V_ALLN)
//@ [D005-1] 2016-07-15 変更(香川)end
					{
//@ [D009] 2016-07-15 変更(三並)start
//@						///////// メニュー表示用アイテムNo.格納にALL(N)(8)を格納
//@						com_menu_tbl[tblcnt] = 8;	
						///////// メニュー表示用アイテムNo.格納にALL(N)(4)を格納
						com_menu_tbl[tblcnt] = PHASE_V_ALLN;	
//@ [D009] 2016-07-15 変更(三並)end
						///////// メニュー表示用文字列格納に"ALL"を格納	
						com_view_tbl[tblcnt] = strtbl_phase[12];
					}
//@ [D005-1] 2016-07-15 変更(香川)start
//@					////////【その他】
//@					else
//@					{
//@						///////// メニュー表示用アイテムNo.格納にカウンタを格納
//@						com_menu_tbl[tblcnt] = i;		
//@						///////// メニュー表示用文字列格納にPHASE表示文字列の文字列をを格納
//@						com_view_tbl[tblcnt] = strtbl_phase[5+i];
//@					}
					////////【1-2相～3-1相の場合】
					else if (i < PHASE_V_ALLN)
					{
						///////// メニュー表示用アイテムNo.格納に1-2～3-1(1～3)を格納
						com_menu_tbl[tblcnt] = i;
						///////// メニュー表示用文字列格納にPHASE表示文字列の文字列をを格納
						com_view_tbl[tblcnt] = strtbl_phase[5 + (i - 1)];
					}
					////////【1-N相～3-N相の場合】
					else
					{
						///////// メニュー表示用アイテムNo.格納に1-N～3-N(5～7)を格納
						com_menu_tbl[tblcnt] = i;
						///////// メニュー表示用文字列格納にPHASE表示文字列の文字列をを格納
						com_view_tbl[tblcnt] = strtbl_phase[5 + (i - 2)];
					}
//@ [D005-1] 2016-07-15 変更(香川)end
				}
				//////【その他(N相表示なし)】
				else
				{
//@ [D005-1] 2016-07-15 変更(香川)start
//@					////////【カウンタが(マックスカウンタ-2)】
//@					if(i == (maxcnt-2))
					////////【平均の場合】
					if (i == (maxcnt-1))
//@ [D005-1] 2016-07-15 変更(香川)end
					{//" AVE      ",
//@ [D009] 2016-07-15 変更(三並)start
//@						///////// メニュー表示用アイテムNo.格納にAVE(6)を格納
//@						com_menu_tbl[tblcnt] = 6;		
						///////// メニュー表示用アイテムNo.格納にAVE(8)を格納
						com_menu_tbl[tblcnt] = PHASE_VN_AVE;		
//@ [D009] 2016-07-15 変更(三並)end
						///////// メニュー表示用文字列格納に"AVE"を格納	
						com_view_tbl[tblcnt] = strtbl_phase[11];
					}
//@ [D005-1] 2016-07-15 変更(香川)start
//@					////////【カウンタが(マックスカウンタ-1)】
//@					else if(i==(maxcnt-1))
					////////【全相の場合】
					else if (i == 0)
//@ [D005-1] 2016-07-15 変更(香川)end
					{//" ALL      ",
//@ [D009] 2016-07-15 変更(三並)start
//@						///////// メニュー表示用アイテムNo.格納にALL(7)を格納
//@						com_menu_tbl[tblcnt] = 7;	
						///////// メニュー表示用アイテムNo.格納にALL(0)を格納
						com_menu_tbl[tblcnt] = PHASE_V_ALL;	
//@ [D009] 2016-07-15 変更(三並)end
						///////// メニュー表示用文字列格納に"ALL"を格納	
						com_view_tbl[tblcnt] = strtbl_phase[4];
					}
					////////【1-2～3-1相の場合】
					else
					{
						///////// メニュー表示用アイテムNo.格納にカウンタを格納
						com_menu_tbl[tblcnt] = i;		
//@ [D005-1] 2016-07-15 変更(香川)start
//@						///////// メニュー表示用文字列格納にPHASE表示文字列の文字列をを格納
//@						com_view_tbl[tblcnt] = strtbl_phase[5+i];
						///////// メニュー表示用文字列格納にPHASE表示文字列の文字列をを格納
						com_view_tbl[tblcnt] = strtbl_phase[5 + (i - 1)];
//@ [D005-1] 2016-07-15 変更(香川)end
					}
				}
				
				//////テーブルカウンタをインクリメント
				tblcnt++;
			}
			/////Loop 2 end
			break;
		////その他
		default:
			/////無処理
			break;
	}
	///【テーブルカウンタ】
	if(tblcnt)
	{
		////メニュー表示用アイテム数にテーブルカウンタを代入
		com_menu_tblcnt = tblcnt;
//@[B021] 2015-03-11 変更(三並) start
//@		////メニュー表示用フォーカス位置にフォーカス位置を代入
//@		com_menu_fpos = 0;
		////メニュー表示用フォーカス位置にフォーカス位置を代入
		com_menu_fpos = fpos;
//@[B021] 2015-03-11 変更(三並) end
		////メニュー表示開始位置を0クリア
		com_menu_viewpos = 0;
	}
	///return(tblcnt)
	return(tblcnt);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: VALUE変更用リスト設定関数									
  ﾓｼﾞｭｰﾙ番号	: A.35														
  機能 			: ITEM,PHASEによるVALUE選択画面を共通テーブルに設定する。	
  呼出し		: uchar set_valuetbl(uchar item)							
  引数			: uchar item アイテムNo										
  戻り値		: テーブルに設定した個数を返す								
  備考			: 															
 ****************************************************************************/
uchar set_valuetbl(
uchar item					//アイテムナンバー
)
{
	uchar tblcnt = 0;			///ローカルデータ：テーブルカウンタ(初期値:0)
	uchar i = 0;				///ローカルデータ：カウンタ(初期値:0)
//@[B021] 2015-03-11 追加(三並) start
	uchar fpos = 0;					///ローカルデータ：フォーカス位置(初期値:0)
//@[B021] 2015-03-11 追加(三並) end

	///【アイテムナンバーチェック】
	switch(item)
	{
		////  電圧 または
		case ITEM_V:		
		////  力率の時
		case ITEM_PF:
			///// メニュー表示用アイテムNo.格納		
			com_menu_tbl[0] = 0;	
			///// メニュー表示用文字列格納
			com_view_tbl[0] = strtbl_value[0];
			///// メニュー表示用アイテムNo.格納
			com_menu_tbl[1] = 3;		
			///// メニュー表示用文字列格納
			com_view_tbl[1] = strtbl_value[3];
			///// テーブルカウンタに2を代入する
			tblcnt = 2;
//@[B021] 2015-03-11 追加(三並) start
			/////【電圧】
			if(item == ITEM_V)
			{
				//////【画面番号(バックアップ)が9(MAX_ALL)】
				if(backup_disp_num == V_ALL_MAX)
				{
					////MAXをフォーカス位置とする。
					fpos = 1;
				}
				//////【その他】
				else
				{
					////先頭をフォーカス位置とする。
					fpos = 0;
				}
			}
			/////【その他】
			else
			{
				//////画面番号(バックアップ)をフォーカス位置とする。
				fpos = backup_disp_num;
			}
//@[B021] 2015-03-11 追加(三並) end
			break;
		////  電流 または
		case ITEM_I:		
//@ [D046] 2016-08-17 追加(三並)start
			/// 【用途別種別がMDUブレーカ以外の場合】
			if (d_set_mon.etr.etr1.utype != MDU_BRKR)
			{
				//////計測表示は現在値のみのためアイテム数を0とする。
				tblcnt = 0;
				break;
			}
//@ [D046] 2016-08-17 追加(三並)end
		////  電力 または
		case ITEM_P:		
		////  無効電力 または
		case ITEM_Q:		
		////  電力量(消費) または
		case ITEM_I_EP:		
		////  無効電力量 または
		case ITEM_EQ:	
			///// メニュー表示用アイテムNo.格納
			com_menu_tbl[0] = 0;		
			///// メニュー表示用文字列格納
			com_view_tbl[0] = strtbl_value[0];
			///// メニュー表示用アイテムNo.格納
			com_menu_tbl[1] = 1;	
			///// メニュー表示用文字列格納
			com_view_tbl[1] = strtbl_value[1];
			///// メニュー表示用アイテムNo.格納
			com_menu_tbl[2] = 2;	
			///// メニュー表示用文字列格納
			com_view_tbl[2] = strtbl_value[2];
			///// テーブルカウンタに3を代入する
			tblcnt = 3;
//@[B021] 2015-03-11 追加(三並) start
			/////【電流】
			if(item == ITEM_I)
			{
//@ [D038] 2016-07-19 追加(三並)start
				////// メニュー表示用アイテムNo.格納
				com_menu_tbl[3] = 3;
				////// メニュー表示用文字列格納
				com_view_tbl[3] = strtbl_value[VALUE_CHR_DMXP_A];
				////// テーブルカウンタに4を代入する
				tblcnt = 4;
				//////【画面番号(バックアップ)が11(D_MAX_P)】
				if(backup_disp_num == A_MAX_DMD_CUR)
				{
					////D_MAX_Pをフォーカス位置とする。
					fpos = 3;
				}
				else
//@ [D038] 2016-07-19 追加(三並)end
				//////【画面番号(バックアップ)が10(D_MAX)】
				if(backup_disp_num == A_DMD_MAX)
				{
					////D_MAXをフォーカス位置とする。
					fpos = 2;
				}
				//////【画面番号(バックアップ)がデマンド】
				else if( ( (backup_disp_num >= A_1_DMD) && (backup_disp_num <= A_N_DMD) )
						 || (backup_disp_num == A_ALL_DMD) )
				{
					////DEMANDをフォーカス位置とする。
					fpos = 1;
				}
				//////【その他】
				else
				{
					////先頭をフォーカス位置とする。
					fpos = 0;
				}
			}
			/////【その他】
			else
			{
				//////画面番号(バックアップ)をフォーカス位置とする。
				fpos = backup_disp_num;
			}
//@[B021] 2015-03-11 追加(三並) end
			break;
		////  漏洩電流の時
		case ITEM_IG:	
			/////Loop 1 start
			for(i = 0;i<IO_MAX;i++)
			{
				////// メニュー表示用アイテムNo.格納
				com_menu_tbl[i] = IO_CURRENT+i;
				///// メニュー表示用文字列格納
				com_view_tbl[i] = strtbl_value[VALUE_CHR_CUF_IG+i];
				tblcnt++;
			}
//@[B021] 2015-03-11 追加(三並) start
			/////【画面番号(バックアップ)漏電範囲内】
			if(backup_disp_num < IO_MAX)
			{
				//////画面番号(バックアップ)をフォーカス位置とする。
				fpos = change_ig_v[backup_disp_num];
			}
//@[B021] 2015-03-11 追加(三並) end
			/////Loop 1 end
			break;
		////  高調波電流（実効値）（最大値）（デマンド値）
		case ITEM_HI_A:	
			/////Loop 2 start
			for(i = 0;i<VALUE_HI_MAX;i++)
			{
				////// メニュー表示用アイテムNo.格納
				com_menu_tbl[i] = i;
				//////【19次より小さい場合】
				if(i <= VALUE_HI_19TH_CU)
				{
					/////// メニュー表示用文字列格納
					com_view_tbl[i] = strtbl_value[VALUE_CHR_TOTAL_CU+i];
				}
				/////【デマンド値の場合】
				else if(i == VALUE_HI_DEMAND)
				{
					/////// メニュー表示用文字列格納
					com_view_tbl[i] = strtbl_value[VALUE_CHR_DEMAND];
				}
				/////【デマンド最大値の場合】
				else if(i == VALUE_HI_D_MAX)
				{
					/////// メニュー表示用文字列格納
					com_view_tbl[i] = strtbl_value[VALUE_CHR_D_MAX];
				}
				/////【最大値の場合】
				else
				{
					/////// メニュー表示用文字列格納
					com_view_tbl[i] = strtbl_value[( VALUE_CHR_1ST_MX +(i - VALUE_HI_1ST_MX))];
				}
				////// テーブルカウンタをインクリメントする
				tblcnt++;
			}
			/////Loop 2 end
//@[B021] 2015-03-11 追加(三並) start
			/////【画面番号(バックアップ)が高調波(実効値)】
			if(backup_meter_num == DISP_HI_1)
			{
				/////画面番号(バックアップ)を2相総合高調波現在値で割った余りをフォーカス位置とする。
				fpos = (backup_disp_num % HI_A_2_CUR_TOTAL);
			}
			/////【画面番号(バックアップ)が高調波(最大値)】
			else if(backup_meter_num == DISP_HI_MAX)
			{
				//////画面番号(バックアップ)を高調波VALUEリストに補正してフォーカス位置とする。
				fpos = VALUE_HI_1ST_MX + backup_disp_num;
			}
			/////【その他】
			else
			{
				//////【画面番号(バックアップ)が高調波(デマンド最大値)】
				if(backup_disp_num == HI_A_DMD_MAX)
				{
					//////デマンド最大値をフォーカス位置とする。
					fpos = VALUE_HI_D_MAX;
				}
				//////【その他】
				else
				{
					//////デマンド値をフォーカス位置とする。
					fpos = VALUE_HI_DEMAND;
				}
			}
//@[B021] 2015-03-11 追加(三並) end
			break;
		////  高調波電流（含有率）
		case ITEM_HI_PCT:	
			/////Loop 3 start
			for(i = 0;i<HI_PCT_2_CUR_TOTAL;i++)
			{
				//////【カウンタが基本高調波含有率現在値の場合】
				if(i == HI_PCT_1_CUR_1ST)
				{
					///////基本高調波含有率現在値は表示なし。
					continue;
				}
				////// メニュー表示用アイテムNo.格納
				com_menu_tbl[tblcnt] = i;	
//@ [D035] 2016-07-15 変更(香川)start
//@				////// メニュー表示用文字列格納
//@				com_view_tbl[tblcnt] = strtbl_value[i+4];
				////// 【総合高調波含有率の場合】
				if (i == HI_PCT_1_CUR_TOTAL)
				{
					/////// メニュー表示用文字列格納
					com_view_tbl[tblcnt] = METER_STR_HI_PCT_TOTAL;
				}
				////// 【各次高調波含有率の場合】
				else
				{
					/////// メニュー表示用文字列格納
					com_view_tbl[tblcnt] = strtbl_value[i+4];
				}
//@ [D035] 2016-07-15 変更(香川)end
				////// テーブルカウンタをインクリメント
				tblcnt++;
			}
			/////Loop 3 end
//@[B021] 2015-03-11 追加(三並) start
			/////画面番号(バックアップ)を2相総合高調波含有率現在値で割った余りをフォーカス位置とする。
			fpos = (backup_disp_num % HI_PCT_2_CUR_TOTAL);
			/////【フォーカス位置が１超過(2～ALL)】
			if(fpos > 1)
			{
				//////フォーカス位置をデクリメント(1stがないためその分フォーカスを下げる)
				fpos--;
			}
//@[B021] 2015-03-11 追加(三並) end
			break;
		////  電力量(回生)または
		case ITEM_EPREG:	
		////  周波数または
		case ITEM_HZ:		
		////その他の時
		default:
			//無処理
			break;
	}
	///【テーブルカウンタ】
	if(tblcnt)
	{
		////メニュー表示用アイテム数にテーブルカウンタを代入
		com_menu_tblcnt = tblcnt;
//@[B021] 2015-03-11 変更(三並) start
//@		////メニュー表示用フォーカス位置を0クリア
//@		com_menu_fpos = 0;
		////メニュー表示用フォーカス位置にフォーカス位置を代入
		com_menu_fpos = fpos;
//@[B021] 2015-03-11 変更(三並) end
		//メニュー表示開始位置を0クリア
		com_menu_viewpos = 0;
	}
	///return(tblcnt)
	return(tblcnt);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 高調波計測画面設定関数									
  ﾓｼﾞｭｰﾙ番号	: A.36														
  機能 			: VALUE選択画面より高調波計測画面を設定する。				
  呼出し		: void set_lcd_Hi_from_value(uchar pos)						
  引数			: uchar pos VALUE選択位置									
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void set_lcd_Hi_from_value(
uchar pos				//VALUE選択位置
)
{
	///【リスト選択位置】
	switch(com_menu_tbl[pos])
	{
		////【総合現在値の場合】
		case	VALUE_HI_TOTAL_CU:
		////【基本波現在値の場合】
		case	VALUE_HI_1ST_CU:
		////【3次現在値の場合】
		case	VALUE_HI_3RD_CU:
		////【5次現在値の場合】
		case	VALUE_HI_5TH_CU:
		////【7次現在値の場合】
		case	VALUE_HI_7TH_CU:
		////【9次現在値の場合】
		case	VALUE_HI_9TH_CU:
		////【11次現在値の場合】
		case	VALUE_HI_11TH_CU:
		////【13次現在値の場合】
		case	VALUE_HI_13TH_CU:
		////【15次現在値の場合】
		case	VALUE_HI_15TH_CU:
		////【17次現在値の場合】
		case	VALUE_HI_17TH_CU:
		////【19次現在値の場合】
		case	VALUE_HI_19TH_CU:
			/////計測値種別番号に計測種別番号(高調波電流現在値)を格納	
			dispsts.meter.lcd.meter_num = DISP_HI_1;

			/////【計測値種別番号(バックアップ)を確認する。】
			switch(backup_meter_num)
			{
				//////【計測値種別番号(バックアップ)が高調波電流（最大値）の場合】
				case DISP_HI_MAX:
//@ [D009] 2016-07-19 変更(三並) start
//@					/////// 画面番号に1相総合高調波現在値+メニュー表示用フォーカス位置)を格納
//@					dispsts.meter.lcd.disp_num = HI_A_1_CUR_TOTAL + pos;
					///////【PHASE記憶領域(高調波電流)が 0("ALL"表示)の場合】
					if( meter_phase_sel[PHASE_HI] == PHASE_ALL )
					{
						//////// 画面番号に各相総合高調波現在値+メニュー表示用フォーカス位置)を格納
						dispsts.meter.lcd.disp_num = HI_A_ALL_CUR_TOTAL + pos;
					}
					else
					{
						//////// 画面番号にオフセット((PHASE記憶領域(高調波電流)-1)*1相総合高調波現在値)+メニュー表示用フォーカス位置)を格納
						dispsts.meter.lcd.disp_num = ( ( meter_phase_sel[PHASE_HI] - 1 ) * HI_A_2_CUR_TOTAL) + pos;
					}
//@ [D009] 2016-07-19 変更(三並) end
					break;
				//////【計測値種別番号(バックアップ)が高調波電流（デマンド）の場合】
				case DISP_HI_DEMD:
//@ [D005] 2016-06-20 変更(香川)start
//@					///////【画面番号(バックアップ)が全相高調波(総合)デマンド最大値 又は 1相高調波(総合)デマンド値の場合】
//@					if( ( backup_disp_num == HI_A_DMD_MAX) || (backup_disp_num == HI_A_1_DMD))
					///////【画面番号(バックアップ)が全相高調波(総合)デマンド最大値の場合】
					if (backup_disp_num == HI_A_DMD_MAX)
					{
//@ [D009] 2016-07-19 変更(三並) start
//@						//////// 画面番号に各相総合高調波現在値+メニュー表示用フォーカス位置)を格納
//@						dispsts.meter.lcd.disp_num = HI_A_ALL_CUR_TOTAL + pos;
						//※旧リストの並び1相(0)、2相(1)、3相(2)、4相(3)、ALL(4) -(5)※未使用
						////////【PHASE記憶領域(高調波電流)が 0("ALL"表示)の場合】
						if( meter_phase_sel[PHASE_HI] == PHASE_ALL )
						{
							///////// 画面番号に各相総合高調波現在値+メニュー表示用フォーカス位置)を格納
							dispsts.meter.lcd.disp_num = HI_A_ALL_CUR_TOTAL + pos;
						}
						else
						{
							///////// 画面番号にオフセット((PHASE記憶領域(高調波電流)-1)*1相総合高調波現在値)+メニュー表示用フォーカス位置)を格納
							dispsts.meter.lcd.disp_num = ( ( meter_phase_sel[PHASE_HI] - 1 ) * HI_A_2_CUR_TOTAL) + pos;
						}
//@ [D009] 2016-07-19 変更(三並) end
					}
					///////【画面番号(バックアップ)が1相高調波(総合)デマンド値の場合】
					else if (backup_disp_num == HI_A_1_DMD)
					{
//@ [D005] 2016-06-20 変更(香川)end
						//////// 画面番号に1相総合高調波現在値+メニュー表示用フォーカス位置)を格納
						dispsts.meter.lcd.disp_num = HI_A_1_CUR_TOTAL + pos;
					}
					else
					{
						//////// 画面番号に1相総合高調波現在値+メニュー表示用フォーカス位置)を格納
						dispsts.meter.lcd.disp_num = (backup_disp_num * HI_A_2_CUR_TOTAL) + pos;
					}
					break;
				//////【その他】
				default:
					///////画面番号(バックアップ)が各相総合高調波現在値以上の場合】
					if(backup_disp_num >=HI_A_ALL_CUR_TOTAL)
					{
						//////// 画面番号に各相総合高調波現在値+メニュー表示用フォーカス位置)を格納
						dispsts.meter.lcd.disp_num = HI_A_ALL_CUR_TOTAL + pos;
					}
					///////画面番号(バックアップ)がN相総合高調波現在値以上の場合】
					else if(backup_disp_num >=HI_A_N_CUR_TOTAL)
					{
						//////// 画面番号にN相総合高調波現在値+メニュー表示用フォーカス位置)を格納
						dispsts.meter.lcd.disp_num = HI_A_N_CUR_TOTAL + pos;
					}
					///////画面番号(バックアップ)が3相総合高調波現在値以上の場合】
					else if(backup_disp_num >=HI_A_3_CUR_TOTAL)
					{
						//////// 画面番号に3相総合高調波現在値+メニュー表示用フォーカス位置)を格納
						dispsts.meter.lcd.disp_num = HI_A_3_CUR_TOTAL + pos;
					}
					///////画面番号(バックアップ)が2相総合高調波現在値以上の場合】
					else if(backup_disp_num >=HI_A_2_CUR_TOTAL)
					{
						//////// 画面番号に2相総合高調波現在値+メニュー表示用フォーカス位置)を格納
						dispsts.meter.lcd.disp_num = HI_A_2_CUR_TOTAL + pos;
					}
					///////その他
					else
					{
						//////// 画面番号に1相総合高調波現在値+メニュー表示用フォーカス位置)を格納
						dispsts.meter.lcd.disp_num = HI_A_1_CUR_TOTAL + pos;
					}
					break;
			}
			break;
		////【デマンド値の場合】
		case	VALUE_HI_DEMAND:
			///// 計測値種別番号に高調波電流（デマンド）を格納
			dispsts.meter.lcd.meter_num = DISP_HI_DEMD;
			/////【計測値種別番号(バックアップ)を確認する。】
			switch(backup_meter_num)
			{
				//////【計測値種別番号(バックアップ)が高調波電流（最大値）の場合】
				case DISP_HI_MAX:
//@ [D005] 2016-06-20 変更(香川)start
//@					/////// 画面番号に1相高調波(総合)デマンド値を格納
//@					dispsts.meter.lcd.disp_num = HI_A_1_DMD;
//@ [D009] 2016-07-19 変更(三並) start
//@					/////// 画面番号に各相高調波(総合)デマンド値を格納
//@					dispsts.meter.lcd.disp_num = HI_A_ALL_DMD;
					///////【PHASE記憶領域(高調波電流)が 0("ALL"表示)の場合】
					if( meter_phase_sel[PHASE_HI] == PHASE_ALL )
					{
						//////// 画面番号に各相総合高調波ﾃﾞﾏﾝﾄﾞ値を格納
						dispsts.meter.lcd.disp_num = HI_A_ALL_DMD;
					}
					else
					{
						//////// 画面番号に(PHASE記憶領域(高調波電流)-1)を格納
						dispsts.meter.lcd.disp_num = ( meter_phase_sel[PHASE_HI] - 1);
					}
//@ [D009] 2016-07-19 変更(三並) end
//@ [D005] 2016-06-20 変更(香川)end
					break;
				//////【計測値種別番号(バックアップ)が高調波電流（実効値）の場合】
				case DISP_HI_1:
					/////// 現在値 表示相を確認して、合わせる。
					dispsts.meter.lcd.disp_num = (uchar)(backup_disp_num / HI_A_2_CUR_TOTAL);
					break;
				//////【その他】
				default:
					///////【計測値種別番号(バックアップ) が 全相高調波(総合)デマンド最大値】
					if(backup_disp_num == HI_A_DMD_MAX)
					{
//@ [D005] 2016-06-20 変更(香川)start
//@						/////// 画面番号に1相高調波(総合)デマンド値を格納
//@						dispsts.meter.lcd.disp_num = HI_A_1_DMD;
//@ [D009] 2016-07-19 変更(三並) start
//@						/////// 画面番号に各相高調波(総合)デマンド値を格納
//@						dispsts.meter.lcd.disp_num = HI_A_ALL_DMD;
						////////【PHASE記憶領域(高調波電流)が 0("ALL"表示)の場合】
						if( meter_phase_sel[PHASE_HI] == PHASE_ALL )
						{
							///////// 画面番号に各相総合高調波現在値+メニュー表示用フォーカス位置)を格納
							dispsts.meter.lcd.disp_num = HI_A_ALL_DMD;
						}
						else
						{
							///////// 画面番号に(PHASE記憶領域(高調波電流)-1)を格納
							dispsts.meter.lcd.disp_num = ( meter_phase_sel[PHASE_HI] - 1);
						}
//@ [D009] 2016-07-19 変更(三並) end
//@ [D005] 2016-06-20 変更(香川)end
					}
					///////【その他】
					else
					{
						/////// 計測値種別番号に計測種別番号(バックアップ)を格納
						dispsts.meter.lcd.disp_num = backup_disp_num;
					}
					break;
			}
			break;
		////【デマンド最大値の場合】
		case	VALUE_HI_D_MAX:
			///// 計測値種別番号に高調波電流（デマンド値）を格納
			dispsts.meter.lcd.meter_num = DISP_HI_DEMD;
			///// 画面番号に全相高調波(総合)デマンド最大値を格納
			dispsts.meter.lcd.disp_num = HI_A_DMD_MAX;
			break;
		////【その他】
		default:
			///// 計測値種別番号に高調波電流（最大値）を格納
			dispsts.meter.lcd.meter_num = DISP_HI_MAX;
			/////【最大値の場合(基本波最大値～19次最大値)】
			if(pos <= VALUE_HI_19TH_MX)
			{
				////// 画面番号にメニュー表示用フォーカス位置(VALUE_HI_1ST_MXを0として)を格納
				dispsts.meter.lcd.disp_num = (pos - VALUE_HI_1ST_MX);
			}
			/////【その他】
			else
			{
				////// 画面番号をデフォルトに設定する
				dispsts.meter.lcd.disp_num = HI_A_MAX_1ST;
			}
			break;
	}
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 漏洩電流計測画面設定関数									
  ﾓｼﾞｭｰﾙ番号	: A.37														
  機能 			: VALUE選択画面より漏洩電流計測画面を設定する。				
  呼出し		: void set_lcd_Ig_from_value(uchar pos)						
  引数			: uchar pos VALUE選択位置									
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void set_lcd_Ig_from_value(
uchar pos				//VALUE選択位置
)
{
	/// 計測値種別番号に漏洩電流を格納
	dispsts.meter.lcd.meter_num = DISP_IG;			
	///【リスト選択位置】
	switch(com_menu_tbl[pos])
	{
		////【漏電フィルターON現在値】
		case VALUE_IG_CU_F_ON:
			///// 画面番号に漏電フィルターON現在値を格納
			dispsts.meter.lcd.disp_num = IO_CURRENT;
			break;
		////【漏電フィルターOFF現在値】
		case VALUE_IG_CU_F_OFF:
			///// 画面番号に漏電フィルターOFF現在値を格納
			dispsts.meter.lcd.disp_num = IO_CURRENT_F_OFF;
			break;
		////【漏電フィルターONデマンド値】
		case VALUE_IG_DM_F_ON:
			///// 画面番号に漏電フィルターONデマンド値を格納
			dispsts.meter.lcd.disp_num = IO_DEMAND;
			break;
		////【漏電フィルターOFFデマンド値】
		case VALUE_IG_DM_F_OFF:
			///// 画面番号に漏電フィルターOFFデマンド値を格納
			dispsts.meter.lcd.disp_num = IO_DEMAND_F_OFF;
			break;
		////【漏電フィルターONデマンド最大値】
		case VALUE_IG_DMX_F_ON:
			///// 画面番号に漏電フィルターONデマンド最大値を格納
			dispsts.meter.lcd.disp_num = IO_DMD_MAX;
			break;
		////【漏電フィルターOFFデマンド最大値】
		case VALUE_IG_DMX_F_OFF:
			///// 画面番号に漏電フィルターOFFデマンド最大値を格納
			dispsts.meter.lcd.disp_num = IO_DMD_MAX_F_OFF;
			break;
	}
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 計測画面表示切替関数										
  ﾓｼﾞｭｰﾙ番号	: A.38														
  機能 			: ITEM_S設定変更により計測画面表示を切り替える。			
  呼出し		: void chk_item_disp(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void chk_item_disp(void)
{
	uchar i = 0;				///ローカルデータ：ループ用(初期値:0)
	uchar itemNo = 0;			///ローカルデータ：itemナンバー確認用(初期値:0)

	///【現在の計測値種別番号をITEM_Sの並びに合わせる。】
	switch(dispsts.meter.lcd.meter_num)
	{
		////  検相画面、free画面の場合
		case DISP_SEQ:
//@ [D025][D026] 2016-07-05 変更(香川)start
//@		case DISP_FREE:
//@			/////非表示設定がないため、関数を終了する。
//@			return;
			/////アイテムメニューに検相画面を格納
			itemNo = ITEM_SEQ;
			break;
		case DISP_FREE_1:
			/////アイテムメニューにfree1画面を格納
			itemNo = ITEM_FREE_1;
			break;
		case DISP_FREE_2:
			/////アイテムメニューにfree2画面を格納
			itemNo = ITEM_FREE_2;
			break;
		case DISP_FREE_3:
			/////アイテムメニューにfree3画面を格納
			itemNo = ITEM_FREE_3;
			break;
		case DISP_FREE_4:
			/////アイテムメニューにfree4画面を格納
			itemNo = ITEM_FREE_4;
			break;
//@ [D025][D026] 2016-07-05 変更(香川)end
		////  高調波電流（実効値）（最大値）（デマンド値）の場合
		case DISP_HI_1:
		case DISP_HI_MAX:
		case DISP_HI_DEMD:
			/////itemナンバー確認用へ高調波電流を格納する。
			itemNo = ITEM_HI_A;
			break;
		////  高調波電流（含有率）の場合
		case DISP_HI_2:				//  高調波電流（含有率）
			/////itemナンバー確認用へ高調波電流(含有率)を格納する。
			itemNo = ITEM_HI_PCT;
			break;
		////  漏洩電流の場合
		case DISP_IG:				//  漏洩電流
			/////itemナンバー確認用へ漏洩電流を格納する。
			itemNo = ITEM_IG;
			break;
		////  トリップ or アラームの場合
		case DISP_TRIP:
		case DISP_AL:
//@ [D036] 2016-08-19 変更(三並)start
//@			/////itemナンバー確認用へトリップアラームを格納する。
//@			itemNo = ITEM_TRIP_AL;
//@			break;
			/////非表示設定がないため、関数を終了する。
			return;
//@ [D036] 2016-08-19 変更(三並)end
		////デフォルト
		default:
			/////配列と並びが等しい為、現在の計測値種別番号をitemナンバー確認用へ代入する。
			itemNo = dispsts.meter.lcd.meter_num;
			break;
	}
//@ [D026] 2016-07-05 変更(香川)start
//@	///【表示設定がOFFの場合】
//@	if( (lcd_set.lcd3.meter_view & isel_chk_tbl[itemNo]) == 0 )
	///【ITEM表示有無がOFFの場合】
	if (chk_item_disp_onoff(itemNo) == OFF)
//@ [D026] 2016-07-05 変更(香川)end
	{
//@ [D036] 2016-07-15 変更(香川)start
//@		////すべてOFFの場合、表示アイテムがない為、デフォルトをFREEにしておく。
//@		dispsts.meter.lcd.meter_num = DISP_FREE;
		//// すべてOFFの場合、常に表示されるトリップをデフォルトにしておく。
		dispsts.meter.lcd.meter_num = DISP_TRIP;
//@ [D036] 2016-07-15 変更(香川)end
		////表示アイテムはデフォルト表示とする。
		dispsts.meter.lcd.disp_num = 0;
//@ [A114] 2015-01-22 削除(三並) start
//@		////FREE画面でのページ位置を0クリア
//@		free_page_num = 0;
//@ [A114] 2015-01-22 削除(三並) end

		////Loop 1 start
//@ [D027] 2016-07-05 変更(香川)start
//@		for(i=0;i<(ITEM_FREE);i++)
		for(i=0;i<(ITEM_MAX);i++)
//@ [D027] 2016-07-05 変更(香川)end
		{
//@ [D026] 2016-07-05 変更(香川)start
//@			/////ISEL設定値確認用テーブルを検索して表示ONを探す。
//@			if( (lcd_set.lcd3.meter_view & isel_chk_tbl[i]) )
			/////【ITEM表示有無がONの場合】
			if (chk_item_disp_onoff(i) != OFF)
//@ [D026] 2016-07-05 変更(香川)end
			{
				//////【ITEM_Sの並びからを計測値種別番号の並びに合わせる。】
				switch(i)
				{
					///////高調波電流(含有率)の場合
					case ITEM_HI_PCT:
						//////// 計測値種別番号を高調波電流(含有率)を入れる。
						dispsts.meter.lcd.meter_num = DISP_HI_2;
						break;
					///////漏洩電流の場合
					case ITEM_IG:
						//////// 計測値種別番号を漏洩電流を代入。
						dispsts.meter.lcd.meter_num = DISP_IG;
						break;
//@ [D027] 2016-07-05 変更(香川)start
//@					///////トリップアラームの場合
//@					case ITEM_TRIP_AL:
//@						//////// 計測値種別番号をトリップ表示を代入。
//@						dispsts.meter.lcd.meter_num = DISP_TRIP;
					/////// free1、free2、free3、free4の場合
					case ITEM_FREE_1:
					case ITEM_FREE_2:
					case ITEM_FREE_3:
					case ITEM_FREE_4:
						//////// 計測値種別番号をfree1表示を代入。
						dispsts.meter.lcd.meter_num = DISP_FREE_1;
						break;
					/////// トリップ画面、アラーム画面の場合
					case ITEM_TRIP:
					case ITEM_ALARM:
						//////// 計測値種別番号をトリップ表示を代入。
						dispsts.meter.lcd.meter_num = DISP_TRIP;
						break;
					/////// 検相画面
					case ITEM_SEQ:
						//////// 計測値種別番号を検相表示を代入。
						dispsts.meter.lcd.meter_num = DISP_SEQ;
//@ [D027] 2016-07-05 変更(香川)end
						break;
					/////// その他の場合
					default:
						//////// 計測値種別番号の並びと同じためそのままiを代入。
						dispsts.meter.lcd.meter_num = i;
						break;
				}
				break;
			}
		////Loop 1 end
		}
//@ [D009] 2016-08-10 追加(香川)start
		//// 画面番号に計測条件を格納する
		dispsts.meter.lcd.disp_num = meter_disp_buff[dispsts.meter.lcd.meter_num];
//@ [D009] 2016-08-10 追加(香川)end
	}
	///その他
	else
	{
		////無処理
	}
}

//@ [A114] 2015-01-22 追加(三並) start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 計測画面番号補正処理										
  ﾓｼﾞｭｰﾙ番号	: A.39														
  機能 			: 計測表示状態を記憶用データに補正する。					
  呼出し		: void set_lcdsts_teiden(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: ITEM～VALUE選択中に停電発生した場合、リスト選択中の表示	
  				: 状態が記憶される。その際、表示の整合性が取れないため、	
  				: リスト選択中の場合はバックアップを格納するように変更。	
 ****************************************************************************/
void set_lcdsts_teiden(void)
{
	///【計測値種別番号がITEM選択以上の場合】
	if(dispsts.meter.lcd.meter_num >= DISP_ITEMSEL)
	{
		////計測値種別番号に計測種別番号(バックアップ)を格納
		dispsts.meter.lcd.meter_num = backup_meter_num;
		////画面番号に画面番号(バックアップ)を格納
		dispsts.meter.lcd.disp_num = backup_disp_num;
	}
}
//@ [A114] 2015-01-22 追加(三並) end
//@[B021] 2015-03-11 追加(三並) start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: PHASEリスト位置取得関数(電流)								
  ﾓｼﾞｭｰﾙ番号	: A.40														
  機能 			: 設定状態よりPHASEリスト位置を取得する。					
  呼出し		: uchar get_phase_fpos_i( uchar dispnum, uchar tblcnt)		
  引数			: uchar dispnum												
  				: uchar tblcnt												
  戻り値		: uchar リスト位置	0xFFはエラーとする						
  備考			: 															
 ****************************************************************************/
uchar get_phase_fpos_i(
uchar dispnum,				//画面番号
uchar tblcnt				//テーブル数
)
{
	uchar fpos = 0;				///ローカルデータ：フォーカス位置(初期値:0)
	
	///【画面番号が1相電流デマンド値より小さい場合】
	if(dispnum < A_1_DMD)
	{
		////1相電流現在値を引いた値をフォーカス位置とする。
//@ [D009] 2016-07-15 変更(三並)start
//@		fpos = dispnum - A_1_CUR;
		//// オフセット(1)＋(画面番号(バックアップ)-A_1_CUR)をフォーカス位置とする。
		fpos = PHASE_1 + ( dispnum - A_1_CUR );
//@ [D009] 2016-07-15 変更(三並)end
	}
	///【画面番号が各相電流現在値より小さい場合】
	else if(dispnum < A_ALL_CUR)
	{
		////1相電流デマンド値を引いた値をフォーカス位置とする。
//@ [D009] 2016-07-15 変更(三並)start
//@		fpos = dispnum - A_1_DMD;
		//// オフセット(1)＋(画面番号(バックアップ)-A_1_DMD)をフォーカス位置とする。
		fpos = PHASE_1 + ( dispnum - A_1_DMD );
//@ [D009] 2016-07-15 変更(三並)end
	}
	///【画面番号が全相電流デマンド最大値より小さい場合】
	else if(dispnum < A_DMD_MAX)
	{
		////テーブルの最後をフォーカス位置とする。
//@ [D009] 2016-07-15 変更(三並)start
//@		fpos = (uchar)(tblcnt-1);
		fpos = PHASE_ALL;
//@ [D009] 2016-07-15 変更(三並)end
	}
	///【その他】
	else
	{
		////PHASEリストフォーカスエラーとする。
		fpos = PHASE_FPOS_ERR;
	}

	///return(fpos);
	return(fpos);

}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: PHASEリストフォーカス位置取得関数(高調波電流)				
  ﾓｼﾞｭｰﾙ番号	: A.41														
  機能 			: 設定状態よりPHASEリストのフォーカス位置を取得する。		
  呼出し		: uchar get_phase_fpos_hi( uchar meternum, uchar dispnum, uchar tblcnt)	
  引数			: uchar meternum											
  				: uchar dispnum												
  				: uchar tblcnt												
  戻り値		: uchar リスト位置	0xFFはエラーとする						
  備考			: 															
 ****************************************************************************/
uchar get_phase_fpos_hi( 
uchar meternum,				//計測値種別番号
uchar dispnum,				//画面番号
uchar tblcnt				//テーブル数
)
{
	uchar fpos = 0;				///ローカルデータ：フォーカス位置(初期値:0)
	
	///【計測値種別番号よりフォーカス位置を取得する】
	switch(meternum)
	{
		////【高調波電流（実効値）】
		case DISP_HI_1:
			/////【画面番号が2相総合高調波現在値より小さい場合】
			if(dispnum < HI_A_2_CUR_TOTAL)
			{
				//////1相をフォーカス位置とする。
//@ [D009] 2016-07-15 変更(三並)start
//@				fpos = 0;
				fpos = PHASE_1;
//@ [D009] 2016-07-15 変更(三並)end
			}
			/////【画面番号が3相総合高調波現在値より小さい場合】
			else if(dispnum < HI_A_3_CUR_TOTAL)
			{
				//////2相をフォーカス位置とする。
//@ [D009] 2016-07-15 変更(三並)start
//@				fpos = 1;
				fpos = PHASE_2;
//@ [D009] 2016-07-15 変更(三並)end
			}
			/////【画面番号がN相総合高調波現在値より小さい場合】
			else if(dispnum < HI_A_N_CUR_TOTAL)
			{
				//////3相をフォーカス位置とする。
//@ [D009] 2016-07-15 変更(三並)start
//@				fpos = 2;
				fpos = PHASE_3;
//@ [D009] 2016-07-15 変更(三並)end
			}
			/////【画面番号が各相総合高調波現在値より小さい場合】
			else if(dispnum < HI_A_ALL_CUR_TOTAL)
			{
				//////N相をフォーカス位置とする。
//@ [D009] 2016-07-15 変更(三並)start
//@				fpos = 3;
				fpos = PHASE_N;
//@ [D009] 2016-07-15 変更(三並)end
			}
			/////【その他】
			else
			{
				//////テーブルの最後をフォーカス位置とする。
//@ [D009] 2016-07-15 変更(三並)start
//@				fpos = (uchar)(tblcnt-1);
				fpos = PHASE_ALL;
//@ [D009] 2016-07-15 変更(三並)end
			}
			break;
		////【高調波電流（デマンド値）】
		case DISP_HI_DEMD:
			/////【画面番号が全相高調波(総合)デマンド最大値より小さい場合】
			if(dispnum < HI_A_DMD_MAX)
			{
				//////【画面番号が全相デマンド】
				if(dispnum == HI_A_ALL_DMD)
				{
					///////テーブルの最後をフォーカス位置とする。
//@ [D009] 2016-07-15 変更(三並)start
//@					fpos = (uchar)(tblcnt-1);
					fpos = PHASE_ALL;
//@ [D009] 2016-07-15 変更(三並)end
				}
				//////【その他】
				else
				{
					///////フォーカス位置を画面番号にする
//@ [D009] 2016-07-15 変更(三並)start
//@					fpos = dispnum;
					/////// オフセット(1)＋(画面番号(バックアップ)-HI_A_1_DMD)をフォーカス位置とする。
					fpos = PHASE_1 + ( dispnum - HI_A_1_DMD );
//@ [D009] 2016-07-15 変更(三並)end
				}
			}
			/////【その他】
			else
			{
				/////PHASEリストフォーカスエラーとする。
				fpos = PHASE_FPOS_ERR;
			}
			break;
		////【高調波電流（最大値）】
		case DISP_HI_MAX:
		////【その他】
		default:
			/////PHASEリストフォーカスエラーとする。
			fpos = 0xFF;
			break;
		
	}

	///return(fpos);
	return(fpos);
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: PHASEリストフォーカス位置取得関数(高調波電流(含有率))		
  ﾓｼﾞｭｰﾙ番号	: A.42														
  機能 			: 設定状態よりPHASEリストのフォーカス位置を取得する。		
  呼出し		: uchar get_phase_fpos_hp( uchar dispnum, uchar tblcnt)		
  引数			: uchar dispnum												
  				: uchar tblcnt												
  戻り値		: uchar リスト位置											
  備考			: 															
 ****************************************************************************/
uchar get_phase_fpos_hp(
 uchar dispnum, 				//画面番号
 uchar tblcnt					//テーブル数
 )
{
	uchar fpos = 0;				///ローカルデータ：フォーカス位置(初期値:0)
	
	///【画面番号が2相総合高調波含有率現在値より小さい場合】
	if(dispnum < HI_PCT_2_CUR_TOTAL)
	{
		////1相をフォーカス位置とする。
//@ [D009] 2016-07-15 変更(三並)start
//@		fpos = 0;
		fpos = PHASE_1;
//@ [D009] 2016-07-15 変更(三並)end
	}
	///【画面番号が3相総合高調波含有率現在値より小さい場合】
	else if(dispnum < HI_PCT_3_CUR_TOTAL)
	{
		////2相をフォーカス位置とする。
//@ [D009] 2016-07-15 変更(三並)start
//@		fpos = 1;
		fpos = PHASE_2;
//@ [D009] 2016-07-15 変更(三並)end
	}
	///【画面番号がN相総合高調波含有率現在値より小さい場合】
	else if(dispnum < HI_PCT_N_CUR_TOTAL)
	{
		////3相をフォーカス位置とする。
//@ [D009] 2016-07-15 変更(三並)start
//@		fpos = 2;
		fpos = PHASE_3;
//@ [D009] 2016-07-15 変更(三並)end
	}
	///【画面番号が各相総合高調波含有率現在値より小さい場合】
	else if(dispnum < HI_PCT_ALL_CUR_TOTAL)
	{
		////N相をフォーカス位置とする。
//@ [D009] 2016-07-15 変更(三並)start
//@		fpos = 3;
		fpos = PHASE_N;
//@ [D009] 2016-07-15 変更(三並)end
	}
	///【その他】
	else
	{
		////テーブルの最後をフォーカス位置とする。
//@ [D009] 2016-07-15 変更(三並)start
//@		fpos = (uchar)(tblcnt-1);
		fpos = PHASE_ALL;
//@ [D009] 2016-07-15 変更(三並)end
	}

	///return(fpos);
	return(fpos);
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: PHASEリストフォーカス位置取得関数(電圧)					
  ﾓｼﾞｭｰﾙ番号	: A.43														
  機能 			: 設定状態よりPHASEリストのフォーカス位置を取得する。		
  呼出し		: uchar get_phase_fpos_v(uchar dispnum, uchar tblcnt)		
  引数			: uchar dispnum												
  				: uchar tblcnt												
  戻り値		: uchar リスト位置											
  備考			: 															
 ****************************************************************************/
uchar get_phase_fpos_v(
uchar dispnum,				//画面番号
uchar tblcnt				//テーブル数
)
{
	uchar fpos = 0;				///ローカルデータ：フォーカス位置(初期値:0)
	
	///【画面番号(バックアップ)が全相間電圧最大値の場合】
	if(dispnum == V_ALL_MAX)
	{
		////相選択不可の為、テーブルカウンタを0にする。
		fpos = PHASE_FPOS_ERR;

	}
	///【画面番号(バックアップ)が平均電圧現在値の場合】
	else if(dispnum ==V_AVG_CUR)
	{
//@ [D009] 2016-07-15 変更(三並)start
//@		////【テーブル数が5(N相なし)】
//@		if(tblcnt == 5)
//@		{
//@			/////フォーカス位置にテーブル数-2を格納(ALL分補正)
//@			fpos = (tblcnt-2);
//@		}
//@		////【その他】
//@		else
//@		{
//@			/////フォーカス位置にテーブル数-3を格納(ALL(N)とALL分補正)
//@			fpos = (tblcnt-3);
//@		}
		//※ALLを先頭にしたので変更
		/////フォーカス位置を最後(テーブル数-1)にする。
		fpos = ( tblcnt - 1 );
//@ [D009] 2016-07-15 変更(三並)end
	}
	///【画面番号(バックアップ)が各相間電圧現在値1-2～3-1の場合】
	else if(dispnum ==V_ALL_CUR_123)
	{
//@ [D009] 2016-07-15 変更(三並)start
//@		////【テーブル数が5(N相なし)の場合】
//@		if(tblcnt == 5)
//@		{
//@			/////フォーカス位置にテーブル数-1を格納
//@			fpos = (tblcnt-1);
//@		}
//@		////【その他】
//@		else
//@		{
//@			/////フォーカス位置にテーブル数-2を格納(ALL(N)分補正)
//@			fpos = (tblcnt-2);
//@		}
		//※ALLを先頭にしたので変更
		/////フォーカス位置を先頭(0)にする。
		fpos = PHASE_V_ALL;
//@ [D009] 2016-07-15 変更(三並)end
	}
	///【画面番号(バックアップ)が各相間電圧現在値1-N～3-Nの場合】
	else if(dispnum ==V_ALL_CUR_N)
	{
//@ [D009] 2016-07-15 変更(三並)start
//@		////フォーカス位置にテーブル数-1を格納
//@		fpos = (tblcnt-1);
		//※0：ALL 1：1-2 2：2-3 3：3-1 4：ALL(N) 5：1-N 6：2-N 7：3-N 8：AVE)
		////フォーカス位置を4にテーブル数-1を格納
		fpos = PHASE_V_ALLN;
//@ [D009] 2016-07-15 変更(三並)end
	}
//@ [D009] 2016-07-15 追加(三並)start
	else if( ( dispnum >= V_1_N_CUR) && ( dispnum <= V_3_N_CUR) )
	{
		////オフセット(5)＋(画面番号(バックアップ)-V_1_N_CUR)をフォーカス位置とする。
		fpos = PHASE_V_1N + ( dispnum - V_1_N_CUR );
	}
//@ [D009] 2016-07-15 追加(三並)end
	///【その他】
	else
	{
//@ [D009] 2016-07-15 変更(三並)start
//@		////画面番号(バックアップ)をフォーカス位置とする。
//@		fpos = dispnum;
		//// オフセット(1)＋(画面番号(バックアップ)-V_1_2_CUR)をフォーカス位置とする。
		fpos = PHASE_V_12 + ( dispnum - V_1_2_CUR );
//@ [D009] 2016-07-15 変更(三並)end
	}

	///return(fpos);
	return(fpos);
}

//@[B021] 2015-03-11 追加(三並) end

//@ [D001] 2016-06-08 追加(香川)start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 計測画面用ガイド選択状態更新関数							
  ﾓｼﾞｭｰﾙ番号	: A.44														
  機能 			: スイッチ状態より計測画面用ガイド選択状態を更新する。		
  呼出し		: void set_measure_guide_status(void)						
  引数			: なし														
  戻り値		: なし														
  備考			: 															
 ****************************************************************************/
void set_measure_guide_status(void)
{
	uchar itemNo = 0;				/// ローカルデータ：アイテムナンバー(初期値：0)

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
		//// 相ボタン
		case SW_PHASE:
			/////【PHASE変更用リスト設定関数(A.34)を実行すること】
			if( set_phasetbl(itemNo) != 0 )
			{
				///// 計測画面用ガイド選択状態をPHASE選択にする
				measure_guide_status = MEASURE_GUIDE_PHASE;
			}
			break;
		//// 値ボタン
		case SW_VALUE:
			/////【VALUE変更用リスト設定関数の戻り値をチェック】
			if( set_valuetbl(itemNo) != 0 )
			{
				///// 計測画面用ガイド選択状態をVALUE選択にする
				measure_guide_status = MEASURE_GUIDE_VALUE;
			}
			break;
		//// 項目ボタン
		case SW_ITEM:
			///// 計測画面用ガイド選択状態をITEM選択にする
			measure_guide_status = MEASURE_GUIDE_ITEM;
			/////無処理
			break;
		//// その他
		default:
			break;

	}
}
//@ [D001] 2016-06-08 追加(香川)end
//@ [D002][D009] 2016-06-08 追加(香川)start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 計測画面初期化関数										
  ﾓｼﾞｭｰﾙ番号	: A.45														
  機能 			: 計測画面遷移時に初期化処理を行う。						
  呼出し		: void init_meterdsp(uchar powerupflg)						
  引数			: 電源投入時フラグ		ON:電源投入時	OFF:電源投入時以外	
  戻り値		: なし														
  備考			: ・メインプログラム	ini_func()							
  				  ・計測表示プログラム	dsp_proc_main_menu()				
  				  ・内部通信プログラム(パネルカット)						
  				  						in_com_disp_ini()					
  				  						in_com_odrf_ana_cmd_set_eeprom()	
  				  ・設定表示プログラム	set_dsp()							
 ****************************************************************************/
void init_meterdsp(
uchar powerupflg		// 電源投入時フラグ
)
{
	/// 選択項目（反転文字）を計測表示に設定する
	dispsts.meter.lcd.main_menu = MENU1_METER;
	/// 表示状態(計測値表示(LCD表示状態(計測値表示有無))) を表示中
	dispsts.meter.lcd.disp_on_off = ON;

	//※起動時のfram_read()内の補正は、用途別種別がMDUブレーカの範囲でチェックのため、
	//※MDUブレーカ以外の場合、電流表示のみチェック範囲が異なるためここでチェックする。
	//※尚、計測値種別番号の補正は、chk_item_disp()内で行っているため、チェック不要。
	/// 【用途別種別がMDUブレーカ以外の場合、計測画面を補正する】
	if (d_set_mon.etr.etr1.utype != MDU_BRKR)
	{
//@ [E001] 2016-09-12 変更(三並)start
//@		//// 計測値種別番号(電流)
//@		dispsts.meter.lcd.meter_num = DISP_I;
//@		//// 画面番号(0)
//@		dispsts.meter.lcd.disp_num = 0;
		////【計測値種別番号が電流表示の場合】
		if (dispsts.meter.lcd.meter_num == DISP_I)
		{
			/////【画面番号がN相電流現在値より大きい場合且つ、全相電流現在値でない場合】
			if ((dispsts.meter.lcd.disp_num > A_N_CUR) && (dispsts.meter.lcd.disp_num != A_ALL_CUR))
			{
				//※現在値表示以外は、全相電流現在値で補正する。
				////// 画面番号(8)
				dispsts.meter.lcd.disp_num = A_ALL_CUR;
				//※モジュール間共通データ.計測値種別毎画面番号も補正する。
				////// 計測値種別毎画面番号(8)
				meter_disp_buff[DISP_I] = A_ALL_CUR;
			}
		}
//@ [E001] 2016-09-12 変更(三並)end
	}

	/// 計測画面表示切替関数(A.38)を実行する
	chk_item_disp();

	/// 【電源投入時の場合】
	if (powerupflg == ON)
	{
		dispsts.meter.lcd.btype = (uchar)d_set_mon.etr.etr1.btype;	//// 遮断器種別
		dispsts.meter.lcd.pole  = (uchar)d_set_mon.etr.etr1.pole;	//// 極数
		dispsts.meter.lcd.utype = (uchar)d_set_mon.etr.etr1.utype;	//// 用途別種別
		//// リクエスト情報(EEPROM書込み要求)をON
		req_inf.request.eeprom_write = ON;
		//// リクエスト情報(EEPROM読書き項目)を表示状態記憶に設定
		req_inf.req_detail.eeprom_rw = EEP_DISPSTS;
	}

	/// 計測画面用ガイド選択状態をITEM選択(初期値)にする
	measure_guide_status = MEASURE_GUIDE_ITEM;

	/// 計測値種別番号(バックアップ)に計測種別番号を格納
	backup_meter_num = dispsts.meter.lcd.meter_num;

	/// 画面番号(バックアップ)に画面番号を格納
	backup_disp_num = dispsts.meter.lcd.disp_num;

	///メニュー表示用アイテム数を初期化
	com_menu_tblcnt = 0;

	///メニュー表示用フォーカス位置を初期化
	com_menu_fpos = 0;

	///メニュー表示開始位置を初期化
	com_menu_viewpos = 0;

	/// 【ITEM変更用リスト設定関数(A.33)を実行する】
	set_itemtbl();

	/// 【電源投入時の場合】
	if (powerupflg == ON)
	{
		///	PHASE記憶領域選択PHASE設定処理(A.53)を実行する。
		set_meter_phase_sel();
	}
}
//@ [D002][D009] 2016-06-08 追加(香川)end
//@ [D009] 2016-06-14 追加(香川)start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 計測項目表示内容初期化関数								
  ﾓｼﾞｭｰﾙ番号	: A.46														
  機能 			: 各計測項目の初期値を格納する								
  呼出し		: void init_meter_disp_buff(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: メインプログラムのRAMクリア時に呼ばれる					
 ****************************************************************************/
void init_meter_disp_buff(void)
{
	uchar	count;			/// ローカルデータ：ループカウンタ

	/// 計測値種別毎画面番号を初期化
	/// dispsts(表示状態)分初期値を入れる
	/// Loop 1 start
	for (count = 0; count < DISP_SET_NUM; count++)
	{
		///// 各計測項目に初期値を格納する
		meter_disp_buff[count] = disp_status_chk[count].ini_data;
	}
	/// Loop 1 end

	/// 高調波電流種別の初期値を現在値に設定
	meter_hi_a_type = HI_A_TYPE_CUR;
	
	/// PHASE記憶領域を初期値ALLで初期化する。
	meter_phase_sel[PHASE_A] = PHASE_ALL;	//// 電流("ALL"表示)
	meter_phase_sel[PHASE_V] = PHASE_V_ALL;	//// 電圧("ALL"表示)
	meter_phase_sel[PHASE_HI] = PHASE_ALL;	//// 高調波電流("ALL"表示) 
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 計測項目表示内容設定関数									
  ﾓｼﾞｭｰﾙ番号	: A.47														
  機能 			: 各計測項目のPHASE/VALUEの内容を保持する					
  呼出し		: void set_meter_disp_num(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: 															
 ****************************************************************************/
void set_meter_disp_num(void)
{
	//// 各計測項目にPHASE/VALUEの条件を格納する
	meter_disp_buff[dispsts.meter.lcd.meter_num] = dispsts.meter.lcd.disp_num;

	/// 【計測値種別番号が高調波電流(実効値)の場合】
	if (dispsts.meter.lcd.meter_num == DISP_HI_1)
	{
		//// 高調波電流種別を高調波電流(実効値)
		meter_hi_a_type = HI_A_TYPE_CUR;
	}
	/// 【計測値種別番号が高調波電流最大値)の場合】
	else if (dispsts.meter.lcd.meter_num == DISP_HI_MAX)
	{
		//// 高調波電流種別を高調波電流（最大値）
		meter_hi_a_type = HI_A_TYPE_MAX;
	}
	/// 【計測値種別番号が高調波電流（デマンド値）の場合】
	else if (dispsts.meter.lcd.meter_num == DISP_HI_DEMD)
	{
		//// 高調波電流種別を高調波電流（デマンド値）
		meter_hi_a_type = HI_A_TYPE_DMD;
	}
	/// 【上記以外の場合】
	else
	{
		//// 無処理
	}
}
//@ [D009] 2016-06-14 追加(香川)end
//@ [D002] 2016-06-21 追加(香川)start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LCD表示状態初期化関数										
  ﾓｼﾞｭｰﾙ番号	: A.49														
  機能 			: LCD表示状態の初期化処理を行う。							
  呼出し		: void init_dispsts_meter_lcd(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: ・I2C通信プログラム	i2c_fram_rd_err_reset()				
  				  ・内部通信プログラム(パネルカット)						
  				  						in_com_disp_ini()					
  				  						in_com_odrf_ana_cmd_set_eeprom()	
 ****************************************************************************/
void init_dispsts_meter_lcd(void)
{
	/// 表示状態(メインメニュー番号)に計測表示をセット
	dispsts.meter.lcd.main_menu		= MENU1_METER;
	/// 表示状態(計測値表示有無)に計測値表示有をセット
	dispsts.meter.lcd.disp_on_off	= ON;
	/// 表示状態(計測値種別番号)に電流をセット
	dispsts.meter.lcd.meter_num		= DISP_I;
	/// 表示状態(画面番号)に各相電流現在値(8)をセット
	dispsts.meter.lcd.disp_num 		= A_ALL_CUR;
	/// 表示状態(遮断器種別)に0xFFをセット
	dispsts.meter.lcd.btype			= 0xFF;
	/// 表示状態(極数)に0xFFをセット
	dispsts.meter.lcd.pole			= 0xFF;
	/// 表示状態(用途別種別)に0xFFをセット
	dispsts.meter.lcd.utype			= 0xFF;
//@ [D037] 2016-08-18 削除(三並)start
	/// 計測項目表示内容初期化関数を実行する。
	init_meter_disp_buff();
	/// 計測画面初期化フラグクリア処理を実行する。
	// ※内部通信初期交信完了後、計測画面初期化関数を実行するため。
	meter_disp_init_flg_clr();
//@ [D037] 2016-08-18 削除(三並)end
}
//@ [D002] 2016-06-21 追加(香川)end
//@ [D026] 2016-07-05 追加(香川)start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ITEM表示有無チェック関数									
  ﾓｼﾞｭｰﾙ番号	: A.50														
  機能 			: ITEM表示の有無をチェックする							
  呼出し		: ushort chk_item_disp_onoff(uchar itemnum)					
  引数			: 表示アイテムリスト (ITEMセレクト)							
  戻り値		: ITEM表示有無	(OFF(0):なし, ON(1):あり)							
  備考			: なし														
 ****************************************************************************/
ushort chk_item_disp_onoff(
uchar itemnum					// 表示アイテムリスト (ITEMセレクト)
)
{
	ushort ret;					/// ローカルデータ：ITEM表示有無

//@ [D046] 2016-08-17 追加(三並)start
	/// 【用途別種別がMDUブレーカ以外の場合】
	if (d_set_mon.etr.etr1.utype != MDU_BRKR)
	{
		////【アイテムメニューチェック】
		switch (itemnum)
		{
			///// トリップ画面
			case ITEM_TRIP:
			///// アラーム画面
			case ITEM_ALARM:
			///// 電流画面
			case ITEM_I:
				////// 表示ありとする。
				ret = ON;
				break;
			default:
				////// 表示無しとする。
				ret = OFF;
				break;
		}
		//// return(ret);
		return (ret);
	}
//@ [D046] 2016-08-17 追加(三並)end

	/// 初期化
	ret = OFF;

	///【アイテムメニューチェック】
	switch (itemnum)
	{
//@ [D036] 2016-07-15 追加(三並)start
		//// トリップ画面
		case ITEM_TRIP:
		//// アラーム画面
		case ITEM_ALARM:
			///// トリップ/アラームは必ず表示の為、ONを返却する。
			ret = ON;
			break;
//@ [D036] 2016-07-15 追加(三並)end
//@ [D037] 2016-07-21 追加(三並)start
		////  検相画面
		case ITEM_SEQ:
			///////【検相表示なしの場合】
			if( chk_seq_disp_onoff() == DISP_NG )
			{
			  	//////表示無しとする。
				ret = OFF;
			}
			else
			{
			 	///// ITEMSの表示有無を取得する
				ret = ( lcd_set.lcd3.meter_view & isel_chk_tbl[itemnum] );
			}
			break;
//@ [D037] 2016-07-21 追加(三並)end
//@ [D040] 2016-07-20 追加(三並)start
		////  電力量(回生)画面
		case ITEM_EPREG:
			///////【電力量(回生)表示なしの場合】
			if( chk_REGWh_disp_onoff() == DISP_NG )
			{
			  	//////表示無しとする。
				ret = OFF;
			}
			else
			{
			 	///// ITEMSの表示有無を取得する
				ret = ( lcd_set.lcd3.meter_view & isel_chk_tbl[itemnum] );
			}
			break;
//@ [D040] 2016-07-20 追加(三並)end
//@ [D099] 2016-06-27 追加(香川)start
		////  漏洩電流画面
		case ITEM_IG:
			/// 【遮断器種別がNFの場合】
			if (d_set_mon.etr.etr1.btype == NF)
			{
			  	//////表示無しとする。
				ret = OFF;
			}
			else
			{
			 	///// ITEMSの表示有無を取得する
				ret = ( lcd_set.lcd3.meter_view & isel_chk_tbl[itemnum] );
			}
			break;
//@ [D099] 2016-06-27 追加(香川)end
		//// その他
		default:
			/////【表示アイテムリストが最大値以上の場合】
			if( itemnum >= ITEM_MAX )
			{
			  	//////表示無しとする。
				ret = OFF;
			}
			else
			{
			 	///// ITEMSの表示有無を取得する
				ret = ( lcd_set.lcd3.meter_view & isel_chk_tbl[itemnum] );
			}
			break;
	}

	/// return(ret);
	return (ret);
}
//@ [D026] 2016-07-05 追加(香川)end
//@ [D037] 2016-07-15 追加(香川)start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 検相表示有無チェック関数									
  ﾓｼﾞｭｰﾙ番号	: A.51														
  機能 			: 検相表示の有無をチェックする								
  呼出し		: uchar chk_seq_disp_onoff(void)							
  引数			: なし														
  戻り値		: 表示有無	(DISP_NG:非表示, DISP_OK:通常表示, DISP_BAR:「---」表示)
  備考			: なし														
 ****************************************************************************/
uchar chk_seq_disp_onoff(void)
{
	uchar ret;			/// ローカルデータ：表示有無

	/// 初期化
	ret = DISP_OK;

	///【内部通信が旧フォーマットの場合】
	if( check_master_format_pnl() == OFF )
	{
		ret = DISP_NG;	//// 表示無し
	}
	///【相線式が1P2W、1P3Wの場合】
	else if( ( d_set_mon.mdu.phase == PHASE_1P2W ) || ( d_set_mon.mdu.phase == PHASE_1P3W ) )
	{
		ret = DISP_BAR;	//// 「---」表示
	}
	///【電圧が1-2相、2-3相が0Vの場合】
	else if( ( d_meter.mdu.v_data[3] == 0 ) || ( d_meter.mdu.v_data[4] == 0 ) )
	{
		ret = DISP_BAR;	//// 「---」表示
	}
	else
	{
		///無処理(表示あり)
	}
	
	/// return(ret);
	return (ret);
}
//@ [D037] 2016-07-15 追加(香川)end
//@ [D039] 2016-07-15 追加(香川)start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 電力量(回生)表示有無チェック関数							
  ﾓｼﾞｭｰﾙ番号	: A.52														
  機能 			: 電力量(回生)表示の有無をチェックする						
  呼出し		: uchar chk_REGWh_disp_onoff(void)							
  引数			: なし														
  戻り値		: 表示有無	(DISP_NG:なし, DISP_OK:あり)					
  備考			: [H001][H002]改定にて、常に表示なしを応答する。			
 ****************************************************************************/
uchar chk_REGWh_disp_onoff(void)
{
//@ [H001][H002] 2017-04-18 変更(三並)start
//@	uchar ret;			/// ローカルデータ：表示有無
//@
//@	/// 初期化
//@	ret = DISP_OK;		//// 表示あり
//@
//@	///【内部通信が旧フォーマットの場合】
//@	if( check_master_format_pnl() == OFF )
//@	{
//@		ret = DISP_NG;	//// 表示なし
//@	}
//@	/// 【遮断器種別がNF以外の場合】
//@	else if( d_set_mon.etr.etr1.btype != NF )
//@	{
//@		ret = DISP_NG;	//// 表示なし
//@	}
//@	/// 【アンペアフレームが400AF未満の場合】
//@	else if( ( d_set_mon.etr.etr1.iaf & 0x0F ) < CT_RATIO_400A )
//@	{
//@		ret = DISP_NG;	//// 表示なし
//@	}
//@	else
//@	{
//@		///無処理(表示あり)
//@	}
//@
//@	/// return(ret);
//@//@	return (ret);
	/// return(表示なし);
	return (DISP_NG);
//@ [H001][H002] 2017-04-18 変更(三並)end
}
//@ [D039] 2016-07-15 追加(香川)end
//@ [D009] 2016-07-21 追加(三並)start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: PHASE記憶領域選択PHASE設定処理
  ﾓｼﾞｭｰﾙ番号	: A.53
  機能 			: 電源断前の選択PHASEをPHASE記憶領域に設定する
  呼出し		: void set_meter_phase_sel(void)
  引数			: なし
  戻り値		: なし
  備考			: 電源断前画面をFRAMに記憶しているが、PHASEは選択時のみであり
				  FRAMに記憶していないため、起動時の画面情報から設定する。
 ****************************************************************************/
void set_meter_phase_sel(void)
{
	uchar maxcnt = 0;				///ローカルデータ：マックスカウンタ(初期値:0)
	uchar fpos = 0;					///ローカルデータ：フォーカス位置(初期値:0)

	///【極数が3 または (機種がNF かつ CT定格電流が250以下)】
	if ((d_set_mon.etr.etr1.pole == POLE_3)
	 || ((d_set_mon.etr.etr1.btype != NF) && (d_set_mon.etr.etr1.ict <= CT_RATIO_250A)))
	{
		////【アイテムナンバーが 電圧】
		if(dispsts.meter.lcd.meter_num == DISP_V)
		{
			/////マックスカウンタを5にする
			maxcnt = 5;
		}
		////【その他】
		else
		{
			/////マックスカウンタを4にする
			maxcnt = 4;
		}
	}
	///【その他】
	else
	{
		////【アイテムナンバーが 電圧】
		if(dispsts.meter.lcd.meter_num == DISP_V)
		{
			/////マックスカウンタを9にする
			maxcnt = 9;
		}
		else
		////【その他】
		{
			/////マックスカウンタを5にする
			maxcnt = 5;
		}
		
	}
	///【表示状態(計測値種別番号)が電流の場合】
	if(dispsts.meter.lcd.meter_num == DISP_I )
	{
		fpos = get_phase_fpos_i(dispsts.meter.lcd.disp_num,maxcnt);
		////【フォーカス位置がPHASEリストフォーカスエラーの場合】
		if(fpos == PHASE_FPOS_ERR)
		{
			/////PHASE記憶領域(電流)へデフォルト(ALL)を設定する
			meter_phase_sel[PHASE_A] = PHASE_ALL;	//// 電圧("ALL"表示)
		}
		////【フォーカス位置がPHASEリストフォーカスエラーではない場合】
		else
		{
			/////PHASE記憶領域(電流)へフォーカス位置を設定する
			meter_phase_sel[PHASE_A] = fpos;		//// 電圧("ALL"表示)
		}
	}
	///【表示状態(計測値種別番号)が電圧の場合】
	else if(dispsts.meter.lcd.meter_num == DISP_V )
	{
		fpos = get_phase_fpos_v(dispsts.meter.lcd.disp_num,maxcnt);
		////【フォーカス位置がPHASEリストフォーカスエラーの場合】
		if(fpos == PHASE_FPOS_ERR)
		{
			/////PHASE記憶領域(電圧)へデフォルト(ALL)を設定する
			meter_phase_sel[PHASE_V] = PHASE_V_ALL;
		}
		////【フォーカス位置が最終行の場合】
		else if( fpos == ( maxcnt - 1 ) )
		{
			/////PHASE記憶領域(電圧)へ平均(AVE)設定する
			meter_phase_sel[PHASE_V] = PHASE_VN_AVE;
		}
		////【フォーカス位置が上記以外の場合】
		else
		{
			/////PHASE記憶領域(電圧)へフォーカス位置を設定する
			meter_phase_sel[PHASE_V] = fpos;
		}
	}
	///【表示状態(計測値種別番号)が高調波電流（実効値）または高調波電流（デマンド値）の場合】
	else if( ( dispsts.meter.lcd.meter_num == DISP_HI_1) || ( dispsts.meter.lcd.meter_num == DISP_HI_DEMD) )
	{
		fpos = get_phase_fpos_hi( dispsts.meter.lcd.meter_num, dispsts.meter.lcd.disp_num, maxcnt );
		////【フォーカス位置がPHASEリストフォーカスエラーの場合】
		if(fpos == PHASE_FPOS_ERR)
		{
			/////PHASE記憶領域(高調波電流)へデフォルト(ALL)を設定する
			meter_phase_sel[PHASE_HI] = PHASE_ALL;
		}
		////【フォーカス位置がPHASEリストフォーカスエラーではない場合】
		else
		{
			/////PHASE記憶領域(高調波電流)へフォーカス位置を設定する
			meter_phase_sel[PHASE_HI] = fpos;
		}

	}
	else
	{
	  ////無処理とする。
	}
}
//@ [D009] 2016-07-21 追加(三並)end
//@ [D037] 2016-08-18 追加(三並)start
/****************************************************************************
 ﾓｼﾞｭｰﾙ名		: 計測画面初期化フラグクリア処理							
 ﾓｼﾞｭｰﾙ番号		: A.54														
 機能 			: 計測画面初期化フラグをクリアする。						
 呼出			: void meter_disp_init_flg_clr(void)						
 引数			: なし														
 戻り値			: なし														
 備考			: なし														
****************************************************************************/
void meter_disp_init_flg_clr(void)
{
	/// 計測画面初期化フラグを初期化
	meter_disp_init_flg = 0;
}
//@ [D037] 2016-08-18 追加(三並)end
