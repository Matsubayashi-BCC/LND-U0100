/****************************************************************/
/*																*/
/*	機種名		：電子式遮断器用MDU「計測表示ユニット」部		*/
/*				：												*/
/*	ファイル名	：set_dsp_measure.c								*/
/*																*/
/*	処理名		：設定表示プログラム(計測設定)					*/
/*																*/
/*	作成日		：2015-02-09 三並								*/
/*																*/
/*	改定[-]		：2015-02-09 三並		 						*/
/*	改定[B]		：2015-02-20 三並								*/
/*	改定[F]		：2016-12-13 吉井								*/
/*																*/
/****************************************************************/
/********************************************************************/
/*	＜改定履歴＞													*/
/*	[-]：シス仕(LND-B1016、LND-B1016-A)対応							*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[B]：シス仕(LND-B1016-B)対応									*/
/*	[B021] : 表示サイクリック(スクロール)対応						*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[D]：シス仕(LND-B1016-D)対応									*/
/*	[D024] ：伝送種別が電力量ﾊﾟﾙｽ出力以外の時に						*/
/*			 リストのPulseを表示しないよう変更						*/
/*			 ※表示機側が持っているため、内部通信は問わない			*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[F]：シス仕(LND-B1016-E)対応									*/
/*	[F001] ：「SETTING→MEASURE」メニューの並びを、					*/
/*			 「INFO→MEASURE」画面内項目の並びに統一。				*/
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
		void	set_measure_dsp(void);				// Measure表示							<1.1.3.2>
static	void	set_measure_menu_dsp(void);			// Measureメニュー表示					<1.1.3.2.1>
static	void	set_linesys_mod_dsp(void);			// Phase設定変更表示					<1.1.3.2.2>
static	void	set_linesys_permit_dsp(void);		// Phase変更許可表示					<1.1.3.2.3>
static	void	set_demand_mod_dsp(void);			// Demand設定値変更表示					<1.1.3.2.4>
static	void	set_demand_permit_dsp(void);		// Demand変更許可表示					<1.1.3.2.5>
static	void	set_phase_mod_dsp(void);			// LineSys設定変更表示					<1.1.3.2.6>
static	void	set_phase_permit_dsp(void);			// LineSys変更許可表示					<1.1.3.2.7>
static	void	set_pulse_mod_dsp(void);			// Pulse設定変更表示					<1.1.3.2.8>
static	void	set_pulse_permit_dsp(void);			// Pulse変更許可表示					<1.1.3.2.9>
/********************************************************************/
/*					モジュール間共通データ							*/
/*					変数宣言部										*/
/********************************************************************/
/********************************************************************/
/*					テーブル宣言部									*/
/********************************************************************/
//----------------------
// 【MENU-5】
//----------------------
#define		SET_MENU5_BRKR_NUM			(4)
//@ [D024] 2016-07-06 追加(香川)start
#define		SET_MENU5_NOT_WHPLS_NUM		(3)
//@ [D024] 2016-07-06 追加(香川)end
#define		SET_MENU5_NOT_BRKR_NUM		(1)
static const uchar *menu5_tbl[SET_MENU5_BRKR_NUM] = {
	//	項目表示
		SET_S_C_LINESYS,	// " Phase"
//@ [F001] 2016-12-13 変更(吉井) start
//@		SET_S_C_DEMAND,		// " Demand"
//@		SET_S_C_PHASE,		// " LineSys"
		SET_S_C_PHASE,		// " LineSys"
		SET_S_C_DEMAND,		// " Demand"
//@ [F001] 2016-12-13 変更(吉井) end
		SET_S_C_PULSE		// " Pulse"
};

//----------------------
// SET-4
//----------------------
#define		SET_SET4_NUM			(2)
static const uchar *set4_tbl[SET_SET4_NUM] = {
	//	項目表示
		SET_S_C_NORMAL,		// " Normal "
		SET_S_C_INVERSE		// " Inverse"
};

//----------------------
// SET-2
//----------------------
#define		SET_SET2_NUM			(6)
static const STR_DSP_TBL	set2_tbl[SET_SET2_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{5,		6},			{5,			 2}},		SET_S_C_UNIT_MIN,	SYMBOL,		0	},	// "min"
	{	{{6,		6},			{5,			 1}},		SET_S_C_LBRACKET,	HANC,		0	},	// "["
	{	{{3,		6},			{5,			 4}},		SET_S_C_RBRACKET,	HANC,		0	},	// "]"
	{	{{2,		5},			{4,			 5}},		SET_S_C_ARROW,		HANC,		0	},	// "→"
	{	{{7,		4},			{3,			 0}},		SET_S_C_UP,			HANC,		0	},	// "Λ"
	{	{{7,		5},			{4,			 0}},		SET_S_C_DOWN,		HANC,		0	}	// "Ｖ"
};
static const STR_DSP_TBL	set2_tbl2[SET_SET2_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{5,		6},			{5,			 2}},		SET_S_C_UNIT_MIN,	SYMBOL,		0	},	// "min"
	{	{{6,		6},			{5,			 1}},		SET_S_C_LBRACKET,	HANC,		0	},	// "["
	{	{{3,		6},			{5,			 4}},		SET_S_C_RBRACKET,	HANC,		0	},	// "]"
	{	{{2,		5},			{4,			 5}},		SET_S_C_ARROW,		HANC,		0	},	// "→"
	{	{{7,		4},			{3,			 0}},		SET_S_C_RIGHT,		HANC,		0	},	// ">"
	{	{{7,		5},			{4,			 0}},		SET_S_C_LEFT,		HANC,		0	}	// "<"
};

static const NUM_DSP_TBL	set2_num_tbl = {
	//	座標(縦),				座標(横),				小数点位置,	表示桁数,	文字種別,	ゼロサプレス
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
		{{6,		4},			{3,			 1}},		0,			4,			FONT6	,	YES			// 数値(デマンド時限)
};

// デマンド時限設定変更値変換テーブル
#define		SET_DM_CHG_NUM			(21)
static const ulong	set2_dm_chg_tbl[SET_DM_CHG_NUM] = {
	0,
	SET_DM_OUT_RANGE,
	SET_DM_OUT_RANGE,
	SET_DM_OUT_RANGE,
	SET_DM_OUT_RANGE,
	SET_DM_OUT_RANGE,
	1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15
};
// デマンド時限設定値変換テーブル
#define		SET_DM_SET_CHG_NUM		(16)
static const ushort	set2_dm_set_chg_tbl[SET_DM_SET_CHG_NUM] = {
	0x0000, 0x0006, 0x0007, 0x0008, 0x0009, 0x000A,
	0x000B, 0x000C, 0x000D, 0x000E, 0x000F, 0x0010,
	0x0011, 0x0012, 0x0013, 0x0014
};
//----------------------
// SET-3
//----------------------
#define		SET_SET3_NUM			(4)
static const uchar *set3_tbl[SET_SET3_NUM] = {
	//	項目表示
	SET_S_C_1P2W,				// "1P2W" ※選択項目は連続させること
	SET_S_C_1P3W,				// "1P3W" ※選択項目は連続させること
	SET_S_C_3P3W,				// "3P3W" ※選択項目は連続させること
	SET_S_C_3P4W				// "3P4W" ※選択項目は連続させること
};

#define			SET_SET5_NUM			(5)
static const uchar *set5_tbl[SET_SET5_NUM] = {
		SET_S_C_1,			// "1"		※選択項目は連続させること
		SET_S_C_10,			// "10"		※選択項目は連続させること
		SET_S_C_100,		// "100"	※選択項目は連続させること
		SET_S_C_1000,		// "1000"	※選択項目は連続させること
		SET_S_C_10000,		// "10000"	※選択項目は連続させること
};		
#define			SET_SET5_KWH			(1)
static const STR_DSP_TBL	set5_tbl_kwh[SET_SET5_KWH] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{6,		9},		{7,			1}},		SET_S_C_UNIT_KWH,		HANC,		0	}	// "[kWh]"
};


/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Measure表示												
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.2													
  機能 			: Measure設定の表示および設定を行う。						
  呼出し		: void set_measure_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_measure_dsp(void)
{
	/// 【計測値表示以外[2]が0(非表示)の場合】
	if (OFF == dispsts.lcdset[SET_DSP_LEVEL2])
	{
		//// Measureメニュー表示(1.1.3.2.1)を実行する
		set_measure_menu_dsp();
	}
	///【その他】
	else
	{
		////押された位置によってそれぞれの関数を呼び出す
		////【計測値表示以外[1]チェック】
		switch(dispsts.lcdset[SET_DSP_LEVEL1])
		{
			///// Phase（LineSysから名称変更 ただしﾃﾞﾌｧｲﾝ名は変更しない  E11）
			case (uchar)SET_DSP_LINESYS:
				//////【3項目】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
					/////// Phase変更許可表示(1.1.3.2.3)を実行する
					set_linesys_permit_dsp();
				}
				/////【その他】
				else
				{
					/////// Phase設定変更表示(1.1.1.3.2)を実行する
					set_linesys_mod_dsp();
				}
				break;
			///// Demand
			case (uchar)SET_DSP_DEMAND:	
				//////【3項目】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
					/////// Demand変更許可表示(1.1.3.2.5)を実行する
					set_demand_permit_dsp();
				}
				/////【その他】
				else
				{
					/////// Demand設定値変更表示(1.1.3.2.4)を実行する
					set_demand_mod_dsp();
				}
				break;
			///// LineSys（Phaseから名称変更 ただしﾃﾞﾌｧｲﾝ名は変更しない  E13）
			case (uchar)SET_DSP_PHASE:		
				//////【3項目】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
					/////// LineSys変更許可表示(1.1.3.2.7)を実行する
					set_phase_permit_dsp();
				}
				/////【その他】
				else
				{
					/////// LineSys設定変更表示(1.1.3.2.6)を実行する
					set_phase_mod_dsp();
				}
				break;
			///// Pulse
			case (uchar)SET_DSP_PULSE:			
				//////【3項目】
				if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
				{
					/////// Pulse変更許可表示(1.1.3.2.9)を実行する
					set_pulse_permit_dsp();
				}
				/////【その他】
				else
				{
					//////// Pulse設定変更表示(1.1.3.2.8)を実行する
					set_pulse_mod_dsp();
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
  ﾓｼﾞｭｰﾙ名		: Measureメニュー表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.2.1													
  機能 			: Measureメニューの表示を行う。								
  呼出し		: void set_measure_menu_dsp(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_measure_menu_dsp(void)
{
	int					menuNum;		///ローカルデータ： メニュー数
//@ [D024] 2016-07-06 追加(香川)start
	uchar				list_end;		///ローカルデータ： リスト最下段
//@ [D024] 2016-07-06 追加(香川)end

	///メニュー数に4を格納
	menuNum = SET_MENU5_BRKR_NUM;
//@ [D024] 2016-07-06 追加(香川)start
	///リスト最下段にPulseを格納
	list_end = SET_DSP_PULSE;

	///【伝送種別が電力量パルス出力以外の場合】
	if (sysinf.com_type != SYS_WHPLS)
	{
		////メニュー数に3を格納
		menuNum = SET_MENU5_NOT_WHPLS_NUM;
		////リスト最下段にLineSysを格納
//@ [F001] 2016-12-13 変更(吉井) start
//@		list_end = SET_DSP_PHASE;
		list_end = SET_DSP_DEMAND;
//@ [F001] 2016-12-13 変更(吉井) end
	}
//@ [D024] 2016-07-06 追加(香川)end
	
	///【機種が MDUブレーカ(M)以外】
	if (MDU_BRKR != d_set_mon.etr.etr1.utype)
	{
		////メニュー数に1を格納
		menuNum = SET_MENU5_NOT_BRKR_NUM;
//@ [D024] 2016-07-06 追加(香川)start
		////リスト最下段にPhaseを格納
		list_end = SET_DSP_LINESYS;
//@ [D024] 2016-07-06 追加(香川)end
	}

	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x03,SET_S_C_SET,SET_S_C_MEASURE,NULL);

	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
		lcd_disp_pdmenu( 0, 10, &menu5_tbl[0], menuNum, dispsts.lcdset[SET_DSP_LEVEL1]-1, NULL, lcd_set.lcd1.directin, 0);
	}
	///【その他】
	else
	{
		// LCD表示方向：縦方向
		////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
		lcd_disp_pdmenu( 5, 3, &menu5_tbl[0], menuNum, dispsts.lcdset[SET_DSP_LEVEL1]-1, NULL, lcd_set.lcd1.directin, 0);
	}

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

//@ [D024] 2016-07-06 変更(香川)start
//@	///【用途種別がMDUブレーカの場合】
//@	if (MDU_BRKR == d_set_mon.etr.etr1.utype)
//@	{
//@		//// キー操作(メニュー)(A.7)を実行する
//@		set_key_menu(&dispsts.lcdset[SET_DSP_LEVEL1],
//@					 &dispsts.lcdset[SET_DSP_LEVEL2],
//@//@[B021] 2015-02-19 壬生(変更) start
//@//@					 SET_DSP_LINESYS, SET_DSP_PULSE,
//@//@					 SET_DSP_LINESYS, SET_DSP_PULSE);
//@					 SET_DSP_LINESYS, SET_DSP_PULSE,
//@					 SET_DSP_PULSE, SET_DSP_LINESYS);
//@//@[B021] 2015-02-19 壬生(変更) end
//@	}
//@	///【その他】
//@	else
//@	{
//@		//// キー操作(メニュー)(A.7)を実行する
//@		set_key_menu(&dispsts.lcdset[SET_DSP_LEVEL1],
//@					 &dispsts.lcdset[SET_DSP_LEVEL2],
//@					 SET_DSP_LINESYS, SET_DSP_LINESYS,
//@					 SET_DSP_LINESYS, SET_DSP_LINESYS);
//@	}
	/// キー操作(メニュー)(A.7)を実行する
	set_key_menu(&dispsts.lcdset[SET_DSP_LEVEL1],
				 &dispsts.lcdset[SET_DSP_LEVEL2],
				 SET_DSP_LINESYS, list_end,
				 list_end, SET_DSP_LINESYS);
//@ [D024] 2016-07-06 変更(香川)end
	///【エンターが押された場合】
	if (SW_ENTER == sw_data)
	{
		////押された位置によってそれぞれの関数を呼び出す
		////【計測値表示以外[1]チェック】
		switch(dispsts.lcdset[SET_DSP_LEVEL1])
		{
			/////1番目：Phase
			case (uchar)SET_DSP_LINESYS:
				////// 相切替設定値をワークに取り出す
				set_mod_work[SET_WORK_OFS_0] = (ulong)d_set_mon.mdu.set_phase;
				break;
			/////3番目：Demand
			case (uchar)SET_DSP_DEMAND:
				////// 【デマンド時限を設定変更値に変換】
				if (SET_DM_MAX_HEX < d_set_mon.mdu.dm)
				{
					/////// 範囲外は2minに補正後ワークに取り出す
					///////設定変更用ワーク[0]に2を格納
					set_mod_work[SET_WORK_OFS_0] = SET_DM_OUT_RANGE;
				}
				//////【その他】
				else
				{
					/////// 範囲内なら変換テーブルによる変換後ワークに取り出す
					set_mod_work[SET_WORK_OFS_0] = set2_dm_chg_tbl[d_set_mon.mdu.dm];
				}
				break;
			/////2番目：LINE_S
			case (uchar)SET_DSP_PHASE:
				////// 相線式をワークに取り出す
				set_mod_work[SET_WORK_OFS_0] = (ulong)d_set_mon.mdu.phase;
				break;
			/////4番目：PLUSE
			case (uchar)SET_DSP_PULSE:
				////// パルス単位をワークに取り出す
				set_mod_work[SET_WORK_OFS_0] = (ulong)d_set_mon.mdu.pulse;
				break;
			/////その他
			default:
				//////無処理
				break;
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Phase設定変更表示											
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.2.2													
  機能 			: Phaseの設定値変更を行う。									
  呼出し		: void set_linesys_mod_dsp(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: E11 LineSysからPhaseにﾓｼﾞｭｰﾙ名変更但し呼出し名は変更しない
 ****************************************************************************/
void	set_linesys_mod_dsp(void)
{
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_MEASURE,SET_S_C_LINESYS);

	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 3, 0, &set4_tbl[0], SET_SET4_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin,SET_DSP_MENU_ALL_OPT );
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 4, &set4_tbl[0], SET_SET4_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin,SET_DSP_MENU_ALL_OPT );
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
  ﾓｼﾞｭｰﾙ名		: Phase変更許可表示											
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.2.3													
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_linesys_permit_dsp(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: E11 LineSysからPhaseにﾓｼﾞｭｰﾙ名変更但し呼出し名は変更しない
 ****************************************************************************/
void	set_linesys_permit_dsp(void)
{
	///タイトル表示(SET:MEASURE:PHASE)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_MEASURE,SET_S_C_LINESYS);
	
	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);

	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL3);

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	/// 【Enter かつ 変更選択状態がYESの場合】
	if ((SW_ENTER == sw_data) && (YES == set_chg_sts))
	{
		////【相切替設定値が更新されている場合】
		if (set_mod_work[SET_WORK_OFS_0] != (ulong)d_set_mon.mdu.set_phase)
		{
			/////【用途別種別がMDUブレーカの場合】
			if ( MDU_BRKR == d_set_mon.etr.etr1.utype )
			{
				////// 相切替設定値更新
				d_set_req.mdu.mdu1.set_phase = (ushort)set_mod_work[SET_WORK_OFS_0];
				//////設定変更要求データ[MDU1]に 相切替設定値をセット
				d_set_req.mdu.set_chg[SET_MDU_REQ_MDU1] |= SET_MDU1_SET_PHASE;
				////// "Now Setting"画面表示時間設定
				////// 汎用タイマライト<LIB.4>を実行する
				LIB_com_tim_write_1ms(D_TIM_1MS_NOW_SETTING,COM_NOW_SETTING_DSP);
			}
			/////【その他】
			else
			{
				////// 設定値モニタデータの相切替設定値更新
				d_set_mon.mdu.set_phase = (ushort)set_mod_work[SET_WORK_OFS_0];
			}
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Demand設定値変更表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.2.4													
  機能 			: Demandの設定値変更を行う。								
  呼出し		: void set_demand_mod_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_demand_mod_dsp(void)
{
	int					cnt;			// ループカウンタ
	const STR_DSP_TBL*	pDmStrTbl;		// Demand文字テーブルポインタ
	const NUM_DSP_TBL*	pDmNumTbl;		// Demand数値テーブルポインタ
	int					pos;			// ポジション(0:縦 1:横)


	///タイトル表示(SET:MEASURE:DEMAND)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_MEASURE,SET_S_C_DEMAND);

	///ポジションを横にセット
	pos = ON;
	///Demand文字テーブルにラベル単位テーブルを格納
	pDmStrTbl	= set2_tbl;
	///Demand文字テーブルにDemandテーブルを格納
	pDmNumTbl	= &set2_num_tbl;
	///【表示方向が横以外】
	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
	{
		//// 縦表示
		pos = OFF;
		pDmStrTbl	= set2_tbl2;
	}
	/// 設定項目名,単位表示
	///Loop 1 start
	for(cnt = 0; cnt < SET_SET2_NUM; ++cnt)
	{
		////文字列セット(Z.100)を実行する
		str_set(pDmStrTbl[cnt].crdnt[pos].page, pDmStrTbl[cnt].crdnt[pos].colblk,
				pDmStrTbl[cnt].str, pDmStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
	}
	///Loop 1 end

	/// Demand Time表示
	///表示数値セット()を実行する。
	set_val(pDmNumTbl,0,pos,(long)set_mod_work[SET_WORK_OFS_0],DIS_REVERSE);

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	/// キー操作(データステップ1)(A.5)を実行する
	set_key_1step(&dispsts.lcdset[SET_DSP_LEVEL2],
				  &dispsts.lcdset[SET_DSP_LEVEL3],
				  &set_mod_work[SET_WORK_OFS_0],
//@[B021] 2015-02-19 壬生(変更) start
//@				  SET_DM_MIN, SET_DM_MAX, SET_DM_MIN, SET_DM_MAX);
				  SET_DM_MIN, SET_DM_MAX, SET_DM_MAX, SET_DM_MIN);
//@[B021] 2015-02-19 壬生(変更) end
				  
	///【エンターが押された場合】
	if (SW_ENTER == sw_data)
	{
		//// 変更選択状態をNOに設定
		set_chg_sts = NO;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Demand変更許可表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.2.5													
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_demand_permit_dsp(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_demand_permit_dsp(void)
{
	ulong		noWork;			///ローカルデータ： 数値変換用ワーク

	///タイトル表示(SET:MEASURE:DEMAND)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_MEASURE,SET_S_C_DEMAND);
	
	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);

	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL3);

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	/// 【Enter かつ 変更選択状態がYESの場合】
	if ((SW_ENTER == sw_data) && (YES == set_chg_sts))
	{
		//// デマンド時限を設定値(秒値)に変換する
		noWork = set2_dm_set_chg_tbl[set_mod_work[SET_WORK_OFS_0]];
		//// 【デマンド時限が更新されている場合】
		if (noWork != d_set_mon.mdu.dm)
		{
			/////設定変更要求データ(デマンド時限)に数値変換用ワークを格納
			d_set_req.mdu.mdu1.dm = noWork;
			//////設定変更要求データ[MDU1]に デマンド時限をセット
			d_set_req.mdu.set_chg[SET_MDU_REQ_MDU1] |= SET_MDU1_DM;
			///// "Now Setting"画面表示時間設定
			///// 汎用タイマライト<LIB.4>を実行する
			LIB_com_tim_write_1ms(D_TIM_1MS_NOW_SETTING,COM_NOW_SETTING_DSP);
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LineSys設定変更表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.2.6													
  機能 			: LineSysの設定値変更を行う。								
  呼出し		: void set_phase_mod_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: E13 PhaseからLineSysにﾓｼﾞｭｰﾙ名変更但し呼出し名は変更しない
 ****************************************************************************/
void	set_phase_mod_dsp(void)
{
	uchar				uplimit;				///ローカルデータ： 上限値

	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_MEASURE,SET_S_C_PHASE);
	
	///【4P以外の場合】
	if (POLE_4 != d_set_mon.etr.etr1.pole)
	{
		////上限値を3P3Wまでとする
		uplimit = SET_3P3W+1;
	}
	///【その他】
	else
	{
		////上限値を3P4Wまでとする
		uplimit = SET_3P4W+1;
	}

	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 2, 0, &set3_tbl[0], uplimit, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT );
	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 4, &set3_tbl[0], uplimit, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT );
	}

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	/// キー操作(データステップ1(UP/DWN逆))(A.7)を実行する
	set_key_1step_rev(&dispsts.lcdset[SET_DSP_LEVEL2],
					  &dispsts.lcdset[SET_DSP_LEVEL3],
					  &set_mod_work[SET_WORK_OFS_0],
//@[B021] 2015-02-19 壬生(変更) start
//@					  SET_1P2W, (uplimit-1), SET_1P2W, (uplimit-1));
					  SET_1P2W, (uplimit-1), (uplimit-1), SET_1P2W);
//@[B021] 2015-02-19 壬生(変更) end
	///【エンターが押された場合】
	if (SW_ENTER == sw_data)
	{
		//// 変更選択状態をNOに設定
		set_chg_sts = NO;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LineSys変更許可表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.2.7													
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_phase_permit_dsp(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: E13 PhaseからLineSysにﾓｼﾞｭｰﾙ名変更但し呼出し名は変更しない
 ****************************************************************************/
void	set_phase_permit_dsp(void)
{
	///タイトル表示(SET:MEASURE:LINE_S)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_MEASURE,SET_S_C_PHASE);
	
	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);

	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL3);
	
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	///【Enter かつ 変更選択状態がYESの場合】
	if ((SW_ENTER == sw_data) && (YES == set_chg_sts))
	{
		/// 【相線式が更新されている場合】
		if (set_mod_work[SET_WORK_OFS_0] != (ulong)d_set_mon.mdu.phase)
		{
			//////MDU設定変更(フェイズ)に設定変更用ワーク[0]を格納
			d_set_req.mdu.mdu1.phase = (ushort)set_mod_work[SET_WORK_OFS_0];
			//////設定変更要求データ[MDU1]に 相線式をセット
			d_set_req.mdu.set_chg[SET_MDU_REQ_MDU1] |= SET_MDU1_PHASE;
			///// "Now Setting"画面表示時間設定
			///// 汎用タイマライト<LIB.4>を実行する
			LIB_com_tim_write_1ms(D_TIM_1MS_NOW_SETTING,COM_NOW_SETTING_DSP);
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Pulse設定変更表示											
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.2.8													
  機能 			: Pulseの設定値変更を行う。									
  呼出し		: void set_pulse_mod_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_pulse_mod_dsp(void)
{
	const STR_DSP_TBL*	pPlsStrTbl;				///ローカルデータ： Pulse文字テーブルポインタ

	///Pulse文字テーブルに ラベル単位テーブルを格納
	pPlsStrTbl	= set5_tbl_kwh;

	///タイトル表示(SET:MEASURE:PULSE)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_MEASURE,SET_S_C_PULSE);

	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 2, 0, &set5_tbl[0], SET_SET5_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin,SET_DSP_MENU_ALL_OPT );
		////文字列セット(Z.100)を実行する
		str_set(pPlsStrTbl[0].crdnt[1].page, pPlsStrTbl[0].crdnt[1].colblk,
					pPlsStrTbl[0].str, pPlsStrTbl[0].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);

	}
	///【その他】
	else
	{
		////設定メニュー表示(LIB.LCD.5)を実行する
		lcd_disp_set_menu( 7, 4, &set5_tbl[0], SET_SET5_NUM, set_mod_work[SET_WORK_OFS_0], lcd_set.lcd1.directin, SET_DSP_MENU_ALL_OPT);
		////文字列セット(Z.100)を実行する
		str_set(pPlsStrTbl[0].crdnt[0].page, pPlsStrTbl[0].crdnt[0].colblk,
					pPlsStrTbl[0].str, pPlsStrTbl[0].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
	}
	
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	/// キー操作(データステップ1(UP/DWN逆))(A.7)を実行する
	set_key_1step_rev(&dispsts.lcdset[SET_DSP_LEVEL2],
					  &dispsts.lcdset[SET_DSP_LEVEL3],
					  &set_mod_work[SET_WORK_OFS_0],
//@[B021] 2015-02-19 壬生(変更) start
//@					  SET_PLS_1, SET_PLS_10000, SET_PLS_1, SET_PLS_10000);
					  SET_PLS_1, SET_PLS_10000, SET_PLS_10000, SET_PLS_1);
//@[B021] 2015-02-19 壬生(変更) end
	///【エンターが押された場合】
	if (SW_ENTER == sw_data)
	{
		//// 変更選択状態をNOに設定
		set_chg_sts = NO;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Pulse変更許可表示											
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.2.9													
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_pulse_permit_dsp(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_pulse_permit_dsp(void)
{
	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);

	/// キー操作(変更許可(設定用)(A.3)を実行する
	set_key_set_permit(SET_DSP_LEVEL3);
	
	///タイトル表示(SET:MEASURE:PULSE)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x07,SET_S_C_SET,SET_S_C_MEASURE,SET_S_C_PULSE);

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	/// 【Enter かつ 変更選択状態がYESの場合】
	if ( (SW_ENTER == sw_data) && (YES == set_chg_sts) )
	{
		//// 【パルス単位が更新されている場合】
		if ( set_mod_work[SET_WORK_OFS_0] != (ulong)d_set_mon.mdu.pulse )
		{
			/////MDU設定変更要求(パルス)に設定変更用ワークを格納
			d_set_req.mdu.mdu1.pulse = (ushort)set_mod_work[SET_WORK_OFS_0];
			/////設定変更要求データ[MDU1]に パルス単位をセット
			d_set_req.mdu.set_chg[SET_MDU_REQ_MDU1] |= SET_MDU1_PULSE;
			///// "Now Setting"画面表示時間設定
			///// 汎用タイマライト<LIB.4>を実行する
			LIB_com_tim_write_1ms(D_TIM_1MS_NOW_SETTING,COM_NOW_SETTING_DSP);
		}
	}
}
