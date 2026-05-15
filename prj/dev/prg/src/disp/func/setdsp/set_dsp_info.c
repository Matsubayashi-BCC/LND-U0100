/****************************************************************/
/*																*/
/*	機種名		：電子式遮断器用MDU「計測表示ユニット」部		*/
/*				：												*/
/*	ファイル名	：set_dsp_info.c								*/
/*	処理名		：設定表示プログラム(インフォメーション)		*/
/*																*/
/*	作成日		：2015-02-09 三並								*/
/*																*/
/*	改定[-]		：2015-02-09 三並		 						*/
/*	改定[A]		：2015-01-22 三並								*/
/*	改定[B]		：2015-02-20 三並								*/
/*	改定[D]		：2016-07-19 香川								*/
/*	改定[J]		：2018-04-16 三並								*/
/*	改定[K]		：2018-04-23 吉川								*/
/*																*/
/****************************************************************/
/********************************************************************/
/*	＜改定履歴＞													*/
/*	[-]：シス仕(LND-B1016、LND-B1016-A)対応							*/
/*	[-10] 流用元からの変更(表示機能)								*/
/*	[-11] シス仕改定A対応											*/
/*		(表示機能、[A3][A11][A12][A13][A14][A15][A17][A19][A20][A24])*/
/*																	*/
/*	<組合わせ試験不具合による改定>									*/
/*	[A]：シス仕(LND-B1016-A)、外仕(LND-E1017-A)対応					*/
/*	[A103] アドレス情報が正しく表示されない不具合修正				*/
/*		   [障害通知書番号：NS00215]								*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[B]：シス仕(LND-B1016-B)対応									*/
/*	[B021] : 表示サイクリック(スクロール)対応						*/
/*	[B028] ：モデル表示内のI0r表示についてNF時は「---」表示とする。	*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[D]：シス仕(LND-B1016-D)対応									*/
/*		 改定番号-1についても、同じ改定番号に含む					*/
/*	[D032] ：インフォメーションの表示項目をMODEL、ADDRESSから		*/
/*			 MODEL(ADDRESSを含む)、PROTECT、ALARM、MEASUREに変更し、*/
/*			 それぞれの設定内容を表示する							*/
/*	[D032-1]：インフォメーションのMODELの情報頁で					*/
/*			 Enterを5秒押下でF/Wバージョンを表示する				*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[J]：シス仕(LND-B1016-H)対応									*/
/*	[J40]：CT定格250A時の表示を0.1A単位に変更。						*/
/*	[J41]：250AF以下は250AFと表示するように変更。					*/
/*																	*/
/*	[K]：シス仕(LND-B1016-K)対応									*/
/*	[K024]：機器情報表示画面の伝送種別表示値を変更					*/
/*	[K031]：INFO-MODEL画面にて、個別仕様対応有無が見分けられるよう、*/
/*			メーカー判別コード毎に記号を遮断器種別に付与する。		*/
/*																	*/
/********************************************************************/

/********************************************************************/
/*                  インクルードファイル部                        	*/
/********************************************************************/
#include	"set_dsp.h"

/********************************************************************/
/*      			外部関数宣言部                                  */
/********************************************************************/
//@[-10][-11] 2014-10-29 追加(三並) start
extern	uchar	check_master_format_pnl(void);		// フォーマット判定処理(パネルカット)<COM.PNL.4>
//@[-10][-11] 2014-10-29 追加(三並) end
//@ [D032] 2016-07-19 追加(香川)start
extern	long	cal_ltd(uchar *decimal);			// LTD表示値計算						<1.1.1.5.1>
extern	long	cal_std(uchar *decimal);			// STD表示値計算						<1.1.1.5.2>
extern	uchar	get_bnet_address(uchar* p_address);	// B/NETアドレス取得					<1.5>
extern	uchar	get_cclink_address(uchar* p_address);// CCLINKアドレス取得					<1.3>
//@ [D032] 2016-07-19 追加(香川)end
//@ [K024] 2018-04-23 追加 (吉川）start
extern uchar	get_modbus_address(uchar* p_address);// Modbusアドレス取得					<1.6>
//@ [K024] 2018-04-23 追加 (吉川）end

/********************************************************************/
/*                  内部関数宣言部  （プロトタイプ宣言）            */
/********************************************************************/
		void	set_info_dsp(void);					// インフォメーション表示				<1.1.2.4>
static	void	set_info_menu_dsp(void);			// インフォメーションメニュー表示		<1.1.2.4.1>
static	void	set_info_model_dsp(void);			// モデル情報表示						<1.1.2.4.2>
//@ [D032] 2016-07-19 変更(香川)start
//@static	void	set_info_address_dsp(void);			// アドレス情報表示						<1.1.2.4.3>
static	void	set_info_protect_dsp(void);			// 保護特性設定情報表示					<1.1.2.4.3>
static	void	set_info_alarm_dsp(void);			// 警報設定情報表示						<1.1.2.4.4>
static	void	set_info_measure_dsp(void);			// 計測設定情報表示						<1.1.2.4.5>
//@ [D032] 2016-07-19 変更(香川)end
//@ [D032-1] 2016-07-19 追加(香川)start
static	void	set_info_fwversion_dsp(void);		// F/Wバージョン表示					<1.1.2.4.6>
//@ [D032-1] 2016-07-19 追加(香川)end
/********************************************************************/
/*					テーブル宣言部									*/
/********************************************************************/
//////////////////////////
// インフォメーションメニュー画面
//////////////////////////
//インフォメーションメニュー
//@ [D032] 2016-07-19 変更(香川) start
//@#define		SET_MENU10_NUM			(2)
#define		SET_MENU10_NUM			(4)
//@ [D032] 2016-07-19 変更(香川) end
static const uchar *menu10_tbl[SET_MENU10_NUM] = {
	//	項目表示
	SET_R_C_MODEL,			//" MODEL     "
//@ [D032] 2016-07-19 変更(香川) start
//@	SET_R_C_ADDRESS			//" ADDRESS   "
	SET_P_C_PROTECT,		//" PROTECT  "
	SET_S_C_ALARM,			//" ALARM    "
	SET_S_C_MEASURE			//" MEASURE  "
//@ [D032] 2016-07-19 変更(香川) end
};
//インフォメーション・モデル
//@ [D032] 2016-07-19 変更(香川) start
//@#define		SET_MODEL_NUM			(4)
#define		SET_MODEL_NUM			(6)
//@ [D032] 2016-07-19 変更(香川) end
static const STR_DSP_TBL	model_tbl[SET_MODEL_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
//@ [D032] 2016-07-19 変更(香川) start
//@	{	{{7,		 3},		{2,			1}},		SET_R_C_TYPE,		HANC,		0	},	// "TYPE   /"
//@	{	{{7,		 6},		{3,			1}},		SET_R_C_AF,			HANC,		0	},	// "AF     /"
//@	{	{{7,		 9},		{4,			1}},		SET_R_C_IO,			HANC,		0	},	// "I⊿nMAX/"
//@	{	{{7,		12},		{5,			1}},		SET_R_C_POLE,		HANC,		0	}	// "POLE   /"
	{	{{7,		 3},		{1,			1}},		SET_R_C_TYPE,		HANC,		0	},	// "TYPE   /"
	{	{{7,		 5},		{2,			1}},		SET_R_C_AF,			HANC,		0	},	// "AF     /"
	{	{{7,		 7},		{3,			1}},		SET_R_C_IO,			HANC,		0	},	// "I⊿nMAX /"
	{	{{7,		 9},		{4,			1}},		SET_R_C_POLE,		HANC,		0	},	// "POLE   /"
	{	{{7,		11},		{5,			1}},		SET_R_C_COM,		HANC,		0	},	// "COM    /"
	{	{{7,		13},		{6,			1}},		SET_R_C_ADDRESS,	HANC,		0	}	// "ADDRESS/"
//@ [D032] 2016-07-19 変更(香川) end
};
//インフォメーション・モデル機種
#define		SET_MODEL_TYPE_NUM			(3)
static const STR_DSP_TBL	model_type_tbl[SET_MODEL_TYPE_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
//@ [D032] 2016-07-19 変更(香川) start
//@	{	{{2,		 4},		{2,			7}},		SET_R_C_TNF,		HANC,		0	},	// "NF"
//@	{	{{2,		 4},		{2,			7}},		SET_R_C_TNV,		HANC,		0	},	// "NV"
//@	{	{{4,		 4},		{2,			7}},		SET_R_C_TNFZ,		HANC,		0	}	// "NF_Z"
	{	{{1,		 4},		{1,			14}},		SET_R_C_TNF,		HANC,		0	},	// "NF"
	{	{{1,		 4},		{1,			14}},		SET_R_C_TNV,		HANC,		0	},	// "NV"
	{	{{3,		 4},		{1,			12}},		SET_R_C_TNFZ,		HANC,		0	}	// "NF_Z"
//@ [D032] 2016-07-19 変更(香川) end
};

//@ [K031] 2018-06-26 追加(三並)start
// 個別仕様がある場合、メーカー判別コードに応じて記号を付与するため、表示位置を2ドットずらす。
static const STR_DSP_TBL	model_type_tbl_to[SET_MODEL_TYPE_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{3,		 4},		{1,			12}},		SET_R_C_TNF_T,		HANC,		0	},	// "NF T"
	{	{{3,		 4},		{1,			12}},		SET_R_C_TNV_T,		HANC,		0	},	// "NV T"
	{	{{5,		 4},		{1,			10}},		SET_R_C_TNFZ_T,		HANC,		0	}	// "NF_Z T"
};
//@ [K031] 2018-06-26 追加(三並)end

//インフォメーション・モデルAF
#define		SET_MODEL_AF_NUM			(16)
static const STR_DSP_TBL	model_af_tbl[SET_MODEL_AF_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
//@ [D032] 2016-07-19 変更(香川) start
//@	{	{{5,		 7},		{3,			7}},		SET_R_C_250AF,		HANC,		0	},	// "250AF"
//@	{	{{4,		 7},		{3,			7}},		SET_R_C_32AF,		HANC,		0	},	// "32AF"
//@	{	{{4,		 7},		{3,			7}},		SET_R_C_63AF,		HANC,		0	},	// "63AF"
//@	{	{{5,		 7},		{3,			7}},		SET_R_C_100AF,		HANC,		0	},	// "100AF"
//@	{	{{5,		 7},		{3,			7}},		SET_R_C_125AF,		HANC,		0	},	// "125AF"
//@	{	{{5,		 7},		{3,			7}},		SET_R_C_160AF,		HANC,		0	},	// "160AF"
//@	{	{{5,		 7},		{3,			7}},		SET_R_C_225AF,		HANC,		0	},	// "225AF"
//@	{	{{5,		 7},		{3,			7}},		SET_R_C_250AF,		HANC,		0	},	// "250AF"
//@	{	{{5,		 7},		{3,			7}},		SET_R_C_400AF,		HANC,		0	},	// "400AF"
//@	{	{{5,		 7},		{3,			7}},		SET_R_C_600AF,		HANC,		0	},	// "600AF"
//@	{	{{5,		 7},		{3,			7}},		SET_R_C_630AF,		HANC,		0	},	// "630AF"
//@	{	{{5,		 7},		{3,			7}},		SET_R_C_800AF,		HANC,		0	},	// "800AF"
//@	{	{{6,		 7},		{3,			7}},		SET_R_C_1000AF,		HANC,		0	},	// "1000AF"
//@	{	{{6,		 7},		{3,			7}},		SET_R_C_1200AF,		HANC,		0	},	// "1200AF"
//@	{	{{6,		 7},		{3,			7}},		SET_R_C_1250AF,		HANC,		0	},	// "1250AF"
//@	{	{{6,		 7},		{3,			7}},		SET_R_C_1600AF,		HANC,		0	}	// "1600AF"
	{	{{4,		 6},		{2,			11}},		SET_R_C_250AF,		HANC,		0	},	// "250AF"
	{	{{3,		 6},		{2,			12}},		SET_R_C_32AF,		HANC,		0	},	// "32AF"
	{	{{3,		 6},		{2,			12}},		SET_R_C_63AF,		HANC,		0	},	// "63AF"
	{	{{4,		 6},		{2,			11}},		SET_R_C_100AF,		HANC,		0	},	// "100AF"
	{	{{4,		 6},		{2,			11}},		SET_R_C_125AF,		HANC,		0	},	// "125AF"
	{	{{4,		 6},		{2,			11}},		SET_R_C_160AF,		HANC,		0	},	// "160AF"
	{	{{4,		 6},		{2,			11}},		SET_R_C_225AF,		HANC,		0	},	// "225AF"
	{	{{4,		 6},		{2,			11}},		SET_R_C_250AF,		HANC,		0	},	// "250AF"
	{	{{4,		 6},		{2,			11}},		SET_R_C_400AF,		HANC,		0	},	// "400AF"
	{	{{4,		 6},		{2,			11}},		SET_R_C_600AF,		HANC,		0	},	// "600AF"
	{	{{4,		 6},		{2,			11}},		SET_R_C_630AF,		HANC,		0	},	// "630AF"
	{	{{4,		 6},		{2,			11}},		SET_R_C_800AF,		HANC,		0	},	// "800AF"
	{	{{5,		 6},		{2,			10}},		SET_R_C_1000AF,		HANC,		0	},	// "1000AF"
	{	{{5,		 6},		{2,			10}},		SET_R_C_1200AF,		HANC,		0	},	// "1200AF"
	{	{{5,		 6},		{2,			10}},		SET_R_C_1250AF,		HANC,		0	},	// "1250AF"
	{	{{5,		 6},		{2,			10}},		SET_R_C_1600AF,		HANC,		0	}	// "1600AF"
//@ [D032] 2016-07-19 変更(香川) end
};
//インフォメーション・モデル漏電特性

//@[B028] 2015-02-19 変更(三並) start
//@#define		SET_MODEL_IO_NUM			(5)
#define		SET_MODEL_IO_NUM			(6)
//@[B028] 2015-02-19 変更(三並) end
static const STR_DSP_TBL	model_io_tbl[SET_MODEL_IO_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
//@ [D032] 2016-07-19 変更(香川) start
//@	{	{{4,		 10},		{4,			7}},		SET_R_C_30MA,		HANC,		0	},	// "30mA"
//@	{	{{4,		 10},		{4,			7}},		SET_R_C_30MA,		HANC,		0	},	// "30mA"
//@	{	{{4,		 10},		{4,			7}},		SET_R_C_50MA,		HANC,		0	},	// "50mA"
//@	{	{{5,		 10},		{4,			7}},		SET_R_C_500MA,		HANC,		0	},	// "500mA"
//@	{	{{6,		 10},		{4,			7}},		SET_R_C_1000MA,		HANC,		0	}	// "1000mA"
//@//@[B028] 2015-02-19 追加(三並) start
//@	,{	{{6,		 10},		{4,			7}},		SET_R_C_BAR_MA,		HANC,		0	}	// "----mA"
//@//@[B028] 2015-02-19 追加(三並) end
	{	{{3,		  8},		{3,			12}},		SET_R_C_30MA,		HANC,		0	},	// "30mA"
	{	{{3,		  8},		{3,			12}},		SET_R_C_30MA,		HANC,		0	},	// "30mA"
	{	{{3,		  8},		{3,			12}},		SET_R_C_50MA,		HANC,		0	},	// "50mA"
	{	{{4,		  8},		{3,			11}},		SET_R_C_500MA,		HANC,		0	},	// "500mA"
	{	{{5,		  8},		{3,			10}},		SET_R_C_1000MA,		HANC,		0	},	// "1000mA"
	{	{{5,		  8},		{3,			10}},		SET_R_C_BAR_MA,		HANC,		0	}	// "----mA"
//@ [D032] 2016-07-19 変更(香川) end
};
//インフォメーション・モデル極数
#define		SET_MODEL_POLE_NUM			(2)
static const STR_DSP_TBL	model_pole_tbl[SET_MODEL_POLE_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
//@ [D032] 2016-07-19 変更(香川) start
//@	{	{{2,		13},		{5,			7}},		SET_R_C_3P,			HANC,		0	},	// "3P"
//@	{	{{2,		13},		{5,			7}},		SET_R_C_4P,			HANC,		0	}	// "4P"
	{	{{1,		10},		{4,			14}},		SET_R_C_3P,			HANC,		0	},	// "3P"
	{	{{1,		10},		{4,			14}},		SET_R_C_4P,			HANC,		0	}	// "4P"
//@ [D032] 2016-07-19 変更(香川) end
};

//@ [D032] 2016-07-19 追加(香川) start
//インフォメーション・モデル伝送穫別
#define		SET_MODEL_COM_NUM			(5)
static const STR_DSP_TBL	model_com_tbl[SET_MODEL_COM_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{2,		12},		{5,			13}},		SET_I_MDL_C_NO_COM,	HANC,		0	},	// "---"
	{	{{4,		12},		{5,			11}},		SET_I_MDL_C_BNET,	HANC,		0	},	// "B/NET"
	{	{{6,		12},		{5,			 9}},		SET_I_MDL_C_CCLINK,	HANC,		0	},	// "CC-Link"
	{	{{5,		12},		{5,			10}},		SET_I_MDL_C_MODBUS,	HANC,		0	},	// "MODBUS"
	{	{{4,		12},		{5,			11}},		SET_I_MDL_C_PULSE,	HANC,		0	}	// "PULSE"
};
//@ [D032] 2016-07-19 追加(香川) end

//@ [D032] 2016-07-19 変更(香川) start
//@//インフォメーション・アドレス
//@#define		SET_ADDRESS_NUM			(2)
//@static const NUM_DSP_TBL	address_tbl[SET_ADDRESS_NUM] = {
//@	//	座標(縦),				座標(横),				小数点位置,	表示桁数,	文字種別,	ゼロサプレス
//@	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
//@	{	{{3,		4},			{2,			9}},		0,			3,			SLIMHANC,		YES		},	// 数値縦(アドレス値(下位8ビット))
//@	{	{{3,		4},			{2,			9}},		0,			3,			FONT4,			YES		}	// 数値横(アドレス値(下位8ビット))
//@};
//@//インフォメーション・アドレス範囲外
//@#define		SET_ADDRESS_NO_NUM			(2)
//@static const STR_DSP_TBL	address_no_tbl[SET_ADDRESS_NO_NUM] = {
//@	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
//@	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
//@	{	{{3,		4},			{2,			9}},		SET_R_C_NO_ADD,		SLIMHANC,	0	},	// "---"
//@	{	{{3,		4},			{2,			9}},		SET_R_C_NO_ADD,		FONT4,		0	}	// "---"
//@};
//インフォメーション・モデル伝送アドレス
#define		SET_MODEL_ADDRESS_NUM		(1)
static const NUM_DSP_TBL	model_address_tbl[SET_MODEL_ADDRESS_NUM] = {
	//	座標(縦),				座標(横),				小数点位置,	表示桁数,	文字種別,	ゼロサプレス
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{2,		14},		{6,			13}},		0,			3,			HANC,		YES		}	// 数値縦(アドレス値(下位8ビット))
};
//インフォメーション・モデル伝送アドレス範囲外
#define		SET_MODEL_ADDRESS_NO_NUM	(1)
static const STR_DSP_TBL	model_address_no_tbl[SET_MODEL_ADDRESS_NO_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{2,		14},		{6,			13}},		SET_R_C_NO_ADD,		HANC,		0	}	// "---"
};
//@ [D032] 2016-07-19 変更(香川) end
//@ [D032] 2016-07-19 追加(香川) start
//インフォメーション・保護特性LTD
#define		SET_PROTECT_LTD_NUM		(12)
#define		SET_PROTECT_LTD_INIR	(2)
#define		SET_PROTECT_LTD_ONOFF	(11)
static const STR_DSP_TBL	protect_ltd_tbl[SET_PROTECT_LTD_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{7,		 3},		{2,			 0}},		SET_I_C_ARROW_UP,	HANC,		0	},	// "↑" // 縦方向時は"←"
	{	{{7,		 4},		{2,			 1}},		SET_I_PRT_C_LTD,	HANC,		0	},	// "LTD    /"
	{	{{7,		 5},		{3,			 2}},		SET_I_PRT_C_LTD_IN,	HANC,		0	},	// "In  :"
	{	{{2,		 6},		{3,			13}},		SET_I_C_UNIT_A,		HANC,		0	},	// "[A]"
	{	{{7,		 7},		{4,			 2}},		SET_I_PRT_C_LTD_TL,	HANC,		0	},	// "TL  :"
	{	{{2,		 8},		{4,			13}},		SET_I_C_UNIT_S,		HANC,		0	},	// "[s]"
	{	{{7,		 9},		{5,			 2}},		SET_I_PRT_C_LTD_at,	HANC,		0	},	// "at  :"
	{	{{2,		10},		{5,			13}},		SET_I_C_UNIT_PER,	HANC,		0	},	// "[%]"
	{	{{0,		 3},		{6,			 0}},		SET_I_C_ARROW_DOWN,	HANC,		0	},	// "↓" // 縦方向時は"→"
	{	{{7,		11},		{6,			 2}},		SET_I_PRT_C_LTD_I6T,SYMBOL,		0	},	// "I6t"
	{	{{3,		11},		{6,			 6}},		SET_I_C_COLON,		HANC,		0	},	// ":"
	{	{{2,		12},		{6,			13}},		SET_C_OFF,			HANC,		0	}	// "OFF"
};

#define		SET_NUM_PROTECT_LTD_NUM	(3)
#define		SET_NUM_PROTECT_LTD_IR	(0)
static const NUM_DSP_TBL	protect_ltd_num_tbl[SET_NUM_PROTECT_LTD_NUM] = {
	//	座標(縦),				座標(横),				小数点位置,	表示桁数,	文字種別,	ゼロサプレス
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{6,		 6},		{3,			 9}},		0,			4,			HANC,		YES		},	// 数値(IR数値)
	{	{{5,		 8},		{4,			10}},		0,			3,			HANC,		YES		},	// 数値(LTD動作時間設定値)
	{	{{5,		10},		{5,			10}},		0,			3,			HANC,		YES		}	// 数値(LTD設定電流値)
};

//インフォメーション・保護特性STD
#define		SET_PROTECT_STD_NUM		(10)
#define		SET_PROTECT_STD_XINXIR	(3)
#define		SET_PROTECT_STD_ONOFF	(8)
static const STR_DSP_TBL	protect_std_tbl[SET_PROTECT_STD_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{7,		 3},		{2,			 0}},		SET_I_C_ARROW_UP,	HANC,		0	},	// "↑" // 縦方向時は"←"
	{	{{7,		 4},		{2,			 1}},		SET_I_PRT_C_STD,	HANC,		0	},	// "STD    /"
	{	{{7,		 5},		{3,			 2}},		SET_I_PRT_C_STD_IS,	HANC,		0	},	// "Is  :"
	{	{{4,		 7},		{3,			11}},		SET_I_C_UNIT_XIN,	HANC,		0	},	// "[xIn]"
	{	{{7,		 8},		{4,			 2}},		SET_I_PRT_C_STD_TS,	HANC,		0	},	// "Ts  :"
	{	{{2,		 9},		{4,			13}},		SET_I_C_UNIT_S,		HANC,		0	},	// "[s]"
	{	{{7,		10},		{5,			 2}},		SET_I_PRT_C_STD_I2T,SYMBOL,		0	},	// "I2t"
	{	{{3,		10},		{5,			 6}},		SET_I_C_COLON,		HANC,		0	},	// ":"
	{	{{2,		11},		{5,			13}},		SET_C_OFF,			HANC,		0	},	// "OFF"
	{	{{0,		 3},		{6,			 0}},		SET_I_C_ARROW_DOWN,	HANC,		0	}	// "↓" // 縦方向時は"→"
};

#define		SET_NUM_PROTECT_STD_NUM		(2)
#define		SET_NUM_PROTECT_STD_TS		(1)
static const NUM_DSP_TBL	protect_std_num_tbl[SET_NUM_PROTECT_STD_NUM] = {
	//	座標(縦),				座標(横),				小数点位置,	表示桁数,	文字種別,	ゼロサプレス
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{3,		6},			{3,			7}},		1,			3,			HANC,		YES		},	// 数値(Is数値)
	{	{{5,		9},			{4,			10}},		1,			2,			HANC,		YES		}	// 数値(Ts数値)
};

//インフォメーション・保護特性INST/ER
#define		SET_PROTECT_OTHER_NUM		(10)
#define		SET_PROTECT_INST_NUM		(4)
#define		SET_PROTECT_INST_IDN		(5)
#define		SET_PROTECT_INST_MA			(6)
#define		SET_PROTECT_INST_TE			(7)
#define		SET_PROTECT_INST_S			(8)
static const STR_DSP_TBL	protect_other_tbl[SET_PROTECT_OTHER_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{7,		 3},		{2,			 0}},		SET_I_C_ARROW_UP,	HANC,		0	},	// "↑" // 縦方向時は"←"
	{	{{7,		 4},		{2,			 1}},		SET_I_PRT_C_INST,	HANC,		0	},	// "INST   /"
	{	{{7,		 5},		{3,			 2}},		SET_I_PRT_C_INST_II,HANC,		0	},	// "Ii  :"
	{	{{2,		 6},		{3,			13}},		SET_I_C_UNIT_A,		HANC,		0	},	// "[A]"
	{	{{7,		 8},		{4,			 1}},		SET_I_PRT_C_ER,		HANC,		0	},	// "ER     /"
	{	{{7,		 9},		{5,			 2}},		SET_I_PRT_C_ER_IDN,	HANC,		0	},	// "I⊿n :"
	{	{{3,		10},		{5,			12}},		SET_I_C_UNIT_MA,	HANC,		0	},	// "[mA]"
	{	{{7,		11},		{6,			 2}},		SET_I_PRT_C_ER_TE,	HANC,		0	},	// "Te  :"
	{	{{2,		12},		{6,			13}},		SET_I_C_UNIT_S,		HANC,		0	},	// "[s]"
	{	{{0,		 3},		{6,			 0}},		SET_I_C_ARROW_DOWN,	HANC,		0	}	// "↓" // 縦方向時は"→"
};

#define		SET_NUM_PROTECT_OTHER_NUM		(3)
#define		SET_NUM_PROTECT_II_NUM			(1)
static const NUM_DSP_TBL	protect_other_num_tbl[SET_NUM_PROTECT_OTHER_NUM] = {
	//	座標(縦),				座標(横),				小数点位置,	表示桁数,	文字種別,	ゼロサプレス
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{7,		 6},		{3,			 8}},		0,			5,			HANC,		YES		},	// 数値(Ii数値)
	{	{{7,		10},		{5,			 8}},		0,			4,			HANC,		YES		},	// 数値(I⊿n数値)
	{	{{6,		12},		{6,			 9}},		2,			3,			HANC,		YES		}	// 数値(漏電動作時間設定値)
};

//インフォメーション・警報PAL
#define		SET_ALARM_PAL_OFF_NUM	(10)
#define		SET_ALARM_PAL_ON_NUM	(8)
#define		SET_ALARM_PAL_ONOFF		(2)
static const STR_DSP_TBL	alarm_pal_tbl[SET_ALARM_PAL_OFF_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{7,		 3},		{2,			 0}},		SET_I_C_ARROW_UP,	HANC,		0	},	// "↑" // 縦方向時は"←"
	{	{{7,		 4},		{2,			 1}},		SET_I_AL_C_PAL,		HANC,		0	},	// "PAL    /"
	{	{{2,		 5},		{3,			13}},		SET_C_OFF,			HANC,		0	},	// "OFF"
	{	{{7,		 6},		{4,			 2}},		SET_I_AL_C_PU,		HANC,		0	},	// "PU  :"
	{	{{2,		 7},		{4,			13}},		SET_I_C_UNIT_PER,	HANC,		0	},	// "[%]"
	{	{{7,		 8},		{5,			 2}},		SET_I_AL_C_TIME,	HANC,		0	},	// "TIME:"
	{	{{2,		 9},		{5,			13}},		SET_I_C_UNIT_S,		HANC,		0	},	// "[s]"
	{	{{0,		 3},		{6,			 0}},		SET_I_C_ARROW_DOWN,	HANC,		0	},	// "↓" // 縦方向時は"→"
	{	{{5,		 7},		{4,			10}},		SET_R_C_NO_ADD,		HANC,		0	},	// "---"
	{	{{5,		 9},		{5,			10}},		SET_R_C_NO_ADD,		HANC,		0	}	// "---"
};

#define		SET_NUM_ALARM_PAL_NUM	(2)
#define		SET_NUM_ALARM_TIME		(1)
static const NUM_DSP_TBL	alarm_pal_num_tbl[SET_NUM_ALARM_PAL_NUM] = {
	//	座標(縦),				座標(横),				小数点位置,	表示桁数,	文字種別,	ゼロサプレス
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{5,		 7},		{4,			10}},		0,			3,			HANC,		YES		},	// 数値(ピックアップ電流,電流デマンド)
	{	{{5,		 9},		{5,			10}},		1,			2,			HANC,		YES		}	// 数値(動作時間,電流デマンド時限 5ms～99ms)
};

//インフォメーション・警報EPAL
#define		SET_ALARM_EPAL_OFF_NUM	(10)
#define		SET_ALARM_EPAL_ON_NUM	(8)
#define		SET_ALARM_EPAL_ONOFF	(2)
static const STR_DSP_TBL	alarm_epal_tbl[SET_ALARM_EPAL_OFF_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{7,		 3},		{2,			 0}},		SET_I_C_ARROW_UP,	HANC,		0	},	// "↑" // 縦方向時は"←"
	{	{{7,		 4},		{2,			 1}},		SET_I_AL_C_EPAL,	HANC,		0	},	// "EPAL   /"
	{	{{2,		 5},		{3,			13}},		SET_C_OFF,			HANC,		0	},	// "OFF"
	{	{{7,		 6},		{4,			 2}},		SET_I_AL_C_PU,		HANC,		0	},	// "PU  :"
	{	{{3,		 7},		{4,			12}},		SET_I_C_UNIT_MA,	HANC,		0	},	// "[mA]"
	{	{{7,		 8},		{5,			 2}},		SET_I_AL_C_TIME,	HANC,		0	},	// "TIME:"
	{	{{2,		 9},		{5,			13}},		SET_I_C_UNIT_S,		HANC,		0	},	// "[s]"
	{	{{0,		 3},		{6,			 0}},		SET_I_C_ARROW_DOWN,	HANC,		0	},	// "↓" // 縦方向時は"→"
	{	{{6,		 7},		{4,			 9}},		SET_R_C_NO_ADD,		HANC,		0	},	// "---"
	{	{{5,		 9},		{5,			10}},		SET_R_C_NO_ADD,		HANC,		0	}	// "---"
};

#define		SET_NUM_ALARM_EPAL_NUM		(2)
static const NUM_DSP_TBL	alarm_epal_num_tbl[SET_NUM_ALARM_EPAL_NUM] = {
	//	座標(縦),				座標(横),				小数点位置,	表示桁数,	文字種別,	ゼロサプレス
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{7,		7},			{4,			8}},		0,			4,			HANC,		YES		},	// 数値(EPAL感度電流)
	{	{{6,		9},			{5,			9}},		1,			3,			HANC,		YES		}	// 数値(EPAL動作時間)
};

//インフォメーション・警報IDM_AL
#define		SET_ALARM_IDMAL_OFF_NUM	(10)
#define		SET_ALARM_IDMAL_ON_NUM	(8)
#define		SET_ALARM_IDMAL_ONOFF	(2)
static const STR_DSP_TBL	alarm_idmal_tbl[SET_ALARM_IDMAL_OFF_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{7,		 3},		{2,			 0}},		SET_I_C_ARROW_UP,	HANC,		0	},	// "↑" // 縦方向時は"←"
	{	{{7,		 4},		{2,			 1}},		SET_I_AL_C_IDMAL,	HANC,		0	},	// "IDM_AL /"
	{	{{2,		 5},		{3,			13}},		SET_C_OFF,			HANC,		0	},	// "OFF"
	{	{{7,		 6},		{4,			 2}},		SET_I_AL_C_PU,		HANC,		0	},	// "PU  :"
	{	{{2,		 7},		{4,			13}},		SET_I_C_UNIT_PER,	HANC,		0	},	// "[%]"
	{	{{7,		 8},		{5,			 2}},		SET_I_AL_C_TIME,	HANC,		0	},	// "TIME:"
	{	{{4,		 9},		{5,			11}},		SET_I_C_UNIT_MIN,	HANC,		0	},	// "[min]"
	{	{{0,		 3},		{6,			 0}},		SET_I_C_ARROW_DOWN,	HANC,		0	},	// "↓" // 縦方向時は"→"
	{	{{5,		 7},		{4,			10}},		SET_R_C_NO_ADD,		HANC,		0	},	// "---"
	{	{{7,		 9},		{5,			 8}},		SET_R_C_NO_ADD,		HANC,		0	}	// "---"
};

#define		SET_NUM_ALARM_IDMAL_NUM	(2)
static const NUM_DSP_TBL	alarm_idmal_num_tbl[SET_NUM_ALARM_IDMAL_NUM] = {
	//	座標(縦),				座標(横),				小数点位置,	表示桁数,	文字種別,	ゼロサプレス
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{5,		 7},		{4,			10}},		0,			3,			HANC,		YES		},	// 数値(ピックアップ電流,電流デマンド)
	{	{{7,		 9},		{5,			 8}},		0,			3,			HANC,		YES		}	// 数値(動作時間,電流デマンド時限)
};

//インフォメーション・警報ECA/NLA/ILA_AL/IUB_AL/AL_HOLD
#define		SET_ALARM_OTHER_NUM		(12)
#define		SET_ALARM_ECA_ONOFF		(2)
#define		SET_ALARM_NLA_ONOFF		(4)
#define		SET_ALARM_ILAAL_ONOFF	(6)
#define		SET_ALARM_IUBAL_ONOFF	(8)
#define		SET_ALARM_AUTOOFF_ONOFF	(10)
static const STR_DSP_TBL	alarm_other_tbl[SET_ALARM_OTHER_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{7,		 3},		{2,			 0}},		SET_I_C_ARROW_UP,	HANC,		0	},	// "↑" // 縦方向時は"←"
	{	{{7,		 4},		{2,			 1}},		SET_I_AL_C_ECA,		HANC,		0	},	// "ECA    /"
	{	{{2,		 5},		{2,			13}},		SET_C_OFF,			HANC,		0	},	// "OFF"
	{	{{7,		 6},		{3,			 1}},		SET_I_AL_C_NLA,		HANC,		0	},	// "NLA    /"
	{	{{2,		 7},		{3,			13}},		SET_C_OFF,			HANC,		0	},	// "OFF"
	{	{{7,		 8},		{4,			 1}},		SET_I_AL_C_ILAAL,	HANC,		0	},	// "ILA_AL /"
	{	{{2,		 9},		{4,			13}},		SET_C_OFF,			HANC,		0	},	// "OFF"
	{	{{7,		10},		{5,			 1}},		SET_I_AL_C_IUBAL,	HANC,		0	},	// "IUB_AL /"
	{	{{2,		11},		{5,			13}},		SET_C_OFF,			HANC,		0	},	// "OFF"
	{	{{7,		12},		{6,			 1}},		SET_I_AL_C_ALHOLD,	HANC,		0	},	// "AL_HOLD/"
	{	{{3,		13},		{6,			12}},		SET_S_C_AUTOOFF,	HANC,		0	},	// "AUTO"
	{	{{0,		 3},		{6,			 0}},		SET_I_C_ARROW_DOWN,	HANC,		0	}	// "↓" // 縦方向時は"→"
};

//インフォメーション・計測PHASE/LINE_S/DEMAND
#define		SET_MEASURE_1_NUM			(8)
#define		SET_MEASURE_INVERS			(1)
#define		SET_MEASURE_PHASE			(2)
#define		SET_MEASURE_LINES			(3)
static const STR_DSP_TBL	measure_1_tbl[SET_MEASURE_1_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{7,		 4},		{2,			 1}},		SET_I_MEA_C_PHASE,	HANC,		0	},	// "PHASE  /"
	{	{{5,		 5},		{2,			10}},		SET_S_C_INVERSE,	HANC,		0	},	// "INVERS"
	{	{{7,		 6},		{3,			 1}},		SET_I_MEA_C_LINES,	HANC,		0	},	// "LINE_S /"
	{	{{3,		 7},		{3,			12}},		SET_S_C_3P4W,		HANC,		0	},	// "3P4W"
	{	{{7,		 8},		{4,			 1}},		SET_I_MEA_C_DEMAND,	HANC,		0	},	// "DEMAND /"
	{	{{4,		 9},		{4,			11}},		SET_I_C_UNIT_MIN,	HANC,		0	},	// "[min]"
	{	{{7,		 3},		{2,			 0}},		SET_I_C_ARROW_UP,	HANC,		0	},	// "↑" // 縦方向時は"←"
	{	{{0,		 3},		{6,			 0}},		SET_I_C_ARROW_DOWN,	HANC,		0	}	// "↓" // 縦方向時は"→"
};

#define		SET_MEASURE_DEMAND_NUM		(21)
static const ulong	measure_demand_tbl[SET_MEASURE_DEMAND_NUM] = {
	0,
	SET_DM_OUT_RANGE,
	SET_DM_OUT_RANGE,
	SET_DM_OUT_RANGE,
	SET_DM_OUT_RANGE,
	SET_DM_OUT_RANGE,
	1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15
};

#define		SET_NUM_MEASURE_DEMAND_NUM	(1)
static const NUM_DSP_TBL	measure_demand_num_tbl[SET_NUM_MEASURE_DEMAND_NUM] = {
	//	座標(縦),				座標(横),				小数点位置,	表示桁数,	文字種別,	ゼロサプレス
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{6,		9},			{4,			 9}},		0,			2,			HANC	,	YES		}	// 数値(デマンド時限)
};

//インフォメーション・計測DATE/PULSE
#define		SET_MEASURE_2_NUM			(6)
#define		SET_MEASURE_PULSE			(4)
static const STR_DSP_TBL	measure_2_tbl[SET_MEASURE_2_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{7,		 3},		{2,			 0}},		SET_I_C_ARROW_UP,	HANC,		0	},	// "↑" // 縦方向時は"←"
	{	{{0,		 3},		{6,			 0}},		SET_I_C_ARROW_DOWN,	HANC,		0	},	// "↓" // 縦方向時は"→"
	{	{{7,		 4},		{2,			 1}},		SET_I_MEA_C_DATE,	HANC,		0	},	// "DATE   /"
	{	{{7,		 7},		{4,			 1}},		SET_I_MEA_C_PULSE,	HANC,		0	},	// "PULSE  /"
	{	{{4,		 8},		{5,			 6}},		SET_S_C_10000,		HANC,		0	},	// "10000"
	{	{{4,		 9},		{5,			11}},		SET_I_C_UNIT_KWH,	HANC,		0	}	// "[kWh]"
};

#define		SET_MEASURE_DATE_NUM		(2)
static const DATE_DSP_TBL	measure_date_tbl[SET_MEASURE_DATE_NUM] = {
	//	座標(縦),				座標(横),				文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{7,		 5},		{3,			 2}},		HANC,		0	},	// 年月日
	{	{{4,		 6},		{3,			11}},		HANC,		0	}	// 時刻
};
//@ [D032] 2016-07-19 追加(香川) end
//@ [D032-1] 2016-07-19 追加(香川)start
//インフォメーション・F/Wバージョン
#define		SET_FWVERSION_NUM		(3)
static const STR_DSP_TBL	model_fwversion_tbl[SET_FWVERSION_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{7,		 0},		{0,			 0}},		SET_I_C_V,			ZENC,		0	},	// "Ｖ"
	{	{{5,		 1},		{1,			 2}},		SET_I_C_ERSION,		HANC,		0	},	// "ERSION"
	{	{{7,		 3},		{3,			 7}},		(uchar*)FWVerTbl,	FONT6,		0	}	// 表示器のF/Wバージョン
};
//@ [D032-1] 2016-07-19 追加(香川) end

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: インフォメーション表示									
  ﾓｼﾞｭｰﾙ番号	: 1.1.2.4													
  機能 			: インフォメーションの表示および設定を行う。				
  呼出し		: void set_info_dsp(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_info_dsp(void)
{
	/// 【計測値表示以外[1]が0(非表示)の場合】
	if (OFF == dispsts.lcdset[SET_DSP_LEVEL1])
	{
		//// インフォメーションメニュー表示(1.1.2.4.1)を実行する
		set_info_menu_dsp();
	}
	///【その他】
	else
	{
		////【計測値表示以外[0階層]チェック】
		switch(dispsts.lcdset[SET_DSP_LEVEL0])
		{
			//// MODEL
			case (uchar)SET_MENU_MODEL:
				///// MODEL表示(1.1.2.3.2)を実行する
				set_info_model_dsp();
				break;
//@ [D032] 2016-07-19 変更(香川) start
//@			///// ADDRESS
//@			case (uchar)SET_MENU_ADDRESS:
//@				////// ADRESS表示(1.1.2.4.3)を実行する
//@				set_info_address_dsp();
//@				break;
			///// PROTECT
			case (uchar)SET_MENU_PROTECT:
				////// PROTECT表示(1.1.2.4.3)を実行する
				set_info_protect_dsp();
				break;
			case (uchar)SET_MENU_ALARM:
				////// ALARM表示(1.1.2.4.4)を実行する
				set_info_alarm_dsp();
				break;
			case (uchar)SET_MENU_MEASURE:
				////// MEASURE表示(1.1.2.4.5)を実行する
				set_info_measure_dsp();
				break;
//@ [D032] 2016-07-19 変更(香川) end
			/////その他
			default :
				////// 未処理
				break;
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: インフォメーションメニュー表示							
  ﾓｼﾞｭｰﾙ番号	: 1.1.2.4.1													
  機能 			: インフォメーションメニューの表示を行う。					
  呼出し		: void set_info_menu_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_info_menu_dsp(void)
{
	/// 【非表示の場合】
	if (SET_MENU_NOTHING == dispsts.lcdset[SET_DSP_LEVEL0])
	{
		////関数を終了する
		////return
		return;
	}
	
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x01,SET_C_INFO,NULL,NULL);

	///【表示方向が横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
		lcd_disp_pdmenu( 0, 5, &menu10_tbl[0], SET_MENU10_NUM, dispsts.lcdset[SET_DSP_LEVEL0]-1, NULL, lcd_set.lcd1.directin, 0);
	}
	///【その他】
	else
	{
		////メニュー表示(プルダウン)(LIB.LCD.1)を実行する
		lcd_disp_pdmenu( 6, 2, &menu10_tbl[0], SET_MENU10_NUM, dispsts.lcdset[SET_DSP_LEVEL0]-1, NULL, lcd_set.lcd1.directin, 0);
	}

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();
	
	/// キー操作(メニュー)(A.7)を実行する
	set_key_menu(&dispsts.lcdset[SET_DSP_LEVEL0],
				 &dispsts.lcdset[SET_DSP_LEVEL1],
//@[B021] 2015-02-19 壬生(変更) start
//@				 SET_MENU_MODEL, SET_MENU_ADDRESS, SET_MENU_MODEL, SET_MENU_ADDRESS);
//@ [D032] 2016-07-19 変更(香川) start
//@				 SET_MENU_MODEL, SET_MENU_ADDRESS, SET_MENU_ADDRESS, SET_MENU_MODEL);
				 SET_MENU_MODEL, SET_MENU_MEASURE, SET_MENU_MEASURE, SET_MENU_MODEL);
//@ [D032] 2016-07-19 変更(香川) end
//@[B021] 2015-02-19 壬生(変更) end
//@ [D032] 2016-08-01 変更(香川) start
	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// Enter
		case (ushort)SW_ENTER:
			///// 子画面表示(1頁目)
			dispsts.lcdset[SET_DSP_LEVEL2] = SET_INFO_PAGE1;
			break;
		//// その他
		default:
			///// 処理無し
			break;
	}
//@ [D032] 2016-08-01 変更(香川) end
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: モデル情報表示											
  ﾓｼﾞｭｰﾙ番号	: 1.1.2.4.2													
  機能 			: 機種、AF、最大漏電、局数、伝送種別、伝送アドレスの		
  				  表示を行う。												
  呼出し		: void set_info_model_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_info_model_dsp(void)
{
	const STR_DSP_TBL*	pM_StrTbl;		///ローカルデータ： モデルラベルテーブルポインタ
	const STR_DSP_TBL*	pM_InfoTbl;		///ローカルデータ： モデル情報テーブルポインタ
	int					cnt;			///ローカルデータ： ループカウンタ
	int					pos;			///ローカルデータ： ポジション(0:縦 1:横)
	uchar				work;			///ローカルデータ： モデル情報
//@ [D032] 2016-07-19 追加(香川)start
	uchar				addressflg;		///ローカルデータ： 伝送アドレス表示有無
	uchar				address;		///ローカルデータ： 伝送アドレス(B/NETorCC-Link)
//@ [D032] 2016-07-19 追加(香川)end
	
//@ [D032] 2016-07-19 追加(香川)start
	/// 【F/Wバージョン表示の場合】
	if (dispsts.lcdset[SET_DSP_LEVEL2] == SET_INFO_PAGE2)
	{
		//// F/Wバージョン表示(1.1.2.4.6)を実行する
		set_info_fwversion_dsp();
		//// return
		return;
	}
//@ [D032] 2016-07-19 追加(香川)end
	
	///ポジションを横にセット
	pos = ON;
	///モデルラベルテーブルにラベル単位テーブルを格納
	pM_StrTbl	= model_tbl;
	
	///【表示方向が横以外】
	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
	{
		//// 縦表示
		pos = OFF;
	}
	
	///設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x03,SET_C_INFO,SET_R_C_MODEL,NULL);
	
	/// Loop 1 start
	for(cnt = 0; cnt < SET_MODEL_NUM; ++cnt)
	{
		////文字列セット(Z.100)を実行する
		str_set(pM_StrTbl[cnt].crdnt[pos].page, pM_StrTbl[cnt].crdnt[pos].colblk,
				pM_StrTbl[cnt].str, pM_StrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
	}
	/// Loop 1 end
	
	/// モデル情報に機種情報を格納
	work = d_set_mon.etr.etr1.btype;
	/// モデル情報テーブル に 機種情報テーブルを格納
//@ [K031] 2018-06-26 変更(三並)start
//@	pM_InfoTbl	= model_type_tbl;
	/// トヨタ対応品の場合メーカー判別コードに応じて記号を付与する。
	/// 【メーカー判別コードがトヨタ対応品かつB/NET伝送品の場合】
	if ((d_meter.mdu.etr_imax == MKCODE_TOYOTA) && (sysinf.com_type == SYS_BNET))
	{
		//// モデル情報テーブル に 機種情報テーブル(トヨタ対応品)を格納
		pM_InfoTbl	= model_type_tbl_to;
	}
	else
	{
		//// モデル情報テーブル に 機種情報テーブル(標準品)を格納
		pM_InfoTbl	= model_type_tbl;
	}
//@ [K031] 2018-06-26 変更(三並)end
	/// 【モデル情報が範囲内】
	if(work < SET_MENU_TMAX)
	{
		////文字列セット(Z.100)を実行する
		str_set(pM_InfoTbl[work].crdnt[pos].page, 
				pM_InfoTbl[work].crdnt[pos].colblk,
				pM_InfoTbl[work].str, 
				pM_InfoTbl[work].chrtype, 
				(uchar)lcd_set.lcd1.directin, 
				DIS_NORMAL);
	}
	///【その他】
	else
	{
		////文字列セット(Z.100)を実行する
		str_set(pM_InfoTbl[0].crdnt[pos].page, 
				pM_InfoTbl[0].crdnt[pos].colblk,
				pM_InfoTbl[0].str, 
				pM_InfoTbl[0].chrtype, 
				(uchar)lcd_set.lcd1.directin, 
				DIS_NORMAL);
	}
	
	/// モデル情報にAF情報を格納
	work = d_set_mon.etr.etr1.iaf;
	/// 下位4bitをマスク抽出
	work &= 0x0F;
//@ [J41] 2018-04-16 追加(三並) start
	///【アンペアフレームが250Aより小さい場合】
	if (work < CT_RATIO_250A)
	{
		//// アンペアフレームを250Aに設定する。
		work = CT_RATIO_250A;
	}
//@ [J41] 2018-04-16 追加(三並) end
	/// モデル情報テーブル に AF情報テーブルを格納
	pM_InfoTbl	= model_af_tbl;
	///【モデル情報が範囲外】
	if(work < SET_MENU_AFMAX)
	{
		////文字列セット(Z.100)を実行する
		str_set(pM_InfoTbl[work].crdnt[pos].page, 
				pM_InfoTbl[work].crdnt[pos].colblk,
				pM_InfoTbl[work].str, 
				pM_InfoTbl[work].chrtype, 
				(uchar)lcd_set.lcd1.directin, 
				DIS_NORMAL);
	}
	
	/// モデル情報に漏電特性情報を格納
	work = d_set_mon.etr.etr1.emax_rat;
	/// モデル情報テーブル に 漏電情報テーブルを格納
	pM_InfoTbl	= model_io_tbl;
//@[B028] 2015-02-19 変更(三並) start
//@	/// 【モデル情報が範囲外】
//@	if(work < SET_MENU_IOMAX)
	/// 【遮断器種別がNF】
	if(d_set_mon.etr.etr1.btype == NF)
	{
		//@ NF時のI0rは「---」表示に変更
		////文字列セット(Z.100)を実行する
		str_set(pM_InfoTbl[SET_MENU_IOMAX].crdnt[pos].page, 
				pM_InfoTbl[SET_MENU_IOMAX].crdnt[pos].colblk,
				pM_InfoTbl[SET_MENU_IOMAX].str, 
				pM_InfoTbl[SET_MENU_IOMAX].chrtype, 
				(uchar)lcd_set.lcd1.directin, 
				DIS_NORMAL);
	}
	/// 【モデル情報が範囲外】
	else if(work < SET_MENU_IOMAX)
//@[B028] 2015-02-19 変更(三並) end
	{
		////文字列セット(Z.100)を実行する
		str_set(pM_InfoTbl[work].crdnt[pos].page, 
				pM_InfoTbl[work].crdnt[pos].colblk,
				pM_InfoTbl[work].str, 
				pM_InfoTbl[work].chrtype, 
				(uchar)lcd_set.lcd1.directin, 
				DIS_NORMAL);
	}
	///【その他】
	else
	{
		////文字列セット(Z.100)を実行する
		str_set(pM_InfoTbl[0].crdnt[pos].page, 
				pM_InfoTbl[0].crdnt[pos].colblk,
				pM_InfoTbl[0].str, 
				pM_InfoTbl[0].chrtype, 
				(uchar)lcd_set.lcd1.directin, 
				DIS_NORMAL);
	}

	/// モデル情報に極数情報を格納
	work = d_set_mon.etr.etr1.pole;
	/// モデル情報テーブル に 極数情報テーブルを格納
	pM_InfoTbl	= model_pole_tbl;
	/// 【モデル情報が範囲外】
	if(work < SET_MENU_PMAX)
	{
		////文字列セット(Z.100)を実行する
		str_set(pM_InfoTbl[work].crdnt[pos].page, 
				pM_InfoTbl[work].crdnt[pos].colblk,
				pM_InfoTbl[work].str, 
				pM_InfoTbl[work].chrtype, 
				(uchar)lcd_set.lcd1.directin, 
				DIS_NORMAL);
	}
	///【その他】
	else
	{
		////文字列セット(Z.100)を実行する
		str_set(pM_InfoTbl[0].crdnt[pos].page, 
				pM_InfoTbl[0].crdnt[pos].colblk,
				pM_InfoTbl[0].str, 
				pM_InfoTbl[0].chrtype, 
				(uchar)lcd_set.lcd1.directin, 
				DIS_NORMAL);
	}

//@ [D032] 2016-07-19 追加(香川)start
	/// 伝送種別判定
	switch(sysinf.com_type)
	{
		////【B/NET】
		case SYS_BNET:		
			addressflg = get_bnet_address(&address);			/////	B/NETアドレス取得 ※戻りがOFF時は「---」表示
			work = SET_MENU_BNET;								/////	伝送種別をB/NETに設定する
			break;
		////【CC-Link】
		case SYS_CCLINK:	
			addressflg = get_cclink_address(&address);			/////	CC-Linkアドレス取得 ※戻りがOFF時は「---」表示
			work = SET_MENU_CCLINK;								/////	伝送種別をCC-Linkに設定する
			break;
//@ [K024] 2018-04-23 追加 (吉川）start
		////【Modbus】
		case SYS_MODBUS:
			addressflg = get_modbus_address(&address);			/////	Modbusアドレス取得 ※戻りがOFF時は「---」表示
			work = SET_MENU_MODBUS;								/////	伝送種別をModbusに設定する
			break;
//@ [K024] 2018-04-23 追加 (吉川）end
		////【電力量パルス出力】
		case SYS_WHPLS:	
			address = 0;										///// 伝送アドレス 0
			addressflg = OFF;									///// 伝送アドレス表示無し
			work = SET_MENU_WHPLS;								/////	伝送種別を電力量パルス出力に設定する
			break;
		////【伝送なし】
		case SYS_NON:
//@ [K024] 2018-04-23 削除 (吉川）start
//@		////【Modbus】
//@		case SYS_MODBUS:
//@ [K024] 2018-04-23 削除 (吉川）end
		////【その他】
		default:
			address = 0;			///// 伝送アドレス 0
			addressflg = OFF;		///// 伝送アドレス表示無し
			work = 0;				///// 伝送種別を伝送無し
			break;
	}
	/// モデル情報テーブル に 伝送穫別テーブルを格納
	pM_InfoTbl	= model_com_tbl;

	/// 文字列セット(Z.100)を実行する
	str_set(pM_InfoTbl[work].crdnt[pos].page, 
			pM_InfoTbl[work].crdnt[pos].colblk,
			pM_InfoTbl[work].str, 
			pM_InfoTbl[work].chrtype, 
			(uchar)lcd_set.lcd1.directin, 
			DIS_NORMAL);

	/// モデル情報テーブル に 伝送アドレス範囲外テーブルを格納
	pM_InfoTbl	= model_address_no_tbl;
	/// 【伝送アドレス表示無しの場合】
	if (addressflg == OFF)
	{
		////文字列セット(Z.100)を実行する
		str_set(pM_InfoTbl[0].crdnt[pos].page, 
				pM_InfoTbl[0].crdnt[pos].colblk,
				pM_InfoTbl[0].str, 
				pM_InfoTbl[0].chrtype, 
				(uchar)lcd_set.lcd1.directin, 
				DIS_NORMAL);
	}
	/// 【伝送アドレス表示有りの場合】
	else
	{
		//// 表示数値セット()を実行する。
		set_val(model_address_tbl, 0, pos, (long)address, DIS_NORMAL);
	}
//@ [D032] 2016-07-19 追加(香川)end
	
	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

//@ [D032] 2016-07-19 追加(香川)start
	/// 【Enterスイッチを5秒長押しされた場合】
	if (LIB_chk_switch_push(SW_ENTER, 5) == SW_PUSH_LONG)	////// スイッチ押下チェック処理	<LIB.SW.4>
	{
		//// インフォーメーション画面(2頁目)
		dispsts.lcdset[SET_DSP_LEVEL2] = SET_INFO_PAGE2;
		//// return
		return;
	}
//@ [D032] 2016-07-19 追加(香川)end
	
	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// メニューボタン
		case (ushort)SW_MENU:	
		//// Enter
		case (ushort)SW_ENTER:
			///// 親画面を表示
			dispsts.lcdset[SET_DSP_LEVEL1] = OFF;
//@ [D032] 2016-08-01 追加(香川)start
			dispsts.lcdset[SET_DSP_LEVEL2] = OFF;
//@ [D032] 2016-08-01 追加(香川)end
			break;
		////その他
		default:
			///// 未処理
			break;
	}
}
//@ [D032] 2016-07-19 変更(香川)start
//@/****************************************************************************
//@  ﾓｼﾞｭｰﾙ名		: アドレス情報表示											
//@  ﾓｼﾞｭｰﾙ番号	: 1.1.2.4.3													
//@  機能 			: アドレス情報の表示を行う。								
//@  呼出し		: void set_info_address_dsp(void)							
//@  引数			: なし														
//@  戻り値		: なし														
//@  備考			: なし														
//@ ****************************************************************************/
//@void	set_info_address_dsp(void)
//@{
//@	const NUM_DSP_TBL*	pAdNumTbl;		///ローカルデータ： アドレス数値テーブルポインタ
//@	const STR_DSP_TBL*	pAdNoNumTbl;	///ローカルデータ： アドレスなしテーブルポインタ
//@	uchar				noWork[2];		///ローカルデータ： 数値表示用ワーク
//@	int					pos;			///ローカルデータ： ポジション(0:縦 1:横)	
//@	
//@	///アドレスなしテーブルに[---]テーブルを格納
//@	pAdNoNumTbl	= address_no_tbl;
//@	///アドレス数値テーブルにアドレステーブルを格納
//@	pAdNumTbl	= address_tbl;
//@	///ポジションを横にセット
//@	pos = ON;
//@	///【表示方向が横以外】
//@	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
//@	{
//@		//// 縦表示
//@		pos = OFF;
//@	}
//@	
//@	///設定メニュータイトル表示(LIB.LCD.4)を実行する
//@	lcd_disp_set_menu_title( 0x03,SET_C_INFO,SET_R_C_ADDRESS,NULL);
//@
//@//@[-11] 2014-11-14 削除(壬生) start
//@//@	/// アドレス情報の下位8bitをマスク抽出
//@//@	noWork[0]  = (uchar)(d_meter.mdu.ext.val.cominf & 0x00FF);
//@//@	/// アドレス情報の上位8bitをマスク抽出
//@//@	noWork[1]  = (uchar)((d_meter.mdu.ext.val.cominf & 0xFF00)  >> 8);
//@//@[-11] 2014-11-14 削除(壬生) end
//@
//@//@[-11] 2014-11-14 追加 (壬生) start
//@	///【内部通信が旧フォーマットの場合】
//@	if(check_master_format_pnl() == OFF)
//@	{
//@		//// [---]表示
//@		////文字列セット(Z.100)を実行する
//@		str_set(pAdNoNumTbl[pos].crdnt[pos].page, 
//@				pAdNoNumTbl[pos].crdnt[pos].colblk,
//@				pAdNoNumTbl[pos].str, 
//@				pAdNoNumTbl[pos].chrtype, 
//@				(uchar)lcd_set.lcd1.directin, 
//@				DIS_NORMAL);
//@	}
//@	else
//@	{
//@//@[-11] 2014-11-14 追加 (壬生) end
//@//@[A103] 2014-11-10 変更(荒木) start
//@//@	    /// アドレス情報の下位8bitをマスク抽出
//@//@		noWork[0]  = (uchar)(d_meter.mdu.ext.val.cominf & 0x00FF);
//@//@		/// アドレス情報の上位8bitをマスク抽出
//@//@		noWork[1]  = (uchar)((d_meter.mdu.ext.val.cominf & 0xFF00)  >> 8);
//@		//// アドレス情報の下位8bitをマスク抽出
//@		noWork[1]  = (uchar)(d_meter.mdu.ext.val.cominf & 0x00FF);
//@		//// アドレス情報の上位8bitをマスク抽出
//@		noWork[0]  = (uchar)((d_meter.mdu.ext.val.cominf & 0xFF00)  >> 8);
//@//@[A103] 2014-11-10 変更(荒木) end
//@		
//@		////【数値表示用ワーク[1]チェック】
//@		switch(noWork[1])
//@		{
//@			/////BNET
//@			case SYS_BNET:
//@			/////CC-Link
//@			case SYS_CCLINK:
//@				//////【内部通信が旧フォーマットの場合】
//@				if(check_master_format_pnl() == OFF)
//@				{
//@					/////// [---]表示
//@					///////文字列セット(Z.100)を実行する
//@					str_set(pAdNoNumTbl[pos].crdnt[pos].page, 
//@							pAdNoNumTbl[pos].crdnt[pos].colblk,
//@							pAdNoNumTbl[pos].str, 
//@							pAdNoNumTbl[pos].chrtype, 
//@							(uchar)lcd_set.lcd1.directin, 
//@							DIS_NORMAL);
//@				}
//@				//////【その他】
//@				else
//@				{
//@					///////表示数値セット()を実行する。
//@					set_val(pAdNumTbl,pos,pos,(long)noWork[0],DIS_NORMAL);
//@				}
//@				break;
//@			/////その他
//@			default:
//@				////// [---]表示
//@				//////文字列セット(Z.100)を実行する
//@				str_set(pAdNoNumTbl[pos].crdnt[pos].page, 
//@						pAdNoNumTbl[pos].crdnt[pos].colblk,
//@						pAdNoNumTbl[pos].str, 
//@						pAdNoNumTbl[pos].chrtype, 
//@						(uchar)lcd_set.lcd1.directin, 
//@						DIS_NORMAL);
//@				break;
//@		}
//@	}
//@	
//@	///リターン表示(LIB.LCD.6)を実行する
//@	lcd_disp_return();
//@	
//@	///【スイッチ押下チェック】
//@	switch(sw_data)
//@	{
//@		//// メニューボタン
//@		case (ushort)SW_MENU:	
//@		//// Enter
//@		case (ushort)SW_ENTER:
//@			///// 親画面を表示
//@			dispsts.lcdset[SET_DSP_LEVEL1] = OFF;
//@			break;
//@		////その他
//@		default:
//@			///// 未処理
//@			break;
//@	}
//@}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 保護特性設定情報表示										
  ﾓｼﾞｭｰﾙ番号	: 1.1.2.4.3													
  機能 			: LTD(In、TL、at、I6t)、STD(Is、Ts、I2t)、INST(Ii)、		
  				  ER(I⊿n、Te)の表示を行う。								
  呼出し		: void set_info_protect_dsp(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void set_info_protect_dsp(void)
{
	STR_DSP_TBL			Prt_StrTbl;		/// ローカルデータ： 保護特性ラベルテーブル
	NUM_DSP_TBL			Prt_NumTbl;		/// ローカルデータ： 保護特性数値テーブル
	long				noWork[3];		/// ローカルデータ： 数値表示用ワーク
	int					cnt;			/// ローカルデータ： ループカウンタ
	int					pos;			/// ローカルデータ： ポジション(0:縦 1:横)
	SET_USHORT_BIT 		trip_sel;		/// ローカルデータ： 過電流引きはずし設定情報
	uchar				decimal;		/// ローカルデータ： 小数点表示情報（OFF(0)：小数点なし／ON(1)：小数点あり）
	uchar				tblcnt = 0;		/// ローカルデータ： 表示数

	/// 初期化
	decimal = 0;

	/// ポジションを横にセット
	pos = ON;
	
	///【表示方向が横以外】
	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
	{
		//// 縦表示
		pos = OFF;
	}

	/// 設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x03,SET_C_INFO,SET_P_C_PROTECT,NULL);

	///【計測値表示以外[2階層]チェック】
	switch (dispsts.lcdset[SET_DSP_LEVEL2])
	{
		case SET_INFO_PAGE1:	//// １頁目(LTD)
			///// ラベル表示
			///// Loop 1 start
			for (cnt = 0; cnt < SET_PROTECT_LTD_NUM; cnt++)
			{
				////// 保護特性ラベルテーブルに格納
				memcpy(&Prt_StrTbl, &protect_ltd_tbl[cnt], sizeof(STR_DSP_TBL));

				////// 【"In  :"表示位置の場合】
				if (cnt == SET_PROTECT_LTD_INIR)
				{
					/////// 【"Ir"表示の場合】
					if (SET_LCD_IR_DSP == lcd_set.lcd2.InIr_chg)
					{
						//////// 表示"In  :"を"Ir  :"に変更
						Prt_StrTbl.str = SET_I_PRT_C_LTD_IR;
					}
				}
				////// 【"OFF"表示位置の場合】
				else if (cnt == SET_PROTECT_LTD_ONOFF)
				{
					trip_sel.data = d_set_mon.etr.etr4.trip_sel;	/////// 過電流引きはずし設定情報をそれぞれ取得
					/////// 【I6tがONの場合】
					if (ON == trip_sel.bit.b4)
					{
						//////// 表示"OFF"を" ON"に変更
						Prt_StrTbl.str = SET_I_C_ON;
					}
				}
				////// 【上記以外の場合】
				else
				{
					/////// 処理無し
				}
				////// 文字列セット(Z.100)を実行する
				str_set(Prt_StrTbl.crdnt[pos].page, Prt_StrTbl.crdnt[pos].colblk,
						Prt_StrTbl.str, Prt_StrTbl.chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
			}
			///// Loop 1 end

			///// 数値表示
			///// 数値表示ワーク[0]にIR数値取得
			noWork[0] = cal_ltd(&decimal);			///// LTD表示値計算(1.1.1.5.1)を実行する

			///// 数値表示ワーク[1]にTL数値取得
			noWork[1] = (long)(d_set_mon.etr.etr4.tl / 10);

			///// 数値表示ワーク[2]にat数値取得
			noWork[2] = (long)d_set_mon.etr.etr4.il;

			///// Loop 2 start
			for (cnt = 0; cnt < SET_NUM_PROTECT_LTD_NUM; cnt++)
			{
				////// 保護特性数値テーブルに格納
				memcpy(&Prt_NumTbl, &protect_ltd_num_tbl[cnt], sizeof(NUM_DSP_TBL));

				////// 【IR数値表示位置の場合】
				if (cnt == SET_NUM_PROTECT_LTD_IR)
				{
					///////【小数点情報があり】
					if (ON == decimal)
					{
						//////// 小数点位置を変更
						Prt_NumTbl.db = 1;
//@ [J40] 2018-04-16 追加(三並) start
//@						//////// 表示桁数を変更
//@						Prt_NumTbl.len = 3;
						///【CT定格電流が250Aの場合】
						if ((d_set_mon.etr.etr1.ict == CT_RATIO_NONE) || (d_set_mon.etr.etr1.ict == CT_RATIO_250A))
						{
							///////// 縦の表示位置を1ドット左にずらす。
							Prt_NumTbl.crdnt[0].page++;
							///////// 横の表示位置を1ドット左にずらす。
							Prt_NumTbl.crdnt[1].colblk--;
							///////// 表示桁数を変更
							Prt_NumTbl.len = 4;
						}
						else
						{
							///////// 表示桁数を変更
							Prt_NumTbl.len = 3;
						}
//@ [J40] 2018-04-16 追加(三並) end
					}
				}
				////// 表示数値セット()を実行する。
				set_val(&Prt_NumTbl, 0, pos, noWork[cnt], DIS_NORMAL);
			}
			///// Loop 2 end
			break;
		case SET_INFO_PAGE2:	//// ２頁目(STD)
			///// ラベル表示
			///// Loop 3 start
			for (cnt = 0; cnt < SET_PROTECT_STD_NUM; cnt++)
			{
				////// 保護特性ラベルテーブルに格納
				memcpy(&Prt_StrTbl, &protect_std_tbl[cnt], sizeof(STR_DSP_TBL));

				////// 【"[xIn]"表示位置の場合】
				if (cnt == SET_PROTECT_STD_XINXIR)
				{
					/////// 【"Ir"表示の場合】
					if (SET_LCD_IR_DSP == lcd_set.lcd2.InIr_chg)
					{
						//////// 表示"[xIn]"を"[xIr]"に変更
						Prt_StrTbl.str = SET_P_C_UNIT_XIR;
					}
				}
				////// 【"OFF"表示位置の場合】
				else if (cnt == SET_PROTECT_STD_ONOFF)
				{
					trip_sel.data = d_set_mon.etr.etr4.trip_sel;	/////// 過電流引きはずし設定情報をそれぞれ取得
					/////// 【I2tがONの場合】
					if (ON == trip_sel.bit.b1)
					{
						//////// 表示"OFF"を" ON"に変更
						Prt_StrTbl.str = SET_I_C_ON;
					}
				}
				////// 【上記以外の場合】
				else
				{
					/////// 処理無し
				}
				////// 文字列セット(Z.100)を実行する
				str_set(Prt_StrTbl.crdnt[pos].page, Prt_StrTbl.crdnt[pos].colblk,
						Prt_StrTbl.str, Prt_StrTbl.chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
			}
			///// Loop 3 end

			///// 数値表示
			///// 数値表示ワーク[0]にIs数値取得
			noWork[0] = (long)d_set_mon.etr.etr4.is;

			///// 数値表示ワーク[1]にTs数値取得
			noWork[1] = (long)d_set_mon.etr.etr4.ts;

			///// Loop 4 start
			for (cnt = 0; cnt < SET_NUM_PROTECT_STD_NUM; cnt++)
			{
				////// 保護特性数値テーブルに格納
				memcpy(&Prt_NumTbl, &protect_std_num_tbl[cnt], sizeof(NUM_DSP_TBL));

				////// 【TS数値表示位置の場合】
				if (cnt == SET_NUM_PROTECT_STD_TS)
				{
					///////【STD動作時間が0の場合】
					if (SET_TS_MON_MIN == noWork[1])
					{
						//////// 初期値を格納
						noWork[1] = 6;
						//////// 表示開始位置を変更
						Prt_NumTbl.crdnt[0].page = 6;
						Prt_NumTbl.crdnt[1].colblk = 9;
						//////// 小数点位置を変更
						Prt_NumTbl.db = 2;
						//////// 表示桁数を変更
						Prt_NumTbl.len = 3;
					}
				}
				////// 表示数値セット()を実行する。
				set_val(&Prt_NumTbl, 0, pos, noWork[cnt], DIS_NORMAL);
			}
			///// Loop 4 end
			break;
		case SET_INFO_PAGE3:	//// ３頁目(INST/ER)
			///// ラベル表示
			///// Loop 5 start
			for (cnt = 0; cnt < SET_PROTECT_OTHER_NUM; cnt++)
			{
				////// 保護特性ラベルテーブルに格納
				memcpy(&Prt_StrTbl, &protect_other_tbl[cnt], sizeof(STR_DSP_TBL));

				////// 【"I⊿n :"表示位置の場合】
				if (cnt == SET_PROTECT_INST_IDN)
				{
					///////【遮断器種別がNFの場合】
					if (NF == d_set_mon.etr.etr1.btype)
					{
						//////// 表示"I⊿n :"を"--"に変更
						Prt_StrTbl.str = SET_P_C_NOT_NP;
					}
				}
				////// 【"Te  :"表示位置の場合】
				else if (cnt == SET_PROTECT_INST_TE)
				{
					///////【遮断器種別がNFの場合】
					if (NF == d_set_mon.etr.etr1.btype)
					{
						//////// 表示"Te  :"を"--"に変更
						Prt_StrTbl.str = SET_P_C_NOT_NP;
					}
				}
				////// 【"[mA]"または"[s]"表示位置の場合】
				else if ((cnt == SET_PROTECT_INST_MA) || (cnt == SET_PROTECT_INST_S))
				{
					///////【遮断器種別がNFの場合】
					if (NF == d_set_mon.etr.etr1.btype)
					{
						//////// " "に変更
						Prt_StrTbl.str = SET_I_C_SPACE;
					}
				}
				////// 【上記以外の場合】
				else
				{
					/////// 処理無し
				}
				////// 文字列セット(Z.100)を実行する
				str_set(Prt_StrTbl.crdnt[pos].page, Prt_StrTbl.crdnt[pos].colblk,
						Prt_StrTbl.str, Prt_StrTbl.chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
			}
			///// Loop 5 end

			///// 数値表示
			///// 表示数を設定
			tblcnt = SET_NUM_PROTECT_II_NUM;
			///// 数値表示ワーク[0]にIi数値取得
			noWork[0] = cal_std(&decimal);			///// STD表示値計算(1.1.1.5.2)を実行する

			/////【遮断器種別がNF以外の場合】
			if (NF != d_set_mon.etr.etr1.btype)
			{
				////// 表示数を設定
				tblcnt = SET_NUM_PROTECT_OTHER_NUM;

				////// 数値表示ワーク[1]にI⊿n数値取得
				noWork[1] = (long)d_set_mon.etr.etr2.idn;

				////// 数値表示ワーク[2]にTe数値取得
				noWork[2] = (long)((ulong)d_set_mon.etr.etr2.te / SET_ROUND_DWN_1POINT);
			}

			///// Loop 6 start
			for (cnt = 0; cnt < tblcnt; cnt++)
			{
				////// 保護特性数値テーブルに格納
				memcpy(&Prt_NumTbl, &protect_other_num_tbl[cnt], sizeof(NUM_DSP_TBL));

				////// 表示数値セット()を実行する。
				set_val(&Prt_NumTbl, 0, pos, noWork[cnt], DIS_NORMAL);
			}
			///// Loop 6 end
			break;
		default:				//// その他
			//// 処理無し
			break;
	}

	///リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// Upボタン
		case (ushort)SW_UP:
		//// Downボタン
		case (ushort)SW_DOWN:
			///// キー操作(メニュー)(A.7)を実行する
			set_key_menu(&dispsts.lcdset[SET_DSP_LEVEL2], &dispsts.lcdset[SET_DSP_LEVEL3],
						 SET_INFO_PAGE1, SET_INFO_PAGE3, SET_INFO_PAGE3, SET_INFO_PAGE1);
			break;
		//// メニューボタン
		case (ushort)SW_MENU:
		//// Enterボタン
		case (ushort)SW_ENTER:
			///// 親画面を表示
			dispsts.lcdset[SET_DSP_LEVEL1] = OFF;
			dispsts.lcdset[SET_DSP_LEVEL2] = OFF;
			break;
		////その他
		default:
			///// 未処理
			break;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 警報設定情報表示											
  ﾓｼﾞｭｰﾙ番号	: 1.1.2.4.4													
  機能 			: PAL、EPAL、IDM_AL、ECA、NLA、ILA_AL、IUB_AL、				
  				  AL_HOLDの表示を行う。										
  呼出し		: void set_info_alarm_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void set_info_alarm_dsp(void)
{
	STR_DSP_TBL			Alm_StrTbl;		/// ローカルデータ： 警報ラベルテーブル
	NUM_DSP_TBL			Alm_NumTbl;		/// ローカルデータ： 警報数値テーブル
	ulong				noWork[3];		/// ローカルデータ： 数値表示用ワーク
	int					cnt;			/// ローカルデータ： ループカウンタ
	int					pos;			/// ローカルデータ： ポジション(0:縦 1:横)
	SET_USHORT_BIT 		alarm_sel;		/// ローカルデータ： プレアラ－ム設定情報/アラ－ム設定情報
	uchar				tblcnt = 0;		/// ローカルデータ： 表示数
	uchar				pagemax;		/// ローカルデータ： 頁数
	uchar				pageoffset;		/// ローカルデータ： 現在の頁(補正あり)
	
	/// ポジションを横にセット
	pos = ON;
	
	///【表示方向が横以外】
	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
	{
		//// 縦表示
		pos = OFF;
	}

	/// 頁数を４頁に設定
	pagemax = SET_INFO_PAGE4;

	pageoffset = dispsts.lcdset[SET_DSP_LEVEL2];
	///【遮断器種別がNFの場合】
	if (NF == d_set_mon.etr.etr1.btype)
	{
		//// 頁数を３頁に設定
		pagemax = SET_INFO_PAGE3;
		//// 【現在の頁が２頁以降の場合】
		if (SET_INFO_PAGE2 <= pageoffset)
		{
			//// 現在の頁を補正する
			pageoffset++;
		}
	}

	/// 設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x03,SET_C_INFO,SET_S_C_ALARM,NULL);

	///【現在の頁チェック】
	switch (pageoffset)
	{
		case SET_INFO_PAGE1:	//// １頁目(PAL)
			///// ラベル表示
			///// 表示数を設定
			tblcnt = SET_ALARM_PAL_ON_NUM;

			alarm_sel.data = d_set_mon.etr.etr3.pal_sel;	///// プレアラ－ム設定情報を取得
			/////【OFF設定の場合】
			if (OFF == alarm_sel.bit.b0)
			{
				////// 表示数の変更
				tblcnt = SET_ALARM_PAL_OFF_NUM;
			}
			///// Loop 1 start
			for (cnt = 0; cnt < tblcnt; cnt++)
			{
				////// 警報ラベルテーブルに格納
				memcpy(&Alm_StrTbl, &alarm_pal_tbl[cnt], sizeof(STR_DSP_TBL));

				////// 【"OFF"表示位置の場合】
				if (cnt == SET_ALARM_PAL_ONOFF)
				{
					/////// 【ON設定の場合】
					if (ON == alarm_sel.bit.b0)
					{
						//////// 表示"OFF"を" ON"に変更
						Alm_StrTbl.str = SET_I_C_ON;
					}
				}
				////// 文字列セット(Z.100)を実行する
				str_set(Alm_StrTbl.crdnt[pos].page, Alm_StrTbl.crdnt[pos].colblk,
						Alm_StrTbl.str, Alm_StrTbl.chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
			}
			///// Loop 1 end

			///// 数値表示
			/////【OFF設定の場合】
			if (OFF == alarm_sel.bit.b0)
			{
				////// 数値表示無し
				break;
			}
			////// PAL_T = LTD動作時間設定値 ÷ 2　(TL連動の場合)
			noWork[1] = (ulong)d_set_mon.etr.etr4.tl >> 1;
			
			////// 【PAL1/2切替がPAL1の場合】
			if (OFF == alarm_sel.bit.b1)
			{
				/////// PAL_PU = PAL1ピックアップ電流
				noWork[0] = (ulong)d_set_mon.etr.etr3.ip1;
				/////// 【TL連動でない場合】
				if (OFF == alarm_sel.bit.b10)
				{
					//////// PAL_T = PAL1動作時間
					noWork[1] = (ulong)d_set_mon.etr.etr3.tp1;
				}
			}
			////// 【PAL1/2切替がPAL2の場合】
			else
			{
				/////// PAL_PU = PAL2ピックアップ電流
				noWork[0] = (ulong)d_set_mon.etr.etr3.ip2;
				/////// 【TL連動でない場合】
				if (OFF == alarm_sel.bit.b10)
				{
					//////// PAL_T = PAL2動作時間
					noWork[1] = (ulong)d_set_mon.etr.etr3.tp2;
				}
			}
			///// Loop 2 start
			for (cnt = 0; cnt < SET_NUM_ALARM_PAL_NUM; cnt++)
			{
				////// 警報数値テーブルに数値テーブルを格納
				memcpy(&Alm_NumTbl, &alarm_pal_num_tbl[cnt], sizeof(NUM_DSP_TBL));

				////// 【TIME数値表示位置の場合】
				if (cnt == SET_NUM_ALARM_TIME)
				{
					/////// 【動作時間が100ms以上の場合】
					if(100 <= noWork[1])
					{
						//////// 小数点位置を変更
						Alm_NumTbl.db = 0;
						//////// 表示桁数を変更
						Alm_NumTbl.len = 3;
						//////// 動作時間 / 10
						noWork[1] /= 10;
					}
				}
				////// 表示数値セット()を実行する。
				set_val(&Alm_NumTbl, 0, pos, (long)noWork[cnt], DIS_NORMAL);
			}
			///// Loop 2 end
			break;
		case SET_INFO_PAGE2:	//// ２頁目(EPAL)
			///// ラベル表示
			///// 表示数を設定
			tblcnt = SET_ALARM_EPAL_ON_NUM;

			alarm_sel.data = d_set_mon.etr.etr5.al_sel;	///// アラ－ム設定情報を取得
			/////【OFF設定の場合】
			if (0 != alarm_sel.bit.b8)
			{
				////// 表示数の変更
				tblcnt = SET_ALARM_EPAL_OFF_NUM;
			}
			///// Loop 3 start
			for (cnt = 0; cnt < tblcnt; cnt++)
			{
				////// 警報ラベルテーブルに格納
				memcpy(&Alm_StrTbl, &alarm_epal_tbl[cnt], sizeof(STR_DSP_TBL));

				////// 【"OFF"表示位置の場合】
				if (cnt == SET_ALARM_EPAL_ONOFF)
				{
					/////// 【ON設定の場合】
					if (0 == alarm_sel.bit.b8)
					{
						//////// 表示"OFF"を" ON"に変更
						Alm_StrTbl.str = SET_I_C_ON;
					}
				}
				////// 文字列セット(Z.100)を実行する
				str_set(Alm_StrTbl.crdnt[pos].page, Alm_StrTbl.crdnt[pos].colblk,
						Alm_StrTbl.str, Alm_StrTbl.chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
			}
			///// Loop 3 end

			///// 数値表示
			/////【OFF設定の場合】
			if (0 != alarm_sel.bit.b8)
			{
				////// 数値表示無し
				break;
			}
			///// EPAL感度電流取得
			noWork[0] = (ulong)d_set_mon.etr.etr5.ie_pal;
			///// EPAL動作時間取得
			noWork[1] = (ulong)d_set_mon.etr.etr5.te_pal;
			///// Loop 4 start
			for (cnt = 0; cnt < SET_NUM_ALARM_EPAL_NUM; cnt++)
			{
				////// 警報数値テーブルに数値テーブルを格納
				memcpy(&Alm_NumTbl, &alarm_epal_num_tbl[cnt], sizeof(NUM_DSP_TBL));

				////// 表示数値セット()を実行する。
				set_val(&Alm_NumTbl, 0, pos, (long)noWork[cnt], DIS_NORMAL);
			}
			///// Loop 4 end
			break;
		case SET_INFO_PAGE3:	//// ３頁目(IDM_AL)
			///// ラベル表示
			///// 表示数を設定
			tblcnt = SET_ALARM_IDMAL_ON_NUM;

			alarm_sel.data = d_set_mon.etr.etr5.al_sel;	///// アラ－ム設定情報を取得
			/////【OFF設定の場合】
			if (0 != alarm_sel.bit.b0)
			{
				////// 表示数の変更
				tblcnt = SET_ALARM_IDMAL_OFF_NUM;
			}
			///// Loop 5 start
			for (cnt = 0; cnt < tblcnt; cnt++)
			{
				////// 警報ラベルテーブルに格納
				memcpy(&Alm_StrTbl, &alarm_idmal_tbl[cnt], sizeof(STR_DSP_TBL));

				////// 【"OFF"表示位置の場合】
				if (cnt == SET_ALARM_IDMAL_ONOFF)
				{
					/////// 【ON設定の場合】
					if (0 == alarm_sel.bit.b0)
					{
						//////// 表示"OFF"を" ON"に変更
						Alm_StrTbl.str = SET_I_C_ON;
					}
				}
				////// 文字列セット(Z.100)を実行する
				str_set(Alm_StrTbl.crdnt[pos].page, Alm_StrTbl.crdnt[pos].colblk,
						Alm_StrTbl.str, Alm_StrTbl.chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
			}
			///// Loop 5 end

			///// 数値表示
			/////【OFF設定の場合】
			if (0 != alarm_sel.bit.b0)
			{
				////// 数値表示無し
				break;
			}
			///// 電流デマンド設定値取得
			noWork[0] = (ulong)d_set_mon.etr.etr5.ide_al_pu_set;
			///// 電流デマンド時限設定取得
			noWork[1] = (ulong)d_set_mon.etr.etr5.t_ide;
			///// Loop 6 start
			for (cnt = 0; cnt < SET_NUM_ALARM_IDMAL_NUM; cnt++)
			{
				////// 警報数値テーブルに数値テーブルを格納
				memcpy(&Alm_NumTbl, &alarm_idmal_num_tbl[cnt], sizeof(NUM_DSP_TBL));

				////// 表示数値セット()を実行する。
				set_val(&Alm_NumTbl, 0, pos, (long)noWork[cnt], DIS_NORMAL);
			}
			///// Loop 6 end
			break;
		case SET_INFO_PAGE4:	//// ４頁目(ECA/NLA/ILA_AL/IUB_AL/AL_HOLD)
			///// ラベル表示
			alarm_sel.data = d_set_mon.etr.etr5.al_sel;	/// アラ－ム設定情報を取得
			///// Loop 7 start
			for (cnt = 0; cnt < SET_ALARM_OTHER_NUM; cnt++)
			{
				////// 警報ラベルテーブルに格納
				memcpy(&Alm_StrTbl, &alarm_other_tbl[cnt], sizeof(STR_DSP_TBL));

				////// 【ECAの"OFF"表示位置の場合】
				if (cnt == SET_ALARM_ECA_ONOFF)
				{
					/////// 【遮断器種別がNFZの場合】
					if (d_set_mon.etr.etr1.btype == NFZ)
					{
						////////【ON設定の場合】
						if (0 == alarm_sel.bit.b9)
						{
							///////// 表示"OFF"を" ON"に変更
							Alm_StrTbl.str = SET_I_C_ON;
						}
					}
				}
				////// 【NLAの"OFF"表示位置の場合】
				else if (cnt == SET_ALARM_NLA_ONOFF)
				{
					///////【用途別種別がMDUﾌﾞﾚｰｶの場合】
					if (MDU_BRKR == d_set_mon.etr.etr1.utype)
					{
						//////// 【相線式が1P3Wの場合】
						if (PHASE_1P3W == d_set_mon.mdu.phase)
						{
							///////// 表示"OFF"を" ON"に変更
							Alm_StrTbl.str = SET_I_C_ON;
						}
					}
				}
				////// 【ILA_ALの"OFF"表示位置の場合】
				else if (cnt == SET_ALARM_ILAAL_ONOFF)
				{
					///////【ON設定場合】
					if (0 == alarm_sel.bit.b2)
					{
						//////// 表示"OFF"を" ON"に変更
						Alm_StrTbl.str = SET_I_C_ON;
					}
				}
				////// 【IUB_ALの"OFF"表示位置の場合】
				else if (cnt == SET_ALARM_IUBAL_ONOFF)
				{
					///////【ON設定場合】
					if (0 == alarm_sel.bit.b1)
					{
						//////// 表示"OFF"を" ON"に変更
						Alm_StrTbl.str = SET_I_C_ON;
					}
				}
				////// 【AL_HOLDの"AUTO"表示位置の場合】
				else if (cnt == SET_ALARM_AUTOOFF_ONOFF)
				{
					///////【HOLD設定場合】
					if (SELF_HOLD == d_set_mon.mdu.alarm_type)
					{
						//////// 表示"AUTO"を"HOLD"に変更
						Alm_StrTbl.str = SET_S_C_HOLDING;
					}
				}
				////// 【上記以外の場合】
				else
				{
					///////処理無し
				}
				////// 文字列セット(Z.100)を実行する
				str_set(Alm_StrTbl.crdnt[pos].page, Alm_StrTbl.crdnt[pos].colblk,
						Alm_StrTbl.str, Alm_StrTbl.chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
			}
			///// Loop 7 end
			break;
		default:				//// その他
			//// 処理無し
			break;
	}

	/// リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// Upボタン
		case (ushort)SW_UP:
		//// Downボタン
		case (ushort)SW_DOWN:
			///// キー操作(メニュー)(A.7)を実行する
			set_key_menu(&dispsts.lcdset[SET_DSP_LEVEL2], &dispsts.lcdset[SET_DSP_LEVEL3],
						 SET_INFO_PAGE1, pagemax, pagemax, SET_INFO_PAGE1);
			break;
		//// メニューボタン
		case (ushort)SW_MENU:
		//// Enterボタン
		case (ushort)SW_ENTER:
			///// 親画面を表示
			dispsts.lcdset[SET_DSP_LEVEL1] = OFF;
			dispsts.lcdset[SET_DSP_LEVEL2] = OFF;
			break;
		////その他
		default:
			///// 未処理
			break;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 計測設定情報表示											
  ﾓｼﾞｭｰﾙ番号	: 1.1.2.4.5													
  機能 			: PAHSE、LINE_S、DEMAND、DATE、PULSEの表示を行う。			
  呼出し		: void set_info_measure_dsp(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void set_info_measure_dsp(void)
{
	STR_DSP_TBL			Mea_StrTbl;		/// ローカルデータ： 計測ラベルテーブル
	NUM_DSP_TBL			Mea_NumTbl;		/// ローカルデータ： 計測数値テーブル
	const DATE_DSP_TBL*	pDateTbl;		/// ローカルデータ： 年月日時刻テーブルポインタ
	ulong				noWork;			/// ローカルデータ： 数値表示用ワーク
	int					cnt;			/// ローカルデータ： ループカウンタ
	int					pos;			/// ローカルデータ： ポジション(0:縦 1:横)
	uchar				tblcnt = 0;		/// ローカルデータ： 表示数
	uchar				pagemax;		/// ローカルデータ： 頁数

	/// ポジションを横にセット
	pos = ON;

	///【表示方向が横以外】
	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
	{
		//// 縦表示
		pos = OFF;
	}

	/// 頁数を２頁に設定
	pagemax = SET_INFO_PAGE2;

	///【用途別種別がMDUﾌﾞﾚｰｶ以外の場合】
	if (MDU_BRKR != d_set_mon.etr.etr1.utype)
	{
		//// 頁数を１頁に設定
		pagemax = SET_INFO_PAGE1;

	}
	/// 設定メニュータイトル表示(LIB.LCD.4)を実行する
	lcd_disp_set_menu_title( 0x03,SET_C_INFO,SET_S_C_MEASURE,NULL);

	///【計測値表示以外[2階層]チェック】
	switch (dispsts.lcdset[SET_DSP_LEVEL2])
	{
		case SET_INFO_PAGE1:	//// １頁目
			///// ラベル表示
			///// 表示数を設定
			tblcnt = SET_MEASURE_1_NUM;

			/////【用途別種別がMDUﾌﾞﾚｰｶ以外の場合】
			if (MDU_BRKR != d_set_mon.etr.etr1.utype)
			{
				////// 表示数を設定
				tblcnt = SET_MEASURE_PHASE;
			}
			///// Loop 1 start
			for (cnt = 0; cnt < tblcnt; cnt++)
			{
				////// 計測ラベルテーブルに格納
				memcpy(&Mea_StrTbl, &measure_1_tbl[cnt], sizeof(STR_DSP_TBL));

				////// 【"INVERS"表示位置の場合】
				if (cnt == SET_MEASURE_INVERS)
				{
					///////【PAHSEがNORMALの場合】
					if (0 == d_set_mon.mdu.set_phase)
					{
						//////// 表示"INVERS"を"NORMAL"に変更
						Mea_StrTbl.str = SET_S_C_NORMAL;
					}
				}
				////// 【"3P4W"表示位置の場合】
				else if (cnt == SET_MEASURE_LINES)
				{
					/////// 【相線式チェック】
					switch (d_set_mon.mdu.phase)
					{
						case SET_1P2W:	//////// 1P2W
							///////// 表示"3P4W"を"1P2W"に変更
							Mea_StrTbl.str = SET_S_C_1P2W;
							break;
						case SET_1P3W:	//////// 1P3W
							///////// 表示"3P4W"を"1P3W"に変更
							Mea_StrTbl.str = SET_S_C_1P3W;
							break;
						case SET_3P3W:	//////// 3P3W
							///////// 表示"3P4W"を"3P3W"に変更
							Mea_StrTbl.str = SET_S_C_3P3W;
							break;
						case SET_3P4W:	//////// 3P4W
							///////// 処理無し
							break;
						default:		//////// その他
							///////// 表示"3P4W"を" ---"に変更
							Mea_StrTbl.str = SET_I_C_NON_PHASE;
							break;
					}
				}
				////// 【上記以外の場合】
				else
				{
					/////// 処理無し
				}
				////// 文字列セット(Z.100)を実行する
				str_set(Mea_StrTbl.crdnt[pos].page, Mea_StrTbl.crdnt[pos].colblk,
						Mea_StrTbl.str, Mea_StrTbl.chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
			}
			///// Loop 1 end

			///// 数値表示
			/////【用途別種別がMDUﾌﾞﾚｰｶ以外の場合】
			if (MDU_BRKR != d_set_mon.etr.etr1.utype)
			{
				////// 数値表示なし
				break;
			}
			///// 【デマンド時限を設定変更値に変換】
			if (SET_DM_MAX_HEX < d_set_mon.mdu.dm)
			{
				//////設定変更用ワーク[0]に2を格納
				noWork = SET_DM_OUT_RANGE;
			}
			/////【その他】
			else
			{
				////// 範囲内なら変換テーブルによる変換後ワークに取り出す
				noWork = measure_demand_tbl[d_set_mon.mdu.dm];
			}
			////// 計測数値テーブルに数値テーブルを格納
			memcpy(&Mea_NumTbl, &measure_demand_num_tbl[0], sizeof(NUM_DSP_TBL));

			////// 表示数値セット()を実行する。
			set_val(&Mea_NumTbl, 0, pos, (long)noWork, DIS_NORMAL);
			break;
		case SET_INFO_PAGE2:	//// ２頁目
			///// ラベル表示
			///// Loop 2 start
			for (cnt = 0; cnt < SET_MEASURE_2_NUM; cnt++)
			{
				////// 計測ラベルテーブルに格納
				memcpy(&Mea_StrTbl, &measure_2_tbl[cnt], sizeof(STR_DSP_TBL));

				////// 【"10000"表示位置の場合】
				if (cnt == SET_MEASURE_PULSE)
				{
					/////// 【パルス単位チェック】
					switch (d_set_mon.mdu.pulse)
					{
						case SET_PLS_1:		//////// 1
							///////// 表示"10000"を"    1"に変更
							Mea_StrTbl.str = SET_S_C_1;
							break;
						case SET_PLS_10:	//////// 10
							///////// 表示"10000"を"   10"に変更
							Mea_StrTbl.str = SET_S_C_10;
							break;
						case SET_PLS_100:	//////// 100
							///////// 表示"10000"を"  100"に変更
							Mea_StrTbl.str = SET_S_C_100;
							break;
						case SET_PLS_1000:	//////// 1000
							///////// 表示"10000"を" 1000"に変更
							Mea_StrTbl.str = SET_S_C_1000;
							break;
						case SET_PLS_10000:	//////// 10000
							//////// 処理無し
							break;
						default:		/////// その他
							///////// 表示"10000"を"-----"に変更
							Mea_StrTbl.str = SET_I_C_NON_PULSE;
							break;
					}

					///////【伝送種別が電力量パルス出力以外の場合】
					if (sysinf.com_type != SYS_WHPLS)
					{
						//////// 表示を"-----"に変更
						Mea_StrTbl.str = SET_I_C_NON_PULSE;
					}
				}
				////// 文字列セット(Z.100)を実行する
				str_set(Mea_StrTbl.crdnt[pos].page, Mea_StrTbl.crdnt[pos].colblk,
						Mea_StrTbl.str, Mea_StrTbl.chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
			}
			///// Loop 2 end

			///// 年月日時刻テーブルに時計テーブル(年月日時刻)を格納
			pDateTbl = measure_date_tbl;
			///// 年月日表示(Z.102)を実行する
			lcd_disp_Date(pDateTbl[0].crdnt[pos].page, pDateTbl[0].crdnt[pos].colblk,
						  d_meter.mdu.time_data, pDateTbl[0].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
			///// 時刻表示(Z.103)を実行する
			lcd_disp_time(pDateTbl[1].crdnt[pos].page, pDateTbl[1].crdnt[pos].colblk,
						  d_meter.mdu.time_data, pDateTbl[1].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
			break;
		default:				//// その他
			//// 処理無し
			break;
	}

	/// リターン表示(LIB.LCD.6)を実行する
	lcd_disp_return();

	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// Upボタン
		case (ushort)SW_UP:
		//// Downボタン
		case (ushort)SW_DOWN:
			///// キー操作(メニュー)(A.7)を実行する
			set_key_menu(&dispsts.lcdset[SET_DSP_LEVEL2], &dispsts.lcdset[SET_DSP_LEVEL3],
						 SET_INFO_PAGE1, pagemax, pagemax, SET_INFO_PAGE1);
			break;
		//// メニューボタン
		case (ushort)SW_MENU:
		//// Enterボタン
		case (ushort)SW_ENTER:
			///// 親画面を表示
			dispsts.lcdset[SET_DSP_LEVEL1] = OFF;
			dispsts.lcdset[SET_DSP_LEVEL2] = OFF;
			break;
		////その他
		default:
			///// 未処理
			break;
	}
}
//@ [D032] 2016-07-19 変更(香川)end
//@ [D032-1] 2016-07-19 追加(香川)start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: F/Wバージョン表示											
  ﾓｼﾞｭｰﾙ番号	: 1.1.2.4.6													
  機能 			: F/Wバージョンの表示を行う。								
  呼出し		: void set_info_fwversion_dsp(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void set_info_fwversion_dsp(void)
{
	const STR_DSP_TBL*	pV_StrTbl;		///ローカルデータ： F/Wバージョンラベルテーブルポインタ
	int					cnt;			///ローカルデータ： ループカウンタ
	int					pos;			///ローカルデータ： ポジション(0:縦 1:横)
	
	/// ポジションを横にセット
	pos = ON;
	/// F/Wバージョンラベルテーブルにラベル単位テーブルを格納
	pV_StrTbl	= model_fwversion_tbl;
	
	///【表示方向が横以外】
	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
	{
		//// 縦表示
		pos = OFF;
	}

	/// タイトル/バージョン表示
	/// Loop 1 start
	for(cnt = 0; cnt < SET_FWVERSION_NUM; ++cnt)
	{
		////文字列セット(Z.100)を実行する
		str_set(pV_StrTbl[cnt].crdnt[pos].page, pV_StrTbl[cnt].crdnt[pos].colblk,
				pV_StrTbl[cnt].str, pV_StrTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
	}
	/// Loop 1 end

	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// メニューボタン
		case (ushort)SW_MENU:
		//// Enterボタン
		case (ushort)SW_ENTER:
			///// 親画面を表示
			dispsts.lcdset[SET_DSP_LEVEL2] = SET_INFO_PAGE1;
			break;
		////その他
		default:
			///// 未処理
			break;
	}
}
//@ [D032-1] 2016-07-19 追加(香川)end
