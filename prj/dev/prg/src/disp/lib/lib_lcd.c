/****************************************************************
																
	機種名		：電子式遮断器用MDU「計測表示ユニット」部		
				：												
	ファイル名	：lib_lcd.c										
	処理名		：LCDライブラリ									
																
	作成日		：2013-12-26 石坂								
																
	改定[-]		：2014-09-30  吉井、三並 						
	改定[A]		：2015-01-19  壬生、香川、三並					
	改定[B]		：2015-02-20 三並								
	改定[C]		：2015-05-08 三並								
	改定[D]		：2016-06-09 正岡、香川							
	改定[J]		：2018-04-16 三並								
	改定[L]		：2018-11-28 渡辺								
																
****************************************************************/
#define		_LIB_LCD_C_
/********************************************************************/
/*	＜変更履歴＞													*/
/*	[-]：シス仕(LND-B1016、LND-B1016-A)対応							*/
/*	[-10] 流用元からの変更(表示機能)								*/
/*	[-11] シス仕改定A対応											*/
/*		(表示機能、[A3][A11][A12][A13][A14][A15][A17][A19][A20][A24])*/
/*	[-50]：流用元からの変更(共通)									*/
/*																	*/
/*	<組合わせ試験不具合による改定>									*/
/*	[A]：シス仕(LND-B1016-A)、外仕(LND-E1017-A)対応					*/
/*	[A106] 次ページ記号が表示されない不具合修正						*/
/*		   [障害通知書番号：NS00218]								*/
/*	[A107] メニュー表示が異常(1項目時選択矢印が表示される)不具合修正*/
/*		   [障害通知書番号：NS00219]								*/
/*	[A109] メニュー表示文字不具合修正								*/
/*		   [障害通知書番号：NS00221]								*/
/*	[A111] 計測画面 PHASE変更不具合									*/
/*		   [障害通知書番号：NS00223]								*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[B]：シス仕(LND-B1016-B)対応									*/
/*	[B010] ：LCDメーカー切り分け(シチズンor日本精機)対応			*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[C]：シス仕(LND-B1016-C)対応、仕様変更連絡[2600021]対応			*/
/*	[C002] ： LCDドライバのリフレッシュ処理時間を変更				*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[D]：シス仕(LND-B1016-D)対応									*/
/*	[D001] ：計測画面でITEM、PHASE、VALUEを押下した際の				*/
/*			 画面遷移を変更											*/
/*	[D006] ：LCDの反転表示機能を追加								*/
/*	[D007] ：リスト表示の枠上部に線を追加							*/
/*	[D008] ：漏洩電流の表記をIoからIgへ変更							*/
/*	[D011] ：操作方向表示の文字ﾌｫﾝﾄを変更							*/
/*	[D038] ：全相間電流ﾃﾞﾏﾝﾄﾞ現在値項目追加							*/
/*	[D041] ：項目(ITEM)の表記を内蔵表示と統一するために変更する。	*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[J]：シス仕(LND-B1016-H)対応)、外仕(LND-E1017-J)対応			*/
/*	[J30]：Unicorn製LCDモジュールの判定処理を追加。					*/
/*			(処理・定義名は変えず、コメントのみ変更)				*/
/*	[J31]：Unicorn製LCDモジュールのコントラスト調整値対応。			*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[L]：シス仕(LND-B1016-K)対応)、外仕(LND-E1017-L)対応			*/
/*	[L020] ： LCDドライバのリフレッシュ周期を変更    				*/
/*																	*/
/*********************************************************************/

/********************************************************************/
/*                  インクルードファイル部                        	*/
/********************************************************************/
#include	"../fonts/Lcd_font.h"
#include	"lib_lcd.h"
#include	"../../extern.h"

/********************************************************************/
/*					マクロ宣言部									*/
/********************************************************************/

// S/Wﾀｲﾏ 待ち時間
#define		WAIT_1MS				    (460)			    // 1msになるよう調整する

// LCDアクセスポート定義
#define		LCD_CS1					    (0x08)			    // LCD CS1
#define		LCD_RES					    (0x10)			    // LCD RES
#define		LCD_A0					    (0x20)			    // LCD A0

#define		PAGE_CNT	                ((ushort)8)			// ページ数
#define		COLUMN_CNT	                ((ushort)128)		// カラム数

// イニシャル用コマンド
#define		LCD_CMD_NORMAL_ADC			(0xa0)				// ADC正転セレクト
#define		LCD_CMD_REVERSE_ADC			(0xa1)				// ADC反転セレクト

#define		LCD_CMD_NORMAL_SHL			(0xc0)				// SHL正転セレクト
#define		LCD_CMD_REVERSE_SHL			(0xc8)				// SHL反転セレクト

#define		LCD_CMD_BIAS				(0xa3)				// LCDバイアスセット⇒1/7

#define		LCD_CMD_R					(0x22)				// レギュレータレジスタ選択(5.5)
#define		LCD_CMD_PWR1_ON				(0x2c)				// ボルテージコンバータON
#define		LCD_CMD_PWR1_OFF			(0x28)				// ボルテージコンバータOFF
#define		LCD_CMD_PWR2_ON				(0x2e)				// ボルテージレギュレータON
#define		LCD_CMD_PWR2_OFF			(0x2d)				// ボルテージレギュレータOFF
#define		LCD_CMD_PWR3_ON				(0x2f)				// ボルテージフォロワON
#define		LCD_CMD_PWR3_OFF			(0x2c)				// ボルテージフォロワOFF
#define		LCD_CMD_PWR4_ON				(0x70)				// ディスチャージ・イネーブル
#define		LCD_CMD_PWR4_OFF			(0x77)				// ディスチャージ・ディスエーブル

#define		LCD_CMD_OSCON				(0xab)				// 内部オシレータON
#define		LCD_CMD_RVM					(0x81)				// リファレンスボルテージ選択モード
#define		LCD_CMD_RVOL				(2)					// コントラスト調整

#define		LCD_CMD_INVERSION_DISOFF	(0xa6)				// 反転表示:OFF

//@[B010] 2015-02-18 壬生(変更) start
//@#define		LCD_CMD_R_B					(0x25)				// レギュレータレジスタ選択(6.5) (大形表示)
//@#define		LCD_CMD_RVOL_B				(0x1f)				// コントラスト調整 (大形表示)
#define		LCD_CMD_R_B_CI				(0x25)				// レギュレータレジスタ選択(6.5) Unicorn製
#define		LCD_CMD_RVOL_B_CI			(0x1f)				// コントラスト調整 Unicorn製
#define		LCD_CMD_R_B_NS				(0x27)				// レギュレータレジスタ選択(6.5) 日本精機製
#define		LCD_CMD_RVOL_B_NS			(0x29)				// コントラスト調整 日本精機製
//@[B010] 2015-02-18 壬生(変更) end

#define		LCD_CMD_HBM					(0xf8)				// 昇圧比選択モード
#define		LCD_CMD_HBVOL				(0x00)				// コントラスト調整値

#define		LCD_CMD_OTP1				(0x80)				// OTPコマンドエントリー
#define		LCD_CMD_OTP2				(0x00)				// OTP調整制御OFF
#define		LCD_CMD_OTP3				(0x2a)				// Non-Interlaceモード
#define		LCD_CMD_OTP4				(0x02)				// OTP調整制御ON
#define		LCD_CMD_OTP5				(0xe3)				// NOPコマンド

#define		LCD_CMD_STATIC_INDOFF		(0xac)				// スタティックインジケータOFF

#define		LCD_CMD_ALL_DISON			(0xa5)				// 全表示：ON

// 表示用コマンド
#define		LCD_CMD_LINE				(0x40)				// 表示開始ライン

#define		LCD_CMD_DISON				(0xaf)				// 表示:ON

#define		LCD_CMD_DISOFF				(0xae)				// 表示:OFF

#define		LCD_CMD_PAGE				(0xb0)				// ページアドレス:0

#define		LCD_CMD_NORMAL_COLUMNMSB	(0x10)				// ノーマルカラムアドレスMSBセット
#define		LCD_CMD_NORMAL_COLUMNLSB	(0x00)				// カラムアドレス:0x00

#define		LCD_CMD_REVERSE_COLUMNMSB_B	(0x10)				// 反転カラムアドレスMSBセット
#define		LCD_CMD_REVERSE_COLUMNLSB_B	(0x04)				// カラムアドレス:0x04

#define		LCD_CMD_REVERSE_COLUMNMSB	(0x18)				// 反転カラムアドレスMSBセット
#define		LCD_CMD_REVERSE_COLUMNLSB	(0x00)				// カラムアドレス:0x00
// 表示データ
#define		DIS_PAGE_NUM				(8)					// ページ数
#define		DIS_COLBLK_SIZE				(8)					// カラムブロックサイズ(半角1文字のドット幅)
#define		DIS_COL_NUM					(128)				// カラム数
#define		DIS_COLBLK_NUM				(16)				// カラムブロック数(カラム数／カラムブロックサイズ)
#define		DIS_NUM_MAX					(8)					// 表示数値最大数
#define		DIS_SLIM_TBL_OFS			(15)				// 細身半角特殊記号配列オフセット
#define		DIS_SLIM_SPACE				(18)				// 細身半角スペース文字配列オフセット
// 文字コード
#define		NUM_SPACE					(0x20)				// 空白文字
#define		NUM_DOT						(0x2e)				// ドット(小数点)
#define		NUM_MAI						(0x2d)				// マイナス

// 点滅カウント値
enum {
	DISP_START = 0,				// 初期表示'.  '
	DISP_DOT2,					// 2回目表示'.. '
	DISP_DOT3,					// 3回目表示'...'
	DISP_DOT4					// 4回目表示'...'
};
// エラー状態
enum {
	ERROR_IDLE = 0,				// アイドル状態
	ERROR_RESET					// リセット許可画面表示
};

#define		DISP_BLINK_TIME_VALUE		(1001)				// 点滅表示用(1秒)

#define		SELECT_NO					(0)					// 選択'NO'反転

// コントラスト設定値テーブル
//@[B010] 2015-02-25 壬生(変更) start
//@static const uchar contrast_data_tbl[] = {24,28,32,36,40};				// コントラスト設定値テーブル
//@static const uchar contrast_data_b_tbl[] = {24,28,32,36,40};				// コントラスト設定値テーブル (大形表示)
//@[J31] 2018-04-17 吉井(変更) start
//@static const uchar contrast_data_tbl_ci[] = {24,28,32,36,40};			// コントラスト設定値テーブル：シチズン製(大型)
static const uchar contrast_data_tbl_ci[] = {21,25,29,33,37};				// コントラスト設定値テーブル：Unicorn製(大型)
//@[J31] 2018-04-17 吉井(変更) end
static const uchar contrast_data_tbl_ns[] = {34,37,40,45,50};				// コントラスト設定値テーブル：日本精機製
//@[B010] 2015-02-25 壬生(変更) end

//@[-10] 2014-09-30 追加(三並) start
#define		SET_C_ITEM				(" ITEM")
#define		SET_C_PHASE				(" PHASE")
#define		SET_C_VALUE				(" VALUE")
#define		SET_C_RETURN			("MENU^")
#define		SET_C_BAR				(" -        ")

#define	TEST_LCD_STR_VERTICAL	("\x07\x07\x07\x07\x07\x07\x07\x07")									// 千鳥 縦方向時文字列
#define	TEST_LCD_STR_SIDE		("\x07\x07\x07\x07\x07\x07\x07\x07\x07\x07\x07\x07\x07\x07\x07\x07")	// 千鳥 横方向時文字列
#define	TEST_LCD_LOW_VERTICAL	(16)																	// 千鳥 縦方向時行数
#define	TEST_LCD_LOW_SIDE		(8)																		// 千鳥 横方向時行数
#define	TEST_LCD_WHITE_VERTICAL	("\x20\x20\x20\x20\x20\x20\x20\x20")									// 全スペース 縦方向時文字列
#define	TEST_LCD_WHITE_SIDE		("\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20")	// 全スペース 横方向時文字列

//計測画面　表示開始位置
static const uchar postbl_H[4][2]={{2,1},{2,9},{4,1},{4,9}};
static const uchar postbl_V[4][2]={{6,4},{6,6},{6,8},{6,10}};
//計測画面　各相電流フェーズ
static const uchar *phase_str[4]={"1","2","3","N"};
//計測画面　各相間電圧フェーズ
//@ [-11] 2014-11-12 変更(三並) start
//@static const uchar *phase_V[6]={SYMBOL_12,SYMBOL_23,SYMBOL_31,SYMBOL_1N,SYMBOL_2N,SYMBOL_3N};
static const uchar *phase_V[6]={"1-2","2-3","3-1","1-N","2-N","3-N"};
//@ [-11] 2014-11-12 変更(三並) end

//計測画面　FREE画面用文字列
//@ [D041] 2016-08-05 変更(三並) start
//@static const uchar *item_str_free[13]={	"A","V","W","var","Wh","REGWh","varh","PF",
//@//@ [D008] 2016-06-13 変更(正岡) start
//@//@										"Hz","HI(A)","HI(%)","Io","-----"};
//@										"Hz","HI(A)","HI(%)","Ig","-----"};
//@//@ [D008] 2016-06-13 変更(正岡) end
static const uchar *item_str_free[13]={	"I","V","P","Q","EP","EPr","EQ","PF",
										"Hz","HI(A)","HI(%)","Ig","-----"};
//@ [D041] 2016-08-05 変更(三並) end
static const uchar *phase_str_free[12]={"/1","/2","/3","/N","/1-2","/2-3","/3-1",
//@[A109] 2015-01-14 変更(壬生) start
//@										"/1-N","/2-N","/3-N","AVE","/---"};
										"/1-N","/2-N","/3-N","/AVE","/---"};
//@[A109] 2015-01-14 変更(壬生) end
//@[A111] 2015-01-19 変更(香川) start
//@static const uchar *value_str_free[33]={"/  CUR","/   DM","/ DMAX","/  MAX","/  AVE","/    @","/  1st","/  3rd",
//@										"/  5th","/  7th","/  9th","/ 11th","/ 13th","/ 15th","/ 17th",
//@										"/ 19th","/   M@","/ M1st","/ M3rd","/ M5th","/ M7th","/M11th",
//@										"/M13th","/M15th","/M17th","/M19th","/CUR/F","/  CUR","/ DM/F",
//@										"/  DM/","/DMX/F","/ DMX/","/-----"};
//@ [D038] 2016-07-26 変更(三並)start
//@static const uchar *value_str_free[33]={"/  CUR","/   DM","/ DMAX","/  MAX","/    @","/  1st","/  3rd",
//@										"/  5th","/  7th","/  9th","/ 11th","/ 13th","/ 15th","/ 17th",
//@										"/ 19th","/   M@","/ M1st","/ M3rd","/ M5th","/ M7th","/ M9th","/M11th",
//@										"/M13th","/M15th","/M17th","/M19th","/CUR/F","/ CUR/","/ DM/F",
//@										"/  DM/","/DMX/F","/ DMX/","/-----"};
// FREE画面バリュー表示文字列最大数
#define LCD_FREE_VALUE_MAX		(35)
// FREE画面バリュー表示文字列テーブル
static const uchar *value_str_free[LCD_FREE_VALUE_MAX]={"/  CUR","/   DM","/ DMAX","/  MAX","/Total","/  1st","/  3rd",
										"/  5th","/  7th","/  9th","/ 11th","/ 13th","/ 15th","/ 17th",
										"/ 19th","/   M@","/ M1st","/ M3rd","/ M5th","/ M7th","/ M9th","/M11th",
										"/M13th","/M15th","/M17th","/M19th","/CUR/F","/ CUR/","/ DM/F",
										"/  DM/","/DMX/F","/ DMX/","/  THD","/DMAXP","/-----",};
//@ [D038] 2016-07-26 変更(三並)end
//@[A111] 2015-01-19 変更(香川) end
//@[-10] 2014-09-30 追加(三並) end
//@[-10] 2014-10-27 追加(三並) start
static uchar lcd_test_menu_pos = 5;
static const uchar *lcd_test_menu_str[6]={"PTN1","PTN2","PTN3","PTN4","PTN5","END"};
//@[-10] 2014-10-27 追加(三並) end

//@ [D011] 2016-07-01 追加(香川) start
#define		UP_ARROW					(8)				// ↑	縦方向時は下矢印
#define		DOWN_ARROW					(9)				// ↓	縦方向時は上矢印
//@ [D011] 2016-07-01 追加(香川) end

/********************************************************************/
/*      			外部関数宣言部                                  */
/********************************************************************/

//+++++++++++++++++++++++
// フォントデータ		+
//+++++++++++++++++++++++
// 横形表示対応Font/Symbol群
extern	const uchar side_font8[16*8][8];						// 半角フォント
extern	const TYP_FONT16 side_font16[48];						// 全角フォント
extern	const uchar side_slimfont24[19][24];					// 細身半角フォント
extern	const uchar side_symbol16[20][16];						// 特殊記号
//@[-10] 2014-09-30 追加(三並) start
extern	const uchar side_font24_16[13][48];						// フォント4
extern	const uchar side_font16_8[15][16];						// フォント6
extern	const uchar side_font8_4[16*8][4];						// フォント7
//@[-10] 2014-09-30 追加(三並) end

// 縦形表示対応Font/Symbol群
extern	const uchar vertical_font8[16*8][8];					// 半角フォント
extern	const TYP_FONT16 vertical_font16[48];					// 全角フォント
extern	const uchar vertical_slimfont24[19][24];				// 細身半角フォント
extern	const uchar vertical_symbol16[20][16];					// 特殊記号
//@[-10] 2014-09-30 追加(三並) start
extern	const uchar vertical_font24_16[13][48];					// フォント4
extern	const uchar vertical_font16_8[15][16];					// フォント6
extern	const uchar vertical_font8_4[16*8][8];					// フォント7
extern	const uchar *get_dspData_DM_free(void);					// 表示文字取得（デマンド時限）FREE画面用
//@[-10] 2014-09-30 追加(三並) end

//@ [D001] 2016-06-08 追加(香川)start
extern	uchar	measure_guide_status;							// 計測画面用ガイド選択状態
//@ [D001] 2016-06-08 追加(香川)end

/********************************************************************/
/*					プロトタイプ宣言								*/
/********************************************************************/
		void	ini_lib_lcd(void);																							// LCDライブラリ初期化			<1.1>
		void str_set(uchar page, uchar colblk, const uchar *str, uchar chrtype, uchar pos,uchar image);						// 文字列セット					<Z.100>
		void	num_set( NUM_SETD *nsdp );
		void lcd_disp_Date (uchar page, uchar colblk,TIME_DATA val, uchar chrtype, uchar pos, uchar imag);					// 年月日表示					<Z.102>
		void lcd_disp_time( uchar page, uchar colblk, TIME_DATA val, uchar chrtype, uchar pos, uchar imag );				// 時刻表示						<Z.103>
		void lcd_disp_change (uchar sel);																					// 変更許可画面					<Z.104>
		void lcd_disp_reset (uchar sel);																					// リセット許可画面				<Z.105>
		void lcd_disp_setting(void);																						// 処理中画面					<Z.106>
		void lcd_init(void);																								// LCD初期化					<Z.109>
		void lcd_power_off(void);																							// LCD電源切断処理				<Z.110>
		void lcd_drv_dat_tx(void);																							// LCDドライバデータ送信		<Z.111>
static	void lcd_drv_tx_init(void);																							// LCD初期化(データ送信)		<Z.111.1>
		void lcd_contrast(uchar contrast);																					// コントラスト調整出力			<Z.112>
		void lcd_directn(uchar dire);																						// 表示方向設定処理				<Z.113>
		void lcd_disp_error(void);																							// 異常表示画面					<Z.114>
		void int_uca0tx(void);																								// UART0送信割込み処理			<Z.115>
static	void han_str_set(uchar page, uchar colblk, const uchar *str, uchar pos, uchar imag);								// 半角文字列セット				<A.1>
static	void han_dat_verticalset(uchar page, uchar colblk, uchar chr, uchar imag);											// 半角データ縦方向ｾｯﾄ			<A.1.1>
static	void han_dat_sideset(uchar page, uchar colblk, uchar chr, uchar imag);												// 半角データ横方向ｾｯﾄ			<A.1.2>
static	void zen_str_set(uchar page, uchar colblk, const uchar *str, uchar pos, uchar imag);								// 全角文字列ｾｯﾄ				<A.2>
static	void zen_dat_verticalset(uchar page, uchar colblk, const uchar *zen, uchar imag);									// 全角データ縦方向ｾｯﾄ			<A.2.1>
static	void zen_dat_sideset(uchar page, uchar colblk, const uchar *zen, uchar imag);										// 全角データ横方向ｾｯﾄ			<A.2.2>
static	void slimhan_str_set(uchar page, uchar colblk, const uchar *str, uchar pos, uchar imag);							// 細身半角文字列セット			<A.3>
static	void slimhan_dat_verticalset(uchar page, uchar colblk, uchar chr, uchar imag);										// 細身半角ﾃﾞｰﾀ縦方向ｾｯﾄ		<A.3.1>
static	void slimhan_dat_sideset(uchar page, uchar colblk, uchar chr,uchar imag);											// 細身半角ﾃﾞｰﾀ横方向ｾｯﾄ		<A.3.2>
static	void symbol_str_set(uchar page, uchar colblk, const uchar *str, uchar pos, uchar imag);								// 特殊記号文字列セット			<A.4>
static	void symbol_dat_verticalset(uchar page, uchar colblk, uchar chr, uchar imag);										// 特殊記号ﾃﾞｰﾀ縦方向ｾｯﾄ		<A.4.1>
static	void symbol_dat_sideset(uchar page, uchar colblk, uchar chr, uchar imag);											// 特殊記号ﾃﾞｰﾀ横方向ｾｯﾄ		<A.4.2>
static	uchar num_conv (uchar *buff, const long val, uchar db, uchar len, uchar atr);										// 数値変換						<A.5>
		void wait(ushort misecd);																							// ソフトウェアウェイト			<A.6>
static	void drv_cmd_tx(uchar cmd);																							// LCDﾄﾞﾗｲﾊﾞｺﾏﾝﾄﾞ送信			<A.7>
		void lcd_disp_test(void);																							// テストモード中画面			<Z.116>
		void lcd_disp_demo_transit (uchar sel);																				// デモモード移行許可画面		<Z.117>
		void lcd_disp_demo_st_end (uchar sel);																				// デモモード開始/終了許可画面	<Z.118>

//@[-10][-11] 2014-09-30 追加(三並) start
static	void font4_str_set(uchar page, uchar colblk, const uchar *str, uchar pos, uchar imag);								//フォントデータ4セット	<A.8>
static	void font4_dat_verticalset(uchar page, uchar colblk, uchar chr, uchar imag);										//フォントデータ4縦方向セット	<A.8.1>
static	void font4_dat_sideset(uchar page, uchar colblk, uchar chr, uchar imag);											//フォントデータ4横方向セット	<A.8.2>
static	void font6_str_set(uchar page, uchar colblk, const uchar *str, uchar pos, uchar imag);								//フォントデータ6セット	<A.9>
static	void font6_dat_verticalset(uchar page, uchar colblk, uchar chr, uchar imag);										//フォントデータ6縦方向セット	<A.9.1>
static	void font6_dat_sideset(uchar page, uchar colblk, uchar chr, uchar imag);											//フォントデータ6横方向セット	<A.9.2>
		void font7_str_set(uchar page, uchar colblk, const uchar *str, uchar pos, uchar imag, uchar updown);				//フォントデータ７セット	<A.10>
static	void font7_dat_verticalset(uchar page, uchar colblk, uchar chr, uchar imag, uchar updown);							//フォントデータ７縦方向セット	<A.10.1>
static	void font7_dat_sideset(uchar page, uchar colblk, uchar chr, uchar imag);											//フォントデータ７横方向セット	<A.10.2>
//@ [D007] 2016-06-24 追加(香川)start
static	void font7_str_set_menu(uchar page, uchar colblk, const uchar *str, uchar pos, uchar imag, uchar updown);			//フォントデータ７セット(メニュー用)		<A.11>
static	void font7_dat_verticalset_menu(uchar page, uchar colblk, uchar chr, uchar imag, uchar updown);						//フォントデータ７縦方向セット(メニュー用)	<A.11.1>
static	void font7_dat_sideset_menu(uchar page, uchar colblk, uchar chr, uchar imag);										//フォントデータ７横方向セット(メニュー用)	<A.11.2>
static	void han_dat_verticalset_menu(uchar page, uchar colblk, uchar chr, uchar imag);										// 半角データ縦方向ｾｯﾄ			<A.1.1>
static	void han_dat_sideset_menu(uchar page, uchar colblk, uchar chr, uchar imag);											// 半角データ横方向ｾｯﾄ			<A.1.2>
//@ [D007] 2016-06-24 追加(香川)end
																															//メニュー表示(プルダウン)	<LIB.LCD.1>
		void lcd_disp_pdmenu(uchar page, uchar colblk, const uchar **str, uchar max_cnt, uchar fpos, const uchar *title, uchar directin, uchar opt);
																															//ガイド表示				<LIB.LCD.2>
		void lcd_disp_guide(uchar guide_onoff,const uchar * str_guide_item, const uchar *str_guide_phase,const uchar *str_guide_value);
																															//ガイド表示FSEL用			<LIB.LCD.3>
		void lcd_disp_guide_set(uchar guide_onoff,const uchar * str_guide_item, const uchar * str_guide_phase,const uchar * str_guide_value);
																															//設定メニュータイトル表示	<LIB.LCD.4>
		void lcd_disp_set_menu_title(uchar title_onoff,const uchar * str_title1, const uchar * str_title2 ,const uchar *str_title3);
																															//設定メニュー表示			<LIB.LCD.5>
		void lcd_disp_set_menu(uchar page, uchar colblk, const uchar **str, uchar max_cnt, uchar fpos, uchar directin, uchar opt);
		void lcd_disp_return(void);																							//リターン表示				<LIB.LCD.6>
		void lcd_disp_measure_set(uchar *dmt, const uchar *unit, long *measure, uchar db_pos, TIME_DATA *occur);			// 計測表示パターン1		<LIB.LCD.7>
																															// 計測表示パターン2		<LIB.LCD.8>
		void lcd_disp_measure_all_set(uchar *dmt, const uchar *unit,uchar phase, long **measure, uchar *db_pos, uchar max_cnt);
																															// 計測表示パターン3		<LIB.LCD.9>
		void lcd_disp_measure_free_set(uchar item,uchar phase,uchar value,uchar dmt, const uchar *unit, long *measure, uchar db_pos,TIME_DATA *occur,uchar setpos);	
		void lcd_indicator_disp(uchar maxcnt,uchar fpos);																	// インジケータ調整表示画面	<LIB.LCD.10>
static	void lcd_test_menu(void);																							// LcdTestメニュー表示画面	<A.11>
		uchar test_lcd_dsp(void);																							// LCDテスト表示処理		<LIB.LCD.11>
		void lcd_testmode_chk(void);																						// LCDテストモード移行判定	<LIB.LCD.12>
//@[-10][-11] 2014-09-30 追加(三並) end

//@[B010] 2015-02-18 壬生(追加) start
static	void lcd_init_ci(void);																								// ＬＣＤ初期化(Unicorn用)	<Z.109.1>
static	void lcd_init_ns(void);																								// ＬＣＤ初期化(日本精機用)	<Z.109.2>
static	void lcd_drv_tx_init_ci(void);																						// LCD初期化(データ送信)(Unicorn用)<Z.111.2>
static	void lcd_drv_tx_init_ns(void);																						// LCD初期化(データ送信)(日本精機用)<Z.111.3>
//@[B010] 2015-02-18 壬生(追加) end

/********************************************************************/
/*					モジュール間共通データ							*/
/********************************************************************/

__no_init	static	uchar	lcd_image[DIS_PAGE_NUM][DIS_COL_NUM];	// ｲﾒｰｼﾞﾊﾞｯﾌｧ(vertical/side共通)

__no_init	static	uchar	blink_cnt;								// ドット表示カウンタ
__no_init	static	uchar	lcd_error_mode;							// エラーステータス
__no_init	static	uchar	reset_disp_mode;						// リセット表示状態
__no_init	static	uchar	columnmsb;								// カラムアドレス（MSB）
__no_init	static	uchar	columnlsb;								// カラムアドレス（LSB）
__no_init	static	uchar	cmd_tx_flg;								// コマンド送信フラグ

//@[-10] 2014-10-10 追加(三並) start
__no_init	static	uchar	num_workbuff[DIS_NUM_MAX];				// num_conv用ワーク領域
__no_init	static	uchar	num_set_buff[DIS_NUM_MAX];				// num_set用ワーク領域
//@[-10] 2014-10-10 追加(三並) end

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: LCDライブラリ初期化										
	ﾓｼﾞｭｰﾙ番号	: 1.1														
	機能 		: LCDライブラリの初期化を行う								
	呼出		: void ini_lib_lcd(void)									
	引数		: なし														
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void	ini_lib_lcd(void)
{
	/// モジュール間共通データ初期化
	/// ｲﾒｰｼﾞﾊﾞｯﾌｧ(vertical/side共通)
	memset( lcd_image, 0x00, sizeof(lcd_image));
	/// ドット表示カウンタ初期化
	blink_cnt = 0;
	/// エラーステータス初期化
	lcd_error_mode = 0;
	/// リセット表示状態初期化
	reset_disp_mode = 0;
	/// カラムアドレス（MSB）初期化
	columnmsb = 0;
	/// カラムアドレス（LSB）初期化
	columnlsb = 0;
	/// コマンド送信フラグ初期化
	cmd_tx_flg = 0;
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 文字列セット												
	ﾓｼﾞｭｰﾙ番号	: Z.100														
	機能 		: 全文字種別の文字列のセット処理を行う。					
	呼出		: void str_set(uchar page, uchar colblk,const uchar *str,	
							 uchar chrtype, uchar pos,uchar imag)			
	引数		: page		ページアドレス(0～7)							
				  colblk	カラムブロック(0～15)							
				  *str		データポインタ									
				  chrtype	文字種別(0:半角,1:全角,2:細身半角,3:特殊)		
				  pos		セット方向(0:縦方向,1:横方向1,2:横方向2)		
				  imag		イメージ反転表示(0:通常表示,1:反転表示)			
	戻り値		: なし														
	備考		: 															
****************************************************************************/
void str_set(
uchar page, 					//ページアドレス(0～7)
uchar colblk, 					//カラムブロック(0～15)
const uchar *str, 				//データポインタ
uchar chrtype, 					//文字種別(0:半角,1:全角,2:細身半角,3:特殊)
uchar pos,						//セット方向(0:縦方向,1:横方向1,2:横方向2)
uchar image						//イメージ反転表示(0:通常表示,1:反転表示)
)
{
	///【文字種別チェック】
	switch ( chrtype )
	{
		/// 半角文字
		case HANC:	
			///// 半角文字列セット(A.1)を実行する
			han_str_set(page, colblk, str, pos, image);
			break;
		/// 全角文字
		case ZENC:		
			//// 全角文字列セット(A.2)を実行する
			zen_str_set(page, colblk, str, pos, image);
			break;
		/// 細身半角文字
		case SLIMHANC:	
			///// 細身半角文字列セット(A.3)を実行する
			slimhan_str_set(page, colblk, str, pos, image);
			break;
		/// 特殊記号
		case SYMBOL:
			///// 特殊記号セット(A.4)
			symbol_str_set(page, colblk, str, pos, image);
			break;
//@[-11] 2014-11-14 変更(三並) start
		//// フォント4
		case FONT4:	
			///// フォント4セット(A.8)
			font4_str_set(page, colblk, str, pos, image);
			break;
		//// フォント6
		case FONT6:	
			///// フォント6セット(A.9)
			font6_str_set(page, colblk, str, pos, image);
			break;
//@[-11] 2014-11-14 変更(三並) end
		///その他
		default:
			////無処理
			break;
	}
}

/***************************************************************************
	ﾓｼﾞｭｰﾙ名	: 数値セット												
	ﾓｼﾞｭｰﾙ番号	: Z.101														
	機能 		: 引数で指定された数値をLCDのイメージバッファに書込む		
	呼出		: void num_set(NUM_SETD *nsdp)								
	引数		: nsdp		数値表示データポインタ							
	戻り値		: なし														
	備考		: 文字種別の特殊は使用しない								
****************************************************************************/
void	num_set(
 NUM_SETD *nsdp 				//数値表示データ
 )
{
//@[-10] 2014-10-10 変更(三並) start
//@	uchar	str_buff[8];
//@	uchar	ret_st;
//@
//@	// ワークバッファのクリア
//@	memset(str_buff, 0, sizeof(str_buff));	// イメージバッファクリア
//@
//@	// 表示値(引数)を表示用データに変換する
//@	ret_st = num_conv(str_buff, nsdp->val, nsdp->db, nsdp->len, nsdp->atr);					// 数値変換					<A.5>
//@	if ( ret_st != OK )
//@	{
//@		return;
//@	}
//@
//@	// 文字種別より処理を行なう
//@	switch ( nsdp->chrtype )
//@	{
//@		// 半角数値表示
//@		case HANC:
//@			han_str_set(nsdp->page, nsdp->colblk, str_buff, nsdp->pos, nsdp->image);		// 半角文字列セット			<A.1>
//@			break;
//@		// 全角数値表示
//@		case ZENC:
//@			zen_str_set(nsdp->page, nsdp->colblk, str_buff, nsdp->pos, nsdp->image);		// 全角文字列セット			<A.2>
//@			break;
//@		// 細身半角数値表示
//@		case SLIMHANC:
//@			slimhan_str_set(nsdp->page, nsdp->colblk, str_buff, nsdp->pos, nsdp->image);	// 細身半角文字列セット		<A.3>
//@			break;
//@		// それ以外は無処理とする
//@		default:
//@			break;
//@	}
	uchar	ret_st;				///ローカルデータ：表示引数格納値

	/// ワークバッファのクリア
	/// イメージバッファクリア
	memset(num_set_buff, 0, sizeof(num_set_buff));	

	/// 表示値(引数)を表示用データに変換する
	/// 数値変換(A.5)
	ret_st = num_conv(num_set_buff, nsdp->val, nsdp->db, nsdp->len, nsdp->atr);
	
	///【表示引数格納値が0以外】
	if ( ret_st != OK )
	{
		////return
		return;
	}

	/// 文字種別より処理を行なう
	switch ( nsdp->chrtype )
	{
		//// 半角数値表示
		case HANC:
			///// 半角文字列セット(A.1)を実行する
			han_str_set(nsdp->page, nsdp->colblk, num_set_buff, nsdp->pos, nsdp->image);
			break;
		//// 全角数値表示
		case ZENC:
			///// 全角文字列セット(A.2)を実行する
			zen_str_set(nsdp->page, nsdp->colblk, num_set_buff, nsdp->pos, nsdp->image);
			break;
		//// 細身半角数値表示
		case SLIMHANC:
			///// 細身半角文字列セット(A.3)を実行する
			slimhan_str_set(nsdp->page, nsdp->colblk, num_set_buff, nsdp->pos, nsdp->image);
			break;
		//// フォント4
		case FONT4:	
			///// フォント4セット(A.8)
			font4_str_set(nsdp->page, nsdp->colblk, num_set_buff, nsdp->pos, nsdp->image);
			break;
		//// フォント6
		case FONT6:	
			///// フォント6セット(A.9)
			font6_str_set(nsdp->page, nsdp->colblk, num_set_buff, nsdp->pos, nsdp->image);
			break;
		//// それ以外
		default:
			/////無処理
			break;
	}
//@[-10] 2014-10-10 変更(三並) end
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 年月日セット												
	ﾓｼﾞｭｰﾙ番号	: Z.102														
	機能 		: 年月日表示データをLCDのイメージバッファに書込む			
	呼出		: void lcd_disp_Date (uchar page, uchar colblk,TIME_DATA val,
				:   uchar chrtype, uchar pos, uchar imag)					
	引数		: page		ページアドレス(0～7)							
				: colblk	カラムブロック(0～15)							
				: val		表示値(年(0～99),月(1～12),日(1～31))			
				: chrtype	文字種別(0:半角,1:全角,2:細身半角,3:特殊,		
								 4：フォント4,5:フォント6,6:フォント7 )		
				: pos		セット方向(0:縦方向,1:横方向1,2:横方向2)		
				: imag		イメージ反転表示(0:通常表示,1:反転表示)			
	戻り値		: なし														
	備考		: 文字種別の全角、特殊 フォント4、フォント7は使用しない		
****************************************************************************/
void lcd_disp_Date (
uchar page, 			//ページアドレス(0～7)
uchar colblk,			//カラムブロック(0～15)
TIME_DATA val, 			//表示値(年(0～99),月(1～12),日(1～31))
uchar chrtype, 			//文字種別(0:半角,1:全角,2:細身半角,3:特殊,4：フォント4,5:フォント6,6:フォント7 )
uchar pos, 				//セット方向(0:縦方向,1:横方向1,2:横方向2)
uchar imag				//イメージ反転表示(0:通常表示,1:反転表示)
)
{
	uchar	str_buff[16];		//ローカルデータ:バッファ
	
	/// イメージバッファクリア
	memset((char *)str_buff, 0, sizeof(str_buff));	
	
	/// 年月日データ取得
	sprintf((char *)str_buff,"%02x/%02x/%02x",val.year,val.mon,val.day);
	
	///【文字種別チェック】
	switch ( chrtype )
	{
		//// 半角文字
		case HANC:
			///// 半角文字列セット(A.1)を実行する
			han_str_set(page, colblk, str_buff, pos, imag);
			break;
		//// 細身半角文字
		case SLIMHANC:
			///// 細身半角文字列セット(A.3)を実行する
			slimhan_str_set(page, colblk, str_buff, pos, imag);
			break;
//@[-10] 2014-09-30 追加(三並) start
		//// フォント6
		case FONT6:	
			///// フォント6セット(A.9)
			font6_str_set(page, colblk, str_buff, pos, imag);
			break;
//@[-10] 2014-09-30 追加(三並) end
		////その他
		default:
			/////無処理
			break;
	}
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 時刻表示													
	ﾓｼﾞｭｰﾙ番号	: Z.103														
	機能 		: 時刻表示データをLCDのイメージバッファに書込む				
	呼出		: void lcd_disp_time (uchar page, uchar colblk,TIME_DATA val,
				:   uchar chrtype, uchar pos, uchar imag)					
	引数		: page		ページアドレス(0～7)							
 				: colblk	カラムブロック(0～15)							
 				: val		表示値(時(0～23),分(0～59))						
 				: chrtype	文字種別(0:半角,1:全角,2:細身半角,3:特殊,		
									 4：フォント4,5:フォント6,6:フォント7 )	
 				: pos		セット方向(0:縦方向,1:横方向1,2:横方向2)		
				: imag		イメージ反転表示(0:通常表示,1:反転表示)			
	戻り値		: なし														
	備考		: 文字種別の全角、特殊 フォント4、フォント7は使用しない		
****************************************************************************/
void lcd_disp_time ( 
uchar page, 					//ページアドレス
uchar colblk, 					//カラムブロック
TIME_DATA val, 					//表示値(時(0～23),分(0～59))	
uchar chrtype, 					//文字種別(0:半角,1:全角,2:細身半角,3:特殊,4：フォント4,5:フォント6,6:フォント7 )
uchar pos, 						//セット方向(0:縦方向,1:横方向1,2:横方向2)
uchar imag 						//イメージ反転表示(0:通常表示,1:反転表示)
)
{
	uchar	str_buff[8];		///ローカルデータ：バッファ

	/// イメージバッファクリア
	memset(str_buff, 0, sizeof(str_buff));	
	
	/// 時刻データ取得
	sprintf((char *)str_buff,"%02x:%02x",val.hour,val.min);
	
	///【文字種別チェック】
	switch ( chrtype )			
	{
		//// 半角文字
		case HANC:
			///// 半角文字列セット(A.1)を実行する
			han_str_set(page, colblk, str_buff, pos, imag);		
			break;
		//// 細身半角文字
		case SLIMHANC:
			///// 細身半角文字列セット(A.3)を実行する
			slimhan_str_set(page, colblk, str_buff, pos, imag);	
			break;
//@[-10] 2014-09-30 追加(三並) start
		//// フォント6
		case FONT6:	
			///// フォント6セット(A.9)
			font6_str_set(page, colblk, str_buff, pos, imag);	
			break;
//@[-10] 2014-09-30 追加(三並) end
		////その他
		default:
			/////無処理
			break;
	}
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 変更許可画面												
	ﾓｼﾞｭｰﾙ番号	: Z.104														
	機能 		: "Set OK?NO YES"の表示データをLCDのイメージバッファに書込む
	呼出		: void lcd_disp_change(uchar sel)						  	
	引数		: sel		反転位置(0:NO,1:YES)							
	戻り値		: なし														
	備考		: なし 														
****************************************************************************/
void lcd_disp_change (
uchar sel					//反転位置
)
{
//@[-10] 2014-09-30 変更(三並) start
//@	/***************************/
//@	/* "Set OK?"のセット*/
//@	/***************************/
//@	
//@	// 表示方向は縦方向か
//@	if( lcd_set.lcd1.directin == DIS_VERTICAL )
//@	{
//@		// 全角"S"のセット
//@		// 引数：ページ／カラムブロック(8ビット単位)／表示
//@		zen_str_set(7, 0 ,"Ｓ", DIS_VERTICAL,DIS_NORMAL);				// 全角文字列セット		<A.2>
//@		
//@		// 半角"ET"のセット
//@		han_str_set(5, 1 ,"ET", DIS_VERTICAL,DIS_NORMAL);				// 半角文字列セット		<A.1>
//@		
//@		// 全角"OK?"のセット
//@		zen_str_set(5, 3 ,"ＯＫ？", DIS_VERTICAL,DIS_NORMAL);			// 全角文字列セット		<A.2>
//@		
//@		// 反転位置にてデータを切替える
//@		if ( sel == SELECT_NO )
//@		{
//@			// NOが反転表示
//@			// 全角"NO"のセット
//@			zen_str_set(5, 9 ,"ＮＯ　", DIS_VERTICAL,DIS_REVERSE);		// 全角文字列セット		<A.2>
//@			// 全角"YES"のセット
//@			zen_str_set(5, 12 ,"ＹＥＳ", DIS_VERTICAL,DIS_NORMAL);		// 全角文字列セット		<A.2>
//@		}
//@		else
//@		{
//@			// YESが反転表示
//@			// 全角"NO"のセット
//@			zen_str_set(5, 9 ,"ＮＯ　", DIS_VERTICAL,DIS_NORMAL);			// 全角文字列セット		<A.2>
//@			// 全角"YES"のセット
//@			zen_str_set(5, 12 ,"ＹＥＳ", DIS_VERTICAL,DIS_REVERSE);		// 全角文字列セット		<A.2>
//@		}
//@	}
//@	else	// 表示方向横方向
//@	{
//@		// 全角"S"のセット
//@		// 引数：ページ／カラムブロック(8ビット単位)／表示
//@		zen_str_set(0, 0 ,"Ｓ", DIS_SIDE,DIS_NORMAL);					// 全角文字列セット		<A.2>
//@		
//@		// 半角"ET"のセット
//@		han_str_set(1, 2 ,"ET", DIS_SIDE,DIS_NORMAL);					// 半角文字列セット		<A.1>
//@		
//@		// 全角"OK?"のセット
//@		zen_str_set(3, 1 ,"ＯＫ？", DIS_SIDE,DIS_NORMAL);				// 全角文字列セット		<A.2>
//@		
//@		// 反転位置にてデータを切替える
//@		if ( sel == SELECT_NO )
//@		{
//@			// NOが反転表示
//@			// 全角"NO"のセット
//@			zen_str_set(2, 9 ,"ＮＯ　", DIS_SIDE,DIS_REVERSE);			// 全角文字列セット		<A.2>
//@			// 全角"YES"のセット
//@			zen_str_set(5, 9 ,"ＹＥＳ", DIS_SIDE,DIS_NORMAL);			// 全角文字列セット		<A.2>
//@		}
//@		else
//@		{
//@			// YESが反転表示
//@			// 全角"NO"のセット
//@			zen_str_set(2, 9 ,"ＮＯ　", DIS_SIDE,DIS_NORMAL);				// 全角文字列セット		<A.2>v
//@			// 全角"YES"のセット
//@			zen_str_set(5, 9 ,"ＹＥＳ", DIS_SIDE,DIS_REVERSE);			// 全角文字列セット		<A.2>
//@		}
//@	}
	///タイトル表示は各画面で表示する必要があるため
	///ＯＫ？ＹＥＳ/ＮＯのみとして、リセット許可画面を流用
	///リセット許可画面(Z.105)を実行する
	lcd_disp_reset(sel);
//@[-10] 2014-09-30 追加(三並) end
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: リセット許可画面											
	ﾓｼﾞｭｰﾙ番号	: Z.105														
	機能 		: "Reset OK?NO YES"の表示データをLCDのｲﾒｰｼﾞﾊﾞｯﾌｧに書込む	
	呼出		: void lcd_disp_reset(uchar sel)						  	
	引数		: sel		反転位置(0:NO,1:YES)							
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void lcd_disp_reset (
uchar sel					//反転位置(0:NO,1:YES)
)
{
//@[-10] 2014-09-30 変更(三並) start
//@	/***************************/
//@	/* "RESET OK?"のセット*/
//@	/***************************/
//@	
//@	// 表示方向は縦方向か
//@	if( lcd_set.lcd1.directin == DIS_VERTICAL )
//@	{
//@		// 全角"R"のセット
//@		// 引数：ページ／カラムブロック(8ビット単位)／表示
//@		zen_str_set(7, 0 ,"Ｒ", DIS_VERTICAL,DIS_NORMAL);				// 全角文字列セット		<A.2>
//@		
//@		// 半角"ESET"のセット
//@		han_str_set(5, 1 ,"ESET", DIS_VERTICAL,DIS_NORMAL);				// 半角文字列セット		<A.1>
//@		
//@		// 全角"OK?"のセット
//@		zen_str_set(5, 3 ,"ＯＫ？", DIS_VERTICAL,DIS_NORMAL);			// 全角文字列セット		<A.2>
//@		
//@		// 反転位置にてデータを切替える
//@		if ( sel == SELECT_NO )
//@		{
//@			// NOが反転表示
//@			// 全角"NO"のセット
//@			zen_str_set(5, 9 ,"ＮＯ　", DIS_VERTICAL,DIS_REVERSE);		// 全角文字列セット		<A.2>
//@			// 全角"YES"のセット
//@			zen_str_set(5, 12 ,"ＹＥＳ", DIS_VERTICAL,DIS_NORMAL);		// 全角文字列セット		<A.2>
//@		}
//@		else
//@		{
//@			// YESが反転表示
//@			// 全角"NO"のセット
//@			zen_str_set(5, 9 ,"ＮＯ　", DIS_VERTICAL,DIS_NORMAL);			// 全角文字列セット		<A.2>
//@			// 全角"YES"のセット
//@			zen_str_set(5, 12 ,"ＹＥＳ", DIS_VERTICAL,DIS_REVERSE);		// 全角文字列セット		<A.2>
//@		}
//@	}
//@	else	// 表示方向横方向
//@	{
//@		// 全角"R"のセット
//@		// 引数：ページ／カラムブロック(8ビット単位)／表示
//@		zen_str_set(0, 0 ,"Ｒ", DIS_SIDE,DIS_NORMAL);					// 全角文字列セット		<A.2>
//@		
//@		// 半角"ESET"のセット
//@		han_str_set(1, 2 ,"ESET", DIS_SIDE,DIS_NORMAL);					// 半角文字列セット		<A.1>
//@		
//@		// 全角"OK?"のセット
//@		zen_str_set(3, 1 ,"ＯＫ？", DIS_SIDE,DIS_NORMAL);				// 全角文字列セット		<A.2>
//@		
//@		// 反転位置にてデータを切替える
//@		if ( sel == SELECT_NO )
//@		{
//@			// NOが反転表示
//@			// 全角"NO"のセット
//@			zen_str_set(2, 9 ,"ＮＯ　", DIS_SIDE,DIS_REVERSE);			// 全角文字列セット		<A.2>
//@			// 全角"YES"のセット
//@			zen_str_set(5, 9 ,"ＹＥＳ", DIS_SIDE,DIS_NORMAL);			// 全角文字列セット		<A.2>
//@		}
//@		else
//@		{
//@			// YESが反転表示
//@			// 全角"NO"のセット
//@			zen_str_set(2, 9 ,"ＮＯ　", DIS_SIDE,DIS_NORMAL);				// 全角文字列セット		<A.2>
//@			// 全角"YES"のセット
//@			zen_str_set(5, 9 ,"ＹＥＳ", DIS_SIDE,DIS_REVERSE);			// 全角文字列セット		<A.2>
//@		}
//@	}
	///タイトル表示は各画面で表示する必要があるため
	///ＯＫ？ＹＥＳ/ＮＯのみとする。
	
	const uchar * ls_yes_no[2] = {"NO ","YES"};			///ローカルデータ:NO,YES構造体

	///【表示画面が 横】
	if( lcd_set.lcd1.directin == DIS_SIDE )
	{
		//// 設定メニュー表示(LIB.LCD.5)を実行する
//@[-11] 2014-11-04 追加(壬生) start
//@		lcd_disp_set_menu( 3, 11, &ls_yes_no[0], 2, sel, lcd_set.lcd1.directin );
		lcd_disp_set_menu( 3, 11, &ls_yes_no[0], 2, sel, lcd_set.lcd1.directin ,
							(LCD_MENU_OPT_UPDOWNGRF|LCD_MENU_OPT_NEXT_PAGEGRF));
//@[-11] 2014-11-04 追加(壬生) end
		//// 半角文字列セット(A.1)を実行する
		han_str_set(2, 12 ,"OK?", lcd_set.lcd1.directin,DIS_NORMAL);
	}
	///【表示画面が 縦】
	else
	{
		//// 設定メニュー表示(LIB.LCD.5)を実行する
//@[-11] 2014-11-04 追加(壬生) start
//@		lcd_disp_set_menu( 4, 5, &ls_yes_no[0], 2, sel, lcd_set.lcd1.directin );
		lcd_disp_set_menu( 4, 5, &ls_yes_no[0], 2, sel, lcd_set.lcd1.directin,
							(LCD_MENU_OPT_UPDOWNGRF|LCD_MENU_OPT_NEXT_PAGEGRF));
//@[-11] 2014-11-04 追加(壬生) end
		//// 半角文字列セット(A.1)を実行する
		han_str_set(3, 4 ,"OK?", lcd_set.lcd1.directin,DIS_NORMAL);
	}
//@[-10] 2014-09-30 追加(三並) end
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: デモモード移行許可画面									
	ﾓｼﾞｭｰﾙ番号	: Z.117														
	機能 		: "Demo OK?NO YES"の表示データをLCDのｲﾒｰｼﾞﾊﾞｯﾌｧに書込む		
	呼出		: void lcd_disp_demo_transit(uchar sel)					  	
	引数		: sel		反転位置(0:NO,1:YES)							
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void lcd_disp_demo_transit (
uchar sel							//反転位置(0:NO,1:YES)	
)
{
	/***************************/
	/* "RESET OK?"のセット*/
	/***************************/
	///【表示画面が横表示以外】
//@[-10] 2014-09-30 変更(三並) start
//@	if( lcd_set.lcd1.directin == DIS_VERTICAL )
	if( lcd_set.lcd1.directin != DIS_SIDE )
//@[-10] 2014-09-30 変更(三並) end
	{
		//// 全角"D"のセット
		//// 引数：ページ／カラムブロック(8ビット単位)／表示
		//// 全角文字列セット(A.2)を実行する
		zen_str_set(7, 0 ,"Ｄ", DIS_VERTICAL,DIS_NORMAL);
		
		//// 半角"EMO"のセット
		//// 半角文字列セット(A.1)を実行する
		han_str_set(5, 1 ,"EMO", DIS_VERTICAL,DIS_NORMAL);
		
		//// 全角"OK?"のセット
		//// 全角文字列セット(A.2)を実行する
		zen_str_set(5, 3 ,"ＯＫ？", DIS_VERTICAL,DIS_NORMAL);
		
		//// 【反転位置がNO】
		if ( sel == SELECT_NO )
		{
			///// NOが反転表示
			///// 全角"NO"のセット
			///// 全角文字列セット(A.2)を実行する
			zen_str_set(5, 9 ,"ＮＯ　", DIS_VERTICAL,DIS_REVERSE);
			///// 全角"YES"のセット
			///// 全角文字列セット(A.2)を実行する
			zen_str_set(5, 12 ,"ＹＥＳ", DIS_VERTICAL,DIS_NORMAL);
		}
		////【その他】
		else
		{
			///// YESが反転表示
			///// 全角"NO"のセット
			///// 全角文字列セット(A.2)を実行する
			zen_str_set(5, 9 ,"ＮＯ　", DIS_VERTICAL,DIS_NORMAL);
			///// 全角"YES"のセット
			///// 全角文字列セット(A.2)を実行する
			zen_str_set(5, 12 ,"ＹＥＳ", DIS_VERTICAL,DIS_REVERSE);
		}
	}
	///【表示方向横方向】
	else	
	{
		//// 全角"D"のセット
		//// 引数：ページ／カラムブロック(8ビット単位)／表示
		//// 全角文字列セット(A.2)を実行する
		zen_str_set(0, 0 ,"Ｄ", DIS_SIDE,DIS_NORMAL);
		
		//// 半角"EMO"のセット
		//// 半角文字列セット(A.1)を実行する
		han_str_set(1, 2 ,"EMO", DIS_SIDE,DIS_NORMAL);
		
		//// 全角"OK?"のセット
		//// 全角文字列セット(A.2)を実行する
		zen_str_set(3, 1 ,"ＯＫ？", DIS_SIDE,DIS_NORMAL);
		
		//// 【反転位置がNO】
		if ( sel == SELECT_NO )
		{
			///// NOが反転表示
			///// 全角"NO"のセット
			///// 全角文字列セット(A.2)を実行する
			zen_str_set(2, 9 ,"ＮＯ　", DIS_SIDE,DIS_REVERSE);
			///// 全角"YES"のセット
			///// 全角文字列セット(A.2)を実行する
			zen_str_set(5, 9 ,"ＹＥＳ", DIS_SIDE,DIS_NORMAL);
		}
		////【その他】
		else
		{
			///// YESが反転表示
			///// 全角"NO"のセット
			///// 全角文字列セット(A.2)を実行する
			zen_str_set(2, 9 ,"ＮＯ　", DIS_SIDE,DIS_NORMAL);
			///// 全角"YES"のセット
			///// 全角文字列セット(A.2)を実行する
			zen_str_set(5, 9 ,"ＹＥＳ", DIS_SIDE,DIS_REVERSE);
		}
	}
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: デモモード開始/終了許可画面								
	ﾓｼﾞｭｰﾙ番号	: Z.118														
	機能 		: "デモモード開始/終了 OK?NO YES"の表示データをLCDの		
 		 		: ｲﾒｰｼﾞﾊﾞｯﾌｧに書込む										
	呼出		: void lcd_disp_demo_st_end(uchar sel)						
	引数		: sel		反転位置(0:NO,1:YES)							
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void lcd_disp_demo_st_end (
uchar sel						//反転位置(0:NO,1:YES)
)
{
//@[-10] 2014-10-22 変更(三並) start
//@	const uchar *title_zen;			// タイトル(全角)のポインタ
//@	const uchar *title_han;			// タイトル(半角)のポインタ
//@	
//@	/************************************/
//@	/* タイトル(左上表示)文字列の選択	*/
//@	/************************************/
//@	if (demo_inf.dsp_data.select == DEMO_SELECT_MODE0)					// デモモード0開始
//@	{
//@		title_zen = "Ｍ";
//@		title_han = "ODE0";
//@	}
//@	else if (demo_inf.dsp_data.select == DEMO_SELECT_MODE1)				// デモモード1開始
//@	{
//@		title_zen = "Ｍ";
//@		title_han = "ODE1";
//@	}
//@	else																// デモモード終了
//@	{
//@		title_zen = "Ｄ";
//@		title_han = "EMOEND";
//@	}
//@	
//@	/************************************/
//@	/* "デモモード開始/終了 OK?"のセット*/
//@	/************************************/
//@	// 表示方向は縦方向か
//@	if( lcd_set.lcd1.directin != DIS_SIDE )
//@	{
//@		// タイトル(全角)のセット
//@		// 引数：ページ／カラムブロック(8ビット単位)／表示
//@		zen_str_set(7, 0 , title_zen, DIS_VERTICAL,DIS_NORMAL);			// 全角文字列セット		<A.2>
//@		
//@		// タイトル(半角)のセット
//@		han_str_set(5, 1 , title_han, DIS_VERTICAL,DIS_NORMAL);			// 半角文字列セット		<A.1>
//@		
//@		// 全角"OK?"のセット
//@		zen_str_set(5, 3 ,"ＯＫ？", DIS_VERTICAL,DIS_NORMAL);			// 全角文字列セット		<A.2>
//@		
//@		// 反転位置にてデータを切替える
//@		if ( sel == SELECT_NO )
//@		{
//@			// NOが反転表示
//@			// 全角"NO"のセット
//@			zen_str_set(5, 9 ,"ＮＯ　", DIS_VERTICAL,DIS_REVERSE);		// 全角文字列セット		<A.2>
//@			// 全角"YES"のセット
//@			zen_str_set(5, 12 ,"ＹＥＳ", DIS_VERTICAL,DIS_NORMAL);		// 全角文字列セット		<A.2>
//@		}
//@		else
//@		{
//@			// YESが反転表示
//@			// 全角"NO"のセット
//@			zen_str_set(5, 9 ,"ＮＯ　", DIS_VERTICAL,DIS_NORMAL);		// 全角文字列セット		<A.2>
//@			// 全角"YES"のセット
//@			zen_str_set(5, 12 ,"ＹＥＳ", DIS_VERTICAL,DIS_REVERSE);		// 全角文字列セット		<A.2>
//@		}
//@	}
//@	else	// 表示方向横方向
//@	{
//@		// タイトル(全角)のセット
//@		// 引数：ページ／カラムブロック(8ビット単位)／表示
//@		zen_str_set(0, 0 , title_zen, DIS_SIDE,DIS_NORMAL);				// 全角文字列セット		<A.2>
//@		
//@		// タイトル(半角)のセット
//@		han_str_set(1, 2 , title_han, DIS_SIDE,DIS_NORMAL);				// 半角文字列セット		<A.1>
//@		
//@		// 全角"OK?"のセット
//@		zen_str_set(3, 1 ,"ＯＫ？", DIS_SIDE,DIS_NORMAL);				// 全角文字列セット		<A.2>
//@		
//@		// 反転位置にてデータを切替える
//@		if ( sel == SELECT_NO )
//@		{
//@			// NOが反転表示
//@			// 全角"NO"のセット
//@			zen_str_set(2, 9 ,"ＮＯ　", DIS_SIDE,DIS_REVERSE);			// 全角文字列セット		<A.2>
//@			// 全角"YES"のセット
//@			zen_str_set(5, 9 ,"ＹＥＳ", DIS_SIDE,DIS_NORMAL);			// 全角文字列セット		<A.2>
//@		}
//@		else
//@		{
//@			// YESが反転表示
//@			// 全角"NO"のセット
//@			zen_str_set(2, 9 ,"ＮＯ　", DIS_SIDE,DIS_NORMAL);			// 全角文字列セット		<A.2>
//@			// 全角"YES"のセット
//@			zen_str_set(5, 9 ,"ＹＥＳ", DIS_SIDE,DIS_REVERSE);			// 全角文字列セット		<A.2>
//@		}
//@	}

	//// 【表示方向が横以外】
	if( lcd_set.lcd1.directin != DIS_SIDE )
	{
		//// タイトル(全角)のセット
		//// 全角文字列セット(A.2)を実行する
		zen_str_set(7, 0 , "Ｄ", DIS_VERTICAL,DIS_NORMAL);		
		//// タイトル(半角)のセット
		//// 半角文字列セット(A.1)を実行する
		han_str_set(5, 1 , "EMO", DIS_VERTICAL,DIS_NORMAL);		
	}
	/// 【表示方向横方向】
	else	
	{
		//// タイトル(全角)のセット
		//// 引数：ページ／カラムブロック(8ビット単位)／表示
		//// 全角文字列セット(A.2)を実行する
		zen_str_set(0, 0 , "Ｄ", DIS_SIDE,DIS_NORMAL);			
		//// タイトル(半角)のセット
		//// 半角文字列セット(A.1)を実行する
		han_str_set(1, 2 , "EMO", DIS_SIDE,DIS_NORMAL);			
	}
	///ＯＫ？ＹＥＳ/ＮＯのみとして、リセット許可画面を流用
	///リセット許可画面(Z.105)を実行する
	lcd_disp_reset(sel);
//@[-10] 2014-10-22 変更(三並) end
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 処理中画面												
	ﾓｼﾞｭｰﾙ番号	: Z.106														
	機能 		: "Now Setting"の表示データをLCDのｲﾒｰｼﾞﾊﾞｯﾌｧに書込む		
	呼出		: void lcd_disp_setting(void)							  	
	引数		: なし														
	戻り値		: なし														
	備考		: なし														
***************************************************************************/
void lcd_disp_setting(void)
{
	ushort	tim_read;				//ローカルデータ:タイマリード
	
	/***************************/
	/* "Now Setting..."のセット*/
	/***************************/
	/// 【表示方向は横以外】
//@[-10] 2014-09-30 変更(三並) start
//@	if( lcd_set.lcd1.directin == DIS_VERTICAL )
	if( lcd_set.lcd1.directin != DIS_SIDE )
//@[-10] 2014-09-30 変更(三並) end
	{
		//// 全角"N"のセット
		//// 引数：ページ／カラムブロック(8ビット単位)／表示
		//// 全角文字列セット(A.2)を実行する
		zen_str_set(7, 0 ,"Ｎ", DIS_VERTICAL,DIS_NORMAL);
		
		//// 半角"OW"のセット
		//// 半角文字列セット(A.1)を実行する
		han_str_set(5, 1 ,"OW", DIS_VERTICAL,DIS_NORMAL);
		
		//// 全角"S"のセット
		//// 全角文字列セット(A.2)を実行する
		zen_str_set(7, 3 ,"Ｓ", DIS_VERTICAL,DIS_NORMAL);
		
		//// 半角"ETTING"のセット
		//// 半角文字列セット(A.1)を実行する
		han_str_set(5, 4 ,"ETTING", DIS_VERTICAL,DIS_NORMAL);

		//// 1秒毎にドット表示を変更する
		////【ドット表示カウンタチェック】
		switch ( blink_cnt )
		{
			/////初期位置
			case DISP_START:
				////// 半角文字列セット(A.1)を実行する
				han_str_set(2, 6 ,".  ", DIS_VERTICAL,DIS_NORMAL);
				break;
			/////2回目表示
			case DISP_DOT2:
				////// 半角文字列セット(A.1)を実行する
				han_str_set(2, 6 ,".. ", DIS_VERTICAL,DIS_NORMAL);
				break;
			/////3回目表示
			case DISP_DOT3:
				////// 半角文字列セット(A.1)を実行する
				han_str_set(2, 6 ,"...", DIS_VERTICAL,DIS_NORMAL);
				break;
			/////4回目表示
			default:
				////// 半角文字列セット(A.1)を実行する
				han_str_set(2, 6 ,"   ", DIS_VERTICAL,DIS_NORMAL);
				break;
		}
	}
	///【表示方向横方向】
	else	
	{
		//// 全角"N"のセット
		//// 引数：ページ／カラムブロック(8ビット単位)／表示
		//// 全角文字列セット(A.2)を実行する
		zen_str_set(0, 0 ,"Ｎ", DIS_SIDE,DIS_NORMAL);
		
		//// 半角"OW"のセット
		//// 半角文字列セット(A.1)を実行する
		han_str_set(1, 2 ,"OW", DIS_SIDE,DIS_NORMAL);
		
		//// 全角"S"のセット
		//// 全角文字列セット(A.2)を実行する
		zen_str_set(0, 5 ,"Ｓ", DIS_SIDE,DIS_NORMAL);
		
		//// 半角"ETTING"のセット
		//// 半角文字列セット(A.1)を実行する
		han_str_set(1, 7 ,"ETTING", DIS_SIDE,DIS_NORMAL);
		
		//// 1秒毎にドット表示を変更する
		////【ドット表示カウンタチェック】
		switch ( blink_cnt )
		{
			/////初期位置
			case DISP_START:
				////// 半角文字列セット(A.1)を実行する
				han_str_set(1, 13 ,".  ", DIS_SIDE,DIS_NORMAL);
				break;
			/////2回目表示
			case DISP_DOT2:
				////// 半角文字列セット(A.1)を実行する
				han_str_set(1, 13 ,".. ", DIS_SIDE,DIS_NORMAL);
				break;
			/////3回目表示
			case DISP_DOT3:
				////// 半角文字列セット(A.1)を実行する
				han_str_set(1, 13 ,"...", DIS_SIDE,DIS_NORMAL);
				break;
			/////4回目表示
			default:
				////// 半角文字列セット(A.1)を実行する
				han_str_set(1, 13 ,"   ", DIS_SIDE,DIS_NORMAL);
				break;
		}
	}
	/// タイマ値呼出し
	/// 汎用タイマリード(1ms毎)<LIB.3>を実行する
	tim_read = LIB_com_tim_read_1ms(D_TIM_1MS_DISP_BLNK);
	/// 1秒タイムアウトの場合
	if ( tim_read <= TIME_UP )
	{
		//// 1秒タイマ設定
		//// 汎用タイマライト(1ms毎)<LIB.4>を実行する
		LIB_com_tim_write_1ms(D_TIM_1MS_DISP_BLNK, DISP_BLINK_TIME_VALUE);
		
		////【ドット表示カウンタが4回以上表示】
		if ( blink_cnt >= DISP_DOT4 )
		{
			/////ドット表示カウンタを0にする
			blink_cnt = DISP_START;
		}
		////【その他】
		else
		{
			/////ドット表示カウンタをインクリメント
			blink_cnt++ ;
		}
	}
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: テストモード中画面										
	ﾓｼﾞｭｰﾙ番号	: Z.116														
	機能 		: "Now Test"の表示データをLCDのｲﾒｰｼﾞﾊﾞｯﾌｧに書込む			
	呼出		: void lcd_disp_test(void)								  	
	引数		: なし														
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void lcd_disp_test(void)
{
	ushort	tim_read;					//ローカルデータ:タイマリード
	
	/************************/
	/* "Now Test..."のセット*/
	/************************/
	/// 【表示方向は横以外】
//@[-10] 2014-09-30 変更(三並) start
//@	if( lcd_set.lcd1.directin == DIS_VERTICAL )
	if( lcd_set.lcd1.directin != DIS_SIDE )
//@[-10] 2014-09-30 変更(三並) end
	{
		//// 全角"Ｎ"のセット
		//// 引数：ページ／カラムブロック(8ビット単位)／表示
		//// 全角文字列セット(A.2)を実行する
		zen_str_set(7, 0 ,"Ｎ", DIS_VERTICAL,DIS_NORMAL);
		
		//// 半角"OW"のセット
		//// 半角文字列セット(A.1)を実行する
		han_str_set(5, 1 ,"OW", DIS_VERTICAL,DIS_NORMAL);
		
		//// 全角"Ｔ"のセット
		//// 全角文字列セット(A.2)を実行する
		zen_str_set(7, 3 ,"Ｔ", DIS_VERTICAL,DIS_NORMAL);
		
		//// 半角"EST"のセット
		//// 半角文字列セット(A.1)を実行する
		han_str_set(5, 4 ,"EST", DIS_VERTICAL,DIS_NORMAL);

		//// 1秒毎にドット表示を変更する
		////【ドット表示カウンタチェック】
		switch ( blink_cnt )
		{
			/////初期位置
			case DISP_START:
				////// 半角文字列セット(A.1)を実行する
				han_str_set(2, 4 ,".  ", DIS_VERTICAL,DIS_NORMAL);
				break;
			/////2回目表示
			case DISP_DOT2:
				////// 半角文字列セット(A.1)を実行する
				han_str_set(2, 4 ,".. ", DIS_VERTICAL,DIS_NORMAL);
				break;
			/////3回目表示
			case DISP_DOT3:
				////// 半角文字列セット(A.1)を実行する
				han_str_set(2, 4 ,"...", DIS_VERTICAL,DIS_NORMAL);
				break;
			/////4回目表示
			default:
				////// 半角文字列セット(A.1)を実行する
				han_str_set(2, 4 ,"   ", DIS_VERTICAL,DIS_NORMAL);
				break;
		}
	}
	///【表示方向横方向】
	else
	{
		//// 全角"Ｎ"のセット
		//// 引数：ページ／カラムブロック(8ビット単位)／表示
		//// 全角文字列セット(A.2)を実行する
		zen_str_set(0, 0 ,"Ｎ", DIS_SIDE,DIS_NORMAL);
		
		//// 半角"OW"のセット
		//// 半角文字列セット(A.1)を実行する
		han_str_set(1, 2 ,"OW", DIS_SIDE,DIS_NORMAL);
		
		//// 全角"Ｔ"のセット
		//// 全角文字列セット(A.2)を実行する
		zen_str_set(0, 5 ,"Ｔ", DIS_SIDE,DIS_NORMAL);
		
		//// 半角"EST"のセット
		//// 半角文字列セット(A.1)を実行する
		han_str_set(1, 7 ,"EST", DIS_SIDE,DIS_NORMAL);
		
		//// 1秒毎にドット表示を変更する
		////【ドット表示カウンタチェック】
		switch ( blink_cnt )
		{
			/////初期位置
			case DISP_START:
				//// 半角文字列セット(A.1)を実行する
				han_str_set(1, 10 ,".  ", DIS_SIDE,DIS_NORMAL);
				break;
			/////2回目表示
			case DISP_DOT2:
				//// 半角文字列セット(A.1)を実行する
				han_str_set(1, 10 ,".. ", DIS_SIDE,DIS_NORMAL);
				break;
			/////3回目表示
			case DISP_DOT3:
				//// 半角文字列セット(A.1)を実行する
				han_str_set(1, 10 ,"...", DIS_SIDE,DIS_NORMAL);
				break;
			/////4回目表示
			default:
				//// 半角文字列セット(A.1)を実行する
				han_str_set(1, 10 ,"   ", DIS_SIDE,DIS_NORMAL);
				break;
		}
	}
	/// タイマ値呼出し
	/// 汎用タイマリード(1ms毎)<LIB.3>を実行する	
	tim_read = LIB_com_tim_read_1ms(D_TIM_1MS_DISP_BLNK);
		
	/// 1秒タイムアウトの場合
	/// 【タイマリードがﾀｲﾑｱｳﾄ】
	if ( tim_read <= TIME_UP )
	{
		//// 1秒タイマ設定
		//// 汎用タイマライト(1ms毎)<LIB.4>を実行する
		LIB_com_tim_write_1ms(D_TIM_1MS_DISP_BLNK, DISP_BLINK_TIME_VALUE);
		
		////【ドット表示カウンタが4以上】
		if ( blink_cnt >= DISP_DOT4 )
		{
			/////ドット表示カウンタを0にする
			blink_cnt = DISP_START;
		}
		////【その他】
		else
		{
			/////ドット表示カウンタをインクリメント
			blink_cnt++ ;
		}
	}
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: ＬＣＤ初期化												
	ﾓｼﾞｭｰﾙ番号	: Z.109														
	機能 		: LCDドライバーの初期化処理を行う。							
	呼出		: void lcd_init(void)										
	引数		: なし														
	戻り値		: なし														
	備考		: なし 														
****************************************************************************/
void lcd_init(void)
{
	/// クロック同期形シリアルI/Oモード設定

	/// クロック同期形シリアルI/O(UCA0)モード設定
	/// UARTモード選択
	UCA0CTLW0 = UCCKPL + UCMSB + UCMST + UCSYNC + UCSSEL_2 + UCSWRST;
	/// ボーレート設定下位/上位
	UCA0BR0 = 0xF0;
	/// 102.4kbps(102400=1/(1/24576M*240))
	UCA0BR1 = 0x00;
	/// ステータスレジスタクリア
	UCA0STATW &= (uchar)0x00;
	/// 変調制御レジスタクリア
    UCA0MCTLW = 0;
    /// Clear SW reset,resume operation
	UCA0CTL1 &= (uchar)(UCSWRST^0xff);
	/// 送受信割込み要求フラグクリア
	UCA0IFG &= (uchar)(UCTXIFG^0xff);
	UCA0IFG &= (uchar)(UCRXIFG^0xff);
	/// 送受信割込み禁止
	UCA0IE &= (uchar)(UCTXIE^0xff);
	UCA0IE &= (uchar)(UCRXIE^0xff);

	///	100msはWDT周期に尤度なしのため処理を入れる
	/// WDTリセット(Z.x)を実行する
	LIB_wdt_reset();
	/// LCDドライバ電源安定待ち
	/// 100msウェイト：ソフトウェアタイマ(A.6)を実行する
	wait(100);
	
//@[B010] 2015-02-18 壬生(変更) start
//@	/// 【表示制御(表示動作モード)が1:大形表示の場合】
//@	if ( DISP_MODE_OUTSIDE == dispcnt.disp_mode )
//@	{
//@		//// LCDドライバ、リセット解除
//@		//// P3.4(/RES)＝LOW(RESETはmin：1ns巾でOK)
//@		P3OUT &= (uchar)(LCD_RES^0xff);	
//@		//// P3.4(/RES)＝HIGH
//@		P3OUT |= LCD_RES;
//@		
//@		//// 1ms待ち
//@		//// ソフトウェアウェイト(A.6)を実行する
//@		wait(1);
//@		
//@		//// 表示設定
//@		//// LCDドライバコマンド送信(A.7)を実行する
//@		drv_cmd_tx(LCD_CMD_DISOFF);
//@		//// LCDドライバコマンド送信(A.7)を実行する
//@		drv_cmd_tx(LCD_CMD_INVERSION_DISOFF);
//@		
//@		//// 表示方向設定(ADC/SHL選択)
//@		//// 表示方向設定値処理(Z.113)
//@		lcd_directn((uchar)lcd_set.lcd1.directin);
//@		
//@		//// LCDバイアスセット(BIAS＝１)：コマンド(Ａ３ｈ)
//@		//// LCDドライバコマンド送信(A.7)を実行する
//@		drv_cmd_tx(LCD_CMD_BIAS);
//@		
//@		//// レギュレータレジスタ選択(5.5)：コマンド(２５ｈ)
//@		//// LCDドライバコマンド送信(A.7)を実行する
//@		drv_cmd_tx(LCD_CMD_R_B);
//@		
//@		//// リファレンスボルテージ選択モード選択：コマンド(８１ｈ)
//@		//// LCDドライバコマンド送信(A.7)を実行する
//@		drv_cmd_tx(LCD_CMD_RVM);
//@		//// LCDドライバコマンド送信(A.7)を実行する
//@		drv_cmd_tx(LCD_CMD_RVOL_B);
//@		
//@		//// 昇圧比選択
//@		//// LCDドライバコマンド送信(A.7)を実行する
//@		drv_cmd_tx(LCD_CMD_HBM);
//@		//// LCDドライバコマンド送信(A.7)を実行する
//@		drv_cmd_tx(LCD_CMD_HBVOL);
//@		
//@		//// ボルテージコンバータON(VC＝１)：コマンド(２Ｃｈ)
//@		//// LCDドライバコマンド送信(A.7)を実行する
//@		drv_cmd_tx(LCD_CMD_PWR1_ON);
//@		
//@		//// ボルテージコンバータ安定待ち(1msウェイト)
//@		//// ソフトウェアウェイト(A.6)を実行する
//@		wait(1);
//@		
//@		//// ボルテージレギュレータON(VR＝１)：コマンド(２Ｅｈ)
//@		//// LCDドライバコマンド送信(A.7)を実行する
//@		drv_cmd_tx(LCD_CMD_PWR2_ON);
//@		
//@		//// ボルテージレギュレータ安定待ち(1msウェイト)
//@		//// ソフトウェアウェイト(A.6)を実行する
//@		wait(1);
//@		
//@		//// ボルテージフォロワON(VF＝１)：コマンド(２Ｆｈ)
//@		//// LCDドライバコマンド送信(A.7)を実行する
//@		drv_cmd_tx(LCD_CMD_PWR3_ON);
//@		
//@		//// OTP制御
//@		//// LCDドライバコマンド送信(A.7)を実行する
//@		drv_cmd_tx(LCD_CMD_OTP1);
//@		//// LCDドライバコマンド送信(A.7)を実行する
//@		drv_cmd_tx(LCD_CMD_OTP2);
//@		//// LCDドライバコマンド送信(A.7)を実行する
//@		drv_cmd_tx(LCD_CMD_OTP3);
//@		//// LCDドライバコマンド送信(A.7)を実行する
//@		drv_cmd_tx(LCD_CMD_OTP4);
//@		//// LCDドライバコマンド送信(A.7)を実行する
//@		drv_cmd_tx(LCD_CMD_OTP5);
//@	}
//@	/// 【表示制御(表示動作モード)が1:大形表示以外の場合】
//@	else
//@	{
//@		//// LCDドライバ、リセット解除
//@		//// P3.4(/RES)＝LOW(RESETはmin：1ns巾でOK)
//@		P3OUT &= (uchar)(LCD_RES^0xff);	
//@		//// P3.4(/RES)＝HIGH
//@		P3OUT |= LCD_RES;
//@		
//@		//// ソフトウェアウェイト(A.6)を実行する
//@		wait(1);
//@		//// 内部オシレータON(内部オシレータ回路スタート)：コマンド(ＡＢｈ)
//@		//// LCDドライバコマンド送信(A.7)を実行する
//@		drv_cmd_tx(LCD_CMD_OSCON);
//@		
//@		//// 表示方向設定(ADC/SHL選択)
//@		//// 表示方向設定値処理(Z.113)
//@		lcd_directn((uchar)lcd_set.lcd1.directin);
//@		
//@		//// LCDバイアスセット(BIAS＝１)：コマンド(Ａ３ｈ)
//@		//// LCDドライバコマンド送信(A.7)を実行する
//@		drv_cmd_tx(LCD_CMD_BIAS);
//@		
//@		//// ボルテージコンバータON(VC＝１)：コマンド(２Ｃｈ)
//@		//// LCDドライバコマンド送信(A.7)を実行する
//@		drv_cmd_tx(LCD_CMD_PWR1_ON);
//@		
//@		//// ボルテージコンバータ安定待ち(1msウェイト)
//@		//// ソフトウェアウェイト(A.6)を実行する
//@		wait(1);
//@		
//@		//// ボルテージレギュレータON(VR＝１)：コマンド(２Ｅｈ)
//@		//// LCDドライバコマンド送信(A.7)を実行する
//@		drv_cmd_tx(LCD_CMD_PWR2_ON);
//@		
//@		//// ボルテージレギュレータ安定待ち(1msウェイト)
//@		//// ソフトウェアウェイト(A.6)を実行する
//@		wait(1);
//@		
//@		//// ボルテージフォロワON(VF＝１)：コマンド(２Ｆｈ)
//@		//// LCDドライバコマンド送信(A.7)を実行する
//@		drv_cmd_tx(LCD_CMD_PWR3_ON);
//@		
//@		//// レギュレータレジスタ選択(5.5)：コマンド(２２ｈ)
//@		//// LCDドライバコマンド送信(A.7)を実行する
//@		drv_cmd_tx(LCD_CMD_R);
//@		
//@		//// リファレンスボルテージ選択及びコントラスト調整
//@		//// コントラスト調整値は32に設定
//@		//// コントラスト調整処理(Z.112)を実行する
//@		lcd_contrast(LCD_CMD_RVOL);
//@	}
	
	/// 【メーカー種別が0:Unicorn(大形表示)の場合】
	if ( DISP_MAKER_CI == dispcnt.maker )
	{
		////ＬＣＤ初期化(Unicorn用)(Z.109.1)を実行する
		lcd_init_ci();
	}
	/// 【メーカー種別が1:日本精機の場合】
	else
	{
		////ＬＣＤ初期化(日本精機用)(Z.109.2)を実行する
		lcd_init_ns();
	}
//@[B010] 2015-02-18 壬生(変更) end
	
	///	100msはWDT周期に尤度なしのため処理を入れる
	/// WDTリセット(Z.x)を実行する
	LIB_wdt_reset();
	/// 100msウェイト：ソフトウェアタイマ(A.6)を実行する
	wait(100);

	/// モジュール間共通データの初期化
	/// ドット表示カウンタのクリア
	blink_cnt = 0;
	/// エラーステータスのクリア
	lcd_error_mode = 0;
	/// リセット表示状態のクリア
	reset_disp_mode = 0;
	/// ノーマルカラムアドレスMSBをセット
	columnmsb = LCD_CMD_NORMAL_COLUMNMSB;
	/// ノーマルカラムアドレスLSBをセット
	columnlsb = LCD_CMD_NORMAL_COLUMNLSB;
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: LCD電源切断処理											
	ﾓｼﾞｭｰﾙ番号	: Z.110														
	機能 		: LCDドライバの電源切断処理を行う。							
	呼出		: void lcd_power_off(void)									
	引数		: なし														
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void lcd_power_off(void)
{
	/// 【表示制御(表示動作モード)が1:大形表示の場合】
	if ( DISP_MODE_OUTSIDE == dispcnt.disp_mode )
	{
		//// スタティック・インジケータ・モード設定OFF：コマンド(ＡＣｈ)
		//// LCDドライバコマンド送信(A.7)を実行する
		drv_cmd_tx(LCD_CMD_STATIC_INDOFF);
		//// 表示OFF：コマンド(ＡＥｈ)
		//// LCDドライバコマンド送信(A.7)を実行する
		drv_cmd_tx(LCD_CMD_DISOFF);
		//// 全表示ON：コマンド(Ａ５ｈ)
		//// LCDドライバコマンド送信(A.7)を実行する
		drv_cmd_tx(LCD_CMD_ALL_DISON);
		//// LCDドライバ、リセット
		//// P3.4(/RES)＝HIGH
		P3OUT |= LCD_RES;
		//// P3.4(/RES)＝LOW
		P3OUT &= (uchar)(LCD_RES^0xff);
	}
	/// 【表示制御(表示動作モード)が1:大形表示以外の場合】
	else
	{
		//// 表示OFF：コマンド(ＡＥｈ)
		//// LCDドライバコマンド送信(A.7)を実行する
		drv_cmd_tx(LCD_CMD_DISOFF);
		//// ボルテージレギュレターOFF：コマンド(２Ｄｈ)
		//// LCDドライバコマンド送信(A.7)を実行する
		drv_cmd_tx(LCD_CMD_PWR2_OFF);
		//// 50msはWDT周期に尤度はあるが念のため処理を入れる
		//// WDTリセット(Z.x)を実行する
		LIB_wdt_reset();
		//// 50msウェイト：ソフトウェアタイマ(A.6)を実行する
		wait(50);
		//// ボルテージフォロワOFF：コマンド(２Ｃｈ)
		//// LCDドライバコマンド送信(A.7)を実行する
		drv_cmd_tx(LCD_CMD_PWR3_OFF);
		//// 1ms待ち
		//// ソフトウェアウェイト(A.6)を実行する
		wait(1);
		//// ボルテージコンバータOFF：コマンド(２８ｈ)
		//// LCDドライバコマンド送信(A.7)を実行する
		drv_cmd_tx(LCD_CMD_PWR1_OFF);
		//// 1ms待ち
		//// ソフトウェアウェイト(A.6)を実行する
		wait(1);
		//// ディスチャージ・イネーブル：コマンド(７０ｈ)
		//// LCDドライバコマンド送信(A.7)を実行する
		drv_cmd_tx(LCD_CMD_PWR4_ON);
		//// 100msはWDT周期に尤度なしのため処理を入れる
		//// WDTリセット(Z.x)を実行する
		LIB_wdt_reset();
		//// 100ms待ち
		//// 100msウェイト：ソフトウェアタイマ(A.6)を実行する
		wait(100);
		//// ディスチャージ・ディスエーブル：コマンド(７７ｈ)
		//// LCDドライバコマンド送信(A.7)を実行する
		drv_cmd_tx(LCD_CMD_PWR4_OFF);
	}
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: LCDドライバデータ送信										
	ﾓｼﾞｭｰﾙ番号	: Z.111														
	機能 		: LCDのｲﾒｰｼﾞﾊﾞｯﾌｧのデータをLCDドライバへ全て送信する		
	呼出		: void lcd_drv_dat_tx(void)									
	引数		: なし														
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void lcd_drv_dat_tx(void)
{
	istate_t		interrupt_flag;		/// ローカルデータ:ライブラリ指定の変数設定（割込み状態フラグ）
	ushort			tim_read;			/// ローカルデータ:タイマリード
	uchar			chk_req;			/// ローカルデータ:リクエスト確認

	///【送信ステータス が アイドル】
	if (lcd_drv_inf.sts == TX_IDLE)
	{
		//// LCD初期化(データ送信)(Z.111.1)
        lcd_drv_tx_init();

		//// 送信ステータスがアイドルの場合
		//// 送信ページ＝0
		lcd_drv_inf.page = 0;
		//// 送信ステータス＝送信完了まち
		lcd_drv_inf.sts = TX_WAIT_END;

		//// Initial Display Line(表示開始ラインセット)
		//// LCDドライバコマンド送信(A.7)を実行する
		drv_cmd_tx(LCD_CMD_LINE);

		//// ページアドレス設定
		//// LCDドライバコマンド送信(A.7)を実行する
		drv_cmd_tx(LCD_CMD_PAGE | lcd_drv_inf.page);
		//// カラムアドレスのセット(２バイトの転送が必要)
		//// カラムアドレス０セット(1バイト目)
		//// LCDドライバコマンド送信(A.7)を実行する
		drv_cmd_tx(columnmsb);
		//// カラムアドレス０セット(2バイト目)
		//// LCDドライバコマンド送信(A.7)を実行する
		drv_cmd_tx(columnlsb);
		
		//// CS1:LOW
		P3OUT &= (uchar)(LCD_CS1^0xff);
		//// A0:HIGH表示データ選択
		P3OUT |= LCD_A0;
		
		//// 汎用タイマライト(1ms毎)<LIB.4>を実行する
		LIB_com_tim_write_1ms(D_TIM_1MS_LCD_TX, COM_LCD_TX_TIME_VALUE);
		
		//// 割込み禁止
		UCA0IE |= UCTXIE;
		interrupt_flag = __get_interrupt_state();
		__disable_interrupt();
		//// 送信バッファ←送信データ(これで要求フラグはクリアされる) 
//@ [D006] 2016-06-09 追加(正岡) start
		//// 【LCD反転表示設定値がINVERCE(反転)の場合】
		if (lcd_set.lcd1.rev_bw == DIS_REVERSE)
		{
			///// LCD反転表示(背景色:黒, 文字色:白)
			UCA0TXBUF = ~lcd_image[lcd_drv_inf.page][lcd_drv_inf.cnt];
		}
		//// 【その他】
		else
		{
//@ [D006] 2016-06-09 追加(正岡) end
			///// LCD通常表示(背景色:白, 文字色:黒)
			UCA0TXBUF = lcd_image[lcd_drv_inf.page][lcd_drv_inf.cnt];
//@ [D006] 2016-06-09 追加(正岡) start
		}
//@ [D006] 2016-06-09 追加(正岡) end
		//// 送信カウンタ更新
		lcd_drv_inf.cnt++;
		//// 割込み許可
		__set_interrupt_state(interrupt_flag);
	}
	///【その他】
	else
	{
		//// 割込み禁止
		interrupt_flag = __get_interrupt_state();
		__disable_interrupt();
		////リクエスト確認に送信完了要求を格納
		chk_req = lcd_drv_inf.end_req;
		//// 割込み許可
		__set_interrupt_state(interrupt_flag);

		//// 【送信完了まち】
		if ((chk_req == ON) && ((UCA0STATW & UCBUSY) == 0x00))
		{
			///// 1ページ分送信完了
			///// 送信割込みで実施していた割込み禁止を移動
			///// 割込み禁止処理は不要かもしれないが送信時に割込み許可するので一応入れておく
			UCA0IE &= (uchar)(UCTXIE^0xff);						/// 送信割込禁止(UCA0) 
			///// 送信完了要求は送信完了を確認してからOFFする
			///// 送信禁止しているため排他不要
			///// 送信完了要求クリア
			lcd_drv_inf.end_req = OFF;
			
			///// イメージバッファクリア
			memset(&lcd_image[lcd_drv_inf.page - 1][0], 0, COLUMN_CNT);	

			///// 【送信完了】
			if (lcd_drv_inf.page < PAGE_CNT)
			{
				////// ページアドレス設定
				////// LCDドライバコマンド送信(A.7)を実行する
				drv_cmd_tx(LCD_CMD_PAGE | lcd_drv_inf.page);
				////// カラムアドレスのセット(２バイトの転送が必要)
				////// カラムアドレス０セット(1バイト目)
				////// LCDドライバコマンド送信(A.7)を実行する
				drv_cmd_tx(columnmsb);
				////// カラムアドレス０セット(2バイト目)
				////// LCDドライバコマンド送信(A.7)を実行する
				drv_cmd_tx(columnlsb);
				////// CS1:LOW
				P3OUT &= (uchar)(LCD_CS1^0xff);
				////// A0:HIGH表示データ選択
				P3OUT |= LCD_A0;

				////// 汎用タイマライト(1ms毎)<LIB.4>を実行する
				LIB_com_tim_write_1ms(D_TIM_1MS_LCD_TX, COM_LCD_TX_TIME_VALUE);
				////// 送信割り込み許可(UART1)
				UCA0IE |= UCTXIE;
                ////// 割込み禁止
                interrupt_flag = __get_interrupt_state();
                __disable_interrupt();
				////// 送信バッファ←送信データ(これで要求フラグはクリアされる) 
//@ [D006] 2016-06-09 追加(正岡) start
				////// 【LCD反転表示設定値がINVERCE(反転)の場合】
				if (lcd_set.lcd1.rev_bw == DIS_REVERSE)
				{
					/////// LCD反転表示(背景色:黒, 文字色:白)
					UCA0TXBUF = ~lcd_image[lcd_drv_inf.page][lcd_drv_inf.cnt];
				}
				////// 【その他】
				else
				{
//@ [D006] 2016-06-09 追加(正岡) end
					/////// LCD通常表示(背景色:白, 文字色:黒)
					UCA0TXBUF = lcd_image[lcd_drv_inf.page][lcd_drv_inf.cnt];
//@ [D006] 2016-06-09 追加(正岡) start
				}
//@ [D006] 2016-06-09 追加(正岡) end
				////// 送信カウンタ更新
				lcd_drv_inf.cnt++;
				////// 割込み許可
                __set_interrupt_state(interrupt_flag);
			}
			/////【その他】
			else
			{
				////// 1画面終了
				////// Display ON/OFF(表示ON/OFF)
				////// LCDドライバコマンド送信(A.7)を実行する
				drv_cmd_tx(LCD_CMD_DISON);
				////// 送信ステータス＝アイドル	
				lcd_drv_inf.sts = TX_IDLE;
			}
		}
		////【その他】
		else
		{
			///// 送信中
			///// タイムアウト判定
			///// LCDドライバ送信用タイマ読込み
			///// 汎用タイマリード(1ms毎)<LIB.3>を実行する
			tim_read = LIB_com_tim_read_1ms(D_TIM_1MS_LCD_TX);
			/////【タイマリードがタイムアップ】
			if ( tim_read <= TIME_UP )
			{
				////// LCDデータ送信タイムアウト処理
				////// 送信割り込み禁止(UART1)
				UCA0IE &= (uchar)(UCTXIE^0xff);
				// 送信ステータス＝アイドル
				lcd_drv_inf.sts = TX_IDLE;
				//////Loop 1 start
				for(; lcd_drv_inf.page < PAGE_CNT ;lcd_drv_inf.page++)
				{
					/////// イメージバッファクリア
					memset(&lcd_image[lcd_drv_inf.page][0], 0, COLUMN_CNT);
				}
				//////Loop 1 end
				////// 送信カウンタのクリア
				lcd_drv_inf.cnt = 0;
			}
		}
	}
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: LCD初期化(データ送信)										
	ﾓｼﾞｭｰﾙ番号	: Z.111.1													
	機能 		: LCDドライバ送信前にLCDの初期化を行う。					
	呼出		: void lcd_drv_tx_init(void)								
	引数		: なし														
	戻り値		: なし														
	備考		: ノイズ対策												
****************************************************************************/
void lcd_drv_tx_init(void)
{
	ushort			tim_read;			///ローカルデータ:タイマリード

	/// 汎用タイマリード(1ms毎)<LIB.3>を実行する
	tim_read = LIB_com_tim_read_1ms(D_TIM_1MS_LCD_RESET);
	///【タイマリードがタイムアップ】
	if ( tim_read <= TIME_UP )
	{
		//// LCDドライバ、リセット解除
		//// P3.4(/RES)＝LOW(RESETはmin：1ns巾でOK)
		P3OUT &= (uchar)(LCD_RES^0xff);
//@[C002] 2015-05-08 三並(追加) start
		//// 10us待ち
        SWTIMER_5US;
        SWTIMER_5US;
//@[C002] 2015-05-08 三並(追加) end
		//// P3.4(/RES)＝HIGH
		P3OUT |= LCD_RES;	

		//// 汎用タイマライト(1ms毎)<LIB.4>を実行する
//@[L020] 2018-11-28 変更(渡辺) start
//@		LIB_com_tim_write_1ms(D_TIM_1MS_LCD_RESET,(ushort)10000);
	    // LCDリセットは30秒周期で行う
		LIB_com_tim_write_1ms(D_TIM_1MS_LCD_RESET,(ushort)30000);
//@[L020] 2018-11-28 変更(渡辺) end
	}

//@[B010] 2015-02-18 壬生(変更) start
//@	/// 【表示制御(表示動作モード)が1:大形表示の場合】
//@	if ( DISP_MODE_OUTSIDE == dispcnt.disp_mode )
//@	{
//@		//// 表示方向設定(ADC/SHL選択)
//@		//// 表示方向設定値処理(Z.113)
//@		lcd_directn((uchar)lcd_set.lcd1.directin);
//@		
//@		//// LCDバイアスセット(BIAS＝１)：コマンド(Ａ３ｈ)
//@		//// LCDドライバコマンド送信(A.7)を実行する
//@		drv_cmd_tx(LCD_CMD_BIAS);
//@		
//@		//// レギュレータレジスタ選択(5.5)：コマンド(２５ｈ)
//@		//// LCDドライバコマンド送信(A.7)を実行する
//@		drv_cmd_tx(LCD_CMD_R_B);
//@		
//@		//// リファレンスボルテージ選択モード選択：コマンド(８１ｈ)
//@		//// コントラスト調整処理(Z.112)を実行する
//@		lcd_contrast(lcd_set.lcd1.contrast);
//@		
//@		//// ボルテージフォロワON(VF＝１)：コマンド(２Ｆｈ)
//@		//// LCDドライバコマンド送信(A.7)を実行する
//@		drv_cmd_tx(LCD_CMD_PWR3_ON);
//@		
//@		//// LCDドライバコマンド送信(A.7)を実行する
//@		drv_cmd_tx(LCD_CMD_DISON);
//@	}
//@	/// 【表示制御(表示動作モード)が1:大形表示以外の場合】
//@	else
//@	{
//@		//// 内部オシレータON(内部オシレータ回路スタート)：コマンド(ＡＢｈ)
//@		//// LCDドライバコマンド送信(A.7)を実行する
//@		drv_cmd_tx(LCD_CMD_OSCON);
//@		
//@		//// 表示方向設定(ADC/SHL選択)
//@		//// 表示方向設定値処理(Z.113)
//@		lcd_directn((uchar)lcd_set.lcd1.directin);
//@		
//@		//// LCDバイアスセット(BIAS＝１)：コマンド(Ａ３ｈ)
//@		//// LCDドライバコマンド送信(A.7)を実行する
//@		drv_cmd_tx(LCD_CMD_BIAS);
//@		
//@		//// ボルテージフォロワON(VF＝１)：コマンド(２Ｆｈ)
//@		//// LCDドライバコマンド送信(A.7)を実行する
//@		drv_cmd_tx(LCD_CMD_PWR3_ON);
//@		
//@		//// レギュレータレジスタ選択(5.5)：コマンド(２２ｈ)
//@		//// LCDドライバコマンド送信(A.7)を実行する
//@		drv_cmd_tx(LCD_CMD_R);
//@			
//@		//// リファレンスボルテージ選択及びコントラスト調整
//@		//// コントラスト調整処理(Z.112)を実行する
//@		lcd_contrast(lcd_set.lcd1.contrast);
//@
//@		// Display ON/OFF(表示ON/OFF)
//@		//// LCDドライバコマンド送信(A.7)を実行する
//@		drv_cmd_tx(LCD_CMD_DISON);
//@	}
	
	/// 【メーカー種別が0:Unicorn(大形表示)の場合】
	if ( DISP_MAKER_CI == dispcnt.maker )
	{
		////LCD初期化(データ送信)(Unicorn用)(Z.111.2)を実行する
		lcd_drv_tx_init_ci();
	}
	/// 【メーカー種別が1:日本精機の場合】
	else
	{
		////LCD初期化(データ送信)(日本精機用)(Z.111.3)を実行する
		lcd_drv_tx_init_ns();
	}
//@[B010] 2015-02-18 壬生(変更) end
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: コントラスト調整出力										
	ﾓｼﾞｭｰﾙ番号	: Z.112														
	機能 		: LCDドライバにコントラスト調整値を送信する					
	呼出		: void lcd_contrast(uchar contrast)							
	引数		: uchar contrast:コントラスト調整番号						
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void lcd_contrast(
uchar contrast				//コントラスト調整番号
)
{
	/// リファレンスボルテージ選択モード選択：コマンド(８１ｈ)
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_RVM);
	
	/// 調整値番号(引数)より調整値データテーブルから値を取得し、コントラスト調整値をセットする
	
//@[B010] 2015-02-25 壬生(変更) start
//@	/// 【表示制御(表示動作モード)が1:大形表示の場合(暫定)】
//@	if ( DISP_MODE_OUTSIDE == dispcnt.disp_mode )
//@	{
//@		//// コントラスト調整値設定 (大形表示)
//@		//// LCDドライバコマンド送信(A.7)を実行する
//@		drv_cmd_tx(contrast_data_b_tbl[contrast]);
//@	}
//@	/// 【表示制御(表示動作モード)が1:大形表示以外の場合(暫定)】
//@	else
//@	{
//@		//// コントラスト調整値設定
//@		//// LCDドライバコマンド送信(A.7)を実行する
//@		drv_cmd_tx(contrast_data_tbl[contrast]);
//@	}
	///【メーカー種別が0:Unicorn(大形表示)の場合】
	if( DISP_MAKER_CI == dispcnt.maker )
	{
		/// LCDドライバコマンド送信(A.7)を実行する
		drv_cmd_tx(contrast_data_tbl_ci[contrast]);
	}
	/// 【メーカー種別が1:日本精機の場合】
	else
	{
		/// LCDドライバコマンド送信(A.7)を実行する
		drv_cmd_tx(contrast_data_tbl_ns[contrast]);
	}
//@[B010] 2015-02-25 壬生(変更) end
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 表示方向設定処理											
	ﾓｼﾞｭｰﾙ番号	: Z.113														
	機能 		: LCDの表示方向を設定する									
	呼出		: void lcd_directn(uchar dire)								
	引数		: uchar dire:表示方向										
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void lcd_directn(
uchar dire				//表示方向
)
{
	///【表示方向チェック】
	switch ( dire )
	{
//@[-10] 2014-09-30 変更(三並) start
//@		case DIS_SIDE_1:
//@			// ADC＝０：正転(SEG0 to SEG223)：コマンド(Ａ０ｈ)
//@			drv_cmd_tx(LCD_CMD_NORMAL_ADC);							// LCDドライバコマンド送信				<A.7>
//@			// SHL＝１：反転(COM63 to COM0)：コマンド(Ｃ８ｈ)
//@			drv_cmd_tx(LCD_CMD_REVERSE_SHL);								// LCDドライバコマンド送信				<A.7>
//@			columnmsb = LCD_CMD_NORMAL_COLUMNMSB;			// ノーマルカラムアドレスMSB
//@			columnlsb = LCD_CMD_NORMAL_COLUMNLSB;			// ノーマルカラムアドレスLSB
//@			break;
//@		case DIS_SIDE_2:
//@			// ADC＝１：反転(SEG223 to SEG0)：コマンド(Ａ１ｈ)
//@			drv_cmd_tx(LCD_CMD_REVERSE_ADC);						// LCDドライバコマンド送信				<A.7>
//@			// SHL＝０：正転(COM0 to COM63)：コマンド(Ｃ０ｈ)
//@			drv_cmd_tx(LCD_CMD_NORMAL_SHL);								// LCDドライバコマンド送信				<A.7>
//@			
//@			// 表示制御(表示動作モード)が1:大形表示の場合
//@			if ( DISP_MODE_OUTSIDE == dispcnt.disp_mode )
//@			{
//@				columnmsb = LCD_CMD_REVERSE_COLUMNMSB_B;		// 反転カラムアドレスMSB
//@				columnlsb = LCD_CMD_REVERSE_COLUMNLSB_B;		// 反転カラムアドレスLSB
//@			}
//@			// 表示制御(表示動作モード)が1:大形表示以外の場合
//@			else
//@			{
//@				columnmsb = LCD_CMD_REVERSE_COLUMNMSB;			// 反転カラムアドレスMSB
//@				columnlsb = LCD_CMD_REVERSE_COLUMNLSB;			// 反転カラムアドレスLSB
//@			}
//@			break;
//@		case DIS_VERTICAL:
//@			// ADC＝０：正転(SEG0 to SEG223)：コマンド(Ａ０ｈ)
//@			drv_cmd_tx(LCD_CMD_NORMAL_ADC);							// LCDドライバコマンド送信				<A.7>
//@			// SHL＝１：反転(COM63 to COM0)：コマンド(Ｃ８ｈ)
//@			drv_cmd_tx(LCD_CMD_REVERSE_SHL);						// LCDドライバコマンド送信				<A.7>
//@			columnmsb = LCD_CMD_NORMAL_COLUMNMSB;			// ノーマルカラムアドレスMSB
//@			columnlsb = LCD_CMD_NORMAL_COLUMNLSB;			// ノーマルカラムアドレスLSB
//@			break;
		////本表示プログラムは、大形表示専用のため表示制御(表示動作モード)の判定は不要。
		////横方向
		case DIS_SIDE:
			///// ADC＝１：反転(SEG223 to SEG0)：コマンド(Ａ１ｈ)
			///// LCDドライバコマンド送信(A.7)を実行する
			drv_cmd_tx(LCD_CMD_REVERSE_ADC);
			///// SHL＝０：正転(COM0 to COM63)：コマンド(Ｃ０ｈ)
			///// LCDドライバコマンド送信(A.7)を実行する
			drv_cmd_tx(LCD_CMD_NORMAL_SHL);
			////// 反転カラムアドレスMSBをセット
			columnmsb = LCD_CMD_REVERSE_COLUMNMSB_B;
			////// 反転カラムアドレスLSBをセット
			columnlsb = LCD_CMD_REVERSE_COLUMNLSB_B;
			break;
		///縦方向(左取付)
		case DIS_VERTICAL2:
			///// ADC＝０：正転(SEG0 to SEG223)：コマンド(Ａ０ｈ)
			///// LCDドライバコマンド送信(A.7)を実行する
			drv_cmd_tx(LCD_CMD_NORMAL_ADC);
			///// SHL＝１：反転(COM63 to COM0)：コマンド(Ｃ８ｈ)
			///// LCDドライバコマンド送信(A.7)を実行する
			drv_cmd_tx(LCD_CMD_REVERSE_SHL);
			///// ノーマルカラムアドレスMSBをセット
			columnmsb = LCD_CMD_NORMAL_COLUMNMSB;
			///// ノーマルカラムアドレスLSBをセット
			columnlsb = LCD_CMD_NORMAL_COLUMNLSB;
			break;
		///縦方向(右取付)
		case DIS_VERTICAL:
			///// ADC＝１：反転(SEG223 to SEG0)：コマンド(Ａ１ｈ)
			///// LCDドライバコマンド送信(A.7)を実行する
			drv_cmd_tx(LCD_CMD_REVERSE_ADC);
			///// SHL＝０：正転(COM0 to COM63)：コマンド(Ｃ０ｈ)
			///// LCDドライバコマンド送信(A.7)を実行する
			drv_cmd_tx(LCD_CMD_NORMAL_SHL);
			////// 反転カラムアドレスMSBをセット
			columnmsb = LCD_CMD_REVERSE_COLUMNMSB_B;
			////// 反転カラムアドレスLSBをセット
			columnlsb = LCD_CMD_REVERSE_COLUMNLSB_B;
			break;
//@[-10] 2014-09-30 変更(三並) end
		////その他
		default:
			///// 無処理
			break;
	}
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 異常表示画面												
	ﾓｼﾞｭｰﾙ番号	: Z.114														
	機能 		: "Error"の表示データをLCDイメージバッファに書き込む		
	呼出		: void lcd_disp_error(void)									
	引数		: なし														
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void lcd_disp_error(void)
{
	///【エラーステータスチェック】
	switch ( lcd_error_mode )
	{
		//// アイドル状態
		case ERROR_IDLE:				
			/////表示方向にてエラー表示を行う
			/////【表示方向が縦方向】
//@[-10] 2014-11-26 変更(三並) start
//@			if( lcd_set.lcd1.directin == DIS_VERTICAL )
			if( lcd_set.lcd1.directin != DIS_SIDE )
//@[-10] 2014-11-26 変更(三並) end
			{
				////// 全角"E"のセット
				////// 全角文字列セット(A.2)を実行する
//@[-10] 2014-09-30 変更(三並) start
//@				zen_str_set(7, 0 ,"Ｅ", DIS_VERTICAL,DIS_NORMAL);				// 全角文字列セット		<A.2>
				zen_str_set(6, 7 ,"Ｅ", DIS_VERTICAL,DIS_NORMAL);				// 全角文字列セット		<A.2>
//@[-10] 2014-09-30 変更(三並) end
				////// 半角"RROR"のセット
				////// 半角文字列セット(A.1)を実行する
//@[-10] 2014-09-30 変更(三並) start
//@				han_str_set(5, 1 ,"RROR", DIS_VERTICAL,DIS_NORMAL);				// 半角文字列セット		<A.1>
				han_str_set(4, 8 ,"RROR", DIS_VERTICAL,DIS_NORMAL);				// 半角文字列セット		<A.1>
//@[-10] 2014-09-30 変更(三並) end
			}
			/////【その他】
			else
			{
				////// 全角"E"のセット
				////// 全角文字列セット(A.2)を実行する
//@[-10] 2014-09-30 変更(三並) start
//@				zen_str_set(0, 0 ,"Ｅ", DIS_SIDE,DIS_NORMAL);					// 全角文字列セット		<A.2>
				zen_str_set(3, 5 ,"Ｅ", DIS_SIDE,DIS_NORMAL);					// 全角文字列セット		<A.2>
//@[-10] 2014-09-30 変更(三並) end
				////// 半角"RROR"のセット
				////// 半角文字列セット(A.1)を実行する
//@[-10] 2014-09-30 変更(三並) start
//@				han_str_set(1, 2 ,"RROR", DIS_SIDE,DIS_NORMAL);					// 半角文字列セット		<A.1>
				han_str_set(4, 7 ,"RROR", DIS_SIDE,DIS_NORMAL);					// 半角文字列セット		<A.1>
//@[-10] 2014-09-30 変更(三並) end
			}
			/////【Enterキーが押下】
			if ( sw_data == SW_ENTER )
			{
				//////リセット許可画面に遷移する
				////// エラーステータスをリセット許可表示状態に設定
				lcd_error_mode = ERROR_RESET;
				////// 初期表示は"NO"表示
				reset_disp_mode = SELECT_NO;
			}
			
			///// Enterキー以外の押下は無処理とする
			break;
		//// リセット許可表示状態
		case ERROR_RESET:			
//@[-10] 2014-09-30 追加(三並) start
			/////【表示方向が縦】
//@[-10] 2014-11-26 変更(三並) start
//@			if( lcd_set.lcd1.directin == DIS_VERTICAL )
			if( lcd_set.lcd1.directin != DIS_SIDE )
//@[-10] 2014-11-26 変更(三並) end
			{
				////// 全角"Ｒ"のセット
				////// 全角文字列セット(A.2)を実行する
				zen_str_set(7, 0 ,"Ｒ", DIS_VERTICAL,DIS_NORMAL);
		
				////// 半角"EBOOT"のセット
				////// 半角文字列セット(A.1)を実行する
				han_str_set(5, 1 ,"EBOOT", DIS_VERTICAL,DIS_NORMAL);
			}
			/////【その他】
			else
			{
				////// 全角"Ｒ"のセット
				////// 全角文字列セット(A.2)を実行する
				zen_str_set(0, 0 ,"Ｒ", DIS_SIDE,DIS_NORMAL);
		
				////// 半角"EBOOT"のセット
				////// 半角文字列セット(A.1)を実行する
				han_str_set(1, 2 ,"EBOOT", DIS_SIDE,DIS_NORMAL);
			}
//@[-10] 2014-09-30 追加(三並) end
			///// リセット許可画面表示
			/////リセット許可画面(Z.105)を実行する
			lcd_disp_reset(reset_disp_mode);
			
			///// キー状態を監視し、処理を行う
			/////【スイッチチェック】
			switch ( sw_data )
			{
				////// UP/DOWNキーの場合、YES/NO反転処理を行う
				case SW_UP:
				case SW_DOWN:
					/////// リセット表示状態を切替える
					reset_disp_mode = (reset_disp_mode ^ 0x01) & 0x01;
					break;
				////// Enterキー
				case SW_ENTER:
					if ( reset_disp_mode != SELECT_NO )
					{
						////////リセット表示状態により処理を行う
						//////// YESでEnterキーを押下された場合ソフトウェアリセットを実行する
						//////// 割込み禁止
						__disable_interrupt();
						//////// WDTリセットで無限ループとする
						////////Loop 1 start
						for (;;)
						{
							///////// ソフトウェアリセットまではまり込む
						}
						////////Loop 1 end
					}
					/////// エラーステータスをアイドルに設定
					lcd_error_mode = ERROR_IDLE;
					break;
				//////その他
				default:
					///////無処理
					break;
			}
			break;
		////その他
		default:
			///// エラーステータスをアイドルに設定
			lcd_error_mode = ERROR_IDLE;
			break;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: UART0送信割込み処理										
  ﾓｼﾞｭｰﾙ番号	: Z.115														
  機能 			: UART2送信割込み処理を行う									
  呼出し		: void int_uca0tx(void)										
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void int_uca0tx(void)
{
	///【コマンド送信フラグ が ON】
	if( cmd_tx_flg == ON )
	{
		//// コマンド送信
		cmd_tx_flg = OFF;
	}
	///【その他】
	else
	{
		////【送信カウンタ が カラム数以上】
		if (lcd_drv_inf.cnt >= COLUMN_CNT)
		{
			///// 送信ページ更新
			lcd_drv_inf.page++;
			///// 送信カウンタ初期化
			lcd_drv_inf.cnt = 0;
			///// 送信完了
			lcd_drv_inf.end_req = (uchar)ON;
			///// 送信割込みは送信バッファが空になっただけで送信完了していないのでここでは禁止しない
		}
		////【その他】
		else
		{
			///// 送信バッファ←送信データ
//@ [D006] 2016-06-09 追加(正岡) start
			///// 【LCD反転表示設定値がINVERCE(反転)の場合】
			if (lcd_set.lcd1.rev_bw == DIS_REVERSE)
			{
				////// LCD反転表示(背景色:黒, 文字色:白)
				UCA0TXBUF = ~lcd_image[lcd_drv_inf.page][lcd_drv_inf.cnt];
			}
			///// 【その他】
			else
			{
//@ [D006] 2016-06-09 追加(正岡) end
				////// LCD通常表示(背景色:白, 文字色:黒)
				UCA0TXBUF = lcd_image[lcd_drv_inf.page][lcd_drv_inf.cnt];
//@ [D006] 2016-06-09 追加(正岡) start
			}
//@ [D006] 2016-06-09 追加(正岡) end
			///// 送信カウンタ更新 
			lcd_drv_inf.cnt++;
		}
	}
	///return
	return;
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 半角文字列セット											
	ﾓｼﾞｭｰﾙ番号	: A.1														
	機能 		: 半角文字列セット処理を行う。								
	呼出		: void han_str_set(uchar page, uchar colblk,				
								const uchar *str, uchar pos, uchar imag)
	引数		: page		ページ											
				: colblk	カラムブロック									
				: *str		半角文字列										
				: pos		セット方向(0:Vertical/1:side)					
				: imag		イメージ反転表示(0:通常表示,1:反転表示)			
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void han_str_set(
uchar page, 				//ページ
uchar colblk, 				//カラムブロック
const uchar *str, 			//半角文字列
uchar pos, 					//セット方向(0:Vertical/1:side)
uchar imag					//イメージ反転表示(0:通常表示,1:反転表示)
)
{
	ushort		len;				///ローカルデータ: 文字列長
	ushort		i;					///ローカルデータ: ループカウンタ
	
	///文字列長に文字列の長さを格納
	len = strlen((char *)str);

	///【ページが ページ数以上 または カラムブロックが カラムブロック数以上】
	if ( (page >= DIS_PAGE_NUM) || (colblk >= DIS_COLBLK_NUM) )
	{
		//// ページアドレスまたはカラムブロックが範囲外の場合処理しない
		////return
		return;
	}
	///【セット方向が 横以外】
//@[-10] 2014-09-30 変更(三並) start
//@	if( pos == DIS_VERTICAL )		// 縦方向か
	if( pos != DIS_SIDE )			// 縦方向か
//@[-10] 2014-09-30 変更(三並) end
	{
		////【文字列長が(ページ+1)以下の時】
		if ( len <= (page + 1) )
		{
			///// 文字の数だけデータセットする
			/////Loop 1 start
			for(i=0; i<len; i++)
			{
				////// 半角データ縦方向セット(A.1.1)を実行する
				han_dat_verticalset((page - i), colblk, str[i],imag);
			}
			/////Loop 1 end
		}
	}
	///【その他】
	else
	{
		//// 文字の数だけデータセットする
		////Loop 2 start
		for(i=0; i<len; i++)
		{
			///// 半角データ横方向セット(A.1.2)
			han_dat_sideset(page, (colblk + i), str[i],imag);				// 半角データ横方向セット		<A.1.2>
		}
		////loop 2 end
	}
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 半角データ縦方向セット									
	ﾓｼﾞｭｰﾙ番号	: A.1.1														
	機能 		: 縦方向の半角データをイメージバッファにセットする			
	呼出		: void han_dat_verticalset(uchar page, uchar colblk, 		
											uchar chr, uchar imag)			
	引数		: page		ページ											
				: colblk	カラムブロック									
				: chr		半角文字										
				: imag		イメージ反転表示(0:通常表示,1:反転表示)			
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void han_dat_verticalset(
uchar page, 					//ページ
uchar colblk, 					//カラムブロック
uchar chr, 						//半角文字
uchar imag						//イメージ反転表示
)
{
	uchar		i;		///ローカルデータ: ループカウンタ

	/// 引数指定したイメージバッファにフォントデータをセットする
	///Loop 1 start
	for(i=0; i<DIS_COLBLK_SIZE; i++)
	{
		////【通常表示の場合】
		if ( imag == DIS_NORMAL )
		{
			///// イメージバッファに半角フォントをセット
			lcd_image[page][(colblk << 3) + i] = vertical_font8[chr][i];
		}
		////【反転表示の場合】
		else
		{
			/////イメージバッファに半角フォントをセット
			lcd_image[page][(colblk << 3) + i] = ~(vertical_font8[chr][i]);
		}
	}
	///Loop 1 end
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 半角データ横方向セット									
	ﾓｼﾞｭｰﾙ番号	: A.1.2														
	機能 		: 横方向の半角データをイメージバッファにセットする			
	呼出		: void han_dat_sideset(uchar page, uchar colblk,	 		
									uchar chr, uchar imag)					
	引数		: page		ページ											
				: colblk	カラムブロック									
				: chr		半角文字										
				: imag		イメージ反転表示(0:通常表示,1:反転表示)			
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void han_dat_sideset(
uchar page,						//ページ 
uchar colblk, 					//カラムブロック
uchar chr, 						//半角文字
uchar imag						//イメージ反転表示(0:通常表示,1:反転表示)	
)
{
	uchar		i;		/// ローカルデータ:ループカウンタ

	/// 引数指定したイメージバッファにフォントデータをセットする
	///Loop 1 start
	for(i=0; i<DIS_COLBLK_SIZE; i++)
	{
		/// イメージ反転表示にてデータを切替える
		/// 【通常表示の場合】
		if ( imag == DIS_NORMAL )
		{
			//// バッファにフォントデータをセット
			lcd_image[page][(colblk << 3) + i] = side_font8[chr][i];
		}
		///【反転表示の場合】
		else
		{
			//// バッファにフォントデータをセット
			lcd_image[page][(colblk << 3) + i] = ~(side_font8[chr][i]);
		}
	}
	///Loop 1 end
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 全角文字列セット											
	ﾓｼﾞｭｰﾙ番号	: A.2														
	機能 		: セット方向(縦方向、横方向)から全角文字数分のセットを行う	
	呼出		: void zen_str_set(uchar page, uchar colblk,				
								const uchar *str, uchar pos, uchar imag)	
	引数		: page		ページ											
				: colblk	カラムブロック									
				: *str		全角文字列										
				: pos		セット方向(0:Vertical/1:side)					
				: imag		イメージ反転表示(0:通常表示,1:反転表示)			
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void zen_str_set(
uchar page, 				// ページ
uchar colblk, 				// カラムブロック
const uchar *str, 			// 全角文字列
uchar pos, 					// セット方向(0:Vertical/1:side)
uchar imag					// イメージ反転表示(0:通常表示,1:反転表示)
)
{
	ushort		len;			///ローカルデータ: 文字列長
	ushort		i;				///ローカルデータ: ループカウンタ
	
	///文字の長さを文字列長に格納
	len = strlen((char *)str);
	
	///【ページアドレスまたはカラムブロックが範囲外の場合】
	if ( (page >= DIS_PAGE_NUM) || (colblk >= DIS_COLBLK_NUM) )
	{
		////return
		return;
	}
	
	/// 【縦方向】
//@[-10] 2014-09-30 変更(三並) start
//@	if( pos == DIS_VERTICAL )		// 縦方向か
	if( pos != DIS_SIDE )			// 縦方向か
//@[-10] 2014-09-30 変更(三並) end
	{
		////【文字列長が(ページ+1)以下】
		if ( len <= (page + 1) )
		{
			///// 文字の数だけデータセットする
			///// Loop 1 start
			for(i = 0; i < len; i += 2)
			{
				////// 文字列を2バイトずつセットする
				////// 全角データ縦方向セット(A.2.1)を実行する
				zen_dat_verticalset((page - i), colblk, &str[i],imag);	
			}
		}
	}
	///【横方向】
	else
	{
		//// 文字の数だけデータセットする
		////Loop 2 start
		for(i = 0; i < len; i += 2)
		{
			///// 文字列を2バイトずつセットする
			///// 全角データ横方向セット(A.2.2)を実行する
			zen_dat_sideset(page, (colblk + i), &str[i],imag);
		}
		////Loop 2 end
	}
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 全角データ縦方向セット									
	ﾓｼﾞｭｰﾙ番号	: A.2.1														
	機能 		: 縦方向の全角データをイメージバッファにセットする			
	呼出		: void zen_dat_verticalset(uchar page, uchar colblk,		
										const uchar *zen, uchar imag)		
	引数		: page		ページ											
				: colblk	カラムブロック									
				: *zen		全角文字										
				: imag		イメージ反転表示(0:通常表示,1:反転表示)			
	戻り値		: なし														
	備考		: 															
****************************************************************************/
void zen_dat_verticalset(
uchar page, 					//ページ
uchar colblk, 					//カラムブロック
const uchar *zen, 				//全角文字
uchar imag						//イメージ反転表示(0:通常表示,1:反転表示)
)
{
	typedef union {					// ｼﾌﾄJISｺｰﾄﾞデータ格納ユニオン
		ushort	code;				// ｼﾌﾄJISｺｰﾄﾞ
		uchar	byte[2];			// 1ﾊﾞｲﾄﾃﾞｰﾀ
	} SJIS_DATA;
	
	const TYP_FONT16	*p_font16;				///ローカルデータ: 検索全角フォント
	uchar			i,j;						///ローカルデータ: ループカウンタ
	SJIS_DATA		sjis;						///ローカルデータ: シフトJISコード
	
	/// 全角文字が全角フォントテーブルのシフトJISコードと一致するかチェック
	/// Loop 1 start
	for(p_font16 = vertical_font16; p_font16->code != 0; p_font16++)
	{
		//// テーブルのSJISコードはリトルエンディアンで反転しているため、
		//// 反転して一致を判定する
		//// シフトJIS1バイトデータに検索全角フォントのコードを格納
		sjis.code = p_font16->code;
		
		////【1バイトデータ[0]が全角文字[1]と同じ かつ 1バイトデータ[1]が全角文字[0]と同じ】
		if ((sjis.byte[0] == zen[1])
		 && (sjis.byte[1] == zen[0]))
		{
			/////break
			break;
		}
	}
	///Loop 1 end
	
	/// 引数指定したイメージバッファにフォントデータをセットする
	///【テーブルとの一致あり】
	if(p_font16->code != 0)
	{
		//// ２列分ループ
		//// Loop 2 start
		for( j=0; j<2; j++ )
		{
			//// Loop 3 start
			for(i=0; i<(DIS_COLBLK_SIZE << 1); i++)
			{
				////// 【表示エリア内設定時】
				if(((colblk << 3) + i) < DIS_COL_NUM)
				{
					///////【イメージ反転表示にてデータを切替える】
					///////【通常表示の場合】
					if ( imag == DIS_NORMAL )
					{
						////////バッファにフォントデータをセット
						lcd_image[page - j][(colblk << 3) + i] = p_font16->font[i + (j << 4)];
					}
					///////【反転表示の場合】
					else
					{
						////////バッファにフォントデータをセット
						lcd_image[page - j][(colblk << 3)+i] = ~(p_font16->font[i + (j << 4)]);
					}
				}
			}
			//// Loop 3 end
		}
		//// Loop 2 end
	}
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 全角データ横方向セット									
	ﾓｼﾞｭｰﾙ番号	: A.2.2														
	機能 		: 横方向の全角データをイメージバッファにセットする			
	呼出		: void zen_dat_sideset(uchar page, uchar colblk,			
											const uchar *zen, uchar imag)	
	引数		: page		ページ											
				: colblk	カラムブロック									
				: *zen		全角文字										
				: imag		イメージ反転表示(0:通常表示,1:反転表示)			
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void zen_dat_sideset(
uchar page, 					//ページ
uchar colblk, 					//カラムブロック
const uchar *zen, 				//全角文字
uchar imag						//イメージ反転表示(0:通常表示,1:反転表示)
)
{
	typedef union {				// ｼﾌﾄJISﾃﾞｰﾀﾕﾆｵﾝ
		ushort	code;			// ｼﾌﾄJISｺｰﾄﾞ
		uchar	byte[2];		// 1ﾊﾞｲﾄﾃﾞｰﾀ
	} SJIS_DATA;
	
	const TYP_FONT16	*p_font16;				///ローカルデータ: 検索全角フォント
	uchar			i,j;						///ローカルデータ: ループカウンタ
	SJIS_DATA		sjis;						///ローカルデータ: シフトJISコード
	
	/// 全角文字が全角フォントテーブルのシフトJISコードと一致するかチェック
	///Loop 1 start
	for(p_font16 = side_font16; p_font16->code != 0; p_font16++)
	{
		//// テーブルのSJISコードはリトルエンディアンで反転しているため、
		//// 反転して一致を判定する
		//// シフトJIS1バイトデータに検索全角フォントのコードを格納
		sjis.code = p_font16->code;
		
		////【1バイトデータ[0]が全角文字[1]と同じ かつ 1バイトデータ[1]が全角文字[0]と同じ】
		if ((sjis.byte[0] == zen[1])
		 && (sjis.byte[1] == zen[0]))
		{
			/////break
			break;
		}
	}
	///Loop 1 end
	
	/// 引数指定したイメージバッファにフォントデータをセットする
	/// 【テーブルとの一致あり】
	if(p_font16->code != 0)
	{
		//// ２列分ループ
		//// Loop 2 start
		for( j=0; j<2; j++ )
		{
			///// Loop 3 start
			for(i=0; i<(DIS_COLBLK_SIZE << 1); i++)
			{
				////// 表示エリア内設定時
				if (((page + j) < DIS_PAGE_NUM) &&
					(((colblk << 3) + i) < DIS_COL_NUM))
				{
					/////// イメージ反転表示にてデータを切替える
					///////【通常表示の場合】
					if ( imag == DIS_NORMAL )
					{
						////////バッファにフォントデータをセット
						lcd_image[page + j][(colblk << 3) + i] = p_font16->font[i + (j << 4)];
					}
					///////【反転表示の場合】
					else
					{
						////////バッファにフォントデータをセット
						lcd_image[page + j][(colblk << 3)+i] = ~(p_font16->font[i + (j << 4)]);
					}
				}
			}
			/////Loop 3 end
		}
		////Loop 2 end
	}
}

/****************************************************************************
ﾓｼﾞｭｰﾙ名		: 細身半角文字列セット										
ﾓｼﾞｭｰﾙ番号		: A.3														
機能 			: セット方向(縦方向、横方向)から細身半角文字数のセットを行う
呼出			: void slimhan_str_set(uchar page, uchar colblk,			
							const uchar *str,  uchar pos, uchar imag)		
引数			: page		ページ											
				: colblk	カラムブロック									
				: *str		細身半角文字列									
				: pos		セット方向(0:Vertical/1:side)					
				: imag		イメージ反転表示(0:通常表示,1:反転表示)			
戻り値			: なし														
備考			: なし														
****************************************************************************/
void slimhan_str_set(
uchar page, 					//ページ
uchar colblk, 					//カラムブロック
const uchar *str, 				//細身半角文字列
uchar pos, 						//セット方向(0:Vertical/1:side)
uchar imag						//イメージ反転表示(0:通常表示,1:反転表示)
)
{
	ushort		len;			///ローカルデータ: 文字列長
	ushort		i;				///ローカルデータ: ループカウンタ
	
	///文字の長さを文字列長に格納
	len = strlen((char *)str);

	///【ページアドレスまたはカラムブロックが範囲外の場合】
	if ( (page >= DIS_PAGE_NUM) || (colblk >= DIS_COLBLK_NUM) )
	{
		////return
		return;
	}

	///【縦方向】
//@[-10] 2014-09-30 変更(三並) start
//@	if( pos == DIS_VERTICAL )		// 縦方向か
	if( pos != DIS_SIDE )			// 縦方向か
//@[-10] 2014-09-30 変更(三並) end
	{
		////【文字列長が(ページ+1)以下】
		if ( len <= (page + 1) )
		{
			///// 文字の数だけデータセットする
			/////Loop 1 start
			for(i=0; i<len; i++)
			{
				///// 細身半角データ縦方向セット(A.3.1)を実行する
				slimhan_dat_verticalset(page - i, colblk, str[i],imag);
			}
			/////Loop 1 end
		}
	}
	///【横方向】
	else
	{
		//// 文字の数だけデータセットする
		////Loop 2 start
		for(i=0; i<len; i++)
		{
			///// 細身半角データ横方向セット(A.3.2)を実行する
			slimhan_dat_sideset(page, colblk + i, str[i],imag);
		}
		////Loop 2 end
	}
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 細身半角データ縦方向セット								
	ﾓｼﾞｭｰﾙ番号	: A.3.1														
	機能 		: 縦方向の細身半角データをイメージバッファにセットする		
	呼出		: void slimhan_dat_verticalset(uchar page, uchar colblk,	
												uchar chr, imag)			
	引数		: page		ページ											
				: colblk	カラムブロック									
				: chr		細身半角文字列									
				: imag		イメージ反転表示(0:通常表示,1:反転表示)			
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void slimhan_dat_verticalset(
uchar page, 					//ページ
uchar colblk, 					//カラムブロック
uchar chr, 						//細身半角文字列
uchar imag						//イメージ反転表示(0:通常表示,1:反転表示)
)
{
	uchar		i;				///ローカルデータ:カウンタ
	uchar		pt_no;			///ローカルデータ:ポインタ位置格納
	
	/// 引数の文字列からデータテーブル配列番号取得
	///【引数範囲チェック(0x2b～0x3a)】
	if(( chr >= '+') && ( chr <= ':'))
	{
		//// データテーブル[0]～[15]の設定
		pt_no = (chr - '+');
	}
	///【引数範囲チェック(0x10 または 0x11)】
	else if ( (chr == 0x10) || (chr == 0x11) )
	{
		//// □と■の仮データから配列番号16、17を設定
		pt_no = (DIS_SLIM_TBL_OFS + ( 1 + ( chr - 0x10 ) ) );
	}
	///【引数範囲チェック(0x20)】
	else if ( chr == 0x20 )
	{
		//// スペース文字を配列18に設定
		pt_no = DIS_SLIM_SPACE;
	}
	///【その他】
	else
	{
		//// データなしのため処理終了
		////return
		return;
	}
		
	/// 3段連続
	///Loop 1 start
	for ( i=0; i < 24; i++ )
	{
		//// 【表示エリア内設定時】
		if(((colblk << 3) + i) < DIS_COL_NUM)
		{
			///// イメージ反転表示にてデータを切替える
			/////【通常表示の場合】
			if ( imag == DIS_NORMAL )
			{
				//////バッファにフォントデータをセット
				lcd_image[page][(colblk << 3) + i] = vertical_slimfont24[pt_no][i];
			}
			/////【反転表示の場合】
			else
			{
				//////バッファにフォントデータをセット
				lcd_image[page][(colblk << 3) + i] = ~(vertical_slimfont24[pt_no][i]);
			}
		}
	}
	///Loop 1 end
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 細身半角データ横方向セット								
	ﾓｼﾞｭｰﾙ番号	: A.3.2														
	機能 		: 横方向の細身半角データをイメージバッファにセットする		
	呼出		: void slimhan_dat_sideset(uchar page, uchar colblk,		
												uchar chr, uchar imag)		
	引数		: page		ページ											
				: colblk	カラムブロック									
				: chr		細身半角文字列(半角文字列で小数点,数字指定)		
				: imag		イメージ反転表示(0:通常表示,1:反転表示)			
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void slimhan_dat_sideset(
uchar page, 					// ページ	
uchar colblk, 					// カラムブロック
uchar chr,						// 細身半角文字列(半角文字列で小数点,数字指定)	
uchar imag						// イメージ反転表示(0:通常表示,1:反転表示)	
)
{
	uchar		i,j;			///ローカルデータ：カウンタi、カウンタj
	uchar		pt_no;			///ローカルデータ：ポインタ位置格納
	
	/// 引数の文字列からデータテーブル配列番号取得
	///【引数範囲チェック(0x2b～0x3a)】
	if(( chr >= '+') && ( chr <= ':'))
	{
		/// データテーブル[0]～[15]の設定
		pt_no = (chr - '+');
	}
	///【引数範囲チェック(0x10～0x11)】
	else if ( (chr == 0x10) || (chr == 0x11) )
	{
		// □と■の仮データから配列番号16、17を設定
		pt_no = (DIS_SLIM_TBL_OFS + ( 1 + ( chr - 0x10 ) ) );
	}
	///【引数範囲チェック(0x20)】
	else if ( chr == 0x20 )
	{
		// スペース文字を配列18に設定
		pt_no = DIS_SLIM_SPACE;
	}
	///【その他】
	else
	{
		/// データなしのため処理終了
		///return
		return;
	}
	/// 3列分ループ
	///Loop 1 start
	for( j = 0; j < 3; j++ )	
	{
		////Loop 2 start
		for(i=0; i < DIS_COLBLK_SIZE; i++)
		{
			/////【表示エリア内設定時】
			if (((page + j) < DIS_PAGE_NUM) &&
				(((colblk << 3) + i) < DIS_COL_NUM))
			{
				////// イメージ反転表示にてデータを切替える
				//////【通常表示の場合】
				if ( imag == DIS_NORMAL )
				{
					///////バッファにフォントデータをセット
					lcd_image[page + j][(colblk << 3) + i] = side_slimfont24[pt_no][i + (j << 3)];
				}
				//////【反転表示の場合】
				else
				{
					///////バッファにフォントデータをセット
					lcd_image[page + j][(colblk << 3) + i] = ~(side_slimfont24[pt_no][i + (j << 3)]);
				}
			}
		}
		////Loop 2 end
	}
	///Loop 1 end
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 特殊記号文字列セット										
	ﾓｼﾞｭｰﾙ番号	: A.4														
	機能 		: セット方向(縦方向、横方向)から特殊記号文字分のセットを行う
	呼出		: void symbol_str_set(uchar page, uchar colblk,				
										const uchar *str,  uchar pos)		
	引数		: page		ページ											
				: colblk	カラムブロック									
				: str		特殊記号(0x10～0x1Bで指定)						
				: pos		セット方向(0:Vertical/1:side)					
				: imag		イメージ反転表示(0:通常表示,1:反転表示)			
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void symbol_str_set(
uchar page, 					// ページ
uchar colblk, 					// カラムブロック
const uchar *str, 				// 特殊記号(0x10～0x1Bで指定)
uchar pos, 						// セット方向(0:Vertical/1:side)
uchar imag						// イメージ反転表示(0:通常表示,1:反転表示)
)
{
	ushort		len;			///ローカルデータ： 文字列長
	ushort		i;				///ローカルデータ： ループカウンタ
	
	///文字列長に文字列の長さを格納
	len = strlen((char *)str);

	///【ページアドレスまたはカラムブロックが範囲外の場合】
	if ( (page >= DIS_PAGE_NUM) || (colblk >= DIS_COLBLK_NUM) )
	{
		/// 処理しない
		/// return
		return;
	}

	///【縦】
//@[-10] 2014-09-30 変更(三並) start
//@	if( pos == DIS_VERTICAL )		// 縦方向か
	if( pos != DIS_SIDE )			// 縦方向か
//@[-10] 2014-09-30 変更(三並) end
	{
		////【(文字長*2)が(ページ+1)以下】
		if ( (len*2) <= (page + 1) )
		{
			///// 文字の数だけデータセットする
			/////Loop 1 start
			for(i=0; i<len; i++)
			{
				////// 特殊記号縦方向セット(A.4.1)を実行する
				symbol_dat_verticalset(page - (i<<1), colblk, str[i], imag);
			}
			/////Looop 1 end
		}
	}
	///【横】
	else
	{
		//// 文字の数だけデータセットする
		//// Loop 2 start
		for(i=0; i<len; i++)
		{
			///// 特殊記号横方向セット(A.4.2)を実行する
			symbol_dat_sideset(page, colblk + (i<<1), str[i], imag);
		}
		//// Loop 2 end
	}
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 特殊記号データ縦方向セット								
	ﾓｼﾞｭｰﾙ番号	: A.4.1														
	機能 		: 縦方向の特殊記号データをイメージバッファにセットする		
	呼出		: void symbol_dat_verticalset(uchar page, uchar colblk,		
												uchar chr, uchar imag)		
	引数		: page		ページ											
				: colblk	カラムブロック									
				: str		特殊記号(0x10～0x1Fで指定)範囲チェックは行わない
				: imag		イメージ反転表示(0:通常表示,1:反転表示)			
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void symbol_dat_verticalset(
uchar page, 					//ページ
uchar colblk, 					//カラムブロック
uchar chr, 						//特殊記号(0x10～0x1Fで指定)範囲チェックは行わない
uchar imag						//イメージ反転表示(0:通常表示,1:反転表示)
)
{
	uchar		i,j;			///ローカルデータ：カウンタi、カウンタj

	/// 2列分ループ
	///Loop 1 start
	for( i = 0; i < 2; i++ )
	{
		////Loop 2 start
		for ( j = 0; j < DIS_COLBLK_SIZE; j++)
		{
			/////【表示エリア内設定時】
			if ( (page - i) < DIS_PAGE_NUM )
			{
				////// イメージ反転表示にてデータを切替える
				//////【通常表示の場合】
				if ( imag == DIS_NORMAL )
				{
					///////バッファにシンボルデータをセット
					lcd_image[page - i][(colblk << 3) + j] = vertical_symbol16[chr - 0x10][(j + (i * DIS_COLBLK_SIZE))];
				}
				//////【反転表示の場合】
				else
				{
					///////バッファにシンボルデータをセット
					lcd_image[page - i][(colblk << 3) + j] = ~(vertical_symbol16[chr - 0x10][(j + (i * DIS_COLBLK_SIZE))]);
				}
			}
		}
		////Loop 2 end
	}
	///Loop 2 end
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 特殊記号横方向セット										
	ﾓｼﾞｭｰﾙ番号	: A.4.2														
	機能 		: 横方向の特殊記号データをイメージバッファにセットする		
	呼出		: void symbol_dat_sideset(uchar page, uchar colblk,			
										const uchar *zen, uchar imag)		
	引数		: page		ページ											
				: colblk	カラムブロック									
				: str		特殊記号(0x10～0x1Fで指定)範囲チェックは行わない
				: imag		イメージ反転表示(0:通常表示,1:反転表示)			
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void symbol_dat_sideset(
uchar page, 					//ページ
uchar colblk, 					//カラムブロック
uchar chr, 						//特殊記号(0x10～0x1Fで指定)範囲チェックは行わない
uchar imag						//イメージ反転表示(0:通常表示,1:反転表示)	
)
{
	uchar		i;				///ローカルデータ：カウンタi

	/// 2列分ループ
	///Loop 1 start
	for( i = 0; i < (DIS_COLBLK_SIZE << 1); i++ )
	{
		////【表示エリア内設定時】
		if ( ( (colblk << 3) + i ) < DIS_COL_NUM )
		{
			/////イメージ反転表示にてデータを切替える
			/////【通常表示の場合】
			if ( imag == DIS_NORMAL )
			{
				//////バッファにシンボルデータをセット
				lcd_image[page][(colblk << 3) + i] = side_symbol16[chr - 0x10][i];
			}
			/////【反転表示の場合】
			else
			{
				//////バッファにシンボルデータをセット
				lcd_image[page][(colblk << 3) + i] = ~(side_symbol16[chr - 0x10][i]);
			}
		}
	}
	///Loop 1 end
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 数値変換													
	ﾓｼﾞｭｰﾙ番号	: A.5														
	機能 		: 数値データの変換を行い、確定データを返す					
	呼出		: uchar num_conv(uchar *buff, const long val, uchar db, 	
				: 					uchar len, uchar atr)					
	引数		: buff		変換データ格納バッファ							
				: val		表示値(-99999～999999)							
				: db		小数点位置(0～5)例)1=99999.9、2=9999.99			
				: len		表示桁数 例)3(桁)=99.9							
				: atr		ゼロサプレス(0:なし,1:あり)						
	戻り値		: 処理結果(OK：NG)											
	備考		: なし														
****************************************************************************/
uchar num_conv (
uchar *buff, 					//変換データ格納バッファ
const long val, 				//表示値(-99999～999999)
uchar db, 						//小数点位置(0～5)例)1=99999.9、2=9999.99
uchar len, 						//表示桁数 例)3(桁)=99.9
uchar atr						//ゼロサプレス(0:なし,1:あり)
)
{
	uchar	mai_flg;					///ローカルデータ：マイナス表示フラグ
//@[-10] 2014-10-10 変更(三並) start
//@	uchar	wk_buf[DIS_NUM_MAX];
	uchar	*wk_buf = num_workbuff;		///ローカルデータ：ワークバッファ
//@[-10] 2014-10-10 変更(三並) end
	long	wk_data;					///ローカルデータ：ワーク
	uchar	loop_cnt;					///ローカルデータ：ループカウンタ

//@[-10] 2014-10-10 追加(三並) start
	/// ワークバッファのクリア
	/// イメージバッファクリア	
	memset(num_workbuff, 0, sizeof(num_workbuff));
//@[-10] 2014-10-10 追加(三並) end

	///【桁数より小数点位置が大きい場合】
	if ( db >= len )
	{
		////戻り値NGを返す
		////return(NG)
		return(NG);
	}
	///【表示値がマイナスの場合】
	if ( val < 0 )
	{
		//// マイナス表示フラグON
		mai_flg = ON;
		//// 2の補数変換して正のデータとする
		wk_data = ~(val) + 1;
	}
	///【その他】
	else
	{
		//// マイナス表示フラグOFF
		mai_flg = OFF;
		//// 表示値をワークに展開
		wk_data = val;
	}
	/// 表示値をシフトJISに変換する
	///【ゼロサプレスなしの場合】は
	if ( atr != OFF )
	{
		////上位数値が０以外の値になるまで０とする
		sprintf((char *)wk_buf,"%8ld",wk_data);
	}
	///【ゼロサプレス有りの場合】
	else
	{
		////上位数値が０以外の値になるまでスペースとする
		sprintf((char *)wk_buf,"%08ld",wk_data);
	}
	/// 小数点位置からデータ最後までゼロを格納
	///Loop 1 start
	for ( loop_cnt = 0; loop_cnt < DIS_NUM_MAX; loop_cnt++ )
	{
		////【小数点があり、小数点以下にスペースが格納されている場合】
		if ( (loop_cnt >= ( DIS_NUM_MAX - db - 1 )) && 
		     (wk_buf[loop_cnt] == NUM_SPACE)        &&
		     (db != 0) )
		{
			/////０を格納する
			wk_buf[loop_cnt] = 0x30;
		}
	}
	///Loop 1 end
	/// 変換データを格納する。(表示桁数及び小数点、マイナス符号含む)
	for ( loop_cnt = 0; loop_cnt < len; loop_cnt++ )
	{
		/// 【小数点有り】
		if ( (db != 0 ) && (db == (len - loop_cnt)) )
		{
			/////バッファににドットを格納
			*buff = NUM_DOT;
			/////バッファをインクリメント
			buff++;
		}
		//// 【マイナス有りの場合】
		if ( mai_flg == ON )
		{
			/////【表示がスペース以外の場合】
			if ( wk_buf[loop_cnt + (DIS_NUM_MAX - len)] != NUM_SPACE )
			{
				////// 先頭へマイナス記号を格納
				*buff = NUM_MAI;
				////// バッファをインクリメント
				buff++;
				////// データを格納
				*buff = wk_buf[loop_cnt + (DIS_NUM_MAX - len)];
				////// バッファをインクリメント
				buff++;
				////// マイナス表示フラグをOFF
				mai_flg = OFF;
			}
			/////【表示がスペースの場合】
			else
			{
				////// スペースを格納(マイナス記号はここでは格納しない)
				*buff = NUM_SPACE;
				//////バッファをインクリメント
				buff++;
			}
		}
		///【マイナス記号がない場合】
		else
		{
			/////表示データを格納する
			*buff = wk_buf[loop_cnt + (DIS_NUM_MAX - len)];
			///// バッファをインクリメント
			buff++;
		}
	}
	///戻り値(OK)を返す
	///return
	return(OK);
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: ソフトウェアウェイト										
	ﾓｼﾞｭｰﾙ番号	: A.6														
	機能 		: ソフトウェアウェイト処理を行う。							
	呼出		: void wait(ushort misecd)									
	引数		: misecd ウェイト時間(ms)									
	戻り値		: なし														
	備考		: 															
****************************************************************************/
void wait(
ushort misecd					//ウェイト時間(ms)
)
{
	ushort		wait_cnt;		///ローカルデータ：ウェイトカウンタ 

	///Loop 1 start
	for(;misecd > 0; misecd--)
	{
		////Loop 2 start
		for (wait_cnt = 0; wait_cnt < WAIT_1MS; wait_cnt++)
		{
			///// WDTリセット(Z.x)を実行する
			LIB_wdt_reset();	
			/////1マイクロ秒経過する
//@ [-50] 2014-09-30 変更(吉井) start
//@			LIB_wait_1us();		    // 1us待ち						<Z.6> 
			SWTIMER_1US;
//@ [-50] 2014-09-30 変更(吉井) end
		}
		////Loop 2 end
	}
	///Loop 1 end
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: LCDドライバコマンド送信									
	ﾓｼﾞｭｰﾙ番号	: A.7														
	機能 		: LCDドライバーコマンド送信処理を行う。						
	呼出		: void drv_cmd_tx(uchar cmd)								
	引数		: cmd コマンド												
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void drv_cmd_tx(
uchar cmd					//コマンド
)
{
	/// CS1:LOW
	P3OUT &= (uchar)(LCD_CS1^0xff);
	/// A0:LOW(表示制御データ送信)
	P3OUT &= (uchar)(LCD_A0^0xff);

	/// 送信起動
	/// コマンド送信フラグON
	cmd_tx_flg = ON;
	/// 送信割り込み許可(UART1)
	UCA0IE |= UCTXIE;
	/// 送信バッファ←送信データ(これで要求フラグはクリアされる)
	UCA0TXBUF = cmd;

	///Loop 1 start
	for (;;)
	{
		////【BUSYチェック】
		if ((UCA0STATW & UCBUSY) == 0x00)
		{
			///// INACTIVEで終了
			///// break
			break; 
		}
	}
	///Loop 1 end
	/// 送信終了
	/// 送信割り込み禁止(UCA0)
	UCA0IE &= (uchar)(UCTXIE^0xff);
	/// CS1:HIGH
	P3OUT |= LCD_CS1;
}
//@[-10] 2014-09-30 追加(三並) start
/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: フォントデータ4セット										
	ﾓｼﾞｭｰﾙ番号	: A.8														
	機能 		: セット方向(縦方向、横方向)から計測用文字分のセットを行う	
	呼出		: void font4_str_set(uchar page, uchar colblk,				
								const uchar *str, uchar pos, uchar imag)	
	引数		: page		ページ											
				: colblk	カラムブロック									
				: code		コード(10)										
				: pos		セット方向(0:Vertical/1:side)					
				: imag		イメージ反転表示(0:通常表示,1:反転表示)			
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void font4_str_set(
uchar page, 					//ページ
uchar colblk, 					//カラムブロック
const uchar *str, 				//コード(10)
uchar pos, 						//セット方向(0:Vertical/1:side)
uchar imag						//イメージ反転表示(0:通常表示,1:反転表示)	
)
{
	ushort		len;			///ローカルデータ： 文字列長
	ushort		i;				///ローカルデータ： ループカウンタ
	
	///文字列長に文字列の長さを格納
	len = strlen((char *)str);

	///【ページアドレスまたはカラムブロックが範囲外の場合】
	if ( (page >= DIS_PAGE_NUM) || (colblk >= DIS_COLBLK_NUM) )
	{
		////処理しない
		////return
		return;
	}
	/// 【縦】
	if( pos != DIS_SIDE )
	{
		////【(文字長*2)が(ページ+1)以下】
		if ( (len*2) <= (page + 1) )
		{
			///// 文字の数だけデータセットする
			/////Loop 1 start
			for(i = 0; i < len; i++)
			{
				////// 文字列を2バイトずつセットする
				////// フォントデータ4縦方向セット(A.8.1)を実行する
				font4_dat_verticalset((page - (i<<1)), colblk, str[i],imag);
			}
			/////Loop 1 end
		}
	}
	/// 【横】
	else
	{
		//// 文字の数だけデータセットする
		////Loop 2 start
		for(i = 0; i < len; i++)
		{
			///// 文字列を2バイトずつセットする
			///// フォントデータ4横方向セット(A.8.2)を実行する
			font4_dat_sideset(page, (colblk + (i<<1)), str[i],imag);
		}
		////Loop 2 end
	}
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: フォントデータ4縦方向セット								
	ﾓｼﾞｭｰﾙ番号	: A.8.1														
	機能 		: 縦方向のフォントデータ4をイメージバッファにセットする 	
	呼出		: void font4_dat_verticalset(uchar page, uchar colblk,		
												uchar chr, uchar imag)		
	引数		: page		ページ											
				: colblk	カラムブロック									
				: code		コード(0-20)									
				: imag		イメージ反転表示(0:通常表示,1:反転表示)			
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void font4_dat_verticalset(
uchar page, 					//ページ
uchar colblk, 					//カラムブロック	
uchar chr, 						//コード(0-20)	
uchar imag						//イメージ反転表示(0:通常表示,1:反転表示)
)
{
	uchar		i,j;			///ローカルデータ：カウンタi、カウンタj
	uchar		pt_no;			///ローカルデータ：ポインタ位置格納

	/// 引数の文字列からデータテーブル配列番号取得
	///【引数範囲チェック(0x00～0x09)】
	if(( chr >= '0') && ( chr <= '9'))
	{
		//// データテーブル[0]～[11]の設定
		pt_no = (chr - '0');
	}
//@[-11] 2014-10-25 追加(三並) start
	///【引数範囲チェック(0x0b)】
	else if ( chr == NUM_MAI ) 
	{
		//// マイナスを配列11に設定
		pt_no = 11;
	}
//@[-11] 2014-10-25 追加(三並) end
	///【引数範囲チェック(0x0a)】
	else if ( chr == NUM_DOT )
	{
		//// ドットを配列10に設定
		pt_no = 10;
	}
	///【引数範囲チェック(0x0c)】
	else if ( chr == NUM_SPACE )
	{
		//// スペース文字を配列12に設定
		pt_no = 12;
	}
	///【その他】
	else
	{
		/// データなしのため処理終了
		///return
		return;
	}
//@[-12] 2014-11-05 変更(三並) start
//@	for( i = 0; i < (DIS_COLBLK_SIZE << 1); i++ )	// 2列分ループ
//@	{
//@		// イメージ反転表示にてデータを切替える
//@		if ( imag == DIS_NORMAL )
//@		{
//@			// 通常表示の場合
//@			lcd_image[page - i][(colblk << 3) + j] = vertical_font24_16[pt_no][i];
//@		}
//@		else
//@		{
//@			// 反転表示の場合
//@			lcd_image[page - i][(colblk << 3) + j] = ~(vertical_font24_16[pt_no][i]);
//@		}
//@	}
	/// 2列分ループ
	///Loop1 start
	for( j=0; j<2; j++ )	// 2列分ループ
	{
		//// 24ドット分ループ
		////Loop2 start
		for(i=0; i<(DIS_COLBLK_SIZE *3); i++)
		{
			/////【表示エリア内設定時】
			if(((colblk << 3) + i) < DIS_COL_NUM)
			{
				////// イメージ反転表示にてデータを切替える
				//////【通常表示の場合】
				if ( imag == DIS_NORMAL )
				{
					///////バッファにフォントデータをセット
					lcd_image[page - j][(colblk << 3) + i] = vertical_font24_16[pt_no][i + (j * 24)];
				}
				//////【反転表示の場合】
				else
				{
					///////バッファにフォントデータをセット
					lcd_image[page - j][(colblk << 3) + i] = ~(vertical_font24_16[pt_no][i + (j * 24)]);
				}
			}
		}
		////Loop2 end
	}
	///Loop1 end
//@[-12] 2014-11-05 変更(三並) end
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: フォントデータ4横方向セット								
	ﾓｼﾞｭｰﾙ番号	: A.8.2														
	機能 		: 横方向のフォントデータ4をイメージバッファにセットする 	
	呼出		: void font4_dat_sideset(uchar page, uchar colblk,			
											uchar chr, uchar imag)			
	引数		: page		ページ											
				: colblk	カラムブロック									
				: code		コード(0-20)									
				: imag		イメージ反転表示(0:通常表示,1:反転表示)			
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void font4_dat_sideset(
uchar page, 					//ページ
uchar colblk, 					//カラムブロック
uchar chr, 						//コード(0-20)
uchar imag						//イメージ反転表示(0:通常表示,1:反転表示)
)
{
	uchar		i,j;			///ローカルデータ：カウンタi、カウンタj
	uchar		pt_no;			///ローカルデータ：ポイント位置格納

	/// 引数の文字列からデータテーブル配列番号取得
	///【引数範囲チェック(0x00～0x09)】
	if(( chr >= '0') && ( chr <= '9'))
	{
		//// データテーブル[0]～[11]の設定
		pt_no = (chr - '0');
	}
//@[-11] 2014-10-25 追加(三並) start
	///【引数範囲チェック(0x0b)】
	else if ( chr == NUM_MAI ) 
	{
		//// マイナスを配列11に設定
		pt_no = 11;
	}
//@[-11] 2014-10-25 追加(三並) end
	///【引数範囲チェック(0x0a)】
	else if ( chr == NUM_DOT )
	{
		//// ドットを配列10に設定
		pt_no = 10;
	}
	///【引数範囲チェック(0x0c)】
	else if ( chr == NUM_SPACE )
	{
		//// スペース文字を配列12に設定
		pt_no = 12;
	}
	///【その他】
	else
	{
		//// データなしのため処理終了
		////return
		return;
	}
	/// 3列分ループ
	///Loop 1 start
	for( j = 0; j < 3; j++ )
	{
		////Loop 2 start
		for(i=0; i < (DIS_COLBLK_SIZE<<1); i++)
		{
			/////【表示エリア内設定時】
			if (((page + j) < DIS_PAGE_NUM) &&
				(((colblk << 3) + i) < DIS_COL_NUM))
			{
				////// イメージ反転表示にてデータを切替える
				//////【通常表示の場合】
				if ( imag == DIS_NORMAL )
				{
					///////バッファにフォントデータをセット
					lcd_image[page + j][(colblk << 3) + i] = side_font24_16[pt_no][i + (j *(DIS_COLBLK_SIZE<<1))];
				}
				//////【反転表示の場合】
				else
				{
					///////バッファにフォントデータをセット
					lcd_image[page + j][(colblk << 3) + i] = ~(side_font24_16[pt_no][i + (j *(DIS_COLBLK_SIZE<<1))]);
				}
			}
		}
		////Loop 2 end
	}
	///Loop 1 end
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: フォントデータ６セット									
	ﾓｼﾞｭｰﾙ番号	: A.9														
	機能 		: セット方向(縦方向、横方向)から計測用文字分のセットを行う	
	呼出		: void font6_str_set(uchar page, uchar colblk,				
								const uchar *str, uchar pos, uchar imag)	
	引数		: page		ページ											
				: colblk	カラムブロック									
				: code		コード(0-12)									
				: pos		セット方向(0:Vertical/1:side)					
				: imag		イメージ反転表示(0:通常表示,1:反転表示)			
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void font6_str_set(
uchar page, 					//ページ
uchar colblk, 					//カラムブロック
const uchar *str, 				//コード(0-12)
uchar pos, 						//セット方向(0:Vertical/1:side)
uchar imag						//イメージ反転表示(0:通常表示,1:反転表示)
)
{
	ushort		len;			///ローカルデータ： 文字列長
	ushort		i;				///ローカルデータ： ループカウンタ
	
	///文字列長に文字列の長さを格納
	len = strlen((char *)str);

	///【ページアドレスまたはカラムブロックが範囲外の場合】
	if ( (page >= DIS_PAGE_NUM) || (colblk >= DIS_COLBLK_NUM) )
	{
		//// 処理しない
		////return
		return;
	}
	///【縦】	
	if( pos != DIS_SIDE )	
	{
		///【文字列長が(ページ+1)以下】
		if ( len <= (page + 1) )
		{
			///// 文字の数だけデータセットする
			/////Loop 1 start
			for(i = 0; i < len; i++)
			{
				////// フォントデータ６縦方向セット(A.9.1)を実行する
				font6_dat_verticalset((page - i), colblk, str[i],imag);
			}
			/////Loop 1 end
		}
	}
	///【横】	
	else
	{
		//// 文字の数だけデータセットする
		////Loop 2 start
		for(i = 0; i < len; i++)
		{
			/////フォントデータ６横方向セット(A.9.2)を実行する
			font6_dat_sideset(page, (colblk + i), str[i],imag);
		}
		////Loop 2 end
	}
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: フォントデータ６縦方向セット								
	ﾓｼﾞｭｰﾙ番号	: A.9.1														
	機能 		: 縦方向のフォントデータ６をイメージバッファにセットする	
	呼出		: void font6_dat_verticalset(uchar page, uchar colblk,		
											uchar chr, uchar imag)			
	引数		: page		ページ											
				: colblk	カラムブロック									
				: code		コード(0-20)									
				: imag		イメージ反転表示(0:通常表示,1:反転表示)			
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void font6_dat_verticalset(
uchar page, 					//ページ
uchar colblk, 					//カラムブロック
uchar chr, 						//コード(0-20)
uchar imag						//イメージ反転表示(0:通常表示,1:反転表示)
)
{
	uchar		i,j;			///ローカルデータ：カウンタi、カウンタj
    uchar		pt_no;			///ローカルデータ：ポインタ位置
    
    ///【引数範囲チェック(0x02～0x0b)】
	if(( chr >= '0') && ( chr <= '9'))
	{
		//// データテーブル[0]～[11]の設定
		pt_no = (chr - '0')+2;
	}
	///【引数範囲チェック(0x0c)】
	else if ( chr == ':' ) 
	{
		//// :を配列12に設定
		pt_no = 12;
	}
//@[-11] 2014-10-25 追加(三並) start
	///【引数範囲チェック(0x0d)】
	else if ( chr == NUM_MAI ) 
	{
		//// マイナスを配列13に設定
		pt_no = 13;
	}
//@[-11] 2014-10-25 追加(三並) end
	///【引数範囲チェック(0x00)】
	else if ( chr == NUM_DOT )
	{
		//// ドットを配列0に設定
		pt_no = 0;
	}
	///【引数範囲チェック(0x01)】
	else if ( chr == '/' )
	{
		//// "/"を配列1に設定
		pt_no = 1;
	}
	///【引数範囲チェック(0x0e)】
	else if ( chr == NUM_SPACE )
	{
		//// スペース文字を配列14に設定
		pt_no = 14;
	}
	///【その他】
	else
	{
		//// データなしのため処理終了
		////return
		return;
	}

	/// ２列分ループ
	///Loop 1 start
	for( j=0; j<2; j++ )
	{
		////Loop 2 start
		for(i=0; i<DIS_COLBLK_SIZE; i++)
		{
			///// 【表示エリア内設定時】
			if((((colblk+j) << 3) + i) < DIS_COL_NUM)
			{
				////// イメージ反転表示にてデータを切替える
				//////【通常表示の場合】
				if ( imag == DIS_NORMAL )
				{
					///////バッファにフォントデータをセット
					lcd_image[page][((colblk+j) << 3) + i] = vertical_font16_8[pt_no][i + (j << 3)];
				}
				//////【反転表示の場合】
				else
				{
					///////バッファにフォントデータをセット
					lcd_image[page][((colblk+j) << 3)+i] = ~(vertical_font16_8[pt_no][i + (j << 3)]);
				}
			}
		}
		////Loop 2 end
	}
	///Loop 1 end
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: フォントデータ６横方向セット								
	ﾓｼﾞｭｰﾙ番号	: A.9.2														
	機能 		: 横方向のフォントデータ６をイメージバッファにセットする	
	呼出		: void font6_dat_sideset(uchar page, uchar colblk,			
											uchar chr, uchar imag)			
	引数		: page		ページ											
				: colblk	カラムブロック									
				: code		コード(0-20)									
				: imag		イメージ反転表示(0:通常表示,1:反転表示)			
	戻り値		: なし														
	備考		: 															
****************************************************************************/
void font6_dat_sideset(
uchar page, 					//ページ
uchar colblk, 					//カラムブロック
uchar chr, 						//コード(0-20)
uchar imag						//イメージ反転表示(0:通常表示,1:反転表示)
)
{
	uchar		i,j;			///ローカルデータ：カウンタi、カウンタj
	uchar		pt_no;			///ローカルデータ：ポインタ位置
    
    ///【引数範囲チェック(0x02～0x0b)】
	if(( chr >= '0') && ( chr <= '9'))
	{
		pt_no = (chr - '0')+2;				// データテーブル[0]～[11]の設定
	}
	///【引数範囲チェック(0x0c)】
	else if ( chr == ':' ) 
	{
		pt_no = 12;
	}
//@[-11] 2014-10-25 追加(三並) start
	///【引数範囲チェック(0x0d)】
	else if ( chr == NUM_MAI ) 
	{
		pt_no = 13;
	}
//@[-11] 2014-10-25 追加(三並) end
	///【引数範囲チェック(0x00)】
	else if ( chr == NUM_DOT )
	{
		pt_no = 0;
	}
	///【引数範囲チェック(0x01)】
	else if ( chr == '/' )
	{
		pt_no = 1;
	}
	///【引数範囲チェック(0x0e)】
	else if ( chr == NUM_SPACE )
	{
		// スペース文字を配列14に設定
		pt_no = 14;
	}
	///【その他】
	else
	{
		/// データなしのため処理終了
		///return
		return;
	}

	///２列分ループ
	///Loop 1 start
	for( j=0; j<2; j++ )
	{
		//// 2列分ループ
		////Loop 2 start
		for( i = 0; i < (DIS_COLBLK_SIZE); i++ )
		{
			/////【表示エリア内設定時】
			if ( ( (colblk << 3) + i ) < DIS_COL_NUM )			
			{
				////// イメージ反転表示にてデータを切替える
				//////【通常表示の場合】
				if ( imag == DIS_NORMAL )
				{
					///////バッファにフォントデータをセット
					lcd_image[page+j][(colblk << 3) + i] = side_font16_8[pt_no][i+(j*DIS_COLBLK_SIZE)];
				}
				//////【通常表示の場合】
				else
				{
					///////バッファにフォントデータをセット
					lcd_image[page+j][(colblk << 3) + i] = ~(side_font16_8[pt_no][i+(j*DIS_COLBLK_SIZE)]);
				}
			}
		}
		////Loop 2 end
    }
    ///Loop 1 end
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: フォントデータ７セット									
	ﾓｼﾞｭｰﾙ番号	: A.10														
	機能 		: セット方向(縦方向、横方向)からフォント７のセットを行う	
	呼出		: void font7_str_set(uchar page, uchar colblk,				
					const uchar *str, uchar pos, uchar imag, uchar updown)	
	引数		: page		ページ											
				: colblk	カラムブロック									
				: *str		半角文字列										
				: pos		セット方向(0:Vertical/1:side)					
				: imag		イメージ反転表示(0:通常表示,1:反転表示)			
				: updown	開始位置(0:上位,1:下位)							
	戻り値		: なし														
	備考		: 															
****************************************************************************/
void font7_str_set(
uchar page, 				//ページ
uchar colblk, 				//カラムブロック
const uchar *str, 			//半角文字列
uchar pos, 					//セット方向(0:Vertical/1:side)
uchar imag, 				//イメージ反転表示(0:通常表示,1:反転表示)
uchar updown				//開始位置(0:上位,1:下位)	
)
{
	ushort		len;				///ローカルデータ： 文字列長
	ushort		i;					///ローカルデータ： ループカウンタ
	
	///文字列長に文字列の長さを格納
	len = strlen((char *)str);

	///【ページアドレスまたはカラムブロックが範囲外の場合】
	if ( (page >= DIS_PAGE_NUM) || (colblk >= DIS_COLBLK_NUM) )
	{
		//// 処理しない
		///return
		return;
	}

	///【縦】
	if( pos != DIS_SIDE )		
	{
		////【文字列長の半分が(ページ+1)以下】
		if ( (len/2) <= (page + 1) )
		{
			///// 文字の数だけデータセットする
			/////Loop 1 start
			for(i=0; i<len; i++)
			{
				//////【下位から開始時は、下位のみ設定】
				if((i==0) && (updown == 1))
				{
					/////// 半角データ縦方向セット(A.10.1)を実行する
					font7_dat_verticalset((page), colblk, str[i],imag,1);
				}
				//////【その他】
				else
				{
					//////// 半角データ縦方向セット(A.10.1)を実行する
					font7_dat_verticalset((page), colblk, str[i],imag,0);
					//////// カウンタをインクリメントする。
					i++;
					///////【カウンタが文字列長未満】
					if(i<len)
					{
						///////// 半角データ縦方向セット(A.10.1)を実行する
						font7_dat_verticalset((page), colblk, str[i],imag,1);
					}
				}
				////// ページが0の時は、データセット処理を抜ける。
				if(page == 0)
				{
					//////// 処理しない
					return;
				}
				////// ページが0以上の時は、データセット処理を継続する。
				else
				{
					//////// ページをデクリメント
					page--;
				}
			}
			/////Loop 1 end
		}
	}
	///【その他】
	else
	{
		//// 文字の数だけデータセットする
		////Loop 2 start
		for(i=0; i<len; i++)
		{
			/////【下位から開始時は、下位のみ設定】
			if(updown == 1)
			{
				////// 半角データ横方向セット(A.10.2)を実行する
				font7_dat_sideset(page, ((colblk<<3) + (i<<2)+4), str[i],imag);
			}
			/////【その他】
			else
			{
				////// 半角データ横方向セット(A.10.2)を実行する
				font7_dat_sideset(page, ((colblk<<3) + (i<<2)), str[i],imag);
			}
		}
		////Loop 2 end
	}
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: フォントデータ７縦方向セット								
	ﾓｼﾞｭｰﾙ番号	: A.10.1													
	機能 		: 縦方向のフォントデータ７をイメージバッファにセットする	
	呼出		: void font7_dat_verticalset(uchar page, uchar colblk,		
									uchar chr, uchar imag, uchar updown		
	引数		: page		ページ											
				: colblk	カラムブロック									
				: chr		半角文字										
				: imag		イメージ反転表示(0:通常表示,1:反転表示)			
				: updown	セット位置(0:上位,1:下位)						
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void font7_dat_verticalset(
uchar page, 					//ページ
uchar colblk, 					//カラムブロック
uchar chr, 						//半角文字
uchar imag, 					//イメージ反転表示(0:通常表示,1:反転表示)	
uchar updown					//セット位置(0:上位,1:下位)	
)
{
	uchar		i;		///ローカルデータ： ループカウンタ
	uchar		work;	///ローカルデータ： ワーク
	
	/// 引数指定したイメージバッファにフォントデータをセットする
	///【セット位置が上位】
	if(updown == 0)
	{
		////Loop 1 start
		for(i=0; i<(DIS_COLBLK_SIZE); i++)
		{
			///// イメージ反転表示にてデータを切替える
			/////【通常表示の場合】
			if ( imag == DIS_NORMAL )
			{
				//////バッファにフォントデータのビットをセット
				lcd_image[page][ (colblk << 3)  + i] |= ((vertical_font8_4[chr][i]<<4)&0xF0);
			}
			/////【反転表示の場合】
			else
			{
				//////ワークにフォントデータをセット
				work = (~(vertical_font8_4[chr][i]<<4))&0xF0;
				//////バッファにワークのビットをセット
				lcd_image[page][ (colblk << 3)  + i] |= work;
			}
		}
		////Loop 1 end
	}
	///【セット位置が下位】
	else
	{
		////Loop 2 start
		for(i=0; i<(DIS_COLBLK_SIZE); i++)
		{
			///// イメージ反転表示にてデータを切替える
			/////【通常表示の場合】
			if ( imag == DIS_NORMAL )
			{
				//////バッファにフォントデータのビットをセット
				lcd_image[page][ (colblk << 3)  + i] |= vertical_font8_4[chr][i];
			}
			/////【反転表示の場合】
			else
			{
				//////ワークにフォントデータをセット
				work = (~(vertical_font8_4[chr][i]))&0x0F;
				//////バッファにワークのビットをセット
				lcd_image[page][ (colblk << 3)  + i] |= work;
			}
		}
		////Loop 2 end
	}
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: フォントデータ７横方向セット								
	ﾓｼﾞｭｰﾙ番号	: A.10.2													
	機能 		: 横方向のフォントデータ７をイメージバッファにセットする	
	呼出		: void font7_dat_sideset(uchar page, uchar colblk,			
											uchar chr, uchar imag)			
	引数		: page		ページ											
				: colblk	カラムブロック									
				: chr		半角文字										
				: imag		イメージ反転表示(0:通常表示,1:反転表示)			
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void font7_dat_sideset(
uchar page, 					//ページ
uchar colblk, 					//カラムブロック
uchar chr, 						//半角文字
uchar imag						//イメージ反転表示(0:通常表示,1:反転表示)	
)
{
	uchar		i;				///ローカルデータ： ループカウンタ

	/// 引数指定したイメージバッファにフォントデータをセットする
	///Loop 1 start
	for(i=0; i<(DIS_COLBLK_SIZE/2); i++)
	{
		//// イメージ反転表示にてデータを切替える
		////【通常表示の場合】
		if ( imag == DIS_NORMAL )
		{
			/////バッファにフォントデータをセット
			lcd_image[page][ colblk + i] = side_font8_4[chr][i];
		}
		////【反転表示の場合】
		else
		{
			/////バッファにフォントデータをセット
			lcd_image[page][ colblk + i] = ~(side_font8_4[chr][i]);
		}
	}
	///Loop 1 end
}

//@ [D007] 2016-06-24 追加(香川)start
/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: フォントデータ７セット(メニュー用)						
	ﾓｼﾞｭｰﾙ番号	: A.11														
	機能 		: セット方向(縦方向、横方向)からフォント７のセットを行う	
	呼出		: void font7_str_set_menu(uchar page, uchar colblk,			
					const uchar *str, uchar pos, uchar imag, uchar updown)	
	引数		: page		ページ											
				: colblk	カラムブロック									
				: *str		半角文字列										
				: pos		セット方向(0:Vertical/1:side)					
				: imag		イメージ反転表示(0:通常表示,1:反転表示)			
				: updown	開始位置(0:上位,1:下位)							
	戻り値		: なし														
	備考		: 															
****************************************************************************/
void font7_str_set_menu(
uchar page, 				//ページ
uchar colblk, 				//カラムブロック
const uchar *str, 			//半角文字列
uchar pos, 					//セット方向(0:Vertical/1:side)
uchar imag, 				//イメージ反転表示(0:通常表示,1:反転表示)
uchar updown				//開始位置(0:上位,1:下位)	
)
{
	ushort		len;				///ローカルデータ： 文字列長
	ushort		i;					///ローカルデータ： ループカウンタ
	
	///文字列長に文字列の長さを格納
	len = strlen((char *)str);

	///【ページアドレスまたはカラムブロックが範囲外の場合】
	if ( (page >= DIS_PAGE_NUM) || (colblk >= DIS_COLBLK_NUM) )
	{
		//// 処理しない
		///return
		return;
	}

	///【縦】
	if( pos != DIS_SIDE )		
	{
		////【文字列長の半分が(ページ+1)以下】
		if ( (len/2) <= (page + 1) )
		{
			///// 文字の数だけデータセットする
			/////Loop 1 start
			for(i=0; i<len; i++)
			{
				//////【下位から開始時は、下位のみ設定】
				if((i==0) && (updown == 1))
				{
					/////// 半角データ縦方向セット(A.11.1)を実行する
					font7_dat_verticalset_menu((page), colblk, str[i],imag,1);
				}
				//////【その他】
				else
				{
					//////// 半角データ縦方向セット(A.11.1)を実行する
					font7_dat_verticalset_menu((page), colblk, str[i],imag,0);
					//////// カウンタをインクリメントする。
					i++;
					///////【カウンタが文字列長未満】
					if(i<len)
					{
						///////// 半角データ縦方向セット(A.11.1)を実行する
						font7_dat_verticalset_menu((page), colblk, str[i],imag,1);
					}
				}
				////// ページが0の時は、データセット処理を抜ける。
				if(page == 0)
				{
					//////// 処理しない
					return;
				}
				////// ページが0以上の時は、データセット処理を継続する。
				else
				{
					//////// ページをデクリメント
					page--;
				}
			}
			/////Loop 1 end
		}
	}
	///【その他】
	else
	{
		//// 文字の数だけデータセットする
		////Loop 2 start
		for(i=0; i<len; i++)
		{
			/////【下位から開始時は、下位のみ設定】
			if(updown == 1)
			{
				////// 半角データ横方向セット(A.11.2)を実行する
				font7_dat_sideset_menu(page, ((colblk<<3) + (i<<2)+4), str[i],imag);
			}
			/////【その他】
			else
			{
				////// 半角データ横方向セット(A.11.2)を実行する
				font7_dat_sideset_menu(page, ((colblk<<3) + (i<<2)), str[i],imag);
			}
		}
		////Loop 2 end
	}
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: フォントデータ７縦方向セット(メニュー用)					
	ﾓｼﾞｭｰﾙ番号	: A.11.1													
	機能 		: 縦方向のフォントデータ７をイメージバッファにセットする	
	呼出		: void font7_dat_verticalset_menu(uchar page, uchar colblk,	
									uchar chr, uchar imag, uchar updown		
	引数		: page		ページ											
				: colblk	カラムブロック									
				: chr		半角文字										
				: imag		イメージ反転表示(0:通常表示,1:反転表示)			
				: updown	セット位置(0:上位,1:下位)						
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void font7_dat_verticalset_menu(
uchar page, 					//ページ
uchar colblk, 					//カラムブロック
uchar chr, 						//半角文字
uchar imag, 					//イメージ反転表示(0:通常表示,1:反転表示)	
uchar updown					//セット位置(0:上位,1:下位)	
)
{
	uchar		i;		///ローカルデータ： ループカウンタ
	uchar		work;	///ローカルデータ： ワーク
	
	/// 引数指定したイメージバッファにフォントデータをセットする
	///【セット位置が上位】
	if(updown == 0)
	{
		////【通常表示の場合】
		if ( imag == DIS_NORMAL )
		{
			work = 0x00;
		}
		////【反転表示の場合】
		else
		{
			work = (~(0x00<<4))&0xF0;
		}
		lcd_image[page][(colblk << 3)] |= work;
		////Loop 1 start
		for(i=1; i<(DIS_COLBLK_SIZE); i++)
		{
			///// イメージ反転表示にてデータを切替える
			/////【通常表示の場合】
			if ( imag == DIS_NORMAL )
			{
				//////バッファにフォントデータのビットをセット
				lcd_image[page][ (colblk << 3)  + i] |= ((vertical_font8_4[chr][i-1]<<4)&0xF0);
			}
			/////【反転表示の場合】
			else
			{
				//////ワークにフォントデータをセット
				work = (~(vertical_font8_4[chr][i-1]<<4))&0xF0;
				//////バッファにワークのビットをセット
				lcd_image[page][ (colblk << 3)  + i] |= work;
			}
		}
		////Loop 1 end
	}
	///【セット位置が下位】
	else
	{
		////【通常表示の場合】
		if ( imag == DIS_NORMAL )
		{
			work = 0x00;
		}
		////【反転表示の場合】
		else
		{
			work = (~(0x00))&0x0F;
		}
		lcd_image[page][(colblk << 3)] |= work;
		////Loop 2 start
		for(i=1; i<(DIS_COLBLK_SIZE); i++)
		{
			///// イメージ反転表示にてデータを切替える
			/////【通常表示の場合】
			if ( imag == DIS_NORMAL )
			{
				//////バッファにフォントデータのビットをセット
				lcd_image[page][ (colblk << 3)  + i] |= vertical_font8_4[chr][i-1];
			}
			/////【反転表示の場合】
			else
			{
				//////ワークにフォントデータをセット
				work = (~(vertical_font8_4[chr][i-1]))&0x0F;
				//////バッファにワークのビットをセット
				lcd_image[page][ (colblk << 3)  + i] |= work;
			}
		}
		////Loop 2 end
	}
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: フォントデータ７横方向セット(メニュー用)					
	ﾓｼﾞｭｰﾙ番号	: A.11.2													
	機能 		: 横方向のフォントデータ７をイメージバッファにセットする	
	呼出		: void font7_dat_sideset_menu(uchar page, uchar colblk,		
											uchar chr, uchar imag)			
	引数		: page		ページ											
				: colblk	カラムブロック									
				: chr		半角文字										
				: imag		イメージ反転表示(0:通常表示,1:反転表示)			
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void font7_dat_sideset_menu(
uchar page, 					//ページ
uchar colblk, 					//カラムブロック
uchar chr, 						//半角文字
uchar imag						//イメージ反転表示(0:通常表示,1:反転表示)	
)
{
	uchar		i;				///ローカルデータ： ループカウンタ

	/// 引数指定したイメージバッファにフォントデータをセットする
	///Loop 1 start
	for(i=0; i<(DIS_COLBLK_SIZE/2); i++)
	{
		//// イメージ反転表示にてデータを切替える
		////【通常表示の場合】
		if ( imag == DIS_NORMAL )
		{
			/////バッファにフォントデータをセット
			lcd_image[page][ colblk + i] = (side_font8_4[chr][i] << 1);
		}
		////【反転表示の場合】
		else
		{
			/////バッファにフォントデータをセット
			lcd_image[page][ colblk + i] = ~((side_font8_4[chr][i]) << 1);
		}
	}
	///Loop 1 end
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 半角データ縦方向セット(メニュー用)						
	ﾓｼﾞｭｰﾙ番号	: A.12.1													
	機能 		: 縦方向の半角データをイメージバッファにセットする			
	呼出		: void han_dat_verticalset_menu(uchar page, uchar colblk, 	
											uchar chr, uchar imag)			
	引数		: page		ページ											
				: colblk	カラムブロック									
				: chr		半角文字										
				: imag		イメージ反転表示(0:通常表示,1:反転表示)			
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void han_dat_verticalset_menu(
uchar page, 					//ページ
uchar colblk, 					//カラムブロック
uchar chr, 						//半角文字
uchar imag						//イメージ反転表示
)
{
	uchar		i;		///ローカルデータ: ループカウンタ

	/// 最上段に0x00を設定する
	///【通常表示の場合】
	if ( imag == DIS_NORMAL )
	{
		lcd_image[page][(colblk << 3)] = 0x00;
	}
	///【反転表示の場合】
	else
	{
		lcd_image[page][(colblk << 3)] = ~0x00;
	}
	/// 引数指定したイメージバッファにフォントデータをセットする
	///Loop 1 start
	for(i=1; i<DIS_COLBLK_SIZE; i++)
	{
		////【通常表示の場合】
		if ( imag == DIS_NORMAL )
		{
			///// イメージバッファに半角フォントをセット
			lcd_image[page][(colblk << 3) + i] = vertical_font8[chr][i-1];
		}
		////【反転表示の場合】
		else
		{
			/////イメージバッファに半角フォントをセット
			lcd_image[page][(colblk << 3) + i] = ~(vertical_font8[chr][i-1]);
		}
	}
	///Loop 1 end
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 半角データ横方向セット(メニュー用)						
	ﾓｼﾞｭｰﾙ番号	: A.12.2													
	機能 		: 横方向の半角データをイメージバッファにセットする			
	呼出		: void han_dat_sideset_menu(uchar page, uchar colblk,	 	
									uchar chr, uchar imag)					
	引数		: page		ページ											
				: colblk	カラムブロック									
				: chr		半角文字										
				: imag		イメージ反転表示(0:通常表示,1:反転表示)			
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void han_dat_sideset_menu(
uchar page,						//ページ 
uchar colblk, 					//カラムブロック
uchar chr, 						//半角文字
uchar imag						//イメージ反転表示(0:通常表示,1:反転表示)	
)
{
	uchar		i;		/// ローカルデータ:ループカウンタ

	/// 引数指定したイメージバッファにフォントデータをセットする
	///Loop 1 start
	for(i=0; i<DIS_COLBLK_SIZE; i++)
	{
		/// イメージ反転表示にてデータを切替える
		/// 【通常表示の場合】
		if ( imag == DIS_NORMAL )
		{
			//// バッファにフォントデータをセット
			lcd_image[page][(colblk << 3) + i] = (side_font8[chr][i] << 1);
		}
		///【反転表示の場合】
		else
		{
			//// バッファにフォントデータをセット
			lcd_image[page][(colblk << 3) + i] = ~((side_font8[chr][i]) << 1);
		}
	}
	///Loop 1 end
}
//@ [D007] 2016-06-24 追加(香川)end

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: メニュー表示(プルダウン)									
	ﾓｼﾞｭｰﾙ番号	: LIB.LCD.1												
	機能 		: メニュー表示を行う。										
	呼出		: void lcd_disp_pdmenu(uchar page, uchar colblk,			
					const uchar **str, uchar max_cnt, uchar fpos,			
					const uchar *title, uchar directin, uchar opt)			
	引数		: page		ページ											
				: colblk	カラムブロック									
				: **str		表示文字列(配列ポインタ)						
				: max_cnt	メニュー項目数(配列数)							
				: fpos		フォーカス位置									
				: *title	タイトル文字列(不要時NULL指定)					
				: directin	表示方向										
				: opt		オプション(▲有: 0x01 ▼有: 0x02 )				
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void lcd_disp_pdmenu(
uchar page, 					//ページ
uchar colblk, 					//カラムブロック
const uchar **str, 				//表示文字列(配列ポインタ)
uchar max_cnt, 					//メニュー項目数(配列数)
uchar fpos, 					//フォーカス位置
const uchar *title, 			//タイトル文字列(不要時NULL指定)
uchar directin, 				//表示方向
uchar opt						//オプション(▲有: 0x01 ▼有: 0x02 )
)
{
	uchar cnt = 0;					///ローカルデータ：カウンタ(初期値：0)
	uchar i = 0;					///ローカルデータ：カウンタi(初期値：0)
	uchar disp_max = max_cnt;		///ローカルデータ：最大画面数(初期値：メニュー項目数)
	uchar rev_flg = DIS_NORMAL;		///ローカルデータ：反転表示(初期値：通常)

	///表示方向により、上下矢印のセットとリスト表示の最大数補正する。
	///【横】
	if(directin == DIS_SIDE)
	{
		////【メニュー項目数が横表示MAXより大きい】
		if(max_cnt > LCD_PDMENU_MAX_CNT_H)
		{
			/////最大画面数に横表示MAXを格納
			disp_max = LCD_PDMENU_MAX_CNT_H;
		}
//@[A107] 2015-01-14 変更(三並) start
//@		///// 半角データ横方向セット(A.1.2)
//@		han_dat_sideset(page, colblk, ',',DIS_NORMAL);
//@		///// 半角データ横方向セット(A.1.2)
//@		han_dat_sideset(page+(disp_max-1), colblk, '@',DIS_NORMAL);
		////【項目数が1より大きい場合】
		if( disp_max > 1 )
		{
			///// 半角データ横方向セット(A.1.2)
//@ [D011] 2016-07-01 変更(香川) start
//@			han_dat_sideset(page, colblk, ',',DIS_NORMAL);
			han_dat_sideset(page, colblk, UP_ARROW, DIS_NORMAL);
//@ [D011] 2016-07-01 変更(香川) end
			///// 半角データ横方向セット(A.1.2)
//@ [D011] 2016-07-01 変更(香川) start
//@			han_dat_sideset(page+(disp_max-1), colblk, '@',DIS_NORMAL);
			han_dat_sideset(page+(disp_max-1), colblk, DOWN_ARROW, DIS_NORMAL);
//@ [D011] 2016-07-01 変更(香川) end
		}
//@[A107] 2015-01-14 変更(三並) end
		////カラムブロックをインクリメント
		colblk++;
	}
	///【縦】
	else
	{
		////【メニュー項目数が縦表示MAXより大きい】
		if(max_cnt > LCD_PDMENU_MAX_CNT_V)
		{
			/////【画面最大数に縦表示MAXを格納】
			disp_max = LCD_PDMENU_MAX_CNT_V;
		}
//@[A107] 2015-01-14 変更(三並) start
//@		///// 半角データ縦方向セット(A.1.1)を実行する
//@		han_dat_verticalset(page, colblk, '>',DIS_NORMAL);
//@		///// 半角データ縦方向セット(A.1.1)を実行する
//@		han_dat_verticalset(page, colblk+(disp_max-1), '<',DIS_NORMAL);
		////【項目数が1より大きい場合】
		if( disp_max > 1 )
		{
			///// 半角データ縦方向セット(A.1.1)を実行する
//@ [D011] 2016-07-01 変更(香川) start
//@			han_dat_verticalset(page, colblk, '>',DIS_NORMAL);
			han_dat_verticalset(page, colblk, UP_ARROW, DIS_NORMAL);
//@ [D011] 2016-07-01 変更(香川) end
			///// 半角データ縦方向セット(A.1.1)を実行する
//@ [D011] 2016-07-01 変更(香川) start
//@			han_dat_verticalset(page, colblk+(disp_max-1), '<',DIS_NORMAL);
			han_dat_verticalset(page, colblk+(disp_max-1), DOWN_ARROW, DIS_NORMAL);
//@ [D011] 2016-07-01 変更(香川) end
		}
//@[A107] 2015-01-14 変更(三並) end
		////ページをデクリメント
		page--;
	}

	///【フォーカス位置が最大より大きい場合】
	if(fpos > disp_max )
	{
		////表示文字列を進める
		cnt = fpos - disp_max;
	}

	///リストセットする。
	///Loop 1 start
	for(cnt = 0 ; cnt < disp_max; cnt++)
	{
		////【反転表示】
		if(fpos == cnt)
		{
			/////反転表示を格納
			rev_flg = DIS_REVERSE;
		}
		////【通常表示】
		else
		{
			/////通常表示を格納
			rev_flg = DIS_NORMAL;
		}
		////リスト項目の表示
//@ [D007] 2016-06-24 変更(香川)start
//@		////フォントデータ７セット(A.10)を実行する
//@		font7_str_set(page, colblk,str[cnt],(uchar)directin,rev_flg,0);
		//// フォントデータ７セット(メニュー用)(A.11)を実行する
		font7_str_set_menu(page, colblk,str[cnt],(uchar)directin,rev_flg,0);
//@ [D007] 2016-06-24 変更(香川)end

		////【横】
		if(directin == DIS_SIDE)
		{
			/////【先頭行の場合】
			if(cnt == 0)
			{
				//////【▲有なら文字列の最後を▲にする】
				if((opt&LCD_PDMENU_OPT_UPGRF) == LCD_PDMENU_OPT_UPGRF)
				{
//@ [D007] 2016-06-10 変更(香川)start
//@					/////// 半角データ横方向セット(A.1.2)
//@					han_dat_sideset(page, (colblk+4), ';',rev_flg);
					/////// 半角データ横方向セット(メニュー用)(A.12.2)
					han_dat_sideset_menu(page, (colblk+4), ';',rev_flg);
//@ [D007] 2016-06-10 変更(香川)end
				}
			}
			/////【最終行の場合】
			if(cnt == (disp_max -1))
			{
				//////【▼有なら文字列の最後を▼にする】
				if((opt&LCD_PDMENU_OPT_DOWNGRF) == LCD_PDMENU_OPT_DOWNGRF)
				{
//@ [D007] 2016-06-10 変更(香川)start
//@					/////// 半角データ横方向セット(A.1.2)
//@					han_dat_sideset(page, (colblk+4), '\\',rev_flg);
					/////// 半角データ横方向セット(メニュー用)(A.12.2)
					han_dat_sideset_menu(page, (colblk+4), '\\',rev_flg);
//@ [D007] 2016-06-10 変更(香川)end
				}
			}
			/////ここでリストの枠をセットする。
			/////バッファの0～7ビットを立てる
			lcd_image[page][((colblk<<3)-1)] = 0xFF;
			
			/////Loop 2 start
			for(i = 1; i < 40; i++)
			{
//@ [D007] 2016-06-10 変更(香川)start
//@				//////バッファの7ビット目を立てる
//@				lcd_image[page][(((colblk<<3)-1)+i)] |= 0x80;
				//////バッファの7ビット目を立てる
				lcd_image[page][(((colblk<<3)-1)+i)] |= 0x01;
//@ [D007] 2016-06-10 変更(香川)end
			}
			/////Loop 2 end
			lcd_image[page][(((colblk<<3))+39)] = 0xFF;
			/////ページをインクリメント
			page++;
		}
		////【縦】
		else
		{
			/////【先頭行の場合】
			if(cnt == 0)
			{
				//////【↑有なら文字列の最後を↑にする。】
				if((opt&LCD_PDMENU_OPT_UPGRF) == LCD_PDMENU_OPT_UPGRF)
				{
//@ [D007] 2016-06-10 変更(香川)start
//@					/////// 半角データ縦方向セット(A.1.1)を実行する
//@					han_dat_verticalset((page-4), colblk, ';',rev_flg);
					/////// 半角データ縦方向セット(メニュー用)(A.12.1)を実行する
					han_dat_verticalset_menu((page-4), colblk, ';',rev_flg);
//@ [D007] 2016-06-10 変更(香川)end
				}
			}
			/////【最終行の場合】
			if(cnt == (disp_max -1))
			{
				//////【▼有なら文字列の最後を▼にする。】
				if((opt&LCD_PDMENU_OPT_DOWNGRF) == LCD_PDMENU_OPT_DOWNGRF)
				{
//@ [D007] 2016-06-10 変更(香川)start
//@					/////// 半角データ縦方向セット(A.1.1)を実行する
//@					han_dat_verticalset((page-4), colblk, '\\',rev_flg);
					/////// 半角データ縦方向セット(メニュー用)(A.12.1)を実行する
					han_dat_verticalset_menu((page-4), colblk, '\\',rev_flg);
//@ [D007] 2016-06-10 変更(香川)end
				}
			}
			/////ここでリストの枠をセットする。
			/////Loop 2 start
			for(i = 0; i < 8; i++)
			{
				//////バッファの0ビット目を立てる
				lcd_image[page-4][(colblk<<3)+i] |= 0x01;
				//////バッファの7ビット目を立てる
				lcd_image[page][(colblk<<3)+i] |= 0x80;
			}
			/////Loop 2 end
			/////Loop 3 start
			for(i = 0; i < 5; i++)
			{
//@ [D007] 2016-06-20 削除(香川)start
//@				//////【先頭行の場合】
//@				if((cnt == 0) && (colblk != 0))
//@				{
//@ [D007] 2016-06-20 削除(香川)end
				////// バッファをのビットをすべて立てる
				lcd_image[page-i][(colblk<<3)] |= 0xFF;
//@ [D007] 2016-06-20 削除(香川)start
//@				}
//@				//////バッファをのビットをすべて立てる
//@				lcd_image[page-i][((colblk+1)<<3)-1] |= 0xFF;
//@ [D007] 2016-06-20 削除(香川)end
			}
			/////Loop 3 end
			/////カラムブロックをインクリメント
			colblk++;
		}
	}
	///Loop 1 end

	///【タイトル有の場合】
	if(title != NULL)
	{
//@ [D007] 2016-06-24 変更(香川)start
//@		////フォントデータ７セット(A.10)を実行する
//@		font7_str_set(page, colblk, title,(uchar)directin,0,0);
		//// フォントデータ７セット(メニュー用)(A.11)を実行する
		font7_str_set_menu(page, colblk, title,(uchar)directin,0,0);
//@ [D007] 2016-06-24 変更(香川)end
	}

//@ [D007] 2016-06-24 追加(香川)start
	/// リストの最下段の下枠をセットする。
	///【横】
	if(directin == DIS_SIDE)
	{
		//// Loop 4 start
		for(i = 0; i < 41; i++)
		{
			/////バッファの7ビット目を立てる
			lcd_image[page][(((colblk<<3)-1)+i)] |= 0x01;
		}
		//// Loop 4 end
	}
	///【縦】
	else
	{
		//// Loop 5 start
		for(i = 0; i < 5; i++)
		{
			///// バッファをのビットをすべて立てる
			lcd_image[page-i][(colblk<<3)] |= 0xFF;
		}
		//// Loop 5 end
	}
//@ [D007] 2016-06-24 追加(香川)end
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: ガイド表示												
	ﾓｼﾞｭｰﾙ番号	: LIB.LCD.2													
	機能 		: ガイド表示共通化。										
	呼出		: void lcd_disp_guide(uchar guide_onoff,					
										const char * str_guide_item, 		
										const char * str_guide_phase,		
										const char * str_guide_value)		
	引数		: guide_onoff(item  ON :0x01 OFF:0x00)						
							 (phase ON :0x02 OFF:0x00)						
							 (value ON :0x04 OFF:0x00)						
				:	* str_guide_item	データポインタ(NULL時は「-」表示)	
				:	* str_guide_phase	データポインタ(NULL時は「-」表示)	
				:	* str_guide_value	データポインタ(NULL時は「-」表示)	
	戻り値		: なし														
	備考		: [D001]ガイドの選択位置を反転(白塗り)する対応の際に、
						引数追加を行うと改造量が膨大になるため、
						measure_guide_statusを参照する対応としたため、
						measure_guide_statusに関連する改定時は注意すること。
****************************************************************************/
void lcd_disp_guide(
uchar guide_onoff,						//ガイド【OFF:0x00　ON:0x01(item)0x02(phase)0x04(value)】
const uchar * str_guide_item, 			//アイテムデータポインタ(NULL時は「-」表示)
const uchar * str_guide_phase,			//フェイズデータポインタ(NULL時は「-」表示)
const uchar * str_guide_value			//バリューデータポインタ(NULL時は「-」表示)
)
{
	uchar i = 0;						///ローカルデータ：カウンタ
//@ [D001] 2016-06-08 追加(香川)start
	uchar imag_rev = 0;					///ローカルデータ：イメージ反転表示
//@ [D001] 2016-06-08 追加(香川)end
	///【ガイドの0ビット目がON】
	if((guide_onoff & 0x01) == 0x01)
	{
//@ [D001] 2016-06-08 追加(香川)start
		imag_rev = (uchar)(measure_guide_status & 0x01);
//@ [D001] 2016-06-08 追加(香川)end
		////【横】
		if(lcd_set.lcd1.directin == DIS_SIDE)
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(6, 1,SET_C_ITEM,(uchar)DIS_SIDE,DIS_NORMAL,0);
			/////【アイテムデータポインタがNULL】
			if(str_guide_item == NULL)
			{
				//////フォントデータ７セット(A.10)を実行する
//@ [D001] 2016-06-08 変更(香川)start
//@				font7_str_set(7, 1,SET_C_BAR,(uchar)DIS_SIDE,DIS_REVERSE,0);
				font7_str_set(7, 1,SET_C_BAR,(uchar)DIS_SIDE,imag_rev,0);
//@ [D001] 2016-06-08 変更(香川)end
			}
			/////【その他】
			else
			{
				//////フォントデータ７セット(A.10)を実行する
//@ [D001] 2016-06-08 変更(香川)start
//@				font7_str_set(7, 1,str_guide_item,(uchar)DIS_SIDE,DIS_REVERSE,0);
				font7_str_set(7, 1,str_guide_item,(uchar)DIS_SIDE,imag_rev,0);
//@ [D001] 2016-06-08 変更(香川)end
			}
			/////ここで枠をセットする。
//@ [D001] 2016-06-10 追加(香川)start
			///// 【イメージ反転表示の0ビット目がOFF】
			if (imag_rev == 0x00)
			{
				////// バッファ[7][8]を0xFF
				lcd_image[7][8] = 0xFF;
				////// Loop 1 start
				for(i = 1; i < 39; i++)
				{
					/////// バッファの8,47ビット目以外をマスク処理
					lcd_image[7][8+i] |= 0x81;
				}
				////// Loop 1 end
				////// バッファ[7][47]を0xFF
				lcd_image[7][47] = 0xFF;
			}
			///// 【イメージ反転表示の0ビット目がON】
			else
			{
//@ [D001] 2016-06-10 追加(香川)end
				////// バッファ[7][8]を0クリア
				lcd_image[7][8] = 0x00;
				////// Loop 2 start
				for(i = 1; i < 40; i++)
				{
					/////// バッファの8ビット目以外をマスク処理
					lcd_image[7][8+i] &= ~0x80;
				}
				////// Loop 2 end
//@ [D001] 2016-06-10 追加(香川)start
			}
//@ [D001] 2016-06-10 追加(香川)end
		}
		////【縦方向(左取付)】
		else if(lcd_set.lcd1.directin == DIS_VERTICAL2)
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(7, 15,SET_C_ITEM,(uchar)DIS_VERTICAL,DIS_NORMAL,0);
			/////【バリューデータポインタがNULL】
			if(str_guide_item == NULL)
			{
				//////フォントデータ７セット(A.10)を実行する
//@ [D001] 2016-06-08 変更(香川)start
//@				font7_str_set(4, 15,SET_C_BAR,(uchar)DIS_VERTICAL,DIS_REVERSE,0);
				font7_str_set(4, 15,SET_C_BAR,(uchar)DIS_VERTICAL,imag_rev,0);
//@ [D001] 2016-06-08 変更(香川)end
			}
			/////【その他】
			else
			{
				//////フォントデータ７セット(A.10)を実行する
//@ [D001] 2016-06-08 変更(香川)start
//@				font7_str_set(4, 15,str_guide_item,(uchar)DIS_VERTICAL,DIS_REVERSE,0);
				font7_str_set(4, 15,str_guide_item,(uchar)DIS_VERTICAL,imag_rev,0);
//@ [D001] 2016-06-08 変更(香川)end
			}
			/////ここで枠をセットする。
//@ [D001] 2016-06-10 変更(香川)start
			///// 【イメージ反転表示の0ビット目がOFF】
			if (imag_rev == 0x00)
			{
				////// Loop 3 start
				for(i = 1; i < 7; i++)
				{
					/////// バッファの120,127ビット目以外をマスク処理
					lcd_image[4][(15<<3)+i] |= 0x80;
					/////// バッファの120,127ビット目以外をマスク処理
					lcd_image[0][(15<<3)+i] |= 0x01;
				}
				////// Loop 3 end
				////// Loop 4 start
				for(i = 0; i < 5; i++)
				{
					/////// バッファの120,127ビット目をFFh
					lcd_image[4-i][(15<<3)] = 0xFF;
					/////// バッファの120,127ビット目をFFh
					lcd_image[4-i][(16<<3)-1] = 0xFF;
				}
				////// Loop 4 end
			}
			///// 【イメージ反転表示の0ビット目がON】
			else
			{
//@ [D001] 2016-06-10 追加(香川)end
				////// Loop 5 start
				for(i = 0; i < 8; i++)
				{
					/////// バッファの127ビット目以外をマスク処理
					lcd_image[4][(15<<3)+i] &= ~0x80;
				}
				////// Loop 5 end
				////// Loop 6 start
				for(i = 0; i < 5; i++)
				{
					/////// バッファの127ビット目以外をマスク処理
					lcd_image[4-i][(16<<3)-1] = 0x00;
				}
				////// Loop 6 end
//@ [D001] 2016-06-10 追加(香川)start
			}
//@ [D001] 2016-06-10 追加(香川)end
		}
		////【縦方向(右取付)】
		else
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(7, 13,SET_C_ITEM,(uchar)DIS_VERTICAL,DIS_NORMAL,0);
			/////【アイテムデータポインタがNULL】
			if(str_guide_item == NULL)
			{
				//////フォントデータ７セット(A.10)を実行する
//@ [D001] 2016-06-08 変更(香川)start
//@				font7_str_set(4, 13,SET_C_BAR,(uchar)DIS_VERTICAL,DIS_REVERSE,0);
				font7_str_set(4, 13,SET_C_BAR,(uchar)DIS_VERTICAL,imag_rev,0);
//@ [D001] 2016-06-08 変更(香川)end
			}
			/////【その他】
			else
			{
				//////フォントデータ７セット(A.10)を実行する
//@ [D001] 2016-06-08 変更(香川)start
//@				font7_str_set(4, 13,str_guide_item,(uchar)DIS_VERTICAL,DIS_REVERSE,0);
				font7_str_set(4, 13,str_guide_item,(uchar)DIS_VERTICAL,imag_rev,0);
//@ [D001] 2016-06-08 変更(香川)end
			}
			/////ここで枠をセットする。
//@ [D001] 2016-06-10 追加(香川)start
			///// 【イメージ反転表示の0ビット目がOFF】
			if (imag_rev == 0x00)
			{
				////// Loop 7 start
				for(i = 1; i < 7; i++)
				{
					/////// バッファの104,111ビット目以外をマスク処理
					lcd_image[4][(13<<3)+i] |= 0x80;
					/////// バッファの104,111ビット目以外をマスク処理
					lcd_image[0][(13<<3)+i] |= 0x01;
				}
				////// Loop 7 end
				////// Loop 8 start
				for(i = 0; i < 5; i++)
				{
					/////// バッファの104,111ビット目をFFh
					lcd_image[4-i][(13<<3)] = 0xFF;
					/////// バッファの104,111ビット目をFFh
					lcd_image[4-i][(14<<3)-1] = 0xFF;

				}
				////// Loop 8 end
			}
			///// 【イメージ反転表示の0ビット目がON】
			else
			{
//@ [D001] 2016-06-10 追加(香川)end
				////// Loop 9 start
				for(i = 0; i < 8; i++)
				{
					/////// バッファの111ビット目以外をマスク処理
					lcd_image[4][(13<<3)+i] &= ~0x80;
				}
				////// Loop 9 end
				////// Loop 10 start
				for(i = 0; i < 5; i++)
				{
					/////// バッファを0クリア
					lcd_image[4-i][(14<<3)-1] = 0x00;
				}
				////// Loop 10 end
//@ [D001] 2016-06-10 追加(香川)start
			}
//@ [D001] 2016-06-10 追加(香川)end
		}

	}
	///【ガイドの1ビット目がON】
	if((guide_onoff & 0x02) == 0x02)
	{
//@ [D001] 2016-06-08 追加(香川)start
		imag_rev = (uchar)((measure_guide_status >> 1) & 0x01);
//@ [D001] 2016-06-08 追加(香川)end
		////【横】
		if(lcd_set.lcd1.directin == DIS_SIDE)
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(6, 6,SET_C_PHASE,(uchar)DIS_SIDE,DIS_NORMAL,0);
			/////【フェイズデータポインタがNULL】
			if(str_guide_phase == NULL)
			{
				//////フォントデータ７セット(A.10)を実行する
//@ [D001] 2016-06-08 変更(香川)start
//@				font7_str_set(7, 6,SET_C_BAR,(uchar)DIS_SIDE,DIS_REVERSE,0);
				font7_str_set(7, 6,SET_C_BAR,(uchar)DIS_SIDE,imag_rev,0);
//@ [D001] 2016-06-08 変更(香川)end
			}
			/////【その他】
			else
			{
				//////フォントデータ７セット(A.10)を実行する
//@ [D001] 2016-06-08 変更(香川)start
//@				font7_str_set(7, 6,str_guide_phase,(uchar)DIS_SIDE,DIS_REVERSE,0);
				font7_str_set(7, 6,str_guide_phase,(uchar)DIS_SIDE,imag_rev,0);
//@ [D001] 2016-06-08 変更(香川)end
			}
			/////ここで枠をセットする。
//@ [D001] 2016-06-10 追加(香川)start
			///// 【イメージ反転表示の1ビット目がOFF】
			if (imag_rev == 0x00)
			{
				////// バッファ[7][48]をFFh
				lcd_image[7][48] = 0xFF;
				////// Loop 11 start
				for(i = 1; i < 39; i++)
				{
					/////// バッファの48,87ビット目以外をマスク処理
					lcd_image[7][48+i] |= 0x81;
				}
				////// Loop 11 end
				////// バッファ[7][87]をFFh
				lcd_image[7][87] = 0xFF;
			}
			///// 【イメージ反転表示の1ビット目がON】
			else
			{
//@ [D001] 2016-06-10 追加(香川)end
				////// バッファ[7][48]を0クリア
				lcd_image[7][48] = 0x00;
				////// Loop 12 start
				for(i = 1; i < 40; i++)
				{
					/////// バッファの48ビット目以外をマスク処理
					lcd_image[7][48+i] &= ~0x80;
				}
				////// Loop 12 end
//@ [D001] 2016-06-10 追加(香川)start
			}
//@ [D001] 2016-06-10 追加(香川)end
		}
		////【縦】
		else
		{
			//////フォントデータ７セット(A.10)を実行する
			font7_str_set(7, 14,SET_C_PHASE,(uchar)DIS_VERTICAL,DIS_NORMAL,0);
			/////【フェイズデータポインタがNULL】
			if(str_guide_phase == NULL)
			{
				//////フォントデータ７セット(A.10)を実行する
//@ [D001] 2016-06-08 変更(香川)start
//@				font7_str_set(4, 14,SET_C_BAR,(uchar)DIS_VERTICAL,DIS_REVERSE,0);
				font7_str_set(4, 14,SET_C_BAR,(uchar)DIS_VERTICAL,imag_rev,0);
//@ [D001] 2016-06-08 変更(香川)end
			}
			/////【その他】
			else
			{
				//////フォントデータ７セット(A.10)を実行する
//@ [D001] 2016-06-08 変更(香川)start
//@				font7_str_set(4, 14,str_guide_phase,(uchar)DIS_VERTICAL,DIS_REVERSE,0);
				font7_str_set(4, 14,str_guide_phase,(uchar)DIS_VERTICAL,imag_rev,0);
//@ [D001] 2016-06-08 変更(香川)end
			}
			/////ここで枠をセットする。
//@ [D001] 2016-06-10 追加(香川)start
			///// 【イメージ反転表示の1ビット目がOFF】
			if (imag_rev == 0x00)
			{
				////// Loop 13 start
				for(i = 1; i < 7; i++)
				{
					/////// バッファの112,119ビット目以外をマスク処理
					lcd_image[4][(14<<3)+i] |= 0x80;
					/////// バッファの112,119ビット目以外をマスク処理
					lcd_image[0][(14<<3)+i] |= 0x01;
				}
				////// Loop 13 end
				////// Loop 14 start
				for(i = 0; i < 5; i++)
				{
					/////// バッファの112,119ビット目をFFh
					lcd_image[4-i][(14<<3)] = 0xFF;
					/////// バッファの112,119ビット目をFFh
					lcd_image[4-i][(15<<3)-1] = 0xFF;
				}
				////// Loop 14 end
			}
			///// 【イメージ反転表示の1ビット目がON】
			else
			{
//@ [D001] 2016-06-10 追加(香川)end
				////// Loop 15 start
				for(i = 0; i < 8; i++)
				{
					/////// バッファの119ビット目以外をマスク処理
					lcd_image[4][(14<<3)+i] &= ~0x80;
				}
				////// Loop 15 end
				////// Loop 16 start
				for(i = 0; i < 5; i++)
				{
					/////// バッファの119ビット目以外をマスク処理
					lcd_image[4-i][(15<<3)-1] = 0x00;
				}
				////// Loop 16 end
//@ [D001] 2016-06-10 追加(香川)start
			}
//@ [D001] 2016-06-10 追加(香川)end
		}
	}
	///【ガイドの2ビット目がON】
	if((guide_onoff & 0x04) == 0x04)
	{
//@ [D001] 2016-06-08 追加(香川)start
		imag_rev = (uchar)((measure_guide_status >> 2) & 0x01);
//@ [D001] 2016-06-08 追加(香川)end
		////【横】
		if(lcd_set.lcd1.directin == DIS_SIDE)
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(6, 11,SET_C_VALUE,(uchar)DIS_SIDE,DIS_NORMAL,0);
			/////【バリューデータポインタがNULL】
			if(str_guide_value == NULL)
			{
				//////フォントデータ７セット(A.10)を実行する
//@ [D001] 2016-06-08 変更(香川)start
//@				font7_str_set(7, 11,SET_C_BAR,(uchar)DIS_SIDE,DIS_REVERSE,0);
				font7_str_set(7, 11,SET_C_BAR,(uchar)DIS_SIDE,imag_rev,0);
//@ [D001] 2016-06-08 変更(香川)end
			}
			/////【その他】
			else
			{
				//////フォントデータ７セット(A.10)を実行する
//@ [D001] 2016-06-08 変更(香川)start
//@				font7_str_set(7, 11,str_guide_value,(uchar)DIS_SIDE,DIS_REVERSE,0);
				font7_str_set(7, 11,str_guide_value,(uchar)DIS_SIDE,imag_rev,0);
//@ [D001] 2016-06-08 変更(香川)end
			}
			/////ここで枠をセットする。
//@ [D001] 2016-06-10 追加(香川)start
			///// 【イメージ反転表示の2ビット目がOFF】
			if (imag_rev == 0x00)
			{
				////// バッファ[7][88]をFFh
				lcd_image[7][88] = 0xFF;
				////// Loop 17 start
				for(i = 1; i < 39; i++)
				{
					/////// バッファの88,127ビット目以外をマスク処理
					lcd_image[7][88+i] |= 0x81;
				}
				////// Loop 17 end
				////// バッファ[7][127]をFFh
				lcd_image[7][127] = 0xFF;
			}
			///// 【イメージ反転表示の2ビット目がON】
			else
			{
//@ [D001] 2016-06-10 追加(香川)end
				////// バッファ[7][88]を0クリア
				lcd_image[7][88] = 0x00;
				////// Loop 18 start
				for(i = 1; i < 40; i++)
				{
					/////// バッファの88ビット目以外をマスク処理
					lcd_image[7][88+i] &= ~0x80;
				}
				////// Loop 18 end
//@ [D001] 2016-06-10 追加(香川)start
			}
//@ [D001] 2016-06-10 追加(香川)end
		}
		////【縦方向(左取付)】
		else if(lcd_set.lcd1.directin == DIS_VERTICAL2)
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(7, 13,SET_C_VALUE,(uchar)DIS_VERTICAL,DIS_NORMAL,0);
			/////【アイテムデータポインタがNULL】
			if(str_guide_value == NULL)
			{
				//////フォントデータ７セット(A.10)を実行する
//@ [D001] 2016-06-08 変更(香川)start
//@				font7_str_set(4, 13,SET_C_BAR,(uchar)DIS_VERTICAL,DIS_REVERSE,0);
				font7_str_set(4, 13,SET_C_BAR,(uchar)DIS_VERTICAL,imag_rev,0);
//@ [D001] 2016-06-08 変更(香川)end
			}
			/////【その他】
			else
			{
				//////フォントデータ７セット(A.10)を実行する
//@ [D001] 2016-06-08 変更(香川)start
//@				font7_str_set(4, 13,str_guide_value,(uchar)DIS_VERTICAL,DIS_REVERSE,0);
				font7_str_set(4, 13,str_guide_value,(uchar)DIS_VERTICAL,imag_rev,0);
//@ [D001] 2016-06-08 変更(香川)end
			}
			/////ここで枠をセットする。
//@ [D001] 2016-06-10 追加(香川)start
			///// 【イメージ反転表示の2ビット目がOFF】
			if (imag_rev == 0x00)
			{
				////// Loop 19 start
				for(i = 1; i < 7; i++)
				{
					/////// バッファの104,111ビット目以外をマスク処理
					lcd_image[4][(13<<3)+i] |= 0x80;
					/////// バッファの104,111ビット目以外をマスク処理
					lcd_image[0][(13<<3)+i] |= 0x01;

				}
				////// Loop 19 end
				////// Loop 20 start
				for(i = 0; i < 5; i++)
				{
					/////// バッファの104,111ビット目をFFh
					lcd_image[4-i][(13<<3)] = 0xFF;
					/////// バッファの104,111ビット目をFFh
					lcd_image[4-i][(14<<3)-1] = 0xFF;
				}
				////// Loop 20 end
			}
			///// 【イメージ反転表示の2ビット目がON】
			else
			{
//@ [D001] 2016-06-10 追加(香川)end
				////// Loop 21 start
				for(i = 0; i < 8; i++)
				{
					/////// バッファの111ビット目以外をマスク処理
					lcd_image[4][(13<<3)+i] &= ~0x80;
				}
				////// Loop 21 end
				////// Loop 22 start
				for(i = 0; i < 5; i++)
				{
					/////// バッファを0クリア
					lcd_image[4-i][(14<<3)-1] = 0x00;
				}
				////// Loop 22 end
//@ [D001] 2016-06-10 追加(香川)start
			}
//@ [D001] 2016-06-10 追加(香川)end
		}
		////【縦方向(右取付)】
		else
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(7, 15,SET_C_VALUE,(uchar)DIS_VERTICAL,DIS_NORMAL,0);
			/////【バリューデータポインタがNULL】
			if(str_guide_value == NULL)
			{
				//////フォントデータ７セット(A.10)を実行する
//@ [D001] 2016-06-08 変更(香川)start
//@				font7_str_set(4, 15,SET_C_BAR,(uchar)DIS_VERTICAL,DIS_REVERSE,0);
				font7_str_set(4, 15,SET_C_BAR,(uchar)DIS_VERTICAL,imag_rev,0);
//@ [D001] 2016-06-08 変更(香川)end
			}
			/////【その他】
			else
			{
				//////フォントデータ７セット(A.10)を実行する
//@ [D001] 2016-06-08 変更(香川)start
//@				font7_str_set(4, 15,str_guide_value,(uchar)DIS_VERTICAL,DIS_REVERSE,0);
				font7_str_set(4, 15,str_guide_value,(uchar)DIS_VERTICAL,imag_rev,0);
//@ [D001] 2016-06-08 変更(香川)end
			}
			/////ここで枠をセットする。
//@ [D001] 2016-06-10 追加(香川)start
			///// 【イメージ反転表示の2ビット目がOFF】
			if (imag_rev == 0x00)
			{
				////// Loop 23 start
				for(i = 1; i < 7; i++)
				{
					/////// バッファの120,127ビット目以外をマスク処理
					lcd_image[4][(15<<3)+i] |= 0x80;
					/////// バッファの120,127ビット目以外をマスク処理
					lcd_image[0][(15<<3)+i] |= 0x01;
				}
				////// Loop 23 end
				////// Loop 24 start
				for(i = 0; i < 5; i++)
				{
					/////// バッファの120,127ビット目をFFh
					lcd_image[4-i][(15<<3)] = 0xFF;
					/////// バッファの120,127ビット目をFFh
					lcd_image[4-i][(16<<3)-1] = 0xFF;
				}
				////// Loop 24 end
			}
			///// 【イメージ反転表示の2ビット目がON】
			else
			{
//@ [D001] 2016-06-10 追加(香川)end
				////// Loop 25 start
				for(i = 0; i < 8; i++)
				{
					/////// バッファの127ビット目以外をマスク処理
					lcd_image[4][(15<<3)+i] &= ~0x80;
				}
				////// Loop 25 end
				////// Loop 26 start
				for(i = 0; i < 5; i++)
				{
					/////// バッファの127ビット目以外をマスク処理
					lcd_image[4-i][(16<<3)-1] = 0x00;
				}
				////// Loop 26 end
//@ [D001] 2016-06-10 追加(香川)start
			}
//@ [D001] 2016-06-10 追加(香川)end
		}
	}
}
/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: ガイド表示FSEL用											
	ﾓｼﾞｭｰﾙ番号	: LIB.LCD.3													
	機能 		: ガイド表示共通化。										
	呼出		: void lcd_disp_guide(uchar guide_onoff,					
										const char * str_guide_item, 		
										const char * str_guide_phase,		
										const char * str_guide_value)		
	引数		: guide_onoff(item  ON :0x01 OFF:0x00)						
							 (phase ON :0x02 OFF:0x00)						
							 (value ON :0x04 OFF:0x00)						
				:	* str_guide_item	データポインタ(NULL時は「-」表示)	
				:	* str_guide_phase	データポインタ(NULL時は「-」表示)	
				:	* str_guide_value	データポインタ(NULL時は「-」表示)	
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void lcd_disp_guide_set(
uchar guide_onoff,					//ガイド【OFF:0x00　ON:0x01(item)0x02(phase)0x04(value)】
const uchar * str_guide_item, 		//アイテムデータポインタ(NULL時は「-」表示)
const uchar * str_guide_phase,		//フェイズデータポインタ(NULL時は「-」表示)
const uchar * str_guide_value		//バリューデータポインタ(NULL時は「-」表示)
)
{
	uchar i = 0;					///ローカルデータ：カウンタ

	///【ガイドの0ビット目がON】
	if((guide_onoff & 0x01) == 0x01)
	{
		///【横】
		if(lcd_set.lcd1.directin == DIS_SIDE)
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(5, 1,SET_C_ITEM,(uchar)DIS_SIDE,DIS_NORMAL,0);
			/////【アイテムデータポインタがNULL】
			if(str_guide_item == NULL)
			{
				//////フォントデータ７セット(A.10)を実行する
				font7_str_set(6, 1,SET_C_BAR,(uchar)DIS_SIDE,DIS_REVERSE,0);
			}
			/////【その他】
			else
			{
				//////フォントデータ７セット(A.10)を実行する
				font7_str_set(6, 1,str_guide_item,(uchar)DIS_SIDE,DIS_REVERSE,0);
			}
			/////ここで枠をセットする。
			/////バッファ[6][8]を0クリア
			lcd_image[6][8] = 0x00;
			/////Loop 1 start
			for(i = 1; i < 40; i++)
			{
				//////バッファの7ビット目以外をマスク処理
				lcd_image[6][8+i] &= ~0x80;
			}
			/////Loop 1 end
		}
		////【縦方向(左取付)】
		else if(lcd_set.lcd1.directin == DIS_VERTICAL2)
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(7, 14,SET_C_ITEM,(uchar)DIS_VERTICAL,DIS_NORMAL,0);
			/////【バリューデータポインタがNULL】
			if(str_guide_item == NULL)
			{
				//////フォントデータ７セット(A.10)を実行する
				font7_str_set(4, 14,SET_C_BAR,(uchar)DIS_VERTICAL,DIS_REVERSE,0);
			}
			/////【その他】
			else
			{
				//////フォントデータ７セット(A.10)を実行する
				font7_str_set(4, 14,str_guide_item,(uchar)DIS_VERTICAL,DIS_REVERSE,0);
			}
			/////ここで枠をセットする。
			/////Loop 10 start
			for(i = 0; i < 8; i++)
			{
				//////バッファの7ビット目以外をマスク処理
				lcd_image[4][(14<<3)+i] &= ~0x80;
			}
			/////Loop 10 end
			/////Loop 11 start			
			for(i = 0; i < 5; i++)
			{
				//////バッファの7ビット目以外をマスク処理
				lcd_image[4-i][(15<<3)-1] = 0x00;
			}
			/////Loop 11 end
		}
		///【縦方向(右取付)】
        else
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(7, 12,SET_C_ITEM,(uchar)DIS_VERTICAL,DIS_NORMAL,0);
			/////【アイテムデータポインタがNULL】
			if(str_guide_item == NULL)
			{
				//////フォントデータ７セット(A.10)を実行する
				font7_str_set(4, 12,SET_C_BAR,(uchar)DIS_VERTICAL,DIS_REVERSE,0);
			}
			/////【その他】
			else
			{
				//////フォントデータ７セット(A.10)を実行する
				font7_str_set(4, 12,str_guide_item,(uchar)DIS_VERTICAL,DIS_REVERSE,0);
			}
			/////ここで枠をセットする。
			/////Loop 2 start
			for(i = 0; i < 8; i++)
			{
				//////バッファの7ビット目以外をマスク処理
				lcd_image[4][(12<<3)+i] &= ~0x80;
			}
			/////Loop 2 end
			/////Loop 3 start
			for(i = 0; i < 5; i++)
			{
				//////バッファを0クリア
				lcd_image[4-i][(13<<3)-1] = 0x00;
			}
			/////Loop 3 end
		}

	}
	///【ガイドの1ビット目がON】
	if((guide_onoff & 0x02) == 0x02)
	{
		///【横】
		if(lcd_set.lcd1.directin == DIS_SIDE)
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(5, 6,SET_C_PHASE,(uchar)DIS_SIDE,DIS_NORMAL,0);
			/////【フェイズデータポインタがNULL】
			if(str_guide_phase == NULL)
			{
				//////フォントデータ７セット(A.10)を実行する
				font7_str_set(6, 6,SET_C_BAR,(uchar)DIS_SIDE,DIS_REVERSE,0);
			}
			/////【その他】
			else
			{
				//////フォントデータ７セット(A.10)を実行する
				font7_str_set(6, 6,str_guide_phase,(uchar)DIS_SIDE,DIS_REVERSE,0);
			}
			/////ここで枠をセットする。
			/////バッファ[6][48]を0クリア
			lcd_image[6][48] = 0x00;
			for(i = 1; i < 40; i++)
			{
				//////バッファの7ビット目以外をマスク処理
				lcd_image[6][48+i] &= ~0x80;
			}
		}
		////【縦】
		else
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(7, 13,SET_C_PHASE,(uchar)DIS_VERTICAL,DIS_NORMAL,0);
			/////【フェイズデータポインタがNULL】
			if(str_guide_phase == NULL)
			{
				//////フォントデータ７セット(A.10)を実行する
				font7_str_set(4, 13,SET_C_BAR,(uchar)DIS_VERTICAL,DIS_REVERSE,0);
			}
			/////【その他】
			else
			{
				//////フォントデータ７セット(A.10)を実行する
				font7_str_set(4, 13,str_guide_phase,(uchar)DIS_VERTICAL,DIS_REVERSE,0);
			}
			/////ここで枠をセットする。
			/////Loop 5 start
			for(i = 0; i < 8; i++)
			{
				//////バッファの7ビット目以外をマスク処理
				lcd_image[4][(13<<3)+i] &= ~0x80;
			}
			/////Loop 5 end
			/////Loop 6 start
			for(i = 0; i < 5; i++)
			{
				//////バッファの7ビット目以外をマスク処理
				lcd_image[4-i][(14<<3)-1] = 0x00;
			}
			/////Loop 6 end			
		}
	}
	///【ガイドの2ビット目がON】
	if((guide_onoff & 0x04) == 0x04)
	{
		////【横】
		if(lcd_set.lcd1.directin == DIS_SIDE)
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(5, 11,SET_C_VALUE,(uchar)DIS_SIDE,DIS_NORMAL,0);
			/////【バリューデータポインタがNULL】
			if(str_guide_value == NULL)
			{
				//////フォントデータ７セット(A.10)を実行する
				font7_str_set(6, 11,SET_C_BAR,(uchar)DIS_SIDE,DIS_REVERSE,0);
			}
			/////【その他】
			else
			{
				//////フォントデータ７セット(A.10)を実行する
				font7_str_set(6, 11,str_guide_value,(uchar)DIS_SIDE,DIS_REVERSE,0);
			}
			/////ここで枠をセットする。
			/////バッファ[7][88]を0クリア
			lcd_image[6][88] = 0x00;
			/////Loop 7 start			
			for(i = 1; i < 40; i++)
			{
				//////バッファの7ビット目以外をマスク処理
				lcd_image[6][88+i] &= ~0x80;
			}
			/////Loop 7 end
		}
		////【縦方向(左取付)】
		else if(lcd_set.lcd1.directin == DIS_VERTICAL2)
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(7, 12,SET_C_VALUE,(uchar)DIS_VERTICAL,DIS_NORMAL,0);
			/////【アイテムデータポインタがNULL】
			if(str_guide_value == NULL)
			{
				//////フォントデータ７セット(A.10)を実行する
				font7_str_set(4, 12,SET_C_BAR,(uchar)DIS_VERTICAL,DIS_REVERSE,0);
			}
			/////【その他】
			else
			{
				//////フォントデータ７セット(A.10)を実行する
				font7_str_set(4, 12,str_guide_value,(uchar)DIS_VERTICAL,DIS_REVERSE,0);
			}
			/////ここで枠をセットする。
			/////Loop 12 start
			for(i = 0; i < 8; i++)
			{
				//////バッファの7ビット目以外をマスク処理
				lcd_image[4][(12<<3)+i] &= ~0x80;
			}
			/////Loop 12 end
			/////Loop 13 start
			for(i = 0; i < 5; i++)
			{
				//////バッファを0クリア
				lcd_image[4-i][(13<<3)-1] = 0x00;
			}
			/////Loop 13 end
		}
		////【縦方向(右取付)】
		else
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(7, 14,SET_C_VALUE,(uchar)DIS_VERTICAL,DIS_NORMAL,0);
			/////【バリューデータポインタがNULL】
			if(str_guide_value == NULL)
			{
				//////フォントデータ７セット(A.10)を実行する
				font7_str_set(4, 14,SET_C_BAR,(uchar)DIS_VERTICAL,DIS_REVERSE,0);
			}
			/////【その他】
			else
			{
				//////フォントデータ７セット(A.10)を実行する
				font7_str_set(4, 14,str_guide_value,(uchar)DIS_VERTICAL,DIS_REVERSE,0);
			}
			/////ここで枠をセットする。
			/////Loop 8 start
			for(i = 0; i < 8; i++)
			{
				//////バッファの7ビット目以外をマスク処理
				lcd_image[4][(14<<3)+i] &= ~0x80;
			}
			/////Loop 8 end
			/////Loop 9 start			
			for(i = 0; i < 5; i++)
			{
				//////バッファの7ビット目以外をマスク処理
				lcd_image[4-i][(15<<3)-1] = 0x00;
			}
		}
	}
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 設定メニュータイトル表示									
	ﾓｼﾞｭｰﾙ番号	: LIB.LCD.4													
	機能 		: 設定メニュー表示共通化。									
	呼出		: void lcd_disp_set_menu_title( uchar title_onoff,			
												const uchar * str_title1, 	
												const uchar * str_title2 ,	
												const uchar * str_title3)	
	引数		: title_onoff	(タイトル1  ON :0x01 OFF:0x00)				
								(タイトル2  ON :0x02 OFF:0x00)				
								(タイトル3  ON :0x04 OFF:0x00)				
				:	* str_title1	データポインタ							
				:	* str_title2	データポインタ							
				:	* str_title3	データポインタ							
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void lcd_disp_set_menu_title(
uchar title_onoff,						//ガイド【OFF:0x00　ON:0x01(ﾀｲﾄﾙ1)0x02(ﾀｲﾄﾙ2)0x04(ﾀｲﾄﾙ3)】
const uchar * str_title1, 				//タイトル1データポインタ
const uchar * str_title2 ,				//タイトル2データポインタ
const uchar * str_title3				//タイトル3データポインタ
)
{
	uchar i = 0;						///ローカルデータ：カウンタ

	///【ガイドの0ビット目がON かつ タイトルがNULL以外】
	if(((title_onoff & 0x01) == 0x01) && (str_title1 != NULL) )
	{
		////【横】
		if(lcd_set.lcd1.directin == DIS_SIDE)
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(0, 0,str_title1,(uchar)DIS_SIDE,DIS_REVERSE,0);
			/////ここで枠をセットする。
			/////バッファ[0][0]を0クリア
			lcd_image[0][0] = 0x00;
			/////Loop 1 start
			for(i = 1; i < 40; i++)
			{
				//////バッファの7ビット目以外をマスク処理
				lcd_image[0][i] &= ~0x80;
			}
			/////Loop 1 end
		}
		////【縦】
		else
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(7, 0, str_title1,(uchar)DIS_VERTICAL,DIS_REVERSE,0);
			/////ここで枠をセットする。
			/////Loop 2 start
			for(i = 0; i < 8; i++)
			{
				//////バッファの7ビット目以外をマスク処理
				lcd_image[7][i] &= ~0x80;
			}
			/////Loop 2 end
			/////Loop 3 start
			for(i = 0; i < 5; i++)
			{
				//////バッファを0クリア
				lcd_image[7-i][(1<<3)-1] = 0x00;
			}
			/////Loop 3 end
		}
	}
	///【ガイドの1ビット目がON かつ タイトル2がNULL以外】
	if(((title_onoff & 0x02) == 0x02) && (str_title2 != NULL))
	{
		////【横】
		if(lcd_set.lcd1.directin == DIS_SIDE)
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(0, 5,str_title2,(uchar)DIS_SIDE,DIS_REVERSE,0);
			/////ここで枠をセットする。
			/////バッファ[0][40]を0クリア
			lcd_image[0][40] = 0x00;
			/////Loop 4 start
			for(i = 1; i < 40; i++)
			{
				//////バッファの7ビット目以外をマスク処理
				lcd_image[0][40+i] &= ~0x80;
			}
			/////Loop 4 end
		}
		////【縦】
		else
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(6, 1,str_title2,(uchar)DIS_VERTICAL,DIS_REVERSE,0);
			/////ここで枠をセットする。
			/////Loop 5 start
			for(i = 0; i < 8; i++)
			{
				//////バッファの7ビット目以外をマスク処理
				lcd_image[6][(1<<3)+i] &= ~0x80;
			}
			/////Loop 5 end
			/////Loop 6 start			
			for(i = 0; i < 5; i++)
			{
				//////バッファを0クリア
				lcd_image[6-i][(2<<3)-1] = 0x00;
			}
			/////Loop 6 end			
		}
	}
	///【ガイドの2ビット目がON かつ タイトル3がNULL以外】
	if(((title_onoff & 0x04) == 0x04) && (str_title3 != NULL) )
	{
		////【横】
		if(lcd_set.lcd1.directin == DIS_SIDE)
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(0, 10,str_title3,(uchar)DIS_SIDE,DIS_REVERSE,0);
			/////ここで枠をセットする。
			/////バッファ[0][80]を0クリア
			lcd_image[0][80] = 0x00;
			/////Loop 7 start
			for(i = 1; i < 40; i++)
			{
				//////バッファの7ビット目以外をマスク処理
				lcd_image[0][80+i] &= ~0x80;
			}
			/////Loop 7 end
		}
		/////【縦】
		else
		{// LCD表示方向：縦方向
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(5, 2,str_title3,(uchar)DIS_VERTICAL,DIS_REVERSE,0);
			/////ここで枠をセットする。
			/////Loop 8 start
			for(i = 0; i < 8; i++)
			{
				//////バッファの7ビット目以外をマスク処理
				lcd_image[5][(2<<3)+i] &= ~0x80;
			}
			/////Loop 8 end
			/////Loop 9 start			
			for(i = 0; i < 5; i++)
			{
				//////バッファを0クリア
				lcd_image[5-i][(3<<3)-1] = 0x00;
			}
			/////Loop 9 end				
		}
	}	
}
/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 設定メニュー表示											
	ﾓｼﾞｭｰﾙ番号	: LIB.LCD.5													
	機能 		: 設定メニュー表示を行う。									
	呼出		: void lcd_disp_set_menu(									
	引数		: page		ページ											
				: colblk	カラムブロック									
				: **str		表示文字列(配列ポインタ)						
				: max_cnt	メニュー項目数(配列数)							
				: fpos		フォーカス位置									
				: directin	表示方向										
 				: opt		オプション表示									
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void lcd_disp_set_menu(
uchar page, 					//ページ
uchar colblk, 					//カラムブロック
const uchar **str, 				//表示文字列(配列ポインタ)
uchar max_cnt, 					//メニュー項目数(配列数)
uchar fpos, 					//フォーカス位置	
uchar directin,					//表示方向	
uchar opt						//オプション表示
)
{
	uchar cnt = 0;					///ローカルデータ：カウンタ(初期値：0)
	uchar rev_flg = DIS_NORMAL;		///ローカルデータ：反転表示(初期値：通常)
	uchar len = 0;					///ローカルデータ：データ長(初期値：0)
	
//@[-11] 2014-11-04 追加(壬生) start
	///【オプションで選択矢印を付ける】
	if((opt&LCD_MENU_OPT_UPDOWNGRF) == LCD_MENU_OPT_UPDOWNGRF)
	{
//@[-11] 2014-11-04 追加(壬生) end
		////【LCD表示方向：横方向】
		if(directin == DIS_SIDE)
		{
			/////半角データ横方向セット(A.1.2)を実行する
//@ [D011] 2016-07-01 変更(香川) start
//@			han_dat_sideset(page, colblk, ',',DIS_NORMAL);
			han_dat_sideset(page, colblk, UP_ARROW, DIS_NORMAL);
//@ [D011] 2016-07-01 変更(香川) end
			/////半角データ横方向セット(A.1.2)を実行する
//@ [D011] 2016-07-01 変更(香川) start
//@			han_dat_sideset(page+(max_cnt-1), colblk, '@',DIS_NORMAL);
			han_dat_sideset(page+(max_cnt-1), colblk, DOWN_ARROW, DIS_NORMAL);
//@ [D011] 2016-07-01 変更(香川) end
			/////カラムブロックをインクリメント
			colblk++;
		}
		////【LCD表示方向：縦方向】
		else
		{
			/////半角データ横方向セット(A.1.2)を実行する
//@ [D011] 2016-07-01 変更(香川) start
//@			han_dat_verticalset(page, colblk, '>',DIS_NORMAL);
			han_dat_verticalset(page, colblk, UP_ARROW, DIS_NORMAL);
//@ [D011] 2016-07-01 変更(香川) end
			/////半角データ横方向セット(A.1.2)を実行する
//@ [D011] 2016-07-01 変更(香川) start
//@			han_dat_verticalset(page, colblk+(max_cnt-1), '<',DIS_NORMAL);
			han_dat_verticalset(page, colblk+(max_cnt-1), DOWN_ARROW, DIS_NORMAL);
//@ [D011] 2016-07-01 変更(香川) end
			/////ページをデクリメント
			page--;
		}
//@[-11] 2014-11-04 追加(壬生) start
	}
	///その他
	else
	{
		////【LCD表示方向：横方向】
		if(directin == DIS_SIDE)
		{
			/////カラムブロックをインクリメント
			colblk++;
		}
		else
		{
			/////ページをデクリメント
			page--;
		}
	}
//@[-11] 2014-11-04 追加(壬生) end

	///リストセットする。
	///Loop 1 start
	for( ; cnt < max_cnt; cnt++)
	{
		////【フォーカス位置がカウンタと同じ】
		if(fpos == cnt)
		{
			/////反転表示
			rev_flg = DIS_REVERSE;
		}
		////【その他】
		else
		{	
			/////通常表示
			rev_flg = DIS_NORMAL;
		}
		////リスト項目の表示
//@[A106] 2015-01-14 変更(三並) start
//@		////半角文字列セット(A.1)を実行する	
//@		han_str_set(page, colblk,str[cnt],(uchar)directin,rev_flg);
		////【オプションでFONT7指定の場合】
		if( (opt&LCD_MENU_OPT_FONT7) == LCD_MENU_OPT_FONT7)
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(page, colblk, str[cnt],lcd_set.lcd1.directin,rev_flg,0);
		}
		////【その他】
		else
		{
			/////半角文字列セット(A.1)を実行する
			han_str_set(page, colblk,str[cnt],(uchar)directin,rev_flg);
		}
//@[A106] 2015-01-14 変更(三並) end
		////文字列長に文字列の長さを格納
		len = strlen((char *)str[cnt]);
//@[-11] 2014-11-04 追加(壬生) start
		////【オプションで次ページ矢印を付ける】
		if((opt&LCD_MENU_OPT_NEXT_PAGEGRF) == LCD_MENU_OPT_NEXT_PAGEGRF)
		{
//@[-11] 2014-11-04 追加(壬生) end
			/////【LCD表示方向：横方向】
			if(directin == DIS_SIDE)
			{
				//////【文字の最後は右矢印セット】
//@[A106] 2015-01-14 変更(三並) start
//@				/////半角データ横方向セット(A.1.2)を実行する
//@				han_dat_sideset(page, colblk+len, '*',DIS_NORMAL);
				//////【オプションでFONT7指定の場合】
				if( (opt & LCD_MENU_OPT_FONT7) == LCD_MENU_OPT_FONT7)
				{
					///////半角データ横方向セット(A.1.2)を実行する
					han_dat_sideset(page, (colblk+((len+1)/2)), '*',DIS_NORMAL);
				}
				////【その他】
				else
				{
					///////半角データ横方向セット(A.1.2)を実行する
					han_dat_sideset(page, colblk+len, '*',DIS_NORMAL);
				}
//@[A106] 2015-01-14 変更(三並) end
				//////ページをインクリメント
				page++;
			}
			/////【LCD表示方向：縦方向】
			else
			{
				//////【文字の最後は右矢印セット】
//@[A106] 2015-01-14 変更(三並) start
//@				//////半角データ横方向セット(A.1.2)を実行する
//@				han_dat_verticalset(page-len, colblk, '*',DIS_NORMAL);
				//////【オプションでFONT7指定の場合】
				if( (opt & LCD_MENU_OPT_FONT7) == LCD_MENU_OPT_FONT7)
				{
					///////半角データ横方向セット(A.1.2)を実行する
					han_dat_verticalset((page-((len+1)/2)), colblk, '*',DIS_NORMAL);
				}
				//////【その他】
				else
				{
					///////半角データ横方向セット(A.1.2)を実行する
					han_dat_verticalset(page-len, colblk, '*',DIS_NORMAL);
				}
//@[A106] 2015-01-14 変更(三並) end
				//////カラムブロックをインクリメント
				colblk++;
			}
//@[-11] 2014-11-04 追加(壬生) start
		}
		else
		{
			/////【LCD表示方向：横方向】
			if(directin == DIS_SIDE)
			{
				/////ページをインクリメント
				page++;
			}
			/////【LCD表示方向：縦方向】
			else
			{
				/////カラムブロックをインクリメント
				colblk++;
			}
		}
//@[-11] 2014-11-04 追加(壬生) end
	}
	///Loop 1 end
}
/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: リターン表示												
	ﾓｼﾞｭｰﾙ番号	: LIB.LCD.6													
	機能 		: リターン表示共通化。										
	呼出		: void lcd_disp_return(void)								
	引数		: なし														
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void lcd_disp_return(void)
{
	///【横】
	if(lcd_set.lcd1.directin == DIS_SIDE)
	{
		//// 半角文字列セット(A.1)を実行する
		han_str_set(7, 11 ,SET_C_RETURN, lcd_set.lcd1.directin,DIS_NORMAL);
	}
	///【縦】
	else
	{
		//// 半角文字列セット(A.1)を実行する
		han_str_set(4, 15 ,SET_C_RETURN, lcd_set.lcd1.directin,DIS_NORMAL);
	}
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 計測表示パターン１										
	ﾓｼﾞｭｰﾙ番号	: LIB.LCD.7													
	機能 		: 計測表示パターン(１項目表示)								
	呼出し		: void  lcd_disp_measure_set(uchar *dmt, const uchar *unit  
						long *measure, uchar db_pos, TIME_DATA *occur)		
	引数		: dmt			デマンド時限文字列							
				: unit			単位表示文字列								
				: measure		表示用計測値(表示個数分の配列)				
				: db_pos		小数点位置(表示個数分の配列)				
				: occur			発生時刻									
	戻り値		: なし														
	備考		: 点滅時は、measureをNULLとすることで、計測表示が行われない	
****************************************************************************/
void lcd_disp_measure_set(
uchar *dmt, 					//デマンド時限文字列
const uchar *unit, 				//単位表示文字列
long *measure, 					//表示用計測値(表示個数分の配列)	
uchar db_pos, 					//小数点位置(表示個数分の配列)
TIME_DATA *occur				//発生時刻
)
{
	uchar len = 0;				///ローカルデータ：文字長(初期値：0)
	
	///【横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////【デマンド時限がNULL以外】
		if(dmt != NULL)
		{
			/////文字列セット(Z.100)を実行する
			str_set( 0, 1, dmt, HANC, lcd_set.lcd1.directin,DIS_NORMAL);
			/////min表示(フォント5 の code 10が「min」となる)
			///// 特殊"min"
			/////文字列セット(Z.100)を実行する
			str_set(0, 7, SYMBOL_MIN, SYMBOL, lcd_set.lcd1.directin, DIS_NORMAL);	
		}
		////【単位表示がNULL以外】
		if(unit != NULL)
		{
			/////文字列長に文字列の長さを格納
			len = strlen((char *)unit);
			/////文字列セット(Z.100)を実行する
			str_set( 0, (16 - len), unit, HANC, lcd_set.lcd1.directin,DIS_NORMAL);
		}
//@[-11] 2014-10-25 追加(三並) start
		////【その他】
		else
		{
			/////文字列セット(Z.100)を実行する
			str_set( 0, 11, "[---]", HANC, lcd_set.lcd1.directin,DIS_NORMAL);
			///// フォント4セット(A.8)
//@[-11] 2014-12-18 変更(三並) start
//@			font4_str_set(2, 3, "------", DIS_SIDE, DIS_NORMAL);	
			font4_str_set(2, 2, "-------", DIS_SIDE, DIS_NORMAL);	
//@[-11] 2014-12-18 変更(三並) end
		}
//@[-11] 2014-10-25 追加(三並) end
		////【計測値表示がNULL以外】
		if( measure != NULL)
		{
			/////数値表示(ページ)に2を格納
			num_setd.page		= 2;
//@[-11] 2014-12-18 変更(三並) start
//@			/////数値表示(カラムブロック)に3を格納
//@			num_setd.colblk		= 3;
			/////数値表示(カラムブロック)に2を格納
			num_setd.colblk		= 2;
//@[-11] 2014-12-18 変更(三並) end
			/////数値表示(値)に表示用計測値を格納
			num_setd.val		= *measure;
			/////数値表示(小数点)に小数点位置を格納
			num_setd.db			= db_pos;
			/////【表示用計測値が0以上】
			if (num_setd.val >= 0)
			{
//@[-11] 2014-12-18 変更(三並) start
//@				//////数値表示(表示桁数)に6-小数点位置を格納
//@				num_setd.len		= 6-db_pos;
				///////数値表示(表示桁数)に7-小数点位置を格納
				num_setd.len		= 7-db_pos;
//@[-11] 2014-12-18 変更(三並) end
			}
			/////【表示用計測値が0未満】
			else
			{
//@[-11] 2014-12-18 変更(三並) start
//@				//////数値表示(表示桁数)に5-小数点位置を格納
//@				num_setd.len		= 5-db_pos;
				//////数値表示(表示桁数)に6-小数点位置を格納
				num_setd.len		= 6-db_pos;
//@[-11] 2014-12-18 変更(三並) end
			}
			/////数値表示(文字種)にFONT4を格納
			num_setd.chrtype	= FONT4;
			/////数値表示(セット方向)に横方向を格納
			num_setd.pos		= lcd_set.lcd1.directin;
			/////数値表示(反転表示)に通常表示を格納
			num_setd.image		= DIS_NORMAL;
			/////数値表示(ｾﾞﾛｻﾌﾟﾚｽ)にONを格納
			num_setd.atr		= ON;
			/////数値セット(Z.101)を実行する	
			num_set( &num_setd );
		}
		////【発生時刻表示がNULL以外】
		if( occur != NULL )
		{
			///// 年月日表示 (Z.102)を実行する
			lcd_disp_Date (5, 1, *occur, HANC, lcd_set.lcd1.directin, DIS_NORMAL);
			///// 時刻表示 (Z.103)を実行する
			lcd_disp_time (5, 10, *occur, HANC, lcd_set.lcd1.directin, DIS_NORMAL);
		}
	}
	///【縦】
	else
	{
		////【デマンド時限表示がNULL以外】
		if(dmt != NULL)
		{
			/////文字列セット(Z.100)を実行する
			str_set( 7, 1, dmt, HANC, lcd_set.lcd1.directin,DIS_NORMAL);
			///// 特殊"min"
			/////min表示(フォント5 の code 10が「min」となる)
			str_set(1, 1, SYMBOL_MIN, SYMBOL, lcd_set.lcd1.directin, DIS_NORMAL);
		}
		////【単位表示がNULL以外】
		if(unit != NULL)
		{
			/////文字列長に文字列の長さを格納
			len = strlen((char *)unit);
			/////文字列セット(Z.100)を実行する
			str_set( len-1, 0, unit, HANC, lcd_set.lcd1.directin,DIS_NORMAL);
		}
//@[-11] 2014-10-25 追加(三並) start
		////【その他】
		else
		{
			/////文字列セット(Z.100)を実行する
			str_set( 4, 0, "[---]", HANC,lcd_set.lcd1.directin,DIS_NORMAL);
			///// 細身半角文字列セット(A.3)を実行する
//@[-11] 2014-12-18 変更(三並) start
//@			slimhan_str_set(6, 4, "------", lcd_set.lcd1.directin, DIS_NORMAL);		
			slimhan_str_set(6, 4, "-------", lcd_set.lcd1.directin, DIS_NORMAL);		
//@[-11] 2014-12-18 変更(三並) end
		}
//@[-11] 2014-10-25 追加(三並) end
		////【計測値表示がNULL以外】
		if( measure != NULL)
		{
			/////数値表示(ページ)に6を格納
			num_setd.page		= 6;
			/////数値表示(カラムブロック)に4を格納
			num_setd.colblk		= 4;
			/////数値表示(値)に表示用計測値を格納
			num_setd.val		= *measure;
			/////数値表示(小数点)に小数点位置を格納	
			num_setd.db			= db_pos;
			/////【表示用計測値が0以上】
			if (num_setd.val >= 0)
			{
//@[-11] 2014-12-18 変更(三並) start
//@				//////数値表示(表示桁数)に6-小数点位置を格納
//@				num_setd.len		= 6-db_pos;
				//////数値表示(表示桁数)に7-小数点位置を格納
				num_setd.len		= 7-db_pos;
//@[-11] 2014-12-18 変更(三並) end
			}
			/////【表示用計測値が0未満】
			else
			{
//@[-11] 2014-12-18 変更(三並) start
//@				//////数値表示(表示桁数)に5-小数点位置を格納
//@				num_setd.len		= 5-db_pos;
				//////数値表示(表示桁数)に6-小数点位置を格納
				num_setd.len		= 6-db_pos;
//@[-11] 2014-12-18 変更(三並) end
			}
			/////数値表示(文字種)にSLIMHANCを格納
			num_setd.chrtype	= SLIMHANC;
			/////数値表示(セット方向)に縦方向を格納
			num_setd.pos		= lcd_set.lcd1.directin;
			/////数値表示(反転表示)に通常表示を格納
			num_setd.image		= DIS_NORMAL;
			/////数値表示(ｾﾞﾛｻﾌﾟﾚｽ)にONを格納
			num_setd.atr		= ON;
			/////数値セット(Z.101)を実行する
			num_set( &num_setd );
		}
		////【発生時刻表示がNULL以外】
		if( occur != NULL )
		{
			///// 年月日表示 (Z.102)を実行する
			lcd_disp_Date (7, 8, *occur, HANC, lcd_set.lcd1.directin, DIS_NORMAL);
			///// 時刻表示 (Z.103)を実行する
			lcd_disp_time (4, 9, *occur, HANC, lcd_set.lcd1.directin, DIS_NORMAL);
		}

	}
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 計測表示パターン２										
	ﾓｼﾞｭｰﾙ番号	: LIB.LCD.8													
	機能 		: 計測表示パターン(ALL)										
	呼出し		: void lcd_disp_measure_all_set(uchar *dmt,const uchar *unit
							uchar phase, long **measure, 					
							uchar *db_pos, uchar max_cnt)					
	引数		: dmt			デマンド時限文字列							
				: unit			単位表示文字列								
				: phase			phaseNo(1～3 1:電流							
											 2：電圧(1-2～3-1)				
											 3：電圧(1-N～3-N)				
				: measure		表示用計測値(表示個数分の配列)				
				: db_pos		小数点位置(表示個数分の配列)				
				: max_cnt		表示個数									
	戻り値		: なし														
	備考		: 点滅時は、measureをNULLとすることで、計測表示が行われない	
****************************************************************************/
void lcd_disp_measure_all_set(
uchar *dmt, 					//デマンド時限文字列
const uchar *unit,				//単位表示文字列 
uchar phase, 					//フェイズ【1:電流　2：電圧(1-2～3-1)　3：電圧(1-N～3-N)】
long **measure, 				//表示用計測値(表示個数分の配列)
uchar *db_pos, 					//小数点位置(表示個数分の配列)
uchar max_cnt					//表示個数
)
{
	uchar len = 0;				///ローカルデータ：文字列長(初期値：0)
	uchar i = 0;				///ローカルデータ：カウンタi(初期値：0)
	uchar j = 0;				///ローカルデータ：カウンタj(初期値：0)
	uchar page,col;				///ローカルデータ：ページ、カラムブロック
	
	///【横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////【デマンド時限がNULL以外】
		if(dmt != NULL)
		{
			/////文字列セット(Z.100)を実行する
			str_set( 0, 1, dmt, HANC, lcd_set.lcd1.directin,DIS_NORMAL);
			/////min表示(フォント5 の code 10が「min」となる)
			/////文字列セット(Z.100)を実行する
			str_set(0, 7, SYMBOL_MIN, SYMBOL, lcd_set.lcd1.directin, DIS_NORMAL);
		}
		////【単位表示がNULL以外】
		if(unit != NULL)
		{
			/////文字列長に文字列の長さを格納
			len = strlen((char *)unit);
			/////文字列セット(Z.100)を実行する
			str_set( 0, (16 - len), unit, HANC, lcd_set.lcd1.directin,DIS_NORMAL);
		}
		////計測値表示
		////Loop 1 start
		for( i = 0; i < max_cnt ; i++ )
		{
			/////【フェイズが電流】
			if(phase == 1)
			{
				///////フォントデータ７セット(A.10)を実行する
//@ [-11] 2014-11-12 変更(三並) start
//@				font7_str_set(postbl_H[i][0], postbl_H[i][1], phase_str[i],lcd_set.lcd1.directin,DIS_NORMAL,0);
				font7_str_set(postbl_H[i][0], postbl_H[i][1]-1, phase_str[i],lcd_set.lcd1.directin,DIS_NORMAL,1);
//@ [-11] 2014-11-12 変更(三並) end
			}
			/////【フェイズが電圧1-2～3-1】
			else if(phase == 2)
			{
				////// 特殊"1-2 2-3 3-1"
//@ [-11] 2014-11-12 変更(三並) start
//@				/////文字列セット(Z.100)を実行する
//@				str_set( postbl_H[i][0], postbl_H[i][1], phase_V[i], SYMBOL, lcd_set.lcd1.directin, DIS_NORMAL);	
				/////フォントデータ７セット(A.10)を実行する
				font7_str_set(postbl_H[i][0], postbl_H[i][1]-1, phase_V[i],lcd_set.lcd1.directin,DIS_NORMAL,1);
//@ [-11] 2014-11-12 変更(三並) end
			}
//@[-11] 2014-10-25 追加(三並) start
			/////【フェイズが電圧1-N～3-N】
			else if(phase == 3)
			{
				////// 特殊"1-N 2-N 3-N"
//@ [-11] 2014-11-12 変更(三並) start
//@				/////文字列セット(Z.100)を実行する
//@				str_set( postbl_H[i][0], postbl_H[i][1], phase_V[i+3], SYMBOL, lcd_set.lcd1.directin, DIS_NORMAL);	
				/////フォントデータ７セット(A.10)を実行する
				font7_str_set(postbl_H[i][0], postbl_H[i][1]-1, phase_V[i+3],lcd_set.lcd1.directin,DIS_NORMAL,1);
//@ [-11] 2014-11-12 変更(三並) end
			}
//@[-11] 2014-10-25 追加(三並) end
			/////【表示用計測値がNULL以外】
			if( measure[i] != NULL)
			{
				//////数値部分の設定
				//////数値表示(ページ)に表示開始列を格納
				num_setd.page		= postbl_H[i][0];
				//////数値表示(カラムブロック)に表示開始行を格納
				num_setd.colblk		= postbl_H[i][1]+1;
				//////数値表示(値)に表示用計測値を格納
				num_setd.val		= *measure[i];
				//////数値表示(小数点)に小数点位置を格納
				num_setd.db			= db_pos[i];
				//////【表示用計測値が0以上】
				if (num_setd.val >= 0)
				{
					///////数値表示(表示桁数)に5-小数点位置を格納
					num_setd.len		= 5-db_pos[i];
				}
				//////【表示用計測値が0未満】
				else
				{
					///////数値表示(表示桁数)に4-小数点位置を格納
					num_setd.len		= 4-db_pos[i];
				}
				//////数値表示(文字種)にFONT6を格納
				num_setd.chrtype	= FONT6;
				//////数値表示(セット方向)に横方向を格納
				num_setd.pos		= lcd_set.lcd1.directin;
				//////数値表示(反転表示)に通常表示を格納
				num_setd.image		= DIS_NORMAL;
				//////数値表示(ｾﾞﾛｻﾌﾟﾚｽ)にONを格納
				num_setd.atr		= ON;
				//////数値セット(Z.101)を実行する
				num_set( &num_setd );
			}
			/////ページに表示開始列を代入
			page = postbl_H[i][0]+1;
			/////カラムブロックに表示開始行を代入
//@ [-11] 2014-11-12 変更(三並) start
//@			col = ((postbl_H[i][1]<<3));
			col = ((postbl_H[i][1]<<3))-4;
//@ [-11] 2014-11-12 変更(三並) end
			/////枠をセットする。
			/////Loop 2 start
//@ [-11] 2014-11-12 変更(三並) start
//@			for(j = 0; j < 48; j++)
			for(j = 0; j < 52; j++)
//@ [-11] 2014-11-12 変更(三並) end
			{
				//////バッファの7ビット目以外をマスク処理
				lcd_image[page][(col+j)] |= 0x80;
            }
            /////Loop 2 end
            //////バッファに0xFFを代入
//@ [-11] 2014-11-12 変更(三並) start
//@			lcd_image[page][(col+48)] = 0xFF;
			lcd_image[page][(col+52)] = 0xFF;
//@ [-11] 2014-11-12 変更(三並) end
			//////バッファに0xFEを代入
//@ [-11] 2014-11-12 変更(三並) start
//@			lcd_image[page-1][(col+48)] = 0xFE;
			lcd_image[page-1][(col+52)] = 0xFE;
//@ [-11] 2014-11-12 変更(三並) end
		}
		////Loop 1 end
	}
	///【縦】
	else
	{
		////【デマンド時限表示がNULL以外】
		if(dmt != NULL)
		{
			/////文字列セット(Z.100)を実行する
			str_set( 7, 1, dmt, HANC, lcd_set.lcd1.directin,DIS_NORMAL);
			/////min表示(フォント5 の code 10が「min」となる)
			/////文字列セット(Z.100)を実行する
			str_set(1, 1, SYMBOL_MIN, SYMBOL, lcd_set.lcd1.directin, DIS_NORMAL);
		}
		////【単位表示がNULL以外】
		if(unit != NULL)
		{
			/////文字列長に文字列の長さを格納
			len = strlen((char *)unit);
			/////文字列セット(Z.100)を実行する
			str_set( len-1, 0, unit, HANC, lcd_set.lcd1.directin,DIS_NORMAL);
		}
		
		/////計測値表示
		/////Loop 3 start
		for( i = 0; i < max_cnt ; i++ )
		{
			/////【フェイズが電流】
			if(phase == 1)
			{
				///////フォントデータ７セット(A.10)を実行する
//@ [-11] 2014-11-12 変更(三並) start
//@				font7_str_set(postbl_V[i][0], postbl_V[i][1], phase_str[i],lcd_set.lcd1.directin,DIS_NORMAL,0);
				font7_str_set(postbl_V[i][0]+1, postbl_V[i][1], phase_str[i],lcd_set.lcd1.directin,DIS_NORMAL,1);
//@ [-11] 2014-11-12 変更(三並) end
			}
			/////【フェイズが電圧1-2～3-1】
			else if(phase == 2)
			{
//@ [-11] 2014-11-12 変更(三並) start
//@				/////文字列セット(Z.100)を実行する
//@				str_set( postbl_V[i][0], postbl_V[i][1], phase_V[i], SYMBOL, lcd_set.lcd1.directin, DIS_NORMAL);
				/////フォントデータ７セット(A.10)を実行する
				font7_str_set(postbl_V[i][0]+1, postbl_V[i][1], phase_V[i],lcd_set.lcd1.directin,DIS_NORMAL,1);
//@ [-11] 2014-11-12 変更(三並) end
			}
//@[-11] 2014-10-25 追加(三並) start
			/////【フェイズが電圧1-N～3-N】
			else if(phase == 3)
			{//電圧1-N～3-N
//@ [-11] 2014-11-12 変更(三並) start
//@				/////文字列セット(Z.100)を実行する
//@				str_set( postbl_V[i][0], postbl_V[i][1], phase_V[i+3], SYMBOL, lcd_set.lcd1.directin, DIS_NORMAL);
				/////フォントデータ７セット(A.10)を実行する
				font7_str_set(postbl_V[i][0]+1, postbl_V[i][1], phase_V[i+3],lcd_set.lcd1.directin,DIS_NORMAL,1);
//@ [-11] 2014-11-12 変更(三並) end
			}
//@[-11] 2014-10-25 追加(三並) end
			/////【表示用計測値がNULL以外】
			if( measure[i] != NULL)
			{
				//////数値部分の設定
				//////数値表示(ページ)に表示開始列を格納
				num_setd.page		= postbl_V[i][0]-1;
				//////数値表示(カラムブロック)に表示開始行を格納
				num_setd.colblk		= postbl_V[i][1];
				//////数値表示(値)に表示用計測値を格納
				num_setd.val		= *measure[i];
				//////数値表示(小数点)に小数点位置を格納
				num_setd.db			= db_pos[i];
				//////【表示用計測値が0以上】
				if (num_setd.val >= 0)
				{
					///////数値表示(表示桁数)に5-小数点位置を格納
					num_setd.len		= 5-db_pos[i];
				}
				//////【表示用計測値が0未満】
				else
				{
					///////数値表示(表示桁数)に4-小数点位置を格納
					num_setd.len		= 4-db_pos[i];
				}
				//////数値表示(文字種)にFONT6を格納
				num_setd.chrtype	= FONT6;
				//////数値表示(セット方向)に横方向を格納
				num_setd.pos		= lcd_set.lcd1.directin;
				//////数値表示(反転表示)に通常表示を格納
				num_setd.image		= DIS_NORMAL;
				//////数値表示(ｾﾞﾛｻﾌﾟﾚｽ)にONを格納
				num_setd.atr		= ON;
				//////数値セット(Z.101)を実行する
				num_set( &num_setd );
			}
			/////ページに表示開始列を代入
			page = postbl_V[i][0];
			/////カラムブロックに表示開始行を代入
			col = ((postbl_V[i][1]+2)<<3)-1;
			/////枠をセットする。
			/////Loop 4 start
			for(j = 0; j < 6; j++)
			{
				//////バッファを全ビット立てる
				lcd_image[page-j][col] |= 0xFF;
			}
//@ [-11] 2014-11-12 追加(三並) start
			/////バッファを4ドット立てる
			lcd_image[page+1][col] |= 0x0F;
//@ [-11] 2014-11-12 追加(三並) end
			/////Loop 4 end
			/////ページに表示開始列を代入
			page = postbl_V[i][0]-6;
			/////カラムブロックに表示開始行を代入
			col = ((postbl_V[i][1])<<3)+1;
			/////Loop 5 start
			for(j = 0; j < 15; j++)
			{
				//////バッファの7ビット目以外をマスク処理
				lcd_image[page][col+j] |= 0x80;
			}
			/////Loop 5 end
		}
		////Loop 3 end
	}
}
/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 計測表示パターン3											
	ﾓｼﾞｭｰﾙ番号	: LIB.LCD.9													
	機能 		: 計測表示パターン(FREE)									
	呼出し		: void lcd_disp_measure_free_set(uchar item,				
					uchar phase,uchar value,uchar dmt,						
					uchar *unit,long *measure, uchar db_pos,				
					TIME_DATA *occur uchar setpos							
	引数		: item			itemNo(0～12)								
				: phase			phaseNo(0～11)								
				: value			valueNo(0～33)								
				: dmt			デマンド有無(力率時は2or3にてLEAD LAG表示)	
				: unit			単位表示文字列								
				: measure		表示用計測値								
				: db_pos		小数点位置									
				: occur			発生時刻									
				: setpos		表示位置(0～1)								
	戻り値		: なし														
	備考		: 点滅時は、measureをNULLとすることで、計測表示が行われない	
****************************************************************************/
void lcd_disp_measure_free_set(
uchar item,					//itemNo(0～12)
uchar phase,				//phaseNo(0～11)	
uchar value,				//valueNo(0～33)
uchar dmt, 					//デマンド有無(力率時は2or3にてLEAD LAG表示)
const uchar *unit, 			//単位表示文字列
long *measure, 				//表示用計測値
uchar db_pos,				//小数点位置
TIME_DATA *occur,			//発生時刻
uchar setpos				//表示位置(0～1)
)
{
	uchar len = 0;				///ローカルデータ：文字列長(初期値:0)
	uchar j = 0;				///ローカルデータ：カウンタ(初期値:0)
	uchar col_offset = 0;		///ローカルデータ：カラムオフセット(初期値:0)
	uchar str_buff[9];			///ローカルデータ：バッファ
	const uchar *dmchr = get_dspData_DM_free();		///ローカルデータ：デマンド時限

	///開始位置はオフセット値を用いる
	///【横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		////【表示位置が1】
		if(setpos == 1)
		{
			/////カラムオフセットが8
			col_offset = 8;
		}
		////【ITEMが13未満】
		if(item<13)
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(1, col_offset, item_str_free[item],DIS_SIDE,DIS_NORMAL,1);
		}
		////【13以上】
		else
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(1, col_offset, item_str_free[12],DIS_SIDE,DIS_NORMAL,1);
		}
		////【PHASEが12未満】
		if(phase<12)
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(1, (3+col_offset), phase_str_free[phase],DIS_SIDE,DIS_NORMAL,0);
		}
		////【PHASEが12以上】
		else
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(1, (3+col_offset), phase_str_free[11],DIS_SIDE,DIS_NORMAL,0);
		}
//@ [D038] 2016-07-26 変更(三並)start
//@		////【VALUEが未満】
//@		if(value<33)
		////【VALUE が 最大数-1(「---」表示)未満】
		if( value < (LCD_FREE_VALUE_MAX-1))
//@ [D038] 2016-07-26 変更(三並)end
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(1, (5+col_offset), value_str_free[value],DIS_SIDE,DIS_NORMAL,0);
		}
		////【VALUEが最大数-1(「---」表示)以上の場合】
		else
		{
			/////フォントデータ７セット(A.10)を実行する
//@ [D038] 2016-07-26 変更(三並)start
//@			font7_str_set(1, (5+col_offset), value_str_free[32],DIS_SIDE,DIS_NORMAL,0);
			//「---」表示固定にする。
			font7_str_set(1, (5+col_offset), value_str_free[(LCD_FREE_VALUE_MAX-1)],DIS_SIDE,DIS_NORMAL,0);
//@ [D038] 2016-07-26 変更(三並)end
		}

		////【デマンド有無が1】
		if(dmt == 1)
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(2, (1+col_offset), dmchr,DIS_SIDE,DIS_NORMAL,1);
		}
		////【その他】
		else
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(2, (1+col_offset),"--min",DIS_SIDE,DIS_NORMAL,1);
		}
		////【単位表示文字列がNULL以外】
//@[-11] 2014-10-25 追加(三並) start
		if(unit != NULL)
		{
			/////文字列長に文字列の長さを格納
			len = strlen((char *)unit);
			/////【文字列長が奇数の場合】
			if((len & 0x01) )
			{
				//////フォントデータ７セット(A.10)を実行する
				font7_str_set( 2, ((7+col_offset) - (len/2)), unit, DIS_SIDE,DIS_NORMAL,(len & 0x01));
			}
			/////その他
			else
			{
				//////フォントデータ７セット(A.10)を実行する
				font7_str_set( 2, ((8+col_offset) - (len/2)), unit, DIS_SIDE,DIS_NORMAL, (len & 0x01));
			}
			/////【計測値がNULL以外】
			if( measure != NULL)
			{
				//////数値部分の設定
				//////数値表示(ページ)に3を格納
				num_setd.page		= 3;
				//////数値表示(カラムブロック)に(1 + カラムオフセット)を格納
				num_setd.colblk		= (1+col_offset);
				//////数値表示(値)に表示用計測値を格納
				num_setd.val		= *measure;
				//////数値表示(小数点)に小数点位置を格納
				num_setd.db			= db_pos;
				//////【表示用計測値が0以上】
				if (num_setd.val >= 0)
				{
//@[-11] 2014-12-18 変更(三並) start
//@					///////数値表示(表示桁数)に6-小数点位置を格納
//@					num_setd.len		= 6-db_pos;
					///////数値表示(表示桁数)に7-小数点位置を格納
					num_setd.len		= 7-db_pos;
//@[-11] 2014-12-18 変更(三並) end
				}
				//////【表示用計測値が0未満】
				else
				{
//@[-11] 2014-12-18 変更(三並) start
//@					///////数値表示(表示桁数)に(5-小数点位置)を格納
//@					num_setd.len		= 5-db_pos;
					///////数値表示(表示桁数)に6-小数点位置を格納
					num_setd.len		= 6-db_pos;
//@[-11] 2014-12-18 変更(三並) end
				}
				//////数値表示(文字種)にFONT6を格納
				num_setd.chrtype	= FONT6;
				//////数値表示(セット方向)に横方向を格納
				num_setd.pos		= DIS_SIDE;
				//////数値表示(反転表示)に通常表示を格納
				num_setd.image		= DIS_NORMAL;
				//////数値表示(ｾﾞﾛｻﾌﾟﾚｽ)にONを格納
				num_setd.atr		= ON;
				//////数値セット(Z.101)を実行する
				num_set( &num_setd );
			}
		}
		////【その他】
		else
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set( 2, (4+col_offset), " [-----]", DIS_SIDE,DIS_NORMAL,0);
			///// フォント6セット(A.9)
//@[-11] 2014-12-18 変更(三並) start
//@			font6_str_set(3, (1+col_offset), "------", DIS_SIDE, DIS_NORMAL);
			font6_str_set(3, (1+col_offset), "-------", DIS_SIDE, DIS_NORMAL);
//@[-11] 2014-12-18 変更(三並) end
		}
//@[-11] 2014-10-25 追加(三並) end
		////【発生時刻がNULL以外】
		if( occur != NULL )
		{
			///// イメージバッファクリア
			memset(str_buff, 0, sizeof(str_buff));	
			///// 年月日データ取得
			sprintf((char *)str_buff,"%02x/%02x/%02x",occur->year,occur->mon,occur->day);
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(5, (1+col_offset), str_buff,DIS_SIDE,DIS_NORMAL,0);
			///// イメージバッファクリア
			memset(str_buff, 0, sizeof(str_buff));	
			///// 時刻データ取得
			sprintf((char *)str_buff," %02x:%02x",occur->hour,occur->min);

			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(5, (5+col_offset), str_buff,DIS_SIDE,DIS_NORMAL,0);
		}
		////【その他】
		else
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(5, (1+col_offset), "--/--/-- --:--",DIS_SIDE,DIS_NORMAL,0);
		}

//@[-11] 2014-10-25 追加(三並) start
		////【力率の場合】
		if(item == 7)
		{
			/////デマンド時限を間借りして表示する。
			/////LEAD/LAG 表示追加
			/////【デマンド有無が3】
			if (dmt == 3)
			{
				//////フォントデータ７セット(A.10)を実行する
				font7_str_set(3, (1+col_offset), "LEAD", lcd_set.lcd1.directin, DIS_NORMAL,0);			// 半角"LEAD"		
			}
			/////【デマンド有無が4】
			else if (dmt == 4)
			{
				//////フォントデータ７セット(A.10)を実行する
				font7_str_set(3, (1+col_offset), "LAG", lcd_set.lcd1.directin, DIS_NORMAL,0);			// 半角"LAG"			
			}
			/////【その他】
			else
			{
				////// 無処理
			}
		}
//@[-11] 2014-10-25 追加(三並) end
		////【表示位置が1】
		if(setpos == 1)
		{
			/////枠をセットして終了
			/////Loop 1 start
			for(j = 0; j < 5; j++)
			{
				//////ｲﾒｰｼﾞﾊﾞｯﾌｧの0～7ビットすべてを立てる
				lcd_image[1+j][64] |= 0xFF;
	        }
	        /////Loop 1 end
	        /////Loop 2 start
			for(j = 0; j < 128; j++)
			{
				//////ｲﾒｰｼﾞﾊﾞｯﾌｧの7ビット目を立てる
				lcd_image[2][j] |= 0x80;
			}
			/////Loop 2 end
		}
	}
	///【縦】
	else
	{
		////【表示位置が1】
		if(setpos == 1)
		{
			/////カラムオフセットが6
			col_offset = 6;
		}
		////【ITEMが13未満】
		if(item<13)
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(7, (2+col_offset), item_str_free[item],lcd_set.lcd1.directin,DIS_NORMAL,1);
		}
		////【13以上】
		else
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(7, (2+col_offset), item_str_free[12],lcd_set.lcd1.directin,DIS_NORMAL,1);
		}
		////【PHASEが12未満】
		if(phase<12)
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(4, (2+col_offset), phase_str_free[phase],lcd_set.lcd1.directin,DIS_NORMAL,0);
		}
		////【PHASEが12以上】
		else
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(4, (2+col_offset), phase_str_free[11],lcd_set.lcd1.directin,DIS_NORMAL,0);
		}
//@ [D038] 2016-07-26 変更(三並)start
//@		////【VALUEが33未満】
//@		if(value<33)
		////【VALUE が 最大数-1(「---」表示)未満】
		if( value < (LCD_FREE_VALUE_MAX-1))
//@ [D038] 2016-07-26 変更(三並)end
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(2, (2+col_offset), value_str_free[value],lcd_set.lcd1.directin,DIS_NORMAL,0);
		}
		////【VALUEが最大数-1(「---」表示)以上の場合】
		else
		{
			/////フォントデータ７セット(A.10)を実行する
//@ [D038] 2016-07-26 変更(三並)start
//@			font7_str_set(2, (2+col_offset), value_str_free[32],lcd_set.lcd1.directin,DIS_NORMAL,0);
			//「---」表示固定にする。
			font7_str_set(2, (2+col_offset), value_str_free[(LCD_FREE_VALUE_MAX-1)],lcd_set.lcd1.directin,DIS_NORMAL,0);
//@ [D038] 2016-07-26 変更(三並)end
		}
		
		////【デマンド有無が1】
		if(dmt == 1)
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(6, (3+col_offset), dmchr,lcd_set.lcd1.directin,DIS_NORMAL,1);
		}
		////【その他】
		else
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(6, (3+col_offset),"--min",lcd_set.lcd1.directin,DIS_NORMAL,1);
		}
		////【単位表示文字列がNULL以外】
//@[-11] 2014-10-25 追加(三並) start
		if(unit != NULL)
		{
			/////文字列長に文字列の長さを格納
			len = strlen((char *)unit);
			/////【文字列長が奇数の場合】
			if((len & 0x01) )
			{
				//////フォントデータ７セット(A.10)を実行する
				font7_str_set( ((len/2)), (3+col_offset), unit, lcd_set.lcd1.directin,DIS_NORMAL,(len & 0x01));
			}
			else
			{
				//////フォントデータ７セット(A.10)を実行する
				font7_str_set( ((len/2)-1), (3+col_offset), unit, lcd_set.lcd1.directin,DIS_NORMAL,(len & 0x01));
			}
			//計測値表示
			if( measure != NULL)
			{
				//////数値部分の設定
				//////数値表示(ページ)に6を格納
				num_setd.page		= 6;
				//////数値表示(カラムブロック)に(4 + カラムオフセット)を格納
				num_setd.colblk		= (4+col_offset);
				//////数値表示(値)に表示用計測値を格納
				num_setd.val		= *measure;
				//////数値表示(小数点)に小数点位置を格納
				num_setd.db			= db_pos;
				//////【表示用計測値が0以上】
				if (num_setd.val >= 0)
				{
//@[-11] 2014-12-18 変更(三並) start
//@					///////数値表示(表示桁数)に6-小数点位置を格納
//@					num_setd.len		= 6-db_pos;
					///////数値表示(表示桁数)に7-小数点位置を格納
					num_setd.len		= 7-db_pos;
//@[-11] 2014-12-18 変更(三並) end
				}
				//////【表示用計測値が0未満】
				else
				{
//@[-11] 2014-12-18 変更(三並) start
//@					///////数値表示(表示桁数)に(5-小数点位置)を格納
//@					num_setd.len		= 5-db_pos;
					///////数値表示(表示桁数)に6-小数点位置を格納
					num_setd.len		= 6-db_pos;
//@[-11] 2014-12-18 変更(三並) end
				}
				//////数値表示(文字種)にFONT6を格納
				num_setd.chrtype	= FONT6;
				//////数値表示(セット方向)に縦方向を格納
				num_setd.pos		= lcd_set.lcd1.directin;
				//////数値表示(反転表示)に通常表示を格納
				num_setd.image		= DIS_NORMAL;
				//////数値表示(ｾﾞﾛｻﾌﾟﾚｽ)にONを格納
				num_setd.atr		= ON;
				//////数値セット(Z.101)を実行する
				num_set( &num_setd );
			}
		}
		////【その他】
		else
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set( 3, (3+col_offset), " [-----]", lcd_set.lcd1.directin,DIS_NORMAL,0);
			///// フォント6セット(A.9)
//@[-11] 2014-12-18 変更(三並) start
//@			font6_str_set(6, (4+col_offset), "------", lcd_set.lcd1.directin, DIS_NORMAL);		
			font6_str_set(6, (4+col_offset), "-------", lcd_set.lcd1.directin, DIS_NORMAL);		
//@[-11] 2014-12-18 変更(三並) end
		}
//@[-11] 2014-10-25 追加(三並) end

		////【発生時刻がNULL以外】
		if( occur != NULL )
		{
			///// イメージバッファクリア
			memset(str_buff, 0, sizeof(str_buff));
			///// 年月日データ取得
			sprintf((char *)str_buff,"%02x/%02x/%02x",occur->year,occur->mon,occur->day);
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(6, (6+col_offset), str_buff,lcd_set.lcd1.directin,DIS_NORMAL,0);
			///// イメージバッファクリア
			memset(str_buff, 0, sizeof(str_buff));
			///// 時刻データ取得
			sprintf((char *)str_buff," %02x:%02x",occur->hour,occur->min);
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(2, (6+col_offset), str_buff,lcd_set.lcd1.directin,DIS_NORMAL,0);
		}
		////【その他】
		else
		{
			/////フォントデータ７セット(A.10)を実行する
			font7_str_set(6, (6+col_offset), "--/--/-- --:--",lcd_set.lcd1.directin,DIS_NORMAL,0);
		}
		////【力率の場合】
		if(item == 7)
		{
			/////デマンド時限を間借りして表示する。
			/////LEAD/LAG 表示追加
			/////【デマンド有無が3】
			if (dmt == 3)
			{
				//////フォントデータ７セット(A.10)を実行する
				font7_str_set(6, (4+col_offset), "LEAD", lcd_set.lcd1.directin, DIS_NORMAL,0);			// 半角"LEAD"
			}
			/////【デマンド有無が4】
			else if (dmt == 4)
			{
				//////フォントデータ７セット(A.10)を実行する
				font7_str_set(6, (4+col_offset), "LAG", lcd_set.lcd1.directin, DIS_NORMAL,0);			// 半角"LAG"
			}
			/////【その他】
			else
			{
				////// 無処理
			}
		}
		////【発生位置が1】
		if(setpos == 1)
		{
			/////枠をセットして終了
			/////Loop 3 start
			for(j = 0; j < 8; j++)
			{
				//////ｲﾒｰｼﾞﾊﾞｯﾌｧの0～7ビットすべてを立てる
				lcd_image[7-j][56] |= 0xFF;
	        }
	        /////Loop 3 end
		}
	}
}
/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: インジケータ調整表示画面									
	ﾓｼﾞｭｰﾙ番号	: LIB.LCD.10												
	機能 		: インジケータ調整画面を表示する							
	呼出		: void lcd_indicator_disp(uchar maxcnt,uchar fpos)			
	引数		: maxcnt		インジケータの個数							
				: fpos			フォーカス位置								
	戻り値		: なし														
	備考		: maxcnt、5or7に対応										
****************************************************************************/
void lcd_indicator_disp(
uchar maxcnt,					//インジケータの個数
uchar fpos						//フォーカス位置
)
{
	uchar s_page = 0;			///ローカルデータ：インジケータページ
	uchar s_col = 0;			///ローカルデータ：インジケータカラム
	uchar i,j,cnt;				///ローカルデータ：カウンタi、カウンタj、カウンタcnt
	
	///【インジケータの数が7】
	if(maxcnt == 7)
	{
		////【横】
		if (lcd_set.lcd1.directin == SET_LCD_CORSS)
		{
			/////インジケータページ：1行目
			s_page = 1;
			/////インジケータカラム：0列目
			s_col = 0;
		}
		////【縦】
		else
		{
			/////インジケータページ：7行目
			s_page = 7;
			/////インジケータカラム：4列目
			s_col = 4;
		}
	}
	///【インジケータの数が5】
	else
	{
		////【横】
		if (lcd_set.lcd1.directin == SET_LCD_CORSS)
		{
			/////インジケータページ：2行目
			s_page = 2;
			/////インジケータカラム：0列目
			s_col = 0;
		}
		////【縦】
		else
		{
			/////インジケータページ：7行目
			s_page = 7;
			/////インジケータカラム：4列目
			s_col = 4;
		}
	}
	///【横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		//// 半角データ横方向セット(A.1.2)
//@ [D011] 2016-07-01 変更(香川) start
//@		han_dat_sideset(s_page, s_col, ',',DIS_NORMAL);
		han_dat_sideset(s_page, s_col, UP_ARROW, DIS_NORMAL);
//@ [D011] 2016-07-01 変更(香川) end
		//// 半角データ横方向セット(A.1.2)
		han_dat_sideset(s_page, s_col+5, '+',DIS_NORMAL);
		//// 半角データ横方向セット(A.1.2)
//@ [D011] 2016-07-01 変更(香川) start
//@		han_dat_sideset(s_page+(maxcnt-1), s_col, '@',DIS_NORMAL);
		han_dat_sideset(s_page+(maxcnt-1), s_col, DOWN_ARROW, DIS_NORMAL);
//@ [D011] 2016-07-01 変更(香川) end
		//// 半角データ横方向セット(A.1.2)
		han_dat_sideset(s_page+(maxcnt-1), s_col+5, '-',DIS_NORMAL);

		////アイテム数のループ(pageも含む)
		////Loop 1 start
		for(cnt = 0; cnt<maxcnt; cnt++)
		{
			/////インジケータを黒塗り
			lcd_image[s_page+cnt][((s_col+1)<<3)] |= 0x7E;
			
			/////Loop 2 start
			for(j = 1; j<31;j++)
			{
				//////【cntがフォーカス位置と同じ】
				if(cnt == fpos)
				{
					///////フォーカス位置を黒塗り
					lcd_image[s_page+cnt][((s_col+1)<<3)+j] |= 0x7E;
				}
				/////【その他】
				else
				{
					//////インジケータを白塗り
					lcd_image[s_page+cnt][((s_col+1)<<3)+j] |= 0x42;
				}
			}
			/////Loop 2 end
			/////インジケータを黒塗り
			lcd_image[s_page+cnt][((s_col+1)<<3)+31] |= 0x7E;
		}
	}
	///【縦】
	else
	{
		//// 半角データ縦方向セット(A.1.1)を実行する
//@ [D011] 2016-07-01 変更(香川) start
//@		han_dat_verticalset(s_page, s_col, '>',DIS_NORMAL);
		han_dat_verticalset(s_page, s_col, UP_ARROW, DIS_NORMAL);
//@ [D011] 2016-07-01 変更(香川) end
		//// 半角データ縦方向セット(A.1.1)を実行する
		han_dat_verticalset((s_page-5), s_col, '+',DIS_NORMAL);
		//// 半角データ縦方向セット(A.1.1)を実行する
//@ [D011] 2016-07-01 変更(香川) start
//@		han_dat_verticalset(s_page, s_col+(maxcnt-1), '<',DIS_NORMAL);
		han_dat_verticalset(s_page, s_col+(maxcnt-1), DOWN_ARROW, DIS_NORMAL);
//@ [D011] 2016-07-01 変更(香川) end
		//// 半角データ縦方向セット(A.1.1)を実行する
		han_dat_verticalset((s_page-5), s_col+(maxcnt-1), '-',DIS_NORMAL);

		////Loop 3 start
		for(cnt = 0; cnt<maxcnt; cnt++)
		{
			/////Loop 4 start
			for(j = 1; j<5;j++)
			{
				//////Loop 5 start
				for(i = 1; i<8;i++)
				{
					///////【カウンタjが1】
					if( j == 1)
					{
						////////【カウンタiが 1より大きい かつ 7未満】
						if((i > 1) && (i < 7))
						{
							/////////【カウンタcntがフォーカス位置】
							if( cnt == fpos)
							{
								//////////フォーカス位置黒塗り
								lcd_image[s_page-j][((s_col+cnt)<<3)+i]=0x7F;
							}
							/////////【その他】
							else
							{
								//////////空白＋最初のライン黒塗り
								lcd_image[s_page-j][((s_col+cnt)<<3)+i]=0x40;
							}
						}
						////////【その他】
						else
						{
							/////////最初と最後のライン分黒塗り
							lcd_image[s_page-j][((s_col+cnt)<<3)+i]=0x7F;
						}
						
					}
					///////【カウンタjが4】
					else if( j == 4)
					{
						////////【カウンタiが 1より大きい かつ 7未満】
						if((i > 1) && (i < 7))
						{
							/////////【カウンタcntがフォーカス位置】
							if( cnt == fpos)
							{
								//////////フォーカス位置黒塗り
								lcd_image[s_page-j][((s_col+cnt)<<3)+i]=0xFE;
							}
							/////////【その他】
							else
							{
								//////////空白＋最後のライン黒塗り
								lcd_image[s_page-j][((s_col+cnt)<<3)+i]=0x02;
							}
						}
						////////【その他】
						else
						{
							//////////最初と最後のライン分黒塗り
							lcd_image[s_page-j][((s_col+cnt)<<3)+i]=0xFE;
						}
						
					}
					///////【中2文字分】
					else
					{
						////////【カウンタiが 1より大きい かつ 7未満】
						if((i > 1) && (i < 7))
						{
							/////////【カウンタcntがフォーカス位置】
							if( cnt == fpos)
							{
								//////////フォーカス位置黒塗り
								lcd_image[s_page-j][((s_col+cnt)<<3)+i]=0xFF;
							}
							////////【その他】
							else
							{
								//////////空白
								lcd_image[s_page-j][((s_col+cnt)<<3)+i]=0x00;
							}
						}
						////////【その他】
						else
						{
							//////////最初と最後のライン分黒塗り
							lcd_image[s_page-j][((s_col+cnt)<<3)+i]=0xFF;
						}
					}
					
				}
				//////Loop 5 end
			}
			/////Loop 4 end
		}
		////Loop 3 end
	}
}
/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: LcdTestメニュー表示画面									
	ﾓｼﾞｭｰﾙ番号	: A.11														
	機能 		: LcdTestメニューを表示する									
	呼出		: void lcd_test_menu(void)									
	引数		: なし														
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void lcd_test_menu(void)
{
	uchar i = 0;					///ローカルデータ：カウンタ(初期値:0)

	///【縦】
	if( lcd_set.lcd1.directin != DIS_SIDE )
	{
		//// タイトル(全角)のセット
		//// 全角文字列セット(A.2)を実行する
		zen_str_set(7, 0 , "Ｌ", DIS_VERTICAL,DIS_NORMAL);
		// タイトル(半角)のセット
		//// 半角文字列セット(A.1)を実行する
		han_str_set(5, 1 , "CD", DIS_VERTICAL,DIS_NORMAL);
		// タイトル(全角)のセット
		//// 全角文字列セット(A.2)を実行する
		zen_str_set(7, 2 , "Ｔ", DIS_VERTICAL,DIS_NORMAL);
		// タイトル(半角)のセット
		//// 半角文字列セット(A.1)を実行する
		han_str_set(5, 3 , "EST", DIS_VERTICAL,DIS_NORMAL);
		////Loop 1 start
		for(i = 0;i<6;i++)
		{
			/////【カウンタi が 5】
			if( i == lcd_test_menu_pos)
			{
				//////文字列セット(Z.100)を実行する
				str_set(4, (5+i),lcd_test_menu_str[i], HANC, DIS_VERTICAL, DIS_REVERSE);
			}
			/////【その他】
			else
			{
				//////文字列セット(Z.100)を実行する
				str_set(4, (5+i),lcd_test_menu_str[i], HANC, DIS_VERTICAL, DIS_NORMAL);
			}
		}
		////Loop 1 end
	}
	///【横】
	else
	{
		//// タイトル(全角)のセット
		//// 全角文字列セット(A.2)を実行する
		zen_str_set(0, 0 , "Ｌ", DIS_SIDE,DIS_NORMAL);		
		// タイトル(半角)のセット
		//// 半角文字列セット(A.1)を実行する
		han_str_set(1, 2 , "CD", DIS_SIDE,DIS_NORMAL);		
		// タイトル(全角)のセット
		//// 全角文字列セット(A.2)を実行する
		zen_str_set(0, 5 , "Ｔ", DIS_SIDE,DIS_NORMAL);		
		// タイトル(半角)のセット
		//// 半角文字列セット(A.1)を実行する
		han_str_set(1, 7 , "EST", DIS_SIDE,DIS_NORMAL);		
		////Loop 2 start
		for(i = 0;i<6;i++)
		{
			/////【カウンタi が メニュー位置と同じ】
			if( i == lcd_test_menu_pos)
			{
				//////文字列セット(Z.100)を実行する
				str_set((2+i), 11,lcd_test_menu_str[i], HANC, DIS_SIDE, DIS_REVERSE);
			}
			/////【その他】
			else
			{
				//////文字列セット(Z.100)を実行する
				str_set((2+i), 11,lcd_test_menu_str[i], HANC, DIS_SIDE, DIS_NORMAL);
			}
		}
		////Loop 2 end
	}

	///【スイッチ押下チェック】
	switch(sw_data)
	{
		//// 確定ボタン
		case SW_ENTER:	
			/////【メニュー位置が5】
			if(lcd_test_menu_pos == 5)
			{
				//////LCD表示パターンを表示パターンなしとする
				test_inf.lcd_disp_pattern = LCD_DISP_PATTERN_NON;
			}
			/////【その他】
			else
			{
				//////LCD表示パターンを(パターン1 + メニュー位置)とする
				test_inf.lcd_disp_pattern = LCD_DISP_PATTERN_1+lcd_test_menu_pos;
			}
			break;
		//// メニューボタン
		case SW_MENU:	
			/////LCD表示パターンを表示パターンなしとする
			test_inf.lcd_disp_pattern = LCD_DISP_PATTERN_NON;
			break;
		//// 上ボタン
		case SW_UP:	
			/////【メニュー位置が0より大きい】
			if( lcd_test_menu_pos > 0)
			{
				//////メニュー位置をデクリメント
				lcd_test_menu_pos--;
			}
			break;
		//// 下ボタン
		case SW_DOWN:	
			/////【メニュー位置が5未満】
			if( lcd_test_menu_pos < 5)
			{
				//////メニュー位置をインクリメント
				lcd_test_menu_pos++;
			}
			break;
		////その他
		default:
			/////無処理
			break;
	}
	///スイッチデータを0クリア
    sw_data = 0;
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: LCDテスト表示処理											
	ﾓｼﾞｭｰﾙ番号	: LIB.LCD.11												
	機能 		: LCD表示テストの指示に従い、LCD表示パターンを表示する		
	呼出し		: uchar test_lcd_dsp(void)									
	引数		: なし														
	戻り値		: 非表示(OFF)／表示中(ON)									
	備考		: なし														
****************************************************************************/
uchar test_lcd_dsp(void)
{
	uchar	cnt;				/// ローカルデータ：カウンタ
	uchar	image;				/// ローカルデータ：イメージ反転表示(0:通常表示,1:反転表示)
	///【LCD表示パターンがパターン1表示】
	if (test_inf.lcd_disp_pattern == LCD_DISP_PATTERN_1)
	{
		//// パターン１表示 
		image = DIS_NORMAL;
	}
	///【LCD表示パターンがパターン2表示】
	else if (test_inf.lcd_disp_pattern == LCD_DISP_PATTERN_2)
	{
		//// パターン２表示 
		image = DIS_REVERSE;
	}
	///【LCD表示パターンがパターン3表示】
	else if (test_inf.lcd_disp_pattern == LCD_DISP_PATTERN_3)
	{
		////全黒表示
		image = DIS_REVERSE;
	}
	///【LCD表示パターンがパターン4表示】
	else if (test_inf.lcd_disp_pattern == LCD_DISP_PATTERN_4)
	{	
		////全白表示、バックライト白
		image = DIS_NORMAL;
		//////// 白色バックライト点灯
		LIB_BackLed(ON,COLOR_WHT);				//////// バックライトLED処理の実行			<Z.x>
	}
	///【LCD表示パターンがパターン5表示】
	else if (test_inf.lcd_disp_pattern == LCD_DISP_PATTERN_5)
	{
		////全白表示、バックライト赤
		image = DIS_NORMAL;
	}
	///【LCD表示パターンがメニュー表示】
	else if (test_inf.lcd_disp_pattern == LCD_DISP_MENU)
	{
		////LCDテスト表示処理(LIB.LCD.11)を実行する
		lcd_test_menu();
		////表示中を返す
		////return(ON)
		return (ON);
	}
	///【その他】
	else
	{
		//// 上記以外であれば非表示を返す
		////return(OFF)
		return (OFF);
	}
	///【横】
	if (lcd_set.lcd1.directin == SET_LCD_CORSS)
	{
		///【LCD表示パターンがパターン3以下】
		if( test_inf.lcd_disp_pattern < LCD_DISP_PATTERN_3)
		{
			//// 千鳥文字列のセット
			////Loop 1 start
			for (cnt = 0; cnt < TEST_LCD_LOW_SIDE; cnt++)
			{
				//////文字列セット(Z.100)を実行する
				str_set(cnt,  0, (const uchar *)TEST_LCD_STR_SIDE,
						HANC, lcd_set.lcd1.directin, image);
			}
			////Loop 1 end
		}
		///【その他】
		else
		{
			//// 全スペース文字列のセット
			////Loop 2 start
			for (cnt = 0; cnt < TEST_LCD_LOW_SIDE; cnt++)
			{
				//////文字列セット(Z.100)を実行する
				str_set(cnt,  0, (const uchar *)TEST_LCD_WHITE_SIDE,
						HANC, lcd_set.lcd1.directin, image);
			}
			////Loop 2 end
		}
	}
	///【縦】
	else
	{
		///【LCD表示パターンがパターン3以下】
		if( test_inf.lcd_disp_pattern < LCD_DISP_PATTERN_3)
		{
			//// 千鳥文字列のセット
			////Loop 3 start
			for (cnt = 0; cnt < TEST_LCD_LOW_VERTICAL; cnt++)
			{
				//////文字列セット(Z.100)を実行する
				str_set(7,  cnt, (const uchar *)TEST_LCD_STR_VERTICAL,
						HANC, lcd_set.lcd1.directin, image);
			////Loop 3 end
			}
		}
		///【その他】
		else
		{
			//// 全スペース文字列のセット
			////Loop 4 start
			for (cnt = 0; cnt < TEST_LCD_LOW_VERTICAL; cnt++)
			{
				//////文字列セット(Z.100)を実行する
				str_set(7,  cnt, (const uchar *)TEST_LCD_WHITE_VERTICAL,
						HANC, lcd_set.lcd1.directin, image);
			////Loop 4 end
			}
			
		}
	}
	///【スイッチがエンターを押下】
	if( sw_data == SW_MENU )
	{
		////LCD表示パターンをメニュー表示とする
		test_inf.lcd_disp_pattern = LCD_DISP_MENU;
		///// 白色LED輝度変更要求フラグ ON
		dispcnt.backled_w_req_flg = ON;
	}
	///スイッチデータを0クリア
    sw_data = 0;
	/// 表示中を返す
	///return(ON)
	return (ON);
}
/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: LCDテストモード移行判定									
	ﾓｼﾞｭｰﾙ番号	: LIB.LCD.12												
	機能 		: 電源投入時にLCDテストモード移行判定を行う。				
	呼出し		: void lcd_testmode_chk(void)								
	引数		: なし														
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void lcd_testmode_chk(void)
{
	ushort switch_chk;			///ローカルデータ： スイッチ検出

	//// スイッチ検出処理(LIB.SW.2)を実行する
	switch_chk = LIB_detect_switch();
	////【スイッチ検出がITEM,PHASE,VALUE同時押下の場合】
	if(switch_chk == (SWPOS_HW_ITEM|SWPOS_HW_PHASE|SWPOS_HW_VALUE))
	{
		/////LCD表示パターンをメニュー表示に設定する。
		test_inf.lcd_disp_pattern = LCD_DISP_MENU;
	}
}
//@[-10] 2014-09-30 追加(三並) end

//@[B010] 2015-02-18 壬生(追加) start
/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: ＬＣＤ初期化(Unicorn用)									
	ﾓｼﾞｭｰﾙ番号	: Z.109.1													
	機能 		: LCDドライバーの初期化処理を行う。(Unicorn用)				
	呼出		: void lcd_init_ci(void)									
	引数		: なし														
	戻り値		: なし														
	備考		: なし 														
****************************************************************************/
void lcd_init_ci(void)
{
	/// LCDドライバ、リセット解除
	/// P3.4(/RES)＝LOW(RESETはmin：1ns巾でOK)
	P3OUT &= (uchar)(LCD_RES^0xff);	
	/// P3.4(/RES)＝HIGH
	P3OUT |= LCD_RES;
	
	/// 1ms待ち
	/// ソフトウェアウェイト(A.6)を実行する
	wait(1);
	
	/// 表示設定
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_DISOFF);
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_INVERSION_DISOFF);
	
	/// 表示方向設定(ADC/SHL選択)
	/// 表示方向設定値処理(Z.113)
	lcd_directn((uchar)lcd_set.lcd1.directin);
	
	/// LCDバイアスセット(BIAS＝１)：コマンド(Ａ３ｈ)
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_BIAS);
	
	/// レギュレータレジスタ選択(5.5)：コマンド(２５ｈ)
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_R_B_CI);
	
	/// リファレンスボルテージ選択モード選択：コマンド(８１ｈ)
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_RVM);
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_RVOL_B_CI);
	
	/// 昇圧比選択
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_HBM);
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_HBVOL);
	
	/// ボルテージコンバータON(VC＝１)：コマンド(２Ｃｈ)
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_PWR1_ON);
	
	/// ボルテージコンバータ安定待ち(1msウェイト)
	/// ソフトウェアウェイト(A.6)を実行する
	wait(1);
	
	/// ボルテージレギュレータON(VR＝１)：コマンド(２Ｅｈ)
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_PWR2_ON);
	
	/// ボルテージレギュレータ安定待ち(1msウェイト)
	/// ソフトウェアウェイト(A.6)を実行する
	wait(1);
	
	/// ボルテージフォロワON(VF＝１)：コマンド(２Ｆｈ)
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_PWR3_ON);
	
	/// OTP制御
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_OTP1);
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_OTP2);
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_OTP3);
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_OTP4);
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_OTP5);
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: ＬＣＤ初期化(日本精機用)									
	ﾓｼﾞｭｰﾙ番号	: Z.109.2													
	機能 		: LCDドライバーの初期化処理を行う。(日本精機用)				
	呼出		: void lcd_init_ns(void)									
	引数		: なし														
	戻り値		: なし														
	備考		: なし 														
****************************************************************************/
void lcd_init_ns(void)
{
	/// LCDドライバ、リセット解除
	/// P3.4(/RES)＝LOW(RESETはmin：1ns巾でOK)
	P3OUT &= (uchar)(LCD_RES^0xff);	
	/// P3.4(/RES)＝HIGH
	P3OUT |= LCD_RES;
	
	/// 1ms待ち
	/// ソフトウェアウェイト(A.6)を実行する
	wait(1);
	
	/// 表示設定
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_DISOFF);
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_INVERSION_DISOFF);
	
	/// 表示方向設定(ADC/SHL選択)
	/// 表示方向設定値処理(Z.113)
	lcd_directn((uchar)lcd_set.lcd1.directin);
	
	/// LCDバイアスセット(BIAS＝１)：コマンド(Ａ３ｈ)
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_BIAS);
	
	/// レギュレータレジスタ選択(5.5)：コマンド(２７ｈ)
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_R_B_NS);
	
	/// リファレンスボルテージ選択モード選択：コマンド(８１ｈ)
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_RVM);
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_RVOL_B_NS);
	
	/// 昇圧比選択
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_HBM);
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_HBVOL);
	
	/// ボルテージコンバータON(VC＝１)：コマンド(２Ｃｈ)
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_PWR1_ON);
	
	/// ボルテージコンバータ安定待ち(1msウェイト)
	/// ソフトウェアウェイト(A.6)を実行する
	wait(1);
	
	/// ボルテージレギュレータON(VR＝１)：コマンド(２Ｅｈ)
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_PWR2_ON);
	
	/// ボルテージレギュレータ安定待ち(1msウェイト)
	/// ソフトウェアウェイト(A.6)を実行する
	wait(1);
	
	/// ボルテージフォロワON(VF＝１)：コマンド(２Ｆｈ)
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_PWR3_ON);
	
	/// OTP制御
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_OTP1);
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_OTP2);
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_OTP3);
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_OTP4);
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_OTP5);
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: LCD初期化(データ送信)(Unicorn用)							
	ﾓｼﾞｭｰﾙ番号	: Z.111.2													
	機能 		: LCDドライバ送信前にLCDの初期化を行う。(Unicorn用)			
	呼出		: void lcd_drv_tx_init_ci(void)								
	引数		: なし														
	戻り値		: なし														
	備考		: ノイズ対策												
****************************************************************************/
void lcd_drv_tx_init_ci(void)
{
	/// 表示方向設定(ADC/SHL選択)
	/// 表示方向設定値処理(Z.113)
	lcd_directn((uchar)lcd_set.lcd1.directin);
	
	/// LCDバイアスセット(BIAS＝１)：コマンド(Ａ３ｈ)
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_BIAS);
	
	/// レギュレータレジスタ選択(5.5)：コマンド(２５ｈ)
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_R_B_CI);
	
	/// リファレンスボルテージ選択モード選択：コマンド(８１ｈ)
	/// コントラスト調整処理(Z.112)を実行する
	lcd_contrast(lcd_set.lcd1.contrast);
	
	/// ボルテージフォロワON(VF＝１)：コマンド(２Ｆｈ)
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_PWR3_ON);
	
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_DISON);
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: LCD初期化(データ送信)(日本精機用)							
	ﾓｼﾞｭｰﾙ番号	: Z.111.3													
	機能 		: LCDドライバ送信前にLCDの初期化を行う。(日本精機用)		
	呼出		: void lcd_drv_tx_init_ns(void)								
	引数		: なし														
	戻り値		: なし														
	備考		: ノイズ対策												
****************************************************************************/
void lcd_drv_tx_init_ns(void)
{
	/// 表示方向設定(ADC/SHL選択)
	/// 表示方向設定値処理(Z.113)
	lcd_directn((uchar)lcd_set.lcd1.directin);
	
	/// LCDバイアスセット(BIAS＝１)：コマンド(Ａ３ｈ)
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_BIAS);
	
	/// レギュレータレジスタ選択(5.5)：コマンド(２５ｈ)
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_R_B_NS);
	
	/// リファレンスボルテージ選択モード選択：コマンド(８１ｈ)
	/// コントラスト調整処理(Z.112)を実行する
	lcd_contrast(lcd_set.lcd1.contrast);
	
	/// ボルテージフォロワON(VF＝１)：コマンド(２Ｆｈ)
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_PWR3_ON);
	
	/// LCDドライバコマンド送信(A.7)を実行する
	drv_cmd_tx(LCD_CMD_DISON);
}
//@[B010] 2015-02-18 壬生(追加) end
