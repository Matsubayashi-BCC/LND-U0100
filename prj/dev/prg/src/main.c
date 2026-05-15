/****************************************************************/
/*																*/
/*	機種名		：電子式遮断器用MDU「計測表示ユニット」部		*/
/*				：												*/
/*	ファイル名	：main.c										*/
/*	処理名		：メインプログラム								*/
/*																*/
/*	作成日		：2015-02-05 石坂								*/
/*																*/
/*	改定[-]		：2014-09-01 吉井								*/
/*	改定[A]		：2015-01-22 三並								*/
/*	改定[B]		：2015-02-20 三並								*/
/*	改定[D]		：2015-06-16 香川								*/
/*	改定[F]		：2016-12-15 吉井								*/
/*	改定[H]		：2017-04-18 三並								*/
/*	改定[J]		：2018-04-16 三並								*/
/*	改定[K]		：2018-04-23 吉川								*/
/*																*/
/****************************************************************/
/********************************************************************/
/*	＜改定履歴＞													*/
/*	[-]：シス仕(LND-B1016、LND-B1016-A)対応							*/
/*	[-01] CPU変更に伴う修正											*/
/*	[-10] 流用元からの変更(表示機能)								*/
/*	[-11] シス仕改定A対応											*/
/*		(表示機能、[A3][A11][A12][A13][A14][A15][A17][A19][A20][A24])*/
/*	[-50] 流用元からの変更(共通)									*/
/*	[-61] エラー情報に時計ICエラーを追加。							*/
/*	[-80] 流用元からの変更(内部通信)								*/
/*	[-90] 流用元からの変更(I2C通信)									*/
/*																	*/
/*	<組合わせ試験不具合による改定>									*/
/*	[A]：シス仕(LND-B1016-A)、外仕(LND-E1017-A)対応					*/
/*	[A104] 内部通信実行前に内部通信初期化完了となる不具合修正		*/
/*		   MDU側の内部通信データの初期化処理を追加。				*/
/*		   [障害通知書番号：NS00216]								*/
/*	[A105] RTC初期化異常時に時刻情報がALL0になる不具合修正			*/
/*		   時刻情報の初期化処理を時計プログラムに移動。				*/
/*		   [障害通知書番号：NS00217]								*/
/*	[A114] 停電時計測表示画面記憶不具合修正							*/
/*		   計測表示状態の補正を行うように修正。						*/
/*		   [障害通知書番号：NS00226]								*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[B]：シス仕(LND-B1016-B)対応									*/
/*	[B010] ：LCDメーカー切り分け(シチズンor日本精機)対応			*/
/*	[B040] ：FRAM二重化対応											*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[C]：シス仕(LND-B1016-C)対応、仕様変更連絡[2600021]対応			*/
/*	[C001] ： 停電信号入力の極性反転								*/
/*			  停電検出信号(P1.5)をH→Lへ変更						*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[D]：シス仕(LND-B1016-D)対応									*/
/*	[D002] ：メインメニュー画面でMENUを押下で						*/
/*			 計測画面に戻るように変更								*/
/*	[D003] ：メインメニュー画面等の設定画面にて						*/
/*			 MENU長押し(2秒)すると計測画面に移行する処理の追加		*/
/*	[D005] ：電流、電圧、高調波電流のPHASEの初期値をALLに変更		*/
/*	[D006] ：LCDの反転表示機能を追加								*/
/*	[D009] ：ITEMごとのPHASE及びVALUEの値をRAM内に一時記憶し、		*/
/*			 ITEMを変更するとき、									*/
/*			 RAM内に記憶されているPHASE及びVALUEの値を読出し、		*/
/*			 その画面に遷移する処理の追加							*/
/*	[D029] :イニシャル処理のPMM 設定中にリセットが入力されないように*/
/*			SFRRPCR レジスタの設定を変更。							*/
/*			PMM設定中にリセットがかかると、その後リセットがかからな */
/*			くなる現象の対策。										*/
/*	[D033] ：警報バックライト設定を追加								*/
/*	[D037] ：検相表示で以下の何れかの条件が一致する場合、			*/
/*			 POSI/NEGAを「---」に変更								*/
/*				・相線式が1P2W、1P3W								*/
/*				・1-2相電圧または2-3相電圧が0V(測定下限以下)		*/
/*																	*/
/*	<システム試験障害による改定>									*/
/*	[D]：シス仕(LND-B1016-C)、外仕(LND-E1017-D)対応					*/
/*	[D101] ：障害通知書番号(N00057)の見直しによる改修				*/
/*			 起動時のF-RAM読込み失敗時(I2C応答無)にﾀｲﾑｱｳﾄしないため	*/
/*			 タイマー初期化タイミング変更。							*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[F]：シス仕(LND-B1016-E)対応									*/
/*	[F031] I2Cデバイスを外すとエラー検出時の動作が不正となる		*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[H]：シス仕(LND-B1016-G)対応									*/
/*	[H003]：LCD表示不良対応											*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[J]：シス仕(LND-B1016-H)対応)、外仕(LND-E1017-J)対応			*/
/*	[J30]：Unicorn製LCDモジュールの判定処理を追加。					*/
/*			(処理・定義名は変えず、コメントのみ変更)				*/
/*																	*/
/*	[K]：シス仕(LND-B1016-K)対応									*/
/*	[K020]：流用元からの変更(modbus)に伴う修正						*/
/*	[K021]：MSP430F6746レジスタ・I/Oポートに対応					*/
/*	[K021-2]：CPU変更に伴うレジスタ変更								*/
/*																	*/
/********************************************************************/

/********************************************************************/
/*                  インクルードファイル部                          */
/********************************************************************/
#include	"extern.h"
#include    "cpulib/MSP430F5xx/pmm/HAL_PMM.h"
#include    "disp/lib/lib_lcd.h"

/********************************************************************/
/*					マクロ宣言部	(マジックナンバ)				*/
/********************************************************************/
#define	TYPE_MDU	((uchar)1)					//MDU 1

/****************************************/
/*	Ｉ／Ｏポートの初期化のデファイン	*/
/****************************************/
//---------------------------------------
//	ポート１レジスタ初期値
//---------------------------------------
//外部出力=共通
#define	DEF_P1IE			((uchar)0x00)				// P1割込み許可レジスタ
#define	DEF_P1IES			((uchar)0x00)				// P1割込みエッジ選択レジスタ
#define	DEF_P1SEL0			((uchar)0x00)				// P1機能選択レジスタ０
#define	DEF_P1SEL1			((uchar)0x00)				// P1機能選択レジスタ１
#define	DEF_P1				((uchar)0x80)				// P1の出力初期値
#define	DEF_P1DIR			((uchar)0x87)				// P1方向レジスタ初期値

//---------------------------------------
//	ポート２レジスタ初期値
//---------------------------------------
//外部出力=パルス出力
#define	DEF_P2IE			((uchar)0x00)				// P2割込み許可レジスタ
#define	DEF_P2IES			((uchar)0x00)				// P2割込みエッジ選択レジスタ
#define	DEF_P2SEL0			((uchar)0x60)				// P2機能選択レジスタ０(UCB0SCL/UCB0SDA)
#define	DEF_P2				((uchar)0x60)				// P2の出力初期値
//@[-01] 2014-09-01 吉井(変更) start
//@#define	DEF_P2DIR		((uchar)0xE0)				// P2方向レジスタ初期値
//@P2DIRデフォルトをB/NETデフォルトと同一に変更。
//@→P2.7に出力0を出すと基盤が20mA使用してしまうため。
#define	DEF_P2DIR			((uchar)0x60)				// P2方向レジスタ初期値
//@[-01] 2014-09-01 吉井(変更) end

//外部出力=B/NET
#define	DEF_P2IE_BN			((uchar)0x80)				// P2割込み許可レジスタ
#define	DEF_P2IES_BN		((uchar)0x80)				// P2割込みエッジ選択レジスタ
#define	DEF_P2SEL0_BN		((uchar)0x60)				// P2機能選択レジスタ０(UCB0SCL/UCB0SDA)
#define	DEF_P2_BN			((uchar)0x60)				// P2の出力初期値
#define	DEF_P2DIR_BN		((uchar)0x60)				// P2方向レジスタ初期値

//外部出力=CC-Link(パルス出力と同じ)
#define	DEF_P2IE_CC			((uchar)0x00)				// P2割込み許可レジスタ
#define	DEF_P2IES_CC		((uchar)0x00)				// P2割込みエッジ選択レジスタ
#define	DEF_P2SEL0_CC		((uchar)0x60)				// P2機能選択レジスタ０(UCB0SCL/UCB0SDA)
#define	DEF_P2_CC			((uchar)0x60)				// P2の出力初期値
#define	DEF_P2DIR_CC		((uchar)0xE0)				// P2方向レジスタ初期値

//外部出力=Modbus(パルス出力と同じ)
#define	DEF_P2IE_MD			((uchar)0x00)				// P2割込み許可レジスタ
#define	DEF_P2IES_MD		((uchar)0x00)				// P2割込みエッジ選択レジスタ
#define	DEF_P2SEL0_MD		((uchar)0x60)				// P2機能選択レジスタ０(UCB0SCL/UCB0SDA)
#define	DEF_P2_MD			((uchar)0x60)				// P2の出力初期値
#define	DEF_P2DIR_MD		((uchar)0xE0)				// P2方向レジスタ初期値

//---------------------------------------
//	ポート３レジスタ初期値
//---------------------------------------
//外部出力=パルス出力
//#define	DEF_P3SEL0			((uchar)0x06)				// P3機能選択レジスタ０(UCA0TXD/UCA0CLK)
#define	DEF_P3SEL0			((uchar)0x07)				// P3機能選択レジスタ０(UCA0TXD/UCA0CLK)
#define	DEF_P3				((uchar)0x29)				// P3の出力初期値
//@ [K021-2] 2018-08-06 変更 (三並）start
//@#define	DEF_P3DIR			((uchar)0xFF)				// P3方向レジスタ初期値
#define	DEF_P3DIR			((uchar)0x3F)				// P3方向レジスタ初期値
#define	DEF_P3DIR_PLS		((uchar)0xFF)				// P3方向レジスタ初期値
//@ [K021-2] 2018-08-06 変更 (三並）end

//外部出力=B/NET
#define	DEF_P3SEL0_BN		((uchar)0xC6)				// P3機能選択レジスタ０(UCA0TXD/UCA0CLK/UCA2RXD/UCA2TXD)
#define	DEF_P3_BN			((uchar)0xA7)				// P3の出力初期値
#define	DEF_P3DIR_BN		((uchar)0xBF)				// P3方向レジスタ初期値

//外部出力=CC-Link
//#define	DEF_P3SEL0_CC		((uchar)0x06)				// P3機能選択レジスタ０(UCA0TXD/UCA0CLK)
#define	DEF_P3SEL0_CC		((uchar)0x07)				// P3機能選択レジスタ０(UCA0TXD/UCA0CLK)
#define	DEF_P3_CC			((uchar)0x29)				// P3の出力初期値
#define	DEF_P3DIR_CC		((uchar)0xFF)				// P3方向レジスタ初期値

//外部出力=Modbus
#define	DEF_P3SEL0_MD		((uchar)0xC6)				// P3機能選択レジスタ０(UCA0TXD/UCA0CLK/UCA2RXD/UCA2TXD)
#define	DEF_P3_MD			((uchar)0xA7)				// P3の出力初期値
#define	DEF_P3DIR_MD		((uchar)0xBF)				// P3方向レジスタ初期値

//---------------------------------------
//	ポート４レジスタ初期値
//---------------------------------------
//外部出力=パルス出力
#define	DEF_P4SEL0			((uchar)0x06)				// P4機能選択レジスタ０(UCA3RXD/UCA3TXD)
#define	DEF_P4				((uchar)0x04)				// P4の出力初期値
//@[B010] 2015-02-20 三並(変更) start
//@#define	DEF_P4DIR			((uchar)0x7C)				// P4方向レジスタ初期値
#define	DEF_P4DIR			((uchar)0x3C)				// P4方向レジスタ初期値
//@[B010] 2015-02-20 三並(変更) end

//外部出力=B/NET
#define	DEF_P4SEL0_BN		((uchar)0x07)				// P4機能選択レジスタ０(UCA2CLK/UCA3RXD/UCA3TXD)
#define	DEF_P4_BN			((uchar)0x05)				// P4の出力初期値
//@[B010] 2015-02-20 三並(変更) start
//@#define	DEF_P4DIR_BN		((uchar)0x7D)				// P4方向レジスタ初期値
#define	DEF_P4DIR_BN		((uchar)0x3D)				// P4方向レジスタ初期値
//@[B010] 2015-02-20 三並(変更) end

//外部出力=CC-Link
#define	DEF_P4SEL0_CC		((uchar)0x06)				// P4機能選択レジスタ０(UCA3RXD/UCA3TXD)
#define	DEF_P4_CC			((uchar)0x34)				// P4の出力初期値
//@[B010] 2015-02-20 三並(変更) start
//@#define	DEF_P4DIR_CC		((uchar)0x7C)				// P4方向レジスタ初期値
#define	DEF_P4DIR_CC		((uchar)0x3C)				// P4方向レジスタ初期値
//@[B010] 2015-02-20 三並(変更) end

//外部出力=Modbus
//@ [K021-2] 2018-04-23 変更 (吉川）start
//@#define	DEF_P4SEL0_MD		((uchar)0x07)				// P4機能選択レジスタ０(UCA2CLK/UCA3RXD/UCA3TXD)
//@#define	DEF_P4_MD			((uchar)0x05)				// P4の出力初期値
#define	DEF_P4SEL0_MD		((uchar)0x06)				// P4機能選択レジスタ０(UCA3RXD/UCA3TXD)
#define	DEF_P4_MD			((uchar)0x04)				// P4の出力初期値(P4.0(MB_SEL)：ﾃﾞﾌｫﾙﾄLOW(受信))
//@ [K021-2] 2018-04-23 変更 (吉川）end
//@[B010] 2015-02-20 三並(変更) start
//@#define	DEF_P4DIR_MD		((uchar)0x7D)				// P4方向レジスタ初期値
#define	DEF_P4DIR_MD		((uchar)0x3D)				// P4方向レジスタ初期値
//@[B010] 2015-02-20 三並(変更) end

//---------------------------------------
//	ポート５レジスタ初期値
//---------------------------------------
//外部出力=パルス出力
#define	DEF_P5SEL0			((uchar)0x00)				// P5機能選択レジスタ０
#define	DEF_P5				((uchar)0x00)				// P5の出力初期値
#define	DEF_P5DIR			((uchar)0x3E)				// P5方向レジスタ初期値

//外部出力=B/NET
#define	DEF_P5SEL0_BN		((uchar)0x00)				// P5機能選択レジスタ０
#define	DEF_P5_BN			((uchar)0x00)				// P5の出力初期値
#define	DEF_P5DIR_BN		((uchar)0x3E)				// P5方向レジスタ初期値

//外部出力=CC-Link
#define	DEF_P5SEL0_CC		((uchar)0x00)				// P5機能選択レジスタ０
#define	DEF_P5_CC			((uchar)0x3E)				// P5の出力初期値
#define	DEF_P5DIR_CC		((uchar)0x3E)				// P5方向レジスタ初期値

//外部出力=Modbus
#define	DEF_P5SEL0_MD		((uchar)0x00)				// P5機能選択レジスタ０
#define	DEF_P5_MD			((uchar)0x00)				// P5の出力初期値
#define	DEF_P5DIR_MD		((uchar)0x3E)				// P5方向レジスタ初期値

//---------------------------------------
//	ポート６レジスタ初期値
//---------------------------------------
//外部出力=パルス出力
#define	DEF_P6SEL0			((uchar)0x00)				// P6機能選択レジスタ０
#define	DEF_P6				((uchar)0x00)				// P6の出力初期値
#define	DEF_P6DIR			((uchar)0xFF)				// P6方向レジスタ初期値

//外部出力=B/NET
#define	DEF_P6SEL0_BN		((uchar)0x00)				// P6機能選択レジスタ０
#define	DEF_P6_BN			((uchar)0x00)				// P6の出力初期値
#define	DEF_P6DIR_BN		((uchar)0xFF)				// P6方向レジスタ初期値

//外部出力=CC-Link
#define	DEF_P6SEL0_CC		((uchar)0x00)				// P6機能選択レジスタ０
#define	DEF_P6_CC			((uchar)0x00)				// P6の出力初期値
#define	DEF_P6DIR_CC		((uchar)0xFF)				// P6方向レジスタ初期値

//外部出力=Modbus
#define	DEF_P6SEL0_MD		((uchar)0x00)				// P6機能選択レジスタ０
#define	DEF_P6_MD			((uchar)0x00)				// P6の出力初期値
#define	DEF_P6DIR_MD		((uchar)0xC0)				// P6方向レジスタ初期値

//---------------------------------------
//	ポート７レジスタ初期値
//---------------------------------------
//外部出力=パルス出力
#define	DEF_P7SEL0			((uchar)0x00)				// P7機能選択レジスタ０
#define	DEF_P7				((uchar)0x00)				// P7の出力初期値
#define	DEF_P7DIR			((uchar)0xFF)				// P7方向レジスタ初期値

//外部出力=B/NET
#define	DEF_P7SEL0_BN		((uchar)0x00)				// P7機能選択レジスタ０
#define	DEF_P7_BN			((uchar)0x00)				// P7の出力初期値
#define	DEF_P7DIR_BN		((uchar)0xFF)				// P7方向レジスタ初期値

//外部出力=CC-Link
#define	DEF_P7SEL0_CC		((uchar)0x00)				// P7機能選択レジスタ０
#define	DEF_P7_CC			((uchar)0x00)				// P7の出力初期値
#define	DEF_P7DIR_CC		((uchar)0xFF)				// P7方向レジスタ初期値

//外部出力=Modbus
#define	DEF_P7SEL0_MD		((uchar)0x00)				// P7機能選択レジスタ０
#define	DEF_P7_MD			((uchar)0x00)				// P7の出力初期値
#define	DEF_P7DIR_MD		((uchar)0x80)				// P7方向レジスタ初期値

//---------------------------------------
//	ポート８レジスタ初期値
//---------------------------------------
//外部出力=共通
#define	DEF_P8SEL0			((uchar)0x00)				// P8機能選択レジスタ０
#define	DEF_P8				((uchar)0x00)				// P8の出力初期値
#define	DEF_P8DIR			((uchar)0x03)				// P8方向レジスタ初期値

// タイマ関連
//#define	ERROR_DISP_TIMEOUT		((ushort)60000)		// 内部通信受信タイムアウト
#define	RTC_READ_CYC_TIMEOUT	((ushort)500)		// 時計読み出しタイムアウト
#define	SW_READ_CYC_TIMEOUT		((ushort)50)		// SWリードタイムアウト

// ポート読み出しマスク処理
//@#define	ALARM_TYPE_IN_MASK(a)	(((a) & 0x08) >> 3)	// 警報保持方式入力用マスク処理
//@#define	COM_TYPE_MASK(a)		(((a) & 0x70) >> 4)	// 外部出力機能用マスク処理
//@#define	PULSE_OUT_MASK(a)		(((a) & 0x80) >> 7)	// パルス出力有無入力用マスク処理

// ポート監視回数
#define	MAX_WATCH_TEIDEN	((uchar)0x03)			// 停電検出回数
#define	MAX_WATCH_CLRWNG	((uchar)0x03)			// 警報・事故消去要求検出回数

//@[A105] 2014-12-20 削除(吉井) start
//@#define	TIME_DATA_SIZE		((uchar)0x06)			// 時刻データサイズ
//@[A105] 2014-12-20 削除(吉井) end

//@[B010] 2015-02-20 三並(追加) start
#define	PORT_DISPLY_TYPE		(0x40)				// ディスプレイ種別入力ポートマスク値
//@[B010] 2015-02-20 三並(追加) end

/*--------------------------------------*/
/*	ＷＤＴ制御デファイン				*/
/*--------------------------------------*/


/*--------------------------------------*/
/*	タイマA1初期化タイプ				*/
/*--------------------------------------*/
enum {						// 初期化タイマタイプA
	INIT_1 =0x00,			// 初期化1
	INIT_2,					// 初期化2
	NORM					// 通常
};

/*--------------------------------------*/
/*	表示器関連							*/
/*--------------------------------------*/
enum {												// バックライト制御ステータス
	STATUS_IDLE = 0,								// アイドル
	STATUS_LIGHT_ON,								// 点灯検出
	STATUS_LIGHT_OFF,								// 消灯検出
	STATUS_NONE										// 処理なし
};
#define	BACK_LIGHT_5M			(5)					// バックライト5分ウェイト値
#define	BACK_LIGHT_TIME_VALUE	(60000)				// バックライト用タイマー値(1分)
#define	PORT_INPUT_TIME_VALUE	(50)				// ポート入力用タイマー値(50ms)

//@#define	PORT_INPUT_MASK			(0x01)				// ETR設定変更可能入力ポートマスク値
//@#define	PORT_INPUT_MASK_DISP	(0x02)				// 本体表示/大形表示設定入力ポートマスク値
//@#define	DISP_MODE_READ_MAX		(16)				// 表示動作モード読出し最大回数

//@ [-10] 2014-10-22 削除(三並) start
//@#define	TEST_LCD_STR_VERTICAL	("\x07\x07\x07\x07\x07\x07\x07\x07")	// 千鳥 縦方向時文字列
//@#define	TEST_LCD_STR_SIDE		("\x07\x07\x07\x07\x07\x07\x07\x07\x07\x07\x07\x07\x07\x07\x07\x07")	// 千鳥 横方向時文字列
//@#define	TEST_LCD_LOW_VERTICAL	(16)				// 千鳥 縦方向時行数
//@#define	TEST_LCD_LOW_SIDE		(8)					// 千鳥 横方向時行数
//@[-10] 2014-10-22 削除(三並) end



/********************************************************************/
/*					割込み関数 宣言									*/
/********************************************************************/

/********************************************************************/
/*					プログラム間共通データ typedef 宣言				*/
/********************************************************************/

/********************************************************************/
/*					モジュール間共通データ typedef 宣言				*/
/********************************************************************/

typedef struct _WATCH_PORT_STATE{// 入力ポート検出状態
	uchar		state_bk;		// 前回状態 
	uchar		h_cnt;			// HIGH検出回数 
	uchar		l_cnt;			// LOW検出回数 
} WATCH_PORT_STATE;

/********************************************************************/
/*					外部関数宣言部									*/
/********************************************************************/

//@[-80] 2014-10-10 変更(吉井) start
//@extern	void 	ini_in_com_dsp(void);			//	表示内部通信(イニシャル)			<B.1>
//@extern	void 	in_com_dsp(void);				//	表示内部通信(メイン)				<B.2>
//@extern	void 	d_in_com_stop_tx(void);			//	表示内部通信(通信停止処理)			<B.3>
extern	void	in_com_pnl(void);				// 内部通信プログラム(パネルカット)	    <COM.PNL.1>
extern	void	ini_in_com_pnl(void);			// イニシャル処理(パネルカット)		    <COM.PNL.2>
//@[-80] 2014-10-10 変更(吉井) end
//@[-80] 2014-10-10 追加(吉井) start
void	uart3_stop(void);						// UART3停止処理					    <COM.UART.4>
//@[-80] 2014-10-10 追加(吉井) end
extern	void 	ini_meter_dsp(void);			//	計測表示(イニシャル)				<C.1>
extern	void 	meter_dsp(void);				//	計測表示							<C.2>
extern	uchar	dsp_proc_trip_inf(void);		//	事故発生イベント表示処理			<C.3>
extern	uchar	dsp_proc_alarm_inf(void);		//	警報発生イベント表示処理			<C.4>
extern	void	ini_set_dsp(void);				//	設定表示(イニシャル)				<D.1>
extern	void	set_dsp(void);					//	設定表示							<D.2>
extern	void	ini_i2c_com(void);				//	I2C通信(イニシャル)					<E.1>
//@[-90] 2014-10-24 変更(吉川) start
//@extern	char	i2c_com(ushort type);			//	I2C通信								<E.2>
extern	char	i2c_com(void);					//	I2C通信								<E.2>
//@[-90] 2014-10-24 変更(吉川) end

//@[-80] 2014-10-10 変更(吉井) start
//@extern	void 	ini_in_com(void);				//	内部通信(イニシャル)				<F.1>
//@extern	void 	in_com(void);					//	内部通信(メイン)					<F.2>
extern  void	in_com_mdu(void);				// 内部通信プログラム(MDUメイン)	    <COM.MDU.1>
extern void	ini_in_com_mdu(void);			// イニシャル処理(MDUメイン)		    <COM.MDU.2>
//@[-80] 2014-10-10 変更(吉井) end
extern	void	ini_bnet(void);					//	B/NET伝送(イニシャル)				<G.1>
extern	void	bnet(void);						//	B/NET伝送(メイン)					<G.2>
//@[-01] 2014-09-01 吉井(追加) start
extern	void	bnet_req_int(void);				//	B/NET受信要求割込み					<G.3>
extern	void	bnet_trx_int(void);				//	B/NET送受信割込み					<G.4>
//@[-01] 2014-09-01 吉井(追加) end
extern	void	ini_cclink(void);				//	CC-Link通信(イニシャル)				<H.1>
extern	void	cclink(void);					//	CC-Link通信(メイン)					<H.2>
//@ [K020][K021-2] 2018-04-23 変更 (吉川）start
//@//@extern	void 	modbus_init(void);				//	Modbus通信(イニシャル)			<I.1>
//@//@extern	void 	modbus(void);					//	Modbus通信(メイン)				<I.2>
extern	void 	modbus_init(void);				//	Modbus通信(イニシャル)				<I.1>
extern	void 	modbus(void);					//	Modbus通信(メイン)					<I.2>
extern	void	modbus_tx_int(void);			//	Modbus送信割込み					<I.3>
extern	void	modbus_rx_int(void);			//	Modbus受信割込み					<I.4>
//@ [K020][K021-2] 2018-04-23 変更 (吉川）end
												//	文字列セット						<Z.x>
extern	void	str_set(uchar page, uchar colblk, const uchar *str, uchar chrtype, uchar pos,uchar image);
extern	void	lcd_disp_setting(void);			//	LCDライブラリ処理中画面				<Z.x>
extern	void	lcd_init(void);					//	LCDライブラリ初期化処理				<Z.x>
extern	void	lcd_power_off(void);			//	LCD電源切断処理						<Z.x>
extern	void	lcd_drv_dat_tx(void);			//	LCDドライバデータ送信処理			<Z.x>
extern	void	lcd_contrast(uchar contrast);	//	コントラスト調整処理				<Z.x>
extern	void	lcd_directn(uchar dire);		//	表示方向設定値処理					<Z.x>
extern	void	lcd_disp_error(void);			//	異常表示画面						<Z.x>
//@extern	void	wait(ushort misecd);			//	ｿﾌﾄｳｪｱｳｪｲﾄ(1ms)					<A.6>
extern	void	lcd_disp_test(void);			//	テスト処理中画面					<Z.x>

//@[-90] 2014-10-24 削除(吉川) start
//@extern	void	LIB_i2c_wr_main_ctl(void);		//	I2C書込み(メイン処理)				<Z.x>
//@extern	void	LIB_i2c_rd_main_ctl(void);		//	I2C読出し(メイン処理)				<Z.x>
//@[-90] 2014-10-24 削除(吉川) end
extern	void	LIB_sw_read(void);				//	スイッチ入力処理					<Z.9>

//@extern	uchar	LIB_watch_init(uchar *time);	//	時計IC初期化処理				<Z.x>
//@extern	void	LIB_wdt_reset(void);			//	WDTリセット						<Z.x>

//@extern	void	LIB_BackLed(uchar on_off,uchar color);	            //	バックライトLED処理			    	<Z.x>
//@extern	ushort	LIB_d_com_tim_read_1ms(uchar pos);		            //	表示用汎用タイマリード(1ms毎)	    <Z.x>
//@extern	void	LIB_d_com_tim_write_1ms(uchar pos, ushort value);	//	表示用汎用タイマライト(1ms毎)	    <Z.x> 

extern	void 	ini_rtcctrl(void);				//	RTC制御(イニシャル)					<J.1>
extern	void 	rtcctrl(void);					//	RTC制御								<J.2>
extern	void 	ini_lib_com(void);				//	共通ライブラリ１(イニシャル)		<K.1>
//@extern	void 	ini_lib_com2(void);				//	共通ライブラリ２(イニシャル)		<L.1>
extern	void 	ini_lib_lcd(void);				//	LCDライブラリ(イニシャル)			<M.1>

extern	void 	int_ucb0rx(void);				// UCB0RX(I2C MODE)割込み処理			<INT.1>
extern	void 	int_ucb0tx(void);				// UCB0TX(I2C MODE)割込み処理			<INT.2>
extern	void 	int_ucb0err(void);				// UCB0ERR(I2C MODE)割込み処理			<INT.3>
extern	void 	int_uca0tx(void);				// UART0送信割込み処理					<INT.4>
extern	void	int_uart3_tx(void);				// UART3送信割込み						<INT.5>
extern	void	int_uart3_rx(void);				// UART3受信割込み						<INT.6>
//@ [-10] 2014-10-22 変更(三並) start
extern	uchar 	test_lcd_dsp(void);				// LCDテスト表示処理					<LIB.LCD.11>
extern	void	lcd_testmode_chk(void);			// LCDテストモード移行判定				<LIB.LCD.12>
//@ [-10] 2014-10-22 変更(三並) end
//@ [B040] 2015-02-13 削除(三並)start
//@//@ [A114] 2015-01-22 追加(三並) start
//@extern void set_lcdsts_teiden(void);			// 計測画面番号補正処理					<A.39>
//@//@ [A114] 2015-01-22 追加(三並) end
//@ [B040] 2015-02-13 削除(三並)end
//@ [D009] 2016-06-15 追加(香川)start
extern	void	init_meter_disp_buff(void);		// 計測項目表示内容初期化関数			<A.46>
//@ [D009] 2016-06-15 追加(香川)end
//@ [D002] 2016-06-21 追加(香川)start
extern	void	init_meterdsp(uchar powerupflg);	// 計測画面初期化関数				<A.45>
//@ [D002] 2016-06-21 追加(香川)end
//@ [D037] 2016-08-18 追加(三並)start
extern	void	meter_disp_init_flg_clr(void);	// 計測画面初期化フラグクリア処理		<A.54>
//@ [D037] 2016-08-18 追加(三並)end
//@ [K021-2] 2018-04-23 追加 (吉川）start
extern	void	modbus_timer_a0_int(void);		// タイマA0割込み処理					<INT.7>
extern	void 	modbus_timer_a2_int(void);		// タイマA2割込み処理					<INT.8>
extern	void 	modbus_timer_a3_int(void);		// タイマA3割込み処理					<INT.9>
//@ [K021-2] 2018-04-23 追加 (吉川）end
extern	void modbus_test(void);


/********************************************************************/
/*					内部関数宣言部									*/
/********************************************************************/
		void 	main(void);						//	メイン								<1.1>
static	void 	start_up(void);					//	起動処理							<1.1.1>
static	void 	wdt_init(void);					//	WDT初期化処理						<1.1.1.1>
static	void 	io_init(void);					//	I/Oポート初期化処理					<1.1.1.2>
static	void 	pmm_init(void);					//	PMM設定処理							<1.1.1.3>
static	void 	set_pmm(void);					//	PMMレジスタ設定処理					<1.1.1.3.1>
static	void 	dcoclk_init(void);				//	DCOCLK発振周波数設定処理			<1.1.1.4>
static	void 	ram_clr(void);					//	RAMクリア処理						<1.1.2>
static	void 	set_rd(void);					//	設定値読込処理						<1.1.3>
static	void 	io_set(uchar com_type);			//	I/Oポート設定処理					<1.1.3.1>
static	void 	ini_func(void);					//	各機能イニシャル処理				<1.1.4>

static	void 	fram_read(void);				//	FRAM読出し処理						<1.1.4.1>
static	void 	back_light_control(void);		//	バックライト点灯処理				<1.1.4.2>

static	void 	chk_oscillation(void);			//	発振障害検出処理					<1.1.5>
static	void 	watch_teiden(void);				//	停電監視処理						<1.1.6>
static	void 	call_func(void);				//	各機能呼び出し処理					<1.1.7>
static	void 	rd_sw(void);					//	SWリード処理						<1.1.8>

static	void 	lcd_ctl(void);					//	LCD制御処理							<1.1.9>
//@ [-10] 2014-10-27 削除(三並) start
//@LCD関連のためlcd_lib.cへ移動
//@static	uchar 	test_lcd_dsp(void);				//	LCDテスト表示処理					<1.1.9.1>
//@ [-10] 2014-10-27 削除(三並) end
static	void 	err_status_chk(void);			//	エラー情報確認処理					<1.1.10>
static	void 	back_led_control(void);			//	バックライトLED制御処理				<1.1.11>

static	void 	reset_pd(void);					//	方向レジスタ再設定処理				<1.1.12>
static	void 	int_ta1(void);					//	タイマA1割込み処理					<1.2>
static	void 	tima1_init(uchar itype);		//	タイマA1初期化処理					<A.1>
//@ [B040] 2015-03-18 追加(三並)start
		uchar 	get_teiden_flg(void);			//	停電フラグ状態取得処理				<A.2>
//@ [B040] 2015-03-18 追加(三並)end
/********************************************************************/
/*					プログラム間共通データ							*/
/********************************************************************/

/********************************************************************/
/*					モジュール間共通データ							*/
/********************************************************************/
__no_init	static	uchar				teiden_state;				// 停電状態
__no_init	static	WATCH_PORT_STATE	watch_teiden_state;			// 停電検出状態
__no_init	static	WATCH_PORT_STATE	watch_clr_wng_state;		// 警報・事故消去要求検出状態

__no_init	static	uchar				back_control_sts;			// バックライト制御ステータス
__no_init	static	uchar				back_light_count;			// バックライト制御ダウンカウンタ
__no_init	static	uchar				old_back_light_lcdbl;		// 前回バックライト点灯方式
//@ [D033] 2016-07-19 追加(三並) start
__no_init	static	uchar				alarm_signal_state;			// 警報バックライト状態(ON:点灯、OFF：消灯)
__no_init	static	uchar				alarm_signal_start;			// 警報バックライト点滅状態(ON：点滅中、OFF：消灯)
//@ [D033] 2016-07-19 追加(三並) end

/********************************************************************/
/*					テーブル宣言部									*/
/********************************************************************/
//@[A105] 2014-12-20 削除(吉井) start
//@// 時計データ初期値
//@static const uchar m_IniTimeTbl[6] = {
//@	0x14,	// 年
//@	0x01,	// 月
//@	0x01,	// 日
//@	0x00,	// 時
//@	0x00,	// 分
//@	0x00	// 秒
//@};
//@[A105] 2014-12-20 削除(吉井) end


typedef struct _EXT_COM_TYPE{	// 外部通信機能設定テーブル用構造体
	uchar		set;			// 通信設定
	uchar		type;			// 通信タイプ
} EXT_COM_TYPE;

#define	EXT_COM_MAX		(5)		// 外部出力機能判定用テーブル

static const EXT_COM_TYPE	ext_com_typeTbl[EXT_COM_MAX] = {
	{0x00,		SYS_NON		},		// 伝送なし
	{0x08,		SYS_BNET	},		// B/NET伝送
	{0x10,		SYS_CCLINK	},		// CC-LInk
	{0x18,		SYS_MODBUS	},		// Modbus
	{0x40,		SYS_WHPLS	}		// 電力量パルス出力
};

/****************************************************************************
 ﾓｼﾞｭｰﾙ名		: メインプログラム 											
 ﾓｼﾞｭｰﾙ番号		: 1.1														
 機能 			: イニシャル処理やメインループ処理を行う。					
 呼出			: void	main(void)											
 引数			: なし														
 戻り値			: なし														
 備考			: なし															
****************************************************************************/
void main(void)
{
	start_up();						/// 起動処理						<1.1.1>
	ram_clr();						/// RAMクリア処理				<1.1.2>
	set_rd();						/// 設定値読込処理				<1.1.3>
//@ [D101] 2016-09-02 追加(三並)start
	tima1_init(NORM);				/// タイマA1初期化				<1.2>
//@ [D101] 2016-09-02 追加(三並)end
	ini_func();						/// 各機能イニシャル処理			<1.1.4>

//@ [D101] 2016-09-02 削除(三並)start
//@	tima1_init(NORM);				/// タイマA1初期化				<1.2>
//@ [D101] 2016-09-02 削除(三並)end
//@ [-10] 2014-11-07 追加(三並) start
	lcd_testmode_chk();			/// LCDテストモード移行判定		<LIB.LCD.12>
//@ [-10] 2014-11-07 追加(三並) end
	// 割込み許可
//@	__enable_interrupt();

	/// メインループ処理
	///Loop 1 start
	for( ; ; )
	{
        LIB_wdt_reset();			////	WDTリセット					<Z.x>

		chk_oscillation();			////	発振障害検出処理			<1.1.5>
		watch_teiden();				////	停電監視処理				<1.1.6>
		call_func();				////	各機能呼び出し処理			<1.1.7>
		rd_sw();					////	SWリード処理				<1.1.8>

		LIB_judge_switch();			////	スイッチ入力判定処理		<LIB.SW.3>
		lcd_ctl();					////	LCD制御処理					<1.1.9>
		err_status_chk();			////	エラー情報確認処理			<1.1.10>
		back_led_control();			////	バックライトLED制御処理		<1.1.11>

		rtcctrl();					////	RTC制御プログラム			<J.2>

//@[-90] 2014-10-24 削除(吉川) start
//@		LIB_i2c_wr_main_ctl();		////	I2C書込み(メイン処理)		<Z.x>
//@		LIB_i2c_rd_main_ctl();		////	I2C読出し(メイン処理)		<Z.x>
//@[-90] 2014-10-24 削除(吉川) end

		reset_pd();					//// 方向レジスタ再設定処理		<1.1.12>

		////【内部通信初期化完了を判定しシステム情報(内部通信初期化)に反映する】
		if(in_com_inf.control.ini_com == in_com_inf.control.ini_com_data)
		{
			sysinf.in_com_ini = ON;		///// 初期化が一旦終了したら状態を維持する
		}
	///Loop 1 end
	}
}

/****************************************************************************
 ﾓｼﾞｭｰﾙ名		: 起動処理 													
 ﾓｼﾞｭｰﾙ番号		: 1.1.1													
 機能 			: DCOCLK発信安定までの起動処理を行う。						
 呼出			: void	start_up(void)										
 引数			: なし														
 戻り値			: なし														
 備考			: なし															
****************************************************************************/
void start_up(void)
{
	/// FLL基準クロックソース・オシレータ・コンデンサ選択
	UCSCTL3 |= SELREF1;						/// REFOCLK
	UCSCTL3 &= ~(SELREF0 + SELREF2);
	UCSCTL6 &= ~(XCAP0 + XCAP1);			/// XCAP

	wdt_init();						/// WDT初期化				<1.1.1.1>
	io_init();						/// I/Oポート初期化			<1.1.1.2>
	tima1_init(INIT_1);				/// タイマA1初期化			<A.2>
	/// XT1発振安定待ちを行う
	///Loop 1 start
	for(;;)
	{
		////【時間経過を割込み要求フラグにて判定(最大WDTアップ時間監視)】
		if((TA1CTL & TAIFG) != 0)			
		{
			TA1CTL &= ~(TAIFG);
			break;
		}
	///Loop 1 end
	}
	UCSCTL3 &= ~(SELREF0 + SELREF1 + SELREF2);		/// 外部水晶使用設定
	UCSCTL7 &= ~(XT2OFFG + XT1LFOFFG + DCOFFG);		/// 発振障害フラグクリア
	SFRIFG1 &= ~(OFIFG);

	pmm_init();						/// PMM設定					<1.1.1.3>
	dcoclk_init();					/// DCOCLK発振周波数設定		<1.1.1.4>
	tima1_init(INIT_2);				/// タイマA1初期化			<A.2>
	/// DCOCLK発振安定待ちを行う
	///Loop 2 start
	for(;;)
	{
		////【時間経過を割込み要求フラグにて判定(最大WDTアップ時間監視)】
		if((TA1CTL & TAIFG) != 0)			
		{
			TA1CTL &= ~(TAIFG);
			break;
		}
	///Loop 2 end
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: WDT初期化処理												
  ﾓｼﾞｭｰﾙ番号	: 1.1.1.1													
  機能 			: 起動時のWDT初期化を行う									
  呼出し		: void wdt_init(void)										
  引数			: なし														
  戻り値		: なし														
  備考			: なし															
 ****************************************************************************/
void wdt_init(void)
{
	SFRIFG1 &= (~(NMIIFG + WDTIFG));		/// 割込み要求クリア
	SFRIE1 &= (~(NMIIE + WDTIE));			/// 割込み禁止(WDモードなのでIEは禁止のままとする)
	WDTCTL = REQ_WDTCTL_START;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: I/Oポート初期化処理										
  ﾓｼﾞｭｰﾙ番号	: 1.1.1.2													
  機能 			: ポートの初期化を行う(外部出力機能=パルス出力)。			
  呼出し		: void io_init(void)										
  引数			: なし														
  戻り値		: なし														
  備考			: なし															
 ****************************************************************************/
void io_init(void)
{
	/// 外部通信=パルス出力として設定する
	P1IE  	=  DEF_P1IE;		/// ポート１(共通)
	P1IES  	=  DEF_P1IES;
	P1SEL0 	=  DEF_P1SEL0;
	P1SEL1 	=  DEF_P1SEL1;
	P1OUT 	=  DEF_P1;
	P1DIR 	=  DEF_P1DIR;

	P2IE  	=  DEF_P2IE;		/// ポート２
	P2IES  	=  DEF_P2IES;
	P2SEL0 	=  DEF_P2SEL0;
	P2OUT 	=  DEF_P2;
	P2DIR 	=  DEF_P2DIR;

	P3SEL0 	=  DEF_P3SEL0;		/// ポート３
	P3OUT 	=  DEF_P3;
	P3DIR 	=  DEF_P3DIR;

	P4SEL0 	=  DEF_P4SEL0;		/// ポート４
	P4OUT 	=  DEF_P4;
	P4DIR 	=  DEF_P4DIR;

	P5SEL0 	=  DEF_P5SEL0;		/// ポート５
	P5OUT 	=  DEF_P5;
	P5DIR 	=  DEF_P5DIR;

	P6SEL0 	=  DEF_P6SEL0;		/// ポート６
	P6OUT 	=  DEF_P6;
	P6DIR 	=  DEF_P6DIR;

	P7SEL0 	=  DEF_P7SEL0;		/// ポート７
	P7OUT 	=  DEF_P7;
	P7DIR 	=  DEF_P7DIR;

	P8SEL0 	=  DEF_P8SEL0;		/// ポート８(共通)
	P8OUT 	=  DEF_P8;
	P8DIR 	=  DEF_P8DIR;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: PMM設定処理												
  ﾓｼﾞｭｰﾙ番号	: 1.1.1.3													
  機能 			: ﾊﾟﾜｰﾏﾈｰｼﾞﾒﾝﾄﾓｼﾞｭｰﾙを設定する。							
  呼出し		: void	pmm_init(void)										
  引数			: なし														
  返値			: なし														
  備考			: PMM設定中のリセットピン機能を、リセット→NMIに変更。		
  				  設定後はリセットに戻す。									
 ****************************************************************************/
void	pmm_init(void)
{
	uint16_t	pmm_status;					/// VCORE切替え結果

//@ [D029] 2016-07-14 追加(三並) start
	/// PMM設定中はリセット機能をNMIに変更
	SFRRPCR |= SYSNMI;						//// SFRRPCR(b0)←1:NMI function set
//@ [D029] 2016-07-14 追加(三並) end

	/// Vcore level 3に上げる
	pmm_status = PMM_STATUS_ERROR;
	///Loop 1 start
	while (pmm_status == PMM_STATUS_ERROR)
	{
		pmm_status = SetVCore(PMMCOREV_3);	//// Set Vcore level 3 to match higher
	///Loop 1 end
	}
//@ 不要かも（外付けICによる電源監視有り）
	set_pmm();								/// PMMレジスタ設定処理		<1.1.1.3.1>

//@ [D029] 2016-07-14 追加(三並) start
	/// PMM設定完了後はリセット機能に戻す
	SFRRPCR &= ~SYSNMI;						//// SFRRPCR(b0)←0:Reset function set
//@ [D029] 2016-07-14 追加(三並) end

}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: PMMレジスタ設定処理										
  ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.1												
  機能 			: PMMレジスタの設定を行う。									
  呼出し		: void set_pmm(void)										
  引数			: なし														
  戻り値		: なし														
  備考			: なし															
 ****************************************************************************/
void set_pmm(void)
{
	/// Vcore level 3 で初期化
	PMMCTL0_H	=	PMMPW_H;					/// 書込みできるようにするおまじない
	PMMCTL1		=	0x0000;						/// 全て予備
	SVSMHCTL	=	0x4705;						/// SVM_Hを有効にし、SVS_Hを有効にする。SVM_Hはﾚﾍﾞﾙ5、SVS_Hはﾚﾍﾞﾙ3

	LIB_wdt_reset();							/// WDTリセット				<Z.x>
	///Loop 1 start
	while ((SVSMHCTL & SVSMHDLYST) != 0)		/// 上記の設定が有効になるのを待つ(最大WDTアップ時間監視)
	{
		;
	///Loop 1 end
	}
	SVSMLCTL	=	0x4703;						/// SVM_Lを有効にし、SVS_Lを有効にする。SVM_Lはﾚﾍﾞﾙ3、SVS_Lはﾚﾍﾞﾙ3

	LIB_wdt_reset();							/// WDTリセット				<Z.x>
	///Loop 2 start
	while ((SVSMLCTL & SVSMLDLYST) != 0)		/// 上記の設定が有効になるのを待つ(最大WDTアップ時間監視)
	{
		;
	///Loop 2 end
	}
	SVSMIO		=	0x0000;						/// 各種出力機能はOFF
	PMMIFG		=	0x0000;						/// 割込み要求ﾌﾗｸﾞは全てｸﾘｱ
	PMMRIE		=	SVSLPE;						/// SVSLで割込み
	PM5CTL0		=	0x0000;						/// LPMx.5で使用しない
	PMMCTL0_H	=	0x00;						/// 書込みのおまじない解除
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: DCOCLK発振周波数設定処理									
  ﾓｼﾞｭｰﾙ番号	: 1.1.1.4													
  機能 			: DCOCLK発振周波数設定する。								
  呼出し		: void dcoclk_init(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし															
 ****************************************************************************/
void dcoclk_init(void)
{
	UCSCTL1		= 0x0060;								/// DCORSEL=10.7～39.0MHz
	UCSCTL2		= 0x1176;								/// 24.576MHz(12.288MHz*2)、分周比:750
														/// 		750=2(FLLD)*375(FLLN:375-1)
	UCSCTL3		= 0x0000;								/// FLL基準クロック設定
														/// 		ソース選択		:XT1CLK
														/// 		ソース分周比	:1/1
	UCSCTL4		= 0x0033;								/// クロックソース選択
														/// 		ACLKソース選択	:XT1CLK
														/// 		SMCLKソース選択	:DCOCLK
														/// 		MCLKソース選択	;DCOCLK
	UCSCTL5		= 0x0000;								/// 全ての分周比:1/1
	UCSCTL6		= 0x01c0;								/// XT2:使用しない、XT1:駆動機能最大、XT1オシレータ:経由、SMCLK:ｵﾝ、XT1:ｵﾝ
	UCSCTL7		&= ~(XT2OFFG + XT1LFOFFG + DCOFFG);		/// オシレータ障害フラグクリア
	UCSCTL8		= 0x070f;								/// MODSC有効、SMCLK有効、MCLK有効、ACLK有効
	SFRIFG1		&= ~OFIFG;								/// Clear fault flags
}

/****************************************************************************
 ﾓｼﾞｭｰﾙ名		: RAMクリア処理												
 ﾓｼﾞｭｰﾙ番号		: 1.1.2													
 機能 			: プログラム間共通データの初期化を行う。					
 呼出			: void	ram_clr(void)										
 引数			: なし														
 戻り値			: なし														
 備考			: スタートアップ内でRAMは0初期化されるため、初期値が0以外の	
 				  共通データを設定する。									
****************************************************************************/
void ram_clr(void)
{
//@[A105] 2014-12-20 削除(吉井) start
//@	uchar	i;												///ローカルデータ：カウンタ
//@[A105] 2014-12-20 削除(吉井) end
	
	/// プログラム間共通データ初期化
	memset(&sysinf, 0x00, sizeof(SYSINF));					/// (1)システム情報
	memset(&meter, 0x00, sizeof(METER));					/// (2)計測値データ
	memset(&set_mon, 0x00, sizeof(SET_MON));				/// (3)設定値モニタデータ
	memset(&trip_inf, 0x00, sizeof(TRIP_INF));				/// (4)事故情報データ
	memset(&alarm_inf, 0x00, sizeof(ALARM_INF));			/// (5)警報情報データ
	memset(&set_req, 0x00, sizeof(SET_REQ));				/// (6)設定要求
	memset(&set_req_buff, 0x00, sizeof(SET_REQ));			/// (7)設定要求バッファ
	memset(&in_com_inf, 0x00, sizeof(IN_COM_INF));			/// (8)内部通信情報
	memset(&com_tim, 0x00, sizeof(COM_TIM));				/// (9)タイマカウンタ
	memset(&time_inf, 0x00, sizeof(TIME_INF));				/// (10)時刻情報

//@	memset(&disp_set_req_buff, 0x00, sizeof(SET_REQ));		// (13)表示器通信設定要求バッファ
	memset(&timed_set, 0x00, sizeof(TIMED_SET));			/// (14)時計設定データ(外部通信用)
	memset(&incom_timed_set, 0x00, sizeof(INCOM_TIMED_SET));/// (15)時計設定データ(内部通信用)
	memset(&dispsts, 0x00, sizeof(DISPSTS));				/// (1)表示状態
	memset(&dispcnt, 0x00, sizeof(DISPCNT));				/// (2)表示制御
	memset(&d_meter, 0x00, sizeof(METER));					/// (3)表示用計測値データ
	memset(&d_set_mon, 0x00, sizeof(SET_MON));				/// (4)表示用設定値モニタデータ
	memset(&d_trip_inf, 0x00, sizeof(TRIP_INF));			/// (5)表示用事故情報データ
	memset(&d_alarm_inf, 0x00, sizeof(ALARM_INF));			/// (6)表示用警報情報データ
	memset(&d_set_req, 0x00, sizeof(SET_REQ));				/// (7)表示用設定要求
	err_status = 0;											/// (8)エラー情報
	memset(&lcd_set, 0x00, sizeof(LCD_SET));				/// (9)LCD設定値
	sw_data = 0;											/// (10)スイッチ判定値
//@ [-50] 2014-10-02 追加(吉井) start
	sw_time = 0;											/// (11)スイッチデータ押下時間(秒)
//@ [-50] 2014-10-02 追加(吉井) end
    
	memset(&d_in_com_inf, 0x00, sizeof(IN_COM_INF));		/// (12)表示用内部通信情報
	memset(&req_inf, 0x00, sizeof(REQ_INF));				/// (14)リクエスト情報
//@	memset(&sig_inf, 0x00, sizeof(SIG_INF));				// (15)信号監視情報
	memset(&lcd_drv_inf, 0x00, sizeof(LCD_DRV_INF));		/// (16)LCDドライバ送信情報
	memset(&test_inf, 0x00, sizeof(TEST_INF));				/// (18)試験情報
	err_status_bef = 0;										/// (19)前回エラー情報
	memset(&err_cnt, 0x00, sizeof(ERR_CNT));				/// (20)エラー情報カウンタ
	memset(&demo_inf, 0x00, sizeof(DEMO_INF));				/// (21)デモモード情報

	memset(&i2c_ctl_inf, 0x00, sizeof(I2C_CTL_INF));		/// (23)I2C制御情報

//@[-80] 2014-10-09 削除(吉井) start
//@	memset(&in_com_sts, 0x00, sizeof(IN_COM_STS));			/// (24)MDUメイン用内部通信ステータス
//@	memset(&d_in_com_sts, 0x00, sizeof(IN_COM_STS));		/// (25)表示用内部通信ステータス
//@[-80] 2014-10-09 削除(吉井) end

//@[A104] 2014-12-05 削除(荒木) start
//	/// タイマカウンタ（内部通信受信タイムアウト）のみ
//	com_tim.tim_1ms[TIM_1MS_ERROR_DISP] = COM_ERROR_TIME_VALUE;
//@[A104] 2014-12-05 削除(荒木) end

//@[A105] 2014-12-20 削除(吉井) start
//@時計データの初期化は、RTCデバイスリセット時に実施する必要がある(RTCデバイスと同期させるため)。
//@よって、本処理から削除する。(ini_func()->ini_rtcctrl()で初期化されるように変更)
//@	/// 時計データ
//@	///Loop 1 start
//@	for(i = 0; i < TIME_DATA_SIZE; i++)
//@	{
//@		time_inf.rtctime[i] = m_IniTimeTbl[i];
//@	///Loop 1 end
//@	}
//@[A105] 2014-12-20 削除(吉井) end

//@[A104] 2014-12-04 追加(荒木) start
	/// 設定値モニタデータ（MDU設定データ（警報保持方式））初期化
	set_mon.mdu.alarm_type = SELF_HOLD;		/// 警報保持

	/// 内部通信情報(送信元情報：親局)初期化
	in_com_inf.sa_inf = SA_MDU;

	/// 内部通信情報
	in_com_inf.control.ini_com_data = INI_COM_MDU_END;
//@[A104] 2014-12-04 追加(荒木) end

	/// 設定値モニタデータ（MDU設定データ（警報保持方式））初期化
	d_set_mon.mdu.alarm_type = SELF_HOLD;		/// 警報保持

	/// 内部通信情報(送信元情報：親局)初期化
	d_in_com_inf.sa_inf = SA_MDU;

	/// 内部通信情報
	d_in_com_inf.control.ini_com_data = INI_COM_MDU_END;

//@ [-50]2014-10-27 追加(三並) start
	/// スイッチ入力前回状態
	sw_last_status = 0x00;
//@ [-50]2014-10-27 追加(三並) end

//@ [D005] 2016-06-16 追加(香川)start
	/// 計測値種別番号（表示画面番号）はmemsetで0クリアされ
	/// 電流に設定されているため、ここでは設定しない
	/// 電流の画面番号に初期値(各相電流現在値)を設定する
	dispsts.meter.lcd.disp_num = 8;
//@ [D005] 2016-06-16 追加(香川)end
//@ [D009] 2016-06-16 追加(香川)start
	/// 計測項目表示内容の初期化
	init_meter_disp_buff();		/// 計測項目表示内容初期化関数	<A.46>
//@ [D009] 2016-06-16 追加(香川)end

//@ [D003] 2016-06-21 追加(香川)start
	/// スイッチ押下状態をクリア
	LIB_clr_switch_status();	/// スイッチ押下状態クリア処理		<LIB.SW.5>
//@ [D003] 2016-06-21 追加(香川)end

//@[A104] 2014-12-04 追加(荒木) start
	/// タイマカウンタ（内部通信受信タイムアウト）のみ
	com_tim.tim_1ms[TIM_1MS_ERROR_DISP] = COM_ERROR_TIME_VALUE;
//@[A104] 2014-12-04 追加(荒木) end

	/// タイマカウンタ(異常表示用)を1分に設定しておく
	com_tim.tim_1ms[D_TIM_1MS_ERROR_DISP] = COM_ERROR_TIME_VALUE;

	/// 信号監視情報(停電状態)を通電に設定
	sig_inf.teiden_sts = TEISTS_TUDEN;

	/// モジュール間共通データ初期化
	/// 停電状態
	teiden_state =  TEISTS_TUDEN;
	/// 停電検出状態
	watch_teiden_state.state_bk =  TEISTS_TUDEN;
	watch_teiden_state.h_cnt = 0;
	watch_teiden_state.l_cnt = 0;
	/// 警報・事故消去要求検出状態
	watch_clr_wng_state.state_bk = REQ_NASHI;
	watch_clr_wng_state.h_cnt = 0;
	watch_clr_wng_state.l_cnt = 0;

	back_control_sts = STATUS_IDLE;		/// バックライト制御ステータス
	back_light_count = BACK_LIGHT_5M;	/// バックライト制御ダウンカウンタ
	old_back_light_lcdbl = 0;			/// 前回バックライト点灯方式
//@ [D033] 2016-07-19 追加(三並) start
	alarm_signal_state = OFF;			/// 警報バックライト状態(OFF：消灯)
	alarm_signal_start = OFF;			/// 警報バックライト点滅状態(OFF：消灯)
//@ [D033] 2016-07-19 追加(三並) end
//@ [D037] 2016-08-18 追加(三並)start
	meter_disp_init_flg_clr();			/// 計測画面初期化フラグクリア処理	<A.54>
//@ [D037] 2016-08-18 追加(三並)end
}

/****************************************************************************
 ﾓｼﾞｭｰﾙ名		: 設定値読込処理											
 ﾓｼﾞｭｰﾙ番号		: 1.1.3													
 機能 			: ポートから設定値を読み込む。								
 呼出			: void	set_rd(void)										
 引数			: なし														
 戻り値			: なし														
 備考			: なし															
****************************************************************************/
void set_rd(void)
{
	uchar	port_state;						///ローカルデータ：ポート状態
	uchar	i;								///ローカルデータ：カウンタ
	
	/// 警報保持方式の取得
	port_state = LIB_port_read((uchar *)&P5IN);
	sysinf.alarm_type_in = (port_state & 0x80) >> 7;

	/// 表示動作モード設定(大形固定)
	dispcnt.disp_mode = DISP_MODE_OUTSIDE;	/// 表示制御(表示動作モード)に1:大形

//@[B010] 2015-02-20 三並(追加) start
	/// P4.6にてLCDメーカーを判定するため、ポートリードする。
  	port_state = LIB_port_read((uchar *)&P4IN);
	///【P4.6がHの場合】
	if( (port_state & PORT_DISPLY_TYPE) == 0 )
	{
		///LCDメーカー種別をUnicorn製を設定する。
		dispcnt.maker = DISP_MAKER_CI;
	}
	///【その他】
	else
	{
		///LCDメーカー種別を 日本精機製を設定する。
		dispcnt.maker = DISP_MAKER_NS;
	}
//@[B010] 2015-02-20 三並(追加) end

	/// 外部出力機能設定
  	port_state = LIB_port_read((uchar *)&P1IN);
	port_state &= 0x58;
	///【範囲外判定】
	if(port_state > ext_com_typeTbl[EXT_COM_MAX - 1].set)	
	{
		sysinf.com_type = SYS_BNET;		//// 範囲外の場合は"B/NET伝送"とする
	}
	///【正常範囲の場合】
	else		
	{
		////Loop 1 start
		for(i = 0; i < EXT_COM_MAX; i++)
		{
			/////【ポート状態が外部通信設定[i]と同じ】
			if(port_state == ext_com_typeTbl[i].set)
			{
				sysinf.com_type = ext_com_typeTbl[i].type;
			}
		////Loop 1 end
		}
	}
	io_set(sysinf.com_type);		/// I/Oポート設定		<1.1.3.1>
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: I/Oポート設定処理											
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.1													
  機能 			: 外部出力機能確定後、I/Oポートを再設定する。				
  呼出し		: void io_set(uchar com_type)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし															
 ****************************************************************************/
void io_set(
uchar com_type					//外部通信タイプ
)
{
	///【外部出力機能=伝送なし又は、パルス出力】
	if((com_type == SYS_NON) || (com_type == SYS_WHPLS))
	{
//@ [K021-2] 2018-08-06 変更 (三並）start
		//※デフォルトだとMODBUS端末時にポート初期化時にUART送信されるため、
		//  共通の初期設定をMODBUSの設定に合わせた。
		////パルス出力の設定(P3ポートを全て出力に設定)
		P3DIR 	=  DEF_P3DIR_PLS;
//@ [K021-2] 2018-08-06 変更 (三並）end
		////return
		return;
	}
	///【外部出力機能=B/NET】
	if(com_type == SYS_BNET)
	{
		P2IE  	=  DEF_P2IE_BN;		////	ポート２
		P2IES  	=  DEF_P2IES_BN;
		P2SEL0 	=  DEF_P2SEL0_BN;
		P2OUT 	=  DEF_P2_BN;
		P2DIR 	=  DEF_P2DIR_BN;

		P3SEL0 	=  DEF_P3SEL0_BN;	////	ポート３
		P3OUT 	=  DEF_P3_BN;
		P3DIR 	=  DEF_P3DIR_BN;

		P4SEL0 	=  DEF_P4SEL0_BN;	////	ポート４
		P4OUT 	=  DEF_P4_BN;
		P4DIR 	=  DEF_P4DIR_BN;

		P5SEL0 	=  DEF_P5SEL0_BN;	////	ポート５
		P5OUT 	=  DEF_P5_BN;
		P5DIR 	=  DEF_P5DIR_BN;

		P6SEL0 	=  DEF_P6SEL0_BN;	////	ポート６
		P6OUT 	=  DEF_P6_BN;
		P6DIR 	=  DEF_P6DIR_BN;

		P7SEL0 	=  DEF_P7SEL0_BN;	////	ポート７
		P7OUT 	=  DEF_P7_BN;
		P7DIR 	=  DEF_P7DIR_BN;
	}
	///【外部出力機能=CC-Link】
	else if(com_type == SYS_CCLINK)
	{
		P2IE  	=  DEF_P2IE_CC;		////	ポート２
		P2IES  	=  DEF_P2IES_CC;
		P2SEL0 	=  DEF_P2SEL0_CC;
		P2OUT 	=  DEF_P2_CC;
		P2DIR 	=  DEF_P2DIR_CC;

		P3SEL0 	=  DEF_P3SEL0_CC;	////	ポート３
		P3OUT 	=  DEF_P3_CC;
		P3DIR 	=  DEF_P3DIR_CC;

		P4SEL0 	=  DEF_P4SEL0_CC;	////	ポート４
		P4OUT 	=  DEF_P4_CC;
		P4DIR 	=  DEF_P4DIR_CC;

		P5SEL0 	=  DEF_P5SEL0_CC;	////	ポート５
		P5OUT 	=  DEF_P5_CC;
		P5DIR 	=  DEF_P5DIR_CC;

		P6SEL0 	=  DEF_P6SEL0_CC;	////	ポート６
		P6OUT 	=  DEF_P6_CC;
		P6DIR 	=  DEF_P6DIR_CC;

		P7SEL0 	=  DEF_P7SEL0_CC;	////	ポート７
		P7OUT 	=  DEF_P7_CC;
		P7DIR 	=  DEF_P7DIR_CC;
	}
	///【外部出力機能=Modbus】
	else
	{
		P2IE  	=  DEF_P2IE_MD;		////	ポート２
		P2IES  	=  DEF_P2IES_MD;
		P2SEL0 	=  DEF_P2SEL0_MD;
		P2OUT 	=  DEF_P2_MD;
		P2DIR 	=  DEF_P2DIR_MD;

		P3SEL0 	=  DEF_P3SEL0_MD;	////	ポート３
		P3OUT 	=  DEF_P3_MD;
		P3DIR 	=  DEF_P3DIR_MD;

		P4SEL0 	=  DEF_P4SEL0_MD;	////	ポート４
		P4OUT 	=  DEF_P4_MD;
		P4DIR 	=  DEF_P4DIR_MD;

		P5SEL0 	=  DEF_P5SEL0_MD;	////	ポート５
		P5OUT 	=  DEF_P5_MD;
		P5DIR 	=  DEF_P5DIR_MD;

		P6SEL0 	=  DEF_P6SEL0_MD;	////	ポート６
		P6OUT 	=  DEF_P6_MD;
		P6DIR 	=  DEF_P6DIR_MD;

		P7SEL0 	=  DEF_P7SEL0_MD;	////	ポート７
		P7OUT 	=  DEF_P7_MD;
		P7DIR 	=  DEF_P7DIR_MD;
	}
}

/****************************************************************************
 ﾓｼﾞｭｰﾙ名		: 各機能イニシャル処理										
 ﾓｼﾞｭｰﾙ番号		: 1.1.4													
 機能 			: 各機能のイニシャル処理を行う。							
 呼出			: void	ini_func(void)										
 引数			: なし														
 戻り値			: なし														
 備考			: なし															
****************************************************************************/
void ini_func(void)
{
	P3OUT |= 0x01;				/// 	省電力信号をHIGH出力

//@[-80] 2014-10-10 変更(吉井) start
//@	ini_in_com_dsp();			///	表示内部通信(イニシャル)			<B.1>
	ini_in_com_pnl();			///	イニシャル処理(パネルカット)	    <COM.PNL.2>
//@[-80] 2014-10-10 変更(吉井) end
	ini_meter_dsp();			///	計測表示(イニシャル)				<C.1>
	ini_set_dsp();				///	設定表示(イニシャル)				<D.1>
	ini_i2c_com();				///	I2C通信(イニシャル)					<E.1>
	ini_rtcctrl();				///	RTC制御(イニシャル)					<J.1>
//@[-80] 2014-10-10 変更(吉井) start
//@	ini_in_com();				///	内部通信(イニシャル)				<F.1>
	ini_in_com_mdu();			///	イニシャル処理(MDUメイン)		    <COM.MDU.2>
//@[-80] 2014-10-10 変更(吉井) end
	lcd_init();					///	LCDライブラリ(イニシャル)			<H.1>
	ini_lib_com();				///	共通ライブラリ１(イニシャル)		<K.1>
//@	ini_lib_com2();				//	共通ライブラリ２(イニシャル)		<L.1>
	ini_lib_lcd();				///	LCDライブラリ(イニシャル)			<M.1>

	///【システム情報伝送タイプ】
	switch(sysinf.com_type)
	{
		////【伝送なし】
		case SYS_NON:		
			///// 予約
			break;
		////【B/NET】
		case SYS_BNET:		
			ini_bnet();					/////	B/NET伝送(イニシャル)	<G.1>
			break;
		////【CC-Link】
		case SYS_CCLINK:	
			ini_cclink();				/////	CC-Link通信(イニシャル)	<H.1>
			break;
		////【Modbus】
		case SYS_MODBUS:	
//@ [K020] 2018-04-23 変更 (吉川）start
//@//@将来用
//@//@			modbus_init();				/////	Modbus通信(イニシャル)	<I.1>
			modbus_init();				/////	Modbus通信(イニシャル)	<I.1>
//@ [K020] 2018-04-23 変更 (吉川）end
			break;
		////【その他】
		default:
			///// 処理なし
			break;
	}

	/// 割込み許可
	__enable_interrupt();

	fram_read();					/// FRAM読出し処理					<1.1.4.1>
//@ [D037] 2016-08-18 削除(三並)start
//※ここで計測画面初期化を行うと内部通信のVerが未取得の為、Ver判定が必ずVer.1になる。
//※内部通信のイニシャル通信完了時に本関数を呼出。
//@//@ [D002] 2016-06-13 追加(香川)start
//@	init_meterdsp(ON);				/// 計測画面初期化関数				<A.45>
//@//@ [D002] 2016-06-13 追加(香川)end
//@ [D037] 2016-08-18 削除(三並)end
	back_light_control();			/// バックライト点灯処理			<1.1.4.2>
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: FRAM読出し処理											
  ﾓｼﾞｭｰﾙ番号	: 1.1.4.1													
  機能 			: FRAM記憶データを読出し、内部RAM領域に設定する				
  呼出し		: void fram_read(void)										
  引数			: なし														
  戻り値		: なし														
  備考			: [H002]：ITEM_Sから電力量(回生)を削除対応について			
                  FRAM内に電力量(回生)の情報がある場合、パネルカット内表示器では
                  本処理内で初期化するが、計測表示ユニットでは、画面遷移毎に
                  チェックする作りとなっている。そのため本関数ではチェックなし。
****************************************************************************/
void fram_read(void)
{
	uchar		loop_cnt;		///ローカルデータ：ループカウンタ
	ushort*		pUSdata;		///ローカルデータ：設定値格納ポインタ
	uchar*		pUCdata;		///ローカルデータ：表示状態格納ポインタ
	char		err_st = 0;		///ローカルデータ：エラー値=0
	char		err_chk;		///ローカルデータ：範囲外エラーの場合ON(1)とする
//@ [B040] 2015-02-13 変更(三並)start
//@	/// リクエスト情報(FRAM読込み要求)をON
//@	req_inf.request.eeprom_read = ON;
//@	/// リクエスト情報(FRAM読書き項目)を全領域に設定
//@	req_inf.req_detail.eeprom_rw = EEP_ALL_PAGE;
//@
//@//@[-90] 2014-10-24 変更(吉川) start
//@//@	err_st = i2c_com(ON);	/// I2Cプログラムメイン処理の実行 <E.2>
//@	err_st = i2c_com();		/// I2Cプログラムメイン処理の実行 <E.2>
//@//@[-90] 2014-10-24 変更(吉川) end
	/*全FRAM領域を読み込む為、エラー無しを設定しておく*/
	/*１つでもエラーが発生した場合は、エラーを設定し既存のエラー処理へ流す*/
	err_st = RET_COMPLETE;

	///Loop 0 start
	for(loop_cnt = 0; loop_cnt < EEP_ALL_PAGE ;loop_cnt++)
	{
		//// リクエスト情報(FRAM読込み要求)をON
		req_inf.request.eeprom_read = ON;
		//// リクエスト情報(FRAM読書き項目)をEEP_LCD_SET～EEP_FREE_SET4Pまでループする。
		req_inf.req_detail.eeprom_rw = loop_cnt;
		//// I2Cプログラムメイン処理の実行 <E.2>
		err_chk = i2c_com();
		////【I2Cプログラムメイン処理でエラーが発生した場合】
		if(err_chk != RET_COMPLETE )
		{
			/////FRAM読み込み結果(エラー)をエラー値にセットする。
			err_st = err_chk;
		}
	}
	///Loop 0 end
//@ [B040] 2015-02-13 変更(三並)end

	///【I2Cプログラムの戻り値でエラー発生した場合は内部領域を全て初期値とする】
	if ( err_st != RET_COMPLETE)
	{
		//// データ初期化
		////Loop 1 start
		for ( loop_cnt = 0; loop_cnt < CHECK_TBL_MAX; loop_cnt++ )
		{
			///// LCD設定値格納ポインタ取得
			pUSdata = eeprom_lcd_chk_tbl[loop_cnt].p_UsData;
			/////【NULL以外の場合は初期化 (NULLの場合はLCD設定値初期化終了する)】
			if ( pUSdata != NULL )
			{
				////// LCD設定値初期値設定
				*pUSdata = eeprom_lcd_chk_tbl[loop_cnt].ini_data;
			}
			///// 表示状態格納ポインタ取得
			pUCdata = eeprom_disp_chk_tbl[loop_cnt].p_UcData;
//@ [D006] 2016-06-16 変更(香川) start
//@			///// 表示状態初期値設定
//@			*pUCdata = eeprom_disp_chk_tbl[loop_cnt].ini_data;
			/////【NULL以外の場合は初期化 (NULLの場合は表示状態初期化終了する)】
			if ( pUCdata != NULL )
			{
				////// 表示状態初期値設定
				*pUCdata = eeprom_disp_chk_tbl[loop_cnt].ini_data;
			}
//@ [D006] 2016-06-16 変更(香川) end
		////Loop 1 end
		}

		//// eeprom_lcd_chk_tblにないので個別に初期化する（REQ_EEP_TOTALとeeprom_lcd_chk_tblの差分）
		//// 表示状態記憶値、エラー情報、ITEM表示有無設定状態記憶値、FREE画面登録内容記憶

		//// 表示状態(画面番号)初期化
//@ [D005] 2016-06-16 変更(香川) start
//@		dispsts.meter.lcd.disp_num = 0;
		dispsts.meter.lcd.disp_num = 8;
//@ [D005] 2016-06-16 変更(香川) end

		//// エラー情報設定
		err_status = 0;						//// エラー情報リセット
		//// 前回エラー情報をリセット
		err_status_bef = 0;

//@ [F031] 2016-12-15 変更(吉井) start
		//// ISEL設定値へ初期値を設定する。
		lcd_set.lcd3.meter_view = SET_ISEL_DEFAULT;

		//// FREEはALL 0で問題ないため処理なし。

//@ [F031] 2016-12-15 変更(吉井) end

	}
	///【I2Cプログラム正常な場合】
	else
	{
		err_chk = OFF;		//// 範囲外エラーなしセット

		//// 各データ範囲チェックを行い範囲外の場合は初期値を設定する
		////Loop 2 start
		for ( loop_cnt = 0; loop_cnt < CHECK_TBL_MAX; loop_cnt++ )
		{
			///// LCD設定値格納ポインタ取得
			pUSdata = eeprom_lcd_chk_tbl[loop_cnt].p_UsData;
			/////【NULL以外の場合は範囲チェック (NULLの場合は終了なので、範囲チェックを行わない)】
			if ( pUSdata != NULL )
			{
				//////【範囲外チェックを行う】
				if ( (eeprom_lcd_chk_tbl[loop_cnt].min_data > *pUSdata ) || (eeprom_lcd_chk_tbl[loop_cnt].max_data < *pUSdata ) )
				{
					///////範囲外の場合初期値を設定する
					*pUSdata = eeprom_lcd_chk_tbl[loop_cnt].ini_data;
					err_chk = ON;		/////// 範囲外エラーありセット
				}
			}
		////Loop 2 end
		}
		//// 各データ範囲チェックを行い範囲外の場合は初期値を設定する
		////Loop 3 start
		for ( loop_cnt = 0; loop_cnt < CHECK_TBL_MAX; loop_cnt++ )
		{
			///// 表示状態格納ポインタ取得
			pUCdata = eeprom_disp_chk_tbl[loop_cnt].p_UcData;
			/////【メインメニュー番号が0以外の場合は初期化する】
			if ( loop_cnt == 0 )
			{	
				//////【メインメニュー番号が0以外】
				if ( dispsts.meter.lcd.main_menu != 0 )
				{
					/////// 表示状態(メインメニュー番号)の初期化
					dispsts.meter.lcd.main_menu = 0;
					/////// 表示状態(計測値表示有無)の初期化
//@ [D002] 2016-06-16 変更(香川) start
//@					dispsts.meter.lcd.disp_on_off = 0;
					dispsts.meter.lcd.disp_on_off = 1;
//@ [D002] 2016-06-16 変更(香川) end
					/////// 表示状態(計測値種別番号)の初期化
					dispsts.meter.lcd.meter_num = 0;
					/////// 表示状態(画面番号)の初期化
//@ [D005] 2016-06-16 変更(香川) start
//@					dispsts.meter.lcd.disp_num = 0;
					dispsts.meter.lcd.disp_num = 8;
//@ [D005] 2016-06-16 変更(香川) end
					/////// 表示状態格納ポインタの更新
					loop_cnt = 3;
					pUCdata = eeprom_disp_chk_tbl[loop_cnt].p_UcData;
				}
			}
//@ [D006] 2016-06-16 変更(香川) start
//@			/////【範囲外チェックを行う】
//@			if ( (eeprom_disp_chk_tbl[loop_cnt].min_data > *pUCdata ) || (eeprom_disp_chk_tbl[loop_cnt].max_data < *pUCdata ) )
//@			{
//@				//////範囲外の場合初期値を設定する
//@				*pUCdata = eeprom_disp_chk_tbl[loop_cnt].ini_data;
//@				err_chk = ON;		////// 範囲外エラーありセット
//@			}
			/////【NULL以外の場合は範囲チェック (NULLの場合は終了なので、範囲チェックを行わない)】
			if ( pUCdata != NULL )
			{
				//////【範囲外チェックを行う】
				if ( (eeprom_disp_chk_tbl[loop_cnt].min_data > *pUCdata ) || (eeprom_disp_chk_tbl[loop_cnt].max_data < *pUCdata ) )
				{
					///////範囲外の場合初期値を設定する
					*pUCdata = eeprom_disp_chk_tbl[loop_cnt].ini_data;
					err_chk = ON;		/////// 範囲外エラーありセット
				}
			}
//@ [D006] 2016-06-16 変更(香川) end
		////Loop 3 end
		}
		
		////【画面番号の範囲チェック(計測値種別より範囲を取得する)】
		if ( ( disp_status_chk[dispsts.meter.lcd.meter_num].min_data > dispsts.meter.lcd.disp_num ) ||
			 ( disp_status_chk[dispsts.meter.lcd.meter_num].max_data < dispsts.meter.lcd.disp_num ) )
		{
			///// 範囲外の場合
			dispsts.meter.lcd.disp_num = disp_status_chk[dispsts.meter.lcd.meter_num].ini_data;
			err_chk = ON;		///// 範囲外エラーありセット
		}
		////【範囲外エラーありの場合EEPROM読出しエラーカウンタを更新する。】
		if (err_chk != OFF)
		{
			err_cnt.eeprom_rd++;		///// EEPROM読出しエラーカウンタ＋１更新
		}
		//// 前回エラー情報へコピー
		err_status_bef = err_status;
	}
//@ [-10] 2014-10-03 削除(三並) start
//@	//【表示制御(表示動作モード)が1:大形表示の場合】
//@	if ( DISP_MODE_OUTSIDE == dispcnt.disp_mode )
//@	{
//@	// LCD設定値(設定データ(表示方向))に横方向-2を設定する
//@		lcd_set.lcd1.directin = SET_LCD_CORSS2;
//@		lcd_set.lcd1.directin = SET_LCD_CORSS;
//@	}
//@ [-10] 2014-10-03 削除(三並) end
	/// 設定値モニタデータへコピー
	d_set_mon.etr.etr1.btype = (ushort)dispsts.meter.lcd.btype;			/// 遮断器種別
	d_set_mon.etr.etr1.pole  = (ushort)dispsts.meter.lcd.pole;			/// 極数
	d_set_mon.etr.etr1.utype = (ushort)dispsts.meter.lcd.utype;			/// 用途別種別
	
	/// コントラスト設定処理
	lcd_contrast(lcd_set.lcd1.contrast);								/// コントラスト調整処理			<Z.x>
	/// 表示方向設定処理
	lcd_directn(lcd_set.lcd1.directin);									/// 表示方向設定値処理			<Z.x>
//@ [-11] 2014-10-28 追加(三並) start
	///【ISEL設定値が範囲外の場合、初期値に戻す。】
	if( lcd_set.lcd3.meter_view > SET_ISEL_DEFAULT){
		//// ISEL設定値へ初期値を設定する。
		lcd_set.lcd3.meter_view = SET_ISEL_DEFAULT;
	}
	/// FSEL設定値範囲チェック
	/// Loop4 start
	for ( loop_cnt = 0; loop_cnt < SET_DSP_FREE_PAGE_MAX; loop_cnt++ )
	{
		////ITEM最大値チェック
		////【ITEMが最大値より大きい場合、初期値に戻す。】
		if( lcd_set.lcd3.meter_free_sel[loop_cnt][SET_FREE_ITEM] >= SET_FREE_ITEM_MAX)
		{
			///// FREE_S[ITEM]へ初期値を設定する。
			lcd_set.lcd3.meter_free_sel[loop_cnt][SET_FREE_ITEM] = SET_FREE_NOTHING;
			///// FREE_S[PHASE]へ初期値を設定する。
			lcd_set.lcd3.meter_free_sel[loop_cnt][SET_FREE_PHASE] = SET_FREE_NOTHING;
			///// FREE_S[VALUE]へ初期値を設定する。
			lcd_set.lcd3.meter_free_sel[loop_cnt][SET_FREE_VALUE] = SET_FREE_NOTHING;
		}
		////PHASE最大値チェック
		////【PHASEが最大値より大きい場合、初期値に戻す。】
		else if( lcd_set.lcd3.meter_free_sel[loop_cnt][SET_FREE_PHASE] >= SET_FREE_PHASE_MAX)
		{
			///// FREE_S[PHASE]へ初期値を設定する。
			lcd_set.lcd3.meter_free_sel[loop_cnt][SET_FREE_PHASE] = SET_FREE_NOTHING;
			///// FREE_S[VALUE]へ初期値を設定する。
			lcd_set.lcd3.meter_free_sel[loop_cnt][SET_FREE_VALUE] = SET_FREE_NOTHING;
		}
		////VALUE最大値チェック
		////【VALUEが最大値より大きい場合、初期値に戻す。】
		else if( lcd_set.lcd3.meter_free_sel[loop_cnt][SET_FREE_VALUE] >= SET_FREE_VALUE_MAX)
		{
			///// FREE_S[VALUE]へ初期値を設定する。
			lcd_set.lcd3.meter_free_sel[loop_cnt][SET_FREE_VALUE] = SET_FREE_NOTHING;
		}
		////最大値チェックOK
		else
		{
			//無処理
		}
	/// Loop4 end
	}
	
	
//@ [-11] 2014-10-28 追加(三並) end
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: バックライト点灯処理										
  ﾓｼﾞｭｰﾙ番号	: 1.1.4.2													
  機能 			: バックライトの点灯/消灯の設定を行う						
  呼出し		: void back_light_control(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし															
 ****************************************************************************/
void back_light_control(void)
{
	///【バックライト点灯方式が消灯でない場合】
	if ( lcd_set.lcd1.lcdbl != SET_LCD_BK_OFF )
	{
		//// 白色バックライト点灯
		LIB_BackLed(ON,COLOR_WHT);										//// バックライトLED処理の実行	<Z.x>
	}
	/// 赤色バックライト消灯
	LIB_BackLed(OFF,COLOR_RED);											/// バックライトLED処理の実行	<Z.x>
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 発振障害検出処理											
  ﾓｼﾞｭｰﾙ番号	: 1.1.5														
  機能 			: 発振が正常となった場合に復帰できるよう、発振障害フラグを	
  				  クリアしておく。											
  呼出し		: void	chk_oscillation(void)								
  引数			: なし														
  返値			: なし														
  備考			: なし														
 ****************************************************************************/
void chk_oscillation(void)
{
	UCSCTL7 &= ~(XT2OFFG + XT1LFOFFG + DCOFFG);			/// Clear XT2,XT1,DCO fault flags
	SFRIFG1 &= ~OFIFG;									/// Clear fault flags
}

/****************************************************************************
 ﾓｼﾞｭｰﾙ名		: 停電監視処理												
 ﾓｼﾞｭｰﾙ番号		: 1.1.6													
 機能 			: 停電中の復電処理を行う。									
 呼出			: void	watch_teiden(void)									
 引数			: なし														
 戻り値			: なし														
 備考			: なし															
****************************************************************************/
void watch_teiden(void)
{
	istate_t	interrupt_flag;				/// ローカルデータ：割込み状態フラグ
	uchar	teiden_f;						/// ローカルデータ：停電フラグ
	///Loop 1 start
	for( ; ; )
	{
		interrupt_flag = __get_interrupt_state();
		__disable_interrupt();							//// 割込み禁止
		teiden_f = sysinf.lop_flg;						//// システム情報(停電フラグ)を退避
		__set_interrupt_state(interrupt_flag);			//// 割込み復活
		////【停電の場合】
		if(teiden_f == TEISTS_TEIDEN)	
		{
			/////【状態が通電の時】
			if(teiden_state ==  TEISTS_TUDEN)
			{
//@ [B040] 2015-02-13 変更(三並)start
//@				////// 設定値モニタデータをコピーする。
//@				dispsts.meter.lcd.btype = (uchar)set_mon.etr.etr1.btype;	//////  遮断器種別
//@				dispsts.meter.lcd.pole  = (uchar)set_mon.etr.etr1.pole;		//////  極数
//@				dispsts.meter.lcd.utype = (uchar)set_mon.etr.etr1.utype;	//////  用途別種別
//@//@ [A114] 2015-01-22 追加(三並) start
//@				////// 計測画面番号補正処理 <A.39>を呼出し、表示状態を記憶用に設定する。
//@				set_lcdsts_teiden();
//@//@ [A114] 2015-01-22 追加(三並) end
//@				////// 停電状態設定
//@				sig_inf.teiden_sts = TEISTS_TEIDEN;							////// 信号監視情報(停電状態) ← 停電
//@				////// リクエスト情報(EEPROM書込み要求)をON
//@				req_inf.request.eeprom_write = ON;
//@				////// リクエスト情報(EEPROM読書き項目)を表示状態記憶に設定
//@				req_inf.req_detail.eeprom_rw = EEP_DISPSTS;
//@//@[-90] 2014-10-24 変更(吉川) start
//@//@				i2c_com(ON);												////// I2Cプログラムメイン処理の実行		<E.2>
//@				i2c_com();													////// I2Cプログラムメイン処理の実行		<E.2>
//@//@[-90] 2014-10-24 変更(吉川) end
                sig_inf.teiden_sts = TEISTS_TEIDEN;							////// 信号監視情報(停電状態) ← 停電
                UCB0CTL1 |= UCTXSTP;										////// ストップコンディションを出力する。(UCB0CTL(b2:UCTXSTP)＝1)
//@ [B040] 2015-02-13 変更(三並)end

				////// 内部通信機能停止
//@[-80] 2014-10-10 変更(吉井) start
//@				d_in_com_stop_tx();											////// 内部通信プログラム(通信停止処理)		<B.3>
                uart3_stop();	    							            // UART3停止処理					        <COM.UART.4>
//@[-80] 2014-10-10 変更(吉井) end

				////// 白色バックライト消灯
				LIB_BackLed(OFF,COLOR_WHT);									////// バックライトLED処理の実行			<Z.x>
				////// 赤色バックライト消灯
				LIB_BackLed(OFF,COLOR_RED);									////// バックライトLED処理の実行			<Z.x>
				////// LCD電源切断
				lcd_power_off();											////// LCD電源切断処理の実行				<Z.x>

				interrupt_flag = __get_interrupt_state();
				__disable_interrupt();								////// 割込み禁止
				teiden_state = TEISTS_TEIDEN;
				__set_interrupt_state(interrupt_flag);				////// 割込み復活
			}
			LIB_wdt_reset();										///// WDTリセット				<Z.x>
		}
		///【通電の場合】
		else	
		{
			///// 停電状態設定
			sig_inf.teiden_sts = TEISTS_TUDEN;				///// 信号監視情報(停電状態) ← 通電

			interrupt_flag = __get_interrupt_state();
			__disable_interrupt();							///// 割込み禁止
			/////【状態が停電の時】
			if(teiden_state == TEISTS_TEIDEN)
			{
				////// 復電(停電から通電に切り替わった)
				teiden_state =  TEISTS_TUDEN;
				__set_interrupt_state(interrupt_flag);		////// 割込み復活(不要)
				//////Loop 2 start
				for (;;)
				{
					/////// ソフトウェアリセットまではまり込む
				//////Loop 2 end
				}
			}
			/////【その他】
			else
			{
				__set_interrupt_state(interrupt_flag);			////// 割込み復活
			}
			break;		///// 通電中はループを抜ける
		}
	///Loop 1 end
	}
}

/****************************************************************************
 ﾓｼﾞｭｰﾙ名		: 各機能呼び出し処理										
 ﾓｼﾞｭｰﾙ番号		: 1.1.7													
 機能 			: 各機能のメインプログラムを呼び出す。						
 呼出			: void	call_func(void)										
 引数			: なし														
 戻り値			: なし														
 備考			: なし															
****************************************************************************/
void call_func(void)
{
//@[-80] 2014-10-10 変更(吉井) start
//@	in_com_dsp();			///	ローカルデータ：表示内部通信(メイン)	<B.2>
	in_com_pnl();			///	内部通信(パネルカット)	                <COM.PNL.1>
//@[-80] 2014-10-10 変更(吉井) end
//@[-90] 2014-10-24 削除(吉川) start
//@	i2c_com(OFF);			///	ローカルデータ：I2C通信(メイン)			<E.2>
//@[-90] 2014-10-24 削除(吉川) end
//@[-80] 2014-10-10 変更(吉井) start
//@	in_com();				///	ローカルデータ：内部通信(メイン)		<F.2>
	in_com_mdu();			///	内部通信(MDUメイン)	                    <COM.MDU.1>
//@[-80] 2014-10-10 変更(吉井) end
	///【伝送タイプ】
	switch(sysinf.com_type)
	{
		////【伝送なし】
		case SYS_NON:		
			///// 予約
			break;
		////【B/NET】
		case SYS_BNET:		
			bnet();						/////	B/NET伝送(メイン)			<G.2>
			break;
		////【CC-Link】
		case SYS_CCLINK:	
			cclink();					/////	CC-Link通信(メイン)			<H.2>
			break;
		////【Modbus】
		case SYS_MODBUS:	
//@ [K020] 2018-04-23 変更 (吉川）start
//@//@将来用
//@//@			modbus();					/////	Modbus通信(メイン)			<I.2>
			modbus();					/////	Modbus通信(メイン)			<I.2>
//@ [K020] 2018-04-23 変更 (吉川）end
			break;
		////【その他】
		default:
			//// 処理なし
			break;
	}
}

/****************************************************************************
 ﾓｼﾞｭｰﾙ名		: SWリード処理												
 ﾓｼﾞｭｰﾙ番号		: 1.1.8													
 機能 			: マスタがMDU以外の場合、警報リセット・事故原因消去信号入力（P4.7）を監視し、HIGHを検出したら警報・事故消去要求ありとする。
 呼出			: void	rd_sw(void)											
 引数			: なし														
 戻り値			: なし														
 備考			: なし															
****************************************************************************/
void rd_sw(void)
{
	///【内部通信初期化が完了かつマスタがMDU以外なら実行】
	if((sysinf.in_com_ini == ON) && (sysinf.mas_type != TYPE_MDU))	
	{
		////【50msecタイマがタイムアップ】
		if(LIB_com_tim_read_1ms(TIM_1MS_SW_READ_CYC) <= TIME_UP)
		{
			LIB_com_tim_write_1ms(TIM_1MS_SW_READ_CYC, SW_READ_CYC_TIMEOUT);
			/////【警報リセット・事故原因消去信号入力（P47）がHIGH】
			if((P4IN & 0x80) == 0x80)		
			{
				watch_clr_wng_state.l_cnt = 0;
				watch_clr_wng_state.h_cnt++;
				//////【HIGH検出回数が警報・事故消去要求検出回数以上】
				if(watch_clr_wng_state.h_cnt >= MAX_WATCH_CLRWNG)
				{
					watch_clr_wng_state.h_cnt = MAX_WATCH_CLRWNG;
					///////【前回状態が要求なし】
					if(watch_clr_wng_state.state_bk == REQ_NASHI)	
					{
						//////// システム情報(警報・事故消去要求) ← 1(要求あり)
						sysinf.alres_req = REQ_ARI;
					}
					/////// 前回状態を要求ありにする
					watch_clr_wng_state.state_bk = REQ_ARI;
				}
			}
			/////【警報リセット・事故原因消去信号入力（P47）がLOW】
			else			
			{
				watch_clr_wng_state.h_cnt = 0;
				watch_clr_wng_state.l_cnt++;
				//////【LOW検出回数が警報・事故消去要求検出回数以上】
				if(watch_clr_wng_state.l_cnt >= MAX_WATCH_CLRWNG)
				{
					watch_clr_wng_state.l_cnt = MAX_WATCH_CLRWNG;

					/////// 前回状態を要求なしにする
					watch_clr_wng_state.state_bk = REQ_NASHI;
				}
			}
		}
	}
}

/****************************************************************************
 ﾓｼﾞｭｰﾙ名		: LCD制御処理												
 ﾓｼﾞｭｰﾙ番号		: 1.1.9													
 機能 			: LCD表示を制御する。										
 呼出			: void	lcd_ctl(void)										
 引数			: なし														
 戻り値			: なし														
 備考			: なし															
****************************************************************************/
void lcd_ctl(void)
{
	istate_t	interrupt_flag;				/// ローカルデータ：割込み状態フラグ
	ushort		tim_read;					/// ローカルデータ：タイマリード
	uchar		ret;						/// ローカルデータ：戻り値
//@ [-80] 2014-10-16 変更(吉井) start
//@	uchar		ini_com;					/// ローカルデータ：初期通信状態
	uchar		ini_com_mdu;				/// ローカルデータ：初期通信状態(MDUメイン)
	uchar		ini_com_pnl;				/// ローカルデータ：初期通信状態(パネルカット)
//@ [-80] 2014-10-16 変更(吉井) end
//@ [D003] 2016-07-08 追加(三並)start
	uchar		clr_switch_status;			/// ローカルデータ：スイッチ状態クリアフラグ
	
	/// スイッチ状態クリアフラグをＯＮにする。
	clr_switch_status = ON;
//@ [D003] 2016-07-08 追加(三並)end
	///【送信ステータスがｱｲﾄﾞﾙ】
	if (lcd_drv_inf.sts == TX_IDLE)
	{
		////【LCDドライバの送信状態がアイドルの場合、画面データを作成する】
		if (dispcnt.contrast_req_flg != OFF)
		{
			///// コントラスト変更要求ありの場合
			lcd_contrast(lcd_set.lcd1.contrast);				///// コントラスト調整処理				<Z.x>
			dispcnt.contrast_req_flg = OFF;						///// コントラスト変更要求フラグ OFF
		}
		////【表示方向変更要求フラグが要求あり】
		if (dispcnt.directin_req_flg != OFF)
		{
			///// 表示方向変更要求ありの場合
			lcd_directn(lcd_set.lcd1.directin);					///// 表示方向設定値処理				<Z.x>
			dispcnt.directin_req_flg = OFF;						///// 表示方向変更要求フラグ OFF
		}
		ret = test_lcd_dsp();									//// LCDテスト表示処理				<1.1.10.1>
		////【戻り値が0】
		if (ret == OFF)
		{
			///// LCD表示テストの表示なしであれば
			ret = dsp_proc_trip_inf();					///// 事故発生イベント表示処理 		<C.3>
			/////【戻り値が0】
			if (ret == OFF)
			{
				////// 事故情報発生表示なしであれば
				
				ret = dsp_proc_alarm_inf();				////// 警報発生イベント表示処理 		<C.4>
				//////【戻り値が0】
				if (ret == OFF)
				{
					/////// 異常表示用タイマ読込み
                    tim_read = LIB_com_tim_read_1ms(D_TIM_1MS_ERROR_DISP);	/////// 汎用タイマリード(1ms毎)		<LIB.3>
					///////【タイムアウトの場合エラー表示する】
					if ( tim_read <= TIME_UP )
					{
						lcd_disp_error();										//////// 異常表示画面					<Z.x>
					}
					///////【その他】
					else
					{
						//////// "Now Test"表示中
						tim_read = LIB_com_tim_read_1ms(D_TIM_1MS_NOW_TEST);			//////// 汎用タイマリード(1ms毎)	<LIB.3>
						////////【汎用タイマリードがタイムアップ以上】
						if (TIME_UP < tim_read)
						{
							lcd_disp_test();											///////// テストモード中画面		<Z.x>
						}
						////////【その他】
						else
						{

							///////// 初期通信状態が完了の場合
							interrupt_flag = __get_interrupt_state();
							__disable_interrupt();						///////// 割込み禁止
//@ [-80] 2014-10-16 変更(吉井) start
//@							ini_com = d_in_com_inf.control.ini_com;
							ini_com_mdu = in_com_inf.control.ini_com;
							ini_com_pnl = d_in_com_inf.control.ini_com;
//@ [-80] 2014-10-16 変更(吉井) end
							__set_interrupt_state(interrupt_flag);		///////// 割込み復活
							/////////【初期通信状態が完了判定と同じ】
//@ [-80] 2014-10-16 変更(吉井) start
//@							if ( ini_com == d_in_com_inf.control.ini_com_data )
							if ( (ini_com_mdu == in_com_inf.control.ini_com_data) &&
                                 (ini_com_pnl == d_in_com_inf.control.ini_com_data) )
//@ [-80] 2014-10-16 変更(吉井) end
							{
//@ [D003] 2016-07-08 追加(三並)start
								////////// スイッチ状態クリアフラグをＯＦＦにする。
								clr_switch_status = OFF;
//@ [D003] 2016-07-08 追加(三並)end
								////////// 初期通信完了
								meter_dsp();					////////// 計測表示プログラムメイン 	<C.2>
								set_dsp();						////////// 設定表示プログラムメイン 	<D.2>
							}
							/////////【その他】
							else
							{
								lcd_disp_setting();				////////// 処理中画面					<Z.x>
							}
						}
					}
					sw_data = 0;								/////// スイッチデータにキーデータなしを格納
					dispsts.meter.main_work = 0;				/////// メインメニュー画面操作なしをセット
				}
			}
		}
//@ [D003] 2016-07-08 追加(三並)start
		////【スイッチ状態クリアフラグがOFFでない場合】
		if(clr_switch_status != OFF )
		{
			//////// スイッチ押下状態をクリア
			LIB_clr_switch_status();								//////// スイッチ押下状態クリア処理		<LIB.SW.5>
		}
//@ [D003] 2016-07-08 追加(三並)end	
	}

	lcd_drv_dat_tx();						/// LCDドライバデータ送信処理	<Z.x>

}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: エラー情報確認処理										
  ﾓｼﾞｭｰﾙ番号	: 1.1.10													
  機能 			: エラー情報に変更がある場合、FRAMへの書込みを要求する		
  呼出し		: void err_status_chk(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし															
 ****************************************************************************/
void err_status_chk(void)
{
	///【連続３回UARTエラーが発生した場合はエラー発生の記憶を行う。】
	if ((err_status & ERR_INF_UART) != ERR_INF_UART)
	{
		////【UARTOエラーカウンタが3以上】
		if (err_cnt.uart >= 3)
		{
			err_status |= ERR_INF_UART;
		}
	}
	///【連続３回 FRAM読出しエラーが発生した場合はエラー発生の記憶を行う。】
	if ((err_status & ERR_INF_RDEEP) != ERR_INF_RDEEP)
	{
		////【FRAM読出しエラーカウンタが3以上】
		if (err_cnt.eeprom_rd >= 3)
		{
			err_status |= ERR_INF_RDEEP;
		}
	}
	///【連続３回 FRAM書込みエラーが発生した場合はエラー発生の記憶を行う。】
	if ((err_status & ERR_INF_WREEP) != ERR_INF_WREEP)
	{
		////【FRAM書込みエラーカウンタが3以上】
		if (err_cnt.eeprom_wr >= 3)
		{
			err_status |= ERR_INF_WREEP;
		}
	}
//@ [-61] 2014-10-23 追加 (奥野）start
	///【連続３回 時計ICエラーが発生した場合はエラー発生の記憶を行う。】
	if ((err_status & ERR_INF_RTC) != ERR_INF_RTC)
	{
		////【時計ICエラーカウンタが3以上】
		if (err_cnt.rtc >= 3)
		{
			err_status |= ERR_INF_RTC;
		}
	}
//@ [-61] 2014-10-23 追加 (奥野）end
	///【エラー情報と前回エラー情報を比較】
	if (err_status != err_status_bef)
	{
		//// エラー情報に変化あり時
		//// リクエスト情報(リクエスト:FRAM書込み要求)をセットする
		req_inf.request.eeprom_write = ON;
		//// リクエスト情報(リクエスト詳細:FRAM読書き項目)にエラー発生情報をセットする
		req_inf.req_detail.eeprom_rw = EEP_ERROR_INFO;
		//// 前回エラー情報を更新
		err_status_bef = err_status;
		//// I2CプログラムにてEEPROMに書き込む
		i2c_com();
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: バックライトLED制御処理									
  ﾓｼﾞｭｰﾙ番号	: 1.1.11													
  機能 			: バックライト監視処理を行う								
  呼出し		: void back_led_control(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし															
 ****************************************************************************/
void back_led_control(void)
{
	ushort	tim_read;							///ローカルデータ：タイマリード
    
	////【事故情報、警報情報がない場合】
//@ [-10] 2014-10-21 変更(三並) start
//@	if ( (dispcnt.tr_disp == OFF) && (dispcnt.al_disp == OFF) )
	if ( (dispcnt.tr_disp == OFF) && (dispcnt.al_disp == OFF) && 
		 (lcd_set.lcd2.r_setflg == OFF) && (test_inf.lcd_disp_pattern != LCD_DISP_PATTERN_5))
//@ [-10] 2014-10-21 変更(三並) end
	{
		////【白色LED輝度に変更がある場合】
		if (dispcnt.backled_w_req_flg != OFF)
		{
			///// バックライト制御ステータスをアイドルに設定
			back_control_sts = STATUS_IDLE;
			///// 白色LED輝度変更要求フラグ OFF
			dispcnt.backled_w_req_flg = OFF;
		}

		////【バックライト点灯方式に変更がある場合】
		if ( lcd_set.lcd1.lcdbl != old_back_light_lcdbl )
		{
			///// バックライト制御ステータスをアイドルに設定
			back_control_sts = STATUS_IDLE;
		}
		////【バックライト制御ステータス】
		switch ( back_control_sts )
		{
			/////【アイドルの場合】
			case STATUS_IDLE:

				////// 前回バックライト点灯方式にアイドル時の点灯方式を格納
				old_back_light_lcdbl = lcd_set.lcd1.lcdbl;
				////// 赤色バックライト消灯
				LIB_BackLed(OFF,COLOR_RED);						////// バックライトLED処理の実行			<Z.x>
				//////【バックライト点灯方式が自動の場合】
				if ( lcd_set.lcd1.lcdbl == SET_LCD_BK_AUTO )
				{
					/////// バックライト制御ステータスを消灯検出に設定
					back_control_sts = STATUS_LIGHT_OFF;
					/////// バックライト用タイマ設定(1分)
					LIB_com_tim_write_1ms(D_TIM_1MS_LED_BACK, BACK_LIGHT_TIME_VALUE);		/////// 汎用タイマライト(1ms毎)		<LIB.4>
					/////// バックライト5分ダウンカウンタ設定
					back_light_count = BACK_LIGHT_5M;
					/////// 白色バックライト点灯
					LIB_BackLed(ON,COLOR_WHT);					/////// バックライトLED処理の実行			<Z.x>
				}
				//////【バックライト点灯方式が自動以外の場合】
				else
				{
					/////// バックライト制御ステータスを処理なしに設定
					back_control_sts = STATUS_NONE;
					///////【バックライト点灯方式が点灯の場合】
					if ( lcd_set.lcd1.lcdbl == SET_LCD_BK_ON )
					{
						//////// 白色バックライト点灯
						LIB_BackLed(ON,COLOR_WHT);				//////// バックライトLED処理の実行			<Z.x>
					}
					///////【バックライト点灯方式が消灯の場合】
					else
					{
						//////// 白色バックライト消灯
						LIB_BackLed(OFF,COLOR_WHT);				//////// バックライトLED処理の実行			<Z.x>
					}
				}
				break;
			/////【消灯検出の場合】
			case STATUS_LIGHT_OFF:
				//////【キー入力がある場合】
				if ( sw_data != 0 )
				{
					/////// バックライト用タイマ設定(1分)
					LIB_com_tim_write_1ms(D_TIM_1MS_LED_BACK, BACK_LIGHT_TIME_VALUE);		/////// 汎用タイマライト(1ms毎)		<LIB.4>

					/////// バックライト5分ダウンカウンタ設定
					back_light_count = BACK_LIGHT_5M;
					break;
				}
				//////【タイムアウトの場合】
				tim_read = LIB_com_tim_read_1ms(D_TIM_1MS_LED_BACK);					////// 汎用タイマリード(1ms毎)		<LIB.3>
				//////【タイマリードがタイムアップ以内】
				if ( tim_read <= TIME_UP )
				{
					/////// バックライト5分ダウンカウンタの更新
					back_light_count --;
					///////【5分経過していない場合はタイマ設定して処理終了】
					if ( back_light_count > TIME_UP )
					{
						//////// バックライト用タイマ設定(1分)
						LIB_com_tim_write_1ms(D_TIM_1MS_LED_BACK, BACK_LIGHT_TIME_VALUE);	//////// 汎用タイマライト(1ms毎)		<LIB.4>
						break;
					}
					///////【その他】
					else
					{
						//////// 白色バックライト消灯
						LIB_BackLed(OFF,COLOR_WHT);						//////// バックライトLED処理の実行			<Z.x>
						//////// バックライト制御ステータスを点灯検出に設定
						back_control_sts = STATUS_LIGHT_ON;
					}
				}
				//////【その他】
                else
                {
					/////// 白色バックライト点灯
					LIB_BackLed(ON,COLOR_WHT);					/////// バックライトLED処理の実行			<Z.x>
                }
				break;
			/////【点灯検出の場合】
			case STATUS_LIGHT_ON:
				//////【キー入力がある場合】
				if ( sw_data != 0 )
				{
					/////// バックライト制御ステータスをアイドルに設定
					back_control_sts = STATUS_IDLE;
				}
				break;
			/////【その他】
			default:
				////// 処理なし
				break;
		}
//@ [D033] 2016-07-19 追加(三並) start
		alarm_signal_state = OFF;			//// 警報バックライト状態(OFF：消灯)
		alarm_signal_start = OFF;			//// 警報バックライト点滅状態(OFF：消灯)
//@ [D033] 2016-07-19 追加(三並) end
	}
	///【その他】
	else
	{
		//// バックライト制御ステータスをアイドルに設定
		back_control_sts = STATUS_IDLE;

//@ [D033] 2016-07-19 追加(三並) start
		//※警報発生後に事故が発生すると、警報表示中もONのままのため、
		//※事故と警報両方表示中か見る必要あり。
		////【事故画面非表示且つ、警報画面表示中且つ、バックライト設定が点滅の場合】
		if( ( ( dispcnt.tr_disp == OFF ) && ( dispcnt.al_disp == ON ) ) && ( lcd_set.lcd2.al_bl == SET_LCD_ALBL_BLINK ) )
		{
			/////【警報バックライト点滅状態が消灯の場合】
			if(alarm_signal_start == OFF)
			{
				////// 警報バックライト点滅状態を開始状態にする
				alarm_signal_start = ON;
				////// バックライト用タイマ設定(1秒)
				LIB_com_tim_write_1ms(D_TIM_1MS_LED_BACK, 1000);	/////// 汎用タイマライト(1ms毎)		<LIB.4>
				////// 赤色バックライト点灯
				LIB_BackLed(ON,COLOR_RED);							/////// バックライトLED処理の実行			<Z.x>
				////// 白色バックライト消灯
				LIB_BackLed(OFF,COLOR_WHT);							/////// バックライトLED処理の実行			<Z.x>
				////// 警報バックライト状態を点灯にする。
				alarm_signal_state = ON;
			}
			///// タイマリードにて現在の状態を取得する。
			tim_read = LIB_com_tim_read_1ms(D_TIM_1MS_LED_BACK);	/////// 汎用タイマリード(1ms毎)		<LIB.3>
			/////【タイマリードがタイムアップ以内】
			if ( tim_read <= TIME_UP )
			{
				////// バックライト用タイマを再設定(1秒)
				LIB_com_tim_write_1ms(D_TIM_1MS_LED_BACK, 1000);	/////// 汎用タイマライト(1ms毎)		<LIB.4>
				//////【警報バックライト状態が点灯の場合】
				if(alarm_signal_state == ON)
				{
					/////// 警報バックライト状態を消灯にする。
					alarm_signal_state = OFF;
					/////// 赤色バックライト消灯
					LIB_BackLed(OFF,COLOR_RED);						//////// バックライトLED処理の実行			<Z.x>
					///////【バックライト点灯方式がOFFの場合】
					if ( lcd_set.lcd1.lcdbl == SET_LCD_BK_OFF )
					{
						//////// 白色バックライト消灯
						LIB_BackLed(OFF,COLOR_WHT);					//////// バックライトLED処理の実行			<Z.x>
					}
					///////【バックライト点灯方式がONorAUTOの場合】
					else
					{
						//////// 白色バックライト点灯
						LIB_BackLed(ON,COLOR_WHT);					//////// バックライトLED処理の実行			<Z.x>
					}
				}
				//////【警報バックライト状態が消灯の場合】
				else
				{
					/////// 警報バックライト状態を点灯にする。
					alarm_signal_state = ON;
					/////// 赤色バックライト点灯
					LIB_BackLed(ON,COLOR_RED);						//////// バックライトLED処理の実行			<Z.x>
					/////// 白色バックライト消灯
					LIB_BackLed(OFF,COLOR_WHT);						//////// バックライトLED処理の実行			<Z.x>
				}
			}
		}
		else
		{
//@ [D033] 2016-07-19 追加(三並) end
			//// 赤色バックライト点灯
			LIB_BackLed(ON,COLOR_RED);		///// バックライトLED処理の実行			<Z.x>
			//// 白色バックライト消灯
			LIB_BackLed(OFF,COLOR_WHT);		///// バックライトLED処理の実行			<Z.x>
//@ [D033] 2016-07-19 追加(三並) start
			alarm_signal_state = OFF;		///// 警報バックライト状態(OFF：消灯)
			alarm_signal_start = OFF;		///// 警報バックライト点滅状態(OFF：消灯)
		}
//@ [D033] 2016-07-19 追加(三並) end
	}
}

/****************************************************************************
 ﾓｼﾞｭｰﾙ名		: 方向レジスタ再設定処理									
 ﾓｼﾞｭｰﾙ番号		: 1.1.12													
 機能 			: 外部出力機能により方向レジスタの再設定処理を行う。		
 呼出			: void	reset_pd(void)										
 引数			: なし														
 戻り値			: なし														
 備考			: なし															
****************************************************************************/
void reset_pd(void)
{
	istate_t	interrupt_flag;				/// ローカルデータ：割込み状態フラグ

	interrupt_flag = __get_interrupt_state();
	__disable_interrupt();						/// 割込み禁止
	///【伝送タイプ】
	switch(sysinf.com_type)
	{
		////【伝送なし】
		case SYS_NON:		
			///// 予約
			break;

		////【B/NET】
		case SYS_BNET:
			P1DIR = DEF_P1DIR;	    ///// P1方向レジスタ
			P2DIR = DEF_P2DIR_BN;	///// P2方向レジスタ
			P3DIR = DEF_P3DIR_BN;	///// P3方向レジスタ
			P4DIR = DEF_P4DIR_BN;	///// P4方向レジスタ
			P5DIR = DEF_P5DIR_BN;	///// P5方向レジスタ
			P6DIR = DEF_P6DIR_BN;	///// P6方向レジスタ
			P7DIR = DEF_P7DIR_BN;	///// P7方向レジスタ
			P8DIR = DEF_P8DIR;	    ///// P8方向レジスタ
			break;

		////【CC-Link】
		case SYS_CCLINK:
			P1DIR = DEF_P1DIR;	    ///// P1方向レジスタ
			P2DIR = DEF_P2DIR_CC;	///// P2方向レジスタ
			P3DIR = DEF_P3DIR_CC;	///// P3方向レジスタ
			P4DIR = DEF_P4DIR_CC;	///// P4方向レジスタ
			P5DIR = DEF_P5DIR_CC;	///// P5方向レジスタ
			P6DIR = DEF_P6DIR_CC;	///// P6方向レジスタ
                                    ///// P7方向レジスタ
			P8DIR = DEF_P8DIR;	    ///// P8方向レジスタ
			break;

		////【Modbus】
		case SYS_MODBUS:
			P1DIR = DEF_P1DIR;	    ///// P1方向レジスタ
			P2DIR = DEF_P2DIR_MD;	///// P2方向レジスタ
			P3DIR = DEF_P3DIR_MD;	///// P3方向レジスタ
			P4DIR = DEF_P4DIR_MD;	///// P4方向レジスタ
			P5DIR = DEF_P5DIR_MD;	///// P5方向レジスタ
			P6DIR = DEF_P6DIR_MD;	///// P6方向レジスタ
			P7DIR = DEF_P7DIR_MD;	///// P7方向レジスタ
			P8DIR = DEF_P8DIR;	    ///// P8方向レジスタ
			break;

		////【パルス出力】
		case SYS_WHPLS:
			P1DIR = DEF_P1DIR;		///// P1方向レジスタ
			P2DIR = DEF_P2DIR;		///// P2方向レジスタ
//@ [K021-2] 2018-08-06 変更 (三並）start
//@			P3DIR = DEF_P3DIR;		///// P3方向レジスタ
			//※デフォルトだとMODBUS端末時にポート初期化時にUART送信されるため、
			//  共通の初期設定をMODBUSの設定に合わせた。
			////パルス出力の設定(P3ポートを全て出力に設定)
			P3DIR 	=  DEF_P3DIR_PLS;		///// P3方向レジスタ
//@ [K021-2] 2018-08-06 変更 (三並）end
			P4DIR = DEF_P4DIR;		///// P4方向レジスタ
			P5DIR = DEF_P5DIR;		///// P5方向レジスタ
			P6DIR = DEF_P6DIR;		///// P6方向レジスタ
			P7DIR = DEF_P7DIR;		///// P7方向レジスタ
			P8DIR = DEF_P8DIR;		///// P8方向レジスタ
			break;
		////【処理なし】
		default:	
			break;
	}
	__set_interrupt_state(interrupt_flag);		/// 割込み復活
}

/****************************************************************************
 ﾓｼﾞｭｰﾙ名		: タイマA1割込み処理										
 ﾓｼﾞｭｰﾙ番号		: 1.2														
 機能 			: 1msec周期の割り込み処理を行う。							
 呼出			: void	int_ta1(void)										
 引数			: なし														
 戻り値			: なし														
 備考			: なし															
****************************************************************************/
void int_ta1(void)
{
	uchar	i;								///ローカルデータ：カウンタ
	
	/// 割込み要求ビット0クリア
	TA1CTL &= ~TAIFG;

	/// タイマカウンタの更新
	///Loop 1 start
	for(i = 0; i < TOTAL_TIM_1MS; i++)
	{
		////【1msタイマが0以上】
		if(com_tim.tim_1ms[i] > 0)
		{
			com_tim.tim_1ms[i]--;
		}
	}
	
	///【停電信号の監視】
//@[C001] 2015-04-21 変更(三並) start
//@	if((P1IN & 0x20) == 0x20)		/// 停電入力
	if((P1IN & 0x20) != 0x20)		/// 停電入力(Lで停電検出)
//@[C001] 2015-04-21 変更(三並) end
	{
		watch_teiden_state.l_cnt = 0;
		watch_teiden_state.h_cnt++;
		////【3回連続検出で状態を確定する】
		if(watch_teiden_state.h_cnt >= MAX_WATCH_TEIDEN)		
		{
			watch_teiden_state.h_cnt = MAX_WATCH_TEIDEN;
			
			///// システム情報（停電フラグ）を停電にする
			sysinf.lop_flg = TEISTS_TEIDEN;
			/////【前回が通電】
			if(watch_teiden_state.state_bk ==  TEISTS_TUDEN)	
			{
//@				UCA0IE &= (uchar)((UCRXIE + UCTXIE)^0xff);		// 受信・送信割込み禁止
				UCA2IE &= (uchar)((UCRXIE + UCTXIE)^0xff);
				UCA3IE &= (uchar)((UCRXIE + UCTXIE)^0xff);
//@				UCA0CTL1 |= UCSWRST_L;							// Enable SW reset
				UCA2CTL1 |= UCSWRST_L;
				UCA3CTL1 |= UCSWRST_L;
//@				P3SEL0 &= ~(0x80 + 0x40 + 0x04 + 0x02);			// P3機能選択レジスタ初期化
				P4SEL0 &= ~(0x04 + 0x02 + 0x01);				////// P4機能選択レジスタ初期化
				P2IE = DEF_P2IE;								////// 外部割込み禁止
				//////【伝送タイプが電力量パルス出力】
				if(sysinf.com_type == SYS_WHPLS)
				{
					P5OUT &= (uchar)~(0x02);	        		/////// 電力量パルス出力を停止する
				}
				P3OUT &= (uchar)~(0x01);				        ////// 省電力信号をLow(低消費動作)にする
                watch_teiden_state.state_bk = TEISTS_TEIDEN;	////// 前回状態を停電にする
			}
		}
	}
	///【通電入力】
	else		
	{
		watch_teiden_state.h_cnt = 0;
		watch_teiden_state.l_cnt++;
		////【3回連続検出で状態を確定する】
		if(watch_teiden_state.l_cnt >= MAX_WATCH_TEIDEN)		
		{
			watch_teiden_state.l_cnt = MAX_WATCH_TEIDEN;

			/////【メインの停電状態が"停電"の場合のみ通電にする】
			if(teiden_state == TEISTS_TEIDEN)
			{
				sysinf.lop_flg =  TEISTS_TUDEN;				        ////// システム情報（停電フラグ）を通電にする
				watch_teiden_state.state_bk =  TEISTS_TUDEN;		////// 前回状態を通電にする
			}
		}
	}
}

/************************************************************************
  ﾓｼﾞｭｰﾙ名		: タイマA1初期化処理									
  ﾓｼﾞｭｰﾙ番号	: A.1													
  機能 			: 汎用タイマ(1ms周期割込み)を実現するための設定を行う。	
  呼出し		: void tima1_init(uchar itype)							
  引数			: uchar	itype;											
  戻り値		: なし													
  備考			: なし														
 ************************************************************************/
void	tima1_init(
uchar itype									//発信安定待ち設定
)
{
	TA1CCTL0 = 0;							/// キャプチャ/コンペア制御レジスタ初期化

	///【XT1発振安定待ち設定】
	if(itype == INIT_1)
	{
		TA1CTL = (TASSEL0 + TACLR);			//// 制御レジスタ設定
											//// (ACLK/分周比1/停止モード/リセット/割込み禁止/割込み要求なし)
		TA1CCR0 = 20;						//// タイマ値:20(1/32.768K*20=610us)
		TA1CTL |= MC0;						//// 制御レジスタ設定(アップモード)
	}

	///【DCOCLK発振安定待ち設定】
	else if(itype == INIT_2)
	{
		TA1CTL = (TASSEL0 + TACLR);			//// 制御レジスタ設定
											//// (ACLK/分周比1/停止モード/リセット/割込み禁止/割込み要求なし)
		TA1CCR0 = 1000;						//// タイマ値:1000(1/32.768K*1000=30.5ms)
		TA1CTL |= MC0;						//// 制御レジスタ設定(アップモード)
	}

	///【1ms周期割込み汎用タイマ設定】
	else
	{
		TA1CTL = (TASSEL1 + ID1 + ID0 + TACLR + TAIE);			//// 制御レジスタ設定
											//// (SMCLK/分周比8/停止モード/リセット/割込み許可/割込み要求なし)
		TA1CCR0 = 3072-1;					//// タイマ値:3071(1/(24.576M/8)*3071=0.999ms)
		TA1CTL |= MC0;						//// 制御レジスタ設定(アップモード)
	}
}
//@ [B040] 2015-03-18 追加(三並)start
/****************************************************************************
 ﾓｼﾞｭｰﾙ名		: 停電フラグ状態取得処理									
 ﾓｼﾞｭｰﾙ番号		: A.2														
 機能 			: システム情報(停電フラグ)を取得する。						
 呼出			: uchar	get_teiden_flg(void)								
 引数			: なし														
 戻り値			: uchar	停電状態　0：通電　1：停電							
 備考			: なし														
****************************************************************************/
uchar	get_teiden_flg(void)
{
	istate_t	interrupt_flag;						/// ローカルデータ：割込み状態フラグ
	uchar	teiden_f;								/// ローカルデータ：停電フラグ

	interrupt_flag = __get_interrupt_state();
	__disable_interrupt();							/// 割込み禁止
	teiden_f = sysinf.lop_flg;						/// システム情報(停電フラグ)を退避
	__set_interrupt_state(interrupt_flag);			/// 割込み復活

	///return(teiden_f)
	return(teiden_f);
}
//@ [B040] 2015-03-18 追加(三並)end

/*+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
 + 					割込みベクタテーブル									+
 +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++*/

/****************************************************************************
 * 0xFFCC RTC
 ****************************************************************************/
#pragma vector=RTC_VECTOR
__interrupt void int_RTC(void)
{
	__no_operation();					/// 不正割込み(未処理)
}

/****************************************************************************
 * 0xFFCE LCD C
 ****************************************************************************/
#pragma vector=LCD_C_VECTOR
__interrupt void int_LCD_C(void)
{
	__no_operation();					///	不正割込み(未処理)
}

/****************************************************************************
 * 0xFFD0 Timer3_A1 CC1, TA
 ****************************************************************************/
#pragma vector=TIMER3_A1_VECTOR
__interrupt void int_TIMER3_A1(void)
{
//@ [K021-2] 2018-04-23 変更 (吉川）start
//@	__no_operation();					/// 不正割込み(未処理)
	if (sysinf.com_type == SYS_MODBUS)
	{
		///【伝送タイプがModbus】
		modbus_timer_a3_int();			//// タイマA3割込み処理	<INT.9>
	}
	else
	{
		///【伝送タイプがModbus以外】
		__no_operation();				//// 不正割込み(未処理)
	}
//@ [K021-2] 2018-04-23 変更 (吉川）end
}

/****************************************************************************
 * 0xFFD2 Timer3_A0 CC0
 ****************************************************************************/
#pragma vector=TIMER3_A0_VECTOR
__interrupt void int_TIMER3_A0(void)
{
	__no_operation();					///	不正割込み(未処理)
}

/****************************************************************************
 * 0xFFD4 Port 2
 ****************************************************************************/
#pragma vector=PORT2_VECTOR
__interrupt void int_PORT2(void)
{
//@[-01] 2014-09-01 吉井(追加) start
//@	__no_operation();					///	不正割込み(未処理)
	if((P2IFG & BIT7) == BIT7)
	{
		bnet_req_int();
		P2IFG &= ~BIT7;
	}
//@[-01] 2014-09-01 吉井(追加) end
}

/****************************************************************************
 * 0xFFD6 Timer2_A1 CC1, TA
 ****************************************************************************/
#pragma vector=TIMER2_A1_VECTOR
__interrupt void int_TIMER2_A1(void)
{
//@ [K021-2] 2018-04-23 変更 (吉川）start
//@	__no_operation();					/// 不正割込み(未処理)
	if (sysinf.com_type == SYS_MODBUS)
	{
		///【伝送タイプがModbus】
		modbus_timer_a2_int();			//// タイマA2割込み処理	<INT.8>
	}
	else
	{
		///【伝送タイプがModbus以外】
		__no_operation();				//// 不正割込み(未処理)
	}
//@ [K021-2] 2018-04-23 変更 (吉川）end
}

/****************************************************************************
 * 0xFFD8 Timer2_A0 CC0
 ****************************************************************************/
#pragma vector=TIMER2_A0_VECTOR
__interrupt void int_TIMER2_A0(void)
{
	__no_operation();					///	不正割込み(未処理)
}

/****************************************************************************
 * 0xFFDA Port 1
 ****************************************************************************/
#pragma vector=PORT1_VECTOR
__interrupt void int_PORT1(void)
{
	__no_operation();					///	不正割込み(未処理)
}

/****************************************************************************
 * 0xFFDC eUSCI_B1
 ****************************************************************************/
#pragma vector=USCI_B1_VECTOR
__interrupt void int_USCI_B1(void)
{
	__no_operation();					///	不正割込み(未処理)
}

/****************************************************************************
 * 0xFFDE eUSCI_A3
 ****************************************************************************/
#ifndef MAIN_TEST						// #ifndef	MAIN_TEST(通常時 こちらが正)
#pragma vector=USCI_A3_VECTOR
__interrupt void int_USCI_A3(void)
#else									// #else(単体試験時)
void int_USCI_A3(void)
#endif									// #endif
{
	///【送信割込み要求フラグクリア かつ 送信割込み要求フラグクリア】
	if(((UCA3IFG & UCTXIFG) == UCTXIFG) && ((UCA3IE & UCTXIE) == UCTXIE ))
	{
        int_uart3_tx();				////	UCA3TX(UART MODE)割込み処理			<INT.5>
	}
	UCA3IFG &= (uchar)(UCTXIFG^0xff);			// Clear USCI_A3_TX interrupt flag
	///【受信割込み要求フラグクリア かつ 受信割込み要求フラグクリア】
	if(((UCA3IFG & UCRXIFG) == UCRXIFG) && ((UCA3IE & UCRXIE) == UCRXIE ))
	{
		int_uart3_rx();				//// UCA3RX(UART MODE)割込み処理			<INT.6>
	}
	UCA3IFG &= (uchar)(UCRXIFG^0xff);			/// Clear USCI_A3_RX interrupt flag
}

/****************************************************************************
 * 0xFFE0 Timer1_A1 CC1, TA1
 ****************************************************************************/
#pragma vector=TIMER1_A1_VECTOR
__interrupt void int_TIMER1_A1(void)
{
	int_ta1();							///	タイマA1割込み処理				<1.2>
}

/****************************************************************************
 * 0xFFE2 Timer1_A0 CC0
 ****************************************************************************/
#pragma vector=TIMER1_A0_VECTOR
__interrupt void int_TIMER1_A0(void)
{
	__no_operation();					///	不正割込み(未処理)
}

/****************************************************************************
 * 0xFFE4 DMA
 ****************************************************************************/
#pragma vector=DMA_VECTOR
__interrupt void int_DMA(void)
{
	__no_operation();					///	不正割込み(未処理)
}

/****************************************************************************
 * 0xFFE6 AUX Supply
 ****************************************************************************/
#pragma vector=AUX_VECTOR
__interrupt void int_AUX(void)
{
	__no_operation();					///	不正割込み(未処理)
}

/****************************************************************************
 * 0xFFE8 USCI A2 Receive/Transmit
 ****************************************************************************/
#pragma vector=USCI_A2_VECTOR
__interrupt void int_USCI_A2(void)
{
//@ [K021-2] 2018-04-23 変更 (吉川）start
//@//@[-01] 2014-09-01 吉井(追加) start
//@//@	__no_operation();					///	不正割込み(未処理)
//@	if((UCA2IFG & UCRXIFG) == UCRXIFG )
//@	{
//@		bnet_trx_int();
//@		//@UCA2IFG &= ~(UCTXIFG | UCRXIFG);
//@	}
//@//@[-01] 2014-09-01 吉井(追加) end
	ushort us_uca2ifg = UCA2IFG;
	ushort us_uca2ie = UCA2IE;

	UCA2IFG &= (uchar)(us_uca2ifg ^ 0xff);		/// Clear USCI_A2TX interrupt flag

	if (sysinf.com_type != SYS_MODBUS)
	{
		///【伝送タイプがModbus以外】
		if((us_uca2ifg & UCRXIFG) == UCRXIFG )
		{
			////【受信割込みフラグON】
			bnet_trx_int();								///// B/NET送受信割込み	<G.4>
			//@UCA2IFG &= ~(UCTXIFG | UCRXIFG);
		}
	}
	else
	{
		///【伝送タイプがModbus】
		if((us_uca2ifg & UCRXIFG) == UCRXIFG)
		{
			////【受信割込みフラグON】
			if((us_uca2ie & UCRXIE) == UCRXIE)
			{
				/////【受信割込み要求あり】
				modbus_rx_int();						////// Modbus受信割込み	<I.4>
			}
		}

		if((us_uca2ifg & UCTXIFG) == UCTXIFG)
		{
			////【送信割込みフラグON】
			if((us_uca2ie & UCTXIE) == UCTXIE)
			{
				/////【送信割込み要求あり】
				modbus_tx_int();						////// Modbus送信割込み	<I.3>
			}
		}

		if((us_uca2ifg & UCTXCPTIFG) == UCTXCPTIFG)
		{
			////【送信完了割込みフラグON】
			if((us_uca2ie & UCTXCPTIE) == UCTXCPTIE)
			{
				/////【送信完了割込み要求あり】
				modbus_tx_int();						////// Modbus送信割込み	<I.3>
			}
		}
	}
//@ [K021-2] 2018-04-23 変更 (吉川）end
}

/****************************************************************************
 * 0xFFEA USCI A1 Receive/Transmit
 ****************************************************************************/
#pragma vector=USCI_A1_VECTOR
__interrupt void int_USCI_A1(void)
{
	__no_operation();					///	不正割込み(未処理)
}

/****************************************************************************
 * 0xFFEC Timer0_A2 CC1-CC2, TA
 ****************************************************************************/
#pragma vector=TIMER0_A1_VECTOR
__interrupt void int_TIMER0_A1(void)
{
//@ [K021-2] 2018-04-23 変更 (吉川）start
//@	__no_operation();					///	不正割込み(未処理)
	if (sysinf.com_type == SYS_MODBUS)
	{
		///【伝送タイプがModbus】
		modbus_timer_a0_int();			//// タイマA0割込み処理	<INT.7>
	}
	else
	{
		///【伝送タイプがModbus以外】
		__no_operation();				//// 不正割込み(未処理)
	}
//@ [K021-2] 2018-04-23 変更 (吉川）end
}

/****************************************************************************
 * 0xFFEE Timer0_A2 CC0
 ****************************************************************************/
#pragma vector=TIMER0_A0_VECTOR
__interrupt void int_TIMER0_A0(void)
{
	__no_operation();					///	不正割込み(未処理)
}

/****************************************************************************
 * 0xFFF0 SD24B ADC
 ****************************************************************************/
#pragma vector=SD24B_VECTOR
__interrupt void int_SD24B(void)
{
	__no_operation();					///	不正割込み(未処理)
}

/****************************************************************************
 * 0xFFF2 ADC
 ****************************************************************************/
#pragma vector=ADC10_VECTOR
__interrupt void int_ADC10(void)
{
	__no_operation();					///	不正割込み(未処理)
}

/****************************************************************************
 * 0xFFF4 USCI B0 Receive/Transmit
 ****************************************************************************/
#ifndef MAIN_TEST						// #ifndef	MAIN_TEST(通常時 こちらが正)
#pragma vector=USCI_B0_VECTOR
__interrupt void int_USCI_B0(void)	
#else									// #else(単体試験時)
void int_USCI_B0(void)
#endif									// #endif
{
	///【USCI_B0フラグクリア かつ 送信割り込み禁止(UCB0)】
	if(((UCB0IFG & UCTXIFG) == UCTXIFG) && ((UCB0IE & UCTXIE) == UCTXIE))
	{
		int_ucb0tx();						////	UCB0TX(I2C MODE)割込み処理			<INT.1>
	}
	UCB0IFG &= (uchar)(UCTXIFG ^ 0xff);					/// Clear USCI_B0TX interrupt flag
	///【USCI_B0受信フラグクリア かつ 受信割り込み禁止(UCB0)】
	if(((UCB0IFG & UCRXIFG)  == UCRXIFG) && ((UCB0IE & UCRXIE) == UCRXIE))
	{
		int_ucb0rx();						////	UCB0RX(I2C MODE)割込み処理			<INT.2>
	}
	UCB0IFG &= (uchar)(UCRXIFG ^ 0xff);					/// Clear USCI_B0RX interrupt flag
	///【USCI_B0NACK割込みフラグクリア かつ 割込み禁止(UCB0)】
	if(((UCB0IFG & UCNACKIFG) == UCNACKIFG) && ((UCB0IE & UCNACKIE) == UCNACKIE))
	{
		int_ucb0err();						////	UCB0NACK(I2C MODE)割込み処理		<INT.3>
	}
	UCB0IFG &= (uchar)(UCNACKIFG ^ 0xff);				/// Clear USCI_B0NACK interrupt flag
}

/****************************************************************************
 * 0xFFF6 USCI A0 Receive/Transmit
 ****************************************************************************/
#ifndef MAIN_TEST							// #ifndef	MAIN_TEST(通常時 こちらが正)
#pragma vector=USCI_A0_VECTOR
__interrupt void int_USCI_A0(void)
#else										// #else(単体試験時)
void int_USCI_A0(void)
#endif										// #endif
{
//@[H003] 2017-04-18 三並(変更) start
//@	///【送受信割込み要求フラグクリア かつ 送受信割込み禁止】
//@	if(((UCA0IFG & UCTXIFG) == UCTXIFG) && ((UCA0IE & UCTXIE) == UCTXIE))
//@	{
//@		int_uca0tx();						////	UCA0TX(SPI MODE)割込み処理			<INT.4>
//@	}
//@	UCA0IFG &= (uchar)(UCTXIFG ^ 0xff);		/// Clear USCI_A0TX interrupt flag
	ushort us_uca0ifg = UCA0IFG;
	ushort us_uca0ie = UCA0IE;

	UCA0IFG &= (uchar)(us_uca0ifg ^ 0xff);		/// Clear USCI_A0TX interrupt flag

	if(((us_uca0ifg & UCTXIFG) == UCTXIFG) && ((us_uca0ie & UCTXIE) == UCTXIE))
	{
		int_uca0tx();						////	UCA0TX(SPI MODE)割込み処理			<INT.4>
	}
//@[H003] 2017-04-18 三並(変更) end
}

/****************************************************************************
 * 0xFFF8 Watchdog Timer
 ****************************************************************************/
#pragma vector=WDT_VECTOR
__interrupt void int_WDT(void)
{
	__no_operation();					///	不正割込み(未処理)
}

/****************************************************************************
 * 0xFFFA User Non-maskable
 ****************************************************************************/
#pragma vector=UNMI_VECTOR
__interrupt void int_UNMI(void)
{
	__no_operation();					///	不正割込み(未処理)
}

/****************************************************************************
 * 0xFFFC System Non-maskable
 ****************************************************************************/
#pragma vector=SYSNMI_VECTOR
__interrupt void int_SYSNMI(void)
{
	__no_operation();					///	不正割込み(未処理)
}
