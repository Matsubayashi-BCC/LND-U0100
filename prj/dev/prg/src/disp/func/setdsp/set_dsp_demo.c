/****************************************************************/
/*																*/
/*	機種名		：電子式遮断器用MDU「計測表示ユニット」部		*/
/*				：												*/
/*	ファイル名	：set_dsp_demo.c								*/
/*	処理名		：設定表示プログラム(デモモード)				*/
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
		void	set_demo_dsp(void);					// デモ表示								<1.1.4>
static	void	set_demo_transit_dsp(void);			// デモモード移行許可表示				<1.1.4.1>
static	void	set_demo_menu_dsp(void);			// デモモードメニュー表示				<1.1.4.2>
static	void	set_key_demo_menu(void);			// キー操作(デモモードメニュー)			<1.1.4.2.1>
static	void	set_demo_st_end_dsp(void);			// デモモード開始/終了許可表示			<1.1.4.3>
/********************************************************************/
/*					テーブル宣言部									*/
/********************************************************************/
//////////////////////////
// デモ画面
//////////////////////////
//----------------------
// タイトル
//----------------------
#define		SET_DEMO_TITLE_NUM			(2)
static const STR_DSP_TBL	demo_title_tbl[SET_DEMO_TITLE_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{7,		0},			{0,			0}},		SET_DEMO_R,			ZENC,		0	},	// "Ｄ"
	{	{{5,		1},			{1,			2}},		SET_DEMO_ESET,		HANC,		0	}	// "EMO"
};
//----------------------
// 【MENU-9】
//----------------------
#define		SET_MENU9_NUM			(3)
static const STR_DSP_TBL	menu9_tbl[SET_MENU9_NUM] = {
	//	座標(縦),				座標(横),				ﾃﾞｰﾀﾎﾟｲﾝﾀ,			文字種別,	予備
	//	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ,	ﾍﾟｰｼﾞｱﾄﾞﾚｽ,	ｶﾗﾑﾌﾞﾛｯｸ
	{	{{4,		5},			{2,			11}},		SET_DEMO_MODE0,		HANC,		0	},	// "MODE0"
	{	{{4,		6},			{3,			11}},		SET_DEMO_MODE1,		HANC,		0	},	// "MODE1"
	{	{{4,		7},			{4,			11}},		SET_DEMO_DEMO_END,	HANC,		0	}	// "DEMO_END"
};
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: デモ表示													
  ﾓｼﾞｭｰﾙ番号	: 1.1.4														
  機能 			: デモモードの表示および設定を行う。						
  呼出し		: void set_demo_dsp(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_demo_dsp(void)
{
	///【デモモード表示画面チェック】
	switch(demo_inf.dsp_data.dsp)
	{
		////デモモード移行許可画面
		case (uchar)DEMODSP_TRANSIT:
			///// デモモード移行許可表示(1.1.4.1)を実行する
			set_demo_transit_dsp();
			break;
		////デモモードメニュー画面
		case (uchar)DEMODSP_MENU:
			// デモモードメニュー表示(1.1.4.2)を実行する
			set_demo_menu_dsp();
			break;
		////デモモード開始/終了許可画面
		case (uchar)DEMODSP_ST_END:	
			///// デモモード開始/終了許可表示(1.1.4.3)を実行する
			set_demo_st_end_dsp();
			break;
		////その他
		default :
			///// 未処理
			break;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: デモモード移行許可表示									
  ﾓｼﾞｭｰﾙ番号	: 1.1.4.1													
  機能 			: デモモード移行許可画面の表示および設定を行う。			
  呼出し		: void set_demo_transit_dsp(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_demo_transit_dsp(void)
{
	/// デモモード移行許可画面(Z.117)を実行する
	lcd_disp_demo_transit((uchar)demo_inf.dsp_data.yesno_select);

	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// Up または
		case (ushort)SW_UP:
		//// Down の時
		case (ushort)SW_DOWN:
			///// 変更選択状態を反転する
			/////【デモモードYES/NO選択項目がNO】
			if (NO == demo_inf.dsp_data.yesno_select)
			{
				//////デモモードYES/NO選択項目をYESにする
				demo_inf.dsp_data.yesno_select = YES;
			}
			/////【その他】
			else
			{
				//////デモモードYES/NO選択項目をNOにする
				demo_inf.dsp_data.yesno_select = NO;
			}
			break;
		//// Enter
		case (ushort)SW_ENTER:
			///// 選択状態がYESの場合
			if (YES == demo_inf.dsp_data.yesno_select)
			{
				////// デモモードメニュー画面に移行
				demo_inf.dsp_data.dsp = DEMODSP_MENU;
				////// デモモードメニュー項目をデモモード終了にする
				demo_inf.dsp_data.select = DEMO_SELECT_DEMOEND;
			}
			/////【その他】
			else
			{
				////// デモ画面非表示とする(デモ画面移行前の画面に戻る)
				demo_inf.dsp_data.dsp = DEMODSP_NONE;
			}
			break;
		//// メニューボタン
		case (ushort)SW_MENU:
			///// デモ画面非表示とする(デモ画面移行前の画面に戻る)
			demo_inf.dsp_data.dsp = DEMODSP_NONE;
			break;
		////その他
		default:
			///// 未処理
			break;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: デモモードメニュー表示									
  ﾓｼﾞｭｰﾙ番号	: 1.1.4.2													
  機能 			: デモモードメニューの表示および設定を行う。				
  呼出し		: void set_demo_menu_dsp(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_demo_menu_dsp(void)
{
	int					cnt;			///ローカルデータ： ループカウンタ
	uchar				image;			///ローカルデータ： 反転表示
	const STR_DSP_TBL*	pTitleTbl;		///ローカルデータ： タイトルテーブルポインタ
	const STR_DSP_TBL*	pMenuTbl;		///ローカルデータ： メニューテーブルポインタ
	int					pos;			///ローカルデータ： ポジション(0:縦 1:横)

	///ポジションを横にセット
	pos = ON;
	///タイトルテーブルにデモタイトルテーブルを格納
	pTitleTbl	= demo_title_tbl;
	///メニューテーブルに、デモメニューテーブルを格納
	pMenuTbl	= menu9_tbl;
	///【表示方向が横以外】
	if (SET_LCD_CORSS != lcd_set.lcd1.directin)
	{
		//// 縦表示
		pos = OFF;
	}
	/// タイトル表示
	///Loop 1 start
	for(cnt = 0; cnt < SET_DEMO_TITLE_NUM; ++cnt)
	{
		////文字列セット(Z.100)を実行する
		str_set(pTitleTbl[cnt].crdnt[pos].page, pTitleTbl[cnt].crdnt[pos].colblk,
				pTitleTbl[cnt].str, pTitleTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, DIS_NORMAL);
	}
	///Loop 1 end
	/// メニュー表示
	///Loop 2 start
	for(cnt = 0; cnt < SET_MENU9_NUM; ++cnt)
	{
		////反転表示を、通常表示にする
		image = DIS_NORMAL;
		/////【カウンタ が デモモードメニュー画面項目と同値】
		if (demo_inf.dsp_data.select == cnt)
		{
			///// 選択中の項目を反転表示
			image = DIS_REVERSE;
		}
		////文字列セット(Z.100)を実行する
		str_set(pMenuTbl[cnt].crdnt[pos].page, pMenuTbl[cnt].crdnt[pos].colblk,
				pMenuTbl[cnt].str, pMenuTbl[cnt].chrtype, (uchar)lcd_set.lcd1.directin, image);
	}
	///Loop 2 end
	//// キー操作(デモモードメニュー)(1.1.4.2.1)を実行する
	set_key_demo_menu();
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: キー操作(デモモードメニュー)								
  ﾓｼﾞｭｰﾙ番号	: 1.1.4.2.1													
  機能 			: デモモードメニューでのキー操作による処理を行う。			
  呼出し		: void set_key_demo_menu(void)								
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_key_demo_menu(void)
{
	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// Up
		case (ushort)SW_UP:
			///// 【下限値超過】
			if (demo_inf.dsp_data.select > DEMO_SELECT_MODE0)
			{
				//////メニュー画面項目をデクリメント
				demo_inf.dsp_data.select--;
			}
			/////【その他】
			else
			{
				////// 下限範囲外設定値をセット
				demo_inf.dsp_data.select = DEMO_SELECT_DEMOEND;
			}
			break;
		//// Down
		case (ushort)SW_DOWN:
			////// 【上限値未満】
			if (demo_inf.dsp_data.select < DEMO_SELECT_DEMOEND)
			{
				//////メニュー画面項目をインクリメント
				demo_inf.dsp_data.select++;
			}
			/////【その他】
			else
			{
				////// 上限範囲外設定値をセット
				demo_inf.dsp_data.select = DEMO_SELECT_MODE0;
			}
			break;
		//// メニューボタン
		case (ushort)SW_MENU:
			///// デモ画面非表示とする(デモ画面移行前の画面に戻る)
			demo_inf.dsp_data.dsp = DEMODSP_NONE;
			break;
		//// Enter
		case (ushort)SW_ENTER:
			///// デモ開始/終了許可表示とする
			demo_inf.dsp_data.dsp = DEMODSP_ST_END;
			///// 選択状態にNOを格納
			demo_inf.dsp_data.yesno_select = NO;
			break;
		////その他
		default:
			///// 未処理
			break;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: デモモード開始/終了許可表示								
  ﾓｼﾞｭｰﾙ番号	: 1.1.4.3													
  機能 			: デモモード移行許可画面の表示および設定を行う。			
  呼出し		: void set_demo_st_end_dsp(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	set_demo_st_end_dsp(void)
{
	/// デモモード開始/終了許可画面(Z.118)を実行する
	lcd_disp_demo_st_end((uchar)demo_inf.dsp_data.yesno_select);

	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// Up または
		case (ushort)SW_UP:
		//// Down の時
		case (ushort)SW_DOWN:
			/////変更選択状態を反転する
			/////【選択状態がNOの場合】
			if (NO == demo_inf.dsp_data.yesno_select)
			{
				//////デモモードYES/NO選択項目をYESにする
				demo_inf.dsp_data.yesno_select = YES;
			}
			/////【その他】
			else
			{
				//////デモモードYES/NO選択項目をNOにする
				demo_inf.dsp_data.yesno_select = NO;
			}
			break;
		//// Enter
		case (ushort)SW_ENTER:
			
			///// 【選択状態がYESの場合】
			if (YES == demo_inf.dsp_data.yesno_select)
			{
				////// デモモード通信状態の設定をID1送信待ち(1回目)にする
				demo_inf.com_data.sts = DEMOCOM_ID1_TURN1;
				////// デモモード送信モードの設定
				//////メニューで選択している項目を設定
				demo_inf.com_data.mode = demo_inf.dsp_data.select;
			}
			/////【その他】
			else
			{
				////// 無処理
			}
			///// デモモードメニュー画面に戻る
			demo_inf.dsp_data.dsp = DEMODSP_MENU;
			break;
		//// メニューボタン
		case (ushort)SW_MENU:
			///// デモモードメニュー画面に戻る
			demo_inf.dsp_data.dsp = DEMODSP_MENU;
			break;
		////その他
		default:
			///// 未処理
			break;
	}
}
