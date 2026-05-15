/****************************************************************/
/*																*/
/*	機種名		：電子式遮断器MDU「計測表示ユニット」部			*/
/*				：												*/
/*	ファイル名	：i2c_com.c										*/
/*	処理名		：I2C通信プログラム								*/
/*																*/
/*	作成日		：2014-03-27	石坂							*/
/*																*/
/*	改定[-]		：xxxx-xx-xx			 						*/
/*	改定[B]		：2015-02-20 三並								*/
/*	改定[D]		：2016-06-13 三並、正岡、香川					*/
/*																*/
/****************************************************************/

/********************************************************************/
/*	＜変更履歴＞													*/
/*	[-]：シス仕(LND-B1016、LND-B1016-A)対応							*/
/*	[-05] シス仕改定A対応(EEPROMマップ変更、[A5])					*/
/*	[-50] 流用元からの変更(共通)									*/
/*	[-90] 流用元からの変更(I2C通信)									*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[B]：シス仕(LND-B1016-B)対応									*/
/*	[B040] ：FRAM二重化対応											*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[D]：シス仕(LND-B1016-D)対応									*/
/*	[D002] ：メインメニュー画面でMENUを押下で						*/
/*			 計測画面に戻るように変更								*/
/*	[D006] ：LCDの反転表示機能を追加								*/
/*	[D033] ：警報バックライト設定を追加								*/
/*	[D090] ：白色/赤色LED 輝度調整値の初期値を3から4に変更			*/
/*																	*/
/*	<システム試験障害による改定>									*/
/*	[D]：シス仕(LND-B1016-C)、外仕(LND-E1017-D)対応					*/
/*	[D101] ：FRAM読出時のバイト数チェックにて、1バイト読出しを異常と*/
/*			 していたが、正常と扱うように変更。						*/
/*			 [障害通知書番号：N00057]								*/
/*																	*/
/********************************************************************/

/********************************************************************/
/*                  インクルードファイル部                          */
/********************************************************************/
#include	"../extern.h"

/********************************************************************/
/*					マクロ宣言部									*/
/********************************************************************/

//----------------------------------------------
//	EEPROMのデバイス情報のデファイン
//----------------------------------------------

#define		EP_SZ_PAGE_WRITE			(8)						// EEPROMﾍﾟｰｼﾞﾗｲﾄｻｲｽﾞ(8)
#define		EP_SZ_CAP					(256)					// EEPROM記憶容量
#define		EP_SLADD					(0x0050)				// ｽﾚｰﾌﾞｱﾄﾞﾚｽ(1bitシフトされて"0xa0"を出力)

#define		EEP_END_ADR					(EP_SZ_CAP - 1)			// EEPROM最終アドレス
#define		EP_SZ_PAGE_CHK				(0xfff8)				// EEPROMﾍﾟｰｼﾞﾁｪｯｸ用
#define		EP_SZ_PAGE_MASK				(0x0007)				// EEPROMﾍﾟｰｼﾞﾏｽｸ用(該当ﾍﾟｰｼﾞのｱﾄﾞﾚｽ取出し用)

#define		EEP_PS 						(0x00)					// EEPROM	ページセレクト(0x00～0xFF固定)
#define		EEP_PROTECT_PORT			(P1OUT)					// EEPROMﾌﾟﾛﾃｸﾄのﾎﾟｰﾄ
#define		EEP_PROTECT_BIT				(0x80)					// EEPROMﾌﾟﾛﾃｸﾄのﾋﾞｯﾄ位置
#define		EEP_SCL 					(0x20)					// P2.5/UCB0SCL
#define		EEP_SDA 					(0x40)					// P2.6/UCB0SDA
#define		EEPROM_P2_OUT 				(EEP_SCL + EEP_SDA)		// P2機能選択レジスタ０(UCB0SCL/UCB0SDA)をポート
#define		__I2C_DEV_ADDR_MASK			(0x0078)                // ｽﾚｰﾌﾞｱﾄﾞﾚｽ判定用マスク値

//----------------------------------------------
//	EEPROM制御情報のデファイン					
//----------------------------------------------
#define		RUN							((char)0)				// 処理中
#define		COMPLETE					((char)1)				// 完了
#define		CONTINUE					((char)2)				// 次ﾃﾞｰﾀ書込みあり
#define		ERROR						((char)-1)				// 異常発生

// EEPROM書込み完了待ち時間
#define		EEP_MAIN_TM_OUT				(20)					// EEPROMﾀｲﾑｱｳﾄ値(メイン処理用) (20ms)
#define		EEP_MAIN_RD_TM_OUT			(20)					// EEPROMﾀｲﾑｱｳﾄ値(メイン処理用) (20ms)
#define		TIMOUT_EEP_REV_ALL			(20)					// EEPROM全領域受信タイムアウト(20ms)
#define		TIMOUT_EEP_REV  			(20)					// EEPROM個別領域受信タイムアウト(20ms)

#define		EEP_ERR_TM_OUT				(20)					// EEPROMエラー処理ﾀｲﾑｱｳﾄ値 (20ms)
#define		EEP_WR_CMP_TM_OUT			(0)						// EEPROM書込み処理完了待ちﾀｲﾑｱｳﾄ値 (0ms)

#define		EEP_SIZE_SINGLE				((ushort)8)				// 単項目データサイズ
//@ [-05] 2014-10-23 変更(三並) start
//#define		EEP_SIZE_ALL				((ushort)8*4)			// 全領域サイズ
#define		EEP_SIZE_ALL				((ushort)8*9)			// 全領域サイズ
//@ [-05] 2014-10-23 変更(三並) end

#define		STS_W_ST_WR                 (0)	            		// 書込み開始
#define		STS_R_ADR_SND               (0)	                	// 読込みアドレス送信開始
#define		STS_WR_EEP_TOTAL			(3)						// EEPROM書込み or 記憶消去(EEPROM)処理数
#define		STS_RD_EEP_TOTAL			(3)						// EEPROM読込み処理数

//@ [B040] 2015-02-13 追加(三並)start
#define		EEP_SIZE_ACCESSFLG			(2)						// FRAMアクセスフラグデータサイズ
//@ [B040] 2015-02-13 追加(三並)end

//---------------------------------------------------
// モジュール間共通データ関連
//---------------------------------------------------

enum {							// リクエスト
	NOT_REQUEST = 0x00,			//	要求なし
	REQ_DEL_EEP,				//	記憶消去(EEPROM)要求
	REQ_WR_EEP,					//	EEPROM書込み要求
	REQ_RD_EEP,					//	EEPROM読込み要求
	REQ_TOTAL					//	合計
};

/// リトライ回数
#define		ERR_RETRY			((uchar)2)			// リトライ回数
#define		ERR_RETRY_EEP_W		((uchar)1)			// リトライ回数(EEPROM書込み)

//@ [B040] 2015-02-13 追加(三並)start
//@FRAM書込みステータス
enum {
	STS_FRAM_WRITE_START = 0,				//FRAM書込み開始
	STS_FRAM_WRITE_ACCESS_1PAGE_S,			//アクセスフラグ(1ページ)開始書込み
	STS_FRAM_WRITE_DATA_1PAGE,				//データ(1ページ)書込み
	STS_FRAM_WRITE_ACCESS_1PAGE_E,			//アクセスフラグ(1ページ)終了書込み
	STS_FRAM_WRITE_ACCESS_2PAGE_S,			//アクセスフラグ(2ページ)開始書込み
	STS_FRAM_WRITE_DATA_2PAGE,				//データ(2ページ)書込み
	STS_FRAM_WRITE_ACCESS_2PAGE_E,			//アクセスフラグ(2ページ)終了書込み
	STS_FRAM_WRITE_END,						//FRAM書込み完了
	STS_FRAM_WRITE_TOTAL					//FRAM書込み処理数
};
//@FRAM読み込みステータス
enum {
	STS_FRAM_READ_START = 0,				//FRAM読み込み開始
	STS_FRAM_READ_ACCESS_1PAGE,				//アクセスフラグ(1ページ)読み込み
	STS_FRAM_READ_ACCESS_2PAGE,				//アクセスフラグ(2ページ)読み込み
	STS_FRAM_READ_DATA_1PAGE,				//データ(1ページ)読み込み
	STS_FRAM_READ_DATA_2PAGE,				//データ(2ページ)読み込み
	STS_FRAM_READ_ACCESS_1PAGE_S,			//アクセスフラグ(1ページ)開始書込み
	STS_FRAM_READ_DATA_1PAGE_WRITE,			//データ(1ページ)書込み
	STS_FRAM_READ_ACCESS_1PAGE_E,			//アクセスフラグ(1ページ)終了書込み
	STS_FRAM_READ_ACCESS_2PAGE_S,			//アクセスフラグ(2ページ)開始書込み
	STS_FRAM_READ_DATA_2PAGE_WRITE,			//データ(2ページ)書込み
	STS_FRAM_READ_ACCESS_2PAGE_E,			//アクセスフラグ(2ページ)終了書込み
	STS_FRAM_READ_END,						//FRAM読み込み完了
	STS_FRAM_READ_TOTAL						//FRAM読み込み処理数
};
//@FRAMアクセスステータス
enum{
	STS_FRAM_ACT_OFF = 0,					//FRAM未アクセス
	STS_FRAM_ACT_ON							//FRAMアクセス中
};
//@ [B040] 2015-02-13 追加(三並)end

/****************************************/
/*	内部変数構造体						*/
/****************************************/

typedef	struct	_EEP_RW_BUF{	//EEPROM読書き
	ushort		dev;		// デバイスアドレス
	ushort		st;			// 開始アドレス
	ushort		bn;			// バイト数
	uchar		*dat_p;		// データ格納先ポインタ
	ushort		usendnum;	// 書込み完了ﾊﾞｲﾄ数
	ushort		page_w_cnt;	// ページライトサイズ
}EEP_RW_BUF;


typedef	struct	_I2C_STS {							// I2C通信ステータス
	uchar		req;								// リクエスト
	uchar		reserve;							// 予備
	REQ_DETAIL	detail;								// リクエスト詳細
	uchar		retry;								// リトライ回数
	uchar		sts;								// ステータス
}I2C_STS;

typedef	struct	_I2C_EEP_CHK {						// FRAM一致確認情報
	uchar		data;								// 1Byte読込みデータ
	uchar		err_flg;							// エラーフラグ
}I2C_EEP_CHK;


#define	I2C_EEPW_STACK_MAX		(10)				// 10
typedef struct	_I2C_EEP_W_STACK {					// FRAM書込み要求スタック
	REQ_DETAIL	detail[I2C_EEPW_STACK_MAX];			// リクエスト詳細
	uchar	w_pos;									// リクエスト格納位置
	uchar	r_pos;									// リクエスト実行位置
	ushort	num;									// 要求数
}I2C_EEP_W_STACK;

/********************************************************************/
/*      			外部関数宣言部                                  */
/********************************************************************/
//@ [B040] 2015-03-18 追加(三並)start
extern	uchar	get_teiden_flg(void);				//	停電フラグ状態取得処理				<A.2>
//@ [B040] 2015-03-18 追加(三並)end
//@ [D002] 2016-06-21 追加(香川)start
extern	void	init_dispsts_meter_lcd(void);		// LCD表示状態初期化関数				<A.49>
//@ [D002] 2016-06-21 追加(香川)end

/********************************************************************/
/*                  内部関数宣言部  （プロトタイプ宣言）            */
/********************************************************************/
//@[-90] 2014-10-24 変更(吉川) start
//@		char 	i2c_com(ushort type);													// I2C通信プログラム							<1.1>
		char i2c_com(void);																// I2C通信プログラム							<1.1>
//@[-90] 2014-10-24 変更(吉川) end
static	void 	check_request(void);													// リクエスト監視								<1.1.1>
static	void	set_eep_ctrl_req(uchar req, REQ_DETAIL *detail, uchar sts, uchar retry_num);	// FRAM制御リクエスト設定				<1.1.1.1>
//@ [B040] 2015-02-13 削除(三並)start
//@static	char	i2c_wr_eep(void);														// FRAM書込み処理								<1.1.2>
//@static	char	i2c_wr_eep_start(void);													// FRAM書込み制御(書込み開始)					<1.1.2.1>
//@static	char	i2c_build_del(void);													// データ組み立て(消去)							<1.1.2.1.1>
//@static	char	i2c_build_write(void);													// データ組み立て(書込み)						<1.1.2.1.2>
//@static	char	i2c_wr_eep_end_wait(void);												// FRAM書込み制御(書込み中)						<1.1.2.2>
//@static	char	i2c_wr_eep_chk(void);													// FRAM書込み制御(データチェック)				<1.1.2.3>
//@static	char	i2c_rd_eep(void);														// FRAM読出し処理								<1.1.3>
//@static	char	i2c_rd_eep_start(void);													// FRAM読込み制御(書込み開始)					<1.1.3.1>
//@static	char	i2c_rd_eep_end_wait(void);												// FRAM読込み制御(書込み中)						<1.1.3.2>
//@static	char	i2c_rd_eep_chk(void);													// FRAM読込み制御(データチェック)				<1.1.3.3>
//@ [B040] 2015-02-13 削除(三並)end

//@ [B040] 2015-02-13 追加(三並)start
static	char	i2c_wr_eep_ex(void);													// FRAM書込み処理(二重化対応)					<1.1.4>
static	char	i2c_wr_eep_start_ex(void);												// FRAM書込み制御(書込み開始)(二重化対応)		<1.1.4.1>
static	char	i2c_wr_eep_end_wait_ex(void);											// FRAM書込み制御(書込み中)(二重化対応)			<1.1.4.2>
static	char	i2c_wr_eep_chk_ex(void);												// FRAM書込み制御(データチェック)(二重化対応)	<1.1.4.3>
static	char	i2c_rd_eep_ex(void);													// FRAM読出し処理(二重化対応)					<1.1.5>
static	char	i2c_rd_eep_start_ex(void);												// FRAM読込み制御(書込み開始)(二重化対応)		<1.1.5.1>
static	char	i2c_rd_eep_end_wait_ex(void);											// FRAM読込み制御(書込み中)(二重化対応)			<1.1.5.2>
static	char	i2c_rd_eep_chk_ex(void);												// FRAM読込み制御(データチェック)(二重化対応)	<1.1.5.3>
static	char	i2c_fram_wr_start(void);												// FRAM書込み開始処理							<1.1.6.1>
static	char	i2c_fram_wr_acf_s(void);												// FRAM書込みアクセスフラグ開始書込み処理		<1.1.6.2>
static	char	i2c_fram_wr_data(void);													// FRAM書込みデータ書込み処理					<1.1.6.3>
static	char	i2c_fram_wr_acf_e(void);												// FRAM書込みアクセスフラグ終了書込処理み		<1.1.6.4>
static	char	i2c_fram_wr_end(void);													// FRAM書込み完了処理							<1.1.6.5>
static	char	i2c_fram_rd_start(void);												// FRAM読み込み開始処理							<1.1.7.1>
static	char	i2c_fram_rd_acf(void);													// FRAM読み込みアクセスフラグ読み込み処理		<1.1.7.2>
static	char	i2c_fram_rd_data(void);													// FRAM読み込みデータ読み込み処理				<1.1.7.3>
static	char	i2c_fram_rdwr_acf_s(void);												// FRAM読み込みアクセスフラグ開始書込み処理		<1.1.7.4>
static	char	i2c_fram_rdwr_data(void);												// FRAM読み込みデータ書込み処理					<1.1.7.5>
static	char	i2c_fram_rdwr_acf_e(void);												// FRAM読み込みアクセスフラグ終了書込み処理		<1.1.7.6>
static	char	i2c_fram_rd_end(void);													// FRAM読み込み完了処理							<1.1.7.7>
static	void	i2c_fram_rd_err_reset(uchar eeprom_rw);									// FRAM読み込みエラー時の初期化処理				<1.1.7.8>
//@ [B040] 2015-02-13 追加(三並)end

		void	ini_i2c_com(void);														// I2C通信プログラム(イニシャル)				<1.2>
static	void	i2c_ini_data(void);														// 共通データ初期化								<1.2.1>
		void 	int_ucb0rx(void);														// UCB0RX(I2C MODE)割込み処理					<1.3>
		void 	int_ucb0tx(void);														// UCB0TX(I2C MODE)割込み処理					<1.4>
		void 	int_ucb0err(void);														// UCB0ERR(I2C MODE)割込み処理					<1.5>
static	void	i2c_mode_set(ushort dev);												// I2C0ｲﾝﾀﾌｪｰｽ初期設定							<A.1>
//@ [-50] 2014-09-30 変更(吉井) start
//@		void	wait_us(uchar wait);													// us待ちタイマ									<Z.x>
//@ [-50] 2014-09-30 変更(吉井) end

static	void	LIB_fram_reset(void);													// FRAMリセット									<Z.1>
static	uchar	LIB_eep_wr_main_start(ushort st,ushort bn,uchar *dat_p,ushort ps);		// FRAM書込み(メイン処理)開始					<Z.2>
static	char	eep_wr_adr_chk(ushort st,ushort bn);									// FRAM書込みアドレスチェック					<Z.2.1>
static	void	LIB_i2c_wr_main_ctl(void);												// I2C書込み(メイン処理)						<Z.3>
static	void	i2c_wr_start(ushort dev,ushort st,ushort bn,uchar *dat_p,ushort i2c_wr_cnt,ushort *page_w_cnt);
																						// I2C書込み開始処理							<Z.3.1>
static	char	i2c_wr_send_wait(void);													// I2C書込み送信終了待ち処理					<Z.3.2>
static	char	i2c_wr_stop_wait(void);													// I2C書込みｽﾄｯﾌﾟｺﾝﾃﾞｨｼｮﾝ出力待ち				<Z.3.3>
static	uchar	i2c_wr_write_wait_main(ushort dev,ushort st,ushort bn,uchar *dat_p,ushort *i2c_wr_cnt,ushort page_w_cnt);
																						// I2C書込み完了待ち							<Z.3.4>

static	uchar	LIB_eep_rd_main_start(ushort st,ushort bn,uchar *dat_p,ushort ps);		// FRAM読出し(メイン処理)開始					<Z.4>
static	char	eep_rd_adr_chk(ushort st,ushort bn);									// FRAM読出しアドレスチェック					<Z.4.1>
static	void	LIB_i2c_rd_main_ctl(void);												// I2C読出し(メイン処理)						<Z.5>
static	uchar	i2c_rd_start(ushort dev,ushort st,ushort bn,uchar *dat_p);				// I2C読出し開始処理							<Z.5.1>
static	char	i2c_rd_adr_tx_wait_main(void);											// I2C読出しアドレス送信待ち処理（メイン処理）	<Z.5.2>
static	char	i2c_rd_rcv_wait_main(void);												// I2C読出し完了待ち処理（メイン処理）			<Z.5.3>
static	char	i2c_rd_stop_wait_main(void);											// I2C読出しｽﾄｯﾌﾟｺﾝﾃﾞｨｼｮﾝ出力待ち（メイン処理）	<Z.5.4>


//@[-90] 2014-10-24 変更(吉川) start
//@		uchar	LIB_rtc_wr_main_start(ushort dev, uchar wlen, uchar *pwdata);			// RTC書込み(メイン処理)開始					<Z.6>
//@		uchar	LIB_i2c_wr_main_check(void);											// I2Cライトシーケンスチェック					<Z.6.1>
//@		uchar	LIB_rtc_rd_main_start(ushort dev, uchar rlen, uchar *prdata);			// RTC読出し(メイン処理)開始					<Z.7>
//@		uchar	LIB_i2c_rd_main_check(void);											// I2Cリードシーケンスチェック					<Z.7.1>
		char	LIB_rtc_wr_req(ushort dev, uchar wlen, uchar *pwdata);					// RTC書込み要求								<Z.6>
		char	LIB_rtc_rd_req(ushort dev, uchar rlen, uchar *prdata);					// RTC読出し要求								<Z.7>
//@[-90] 2014-10-24 変更(吉川) end

//@[-90] 2014-10-24 削除(吉川) start
//@static	uchar	LIB_i2c_Check(void);												// I2Cバスチェック								<A.2>
//@[-90] 2014-10-24 削除(吉川) end
static	uchar	__i2c_wr_main_start(ushort dev, ushort st, ushort bn, uchar *dat_p);	// I2Cライトシーケンス開始						<A.3>
static	uchar	__i2c_rd_main_start(ushort dev, ushort st, ushort bn, uchar *dat_p);	// I2Cリードシーケンス開始						<A.4>


/********************************************************************/
/*					プログラム間共通データ							*/
/********************************************************************/

/********************************************************************/
/*					モジュール間共通データ							*/
/********************************************************************/
__no_init	static		I2C_STS			i2c_sts;					// I2C通信ステータス
__no_init	static		I2C_EEP_CHK		i2c_eep_chk;				// FRAM一致確認情報
__no_init	static		I2C_EEP_W_STACK	i2c_eep_w_stack;			// FRAM書込み要求スタック

__no_init	static		EEP_RW_BUF		eep_rw_buf;					// EEPROM読書き用ワーク
//static		ushort			ps_date;							// ページセレクトデータ

__no_init	static		uchar			fram_reset_req;				// FRAMリセット要求

//@ [B040] 2015-02-13 追加(三並)start
__no_init	static		uchar			fram_access_sts;			// FRAMアクセスステータス
__no_init	static		uchar			fram_access_rtry;			// FRAMアクセスリトライ
__no_init	static		ushort			fram_access_flg1;			// FRAMアクセスフラグ(1ページ)
__no_init	static		ushort			fram_access_flg2;			// FRAMアクセスフラグ(2ページ)
//@ [B040] 2015-02-13 追加(三並)end

/********************************************************************/
/*					テーブル宣言部									*/
/********************************************************************/
//==================================================================
//	I2C通信プログラム処理テーブル
//==================================================================
typedef char (*i2c_fun)(void);				//char -> (*i2c_fun)

//@ [B040] 2015-02-13 変更(三並)start
//@static const i2c_fun i2c_main_tbl[REQ_TOTAL - 1] =
//@{
//@	//	I2C通信ステータス【リクエスト】= 1:記憶消去(FRAM)要求	FRAM書込み処理	<1.1.2>
//@	&i2c_wr_eep,
//@	//	I2C通信ステータス【リクエスト】= 2:FRAM書込み要求		FRAM書込み処理	<1.1.2>
//@	&i2c_wr_eep,
//@	//	I2C通信ステータス【リクエスト】= 3:FRAM読込み要求		FRAM読込み処理	<1.1.3>
//@	&i2c_rd_eep,
//@};
static const i2c_fun i2c_main_tbl_ex[REQ_TOTAL - 1] =
{
	//	I2C通信ステータス【リクエスト】= 1:記憶消去(FRAM)要求	FRAM書込み処理(二重化対応)	<1.1.4>
	&i2c_wr_eep_ex,
	//	I2C通信ステータス【リクエスト】= 2:FRAM書込み要求		FRAM書込み処理(二重化対応)	<1.1.4>
	&i2c_wr_eep_ex,
	//	I2C通信ステータス【リクエスト】= 3:FRAM読込み要求		FRAM読込み処理(二重化対応)	<1.1.5>
	&i2c_rd_eep_ex
};
//@ [B040] 2015-02-13 変更(三並)end

//==================================================================
//	FRAM書込み制御テーブル
//==================================================================
typedef char (*eep_wt_fun)(void);			//char -> (*eep_wt_fun)

//@ [B040] 2015-02-13 変更(三並)start
//@static const eep_wt_fun eep_wt_tbl[STS_WR_EEP_TOTAL] =
//@{												//	I2C通信ステータス【ステータス】		実行モジュール
//@	&i2c_wr_eep_start,							//	 0:書込み開始						FRAM書込み制御(書込み開始)				<1.1.2.1>
//@	&i2c_wr_eep_end_wait,						//	 1:書込み中							FRAM書込み制御(書込み中)				<1.1.2.2>
//@	&i2c_wr_eep_chk								//	 2:書込みデータチェック				FRAM書込み制御(データチェック)			<1.1.2.3>
//@};
//@FRAM２重化のため追加
static const eep_wt_fun eep_wt_tbl_ex[STS_WR_EEP_TOTAL] =
{												//	I2C通信ステータス【ステータス】		実行モジュール
	&i2c_wr_eep_start_ex,						//	 0:書込み開始						FRAM書込み制御(書込み開始)(二重化対応)		<1.1.4.1>
	&i2c_wr_eep_end_wait_ex,					//	 1:書込み中							FRAM書込み制御(書込み中)(二重化対応)		<1.1.4.2>
	&i2c_wr_eep_chk_ex							//	 2:書込みデータチェック				FRAM書込み制御(データチェック)(二重化対応)	<1.1.4.3>
};

//@FRAM書込み処理テーブル
static const eep_wt_fun fram_wt_tbl[STS_FRAM_WRITE_TOTAL] =
{												//	FRAM書込みステータス【ステータス】		実行モジュール
    &i2c_fram_wr_start,							//	 0:FRAM書込み開始						FRAM書込み開始処理							<1.1.6.1>
	&i2c_fram_wr_acf_s,							//	 1:アクセスフラグ(1ページ)開始書込み	FRAM書込みアクセスフラグ開始書込み処理		<1.1.6.2>
	&i2c_fram_wr_data,							//	 2:データ(1ページ)書込み				FRAM書込みデータ書込み処理					<1.1.6.3>
	&i2c_fram_wr_acf_e,							//	 3:アクセスフラグ(1ページ)終了書込み	FRAM書込みアクセスフラグ終了書込み処理		<1.1.6.4>
	&i2c_fram_wr_acf_s,							//	 4:アクセスフラグ(2ページ)開始書込み	FRAM書込みアクセスフラグ開始書込み処理		<1.1.6.2>
	&i2c_fram_wr_data,							//	 5:データ(2ページ)書込み				FRAM書込みデータ書込み処理					<1.1.6.3>
	&i2c_fram_wr_acf_e,							//	 6:アクセスフラグ(2ページ)終了書込み	FRAM書込みアクセスフラグ終了書込み処理		<1.1.6.4>
	&i2c_fram_wr_end							//	 7:FRAM書込み完了						FRAM書込み完了処理							<1.1.6.5>
};
//@ [B040] 2015-02-13 変更(三並)end


//==================================================================
//	FRAM読込み制御テーブル
//==================================================================
typedef char (*eep_rd_fun)(void);			//char -> (*eep_rd_fun)

//@ [B040] 2015-02-13 変更(三並)start
//@static const eep_rd_fun eep_rd_tbl[STS_RD_EEP_TOTAL] =
//@{												//	I2C通信ステータス【ステータス】		実行モジュール
//@	&i2c_rd_eep_start,							//	 0:書込み開始						FRAM読込み制御(読込み開始)				<1.1.3.1>
//@	&i2c_rd_eep_end_wait,						//	 1:書込み中							FRAM読込み制御(読込み中)				<1.1.3.2>
//@	&i2c_rd_eep_chk								//	 2:書込みデータチェック				FRAM読込み制御(データチェック)			<1.1.3.3>
//@};
//@FRAM２重化のため追加
static const eep_rd_fun eep_rd_tbl_ex[STS_RD_EEP_TOTAL] =
{												//	I2C通信ステータス【ステータス】		実行モジュール
	&i2c_rd_eep_start_ex,						//	 0:読み込み開始						FRAM読込み制御(読込み開始)(二重化対応)		<1.1.5.1>
	&i2c_rd_eep_end_wait_ex,					//	 1:読み込み中						FRAM読込み制御(読込み中)(二重化対応)		<1.1.5.2>
	&i2c_rd_eep_chk_ex							//	 2:読み込みデータチェック			FRAM読込み制御(データチェック)(二重化対応)	<1.1.5.3>
};
//@FRAM読み込み処理テーブル
static const eep_rd_fun fram_rd_tbl[STS_FRAM_READ_TOTAL] =
{												//	FRAM読み込みステータス【ステータス】		実行モジュール
	&i2c_fram_rd_start,							//	 0:FRAM読み込み開始							FRAM読み込み開始処理						<1.1.7.1>
	&i2c_fram_rd_acf,							//	 1:アクセスフラグ(1ページ)読み込み			FRAM読み込みアクセスフラグ読み込み処理		<1.1.7.2>
	&i2c_fram_rd_acf,							//	 2:アクセスフラグ(1ページ)読み込み			FRAM読み込みアクセスフラグ読み込み処理		<1.1.7.2>
	&i2c_fram_rd_data,							//	 3:データ(1ページ)読み込み					FRAM読み込みデータ読み込み処理				<1.1.7.3>
	&i2c_fram_rd_data,							//	 4:データ(2ページ)読み込み					FRAM読み込みデータ読み込み処理				<1.1.7.3>
	&i2c_fram_rdwr_acf_s,						//	 5:アクセスフラグ(1ページ)開始書込み		FRAM読み込みアクセスフラグ開始書込み処理	<1.1.7.4>
	&i2c_fram_rdwr_data,						//	 6:データ(2ページ)書込み					FRAM読み込みデータ書込み処理				<1.1.7.5>
	&i2c_fram_rdwr_acf_e,						//	 7:アクセスフラグ(1ページ)終了書込み		FRAM読み込みアクセスフラグ終了書込み処理	<1.1.7.6>
	&i2c_fram_rdwr_acf_s,						//	 8:アクセスフラグ(2ページ)開始書込み		FRAM読み込みアクセスフラグ開始書込み処理	<1.1.7.4>
	&i2c_fram_rdwr_data,						//	 9:データ(2ページ)書込み					FRAM読み込みデータ書込み処理				<1.1.7.5>
	&i2c_fram_rdwr_acf_e,						//	10:アクセスフラグ(2ページ)終了書込み		FRAM読み込みアクセスフラグ終了書込み処理	<1.1.7.6>
	&i2c_fram_rd_end							//	11:FRAM読み込み完了							FRAM読み込み完了処理						<1.1.7.7>
};
//@ [B040] 2015-02-13 変更(三並)end


//===================================================================
//	FRAMオーダーフレーム作成テーブル
//===================================================================
typedef struct _EEP_ORDF_TBL{				//FRAMテーブル
	ushort		size;						//	データサイズ
//@ [B040] 2015-02-13 変更(三並)start
//@	uchar		adr;						//	アドレス
	ushort		adr;						//	アドレス
	ushort		adr2;						//	アドレス(2ページ目)
	ushort		access;						//	アクセスフラグ(1ページ目)
	ushort		access2;					//	アクセスフラグ(2ページ目)
//@ [B040] 2015-02-13 変更(三並)end
	uchar		*data;						//	データアドレス
} EEP_ORDF_TBL;

static const EEP_ORDF_TBL eep_ordf_tbl[REQ_EEP_TOTAL] =
{
//@ [B040] 2015-02-13 変更(三並)start
//@	//	size		adr			data
//@	{
//@		6,			0x00,		(uchar *)&lcd_set.lcd1			// 0:LCD設定値
//@	},{
//@		8,			0x08,		(uchar *)&lcd_set.lcd2			// 1:LED輝度調整値
//@	},{
//@		8,			0x10,		(uchar *)&dispsts.meter.lcd		// 2:表示状態記憶値
//@	},{
//@		2,			0x18,		(uchar *)&err_status			// 3:エラー情報
//@	},{
//@//@ [-05] 2014-10-23 変更(三並) start
//@//@		0,			0x00,		(uchar *)NULL					// 4:全領域（adrのみ使用）
//@//@	},{
//@//@		0,			0x00,		(uchar *)NULL					// 5:指定領域（未使用）
//@//@	}
//@		2,			0x20,		(uchar *)&lcd_set.lcd3.meter_view										// 4:ITEM表示有無設定状態記憶値
//@	},{
//@		6,			0x28,		(uchar *)&lcd_set.lcd3.meter_free_sel[SET_DSP_FREE_14PL][SET_FREE_ITEM]	// 5:FREE画面登録内容記憶(1ページ)
//@	},{
//@		6,			0x30,		(uchar *)&lcd_set.lcd3.meter_free_sel[SET_DSP_FREE_24PL][SET_FREE_ITEM]	// 6:FREE画面登録内容記憶(2ページ)
//@	},{
//@		6,			0x38,		(uchar *)&lcd_set.lcd3.meter_free_sel[SET_DSP_FREE_34PL][SET_FREE_ITEM]	// 7:FREE画面登録内容記憶(3ページ)
//@	},{
//@		6,			0x40,		(uchar *)&lcd_set.lcd3.meter_free_sel[SET_DSP_FREE_44PL][SET_FREE_ITEM]	// 8:FREE画面登録内容記憶(4ページ)
//@	},{
//@		0,			0x00,		(uchar *)NULL					// 9:全領域（adrのみ使用）
//@	},{
//@		0,			0x00,		(uchar *)NULL					// 10:指定領域（未使用）
//@	}
//@//@ [-05] 2014-10-23 変更(三並) end
	//	size	adr			adr2		access		access2		data		
{
//@ [D006] 2016-06-10 変更(正岡) start
//@		6,		0x002A,		0x042A,		0x0028,		0x0428,		(uchar *)&lcd_set.lcd1															// 0:LCD設定値
		8,		0x002A,		0x042A,		0x0028,		0x0428,		(uchar *)&lcd_set.lcd1															// 0:LCD設定値
//@ [D006] 2016-06-10 変更(正岡) end
},{
		8,		0x004A,		0x044A,		0x0048,		0x0448,		(uchar *)&lcd_set.lcd2															// 1:LED輝度調整値
},{
		8,		0x006A,		0x046A,		0x0068,		0x0468,		(uchar *)&dispsts.meter.lcd														// 2:表示状態記憶値
},{
		2,		0x008A,		0x048A,		0x0088,		0x0488,		(uchar *)&err_status															// 3:エラー情報
},{
		2,		0x00AA,		0x04AA,		0x00A8,		0x04A8,		(uchar *)&lcd_set.lcd3.meter_view												// 4:ITEM表示有無設定状態記憶値
},{
		6,		0x00CA,		0x04CA,		0x00C8,		0x04C8,		(uchar *)&lcd_set.lcd3.meter_free_sel[SET_DSP_FREE_14PL][SET_FREE_ITEM]			// 5:FREE画面登録内容記憶(1ページ)
},{
		6,		0x00EA,		0x04EA,		0x00E8,		0x04E8,		(uchar *)&lcd_set.lcd3.meter_free_sel[SET_DSP_FREE_24PL][SET_FREE_ITEM]			// 6:FREE画面登録内容記憶(2ページ)
},{
		6,		0x010A,		0x050A,		0x0108,		0x0508,		(uchar *)&lcd_set.lcd3.meter_free_sel[SET_DSP_FREE_34PL][SET_FREE_ITEM]			// 7:FREE画面登録内容記憶(3ページ)
},{
		6,		0x012A,		0x052A,		0x0128,		0x0528,		(uchar *)&lcd_set.lcd3.meter_free_sel[SET_DSP_FREE_44PL][SET_FREE_ITEM]			// 8:FREE画面登録内容記憶(4ページ)
},{
		0,		0x0000,		0x0000,		0x0000,		0x0000,		(uchar *)NULL																	// 9:全領域（adrのみ使用）
},{
		0,		0x0000,		0x0000,		0x0000,		0x0000,		(uchar *)NULL																	// 10:指定領域（未使用）

}
//@ [B040] 2015-02-13 変更(三並)end
};

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: I2C通信プログラム											
   ﾓｼﾞｭｰﾙ番号	: 1.1														
   機能 		: I2Cインターフェースを介してFRAMの制御を行う。				
   呼出し		: void i2c_com(void)										
   引数			: なし														
   戻り値		:  1  正常終了												
 				   2  処理継続												
 				  -1  異常発生												
   備考			: 終了するまで、はまり込みで処理を行う。					
 ****************************************************************************/
//@[-90] 2014-10-24 変更(吉川) start
//@ FRAM・RTCの処理でI2C通信を使用するが、はまり込みなしの処理中にはまり込み処理が実行された場合、
//@ はまり込みなし処理の要求元に処理結果が返らず、はまり込み処理自体もバス使用中が解除されないままとなり、
//@ 互いに動作が完了しない事象が発生する為、はまり込み処理のみに変更する。
//@	char i2c_com(
//@	ushort type								//処理種別
//@	)
char i2c_com(void)
//@[-90] 2014-10-24 変更(吉川) end
{
	char	ret_proc = RET_COMPLETE;	/// ローカルデータ：処理結果

//@ [B040] 2015-03-18 追加(三並)start
	///【停電フラグ状態取得処理を実行し結果、停電の場合】
	if(get_teiden_flg() == TEISTS_TEIDEN)
	{
		////正常終了にて関数終了
		return(RET_COMPLETE);
	}
//@ [B040] 2015-03-18 追加(三並)end
	///【FRAMリセット要求がON】
	if(fram_reset_req == ON)
	{
		//// 【Write/Readステータスがアイドル→シーケンスが開始していない、または、終了している。】
		if( ( i2c_ctl_inf.main_proc.wr_sts == EEP_MAIN_WR_IDLE ) &&
			( i2c_ctl_inf.main_proc.rd_sts == EEP_MAIN_RD_IDLE ) )
		{
			///// FRAMリセット		<Z.1>
			LIB_fram_reset();
			fram_reset_req = OFF;
		}
	}

	///【停電時は現在スタックしているFRAM書込み要求は破棄する】
	if (TEISTS_TEIDEN == sig_inf.teiden_sts)
	{
//@[-90] 2014-10-24 追加(吉川) start
		/// 停電発生後は内部通信(UART3)切断・LCD電源切断が行われる為、
		/// 停電状態でFRAM書込み要求(本関数コール)が行われることはない。
//@[-90] 2014-10-24 追加(吉川) end
		i2c_eep_w_stack.num = 0;
	}

	///	リクエスト監視
	check_request();				/// リクエスト監視	<1.1.1>

	///【リクエスト要求に対する処理を行う】
	if((i2c_sts.req >= REQ_DEL_EEP) && (i2c_sts.req <= REQ_RD_EEP))		/// 要求範囲が1～3なら実施
	{
//@[-90] 2014-10-24 削除(吉川) start
//@		////【はまり込み指定の場合】
//@		if (ON == type)
//@		{
//@[-90] 2014-10-24 削除(吉川) end
		///// 処理が完了／異常発生となるまで繰り返し実行
		ret_proc = RET_CONTINUE;
		/////Loop 1 start
		while (ret_proc == RET_CONTINUE)
		{
			LIB_wdt_reset();				////// WDTリセット				<Z.x>
//@ [B040] 2015-02-13 変更(三並)start
//@			////// FRAM書込み処理					<1.1.2>
//@			////// FRAM読込み処理					<1.1.3>
//@			ret_proc = i2c_main_tbl[(i2c_sts.req-1)]();
			//////【停電フラグ状態取得処理を実行し結果、停電の場合】
			if(get_teiden_flg() == TEISTS_TEIDEN)
			{
				/////// 処理結果を正常終了とする。
				ret_proc = RET_COMPLETE;
				/////// Loop 1 end
				break;
			}
			/////【その他】
			else
			{
				///////FRAM書込み処理(二重化対応)	<1.1.4>
				///////FRAM読込み処理(二重化対応)	<1.1.5>
				ret_proc = i2c_main_tbl_ex[(i2c_sts.req-1)]();
			}
//@ [B040] 2015-02-13 変更(三並)end

			LIB_i2c_wr_main_ctl();			////// I2C書込み(メイン処理)	<Z.3>
			LIB_i2c_rd_main_ctl();			////// I2C読出し(メイン処理)	<Z.5>
		/////Loop 1 end
		}
//@[-90] 2014-10-24 削除(吉川) start
//@		}
//@		////【はまり込みなし指定の場合】
//@		else
//@		{
//@			///// FRAM書込み処理					<1.1.2>
//@			///// FRAM読込み処理					<1.1.3>
//@			ret_proc = i2c_main_tbl[(i2c_sts.req-1)]();
//@		}
//@		////【処理が完了してない】
//@		if (RET_CONTINUE != ret_proc)
//@		{
//@[-90] 2014-10-24 削除(吉川) end
		/////【エラー情報の設定】
		if (RET_COMPLETE != ret_proc)
		{
			/////FRAMリセット要求がON
			fram_reset_req = ON;

			//////【読込みエラー】
			if (REQ_RD_EEP == i2c_sts.req)
			{
				err_cnt.eeprom_rd++;		/////// FRAM読出しエラーカウンタ＋１更新
			}
			//////【書込みエラー】
			else
			{
				err_cnt.eeprom_wr++;		/////// FRAM書込みエラーカウンタ＋１更新
			}
		}
		/////【その他】
		else
		{
			//////【読み込みエラー】
			if (REQ_RD_EEP == i2c_sts.req)
			{
				err_cnt.eeprom_rd = 0;		/////// FRAM読出しエラーカウンタクリア
			}
			//////【その他】
			else
			{
				err_cnt.eeprom_wr = 0;		/////// FRAM書込みエラーカウンタクリア
			}
		}
//@[-90] 2014-10-24 削除(吉川) start
//@		}
//@[-90] 2014-10-24 削除(吉川) end
	}
//@[-90] 2014-10-24 削除(吉川) start
//@	///【処理が完了してない】
//@	if (RET_CONTINUE != ret_proc)
//@	{
//@[-90] 2014-10-24 削除(吉川) end
	////I2C通信ステータスを初期化
	i2c_sts.req		= NOT_REQUEST;
	memset(&i2c_sts.detail, 0x00, (uchar)sizeof(REQ_DETAIL));
//@[-90] 2014-10-24 削除(吉川) start
//@	}
//@[-90] 2014-10-24 削除(吉川) end

	///return(ret_proc)
	return (ret_proc);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: リクエスト監視											
   ﾓｼﾞｭｰﾙ番号	: 1.1.1														
   機能 		: リクエスト要求を監視する。								
   呼出し		: void check_request(void)									
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void check_request(void)
{
	///【FRAM書込み要求】
	if (ON == req_inf.request.eeprom_write)
	{
		////【書込み要求をスタックする】
		if (i2c_eep_w_stack.num < I2C_EEPW_STACK_MAX)
		{
			req_inf.request.eeprom_write = OFF;
			///// リクエスト詳細をスタック
			memcpy(&i2c_eep_w_stack.detail[i2c_eep_w_stack.w_pos], &req_inf.req_detail, sizeof(REQ_DETAIL));
			///// 格納位置を更新
			i2c_eep_w_stack.w_pos++;
			/////【FRAM書込み要求スタックが格納位置以下】
			if (I2C_EEPW_STACK_MAX <= i2c_eep_w_stack.w_pos)
			{
				i2c_eep_w_stack.w_pos = 0;
			}
			///// 格納数を更新
			i2c_eep_w_stack.num++;
		}
	}

	///【処理中はリクエスト保留】
	if (NOT_REQUEST != i2c_sts.req)
	{
		////return
		return;
	}

	///【記憶消去(FRAM)要求】
	if (ON == req_inf.request.del_eeprom)
	{
		req_inf.request.del_eeprom = OFF;
		set_eep_ctrl_req(REQ_DEL_EEP,					//// FRAM制御リクエスト設定 <1.1.1.1>
						 &req_inf.req_detail,
						 STS_W_ST_WR,
						 ERR_RETRY_EEP_W);
	}
	///【FRAM書込み要求】
	else if (0 <  i2c_eep_w_stack.num)
	{
		set_eep_ctrl_req(REQ_WR_EEP,					//// FRAM制御リクエスト設定 <1.1.1.1>
						 &i2c_eep_w_stack.detail[i2c_eep_w_stack.r_pos],
						 STS_W_ST_WR,
						 ERR_RETRY_EEP_W);
		//// 実行位置を更新
		i2c_eep_w_stack.r_pos++;
		////【FRAM書込み要求スタックがリクエスト実行位置以下】
		if (I2C_EEPW_STACK_MAX <= i2c_eep_w_stack.r_pos)
		{
			i2c_eep_w_stack.r_pos = 0;
		}
		//// 格納数を更新
		i2c_eep_w_stack.num--;
	}
	///【FRAM読込み要求】
	else if (ON == req_inf.request.eeprom_read)
	{
		req_inf.request.eeprom_read = OFF;
		set_eep_ctrl_req(REQ_RD_EEP,					//// FRAM制御リクエスト設定 <1.1.1.1>
						 &req_inf.req_detail,
						 STS_R_ADR_SND,
						 ERR_RETRY);
	}
	///【その他】
	else
	{
		//// リクエストなし
	}
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: FRAM制御リクエスト設定									
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.1													
   機能 		: FRAM制御要求の開始設定を行う。							
   呼出し		: void set_eep_ctrl_req(uchar req, REQ_DETAIL *detail,		
 										uchar sts, uchar retry_num)			
   引数			: リクエスト												
 					・REQ_DEL_EEP	記憶消去(FRAM)要求						
 					・REQ_WR_EEP	FRAM書込み要求							
 					・REQ_RD_EEP	FRAM読込み要求							
 				  リクエスト詳細											
 					・リクエスト情報(リクエスト詳細)の内容					
 				  ステータス												
 					・STS_W_ST_WR	書込み開始								
 					・STS_R_ADR_SND	読込みアドレス送信開始					
 				  リトライ回数												
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void	set_eep_ctrl_req(
uchar req, 							//リクエスト
REQ_DETAIL *detail, 				//リクエスト詳細
uchar sts, 							//ステータス
uchar retry_num						//リトライ回数
)
{
	i2c_sts.req		= req;
	memcpy(&i2c_sts.detail, detail, sizeof(REQ_DETAIL));
	i2c_sts.sts		= sts;
	i2c_sts.retry	= retry_num;


//@ [B040] 2015-02-13 追加(三並)start
	///FRAM処理ステータスを初期化
	fram_access_sts = STS_FRAM_WRITE_START;	//@ 0 (STS_FRAM_READ_STARTも同値)
	/// FRAMアクセスフラグ(1ページ)をFRAM未アクセスにする。
	fram_access_flg1 = STS_FRAM_ACT_OFF;
	/// FRAMアクセスフラグ(2ページ)をFRAM未アクセスにする。
	fram_access_flg2 = STS_FRAM_ACT_OFF;
	/// FRAMアクセスリトライへ１をセットする。
	fram_access_rtry = 1;
//@ [B040] 2015-02-13 追加(三並)end
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: FRAM書込み処理(二重化対応)								
   ﾓｼﾞｭｰﾙ番号	: 1.1.4														
   機能 		: 指定されたアドレスのFRAM書込みを行う。					
   呼出し		: char	i2c_wr_eep_ex(void)									
   引数			: なし														
   戻り値		: 処理結果													
 					・RET_COMPLETE	完了									
 					・RET_CONTINUE	処理継続								
 					・RET_ERROR		異常発生								
   備考			: なし														
 ****************************************************************************/
//@ [B040] 2015-02-13 変更(三並)start
//@char	i2c_wr_eep(void)
char	i2c_wr_eep_ex(void)
//@ [B040] 2015-02-13 変更(三並)end
{
	char	ret_proc;		///ローカルデータ：処理結果

//@ [B040] 2015-02-13 変更(三並)start
//@	ret_proc = RET_NON;
	/// 戻り値：処理継続
	ret_proc = RET_CONTINUE;
//@ [B040] 2015-02-13 変更(三並)end

//@ [B040] 2015-02-13 追加(三並)start
	/// 【オール指定されている場合】
	if (i2c_sts.detail.eeprom_rw ==  EEP_ALL_PAGE)	
	{
		////提供なしの為、イリーガルとする。
		ret_proc = RET_ERROR;		//// 異常発生
	}
	/// 【オーダー指定されている場合】
	else if (i2c_sts.detail.eeprom_rw == EEP_ORDER_AREA)
	{
//@ [B040] 2015-02-13 追加(三並)end
		////【I2C通信ステータスが EEPROM書込み or 記憶消去(EEPROM)処理数 未満】
		if(i2c_sts.sts < STS_WR_EEP_TOTAL)
		{
			///// 書込み共通処理実行
//@ [B040] 2015-02-13 変更(三並)start
//@			ret_proc = eep_wt_tbl[i2c_sts.sts]();
			ret_proc = eep_wt_tbl_ex[i2c_sts.sts]();
//@ [B040] 2015-02-13 変更(三並)end
			/////【処理実行後、エラーが発生した場合はリトライ回数分同じ処理を行う】
			if(ret_proc == RET_ERROR)
			{
				//////【リトライ回数が0以外】
				if(i2c_sts.retry != 0)
				{
					i2c_sts.retry--;				////// リトライ回数更新
					ret_proc = RET_CONTINUE;		////// 戻り値：処理継続
					i2c_sts.sts = 0;				////// 処理ステータス初期化
				}
			}
		}
		////【その他】
		else
		{
			///// イリーガル
			ret_proc = RET_ERROR;		//// 異常発生
		}
//@ [B040] 2015-02-13 追加(三並)start
	}
	///【その他】
	else
	{
		////【FRAMアクセスステータスがFRAM書込み処理数より小さい場合】
		if( fram_access_sts < STS_FRAM_WRITE_TOTAL)
		{
			/////FRAM書込み処理を実行する。
			ret_proc = fram_wt_tbl[fram_access_sts]();
		}
		////【その他】
		else
		{
			///// イリーガル
			ret_proc = RET_ERROR;		///// 異常発生
		}
	}
//@ [B040] 2015-02-13 追加(三並)end

	///return(ret_proc)
	return(ret_proc);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: FRAM書込み制御(書込み開始)(二重化対応)					
   ﾓｼﾞｭｰﾙ番号	: 1.1.4.1													
   機能 		: FRAMへの書込みを開始する。								
   呼出し		: 	char	i2c_wr_eep_start_ex(void)							
   引数			: 処理結果													
   戻り値		: 処理結果													
 					・RET_COMPLETE	完了									
 					・RET_CONTINUE	処理継続								
 					・RET_ERROR		異常発生								
   備考			: 開始アドレスが２バイトに拡張により開始アドレスとページセレクトに
 				  分ける必要がある為、以下のようにふるまうこととする。
 				  開始アドレス下位１バイト = 開始アドレス
 				  開始アドレス上位１バイト = ページセレクト
 ****************************************************************************/
//@ [B040] 2015-02-13 変更(三並)start
//@char	i2c_wr_eep_start(void)
//@{
//@	char		ret_proc;				///	ローカルデータ：処理結果
//@
//@	ret_proc = RET_CONTINUE;
//@
//@	///【記憶消去(FRAM)要求の場合】
//@	if(i2c_sts.req <= REQ_DEL_EEP)
//@	{
//@		ret_proc = i2c_build_del();						//// データ組み立て(消去) 	<1.1.2.1.1>
//@	}
//@	///【FRAM書込み要求の場合】
//@	else
//@	{
//@		ret_proc = i2c_build_write();					//// データ組み立て(書込み)	<1.1.2.1.2>
//@	}
//@	///【処理が完了】
//@	if (RET_CONTINUE == ret_proc)
//@	{
//@//		//	送信タイムアウト25msを設定する
//@//		LIB_d_com_tim_write_1ms(D_TIM_1MS_EEPROM_CNT, TIMOUT_EEP_SEND);		// 汎用タイマライト(1ms毎)
//@//		//	ステータスを更新する
//@		i2c_sts.sts++;
//@	}
//@	///return(ret_proc)
//@	return(ret_proc);
//@}
char	i2c_wr_eep_start_ex(void)
{
	char		ret_proc;				///	ローカルデータ：処理結果
	uchar		ret;					///	ローカルデータ：ステータス

	///	書込みデータを初期化する。
	memset(&i2c_ctl_inf.tx_buf[0], 0x00, EEP_SIZE_SINGLE);

	///【記憶消去(FRAM)要求以外の場合】
	if(i2c_sts.req != REQ_DEL_EEP)
	{
		//// 書込みデータを送信バッファへセットする。
		memcpy(&i2c_ctl_inf.tx_buf[0], &i2c_sts.detail.data[0], i2c_sts.detail.byte);
	}

	/// EEPROM書込み(メイン処理)開始		<Z.2>
	ret_proc = RET_CONTINUE;
	ret = LIB_eep_wr_main_start((ushort)(i2c_sts.detail.adr & 0x00FF),				/// 書込み開始アドレス
								i2c_sts.detail.byte,								/// 書込みバイト数
								&i2c_ctl_inf.tx_buf[0],								/// データ格納先ポインタ
								(ushort)((i2c_sts.detail.adr & 0xFF00 ) >> 8));		/// ページセレクト

	///	ステータスを更新する
	///【EEPROM読込み(メイン処理)がOK】
	if( ret == OK )
	{
		i2c_sts.sts++;
	}
	///【EEPROM読込み(メイン処理)がNG】
	else if( ret == NG )
	{
		//// エラー
		ret_proc = RET_ERROR;
	}
	///【その他】
	else
	{
	}

	///return(ret_proc)
	return(ret_proc);
}
//@ [B040] 2015-02-13 変更(三並)end

//@ [B040] 2015-02-13 削除(三並)start
//@/****************************************************************************
//@   ﾓｼﾞｭｰﾙ名		: データ組み立て(消去)										
//@   ﾓｼﾞｭｰﾙ番号	: 1.1.2.1.1													
//@   機能 		: 指定アドレスのFRAMデータを消去するためのデータ組立て、書込み開始を行う。
//@   呼出し		: 	char	i2c_build_del(void)								
//@   引数			: なし														
//@   戻り値		: 処理結果													
//@ 					・RET_COMPLETE	完了									
//@ 					・RET_CONTINUE	処理継続								
//@ 					・RET_ERROR		異常発生								
//@   備考			: なし														
//@ ****************************************************************************/
//@char	i2c_build_del(void)
//@{
//@	char	ret_proc;		///	ローカルデータ：処理結果
//@	uchar	ret;			///	ローカルデータ：ステータス
//@
//@	ret_proc = RET_CONTINUE;
//@	///【全領域未満：LCD設定値、LED輝度調整値、表示状態記憶値、エラー情報の何れか】
//@	if (i2c_sts.detail.eeprom_rw < EEP_ALL_PAGE)		
//@	{
//@		////	書込みデータセット
//@		memset(&i2c_ctl_inf.tx_buf[0], 0x00, EEP_SIZE_SINGLE);
//@		//// EEPROM書込み(メイン処理)開始		<Z.2>
//@		ret = LIB_eep_wr_main_start(eep_ordf_tbl[i2c_sts.detail.eeprom_rw].adr,	//// 書込み開始アドレス
//@								EEP_SIZE_SINGLE,							//// 書込みバイト数
//@								&i2c_ctl_inf.tx_buf[0], EEP_PS);			//// データ格納先ポインタ、ページセレクト
//@		ret_proc = (char)ret;	//// 戻り値：OK/NG/PAUSE
//@		////【EEPROM書込み(メイン処理)がOK】
//@		if( ret == OK )
//@		{
//@			ret_proc = RET_CONTINUE;	///// 戻り値が正常時は継続に書換え
//@		}
//@	}
//@	///【その他】
//@	else
//@	{
//@		//// イリーガル
//@		ret_proc = RET_ERROR;		//// 異常発生
//@	}
//@	///return(ret_proc)
//@	return(ret_proc);
//@}
//@
//@/****************************************************************************
//@   ﾓｼﾞｭｰﾙ名		: データ組み立て(書込み)									
//@   ﾓｼﾞｭｰﾙ番号	: 1.1.2.1.2													
//@   機能 		: 指定アドレスへFRAMデータを書込むためのデータ組立て、書込み開始を行う
//@   呼出し		: 	char	i2c_build_write(void)							
//@   引数			: なし														
//@   戻り値		: 処理結果													
//@ 					・RET_COMPLETE	完了									
//@ 					・RET_CONTINUE	処理継続								
//@ 					・RET_ERROR		異常発生								
//@   備考			: なし														
//@ ****************************************************************************/
//@char	i2c_build_write(void)
//@{
//@	char	ret_proc;		///	ローカルデータ：処理結果
//@	uchar	ret;			///	ローカルデータ：ステータス
//@
//@	ret_proc = RET_CONTINUE;
//@	///【全領域未満：LCD設定値、LED輝度調整値、表示状態記憶値、エラー情報の何れか】
//@	if (i2c_sts.detail.eeprom_rw < EEP_ALL_PAGE)	
//@	{
//@		////	書込みデータセット
//@		memset(&i2c_ctl_inf.tx_buf[0], 0x00, EEP_SIZE_SINGLE);
//@		memcpy(&i2c_ctl_inf.tx_buf[0], eep_ordf_tbl[i2c_sts.detail.eeprom_rw].data,
//@				eep_ordf_tbl[i2c_sts.detail.eeprom_rw].size);
//@		//// EEPROM書込み(メイン処理)開始		<Z.2>
//@		ret = LIB_eep_wr_main_start(eep_ordf_tbl[i2c_sts.detail.eeprom_rw].adr,	//// 書込み開始アドレス
//@								EEP_SIZE_SINGLE,							//// 書込みバイト数
//@								&i2c_ctl_inf.tx_buf[0], EEP_PS);			//// データ格納先ポインタ、ページセレクト
//@		ret_proc = (char)ret;	//// 戻り値：OK/NG/PAUSE
//@		////【EEPROM書込み(メイン処理)がOK】
//@		if( ret == OK )
//@		{
//@			ret_proc = RET_CONTINUE;	///// 戻り値が正常時は継続に書換え
//@		}
//@	}
//@	///【指定領域と同じ】
//@	else if (i2c_sts.detail.eeprom_rw == EEP_ORDER_AREA)
//@	{
//@		////	書込みデータセット
//@		memset(&i2c_ctl_inf.tx_buf[0], 0x00, EEP_SIZE_SINGLE);
//@		memcpy(&i2c_ctl_inf.tx_buf[0], &i2c_sts.detail.data[0], i2c_sts.detail.byte);
//@		//// EEPROM書込み(メイン処理)開始		<Z.2>
//@		ret = LIB_eep_wr_main_start(i2c_sts.detail.adr,							//// 書込み開始アドレス
//@								i2c_sts.detail.byte,						//// 書込みバイト数
//@								&i2c_ctl_inf.tx_buf[0], EEP_PS);			//// データ格納先ポインタ、ページセレクト
//@		ret_proc = (char)ret;	//// 戻り値：OK/NG/PAUSE
//@		////【EEPROM書込み(メイン処理)がOK】
//@		if( ret == OK )
//@		{
//@			ret_proc = RET_CONTINUE;	///// 戻り値が正常時は継続に書換え
//@		}
//@	}
//@	///【その他】
//@	else
//@	{
//@		//// イリーガル
//@		ret_proc = RET_ERROR;		//// 異常発生
//@	}
//@	///return(ret_proc)
//@	return(ret_proc);
//@}
//@ [B040] 2015-02-13 削除(三並)end

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: FRAM書込み制御(書込み中)(二重化対応)						
   ﾓｼﾞｭｰﾙ番号	: 1.1.4.2													
   機能 		: FRAMへの書込み終了を監視する。書込みが終了なら値をチェックするため読出しを起動する
   呼出し		: 	char	i2c_wr_eep_end_wait_ex(void)						
   引数			: なし														
   戻り値		: 処理結果													
 					・RET_COMPLETE	完了									
 					・RET_CONTINUE	処理継続								
 					・RET_ERROR		異常発生								
   備考			: 開始アドレスが２バイト必要の為、ページセレクトを使用し、
 				  指定開始アドレスの上位１バイトをページセレクトへ設定する。
 ****************************************************************************/
//@ [B040] 2015-02-13 変更(三並)start
//@char	i2c_wr_eep_end_wait(void)
char	i2c_wr_eep_end_wait_ex(void)
//@ [B040] 2015-02-13 変更(三並)end
{
	char	ret_proc;						///	ローカルデータ：処理結果
	uchar	ret;							///	ローカルデータ：ステータス

	/// 戻り値：処理継続
	ret_proc = RET_CONTINUE;
	///【書き込み結果が未完了】
	if(i2c_ctl_inf.main_proc.wr_result == EEP_MAIN_RESULT_CONT)
	{
		//// 未完了
	}
	///【書き込み結果が完了】
	else if(i2c_ctl_inf.main_proc.wr_result == EEP_MAIN_RESULT_END)
	{
//@ [B040] 2015-02-13 変更(三並)start
//@		////【全領域未満：LCD設定値、LED輝度調整値、表示状態記憶値、エラー情報の何れか】
//@		if (i2c_sts.detail.eeprom_rw < EEP_ALL_PAGE)	
//@		{
//@			/////	読出し領域初期化
//@			memset(&i2c_ctl_inf.rx_buf[0], 0x00, EEP_SIZE_SINGLE);
//@			///// EEPROM読込み(メイン処理)開始		<Z.4>
//@			ret = LIB_eep_rd_main_start(eep_ordf_tbl[i2c_sts.detail.eeprom_rw].adr,	///// 読込み開始アドレス
//@									EEP_SIZE_SINGLE,							///// 読込みバイト数
//@									&i2c_ctl_inf.rx_buf[0], EEP_PS);			///// データ格納先ポインタ、ページセレクト
//@		}
//@		////【指定領域と同じ】
//@		else if (i2c_sts.detail.eeprom_rw == EEP_ORDER_AREA)
//@		{
//@			/////	読出し領域初期化
//@			memset(&i2c_ctl_inf.rx_buf[0], 0x00, EEP_SIZE_SINGLE);
//@			///// EEPROM読込み(メイン処理)開始		<Z.4>
//@			ret = LIB_eep_rd_main_start(i2c_sts.detail.adr,							///// 読込み開始アドレス
//@									i2c_sts.detail.byte,						///// 読込みバイト数
//@									&i2c_ctl_inf.rx_buf[0], EEP_PS);			///// データ格納先ポインタ、ページセレクト
//@		}
//@		////【全領域：書込み後の読出しでは実際は無し】
//@		else		
//@		{
//@			/////	読出し領域初期化
//@			memset(&i2c_ctl_inf.rx_buf[0], 0x00, EEP_SIZE_ALL);
//@			///// EEPROM読込み(メイン処理)開始		<Z.4>
//@			ret = LIB_eep_rd_main_start(eep_ordf_tbl[i2c_sts.detail.eeprom_rw].adr,	///// 読込み開始アドレス
//@									EEP_SIZE_ALL,								///// 読込みバイト数
//@									&i2c_ctl_inf.rx_buf[0], EEP_PS);				///// データ格納先ポインタ、ページセレクト
//@		}
//@		////【リクエスト全領域にFRAM読書き項目をセット】
//@		if (EEP_ALL_PAGE == i2c_sts.detail.eeprom_rw)
//@		{
//@			/////	受信タイムアウト25msを設定する
//@			LIB_com_tim_write_1ms(D_TIM_1MS_EEPROM_CNT, TIMOUT_EEP_REV_ALL);		///// 汎用タイマライト(1ms毎)
//@		}
//@		////【その他】
//@		else
//@		{
//@			/////	受信タイムアウト25msを設定する
//@			LIB_com_tim_write_1ms(D_TIM_1MS_EEPROM_CNT, TIMOUT_EEP_REV);			///// 汎用タイマライト(1ms毎)
//@		}
		////	読出し領域初期化
		memset(&i2c_ctl_inf.rx_buf[0], 0x00, EEP_SIZE_SINGLE);
		//// EEPROM読込み(メイン処理)開始		<Z.4>
		ret = LIB_eep_rd_main_start((ushort)(i2c_sts.detail.adr & 0x00FF),				//// 読込み開始アドレス
									i2c_sts.detail.byte,								//// 読込みバイト数
									&i2c_ctl_inf.rx_buf[0],								//// データ格納先ポインタ
									(ushort)((i2c_sts.detail.adr & 0xFF00 ) >> 8));		//// ページセレクト
		////	受信タイムアウト25msを設定する
		LIB_com_tim_write_1ms(D_TIM_1MS_EEPROM_CNT, TIMOUT_EEP_REV);			//// 汎用タイマライト(1ms毎)
//@ [B040] 2015-02-13 変更(三並)end

		////ステータスを更新する
		////【EEPROM読込みがOK】
		if( ret == OK )
		{
			i2c_sts.sts++;
		}
		////【EEPROM読込みがNG】
		else if( ret == NG )
		{
			///// エラー
			ret_proc = RET_ERROR;
		}
		////【その他】
		else
		{
		}
	}
	///【その他】
	else
	{
		//// エラー
		ret_proc = RET_ERROR;
	}
	///return(ret_proc)
	return(ret_proc);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: FRAM書込み制御(データチェック)(二重化対応)				
   ﾓｼﾞｭｰﾙ番号	: 1.1.4.3													
   機能 		: FRAMとの送受信データが一致すれば正常とする				
   呼出し		: char	i2c_wr_eep_chk_ex(void)								
   引数			: なし														
   戻り値		: 処理結果													
 					・RET_COMPLETE	完了									
 					・RET_CONTINUE	処理継続								
 					・RET_ERROR		異常発生								
   備考			: なし														
 ****************************************************************************/
//@ [B040] 2015-02-13 変更(三並)start
//@char	i2c_wr_eep_chk(void)
char	i2c_wr_eep_chk_ex(void)
//@ [B040] 2015-02-13 変更(三並)end
{
	char  	ret_proc;								///ローカルデータ：処理結果
//@ [B040] 2015-02-13 削除(三並)start
//@	uchar	size;									///ローカルデータ：サイズ
//@ [B040] 2015-02-13 削除(三並)end
	
	ret_proc = RET_CONTINUE;
	///【読み込み結果が未完了】
	if(i2c_ctl_inf.main_proc.rd_result == EEP_MAIN_RESULT_CONT)
	{
		//// 未完了
	}
	///【読み込み結果が完了】
	else if(i2c_ctl_inf.main_proc.rd_result == EEP_MAIN_RESULT_END)
	{
//@ [B040] 2015-02-13 削除(三並)start
//@		////【全領域未満：LCD設定値、LED輝度調整値、表示状態記憶値、エラー情報の何れか】
//@		if (i2c_sts.detail.eeprom_rw < EEP_ALL_PAGE)	
//@		{
//@			size = EEP_SIZE_SINGLE;
//@		}
//@		////【指定領域と同じ】
//@		else if (i2c_sts.detail.eeprom_rw == EEP_ORDER_AREA) 
//@		{
//@			size = i2c_sts.detail.byte;
//@		}
//@		////【全領域：書込み後の読出しでは実際は無し】
//@		else		
//@		{
//@			size = EEP_SIZE_ALL;
//@		}
//@ [B040] 2015-02-13 削除(三並)end
		////【I2C制御情報の送信バッファと受信バッファが同じ長さ(size分)の文字列】
//@ [B040] 2015-02-13 変更(三並)start
//@		if((memcmp(&i2c_ctl_inf.tx_buf[0], &i2c_ctl_inf.rx_buf[0], size)) == 0)
		if((memcmp(&i2c_ctl_inf.tx_buf[0], &i2c_ctl_inf.rx_buf[0], i2c_sts.detail.byte)) == 0)
//@ [B040] 2015-02-13 変更(三並)end
		{
			///// 書込み成功
			ret_proc = RET_COMPLETE;				///// 戻り値：完了
		}
		////【その他】
		else
		{
			///// 書込み失敗
			ret_proc = RET_ERROR;
		}
	}
	///【その他】
	else
	{
		//// エラー
		ret_proc = RET_ERROR;
	}
	///return(ret_proc)
	return(ret_proc);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: FRAM読込み処理(二重化対応)								
   ﾓｼﾞｭｰﾙ番号	: 1.1.5														
   機能 		: 指定されたアドレスのFRAMの読込みを行う。					
   呼出し		: char	i2c_rd_eep_ex(void)									
   引数			: なし														
   戻り値		: 処理結果													
 					・RET_COMPLETE	完了									
 					・RET_CONTINUE	処理継続								
 					・RET_ERROR		異常発生								
   備考			: なし														
 ****************************************************************************/
//@ [B040] 2015-02-13 変更(三並)start
//@char	i2c_rd_eep(void)
//@{
//@	char	ret_proc;		///	ローカルデータ：処理結果
//@
//@	ret_proc = RET_NON;
//@	///【I2C通信ステータスがEEPROM読込み処理数 未満】
//@	if(i2c_sts.sts < STS_RD_EEP_TOTAL)
//@	{
//@		ret_proc = eep_rd_tbl[i2c_sts.sts]();
//@		////【処理実行後、エラーが発生した場合はリトライ回数分同じ処理を行う】
//@		if(ret_proc == RET_ERROR)
//@		{
//@			/////【I2C通信リトライ回数が0以外】
//@			if(i2c_sts.retry != 0)
//@			{
//@				i2c_sts.retry--;				///// リトライ回数更新
//@				ret_proc = RET_CONTINUE;		///// 戻り値：処理継続
//@				i2c_sts.sts = 0;				///// 処理ステータス初期化
//@			}
//@		}
//@	}
//@	///【その他】
//@	else
//@	{
//@		//// イリーガル
//@		ret_proc = RET_ERROR;		//// 異常発生
//@	}
//@	///return(ret_proc)
//@	return(ret_proc);
//@}
char	i2c_rd_eep_ex(void)
{
	char	ret_proc;		///	ローカルデータ：処理結果
	

	/// 戻り値：処理継続
	ret_proc = RET_CONTINUE;		
	/// 【オール指定されている場合】
	if (i2c_sts.detail.eeprom_rw ==  EEP_ALL_PAGE)	
	{
		////提供なしの為、イリーガルとする。
		ret_proc = RET_ERROR;		//// 異常発生
	}
	/// 【オーダー指定されている場合】
	else if (i2c_sts.detail.eeprom_rw == EEP_ORDER_AREA)
	{
		////【I2C通信ステータスがEEPROM読込み処理数 未満】
		if(i2c_sts.sts < STS_RD_EEP_TOTAL)
		{
			///// 読込み共通処理実行
			ret_proc = eep_rd_tbl_ex[i2c_sts.sts]();
			/////【処理実行後、エラーが発生した場合はリトライ回数分同じ処理を行う】
			if(ret_proc == RET_ERROR)
			{
				//////【I2C通信リトライ回数が0以外】
				if(i2c_sts.retry != 0)
				{
					i2c_sts.retry--;				/////// リトライ回数更新
					ret_proc = RET_CONTINUE;		/////// 戻り値：処理継続
					i2c_sts.sts = 0;				/////// 処理ステータス初期化
				}
			}
		}
		////【その他】
		else
		{
			///// イリーガル
			ret_proc = RET_ERROR;		///// 異常発生
		}
		
	}
	///【その他】
	else
	{
		////【FRAMアクセスステータスがFRAM読込み処理数より小さい場合】
		if( fram_access_sts < STS_FRAM_READ_TOTAL)
		{
			/////FRAM読込み処理を実行する。
			ret_proc = fram_rd_tbl[fram_access_sts]();
		}
		////【その他】
		else
		{
			///// イリーガル
			ret_proc = RET_ERROR;		///// 異常発生
		}
	}

	///return(ret_proc)
	return(ret_proc);
}
//@ [B040] 2015-02-13 変更(三並)end

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: FRAM読込み制御(読込み開始)(二重化対応)					
   ﾓｼﾞｭｰﾙ番号	: 1.1.5.1													
   機能 		: FRAMから読込みを開始する。								
   呼出し		: char	i2c_rd_eep_start_ex(void)							
   引数			: なし														
   戻り値		: 処理結果													
 					・RET_COMPLETE	完了									
 					・RET_CONTINUE	処理継続								
 					・RET_ERROR		異常発生								
   備考			: 開始アドレスが２バイトに拡張により開始アドレスとページセレクトに
 				  分ける必要がある為、以下のようにふるまうこととする。
 				  開始アドレス下位１バイト = 開始アドレス
 				  開始アドレス上位１バイト = ページセレクト
 ****************************************************************************/
//@ [B040] 2015-02-13 変更(三並)start
//@char	i2c_rd_eep_start(void)
char	i2c_rd_eep_start_ex(void)
//@ [B040] 2015-02-13 変更(三並)end
{
	char	ret_proc;		///	ローカルデータ：処理結果
	uchar	ret;			///	ローカルデータ：ステータス

	ret_proc = RET_CONTINUE;
//@ [B040] 2015-02-13 変更(三並)start
//@	///【全領域未満：LCD設定値、LED輝度調整値、表示状態記憶値、エラー情報の何れか】
//@	if (i2c_sts.detail.eeprom_rw < EEP_ALL_PAGE)	
//@	{
//@		////	読出し領域初期化
//@		memset(&i2c_ctl_inf.rx_buf[0], 0x00, EEP_SIZE_SINGLE);
//@		//// EEPROM読込み(メイン処理)開始		<Z.4>
//@		ret = LIB_eep_rd_main_start(eep_ordf_tbl[i2c_sts.detail.eeprom_rw].adr,	//// 読込み開始アドレス
//@								EEP_SIZE_SINGLE,							//// 読込みバイト数
//@								&i2c_ctl_inf.rx_buf[0], EEP_PS);			//// データ格納先ポインタ、ページセレクト
//@	}
//@	///【指定領域と同じ】
//@	else if (i2c_sts.detail.eeprom_rw == EEP_ORDER_AREA)
//@	{
//@		////	読出し領域初期化
//@		memset(&i2c_ctl_inf.rx_buf[0], 0x00, EEP_SIZE_SINGLE);
//@		//// EEPROM読込み(メイン処理)開始		<Z.4>
//@		ret = LIB_eep_rd_main_start(i2c_sts.detail.adr,						//// 読込み開始アドレス
//@								i2c_sts.detail.byte,						//// 読込みバイト数
//@								&i2c_ctl_inf.rx_buf[0], EEP_PS);			//// データ格納先ポインタ、ページセレクト
//@	}
//@	///【全領域：書込み後の読出しでは実際は無し】
//@	else		
//@	{
//@		////	読出し領域初期化
//@		memset(&i2c_ctl_inf.rx_buf[0], 0x00, EEP_SIZE_ALL);
//@		//// EEPROM読込み(メイン処理)開始		<Z.4>
//@		ret = LIB_eep_rd_main_start(eep_ordf_tbl[i2c_sts.detail.eeprom_rw].adr,	//// 読込み開始アドレス
//@								EEP_SIZE_ALL,								//// 読込みバイト数
//@								&i2c_ctl_inf.rx_buf[0], EEP_PS);			//// データ格納先ポインタ、ページセレクト
//@	}
//@	///【リクエスト全領域にFRAM読書き項目をセット】
//@	if (EEP_ALL_PAGE == i2c_sts.detail.eeprom_rw)
//@	{
//@		////	受信タイムアウト25msを設定する
//@		LIB_com_tim_write_1ms(D_TIM_1MS_EEPROM_CNT, TIMOUT_EEP_REV_ALL);		//// 汎用タイマライト(1ms毎)
//@	}
//@	///【その他】
//@	else
//@	{
//@		////	受信タイムアウト25msを設定する
//@		LIB_com_tim_write_1ms(D_TIM_1MS_EEPROM_CNT, TIMOUT_EEP_REV);			//// 汎用タイマライト(1ms毎)
//@	}
	///	読出し領域初期化
	memset(&i2c_ctl_inf.rx_buf[0], 0x00, EEP_SIZE_SINGLE);
	/// EEPROM読込み(メイン処理)開始		<Z.4>
	ret = LIB_eep_rd_main_start((ushort)(i2c_sts.detail.adr & 0x00FF),			//// 読込み開始アドレス
							i2c_sts.detail.byte,								//// 読込みバイト数
							&i2c_ctl_inf.rx_buf[0], 							//// データ格納先ポインタ
							(ushort)((i2c_sts.detail.adr & 0xFF00 ) >> 8));		//// ページセレクト
	///	受信タイムアウト25msを設定する
	LIB_com_tim_write_1ms(D_TIM_1MS_EEPROM_CNT, TIMOUT_EEP_REV);			//// 汎用タイマライト(1ms毎)
//@ [B040] 2015-02-13 変更(三並)end

	///ステータスを更新する
	///【EEPROM書込み(メイン処理)がOK】
	if( ret == OK )
	{
		i2c_sts.sts++;
	}
	///【EEPROM書込み(メイン処理)がNG】
	else if( ret == NG )
	{
		//// エラー
		ret_proc = RET_ERROR;
	}
	///【その他】
	else
	{
	}
	///return(ret_proc)
	return(ret_proc);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: FRAM読込み制御(読込み中)(二重化対応)						
   ﾓｼﾞｭｰﾙ番号	: 1.1.5.2													
   機能 		: FRAMの読込み終了を監視する。読み込みが終了なら値をチェックするため読出しを起動する
   呼出し		: char	i2c_rd_eep_end_wait_ex(void)							
   引数			: なし														
   戻り値		: 処理結果													
 					・RET_COMPLETE	完了									
 					・RET_CONTINUE	処理継続								
 					・RET_ERROR		異常発生								
   備考			: 開始アドレスが２バイトに拡張により開始アドレスとページセレクトに
 				  分ける必要がある為、以下のようにふるまうこととする。
 				  開始アドレス下位１バイト = 開始アドレス
 				  開始アドレス上位１バイト = ページセレクト
 ****************************************************************************/
//@ [B040] 2015-02-13 変更(三並)start
//@char	i2c_rd_eep_end_wait(void)
char	i2c_rd_eep_end_wait_ex(void)
//@ [B040] 2015-02-13 変更(三並)end
{
	char	ret_proc;		///	ローカルデータ：処理結果
	uchar	ret;			///	ローカルデータ：ステータス

	ret_proc = RET_CONTINUE;
	///【読み込み結果が未完了】
	if(i2c_ctl_inf.main_proc.rd_result == EEP_MAIN_RESULT_CONT)
	{
		//// 未完了
	}
	///【読み込み結果が完了】
	else if(i2c_ctl_inf.main_proc.rd_result == EEP_MAIN_RESULT_END)
	{
//@ [B040] 2015-02-13 変更(三並)start
//@		////【全領域未満：LCD設定値、LED輝度調整値、表示状態記憶値、エラー情報の何れか】
//@		if (i2c_sts.detail.eeprom_rw < EEP_ALL_PAGE)	
//@		{
//@			/////	読出し領域初期化(比較のため書込み用バッファを使用する)
//@			memset(&i2c_ctl_inf.tx_buf[0], 0x00, EEP_SIZE_SINGLE);
//@			///// EEPROM読込み(メイン処理)開始		<Z.4>
//@			ret = LIB_eep_rd_main_start(eep_ordf_tbl[i2c_sts.detail.eeprom_rw].adr,	///// 読込み開始アドレス
//@									EEP_SIZE_SINGLE,							///// 読込みバイト数
//@									&i2c_ctl_inf.tx_buf[0], EEP_PS);			///// データ格納先ポインタ、ページセレクト
//@		}
//@		////【指定領域と同じ】
//@		else if (i2c_sts.detail.eeprom_rw == EEP_ORDER_AREA)
//@		{
//@			/////	読出し領域初期化(比較のため書込み用バッファを使用する)
//@			memset(&i2c_ctl_inf.tx_buf[0], 0x00, EEP_SIZE_SINGLE);
//@			///// EEPROM読込み(メイン処理)開始		<Z.4>
//@			ret = LIB_eep_rd_main_start(i2c_sts.detail.adr,							///// 読込み開始アドレス
//@									i2c_sts.detail.byte,						///// 読込みバイト数
//@									&i2c_ctl_inf.tx_buf[0], EEP_PS);			///// データ格納先ポインタ、ページセレクト
//@		}
//@		////【全領域：書込み後の読出しでは実際は無し】
//@		else	
//@		{
//@			/////	読出し領域初期化(比較のため書込み用バッファを使用する)
//@			memset(&i2c_ctl_inf.tx_buf[0], 0x00, EEP_SIZE_ALL);
//@			///// EEPROM読込み(メイン処理)開始		<Z.4>
//@			ret = LIB_eep_rd_main_start(eep_ordf_tbl[i2c_sts.detail.eeprom_rw].adr,	///// 読込み開始アドレス
//@									EEP_SIZE_ALL,								///// 読込みバイト数
//@									&i2c_ctl_inf.tx_buf[0], EEP_PS);			///// データ格納先ポインタ、ページセレクト
//@		}
//@		///【リクエスト全領域にFRAM読書き項目をセット】
//@		if (EEP_ALL_PAGE == i2c_sts.detail.eeprom_rw)
//@		{
//@			/////	受信タイムアウト25msを設定する
//@			LIB_com_tim_write_1ms(D_TIM_1MS_EEPROM_CNT, TIMOUT_EEP_REV_ALL);		///// 汎用タイマライト(1ms毎)
//@		}
//@		////【その他】
//@		else
//@		{
//@			/////	受信タイムアウト25msを設定する
//@			LIB_com_tim_write_1ms(D_TIM_1MS_EEPROM_CNT, TIMOUT_EEP_REV);			///// 汎用タイマライト(1ms毎)
//@		}
		////	読出し領域初期化(比較のため書込み用バッファを使用する)
		memset(&i2c_ctl_inf.tx_buf[0], 0x00, EEP_SIZE_SINGLE);
		//// EEPROM読込み(メイン処理)開始		<Z.4>
		ret = LIB_eep_rd_main_start((ushort)(i2c_sts.detail.adr & 0x00FF),				///// 読込み開始アドレス
									i2c_sts.detail.byte,								///// 読込みバイト数
									&i2c_ctl_inf.tx_buf[0],								///// データ格納先ポインタ
									(ushort)((i2c_sts.detail.adr & 0xFF00 ) >> 8));		///// ページセレクト

		////	受信タイムアウト25msを設定する
		LIB_com_tim_write_1ms(D_TIM_1MS_EEPROM_CNT, TIMOUT_EEP_REV);			///// 汎用タイマライト(1ms毎)
//@ [B040] 2015-02-13 変更(三並)end

		////	ステータスを更新する
		////【EEPROM読込み(メイン処理)がOK】
		if( ret == OK )
		{
			i2c_sts.sts++;
		}
		////【EEPROM読込み(メイン処理)がNG】
		else if( ret == NG )
		{
			///// エラー
			ret_proc = RET_ERROR;
		}
		////【その他】
		else
		{
		}
	}
	///【その他】
	else
	{
		// エラー
		ret_proc = RET_ERROR;
	}
	///return(ret_proc)
	return(ret_proc);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: FRAM読込み制御(データチェック)(二重化対応)				
   ﾓｼﾞｭｰﾙ番号	: 1.1.5.3													
   機能 		: FRAMとの２回の読込みデータが一致すれば正常とする			
   呼出し		: char	i2c_rd_eep_chk_ex(void)								
   引数			: なし														
   戻り値		: 処理結果													
 					・RET_COMPLETE	完了									
 					・RET_CONTINUE	処理継続								
 					・RET_ERROR		異常発生								
   備考			: なし														
 ****************************************************************************/
//@ [B040] 2015-02-13 変更(三並)start
//@char	i2c_rd_eep_chk(void)
char	i2c_rd_eep_chk_ex(void)
//@ [B040] 2015-02-13 変更(三並)end
{
	char  	ret_proc;					///ローカルデータ：処理結果
	uchar	ucwork;						///ローカルデータ：サイズ
	
	ret_proc = RET_CONTINUE;
	///【読み込み結果が未完了】
	if(i2c_ctl_inf.main_proc.rd_result == EEP_MAIN_RESULT_CONT)
	{
		//// 未完了
	}
	///【読み込み結果が完了】
	else if(i2c_ctl_inf.main_proc.rd_result == EEP_MAIN_RESULT_END)
	{
//@ [B040] 2015-02-13 変更(三並)start
//@		////【全領域未満：LCD設定値、LED輝度調整値、表示状態記憶値、エラー情報の何れか】
//@		if (i2c_sts.detail.eeprom_rw < EEP_ALL_PAGE)	
//@		{
//@			ucwork = EEP_SIZE_SINGLE;
//@		}
//@		////【指定領域】	
//@		else if (i2c_sts.detail.eeprom_rw == EEP_ORDER_AREA)	//// 指定領域
//@		{
//@			ucwork = i2c_sts.detail.byte;
//@		}
//@		////【その他】
//@		else
//@		{
//@			ucwork = EEP_SIZE_ALL;
//@		}
		////【指定領域】	
		ucwork = i2c_sts.detail.byte;
//@ [B040] 2015-02-13 変更(三並)end
		////【I2C制御情報の送信バッファと受信バッファが同じ長さ(ucwork分)の文字列】
		if((memcmp(&i2c_ctl_inf.tx_buf[0], &i2c_ctl_inf.rx_buf[0], ucwork)) == 0)
		{
//@ [B040] 2015-02-13 削除(三並)start
//@			///// 読込みが正常終了時は各データ領域に格納する
//@			/////【全領域未満：LCD設定値、LED輝度調整値、表示状態記憶値、エラー情報の何れか】
//@			if (i2c_sts.detail.eeprom_rw < EEP_ALL_PAGE)	
//@			{
//@				memcpy(eep_ordf_tbl[i2c_sts.detail.eeprom_rw].data,
//@						&i2c_ctl_inf.rx_buf[0],eep_ordf_tbl[i2c_sts.detail.eeprom_rw].size);
//@			}
//@			/////【全領域同じ】
//@			else if(i2c_sts.detail.eeprom_rw == EEP_ALL_PAGE)
//@			{
//@				////// 全領域読込みの場合は項目毎に共通データ領域に格納する
//@				//////Loop 1 start
//@				for(ucwork = EEP_LCD_SET; ucwork < EEP_ALL_PAGE; ++ucwork)
//@				{
//@					memcpy(eep_ordf_tbl[ucwork].data,
//@							&i2c_ctl_inf.rx_buf[ucwork * EEP_SIZE_SINGLE],
//@							eep_ordf_tbl[ucwork].size);
//@				//////Loop 1 end
//@				}
//@			}
//@			/////【その他】
//@			else
//@			{
//@			}
//@ [B040] 2015-02-13 削除(三並)end
			ret_proc = RET_COMPLETE;				///// 戻り値：完了
		}
		////【その他】
		else
		{
			///// 読込み失敗
			ret_proc = RET_ERROR;
		}
	///【その他】
	}
	else
	{
		//// エラー
		ret_proc = RET_ERROR;
	}
	///return(ret_proc)
	return(ret_proc);
}

//@ [B040] 2015-02-13 追加(三並)start
/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: FRAM書込み開始処理(二重化対応)							
	ﾓｼﾞｭｰﾙ番号	: 1.1.6.1													
	機能 		: 書込み開始処理を行う。									
	呼出し		: char	i2c_fram_wr_start(void)								
	引数		: なし														
	戻り値		: 処理結果													
					・RET_CONTINUE	処理継続								
	備考		: なし														
 ****************************************************************************/
char i2c_fram_wr_start(void)
{
	char	ret_proc = RET_CONTINUE;		///ローカルデータ：処理結果

	/// アクセスフラグ(1ページ)終了書込みをFRAMアクセスステータスに設定する。
	fram_access_sts = STS_FRAM_WRITE_ACCESS_1PAGE_S;

	/// 処理ステータス初期化
	i2c_sts.sts = 0;

	///return(ret_proc)
	return(ret_proc);
	
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: アクセスフラグ開始書込み処理(二重化対応)					
	ﾓｼﾞｭｰﾙ番号	: 1.1.6.2													
	機能 		: 書込み開始時にアクセスフラグをアクセス中で書込む処理を行う。
	呼出し		: char	i2c_fram_wr_acf_s(void)								
	引数		: なし														
	戻り値		: 処理結果													
					・RET_COMPLETE	完了									
					・RET_CONTINUE	処理継続								
					・RET_ERROR		異常発生								
	備考		: なし														
 ****************************************************************************/
char i2c_fram_wr_acf_s(void)
{
	char	ret_proc;		///ローカルデータ：処理結果

	///【I2C通信ステータスが EEPROM書込み or 記憶消去(EEPROM)処理数 未満】
	if(i2c_sts.sts < STS_WR_EEP_TOTAL)
	{
		//// 【処理ステータスが書込み開始の場合】
		if(i2c_sts.sts == STS_W_ST_WR)
		{
			///// 書込みバイト数へアクセスフラグのバイト数をセットする
			i2c_sts.detail.byte = EEP_SIZE_ACCESSFLG;

			/////【1ページ目アクセスフラグ書込みの場合】
			if(fram_access_sts == STS_FRAM_WRITE_ACCESS_1PAGE_S)
			{
				////// FRAMアクセスフラグ(1ページ)をFRAMアクセス中にする。
				fram_access_flg1 = STS_FRAM_ACT_ON;
				////// 書込みアドレスへアクセスフラグ(1ページ)アドレスをセットする。
				i2c_sts.detail.adr = eep_ordf_tbl[i2c_sts.detail.eeprom_rw].access;
				////// アクセスフラグ(1ページ)を送信バッファへコピーする。
				memcpy(&i2c_sts.detail.data[0], &fram_access_flg1, i2c_sts.detail.byte);
			}
			/////【２ページ目アクセスフラグ書込みの場合】
			else
			{
				////// FRAMアクセスフラグ(2ページ)をFRAMアクセス中にする。
				fram_access_flg2 = STS_FRAM_ACT_ON;
				////// 書込みアドレスへアクセスフラグ(2ページ)アドレスをセットする。
				i2c_sts.detail.adr = eep_ordf_tbl[i2c_sts.detail.eeprom_rw].access2;
				memcpy(&i2c_sts.detail.data[0], &fram_access_flg2, i2c_sts.detail.byte);
			}
		}
		//// 書込み共通処理実行
		ret_proc = eep_wt_tbl_ex[i2c_sts.sts]();
		////【処理実行後、エラーが発生した場合はリトライ回数分同じ処理を行う】
		if(ret_proc == RET_ERROR)
		{
			/////【リトライ回数が0以外】
			if(i2c_sts.retry != 0)
			{
				i2c_sts.retry--;				////// リトライ回数更新
				ret_proc = RET_CONTINUE;		////// 戻り値：処理継続
				i2c_sts.sts = 0;				////// 処理ステータス初期化
			}
		}
		////【処理実行後、書込み完了の場合】
		else if(ret_proc == RET_COMPLETE)
		{
			/////【1ページ目アクセスフラグ書込みの場合】
			if(fram_access_sts == STS_FRAM_WRITE_ACCESS_1PAGE_S)
			{
				//////データ(1ページ)書込みに遷移する。
				fram_access_sts = STS_FRAM_WRITE_DATA_1PAGE;
			}
			/////【2ページ目アクセスフラグ書込みの場合】
			else
			{
				//////データ(2ページ)書込みに遷移する。
				fram_access_sts = STS_FRAM_WRITE_DATA_2PAGE;
			}
			///// 処理継続に変更する。
			ret_proc = RET_CONTINUE;
			///// 処理ステータス初期化
			i2c_sts.sts = 0;
			///// 1データ書込み完了の為、リトライ回数を初期化する。
			i2c_sts.retry = ERR_RETRY_EEP_W;
		}
		///【その他】
		else
		{
			////RET_CONTINUE
		}

	}
	///【その他】
	else
	{
		//// イリーガル
		ret_proc = RET_ERROR;		//// 異常発生
	}
	///return(ret_proc)
	return(ret_proc);
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: データ書込み書込み処理(二重化対応)						
	ﾓｼﾞｭｰﾙ番号	: 1.1.6.3													
	機能 		: FRAMにデータを書込む処理を行う。							
	呼出し		: char	i2c_fram_wr_data(void)								
	引数		: なし														
	戻り値		: 処理結果													
					・RET_COMPLETE	完了									
					・RET_CONTINUE	処理継続								
					・RET_ERROR		異常発生								
	備考		: なし														
 ****************************************************************************/
char i2c_fram_wr_data(void)
{
	char	ret_proc;		///ローカルデータ：処理結果

	///処理結果：処理なし
	ret_proc = RET_NON;

	///【I2C通信ステータスが EEPROM書込み or 記憶消去(EEPROM)処理数 未満】
	if(i2c_sts.sts < STS_WR_EEP_TOTAL)
	{
		//// 【処理ステータスが書込み開始の場合】
		if(i2c_sts.sts == STS_W_ST_WR)
		{
			///// 書込みバイト数へ書込みデータのバイト数をセットする
			i2c_sts.detail.byte = eep_ordf_tbl[i2c_sts.detail.eeprom_rw].size;

			///// 書込みデータを送信バッファへコピーする。
			memcpy(&i2c_sts.detail.data[0], eep_ordf_tbl[i2c_sts.detail.eeprom_rw].data, i2c_sts.detail.byte);

			/////【1ページ目データ書込み】
			if(fram_access_sts == STS_FRAM_WRITE_DATA_1PAGE)
			{
				////// 書込みアドレスへ1ページ目アドレスをセットする。
				i2c_sts.detail.adr = eep_ordf_tbl[i2c_sts.detail.eeprom_rw].adr;
			}
			/////【2ページ目データ書込み】
			else
			{
				////// 書込みアドレスへ2ページ目アドレスをセットする。
				i2c_sts.detail.adr = eep_ordf_tbl[i2c_sts.detail.eeprom_rw].adr2;
			}
		}

		//// 書込み共通処理実行
		ret_proc = eep_wt_tbl_ex[i2c_sts.sts]();

		////【処理実行後、エラーが発生した場合はリトライ回数分同じ処理を行う】
		if(ret_proc == RET_ERROR)
		{
			/////【リトライ回数が0以外】
			if(i2c_sts.retry != 0)
			{
				i2c_sts.retry--;				////// リトライ回数更新
				ret_proc = RET_CONTINUE;		////// 戻り値：処理継続
				i2c_sts.sts = 0;				////// 処理ステータス初期化
			}
		}
		////【処理実行後、書込み完了の場合】
		else if(ret_proc == RET_COMPLETE)
		{
			/////【1ページ目データ書込みの場合】
			if(fram_access_sts == STS_FRAM_WRITE_DATA_1PAGE)
			{
				//////アクセスフラグ(1ページ)終了書込み
				fram_access_sts = STS_FRAM_WRITE_ACCESS_1PAGE_E;
			}
			/////【2ページ目データ書込みの場合】
			else
			{
				//////アクセスフラグ(2ページ)終了書込み
				fram_access_sts = STS_FRAM_WRITE_ACCESS_2PAGE_E;
			}
			///// 処理継続に変更する。
			ret_proc = RET_CONTINUE;
			///// 処理ステータス初期化
			i2c_sts.sts = 0;
			///// 1データ書込み完了の為、リトライ回数を初期化する。
			i2c_sts.retry = ERR_RETRY_EEP_W;
		}
		///【その他】
		else
		{
			////RET_CONTINUE
		}

	}
	///【その他】
	else
	{
		//// イリーガル
		ret_proc = RET_ERROR;		//// 異常発生
	}
	///return(ret_proc)
	return(ret_proc);
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: アクセスフラグ終了書込み処理(二重化対応)					
	ﾓｼﾞｭｰﾙ番号	: 1.1.6.4													
	機能 		: 書込み完了時にアクセスフラグを未アクセスで書込む処理を行う。
	呼出し		: char	i2c_fram_wr_acf_e(void)								
	引数		: なし														
	戻り値		: 処理結果													
					・RET_COMPLETE	完了									
					・RET_CONTINUE	処理継続								
					・RET_ERROR		異常発生								
	備考		: なし														
 ****************************************************************************/
char i2c_fram_wr_acf_e(void)
{
	char	ret_proc;		///ローカルデータ：処理結果

	///処理結果：処理なし
	ret_proc = RET_NON;

	///【I2C通信ステータスが EEPROM書込み or 記憶消去(EEPROM)処理数 未満】
	if(i2c_sts.sts < STS_WR_EEP_TOTAL)
	{
		//// 【処理ステータスが書込み開始の場合】
		if(i2c_sts.sts == STS_W_ST_WR)
		{
			///// 書込みバイト数へアクセスフラグのバイト数をセットする
			i2c_sts.detail.byte = EEP_SIZE_ACCESSFLG;

			/////【1ページ目アクセスフラグ】
			if(fram_access_sts == STS_FRAM_WRITE_ACCESS_1PAGE_E)
			{
				////// FRAMアクセスフラグ(1ページ)をFRAM未アクセスにする。
				fram_access_flg1 = STS_FRAM_ACT_OFF;
				////// 書込みアドレスへアクセスフラグ(1ページ)アドレスをセットする。
				i2c_sts.detail.adr = eep_ordf_tbl[i2c_sts.detail.eeprom_rw].access;
				memcpy(&i2c_sts.detail.data[0], &fram_access_flg1, i2c_sts.detail.byte);
			}
			/////【２ページ目アクセスフラグ】
			else
			{
				////// FRAMアクセスフラグ(2ページ)をFRAM未アクセスにする。
				fram_access_flg2 = STS_FRAM_ACT_OFF;
				////// 書込みアドレスへアクセスフラグ(2ページ)アドレスをセットする。
				i2c_sts.detail.adr = eep_ordf_tbl[i2c_sts.detail.eeprom_rw].access2;
				memcpy(&i2c_sts.detail.data[0], &fram_access_flg2, i2c_sts.detail.byte);
			}
		}
		//// 書込み共通処理実行
		ret_proc = eep_wt_tbl_ex[i2c_sts.sts]();
		////【処理実行後、エラーが発生した場合はリトライ回数分同じ処理を行う】
		if(ret_proc == RET_ERROR)
		{
			/////【リトライ回数が0以外】
			if(i2c_sts.retry != 0)
			{
				i2c_sts.retry--;				///// リトライ回数更新
				ret_proc = RET_CONTINUE;		///// 戻り値：処理継続
				i2c_sts.sts = 0;				///// 処理ステータス初期化
			}
		}
		////【処理実行後、書込み完了の場合】
		else if(ret_proc == RET_COMPLETE)
		{
			/////【1ページ目アクセスフラグ】
			if(fram_access_sts == STS_FRAM_WRITE_ACCESS_1PAGE_E)
			{
				fram_access_sts = STS_FRAM_WRITE_ACCESS_2PAGE_S;	//アクセスフラグ(2ページ)開始書込み
			}
			/////【２ページ目アクセスフラグ】
			else
			{
				fram_access_sts = STS_FRAM_WRITE_END;				//FRAM書込み完了
			}
			///// 処理継続に変更する。
			ret_proc = RET_CONTINUE;
			///// 処理ステータス初期化
			i2c_sts.sts = 0;
			///// 1データ書込み完了の為、リトライ回数を初期化する。
			i2c_sts.retry = ERR_RETRY_EEP_W;
		}
		///【その他】
		else
		{
			////RET_CONTINUE
		}

	}
	///【その他】
	else
	{
		//// イリーガル
		ret_proc = RET_ERROR;		//// 異常発生
	}
	///return(ret_proc)
	return(ret_proc);
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: FRAM書込み完了処理(二重化対応)							
	ﾓｼﾞｭｰﾙ番号	: 1.1.6.5													
	機能 		: FRAM書込み完了処理を行う。								
	呼出し		: char	i2c_fram_wr_end(void)								
	引数		: なし														
	戻り値		: 処理結果													
					・RET_COMPLETE	完了									
					・RET_CONTINUE	処理継続								
					・RET_ERROR		異常発生								
	備考		: なし														
 ****************************************************************************/
char i2c_fram_wr_end(void)
{
	///FRAM処理ステータスを初期化
	fram_access_sts = STS_FRAM_WRITE_START;
	/// FRAMアクセスフラグ(1ページ)をFRAM未アクセスにする。
	fram_access_flg1 = STS_FRAM_ACT_OFF;			
	/// FRAMアクセスフラグ(2ページ)をFRAM未アクセスにする。
	fram_access_flg2 = STS_FRAM_ACT_OFF;
	///return(RET_COMPLETE)
	return(RET_COMPLETE);
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: FRAM読み込み開始処理(二重化対応)							
	ﾓｼﾞｭｰﾙ番号	: 1.1.7.1													
	機能 		: FRAM読み込み開始処理を行う。								
	呼出し		: char	i2c_fram_rd_start(void)								
	引数		: なし														
	戻り値		: 処理結果													
					・RET_CONTINUE	処理継続								
	備考		: なし														
 ****************************************************************************/
char i2c_fram_rd_start(void)
{
	char	ret_proc = RET_CONTINUE;		///ローカルデータ：処理結果

	/// FRAMアクセスステータスをアクセスフラグ(1ページ)読み込みに設定する。
	fram_access_sts = STS_FRAM_READ_ACCESS_1PAGE;
	/// 処理ステータス初期化
	i2c_sts.sts = 0;
	/// アクセスフラグチェック
	fram_access_rtry = 1;

	///return(ret_proc)
	return(ret_proc);
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: FRAM読み込みアクセスフラグ読み込み処理(二重化対応)		
	ﾓｼﾞｭｰﾙ番号	: 1.1.7.2													
	機能 		: FRAM読み込み時にアクセスフラグ読み込みを行う。			
	呼出し		: char	i2c_fram_rd_acf(void)								
	引数		: なし														
	戻り値		: 処理結果													
					・RET_COMPLETE	完了									
					・RET_CONTINUE	処理継続								
					・RET_ERROR		異常発生								
	備考		: アクセスフラグが両ページともアクセス中の場合				
				  １度リトライするがアクセス中であればデフォルト値で		
				  書き込むため、読み込み処理を中断し書込み処理に遷移する。	
 ****************************************************************************/
char i2c_fram_rd_acf(void)
{
	char	ret_proc;		///	ローカルデータ：処理結果

	///処理結果：処理継続
	ret_proc = RET_CONTINUE;
	///【I2C通信ステータスがEEPROM読込み処理数 未満】
	if(i2c_sts.sts < STS_RD_EEP_TOTAL)
	{
		//// 【処理ステータスが読込みアドレス送信開始の場合】
		if(i2c_sts.sts == STS_R_ADR_SND)
		{
			///// 読み込みバイト数へアクセスフラグのバイト数をセットする。
			i2c_sts.detail.byte = EEP_SIZE_ACCESSFLG;

			/////【アクセスフラグ(1ページ)読み込みの場合】
			if(fram_access_sts == STS_FRAM_READ_ACCESS_1PAGE)
			{
				////// 読込み開始アドレスへアクセスフラグ(1ページ)アドレスをセットする。
				i2c_sts.detail.adr = eep_ordf_tbl[i2c_sts.detail.eeprom_rw].access;
			}
			/////【アクセスフラグ(2ページ)読み込みの場合】
			else
			{
				////// 読込み開始アドレスへアクセスフラグ(2ページ)アドレスをセットする。
				i2c_sts.detail.adr = eep_ordf_tbl[i2c_sts.detail.eeprom_rw].access2;
			}
		}
		//// 読み込み共通処理を実行する。
		ret_proc = eep_rd_tbl_ex[i2c_sts.sts]();
		////【処理実行後、エラーが発生した場合はリトライ回数分同じ処理を行う】
		if(ret_proc == RET_ERROR)
		{
			/////【I2C通信リトライ回数が0以外】
			if(i2c_sts.retry != 0)
			{
				i2c_sts.retry--;				////// リトライ回数更新
				ret_proc = RET_CONTINUE;		////// 戻り値：処理継続
				i2c_sts.sts = 0;				////// 処理ステータス初期化
			}
		}
		////【処理実行後、読み込み完了の場合】
		else if(ret_proc == RET_COMPLETE)
		{
			///// 1データ読み込み完了の為、リトライ回数を初期化する。
			i2c_sts.retry = ERR_RETRY;

			/////【アクセスフラグ(1ページ)読み込みの場合】
			if(fram_access_sts == STS_FRAM_READ_ACCESS_1PAGE)
			{
				////// 受信バッファからアクセスフラグ1にコピーする。
				memcpy(&fram_access_flg1, &i2c_ctl_inf.rx_buf[0],EEP_SIZE_ACCESSFLG);
				////// FRAMアクセスステータスをアクセスフラグ(2ページ)読み込みに設定する。
				fram_access_sts = STS_FRAM_READ_ACCESS_2PAGE;
			}
			/////【アクセスフラグ(2ページ)読み込みの場合】
			else
			{
				////// 受信バッファからアクセスフラグ2にコピーする。
				memcpy(&fram_access_flg2, &i2c_ctl_inf.rx_buf[0],EEP_SIZE_ACCESSFLG);

				//////【アクセスフラグ1が未アクセス状態の場合】
				if(fram_access_flg1 == STS_FRAM_ACT_OFF )
				{
					//////FRAMアクセスステータスをデータ(1ページ)読み込みに設定する。
					fram_access_sts = STS_FRAM_READ_DATA_1PAGE;
				}
				//////【アクセスフラグ2が未アクセス状態の場合】
				else if(fram_access_flg2 == STS_FRAM_ACT_OFF )
				{
					//////FRAMアクセスステータスをデータ(2ページ)読み込みに設定する。
					fram_access_sts = STS_FRAM_READ_DATA_2PAGE;
				}
				//////【その他(両ページアクセス中)】
				else
				{
					///////【I2C通信リトライ回数が0以外】
					if(fram_access_rtry != 0)
					{
						fram_access_rtry--;				//////// リトライ回数更新
						i2c_sts.sts = 0;				//////// 処理ステータス初期化
						fram_access_sts = STS_FRAM_READ_ACCESS_1PAGE;	//////// アクセスフラグを再読み込み
					}
					///////【I2C通信リトライ回数が0の場合】
					else
					{
						//////// 各要求毎に設定をデフォルトへ戻す
						i2c_fram_rd_err_reset(i2c_sts.detail.eeprom_rw);
						//////// FRAM制御リクエスト設定 <1.1.1.1>
						set_eep_ctrl_req(REQ_WR_EEP, &i2c_sts.detail, STS_W_ST_WR, ERR_RETRY_EEP_W);
						//////// ライト処理へ遷移するために、RET_CONTINUEを戻り値に設定する。
						ret_proc = RET_CONTINUE;
					}
				}
			}
			////【FRAMアクセスステータスがFRAM読み込み完了でない場合】
			if( fram_access_sts != STS_FRAM_READ_END)
			{
				///// 処理継続に変更する。
				ret_proc = RET_CONTINUE;
				///// 処理ステータス初期化
				i2c_sts.sts = 0;
			}
		}
		///【その他】
		else
		{
			////処理なし
		}

	}
	///【その他】
	else
	{
		//// イリーガル
		ret_proc = RET_ERROR;		//// 異常発生
	}
	///return(ret_proc)
	return(ret_proc);
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: FRAM読み込みデータ読み込み処理(二重化対応)				
	ﾓｼﾞｭｰﾙ番号	: 1.1.7.3													
	機能 		: FRAM読み込みデータ読み込み処理を行う。					
	呼出し		: char	i2c_fram_rd_data(void)								
	引数		: なし														
	戻り値		: 処理結果													
					・RET_COMPLETE	完了									
					・RET_CONTINUE	処理継続								
					・RET_ERROR		異常発生								
	備考		: なし														
 ****************************************************************************/
char i2c_fram_rd_data(void)
{
	char	ret_proc;		///	ローカルデータ：処理結果

	///処理結果：処理なし
	ret_proc = RET_NON;
	///【I2C通信ステータスがEEPROM読込み処理数 未満】
	if(i2c_sts.sts < STS_RD_EEP_TOTAL)
	{
		//// 【処理ステータスが読込みアドレス送信開始の場合】
		if(i2c_sts.sts == STS_R_ADR_SND)
		{
			///// 読み込みバイト数へ書込みデータのバイト数をセットする
			i2c_sts.detail.byte = eep_ordf_tbl[i2c_sts.detail.eeprom_rw].size;

			/////【データ(1ページ)読み込みの場合】
			if(fram_access_sts == STS_FRAM_READ_DATA_1PAGE)
			{
				////// 書込みアドレスへ1ページ目アドレスをセットする。
				i2c_sts.detail.adr = eep_ordf_tbl[i2c_sts.detail.eeprom_rw].adr;
			}
			/////【データ(2ページ)読み込みの場合】
			else
			{
				////// 書込みアドレスへ2ページ目アドレスをセットする。
				i2c_sts.detail.adr = eep_ordf_tbl[i2c_sts.detail.eeprom_rw].adr2;
			}
		}
		//// 読み込み共通処理実行
		ret_proc = eep_rd_tbl_ex[i2c_sts.sts]();
		////【処理実行後、エラーが発生した場合はリトライ回数分同じ処理を行う】
		if(ret_proc == RET_ERROR)
		{
			/////【I2C通信リトライ回数が0以外】
			if(i2c_sts.retry != 0)
			{
				i2c_sts.retry--;				///// リトライ回数更新
				ret_proc = RET_CONTINUE;		///// 戻り値：処理継続
				i2c_sts.sts = 0;				///// 処理ステータス初期化
			}
		}
		////【処理実行後、読み込み完了の場合】
		else if(ret_proc == RET_COMPLETE)
		{
			memcpy(eep_ordf_tbl[i2c_sts.detail.eeprom_rw].data,
					&i2c_ctl_inf.rx_buf[0],eep_ordf_tbl[i2c_sts.detail.eeprom_rw].size);

			/////【データ(1ページ)読み込みの場合】
			if(fram_access_sts == STS_FRAM_READ_DATA_1PAGE)
			{
				////// 2ページ目に１ページデータを書込む為、アクセスフラグ(2ページ)開始書込みをセットする。
				fram_access_sts = STS_FRAM_READ_ACCESS_2PAGE_S;
			}
			/////【データ(2ページ)読み込みの場合】
			else
			{
				////// 1ページ目に2ページデータを書込む為、アクセスフラグ(1ページ)開始書込みをセットする。
				fram_access_sts = STS_FRAM_READ_ACCESS_1PAGE_S;
			}
			///// 処理継続に変更する。
			ret_proc = RET_CONTINUE;
			///// 処理ステータス初期化
			i2c_sts.sts = 0;
			///// 書込み開始の為、リトライ回数を初期化する。
			i2c_sts.retry = ERR_RETRY_EEP_W;
		}
		///【その他】
		else
		{
			////RET_CONTINUE
		}

	}
	///【その他】
	else
	{
		//// イリーガル
		ret_proc = RET_ERROR;		//// 異常発生
	}
	///return(ret_proc)
	return(ret_proc);

}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: FRAM読み込みアクセスフラグ開始書込み処理(二重化対応)		
	ﾓｼﾞｭｰﾙ番号	: 1.1.7.4													
	機能 		: FRAM読み込みアクセスフラグ開始書込み処理を行う。			
	呼出し		: char	i2c_fram_rdwr_acf_s(void)							
	引数		: なし														
	戻り値		: 処理結果													
					・RET_COMPLETE	完了									
					・RET_CONTINUE	処理継続								
					・RET_ERROR		異常発生								
	備考		: 読み込んだデータとは別のページに設定値を書き込む為、		
				  アクセスフラグをアクセス中に書き込む						
 ****************************************************************************/
char i2c_fram_rdwr_acf_s(void)
{
	char	ret_proc;		///ローカルデータ：処理結果

	///【I2C通信ステータスが EEPROM書込み or 記憶消去(EEPROM)処理数 未満】
	if(i2c_sts.sts < STS_WR_EEP_TOTAL)
	{
		//// 【処理ステータスが書込み開始の場合】
		if(i2c_sts.sts == STS_W_ST_WR)
		{
			///// 書込みバイト数へアクセスフラグのバイト数をセットする
			i2c_sts.detail.byte = EEP_SIZE_ACCESSFLG;

			/////【1ページ目アクセスフラグ書込みの場合】
			if(fram_access_sts == STS_FRAM_READ_ACCESS_1PAGE_S)
			{
				////// FRAMアクセスフラグ(1ページ)をFRAMアクセス中にする。
				fram_access_flg1 = STS_FRAM_ACT_ON;
				////// 書込み開始アドレスへアクセスフラグ(1ページ)アドレスをセットする。
				i2c_sts.detail.adr = eep_ordf_tbl[i2c_sts.detail.eeprom_rw].access;
				memcpy(&i2c_sts.detail.data[0], &fram_access_flg1, i2c_sts.detail.byte);
			}
			/////【２ページ目アクセスフラグ書込みの場合】
			else
			{
				////// FRAMアクセスフラグ(2ページ)をFRAMアクセス中にする。
				fram_access_flg2 = STS_FRAM_ACT_ON;
				////// 書込み開始アドレスへアクセスフラグ(2ページ)アドレスをセットする。
				i2c_sts.detail.adr = eep_ordf_tbl[i2c_sts.detail.eeprom_rw].access2;
				memcpy(&i2c_sts.detail.data[0], &fram_access_flg2, i2c_sts.detail.byte);
			}
		}
		//// 書込み共通処理実行
		ret_proc = eep_wt_tbl_ex[i2c_sts.sts]();
		////【処理実行後、エラーが発生した場合はリトライ回数分同じ処理を行う】
		if(ret_proc == RET_ERROR)
		{
			/////【リトライ回数が0以外】
			if(i2c_sts.retry != 0)
			{
				i2c_sts.retry--;				////// リトライ回数更新
				ret_proc = RET_CONTINUE;		////// 戻り値：処理継続
				i2c_sts.sts = 0;				////// 処理ステータス初期化
			}
		}
		////【処理実行後、書込み完了の場合】
		else if(ret_proc == RET_COMPLETE)
		{
			/////【1ページ目アクセスフラグ書込みの場合】
			if(fram_access_sts == STS_FRAM_READ_ACCESS_1PAGE_S)
			{
				//////データ(1ページ)書込みに遷移する。
				fram_access_sts = STS_FRAM_READ_DATA_1PAGE_WRITE;
			}
			/////【2ページ目アクセスフラグ書込みの場合】
			else
			{
				//////データ(2ページ)書込みに遷移する。
				fram_access_sts = STS_FRAM_READ_DATA_2PAGE_WRITE;
			}
			///// 処理継続に変更する。
			ret_proc = RET_CONTINUE;
			///// 処理ステータス初期化
			i2c_sts.sts = 0;
			///// 書込み開始の為、リトライ回数を初期化する。
			i2c_sts.retry = ERR_RETRY_EEP_W;
		}
		///【その他】
		else
		{
			////RET_CONTINUE
		}

	}
	///【その他】
	else
	{
		//// イリーガル
		ret_proc = RET_ERROR;		//// 異常発生
	}
	///return(ret_proc)
	return(ret_proc);	
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: FRAM読み込みデータ書込み処理(二重化対応)					
	ﾓｼﾞｭｰﾙ番号	: 1.1.7.5													
	機能 		: FRAM読み込みデータ書込み処理を行う。						
	呼出し		: char	i2c_fram_rdwr_data(void)							
	引数		: なし														
	戻り値		: 処理結果													
					・RET_COMPLETE	完了									
					・RET_CONTINUE	処理継続								
					・RET_ERROR		異常発生								
	備考		: 読み込んだデータとは別のページに設定値を書き込む			
 ****************************************************************************/
char i2c_fram_rdwr_data(void)
{
	char	ret_proc;		///ローカルデータ：処理結果

	///処理結果：処理なし
	ret_proc = RET_NON;

	///【I2C通信ステータスが EEPROM書込み or 記憶消去(EEPROM)処理数 未満】
	if(i2c_sts.sts < STS_WR_EEP_TOTAL)
	{
		//// 【処理ステータスが書込み開始の場合】
		if(i2c_sts.sts == STS_W_ST_WR)
		{
			///// 書込みバイト数へ書込みデータのバイト数をセットする
			i2c_sts.detail.byte = eep_ordf_tbl[i2c_sts.detail.eeprom_rw].size;
			
			///// 書込みデータを送信バッファへコピーする。
			memcpy(&i2c_sts.detail.data[0], eep_ordf_tbl[i2c_sts.detail.eeprom_rw].data, i2c_sts.detail.byte);

			/////【1ページ目データ書込み】
			if(fram_access_sts == STS_FRAM_READ_DATA_1PAGE_WRITE)
			{
				////// 書込みアドレスへ1ページ目アドレスをセットする。
				i2c_sts.detail.adr = eep_ordf_tbl[i2c_sts.detail.eeprom_rw].adr;
			}
			/////【2ページ目データ書込み】
			else
			{
				////// 書込みアドレスへ2ページ目アドレスをセットする。
				i2c_sts.detail.adr = eep_ordf_tbl[i2c_sts.detail.eeprom_rw].adr2;
			}
		}

		//// 書込み共通処理実行
		ret_proc = eep_wt_tbl_ex[i2c_sts.sts]();

		////【処理実行後、エラーが発生した場合はリトライ回数分同じ処理を行う】
		if(ret_proc == RET_ERROR)
		{
			/////【リトライ回数が0以外】
			if(i2c_sts.retry != 0)
			{
				i2c_sts.retry--;				////// リトライ回数更新
				ret_proc = RET_CONTINUE;		////// 戻り値：処理継続
				i2c_sts.sts = 0;				////// 処理ステータス初期化
			}
		}
		////【処理実行後、書込み完了の場合】
		else if(ret_proc == RET_COMPLETE)
		{
			/////【1ページ目データ書込みの場合】
			if(fram_access_sts == STS_FRAM_READ_DATA_1PAGE_WRITE)
			{
				//////アクセスフラグ(1ページ)終了書込み
				fram_access_sts = STS_FRAM_READ_ACCESS_1PAGE_E;
			}
			/////【2ページ目データ書込みの場合】
			else
			{
				//////アクセスフラグ(2ページ)終了書込み
				fram_access_sts = STS_FRAM_READ_ACCESS_2PAGE_E;
			}
			///// 処理継続に変更する。
			ret_proc = RET_CONTINUE;
			///// 処理ステータス初期化
			i2c_sts.sts = 0;
			///// 書込み開始の為、リトライ回数を初期化する。
			i2c_sts.retry = ERR_RETRY_EEP_W;
		}
		///【その他】
		else
		{
			////RET_CONTINUE
		}

	}
	///【その他】
	else
	{
		//// イリーガル
		ret_proc = RET_ERROR;		//// 異常発生
	}
	///return(ret_proc)
	return(ret_proc);	
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: FRAM読み込みアクセスフラグ終了書込み処理(二重化対応)		
	ﾓｼﾞｭｰﾙ番号	: 1.1.7.6													
	機能 		: FRAM読み込みアクセスフラグ終了書込み処理を行う。			
	呼出し		: char	i2c_fram_rdwr_acf_e(void)							
	引数		: なし														
	戻り値		: 処理結果													
					・RET_COMPLETE	完了									
					・RET_CONTINUE	処理継続								
					・RET_ERROR		異常発生								
	備考		: 読み込んだデータとは別のページに設定値を書き込む為、		
				  アクセスフラグを未アクセスを書き込む						
 ****************************************************************************/
char i2c_fram_rdwr_acf_e(void)
{
	char	ret_proc;		///ローカルデータ：処理結果

	///処理結果：処理なし
	ret_proc = RET_NON;

	///【I2C通信ステータスが EEPROM書込み or 記憶消去(EEPROM)処理数 未満】
	if(i2c_sts.sts < STS_WR_EEP_TOTAL)
	{
		//// 【処理ステータスが書込み開始の場合】
		if(i2c_sts.sts == STS_W_ST_WR)
		{
			///// 書込みバイト数へアクセスフラグのバイト数をセットする
			i2c_sts.detail.byte = EEP_SIZE_ACCESSFLG;

			/////【1ページ目アクセスフラグ】
			if(fram_access_sts == STS_FRAM_READ_ACCESS_1PAGE_E)
			{
				////// FRAMアクセスフラグ(1ページ)をFRAM未アクセスにする。
				fram_access_flg1 = STS_FRAM_ACT_OFF;
				////// 書込み開始アドレスへアクセスフラグ(1ページ)アドレスをセットする。
				i2c_sts.detail.adr = eep_ordf_tbl[i2c_sts.detail.eeprom_rw].access;
				memcpy(&i2c_sts.detail.data[0], &fram_access_flg1, i2c_sts.detail.byte);
			}
			/////【２ページ目アクセスフラグ】
			else
			{
				////// FRAMアクセスフラグ(2ページ)をFRAM未アクセスにする。
				fram_access_flg2 = STS_FRAM_ACT_OFF;
				////// 書込み開始アドレスへアクセスフラグ(2ページ)アドレスをセットする。
				i2c_sts.detail.adr = eep_ordf_tbl[i2c_sts.detail.eeprom_rw].access2;
				memcpy(&i2c_sts.detail.data[0], &fram_access_flg2, i2c_sts.detail.byte);
			}
		}
		//// 書込み共通処理実行
		ret_proc = eep_wt_tbl_ex[i2c_sts.sts]();
		////【処理実行後、エラーが発生した場合はリトライ回数分同じ処理を行う】
		if(ret_proc == RET_ERROR)
		{
			/////【リトライ回数が0以外】
			if(i2c_sts.retry != 0)
			{
				i2c_sts.retry--;				///// リトライ回数更新
				ret_proc = RET_CONTINUE;		///// 戻り値：処理継続
				i2c_sts.sts = 0;				///// 処理ステータス初期化
			}
		}
		////【処理実行後、書込み完了の場合】
		else if(ret_proc == RET_COMPLETE)
		{
			/////FRAM読み込み完了をセットする。
			fram_access_sts = STS_FRAM_READ_END;
			///// 処理継続に変更する。
			ret_proc = RET_CONTINUE;
			///// 処理ステータス初期化
			i2c_sts.sts = 0;
		}
		///【その他】
		else
		{
			////RET_CONTINUE
		}

	}
	///【その他】
	else
	{
		//// イリーガル
		ret_proc = RET_ERROR;		//// 異常発生
	}
	///return(ret_proc)
	return(ret_proc);
	
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: FRAM読み込み完了処理(二重化対応)							
	ﾓｼﾞｭｰﾙ番号	: 1.1.7.7													
	機能 		: FRAM読み込み完了処理を行う。								
	呼出し		: char	i2c_fram_rd_end(void)								
	引数		: なし														
	戻り値		: 処理結果													
					・RET_COMPLETE	完了									
	備考		: なし														
 ****************************************************************************/
char i2c_fram_rd_end(void)
{
	///FRAM処理ステータスを初期化
	fram_access_sts = STS_FRAM_READ_START;
	/// FRAMアクセスフラグ(1ページ)をFRAM未アクセスにする。
	fram_access_flg1 = STS_FRAM_ACT_OFF;
	/// FRAMアクセスフラグ(2ページ)をFRAM未アクセスにする。
	fram_access_flg2 = STS_FRAM_ACT_OFF;
	/// FRAMアクセスリトライへ１をセットする。
	fram_access_rtry = 1;

	///return(RET_COMPLETE)
	return(RET_COMPLETE);
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: FRAM読み込みエラー時の初期化処理							
	ﾓｼﾞｭｰﾙ番号	: 1.1.7.8													
	機能 		: FRAM読み込みエラーにて設定毎に初期化処理を行う。			
	呼出し		: void	i2c_fram_rd_err_reset(void)							
	引数		: なし														
	戻り値		: なし														
	備考		: なし														
 ****************************************************************************/
void i2c_fram_rd_err_reset(
uchar eeprom_rw				//FRAM読書き項目
)
{
	///【FRAM読書き項目チェック】
	switch(eeprom_rw)
	{
		//// 【LCD設定値の場合】
		case (uchar)EEP_LCD_SET:
			///// LCD設定値(LCD1：コントラスト)に2をセット
			lcd_set.lcd1.contrast			= 2;
			///// LCD設定値(LCD1：表示方向)リセット
			lcd_set.lcd1.directin			= 0;
			///// LCD設定値(LCD1：バックライト点灯方式)リセット
			lcd_set.lcd1.lcdbl				= 0;
//@ [D006] 2016-06-10 追加(正岡) start
			///// LCD設定値(LCD1：LCD反転表示設定値)リセット
			lcd_set.lcd1.rev_bw				= 0;
//@ [D006] 2016-06-10 追加(正岡) end
			break;
		////【LED輝度調整値の場合】
		case (uchar)EEP_LCD_BR:
//@ [D090] 2016-06-30 変更(香川) start
//@			///// LCD設定値(LCD2：白色LED輝度調整値)に3をセット
//@			lcd_set.lcd2.br_w				= 3;
//@			///// LCD設定値(LCD2：赤色LED輝度調整値)に3をセット
//@			lcd_set.lcd2.br_r				= 3;
			///// LCD設定値(LCD2：白色LED輝度調整値)に4をセット
			lcd_set.lcd2.br_w				= 4;
			///// LCD設定値(LCD2：赤色LED輝度調整値)に4をセット
			lcd_set.lcd2.br_r				= 4;
//@ [D090] 2016-06-30 変更(香川) end
//@ [D033] 2016-07-10 追加(三並) start
			///// LCD設定値(LCD2：警報バックライト設定値)リセット
			lcd_set.lcd2.al_bl				= 0;
//@ [D033] 2016-07-10 追加(三並) end
			///// LCD設定値(LCD2：In/Ir表示切替設定)リセット
			lcd_set.lcd2.InIr_chg			= 0;
			break;
		////【表示状態記憶値の場合】
		case (uchar)EEP_DISPSTS:
//@ [D002] 2016-06-21 変更(香川)start
//@			///// 表示状態(メインメニュー番号)リセット
//@			dispsts.meter.lcd.main_menu		= 0;
//@			///// 表示状態(計測値表示有無)リセット
//@			dispsts.meter.lcd.disp_on_off	= 0;
//@			///// 表示状態(計測値種別番号)リセット
//@			dispsts.meter.lcd.meter_num		= 0;
//@			///// 表示状態(画面番号)初期化リセット
//@			dispsts.meter.lcd.disp_num 		= 0;
//@			///// 表示状態(遮断器種別)に0xFFをセット
//@			dispsts.meter.lcd.btype			= 0xFF;
//@			///// 表示状態(極数)に0xFFをセット
//@			dispsts.meter.lcd.pole			= 0xFF;
//@			///// 表示状態(用途別種別)に0xFFをセット
//@			dispsts.meter.lcd.utype			= 0xFF;
			///// LCD表示状態の初期化
			init_dispsts_meter_lcd();	///// LCD表示状態初期化関数	<A.49>
//@ [D002] 2016-06-21 変更(香川)end
			break;
		////【エラー情報の場合】
		case (uchar)EEP_ERROR_INFO:
			///// エラー情報リセット
			err_status 						= 0;
			break;
		////【ITEM表示有無設定状態記憶値の場合】
		case (uchar)EEP_ITEM_SET:
			///// ITEM_S設定値をすべて表示ONにリセットする。
			lcd_set.lcd3.meter_view = SET_ISEL_DEFAULT;
			break;
		////【FREE画面登録内容記憶(1ページ)】
		case (uchar)EEP_FREE_SET1P:
			///// FREE_S設定 1ページを登録無しとする。
			memset(&lcd_set.lcd3.meter_free_sel[SET_DSP_FREE_14PL][0],0x00,6);
			break;
		////【FREE画面登録内容記憶(2ページ)】
		case (uchar)EEP_FREE_SET2P:
			///// FREE_S設定 2ページを登録無しとする。
			memset(&lcd_set.lcd3.meter_free_sel[SET_DSP_FREE_24PL][0],0x00,6);
			break;
		////【FREE画面登録内容記憶(3ページ)の場合】
		case (uchar)EEP_FREE_SET3P:
			///// FREE_S設定 3ページを登録無しとする。
			memset(&lcd_set.lcd3.meter_free_sel[SET_DSP_FREE_34PL][0],0x00,6);
			break;
		////【FREE画面登録内容記憶(4ページ)の場合】
		case (uchar)EEP_FREE_SET4P:
			///// FREE_S設定 4ページを登録無しとする。
			memset(&lcd_set.lcd3.meter_free_sel[SET_DSP_FREE_44PL][0],0x00,6);
			break;
		////【その他】
		default:
			/////処理なし
			break;
	}
}
//@ [B040] 2015-02-13 追加(三並)end

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: I2C通信プログラム(イニシャル)								
   ﾓｼﾞｭｰﾙ番号	: 1.2														
   機能 		: プログラム間・モジュール間データ初期化・EEPROMソフトウェアリセット・I2Cモード設定
   呼出し		: void	ini_i2c_com(void)									
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void	ini_i2c_com(void)
{
	i2c_ini_data();									/// 共通データ初期化				<1.2.1>
	LIB_fram_reset();								/// FRAMリセット					<Z.1>
	i2c_mode_set(EEP_PS);							/// I2Cモード設定				<A.1>
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 共通データ初期化											
   ﾓｼﾞｭｰﾙ番号	: 1.2.1														
   機能 		: プログラム間・モジュール間データ初期化					
   呼出し		: void	i2c_ini_data(void)									
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void	i2c_ini_data(void)
{
	///	プログラム間共通データ初期化
	/// なし

	///	モジュール間共通データ初期化
	/// I2C通信ステータス
	memset(&i2c_sts, 0x00, sizeof(i2c_sts));
	/// FRAMチェック情報
	memset(&i2c_eep_chk, 0x00, sizeof(i2c_eep_chk));
	/// FRAM書込み要求スタック
	memset(&i2c_eep_w_stack, 0x00, sizeof(i2c_eep_w_stack));
	/// EEPROM読書き用ワーク
	memset(&eep_rw_buf, 0x00, sizeof(EEP_RW_BUF));
//	// ページセレクトデータ
//	ps_date = 0;
	/// FRAMリセット要求
	fram_reset_req = 0;

//@ [B040] 2015-02-13 追加(三並)start
	///FRAM処理ステータスを初期化
	fram_access_sts = STS_FRAM_WRITE_START;	//@ 0 (STS_FRAM_READ_STARTも同値)
	/// FRAMアクセスフラグ(1ページ)をFRAM未アクセスにする。
	fram_access_flg1 = STS_FRAM_ACT_OFF;
	/// FRAMアクセスフラグ(2ページ)をFRAM未アクセスにする。
	fram_access_flg2 = STS_FRAM_ACT_OFF;
	/// FRAMアクセスリトライへ１をセットする。
	fram_access_rtry = 1;
//@ [B040] 2015-02-13 追加(三並)end

}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: UCB0RX(I2C MODE)割込み処理								
   ﾓｼﾞｭｰﾙ番号	: 1.3														
   機能 		: I2Cバス通信によるデータ受信処理を行う。					
   呼出し		: void int_ucb0rx(void)										
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void int_ucb0rx(void)
{
	volatile	uchar	dumy;					///ローカルデータ：ダミー

	///受信割込み要求フラグクリア
//	IFG2 &= (uchar)(UCB0RXIFG^0xff);
	UCB0IFG &= (uchar)(UCRXIFG^0xff);

	///【1バイト受信のとき】
	if(i2c_ctl_inf.dcnt == 1)
	{
		////【未受信のとき】
		if(i2c_ctl_inf.bn == 1)
		{
			UCB0CTL1 |= UCTXSTP;					///// ｽﾄｯﾌﾟｺﾝﾃﾞｨｼｮﾝ生成
			*(i2c_ctl_inf.dat_p) 	= UCB0RXBUF;	///// 読出しデータセット
			i2c_ctl_inf.bn--;						///// 読出しデータバイト数デクリメント
		}
		////【受信済みのとき】
		else
		{
			dumy = UCB0RXBUF;						///// 読み捨て
			i2c_ctl_inf.req = OFF;					///// EEPROMﾃﾞｰﾀ読出し終了
		}
		////return
		return;
	}

	///不正割込みチェック
	///【読み出しデータバイトが0より高い】
	if(i2c_ctl_inf.bn > 0)
	{
		i2c_ctl_inf.bn--;					//// 読出しデータバイト数デクリメント
		////【読み出しデータバイトが0より高い】
		if(i2c_ctl_inf.bn > 0)
		{
			//!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
			// 重要なポイント！！！！！												!
			// 																		!
			// RXデータをリードした途端にCLK出力が開始されるため					!
			// RXデータリード後では間に合わないケースが出てくる。					!
			// 今回のプロトにおいて実際に発生。										!
			// 対策として、最終バイト時は、先にSTOPコンディションをセットした後		!
			// RXデータをリードすることとした。										!
			// 																		!
			//!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	
			/////【読出しデータが残１バイトであればｽﾄｯﾌﾟｺﾝﾃﾞｨｼｮﾝを生成する】
			if( i2c_ctl_inf.bn == 1 )
			{
				UCB0CTL1 |= UCTXSTP;				////// ｽﾄｯﾌﾟｺﾝﾃﾞｨｼｮﾝ生成
			}
	
			*(i2c_ctl_inf.dat_p) = UCB0RXBUF;		///// 読出しデータセット
			i2c_ctl_inf.dat_p++;
	
		}
		////【その他】
		else
		{
			////受信完了
			*(i2c_ctl_inf.dat_p) = UCB0RXBUF;		//// 読出しデータセット
			i2c_ctl_inf.req = OFF;					//// 受信終了
		}
	}
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: UCB0TX(I2C MODE)割込み処理								
   ﾓｼﾞｭｰﾙ番号	: 1.4														
   機能 		: I2Cバス通信によるデータ送信処理を行う。					
   呼出し		: void int_ucb0tx(void)										
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void int_ucb0tx(void)
{
	///送信割込み要求フラグクリア
//	IFG2 &= (uchar)(UCB0TXIFG^0xff);	// Clear USCI_B0 TX int flag
	UCB0IFG &= (uchar)(UCTXIFG^0xff);	/// Clear USCI_B0 TX int flag

	///【アドレス送信処理(アドレスが１ﾊﾞｲﾄ以外時は addtxend で判定する)】
	if(i2c_ctl_inf.addtxend == EEP_CTL_INF_NOADR)
	{
		UCB0TXBUF = i2c_ctl_inf.st;			//// 送信アドレスセット
		i2c_ctl_inf.addtxend = EEP_CTL_INF_SNDADR;
	}

	///【受信目的時は受信処理へ移行するため、送信処理を終了にする】
	else if(i2c_ctl_inf.addsel == EEP_CTL_INF_RDADD)
	{
		i2c_ctl_inf.req = OFF;				//// 終了
	}

	///【データ送信処理】
	else
	{
		////【送信バイト数チェック】
		if(i2c_ctl_inf.bn > 0)		
		{
			UCB0TXBUF = *(i2c_ctl_inf.dat_p);	///// 書込みデータ送信
			i2c_ctl_inf.dat_p++;				///// 書込みデータ格納アドレス更新
			i2c_ctl_inf.bn--;					///// 送信バイト数デクリメント
		}
		////【その他】
		else
		{
			/////データ送信完了
			UCB0CTL1 |= UCTXSTP;				///// ｽﾄｯﾌﾟｺﾝﾃﾞｨｼｮﾝ生成
			i2c_ctl_inf.req = OFF;				///// データ送信終了
		}
	}
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: UCB0ERR(I2C MODE)割込み処理								
   ﾓｼﾞｭｰﾙ番号	: 1.5														
   機能 		: NAK受信によりI2Cバス通信を停止するための処理を行う。		
   呼出し		: void int_ucb0err(void)									
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void int_ucb0err(void)
{
	/// ＮＡＫ受信割込み要求フラグクリア
	UCB0STAT &= ~UCNACKIFG;

	/// ストップコンディション出力開始
	UCB0CTL1 |= UCTXSTP;		/// I2C stop condition

	///I2C制御情報設定
	i2c_ctl_inf.sts = NG;		/// 異常
	i2c_ctl_inf.req = OFF;		/// 終了
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: I2C0ｲﾝﾀﾌｪｰｽ初期設定										
   ﾓｼﾞｭｰﾙ番号	: A.2														
   機能 		: I2Cバスの初期設定を行う。									
   呼出し		: void i2c_mode_set(ushort dev)								
   引数			: ushort ps  I2Cデバイスアドレス							
   戻り値		: なし														
   備考			: なし
 ****************************************************************************/
void i2c_mode_set(
ushort dev										//I2Cデバイスアドレス
)
{

	P2SEL0 	|= (uchar)EEPROM_P2_OUT;			/// P2機能選択レジスタ０(UCB0SCL/UCB0SDA)

	UCB0CTLW0 = UCMST + UCMODE_3 + UCSYNC + UCSSEL_2 + UCSWRST;	/// I2Cモード選択

	UCB0BR0 = 0xF0;								/// ボーレート設定下位/上位
	UCB0BR1 = 0x00;								/// 102.4kbps(102400=1/(1/24576M*240))

	UCB0I2CSA = dev;							/// Slave address is 00A0h(初期値に戻す)
	UCB0CTL1 &= (uchar)(UCSWRST^0xff);			/// Clear SW reset,resume operation

//	IFG2 &= (uchar)(UCB0TXIFG^0xff);			// USCI_B0 transmit interrupt flag
//	IFG2 &= (uchar)(UCB0RXIFG^0xff);			// USCI_B0 receive interrupt flag
//	IE2 |= (UCB0TXIE + UCB0RXIE);				// Enable TX/RX interrupt
	UCB0IFG &= (uchar)(UCTXIFG^0xff);			/// USCI_B0 transmit interrupt flag
	UCB0IFG &= (uchar)(UCRXIFG^0xff);			/// USCI_B0 receive interrupt flag
	UCB0IE |= (UCTXIE + UCRXIE);				/// Enable TX/RX interrupt

	UCB0STAT &= (uchar)~(UCNACKIFG | UCSTPIFG | UCSTTIFG | UCALIFG);
												/// Not-acknowledge received interrupt flag
												/// Not-STOP Condition interrupt Flag
												/// Not-START Condition interrupt Flag
												/// Not-Arbitration Lost interrupt Flag
//	UCB0I2CIE |= UCNACKIE;						// Enable not acknowledge interrupt
	UCB0IE |= UCNACKIE;							/// Enable not acknowledge interrupt
}

//@ [-50] 2014-09-30 削除(吉井) start
//@/****************************************************************************
//@   ﾓｼﾞｭｰﾙ名		: us待ちタイマ												
//@   ﾓｼﾞｭｰﾙ番号	: Z.x														
//@   機能 			: usタイマを構成する。										
//@   呼出し		: void wait_us(uchar wait)									
//@   引数			: uchar wait  マイクロセック待ち時間						
//@   戻り値		: なし														
//@   備考			: なし														
//@ ****************************************************************************/
//@void wait_us(
//@uchar wait						//マイクロセック待ち時間
//@)
//@{
//@	///Loop 1 start
//@	while (wait != 0)
//@	{
//@		LIB_wait_1us();
//@		wait--;
//@	///Loop 1 end
//@	}
//@}
//@ [-50] 2014-09-30 削除(吉井) end

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: FRAMリセット												
   ﾓｼﾞｭｰﾙ番号	: Z.1														
   機能 		: FRAMのリセットを行う。									
   呼出し		: void LIB_fram_reset(void)									
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void LIB_fram_reset(void)
{
	uchar		loop_cnt;						///ローカルデータ：ループカウント

	P1OUT 	|= EEP_PROTECT_BIT;					/// プロテクト
	P2OUT	|= EEPROM_P2_OUT;					/// P2_6,P2_5:High
	P2DIR	|= EEPROM_P2_OUT;					/// P2_6,P2_5:出力モード
//	P2SEL0 	&= (uchar)EEPROM_P2_IN;				// P2機能選択レジスタ０(UCB0SCL/UCB0SDA)をポート
	P2SEL0 	&= (uchar)(EEPROM_P2_OUT^0xFF);		/// P2機能選択レジスタ０(UCB0SCL/UCB0SDA)をポート

//@ [-50] 2014-09-30 変更(吉井) start
//@	wait_us(5-2);								/// 5us待ち
	SWTIMER_5US;								/// 5us待ち
//@ [-50] 2014-09-30 変更(吉井) end
	///Loop 1 start
	for (loop_cnt = 0; loop_cnt < 2; loop_cnt++)
	{
		////	ダミークロック出力
		P2OUT &= (uchar)(EEP_SCL^0xFF);			//// P2_5:Low
//@ [-50] 2014-09-30 変更(吉井) start
//@		wait_us(5-2);							//// 5us待ち
		SWTIMER_5US;							//// 5us待ち
//@ [-50] 2014-09-30 変更(吉井) end
		P2OUT |= EEP_SCL;						//// P2_5:High
//@ [-50] 2014-09-30 変更(吉井) start
//@		wait_us(5-2);							//// 5us待ち
		SWTIMER_5US;							//// 5us待ち
//@ [-50] 2014-09-30 変更(吉井) end
		//// スタートコンディション出力
		P2OUT &= (uchar)(EEP_SDA^0xFF);			//// P2_6:Low
//@ [-50] 2014-09-30 変更(吉井) start
//@		wait_us(5-2);							//// 5us待ち
		SWTIMER_5US;							//// 5us待ち
//@ [-50] 2014-09-30 変更(吉井) end
		//// ストップコンディション出力
		P2OUT |= EEP_SDA;						//// P3_4:High
//@ [-50] 2014-09-30 変更(吉井) start
//@		wait_us(5-2);							//// 5us待ち
		SWTIMER_5US;							//// 5us待ち
//@ [-50] 2014-09-30 変更(吉井) end
	///Loop 1 end
	}

	/// スタートコンディション出力
	P2OUT &= (uchar)(EEP_SDA^0xFF);				/// P2_6:Low
//@ [-50] 2014-09-30 変更(吉井) start
//@	wait_us(5-2);								/// 5us待ち
	SWTIMER_5US;								/// 5us待ち
//@ [-50] 2014-09-30 変更(吉井) end
	P2OUT &= (uchar)(EEP_SCL^0xFF);				/// P2_5:Low
//@ [-50] 2014-09-30 変更(吉井) start
//@	wait_us(5-2);								/// 5us待ち
	SWTIMER_5US;								/// 5us待ち
//@ [-50] 2014-09-30 変更(吉井) end

	/// SDA端子を'H'にしダミークロック中はFFhを出力
	P2OUT |= EEP_SDA;							/// P2_6:High
//@ [-50] 2014-09-30 変更(吉井) start
//@	wait_us(5-2);								/// 5us待ち
	SWTIMER_5US;								/// 5us待ち
//@ [-50] 2014-09-30 変更(吉井) end

	///	ダミークロック３２クロック出力
	///Loop 2 start
	for (loop_cnt = 0 ; loop_cnt < 32 ; loop_cnt++)
	{
		P2OUT |= EEP_SCL;						//// P2_5:High
//@ [-50] 2014-09-30 変更(吉井) start
//@		wait_us(5-2);							//// 5us待ち
		SWTIMER_5US;							//// 5us待ち
//@ [-50] 2014-09-30 変更(吉井) end
		P2OUT &= (uchar)(EEP_SCL^0xFF);			//// P2_5:Low
//@ [-50] 2014-09-30 変更(吉井) start
//@		wait_us(5-2);							//// 5us待ち
		SWTIMER_5US;							//// 5us待ち
//@ [-50] 2014-09-30 変更(吉井) end
	///Loop 2 end
	}
	P2OUT |= EEP_SCL;							/// P2_5:High
//@ [-50] 2014-09-30 変更(吉井) start
//@	wait_us(5-2);								/// 5us待ち
	SWTIMER_5US;								/// 5us待ち
//@ [-50] 2014-09-30 変更(吉井) end

	/// リスタートコンディション出力
	P2OUT &= (uchar)(EEP_SDA^0xFF);				/// P2_6:Low
//@ [-50] 2014-09-30 変更(吉井) start
//@	wait_us(5-2);								/// 5us待ち
	SWTIMER_5US;								/// 5us待ち
//@ [-50] 2014-09-30 変更(吉井) end

	/// ストップコンディション出力
	P2OUT |= EEP_SDA;							/// P2_6:High
//@ [-50] 2014-09-30 変更(吉井) start
//@	wait_us(5-2);								/// 5us待ち
	SWTIMER_5US;								/// 5us待ち
//@ [-50] 2014-09-30 変更(吉井) end

//	P2SEL |= EEPROM_P2_OUT;						// P2機能選択レジスタ０(UCB0SCL/UCB0SDA)
	P2SEL0 |= EEPROM_P2_OUT;					/// P2機能選択レジスタ０(UCB0SCL/UCB0SDA)
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: FRAM書込み(メイン処理)開始								
   ﾓｼﾞｭｰﾙ番号	: Z.2														
   機能 		: FRAM書込み(メイン処理)を開始させるための設定を行う。		
   呼出し		: uchar LIB_eep_wr_main_start(ushort st,ushort bn,uchar *dat_p)
   引数			: ushort st		 書込み開始アドレス(0～255)					
  				  ushort bn		 書込みバイト数(1～256)						
  				  uchar *dat_p	 書込みデータ格納先ポインタ					
  				  ushort ps		 ページセレクト								
   戻り値		: OK(0)、NG(1)書込み開始アドレス、バイト数異常				
   備考			: なし														
 ****************************************************************************/
uchar LIB_eep_wr_main_start(
ushort st,								//書込み開始アドレス(0～255)
ushort bn,								//書込みバイト数(1～256)
uchar *dat_p,							//書込みデータ格納先ポインタ
ushort ps								//ページセレクト
)
{
	char	ret_func;					///ローカルデータ：FRAM書込みアドレスチェック
	uchar	ret;						///ローカルデータ：戻り値
	uchar	ucwork;						///ローカルデータ：スレーブアドレス格納
	
	ret_func = eep_wr_adr_chk(st, bn);							/// FRAM書込みアドレスチェック <Z.2.1>
	///【FRAM書込みアドレスの戻り値がNG】
	if(ret_func == NG)
	{
		////return(NG)
		return(NG);
	}
//@ [B040] 2015-02-25 追加(三並)start
	///【 書込みページセレクトが8以上の場合】
	if (ps > 7)							
	{
		////return(NG)
		return(NG);
	}
//@ [B040] 2015-02-25 追加(三並)end
	ucwork = (EP_SLADD + ps);
	ret = __i2c_wr_main_start(ucwork,st,bn,dat_p);
	///return(ret)
	return ret;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: FRAM書込みアドレスチェック								
   ﾓｼﾞｭｰﾙ番号	: Z.2.1														
   機能 		: I2C書込み(メイン処理)を開始させるための設定を行う。		
   呼出し		: char eep_wr_adr_chk(ushort st,ushort bn)					
   引数			: ushort st		 書込み開始アドレス(0～255)					
  				  ushort bn		 書込みバイト数(1～256)						
   戻り値		: OK(0)、NG(1)書込みバイト数異常							
   備考			: なし														
 ****************************************************************************/
char eep_wr_adr_chk(
ushort st,									//書込み開始アドレス(0～255)
ushort bn									//書込みバイト数(1～256)
)
{
	///【書込み開始アドレスが EEPROM最終アドレスより高い】
	if(st > EEP_END_ADR)
	{
		///return(NG)
		return(NG);							//// 最終ｱﾄﾞﾚｽを超えているので異常終了
	}
	///【(書込み開始アドレス + 書込みバイト数) がEEPROM最終アドレスより高い】
	if ((st + bn -1) > EEP_END_ADR)		/// (書込み開始アドレス + 書込みバイト数) は最終ｱﾄﾞﾚｽを超えてはならない
	{
		///return(NG)
		return(NG);							//// 最終ｱﾄﾞﾚｽを超えたの異常終了
	}
	///【書込みバイト数が1バイト以下】
	if (bn < 1)							/// 書込みバイト数が1バイト以上なければ処理できない
	{
		////return(NG)
		return(NG);							//// 書込みﾊﾞｲﾄ数が1ﾊﾞｲﾄもないので異常終了
	}
	///【書込みバイト数がEEPROMサイズより高い】
	if (bn > EP_SZ_CAP)					/// 書込みバイト数がEEPROMサイズを超えると処理できない
	{
		////return(NG)
		return(NG);							//// 書込みﾊﾞｲﾄ数が1ﾊﾞｲﾄもないので異常終了
	}
	///return(OK)
	return(OK);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: I2C書込み(メイン処理)
   ﾓｼﾞｭｰﾙ番号	: Z.3
   機能 		: はまり込まないI2C書込み処理を行う。
   呼出し		: void LIB_i2c_wr_main_ctl(void)
   引数			: なし
   戻り値		: なし
   備考			: なし
 ****************************************************************************/
void LIB_i2c_wr_main_ctl(void)
{
	char	ret_val;		/// ローカルデータ：下位関数戻り値

	///【I2C制御情報メイン処理書込みステータス】
	switch(i2c_ctl_inf.main_proc.wr_sts)
	{
		////【アイドル】
		case EEP_MAIN_WR_IDLE:		
			/////【メイン処理書き込み要求があり】
			if(i2c_ctl_inf.main_proc.wr_req == ON)
			{
				////// 要求あり
				i2c_ctl_inf.main_proc.wr_req = OFF;						////// 要求なし
				i2c_mode_set(eep_rw_buf.dev);
				i2c_wr_start(eep_rw_buf.dev, eep_rw_buf.st, eep_rw_buf.bn, eep_rw_buf.dat_p,
								eep_rw_buf.usendnum, &eep_rw_buf.page_w_cnt);			////// I2C書込み開始処理 
				
				i2c_ctl_inf.main_proc.wr_sts = EEP_MAIN_WR_WRITING;						////// 書込み送信完了待ち
				LIB_com_tim_write_1ms(D_TIM_1MS_EEPROM_CNT, EEP_MAIN_TM_OUT);			////// 汎用タイマライト
			}
			break;
		////【書込み送信完了待ち】
		case EEP_MAIN_WR_WRITING:	
			ret_val = i2c_wr_send_wait();								///// I2C書込み送信終了待ち処理 <Z.3.2>
			/////【I2C書込みデータ送信が完了を返した時】
			if (ret_val == COMPLETE)
			{
				i2c_ctl_inf.main_proc.wr_sts = EEP_MAIN_WR_STOP;						////// ｽﾄｯﾌﾟｺﾝﾃﾞｨｼｮﾝ送信完了待ち
				LIB_com_tim_write_1ms(D_TIM_1MS_EEPROM_CNT, EEP_MAIN_TM_OUT);			////// 汎用タイマライト
			}
			/////【2C書込みデータ送信が継続中と返した時】
			else if(ret_val == RUN)
			{
				////// 処理継続(無処理)
			}
			/////【その他】
			else
			{
				//////ストップコンディションを出力する。(UCB0CTL(b2:UCTXSTP)＝1)
				UCB0CTL1 |= UCTXSTP;
				i2c_ctl_inf.main_proc.wr_sts = EEP_MAIN_WR_ERROR_WAIT;					////// ｴﾗｰ処理完了待ち
				LIB_com_tim_write_1ms(D_TIM_1MS_EEPROM_CNT, EEP_ERR_TM_OUT);			////// 汎用タイマライト
			}
			break;
		////【ｽﾄｯﾌﾟｺﾝﾃﾞｨｼｮﾝ送信完了待ち】
		case EEP_MAIN_WR_STOP:			
			ret_val = i2c_wr_stop_wait();								///// I2C書込みｽﾄｯﾌﾟｺﾝﾃﾞｨｼｮﾝ出力待ち	<Z.3.3>
			/////【書込みデータ送信後のストップコンディションが完了を返した時】
			if (ret_val == COMPLETE)
			{
				i2c_ctl_inf.main_proc.wr_sts = EEP_MAIN_WR_WR_WAIT;						////// I2C書込み完了待ち
				LIB_com_tim_write_1ms(D_TIM_1MS_EEPROM_CNT, EEP_WR_CMP_TM_OUT);		////// 汎用タイマライト
			}
			/////【書込みデータ送信後のストップコンディションが継続中と返した時】
			else if(ret_val == RUN)
			{
				////// 処理継続(無処理)
			}
			/////【その他】
			else
			{
				//////ストップコンディションを出力する。(UCB0CTL(b2:UCTXSTP)＝1)
				UCB0CTL1 |= UCTXSTP;
				i2c_ctl_inf.main_proc.wr_sts = EEP_MAIN_WR_ERROR_WAIT;					////// ｴﾗｰ処理完了待ち
				LIB_com_tim_write_1ms(D_TIM_1MS_EEPROM_CNT, EEP_ERR_TM_OUT);			////// 汎用タイマライト
			}
			break;
		////【EEPROM書込み完了待ち】
		case EEP_MAIN_WR_WR_WAIT:		
			/////【FRAM制御用タイマカウンタが0】
			if(LIB_com_tim_read_1ms(D_TIM_1MS_EEPROM_CNT) == 0)
			{
				ret_val = i2c_wr_write_wait_main(eep_rw_buf.dev, eep_rw_buf.st, eep_rw_buf.bn, eep_rw_buf.dat_p,
											&eep_rw_buf.usendnum, eep_rw_buf.page_w_cnt);		////// I2C書込み完了待ち			<Z.14.1>
				//////【I2C書込み未完了】
				if (ret_val == CONTINUE)
				{
					/////// 全データ書込み未完了
					i2c_wr_start(eep_rw_buf.dev, eep_rw_buf.st, eep_rw_buf.bn, eep_rw_buf.dat_p,
									eep_rw_buf.usendnum, &eep_rw_buf.page_w_cnt);			/////// I2C書込み開始処理
					i2c_ctl_inf.main_proc.wr_sts = EEP_MAIN_WR_WRITING;						/////// 書込み送信完了待ち
					LIB_com_tim_write_1ms(D_TIM_1MS_EEPROM_CNT, EEP_MAIN_TM_OUT);			/////// 汎用タイマライト
				}
				//////【その他】
				else
				{
					/////// 全データ書込み完了
					i2c_ctl_inf.main_proc.wr_result = EEP_MAIN_RESULT_END;		/////// 正常完了
					i2c_ctl_inf.main_proc.wr_sts = EEP_MAIN_WR_IDLE;			/////// アイドル
				}
			}
			break;
		////【ｴﾗｰ処理完了待ち】
		case EEP_MAIN_WR_ERROR_WAIT:	
			/////【FRAM制御用タイマカウンタが0】
			if(LIB_com_tim_read_1ms(D_TIM_1MS_EEPROM_CNT) == 0)
			{
				i2c_mode_set(eep_rw_buf.dev);
				//////【(デバイスアドレス ｱﾝﾄﾞ ﾌﾞﾚｰｽﾞｱﾄﾞﾚｽ判定用マスク)がﾌﾞﾚｰｽﾞｱﾄﾞﾚｽと同じ】
				if( (eep_rw_buf.dev & __I2C_DEV_ADDR_MASK) == EP_SLADD )
				{
					///////ライトプロテクト
					EEP_PROTECT_PORT |= EEP_PROTECT_BIT;	/////// EEPROMﾌﾟﾛﾃｸﾄ
				}
				i2c_ctl_inf.main_proc.wr_result = EEP_MAIN_RESULT_ERROR;	////// エラー
				i2c_ctl_inf.main_proc.wr_sts = EEP_MAIN_WR_IDLE;			////// アイドル
			}
			break;
		////【その他】
		default:
			///// ここには来ない
			break;
	}
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: I2C書込み開始処理
   ﾓｼﾞｭｰﾙ番号	: Z.3.1
   機能 		: I2C書込みはﾍﾟｰｼﾞﾗｲﾄで行うため、書込みｱﾄﾞﾚｽと書込み容量に応じてﾍﾟｰｼﾞﾗｲﾄする値を算出する。
   呼出し		: i2c_wr_start(ushort dev, ushort st, ushort bn, uchar *dat_p, ushort i2c_wr_cnt,ushort *page_w_cnt)
   引数			: ushort dev	 I2Cデバイスアドレス
  				  ushort st		 書込み開始アドレス(0～255)
  				  ushort bn		 書込みバイト数(1～256)
  				  uchar *dat_p	 書込みデータ格納先ポインタ
 				  ushort *page_w_cnt	ページライトサイズ
  				  ushort i2c_wr_cnt	 書込み完了ﾊﾞｲﾄ数
   戻り値		: なし
   備考			: なし
 ****************************************************************************/
void i2c_wr_start(
ushort dev,								//I2Cデバイスアドレス
ushort st,								//書込み開始アドレス(0～255)
ushort bn,								//書込みバイト数(1～256)
uchar *dat_p,							//書込みデータ格納先ポインタ
ushort i2c_wr_cnt,						//書込み完了バイト数
ushort *page_w_cnt						//ページライトサイズ
)
{
	ushort		uswradr;								///ローカルデータ：書込みｱﾄﾞﾚｽ
	ushort		usendadr;								///ローカルデータ：書込み終了ｱﾄﾞﾚｽ
	ushort		usnum;									///ローカルデータ：ﾊﾞｲﾄ数
	istate_t	interrupt_flag;							///ローカルデータ：割込み状態フラグ

	///【デバイスアドレスがI2C EEPROMの場合】
	if( (dev & __I2C_DEV_ADDR_MASK) == EP_SLADD )
	{
		//// 8ﾊﾞｲﾄ単位(ｱﾄﾞﾚｽが8の倍数)までしか書き込めないので区切る
		uswradr = st + i2c_wr_cnt;
		usendadr = st + (bn - 1);
		////【書込みアドレス と 書込み終了アドレス が違う】
		if ((uswradr & EP_SZ_PAGE_CHK) != (usendadr & EP_SZ_PAGE_CHK))
		{
			///// 書込みｱﾄﾞﾚｽと書込み終了ｱﾄﾞﾚｽのﾍﾟｰｼﾞが異なる。ｱﾄﾞﾚｽの8の倍数までのﾊﾞｲﾄ数を取得
			usnum = EP_SZ_PAGE_WRITE - (uswradr & EP_SZ_PAGE_MASK);
		}
		////【その他】
		else
		{
			///// 書込みｱﾄﾞﾚｽと書込み終了ｱﾄﾞﾚｽのﾍﾟｰｼﾞが同じ。残りのﾊﾞｲﾄ数全て書き込める
			usnum = bn - i2c_wr_cnt;
		}

		interrupt_flag = __get_interrupt_state();	//// 割込みフラグ退避
		__disable_interrupt();						//// 割込み禁止
		i2c_ctl_inf.st		= uswradr;				//// 書込み開始アドレス(0～255)
		i2c_ctl_inf.bn		= usnum;				//// 書込みバイト数(1～8)
		i2c_ctl_inf.dcnt	= usnum;				//// 書込みバイト数(1～8)
		i2c_ctl_inf.dat_p	= dat_p + i2c_wr_cnt;	//// 書込みデータ格納先ポインタ
		i2c_ctl_inf.addtxend= EEP_CTL_INF_NOADR;	//// アドレスデータカウンタ初期化
		i2c_ctl_inf.addsel	= EEP_CTL_INF_WRADD;	//// アドレス種別：書込み
		i2c_ctl_inf.sts		= OK;					//// ステータス初期化
		i2c_ctl_inf.req		= ON;					//// 処理要求

		*page_w_cnt			= usnum;				//// ページ書込みバイト数セット
		__set_interrupt_state(interrupt_flag);		//// 割込みフラグ復活

		//// ﾗｲﾄﾌﾟﾛﾃｸﾄ解除
		EEP_PROTECT_PORT &= ~EEP_PROTECT_BIT;	//// EEPROMﾌﾟﾛﾃｸﾄ解除
	}
	///【デバイスアドレスがI2C EEPROM以外の場合】
	else
	{
		interrupt_flag = __get_interrupt_state();	//// 割込みフラグ退避
		__disable_interrupt();						//// 割込み禁止
		i2c_ctl_inf.st		= st;					//// 書込み開始アドレス(0～255)→未使用
		i2c_ctl_inf.bn		= bn;					//// 書込みバイト数(1～)
		i2c_ctl_inf.dcnt	= bn;					//// 書込みバイト数(1～)
		i2c_ctl_inf.dat_p	= dat_p;				//// 書込みデータ格納先ポインタ
		i2c_ctl_inf.addtxend= EEP_CTL_INF_SNDADR;	//// アドレスデータカウンタ初期化→送信済み
		i2c_ctl_inf.addsel	= EEP_CTL_INF_WRADD;	//// アドレス種別：書込み
		i2c_ctl_inf.sts		= OK;					//// ステータス初期化
		i2c_ctl_inf.req		= ON;					//// 処理要求

		*page_w_cnt			= bn;					//// ページ書込みバイト数セット
		__set_interrupt_state(interrupt_flag);		//// 割込みフラグ復活
	}

	/// 書込み開始
	UCB0CTL1 |= UCTR + UCTXSTT;				/// I2C 送信動作開始、スタートコンディション生成
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: I2C書込み送信終了待ち処理
   ﾓｼﾞｭｰﾙ番号	: Z.3.2
   機能 		: データ送信を行っている処理である。
   呼出し		: char i2c_wr_send_wait(void)
   引数			: なし
   戻り値		: RUN(0)処理中、COMPLETE(1)完了、ERROR(-1)異常発生
   備考			: なし
 ****************************************************************************/
char i2c_wr_send_wait(void)
{
	char		result;					///ローカルデータ：実行結果
	istate_t	interrupt_flag;			///ローカルデータ：割込み状態フラグ
	
	result = RUN;
	///I2Cバス異常発生チェック
	interrupt_flag = __get_interrupt_state();	/// 割込みフラグ退避
	__disable_interrupt();						/// 割込み禁止
	///【I2C制御情報ステータスがOFFでない】
	if(i2c_ctl_inf.sts != OFF)
	{
		result = ERROR;				////I2C書込みｴﾗｰ発生
	}
	///【ページライト電文送信完了判定】
	else if(i2c_ctl_inf.req == OFF)
	{
		result = COMPLETE;			////書込み送信完了
	}
	///【その他】
	else
	{
		////【異常の検出を行う】
		if(LIB_com_tim_read_1ms(D_TIM_1MS_EEPROM_CNT) == 0)
		{
			result = ERROR;			/////I2C書込みｴﾗｰ発生
		}
	}
	__set_interrupt_state(interrupt_flag);		/// 割込みフラグ復活
	///return(result)
	return(result);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: I2C書込みｽﾄｯﾌﾟｺﾝﾃﾞｨｼｮﾝ出力待ち
   ﾓｼﾞｭｰﾙ番号	: Z.3.3
   機能 		: 書込みデータ送信後のストップコンディションを待っている処理である。
   呼出し		: char i2c_wr_stop_wait(void)
   引数			: なし
   戻り値		: RUN(0)処理中、COMPLETE(1)完了、ERROR(-1)異常発生
   備考			: なし
 ****************************************************************************/
char i2c_wr_stop_wait(void)
{
	char	result;						///ローカルデータ：実行結果
	istate_t	interrupt_flag;			///ローカルデータ：割込み状態フラグ
	
	result = RUN;
	///I2Cバス異常発生チェック
	interrupt_flag = __get_interrupt_state();	/// 割込みフラグ退避
	__disable_interrupt();						/// 割込み禁止
	///【I2C制御情報ステータスがOFFでない】
	if(i2c_ctl_inf.sts != OFF)
	{
		result = ERROR;				////I2C書込みｴﾗｰ発生
	}
	///【ストップコンディション出力完了判定】
	else if((UCB0CTL1 & UCTXSTP) == 0)
	{
		result = COMPLETE;			////書込み送信完了
	}
	///【その他】
	else
	{
		////【異常の検出を行う】
		if(LIB_com_tim_read_1ms(D_TIM_1MS_EEPROM_CNT) == 0)
		{
			result = ERROR;			/////I2C書込みｴﾗｰ発生
		}
	}
	__set_interrupt_state(interrupt_flag);		/// 割込みフラグ復活
	///return(result)
	return(result);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: I2C書込み完了待ち（メイン処理）
   ﾓｼﾞｭｰﾙ番号	: Z.3.4
   機能 		: 書込みが終了したら、次書込みデータの存在有無のチェックを行う。
   呼出し		: uchar i2c_wr_write_wait_main(ushort dev,ushort st,ushort bn,uchar *dat_p,ushort *i2c_wr_cnt,ushort page_w_cnt)
   引数			: ushort dev		 スレーブアドレス
 	  			  ushort st			 書込み開始アドレス(0～255)
  				  ushort *bn		 書込みバイト数(1～256)
  				  uchar *dat_p		 書込みデータ格納先ポインタ
  				  ushort i2c_wr_cnt	 書込み完了ﾊﾞｲﾄ数
 				  ushort page_w_cnt	 ページライトサイズ
   戻り値		: COMPLETE(1)完了、CONTINUE(2)次ﾃﾞｰﾀ書込みあり
   備考			: なし
 ****************************************************************************/
uchar i2c_wr_write_wait_main(
ushort dev,						//スレーブアドレス
ushort st,						//書込み開始アドレス(0～255)
ushort bn,						//書込みバイト数(1～256)
uchar *dat_p,					//書込みデータ格納先ポインタ
ushort *i2c_wr_cnt,				//書込み完了バイト数
ushort page_w_cnt				//ページライトサイズ
)
{
	uchar	result;				///ローカルデータ：実行結果	

	result = COMPLETE;

	/// ﾗｲﾄﾌﾟﾛﾃｸﾄ
	EEP_PROTECT_PORT |= EEP_PROTECT_BIT;		/// EEPROMﾌﾟﾛﾃｸﾄ

	///書込み完了ﾊﾞｲﾄ数更新
	*i2c_wr_cnt += page_w_cnt;

	///【全データ書込み終了判定】
	if(*i2c_wr_cnt >= bn)
	{
		////全データ書込み完了
		result = COMPLETE;
	}
	///【その他】
	else
	{
		////次データ書込みあり
		result = CONTINUE;
	}
	///return(result)
	return(result);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: FRAM読出し(メイン処理)開始
   ﾓｼﾞｭｰﾙ番号	: Z.4
   機能 		: FRAMの読出し(メイン処理)を開始させるための設定を行う。
   呼出し		: uchar LIB_eep_rd_main_start(ushort st,ushort bn,uchar *dat_p)
   引数			: ushort st		 読出し開始アドレス(0～255)
  				  ushort bn		 読出しバイト数(1～256)
  				  uchar *dat_p	 読出しデータ格納先ポインタ
  				  ushort ps		 ページセレクト
   戻り値		: OK(0)、NG(1)読出し開始アドレス、バイト数異常
   備考			: なし
 ****************************************************************************/
uchar LIB_eep_rd_main_start(
ushort st,								//読出し開始アドレス(0～255)
ushort bn,								//読出しバイト数(1～256)
uchar *dat_p,							//読出しデータ格納先ポインタ
ushort ps								//ページセレクト
)
{
	char	ret_func;											///FRAM読出しアドレスチェック戻り値
	uchar	ret;												///戻り値
	uchar	ucwork;												///EEPROMﾍﾟｰｼﾞﾁｪｯｸ
	
	ret_func = eep_rd_adr_chk(st,bn);							///FRAM読出しアドレスチェック 		<Z.4.1>
	///【FRAM読出しアドレスをチェックした結果がNG】
	if(ret_func == NG)
	{
		////return(NG)
		return(NG);
	}
//@ [B040] 2015-02-25 追加(三並)start
	///【 読出しページセレクトが8以上の場合】
	if (ps > 7)							
	{
		////return(NG)
		return(NG);
	}
//@ [B040] 2015-02-25 追加(三並)end
	ucwork = (EP_SLADD + ps);
	ret = __i2c_rd_main_start(ucwork,st,bn,dat_p);
	///return(ret)
	return ret;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: FRAM読出しアドレスチェック
   ﾓｼﾞｭｰﾙ番号	: Z.4.1
   機能 		: FRAM読出しアドレスのチェックを行う。
   呼出し		: char eep_rd_adr_chk(ushort st,ushort bn)
   引数			: ushort st		読出し開始アドレス(0～255)
  				  ushort bn		読出しバイト数(1～255)
   戻り値		: OK(0),NG(1)書込みバイト数異常
   備考			: なし
 ****************************************************************************/
char eep_rd_adr_chk(
ushort st,								//読出し開始アドレス(0～255)
ushort bn								//読出しバイト数(1～255)
)
{
	///【読出しバイト数チェック】
//@ [D101] 2016-06-13 変更(三並) start
//@	if(bn < 2)
	if(bn < 1)
//@ [D101] 2016-06-13 変更(三並) end
	{
		////return(NG)
		return(NG);						//// 読出しバイト数不足なので異常終了
	}

	///【読出し開始アドレスチェック】
	if ((st + bn - 1) > EEP_END_ADR)	/// (読出し開始アドレス + 読出しバイト数) は最終ｱﾄﾞﾚｽを超えてはならない
	{
		////return(NG)
		return(NG);							//// 最終ｱﾄﾞﾚｽを超えたの異常終了
	}
	///return(OK)
	return(OK);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: I2C読出し(メイン処理)
   ﾓｼﾞｭｰﾙ番号	: Z.5
   機能 		: はまり込まないI2C読出し処理を行う。
   呼出し		: void LIB_i2c_rd_main_ctl(void)
   引数			: なし
   戻り値		: なし
   備考			: なし
 ****************************************************************************/
void LIB_i2c_rd_main_ctl(void)
{
	istate_t	interrupt_flag;			/// ローカルデータ：割込み状態フラグ
	char		ret_val;				/// ローカルデータ：下位関数戻り値
	
	///【I2C制御メイン処理読出しステータス】
	switch(i2c_ctl_inf.main_proc.rd_sts)
	{
		////【アイドル】
		case EEP_MAIN_RD_IDLE:			
			/////【呼び出し要求があり】
			if(i2c_ctl_inf.main_proc.rd_req == ON)
			{
				///// 要求あり
				i2c_ctl_inf.main_proc.rd_req = OFF;						////// 要求なし
				i2c_mode_set(eep_rw_buf.dev);
				i2c_ctl_inf.main_proc.rd_sts = 
					i2c_rd_start(eep_rw_buf.dev, eep_rw_buf.st, eep_rw_buf.bn, eep_rw_buf.dat_p);		////// I2C読出し開始処理
                LIB_com_tim_write_1ms(D_TIM_1MS_EEPROM_CNT, EEP_MAIN_TM_OUT);		////// 汎用タイマライト
			}
			break;
		////【アドレス送信完了待ち】
		case EEP_MAIN_RD_ADDR_WAIT:		
			ret_val = i2c_rd_adr_tx_wait_main();			///// I2C読出しアドレス送信待ち処理（メイン処理）<Z.5.2>
			/////【I2C読出しアドレス通信が完了】
			if (ret_val == COMPLETE)
			{
				//////アドレス送信待ち正常完了
				interrupt_flag = __get_interrupt_state();	////// 割込みフラグ退避
				__disable_interrupt();						////// 割込み禁止
				i2c_ctl_inf.req		= ON;		////// 処理要求セット
				__set_interrupt_state(interrupt_flag);		////// 割込みフラグ復活

				//////受信開始
				UCB0CTL1 &= (uchar)(UCTR^0xff);			////// I2C 受信開始
				UCB0CTL1 |= UCTXSTT;					////// スタートコンディション生成
				
				i2c_ctl_inf.main_proc.rd_sts = EEP_MAIN_RD_RD_WAIT;		////// I2C読出し完了待ち
				//////【バイト数が全領域サイズと同じ】
				if(eep_rw_buf.bn == EEP_SIZE_ALL)
				{
					LIB_com_tim_write_1ms(D_TIM_1MS_EEPROM_CNT, TIMOUT_EEP_REV_ALL);		/////// 汎用タイマライト
				}
				//////【その他】
				else
				{
					LIB_com_tim_write_1ms(D_TIM_1MS_EEPROM_CNT, EEP_MAIN_RD_TM_OUT);		/////// 汎用タイマライト
				}
			/////【下位関数戻り値が処理中】
			}
			else if(ret_val == RUN)
			{
				////// 処理継続(無処理)
			}
			/////【その他】
			else
			{
				//////ストップコンディションを出力する。(UCB0CTL(b2:UCTXSTP)＝1)
				UCB0CTL1 |= UCTXSTP;
				i2c_ctl_inf.main_proc.rd_sts = EEP_MAIN_RD_ERROR_WAIT;				////// ｴﾗｰ処理完了待ち
				LIB_com_tim_write_1ms(D_TIM_1MS_EEPROM_CNT, EEP_ERR_TM_OUT);		////// 汎用タイマライト
			}
			break;
		////【I2C読出し完了待ち】
		case EEP_MAIN_RD_RD_WAIT:		
			ret_val = i2c_rd_rcv_wait_main();				///// I2C読出し完了待ち処理（メイン処理）<Z.5.3>
			/////【I2C読出し完了処理(メイン処理)が完了】
			if (ret_val == COMPLETE)
			{
				//////I2C読出し完了
				i2c_ctl_inf.main_proc.rd_sts = EEP_MAIN_RD_STOP;					////// ｽﾄｯﾌﾟｺﾝﾃﾞｨｼｮﾝ送信完了待ち
				LIB_com_tim_write_1ms(D_TIM_1MS_EEPROM_CNT, EEP_MAIN_TM_OUT);		////// 汎用タイマライト
			}
			/////【I2C読出し完了処理(メイン処理)が継続中】
			else if(ret_val == RUN)
			{
				////// 処理継続(無処理)
			}
			/////【その他】
			else
			{
				//////ストップコンディションを出力する。(UCB0CTL(b2:UCTXSTP)＝1)
				UCB0CTL1 |= UCTXSTP;
				i2c_ctl_inf.main_proc.rd_sts = EEP_MAIN_RD_ERROR_WAIT;				////// ｴﾗｰ処理完了待ち
				LIB_com_tim_write_1ms(D_TIM_1MS_EEPROM_CNT, EEP_ERR_TM_OUT);		////// 汎用タイマライト
			}
			break;
		////【ｽﾄｯﾌﾟｺﾝﾃﾞｨｼｮﾝ送信完了待ち】
		case EEP_MAIN_RD_STOP:			
			ret_val = i2c_rd_stop_wait_main();				///// I2C読出しｽﾄｯﾌﾟｺﾝﾃﾞｨｼｮﾝ出力待ち（メイン処理）<Z.5.4>
			/////【I2C読出しｽﾄｯﾌﾟｺﾝﾃﾞｨｼｮﾝ出力待ち（メイン処理）が完了】
			if (ret_val == COMPLETE)
			{
				//////I2C読出しｽﾄｯﾌﾟｺﾝﾃﾞｨｼｮﾝ出力完了
				i2c_ctl_inf.main_proc.rd_result = EEP_MAIN_RESULT_END;		////// 正常完了
				i2c_ctl_inf.main_proc.rd_sts = EEP_MAIN_RD_IDLE;			////// アイドル
			}
			/////【I2C読出しｽﾄｯﾌﾟｺﾝﾃﾞｨｼｮﾝ出力待ち（メイン処理）が継続中】
			else if(ret_val == RUN)
			{
				////// 処理継続(無処理)
			}
			/////【その他】
			else
			{
				//////ストップコンディションを出力する。(UCB0CTL(b2:UCTXSTP)＝1)
				UCB0CTL1 |= UCTXSTP;
				i2c_ctl_inf.main_proc.rd_sts = EEP_MAIN_RD_ERROR_WAIT;				////// ｴﾗｰ処理完了待ち
				LIB_com_tim_write_1ms(D_TIM_1MS_EEPROM_CNT, EEP_ERR_TM_OUT);		////// 汎用タイマライト
			}
			break;
		////【ｴﾗｰ処理完了待ち】
		case EEP_MAIN_RD_ERROR_WAIT:	
			/////【汎用タイマリード(FRAM制御用)が0】
			if(LIB_com_tim_read_1ms(D_TIM_1MS_EEPROM_CNT) == 0)
			{
				i2c_mode_set(eep_rw_buf.dev);
				i2c_ctl_inf.main_proc.rd_result = EEP_MAIN_RESULT_ERROR;	////// エラー
				i2c_ctl_inf.main_proc.rd_sts = EEP_MAIN_RD_IDLE;			////// アイドル
			}
			break;
			
		////【その他】
		default:
			//// ここには来ない
			break;
	}
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: I2C読出し開始処理
   ﾓｼﾞｭｰﾙ番号	: Z.5.1
   機能 		: データ読出しを開始する処理である。
   呼出し		: i2c_rd_start(ushort st,ushort bn,uchar *dat_p)
   引数			: ushort dev	I2Cデバイスアドレス
  				  ushort st		読出し開始アドレス(0～255)
  				  ushort bn		読出しバイト数(2～255)
  				  uchar *dat_p	読出しデータ格納先ポインタ
   戻り値		: uchr	EEP_MAIN_RD_ADDR_WAIT(アドレス送信完了待ち)
 				 		EEP_MAIN_RD_RD_WAIT( I2C読出し完了待ち)
   備考			: なし
 ****************************************************************************/
uchar i2c_rd_start(
ushort dev,								//I2Cデバイスアドレス
ushort st,								//読出し開始アドレス(0～255)
ushort bn,								//読出しバイト数(2～255)
uchar *dat_p							//読出しデータ格納先ポインタ
)
{
	istate_t	interrupt_flag;			/// ローカルデータ：割込み状態フラグ

	///【デバイスアドレスがI2C EEPROMの場合】
	if( (dev & __I2C_DEV_ADDR_MASK) == EP_SLADD )
	{
		interrupt_flag = __get_interrupt_state();	//// 割込みフラグ退避
		__disable_interrupt();						//// 割込み禁止
		i2c_ctl_inf.st		= st;					//// 読出し開始アドレス(0～254)
		i2c_ctl_inf.bn		= bn;					//// 読出しバイト数(2～255)(注：読出し時に参照)
		i2c_ctl_inf.dcnt	= bn;					//// 読出しバイト数(2～255)(注：読出し時に参照)
		i2c_ctl_inf.dat_p	= dat_p;				//// 読出しデータ格納先ポインタ(注：読出し時に参照)
		i2c_ctl_inf.addtxend= EEP_CTL_INF_NOADR;	//// アドレスデータカウンタ初期化
		i2c_ctl_inf.addsel	= EEP_CTL_INF_RDADD;	//// アドレス種別：読出し
		i2c_ctl_inf.sts		= OK;					//// ステータス初期化
		i2c_ctl_inf.req		= ON;					//// 処理要求セット
		__set_interrupt_state(interrupt_flag);		//// 割込みフラグ復活

		////読出し開始(I2C通信割込み許可)
		UCB0CTL1 |= UCTR + UCTXSTT;					//// I2C 送信動作開始、スタートコンディション生成
		////return(EEP_MAIN_RD_ADDR_WAIT)
		return EEP_MAIN_RD_ADDR_WAIT;				
	}
	///【その他】
	else
	{
		interrupt_flag = __get_interrupt_state();	//// 割込みフラグ退避
		__disable_interrupt();						//// 割込み禁止
		i2c_ctl_inf.st		= st;					//// 読出し開始アドレス(0～254)→未使用
		i2c_ctl_inf.bn		= bn;					//// 読出しバイト数(1～)
		i2c_ctl_inf.dcnt	= bn;					//// 読出しバイト数(1～)
		i2c_ctl_inf.dat_p	= dat_p;				//// 読出しデータ格納先ポインタ(注：読出し時に参照)
		i2c_ctl_inf.addtxend= EEP_CTL_INF_SNDADR;	//// アドレスデータカウンタ初期化→使用しないので送信済みにする
		i2c_ctl_inf.addsel	= EEP_CTL_INF_RDADD;	//// アドレス種別：読出し
		i2c_ctl_inf.sts		= OK;					//// ステータス初期化
		i2c_ctl_inf.req		= ON;					//// 処理要求セット
		__set_interrupt_state(interrupt_flag);		//// 割込みフラグ復活

		////読出し開始(I2C通信割込み許可)
		UCB0CTL1 |= UCTXSTT;						//// I2C 受信動作開始、スタートコンディション生成
		////return(EEP_MAIN_RD_RD_WAIT)
		return EEP_MAIN_RD_RD_WAIT;
	}

}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: I2C読出しアドレス送信待ち処理（メイン処理）
   ﾓｼﾞｭｰﾙ番号	: Z.5.2
   機能 		: データ読出しを行っている処理である。
   呼出し		: char i2c_rd_adr_tx_wait_main(void)
   引数			: なし
   戻り値		: COMPLETE(1)完了、ERROR(-1)異常発生、RUN(0)処理中
   備考			: なし
 ****************************************************************************/
char i2c_rd_adr_tx_wait_main(void)
{
	char	result;					///ローカルデータ：実行結果
	
	result = RUN;

	///【I2Cバス異常発生チェック】
	if(i2c_ctl_inf.sts != OFF)
	{
		result = ERROR;				////I2C読出しｴﾗｰ発生
	}
	///【ページライト電文送信完了判定】
	else if(i2c_ctl_inf.req == OFF)
	{
		result = COMPLETE;			////読出し受信完了
	}
	///【その他】
	else
	{
		////【異常の検出を行う】
		if(LIB_com_tim_read_1ms(D_TIM_1MS_EEPROM_CNT) == 0)
		{
			result = ERROR;			/////I2C読出しｴﾗｰ発生
		}
	}
	///return(result)
	return(result);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: I2C読出し完了待ち処理（メイン処理）
   ﾓｼﾞｭｰﾙ番号	: Z.5.3
   機能 		: データ読出しを行っている処理である。
   呼出し		: char i2c_rd_rcv_wait_main(void)
   引数			: なし
   戻り値		: COMPLETE(1)完了、ERROR(-1)異常発生、RUN(0)処理中
   備考			: なし
 ****************************************************************************/
char i2c_rd_rcv_wait_main(void)
{
	char	result;				///ローカルデータ：実行結果
	
	result = RUN;

	///【I2Cバス異常発生チェック】
	if(i2c_ctl_inf.sts != OFF)
	{
		result = ERROR;				////I2C読出しｴﾗｰ発生
	}
	///【ページライト電文送信完了判定】
	else if(i2c_ctl_inf.req == OFF)
	{
		result = COMPLETE;			////読出し受信完了
	}
	///【その他】
	else
	{
		///【異常の検出を行う】
		if(LIB_com_tim_read_1ms(D_TIM_1MS_EEPROM_CNT) == 0)
		{
			result = ERROR;			////I2C読出しｴﾗｰ発生
		}
	}
	///return(result)
	return(result);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: I2C読出しｽﾄｯﾌﾟｺﾝﾃﾞｨｼｮﾝ出力待ち（メイン処理）
   ﾓｼﾞｭｰﾙ番号	: Z.5.4
   機能 		: FRAM読出しデータ受信後のストップコンディションを待っている処理である。
   呼出し		: char i2c_rd_stop_wait_main(void)
   引数			: なし
   戻り値		: COMPLETE(1)完了、ERROR(-1)異常発生、RUN(0)処理中
   備考			: なし
 ****************************************************************************/
char i2c_rd_stop_wait_main(void)
{
	char	result;				///ローカルデータ：実行結果
	
	result = RUN;

	///【I2Cバス異常発生チェック】
	if(i2c_ctl_inf.sts != OFF)
	{
		result = ERROR;				////I2C読出しﾗｰ発生
	}
	///【ストップコンディション出力完了判定】
	else if((UCB0CTL1 & UCTXSTP) == 0)
	{
		result = COMPLETE;			////読出し受信完了
	}
	///【その他】
	else
	{
		////【異常の検出を行う】
		if(LIB_com_tim_read_1ms(D_TIM_1MS_EEPROM_CNT) == 0)
		{
			result = ERROR;			/////I2C読出しｴﾗｰ発生
		}
	}
	///return(result)
	return(result);
}

//@[-90] 2014-10-24 変更(吉川) start
//@/****************************************************************************
//@   ﾓｼﾞｭｰﾙ名		: RTC書込み(メイン処理)開始
//@   ﾓｼﾞｭｰﾙ番号	: Z.22
//@   機能 		: RTC書込み(メイン処理)を開始させるための設定を行う。
//@   呼出し		: LIB_rtc_wr_main_start(uchar dev, ushort wlen, uchar *pwdata)
//@   引数			: uchar dev		 デバイスアドレス
//@  				  uchar wlen	 書込みバイト数(1～256)
//@  				  uchar *pwdata	 書込みデータ格納先ポインタ
//@   戻り値		: OK(0)、PAUSE(3)
//@   備考			: なし
//@ ****************************************************************************/
//@uchar LIB_rtc_wr_main_start(
//@ushort dev, 						//デバイスアドレス
//@uchar wlen, 						//書込みバイト数(1～256)
//@uchar *pwdata						//書込みデータ格納先ポインタ
//@)
//@{
//@	uchar	ret;
//@	
//@	ret = __i2c_wr_main_start( dev, 0, wlen, pwdata );
//@	///return(ret)
//@	return ret;
//@}
//@
//@/****************************************************************************
//@   ﾓｼﾞｭｰﾙ名		: RTC読出し(メイン処理)開始
//@   ﾓｼﾞｭｰﾙ番号	: Z.23
//@   機能 		: RTC読出し(メイン処理)を開始させるための設定を行う。
//@   呼出し		: LIB_rtc_rd_main_start(uchar dev, ushort rlen, uchar *prdata)
//@   引数			: uchar dev		 デバイスアドレス
//@  				  uchar rlen	 読出しバイト数(1～256)
//@  				  uchar *pwdata	 読出しデータ格納先ポインタ
//@   戻り値		: OK(0)、PAUSE(3)
//@   備考			: なし
//@ ****************************************************************************/
//@uchar LIB_rtc_rd_main_start(
//@ushort dev, 						//デバイスアドレス
//@uchar rlen, 						//読出しバイト数(1～256)
//@uchar *prdata						//読出しデータ格納先ポインタ
//@)
//@{
//@	uchar	ret;
//@	
//@	ret = __i2c_rd_main_start( dev, 0, rlen, prdata );
//@	///return(ret)
//@	return ret;
//@}
//@
//@/****************************************************************************
//@   ﾓｼﾞｭｰﾙ名		: I2Cライトシーケンスチェック
//@   ﾓｼﾞｭｰﾙ番号	: Z.24
//@   機能 		: I2Cのライトシーケンスをチェックする。
//@   呼出し		: LIB_i2c_wr_main_check(void)
//@   引数			: なし
//@   戻り値		: OK(0)、NG(1)、PAUSE(3)
//@   備考			: なし
//@ ****************************************************************************/
//@uchar LIB_i2c_wr_main_check(void)
//@{
//@	uchar ret;						///戻り値
//@
//@	///【シーケンス状態をチェックする】
//@	switch( i2c_ctl_inf.main_proc.wr_result )
//@	{
//@		////【未完了?】
//@		case EEP_MAIN_RESULT_CONT:
//@			ret =  PAUSE;
//@			/////return(ret)
//@			return ret;
//@		////【正常終了】
//@		case EEP_MAIN_RESULT_END:
//@			ret = OK;
//@			break;
//@		////【異常終了】
//@		case EEP_MAIN_RESULT_ERROR:
//@		////【その他】
//@		default:
//@			ret = NG;
//@			break;
//@	}
//@	/// シーケンスが終了している場合は、状態を初期化する
//@	i2c_ctl_inf.main_proc.wr_result = EEP_MAIN_RESULT_CONT;
//@	///return(ret)
//@	return ret;
//@}
//@
//@/****************************************************************************
//@   ﾓｼﾞｭｰﾙ名		: I2Cリードシーケンスチェック
//@   ﾓｼﾞｭｰﾙ番号	: Z.25
//@   機能 		: I2Cのリードシーケンスをチェックする。
//@   呼出し		: LIB_i2c_rd_main_check(void)
//@   引数			: なし
//@   戻り値		: OK(0)、NG(1)、PAUSE(3)
//@   備考			: なし
//@ ****************************************************************************/
//@uchar LIB_i2c_rd_main_check(void)
//@{
//@	uchar ret;						///戻り値
//@
//@	///【シーケンス状態をチェックする】
//@	switch( i2c_ctl_inf.main_proc.rd_result )
//@	{
//@		////【未完了?】
//@		case EEP_MAIN_RESULT_CONT:
//@			ret =  PAUSE;
//@			/////return(ret)
//@			return ret;
//@		////【正常終了】
//@		case EEP_MAIN_RESULT_END:
//@			ret = OK;
//@			break;
//@		////【異常終了】
//@		case EEP_MAIN_RESULT_ERROR:
//@		////【その他】
//@		default:
//@			ret = NG;
//@			break;
//@	}
//@	/// シーケンス状態を初期化する
//@	i2c_ctl_inf.main_proc.rd_result = EEP_MAIN_RESULT_CONT;
//@	///return(ret)
//@	return ret;
//@}
//@
/********************************************************************************
 * ﾓｼﾞｭｰﾙ名 	: RTC書込み要求
 * ﾓｼﾞｭｰﾙ番号	: Z.**
 * 機能			: RTCの書込み処理を行う。
 * 呼出し		: char LIB_rtc_wr_req(ushort dev, uchar wlen, uchar *pwdata)
 * 引数 		: uchar dev			デバイスアドレス
 * 		 		  uchar wlen		書込みバイト数(1～256)
 * 		 		  uchar *pwdata		書込みデータ格納先ポインタ
 * 戻り値		: char ret			処理結果
 * 					・RET_COMPLETE	完了
 * 					・RET_CONTINUE	処理継続(※この値を返すことはない)
 * 					・RET_ERROR		異常発生
 * 備考 		: 終了するまで、はまり込みで処理を行う。
 ********************************************************************************/
char LIB_rtc_wr_req(
ushort dev, 						//デバイスアドレス
uchar wlen, 						//書込みバイト数(1～256)
uchar *pwdata						//書込みデータ格納先ポインタ
)
{
	char	ret = RET_CONTINUE;

	///【停電時はRTC書込み要求は破棄する】
	if( TEISTS_TEIDEN == sig_inf.teiden_sts )
	{
		//// return(RET_ERROR)
		return RET_ERROR;
	}

	__i2c_wr_main_start( dev, (ushort)0, (ushort)wlen, pwdata );	/// I2Cライトシーケンス開始

	/// Loop 1 start
	while (ret == RET_CONTINUE)
	{
		LIB_wdt_reset();							//// WDTリセット			<Z.x>
		LIB_i2c_wr_main_ctl();						//// I2C書込み(メイン処理)	<Z.3>

		///【書込み結果をチェックする】
		switch( i2c_ctl_inf.main_proc.wr_result )
		{
			////【未完了】
			case EEP_MAIN_RESULT_CONT:
				/////無処理
				break;
			////【正常終了】
			case EEP_MAIN_RESULT_END:
				ret = RET_COMPLETE;
				break;
			////【異常終了】
			case EEP_MAIN_RESULT_ERROR:
			////【その他】
			default:
				ret = RET_ERROR;
				break;
		}
	/// Loop 1 end
	}

	/// return(ret)
	return ret;
}

/********************************************************************************
 * ﾓｼﾞｭｰﾙ名 	: RTC読出し要求
 * ﾓｼﾞｭｰﾙ番号	: Z.**
 * 機能			: RTCの読出し処理を行う。
 * 呼出し		: char LIB_rtc_rd_req(ushort dev, uchar rlen, uchar *pwdata)
 * 引数 		: uchar dev			デバイスアドレス
 * 		 		  uchar rlen		読出しバイト数(1～256)
 * 		 		  uchar *prdata		読出しデータ格納先ポインタ
 * 戻り値		: char ret			処理結果
 * 					・RET_COMPLETE	完了
 * 					・RET_CONTINUE	処理継続(※この値を返すことはない)
 * 					・RET_ERROR		異常発生
 * 備考 		: 終了するまで、はまり込みで処理を行う。
 ********************************************************************************/
char LIB_rtc_rd_req(
ushort dev, 						//デバイスアドレス
uchar rlen, 						//読出しバイト数(1～256)
uchar *prdata						//読出しデータ格納先ポインタ
)
{
	char	ret = RET_CONTINUE;

	///【停電時はRTC読出し要求は破棄する】
	if( TEISTS_TEIDEN == sig_inf.teiden_sts )
	{
		//// return(RET_ERROR)
		return RET_ERROR;
	}

	__i2c_rd_main_start( dev, (ushort)0, (ushort)rlen, prdata );	/// I2Cリードシーケンス開始

	/// Loop 1 start
	while (ret == RET_CONTINUE)
	{
		LIB_wdt_reset();							//// WDTリセット			<Z.x>
		LIB_i2c_rd_main_ctl();						//// I2C読出し(メイン処理)	<Z.5>

		///【読出し結果をチェックする】
		switch( i2c_ctl_inf.main_proc.rd_result )
		{
			////【未完了】
			case EEP_MAIN_RESULT_CONT:
				/////無処理
				break;
			////【正常終了】
			case EEP_MAIN_RESULT_END:
				ret = RET_COMPLETE;
				break;
			////【異常終了】
			case EEP_MAIN_RESULT_ERROR:
			////【その他】
			default:
				ret = RET_ERROR;
				break;
		}
	/// Loop 1 end
	}

	/// return(ret)
	return ret;
}
//@[-90] 2014-10-24 変更(吉川) end

//@[-90] 2014-10-24 削除(吉川) start
//@ FRAM・RTCの処理は、はまり込みの処理のみとする為、バス使用中のチェックは不要。
//@/****************************************************************************
//@   ﾓｼﾞｭｰﾙ名		: I2Cバスチェック
//@   ﾓｼﾞｭｰﾙ番号	: B.1
//@   機能 		: バスのソフトウェア使用状況をチェックする。
//@   呼出し		: uchar LIB_i2c_Check(void)
//@   引数			: なし
//@   戻り値		: OK(0)、NG(1)バス使用中
//@   備考			: なし
//@ ****************************************************************************/
//@uchar LIB_i2c_Check(void)
//@{
//@#if 1
//@	// 以下の場合バスを使用する
//@	//   Write/Readステータスがアイドル→シーケンスが開始していない、または、終了している。
//@	//   Write/Read結果が未完了→シーケンス中、または、結果取得済み
//@	if( ( i2c_ctl_inf.main_proc.wr_sts == EEP_MAIN_WR_IDLE ) &&
//@		( i2c_ctl_inf.main_proc.rd_sts == EEP_MAIN_RD_IDLE ) )
//@	//	( i2c_ctl_inf.main_proc.wr_result == EEP_MAIN_RESULT_CONT ) &&
//@	//	( i2c_ctl_inf.main_proc.rd_result == EEP_MAIN_RESULT_CONT ) )
//@	{
//@		// i2c bus was empty.
//@		return (OK);
//@	}
//@	// i2c bus was allready used.
//@	return (NG);
//@#else
//@	/// 以下の場合バスを使用する
//@	///【Write/Readステータスがアイドル→シーケンスが開始していない、または、終了している。
//@	///  Write/Read結果が未完了→シーケンス中、または、結果取得済み】
//@	if( ( i2c_ctl_inf.main_proc.wr_sts == EEP_MAIN_WR_IDLE ) &&
//@		( i2c_ctl_inf.main_proc.rd_sts == EEP_MAIN_RD_IDLE ) &&
//@		( i2c_ctl_inf.main_proc.wr_result == EEP_MAIN_RESULT_CONT ) &&
//@		( i2c_ctl_inf.main_proc.rd_result == EEP_MAIN_RESULT_CONT ) )
//@	{
//@		////【リクエスト受付済みの場合、I2Cバスは使用中とする。】
//@		if( (i2c_ctl_inf.main_proc.wr_req == ON) ||
//@			(i2c_ctl_inf.main_proc.rd_req == ON) )
//@		{
//@			/////return(NG)
//@			return (NG);
//@		}
//@		//// i2c bus was empty.
//@		////return(OK)
//@		return (OK);
//@	}
//@	/// i2c bus was allready used.
//@	///return(NG)
//@	return (NG);
//@#endif
//@}
//@[-90] 2014-10-24 削除(吉川) end

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: I2Cライトシーケンス開始
   ﾓｼﾞｭｰﾙ番号	: B.2
   機能 		: I2Cのライトシーケンスを開始する。
   呼出し		: uchar __i2c_wr_main_start(ushort dev, ushort st, ushort bn, uchar *dat_p)
   引数			: ushort dev	 デバイスアドレス
  				  ushort st		 書込みアドレス
  				  uchar bn		 書込みバイト数(1～256)
  				  uchar *dat_p	 書込みデータ格納先ポインタ
   戻り値		: OK(0)、PAUSE(3)
   備考			: なし
 ****************************************************************************/
uchar __i2c_wr_main_start(
ushort dev, 							//デバイスアドレス
ushort st, 								//書込みアドレス
ushort bn, 								//書込みバイト数(1～256)
uchar *dat_p							//書込みデータ格納先ポインタ
)
{
//@[-90] 2014-10-24 削除(吉川) start
//@	///【I2Cバスチェック】
//@	if ( LIB_i2c_Check() == NG )
//@	{
//@		////return(PAUSE)
//@		return (PAUSE);
//@	}
//@[-90] 2014-10-24 削除(吉川) end

	/// 正常処理
	i2c_ctl_inf.main_proc.wr_req = ON;							/// 要求あり
	i2c_ctl_inf.main_proc.wr_sts = EEP_MAIN_WR_IDLE;			/// アイドル
	i2c_ctl_inf.main_proc.wr_result = EEP_MAIN_RESULT_CONT;		/// 未完了
	
	/// 書込み情報保持
	eep_rw_buf.dev = dev;
	eep_rw_buf.st = st;
	eep_rw_buf.bn = bn;
	eep_rw_buf.dat_p = dat_p;
	eep_rw_buf.usendnum = 0;
	eep_rw_buf.page_w_cnt = 0;

	///return(OK)
	return(OK);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: I2Cリードシーケンス開始
   ﾓｼﾞｭｰﾙ番号	: B.3
   機能 		: I2Cリードシーケンスを開始する。
   呼出し		: uchar __i2c_rd_main_start(ushort dev,ushort st,ushort bn,uchar *dat_p)
   引数			: ushort dev	 デバイスアドレス
  				  ushort st		 読出しアドレス
  				  uchar bn		 読出しバイト数(1～256)
  				  uchar *dat_p	 読出しデータ格納先ポインタ
   戻り値		: OK(0)、PAUSE(3)
   備考			: なし
 ****************************************************************************/
uchar __i2c_rd_main_start(
ushort dev, 								//デバイスアドレス
ushort st, 									//読出しアドレス
ushort bn, 									//読出しバイト数(1～256)
uchar *dat_p								//読出しデータ格納先ポインタ
)
{
//@[-90] 2014-10-24 削除(吉川) start
//@	///【I2Cバスチェック】
//@	if ( LIB_i2c_Check() == NG )
//@	{
//@		///return(PAUSE)
//@		return PAUSE;
//@	}
//@[-90] 2014-10-24 削除(吉川) end
	
	/// 正常処理
	i2c_ctl_inf.main_proc.rd_req = ON;							/// 要求あり
	i2c_ctl_inf.main_proc.rd_sts = EEP_MAIN_RD_IDLE;			/// アイドル
	i2c_ctl_inf.main_proc.rd_result = EEP_MAIN_RESULT_CONT;		/// 未完了
	
	/// 読込み情報保持
	eep_rw_buf.dev = dev;
	eep_rw_buf.st = st;
	eep_rw_buf.bn = bn;
	eep_rw_buf.dat_p = dat_p;
	eep_rw_buf.usendnum = 0;
	eep_rw_buf.page_w_cnt = 0;
	///return(OK)
	return(OK);
}
