/****************************************************************/
/*																*/
/*	機種名		：電子式遮断器用MDU「計測表示ユニット」部		*/
/*				：												*/
/*	ファイル名	：struct.h										*/
/*	処理名		：構造体/共用体定義ファイル						*/
/*																*/
/*	作成日		：2014-02-05 石坂								*/
/*																*/
/*	改定[-]		：2014-09-01 吉井、三並							*/
/*	改定[B]		：2015-02-20 三並								*/
/*	改定[D]		：2016-06-09 正岡、香川							*/
/*	改定[J]		：2018-04-16 三並								*/
/*	改定[K]		：2018-06-26 三並								*/
/*																*/
/****************************************************************/
/********************************************************************/
/*	＜改定履歴＞													*/
/*	[-]：シス仕(LND-B1016,LND-B1016-A)対応							*/
/*	[-10] 流用元からの変更(表示機能)								*/
/*	[-11] シス仕改定A対応											*/
/*		(表示機能、[A3][A11][A12][A13][A14][A15][A17][A19][A20][A24])*/
/*	[-61] エラー情報に時計ICエラーを追加。							*/
/*	[-80] 流用元からの変更(内部通信)								*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[B]：シス仕(LND-B1016-B)対応									*/
/*	[B010] ：日本精機製LCDモジュールのレジスタ設定値を追加。		*/
/*	[B040] ：FRAM二重化対応											*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[D]：シス仕(LND-B1016-D)対応									*/
/*		 改定番号-1についても、同じ改定番号に含む					*/
/*	[D006] ：LCDの反転表示機能を追加								*/
/*	[D025] ：FREEをFREE1/4,FREE2/4,FREE3/4,FREE4/4に				*/
/*			 TRIP/ALをTRIP,ALARMに表示するよう変更					*/
/*	[D026-1]：ITEM_S設定にFREE_S追加により、TRIP/ALARMと置き換え。	*/
/*			  ※TRIP/ALは[D036]で廃止に伴う。						*/
/*	[D027] ：ITEM_S の項目に相順(SEQ_CHK)を追加						*/
/*	[D033] ：警報バックライト設定を追加								*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[J]：シス仕(LND-B1016-H)対応)、外仕(LND-E1017-J)対応			*/
/*	[J30]：Unicorn製LCDモジュールの判定処理を追加。					*/
/*			(処理・定義名は変えず、コメントのみ変更)				*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[K]：シス仕(LND-B1016-J)対応、外仕(LND-E1017-K)対応				*/
/*	[K030]：計測データ(MDU 現在値)通報受信時、						*/
/*			ETR 計測値(電流現在最大値)をメーカー判別コードとする。	*/
/*			(処理・定義名は変えず、コメントのみ変更)				*/
/********************************************************************/

/********************************************************************/
/*                  インクルードファイル部                          */
/********************************************************************/
#ifndef		COM_STRUCT_H
#define		COM_STRUCT_H
#include	"typedef.h"

/********************************************************************/
/*	共通マクロ宣言部（マジックナンバ）								*/
/********************************************************************/

// フラグ
#define		REQ_NASHI		(0)				// 要求無し
#define		REQ_ARI			(1)				// 要求有り

#define		TRUE			(1)				// 真
#define		FALSE			(0)				// 偽

#define		OFF				(0)				// OFF
#define		ON				(1)				// ON

// ポート読値
#define		LOW				(0)				// LOW
#define		HIGH			(1)				// HIGH

// 正/誤の結果
#define		OK				(0)				// OK
#define		NG				(1)				// NG

// YES/NO
#define		YES				(1)				// YES
#define		NO				(0)				// NO

#define		PAUSE			(3)				// PAUSE

/****************************************/
/*	共通Ｉ／Ｏポート定義					*/
/****************************************/
#define		EEP_SDA 		(0x40)			// EEPROM	SDA信号
#define		EEP_SCL 		(0x20)			// EEPROM	SCL信号

/****************************************/
/*	I2C戻り値定義						*/
/****************************************/
#define		RET_NON			((char)0)		// 処理なし
#define		RET_COMPLETE	((char)1)		// 完了
#define		RET_CONTINUE	((char)2)		// 処理継続
#define		RET_ERROR		((char)-1)		// 異常発生

/********************************************************************/
/*		ポート定義													*/
/********************************************************************/

/********************************************************************/
/*		プログラム間共通データ データ内容宣言						*/
/********************************************************************/
// ------------------------------------------------------------------
// (1) システム情報(sysinf)
// ------------------------------------------------------------------
#define		SYS_NON			(0x00)				// 伝送無し
#define		SYS_BNET		(0x01)				// B/NET伝送
#define		SYS_CCLINK		(0x02)				// CC-Link伝送
#define		SYS_MODBUS		(0x03)				// Modbus伝送
#define		SYS_WHPLS		(0x04)				// 電力量パルス出力

// 表示器通信起動要求
#define		DISP_COM_START_NON		((uchar)0x00)		// 要求なし
#define		DISP_COM_START_ETR		((uchar)0x01)		// ETR/NVシーケンス
#define		DISP_COM_START_MDU		((uchar)0x02)		// MDUシーケンス

// 警報保持方式入力
#define		AL_AUTO_RESET			((uchar)0x00)		// 自動リセット
#define		AL_SELF_HOLD			((uchar)0x01)		// 自己保持

// ------------------------------------------------------------------
// (2)タイマカウンタ(com_tim)
// ------------------------------------------------------------------
enum {												//	1ms毎タイマ
	TIM_1MS_ETR_COM_99 = 0x00,						// 事故情報通報タイムアウト用
	TIM_1MS_INTER_COM,								// 内部通信用(内部通信送信タイムアウト監視用)
	TIM_1MS_INTER_COM_REV,							// 内部通信用(割込み用)(内部受信の１キャラクタ間タイムアウト監視用)
	TIM_1MS_INTER_COM_RTCTEST,						// 内部通信用(時計IC試験完了監視用)
	TIM_1MS_ERROR_DISP,								// 異常表示用(内部通信にて受信が１分間無しを監視)
	TIM_1MS_RTC_READ_CYC,							// 時計読込み周期(500ms)
	TIM_1MS_SW_READ_CYC,							// SW読込み周期(50ms)
	TIM_1MS_BNET_ADD_WAIT,							// B/NET通信用(自己アドレス受信待ち1s)
	TIM_1MS_BNET_TXD_TRN,							// B/NET通信用(送信データ転送ハンドシェーク監視1s、および
													//             送信データ転送後のエラーコード待ち監視500ms)
	TIM_1MS_BNETREPLY,								// B/NETリプライ待ち用
	TIM_1MS_BNET,									// B/NET通信用(予約)
	TIM_1MS_PULSE_OUT,								// 電力量パルス出力用
	TIM_1MS_TESTER_COM,								// テスタ用電文受信用
	TIM_1MS_MODBUS_COM,								// Modbus通信用
	TIM_1MS_MODBUS_LED,								// Modbus通信エラーLED表示用
	RTC_LOOP_TIMER,									// RTCループ用
	RTC_INIT_TIMER,									// RTC起動待機用
	D_TIM_1MS_ETR_COM_99, 							// 事故情報通報タイムアウト用
	D_TIM_1MS_INTER_COM,							// 内部通信用
	D_TIM_1MS_INTER_COM_REV,						// 内部通信用(割込み用)
	D_TIM_1MS_ERROR_DISP,							// 異常表示用(内部通信にて受信が１分間無しを監視)
	D_TIM_1MS_DISP_BLNK,							// 表示点滅用
	D_TIM_1MS_SW_WAIT,								// スイッチ入力用
	D_TIM_1MS_LED_BACK,								// バックライト用
	D_TIM_1MS_EEPROM_CNT,							// FRAM制御用
//	D_TIM_1MS_PORT_IN,								// ポート入力用
	D_TIM_1MS_LCD_TX,								// LCDドライバ送信用
	D_TIM_1MS_NOW_SETTING,							// "Now Setting"画面表示用
	D_TIM_1MS_NOW_TEST,								// "Now Test"画面表示用
	D_TIM_1MS_LCD_RESET,							// "LCD Reset用
	TOTAL_TIM_1MS									// 1ms毎タイマ数
													// 初期値：TIM_1MS_ERROR_DISP=60,000と
													//		   D_TIM_1MS_ERROR_DISP=60,000以外0													
};

#define		TIME_UP						((ushort)0)			// タイムアップ
#define		COM_ERROR_TIME_VALUE		((ushort)60000)		// 異常表示用タイマー値(1分)
#define		COM_TESTER_TIME_VALUE		((ushort)6000)		// テスタモードタイマー値(6秒)

//	1ms毎タイマ
#define		COM_LCD_TX_TIME_VALUE		((ushort)50)		// LCDドライバ送信タイムアウト値(50ms)
#define		COM_NOW_SETTING_DSP			((ushort)3000)		// "Now Setting"表示時間
#define		COM_NOW_TEST_DSP			((ushort)6000)		// "Now Test"表示時間

// ------------------------------------------------------------------
// (3)エラー情報					err_status
// ------------------------------------------------------------------
// ------------------------------------------------------------------
// (4)前回エラー情報				err_status_bef
// ------------------------------------------------------------------
//#define	ERR_INF_UART0				((ushort)0x0002)	// UART0エラー
#define			ERR_INF_UART			((ushort)0x0002)	// UARTエラー
#define			ERR_INF_ALARM			((ushort)0x0020)	// 事故情報エラー
#define			ERR_INF_WREEP			((ushort)0x0040)	// FRAM書込みエラー
#define			ERR_INF_RDEEP			((ushort)0x0080)	// FRAM読出しエラー
//@ [-61] 2014-10-23 追加 (奥野）start
#define			ERR_INF_RTC				((ushort)0x0100)	// 時計ICエラー
//@ [-61] 2014-10-23 追加 (奥野）end

// ------------------------------------------------------------------
// (5)LCD設定値						lcd_set
// ------------------------------------------------------------------
enum {								// 調整値（コントラスト／輝度）
	SET_LCD_ADJ1 =0x00,				// 調整値1
	SET_LCD_ADJ2,					// 調整値2
	SET_LCD_ADJ3,					// 調整値3
	SET_LCD_ADJ4,					// 調整値4
	SET_LCD_ADJ5					// 調整値5
};

enum {								// 表示方向設定値
//@ [-11] 2014-10-03 変更(三並) start
//@	SET_LCD_LENG =0x00,				// 縦方向
//@	SET_LCD_CORSS1,					// 横方向1
//@	SET_LCD_CORSS2					// 横方向2
	SET_LCD_CORSS=0x00,				// 横方向  (縦方向表示)
	SET_LCD_LENG ,					// 縦方向1 (横方向表示2)
	SET_LCD_LENG2					// 縦方向2 (横方向表示1)
//@ [-11] 2014-10-03 変更(三並) end
};

enum {								// バックライト点灯方式
	SET_LCD_BK_AUTO =0x00,			// 自動
	SET_LCD_BK_ON,					// 点灯
	SET_LCD_BK_OFF					// 消灯
};
//@ [D033] 2016-07-19 追加(三並) start
enum {								// 警報バックライト設定
	SET_LCD_ALBL_LIGHT = 0x00,		// 点灯
	SET_LCD_ALBL_BLINK				// 点滅
};
//@ [D033] 2016-07-19 追加(三並) end

enum {								// In/Ir表示切替設定
	SET_LCD_IN_DSP =0x00,			// "In"表示
	SET_LCD_IR_DSP,					// "Ir"表示
};

//@ [-10] 2014-10-23 追加(三並) start
///ISEL用ビット情報
#define		SET_ISEL_I_STS				((ushort)0x0001)	// 電流表示有無
#define		SET_ISEL_V_STS				((ushort)0x0002)	// 電圧表示有無
#define		SET_ISEL_P_STS				((ushort)0x0004)	// 電力表示有無
#define		SET_ISEL_Q_STS				((ushort)0x0008)	// 無効電力表示有無
#define		SET_ISEL_EP_STS				((ushort)0x0010)	// 電力量表示有無
#define		SET_ISEL_EPREG_STS			((ushort)0x0020)	// 電力量(回生)表示有無
#define		SET_ISEL_EQ_STS				((ushort)0x0040)	// 無効電力量表示有無
#define		SET_ISEL_PF_STS				((ushort)0x0080)	// 力率表示有無
#define		SET_ISEL_HZ_STS				((ushort)0x0100)	// 周波数表示有無
#define		SET_ISEL_HI_STS				((ushort)0x0200)	// 高調波表示有無
#define		SET_ISEL_HP_STS				((ushort)0x0400)	// 高調波含有率表示有無
#define		SET_ISEL_IG_STS				((ushort)0x0800)	// 漏洩電流表示有無
//@ [D026-1] 2016-07-15 変更(三並)start
//@#define		SET_ISEL_TPAL_STS			((ushort)0x1000)	// トリップアラーム表示有無
//@#define		SET_ISEL_FREE_STS			((ushort)0x0000)	// FREE画面表示有無
#define		SET_ISEL_TPAL_STS			((ushort)0x0000)	// トリップアラーム表示有無
#define		SET_ISEL_FREE_STS			((ushort)0x1000)	// FREE画面表示有無
//@ [D026-1] 2016-07-15 変更(三並)end

//@ [D027] 2016-07-05 変更(香川)start
//@#define		SET_ISEL_SEQ_STS			((ushort)0x0000)	// 検相画面表示有無
//@#define		SET_ISEL_DEFAULT			((ushort)0x1FFF)	// デフォルト(ALL表示有)
#define		SET_ISEL_SEQ_STS			((ushort)0x2000)	// 検相画面表示有無
#define		SET_ISEL_DEFAULT			((ushort)0x3FFF)	// デフォルト(ALL表示有)
//@ [D027] 2016-07-05 変更(香川)end

///FSEL用定義値
////ページ定義
enum {
	SET_DSP_FREE_14PL = 0,			// 1/4P_L
	SET_DSP_FREE_14PR,				// 1/4P_R
	SET_DSP_FREE_24PL,				// 2/4P_L
	SET_DSP_FREE_24PR,				// 2/4P_R
	SET_DSP_FREE_34PL,				// 3/4P_L
	SET_DSP_FREE_34PR,				// 3/4P_R
	SET_DSP_FREE_44PL,				// 4/4P_L
	SET_DSP_FREE_44PR,				// 4/4P_R
	SET_DSP_FREE_PAGE_MAX			// MAX
};
////設定種別定義
enum {
	SET_FREE_ITEM = 0,			// ITEM
	SET_FREE_PHASE,				// PHASE
	SET_FREE_VALUE,				// VALUE
	SET_FREE_SET_MAX			// MAX
};
//ITEM設定情報
enum {
	SET_FREE_NOTHING = 0,		// 設定無
	SET_FREE_ITEM_A,			// A
	SET_FREE_ITEM_V,			// V
	SET_FREE_ITEM_W,			// W
	SET_FREE_ITEM_VAR,			// var
	SET_FREE_ITEM_EP,			// Wh
	SET_FREE_ITEM_EPREG,		// REG_Wh
	SET_FREE_ITEM_EQ,			// varh
	SET_FREE_ITEM_PF,			// PF
	SET_FREE_ITEM_HZ,			// HZ
	SET_FREE_ITEM_HI_A,			// HI(A)
	SET_FREE_ITEM_HI_P,			// HI(%)
	SET_FREE_ITEM_IO,			// Ig
	SET_FREE_ITEM_MAX			// MAX
};
//PHASE,VALUEは最大値のみここに定義
#define		SET_FREE_PHASE_MAX	(7)		//PHASE MAX値
#define		SET_FREE_VALUE_MAX	(25)	//VALUE MAX値
//@ [-10] 2014-10-23 変更(三並) end


// ------------------------------------------------------------------
// (6)スイッチデータ				sw_data
// ------------------------------------------------------------------
// ------------------------------------------------------------------
// (7)スイッチ押下時間(秒)			sw_time
// ------------------------------------------------------------------


// ------------------------------------------------------------------
// (8)リクエスト情報				req_inf
// ------------------------------------------------------------------
enum {						//	リクエスト詳細(FRAM読書き項目)
	EEP_LCD_SET = 0x00,		// LCD設定値
	EEP_LCD_BR,				// LED輝度調整値
	EEP_DISPSTS,			// 表示状態記憶値
	EEP_ERROR_INFO,			// エラー情報
//@ [-11] 2014-10-23 追加(三並) start
	EEP_ITEM_SET,			// ITEM表示有無設定状態記憶値
	EEP_FREE_SET1P,			// FREE画面登録内容記憶(1ページ)
	EEP_FREE_SET2P,			// FREE画面登録内容記憶(2ページ)
	EEP_FREE_SET3P,			// FREE画面登録内容記憶(3ページ)
	EEP_FREE_SET4P,			// FREE画面登録内容記憶(4ページ)
//@ [-11] 2014-10-23 追加(三並) end
	EEP_ALL_PAGE,			// 全領域
	EEP_ORDER_AREA,			// 指定領域
	REQ_EEP_TOTAL			// 合計数
};

// ------------------------------------------------------------------
// (9)信号監視情報					sig_inf
// ------------------------------------------------------------------
enum {								//	停電状態
	TEISTS_TUDEN = 0x00,			// 通電
	TEISTS_TEIDEN					// 停電
};

// ------------------------------------------------------------------
// (10)LCDドライバ送信情報				lcd_drv_inf
// ------------------------------------------------------------------
// 送信ステータス	※(12)内部通信情報と同じ

// ------------------------------------------------------------------
// (11)試験情報							test_inf
// ------------------------------------------------------------------
enum {								//	LCD表示パターン
	LCD_DISP_PATTERN_NON = 0x00,	// 表示パターンなし 
	LCD_DISP_PATTERN_1,				// パターン１表示 
//@ [-10] 2014-10-22 変更(三並) start
//@	LCD_DISP_PATTERN_2				// パターン１表示 
	LCD_DISP_PATTERN_2,				// パターン2表示 
	LCD_DISP_PATTERN_3,				// パターン3表示 (全黒表示)
	LCD_DISP_PATTERN_4,				// パターン4表示 (全白表示、バックライト白)
	LCD_DISP_PATTERN_5,				// パターン5表示 (全白表示、バックライト赤)
	LCD_DISP_MENU					// メニュー表示 
//@ [-10] 2014-10-22 変更(三並) end
};

// ------------------------------------------------------------------
// (12)エラー情報カウンタ				err_cnt
// ------------------------------------------------------------------

// ------------------------------------------------------------------
// (13)デモモード情報					demo_inf
// ------------------------------------------------------------------
enum {								// 表示画面
	DEMODSP_NONE = 0x00,			// デモ画面非表示
	DEMODSP_TRANSIT,				// デモモード移行許可画面
	DEMODSP_MENU,					// デモモードメニュー画面
	DEMODSP_ST_END					// デモモード開始/終了許可画面
};

enum {								// メニュー画面項目＆送信モード
	DEMO_SELECT_MODE0 = 0x00,		// デモモード0開始
	DEMO_SELECT_MODE1,				// デモモード1開始
	DEMO_SELECT_DEMOEND				// デモモード終了
};

enum {								//	通信状態
	DEMOCOM_NONE = 0x00,			// 通信なし
	DEMOCOM_ID1_TURN1,				// ID1送信待ち(1回目)
	DEMOCOM_ID2_TURN1,				// ID2送信待ち(1回目)
	DEMOCOM_ID3_TURN1,				// ID3送信待ち(1回目)
	DEMOCOM_MODE_TURN1,				// モード送信待ち(1回目)
	DEMOCOM_ID1_TURN2,				// ID1送信待ち(2回目)
	DEMOCOM_ID2_TURN2,				// ID2送信待ち(2回目)
	DEMOCOM_ID3_TURN2,				// ID3送信待ち(2回目)
	DEMOCOM_MODE_TURN2				// モード送信待ち(2回目)
};

// ------------------------------------------------------------------
// (14) I2C制御情報						I2C_CTL_INF		i2c_ctl_inf
// ------------------------------------------------------------------
//アドレス送信フラグ(addtxend)
#define		EEP_CTL_INF_NOADR			(0)					// アドレス送信フラグ：未送信
#define		EEP_CTL_INF_SNDADR			(1)					// アドレス送信フラグ：送信済み

//アドレス種別(addsel)
#define		EEP_CTL_INF_WRADD			(0)					// アドレス種別：書込み
#define		EEP_CTL_INF_RDADD			(1)					// アドレス種別：読出し

// EEPROM書込み状態（2線式用） 
#define		EEP_WR_IDLE					((ushort)0)								// アイドル
#define		EEP_WR_WRITING				((ushort)(EEP_WR_IDLE+1))				// 書込み送信終了待ち
#define		EEP_WR_STOP					((ushort)(EEP_WR_WRITING+1))			// ｽﾄｯﾌﾟｺﾝﾃﾞｨｼｮﾝ待ち送信終了待ち
#define		EEP_WR_WR_WAIT				((ushort)(EEP_WR_STOP+1))				// 書込み完了待ち
#define		EEP_WR_ERROR				((ushort)(EEP_WR_WR_WAIT+1))			// EEPROMｴﾗｰ処理
#define		EEP_WR_MAX					((ushort)(EEP_WR_ERROR+1))				// enum最大数(処理完了)

// メイン処理データ(書込みステータス)
#define		EEP_MAIN_WR_IDLE			((uchar)0)								// アイドル
#define		EEP_MAIN_WR_WRITING			((uchar)(EEP_MAIN_WR_IDLE+1))			// 書込み送信完了待ち
#define		EEP_MAIN_WR_STOP			((uchar)(EEP_MAIN_WR_WRITING+1))		// ｽﾄｯﾌﾟｺﾝﾃﾞｨｼｮﾝ送信完了待ち
#define		EEP_MAIN_WR_WR_WAIT			((uchar)(EEP_MAIN_WR_STOP+1))			// EEPROM書込み完了待ち
#define		EEP_MAIN_WR_ERROR_WAIT		((uchar)(EEP_MAIN_WR_WR_WAIT+1))		// ｴﾗｰ処理完了待ち
#define		EEP_MAIN_WR_MAX				((uchar)(EEP_MAIN_WR_ERROR_WAIT+1))		// enum最大数(処理完了)

// メイン処理データ(書込み結果、読出し結果)
#define		EEP_MAIN_RESULT_CONT		((uchar)0)								// 未完了
#define		EEP_MAIN_RESULT_END			((uchar)(EEP_MAIN_RESULT_CONT+1))		// 正常完了
#define		EEP_MAIN_RESULT_ERROR		((uchar)(EEP_MAIN_RESULT_END+1))		// エラー

// メイン処理データ(読出しステータス)
#define		EEP_MAIN_RD_IDLE			((uchar)0)								// アイドル
#define		EEP_MAIN_RD_ADDR_WAIT		((uchar)(EEP_MAIN_RD_IDLE+1))			// アドレス送信完了待ち
#define		EEP_MAIN_RD_RD_WAIT			((uchar)(EEP_MAIN_RD_ADDR_WAIT+1))		// EEPROM読出し完了待ち
#define		EEP_MAIN_RD_STOP			((uchar)(EEP_MAIN_RD_RD_WAIT+1))		// ｽﾄｯﾌﾟｺﾝﾃﾞｨｼｮﾝ送信完了待ち
#define		EEP_MAIN_RD_ERROR_WAIT		((uchar)(EEP_MAIN_RD_STOP+1))			// ｴﾗｰ処理完了待ち
#define		EEP_MAIN_RD_MAX				((uchar)(EEP_MAIN_RD_ERROR_WAIT+1))		// enum最大数(処理完了)

//@ [-11] 2014-10-27 変更(三並) start
//@ //送信バッファ数
//@ #define		MES_TXBUFF					(32+1)				// 送信バッファ数
//@ //受信バッファ数
//@ #define		MES_RXBUFF					(32+1)				// 受信バッファ数
//送信バッファ数
#define		MES_TXBUFF					(72+1)				// 送信バッファ数
//受信バッファ数
#define		MES_RXBUFF					(72+1)				// 受信バッファ数
//@ [-11] 2014-10-27 変更(三並) end

// ------------------------------------------------------------------
// (15)時計データ(time_inf)
// ------------------------------------------------------------------
enum {								// 日付データ
	TIMEINF_YY = 0x00,				// 年
	TIMEINF_MM,						// 月
	TIMEINF_DD,						// 日
	TIMEINF_hh,						// 時
	TIMEINF_mm,						// 分
	TIMEINF_ss,						// 秒
	TIMEINF_ITEM					// 項目数
};


// ------------------------------------------------------------------
// (18)表示状態						dispsts
// ------------------------------------------------------------------
enum {						//  計測値種別番号
//@ [-10] 2014-10-10 変更(三並) start
//@	DISP_I_EP = 0,			//  電力量/複合
//@	DISP_I,					//  電流
//@	DISP_IG,				//  漏洩電流
//@	DISP_V,					//  電圧
//@	DISP_P,					//  電力
//@	DISP_Q,					//  無効電力
//@	DISP_PF,				//  力率
//@	DISP_HZ,				//  周波数
//@	DISP_HI_1,				//  高調波電流（実効値）
//@	DISP_HI_2,				//  高調波電流（含有率）
//@	DISP_HI_MAX,			//  高調波電流（最大値）
//@	DISP_HI_DEMD,			//  高調波電流（デマンド値）
//@	DISP_EQ,				//  無効電力量
	DISP_I = 0,				//  電流
	DISP_V,					//  電圧
	DISP_P,					//  電力
	DISP_Q,					//  無効電力
	DISP_I_EP,				//  電力量(消費)
	DISP_EPREG,				//  電力量(回生)
	DISP_EQ,				//  無効電力量
	DISP_PF,				//  力率
	DISP_HZ,				//  周波数
	DISP_HI_1,				//  高調波電流（実効値）
	DISP_HI_MAX,			//  高調波電流（最大値）
	DISP_HI_DEMD,			//  高調波電流（デマンド値）
	DISP_HI_2,				//  高調波電流（含有率）
	DISP_IG,				//  漏洩電流
//@ [D025] 2016-06-09 変更(香川)start
//@	DISP_FREE,				//  free画面
	DISP_FREE_1,			//  free1画面
	DISP_FREE_2,			//  free2画面
	DISP_FREE_3,			//  free3画面
	DISP_FREE_4,			//  free4画面
//@ [D025] 2016-06-09 変更(香川)end
	DISP_TRIP,				//  トリップ画面
	DISP_AL,				//  アラーム画面
	DISP_SEQ,				//  検相画面
	DISP_ITEMSEL,			//  ITEMセレクト
	DISP_PHASESEL,			//  PHASEセレクト
	DISP_VALUESEL,			//  VALUEセレクト
//@ [-10] 2014-10-10 変更(三並) end
	DISP_SET_NUM			//  計測値種別番号設定数
};

enum {						//  メニュー番号
//@ [-10] 2014-09-30 変更(三並) start
//@	MENU1_METER	= 0,		//  計測値表示
//@	MENU1_PROECT,			//  保護特性
//@	MENU1_TR_AL,			//  事故／警報情報
//@	MENU1_RESET,			//  リセット
//@	MENU1_SET				//  設定
	MENU1_METER	= 0,		//  計測値表示
	MENU1_PROECT,			//  保護特性
	MENU1_SET,				//  設定
	MENU1_RESET,			//  リセット
	MENU1_ERASE,			//  イレース
	MENU1_INFO,				//  インフォメーション
	MENU1_TR_AL				//  事故／警報情報(特殊処理なので残す)
//@ [-10] 2014-09-30 変更(三並) end
};


enum {						//  計測値表示以外（事故/警報情報）
	LCD_TR_AL_NON	= 0,	//  なし
	LCD_TR_AL_TRIP,			//  事故情報表示
	LCD_TR_AL_ALARM			//  警報情報表示
};

// ------------------------------------------------------------------
// (19)表示制御						dispcnt
// ------------------------------------------------------------------
#define		DISP_MODE_INSIDE			((uchar)0)			// 本体表示（パルスカット内表示）
#define		DISP_MODE_OUTSIDE			((uchar)1)			// 大形表示（外部表示）

//@[B010] 2015-02-25 壬生(追加) start
enum {						//  メーカー種別
	DISP_MAKER_CI	= 0,	//  Unicorn製
	DISP_MAKER_NS,			//  日本精機製
	DISP_MAKER_MAX			//  最大メーカー数
};
//@[B010] 2015-02-25 壬生(追加) end

// ------------------------------------------------------------------
// (31)計測値データ					meter
// ------------------------------------------------------------------
// ------------------------------------------------------------------
// (41)計測値データ					d_meter
// ------------------------------------------------------------------


// ------------------------------------------------------------------
// (32)設定値モニタデータ			set_mon
// ------------------------------------------------------------------
// ------------------------------------------------------------------
// (42)設定値モニタデータ			d_set_mon
// ------------------------------------------------------------------
enum {							//	遮断器種別
	NF =0x00,					// NF
	NV,							// NV
	NFZ							// NF-Z
};


enum {							//	極数
	POLE_3 =0x00,				// 3極
	POLE_4						// 4極
};


enum {							//	用途別種別
	NORMAL =0x00,				// 標準品
	MDU_BRKR,					// MDUブレーカ(M)
	YOUSETU,					// 溶接機用(W)
	TAN_3,						// 単３中欠(N)
	LEAK_DISP,					// 漏洩電流表示付(L)
	CHIRAKU,					// 地絡方向検出(IGR)
	USETYPE_RESERVE1,			// 予約
	USETYPE_RESERVE2			// 予約
};


enum {							//	CT定格電流(アンペアフレームも同様)
	CT_RATIO_NONE =0x00,		// 250A(サーマルの場合)
	CT_RATIO_32A,				// 32A
	CT_RATIO_63A,				// 63A
	CT_RATIO_100A,				// 100A
	CT_RATIO_125A,				// 125A
	CT_RATIO_160A,				// 160A
	CT_RATIO_225A,				// 225A
	CT_RATIO_250A,				// 250A
	CT_RATIO_400A,				// 400A
	CT_RATIO_600A,				// 600A
	CT_RATIO_630A,				// 630A
	CT_RATIO_800A,				// 800A
	CT_RATIO_1000A,				// 1000A
	CT_RATIO_1200A,				// 1200A
	CT_RATIO_1250A,				// 1250A
	CT_RATIO_1600A,				// 1600A
	CT_SET_NUM					// CT定格電流設定数
};


enum {							// 最大定格感度電流
	SENSE_NONE =0x00,			// 30mA(漏電なしの場合)
	SENSE_30MA,					// 30mA
	SENSE_50MA,					// 50mA
	SENSE_500MA,				// 500mA
	SENSE_1000MA,				// 1000mA
	SENSE_SET_NUM				// 最大定格感度電流設定数
};

// 警報保持方式
#define		AUTO_RESET			((ushort)0x0000)			// 自動リセット
#define		SELF_HOLD			((ushort)0x0001)			// 警報保持

enum {							// デマンド時限
	DM_TM_0S =0x00,				// 0秒
	DM_TM_10S,					// 10秒
	DM_TM_20S,					// 20秒
	DM_TM_30S,					// 30秒
	DM_TM_40S,					// 40秒
	DM_TM_50S,					// 50秒
	DM_TM_60S,					// 60秒		／ 1分
	DM_TM_120S,					// 120秒	／ 2分
	DM_TM_180S,					// 180秒	／ 3分
	DM_TM_240S,					// 240秒	／ 4分
	DM_TM_300S,					// 300秒	／ 5分
	DM_TM_360S,					// 360秒	／ 6分
	DM_TM_420S,					// 420秒	／ 7分
	DM_TM_480S,					// 480秒	／ 8分
	DM_TM_540S,					// 540秒	／ 9分
	DM_TM_600S,					// 600秒	／ 10分
	DM_TM_660S,					// 660秒	／ 11分
	DM_TM_720S,					// 720秒	／ 12分
	DM_TM_780S,					// 780秒	／ 13分
	DM_TM_840S,					// 840秒	／ 14分
	DM_TM_900S,					// 900秒	／ 15分
	DM_TM_1200S,				// 1200秒	／ 20分
	DM_TM_1500S,				// 1500秒	／ 25分
	DM_TM_1800S,				// 1800秒	／ 30分
	DM_SET_NUM					// デマンド時限設定数
};

// 上下限通報監視要否
#define		CHK_ALARM_ON				((ushort)0x4000)			// 要
#define		CHK_ALARM_OFF				((ushort)0x670f)			// 否

// B/NET接続有無設定値
#define		BNET_CONNECT_NON			((ushort)0x4000)			// 接続無し
#define		BNET_CONNECT_ON				((ushort)0x4001)			// 接続有り

// 上限値警報・下限値警報マスク
#define		MASK_OVER_UPLIMIT			((ushort)0x0001)			// 上限値オーバー通報マスク
#define		MASK_RETURN_UPLIMIT			((ushort)0x0002)			// 上限値復帰通報マスク
#define		MASK_OVER_DOWNLIMIT			((ushort)0x0004)			// 下限値オーバー通報マスク
#define		MASK_RETURN_DOWNLIMIT		((ushort)0x0008)			// 下限値復帰通報マスク

#define		MASK_OVERRETURN_UPLIMIT		(MASK_OVER_UPLIMIT   | MASK_RETURN_UPLIMIT)		// 上限値オーバー・復帰通報マスク
#define		MASK_OVERRETURN_DOWNLIMIT	(MASK_OVER_DOWNLIMIT | MASK_RETURN_DOWNLIMIT)	// 下限値オーバー・復帰通報マスク

enum {							// 設定値モニタ
	PHASE_1P2W	=	0,			// 1P2W
	PHASE_1P3W,					// 1P3W
	PHASE_3P3W,					// 3P3W
	PHASE_3P4W,					// 3P4W
	PHASE_NUM					// 相線式数
};

// ------------------------------------------------------------------
// (33)事故情報データ				trip_inf
// ------------------------------------------------------------------
// ------------------------------------------------------------------
// (43)事故情報データ				d_trip_inf
// ------------------------------------------------------------------
// 以下以外「(4)設定値モニタデータ」を参照
// 事故原因
#define		FACT_INST					(0x00)		// INST
#define		FACT_STD					(0x01)		// STD
#define		FACT_GFR					(0x02)		// 地絡
#define		FACT_LTD					(0x03)		// LTD
#define		FACT_ER						(0x04)		// 漏電
#define		FACT_OPPH					(0x05)		// 欠相
#define		FACT_TIME					(0x06)		// タイマ
#define		FACT_IGR					(0x07)		// IGR

// ------------------------------------------------------------------
// (34)警報情報データ				alarm_inf
// ------------------------------------------------------------------
// ------------------------------------------------------------------
// (44)警報情報データ				d_alarm_inf
// ------------------------------------------------------------------
// 警報データ（配列番号）
#define		ETR_ALARM_D1				(0)			// 警報データ１
#define		ETR_ALARM_D2				(1)			// 警報データ２
#define		ETR_ALARM_D3				(2)			// 警報データ３

//	警報データ１
#define		ALARM_PAL1					((ushort)0x0010)	// PAL1(プレアラーム1)
#define		ALARM_PAL2					((ushort)0x0020)	// PAL2(プレアラーム2)
#define		ALARM_OVER					((ushort)0x0080)	// OVER(過電流警報)
#define		ALARM_EPAL					((ushort)0x0100)	// EPAL(漏電プレアラーム)
#define		ALARM_ECA					((ushort)0x0200)	// ECA(漏電アラーム)
#define		ALARM_I_DEMAND				((ushort)0x0800)	// 電流デマンドアラーム
#define		ALARM_I_NOT_BALANCE			((ushort)0x1000)	// 電流不平衡アラーム
#define		ALARM_I_CUT					((ushort)0x2000)	// 電流欠相アラーム
#define		ALARM_TEMP					((ushort)0x8000)	// 温度アラーム

//	警報データ２
#define		ALARM_INST					((ushort)0x0001)	// INST(瞬時動作)
#define		ALARM_STD					((ushort)0x0002)	// STD(短限時動作)
#define		ALARM_GFR					((ushort)0x0004)	// GFR(地絡動作)
#define		ALARM_LTD					((ushort)0x0008)	// LTD(長限時動作)
#define		ALARM_EAL					((ushort)0x0010)	// EAL(漏電動作)
#define		ALARM_ILAL					((ushort)0x0020)	// 欠相トリップ
#define		ALARM_TIMER					((ushort)0x0040)	// タイマー動作
#define		ALARM_IGR					((ushort)0x0080)	// IGRトリップ

//	警報データ３
#define		ALARM_AX					((ushort)0x0001)	// AX
#define		ALARM_AL					((ushort)0x0002)	// AL
#define		ALARM_NEUTRAL_CUT			((ushort)0x0008)	// 中性線欠相アラーム
#define		ALARM_IDM_UPPER				((ushort)0x0100)	// 電流デマンド上限警報
#define		ALARM_IDM_LOWER				((ushort)0x0200)	// 電流デマンド下限警報

// ------------------------------------------------------------------
// (35)内部通信情報(in_com_inf)
// ------------------------------------------------------------------
// ------------------------------------------------------------------
// (45)内部通信情報(d_in_com_inf)
// ------------------------------------------------------------------
//送信バッファ数
#define		IN_TXBUFF					(218)				// 送信バッファ数
//受信バッファ数
#define		IN_RXBUFF					(66)				// 受信バッファ数


enum {						// 送信ステータス
	TX_IDLE =0x00,			// アイドル
	TX_WAIT_END				// 送信終了待ち
};


enum {						// 受信ステータス
	RX_IDLE =0x00,			// 未受信 (ヘッダ待ち)
	RX_FT,					// フォーマット受信待ち
	RX_DLEN,				// データ長受信待ち
	RX_CMND,				// コマンド受信待ち
	RX_DATA,				// データ受信待ち
	RX_CSUM,				// チェックＳＵＭ受信待ち
	RX_FOOTER				// フッタ受信待ち
};

	
enum {						// 受信フレーム解析ステータス
	RX_ANA_IDLE =0x00,		// アイドル
	RX_ANA_NML,				// 通常リプライフレーム解析中
	RX_ANA_ALM				// 事故情報通報フレーム解析中
};

// 初期通信状態
#define		INI_COM_ATTR				((uchar)0x01)		// 属性交信受信
#define		INI_COM_ETR_SET				((uchar)0x02)		// 設定データ（ETR）通報受信
#define		INI_COM_MDU_SET				((uchar)0x04)		// 設定データ（MDU）通報受信
#define		INI_COM_MDU_METER			((uchar)0x08)		// 計測データ（MDU現在値）通報受信
#define		INI_COM_MDU_METER_MAX		((uchar)0x10)		// 計測データ（MDU最大値）通報受信
#define		INI_COM_ETR_METER			((uchar)0x20)		// 計測データ（ETR）通報受信

#define		INI_COM_MDU_END				((uchar)0x1F)		// MDUの初期通信完了状態
#define		INI_COM_ETR_END				((uchar)0x23)		// ETRの初期通信完了状態

// 送信元情報（親局）
#define		SA_ETR						((uchar)0x01)		// ETR
#define		SA_MDU						((uchar)0x02)		// MDU
#define		SA_NV						((uchar)0x03)		// NV
#define		SA_S_TES					((uchar)0xa1)		// 簡易テスタ
#define		SA_TES						((uchar)0xa2)		// テスタ
#define		SA_PC						((uchar)0xee)		// PC
#define		SA_ALL						((uchar)0xff)		// 通報
#define		SA_MDU_M					((uchar)0x11)		// MDUメイン

// 送信先情報
#define		DA_DIS_OUTSIDE				((uchar)0x52)		// 大形表示（外部表示）
#define		DA_DIS						((uchar)0x51)		// パネルカット内表示
#define		DA_MDU_M					((uchar)0x11)		// MDUメイン
#define		DA_ALL						((uchar)0xff)		// 一括

// ------------------------------------------------------------------
// (36)設定要求						set_req
// ------------------------------------------------------------------
// ------------------------------------------------------------------
// (37)設定要求						set_req_buff
// ------------------------------------------------------------------
// ------------------------------------------------------------------
// (46)設定要求						d_set_req
// ------------------------------------------------------------------
//●設定値(MDU)

enum {									//	変更要求データ
	SET_MDU_REQ_MDU1 =0x00,				// 変更要求データMDU1
	SET_MDU_REQ_MDU2,					// 変更要求データMDU2
	SET_MDU_REQ_MDU3					// 変更要求データMDU3
};

// 変更要求データMDU1
#define		SET_MDU1_PHASE				((ushort)0x0001)	// 相線式
#define		SET_MDU1_SET_PHASE			((ushort)0x0002)	// 相切替設定値
#define		SET_MDU1_ALARM				((ushort)0x0004)	// 警報保持方式
#define		SET_MDU1_DM					((ushort)0x0008)	// デマンド時限
#define		SET_MDU1_AL_HI_IDM			((ushort)0x0010)	// 電流デマンド上限警報設定値
#define		SET_MDU1_AL_LOW_IDM			((ushort)0x0020)	// 電流デマンド下限警報設定値
#define		SET_MDU1_CHK_ALARM			((ushort)0x0040)	// 上下限通報監視要否
#define		SET_MDU1_MASK_ALARM			((ushort)0x0080)	// 上限値警報・下限値警報マスク
#define		SET_MDU1_PULSE				((ushort)0x0100)	// パルス単位
#define		SET_MDU1_BNET				((ushort)0x0200)	// B/NET接続有無設定

// デモモード用ビット設定
#define		SET_MDU1_DEMOBIT_CLRMASK	((ushort)0x0FFF)	// デモモード用ビットクリアマスク
#define		SET_MDU1_DEMOBIT_MASK		((ushort)0xF000)	// b15,14,13,12の判定用マスク
#define		SET_MDU1_DEMOBIT_ID1		((ushort)0x1000)	// ID1					(b15,14,13,12=0001b)
#define		SET_MDU1_DEMOBIT_ID2		((ushort)0x2000)	// ID2					(b15,14,13,12=0010b)
#define		SET_MDU1_DEMOBIT_ID3		((ushort)0x3000)	// ID3					(b15,14,13,12=0011b)
#define		SET_MDU1_DEMOBIT_MODE0		((ushort)0x4000)	// デモモード0開始許可	(b15,14,13,12=0100b)
#define		SET_MDU1_DEMOBIT_MODE1		((ushort)0x8000)	// デモモード1開始許可	(b15,14,13,12=1000b)
#define		SET_MDU1_DEMOBIT_DEMOEND	((ushort)0xF000)	// デモモード終了許可	(b15,14,13,12=1111b)

// 変更要求データMDU2
#define		SET_MDU2_16BIT_BR			((ushort)0x0001)	// 16ビットセット(遮断器本体)
#define		SET_MDU2_16BIT_RESET		((ushort)0x0002)	// 16ビットセット(警報・記憶リセット)
#define		SET_MDU2_LATCH				((ushort)0x0004)	// ラッチ／ラッチ＆クリア
#define		SET_MDU2_TIME				((ushort)0x0008)	// 現在時刻セット
#define		SET_MDU2_WH_DATA			((ushort)0x0010)	// 電力量セット
#define		SET_MDU2_VARH_DATA			((ushort)0x0020)	// 無効電力量セット
#define		SET_MDU2_REG_WH_DATA		((ushort)0x0040)	// 電力量(回生)セット

// 変更要求データMDU3
#define		SET_MDU3_RESET_NORM			((ushort)0x5555)	// 必要な処理を実行後リセット
#define		SET_MDU3_RESET_RAPID		((ushort)0xAAAA)	// 即時リセット


//●設定値(ETR)

enum {									//	変更要求データ
	SET_ETR_REQ_ETR3 =0x00,				// 変更要求データETR3
	SET_ETR_REQ_ETR4,					// 変更要求データETR4
	SET_ETR_REQ_ETR5					// 変更要求データETR5
};

// 変更要求データETR3
#define		SET_ETR3_PAL_SEL			((ushort)0x0001)	// プレアラーム設定情報
#define		SET_ETR3_IP1				((ushort)0x0002)	// PAL1ピックアップ電流
#define		SET_ETR3_IP1T				((ushort)0x0004)	// PAL1時限設定電流
#define		SET_ETR3_TP1				((ushort)0x0008)	// PAL1動作時間
#define		SET_ETR3_IP2				((ushort)0x0010)	// PAL2ピックアップ電流
#define		SET_ETR3_IP2T				((ushort)0x0020)	// PAL2時限設定電流
#define		SET_ETR3_TP2				((ushort)0x0040)	// PAL2動作時間

// 変更要求データETR4
#define		SET_ETR4_TRIP_SEL			((ushort)0x0001)	// 過電流引きはずし設定情報
#define		SET_ETR4_IS					((ushort)0x0002)	// STDピックアップ電流
#define		SET_ETR4_TS					((ushort)0x0004)	// STD動作時間
#define		SET_ETR4_IG					((ushort)0x0008)	// GFRピックアップ電流
#define		SET_ETR4_TG					((ushort)0x0010)	// GFR動作時間
#define		SET_ETR4_IT					((ushort)0x0020)	// LTD時限設定電流
#define		SET_ETR4_TL					((ushort)0x0040)	// LTD動作時間

// 変更要求データETR5
#define		SET_ETR5_AL_SEL				((ushort)0x0001)	// アラーム設定情報
#define		SET_ETR5_IDE				((ushort)0x0002)	// 電流デマンド設定値
#define		SET_ETR5_IDET				((ushort)0x0004)	// 電流デマンド時限設定
#define		SET_ETR5_IUB				((ushort)0x0008)	// 不平衡アラーム設定
#define		SET_ETR5_IUBT				((ushort)0x0010)	// 不平衡アラーム動作時間
#define		SET_ETR5_I_LAL				((ushort)0x0020)	// 欠相アラーム設定
#define		SET_ETR5_T_I_LAL			((ushort)0x0040)	// 欠相アラーム動作時間
#define		SET_ETR5_TAL				((ushort)0x0080)	// TALピックアップ温度
#define		SET_ETR5_TTAL				((ushort)0x0100)	// TAL動作時間
#define		SET_ETR5_EPAL				((ushort)0x0200)	// EPAL感度電流
#define		SET_ETR5_TEPAL				((ushort)0x0400)	// EPAL動作時間

// ------------------------------------------------------------------
// (**)LCD設定値データ範囲テーブル		eeprom_lcd_chk_tbl
// ------------------------------------------------------------------
//@ [D006] 2016-06-10 変更(正岡) start
//@#define		CHECK_TBL_MAX				(6)					// データテーブル数
//@ [D033] 2016-07-19 追加(三並) start
//@#define		CHECK_TBL_MAX				(7)					// データテーブル数
#define		CHECK_TBL_MAX				(8)					// データテーブル数
//@ [D033] 2016-07-19 追加(三並) end
//@ [D006] 2016-06-10 変更(正岡) end

enum {								// LCD設定値データ範囲テーブルインデックス
	USDATA_IDX_CONTRAST = 0,		// コントラスト調整値
	USDATA_IDX_DIRECTIN,			// 表示方向設定値
	USDATA_IDX_LCDBL,				// バックライト点灯方式設定
//@ [D006] 2016-06-10 変更(正岡) start
	USDATA_IDX_REV_BW,				// LCD反転表示設定値
//@ [D006] 2016-06-10 変更(正岡) end
	USDATA_IDX_BR_W,				// 白色LED輝度調整値
	USDATA_IDX_BR_R,				// 赤色LED輝度調整値
	USDATA_IDX_INIR					// In/Ir表示切替設定
//@ [D033] 2016-07-19 追加(三並) start
	,USDATA_IDX_ALBL				// 警報バックライト設定
//@ [D033] 2016-07-19 追加(三並) end
};

// ------------------------------------------------------------------
// (**)表示状態データ範囲テーブル		eeprom_disp_chk_tbl
// ------------------------------------------------------------------
// データテーブル数（CHECK_TBL_MAX） ※LCD設定値データ範囲テーブルと同じ


enum {								// 表示状態データ範囲テーブルインデックス
	UCDATA_IDX_MAIN_MENU,			// メインメニュー番号
	UCDATA_IDX_DISP_ON_OFF,			// 計測値表示有無
	UCDATA_IDX_METER_NUM,			// 計測値種別番号
	UCDATA_IDX_BTYPE,				// 遮断器種別
	UCDATA_IDX_POLE,				// 極数
	UCDATA_IDX_UTYPE				// 用途別種別
};

// ------------------------------------------------------------------
// (**)データ範囲テーブル				disp_status_chk
// ------------------------------------------------------------------

/********************************************************************/
/*		プログラム間共通データ 構造体typedef宣言					*/
/********************************************************************/
// ------------------------------------------------------------------
// (1) システム情報(sysinf)初期値：全て０
// ------------------------------------------------------------------
typedef	struct	_SYSINF {					// システム情報構造体
	uchar		com_type;					// 伝送タイプ(00:伝送無し/01:B/NET,02:CC-Link,03:Modbus,04:電力量パルス出力)
	uchar		mas_type;					// マスタ種別(0:MDU以外／1:MDU)
	uchar		alarm_type_in;				// 警報保持方式入力(0:自動リセット/1:自己保持)
	uchar		alres_req;					// 警報・事故消去要求(0:要求無し/1:要求有り)
	uchar		watch_err;					// 時計ICエラー(0:エラー無し/1:エラー有り)
	uchar		watch_ini;					// 時計IC初期化(0:未完了/1:完了)
	uchar		lop_flg;					// 停電状態(0:通電/1:停電)
	uchar		intcom_err;					// 内部通信異常(0:正常/1:異常)
	uchar		bnet_test;					// B/NET伝送機能試験(0:待機中/1:起動中)
	uchar		in_com_ini;					// 内部通信初期化(0:未完了/1:完了)
	uchar		trip_flg;					// 事故発生フラグ(0:未発生/1:発生)
	uchar		trip_flg_disp;				// 事故発生フラグ(表示器通信用)(0:未発生/1:発生)
	uchar		mskup_chg;					// 上限値警報マスク変更要求フラグ(0:要求無し/1:要求有り)
	uchar		mskdown_chg;				// 下限値警報マスク変更要求フラグ(0:要求無し/1:要求有り)
	uchar		test_mode;					// テストモード状態	
	uchar		reserve;					// 予備
}SYSINF;

// ------------------------------------------------------------------
// (2)タイマカウンタ(com_tim)初期値：TIM_1MS_ERROR_DISP=60,000以外0
// ------------------------------------------------------------------
typedef	struct	_COM_TIM {						//	タイマカウンタ構造体
		ushort		tim_1ms[TOTAL_TIM_1MS];		// 1ms毎タイマ
}COM_TIM;

// ------------------------------------------------------------------
// (5)LCD設定値						lcd_set
// ------------------------------------------------------------------
typedef struct	_LCD1{						// 設定データ構造体定義
	ushort		contrast;					// コントラスト調整値（0～4）
	ushort		directin;					// 表示方向（0～2）
	ushort		lcdbl;						// バックライト点灯方式（0～2）
//@ [D006] 2016-06-09 変更(正岡) start
//@ ushort		reserve;					// 予備
	ushort		rev_bw;						// LCD反転表示設定値（0～1）
//@ [D006] 2016-06-09 変更(正岡) end	
}LCD1;
	
typedef struct	_LCD2{						// 設定データ構造体定義
	ushort		br_w;						// 白色LED輝度調整値（1～7）	※FRAM保存対象
	ushort		br_r;						// 赤色LED輝度調整値（1～7）	※FRAM保存対象
//@ [D033] 2016-07-19 変更(三並) start
//@	ushort		r_setflg;					// 赤色LED設定用フラグ			
//@	ushort		InIr_chg;					// In/Ir表示切替設定			
	ushort		al_bl;						// 警報バックライト設定(0～1)	※FRAM保存対象
	ushort		InIr_chg;					// In/Ir表示切替設定			※FRAM保存対象
	ushort		r_setflg;					// 赤色LED設定用フラグ			※FRAM保存非対象
//@ [D033] 2016-07-19 変更(三並) end
}LCD2;
//@ [-11] 2014-10-23 追加(三並) start
typedef struct	_LCD3{						// ISELFSEL設定データ構造体定義
	uchar		meter_free_sel[SET_DSP_FREE_PAGE_MAX][SET_FREE_SET_MAX];		// FSEL(FREE画面登録)
	ushort		meter_view;														// ISEL(計測値種別毎表示ON/OFF)
}LCD3;
//@ [-11] 2014-10-23 追加(三並) end

typedef struct	_LCDSET{					// LCD設定値構造体定義
	LCD1		lcd1;						// 設定データ
	LCD2		lcd2;						// 輝度調整値
//@ [-11] 2014-10-23 追加(三並) start
	LCD3		lcd3;						// ISELFSEL設定値
//@ [-11] 2014-10-23 追加(三並) end
}LCD_SET;

// ------------------------------------------------------------------
// (8)リクエスト情報				req_inf
// ------------------------------------------------------------------
typedef	struct	_REQUEST {					// リクエスト構造体
	uchar		eeprom_read;				// FRAM読込み要求
	uchar		eeprom_write;				// FRAM書込み要求
	uchar		del_eeprom;					// 記憶消去(FRAM)要求
	uchar		reserve;					// 予備
}REQUEST;

typedef	struct	_REQ_DETAIL {				// リクエスト詳細構造体
	uchar		eeprom_rw;					// FRAM読書き項目
	uchar		reserve;					// 予備
//@ [B040] 2015-02-13 変更(三並)start
//@	uchar		adr;						// アドレス (FRAM読書き項目が指定領域に使用)
	ushort		adr;						// アドレス (FRAM読書き項目が指定領域に使用)
//@ [B040] 2015-02-13 変更(三並)end
	uchar		byte;						// バイト数 (FRAM読書き項目が指定領域に使用)
	uchar		data[8];					// データ   (FRAM読書き項目が指定領域に使用)
}REQ_DETAIL;

typedef	struct	_REQ_INF {					// リクエスト情報構造体
	REQUEST	request;						// リクエスト
	REQ_DETAIL	req_detail;					// リクエスト詳細
}REQ_INF;

// ------------------------------------------------------------------
// (9)信号監視情報					sig_inf
// ------------------------------------------------------------------
typedef	struct	_SIG_INF { 					// 信号監視情報構造体
//	uchar		old_teiden;					// 前回停電信号
//	uchar		oldold_teiden;				// 前々回停電信号
	uchar		teiden_sts;					// 停電状態
	uchar		reserve;					// 予備
}SIG_INF;

// ------------------------------------------------------------------
// (10)LCDドライバ送信情報			lcd_drv_inf
// ------------------------------------------------------------------
typedef	struct	_LCD_DRV_INF{ 				// LCDドライバ送信情報構造体
	uchar		page;						// 送信ページ（0~7)
	uchar		cnt;						// 送信カウンタ（0~127）
	uchar		sts;						// 送信ステータス（0:アイドル／1:送信完了まち）
	uchar		end_req;					// 送信完了要求
}LCD_DRV_INF;

// ------------------------------------------------------------------
// (11)試験情報						test_inf
// ------------------------------------------------------------------
typedef	struct	_TEST_INF{ 					// 試験情報構造体
	uchar		lcd_disp_pattern;			// LCD表示パターン
	uchar		reserve;					// 予備
}TEST_INF;

// ------------------------------------------------------------------
// (12)エラー情報カウンタ			err_cnt
// ------------------------------------------------------------------
typedef	struct	_ERR_CNT{ 					// エラー情報カウンタ構造体
	uchar		uart;						// UART0エラー
	uchar		eeprom_rd;					// FRAM読出しエラー
	uchar		eeprom_wr;					// FRAM書込みエラー
//@ [-61] 2014-10-23 変更 (奥野）start
//@	uchar		reserve;					// 予備
	uchar		rtc;						// 時計ICエラー
//@ [-61] 2014-10-23 変更 (奥野）end
}ERR_CNT;

// ------------------------------------------------------------------
// (13)デモモード情報				demo_inf
// ------------------------------------------------------------------
typedef	struct	_DEMO_CTL{					// 操作データ構造体
	uchar		sw_flg;						// スイッチ検出フラグ
	uchar		reserve;					// 予備
}DEMO_CTL;

typedef	struct	_DEMO_DSP{					// 表示データ構造体
	uchar		dsp;						// 表示画面
	uchar		select;						// メニュー画面項目
	uchar		yesno_select;				// YES/NO選択項目
	uchar		reserve;					// 予備
}DEMO_DSP;

typedef	struct	_DEMO_COM{					// 通信データ構造体
	uchar		sts;						// 通信状態
	uchar		mode;						// 送信モード
}DEMO_COM;

typedef	struct	_DEMO_INF{					// デモモード情報構造体
	DEMO_CTL	ctl_data;					// 操作データ
	DEMO_DSP	dsp_data;					// 表示データ
	DEMO_COM	com_data;					// 通信データ
}DEMO_INF;

// ------------------------------------------------------------------
// (14) I2C制御情報					I2C_CTL_INF		i2c_ctl_inf;
// ------------------------------------------------------------------
typedef struct _MAIN_PROC {					// メイン処理データ構造体
	uchar		wr_sts;						// 書込みステータス
	uchar		wr_req;						// 書込み要求
	uchar		wr_result;					// 書込み結果
	uchar		rd_sts;						// 読出しステータス
	uchar		rd_req;						// 読出し要求
	uchar		rd_result;					// 読出し結果
} MAIN_PROC;

typedef struct _I2C_CTL_INF {				// I2C制御情報構造体
	ushort		st;							// 書込み開始アドレス(0～256※EEPROMによる)
	ushort		dcnt;						// バイト数（期待値）
	ushort		bn;							// 書込みバイト数(0～8※EEPROMによる)
	uchar		*dat_p;						// データ格納先ポインタ
	ushort		addtxend;					// アドレス送信フラグ
	uchar		addsel;						// アドレス種別
	uchar		sts;						// ステータス
	uchar		req;						// 処理要求
	uchar		reserve;					// 予備
	MAIN_PROC	main_proc;					// メイン処理データ
	uchar		tx_buf[MES_TXBUFF];			// 送信バッファ
	uchar		rx_buf[MES_RXBUFF];			// 受信バッファ
} I2C_CTL_INF;

// ------------------------------------------------------------------
// (15)時計データ(tim_inf)初期値：[0]=14h/[1]=01h/[2]=01h/[3]=00h/[4]=00h/[5]=00h
// ------------------------------------------------------------------
typedef struct _TIME_INF {					// 時計データ構造体
	uchar			rtctime[TIMEINF_ITEM];	// 現在時刻
} TIME_INF;

// ------------------------------------------------------------------
// (16)時計設定データ(外部通信用)(timed_set)初期値：全て０
// ------------------------------------------------------------------
typedef	struct	_TIMED_SET { 				// 時計設定データ構造体(外部通信用)
	uchar			date_req;				// 日付設定要求
	uchar			time_req;				// 時刻設定要求
	uchar			timed_buff[6];			// 時計データバッファ([0]=年/[1]=月/[2]=日/[3]=時/[4]=分/[5]=秒)
}TIMED_SET;

// ------------------------------------------------------------------
// (17)時計設定データ(内部通信用)(incom_timed_set)初期値：全て０
// ------------------------------------------------------------------
typedef	struct	_INCOM_TIMED_SET {			// 時計設定データ構造体(内部通信用)
	uchar			td_req;					// 時刻設定要求
	uchar			test_td_req;			// 時計IC試験用時刻設定要求
	uchar			timed_buff[6];			// 時計データバッファ([0]=年/[1]=月/[2]=日/[3]=時/[4]=分/[5]=秒)
}INCOM_TIMED_SET;

// ------------------------------------------------------------------
// (18)表示状態						dispsts
// ------------------------------------------------------------------
typedef	struct	_DISP_NUM {					// 表示画面番号データ構造体（FRAM保存データ）
	uchar		main_menu;					// メインメニュー番号
	uchar		disp_on_off;				// 計測値表示有無
	uchar		meter_num;					// 計測値種別番号（表示画面番号）
	uchar		disp_num;					// 画面番号
	uchar 		btype;						// 遮断器種別
	uchar 		pole;						// 極数
	uchar	 	utype;						// 用途別種別
	uchar 		reserve;					// 予備
} DISP_NUM;

typedef	struct	_DISP_M {					// 計測値表示状態データ構造体
	DISP_NUM	lcd;						// LCD表示状態
//@ [-10] 2014-10-06 削除(三並) start
//@	uchar		meter_num[14];				// 計測値種別毎表示画面番号
//@ [-10] 2014-10-06 削除(三並) end
	ushort		main_work;					// メインメニュー画面操作有無
} DISP_M;

typedef struct _DISPSTS {					// 表示状態データ構造体
	DISP_M		meter;						// 計測値表示
	uchar		lcdset[8];					// 計測値表示以外
} DISPSTS;

// ------------------------------------------------------------------
// (19)表示制御						dispcnt
// ------------------------------------------------------------------
typedef	struct	_ALARM_INF {				// 警報データ構造体
	ushort		alarm1;						// 警報データ1
	ushort		alarm2;						// 警報データ2
	ushort		alarm3;						// 警報データ3
} ALARM_INF;
typedef	struct	_DISPCNT {					// 表示制御データ構造体
	uchar		blink_cnt ;					// 点滅中フラグ	（0：点滅制御停止／1:点滅制御中）
	uchar		blink_sts;					// 点滅状態フラグ	（0：消灯／1:点灯）
	uchar		tr_disp;					// 事故情報発生表示中フラグ	（0：非表示／1：表示中）
	uchar		al_disp;					// 警報情報発生表示中フラグ	（0：非表示／1：表示中）
	ALARM_INF	al_disp_data;				// 前回警報情報データ
	ALARM_INF	hold_al_data;				// 自己保持中の警報情報表示データ
	uchar		etr_chg_flg;				// ETR設定変更可能入力フラグ	（0：設定不可／1：変更可）
	uchar		disp_mode;					// 表示動作モード				（0：本体表示／1：大形表示(外部表示)）
	uchar		contrast_req_flg;			// コントラスト変更要求フラグ	（0：要求なし／1：要求あり）
	uchar		directin_req_flg;			// 表示方向変更要求フラグ		（0：要求なし／1：要求あり）
	uchar		backled_w_req_flg;			// 白色LED輝度変更要求フラグ	（0：要求なし／1：要求あり）
//@[B010] 2015-02-18 壬生(追加) start
	uchar		maker;						// メーカー種別		(0：Unicorn／1：日本精機)
//@[B010] 2015-02-18 壬生(追加) end
	uchar		reserve;					// 予備
} DISPCNT;

// ------------------------------------------------------------------
// (31)(41)計測値データ(meter)初期値：全て０
// ------------------------------------------------------------------
enum {								// 相
	ENM_ASPECT_1 = 0,				// 1相
	ENM_ASPECT_2,					// 2相
	ENM_ASPECT_3,					// 3相
	ENM_ASPECT_N,					// N相
	ENM_ASPECT_AMP_MAX				// 最大
};

enum {								// 相
	ENM_ASPECT_1N = 0,				// 1-N相
	ENM_ASPECT_2N,					// 2-N相
	ENM_ASPECT_3N,					// 3-N相
	ENM_ASPECT_12,					// 1-2相
	ENM_ASPECT_23,					// 2-3相
	ENM_ASPECT_31,					// 3-1相
	ENM_ASPECT_VOL_MAX				// 最大
};

enum {								// 次
	ENM_HMN_01 = 0,					// 1次
	ENM_HMN_03,						// 3次
	ENM_HMN_05,						// 5次
	ENM_HMN_07,						// 7次
	ENM_HMN_09,						// 9次
	ENM_HMN_11,						// 11次
	ENM_HMN_13,						// 13次
	ENM_HMN_15,						// 15次
	ENM_HMN_17,						// 17次
	ENM_HMN_19,						// 19次
	ENM_HMN_MAX						// 最大
};
//@ [K030] 2018-06-26 追加(三並)start
// メーカー判別コード
#define MKCODE_NONE 	(0x80000000UL)	// 標準品
#define MKCODE_TOYOTA	(0x80000001UL)	// トヨタ対応品
//@ [K030] 2018-06-26 追加(三並)end

typedef	struct	_ETR {								// ETR/NV計測値データ構造体
	ulong		sdi2_m_ave[ENM_ASPECT_AMP_MAX];		// ETR1～N相I2現在値（0～02FA F080）
	ulong		sdi2_ave_max;						// 電流現在値最大値（0～02FA F080）
	ullong		ltd_co;								// LTDカウンタ積算値（0～FFFF FFFF FFFF FFFF）
	ulong		sdie_r;								// 漏洩電流現在値
	ulong		harmonic;							// 高調波含有漏洩電流現在値
	ulong		trip;								// 事故原因・電流
	ushort		alarm_inf[3];						// 警報データ1～3
} ETR;

typedef	struct	_TIME_DATA {				// 時刻構造体
	uchar		sec;						// 秒
	uchar		min;						// 分
	uchar		hour;						// 時
	uchar		day;						// 日
	uchar		mon;						// 月
	uchar		year;						// 年
}TIME_DATA; 

typedef	struct	_MDU_FAULT {				// 事故情報
	ushort		ifault;						// 事故電流
	uchar		fault;						// 事故原因
	uchar		reserve;					// 予備
}MDU_FAULT;

typedef	struct	_MAX_DUS {					// 最大データ構造体(データ2byte)
	ushort		data;						// データ
	TIME_DATA	time;						// 発生時刻
}MAX_DUS;

typedef	struct	_MAX_DS {					// 最大データ構造体(データ2byte)
	short		data;						// データ
	TIME_DATA	time;						// 発生時刻
}MAX_DS;

typedef	struct	_MAX_DLL {					// 最大データ構造体(データ8byte)
	llong		data;						// データ
	TIME_DATA	time;						// 発生時刻
}MAX_DLL;

//@[-80] 2014-10-11 吉井(追加) start
typedef	struct	_MDU_EXTDATA {				// MDU現在値 計測データ拡張部 構造体
	ullong		regwh_data;					// 電力量(回生)現在値　※1	（0～）
	ushort		cominf;						// 伝送情報
	ushort		linec_sts;					// 相順情報
}MDU_EXTDATA;

typedef	struct	_MDU_EXT {					// MDU現在値 計測拡張データ 構造体
	ushort		en;							// 拡張データ有効無効(ON/OFF)
	MDU_EXTDATA	val;						// 拡張データ部
}MDU_EXT;
//@[-80] 2014-10-11 吉井(追加) end

typedef	struct	_MDU {										// MDU現在値計測データ構造体
	ushort		i_data[ENM_ASPECT_AMP_MAX];					// 負荷電流現在値(1～N相)	（0～32,000）
	ushort		i_avr_data;									// 負荷平均電流現在値	（↑）
	ushort		iap_max_data;								// 最大相電流現在値	（↑）
	ushort		id_data[ENM_ASPECT_AMP_MAX];				// 負荷電流デマンド現在値(1～N相)	（↑）
	ushort		iapd_max_data;								// 最大相電流デマンド現在値	（↑）
	ushort		v_data[6];									// 線間電圧現在値(1-N,2-N,3-N,1-2,2-3,3-1)	（0～6900）
	ushort		v_avr_data;									// 電圧現在平均値	（↑）
	llong		w_data;										// 電力現在値　※１	（±3,824,000,000）
	llong		wd_data;									// 電力デマンド現在値　※1	（↑）
	llong		var_data;									// 無効電力現在値　※１	（±3,824,000,000）
	llong		vard_data;									// 無効電力デマンド現在値　※1	（↑）
	ushort		ig_data;									// 漏洩電流現在値	（0～20,000）
	ushort		igd_data;									// 漏洩電流デマンド現在値	（↑）
	ushort		igh_data;									// 高調波含有漏洩電流現在値	（0～20,000）
	ushort		ighd_data;									// 高調波含有漏洩電流デマンド現在値	（↑）
	short		pf_data;									// 力率現在値	（-500～1000～500）
	ushort		freq;										// 周波数現在値	（450～650）
	ullong		wh_data;									// 電力量現在値　※1	（0～）
	ullong		varh_data;									// 無効電力量現在値　※1	（0～）
	ushort		ih_data[ENM_ASPECT_AMP_MAX][ENM_HMN_MAX];	// 1～N相高調波電流現在値	（1～16,000）
	ushort		iah_data[ENM_ASPECT_AMP_MAX];				// 1～N相総合高調波電流現在値	（↑）
	ushort		iahd_data[ENM_ASPECT_AMP_MAX];				// 1～N相総合高調波電流デマンド現在値	（↑）
	ulong		etr_imax;									// メーカー判別コード(80000000h～) [K030]旧電流現在最大値(ETR) （0～02FA F080）
	ullong		ltd;										// LTDカウンタ現在値(ETR)	（0～FFFF FFFF FFFF FFFF）
	TIME_DATA	time_data;									// 現在時刻	
	MDU_FAULT	mdu_fault;									// 事故情報	
	ushort		mdu_alarm[3];								// 警報データ	
//@[-80] 2014-10-11 吉井(追加) start
	MDU_EXT		ext;										// 拡張データ(新フォーマット用)
//@[-80] 2014-10-11 吉井(追加) end
}MDU;

//@[-80] 2014-10-11 吉井(追加) start
typedef	struct	_MAX_EXTDATA {				// MDU最大値 計測データ拡張部 構造体
	ullong		latch_regwh;				// ラッチデータ（電力量(回生)）　※1	（0～）
}MAX_EXTDATA;

typedef	struct	_MAX_EXT {					// MDU最大値 計測拡張データ 構造体
	ushort		en;							// 拡張データ有効無効(ON/OFF)
	MAX_EXTDATA	val;						// 拡張データ部
}MAX_EXT;
//@[-80] 2014-10-11 吉井(追加) end

typedef	struct	_MDU_MAX {					// MDU最大値計測データ構造体
	MAX_DUS		id_max;						// 全相電流デマンド最大値	（0～32,000）
	MAX_DUS		vi_max;						// 全線間電圧最大値	（0～6900）
	MAX_DLL		wd_max;						// 電力デマンド最大値　※1	（±3,824,000,000）
	MAX_DLL		vard_max;					// 無効電力デマンド最大値　※1	（±3,824,000,000）
	MAX_DUS		igd_max;					// 漏洩電流デマンド最大値	（0～20,000）
	MAX_DUS		ighd_max;					// 高調波含有漏洩電流デマンド最大値	（0～20,000）
	MAX_DS		ph_max;						// 力率最大値	（-500～1000～500）
	MAX_DUS		i1h_max;					// 基本波電流最大値	（1～16,000）
	MAX_DUS		i3h_max;					// 3次高調波電流最大値	（1～16,000）
	MAX_DUS		i5h_max;					// 5次高調波電流最大値	（1～16,000）
	MAX_DUS		i7h_max;					// 7次高調波電流最大値	（1～16,000）
	MAX_DUS		i9h_max;					// 9次高調波電流最大値	（1～16,000）
	MAX_DUS		i11h_max;					// 11次高調波電流最大値	（1～16,000）
	MAX_DUS		i13h_max;					// 13次高調波電流最大値	（1～16,000）
	MAX_DUS		i15h_max;					// 15次高調波電流最大値	（1～16,000）
	MAX_DUS		i17h_max;					// 17次高調波電流最大値	（1～16,000）
	MAX_DUS		i19h_max;					// 19次高調波電流最大値	（1～16,000）
	MAX_DUS		iah_max;					// 総合高調波電流デマンド最大値	（1～16,000）
	ullong		wh1_data;					// 最新１時間電力量　※1	（0～）
	ullong		wh1max_data;				// １時間電力量最大値　※1	（0～）
	TIME_DATA	wh1max_time;				// １時間電力量最大値発生時刻	
	ullong		varh1_data;					// 最新１時間無効電力量　※1	（0～）
	ullong		varh1max_data;				// １時間無効電力量最大値　※1	（0～）
	TIME_DATA	varh1max_time;				// １時間無効電力量最大値発生時刻	
	ullong		latch_wh;					// ラッチデータ（電力量）　※1	（0～）
	ullong		latch_varh;					// ラッチデータ（無効電力量）　※1	（0～）
	ushort		ctrip;						// 遮断器トリップ回数	（0～65,535）
	ushort		set_phase;					// 遮断器開閉回数	（0～65,535）
	ushort		err_info;					// エラー情報	
//@[-80] 2014-10-11 吉井(追加) start
	MAX_EXT		ext;						// 拡張データ(新フォーマット用)
//@[-80] 2014-10-11 吉井(追加) end
}MDU_MAX;

typedef	struct	_METER {					// 計測値データ構造体
	ETR			etr;						// ETR/NV計測値値データ
	MDU			mdu;						// MDU現在値計測値データ
	MDU_MAX		mdu_max;					// MDU最大値計測値データ
}METER;

// ------------------------------------------------------------------
// (32)(42)設定値モニタデータ(set_mon)初期値：全て０
// ------------------------------------------------------------------
typedef	struct	_ETR1 {						// ETR1設定データ構造体
	ushort		btype;						// 遮断器種別
	ushort		pole;						// 極数
	ushort		utype;						// 用途別種別
	ushort		etrsw;						// ETR機能有無
	ushort		iaf;						// アンペアフレーム
	ushort		ict;						// CT定格電流
	ushort		emax_rat;					// 漏電最大定格感度電流
} ETR1;

typedef	struct	_ETR2 {						// ETR2設定データ構造体
	ushort		ir;							// 設定電流Ir
	ushort		ii;							// 瞬時引きはずし電流Ii
	ushort		inst_ir;					// INST基準値
	ushort		idn;						// 漏電感度電流設定値
	ushort		te;							// 漏電動作時間設定値
} ETR2;

typedef	struct	_ETR3 {						// ETR3設定データ構造体
	ushort		pal_sel;					// プレアラ－ム設定情報
	ushort		ip1;						// PAL1ピックアップ電流
	ushort		ip1t;						// PAL1時限設定電流
	ushort		tp1;						// PAL1動作時間
	ushort		ip2;						// PAL2ピックアップ電流
	ushort		ip2t;						// PAL2時限設定電流
	ushort		tp2;						// PAL2動作時間
} ETR3;


typedef	struct	_ETR4 {						// ETR4設定データ構造体
	ushort		trip_sel;					// 過電流引きはずし設定情報
	ushort		is;							// STDピックアップ電流設定値
	ushort		ts;							// STD動作時間設定値
	ushort		ig;							// GFRピックアップ電流設定値
	ushort		tg;							// GFR動作時間設定値
	ushort		il;							// LTD設定電流値
	ushort		tl;							// LTD動作時間設定値
} ETR4;

typedef	struct	_ETR5 {						// ETR5設定データ構造体
	ushort		al_sel;						// アラーム設定情報
	ushort		ide_al_pu_set;				// 電流デマンド設定値
	ushort		t_ide;						// 電流デマンド時限設定
	ushort		iub_al_pu_set;				// 不平衡アラーム設定
	ushort		t_iub_al;					// 不平衡アラーム動作時間
	ushort		i_lal_pu_set;				// 欠相アラーム設定
	ushort		t_i_lal;					// 欠相アラーム動作時間
	ushort		tal_pu_set;					// TALピックアップ温度
	ushort		t_tal;						// TAL動作時間
	ushort		ie_pal;						// EPAL感度電流
	ushort		te_pal;						// EPAL動作時間
} ETR5;

typedef	struct	_ETR_SET_M {				// ETR設定データ構造体
	ETR1		etr1;						// ETR1
	ETR2		etr2;						// ETR2
	ETR3		etr3;						// ETR3
	ETR4 		etr4;						// ETR4
	ETR5		etr5;						// ETR5
} ETR_SET;


typedef	struct	_MDU1{						// MDU1設定データ構造体
	ushort		phase;						// 相線式
	ushort		set_phase;					// 相切替設定値
	ushort		alarm_type;					// 警報保持方式
	ushort		dm;							// デマンド時限
	ushort		al_hi_idm;					// 電流デマンド上限警報設定値
	ushort		al_low_idm;					// 電流デマンド下限警報設定値
	ushort		chk_alarm;					// 上下限通報監視要否
	ushort		mask_alarm;					// 上限値警報・下限値警報マスク
	ushort		pulse;						// パルス単位
	ushort		bnet;						// B/NET接続有無設定値
} MDU1;

typedef	struct	_SET_MON {					// 設定値モニタデータ構造体	
	ETR_SET		etr;						// ETR設定データ	
	MDU1		mdu;						// MDU設定データ
}SET_MON;

// ------------------------------------------------------------------
// (33)(43)事故情報データ(trip_inf)初期値：全て０
// ------------------------------------------------------------------
typedef	struct	_TRIP_INF {					// 事故情報表示データ構造体
	uchar		trip_on_off;				// 事故発生有無（データ種別）
	uchar		fault;						// 事故原因	
	uchar		ict;						// CT定格／最大定格感度電流
	uchar		reserve;					// 予備
	ushort		ifault;						// 事故電流（受信データ）
	ulong		ifault_calc;				// 事故電流（算出データ）
} TRIP_INF;

// ------------------------------------------------------------------
// (34)(44)警報情報データ(alarm_inf)初期値：全て０
// ------------------------------------------------------------------
//typedef	struct	_ALARM_INF {				// 警報データ構造体
//	ushort		alarm1;						// 警報データ1
//	ushort		alarm2;						// 警報データ2
//	ushort		alarm3;						// 警報データ3
//} ALARM_INF;

// ------------------------------------------------------------------
// (35)(45)内部通信情報(in_com_inf)初期値：全て０
// ------------------------------------------------------------------
typedef	struct	_IN_COM_STATE {				// 通信状態構造体
	uchar			bn;						// バイト数
	uchar			cnt;					// カウンタ
	uchar			req_end;				// 完了要求
	uchar			sts;					// ステータス
}IN_COM_STATE;

typedef	struct	_IN_CONTROL {				// 内部通信情報制御データ構造体
	IN_COM_STATE	tx;						// 送信
	IN_COM_STATE	rx;						// 受信
	uchar			sum_c;					// ＳＵＭチェック
	uchar			start_flag;				// 受信開始フラグ
	uchar			format;					// フォーマット
	uchar			spec_cnt;				// 特殊フォーマットカウンタ
	uchar			page;					// バッファ切替え
	uchar			keep_rx[2];				// 受信格納状態
	uchar			emg_inf;				// 事故通報受信フラグ
	uchar			rx_num;					// 受信回数
	uchar			rx_ana_sts;				// 受信フレーム解析ステータス
	uchar			ini_com;				// 初期通信状態
	uchar			ini_com_data;			// 初期通信完了判定用データ
}IN_CONTROL;

typedef	struct	_FRAME_RX_INFO {				// 通信状態構造体
    uchar			rx_status2;			    //	受信ステータス２
    uchar			rx_cnt2;			    //	受信カウンタ２
    uchar			sum_c2;				    //	チェックサムカウンタ２
	uchar			rsv;			        // 初期通信完了判定用データ
}FRAME_RX_INFO;

typedef	struct	_IN_COM_INF {				// 内部通信情報構造体
	uchar			sa_inf;					// 送信元情報（親局）
	uchar			reserve;				// 予備
	uchar			tx_buf[255];			// 送信バッファ
	uchar			rx_buf[255];			// 受信バッファ
	uchar			rx_trip_buf[2][10];		// 事故情報通報バッファ
	IN_CONTROL		control;				// 制御データ
    FRAME_RX_INFO   frm_rx_info;            // 受信フレーム情報
}IN_COM_INF;

// ------------------------------------------------------------------
// (36)(37)(46)設定要求(set_req)初期値：全て０
// ------------------------------------------------------------------
typedef	struct	_SET_ETR_R {				// ETR設定変更要求データ構造体
	ushort		set_chg[3];					// 変更要求データ
	ETR3		etr3;						// ETR3
	ETR4 		etr4;						// ETR4
	ETR5		etr5;						// ETR5
}SET_ETR_R;

typedef	struct	_MDU2{						// MDU2設定データ構造体
	ushort		set_16bit_br;				// 16ビットセット(遮断器本体)
	ushort		set_16bit_reset;			// 16ビットセット(警報・記憶リセット)
	ushort		latch;						// ラッチ／ラッチ＆クリア
	TIME_DATA	set_time;					// 設定用時刻
	ullong		wh_data;					// 電力量セット
	ullong		varh_data;					// 無効電力量セット
//@[-80] 2014-10-11 吉井(追加) start
	ullong		regwh_data;					// 電力量(回生)セット
//@[-80] 2014-10-11 吉井(追加) end
} MDU2;

typedef	struct	_MDU3{						// MDU3設定データ構造体
	ushort		sys_reset;					// システムリセット
} MDU3;

typedef	struct	_SET_MDU_R {				// MDU設定変更要求データ構造体
	ushort		set_chg[3];					// 変更要求データ
	MDU1		mdu1;						// MDU1
	MDU2 		mdu2;						// MDU2
	MDU3 		mdu3;						// MDU3
}SET_MDU_R;

typedef	struct	_SET_REQ {					// 設定変更要求データ構造体
	uchar		etr_req;					// ETR設定変更要求有無（0：変更なし／1：変更あり）
	uchar		mdu_req;					// MDU設定変更要求有無（0：変更なし／1：変更あり）
	SET_ETR_R	etr;						// ETR設定変更要求データ
	SET_MDU_R	mdu;						// MDU設定変更要求データ
}SET_REQ;

// ------------------------------------------------------------------
// (**)LCD設定値データ範囲テーブル	eeprom_lcd_chk_tbl
// ------------------------------------------------------------------
typedef	struct	_CHECK_USDATA{				// LCD設定値データ範囲構造体
	ushort*	p_UsData;						// 格納読込みポインタ
	ushort	min_data;						// データ範囲最小値
	ushort	max_data;						// データ範囲最大値
	ushort	ini_data;						// 初期値
}CHECK_USDATA;

// ------------------------------------------------------------------
// (**)表示状態データ範囲テーブル	eeprom_disp_chk_tbl
// ------------------------------------------------------------------
typedef	struct	_CHECK_UCDATA{				// 表示状態データ範囲構造体
	uchar*	p_UcData;						// 格納読込みポインタ
	uchar	min_data;						// データ範囲最小値
	uchar	max_data;						// データ範囲最大値
	uchar	ini_data;						// 初期値
}CHECK_UCDATA;

// ------------------------------------------------------------------
// (**)データ範囲テーブル			disp_status_chk
// ------------------------------------------------------------------
typedef	struct	_CHECK_DATA1{				// データ範囲構造体
	ushort	min_data;						// データ範囲最小値
	ushort	max_data;						// データ範囲最大値
	ushort	ini_data;						// 初期値
}CHECK_DATA1;

/********************************************************************/
/*		プログラム間共通テーブル									*/
/********************************************************************/
/*--------------------------------------*/
/*	ＷＤＴ制御デファイン				*/
/*--------------------------------------*/
#define		REQ_WDTCTL_START		(WDTPW+WDTSSEL_1+WDTCNTCL+WDTIS_5)				// ＷＤＴ開始
#define		REQ_WDTCTL_STOP			(WDTPW+WDTHOLD+WDTSSEL_1+WDTCNTCL+WDTIS_5)		// ＷＤＴ停止
#define		REQ_WDTCTL_RESET		(WDTPW+WDTSSEL_1+WDTCNTCL+WDTIS_5)				// ＷＤＴリセット

#endif	// #ifndef COM_STRUCT_H  #endif
