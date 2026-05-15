/****************************************************************/
/*																*/
/*	機種名		：電子式遮断器用MDU「計測表示ユニット」部		*/
/*				：												*/
/*	ファイル名	：s35390a.c										*/
/*	処理名		：s35390aデバイスドライバ						*/
/*																*/
/*	作成日		：2013-12-12 石坂								*/
/*																*/
/*	改定[-]		：2014-09-25 石坂、奥野	 						*/
/*																*/
/*																*/
/****************************************************************/
/********************************************************************/
/*	＜改定履歴＞													*/
/*	[-]：シス仕(LND-B1016、LND-B1016-A)対応							*/
/*	[-01] CPU変更に伴う修正											*/
/*	[-60] 流用元からの変更(時計制御)								*/
/*	[-90] 流用元からの変更(I2C通信)									*/
/*																	*/
/********************************************************************/

/********************************************************************/
/*                  インクルードファイル部                        	*/
/********************************************************************/
#include	"../extern.h"
#include	"s35390a.h"

/********************************************************************/
/*					マクロ宣言部									*/
/********************************************************************/
#define RESETCLK	(63)		// リセットクロック数
#define RETRYMAX	(3)			// リトライカウンタ最大数
//@ [-60] 2014-09-25 追加 (奥野) start
#define TSUSTA_BEF  (5)			// スタートコンディションセットアップ前時間
#define TSUSTA      (5)			// スタートコンディションセットアップ時間
#define THDSTA      (5)			// スタートコンディションホールド時間
#define THDSTA_AFT  (5)			// スタートコンディションホールド後時間
#define THIGH_BEF   (5)			// SCLクロック"H"前時間
#define THIGH       (5)			// SCLクロック"H"時間
#define TLOW        (5)			// SCLクロック"L"時間
#define TSUSTO_BEF  (5)			// ストップコンディションセットアップ前時間
#define TSUSTO      (5)			// ストップコンディションセットアップ時間
#define TSUSTO_AFT  (5)			// ストップコンディションセットアップ後時間
//@ [-60] 2014-09-25 追加 (奥野) end

/********************************************************************/
/*      			外部関数宣言部                                  */
/********************************************************************/
//@[-90] 2014-10-24 変更(吉川) start
//@extern	uchar	LIB_rtc_wr_main_start(ushort dev, uchar wlen, uchar *pwdata);	// RTC書込み(メイン処理)開始
//@extern	uchar	LIB_rtc_rd_main_start(ushort dev, uchar rlen, uchar *prdata);	// RTC読出し(メイン処理)開始
//@extern	uchar	LIB_i2c_wr_main_check(void);									// I2Cライトシーケンスチェック
//@extern	uchar	LIB_i2c_rd_main_check(void);									// I2Cリードシーケンスチェック
extern	char	LIB_rtc_wr_req(ushort dev, uchar wlen, uchar *pwdata);	// RTC書込み要求
extern	char	LIB_rtc_rd_req(ushort dev, uchar rlen, uchar *pwdata);	// RTC読出し要求
//@[-90] 2014-10-24 変更(吉川) end

/********************************************************************/
/*                  内部関数宣言部  （プロトタイプ宣言）            */
/********************************************************************/
		void s35390a_init(void);								// s35390aドライバ初期化		<X.1>
		void s35390a_sw_reset(void);							// s35390aソフトウェアリセット	<X.2>
static	void __gen_start_condition(void);						// スタートコンディション生成	<X.2.1>
static	void __gen_reset_signal(void);							// リセットシグナル生成			<X.2.2>
static	void __gen_stop_condition(void);						// ストップコンディション生成	<X.2.3>
		uchar s35390a_read(uchar cmd, char cmdlen, uchar* p);	// s35390aリード				<X.3>
		uchar s35390a_write(uchar cmd, char cmdlen, uchar* p);	// s35390aライト				<X.4>

/********************************************************************/
/*					内部変数構造体									*/
/********************************************************************/
/********************************************************************/
/*					モジュール間共通データ							*/
/********************************************************************/
//@[-90] 2014-11-28 削除(奥野) start
//@static	uchar	mcStatus;						//	I2Cバスリクエストステータス
//@enum {											//	I2Cバス
//@	I2CBUS_REQ_WAIT = 0x00,						//	I2Cバス リクエスト
//@	I2CBUS_REP_WAIT								//	I2Cバス リプライ
//@};
//@[-90] 2014-11-28 削除(奥野) end
__no_init	static	uchar	mcRetry;			//	I2Cバスリクエストリトライ回数

/********************************************************************/
/*					テーブル宣言部									*/
/********************************************************************/

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: s35390aドライバ初期化
  ﾓｼﾞｭｰﾙ番号	: X.1
  機能	 		: s35390aドライバの初期化を行う。
  呼出し		: void s35390a_init(void)
  引数			: なし
  戻り値		: なし
  備考			: なし
 ****************************************************************************/
void s35390a_init(void)
{
//@[-90] 2014-11-28 削除(奥野) start
//@	/// I2Cバスリクエストステータスを初期化
//@	mcStatus = I2CBUS_REQ_WAIT;
//@[-90] 2014-11-28 削除(奥野) end
	/// I2Cバスリクエストリトライ回数を初期化
	mcRetry  = 0;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: s35390aソフトウェアリセット
  ﾓｼﾞｭｰﾙ番号	: X.2
  機能 			: s35390a I2C RTCのデバイスリセットを行う。
  呼出し		: void s35390a_sw_reset(void)
  引数			: なし
  戻り値		: なし
  備考			: なし
 ****************************************************************************/
void s35390a_sw_reset(void)
{

	/// リセットはI2C通信ではできないため、ポート制御にレジスタ設定を変更する。
//@ [-01] 2013-12-12 変更 (石坂）start
//@	P3OUT &= (uchar)(EEP_SCL^0xff);				/// SCL OFF(初期値)
//@	P3OUT |= EEP_SDA;							/// SDA ON(初期値)
//@	P3SEL &= (uchar)((EEP_SCL + EEP_SDA)^0xff);	/// P3機能選択レジスタ設定(SCL/SDA:0)
	P2OUT &= (uchar)(EEP_SCL^0xff);				    /// SCL OFF(初期値)
	P2OUT |= EEP_SDA;							    /// SDA ON(初期値)
	P2DIR |= EEP_SCL + EEP_SDA;						/// P2_6,P2_5:出力モード
	P2SEL0 &= (uchar)((EEP_SCL + EEP_SDA)^0xff);	/// P2機能選択レジスタ設定(SCL/SDA:0)
//@ [-01] 2013-12-12 変更 (石坂）end

	/// スタートコンディション生成
	__gen_start_condition();
	/// リセットシグナル生成
	__gen_reset_signal();
	/// ストップコンディション生成
	__gen_stop_condition();

	/// リセット後はI2C通信に戻す。
//@ [-01] 2013-12-12 変更 (石坂）start
//@	P3SEL |= (EEP_SCL + EEP_SDA);				/// P3機能選択レジスタ設定(SCL/SDA:1)
	P2SEL0 |= (EEP_SCL + EEP_SDA);				/// P2機能選択レジスタ設定(SCL/SDA:1)
//@ [-01] 2013-12-12 変更 (石坂）end
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: スタートコンディション生成
  ﾓｼﾞｭｰﾙ番号	: X.2.1
  機能 			: スタートコンディションを生成する
  呼出し		: void __gen_start_condition(void)
  引数			: なし
  戻り値		: なし
  備考			: なし
 ****************************************************************************/
void __gen_start_condition(void)
{
	/// 以下の波形をポート制御で生成する。
	///        <①> <②>
	///       ┌-----------┐
	///       ｜           ｜
	/// SCL --┘           └----
	///     ------┐
	///           ｜
	/// SDA       └-----------
	///
	///※S35390A_j.pdf P8,30参照
	///①Tsu.sta=4.7us≒5us
	///②Thd.sta=4us≒5us

//@ [-01] 2013-12-12 変更 (石坂）start
//@	P3OUT |= EEP_SDA;				// SDA ON
//@	LIB_wait(LIB_WAIT_MINIMUM);		// ｻｲｸﾙｳｪｲﾄ	<A.4>
//@
//@	P3OUT |= EEP_SCL;				// SCL ON
//@	LIB_wait(LIB_WAIT_MINIMUM);		// ｻｲｸﾙｳｪｲﾄ	<A.4>
//@
//@	P3OUT &= (uchar)(EEP_SDA^0xff);	// SDA OFF
//@	LIB_wait(LIB_WAIT_MINIMUM);		// ｻｲｸﾙｳｪｲﾄ	<A.4>
//@
//@	P3OUT &= (uchar)(EEP_SCL^0xff);	// SCL OFF
//@	LIB_wait(LIB_WAIT_MINIMUM);		// ｻｲｸﾙｳｪｲﾄ	<A.4>
//@ [-60] 2014-09-25 変更 (奥野) start
//@	P2OUT |= EEP_SDA;				/// SDA ON
//@	wait_us(5-2);					/// 5us wait
//@
//@	P2OUT |= EEP_SCL;				/// SCL ON
//@	wait_us(5-2);					/// 5us wait
//@
//@	P2OUT &= (uchar)(EEP_SDA^0xff);	/// SDA OFF
//@	wait_us(5-2);					/// 5us wait
//@
//@	P2OUT &= (uchar)(EEP_SCL^0xff);	/// SCL OFF
//@	wait_us(5-2);					/// 5us wait
	P2OUT |= EEP_SDA;				/// SDA ON
	SWTIMER_5US;					/// Tsu.sta(before) wait

	P2OUT |= EEP_SCL;				/// SCL ON
	SWTIMER_5US;					/// Tsu.sta wait

	P2OUT &= (uchar)(EEP_SDA^0xff);	/// SDA OFF
	SWTIMER_5US;					/// Thd.sta wait

	P2OUT &= (uchar)(EEP_SCL^0xff);	/// SCL OFF
	SWTIMER_5US;					/// Thd.sta(after) wait
//@ [-60] 2014-09-25 変更 (奥野) end
//@ [-01] 2013-12-12 変更 (石坂）end
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: リセットシグナル生成
  ﾓｼﾞｭｰﾙ番号	: X.2.2
  機能 			: デバイスリセット信号を生成する
  呼出し		: void __gen_reset_signal(void)
  引数			: なし
  戻り値		: なし
  備考			: なし
 ****************************************************************************/
void __gen_reset_signal(void)
{
	/// 以下の波形をポート制御で生成する。
	///          <①><②><①><②>…  <①><②>
	///         ┌--┐  ┌--┐      ┌--┐
	///         ｜  ｜  ｜  ｜・・・｜  ｜     ×63クロック
	/// SCL ----┘  └--┘  └      ┘  └
	///      ┌------------------      ------┐   
	///      ｜                  ・・・      ｜   
	/// SDA -┘                              └---
	///
	///※S35390A_j.pdf P8,30参照
	///①Thigh=4us≒5us
	///②Tlow=4.7us≒5us

	short i;		/// ローカルデータ：ポート2制御用カウンタ

//@ [-01] 2013-12-12 変更 (石坂）start
//@	P3OUT |= EEP_SDA;				// SDA ON
//@	LIB_wait(LIB_WAIT_MINIMUM);		// ｻｲｸﾙｳｪｲﾄ	<A.4>
//@
//@	for( i = 0; i < RESETCLK; i++ )
//@	{
//@		P3OUT |= EEP_SCL;				// SCL ON
//@		LIB_wait(LIB_WAIT_MINIMUM);		// ｻｲｸﾙｳｪｲﾄ	<A.4>
//@
//@		P3OUT &= (uchar)(EEP_SCL^0xff);	// SCL OFF
//@		LIB_wait(LIB_WAIT_MINIMUM);		// ｻｲｸﾙｳｪｲﾄ	<A.4>
//@	}
//@ [-60] 2014-09-25 変更 (奥野) start
//@	P2OUT |= EEP_SDA;				/// SDA ON
//@	wait_us(5-2);					/// 5us wait
//@
//@	/// リセットクロック回数分、ポート2の制御を行いリセット信号を生成する
//@	/// Loop1 start
//@	for( i = 0; i < RESETCLK; i++ )
//@	{
//@		P2OUT |= EEP_SCL;				//// SCL ON
//@		wait_us(5-2);					//// 5us wait
//@
//@		P2OUT &= (uchar)(EEP_SCL^0xff);	//// SCL OFF
//@		wait_us(5-2);					//// 5us wait
//@	/// Loop1 end
//@	}
	P2OUT |= EEP_SDA;				/// SDA ON
	SWTIMER_5US;					/// Thigh(before) wait

	/// リセットクロック回数分、ポート2の制御を行いリセット信号を生成する
	/// Loop1 start
	for( i = 0; i < RESETCLK; i++ )
	{
		P2OUT |= EEP_SCL;				//// SCL ON
		SWTIMER_5US;					//// Thigh wait

		P2OUT &= (uchar)(EEP_SCL^0xff);	//// SCL OFF
		SWTIMER_5US;					//// Thigh(before) wait
	/// Loop1 end
	}
//@ [-60] 2014-09-25 変更 (奥野) end
//@ [-01] 2013-12-12 変更 (石坂）end
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ストップコンディション生成
  ﾓｼﾞｭｰﾙ番号	: X.2.3
  機能 			: ストップコンディションを生成する
  呼出し		: void __gen_stop_condition(void)
  引数			: なし
  戻り値		: なし
  備考			: なし
 ****************************************************************************/
void __gen_stop_condition(void)
{
	/// 以下の波形をポート制御で生成する。
	///        <①>
	///       ┌-----┐
	///       ｜     ｜
	/// SCL --┘     └----
	///            ┌------
	///            ｜
	/// SDA -------┘
	///
	///※S35390A_j.pdf P8,30参照
	///①Tsu.sto=4.7us≒5us

//@ [-01] 2013-12-12 変更 (石坂）start
//@	P3OUT &= (uchar)(EEP_SDA^0xff);	// SDA OFF
//@	LIB_wait(LIB_WAIT_MINIMUM);		// ｻｲｸﾙｳｪｲﾄ	<A.4>
//@
//@	P3OUT |= EEP_SCL;				// SCL ON
//@	LIB_wait(LIB_WAIT_MINIMUM);		// ｻｲｸﾙｳｪｲﾄ	<A.4>
//@
//@	P3OUT |= EEP_SDA;				// SDA ON
//@	LIB_wait(LIB_WAIT_MINIMUM);		// ｻｲｸﾙｳｪｲﾄ	<A.4>
//@
//@	P3OUT &= (uchar)(EEP_SCL^0xff);	// SCL OFF
//@	LIB_wait(LIB_WAIT_MINIMUM);		// ｻｲｸﾙｳｪｲﾄ	<A.4>
//@ [-60] 2014-09-25 変更 (奥野) start
//@	P2OUT &= (uchar)(EEP_SDA^0xff);	/// SDA OFF
//@	wait_us(5-2);					/// 5us wait
//@
//@	P2OUT |= EEP_SCL;				/// SCL ON
//@	wait_us(5-2);					/// 5us wait
//@
//@	P2OUT |= EEP_SDA;				/// SDA ON
//@	wait_us(5-2);					/// 5us wait
//@
//@	P2OUT &= (uchar)(EEP_SCL^0xff);	/// SCL OFF
//@	wait_us(5-2);					/// 5us wait
	P2OUT &= (uchar)(EEP_SDA^0xff);	/// SDA OFF
	SWTIMER_5US;					/// Tsu.sto(before) wait

	P2OUT |= EEP_SCL;				/// SCL ON
	SWTIMER_5US;					/// Tsu.sto(before) wait

	P2OUT |= EEP_SDA;				/// SDA ON
	SWTIMER_5US;					/// Tsu.sto(after) wait

	P2OUT &= (uchar)(EEP_SCL^0xff);	/// SCL OFF
	SWTIMER_5US;					/// Tsu.sto(after) wait
//@ [-60] 2014-09-25 変更 (奥野) end
//@ [-01] 2013-12-12 変更 (石坂）end
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: s35390aリード
  ﾓｼﾞｭｰﾙ番号	: X.3
  機能 			: s35390a I2C RTCのリードを行う。
  呼出し		: void s35390a_read(uchar cmd, char cmdlen, uchar* p)
  引数			: uchar cmd		コマンド
  				  uchar cmdlen	コマンド長
  				  uchar* p		リードデータ格納バッファ
  戻り値		: RTC_OK		リード成功(リプライあり)
  				  RTC_NG		リード失敗(通信異常、リプライなし)
  備考			: なし
 ****************************************************************************/
uchar s35390a_read(
uchar cmd,		// コマンド
char cmdlen,	// コマンド長
uchar* p		// リードデータ格納バッファ
)
{
//@[-90] 2014-10-24 変更(吉川) start
//@	uchar ret;		/// ローカルデータ：各処理の戻り値
//@
//@	///【I2Cバスリクエストステータスにより以下の処理を行う】
//@	switch( mcStatus )
//@	{
//@		//// 【I2Cバス リクエストの場合】
//@		case I2CBUS_REQ_WAIT:
//@			///// RTC読出し(メイン処理)開始を行い、I2Cリクエスト発行する
//@			ret = LIB_rtc_rd_main_start( cmd, cmdlen, p );
//@			///// 【リクエスト完了の場合】
//@			if( ret == OK )
//@			{
//@				////// ステータス移行
//@				mcStatus = I2CBUS_REP_WAIT;
//@
//@				////// return(RTC_WAIT)
//@				return RTC_WAIT;
//@			}
//@			///// 【待機の場合】
//@			else if( ret == PAUSE )
//@			{
//@				////// return(RTC_WAIT)
//@				return RTC_WAIT;
//@			}
//@			///// 【上記以外の場合】
//@			else
//@			{
//@				////// ドライバ初期化
//@				s35390a_init();
//@
//@				////// return(RTC_NG)
//@				return RTC_NG;
//@			}
//@
//@		//// 【I2Cバス リプライの場合】
//@		case I2CBUS_REP_WAIT:
//@
//@			///// RTC読出し(メイン処理)開始を行い、I2Cリプライチェックを行う
//@			ret = LIB_i2c_rd_main_check();
//@
//@			///// 【リプライなしの場合】
//@			if( ret == PAUSE )
//@			{
//@				////// return(RTC_WAIT)
//@				return RTC_WAIT;
//@			}
//@			///// 【リプライあり(エラー)の場合】
//@			else if( ret == NG )
//@			{
//@				////// リトライカウンタインクリメント
//@				mcRetry++;
//@
//@				////// 【リトライカウンタ≧3の場合】
//@				if( mcRetry >= RETRYMAX )
//@				{
//@					/////// ドライバ初期化
//@					s35390a_init();
//@
//@					/////// retrun(RTC_NG)
//@					return RTC_NG;
//@				}
//@				////// 【リトライカウンタ＜3の場合】
//@				else
//@				{
//@					////// ステータス移行
//@					mcStatus = I2CBUS_REQ_WAIT;
//@					
//@					/////// return(RTC_WAIT)
//@					return RTC_WAIT;
//@				}
//@			}
//@			///// 【リプライありの場合】
//@			else
//@			{
//@				////// ドライバ初期化
//@				s35390a_init();
//@
//@				////// return(RTC_OK)
//@				return RTC_OK;
//@			}
//@
//@		//// 【上記以外の場合】
//@		default:
//@			///// ドライバ初期化
//@			s35390a_init();
//@			break;
//@	}
//@	/// return(RTC_NG)
//@	return RTC_NG;

	char	ret;					/// ローカルデータ：各処理の戻り値
	uchar	result = RTC_NG;		/// 戻り値(初期値：エラー)

	/// Loop 1 start
	while( mcRetry < RETRYMAX )
	{
		ret = LIB_rtc_rd_req( cmd, cmdlen, p );	//// RTC読出し要求(はまり込み処理)を実行、結果を取得する

		//// 【結果エラーの場合】
		if( ret == RET_ERROR )
		{
			///// リトライカウンタインクリメント
			mcRetry++;
		}
		///// 【結果OKの場合】
		else
		{
			///// 戻り値にRTC_OKをセット
			result = RTC_OK;
			break;
		}
	/// Loop 1 end
	}

	/// 処理終了、ドライバ初期化
	s35390a_init();

	/// return(ret)
	return result;
//@[-90] 2014-10-24 変更(吉川) end
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: s35390aライト
  ﾓｼﾞｭｰﾙ番号	: X.4
  機能 			: s35390a I2C RTCのリードを行う。
  呼出し		: void s35390a_write(uchar cmd, char cmdlen, uchar* p)
  引数			: uchar cmd		コマンド
  				  uchar cmdlen	コマンド長
  				  uchar* p		ライトデータ格納バッファ
  戻り値		: RTC_OK		ライト成功(リプライあり)
  				  RTC_NG		ライト失敗(通信異常、リプライなし)
  備考			: なし
 ****************************************************************************/
uchar s35390a_write(
uchar cmd,		// コマンド
char cmdlen,	// コマンド長
uchar* p		// ライトデータ格納バッファ
)
{
//@[-90] 2014-10-24 変更(吉川) start
//@	uchar ret;		/// ローカルデータ：各処理の戻り値
//@
//@	///【I2Cバスリクエストステータスにより以下の処理を行う】
//@	switch( mcStatus )
//@	{
//@		//// 【I2Cバス リクエストの場合】
//@		case I2CBUS_REQ_WAIT:
//@			///// RTC書込み(メイン処理)開始を行い、I2Cリクエスト発行する
//@			ret = LIB_rtc_wr_main_start( cmd, cmdlen, p );
//@			///// 【リクエスト完了の場合】
//@			if( ret == OK )
//@			{
//@				////// ステータス移行
//@				mcStatus = I2CBUS_REP_WAIT;
//@
//@				////// return(RTC_WAIT)
//@				return RTC_WAIT;
//@			}
//@			///// 【待機の場合】
//@			else if( ret == PAUSE )
//@			{
//@				////// return(RTC_WAIT)
//@				return RTC_WAIT;
//@			}
//@			///// 【上記以外の場合】
//@			else
//@			{
//@				////// ドライバ初期化
//@				s35390a_init();
//@
//@				////// return(RTC_NG)
//@				return RTC_NG;
//@			}
//@
//@		//// 【I2Cバス リプライの場合】
//@		case I2CBUS_REP_WAIT:
//@
//@			///// RTC書込み(メイン処理)開始を行い、I2Cリプライチェックを行う
//@			ret = LIB_i2c_wr_main_check();
//@
//@			///// 【リプライなしの場合】
//@			if( ret == PAUSE )
//@			{
//@				////// return(RTC_WAIT)
//@				return RTC_WAIT;
//@			}
//@			///// 【リプライあり(エラー)の場合】
//@			else if( ret == NG )
//@			{
//@				////// リトライカウンタインクリメント
//@				mcRetry++;
//@
//@				////// 【リトライカウンタ≧3の場合】
//@				if( mcRetry >= RETRYMAX )
//@				{
//@					/////// ドライバ初期化
//@					s35390a_init();
//@
//@					/////// retrun(RTC_NG)
//@					return RTC_NG;
//@				}
//@				////// 【リトライカウンタ＜3の場合】
//@				else
//@				{
//@					/////// ドライバ初期化
//@					mcStatus = I2CBUS_REQ_WAIT;
//@
//@					/////// retrun(RTC_WAIT)
//@					return RTC_WAIT;
//@				}
//@			}
//@			///// 【リプライありの場合】
//@			else
//@			{
//@				////// ドライバ初期化
//@				s35390a_init();
//@
//@				////// return(RTC_OK)
//@				return RTC_OK;
//@			}
//@
//@		//// 【上記以外の場合】
//@		default:
//@			///// ドライバ初期化
//@			s35390a_init();
//@			break;
//@	}
//@	/// return(RTC_NG)
//@	return RTC_NG;

	char	ret;					/// ローカルデータ：各処理の戻り値
	uchar	result = RTC_NG;		/// 戻り値(初期値：エラー)

	/// Loop 1 start
	while( mcRetry < RETRYMAX )
	{
		ret = LIB_rtc_wr_req( cmd, cmdlen, p );	//// RTC書込み要求(はまり込み処理)を実行、結果を取得する

		//// 【結果エラーの場合】
		if( ret == RET_ERROR )
		{
			///// リトライカウンタインクリメント
			mcRetry++;
		}
		///// 【結果OKの場合】
		else
		{
			///// 戻り値にRTC_OKをセット
			result = RTC_OK;
			break;
		}
	/// Loop 1 end
	}

	/// 処理終了、ドライバ初期化
	s35390a_init();

	/// return(ret)
	return result;
//@[-90] 2014-10-24 変更(吉川) end
}
