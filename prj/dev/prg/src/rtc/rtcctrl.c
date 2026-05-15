/****************************************************************/
/*																*/
/*	機種名		：電子式遮断器用MDU「計測表示ユニット」部		*/
/*				：												*/
/*	ファイル名	：rtcctrl.c										*/
/*	処理名		：RTC制御プログラム								*/
/*																*/
/*	作成日		：2014-02-06 石坂								*/
/*				：2013-10-22 吉井								*/
/*																*/
/*	改定[-]		：2014-09-25 石坂、奥野	 						*/
/*	改定[B]		：2015-02-20 三並								*/
/*	改定[F]		：2016-12-13 吉井								*/
/*																*/
/****************************************************************/
/********************************************************************/
/*	＜改定履歴＞													*/
/*	[-]：シス仕(LND-B1016、LND-B1016-A)対応							*/
/*	[-01] CPU変更に伴う修正											*/
/*	[-60] 流用元からの変更(時計制御)								*/
/*	[-61] エラー情報に時計ICエラーを追加。							*/
/*	[-90] 流用元からの変更(I2C通信)									*/
/*																	*/
/*	<組合わせ試験不具合による改定>									*/
/*	[A]：シス仕(LND-B1016-A)、外仕(LND-E1017-A)対応					*/
/*	[A105] RTC初期化異常時に時刻情報がALL0になる不具合修正			*/
/*		   時刻情報の初期化処理を時計プログラムに移動。				*/
/*		   [障害通知書番号：NS00217]								*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[B]：シス仕(LND-B1016-B)対応									*/
/*	[B032] デフォルト時刻設定値を15/01/01に変更						*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[F]：シス仕(LND-B1016-E)対応									*/
/*	[F004] デフォルト時刻設定値を17/01/01に変更						*/
/*	[F031] I2Cデバイスを外すとエラー検出時の動作が不正となる		*/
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

enum {							// 状態番号定義
	MAINSTS_DEVRESET = 0x00,	// ステータス	デバイスリセット
	MAINSTS_DEVCHKSTS,			// ステータス	デバイスステータスチェック
	MAINSTS_DEVINIT,			// ステータス	デバイス初期化
	MAINSTS_GETTIME,			// ステータス	時刻取得
//@ [-60] 2013-12-12 追加 (石坂）start
	MAINSTS_SETTIME,			//	ステータス	時刻設定
	MAINSTS_SETTIME_WAIT,		//	ステータス	時刻設定待機
	MAINSTS_SETTIMECHK,			//	ステータス	時刻設定チェック
//@ [-60] 2013-12-12 追加 (石坂）end
	MAINSTS_WAIT,				// ステータス	ループ待機
	MAINSTS_MAX					// ステータス	最大値
};


enum {							// 状態番号定義
	SUBSTS_DEVINIT_WAIT = 0x00,	// ステータス	起動待機
	SUBSTS_DEVINIT_INIT,		// ステータス	イニシャライズ
	SUBSTS_DEVINIT_CHKSTS,		// ステータス	ステータスチェック
	SUBSTS_DEVINIT_SETMODE,		// ステータス	時間表示設定(12/24時間表示)
	SUBSTS_DEVINIT_CHKMODE,		// ステータス	時間表示設定チェック
	SUBSTS_DEVINIT_SETRTIME,	// ステータス	時刻設定(初期値:2015年01月01日00時00分00秒)[B032]
	SUBSTS_DEVINIT_CHKRTIME,	// ステータス	時刻設定チェック
	SUBSTS_DEVINIT_MAX			// ステータス	最大値
};

// カウンタ定義
#define GETMAX	(2)				// レジスタ取得回数
#define ERRMAX	(3)				// エラー発生回数

// 待機時間定義
//@ [-60] 2013-12-12 変更 (石坂）start
//@#define WAITTIME_LOOP	(1000)	// 1000ms
#define WAITTIME_LOOP	(500)	// 500ms
//@ [-60] 2013-12-12 変更 (石坂）end
#define WAITTIME_INIT	(500)	// 500ms

// 時計エラー情報.サブエラー定義
#define RTC_ERRBIT_NOWTIME		(0x01)					// 現在時刻エラー(未使用)
#define RTC_ERRBIT_INIT			(0x02)					// 時計ICイニシャライズエラー
#define RTC_ERRBIT_STSSET		(0x04)					// 時計ICステータスレジスタ１設定エラー
#define RTC_ERRBIT_RTIMESET		(0x08)					// 時計ICリアルタイムデータ１設定エラー
//@ [-60] 2014-09-25 変更 (奥野) start
//@#define RTC_ERRBIT_TIMEOUT		(0x10)					// 時計ICタイムアウトエラー
//@#define RTC_ERRBIT_RSV1			(0x20)					// RSV1(20)
#define RTC_ERRBIT_READ			(0x10)					// 時計IC読出しエラー(通信応答なし、通信異常の場合も含む)
#define RTC_ERRBIT_WRITE		(0x20)					// 時計IC書込みエラー(通信応答なし、通信異常の場合も含む)
//@ [-60] 2014-09-25 変更 (奥野) end
#define RTC_ERRBIT_RSV2			(0x40)					// RSV2(40)
#define RTC_ERRBIT_RSV3			(0x80)					// RSV3(80)

/********************************************************************/
/*					内部変数構造体									*/
/********************************************************************/
typedef	struct{					// 状態テーブル構造体
	void		(*func)(void);	// 実行モジュール
}FUNCTBL;

//@ [-60] 2013-12-17 追加 (石坂）start
typedef struct _TIMESET_REQ{	// 時刻設定用リクエスト構造体
	uchar		date_req;		// 年月日
	uchar		time_req;		// 時分秒
	uchar		td_req;			// 時刻設定
} TIMESET_REQ;
//@ [-60] 2013-12-17 追加 (石坂）end

/********************************************************************/
/*      			外部関数宣言部                                  */
/********************************************************************/
//@ [-60] 2013-12-11 削除 (石坂）start
//@extern	ushort	LIB_com_tim_read(uchar pos);							// 汎用タイマリード				<A.1>
//@extern	void	LIB_com_tim_write(uchar pos, ushort value);				// 汎用タイマライト				<A.2>
//@ [-60] 2013-12-11 削除 (石坂）end
extern	void	s35390a_init(void);										//	s35390aドライバ初期化		<X.1>
extern	void	s35390a_sw_reset(void);									//	s35390aソフトウェアリセット	<X.2>
extern	uchar	s35390a_read(uchar cmd, char cmdlen, uchar* p);			//	s35390aリード				<X.3>
extern	uchar	s35390a_write(uchar cmd, char cmdlen, uchar* p);		//	s35390aライト				<X.4>
//@ [-60] 2013-12-13 削除 (石坂）start
//@extern	void	eeprom_write_trip_inf(void);
//@ [-60] 2013-12-13 削除 (石坂）end

/********************************************************************/
/*                  内部関数宣言部  （プロトタイプ宣言）            */
/********************************************************************/
		void rtcctrl(void);									//	RTC制御プログラム			<1.1>
static	void stsfunc_dev_reset(void);						//	デバイスリセット			<1.1.1>
static	void stsfunc_check_status(void);					//	デバイスステータスチェック	<1.1.2>
static	void stsfunc_dev_init(void);						//	デバイス初期化				<1.1.3>
static	void subfunc_devinit_wait(void);					//	起動待機					<1.1.3.1>
static	void subfunc_devinit_initialize(void);				//	イニシャライズ				<1.1.3.2>
static	void subfunc_devinit_chksts(void);					//	ステータスチェック			<1.1.3.3>
static	void subfunc_devinit_setmode(void);					//	時間表示設定				<1.1.3.4>
static	void subfunc_devinit_chkmode(void);					//	時間表示設定チェック		<1.1.3.5>
static	void subfunc_devinit_setrtime(void);				//	初期値時刻設定				<1.1.3.6>
static	void subfunc_devinit_chkrtime(void);				//	初期値時刻設定チェック		<1.1.3.7>
//@ [-60] 2013-12-12 削除 (石坂）start
//@static	void ClearTripInf( void );							//	遮断情報クリア				<1.1.3.7.1>
//@ [-60] 2013-12-12 削除 (石坂）end
static	void stsfunc_get_time(void);						//	時刻取得					<1.1.4>
//@ [-60] 2013-12-12 追加 (石坂）start
static	void stsfunc_set_time(void);						//	時刻設定					<1.1.5>
static	void stsfunc_set_time_wait(void);					//	時刻設定待機				<1.1.6>
static	void stsfunc_set_time_chk(void);					//	時刻設定チェック			<1.1.7>
//@ [-60] 2013-12-12 追加 (石坂）end
static	void stsfunc_wait(void);							//	ループ待機					<1.1.8>
//@ [-60] 2013-12-12 追加 (石坂）start
		void ini_rtcctrl(void);								//	イニシャル					<1.2>
//@ [-60] 2013-12-12 追加 (石坂）end
static	void rtcctrl_init(void);							//	RTC制御プログラム初期化		<A.1>
static	void __Err_ON( uchar onbit );						//	エラー情報制御(ON)			<A.2>
static	void __Err_OFF( uchar offbit );						//	エラー情報制御(OFF)			<A.3>
static	void __Err_Clear( void );							//	エラー情報クリア			<A.4>

/********************************************************************/
/*					モジュール間共通データ							*/
/********************************************************************/
__no_init	static	uchar	mcStatus;									//	プログラムステータス
__no_init	static	uchar	mcStatusDevInit;							//	プログラムサブステータス(RTCデバイス初期化)
__no_init	static	uchar	mcResetReq;									//	ソフトウェアリセット要求フラグ
__no_init	static	uchar	mcStsReg;									//	ステータスレジスタ値(記憶用)
__no_init	static	uchar	mcGetCnt;									//	取得回数
__no_init	static	uchar	mcErrCnt;									//	エラー回数
__no_init	static	uchar	mcRealTime[GETMAX][RTCCMD_REALTIME1_DLEN];	//	リアルタイムデータ値(記憶用)
__no_init	static	uchar	mcErrInfoDetail;							//	エラー情報(詳細)

//@ [-60] 2013-12-12 追加 (石坂）start
__no_init	static	uchar 	mcwrite_time_data[RTCCMD_REALTIME1_DLEN];	//	時刻設定用(曜日を含む)
__no_init	static	TIMESET_REQ		mctimeset_req;						//	時刻設定用リクエスト
__no_init	static	uchar	mcinitf;									//	初期化フラグ
__no_init	static	uchar	mcsettime_f;								//	時刻設定フラグ
__no_init	static	uchar 	mcRealTime_cmp[ RTCCMD_REALTIME1_DLEN ];	//	リアルタイムデータ値(比較用)
//@ [-60] 2013-12-12 追加 (石坂）end

/********************************************************************/
/*					テーブル宣言部									*/
/********************************************************************/
//	プログラムメインステータス関数テーブル
static const FUNCTBL stsfunc[ MAINSTS_MAX ] =
{
	&stsfunc_dev_reset,										//	デバイスリセット			<1.1.1>
	&stsfunc_check_status,									//	デバイスステータスチェック	<1.1.2>
	&stsfunc_dev_init,										//	デバイス初期化				<1.1.3>
	&stsfunc_get_time,										//	時刻取得					<1.1.4>
//@ [-60] 2013-12-12 追加 (石坂）start
	&stsfunc_set_time,										//	時刻設定					<1.1.5>
	&stsfunc_set_time_wait,									//	時刻設定待機				<1.1.6>
	&stsfunc_set_time_chk,									//	時刻設定チェック			<1.1.7>
//@ [-60] 2013-12-12 追加 (石坂）end
	&stsfunc_wait											//	ループ待機					<1.1.8>
};

//	プログラムサブステータス関数テーブル
static const FUNCTBL subfunc_of_devinit[ SUBSTS_DEVINIT_MAX ] =
{
	&subfunc_devinit_wait,									//	起動待機					<1.1.3.1>
	&subfunc_devinit_initialize,							//	イニシャライズ				<1.1.3.2>
	&subfunc_devinit_chksts,								//	ステータスチェック			<1.1.3.3>
	&subfunc_devinit_setmode,								//	時間表示設定				<1.1.3.4>
	&subfunc_devinit_chkmode,								//	時間表示設定チェック		<1.1.3.5>
	&subfunc_devinit_setrtime,								//	初期値時刻設定				<1.1.3.6>
	&subfunc_devinit_chkrtime								//	初期値時刻設定チェック		<1.1.3.7>
};

//	デフォルト時刻設定値(注：RTC仕様によりビット配置を上下位逆に設定する必要有り)
static uchar deftime[ RTCCMD_REALTIME1_DLEN ] = 
{
//@[B032] 2015-03-13 変更(三並) start
//@	//	14年	01月	01日	未使用	00時	00分	00秒
//@		0x28,	0x80,	0x80,	0x00,	0x00,	0x00,	0x00
//@[F004] 2016-12-13 変更(吉井) start
//@	//	15年	01月	01日	未使用	00時	00分	00秒
//@		0xA8,	0x80,	0x80,	0x00,	0x00,	0x00,	0x00
	//	17年	01月	01日	未使用	00時	00分	00秒
		0xE8,	0x80,	0x80,	0x00,	0x00,	0x00,	0x00
//@[F004] 2016-12-13 変更(吉井) end
//@[B032] 2014-03-13 変更(三並) end
};

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: RTC制御プログラム
  ﾓｼﾞｭｰﾙ番号	: 1.1
  機能 			: RTC制御を行う。
  呼出し		: void rtcctrl(void)
  引数			: なし
  戻り値		: なし
  備考			: なし
 ****************************************************************************/
void rtcctrl(void)
{
//@ [-60] 2013-12-12 削除 (石坂）start
//@	// 表示有無設定値なし
//@	if( setd.ry_set.disp_on_off == OFF )
//@	{
//@		// 表示有無設定がなしの場合、処理なし
//@		return;
//@	}
//@
//@	// マイコン起動時は、初期化から開始する
//@	if( job_req.rtc_init_f == ON )
//@	{
//@		// 初期化要求フラグをOFFする
//@		job_req.rtc_init_f = OFF;
//@
//@		// プログラム間共通データを初期化し、デバイス初期化から処理を行う。
//@		rtcctrl_init();
//@
//@		// エラー情報をクリアする。
//@		__Err_Clear();
//@
//@		// ループタイマを起動する
//@		LIB_com_tim_write_1ms(RTC_LOOP_TIMER, WAITTIME_LOOP);
//@	}
//@ [-60] 2013-12-12 削除 (石坂）end

	/// ステータス毎に処理を行う。
	stsfunc[ mcStatus ].func();
	///return
	return;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: デバイスリセット
  ﾓｼﾞｭｰﾙ番号	: 1.1.1
  機能 			: デバイスリセットを行う。
  呼出し		: void stsfunc_dev_reset(void)
  引数			: なし
  戻り値		: なし
  備考			: なし
 ****************************************************************************/
void stsfunc_dev_reset(void)
{
	/// ソフトウェアリセット
	s35390a_sw_reset();

	/// メインステータス←デバイスステータスチェック
	mcStatus = MAINSTS_DEVCHKSTS;
	///return
	return;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: デバイスステータスチェック
  ﾓｼﾞｭｰﾙ番号	: 1.1.2
  機能 			: デバイスステータスのチェックを行う。
  呼出し		: void stsfunc_check_status(void)
  引数			: なし
  戻り値		: なし
  備考			: なし
 ****************************************************************************/
void stsfunc_check_status(void)
{
	uchar ret;		/// ローカルデータ：戻り値

	/// ステータスレジスタ１をリードする
	ret = s35390a_read( RTCCMD_STSREG1, RTCCMD_STSREG1_DLEN, &mcStsReg );

//@[-90] 2014-10-24 変更(吉川) start
//@	/// 【戻り値＝WAITの場合】
//@	if( ret == RTC_WAIT )
//@	{
//@		//// return
//@		return;
//@	}
//@	/// 【戻り値＝NG(通信異常)の場合】
//@	else if( ret == RTC_NG )
	/// 【戻り値＝NG(通信異常)の場合】
	if( ret == RTC_NG )
//@[-90] 2014-10-24 変更(吉川) end
	{
		//// ソフトウェアリセット要求ON
		mcResetReq = ON;

		//// メインステータス←待ち
		mcStatus = MAINSTS_WAIT;

//@ [F031] 2016-12-15 追加(吉井) start
		//// エラー情報ON(時計ICイニシャライズエラー)
		__Err_ON( RTC_ERRBIT_INIT );
//@ [F031] 2016-12-15 追加(吉井) end

		//// return
		return;
	}
	/// 【戻り値＝OKの場合】
	else
	{
//@ [F031] 2016-12-15 追加(吉井) start
		//// エラー情報OFF(時計ICイニシャライズエラー)
		__Err_OFF( RTC_ERRBIT_INIT );
//@ [F031] 2016-12-15 追加(吉井) end

		//// 処理継続
	}

	/// 【POC=1(RTC電源投入時)の場合】
	if( ( mcStsReg & __STSREG1_POC ) == __STSREG1_POC )
	{
		//// メインステータス←RTCデバイス初期化
		mcStatus = MAINSTS_DEVINIT;

		//// サブステータス←待ち
		mcStatusDevInit = SUBSTS_DEVINIT_WAIT;

		//// 起動タイマを起動する(電源投入後は、パワーオン検出回路動作中のため、0.5秒間待ってから次の処理を行う)
		LIB_com_tim_write_1ms(RTC_INIT_TIMER, WAITTIME_INIT);
	}
	/// 【BLD=1(RTC電源電圧が低下している)の場合】
	else if( ( mcStsReg & __STSREG1_BLD ) == __STSREG1_BLD )
	{
		//// メインステータス←RTCデバイス初期化
		mcStatus = MAINSTS_DEVINIT;

		//// サブステータス←イニシャライズ
		mcStatusDevInit = SUBSTS_DEVINIT_INIT;
	}
	/// 【上記以外(RTC電源投入時以外で、RTC電源電圧が正常)の場合】
	else
	{
		//// メインステータス←時刻取得
		mcStatus = MAINSTS_GETTIME;
	}
	///return
	return;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: デバイス初期化
  ﾓｼﾞｭｰﾙ番号	: 1.1.3
  機能 			: デバイス初期化を行う。
  呼出し		: void stsfunc_dev_init(void)
  引数			: なし
  戻り値		: なし
  備考			: なし
 ****************************************************************************/
void stsfunc_dev_init(void)
{
	//// サブステータス毎に処理を行う。
	subfunc_of_devinit[ mcStatusDevInit ].func();
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 起動待機
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.1
  機能 			: デバイス初期化を行う。
  呼出し		: void subfunc_devinit_wait(void)
  引数			: なし
  戻り値		: なし
  備考			: なし
 ****************************************************************************/
void subfunc_devinit_wait(void)
{
	///タイマチェック
	///【RTC起動待機用タイマが0の場合】
	if( LIB_com_tim_read_1ms(RTC_INIT_TIMER) <= 0 )
	{
		///// メインステータスは保持したまま、サブステータスを移行する。
		///// サブステータス←イニシャライズ
		mcStatusDevInit = SUBSTS_DEVINIT_INIT;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: イニシャライズ
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.2
  機能 			: イニシャライズを行う。
  呼出し		: void subfunc_devinit_initialize(void)
  引数			: なし
  戻り値		: なし
  備考			: なし
 ****************************************************************************/
void subfunc_devinit_initialize(void)
{
	uchar ret;		/// ローカルデータ：戻り値

	/// ステータスレジスタ１をライトする(RESETビットを1にして、イニシャライズを行う)
	mcStsReg = __STSREG1_RESET;
	ret = s35390a_write( RTCCMD_STSREG1, RTCCMD_STSREG1_DLEN, &mcStsReg );

//@[-90] 2014-10-24 変更(吉川) start
//@	/// 【戻り値＝WAITの場合】
//@	if( ret == RTC_WAIT )
//@	{
//@		//// return
//@		return;
//@	}
//@	/// 【戻り値＝NG(通信異常)の場合】
//@	else if( ret == RTC_NG )
	/// 【戻り値＝NG(通信異常)の場合】
	if( ret == RTC_NG )
//@[-90] 2014-10-24 変更(吉川) end
	{
		//// ソフトウェアリセット要求ON
		mcResetReq = ON;

		//// メインステータス←待ち
		mcStatus = MAINSTS_WAIT;

//@ [F031] 2016-12-15 追加(吉井) start
		//// エラー情報ON(時計ICイニシャライズエラー)
		__Err_ON( RTC_ERRBIT_INIT );
//@ [F031] 2016-12-15 追加(吉井) end

		//// return
		return;
	}
	/// 【戻り値＝OKの場合】
	else
	{
//@ [F031] 2016-12-15 追加(吉井) start
		//// エラー情報OFF(時計ICイニシャライズエラー)
		__Err_OFF( RTC_ERRBIT_INIT );
//@ [F031] 2016-12-15 追加(吉井) end

		//// メインステータスは保持したまま、サブステータスを移行する。
		//// サブステータス←ステータスチェック
		mcStatusDevInit = SUBSTS_DEVINIT_CHKSTS;
	}
	///return
	return;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ステータスチェック
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.3
  機能 			: ステータスチェックを行う。
  呼出し		: void subfunc_devinit_chksts(void)
  引数			: なし
  戻り値		: なし
  備考			: なし
 ****************************************************************************/
void subfunc_devinit_chksts(void)
{
	uchar ret;		/// ローカルデータ：戻り値

	/// ステータスレジスタ１をリードする
	ret = s35390a_read( RTCCMD_STSREG1, RTCCMD_STSREG1_DLEN, &mcStsReg );

//@[-90] 2014-10-24 変更(吉川) start
//@	/// 【戻り値＝WAITの場合】
//@	if( ret == RTC_WAIT )
//@	{
//@		//// return
//@		return;
//@	}
//@	/// 【戻り値＝NG(通信異常)の場合】
//@	else if( ret == RTC_NG )
	/// 【戻り値＝NG(通信異常)の場合】
	if( ret == RTC_NG )
//@[-90] 2014-10-24 変更(吉川) end
	{
		//// ソフトウェアリセット要求ON
		mcResetReq = ON;

		//// メインステータス←待ち
		mcStatus = MAINSTS_WAIT;

//@ [F031] 2016-12-15 追加(吉井) start
		//// エラー情報ON(時計ICイニシャライズエラー)
		__Err_ON( RTC_ERRBIT_INIT );
//@ [F031] 2016-12-15 追加(吉井) end

		//// return
		return;
	}
	/// 【戻り値＝OKの場合】
	else
	{
		//// 無処理
		//// 処理継続
	}

	/// 【POC=0 && BLD=0(イニシャライズが完了している)の場合】
	if( ( ( mcStsReg & __STSREG1_POC ) == 0x00 ) &&
		( ( mcStsReg & __STSREG1_BLD ) == 0x00 ) )
	{
		//// エラーカウントクリア
		mcErrCnt = 0;

		//// エラー情報OFF(時計ICイニシャライズエラー)
		__Err_OFF( RTC_ERRBIT_INIT );

		//// メインステータスは保持したまま、サブステータスを移行する。
		//// サブステータス←時間表示設定
		mcStatusDevInit = SUBSTS_DEVINIT_SETMODE;
	}
	/// 【その他(イニシャライズが未完了)の場合】
	else
	{
		//// エラーカウントインクリメント
		mcErrCnt++;
		
		//// 【３回以上エラー(イニシャライズが未完了)になった場合は、ソフトウェアリセット要求をONにし、メインステータスを移行する。】
		if( mcErrCnt >= ERRMAX )
		{
			///// ソフトウェアリセット要求ON
			mcResetReq = ON;

			///// メインステータス←待ち
			mcStatus = MAINSTS_WAIT;

			///// エラー情報ON(時計ICイニシャライズエラー)
			__Err_ON( RTC_ERRBIT_INIT );
		}
		//// 【３回未満、エラー(イニシャライズが未完了)になった場合は、何もしない←リトライ】
		else
		{
			///// メインステータスは保持したまま、サブステータスを移行する。
			///// サブステータス←イニシャライズ (イニシャライズをリトライする)
			mcStatusDevInit = SUBSTS_DEVINIT_INIT;
		}
	}
	///return
	return;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 時間表示設定
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.4
  機能 			: 12/24時間表示設定を行う。
  呼出し		: void subfunc_devinit_setmode(void)
  引数			: なし
  戻り値		: なし
  備考			: なし
 ****************************************************************************/
void subfunc_devinit_setmode(void)
{
	uchar ret;		/// ローカルデータ：戻り値

	/// ステータスレジスタ１をライトする(24時間表示に設定する)
	mcStsReg = __STSREG1_12OR24;
	ret = s35390a_write( RTCCMD_STSREG1, RTCCMD_STSREG1_DLEN, &mcStsReg );

//@[-90] 2014-10-24 変更(吉川) start
//@	/// 【戻り値＝WAITの場合】
//@	if( ret == RTC_WAIT )
//@	{
//@		//// return
//@		return;
//@	}
//@	/// 【戻り値＝NG(通信異常)の場合】
//@	else if( ret == RTC_NG )
	/// 【戻り値＝NG(通信異常)の場合】
	if( ret == RTC_NG )
//@[-90] 2014-10-24 変更(吉川) end
	{
		//// ソフトウェアリセット要求ON
		mcResetReq = ON;

		//// メインステータス←待ち
		mcStatus = MAINSTS_WAIT;

//@ [F031] 2016-12-15 追加(吉井) start
		//// エラー情報ON(時計ICステータスレジスタ１設定エラー)
		__Err_ON( RTC_ERRBIT_STSSET );
//@ [F031] 2016-12-15 追加(吉井) end

		//// return
		return;
	}
	/// 【戻り値＝OKの場合】
	else
	{
//@ [F031] 2016-12-15 追加(吉井) start
		//// エラー情報OFF(時計ICステータスレジスタ１設定エラー)
		__Err_OFF( RTC_ERRBIT_STSSET );
//@ [F031] 2016-12-15 追加(吉井) end

		//// メインステータスは保持したまま、サブステータスを移行する。
		//// サブステータス←時間表示設定チェック
		mcStatusDevInit = SUBSTS_DEVINIT_CHKMODE;
	}
	///return
	return;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 時間表示設定チェック
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.5
  機能 			: 12/24時間表示設定チェックを行う。
  呼出し		: void subfunc_devinit_chkmode(void)
  引数			: なし
  戻り値		: なし
  備考			: なし
 ****************************************************************************/
void subfunc_devinit_chkmode(void)
{
	uchar ret;		/// ローカルデータ：戻り値

	/// ステータスレジスタ１をリードする
	ret = s35390a_read( RTCCMD_STSREG1, RTCCMD_STSREG1_DLEN, &mcStsReg );

//@[-90] 2014-10-24 変更(吉川) start
//@	/// 【戻り値＝WAITの場合】
//@	if( ret == RTC_WAIT )
//@	{
//@		//// return
//@		return;
//@	}
//@	/// 【戻り値＝NG(通信異常)の場合】
//@	else if( ret == RTC_NG )
	/// 【戻り値＝NG(通信異常)の場合】
	if( ret == RTC_NG )
//@[-90] 2014-10-24 変更(吉川) end
	{
		//// ソフトウェアリセット要求ON
		mcResetReq = ON;

		//// メインステータス←待ち
		mcStatus = MAINSTS_WAIT;

//@ [F031] 2016-12-15 追加(吉井) start
		//// エラー情報ON(時計ICステータスレジスタ１設定エラー)
		__Err_ON( RTC_ERRBIT_STSSET );
//@ [F031] 2016-12-15 追加(吉井) end

		//// return
		return;
	}
	/// 【戻り値＝OKの場合】
	else
	{
		//// 無処理
		//// 処理継続
	}

	/// 【ステータスレジスタ値(記憶用)の12or24=1(24時間表示の設定が完了している)の場合】
	if( ( mcStsReg & __STSREG1_12OR24 ) == __STSREG1_12OR24 )
	{
		//// エラーカウントクリア
		mcErrCnt = 0;

		//// エラー情報OFF(時計ICステータスレジスタ１設定エラー)
		__Err_OFF( RTC_ERRBIT_STSSET );

		//// メインステータスは保持したまま、サブステータスを移行する。
		//// サブステータス←時刻設定
		mcStatusDevInit = SUBSTS_DEVINIT_SETRTIME;
	}
	/// 【ステータスレジスタ値(記憶用)の12or24≠1(24時間表示の設定が未完了)の場合】
	else
	{
		//// エラーカウントインクリメント
		mcErrCnt++;
		
		//// 【３回以上エラー(時間表示設定が未完了)になった場合は、ソフトウェアリセット要求をONにし、メインステータスを移行する。】
		if( mcErrCnt >= ERRMAX )
		{
			///// ソフトウェアリセット要求ON
			mcResetReq = ON;

			///// メインステータス←待ち
			mcStatus = MAINSTS_WAIT;

			///// エラー情報ON(時計ICステータスレジスタ１設定エラー)
			__Err_ON( RTC_ERRBIT_STSSET );
		}
		//// 【３回未満、エラー(時間表示設定が未完了)になった場合は、何もしない←リトライ】
		else
		{
			///// メインステータスは保持したまま、サブステータスを移行する。
			///// サブステータス←時間表示設定 (時間表示設定をリトライする)
			mcStatusDevInit = SUBSTS_DEVINIT_SETMODE;
		}
	}
	///return
	return;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 初期値時刻設定
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.6
  機能 			: 初期値時刻設定を行う。
  呼出し		: void subfunc_devinit_setrtime(void)
  引数			: なし
  戻り値		: なし
  備考			: なし
 ****************************************************************************/
void subfunc_devinit_setrtime(void)
{
	uchar ret;		/// ローカルデータ：戻り値

	/// リアルタイムデータ１をライトする(RTCの現在時刻に、デフォルト時刻を設定する)
	ret = s35390a_write( RTCCMD_REALTIME1, RTCCMD_REALTIME1_DLEN, deftime );

//@[-90] 2014-10-24 変更(吉川) start
//@	/// 【戻り値＝WAITの場合】
//@	if( ret == RTC_WAIT )
//@	{
//@		//// return
//@		return;
//@	}
//@	/// 【戻り値＝NG(通信異常)の場合】
//@	else if( ret == RTC_NG )
	/// 【戻り値＝NG(通信異常)の場合】
	if( ret == RTC_NG )
//@[-90] 2014-10-24 変更(吉川) end
	{
		//// ソフトウェアリセット要求ON
		mcResetReq = ON;

		//// メインステータス←待ち
		mcStatus = MAINSTS_WAIT;

//@ [F031] 2016-12-15 追加(吉井) start
		//// エラー情報ON(時計ICリアルタイムデータ１設定エラー)
		__Err_ON( RTC_ERRBIT_RTIMESET );
//@ [F031] 2016-12-15 追加(吉井) end

		//// return
		return;
	}
	/// 【戻り値＝OKの場合】
	else
	{
//@ [F031] 2016-12-15 追加(吉井) start
		//// エラー情報OFF(時計ICリアルタイムデータ１設定エラー)
		__Err_OFF( RTC_ERRBIT_RTIMESET );
//@ [F031] 2016-12-15 追加(吉井) end

		//// メインステータスは保持したまま、サブステータスを移行する。
		//// サブステータス←時刻設定チェック
		mcStatusDevInit = SUBSTS_DEVINIT_CHKRTIME;
	}
	///return
	return;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 初期値時刻設定チェック
  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7
  機能 			: 初期値時刻設定チェックを行う。
  呼出し		: void subfunc_devinit_chkrtime(void)
  引数			: なし
  戻り値		: なし
  備考			: なし
 ****************************************************************************/
void subfunc_devinit_chkrtime(void)
{
	uchar ret;		/// ローカルデータ：戻り値
//@ [-60] 2014-02-05 削除 (石坂) start
//@	uchar cRealTime[ RTCCMD_REALTIME1_DLEN ];
//@ [-60] 2014-02-05 削除 (石坂) end

	/// リアルタイムデータ１をリードする
//@ [-60] 2014-02-05 変更 (石坂) start
//@	ret = s35390a_read( RTCCMD_REALTIME1, RTCCMD_REALTIME1_DLEN, cRealTime );
	ret = s35390a_read( RTCCMD_REALTIME1, RTCCMD_REALTIME1_DLEN, mcRealTime_cmp );
//@ [-60] 2014-02-05 変更 (石坂) end

//@[-90] 2014-10-24 変更(吉川) start
//@	/// 【戻り値＝WAITの場合】
//@	if( ret == RTC_WAIT )
//@	{
//@		//// return
//@		return;
//@	}
//@	/// 【戻り値＝NG(通信異常)の場合】
//@	else if( ret == RTC_NG )
	/// 【戻り値＝NG(通信異常)の場合】
	if( ret == RTC_NG )
//@[-90] 2014-10-24 変更(吉川) end
	{
		//// ソフトウェアリセット要求ON
		mcResetReq = ON;

		//// メインステータス←待ち
		mcStatus = MAINSTS_WAIT;

//@ [F031] 2016-12-15 追加(吉井) start
		//// エラー情報ON(時計ICリアルタイムデータ１設定エラー)
		__Err_ON( RTC_ERRBIT_RTIMESET );
//@ [F031] 2016-12-15 追加(吉井) end

		//// return
		return;
	}
	/// 【戻り値＝OKの場合】
	else
	{
		//// 無処理
		//// 処理継続
	}

	/// 【時刻情報比較(YY～MMまで6ﾊﾞｲﾄ比較)	※秒の比較は対象外を行う
	///   RTCの現在時刻とデフォルト時刻設定値が一致する(初期値時刻設定が完了している)場合、以下の処理を行う】
//@ [-60] 2014-02-05 変更 (石坂) start
//@	if( memcmp( cRealTime, deftime, RTCCMD_REALTIME1_DLEN - 1 ) == 0 )
	if( memcmp( mcRealTime_cmp, deftime, RTCCMD_REALTIME1_DLEN - 1 ) == 0 )
//@ [-60] 2014-02-05 変更 (石坂) end
	{
		//// エラーカウントクリア
		mcErrCnt = 0;

		//// エラー情報OFF(時計ICリアルタイムデータ１設定エラー)
		__Err_OFF( RTC_ERRBIT_RTIMESET );

		//// メインステータス←ループ待機
		mcStatus = MAINSTS_WAIT;

		//// サブステータス←起動待機
		mcStatusDevInit = SUBSTS_DEVINIT_WAIT;

//@ [-60] 2013-12-12 削除 (石坂）start
//@		// 遮断情報の発生時刻を更新
//@		ClearTripInf();
//@ [-60] 2013-12-12 削除 (石坂）end

//@ [-60] 2013-12-12 追加 (石坂）start
		sysinf.watch_ini = ON;			//// 時計IC初期化←完了
//@ [-60] 2013-12-12 追加 (石坂）end

	}
	/// 【RTCの現在時刻とデフォルト時刻設定値が一致しない(初期値時刻設定が未完了)場合、以下の処理を行う】
	else
	{
		//// エラーカウントインクリメント
		mcErrCnt++;
		
		//// 【３回以上エラー(RTCの初期値時刻設定が未完了)になった場合は、ソフトウェアリセット要求をONにし、メインステータスを移行する。】
		if( mcErrCnt >= ERRMAX )
		{
			///// ソフトウェアリセット要求ON
			mcResetReq = ON;

			///// メインステータス←待ち
			mcStatus = MAINSTS_WAIT;

			///// エラー情報ON(時計ICリアルタイムデータ１設定エラー)
			__Err_ON( RTC_ERRBIT_RTIMESET );
		}
		//// 【３回未満、エラー(RTCの初期値時刻設定が未完了)になった場合は、何もしない←リトライ】
		else
		{
			///// メインステータスは保持したまま、サブステータスを移行する。
			///// サブステータス←初期値時刻設定 (初期値時刻設定をリトライする)
			mcStatusDevInit = SUBSTS_DEVINIT_SETRTIME;
		}
	}
	///return
	return;
}

//@ [-60] 2013-12-12 削除 (石坂）start
//@/****************************************************************************
//@  ﾓｼﾞｭｰﾙ名		: 遮断情報クリア
//@  ﾓｼﾞｭｰﾙ番号	: 1.1.3.7.1
//@  機能 			: 遮断情報をクリアする
//@  呼出			: void ClearTripInf( void )
//@  引数			: なし
//@  戻り値		: なし
//@  備考			: なし
//@****************************************************************************/
//@void ClearTripInf( void )
//@{
//@	if( trip_inf.fact_fix != FACT_NON )
//@	{
//@		memset(trip_inf.triptime, 0xAA, sizeof(char) * TIMEINF_ITEM );	// 
//@		eeprom_write_trip_inf();										// EEPROM書込み(事故情報)
//@	}
//@}
//@ [-60] 2013-12-12 削除 (石坂）end

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 時刻取得
  ﾓｼﾞｭｰﾙ番号	: 1.1.4
  機能 			: 時刻取得を行う。
  呼出し		: void stsfunc_get_time(void)
  引数			: なし
  戻り値		: なし
  備考			: なし
 ****************************************************************************/
void stsfunc_get_time(void)
{
	uchar	ret;		/// ローカルデータ：戻り値

//@ [-60] 2013-12-26 追加 (石坂）start
	/// 【時計ICは電源維持で、CPUのみリセットした場合、時計ICの初期化が終了したものとする】
	if( mcinitf == ON )
	{
		//// 初期化フラグ←OFF
		mcinitf = OFF;
		//// システム情報(時計IC初期化)←完了
		sysinf.watch_ini = ON;
	}
	/// 【書込み要求が有りなら書込みを優先させる
	///   又は、初期化が未完了(異常で終了)なら読出しを実行しない】
	if ((mctimeset_req.date_req != REQ_NASHI)				// 時刻設定用リクエスト(年月日)？
		|| (mctimeset_req.time_req != REQ_NASHI)			// 時刻設定用リクエスト(時分秒)？
		|| (mctimeset_req.td_req != REQ_NASHI)				// 時刻設定用リクエスト(時刻設定)？
		|| (incom_timed_set.test_td_req != REQ_NASHI)		// 時計IC試験用時刻設定用リクエスト(時刻設定)？
		|| (sysinf.watch_ini != ON))						// 時計IC初期化未完了？
	{
		//// メインステータス←ループ待機
		mcStatus = MAINSTS_WAIT;
		//// return
		return;
	}
//@ [-60] 2013-12-26 追加 (石坂）end

	/// リアルタイムデータ１をリードする
	ret = s35390a_read( RTCCMD_REALTIME1, RTCCMD_REALTIME1_DLEN, mcRealTime[ mcGetCnt ] );

//@[-90] 2014-10-24 変更(吉川) start
//@	/// 【戻り値＝WAITの場合】
//@	if( ret == RTC_WAIT )
//@	{
//@		//// return
//@		return;
//@	}
//@	/// 【戻り値＝NG(通信異常)の場合】
//@	else if( ret == RTC_NG )
	/// 【戻り値＝NG(通信異常)の場合】
	if( ret == RTC_NG )
//@[-90] 2014-10-24 変更(吉川) end
	{
		//// ソフトウェアリセット要求ON
		mcResetReq = ON;

		//// メインステータス←待ち
		mcStatus = MAINSTS_WAIT;

//@ [-60] 2014-09-25 変更 (奥野) start
//@		//// エラー情報ON(時計IC タイムアウトエラー)
//@		__Err_ON( RTC_ERRBIT_TIMEOUT );
		//// エラー情報ON(時計IC読出しエラー)
		//// (３回リアルタイムデータ１リードを行い、３回とも通信応答なしまたは通信異常だったため、エラーとする
		////   ※戻り値NG＝リード結果が３回とも通信応答なしまたは通信異常だった時の戻り値)
		__Err_ON( RTC_ERRBIT_READ );
//@ [-60] 2014-09-25 変更 (奥野) end

		//// return
		return;
	}
	/// 【戻り値＝OKの場合】
	else
	{
		//// 取得回数インクリメント
		mcGetCnt++;

//@ [-60] 2014-09-25 変更 (奥野) start
//@		//// エラー情報OFF(時計IC タイムアウトエラー)
//@		__Err_OFF( RTC_ERRBIT_TIMEOUT );
		//// エラー情報OFF(時計IC読出しエラー)
		__Err_OFF( RTC_ERRBIT_READ );
//@ [-60] 2014-09-25 変更 (奥野) end
	}

	/// 【時刻の取得回数が２以上の場合】
	if( mcGetCnt >= GETMAX )
	{
		//// 取得回数初期化
		mcGetCnt = 0;

		//// 【時刻情報比較(YY～MMまで6ﾊﾞｲﾄ比較)	※秒の比較は対象外
		////   リアルタイムデータ値(比較用)[0]と[1]が一致する(2度読み一致する)場合、以下の処理を行う】
		if( memcmp( &mcRealTime[0], &mcRealTime[1], RTCCMD_REALTIME1_DLEN - 1 ) == 0 )
		{
			///// エラーカウントクリア
			mcErrCnt = 0;

			///// メインステータス←ループ待機
			mcStatus = MAINSTS_WAIT;

//@ [-60] 2014-09-25 変更 (奥野) start
//@			///// エラー情報OFF(現在時刻エラー)
//@			__Err_OFF( RTC_ERRBIT_NOWTIME );
			///// エラー情報OFF(時計IC読出しエラー)
			///// (2度読み一致したため)
			__Err_OFF( RTC_ERRBIT_READ );
//@ [-60] 2014-09-25 変更 (奥野) end

			///// ビット変換して現在時刻更新を更新(2回目に取得した時刻を使用する)
			time_inf.rtctime[TIMEINF_YY] = RTCDEV_BITCONV(mcRealTime[1][DPOS_YY]);
			time_inf.rtctime[TIMEINF_MM] = RTCDEV_BITCONV(mcRealTime[1][DPOS_MM]);
			time_inf.rtctime[TIMEINF_DD] = RTCDEV_BITCONV(mcRealTime[1][DPOS_DD]);
			time_inf.rtctime[TIMEINF_hh] = RTCDEV_BITCONV(mcRealTime[1][DPOS_hh]);
			time_inf.rtctime[TIMEINF_hh] &= 0x3F;										////// AM/PMビットを落とす
			time_inf.rtctime[TIMEINF_mm] = RTCDEV_BITCONV(mcRealTime[1][DPOS_mm]);
			time_inf.rtctime[TIMEINF_ss] = RTCDEV_BITCONV(mcRealTime[1][DPOS_ss]);
		}
		//// 【リアルタイムデータ値(比較用)[0]と[1]が一致しない(2度読み不一致)場合、以下の処理を行う】
		else
		{
			///// エラーカウントインクリメント
			mcErrCnt++;

			///// 【３回以上エラー(2度読み不一致)になった場合は、ソフトウェアリセット要求をONにし、メインステータスを移行する。】
			if( mcErrCnt >= ERRMAX )
			{
				////// ソフトウェアリセット要求ON
				mcResetReq = ON;

				////// メインステータス←待ち
				mcStatus = MAINSTS_WAIT;

//@ [-60] 2014-09-25 変更 (奥野) start
//@				////// エラー情報ON(現在時刻エラー)
//@				__Err_ON( RTC_ERRBIT_NOWTIME );
				////// エラー情報ON(時計IC読出しエラー)
				////// (2度読み不一致のため、エラーとする)
				__Err_ON( RTC_ERRBIT_READ );
//@ [-60] 2014-09-25 変更 (奥野) end
			}
			///// 【３回未満、エラー(2度読み不一致)になった場合は、何もしない←リトライ】
			else
			{
				////// 状態移行なし (時刻取得をリトライする)
			}
		}
	}
	///return
	return;
}

//@ [-60] 2013-12-12 追加 (石坂）start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 時刻設定
  ﾓｼﾞｭｰﾙ番号	: 1.1.5
  機能 			: 時刻設定を行う。
  呼出し		: void stsfunc_set_time(void)
  引数			: なし
  戻り値		: なし
  備考			: なし
 ****************************************************************************/
void stsfunc_set_time(void)
{
	uchar 	ucwork[TIMEINF_ITEM];						///	ローカルデータ：時刻設定用ワーク

	/// 【外部通信から要求有りの場合】
	if ((mctimeset_req.date_req != REQ_NASHI) || (mctimeset_req.time_req != REQ_NASHI))
	{
		//// 外部と内部の要求が同時なら外部を優先する
		mctimeset_req.td_req = REQ_NASHI;
		//// 時計データをコピーする (時刻設定用ワーク←時計データ)
		memcpy(ucwork, time_inf.rtctime, sizeof(time_inf.rtctime));
		//// RTCへ送信するためビット上下位を逆にして設定する (時刻設定用←時刻設定用ワーク)
		mcwrite_time_data[DPOS_YY] = RTCDEV_BITCONV(ucwork[TIMEINF_YY]);
		mcwrite_time_data[DPOS_MM] = RTCDEV_BITCONV(ucwork[TIMEINF_MM]);
		mcwrite_time_data[DPOS_DD] = RTCDEV_BITCONV(ucwork[TIMEINF_DD]);
		mcwrite_time_data[DPOS_WW] = 0x00;									///// 曜日は未使用
		ucwork[TIMEINF_hh] &= 0x3F;											///// AM/PMビットを落とす
		mcwrite_time_data[DPOS_hh] = RTCDEV_BITCONV(ucwork[TIMEINF_hh]);
		mcwrite_time_data[DPOS_mm] = RTCDEV_BITCONV(ucwork[TIMEINF_mm]);
		mcwrite_time_data[DPOS_ss] = RTCDEV_BITCONV(ucwork[TIMEINF_ss]);

		//// 【日付変更要求ありの場合は年月日の設定を行う】
		if (mctimeset_req.date_req == REQ_ARI)
		{
			mctimeset_req.date_req = REQ_NASHI;
			///// 年月日の設定を行う (時刻設定用の年月日←時計設定データ(外部通信用)の年月日)
			mcwrite_time_data[DPOS_YY] = RTCDEV_BITCONV(timed_set.timed_buff[TIMEINF_YY]);	    // 年
			mcwrite_time_data[DPOS_MM] = RTCDEV_BITCONV(timed_set.timed_buff[TIMEINF_MM]);	    // 月
			mcwrite_time_data[DPOS_DD] = RTCDEV_BITCONV(timed_set.timed_buff[TIMEINF_DD]);	    // 日
		}
		
		//// 【時刻変更要求ありの場合は時分秒の設定を行う】
		if (mctimeset_req.time_req == REQ_ARI)
		{
			mctimeset_req.time_req = REQ_NASHI;
			///// 時分秒の設定を行う (時刻設定用の時分秒←時計設定データ(外部通信用)の時分秒)
			timed_set.timed_buff[TIMEINF_hh] &= 0x3F;											////// AM/PMビットを落とす
			mcwrite_time_data[DPOS_hh] = RTCDEV_BITCONV(timed_set.timed_buff[TIMEINF_hh]);
			mcwrite_time_data[DPOS_mm] = RTCDEV_BITCONV(timed_set.timed_buff[TIMEINF_mm]);
			mcwrite_time_data[DPOS_ss] = RTCDEV_BITCONV(timed_set.timed_buff[TIMEINF_ss]);
		}
	}
	/// 【内部通信から要求有りの場合】
	else
	{
		//// 年月日時分秒の設定を行う (時刻設定用←時計設定データ(内部通信用))
		mctimeset_req.td_req = REQ_NASHI;
		mcwrite_time_data[DPOS_YY] = RTCDEV_BITCONV(incom_timed_set.timed_buff[TIMEINF_YY]);    // 年
		mcwrite_time_data[DPOS_MM] = RTCDEV_BITCONV(incom_timed_set.timed_buff[TIMEINF_MM]);	// 月
		mcwrite_time_data[DPOS_DD] = RTCDEV_BITCONV(incom_timed_set.timed_buff[TIMEINF_DD]);	// 日
		incom_timed_set.timed_buff[TIMEINF_hh] &= 0x3F;											///// AM/PMビットを落とす
		mcwrite_time_data[DPOS_hh] = RTCDEV_BITCONV(incom_timed_set.timed_buff[TIMEINF_hh]);	// 時
		mcwrite_time_data[DPOS_mm] = RTCDEV_BITCONV(incom_timed_set.timed_buff[TIMEINF_mm]);	// 分
		mcwrite_time_data[DPOS_ss] = RTCDEV_BITCONV(incom_timed_set.timed_buff[TIMEINF_ss]);	// 秒
	}

	/// メインステータス←時刻設定待機
	mcStatus = MAINSTS_SETTIME_WAIT;
	///return
	return;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 時刻設定待機
  ﾓｼﾞｭｰﾙ番号	: 1.1.6
  機能 			: 時刻設定待機を行う。
  呼出し		: void stsfunc_set_time_wait(void)
  引数			: なし
  戻り値		: なし
  備考			: なし
 ****************************************************************************/
void stsfunc_set_time_wait(void)
{
	uchar	ret;		/// ローカルデータ：戻り値

	/// リアルタイムデータ１をライトする(RTCの現在時刻に、時刻設定用を設定する)
	ret = s35390a_write( RTCCMD_REALTIME1, RTCCMD_REALTIME1_DLEN, mcwrite_time_data );

//@[-90] 2014-10-24 変更(吉川) start
//@	/// 【戻り値＝WAITの場合】
//@	if( ret == RTC_WAIT )
//@	{
//@		//// return
//@		return;
//@	}
//@	/// 【戻り値＝NG(通信異常)の場合】
//@	else if( ret == RTC_NG )
	/// 【戻り値＝NG(通信異常)の場合】
	if( ret == RTC_NG )
//@[-90] 2014-10-24 変更(吉川) end
	{
		//// ソフトウェアリセット要求ON
		mcResetReq = ON;

		//// メインステータス←待ち
		mcStatus = MAINSTS_WAIT;

//@ [-60] 2014-09-25 変更 (奥野) start
//@		//// エラー情報ON(時計IC タイムアウトエラー)
//@		__Err_ON( RTC_ERRBIT_TIMEOUT );
		//// エラー情報ON(時計IC書込みエラー)
		//// (３回リアルタイムデータ１ライトを行い、３回とも通信応答なしまたは通信異常だったため、エラーとする
		////   ※戻り値NG＝ライト結果が３回とも通信応答なしまたは通信異常だった時の戻り値)
		__Err_ON( RTC_ERRBIT_WRITE );
//@ [-60] 2014-09-25 変更 (奥野) end
	}
	/// 【戻り値＝OKの場合】
	else
	{
//@ [-60] 2014-09-25 変更 (奥野) start
//@		//// エラー情報OFF(時計IC タイムアウトエラー)
//@		__Err_OFF( RTC_ERRBIT_TIMEOUT );
		//// エラー情報OFF(時計IC書込みエラー)
		__Err_OFF( RTC_ERRBIT_WRITE );
//@ [-60] 2014-09-25 変更 (奥野) end
		//// メインステータス←時刻設定チェック
		mcStatus = MAINSTS_SETTIMECHK;
	}
	///return
	return;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 時刻設定チェック
  ﾓｼﾞｭｰﾙ番号	: 1.1.7
  機能 			: 時刻設定後のチェックを行う。
  呼出し		: void stsfunc_set_time_chk(void)
  引数			: なし
  戻り値		: なし
  備考			: なし
 ****************************************************************************/
void stsfunc_set_time_chk(void)
{
	uchar	ret;					//ローカルデータ：戻り値

	/// リアルタイムデータ１をリードする
	ret = s35390a_read( RTCCMD_REALTIME1, RTCCMD_REALTIME1_DLEN, mcRealTime[ mcGetCnt ] );

//@[-90] 2014-10-24 変更(吉川) start
//@	/// 【戻り値＝WAITの場合】
//@	if( ret == RTC_WAIT )
//@	{
//@		//// return
//@		return;
//@	}
//@	/// 【戻り値＝NG(通信異常)の場合】
//@	else if( ret == RTC_NG )
	/// 【戻り値＝NG(通信異常)の場合】
	if( ret == RTC_NG )
//@[-90] 2014-10-24 変更(吉川) end
	{
		//// ソフトウェアリセット要求ON
		mcResetReq = ON;

		//// メインステータス←待ち
		mcStatus = MAINSTS_WAIT;

//@ [-60] 2014-09-25 変更 (奥野) start
//@		//// エラー情報ON(時計IC タイムアウトエラー)
//@		__Err_ON( RTC_ERRBIT_TIMEOUT );
		//// エラー情報ON(時計IC書込みエラー)
		//// 時刻設定チェックのために行ったリードなので、時計IC書込みエラーのON/OFFをする。
		//// (３回リアルタイムデータ１リードを行い、３回とも通信応答なしまたは通信異常だったため、エラーとする
		////   ※戻り値NG＝リード結果が３回とも通信応答なしまたは通信異常だった時の戻り値
		__Err_ON( RTC_ERRBIT_WRITE );
//@ [-60] 2014-09-25 変更 (奥野) end

		//// return
		return;
	}
	/// 【戻り値＝OKの場合】
	else
	{
		//// 取得回数インクリメント
		mcGetCnt++;

//@ [-60] 2014-09-25 変更 (奥野) start
//@		//// エラー情報OFF(時計IC タイムアウトエラー)
//@		__Err_OFF( RTC_ERRBIT_TIMEOUT );
		//// エラー情報OFF(時計IC書込みエラー)
		//// 時刻設定チェックのために行ったリードなので、時計IC書込みエラーのON/OFFをする。
		__Err_OFF( RTC_ERRBIT_WRITE );
//@ [-60] 2014-09-25 変更 (奥野) end
	}

	/// 【時刻の取得回数が０以外の場合】
	if( mcGetCnt != 0 )
	{
		//// 取得回数初期化
		mcGetCnt = 0;
		
		//// 比較対象値のAM/PMビットを落とす
		mcRealTime[0][4] &= RTCDEV_BITCONV(0x3f);

		//// 【時刻情報比較(YY～MMまで6ﾊﾞｲﾄ比較)	※秒の比較は対象外
		////   1回目に取得したRTCの現在時刻と、時刻設定用が一致する(読出し一致する)場合、以下の処理を行う】
		if( memcmp( &mcRealTime[0], mcwrite_time_data, RTCCMD_REALTIME1_DLEN - 1 ) == 0 )
		{
			///// エラーカウントクリア
			mcErrCnt = 0;

			///// メインステータス←ループ待機
			mcStatus = MAINSTS_WAIT;

//@ [-60] 2014-09-25 変更 (奥野) start
//@			///// エラー情報OFF(現在時刻エラー)
//@			__Err_OFF( RTC_ERRBIT_NOWTIME );
			///// エラー情報OFF(時計IC書込みエラー)
			///// (1回目に取得したRTCの現在時刻と、時刻設定用が一致したため)
			__Err_OFF( RTC_ERRBIT_WRITE );
//@ [-60] 2014-09-25 変更 (奥野) end

			///// ビット変換して現在時刻更新を更新(1回目に取得したRTCの現在時刻を使用する)
			time_inf.rtctime[TIMEINF_YY] = RTCDEV_BITCONV(mcRealTime[0][DPOS_YY]);
			time_inf.rtctime[TIMEINF_MM] = RTCDEV_BITCONV(mcRealTime[0][DPOS_MM]);
			time_inf.rtctime[TIMEINF_DD] = RTCDEV_BITCONV(mcRealTime[0][DPOS_DD]);
			time_inf.rtctime[TIMEINF_hh] = RTCDEV_BITCONV(mcRealTime[0][DPOS_hh]);
			time_inf.rtctime[TIMEINF_hh] &= 0x3F;									// AM/PMビットを落とす
			time_inf.rtctime[TIMEINF_mm] = RTCDEV_BITCONV(mcRealTime[0][DPOS_mm]);
			time_inf.rtctime[TIMEINF_ss] = RTCDEV_BITCONV(mcRealTime[0][DPOS_ss]);

			///// 時計IC初期化←完了
			sysinf.watch_ini = ON;
		}
		//// 【1回目に取得したRTCの現在時刻と、時刻設定用が一致しない(読出し不一致)場合、以下の処理を行う】
		else
		{
			///// エラーカウントインクリメント
			mcErrCnt++;

			///// 【３回以上エラー(読出し不一致)になった場合は、ソフトウェアリセット要求をONにし、メインステータスを移行する。】
			if( mcErrCnt >= ERRMAX )
			{
				////// ソフトウェアリセット要求ON
				mcResetReq = ON;

				////// メインステータス←待ち
				mcStatus = MAINSTS_WAIT;

//@ [-60] 2014-09-25 変更 (奥野) start
//@				////// エラー情報ON(現在時刻エラー)
//@				__Err_ON( RTC_ERRBIT_NOWTIME );
				///// エラー情報ON(時計IC書込みエラー)
				///// (1回目に取得したRTCの現在時刻と、時刻設定用が不一致のため、エラーとする)
				__Err_ON( RTC_ERRBIT_WRITE );
//@ [-60] 2014-09-25 変更 (奥野) end

				////// 時計IC初期化←未完了
				sysinf.watch_ini = OFF;
			}
			///// 【３回未満、エラー(読出し不一致)になった場合は、何もしない←リトライ】
			else
			{
				////// メインステータス←時刻設定 (時刻設定をリトライする)
				mcStatus = MAINSTS_SETTIME;
			}
		}
	}
	///return
	return;
}
//@ [-60] 2013-12-12 追加 (石坂）end

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ループ待機
  ﾓｼﾞｭｰﾙ番号	: 1.1.8
  機能 			: 規定時間待機する。
  呼出し		: void stsfunc_wait(void)
  引数			: なし
  戻り値		: なし
  備考			: なし
 ****************************************************************************/
void stsfunc_wait(void)
{
//@ [-60] 2014-02-04 追加 (石坂）start
	/// 【時刻設定終了を判定する
	///   時刻設定からループ待機実行時は無条件で、時計IC試験用時刻設定用リクエストを初期化する】
	if(mcsettime_f == ON)
	{
		mcsettime_f = OFF;
		incom_timed_set.test_td_req = OFF;
	}
//@ [-60] 2014-02-04 追加 (石坂）end
	/// 【タイマチェックを行う
	///   RTCループ用タイマ≦0の場合は、以下の処理を行う】
	if( LIB_com_tim_read_1ms(RTC_LOOP_TIMER) <= 0 )
	{
//@ [-60] 2014-02-06 変更 (石坂）start
//@		// ループタイマを再起動する
//@		LIB_com_tim_write_1ms(RTC_LOOP_TIMER, WAITTIME_LOOP);
//@
//@		// リセット要求ON?
//@		if( mcResetReq == ON )
//@		{
//@			// プログラム間共通データを初期化し、デバイスリセットから開始する。
//@			rtcctrl_init();
//@		}
//@		else
//@		{
//@			// メインステータス←時刻取得
//@			mcStatus = MAINSTS_DEVCHKSTS;
//@		}
		//// 【リセット要求ONの場合】
		if( mcResetReq == ON )
		{
			///// 【Write/Readステータスがアイドル→シーケンスが開始していない、または、終了している場合】
			if( ( i2c_ctl_inf.main_proc.wr_sts == EEP_MAIN_WR_IDLE ) &&
				( i2c_ctl_inf.main_proc.rd_sts == EEP_MAIN_RD_IDLE ) )
			{
				////// プログラム間共通データを初期化し、デバイスリセットから開始する。
				rtcctrl_init();
				////// ループタイマを再起動する
				LIB_com_tim_write_1ms(RTC_LOOP_TIMER, WAITTIME_LOOP);
			}
		}
		//// 【リセット要求OFFの場合】
		else
		{
			///// ループタイマを再起動する
			LIB_com_tim_write_1ms(RTC_LOOP_TIMER, WAITTIME_LOOP);
			///// メインステータス←時刻取得
			mcStatus = MAINSTS_DEVCHKSTS;
		}
//@ [-60] 2014-02-06 変更 (石坂）end
	}
//@ [-60] 2013-12-13 追加 (石坂）start
	/// 【RTCループ用タイマ＞0の場合は、以下の処理を行う】
	else
	{
		//// エラー発生時は設定不可であること、待ちが発生する可能性を考慮して要求状態を一時退避する
		mctimeset_req.date_req |= timed_set.date_req;					// 年月日書込み(外部通信用)要求退避
		mctimeset_req.time_req |= timed_set.time_req;					// 時分秒書込み(外部通信用)要求退避
		mctimeset_req.td_req |= incom_timed_set.td_req;					// 時刻設定(内部通信用)要求退避

		//// 【時刻設定用リクエスト(年月日)要求あり又は、時刻設定用リクエスト(時分秒)要求あり又は、
		////   時刻設定用リクエスト(時刻設定)要求あり又は、
		////   時計IC試験用時刻設定用リクエスト(時刻設定)要求ありの場合は、以下の処理を行う】
		if ((mctimeset_req.date_req != REQ_NASHI)							// 時刻設定用リクエスト(年月日)要求)有り又は
			|| (mctimeset_req.time_req != REQ_NASHI)						// 時刻設定用リクエスト(時分秒)要求)有り又は
			|| (mctimeset_req.td_req != REQ_NASHI)							// 時刻設定用リクエスト(時刻設定)要求)有りなら実行
			|| (incom_timed_set.test_td_req != REQ_NASHI))					// 時計IC試験用時刻設定用リクエスト(時刻設定)要求)有りなら実行
		{
			///// 【リセット要求がなければ時刻設定に移行する】
			if( mcResetReq != ON )
			{
				////// 時刻設定開始のタイミングで要求を初期化する(時計IC試験用時刻設定用リクエストはここでは初期化しない)
				timed_set.date_req = REQ_NASHI;						// 要求初期化
				timed_set.time_req = REQ_NASHI;						// ↑
				incom_timed_set.td_req = REQ_NASHI;					// ↑
				////// ループタイマを再起動する
				LIB_com_tim_write_1ms(RTC_LOOP_TIMER, WAITTIME_LOOP);
				////// メインステータス←時刻設定
				mcStatus = MAINSTS_SETTIME;
				////// 時刻設定フラグを設定中とする(時計IC試験用に設定処理が終了判定用のフラグ)
				mcsettime_f = ON;
			}
		}
	}
//@ [-60] 2013-12-13 追加 (石坂）end
}

//@ [-60] 2013-12-12 追加 (石坂）start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: イニシャル
  ﾓｼﾞｭｰﾙ番号	: 1.2
  機能 			: RTC制御プログラム初期化処理を行う。RTCリセット未によるI2Cバスへの影響を考慮しRTCｿﾌﾄｳｪｱﾘｾｯﾄをこの段階でも実行。
  呼出し		: void ini_rtcctrl(void)
  引数			: なし
  戻り値		: なし
  備考			: なし
 ****************************************************************************/
void ini_rtcctrl(void)
{
	/// s35390aソフトウェアリセット			<x.x>
	s35390a_sw_reset();

	/// プログラム間、モジュール間共通データを初期化し、デバイス初期化から処理を行う。
	rtcctrl_init();
	/// モジュール間共通データ初期化(rtcctrl_init()に含めないため個別実施)
	memset( &mctimeset_req, 0, sizeof(TIMESET_REQ));	//// 時刻設定用リクエスト
	mcsettime_f = 0;									//// 時刻設定フラグ

	/// エラー情報をクリアする。
	__Err_Clear();

	/// ループタイマを起動する
	LIB_com_tim_write_1ms(RTC_LOOP_TIMER, WAITTIME_LOOP);
}
//@ [-60] 2013-12-12 追加 (石坂）end

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: RTC制御プログラム初期化
  ﾓｼﾞｭｰﾙ番号	: A.1
  機能 			: プログラム間共通データを初期化する。
  呼出し		: void rtcctrl_init(void)
  引数			: なし
  戻り値		: なし
  備考			: なし
 ****************************************************************************/
void rtcctrl_init(void)
{
	/// プログラム間共通データ
//@[A105] 2014-12-20 変更(吉井) start
//@	memset( &time_inf, 0, sizeof(time_inf));
	/// 時刻情報初期化
	time_inf.rtctime[TIMEINF_YY] = RTCDEV_BITCONV(deftime[DPOS_YY]);
	time_inf.rtctime[TIMEINF_MM] = RTCDEV_BITCONV(deftime[DPOS_MM]);
	time_inf.rtctime[TIMEINF_DD] = RTCDEV_BITCONV(deftime[DPOS_DD]);
	time_inf.rtctime[TIMEINF_hh] = RTCDEV_BITCONV(deftime[DPOS_hh]);
	time_inf.rtctime[TIMEINF_hh] &= 0x3F;									// AM/PMビットを落とす
	time_inf.rtctime[TIMEINF_mm] = RTCDEV_BITCONV(deftime[DPOS_mm]);
	time_inf.rtctime[TIMEINF_ss] = RTCDEV_BITCONV(deftime[DPOS_ss]);

	/// 時計IC初期化←未完了
	sysinf.watch_ini = OFF;
//@[A105] 2014-12-20 変更(吉井) end

	/// モジュール間共通データ
	mcStatus = MAINSTS_DEVRESET;
	mcStatusDevInit = SUBSTS_DEVINIT_WAIT;
	mcResetReq = OFF;
	mcStsReg = 0;
	mcGetCnt = 0;
	mcErrCnt = 0;
//@	mcErrInfoDetail = 0;		// <A.4>にて実施
	memset( mcRealTime, 0, sizeof(uchar) * GETMAX * RTCCMD_REALTIME1_DLEN);
//@ [-60] 2013-12-13 追加 (石坂）start
	memset( mcwrite_time_data, 0, sizeof(mcwrite_time_data));
	mcinitf = ON;
//@ [-60] 2013-12-13 追加 (石坂）end

	/// s35390aドライバ初期化
	s35390a_init();
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: エラー情報制御(ON)
  ﾓｼﾞｭｰﾙ番号	: A.2
  機能 			: 引数で指定されたエラービットをONにする
  呼出			: void __Err_ON(uchar onbit )
  引数			: uchar onbit				エラービット
  戻り値		: なし
  備考			: なし
****************************************************************************/
void __Err_ON(
uchar onbit		// エラービット
)
{
	mcErrInfoDetail |= onbit;	/// エラー情報(詳細)のエラービットをONにする
//@ [-60] 2013-12-12 変更 (石坂）start
//@	err_inf.bitinf.rtc = ON;
	sysinf.watch_err = ON;		/// 時計ICエラー	←	1:エラー有り
//@ [-60] 2013-12-12 変更 (石坂）end
//@ [-61] 2014-10-23 追加 (奥野）start
	err_cnt.rtc++;				/// 時計ICエラーカウンタをインクリメント
//@ [-61] 2014-10-23 追加 (奥野）end
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: エラー情報制御(OFF)
  ﾓｼﾞｭｰﾙ番号	: A.3
  機能 			: 引数で指定されたエラービットをOFFにする
  呼出			: void __Err_OFF( uchar offbit )
  引数			: uchar offbit				エラービット
  戻り値		: なし
  備考			: なし
****************************************************************************/
void __Err_OFF(
uchar offbit	// エラービット
)
{
	/// エラー情報(詳細)のエラービットをOFFにする
	mcErrInfoDetail &= ~offbit;
	/// 【エラー情報(詳細)＝0の場合】
	if( mcErrInfoDetail == 0 )
	{
		//// 時計ICエラー	←	0:エラー無し
//@ [-60] 2013-12-12 変更 (石坂）start
//@		err_inf.bitinf.rtc = OFF;
		sysinf.watch_err = OFF;
//@ [-60] 2013-12-12 変更 (石坂）end
//@ [-61] 2014-10-23 追加 (奥野）start
		//// 時計ICエラーカウンタ初期化
		err_cnt.rtc = 0;
//@ [-61] 2014-10-23 追加 (奥野）end
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: エラー情報クリア
  ﾓｼﾞｭｰﾙ番号	: A.4
  機能 			: エラー情報をクリアする
  呼出			: void __Err_Clear( void )
  引数			: なし
  戻り値		: なし
  備考			: なし
****************************************************************************/
void __Err_Clear( void )
{
	mcErrInfoDetail = 0;					/// エラー情報(詳細)
//@ [-60] 2013-12-12 変更 (石坂）start
//@	err_inf.bitinf.rtc = OFF;
	sysinf.watch_err = OFF;					/// 時計ICエラー	←	0:エラー無し
//@ [-60] 2013-12-12 変更 (石坂）end
//@ [-61] 2014-10-23 追加 (奥野）start
	err_cnt.rtc = 0;						/// 時計ICエラーカウンタ初期化
//@ [-61] 2014-10-23 追加 (奥野）end
}
