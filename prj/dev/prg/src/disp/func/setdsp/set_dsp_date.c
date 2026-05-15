/****************************************************************/
/*																*/
/*	機種名		：電子式遮断器用MDU「計測表示ユニット」部		*/
/*				：												*/
/*	ファイル名	：set_dsp_date.c								*/
/*	処理名		：設定表示プログラム(DATE設定)					*/
/*																*/
/*	作成日		：2015-02-09 三並								*/
/*																*/
/*	改定[-]		：2015-02-09 三並		 						*/
/*																*/
/*																*/
/****************************************************************/
/********************************************************************/
/*	＜改定履歴＞													*/
/*	[-]：シス仕(LND-B1016、LND-B1016-A)対応							*/
/*	[-11] シス仕改定A対応											*/
/*		(表示機能、[A3][A11][A12][A13][A14][A15][A17][A19][A20][A24])*/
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
		void	set_date_dsp(void);					// Date表示								<1.1.3.5>
static	void	set_year_mod_dsp(void);				// Date設定値変更表示(年)				<1.1.3.5.1>
static	void	set_month_mod_dsp(void);			// Date設定値変更表示(月)				<1.1.3.5.2>
static	void	set_day_mod_dsp(void);				// Date設定値変更表示(日)				<1.1.3.5.3>
static	void	set_hour_mod_dsp(void);				// Date設定値変更表示(時)				<1.1.3.5.4>
static	void	set_minute_mod_dsp(void);			// Date設定値変更表示(分)				<1.1.3.5.5>
static	void	set_date_permit_dsp(void);			// Date変更許可表示						<1.1.3.5.6>
													// 日付補正								<1.1.3.5.6.1>
static	void	set_date_revise_dsp(TIME_DATA* date);
//@[-11]2014-12-04 追加(三並) start
													// 月末日取得							<1.1.3.5.6.2>
static	uchar	get_date_endmonth( uchar year, uchar mon);
//@[-11]2014-12-04 追加(三並) end
/********************************************************************/
/*					モジュール間共通データ							*/
/*					変数宣言部(設定表示機能共通)					*/
/********************************************************************/
/********************************************************************/
/*					テーブル宣言部									*/
/********************************************************************/
//----------------------
// SET-1
//----------------------
#define		SET_SET1_NUM			(7)
static const STR_DSP_TBL	set1_tbl[SET_SET1_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{6,		3},			{2,			1}},		SET_S_C_S1_DATE,	HANC,		0	},	// "DATE"
	{	{{6,		9},			{2,			10}},		SET_S_C_S1_TIME,	HANC,		0	},	// "/TIME"
	{	{{1,		11},		{4,			15}},		SET_S_C_ARROW,		HANC,		0	},	// "→"
	{	{{7,		6},			{3,			0}},		SET_S_C_UP,			HANC,		0	},	// "Λ"
	{	{{7,		7},			{4,			0}},		SET_S_C_DOWN,		HANC,		0	},	// "Ｖ"
	{	{{4,		10},		{3,			12}},		SET_S_C_MIDP,		HANC,		0	},	// "・"
	{	{{4,		11},		{4,			13}},		SET_S_C_MIDP,		HANC,		0	}	// "・"
};
static const STR_DSP_TBL	set1_tbl2[SET_SET1_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{6,		3},			{2,			1}},		SET_S_C_S1_DATE,	HANC,		0	},	// "DATE"
	{	{{6,		9},			{2,			10}},		SET_S_C_S1_TIME,	HANC,		0	},	// "/TIME"
	{	{{1,		11},		{4,			15}},		SET_S_C_ARROW,		HANC,		0	},	// "→"
	{	{{7,		6},			{3,			 0}},		SET_S_C_RIGHT,		HANC,		0	},	// ">"
	{	{{7,		7},			{4,			 0}},		SET_S_C_LEFT,		HANC,		0	},	// "<"
	{	{{4,		10},		{3,			 12}},		SET_S_C_MIDP,		HANC,		0	},	// "・"
	{	{{4,		11},		{4,			 13}},		SET_S_C_MIDP,		HANC,		0	}	// "・"
};
static const STR_DSP_TBL	set1_tbl_T[SET_SET1_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{6,		3},			{2,			1}},		SET_S_C_S1_DATE,	HANC,		0	},	// "DATE"
	{	{{6,		9},			{2,			10}},		SET_S_C_S1_TIME,	HANC,		0	},	// "/TIME"
	{	{{1,		11},		{4,			15}},		SET_S_C_ARROW,		HANC,		0	},	// "→"
	{	{{7,		10},		{3,			9}},		SET_S_C_UP,			HANC,		0	},	// "Λ"
	{	{{7,		11},		{4,			9}},		SET_S_C_DOWN,		HANC,		0	},	// "Ｖ"
	{	{{4,		10},		{3,			12}},		SET_S_C_MIDP,		HANC,		0	},	// "・"
	{	{{4,		11},		{4,			13}},		SET_S_C_MIDP,		HANC,		0	}	// "・"
};
static const STR_DSP_TBL	set1_tbl2_T[SET_SET1_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{6,		3},			{2,			1}},		SET_S_C_S1_DATE,	HANC,		0	},	// "DATE"
	{	{{6,		9},			{2,			10}},		SET_S_C_S1_TIME,	HANC,		0	},	// "/TIME"
	{	{{1,		11},		{4,			15}},		SET_S_C_ARROW,		HANC,		0	},	// "→"
	{	{{7,		10},		{3,			9}},		SET_S_C_RIGHT,		HANC,		0	},	// ">"
	{	{{7,		11},		{4,			9}},		SET_S_C_LEFT,		HANC,		0	},	// "<"
	{	{{4,		10},		{3,			12}},		SET_S_C_MIDP,		HANC,		0	},	// "・"
	{	{{4,		11},		{4,			13}},		SET_S_C_MIDP,		HANC,		0	}	// "・"
};
static const DATE_DSP_TBL	set1_date_tbl = {
	//	座標(縦),				座標(横),				文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
		{{7,		4},			{3,			1}},		FONT6,	0		// 年月日
};
static const DATE_DSP_TBL	set1_time_tbl = {
	//	座標(縦),				座標(横),				文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
		{{6,		10},		{3,			10}},		FONT6,	0		// 時刻
};

#define		SET_NUM_SET1_NUM		(5)
#define		SET_SET1_YEAR_OFS		(0)
#define		SET_SET1_MONTH_OFS		(1)
#define		SET_SET1_DAY_OFS		(2)
#define		SET_SET1_HOUR_OFS		(3)
#define		SET_SET1_MIN_OFS		(4)
static const NUM_DSP_TBL	set1_num_tbl[SET_NUM_SET1_NUM] = {
	//	座標(縦),				座標(横),				小数点位置,	表示桁数,	文字種別,	ゼロサプレス
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{7,		 4},		{3,			 1}},		0,			2,			FONT6,	NO		},	// 数値(年)
	{	{{4,		 4},		{3,			 4}},		0,			2,			FONT6,	NO		},	// 数値(月)
	{	{{1,		 4},		{3,			 7}},		0,			2,			FONT6,	NO		},	// 数値(日)
	{	{{6,		10},		{3,			10}},		0,			2,			FONT6,	NO		},	// 数値(時)
	{	{{3,		10},		{3,			13}},		0,			2,			FONT6,	NO		}	// 数値(分)
};
// 月末日テーブル
static const uchar		end_of_manth_tbl[SET_MONTH_MAX] = {
	31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
};

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Date表示													
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.5													
  機能 			: Date設定の表示および設定を行う。							
  呼出し		: void set_date_dsp(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_date_dsp(void)
{
	/// 【6項目】
	if (ON == dispsts.lcdset[SET_DSP_LEVEL6])
	{
		//// Date変更許可表示(1.1.3.5.6)を実行する
		set_date_permit_dsp();
	}
	/// 【5項目】
	else if (ON == dispsts.lcdset[SET_DSP_LEVEL5])
	{
		//// Date設定値変更表示(分)(1.1.3.5.5)を実行する
		set_minute_mod_dsp();
	}
	/// 【4項目】
	else if (ON == dispsts.lcdset[SET_DSP_LEVEL4])
	{
		//// Date設定値変更表示(時)(1.1.3.5.4)を実行する
		set_hour_mod_dsp();
	}
	///【3項目】
	else if (ON == dispsts.lcdset[SET_DSP_LEVEL3])
	{
		//// Date設定値変更表示(日)(1.1.3.5.3)を実行する
		set_day_mod_dsp();
	}
	///【2項目】
	else if (ON == dispsts.lcdset[SET_DSP_LEVEL2])
	{
		//// Date設定値変更表示(月)(1.1.3.5.2)を実行する
		set_month_mod_dsp();
	}
	///【その他】
	else
	{
		//// Date設定値変更表示(年)(1.1.3.5.1)を実行する
		set_year_mod_dsp();
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Date設定値変更表示(年)									
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.5.1													
  機能 			: Date(年)の設定値変更を行う。								
  呼出し		: void set_year_mod_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_year_mod_dsp(void)
{
	int					cnt;			///ローカルデータ： ループカウンタ
	const STR_DSP_TBL*	pDateStrTbl;	///ローカルデータ： Date文字テーブルポインタ
	const DATE_DSP_TBL*	pDateTbl;		///ローカルデータ： 年月日テーブルポインタ
	const DATE_DSP_TBL*	pTimeTbl;		///ローカルデータ： 時刻テーブルポインタ
	const NUM_DSP_TBL*	pModTbl;		///ローカルデータ： Date変更テーブルポインタ
	uchar				year;			///ローカルデータ： 年反転表示用ワーク
	int					pos;			///ローカルデータ： ポジション(0:縦 1:横)
//@[-11]2014-12-04 追加(三並) start
	TIME_DATA			date;			///ローカルデータ： 補正用日付
//@[-11]2014-12-04 追加(三並) end

	///ポジションを横にセット
	pos = ON;
	///Date文字テーブルにラベル単位テーブルを格納
	pDateStrTbl	= set1_tbl;
	///年月日テーブルに時計テーブル(年月日)を格納
	pDateTbl	= &set1_date_tbl;
	///時刻テーブルに時計テーブル(時分)を格納
	pTimeTbl	= &set1_time_tbl;
	///Date変更テーブルポインタに時計テーブルを格納
	pModTbl		= set1_num_tbl;
	///【表示方向が横以外】
	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
	{
		//// 縦表示
		pos = OFF;
		///////Date文字テーブルにラベル単位テーブルを格納
		pDateStrTbl	= set1_tbl2;
	}
	/// 設定項目名表示
	///Loop 1 start
	for(cnt = 0; cnt < SET_SET1_NUM; ++cnt)
	{
		////文字列セット(Z.100)を実行する
		str_set(pDateStrTbl[cnt].crdnt[pos].page, pDateStrTbl[cnt].crdnt[pos].colblk,
				pDateStrTbl[cnt].str, pDateStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
	}
	///Loop 1 end
	
	///タイトル表示(SET:DATE:_)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x03,SET_S_C_SET,SET_S_C_DATE,NULL);
	/// 年月日表示(Z.102)を実行する
	lcd_disp_Date(pDateTbl->crdnt[pos].page, pDateTbl->crdnt[pos].colblk,
				  set_mod_time, pDateTbl->chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
	/// 時刻表示(Z.103)を実行する
	lcd_disp_time(pTimeTbl->crdnt[pos].page, pTimeTbl->crdnt[pos].colblk,
				  set_mod_time, pTimeTbl->chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
	/// 設定値変更用時刻(年)をBIN変換
	year = BCD2BIN(set_mod_time.year);
	/// 年を反転表示
	///表示数値セット()を実行する。
	set_val(pModTbl,SET_SET1_YEAR_OFS,pos,(long)year,DIS_REVERSE);
	// 年更新用に設定変更用ワークに格納
	set_mod_work[SET_WORK_OFS_0] = (ulong)year;

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	/// キー操作(データステップ1)(A.8)を実行する
	set_key_1step(&dispsts.lcdset[SET_DSP_LEVEL1],
					&dispsts.lcdset[SET_DSP_LEVEL2],
					&set_mod_work[SET_WORK_OFS_0],
					SET_YEAR_MIN, SET_YEAR_MAX, SET_YEAR_MAX, SET_YEAR_MIN);

	/// 更新後の年を設定値変更用時刻に格納
	set_mod_time.year = BIN2BCD((uchar)set_mod_work[SET_WORK_OFS_0]);
//@[-11]2014-12-04 追加(三並) start
	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// Up
		case (ushort)SW_UP:
		//// Down
		case (ushort)SW_DOWN:
			///// 設定値変更用時刻(年)をBIN変換
			date.year = BCD2BIN(set_mod_time.year);
			///// 設定値変更用時刻(月)をBIN変換
			date.mon = BCD2BIN(set_mod_time.mon);
			///// 設定値変更用時刻(日)をBIN変換
			date.day = BCD2BIN(set_mod_time.day);
			///// 日付補正(1.1.3.5.6.1)を実行する
			set_date_revise_dsp(&date);
			///// 補正用日付(日)をBCD変換して設定値変更用時刻(日)に設定
			set_mod_time.day = BIN2BCD((uchar)date.day);
			break;
		////その他
		default :
			////// 未処理
			break;
	}
//@[-11]2014-12-04 追加(三並) end
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Date設定値変更表示(月)									
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.5.2													
  機能 			: Date(月)の設定値変更を行う。								
  呼出し		: void set_month_mod_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_month_mod_dsp(void)
{
	int					cnt;			///ローカルデータ： ループカウンタ
	const STR_DSP_TBL*	pDateStrTbl;	///ローカルデータ： Date文字テーブルポインタ
	const DATE_DSP_TBL*	pDateTbl;		///ローカルデータ： 年月日テーブルポインタ
	const DATE_DSP_TBL*	pTimeTbl;		///ローカルデータ： 時刻テーブルポインタ
	const NUM_DSP_TBL*	pModTbl;		///ローカルデータ： Date変更テーブルポインタ
	uchar				month;			///ローカルデータ： 月反転表示用ワーク
	int					pos;			///ローカルデータ： ポジション(0:縦 1:横)
//@[-11]2014-12-04 追加(三並) start
	TIME_DATA			date;			///ローカルデータ： 補正用日付
//@[-11]2014-12-04 追加(三並) end

	///ポジションを横にセット
	pos = ON;
	///Date文字テーブルにラベル単位テーブルを格納
	pDateStrTbl	= set1_tbl;
	///年月日テーブルに時計テーブル(年月日)を格納
	pDateTbl	= &set1_date_tbl;
	///時刻テーブルに時計テーブル(時分)を格納
	pTimeTbl	= &set1_time_tbl;
	///Date変更テーブルポインタに時計テーブルを格納
	pModTbl		= set1_num_tbl;
	///【表示方向が横以外】
	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
	{
		//// 縦表示
		pos = OFF;
		///////Date文字テーブルにラベル単位テーブルを格納
		pDateStrTbl	= set1_tbl2;
	}
	/// 設定項目名表示
	///Loop 1 start
	for(cnt = 0; cnt < SET_SET1_NUM; ++cnt)
	{
		////文字列セット(Z.100)を実行する
		str_set(pDateStrTbl[cnt].crdnt[pos].page, pDateStrTbl[cnt].crdnt[pos].colblk,
				pDateStrTbl[cnt].str, pDateStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
	}
	///Loop 1 end

	///タイトル表示(SET:DATE:_)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x03,SET_S_C_SET,SET_S_C_DATE,NULL);
	/// 年月日表示(Z.102)を実行する
	lcd_disp_Date(pDateTbl->crdnt[pos].page, pDateTbl->crdnt[pos].colblk,
				  set_mod_time, pDateTbl->chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
	/// 時刻表示(Z.103)を実行する
	lcd_disp_time(pTimeTbl->crdnt[pos].page, pTimeTbl->crdnt[pos].colblk,
				  set_mod_time, pTimeTbl->chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
	/// 設定値変更用時刻(月)をBIN変換
	month = BCD2BIN(set_mod_time.mon);
	
	/// 月を反転表示
	///表示数値セット()を実行する。
	set_val(pModTbl,SET_SET1_MONTH_OFS,pos,(long)month,DIS_REVERSE);
	// 月更新用に設定変更用ワークに格納
	set_mod_work[SET_WORK_OFS_0] = (ulong)month;

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	/// キー操作(データステップ1)(A.8)を実行する
	set_key_1step(&dispsts.lcdset[SET_DSP_LEVEL2],
					&dispsts.lcdset[SET_DSP_LEVEL3],
					&set_mod_work[SET_WORK_OFS_0],
					SET_MONTH_MIN, SET_MONTH_MAX, SET_MONTH_MAX, SET_MONTH_MIN);

	/// 更新後の月を設定値変更用時刻に格納
	set_mod_time.mon = BIN2BCD((uchar)set_mod_work[SET_WORK_OFS_0]);
//@[-11]2014-12-04 追加(三並) start
	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// Up
		case (ushort)SW_UP:
		//// Down
		case (ushort)SW_DOWN:
			///// 設定値変更用時刻(年)をBIN変換
			date.year = BCD2BIN(set_mod_time.year);
			///// 設定値変更用時刻(月)をBIN変換
			date.mon = BCD2BIN(set_mod_time.mon);
			///// 設定値変更用時刻(日)をBIN変換
			date.day = BCD2BIN(set_mod_time.day);
			///// 日付補正(1.1.3.5.6.1)を実行する
			set_date_revise_dsp(&date);
			///// 補正用日付(日)をBCD変換して設定値変更用時刻(日)に設定
			set_mod_time.day = BIN2BCD((uchar)date.day);
			break;
		//// Enter
		case (ushort)SW_ENTER:
			///// 月確定時月末日を取得する
			set_work = get_date_endmonth(BCD2BIN(set_mod_time.year),BCD2BIN(set_mod_time.mon));
			break;
		////その他
		default :
			////// 未処理
			break;
	}
//@[-11]2014-12-04 追加(三並) end
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Date設定値変更表示(日)									
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.5.3													
  機能 			: Date(日)の設定値変更を行う。								
  呼出し		: void set_day_mod_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_day_mod_dsp(void)
{
	int					cnt;			///ローカルデータ：ループカウンタ
	const STR_DSP_TBL*	pDateStrTbl;	///ローカルデータ：Date文字テーブルポインタ
	const DATE_DSP_TBL*	pDateTbl;		///ローカルデータ：年月日テーブルポインタ
	const DATE_DSP_TBL*	pTimeTbl;		///ローカルデータ：時刻テーブルポインタ
	const NUM_DSP_TBL*	pModTbl;		///ローカルデータ：Date変更テーブルポインタ
	uchar				day;			///ローカルデータ：日反転表示用ワーク
	int					pos;			///ローカルデータ：ポジション(0:縦 1:横)
	
	///タイトル表示(SET:DATE:_)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x03,SET_S_C_SET,SET_S_C_DATE,NULL);
	
	///ポジションを横にセット
	pos = ON;
	///Date文字テーブルにラベル単位テーブルを格納
	pDateStrTbl	= set1_tbl;
	///年月日テーブルに時計テーブル(年月日)を格納
	pDateTbl	= &set1_date_tbl;
	///時刻テーブルに時計テーブル(時分)を格納
	pTimeTbl	= &set1_time_tbl;
	///Date変更テーブルポインタに時計テーブルを格納
	pModTbl		= set1_num_tbl;
	///【表示方向が横以外】
	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
	{
		//// 縦表示
		pos = OFF;
		////Date文字テーブルにラベル単位テーブルを格納
		pDateStrTbl	= set1_tbl2;
	}
	/// 設定項目名表示
	///Loop 1 start
	for(cnt = 0; cnt < SET_SET1_NUM; ++cnt)
	{
		////文字列セット(Z.100)を実行する
		str_set(pDateStrTbl[cnt].crdnt[pos].page, pDateStrTbl[cnt].crdnt[pos].colblk,
				pDateStrTbl[cnt].str, pDateStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
	}
	///Loop 2 end
	/// 年月日表示(Z.102)を実行する
	lcd_disp_Date(pDateTbl->crdnt[pos].page, pDateTbl->crdnt[pos].colblk,
				  set_mod_time, pDateTbl->chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
	/// 時刻表示(Z.103)を実行する
	lcd_disp_time(pTimeTbl->crdnt[pos].page, pTimeTbl->crdnt[pos].colblk,
				  set_mod_time, pTimeTbl->chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
				  
	/// 設定値変更用時刻(日)をBIN変換
	day = BCD2BIN(set_mod_time.day);
	/// 日を反転表示
	///表示数値セット()を実行する。
	set_val(pModTbl,SET_SET1_DAY_OFS,pos,(long)day,DIS_REVERSE);
	// 日更新用に設定変更用ワークに格納
	set_mod_work[SET_WORK_OFS_0] = (ulong)day;

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	/// キー操作(データステップ1)(A.8)を実行する
	set_key_1step(&dispsts.lcdset[SET_DSP_LEVEL3],
					&dispsts.lcdset[SET_DSP_LEVEL4],
					&set_mod_work[SET_WORK_OFS_0],
//@[-11]2014-12-04 変更(三並) start
//@					SET_DAY_MIN, SET_DAY_MAX, SET_DAY_MAX, SET_DAY_MIN);
					SET_DAY_MIN, set_work, set_work, SET_DAY_MIN);
//@[-11]2014-12-04 追加(三並) end
	/// 更新後の日を設定値変更用時刻に格納
	set_mod_time.day = BIN2BCD((uchar)set_mod_work[SET_WORK_OFS_0]);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Date設定値変更表示(時)									
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.5.4													
  機能 			: Date(時)の設定値変更を行う。								
  呼出し		: void set_hour_mod_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_hour_mod_dsp(void)
{
	int					cnt;			///ローカルデータ： ループカウンタ
	const STR_DSP_TBL*	pDateStrTbl;	///ローカルデータ： Date文字テーブルポインタ
	const DATE_DSP_TBL*	pDateTbl;		///ローカルデータ： 年月日テーブルポインタ
	const DATE_DSP_TBL*	pTimeTbl;		///ローカルデータ： 時刻テーブルポインタ
	const NUM_DSP_TBL*	pModTbl;		///ローカルデータ： Date変更テーブルポインタ
	uchar				hour;			///ローカルデータ： 時反転表示用ワーク
	int					pos;			///ローカルデータ： ポジション(0:縦 1:横)

	///ポジションを横にセット
	pos = ON;
	///Date文字テーブルにラベル単位テーブルを格納
	pDateStrTbl	= set1_tbl_T;
	///年月日テーブルに時計テーブル(年月日)を格納
	pDateTbl	= &set1_date_tbl;
	///時刻テーブルに時計テーブル(時分)を格納
	pTimeTbl	= &set1_time_tbl;
	///Date変更テーブルポインタに時計テーブルを格納
	pModTbl		= set1_num_tbl;
	///【表示方向が横以外】
	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
	{
		//// 縦表示
		pos = OFF;
		////Date文字テーブルにラベル単位テーブルを格納
		pDateStrTbl	= set1_tbl2_T;
	}
	/// 設定項目名表示
	///Loop 1start
	for(cnt = 0; cnt < SET_SET1_NUM; ++cnt)
	{
		////文字列セット(Z.100)を実行する
		str_set(pDateStrTbl[cnt].crdnt[pos].page, pDateStrTbl[cnt].crdnt[pos].colblk,
				pDateStrTbl[cnt].str, pDateStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
	}
	///Loop 1 end
	
	/// 年月日表示(Z.102)を実行する
	lcd_disp_Date(pDateTbl->crdnt[pos].page, pDateTbl->crdnt[pos].colblk,
				  set_mod_time, pDateTbl->chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
	/// 時刻表示(Z.103)を実行する
	lcd_disp_time(pTimeTbl->crdnt[pos].page, pTimeTbl->crdnt[pos].colblk,
				  set_mod_time, pTimeTbl->chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
	/// 設定値変更用時刻(時)をBIN変換
	hour = BCD2BIN(set_mod_time.hour);
	
	/// 時を反転表示
	///表示数値セット()を実行する。
	set_val(pModTbl,SET_SET1_HOUR_OFS,pos,(long)hour,DIS_REVERSE);
	
	/// 時更新用に設定変更用ワークに格納
	set_mod_work[SET_WORK_OFS_0] = (ulong)hour;
	
	///タイトル表示(SET:DATE:_)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x03,SET_S_C_SET,SET_S_C_DATE,NULL);

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	/// キー操作(データステップ1)(A.8)を実行する
	set_key_1step(&dispsts.lcdset[SET_DSP_LEVEL4],
					&dispsts.lcdset[SET_DSP_LEVEL5],
					&set_mod_work[SET_WORK_OFS_0],
					SET_HOUR_MIN, SET_HOUR_MAX, SET_HOUR_MAX, SET_HOUR_MIN);
	/// 更新後の時を設定値変更用時刻に格納
	set_mod_time.hour = BIN2BCD((uchar)set_mod_work[SET_WORK_OFS_0]);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Date設定値変更表示(分)									
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.5.5													
  機能 			: Date(分)の設定値変更を行う。								
  呼出し		: void set_minute_mod_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_minute_mod_dsp(void)
{
	int					cnt;			///ローカルデータ： ループカウンタ
	const STR_DSP_TBL*	pDateStrTbl;	///ローカルデータ： Date文字テーブルポインタ
	const DATE_DSP_TBL*	pDateTbl;		///ローカルデータ： 年月日テーブルポインタ
	const DATE_DSP_TBL*	pTimeTbl;		///ローカルデータ： 時刻テーブルポインタ
	const NUM_DSP_TBL*	pModTbl;		///ローカルデータ： Date変更テーブルポインタ
	uchar				min;			///ローカルデータ： 時反転表示用ワーク
	int					pos;			///ローカルデータ： ポジション(0:縦 1:横)

	///ポジションを横にセット
	pos = ON;
	///Date文字テーブルにラベル単位テーブルを格納
	pDateStrTbl	= set1_tbl_T;
	///年月日テーブルに時計テーブル(年月日)を格納
	pDateTbl	= &set1_date_tbl;
	///時刻テーブルに時計テーブル(時分)を格納
	pTimeTbl	= &set1_time_tbl;
	///Date変更テーブルポインタに時計テーブルを格納
	pModTbl		= set1_num_tbl;
	///【表示方向が横以外】
	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
	{
		//// 縦表示
		pos = OFF;
		///Date文字テーブルにラベル単位テーブルを格納・
		pDateStrTbl	= set1_tbl2_T;
	}
	/// 設定項目名表示
	///Loop 1 start
	for(cnt = 0; cnt < SET_SET1_NUM; ++cnt)
	{
		////文字列セット(Z.100)を実行する
		str_set(pDateStrTbl[cnt].crdnt[pos].page, pDateStrTbl[cnt].crdnt[pos].colblk,
				pDateStrTbl[cnt].str, pDateStrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
	}
	///Loop 1 end
	
	/// 年月日表示(Z.102)を実行する
	lcd_disp_Date(pDateTbl->crdnt[pos].page, pDateTbl->crdnt[pos].colblk,
				  set_mod_time, pDateTbl->chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
	/// 時刻表示(Z.103)を実行する
	lcd_disp_time(pTimeTbl->crdnt[pos].page, pTimeTbl->crdnt[pos].colblk,
				  set_mod_time, pTimeTbl->chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
	/// 設定値変更用時刻(秒)をBIN変換
	min = BCD2BIN(set_mod_time.min);
	
	/// 分を反転表示
	///表示数値セット()を実行する。
	set_val(pModTbl,SET_SET1_MIN_OFS,pos,(long)min,DIS_REVERSE);
	
	/// 分更新用に設定変更用ワークに格納
	set_mod_work[SET_WORK_OFS_0] = (ulong)min;
	
	///タイトル表示(SET:DATE:_)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x03,SET_S_C_SET,SET_S_C_DATE,NULL);

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	/// キー操作(データステップ1)(A.5)を実行する
	set_key_1step(&dispsts.lcdset[SET_DSP_LEVEL5],
				  &dispsts.lcdset[SET_DSP_LEVEL6],
				  &set_mod_work[SET_WORK_OFS_0],
				  SET_MINUTE_MIN, SET_MINUTE_MAX, SET_MINUTE_MAX, SET_MINUTE_MIN);

	// 更新後の分を設定値変更用時刻に格納
	set_mod_time.min = BIN2BCD((uchar)set_mod_work[SET_WORK_OFS_0]);

	///【エンターが押された場合】
	if (SW_ENTER == sw_data)
	{
		// 変更選択状態をNOに設定
		set_chg_sts = NO;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Date変更許可表示											
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.5.6													
  機能 			: 変更許可画面の表示および設定値の確定を行う。				
  呼出し		: void set_date_permit_dsp(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_date_permit_dsp(void)
{
	TIME_DATA		date;		///ローカルデータ： 補正用日付

	///補正用日付を0クリア
	memset((uchar*)&date, 0, sizeof(date));

	///タイトル表示(SET:DATE:_)
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x03,SET_S_C_SET,SET_S_C_DATE,NULL);
	
	///変更許可画面(Z.104)を実行する
	lcd_disp_change((uchar)set_chg_sts);

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	///キー操作(変更許可)(A.2)を実行する
	set_key_permit(SET_DSP_LEVEL6);


	/// 【Enter かつ 変更選択状態がYESの場合】
	if ((SW_ENTER == sw_data) && (YES == set_chg_sts))
	{
		//// 年月日をBIN変換して補正用日付に設定
		date.year = BCD2BIN(set_mod_time.year);
		date.mon = BCD2BIN(set_mod_time.mon);
		date.day = BCD2BIN(set_mod_time.day);
		//// 日付補正(1.1.3.5.6.1)を実行する
		set_date_revise_dsp(&date);
		//// 補正用日付(日)をBCD変換して設定値変更用時刻(日)に設定
		set_mod_time.day = BIN2BCD(date.day);

		//// 【現在時刻が更新されている場合】
		if (OK != memcmp(&set_mod_time.min, &d_meter.mdu.time_data.min, sizeof(TIME_DATA) - 1))
		{
			/////設定用時刻を設定値変更用時刻に書き換える
			memcpy((uchar*)&d_set_req.mdu.mdu2.set_time, (uchar*)&set_mod_time, (uchar)sizeof(TIME_DATA));
			/////変更要求データ[MDU2]に現在時刻セットをセット
			d_set_req.mdu.set_chg[SET_MDU_REQ_MDU2] |= SET_MDU2_TIME;
			///// "Now Setting"画面表示時間設定
			///// 汎用タイマライト<LIB.4>を実行する
			LIB_com_tim_write_1ms(D_TIM_1MS_NOW_SETTING,COM_NOW_SETTING_DSP);
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 日付補正													
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.5.6.1												
  機能 			: 大小月および閏年を考慮した年月日の補正を行う。			
  呼出し		: void set_date_revise_dsp(TIME_DATA* date)					
  引数			: 日付														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_date_revise_dsp(
TIME_DATA* date				//日付
)
{
	ushort		year;		///ローカルデータ： 年ワーク
	ushort		leap;		///ローカルデータ： 閏年フラグ
	uchar		endMonth;	///ローカルデータ： 月末日

	/// 閏年判定
	/// 年ワークに 日付(データ)+2000 を格納
	year = date->year + SET_ADD_YEAR;
	///閏年フラグをOFF
	leap = OFF;
	///【年ワークを4で割った余りが0】
	if (0 == (year % SET_LEAP_4))
	{
		////【年ワークを100で割った余りが0】
		if (0 == (year % SET_LEAP_100))
		{
			/////【年ワークを400で割った余りが0】
			if (0 == (year % SET_LEAP_400))
			{
				////// 閏年フラグON
				leap = ON;
			}
		}
		////【その他】
		else
		{
			///// 閏年フラグON
			leap = ON;
		}
	}
	/// 月末日決定
	///【日付(月)が2月 かつ 閏年フラグがON】
	if ((SET_FEB == date->mon) && (ON == leap))
	{
		//// 閏年の2月末日
		////月末日を29日に設定
		endMonth = SET_LEAP_DAY;
	}
	///【その他】
	else
	{
		////最終日に月末日テーブルを格納
		endMonth = end_of_manth_tbl[date->mon - 1];
	}
	/// 【範囲外の場合、月末日に補正する】
	if (endMonth < date->day)
	{
		////日付(日)に月末日を格納
		date->day = endMonth;
	}
}
//@[-11]2014-12-04 追加(三並) start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 月末日取得												
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.5.6.2												
  機能 			: 大小月および閏年を考慮した月末日を算出する。				
  呼出し		: void set_date_revise_dsp(TIME_DATA* date)					
  引数			: 年、月													
  戻り値		: 月末日													
  備考			: なし														
 ****************************************************************************/
uchar	get_date_endmonth(
	uchar		year,						// 年
	uchar		mon							// 月
)
{
	ushort		year_work;		///ローカルデータ： 年ワーク
	ushort		leap;			///ローカルデータ： 閏年フラグ
	uchar		ret_endMonth;	///ローカルデータ： 月末日(戻り値)

	/// 閏年判定
	/// 年ワークに 日付(データ)+2000 を格納
	year_work =  year + SET_ADD_YEAR;
	///閏年フラグをOFF
	leap = OFF;
	///【年ワークを4で割った余りが0】
	if (0 == (year_work % SET_LEAP_4))
	{
		////【年ワークを100で割った余りが0】
		if (0 == (year_work % SET_LEAP_100))
		{
			/////【年ワークを400で割った余りが0】
			if (0 == (year_work % SET_LEAP_400))
			{
				////// 閏年フラグON
				leap = ON;
			}
		}
		////【その他】
		else
		{
			///// 閏年フラグON
			leap = ON;
		}
	}
	/// 月末日決定
	///【日付(月)が2月 かつ 閏年フラグがON】
	if ((SET_FEB == mon) && (ON == leap))
	{
		//// 閏年の2月末日
		////月末日を29日に設定
		ret_endMonth = SET_LEAP_DAY;
	}
	///【その他】
	else
	{
		////最終日に月末日テーブルを格納
		ret_endMonth = end_of_manth_tbl[mon - 1];
	}
	
	///関数を終了する
	///return(ret_endMonth)
	return(ret_endMonth);
}
//@[-11]2014-12-04 追加(三並) end
