//@ [K020] 2018-04-23 追加 (吉川）start
/********************************************************************/
/*																	*/
/*	機種名		：電子式遮断器用MDU「計測表示ユニット」部			*/
/*																	*/
/*	ファイル名	：modbus.c											*/
/*	処理名		：modbus通信プログラム								*/
/*																	*/
/*	作成日		：2018-04-23  吉川									*/
/*																	*/
/*	改定[K]		：2018-04-23  吉川									*/
/*	改定[L]		：2018-11-28  渡辺、正岡							*/
/*	改定[M]		：2019-03-04  渡辺             						*/
/*	改定[P]		：2020-02-27  大久保           						*/
/*	改定[Q]		：2023-11-17  山本拓								*/
/********************************************************************/

/********************************************************************
	＜変更履歴＞													
	<システム仕様書変更による改定>									
	[K]：シス仕(LND-B1016-K)対応									
	[K020]：流用元からの変更(modbus)に伴う修正						
	[K021]：MSP430F6746レジスタ・I/Oポートに対応					
	[K021-1]：CRC演算をF/Wにて演算するように変更					
	[K021-2]：CPU変更に伴うレジスタ変更								
	[K021-3]：CPUクロック変更による変更								
	[K021-4]：I/Oポート変更											
	[K022]：W&WSシリーズから追加された項目をレジスタアドレスに追加	

	<システム仕様書変更による改定>									
	[L]：シス仕(LND-B1016-K)対応)、外仕(LND-E1017-L)対応			
	[L010] ：「本体設定定格電流」のレジスタ項目を追加				
	[L011] ：ユーザ非公開で読み書き可能なレジスタを読み取り専用に変更

	<システム仕様書変更による改定>									
	[M]：シス仕(LND-B1016-L)対応)、外仕(LND-E1017-M)対応			
	[M011] ：モニタ(パルスデータ(4バイト))の指数部(b24～b31)を、	
			 00h(倍率1)固定とするよう変更							
	[M012] ：セット(パルスデータ(4バイト))内の演算処理を、			
			 CT定格設定値により処理を分岐させるよう変更				
	[M013] ：一部のアナログ(2バイト)データについて、				
			 B/NETのデータ形式をMODBUS用に復元						
			 (極性、乗率、データ部から、整数に戻す)した値を			
			 応答電文として作成するよう変更							
	[M014] ：以下のレジスタを有効なアドレスに変更した。				
			 「021Dh」「021Eh」「021Fh」							

	<システム仕様書変更による改定>									
	[P]：シス仕(LND-B1016-N)対応)、外仕(LND-E1017-P)対応			
	[P001] ：レジスタアドレス「02FBh」に機種コード（8004h）を追加

	<システム仕様書変更による改定>									
	[Q]：シス仕(LND-B1016-P)対応)、外仕(LND-E1017-Q)対応			
	[Q04] ：データレジスタ（構成2）2バイトの変換後単位について、	
			条件を追記する。
********************************************************************/

/********************************************************************/
/*		インクルードファイル部										*/
/********************************************************************/
#include	<string.h>
#include	"../bnet/bnet.h"

/********************************************************************/
/*	マクロ宣言部(マジックナンバ)									*/
/********************************************************************/
#define		READ_WORD_MAX				(125)			// 読込みワード数最大値
#define		WRITE_WORD_MAX				(123)			// 書込みワード数最大値
#define		WRITE_BYTE_MAX				(246)			// 書込みバイト数最大値
#define		MODBUS_LEN_MAX				(264)			// MODBUSフレーム長の最大値

// エラーコード
#define		MODBUS_ERR_ILLEGAL			(0x01)			// イリーガルファンクション
#define		MODBUS_ERR_RG_ADRESS		(0x02)			// レジスタアドレスエラー
#define		MODBUS_DATA_ERR				(0x03)			// データ異常
#define		MODBUS_SLAVE_ERR			(0x04)			// スレーブ異常
#define		MODBUS_SLAVE_BUSY			(0x06)			// スレーブビジー

// レジスタアドレス
#define		REG_ADR_YM					(0x20E)			// 年月
#define		REG_ADR_DH					(0x20F)			// 日時
#define		REG_ADR_MS					(0x210)			// 分秒

// 相線式
#define		PHASE_MODBUS_1P2W			(0x0001)		// 1P2W
#define		PHASE_MODBUS_1P3W			(0x0002)		// 1P3W
#define		PHASE_MODBUS_3P3W			(0x0003)		// 3P3W
#define		PHASE_MODBUS_3P4W			(0x0004)		// 3P4W

// デマンド時限最大値
#define		DM_TIME_MAX_MODBUS			(15)			// 15分

// デ電力量/無効電力量最大値
#define		WH_VARH_DATA_MAX			(999999)		// 電力量/無効電力量最大値

// タイマ値
#define		TIM_TX_WAIT					(2500)			// 送信時間(2500ms)
#define		TIM_ERR_LED_BLINK			(500)			// Modbus通信エラーLED点滅用(500ms)
// タイマA3
//@ [K021-3] 2018-04-23 変更 (吉川）start
//@#define		TIM_A3_TX_WAIT				(40000 - 1)		// 送受信切替を送信に切替後の送信開始までの待ち時間(20ms)
#define		TIM_A3_TX_WAIT				(656)			// 送受信切替を送信に切替後の送信開始までの待ち時間(20ms) ※(1/32.768K*656=20019.53125us)
//@ [K021-3] 2018-04-23 変更 (吉川）end
/* 送受信ゲート切替用(ﾀｲﾏB1) */
//@ [K021-3] 2018-04-23 削除 (吉川）start
//@#define		B1TIMER_C_VAL				(250 - 1)		// 送信完了から送受信切替を受信に切替えるまでの待ち時間(500μs)
//@ [K021-3] 2018-04-23 削除 (吉川）end

// バッファの位置
#define 	BYTE_POS					(6)				// 一括書き込み時のバイト数の位置
#define		BYTE_MAX					(246)			// 一括書き込み時のバイト数の最大値

#define		CRC_DEF						(0xffff)		// CRCの初期値
//@ [K021-1] 2018-04-23 変更 (吉川）start
//@#if 0
#if 1
//@ [K021-1] 2018-04-23 変更 (吉川）end
#define		CRC_TABLE_SIZE				256				// CRCテーブルのサイズ
#define		CRCPOLY						0xA001			// 多項式 = x**0 + x**13 + x**15 + x**16
#endif

//@ [K021-4] 2018-04-23 追加 (吉川）start
// I/Oポート
#define		MB_SEL_LOW					(P4OUT &= ~BIT0)	// Modbus送受信切替 受信		(P4.0←L)
#define		MB_SEL_HIGH					(P4OUT |= BIT0)		// Modbus送受信切替 送信		(P4.0←H)
#define		T_ERR_LED_OFF				(P6OUT &= ~BIT6)	// Modbus通信エラーLED 消灯		(P6.6←L)
#define		T_ERR_LED_ON				(P6OUT |= BIT6)		// Modbus通信エラーLED 点灯		(P6.6←H)
#define		T_ERR_LED_STATE				(P6OUT & BIT6)		// Modbus通信エラーLED 状態
//@ [K021-4] 2018-04-23 追加 (吉川）end

/********************************************************************/
/*			マクロ(define 宣言)										*/
/********************************************************************/

/********************************************************************/
/*	モジュール間共通データ データ内容宣言							*/
/********************************************************************/
// Modbus通信情報----------------------------------------------------
// アドレス
#define	ADDRESS_MIN			(1)				// アドレス最小値
#define	ADDRESS_MAX			(247)			// アドレス最大値

// Modbus通信速度
enum {
	MODBUS_BPS_2400		=	0,				// 2400bps
	MODBUS_BPS_4800,						// 4800bps
	MODBUS_BPS_9600,						// 9600bps
	MODBUS_BPS_19200,						// 19200bps
	MODBUS_BPS_38400						// 38400bps
};
// ストップビット長
enum {
	STOPBIT_1			= 0,				// 1ビット
	STOPBIT_2								// 2ビット
};
// パリティビット
enum {
	PARITY_NON			= 0,				// NON
	PARITY_EVEN,							// EVEN
	PARITY_ODD								// ODD
};

// Modbus送信バッファ------------------------------------------------
// 送信状態
enum {
	MODBUS_COM_STAT_IDLE		= 0,		// アイドル
	MODBUS_COM_STAT_REPLY,					// 要求あり(リプライあり)
	MODBUS_COM_STAT_NO_REPLY,				// 要求あり(リプライなし)
	MODBUS_COM_STAT_ON,						// 通信中
	MODBUS_COM_STAT_END						// 通信終了
};

// 通常処理データ----------------------------------------------------
// 状態
enum {
	MODBUS_PROC_IDLE	= 0,				// アイドル
	MODBUS_PROC_MODBUS_READ,				// レジスタ読込み処理
	MODBUS_PROC_MODBUS_CHECK,				// 書込みデータ範囲チェック
	MODBUS_PROC_MODBUS_WRITE,				// レジスタ書込み処理
	MODBUS_PROC_MODBUS_SET,					// Modbus送信フレーム格納
	MODBUS_PROC_MODBUS_TX					// Modbus送信終了待ち
};


// 送信データ--------------------------------------------------------
// 状態
enum {
	MODBUS_TX_IDLE	= 0,					// アイドル			
	MODBUS_TX_START,						// 送信開始待ち		
	MODBUS_TX_ON,							// 送信中			
	MODBUS_TX_CRC_LO_WAIT,					// CRC下位送信待ち	
	MODBUS_TX_CRC_HI_WAIT,					// CRC上位送信待ち	
	MODBUS_TX_END,							// 送信終了待ち		
	MODBUS_TX_EMPTY							// 送信完了待ち		
};

// 受信データ--------------------------------------------------------
// 状態
enum {
	MODBUS_RX_IDLE = 0,						// アイドル					
	MODBUS_RX_FUNC_WAIT,					// ファンクション受信待ち	
	MODBUS_RX_BYTE_WAIT,					// バイト数受信待ち			
	MODBUS_RX_CRC_WAIT,						// CRC上位受信待ち			
	MODBUS_RX_FRAME,						// 1フレーム受信			
	MODBUS_RX_FRAME_END_WAIT				// フレーム終了待ち			
};

// Modbusフレーム関連 ----------------------------------------------
// Modbus電文のファンクション
#define	MODBUS_FUNC_READ		(0x03)		// レジスタ読込みファンクション
#define	MODBUS_FUNC_TEST		(0x08)		// 診断ファンクション
#define	MODBUS_FUNC_WRITE_ALL	(0x10)		// レジスタ一括書込みファンクション
#define	MODBUS_ERR_REPLY		(0x80)		// エラービット

// Modbusプロトコルフォーマットtypedef 宣言-------------------------
// Modbusフォーマット
typedef struct _MODBUS_BASE {
	uchar	address;						// アドレス
	uchar	function;						// ファンクション
	uchar	start_address[2];				// スタートアドレス
	uchar	register_num[2];				// レジスタ数
	uchar	crc[2];							// CRC
} MODBUS_BASE;

// Modbusレジスタ一括書込みファンクションクエリー
typedef struct _MODBUS_WR_BASE {
	uchar	address;						// アドレス
	uchar	function;						// ファンクション
	uchar	start_address[2];				// スタートアドレス
	uchar	register_num[2];				// レジスタ数
	uchar	byte;							// バイト数
	uchar	data[MODBUS_LEN_MAX];			// データ
	uchar	crc[2];							// CRC
} MODBUS_WR_BASE;

// Modbus読込みクエリーリプライ用フォーマット
typedef struct	_MODBUS_READ_REPLY {
	uchar	address;						// アドレス
	uchar	function;						// ファンクション
	uchar	byte;							// バイト数
	uchar	data[MODBUS_LEN_MAX];			// リプライデータ
	uchar	crc[2];							// CRC
} MODBUS_READ_REPLY;

// Modbus書込みクエリーリプライ用フォーマット
typedef struct	_MODBUS_WRITE_REPLY {
	uchar	address;						// アドレス
	uchar	function;						// ファンクション
	uchar	start_address[2];				// スタートアドレス
	uchar	register_num[2];				// レジスタ数
	uchar	crc[2];							// CRC
} MODBUS_WRITE_REPLY;

// Modbusエラーレスポンス
typedef struct _ERROR_RESPONSE {
	uchar	address;						// アドレス
	uchar	function;						// ファンクション
	uchar	error_cd;						// エラーコード
	uchar	crc[2];							// CRC
} ERROR_RESPONSE;


/********************************************************************/
/*	モジュール間共通データ typedef 宣言								*/
/********************************************************************/
// Modbus通信情報
typedef	struct	_MODBUS_COM_INF {
	uchar	address;						// アドレス
	uchar	bps;							// 通信速度
	uchar	stop_len;						// ストップビット長
	uchar	parity;							// パリティビット
} MODBUS_COM_INF;

// Modbusエラー状態
//@ [K020] 2018-04-23 追加 (吉川）start
union BYTE_DEF
{
	struct {
		unsigned char	b0:1;
		unsigned char	b1:1;
		unsigned char	b2:1;
		unsigned char	b3:1;
		unsigned char	b4:1;
		unsigned char	b5:1;
		unsigned char	b6:1;
		unsigned char	b7:1;
	} bit;
	unsigned char   byte;
};
//@ [K020] 2018-04-23 追加 (吉川）end
typedef struct _MODBUS_ERROR_STAT {
	union	BYTE_DEF	inf;				// Modbus通信情報エラー
	union	BYTE_DEF	com;				// Modbus通信エラー
} MODBUS_ERROR_STAT;

// Modbus送信バッファ
typedef	struct	_BUF_MODBUS_TX {
	int		stat;							// 送信状態
	int		result;							// 送信結果
	int		len;							// フレーム長(CRC含む)
	uchar	tx_frame[MODBUS_LEN_MAX];		// 送信フレーム(CRC含まない)
} BUF_MODBUS_TX;

// Modbus受信バッファ
typedef	struct	_BUF_MODBUS_RX {
	int		flg;							// 受信フラグ
	int		len;							// フレーム長(CRC含む)
	uchar	frame[MODBUS_LEN_MAX];			// 受信フレーム(CRC含む)
} BUF_MODBUS_RX;

// Modbus通信処理データ
typedef struct _MODBUS_COM_DATA {
	int				stat;					// 状態
	BUF_MODBUS_TX	modbus_tx;				// Modbus送信データ
} MODBUS_COM_DATA;

// Modbusファンクション解析データ
typedef struct _MODBUS_RD_ANL_BUF {
	int		index_no;						// レジスタアドレス変換テーブルのインデックス
	ushort	offset;							// データのオフセット
} MODBUS_ANL_BUF;

// ファンクション解析処理データ
typedef struct _MODBUS_RD_ANL_TBL {
	int				num;					// データバッファ格納数
	int				rx_p;					// データバッファ送信位置
	MODBUS_ANL_BUF	buff[READ_WORD_MAX];	// Modbus解析データ格納テーブル　　125
} MODBUS_ANL_DAT;

// 送信データ
typedef struct _MODBUS_TX_PROC {
	int		stat;							// 状態
	int		pos;							// 送信データ位置
	uint	crc;							// CRC
} MODBUS_TX_PROC;

// 送信データ
typedef struct _MODBUS_RX_PROC {
	int		stat;							// 状態
	int		pos;							// 受信データ位置
	uint	crc;							// CRC
} MODBUS_RX_PROC;

// 型変換用データ
typedef union _CHG_DATA {
	uchar	cdat[4];						// バイトデータ
//@ [K020] 2018-04-23 変更 (吉川）start	※Warning除去
//@	ushort	idat[2];						// ワードデータ
	uint	idat[2];						// ワードデータ
//@ [K020] 2018-04-23 変更 (吉川）end
	ulong	ldat;							// ロングデータ
} CHG_DATA;


/********************************************************************/
/*	モジュール間共通データ											*/
/********************************************************************/
//@ [K020] 2018-07-10 変更 (三並）start
//※MSP430スタートアップ時のRAM領域を0ｸﾘｱする処理が4k以上だとWDTリセットが発生する。
//※起動時にモジュール間共通データを0ｸﾘｱする処理があるため、__no_initを付与しスタートアップ時は初期化しないように修正。
//@static	MODBUS_COM_INF		ModbusComInf;				// Modbus通信情報
//@static	MODBUS_ERROR_STAT	ModbusErrorStat;			// Modbusエラー情報
//@static	BUF_MODBUS_TX		bufModbusTx;				// Modbus通信バッファ
//@static	BUF_MODBUS_RX		bufModbusRx;				// Modbus受信バッファ
//@static	MODBUS_COM_DATA		modbus_com_data;			// Modbus通信処理データ
//@static	MODBUS_ANL_DAT		modbus_buff;				// ファンクション解析処理データ
//@static	BUF_MODBUS_RX		frame_bk;					// 処理中のクエリー
//@static	MODBUS_TX_PROC		tx_proc;					// 送信データ
//@static	MODBUS_RX_PROC		rx_proc;					// 受信データ
//@static	int					slv_err_stat;				// スレーブ異常状態
__no_init	static	MODBUS_COM_INF		ModbusComInf;				// Modbus通信情報
__no_init	static	MODBUS_ERROR_STAT	ModbusErrorStat;			// Modbusエラー情報
__no_init	static	BUF_MODBUS_TX		bufModbusTx;				// Modbus通信バッファ
__no_init	static	BUF_MODBUS_RX		bufModbusRx;				// Modbus受信バッファ
__no_init	static	MODBUS_COM_DATA		modbus_com_data;			// Modbus通信処理データ
__no_init	static	MODBUS_ANL_DAT		modbus_buff;				// ファンクション解析処理データ
__no_init	static	BUF_MODBUS_RX		frame_bk;					// 処理中のクエリー
__no_init	static	MODBUS_TX_PROC		tx_proc;					// 送信データ
__no_init	static	MODBUS_RX_PROC		rx_proc;					// 受信データ
__no_init	static	int					slv_err_stat;				// スレーブ異常状態
//@ [K020] 2018-07-10 変更 (三並）end
//@ [K021-1] 2018-04-23 追加 (吉川）start
static	uint 				crc_table[CRC_TABLE_SIZE];	// CRCテーブル
//@ [K021-1] 2018-04-23 追加 (吉川）end
//@ [K021-2] 2018-04-23 追加 (吉川）start
static	uchar				ir_ta2ic;					/// タイマA2満了フラグ
static	uchar				ir_ta3ic;					/// タイマA3満了フラグ
//@ [K021-2] 2018-04-23 追加 (吉川）end

// 外部参照データ(bnet.c)
extern	NORMAL_PROC_DATA	normal_proc_data;			// 通常処理データ 
extern	BNET_RX				bnet_rx;					// B/NET受信データ 

/********************************************************************/
/*	外部関数宣言部													*/
/********************************************************************/
extern	int 	InSetReset(uchar *frame);							// 16ビットセット／リセット		<B.1>
extern	int 	InAnalogOut(uchar *frame);							// アナログ出力					<B.2>
extern	int 	InAnalogMoni(uchar *frame);							// アナログモニタ				<B.3>
extern	int 	count_mon(uchar *frame);							// カウンタモニタ				<B.4>
extern	int 	count_set(uchar *frame);							// カウンタセット				<B.5>
extern	int 	set_overupdata(uchar *frame);						// 上限設定処理					<B.6>
extern	int 	set_overdowndata(uchar *frame);						// 下限設定処理					<B.7>
extern	int 	mon_overupdata(uchar *frame);						// 上限値モニター処理			<B.8>
extern	int 	mon_overdowndata(uchar *frame);						// 下限値モニター処理			<B.9>
extern	uchar	chk_datetime(uchar *lpt);							// 年月日のチェック				<B.10>
extern	uchar	chk_time(uchar *lpt);								// 時分秒のチェック				<B.11>
extern	void	bnet_trx_int(void);									// B/NET送受信割込み			<B.12>

/********************************************************************/
/*	内部関数宣言部	(プロトタイプ宣言)								*/
/********************************************************************/
		void	modbus(void);													// Modbus通信プログラム										<1.1>
static	void	modbus_manage(void);											// Modbus通信管理											<1.1.1>
static	int		analysis(void);													// Modbus受信フレーム解析									<1.1.1.1>
static	int		register_read(void);											// レジスタ読込み処理										<1.1.1.1.1>
static	int		register_write_all(void);										// レジスタ一括書込み処理									<1.1.1.1.2>
static	int		make_mon_reply(void);											// Modbusモニタフレームリプライ作成							<1.1.1.2>
static	int		make_mon_16bit(uchar *tx_frame);								// Modbusモニタフレームリプライ作成(16ビットモニタ)			<1.1.1.2.1>
static	int		make_mon_analog(uchar ch, uchar *tx_frame);						// Modbusモニタフレームリプライ作成(アナログ(2バイト))		<1.1.1.2.2>
static	int		make_mon_analog_upset(uchar ch, uchar *tx_frame);				// Modbusモニタフレームリプライ作成(アナログ(上限値設定))	<1.1.1.2.3>
static	int		make_mon_analog_dwset(uchar ch, uchar *tx_frame);				// Modbusモニタフレームリプライ作成(アナログ(下限値設定))	<1.1.1.2.4>
static	int		make_mon_pulse_2byte(uint reg_adr, uchar ch, uchar *tx_frame);	// Modbusモニタフレームリプライ作成(パルス(2バイト))		<1.1.1.2.5>
static	int		make_mon_pulse_4byte(uchar ch, uchar *tx_frame);				// Modbusモニタフレームリプライ作成(パルス(4バイト))		<1.1.1.2.6>
static	int		make_mon_date(uchar ch, uchar *tx_frame);						// Modbusモニタフレームリプライ作成(年月日時分秒)			<1.1.1.2.7>
static	int		make_mon_pls_yymm(uchar ch, uchar *tx_frame);					// Modbusモニタフレームリプライ作成(パルス(年月))			<1.1.1.2.8>
static	int		make_mon_pls_ddhh(uchar ch, uchar *tx_frame);					// Modbusモニタフレームリプライ作成(パルス(日時))			<1.1.1.2.9>
static	int		make_mon_pls_mmss(uchar ch, uchar *tx_frame);					// Modbusモニタフレームリプライ作成(パルス(分秒))			<1.1.1.2.10>
static	int		make_mon_anlg_yymm(uchar ch, uchar *tx_frame);					// Modbusモニタフレームリプライ作成(アナログ(年月))			<1.1.1.2.11>
static	int		make_mon_anlg_ddhh(uchar ch, uchar *tx_frame);					// Modbusモニタフレームリプライ作成(アナログ(日時))			<1.1.1.2.12>
static	int		make_mon_anlg_mmss(uchar ch, uchar *tx_frame);					// Modbusモニタフレームリプライ作成(アナログ(分秒))			<1.1.1.2.13>
static	int		make_mon_fw_version(uchar *tx_frame);							// Modbusモニタフレームリプライ作成(F/Wバージョン)			<1.1.1.2.14>
static	int		chk_setdata(void);												// 書込みデータ範囲チェック									<1.1.1.3>
static	int		chk_dummy(uchar *rx_frame);										// ダミー関数(範囲チェック)									<1.1.1.3.1>
static	int		chk_16bit_set(uchar *rx_frame);									// 16ビットセットリセット範囲チェック						<1.1.1.3.2>
static	int		chk_demd(uchar *rx_frame);										// デマンド時限範囲チェック									<1.1.1.3.3>
static	int		chk_alarm_type(uchar *rx_frame);								// アラーム保持方式範囲チェック								<1.1.1.3.4>
static	int		chk_phase(uchar *rx_frame);										// 相線式範囲チェック										<1.1.1.3.5>
static	int		chk_set_phase(uchar *rx_frame);									// 相切替設定値範囲チェック									<1.1.1.3.6>
static	int		chk_is(uchar *rx_frame);										// STDピックアップ電流範囲チェック							<1.1.1.3.7>
static	int		chk_ts(uchar *rx_frame);										// STD動作時間範囲チェック									<1.1.1.3.8>
static	int		chk_ig(uchar *rx_frame);										// GFRピックアップ電流範囲チェック							<1.1.1.3.9>
static	int		chk_tg(uchar *rx_frame);										// GFR動作時間範囲チェック									<1.1.1.3.10>
static	int		chk_il(uchar *rx_frame);										// LTD時限設定電流範囲チェック								<1.1.1.3.11>
static	int		chk_tl(uchar *rx_frame);										// LTD動作時間範囲チェック									<1.1.1.3.12>
static	int		chk_al_sel(uchar *rx_frame);									// アラーム設定情報範囲チェック								<1.1.1.3.13>
static	int		chk_ide_al_pu(uchar *rx_frame);									// 電流デマンド設定値範囲チェック							<1.1.1.3.14>
static	int		chk_t_ide(uchar *rx_frame);										// 電流デマンド時限設定範囲チェック							<1.1.1.3.15>
static	int		chk_iub_al_pu(uchar *rx_frame);									// 不平衡アラーム設定範囲チェック							<1.1.1.3.16>
static	int		chk_t_iub_al(uchar *rx_frame);									// 不平衡アラーム動作時間範囲チェック						<1.1.1.3.17>
static	int		chk_i_lal_pu(uchar *rx_frame);									// 欠相アラーム設定範囲チェック								<1.1.1.3.18>
static	int		chk_t_i_lal(uchar *rx_frame);									// 欠相アラーム動作時間範囲チェック							<1.1.1.3.19>
static	int		chk_tal_pu_set(uchar *rx_frame);								// TALピックアップ温度範囲チェック							<1.1.1.3.20>
static	int		chk_t_tal(uchar *rx_frame);										// TAL動作時間範囲チェック									<1.1.1.3.21>
static	int		chk_ie_pal(uchar *rx_frame);									// 漏電プレアラーム感度電流範囲チェック						<1.1.1.3.22>
static	int		chk_te_pal(uchar *rx_frame);									// 漏電プレアラーム動作時間範囲チェック						<1.1.1.3.23>
static	int 	chk_overup(uchar *rx_frame);									// 電流デマンド上限値範囲チェック							<1.1.1.3.24>
static	int 	chk_overdown(uchar *rx_frame);									// 電流デマンド下限値範囲チェック							<1.1.1.3.25>
static	int		chk_whm(uchar *rx_frame);										// 電力量範囲チェック										<1.1.1.3.26>
static	int		chk_date(uchar *rx_frame);										// 日時範囲チェック											<1.1.1.3.27>
static	int		set_data(void);													// データセット処理											<1.1.1.4>
static	void	set_16bit(uchar *rx_frame);										// データセット処理(16ビットセットリセット)					<1.1.1.4.1>
static	void	set_analog(uchar ch, uchar *rx_frame);							// データセット処理(アナログ(2バイト))						<1.1.1.4.2>
static	void	set_analog_upset(uchar ch, uchar *rx_frame);					// データセット処理(アナログデータ(上限値設定))				<1.1.1.4.3>
static	void	set_analog_dwset(uchar ch, uchar *rx_frame);					// データセット処理(アナログデータ(下限値設定))				<1.1.1.4.4>
static	void	set_pulse_4byte(uchar ch, uchar *rx_frame);						// データセット処理(パルスデータ(4バイト))					<1.1.1.4.5>
static	void	set_date(uchar ch, uchar *rx_frame);							// データセット処理(日時データ(年月日時分秒))				<1.1.1.4.6>
static	void	modbus_tx(void);												// Modbus送信												<1.1.2>
static	void	modbus_rx(void);												// Modbus受信												<1.1.3>
static	void	modbus_led_cntrol(void);										// Modbus通信エラーLED制御									<1.1.4>
		void	modbus_init(void);												// Modbus通信プログラム(初期化)								<1.2>
static	void	read_modbus_com_inf_read(void);									// Modbus通信情報読込み処理									<1.2.1>
		void	modbus_tx_int(void);											// 送信割込み												<1.3>
		void	modbus_rx_int(void);											// 受信割込み												<1.4>
//@ [K021-2] 2018-04-23 変更 (吉川）start
//@		void	timb1_int(void);												// B1割込み処理												<1.5>
		void	modbus_timer_a0_int(void);										// タイマA0割込み処理										<1.5>
//@ [K021-2] 2018-04-23 変更 (吉川）end
static	int		register_read_buff(ushort address);								// レジスタアドレス変換テーブル検索							<A.1>
static	int		make_reply_err(uchar err_code);									// エラーリプライフレーム作成								<A.2>
static	ushort	byte2_swap(uchar *src);											// 2バイトSWAP												<A.3>
static	void	timer_a2_set(uchar bps);										// タイマ値設定(タイマA2用)									<A.4>
static	void	timer_a3_set(uchar bps, uint tim_cnt);							// タイマ値設定(タイマA3用)									<A.5>
static	uint	crc_operate(uint crcValue,uchar chr);							// CRC演算													<A.6>
//@ [K021-1] 2018-04-23 追加 (吉川）start
static	void	makCrcTable(void);												// CRCテーブル作成											<A.7>
//@ [K021-1] 2018-04-23 追加 (吉川）end
		uchar 	get_modbus_address(uchar* p_address);							// Modbusアドレス取得										<1.6>
//@ [K021-2] 2018-04-23 追加 (吉川）start
static	void	timer_a0_set(void);												// タイマ値格納関数(タイマA0)								<A.8>
		void 	modbus_timer_a2_int(void);										// タイマA2割込み処理										<1.7>
		void 	modbus_timer_a3_int(void);										// タイマA3割込み処理										<1.8>
//@ [K021-2] 2018-04-23 追加 (吉川）end
//@ [M013] 2019-03-04 追加 (渡辺) start
static int make_mon_analog_mul(uchar ch, uchar *tx_frame);                      // Modbusモニタフレームリプライ作成(アナログ(2バイト)乗率変換)	<1.1.1.2.2.1>
static void convert_to_integer(uchar *p_data_h, uchar *p_data_l);               // 整数値変換													<1.1.1.2.2.2>
static int make_mon_analog_rate_rm(uchar ch, uchar *tx_frame);					// Modbusモニタフレームリプライ作成(アナログ(2バイト)乗率除去)	<1.1.1.2.2.3>
//@ [M013] 2019-03-04 追加 (渡辺) end

/********************************************************************/
/*	テーブル														*/
/********************************************************************/
//*******************************************
// タイムアウト時間を格納したテーブル		*
//*******************************************
typedef struct _TIME_OUT_TIME{
	uchar	bps;			// 通信速度
//@ [K021-2] 2018-04-23 変更 (吉川）start
//@	uchar	reg_speed;		// 送受信速度レジスタ
//@	uint	speed;			// 転送速度レジスタ
	uchar	baudrate_upper;	// ボーレートレジスタ(上位)
	uchar	baudrate_lower;	// ボーレートレジスタ(下位)
//@ [K021-2] 2018-04-23 変更 (吉川）end
	uint	timer;			// タイマ値(3.5キャラクタ分)
} TIME_OUT_TIME;

static const TIME_OUT_TIME timer_table[] = 
{
//@ [K021-2] 2018-04-23 変更 (吉川）start
//@//		通信速度		 送受信制御		転送速度	タイマ値
//@//						 レジスタ0		レジスタ
//@	{MODBUS_BPS_2400,	 0x11,			(52 - 1),	(32084 + 1)	},
//@	{MODBUS_BPS_4800,	 0x11,			(26 - 1),	(16042 + 1)	},
//@	{MODBUS_BPS_9600,	 0x10,			(104 - 1),	(8021 + 1)	},
//@	{MODBUS_BPS_19200,	 0x10,			(52 - 1),	(4011 + 1)	},
//@	{MODBUS_BPS_38400,	 0x10,			(26 - 1),	(2006 + 1)	}
//		通信速度		 ボーレート		ボーレート		タイマ値
//						 レジスタ(上位)	レジスタ(下位)
	{MODBUS_BPS_2400,	 0x28,			0x00,			(526)	},	// ボーレート：24.576MHz/ 2.4k=10240(2800h)、3.5キャラクタT.O時間：16.042ms(1/32.768K*526(タイマ値)=16052.24609375us) ※誤差：+10.24609375us
	{MODBUS_BPS_4800,	 0x14,			0x00,			(263)	},	// ボーレート：24.576MHz/ 4.8k= 5120(1400h)、3.5キャラクタT.O時間： 8.021ms(1/32.768K*263(タイマ値)=8026.123046875us) ※誤差：+5.123046875us
	{MODBUS_BPS_9600,	 0x0A,			0x00,			(132)	},	// ボーレート：24.576MHz/ 9.6k= 2560(0A00h)、3.5キャラクタT.O時間： 4.010ms(1/32.768K*132(タイマ値)=  4028.3203125us) ※誤差：+18.3203125us
	{MODBUS_BPS_19200,	 0x05,			0x00,			(66)	},	// ボーレート：24.576MHz/19.2k= 1280(0500h)、3.5キャラクタT.O時間： 2.005ms(1/32.768K* 66(タイマ値)= 2014.16015625us) ※誤差：+9.16015625us
	{MODBUS_BPS_38400,	 0x02,			0x80,			(33)	}	// ボーレート：24.576MHz/38.4k=  640(0280h)、3.5キャラクタT.O時間： 1.003ms(1/32.768K* 33(タイマ値)=1007.080078125us) ※誤差：+4.080078125us
//@ [K021-2] 2018-04-23 変更 (吉川）end
};

//*******************************************
// 外部参照テーブル(bnet.c)					*
//*******************************************
// 外部参照テーブル(bnet.c)
extern	const	ushort	bnet_analogout_is_tbl[14];	// アナログデータ出力STDピックアップ検索テーブル
extern	const	ushort	bnet_analogout_il_tbl[6];	// アナログデータ出力LTD時限設定電流検索テーブル
extern	const	ushort	overupdown_data[16];		// 上限値、下限値の上限値

//*******************************************
// レジスタアドレス変換テーブル				*
//*******************************************
// リードライト
enum {
	R_ONLY		= 0,						// リードオンリー
	READ_WRITE								// リード/ライト
};

// データパターン
enum {
	DATA_NON = 0,							// パターンなし
	DATA_16BIT_MON,							// 16ビットモニタ
	DATA_16BIT_SET,							// 16ビットセットリセット
	DATA_ANLG_2BYTE,						// アナログデータ(2バイト)
//@ [M013] 2019-03-04 追加 (渡辺) start
	DATA_ANLG_2BYTE_MUL,					// アナログデータ(2バイト)　乗率形式
	DATA_ANLG_2BYTE_RATE_RM,				// アナログデータ(2バイト)　乗率除去
//@ [M013] 2019-03-04 追加 (渡辺) end
	DATA_ANLG_UPSET,						// アナログデータ(上限設定値)
	DATA_ANLG_DWSET,						// アナログデータ(下限設定値)
	DATA_PLS_2BYTE,							// パルスデータ(2バイト)
	DATA_PLS_4BYTE,							// パルスデータ(4バイト)
	DATA_DATE_YYMM,							// 日時データ(年月)
	DATA_DATE_DDHH,							// 日時データ(日時)
	DATA_DATE_MMSS,							// 日時データ(分秒)
	DATA_PLS_YYMM,							// 日時データ(パルスデータ)(年月)
	DATA_PLS_DDHH,							// 日時データ(パルスデータ)(日時)
	DATA_PLS_MMSS,							// 日時データ(パルスデータ)(分秒)
	DATA_ANLG_YYMM,							// 日時データ(アナログデータ)(年月)
	DATA_ANLG_DDHH,							// 日時データ(アナログデータ)(日時)
	DATA_ANLG_MMSS,							// 日時データ(アナログデータ)(分秒)
	DATA_FW_VERSION,						// F/Wバージョン
//@ [K022] 2018-06-29 変更 (三並）start
	DATA_FW_VERSION2_1,						// F/Wバージョン：メジャー
	DATA_FW_VERSION2_2,						// F/Wバージョン：マイナー
	DATA_FW_VERSION2_3,						// F/Wバージョン：リビジョン
//@ [K022] 2018-06-29 変更 (三並）end
//@ [P001] 2020-02-19 追加 (大久保) start
	DATA_MODEL_CODE							// 機種コード
//@ [P001] 2020-02-19 追加 (大久保) end
};	
typedef int CHK_FUNC(uchar *rx_frame);
typedef struct _REG_ADR_CHG_TBL{
	uint		reg_adr;						// レジスタアドレス
	uchar		word;							// データワード数
	uchar		read_write;						// リード/ライト
	uchar		pattern;						// データパターン
	uchar		ch;								// B/NETチャンネル
	uchar		support;						// サポート状態
	CHK_FUNC	*chk_func;						// チェック関数
} REG_ADR_CHG_TBL;

// レジスタアドレス変換テーブル
	//	レジスタアドレス変換テーブルにレジスタを追加・変更するときの注意点
	//	チャンネル	：B/NETのchを示す。B/NETに存在しないレジスタの場合は0x00とする。
	//	サポート	：システム仕様書の一覧のレジスタで〇はON,△(予約)はOFFとする。
	//	チェック関数：必要に応じて範囲チェック用のモジュールを使用する。不要な場合は&chk_dummyとする。
static const REG_ADR_CHG_TBL RegAdrChgTbl[] = {
 // レジスタ	ワード	リード		パターン			チャン	サポ	チェック関数
 // アドレス	数	 	/ライト 						ネル	ート
	
//◆200ｈ
	{0x0200,	1,		READ_WRITE,	DATA_ANLG_2BYTE,	0x25,	ON,		&chk_phase		},	// 相線式
	{0x0201,	2,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 一次電圧(線間電圧)
	{0x0203,	2,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 一次電圧(相電圧)
	{0x0205,	2,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 二次電圧(相電圧)
	{0x0207,	2,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 一次電流
	{0x0209,	1,		READ_WRITE,	DATA_ANLG_2BYTE,	0x20,	ON,		&chk_demd		},	// デマンド電力時限
	{0x020A,	1,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// デマンド電流時限
	{0x020B,	1,		READ_WRITE,	DATA_16BIT_SET,		0x00,	ON,		&chk_16bit_set	},	// 16ビットセットリセット
	{0x020C,	1,		R_ONLY,		DATA_16BIT_MON,		0x00,	ON,		&chk_dummy		},	// 16ビットセットモニタ
	{0x020D,	1,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// デマンド漏電時限
	{0x020E,	1,		READ_WRITE,	DATA_DATE_YYMM,		0xfd,	ON,		&chk_date		},	// 年月
	{0x020F,	1,		READ_WRITE,	DATA_DATE_DDHH,		0xfd,	ON,		&chk_dummy		},	// 日時
	{0x0210,	1,		READ_WRITE,	DATA_DATE_MMSS,		0xfd,	ON,		&chk_dummy		},	// 分秒
//	{0x0211,	1,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 接点出力
//	{0x0212,	1,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// CT/パルス切換
//	{0x0213,	1,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 5A入力切換
	{0x0214,	1,		READ_WRITE,	DATA_ANLG_2BYTE,	0x24,	ON,		&chk_alarm_type	},	// アラーム保持方式
	{0x0215,	1,		READ_WRITE,	DATA_ANLG_2BYTE,	0xf4,	ON,		&chk_ie_pal		},	// 漏電プレアラーム感度電流
	{0x0216,	1,		READ_WRITE,	DATA_ANLG_2BYTE,	0xf5,	ON,		&chk_te_pal		},	// 漏電プレアラーム動作時間
	{0x0217,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x83,	ON,		&chk_dummy		},	// 定格電流Ir
	{0x0218,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x8c,	ON,		&chk_dummy		},	// プレアラーム2ピックアップ電流 Ip2
	{0x0219,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x8e,	ON,		&chk_dummy		},	// プレアラーム2ピックアップ時間 Tp2
	{0x021A,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x89,	ON,		&chk_dummy		},	// プレアラーム1ピックアップ電流 Ip1
	{0x021B,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x8b,	ON,		&chk_dummy		},	// プレアラーム2ピックアップ時間 Tp1
//	{0x021C,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 通電電流　Iu
//@ [M014] 2013-03-08 変更 (長尾) start
//	{0x021D,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 長限時引きはずし時間 TL
//	{0x021E,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 短限時引きはずし電流 Isd
//	{0x021F,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 短限時引きはずし時間 Tsd
	{0x021D,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xba,	ON,		&chk_dummy		},	// 長限時引きはずし時間 TL(LTD動作時間 TL)
	{0x021E,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xb5,	ON,		&chk_dummy		},	// 短限時引きはずし電流 Isd(STDピックアップ電流 Is)
	{0x021F,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xb6,	ON,		&chk_dummy		},	// 短限時引きはずし時間 Tsd(STD動作時間 Ts)
//@ [M014] 2013-03-08 変更 (長尾) end
	{0x0220,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x84,	ON,		&chk_dummy		},	// 瞬時引きはずし電流 Ii
//	{0x0221,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 地絡／漏電引きはずし電流 Ig/I N
//	{0x0222,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 地絡／漏電引きはずし時間 Tg/Te
//	{0x0223,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 特性設定値付加情報
//	{0x0224,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// NP設定情報
	{0x0225,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x8a,	ON,		&chk_dummy		},	// プレアラーム1時限設定電流
	{0x0226,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x8d,	ON,		&chk_dummy		},	// プレアラーム21時限設定電流
	{0x0227,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x88,	ON,		&chk_dummy		},	// プレアラーム情報
	{0x0228,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xb4,	ON,		&chk_dummy		},	// 過電流引きはずし設定情報
//@ [L011] 2018-12-28 変更 (正岡）start
//	{0x0229,	1,		READ_WRITE,	DATA_ANLG_2BYTE,	0xb5,	ON,		&chk_is			},	// STDピックアップ電流 Is
//	{0x022A,	1,		READ_WRITE,	DATA_ANLG_2BYTE,	0xb6,	ON,		&chk_ts			},	// STD動作時間 Ts
//	{0x022B,	1,		READ_WRITE,	DATA_ANLG_2BYTE,	0xb7,	ON,		&chk_ig			},	// GFRピックアップ電流 Ig
//	{0x022C,	1,		READ_WRITE,	DATA_ANLG_2BYTE,	0xb8,	ON,		&chk_tg			},	// GFR動作時間 Tg
//	{0x022D,	1,		READ_WRITE,	DATA_ANLG_2BYTE,	0xb9,	ON,		&chk_il			},	// LTD時限設定電流 ILt
//	{0x022E,	1,		READ_WRITE,	DATA_ANLG_2BYTE,	0xba,	ON,		&chk_tl			},	// LTD動作時間 TL
	{0x0229,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xb5,	ON,		&chk_is			},	// STDピックアップ電流 Is
	{0x022A,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xb6,	ON,		&chk_ts			},	// STD動作時間 Ts
	{0x022B,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xb7,	ON,		&chk_ig			},	// GFRピックアップ電流 Ig
	{0x022C,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xb8,	ON,		&chk_tg			},	// GFR動作時間 Tg
	{0x022D,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xb9,	ON,		&chk_il			},	// LTD時限設定電流 ILt
	{0x022E,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xba,	ON,		&chk_tl			},	// LTD動作時間 TL
//@ [L011] 2018-12-28 変更 (正岡）end
	{0x022F,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x1c,	ON,		&chk_dummy		},	// 機種設定値
	{0x0230,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x1e,	ON,		&chk_dummy		},	// 極数設定値(極数)
	{0x0231,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x1f,	ON,		&chk_dummy		},	// 感度電流設定値(計測定格)
	{0x0232,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x26,	ON,		&chk_dummy		},	// 本体アンペアフレーム
	{0x0233,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x29,	ON,		&chk_dummy		},	// 用途別種別
	{0x0234,	1,		READ_WRITE,	DATA_ANLG_2BYTE,	0x2c,	ON,		&chk_set_phase	},	// 相切替設定値(1-3相接続)
	{0x0235,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x2d,	ON,		&chk_dummy		},	// 本体開閉回数
	{0x0236,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x2e,	ON,		&chk_dummy		},	// 本体トリップ回数
	{0x0237,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x82,	ON,		&chk_dummy		},	// ETR機能有無
	{0x0238,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x85,	ON,		&chk_dummy		},	// INST基準値
	{0x0239,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x86,	ON,		&chk_dummy		},	// 漏電感度電流設定値
	{0x023A,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x87,	ON,		&chk_dummy		},	// 漏電動作時間設定値
	{0x023B,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x8f,	ON,		&chk_dummy		},	// エラー情報
	{0x023C,	1,		READ_WRITE,	DATA_ANLG_2BYTE,	0xeb,	ON,		&chk_al_sel		},	// アラーム設定情報
	{0x023D,	1,		READ_WRITE,	DATA_ANLG_2BYTE,	0xec,	ON,		&chk_ide_al_pu	},	// 電流デマンド設定値
	{0x023E,	1,		READ_WRITE,	DATA_ANLG_2BYTE,	0xed,	ON,		&chk_t_ide		},	// 電流デマンド時限設定
//@ [L011] 2018-12-28 変更 (正岡）start
//	{0x023F,	1,		READ_WRITE,	DATA_ANLG_2BYTE,	0xee,	ON,		&chk_iub_al_pu	},	// 不平衡アラーム設定
//	{0x0240,	1,		READ_WRITE,	DATA_ANLG_2BYTE,	0xef,	ON,		&chk_t_iub_al	},	// 不平衡アラーム動作時間
//	{0x0241,	1,		READ_WRITE,	DATA_ANLG_2BYTE,	0xf0,	ON,		&chk_i_lal_pu	},	// 欠相アラーム設定
//	{0x0242,	1,		READ_WRITE,	DATA_ANLG_2BYTE,	0xf1,	ON,		&chk_t_i_lal	},	// 欠相アラーム動作時間
//	{0x0243,	1,		READ_WRITE,	DATA_ANLG_2BYTE,	0xf3,	ON,		&chk_t_tal		},	// TAL動作時間
	{0x023F,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xee,	ON,		&chk_iub_al_pu	},	// 不平衡アラーム設定
	{0x0240,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xef,	ON,		&chk_t_iub_al	},	// 不平衡アラーム動作時間
	{0x0241,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xf0,	ON,		&chk_i_lal_pu	},	// 欠相アラーム設定
	{0x0242,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xf1,	ON,		&chk_t_i_lal	},	// 欠相アラーム動作時間
	{0x0243,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xf3,	ON,		&chk_t_tal		},	// TAL動作時間
//@ [L011] 2018-12-28 変更 (正岡）end
	{0x0244,	1,		R_ONLY,		DATA_FW_VERSION,	0xfa,	ON,		&chk_dummy		},	// F/Wバージョン

	{0x0250,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x1d,	ON,		&chk_dummy		},	// CＴ定格電流値
//	{0x0251,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 接点入力
//	{0x0252,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 16ビットモニタ
//	{0x0253,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// エラーコード(H/Wエラー以外)
//	{0x0254,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// リレー種別
//	{0x0255,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 付属設定
//	{0x0256,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報0：事故原因
//	{0x0257,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報0：事故電流
//	{0x0258,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報0：発生年月
//	{0x0259,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報0：発生日時
//	{0x025A,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報0：発生分秒
//	{0x025B,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報1：事故原因
//	{0x025C,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報1：事故電流
//	{0x025D,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報1：発生年月
//	{0x025E,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報1：発生日時
//	{0x025F,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報1：発生分秒
//	{0x0260,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報2：事故原因
//	{0x0261,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報2：事故電流
//	{0x0262,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報2：発生年月
//	{0x0263,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報2：発生日時
//	{0x0264,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報2：発生分秒
//	{0x0265,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報3：事故原因
//	{0x0266,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報3：事故電流
//	{0x0267,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報3：発生年月
//	{0x0268,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報3：発生日時
//	{0x0269,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報3：発生分秒
//	{0x026A,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報4：事故原因
//	{0x026B,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報4：事故電流
//	{0x026C,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報4：発生年月
//	{0x026D,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報4：発生日時
//	{0x026E,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報4：発生分秒
//	{0x026F,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報5：事故原因
//	{0x0270,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報5：事故電流
//	{0x0271,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報5：発生年月
//	{0x0272,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報5：発生日時
//	{0x0273,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報5：発生分秒
//	{0x0274,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報6：事故原因
//	{0x0275,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報6：事故電流
//	{0x0276,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報6：発生年月
//	{0x0277,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報6：発生日時
//	{0x0278,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報6：発生分秒
//	{0x0279,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報7：事故原因
//	{0x027A,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報7：事故電流
//	{0x027B,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報7：発生年月
//	{0x027C,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報7：発生日時
//	{0x027D,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報7：発生分秒
//	{0x027E,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報8：事故原因
//	{0x027F,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報8：事故電流
//	{0x0280,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報8：発生年月
//	{0x0281,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報8：発生日時
//	{0x0282,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報8：発生分秒
//	{0x0283,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報9：事故原因
//	{0x0284,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報9：事故電流
//	{0x0285,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報9：発生年月
//	{0x0286,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報9：発生日時
//	{0x0287,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 事故情報9：発生分秒
//	{0x0288,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報0：警報原因
//	{0x0289,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報0：予備(警報電流)
//	{0x028A,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報0：発生年月
//	{0x028B,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報0：発生日時
//	{0x028C,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報0：発生分秒
//	{0x028D,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報1：警報原因
//	{0x028E,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報1：予備(警報電流)
//	{0x028F,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報1：発生年月
//	{0x0290,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報1：発生日時
//	{0x0291,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報1：発生分秒
//	{0x0292,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報2：警報原因
//	{0x0293,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報2：予備(警報電流)
//	{0x0294,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報2：発生年月
//	{0x0295,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報2：発生日時
//	{0x0296,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報2：発生分秒
//	{0x0297,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報3：警報原因
//	{0x0298,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報3：予備(警報電流)
//	{0x0299,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報3：発生年月
//	{0x029A,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報3：発生日時
//	{0x029B,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報3：発生分秒
//	{0x029C,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報4：警報原因
//	{0x029D,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報4：予備(警報電流)
//	{0x029E,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報4：発生年月
//	{0x029F,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報4：発生日時
//	{0x02A0,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報4：発生分秒
//	{0x02A1,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報5：警報原因
//	{0x02A2,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報5：予備(警報電流)
//	{0x02A3,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報5：発生年月
//	{0x02A4,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報5：発生日時
//	{0x02A5,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報5：発生分秒
//	{0x02A6,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報6：警報原因
//	{0x02A7,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報6：予備(警報電流)
//	{0x02A8,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報6：発生年月
//	{0x02A9,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報6：発生日時
//	{0x02AA,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報6：発生分秒
//	{0x02AB,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報7：警報原因
//	{0x02AC,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報7：予備(警報電流)
//	{0x02AD,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報7：発生年月
//	{0x02AE,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報7：発生日時
//	{0x02AF,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報7：発生分秒
//	{0x02B0,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報8：警報原因
//	{0x02B1,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報8：予備(警報電流)
//	{0x02B2,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報8：発生年月
//	{0x02B3,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報8：発生日時
//	{0x02B4,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報8：発生分秒
//	{0x02B5,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報9：警報原因
//	{0x02B6,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報9：予備(警報電流)
//	{0x02B7,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報9：発生年月
//	{0x02B8,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報9：発生日時
//	{0x02B9,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 警報情報9：発生分秒
//	{0x02BA,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 遮断器開閉回数
//@ [L010] 2018-11-28 変更 (渡辺) start
	{0x02BC,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x27,	ON,		&chk_dummy		},	// 本体設定定格電流
//@ [L010] 2018-11-28 変更 (渡辺) end
//@ [K022] 2018-06-29 変更 (三並）start
	{0x02BD,	1,		R_ONLY,		DATA_FW_VERSION2_1,	0x00,	ON,		&chk_dummy		},	// F/Wバージョン：メジャー
	{0x02BE,	1,		R_ONLY,		DATA_FW_VERSION2_2,	0x00,	ON,		&chk_dummy		},	// F/Wバージョン：マイナー
	{0x02BF,	1,		R_ONLY,		DATA_FW_VERSION2_3,	0x00,	ON,		&chk_dummy		},	// F/Wバージョン：リビジョン
	{0x02C9,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x2F,	ON,		&chk_dummy		},	// 相順
//@ [K022] 2018-06-29 変更 (三並）end
//@ [P001] 2020-02-19 変更 (大久保) start
	{0x02FB,	1,		R_ONLY,		DATA_MODEL_CODE,	0x00,	ON,		&chk_dummy		},	// 機種コード(MODBUS)
//@ [P001] 2020-02-19 変更 (大久保) end
//@ [L011] 2018-12-28 変更 (正岡）start
//	{0x02FE,	1,		READ_WRITE,	DATA_ANLG_2BYTE,	0xf2,	ON,		&chk_tal_pu_set	},	// TALピックアップ温度
	{0x02FE,	1,		R_ONLY	,	DATA_ANLG_2BYTE,	0xf2,	ON,		&chk_tal_pu_set	},	// TALピックアップ温度
//@ [L011] 2018-12-28 変更 (正岡）end
//	{0x02FF,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// エラーコード(H/Wエラー)

//◆300ｈ
//@ [M013] 2013-03-04 変更 (渡辺) start
//	{0x0300,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x02,	ON,		&chk_dummy		},	// 1相電流現在値
//	{0x0301,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x03,	ON,		&chk_dummy		},	// 2相電流現在値
//	{0x0302,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x04,	ON,		&chk_dummy		},	// 3相電流現在値
//	{0x0303,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x05,	ON,		&chk_dummy		},	// N相電流現在値
//	{0x0304,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x39,	ON,		&chk_dummy		},	// 電流現在値(平均)
//	{0x0305,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x3b,	ON,		&chk_dummy		},	// 1相電流デマンド値現在値
//	{0x0306,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x3c,	ON,		&chk_dummy		},	// 2相電流デマンド値現在値
//	{0x0307,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x3d,	ON,		&chk_dummy		},	// 3相電流デマンド値現在値
//	{0x0308,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x3e,	ON,		&chk_dummy		},	// N相電流デマンド値現在値

	{0x0300,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x02,	ON,		&chk_dummy		},	// 1相電流現在値
	{0x0301,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x03,	ON,		&chk_dummy		},	// 2相電流現在値
	{0x0302,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x04,	ON,		&chk_dummy		},	// 3相電流現在値
	{0x0303,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x05,	ON,		&chk_dummy		},	// N相電流現在値
	{0x0304,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x39,	ON,		&chk_dummy		},	// 電流現在値(平均)
	{0x0305,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x3b,	ON,		&chk_dummy		},	// 1相電流デマンド値現在値
	{0x0306,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x3c,	ON,		&chk_dummy		},	// 2相電流デマンド値現在値
	{0x0307,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x3d,	ON,		&chk_dummy		},	// 3相電流デマンド値現在値
	{0x0308,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x3e,	ON,		&chk_dummy		},	// N相電流デマンド値現在値
//@ [M013] 2013-03-04 変更 (渡辺) end
	{0x0309,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 電流デマンド値現在値(平均)
//@ [M013] 2013-03-04 変更 (渡辺) start
//	{0x030A,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x06,	ON,		&chk_dummy		},	// 1-2線間電圧現在値
//	{0x030B,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x07,	ON,		&chk_dummy		},	// 2-3線間電圧現在値
//	{0x030C,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x08,	ON,		&chk_dummy		},	// 3-1線間電圧現在値
//	{0x030D,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x59,	ON,		&chk_dummy		},	// 線間電圧現在値(平均)
//	{0x030E,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x56,	ON,		&chk_dummy		},	// 1-N相電圧現在値
//	{0x030F,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x57,	ON,		&chk_dummy		},	// 2-N相電圧現在値
//	{0x0310,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x58,	ON,		&chk_dummy		},	// 3-N相電圧現在値

	{0x030A,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x06,	ON,		&chk_dummy		},	// 1-2線間電圧現在値
	{0x030B,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x07,	ON,		&chk_dummy		},	// 2-3線間電圧現在値
	{0x030C,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x08,	ON,		&chk_dummy		},	// 3-1線間電圧現在値
	{0x030D,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x59,	ON,		&chk_dummy		},	// 線間電圧現在値(平均)
	{0x030E,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x56,	ON,		&chk_dummy		},	// 1-N相電圧現在値
	{0x030F,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x57,	ON,		&chk_dummy		},	// 2-N相電圧現在値
	{0x0310,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x58,	ON,		&chk_dummy		},	// 3-N相電圧現在値
//@ [M013] 2013-03-04 変更 (渡辺) end
	{0x0311,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 相電圧現在値(平均)
	{0x0312,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相力率現在値
	{0x0313,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相力率現在値
	{0x0314,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相力率現在値
//@ [M013] 2013-03-04 変更 (渡辺) start
//	{0x0315,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x1b,	ON,		&chk_dummy		},	// 総合力率現在値
//	{0x0316,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x45,	ON,		&chk_dummy		},	// 周波数現在値
	{0x0315,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x1b,	ON,		&chk_dummy		},	// 総合力率現在値
	{0x0316,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x45,	ON,		&chk_dummy		},	// 周波数現在値
//@ [M013] 2013-03-04 変更 (渡辺) end
	{0x0317,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相電力現在値
	{0x0318,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相電力現在値
	{0x0319,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相電力現在値
//@ [M013] 2013-03-04 変更 (渡辺) start
//	{0x031A,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x15,	ON,		&chk_dummy		},	// 総合電力現在値
	{0x031A,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x15,	ON,		&chk_dummy		},	// 総合電力現在値
//@ [M013] 2013-03-04 変更 (渡辺) end
	{0x031B,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相電力デマンド現在値
	{0x031C,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相電力デマンド現在値
	{0x031D,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相電力デマンド現在値
//@ [M013] 2013-03-04 変更 (渡辺) start
//	{0x031E,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x16,	ON,		&chk_dummy		},	// 総合電力デマンド現在値
	{0x031E,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x16,	ON,		&chk_dummy		},	// 総合電力デマンド現在値
//@ [M013] 2013-03-04 変更 (渡辺) end
	{0x031F,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相無効電力現在値
	{0x0320,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相無効電力現在値
	{0x0321,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相無効電力現在値
//@ [M013] 2013-03-04 変更 (渡辺) start
//	{0x0322,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x34,	ON,		&chk_dummy		},	// 総合無効電力現在値
	{0x0322,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x34,	ON,		&chk_dummy		},	// 総合無効電力現在値
//@ [M013] 2013-03-04 変更 (渡辺) end
	{0x0323,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相皮相電力現在値
	{0x0324,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相皮相電力現在値
	{0x0325,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相皮相電力現在値
	{0x0326,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 総合皮相電力現在値
//@ [M013] 2013-03-04 変更 (渡辺) start
//	{0x0327,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x4e,	ON,		&chk_dummy		},	// 無効電力デマンド現在値
	{0x0327,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x4e,	ON,		&chk_dummy		},	// 無効電力デマンド現在値
//@ [M013] 2013-03-04 変更 (渡辺) end
	{0x0328,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 皮相電力デマンド現在値
//@ [M013] 2013-03-04 変更 (渡辺) start
//	{0x0329,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x0b,	ON,		&chk_dummy		},	// 漏洩電流現在値
//	{0x032A,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x0c,	ON,		&chk_dummy		},	// 漏洩電流デマンド現在値
//	{0x032B,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x01,	ON,		&chk_dummy		},	// 事故電流
	{0x0329,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x0b,	ON,		&chk_dummy		},	// 漏洩電流現在値
	{0x032A,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x0c,	ON,		&chk_dummy		},	// 漏洩電流デマンド現在値
	{0x032B,	1,		R_ONLY,		DATA_ANLG_2BYTE_RATE_RM,	0x01,	ON,		&chk_dummy		},	// 事故電流
//@ [M013] 2013-03-04 変更 (渡辺) end
	{0x032C,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相電流最大
	{0x032D,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相電流最大
	{0x032E,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相電流最大
	{0x032F,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// N相電流最大
	{0x0330,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 電流最大(平均)
	{0x0331,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相電流デマンド最大
	{0x0332,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相電流デマンド最大
	{0x0333,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相電流デマンド最大
	{0x0334,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// N相電流デマンド最大
	{0x0335,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 電流デマンド最大(平均)
//@ [M013] 2013-03-04 変更 (渡辺) start
//	{0x0336,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x11,	ON,		&chk_dummy		},	// 最大相電流デマンド最大
	{0x0336,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x11,	ON,		&chk_dummy		},	// 最大相電流デマンド最大
//@ [M013] 2013-03-04 変更 (渡辺) end
	{0x0337,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-2線間電圧最大
	{0x0338,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-3線間電圧最大
	{0x0339,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-1線間電圧最大
	{0x033A,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 線間電圧最大(平均)
//@ [M013] 2013-03-04 変更 (渡辺) start
//	{0x033B,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x5a,	ON,		&chk_dummy		},	// 最大線間電圧最大
	{0x033B,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x5a,	ON,		&chk_dummy		},	// 最大線間電圧最大
//@ [M013] 2013-03-04 変更 (渡辺) end
	{0x033C,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-N相電圧最大
	{0x033D,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-N相電圧最大
	{0x033E,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-N相電圧最大
	{0x033F,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 相電圧最大(平均)
	{0x0340,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 最大相電圧最大
	{0x0341,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相力率最大
	{0x0342,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相力率最大
	{0x0343,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相力率最大
//@ [M013] 2013-03-04 変更 (渡辺) start
//	{0x0344,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x37,	ON,		&chk_dummy		},	// 総合力率最大
	{0x0344,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x37,	ON,		&chk_dummy		},	// 総合力率最大
//@ [M013] 2013-03-04 変更 (渡辺) end
	{0x0345,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 周波数最大
	{0x0346,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相電力最大
	{0x0347,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相電力最大
	{0x0348,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相電力最大
	{0x0349,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 総合電力最大
	{0x034A,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相電力デマンド最大
	{0x034B,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相電力デマンド最大
	{0x034C,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相電力デマンド最大
//@ [M013] 2013-03-04 変更 (渡辺) start
//	{0x034D,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x17,	ON,		&chk_dummy		},	// 総合電力デマンド最大
	{0x034D,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x17,	ON,		&chk_dummy		},	// 総合電力デマンド最大
//@ [M013] 2013-03-04 変更 (渡辺) end
	{0x034E,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相無効電力最大
	{0x034F,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相無効電力最大
	{0x0350,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相無効電力最大
	{0x0351,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 総合無効電力最大
	{0x0352,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相皮相電力最大
	{0x0353,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相皮相電力最大
	{0x0354,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相皮相電力最大
	{0x0355,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 総合皮相電力最大
//@ [M013] 2013-03-04 変更 (渡辺) start
//	{0x0356,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x4f,	ON,		&chk_dummy		},	// 無効電力デマンド最大
	{0x0356,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x4f,	ON,		&chk_dummy		},	// 無効電力デマンド最大
//@ [M013] 2013-03-04 変更 (渡辺) end
	{0x0357,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 皮相電力デマンド最大
	{0x0358,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 漏洩電流最大値
//@ [M013] 2013-03-04 変更 (渡辺) start
//	{0x0359,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x0d,	ON,		&chk_dummy		},	// 漏洩電流デマンド最大値
	{0x0359,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x0d,	ON,		&chk_dummy		},	// 漏洩電流デマンド最大値
//@ [M013] 2013-03-04 変更 (渡辺) end
	{0x035A,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相電流最小
	{0x035B,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相電流最小
	{0x035C,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相電流最小
	{0x035D,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// N相電流最小
	{0x035E,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 電流最小(平均)
	{0x035F,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相電流デマンド最小
	{0x0360,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相電流デマンド最小
	{0x0361,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相電流デマンド最小
	{0x0362,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// N相電流デマンド最小
	{0x0363,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 電流デマンド最小(平均)
	{0x0364,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-2線間電圧最小
	{0x0365,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-3線間電圧最小
	{0x0366,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-1線間電圧最小
	{0x0367,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 線間電圧最小(平均)
	{0x0368,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-N相電圧最小
	{0x0369,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-N相電圧最小
	{0x036A,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-N相電圧最小
	{0x036B,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 相電圧最小(平均)
	{0x036C,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相力率最小
	{0x036D,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相力率最小
	{0x036E,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相力率最小
	{0x036F,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 総合力率最小
	{0x0370,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 周波数最小
	{0x0371,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相電力最小
	{0x0372,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相電力最小
	{0x0373,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相電力最小
	{0x0374,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 総合電力最小
	{0x0375,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相電力デマンド最小
	{0x0376,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相電力デマンド最小
	{0x0377,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相電力デマンド最小
	{0x0378,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 総合電力デマンド最小
	{0x0379,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相無効電力最小
	{0x037A,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相無効電力最小
	{0x037B,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相無効電力最小
	{0x037C,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 総合無効電力最小
	{0x037D,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相皮相電力最小
	{0x037E,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相皮相電力最小
	{0x037F,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相皮相電力最小
	{0x0380,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 総合皮相電力最小
	{0x0381,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 無効電力デマンド最小
	{0x0382,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 皮相電力デマンド最小
//@ [M013] 2013-03-04 変更 (渡辺) start
//	{0x0383,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x3a,	ON,		&chk_dummy		},	// 最大相電流現在値
//	{0x0384,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x3f,	ON,		&chk_dummy		},	// 最大相電流デマンド現在値
//	{0x0385,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xa9,	ON,		&chk_dummy		},	// 高調波含有漏洩電流現在値
//	{0x0386,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xaa,	ON,		&chk_dummy		},	// 高調波含有漏洩電流デマンド現在値
//	{0x0387,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xab,	ON,		&chk_dummy		},	// 高調波含有漏洩電流デマンド最大値
	{0x0383,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x3a,	ON,		&chk_dummy		},	// 最大相電流現在値
	{0x0384,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x3f,	ON,		&chk_dummy		},	// 最大相電流デマンド現在値
	{0x0385,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xa9,	ON,		&chk_dummy		},	// 高調波含有漏洩電流現在値
	{0x0386,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xaa,	ON,		&chk_dummy		},	// 高調波含有漏洩電流デマンド現在値
	{0x0387,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xab,	ON,		&chk_dummy		},	// 高調波含有漏洩電流デマンド最大値
//@ [M013] 2013-03-04 変更 (渡辺) end
	{0x0388,	1,		R_ONLY,		DATA_ANLG_YYMM,		0x12,	ON,		&chk_dummy		},	// 電流デマンド最大値：発生年月
	{0x0389,	1,		R_ONLY,		DATA_ANLG_DDHH,		0x13,	ON,		&chk_dummy		},	// 電流デマンド最大値：発生日時
	{0x038A,	1,		R_ONLY,		DATA_ANLG_MMSS,		0x14,	ON,		&chk_dummy		},	// 電流デマンド最大値：発生分秒
	{0x038B,	1,		R_ONLY,		DATA_ANLG_YYMM,		0x42,	ON,		&chk_dummy		},	// 電圧最大値：発生年月
	{0x038C,	1,		R_ONLY,		DATA_ANLG_DDHH,		0x43,	ON,		&chk_dummy		},	// 電圧最大値：発生日時
	{0x038D,	1,		R_ONLY,		DATA_ANLG_MMSS,		0x44,	ON,		&chk_dummy		},	// 電圧最大値：発生分秒
	{0x038E,	1,		R_ONLY,		DATA_ANLG_YYMM,		0x18,	ON,		&chk_dummy		},	// 電力デマンド最大値：発生年月
	{0x038F,	1,		R_ONLY,		DATA_ANLG_DDHH,		0x19,	ON,		&chk_dummy		},	// 電力デマンド最大値：発生日時
	{0x0390,	1,		R_ONLY,		DATA_ANLG_MMSS,		0x1a,	ON,		&chk_dummy		},	// 電力デマンド最大値：発生分秒
	{0x0391,	1,		R_ONLY,		DATA_ANLG_YYMM,		0x50,	ON,		&chk_dummy		},	// 無効電力デマンド最大値：発生年月
	{0x0392,	1,		R_ONLY,		DATA_ANLG_DDHH,		0x51,	ON,		&chk_dummy		},	// 無効電力デマンド最大値：発生日時
	{0x0393,	1,		R_ONLY,		DATA_ANLG_MMSS,		0x52,	ON,		&chk_dummy		},	// 無効電力デマンド最大値：発生分秒
	{0x0394,	1,		R_ONLY,		DATA_ANLG_YYMM,		0x0e,	ON,		&chk_dummy		},	// 漏洩電流デマンド最大値：発生年月
	{0x0395,	1,		R_ONLY,		DATA_ANLG_DDHH,		0x0f,	ON,		&chk_dummy		},	// 漏洩電流デマンド最大値：発生日時
	{0x0396,	1,		R_ONLY,		DATA_ANLG_MMSS,		0x10,	ON,		&chk_dummy		},	// 漏洩電流デマンド最大値：発生分秒
	{0x0397,	1,		R_ONLY,		DATA_ANLG_YYMM,		0xac,	ON,		&chk_dummy		},	// 高調波含有漏電デマンド最大値発生年月
	{0x0398,	1,		R_ONLY,		DATA_ANLG_DDHH,		0xad,	ON,		&chk_dummy		},	// 高調波含有漏電デマンド最大値発生日時
	{0x0399,	1,		R_ONLY,		DATA_ANLG_MMSS,		0xae,	ON,		&chk_dummy		},	// 高調波含有漏電デマンド最大値発生分秒
	{0x039A,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 力率最大値：発生年月
	{0x039B,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 力率最大値：発生日時
	{0x039C,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 力率最大値：発生分秒
//◆500ｈ
	{0x0500,	1,		R_ONLY,		DATA_PLS_2BYTE,		0x3f,	ON,		&chk_dummy		},	// 受電側積算電力量(下位)
	{0x0501,	1,		R_ONLY,		DATA_PLS_2BYTE,		0x3f,	ON,		&chk_dummy		},	// 受電側積算電力量(上位)
//@ [K022] 2018-06-29 変更 (三並）start
//	{0x0502,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 送電側積算電力量(下位)
//	{0x0503,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 送電側積算電力量(上位)
	{0x0502,	1,		R_ONLY,		DATA_PLS_2BYTE,		0x43,	ON,		&chk_dummy		},	// 送電側積算電力量(下位)※電力量(回生)
	{0x0503,	1,		R_ONLY,		DATA_PLS_2BYTE,		0x43,	ON,		&chk_dummy		},	// 送電側積算電力量(上位)※電力量(回生)
//@ [K022] 2018-06-29 変更 (三並）end
	{0x0504,	1,		R_ONLY,		DATA_PLS_2BYTE,		0x6f,	ON,		&chk_dummy		},	// 受電側無効電力量(遅れ)(下位)
	{0x0505,	1,		R_ONLY,		DATA_PLS_2BYTE,		0x6f,	ON,		&chk_dummy		},	// 受電側無効電力量(遅れ)(上位)
//	{0x0506,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 送電側無効電力量(遅れ)(下位)
//	{0x0507,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 送電側無効電力量(遅れ)(上位)
//	{0x0508,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 受電側無効電力量(進み)(下位)
//	{0x0509,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 受電側無効電力量(進み)(上位)
//	{0x050A,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 送電側無効電力量(進み)(下位)
//	{0x050B,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 送電側無効電力量(進み)(上位)
//	{0x050C,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 拡大受電側積算電力量(下位)
//	{0x050D,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 拡大受電側積算電力量(上位)
//	{0x050E,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 拡大送電側積算電力量(下位)
//	{0x050F,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 拡大送電側積算電力量(上位)
//	{0x0510,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 拡大受電側無効電力量(遅れ)(下位)
//	{0x0511,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 拡大受電側無効電力量(遅れ)(上位)
//	{0x0512,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 拡大送電側無効電力量(遅れ)(下位)
//	{0x0513,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 拡大送電側無効電力量(遅れ)(上位)
//	{0x0514,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 拡大受電側無効電力量(進み)(下位)
//	{0x0515,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 拡大受電側無効電力量(進み)(上位)
//	{0x0516,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 拡大送電側無効電力量(進み)(下位)
//	{0x0517,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 拡大送電側無効電力量(進み)(上位)
	{0x0518,	2,		READ_WRITE,	DATA_PLS_4BYTE,		0x3f,	ON,		&chk_whm		},	// 受電側積算電力量
//@ [K022] 2018-06-29 変更 (三並）start
//	{0x051A,	2,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 送電側積算電力量
	{0x051A,	2,		READ_WRITE,	DATA_PLS_4BYTE,		0x43,	ON,		&chk_whm		},	// 送電側積算電力量※電力量(回生)
//@ [K022] 2018-06-29 変更 (三並）end
	{0x051C,	2,		READ_WRITE,	DATA_PLS_4BYTE,		0x6f,	ON,		&chk_whm		},	// 受電側無効電力量(遅れ)
//	{0x051E,	2,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 送電側無効電力量(遅れ)
//	{0x0520,	2,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 受電側無効電力量(進み)
//	{0x0522,	2,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 送電側無効電力量(進み)
//	{0x0524,	2,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 拡大受電側積算電力量
//	{0x0526,	2,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 拡大送電側積算電力量
//	{0x0528,	2,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 拡大受電側無効電力量(遅れ)
//	{0x052A,	2,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 拡大送電側無効電力量(遅れ)
//	{0x052C,	2,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 拡大受電側無効電力量(進み)
//	{0x052E,	2,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 拡大送電側無効電力量(進み)
	{0x0530,	1,		R_ONLY,		DATA_PLS_2BYTE,		0x5c,	ON,		&chk_dummy		},	// 時間電力量(下位)
	{0x0531,	1,		R_ONLY,		DATA_PLS_2BYTE,		0x5c,	ON,		&chk_dummy		},	// 時間電力量(上位)
	{0x0532,	1,		R_ONLY,		DATA_PLS_2BYTE,		0x9c,	ON,		&chk_dummy		},	// 時間無効電力量(下位)
	{0x0533,	1,		R_ONLY,		DATA_PLS_2BYTE,		0x9c,	ON,		&chk_dummy		},	// 時間無効電力量(上位)
	{0x0534,	1,		R_ONLY,		DATA_PLS_2BYTE,		0x5d,	ON,		&chk_dummy		},	// 時間電力量最大値(下位)
	{0x0535,	1,		R_ONLY,		DATA_PLS_2BYTE,		0x5d,	ON,		&chk_dummy		},	// 時間電力量最大値(上位)
	{0x0536,	1,		R_ONLY,		DATA_PLS_2BYTE,		0x9d,	ON,		&chk_dummy		},	// 時間無効電力量最大値(下位)
	{0x0537,	1,		R_ONLY,		DATA_PLS_2BYTE,		0x9d,	ON,		&chk_dummy		},	// 時間無効電力量最大値(上位)
	{0x0538,	2,		R_ONLY,		DATA_PLS_4BYTE,		0x5c,	ON,		&chk_dummy		},	// 時間電力量
	{0x053A,	2,		R_ONLY,		DATA_PLS_4BYTE,		0x9c,	ON,		&chk_dummy		},	// 時間無効電力量
	{0x053C,	2,		R_ONLY,		DATA_PLS_4BYTE,		0x5d,	ON,		&chk_dummy		},	// 時間電力量最大値
	{0x053E,	2,		R_ONLY,		DATA_PLS_4BYTE,		0x9d,	ON,		&chk_dummy		},	// 時間無効電力量最大値
	{0x0540,	1,		R_ONLY,		DATA_PLS_YYMM,		0x5e,	ON,		&chk_dummy		},	// 時間電力量最大値：発生年月
	{0x0541,	1,		R_ONLY,		DATA_PLS_DDHH,		0x5f,	ON,		&chk_dummy		},	// 時間電力量最大値：発生日時
	{0x0542,	1,		R_ONLY,		DATA_PLS_MMSS,		0x60,	ON,		&chk_dummy		},	// 時間電力量最大値：発生分秒
	{0x0543,	1,		R_ONLY,		DATA_PLS_YYMM,		0x9e,	ON,		&chk_dummy		},	// 時間無効電力量最大値：発生年月
	{0x0544,	1,		R_ONLY,		DATA_PLS_DDHH,		0x9f,	ON,		&chk_dummy		},	// 時間無効電力量最大値：発生日時
	{0x0545,	1,		R_ONLY,		DATA_PLS_MMSS,		0xa0,	ON,		&chk_dummy		},	// 時間無効電力量最大値：発生分秒
//	{0x0546,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// モニタ電力量(下位)
//	{0x0547,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// モニタ電力量(上位)
//	{0x0548,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// テストモニタ電力量1(下位)
//	{0x0549,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// テストモニタ電力量1(上位)
//	{0x054A,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// テストモニタ電力量2(下位)
//	{0x054B,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// テストモニタ電力量2(上位)
//	{0x054C,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// モニタ無効電力量(下位)
//	{0x054D,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// モニタ無効電力量(上位)
//	{0x054E,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// テストモニタ無効電力量1(下位)
//	{0x054F,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// テストモニタ無効電力量1(上位)
//	{0x0550,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// テストモニタ無効電力量2(下位)
//	{0x0551,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// テストモニタ無効電力量2(上位)
	{0x0552,	2,		R_ONLY,		DATA_PLS_4BYTE,		0x40,	ON,		&chk_dummy		},	// モニタ電力量
	{0x0554,	2,		R_ONLY,		DATA_PLS_4BYTE,		0x41,	ON,		&chk_dummy		},	// テストモニタ電力量1
	{0x0556,	2,		R_ONLY,		DATA_PLS_4BYTE,		0x42,	ON,		&chk_dummy		},	// テストモニタ電力量2
	{0x0558,	2,		R_ONLY,		DATA_PLS_4BYTE,		0x70,	ON,		&chk_dummy		},	// モニタ無効電力量
	{0x055A,	2,		R_ONLY,		DATA_PLS_4BYTE,		0x71,	ON,		&chk_dummy		},	// テストモニタ無効電力量1
	{0x055C,	2,		R_ONLY,		DATA_PLS_4BYTE,		0x72,	ON,		&chk_dummy		},	// テストモニタ無効電力量2
//◆600ｈ
	{0x0600,	2,		READ_WRITE,	DATA_ANLG_UPSET,	0x01,	ON,		&chk_overup		},	// 電流デマンド上限値
	{0x0602,	2,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 電圧上限値(相間) 
	{0x0604,	2,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 電流上限値
	{0x0606,	2,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 力率上限値
	{0x0608,	2,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 周波数上限値
	{0x060A,	2,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 高調波A総合上限値
	{0x060C,	2,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 高調波V総合上限値(相間)
	{0x060E,	2,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 電力デマンド上限値
	{0x0610,	2,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 電力上限値
	{0x0612,	2,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 無効電力上限値
	{0x0614,	2,		READ_WRITE,	DATA_ANLG_DWSET,	0x01,	ON,		&chk_overdown	},	// 電流デマンド下限値
	{0x0616,	2,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 電圧下限値(相間)
	{0x0618,	2,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 電流下限値
	{0x061A,	2,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 力率下限値
	{0x061C,	2,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 周波数下限値
	{0x061E,	2,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 電力デマンド下限値
	{0x0620,	2,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 電力下限値
	{0x0622,	2,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 無効電力下限値
	{0x0624,	2,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 電流デマンド(N相)上限値
	{0x0626,	2,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 電流(N相)上限値
	{0x0628,	2,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 高調波A(N相)総合上限値
	{0x062A,	2,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 電圧上限値(線間)
	{0x062C,	2,		READ_WRITE,	DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 電圧下限値(線間)
//◆700ｈ
	{0x0700,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-N相 高調波 電圧 現在値 総合
	{0x0701,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-N相 高調波 電圧 現在値 総合
	{0x0702,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-N相 高調波 電圧 現在値 総合
	{0x0703,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-N相高調波電圧現在値基本波
	{0x0704,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-N相高調波電圧現在値基本波
	{0x0705,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-N相高調波電圧現在値基本波
	{0x0706,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-N相高調波電圧現在値3次
	{0x0707,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-N相高調波電圧現在値3次
	{0x0708,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-N相高調波電圧現在値3次
	{0x0709,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-N相高調波電圧現在値5次
	{0x070A,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-N相高調波電圧現在値5次
	{0x070B,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-N相高調波電圧現在値5次
	{0x070C,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-N相高調波電圧現在値7次
	{0x070D,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-N相高調波電圧現在値7次
	{0x070E,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-N相高調波電圧現在値7次
	{0x070F,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-N相高調波電圧現在値9次
	{0x0710,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-N相高調波電圧現在値9次
	{0x0711,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-N相高調波電圧現在値9次
	{0x0712,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-N相高調波電圧現在値11次
	{0x0713,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-N相高調波電圧現在値11次
	{0x0714,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-N相高調波電圧現在値11次
	{0x0715,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-N相高調波電圧現在値13次
	{0x0716,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-N相高調波電圧現在値13次
	{0x0717,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-N相高調波電圧現在値13次
//◆800ｈ
	{0x0800,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-2相 高調波 電圧 現在値 総合
	{0x0801,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-3相 高調波 電圧 現在値 総合
	{0x0802,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-1相 高調波 電圧 現在値 総合
	{0x0803,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-2相高調波電圧現在値基本波
	{0x0804,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-3相高調波電圧現在値基本波
	{0x0805,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-1相高調波電圧現在値基本波
	{0x0806,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-2相高調波電圧現在値3次
	{0x0807,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-3相高調波電圧現在値3次
	{0x0808,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-1相高調波電圧現在値3次
	{0x0809,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-2相高調波電圧現在値5次
	{0x080A,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-3相高調波電圧現在値5次
	{0x080B,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-1相高調波電圧現在値5次
	{0x080C,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-2相高調波電圧現在値7次
	{0x080D,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-3相高調波電圧現在値7次
	{0x080E,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-1相高調波電圧現在値7次
	{0x080F,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-2相高調波電圧現在値9次
	{0x0810,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-3相高調波電圧現在値9次
	{0x0811,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-1相高調波電圧現在値9次
	{0x0812,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-2相高調波電圧現在値11次
	{0x0813,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-3相高調波電圧現在値11次
	{0x0814,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-1相高調波電圧現在値11次
	{0x0815,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-2相高調波電圧現在値13次
	{0x0816,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-3相高調波電圧現在値13次
	{0x0817,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-1相高調波電圧現在値13次
//◆900ｈ	
//@ [M013] 2013-03-04 変更 (渡辺) start
//	{0x0900,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xc6,	ON,		&chk_dummy		},	// 1相電流 総合高調波 瞬時 現在値
//	{0x0901,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xc7,	ON,		&chk_dummy		},	// 2相電流 総合高調波 瞬時 現在値
//	{0x0902,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xc8,	ON,		&chk_dummy		},	// 3相電流 総合高調波 瞬時 現在値
//	{0x0903,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xc9,	ON,		&chk_dummy		},	// N相電流 総合高調波 瞬時 現在値
//	{0x0904,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xaf,	ON,		&chk_dummy		},	// 1相電流 基本波 瞬時 現在値
//	{0x0905,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xb0,	ON,		&chk_dummy		},	// 2相電流 基本波 瞬時 現在値
//	{0x0906,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xb1,	ON,		&chk_dummy		},	// 3相電流 基本波 瞬時 現在値
//	{0x0907,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xb2,	ON,		&chk_dummy		},	// N相電流 基本波 瞬時 現在値
//	{0x0908,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xca,	ON,		&chk_dummy		},	// 1相電流 3次 瞬時 現在値
//	{0x0909,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xcd,	ON,		&chk_dummy		},	// 2相電流 3次 瞬時 現在値
//	{0x090A,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xd0,	ON,		&chk_dummy		},	// 3相電流 3次 瞬時 現在値
//	{0x090B,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xd3,	ON,		&chk_dummy		},	// N相電流 3次 瞬時 現在値
//	{0x090C,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xcb,	ON,		&chk_dummy		},	// 1相電流 5次 瞬時 現在値
//	{0x090D,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xce,	ON,		&chk_dummy		},	// 2相電流 5次 瞬時 現在値
//	{0x090E,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xd1,	ON,		&chk_dummy		},	// 3相電流 5次 瞬時 現在値
//	{0x090F,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xd4,	ON,		&chk_dummy		},	// N相電流 5次 瞬時 現在値
//	{0x0910,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xcc,	ON,		&chk_dummy		},	// 1相電流 7次 瞬時 現在値
//	{0x0911,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xcf,	ON,		&chk_dummy		},	// 2相電流 7次 瞬時 現在値
//	{0x0912,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xd2,	ON,		&chk_dummy		},	// 3相電流 7次 瞬時 現在値
//	{0x0913,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xd5,	ON,		&chk_dummy		},	// N相電流 7次 瞬時 現在値
//	{0x0914,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x64,	ON,		&chk_dummy		},	// 1相電流 9次 瞬時 現在値
//	{0x0915,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x6a,	ON,		&chk_dummy		},	// 2相電流 9次 瞬時 現在値
//	{0x0916,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x71,	ON,		&chk_dummy		},	// 3相電流 9次 瞬時 現在値
//	{0x0917,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x77,	ON,		&chk_dummy		},	// N相電流 9次 瞬時 現在値
//	{0x0918,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x65,	ON,		&chk_dummy		},	// 1相電流 11次 瞬時 現在値
//	{0x0919,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x6b,	ON,		&chk_dummy		},	// 2相電流 11次 瞬時 現在値
//	{0x091A,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x72,	ON,		&chk_dummy		},	// 3相電流 11次 瞬時 現在値
//	{0x091B,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x78,	ON,		&chk_dummy		},	// N相電流 11次 瞬時 現在値
//	{0x091C,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x66,	ON,		&chk_dummy		},	// 1相電流 13次 瞬時 現在値
//	{0x091D,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x6c,	ON,		&chk_dummy		},	// 2相電流 13次 瞬時 現在値
//	{0x091E,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x73,	ON,		&chk_dummy		},	// 3相電流 13次 瞬時 現在値
//	{0x091F,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x79,	ON,		&chk_dummy		},	// N相電流 13次 瞬時 現在値
//	{0x0920,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x67,	ON,		&chk_dummy		},	// 1相電流 15次 瞬時 現在値
//	{0x0921,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x6d,	ON,		&chk_dummy		},	// 2相電流 15次 瞬時 現在値
//	{0x0922,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x74,	ON,		&chk_dummy		},	// 3相電流 15次 瞬時 現在値
//	{0x0923,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x7a,	ON,		&chk_dummy		},	// N相電流 15次 瞬時 現在値
//	{0x0924,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x68,	ON,		&chk_dummy		},	// 1相電流 17次 瞬時 現在値
//	{0x0925,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x6e,	ON,		&chk_dummy		},	// 2相電流 17次 瞬時 現在値
//	{0x0926,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x75,	ON,		&chk_dummy		},	// 3相電流 17次 瞬時 現在値
//	{0x0927,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x7b,	ON,		&chk_dummy		},	// N相電流 17次 瞬時 現在値
//	{0x0928,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x69,	ON,		&chk_dummy		},	// 1相電流 19次 瞬時 現在値
//	{0x0929,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x6f,	ON,		&chk_dummy		},	// 2相電流 19次 瞬時 現在値
//	{0x092A,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x76,	ON,		&chk_dummy		},	// 3相電流 19次 瞬時 現在値
//	{0x092B,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x7c,	ON,		&chk_dummy		},	// N相電流 19次 瞬時 現在値

	{0x0900,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xc6,	ON,		&chk_dummy		},	// 1相電流 総合高調波 瞬時 現在値
	{0x0901,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xc7,	ON,		&chk_dummy		},	// 2相電流 総合高調波 瞬時 現在値
	{0x0902,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xc8,	ON,		&chk_dummy		},	// 3相電流 総合高調波 瞬時 現在値
	{0x0903,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xc9,	ON,		&chk_dummy		},	// N相電流 総合高調波 瞬時 現在値
	{0x0904,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xaf,	ON,		&chk_dummy		},	// 1相電流 基本波 瞬時 現在値
	{0x0905,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xb0,	ON,		&chk_dummy		},	// 2相電流 基本波 瞬時 現在値
	{0x0906,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xb1,	ON,		&chk_dummy		},	// 3相電流 基本波 瞬時 現在値
	{0x0907,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xb2,	ON,		&chk_dummy		},	// N相電流 基本波 瞬時 現在値
	{0x0908,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xca,	ON,		&chk_dummy		},	// 1相電流 3次 瞬時 現在値
	{0x0909,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xcd,	ON,		&chk_dummy		},	// 2相電流 3次 瞬時 現在値
	{0x090A,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xd0,	ON,		&chk_dummy		},	// 3相電流 3次 瞬時 現在値
	{0x090B,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xd3,	ON,		&chk_dummy		},	// N相電流 3次 瞬時 現在値
	{0x090C,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xcb,	ON,		&chk_dummy		},	// 1相電流 5次 瞬時 現在値
	{0x090D,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xce,	ON,		&chk_dummy		},	// 2相電流 5次 瞬時 現在値
	{0x090E,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xd1,	ON,		&chk_dummy		},	// 3相電流 5次 瞬時 現在値
	{0x090F,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xd4,	ON,		&chk_dummy		},	// N相電流 5次 瞬時 現在値
	{0x0910,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xcc,	ON,		&chk_dummy		},	// 1相電流 7次 瞬時 現在値
	{0x0911,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xcf,	ON,		&chk_dummy		},	// 2相電流 7次 瞬時 現在値
	{0x0912,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xd2,	ON,		&chk_dummy		},	// 3相電流 7次 瞬時 現在値
	{0x0913,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xd5,	ON,		&chk_dummy		},	// N相電流 7次 瞬時 現在値
	{0x0914,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x64,	ON,		&chk_dummy		},	// 1相電流 9次 瞬時 現在値
	{0x0915,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x6a,	ON,		&chk_dummy		},	// 2相電流 9次 瞬時 現在値
	{0x0916,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x71,	ON,		&chk_dummy		},	// 3相電流 9次 瞬時 現在値
	{0x0917,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x77,	ON,		&chk_dummy		},	// N相電流 9次 瞬時 現在値
	{0x0918,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x65,	ON,		&chk_dummy		},	// 1相電流 11次 瞬時 現在値
	{0x0919,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x6b,	ON,		&chk_dummy		},	// 2相電流 11次 瞬時 現在値
	{0x091A,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x72,	ON,		&chk_dummy		},	// 3相電流 11次 瞬時 現在値
	{0x091B,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x78,	ON,		&chk_dummy		},	// N相電流 11次 瞬時 現在値
	{0x091C,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x66,	ON,		&chk_dummy		},	// 1相電流 13次 瞬時 現在値
	{0x091D,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x6c,	ON,		&chk_dummy		},	// 2相電流 13次 瞬時 現在値
	{0x091E,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x73,	ON,		&chk_dummy		},	// 3相電流 13次 瞬時 現在値
	{0x091F,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x79,	ON,		&chk_dummy		},	// N相電流 13次 瞬時 現在値
	{0x0920,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x67,	ON,		&chk_dummy		},	// 1相電流 15次 瞬時 現在値
	{0x0921,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x6d,	ON,		&chk_dummy		},	// 2相電流 15次 瞬時 現在値
	{0x0922,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x74,	ON,		&chk_dummy		},	// 3相電流 15次 瞬時 現在値
	{0x0923,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x7a,	ON,		&chk_dummy		},	// N相電流 15次 瞬時 現在値
	{0x0924,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x68,	ON,		&chk_dummy		},	// 1相電流 17次 瞬時 現在値
	{0x0925,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x6e,	ON,		&chk_dummy		},	// 2相電流 17次 瞬時 現在値
	{0x0926,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x75,	ON,		&chk_dummy		},	// 3相電流 17次 瞬時 現在値
	{0x0927,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x7b,	ON,		&chk_dummy		},	// N相電流 17次 瞬時 現在値
	{0x0928,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x69,	ON,		&chk_dummy		},	// 1相電流 19次 瞬時 現在値
	{0x0929,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x6f,	ON,		&chk_dummy		},	// 2相電流 19次 瞬時 現在値
	{0x092A,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x76,	ON,		&chk_dummy		},	// 3相電流 19次 瞬時 現在値
	{0x092B,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x7c,	ON,		&chk_dummy		},	// N相電流 19次 瞬時 現在値
//@ [M013] 2013-03-04 変更 (渡辺) end
//◆A00ｈ
	{0x0A00,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-N相 高調波 電圧 歪率 現在値 総合
	{0x0A01,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-N相 高調波 電圧 歪率 現在値 総合
	{0x0A02,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-N相 高調波 電圧 歪率 現在値 総合
	{0x0A03,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-N相高調波電圧含有率現在値3次
	{0x0A04,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-N相高調波電圧含有率現在値3次
	{0x0A05,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-N相高調波電圧含有率現在値3次
	{0x0A06,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-N相高調波電圧含有率現在値5次
	{0x0A07,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-N相高調波電圧含有率現在値5次
	{0x0A08,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-N相高調波電圧含有率現在値5次
	{0x0A09,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-N相高調波電圧含有率現在値7次
	{0x0A0A,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-N相高調波電圧含有率現在値7次
	{0x0A0B,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-N相高調波電圧含有率現在値7次
	{0x0A0C,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-N相高調波電圧含有率現在値9次
	{0x0A0D,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-N相高調波電圧含有率現在値9次
	{0x0A0E,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-N相高調波電圧含有率現在値9次
	{0x0A0F,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-N相高調波電圧含有率現在値11次
	{0x0A10,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-N相高調波電圧含有率現在値11次
	{0x0A11,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-N相高調波電圧含有率現在値11次
	{0x0A12,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-N相高調波電圧含有率現在値13次
	{0x0A13,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-N相高調波電圧含有率現在値13次
	{0x0A14,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-N相高調波電圧含有率現在値13次
//◆B00ｈ
	{0x0B00,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-2相 高調波 電圧 歪率 現在値 総合
	{0x0B01,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-3相 高調波 電圧 歪率 現在値 総合
	{0x0B02,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-1相 高調波 電圧 歪率 現在値 総合
	{0x0B03,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-2相高調波電圧含有率現在値3次
	{0x0B04,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-3相高調波電圧含有率現在値3次
	{0x0B05,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-1相高調波電圧含有率現在値3次
	{0x0B06,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-2相高調波電圧含有率現在値5次
	{0x0B07,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-3相高調波電圧含有率現在値5次
	{0x0B08,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-1相高調波電圧含有率現在値5次
	{0x0B09,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-2相高調波電圧含有率現在値7次
	{0x0B0A,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-3相高調波電圧含有率現在値7次
	{0x0B0B,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-1相高調波電圧含有率現在値7次
	{0x0B0C,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-2相高調波電圧含有率現在値9次
	{0x0B0D,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-3相高調波電圧含有率現在値9次
	{0x0B0E,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-1相高調波電圧含有率現在値9次
	{0x0B0F,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-2相高調波電圧含有率現在値11次
	{0x0B10,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-3相高調波電圧含有率現在値11次
	{0x0B11,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-1相高調波電圧含有率現在値11次
	{0x0B12,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1-2相高調波電圧含有率現在値13次
	{0x0B13,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2-3相高調波電圧含有率現在値13次
	{0x0B14,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3-1相高調波電圧含有率現在値13次
//◆C00ｈ
	{0x0C00,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相電流 総合高調波 歪率 現在値
	{0x0C01,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相電流 総合高調波 歪率 現在値
	{0x0C02,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相電流 総合高調波 歪率 現在値
	{0x0C03,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// N相電流 総合高調波 歪率 現在値
	{0x0C04,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相電流 3次 歪率 現在値
	{0x0C05,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相電流 3次 歪率 現在値
	{0x0C06,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相電流 3次 歪率 現在値
	{0x0C07,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// N相電流 3次 歪率 現在値
	{0x0C08,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相電流 5次 歪率 現在値
	{0x0C09,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相電流 5次 歪率 現在値
	{0x0C0A,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相電流 5次 歪率 現在値
	{0x0C0B,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// N相電流 5次 歪率 現在値
	{0x0C0C,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相電流 7次 歪率 現在値
	{0x0C0D,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相電流 7次 歪率 現在値
	{0x0C0E,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相電流 7次 歪率 現在値
	{0x0C0F,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// N相電流 7次 歪率 現在値
	{0x0C10,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相電流 9次 歪率 現在値
	{0x0C11,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相電流 9次 歪率 現在値
	{0x0C12,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相電流 9次 歪率 現在値
	{0x0C13,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// N相電流 9次 歪率 現在値
	{0x0C14,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相電流 11次 歪率 現在値
	{0x0C15,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相電流 11次 歪率 現在値
	{0x0C16,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相電流 11次 歪率 現在値
	{0x0C17,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// N相電流 11次 歪率 現在値
	{0x0C18,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相電流 13次 歪率 現在値
	{0x0C19,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相電流 13次 歪率 現在値
	{0x0C1A,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相電流 13次 歪率 現在値
	{0x0C1B,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// N相電流 13次 歪率 現在値
	{0x0C1C,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相電流 15次 歪率 現在値
	{0x0C1D,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相電流 15次 歪率 現在値
	{0x0C1E,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相電流 15次 歪率 現在値
	{0x0C1F,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// N相電流 15次 歪率 現在値
	{0x0C20,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相電流 17次 歪率 現在値
	{0x0C21,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相電流 17次 歪率 現在値
	{0x0C22,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相電流 17次 歪率 現在値
	{0x0C23,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// N相電流 17次 歪率 現在値
	{0x0C24,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相電流 19次 歪率 現在値
	{0x0C25,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相電流 19次 歪率 現在値
	{0x0C26,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相電流 19次 歪率 現在値
	{0x0C27,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// N相電流 19次 歪率 現在値
//◆D00ｈ
	{0x0D00,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 総合高調波 相電圧 瞬時 最大値
	{0x0D01,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 基本波 相電圧 瞬時 最大値
	{0x0D02,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3次高調波 相電圧 瞬時 最大値
	{0x0D03,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 5次高調波 相電圧 瞬時 最大値
	{0x0D04,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 7次高調波 相電圧 瞬時 最大値
	{0x0D05,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 9次高調波 相電圧 瞬時 最大値
	{0x0D06,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 11次高調波 相電圧 瞬時 最大値
	{0x0D07,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 13次高調波 相電圧 瞬時 最大値
	{0x0D08,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 15次高調波 相電圧 瞬時 最大値
	{0x0D09,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 17次高調波 相電圧 瞬時 最大値
	{0x0D0A,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 19次高調波 相電圧 瞬時 最大値
//◆E00ｈ
	{0x0E00,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 総合高調波 線間電圧 瞬時 最大値
	{0x0E01,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 基本波 線間電圧 瞬時 最大値
	{0x0E02,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3次高調波 線間電圧 瞬時 最大値
	{0x0E03,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 5次高調波 線間電圧 瞬時 最大値
	{0x0E04,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 7次高調波 線間電圧 瞬時 最大値
	{0x0E05,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 9次高調波 線間電圧 瞬時 最大値
	{0x0E06,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 11次高調波 線間電圧 瞬時 最大値
	{0x0E07,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 13次高調波 線間電圧 瞬時 最大値
	{0x0E08,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 15次高調波 線間電圧 瞬時 最大値
	{0x0E09,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 17次高調波 線間電圧 瞬時 最大値
	{0x0E0A,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 19次高調波 線間電圧 瞬時 最大値
//◆F00ｈ
	{0x0F00,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 総合高調波 電流 瞬時 最大値
//@ [M013] 2013-03-04 変更 (渡辺) start
//	{0x0F01,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xb3,	ON,		&chk_dummy		},	// 基本波 電流 瞬時 最大値
//	{0x0F02,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xd6,	ON,		&chk_dummy		},	// 3次高調波 電流 瞬時 最大値
//	{0x0F03,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xda,	ON,		&chk_dummy		},	// 5次高調波 電流 瞬時 最大値
//	{0x0F04,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xde,	ON,		&chk_dummy		},	// 7次高調波 電流 瞬時 最大値
//	{0x0F05,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x91,	ON,		&chk_dummy		},	// 9次高調波 電流 瞬時 最大値
//	{0x0F06,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x95,	ON,		&chk_dummy		},	// 11次高調波 電流 瞬時 最大値
//	{0x0F07,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x99,	ON,		&chk_dummy		},	// 13次高調波 電流 瞬時 最大値
//	{0x0F08,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0x9d,	ON,		&chk_dummy		},	// 15次高調波 電流 瞬時 最大値
//	{0x0F09,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xa1,	ON,		&chk_dummy		},	// 17次高調波 電流 瞬時 最大値
//	{0x0F0A,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xa5,	ON,		&chk_dummy		},	// 19次高調波 電流 瞬時 最大値
	{0x0F01,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xb3,	ON,		&chk_dummy		},	// 基本波 電流 瞬時 最大値
	{0x0F02,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xd6,	ON,		&chk_dummy		},	// 3次高調波 電流 瞬時 最大値
	{0x0F03,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xda,	ON,		&chk_dummy		},	// 5次高調波 電流 瞬時 最大値
	{0x0F04,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xde,	ON,		&chk_dummy		},	// 7次高調波 電流 瞬時 最大値
	{0x0F05,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x91,	ON,		&chk_dummy		},	// 9次高調波 電流 瞬時 最大値
	{0x0F06,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x95,	ON,		&chk_dummy		},	// 11次高調波 電流 瞬時 最大値
	{0x0F07,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x99,	ON,		&chk_dummy		},	// 13次高調波 電流 瞬時 最大値
	{0x0F08,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0x9d,	ON,		&chk_dummy		},	// 15次高調波 電流 瞬時 最大値
	{0x0F09,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xa1,	ON,		&chk_dummy		},	// 17次高調波 電流 瞬時 最大値
	{0x0F0A,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xa5,	ON,		&chk_dummy		},	// 19次高調波 電流 瞬時 最大値
//@ [M013] 2013-03-04 変更 (渡辺) end
	{0x0F0B,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 最大相 高調波電流最大21次
	{0x0F0C,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相 高調波 電流 最大値 総合
	{0x0F0D,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相 高調波 電流 最大値 総合
	{0x0F0E,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相 高調波 電流 最大値 総合
	{0x0F0F,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// N相 高調波 電流 最大値 総合
	{0x0F10,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相高調波電流最大値基本波
	{0x0F11,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相高調波電流最大値基本波
	{0x0F12,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相高調波電流最大値基本波
	{0x0F13,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// N相高調波電流最大値基本波
	{0x0F14,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相高調波電流最大値3次
	{0x0F15,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相高調波電流最大値3次
	{0x0F16,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相高調波電流最大値3次
	{0x0F17,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// N相高調波電流最大値3次
	{0x0F18,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相高調波電流最大値5次
	{0x0F19,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相高調波電流最大値5次
	{0x0F1A,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相高調波電流最大値5次
	{0x0F1B,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// N相高調波電流最大値5次
	{0x0F1C,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相高調波電流最大値7次
	{0x0F1D,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相高調波電流最大値7次
	{0x0F1E,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相高調波電流最大値7次
	{0x0F1F,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// N相高調波電流最大値7次
	{0x0F20,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相高調波電流最大値9次
	{0x0F21,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相高調波電流最大値9次
	{0x0F22,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相高調波電流最大値9次
	{0x0F23,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// N相高調波電流最大値9次
	{0x0F24,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相高調波電流最大値11次
	{0x0F25,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相高調波電流最大値11次
	{0x0F26,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相高調波電流最大値11次
	{0x0F27,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// N相高調波電流最大値11次
	{0x0F28,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 1相高調波電流最大値13次
	{0x0F29,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 2相高調波電流最大値13次
	{0x0F2A,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3相高調波電流最大値13次
	{0x0F2B,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// N相高調波電流最大値13次
//@ [M013] 2013-03-04 変更 (渡辺) start
//	{0x0F2C,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xbc,	ON,		&chk_dummy		},	// 総合高調波電流デマンド最大値
	{0x0F2C,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xbc,	ON,		&chk_dummy		},	// 総合高調波電流デマンド最大値
//@ [M013] 2013-03-04 変更 (渡辺) end
	{0x0F2D,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 基本波電流最大値：発生年月
	{0x0F2E,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 基本波電流最大値：発生日時
	{0x0F2F,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 基本波電流最大値：発生分秒
	{0x0F30,	1,		R_ONLY,		DATA_ANLG_YYMM,		0xd7,	ON,		&chk_dummy		},	// 3次高調波電流最大値：発生年月
	{0x0F31,	1,		R_ONLY,		DATA_ANLG_DDHH,		0xd8,	ON,		&chk_dummy		},	// 3次高調波電流最大値：発生日時
	{0x0F32,	1,		R_ONLY,		DATA_ANLG_MMSS,		0xd9,	ON,		&chk_dummy		},	// 3次高調波電流最大値：発生分秒
	{0x0F33,	1,		R_ONLY,		DATA_ANLG_YYMM,		0xdb,	ON,		&chk_dummy		},	// 5次高調波電流最大値：発生年月
	{0x0F34,	1,		R_ONLY,		DATA_ANLG_DDHH,		0xdc,	ON,		&chk_dummy		},	// 5次高調波電流最大値：発生日時
	{0x0F35,	1,		R_ONLY,		DATA_ANLG_MMSS,		0xdd,	ON,		&chk_dummy		},	// 5次高調波電流最大値：発生分秒
	{0x0F36,	1,		R_ONLY,		DATA_ANLG_YYMM,		0xdf,	ON,		&chk_dummy		},	// 7次高調波電流最大値：発生年月
	{0x0F37,	1,		R_ONLY,		DATA_ANLG_DDHH,		0xe0,	ON,		&chk_dummy		},	// 7次高調波電流最大値：発生日時
	{0x0F38,	1,		R_ONLY,		DATA_ANLG_MMSS,		0xe1,	ON,		&chk_dummy		},	// 7次高調波電流最大値：発生分秒
	{0x0F39,	1,		R_ONLY,		DATA_ANLG_YYMM,		0x92,	ON,		&chk_dummy		},	// 9次高調波電流最大値：発生年月
	{0x0F3A,	1,		R_ONLY,		DATA_ANLG_DDHH,		0x93,	ON,		&chk_dummy		},	// 9次高調波電流最大値：発生日時
	{0x0F3B,	1,		R_ONLY,		DATA_ANLG_MMSS,		0x94,	ON,		&chk_dummy		},	// 9次高調波電流最大値：発生分秒
	{0x0F3C,	1,		R_ONLY,		DATA_ANLG_YYMM,		0x96,	ON,		&chk_dummy		},	// 11次高調波電流最大値：発生年月
	{0x0F3D,	1,		R_ONLY,		DATA_ANLG_DDHH,		0x97,	ON,		&chk_dummy		},	// 11次高調波電流最大値：発生日時
	{0x0F3E,	1,		R_ONLY,		DATA_ANLG_MMSS,		0x98,	ON,		&chk_dummy		},	// 11次高調波電流最大値：発生分秒
	{0x0F3F,	1,		R_ONLY,		DATA_ANLG_YYMM,		0x9a,	ON,		&chk_dummy		},	// 13次高調波電流最大値：発生年月
	{0x0F40,	1,		R_ONLY,		DATA_ANLG_DDHH,		0x9b,	ON,		&chk_dummy		},	// 13次高調波電流最大値：発生日時
	{0x0F41,	1,		R_ONLY,		DATA_ANLG_MMSS,		0x9c,	ON,		&chk_dummy		},	// 13次高調波電流最大値：発生分秒
	{0x0F42,	1,		R_ONLY,		DATA_ANLG_YYMM,		0x9e,	ON,		&chk_dummy		},	// 15次高調波電流最大値：発生年月
	{0x0F43,	1,		R_ONLY,		DATA_ANLG_DDHH,		0x9f,	ON,		&chk_dummy		},	// 15次高調波電流最大値：発生日時
	{0x0F44,	1,		R_ONLY,		DATA_ANLG_MMSS,		0xa0,	ON,		&chk_dummy		},	// 15次高調波電流最大値：発生分秒
	{0x0F45,	1,		R_ONLY,		DATA_ANLG_YYMM,		0xa2,	ON,		&chk_dummy		},	// 17次高調波電流最大値：発生年月
	{0x0F46,	1,		R_ONLY,		DATA_ANLG_DDHH,		0xa3,	ON,		&chk_dummy		},	// 17次高調波電流最大値：発生日時
	{0x0F47,	1,		R_ONLY,		DATA_ANLG_MMSS,		0xa4,	ON,		&chk_dummy		},	// 17次高調波電流最大値：発生分秒
	{0x0F48,	1,		R_ONLY,		DATA_ANLG_YYMM,		0xa6,	ON,		&chk_dummy		},	// 19次高調波電流最大値：発生年月
	{0x0F49,	1,		R_ONLY,		DATA_ANLG_DDHH,		0xa7,	ON,		&chk_dummy		},	// 19次高調波電流最大値：発生日時
	{0x0F4A,	1,		R_ONLY,		DATA_ANLG_MMSS,		0xa8,	ON,		&chk_dummy		},	// 19次高調波電流最大値：発生分秒
	{0x0F4B,	1,		R_ONLY,		DATA_ANLG_YYMM,		0xbd,	ON,		&chk_dummy		},	// 総合高調波電流ﾃﾞﾏﾝﾄﾞ最大値：発生年月
	{0x0F4C,	1,		R_ONLY,		DATA_ANLG_DDHH,		0xbe,	ON,		&chk_dummy		},	// 総合高調波電流ﾃﾞﾏﾝﾄﾞ最大値：発生日時
	{0x0F4D,	1,		R_ONLY,		DATA_ANLG_MMSS,		0xbf,	ON,		&chk_dummy		},	// 総合高調波電流ﾃﾞﾏﾝﾄﾞ最大値：発生分秒
//◆1000ｈ
	{0x1000,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 総合高調波 相電圧 歪率 最大値
	{0x1001,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3次高調波 相電圧 歪率 最大値
	{0x1002,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 5次高調波 相電圧 歪率 最大値
	{0x1003,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 7次高調波 相電圧 歪率 最大値
	{0x1004,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 9次高調波 相電圧 歪率 最大値
	{0x1005,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 11次高調波 相電圧 歪率 最大値
	{0x1006,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 13次高調波 相電圧 歪率 最大値
	{0x1007,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 15次高調波 相電圧 歪率 最大値
	{0x1008,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 17次高調波 相電圧 歪率 最大値
	{0x1009,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 19次高調波 相電圧 歪率 最大値
//◆1100ｈ
	{0x1100,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 総合高調波 線間電圧 歪率 最大値
	{0x1101,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3次高調波 線間電圧 歪率 最大値
	{0x1102,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 5次高調波 線間電圧 歪率 最大値
	{0x1103,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 7次高調波 線間電圧 歪率 最大値
	{0x1104,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 9次高調波 線間電圧 歪率 最大値
	{0x1105,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 11次高調波 線間電圧 歪率 最大値
	{0x1106,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 13次高調波 線間電圧 歪率 最大値
	{0x1107,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 15次高調波 線間電圧 歪率 最大値
	{0x1108,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 17次高調波 線間電圧 歪率 最大値
	{0x1109,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 19次高調波 線間電圧 歪率 最大値
//◆1200ｈ
	{0x1200,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 総合高調波 電流 歪率 最大値
	{0x1201,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 3次高調波 電流 歪率 最大値
	{0x1202,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 5次高調波 電流 歪率 最大値
	{0x1203,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 7次高調波 電流 歪率 最大値
	{0x1204,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 9次高調波 電流 歪率 最大値
	{0x1205,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 11次高調波 電流 歪率 最大値
	{0x1206,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 13次高調波 電流 歪率 最大値
	{0x1207,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 15次高調波 電流 歪率 最大値
	{0x1208,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 17次高調波 電流 歪率 最大値
	{0x1209,	1,		R_ONLY,		DATA_NON,			0x00,	OFF,	&chk_dummy		},	// 19次高調波 電流 歪率 最大値
//◆1300ｈ
//@ [M013] 2013-03-04 変更 (渡辺) start
//	{0x1300,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xc2,	ON,		&chk_dummy		},	// 1相総合高調波電流デマンド値
//	{0x1301,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xc3,	ON,		&chk_dummy		},	// 2相総合高調波電流デマンド値
//	{0x1302,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xc4,	ON,		&chk_dummy		},	// 3相総合高調波電流デマンド値
//	{0x1303,	1,		R_ONLY,		DATA_ANLG_2BYTE,	0xc5,	ON,		&chk_dummy		}	// N相総合高調波電流デマンド値
	{0x1300,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xc2,	ON,		&chk_dummy		},	// 1相総合高調波電流デマンド値
	{0x1301,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xc3,	ON,		&chk_dummy		},	// 2相総合高調波電流デマンド値
	{0x1302,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xc4,	ON,		&chk_dummy		},	// 3相総合高調波電流デマンド値
	{0x1303,	1,		R_ONLY,		DATA_ANLG_2BYTE_MUL,	0xc5,	ON,		&chk_dummy		}	// N相総合高調波電流デマンド値
//@ [M013] 2013-03-04 変更 (渡辺) end
};

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Modbus通信プログラム										
  ﾓｼﾞｭｰﾙ番号	: <1.1>														
  機能 			: Modbus通信を行う											
  呼出			: void 	modbus(void)										
  引数			: なし														
  戻り値		: なし														
  備考			: 															
 ****************************************************************************/
void modbus(void)
{
	/// 【Modbus通信情報エラー未発生】
	if (ModbusErrorStat.inf.byte == 0x00)
	{
		modbus_manage();		//// Modbus通信管理	<1.1.1>
		modbus_tx();			//// Modbus送信処理	<1.1.2>
		modbus_rx();			//// Modbus受信処理	<1.1.3>
	}
	modbus_led_cntrol();	/// LED制御処理	<1.1.4>
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Modbus通信管理											
  ﾓｼﾞｭｰﾙ番号	: <1.1.1>													
  機能 			: Modbsu通信を管理する										
  呼出			: void modbus_manage(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: 															
 ****************************************************************************/
void modbus_manage(void)
{
	/// 【Modbus通信処理データの状態】
	switch (modbus_com_data.stat)
	{
		case MODBUS_PROC_MODBUS_READ:	//// 【レジスタ読込み処理】
		case MODBUS_PROC_MODBUS_CHECK:	//// 【書込みデータ範囲チェック】
		case MODBUS_PROC_MODBUS_WRITE:	//// 【レジスタ書込み処理】
		case MODBUS_PROC_MODBUS_SET:	//// 【Modbus送信フレーム格納】
			///// 【受信クエリー処理中に新たにクエリー受信】
			if (bufModbusRx.flg == ON)
			{
				////// 受信クリエーは、前回と同じかチェックする
				////// 【新しく受信したクエリーが別のクエリーの場合】
				if (memcmp(bufModbusRx.frame, frame_bk.frame, bufModbusRx.len) != 0)
				{
					/////// 現在の処理を破棄する
					modbus_com_data.stat = MODBUS_PROC_IDLE;
					/////// return
					return;
				}
				////// 【新しく受信したクエリーが同じクエリーの場合】
				else
				{
					/////// 新しく受信したクエリーを無視して処理を続行
					bufModbusRx.flg = OFF;
				}
			}
			break;

		default:							//// 【その他】
			///// 無処理
			break;
	}

	/// 【Modbus通信処理データの状態】
	switch (modbus_com_data.stat)
	{
		case MODBUS_PROC_IDLE:			//// 【アイドル】
			///// Modbus受信フレームが格納されていれば受信フレーム解析処理を行う
			///// 【Modbus受信バッファ受信フラグがON】
			if (bufModbusRx.flg == ON)
			{
				////// Modbus受信バッファ受信フラグクリア
				bufModbusRx.flg = OFF;

				////// Modbus受信フレームに対応する処理を行う
				////// 受信フレーム解析処理	<1.1.1.1>
				modbus_com_data.stat = analysis();
			}
			break;

		case MODBUS_PROC_MODBUS_READ:	//// 【レジスタ読込み処理】
			///// Modbusモニタフレームリプライ作成	<1.1.1.2>
			modbus_com_data.stat = make_mon_reply();
			break;

		case MODBUS_PROC_MODBUS_CHECK:	//// 【書込みデータ範囲チェック】
			///// 書込みデータ範囲チェック	<1.1.1.3>
			modbus_com_data.stat = chk_setdata();
			break;
			
		case MODBUS_PROC_MODBUS_WRITE:	//// 【レジスタ書込み処理】
			///// データセット処理	<1.1.1.4>
			modbus_com_data.stat = set_data();
			break;

		case MODBUS_PROC_MODBUS_SET:	//// 【Modbus送信フレーム格納】
			///// Modbus通信バッファが未使用であることを確認する
			///// 【送信状態がアイドル】
			if (bufModbusTx.stat == MODBUS_COM_STAT_IDLE)
			{
				////// Modbus送信バッファにModbus送信データを格納
				memcpy(bufModbusTx.tx_frame, modbus_com_data.modbus_tx.tx_frame, modbus_com_data.modbus_tx.len - 2);
				bufModbusTx.len = modbus_com_data.modbus_tx.len;

				////// Modbus通信バッファ(通信状態)に送信要求セット
				bufModbusTx.stat = MODBUS_COM_STAT_NO_REPLY;
				
				////// Modbus送信終了待ちとする
				modbus_com_data.stat = MODBUS_PROC_MODBUS_TX;
			}
			break;

		case MODBUS_PROC_MODBUS_TX:		//// 【Modbus送信終了待ち】
		default:						//// 【その他】
			///// Modbus通信が終了するまで待つ
			///// 【送信状態が通信終了】
			if (bufModbusTx.stat == MODBUS_COM_STAT_END)
			{
				////// Modbus通信バッファを未使用にする
				bufModbusTx.stat = MODBUS_COM_STAT_IDLE;
				
				////// アイドルに戻る
				modbus_com_data.stat = MODBUS_PROC_IDLE;
			}
			break;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Modbus受信フレーム解析									
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.1>													
  機能 			: Modbus受信したフレームを解析する							
  呼出			: int analysis(void)										
  引数			: なし														
  戻り値		: 処理状態													
  				: 	MODBUS_PROC_IDLE			アイドル					
  				: 	MODBUS_PROC_MODBUS_READ		レジスタ読込み処理			
  				: 	MODBUS_PROC_MODBUS_CHECK:	書込みデータ範囲チェック	
  				: 	MODBUS_PROC_MODBUS_SET		Modbus送信フレーム格納		
  備考			: 															
 ****************************************************************************/
int analysis(void)
{
	int				ret;			/// ローカルデータ：戻り値
	MODBUS_BASE		*rx_frame;		/// ローカルデータ：Modbus受信フレームのポインタ

	/// Modbusエラー情報(Modbus通信エラー(イリーガル異常､アドレス異常､データ異常))を正常とする
	ModbusErrorStat.com.bit.b3 = OFF;
	ModbusErrorStat.com.bit.b4 = OFF;
	ModbusErrorStat.com.bit.b5 = OFF;
	/// Modbusエラー情報(Modbus通信エラー(スレーブBusy))を正常とする
	ModbusErrorStat.com.bit.b6 = OFF;

	/// Modbus受信フレーム保存
	memcpy((uchar *)&frame_bk, (uchar *)&bufModbusRx, sizeof(frame_bk));

	/// Modbus受信フレームのポインタセット
	rx_frame = (MODBUS_BASE *)frame_bk.frame;

	/// レジスタ読込み/レジスタ一括書込み時、スレーブビジーの判定を行う
	/// 【ファンクションチェック】
	switch (rx_frame->function)
	{
		case MODBUS_FUNC_READ:		//// 【レジスタ読込み】
		case MODBUS_FUNC_WRITE_ALL:	//// 【レジスタ一括書込み】
			///// 【マスタ種別≠MDU or 内部通信初期化=未完了 or 内部通信異常の場合】
			if ((sysinf.mas_type != ENUM_MDU)
			 || (sysinf.in_com_ini == OFF)
			  || (sysinf.intcom_err == ON))
			{
				////// スレーブビジーをリプライする
				////// スレーブビジーレスポンス作成
				ret = make_reply_err(MODBUS_SLAVE_BUSY);		////// エラーリプライフレーム作成 <A.2>
				////// return (ret)
				return ret;
			}
			break;

		default:					//// 【その他】
			///// 無処理
			break;
	}
	
	/// 【ファンクションチェック】
	switch (rx_frame->function)
	{
		case MODBUS_FUNC_READ:		//// 【レジスタ読込み】
			///// 【ブロードキャストの場合】
			if (rx_frame->address == 0)
			{
				////// ブロードキャストの場合処理を行わない
				ret = MODBUS_PROC_IDLE;
			}
			///// 【ブロードキャスト以外の場合】
			else
			{
				////// レジスタ読込み処理	<1.1.1.1.1>
				ret = register_read();
			}
			break;
			
		case MODBUS_FUNC_WRITE_ALL:	//// 【レジスタ一括書込み】
			///// レジスタ書込み処理	<1.1.1.1.2>
			ret = register_write_all();
			break;
			
		case MODBUS_FUNC_TEST:		//// 【診断】
			///// クエリーデータをそのままレスポンスする
			///// 【ブロードキャストの場合】
			if (rx_frame->address == 0)
			{
				////// ブロードキャストの場合処理を行わない
				ret = MODBUS_PROC_IDLE;
			}
			///// 【ブロードキャスト以外の場合】
			else
			{
				////// 送信電文作成
				////// 【正常】
				if ((rx_frame->start_address[0] == 0x00) && (rx_frame->start_address[1] == 0x00))
				{
					memcpy(modbus_com_data.modbus_tx.tx_frame, frame_bk.frame, frame_bk.len);
					modbus_com_data.modbus_tx.len = sizeof(MODBUS_BASE);

					/////// Modbus送信フレーム格納
					ret = MODBUS_PROC_MODBUS_SET;
				}
				////// 【異常】
				else
				{
					/////// イリーガルファンクションレスポンス作成
					ret = make_reply_err(MODBUS_ERR_ILLEGAL);		// エラーリプライフレーム作成 <A.2>
				}
			}
			break;
			
		default:					//// 【非対応ファンクション】
			///// イリーガルファンクションレスポンス作成
			ret = make_reply_err(MODBUS_ERR_ILLEGAL);		///// エラーリプライフレーム作成 <A.2>
			break;
	}
	/// return (ret)
	return ret;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: レジスタ読込み処理										
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.1.1>												
  機能 			: 指定したレジスタから指定したレジスタ数分読み込む			
  呼出			: int	register_read(void)									
  引数			: なし														
  戻り値		: 処理状態													
  				: 	MODBUS_PROC_IDLE			アイドル					
  				: 	MODBUS_PROC_MODBUS_READ		レジスタ読込み処理			
  				: 	MODBUS_PROC_MODBUS_SET		Modbus送信フレーム格納		
  備考			: なし														
 ****************************************************************************/
int register_read(void)
{
	ushort					start_address;	/// ローカルデータ：スタートアドレス
	ushort					register_num;	/// ローカルデータ：レジスタ数
	ushort					offset;			/// ローカルデータ：送信データの格納位置
	int						index;			/// ローカルデータ：インデックス番号
	int						ret;			/// ローカルデータ：戻り値
	const REG_ADR_CHG_TBL	*adr_tbl;		/// ローカルデータ：レジスタアドレス変換テーブル
	MODBUS_BASE				*modbus_rd_rx;	/// ローカルデータ：Modbus読込み受信フレームクエリーデータ
	MODBUS_READ_REPLY		*modbus_rd_tx;	/// ローカルデータ：Modbus読込みクエリーリプライフレームのポインタ

	/// Modbus受信フレームセット
	modbus_rd_rx = (MODBUS_BASE *)frame_bk.frame;

	/// レジスタ数
	register_num = byte2_swap(modbus_rd_rx->register_num);		/// 2バイトSWAP <A.3>

	/// 【レジスタ数が0又は125超過】
	if ((register_num > READ_WORD_MAX) || (register_num == 0))
	{
		//// レジスタ数異常
		ret = make_reply_err(MODBUS_ERR_RG_ADRESS);		//// エラーリプライフレーム作成 <A.2>
		//// return (ret)
		return ret;
	}

	/// スタートアドレス
	start_address = byte2_swap(modbus_rd_rx->start_address);		/// 2バイトSWAP <A.3>

	/// 【スタートアドレスが20Fh(日時)又は210h(分秒)からの場合】
	if ((start_address == REG_ADR_DH) || (start_address == REG_ADR_MS))
	{
		//// アドレスエラー
		ret = make_reply_err(MODBUS_ERR_RG_ADRESS);		//// エラーリプライフレーム作成 <A.2>
		//// return (ret)
		return ret;
	}

	/// 送信用バッファにリプライフレームのベース部分を作成
	modbus_rd_tx = (MODBUS_READ_REPLY *)modbus_com_data.modbus_tx.tx_frame;
	memset(modbus_rd_tx->data, 0, register_num * 2);
	modbus_rd_tx->address = modbus_rd_rx->address;				/// アドレス
	modbus_rd_tx->function = modbus_rd_rx->function;			/// ファンクション
	modbus_rd_tx->byte = register_num * 2;						/// バイト数
	modbus_com_data.modbus_tx.len = (register_num * 2) + 5;		/// 電文長

	modbus_buff.num = 0;				/// 送信データ数カウンタクリア
	modbus_buff.rx_p = 0;				/// 送信ポインタクリア

	/// 何番目のデータか示すデータ初期化
	offset = 0;

	/// 受信データを解析する
	/// Loop 1 start
	for (;;)
	{
		//// スタートアドレスがモニタデータに格納されているか検索
		index = register_read_buff(start_address);			//// レジスタアドレス変換テーブル検索 <A.1>
		//// 【アドレスエラーの場合】
		if (index == -1)
		{
			ret = make_reply_err(MODBUS_ERR_RG_ADRESS);		///// エラーリプライフレーム作成 <A.2>
			///// return (ret)
			return ret;
		}

		//// レジスタ変換アドレス変換テーブルポインタセット
		adr_tbl = &RegAdrChgTbl[index];

		//// 【サポート有】
		if (adr_tbl->support == ON)
		{
			///// ファンクション解析処理データを更新する
			modbus_buff.buff[modbus_buff.num].index_no = index;		///// レジスタアドレス変換テーブルインデックスセット
			modbus_buff.buff[modbus_buff.num].offset = offset;		///// 送信データの格納位置セット
			modbus_buff.num++;										///// データ格納数更新
		}

		//// 送信データの格納位置更新
		offset += adr_tbl->word * 2;

		//// 【レジスタ数 > データワード数の場合】
		if (register_num > adr_tbl->word)
		{
			start_address += adr_tbl->word;			///// スタートアドレスにデータワード数を加算
			register_num -= adr_tbl->word;			///// レジスタ数からデータワード数を減算
		}
		//// 【レジスタ数 ≦ データワード数の場合】
		else
		{
			///// 【レジスタ数 < データワード数の場合】
			if (register_num < adr_tbl->word)
			{
				////// アドレスエラー
				ret = make_reply_err(MODBUS_ERR_RG_ADRESS);		////// エラーリプライフレーム作成 <A.2>
				////// return (ret)
				return ret;
			}
			///// 【最後のレジスタアドレスが20Eh(年月)又は20Fh(日時)の場合】
			if ((adr_tbl->reg_adr == REG_ADR_YM) || (adr_tbl->reg_adr == REG_ADR_DH))
			{
				////// アドレスエラー
				ret = make_reply_err(MODBUS_ERR_RG_ADRESS);		////// エラーリプライフレーム作成 <A.2>
				////// return (ret)
				return ret;
			}
			///// レジスタ数 = データワード数の場合
			break;
		}
	/// Loop 1 end
	}
	/// 【データ格納数＝0の場合】
	if (modbus_buff.num == 0)
	{
		//// レジスタ読込み処理は行わないためModbus送信フレーム格納へ移行する
		//// return (MODBUS_PROC_MODBUS_SET)
		return MODBUS_PROC_MODBUS_SET;
	}
	/// 【データ格納数≠0の場合】
	else
	{
		//// レジスタ読込み処理へ移行する
		//// return (MODBUS_PROC_MODBUS_READ)
		return MODBUS_PROC_MODBUS_READ;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: レジスタ一括書込み処理									
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.1.2>												
  機能 			: Modbusのクエリーデータの設定処理を行う					
  呼出			: int	register_write_all(void)							
  引数			: なし														
  戻り値		: 処理状態													
  				: 	MODBUS_PROC_IDLE			アイドル					
  				: 	MODBUS_PROC_MODBUS_WRITE	レジスタ書込み処理			
  				: 	MODBUS_PROC_MODBUS_SET		Modbus送信フレーム格納		
  備考			: なし														
 ****************************************************************************/
int register_write_all(void)
{
	ushort					start_address;	/// ローカルデータ：スタートアドレス
	ushort					register_num;	/// ローカルデータ：レジスタ数
	ushort					offset;			/// ローカルデータ：設定データのオフセット
	int						index;			/// ローカルデータ：インデックス
	int						ret;			/// ローカルデータ：戻り値
	const REG_ADR_CHG_TBL	*adr_tbl;		/// ローカルデータ：レジスタアドレス変換テーブル
	MODBUS_WR_BASE			*modbus_wr_rx;	/// ローカルデータ：Modbusレジスタ一括書込みファンクション受信フレームクエリーデータ
	MODBUS_WRITE_REPLY		*modbus_wr_tx;	/// ローカルデータ：Modbus一括書込みクエリーリプライフレームのポインタ

	/// Modbus受信フレームセット
	modbus_wr_rx = (MODBUS_WR_BASE *)frame_bk.frame;

	/// レジスタ数取得
	register_num = byte2_swap(modbus_wr_rx->register_num);		/// 2バイトSWAP <A.3>

	/// 【レジスタ数が0又は123超過】
	if ((register_num > WRITE_WORD_MAX) || (register_num == 0))
	{
		//// レジスタ数異常
		ret = make_reply_err(MODBUS_ERR_RG_ADRESS);		///// エラーリプライフレーム作成 <A.2>
		//// return (ret)
		return ret;
	}

	/// 【バイト数が246超過】
	if (modbus_wr_rx->byte > WRITE_BYTE_MAX)
	{
		//// バイト数異常
		ret = make_reply_err(MODBUS_ERR_RG_ADRESS);		//// エラーリプライフレーム作成 <A.2>
		//// return (ret)
		return ret;
	}

	/// 【レジスタ数×2とバイト数が異なる】
	if ((register_num << 1) != (int)modbus_wr_rx->byte)
	{
		//// データ異常
		ret = make_reply_err(MODBUS_DATA_ERR);		//// エラーリプライフレーム作成 <A.2>
		//// return (ret)
		return ret;
	}
	/// スタートアドレス取得
	start_address = byte2_swap(modbus_wr_rx->start_address);		/// 2バイトSWAP <A.3>

	/// 【スタートアドレスが20Fh(日時)又は210h(分秒)からの場合】
	if ((start_address == REG_ADR_DH) || (start_address == REG_ADR_MS))
	{
		//// アドレスエラー
		ret = make_reply_err(MODBUS_ERR_RG_ADRESS);		//// エラーリプライフレーム作成 <A.2>
		//// return (ret)
		return ret;
	}

	/// レジスタ一括書込みファンクション解析データバッファ初期化
	modbus_buff.num = 0;				/// データバッファ格納数クリア
	modbus_buff.rx_p = 0;				/// データバッファ送信位置
	
	/// 電文データオフセットクリア
	offset = 0;

	/// 受信データを解析する
	/// Loop 1 start
	for (;;)
	{
		//// スタートアドレスがモニタデータに格納されているか検索
		index = register_read_buff(start_address);						//// レジスタアドレス変換テーブル検索 <A.1>
		//// 【アドレスエラーの場合】
		if (index == -1)
		{
			ret = make_reply_err(MODBUS_ERR_RG_ADRESS);		///// エラーリプライフレーム作成 <A.2>
			///// return (ret)
			return ret;
		}

		//// レジスタ変換アドレス変換テーブルポインタセット
		adr_tbl = &RegAdrChgTbl[index];

		//// 【レジスタ変換テーブル(リード／ライト)がリードオンリー】
		if (adr_tbl->read_write == R_ONLY)
		{
			///// アドレスエラー
			ret = make_reply_err(MODBUS_ERR_RG_ADRESS);		///// エラーリプライフレーム作成 <A.2>
			///// return (ret)
			return ret;
		}

		//// 【サポート有】
		if (adr_tbl->support == ON)
		{
			///// ファンクション解析処理データを更新する
			modbus_buff.buff[modbus_buff.num].index_no = index;		///// レジスタアドレス変換テーブルインデックス
			modbus_buff.buff[modbus_buff.num].offset = offset;		///// データオフセット
			modbus_buff.num++;										///// データ格納数更新
		}
		
		//// 設定データのオフセット更新
		offset += (adr_tbl->word * 2);

		//// 【レジスタ数 > データワード数】
		if (register_num > adr_tbl->word)
		{
			start_address += adr_tbl->word;	///// スタートアドレスにデータワード数を加算
			register_num -= adr_tbl->word;	///// レジスタ数からデータワード数を減算
		}
		//// 【レジスタ数 ≦ データワード数】
		else
		{
			///// 【レジスタ数 < データワード数の場合】
			if (register_num < adr_tbl->word)
			{
				////// アドレスエラー
				ret = make_reply_err(MODBUS_ERR_RG_ADRESS);		////// エラーリプライフレーム作成 <A.2>
				////// return (ret)
				return ret;
			}
			///// 【最後のレジスタアドレスが20Eh(年月)又は20Fh(日時)の場合】
			if ((adr_tbl->reg_adr == REG_ADR_YM) || (adr_tbl->reg_adr == REG_ADR_DH))
			{
				////// アドレスエラー
				ret = make_reply_err(MODBUS_ERR_RG_ADRESS);		////// エラーリプライフレーム作成 <A.2>
				////// return (ret)
				return ret;
			}
			///// レジスタ数 = データワード数の場合
			break;
		}
	/// Loop 1 end
	}

	/// 送信用バッファに応答電文を作成
	modbus_wr_tx = (MODBUS_WRITE_REPLY *)modbus_com_data.modbus_tx.tx_frame;
	modbus_wr_tx->address = modbus_wr_rx->address;						/// アドレス
	modbus_wr_tx->function = modbus_wr_rx->function;					/// ファンクション
	modbus_wr_tx->start_address[0] = modbus_wr_rx->start_address[0];	/// スタートアドレス
	modbus_wr_tx->start_address[1] = modbus_wr_rx->start_address[1];	
	modbus_wr_tx->register_num[0] = modbus_wr_rx->register_num[0];		/// レジスタ数
	modbus_wr_tx->register_num[1] = modbus_wr_rx->register_num[1];		
	modbus_com_data.modbus_tx.len =  sizeof(MODBUS_WRITE_REPLY);		/// 電文長

	/// 【データ格納数＝0の場合】
	if (modbus_buff.num == 0)
	{
		//// 書込み処理は行わない
		//// 【受信フレームのアドレス＝0の場合】
		if (modbus_wr_rx->address == 0)
		{
			///// ブロードキャストのためリプライを返さない
			///// return (MODBUS_PROC_IDLE)
			return MODBUS_PROC_IDLE;
		}
		//// 【受信フレームのアドレス≠0の場合】
		else
		{
			///// Modbus送信フレーム格納へ移行する
			///// return (MODBUS_PROC_MODBUS_SET)
			return MODBUS_PROC_MODBUS_SET;
		}
	}
	/// 【データ格納数≠0の場合】
	else
	{
		//// 書込みデータ範囲チェックへ移行する
		//// return (MODBUS_PROC_MODBUS_CHECK)
		return MODBUS_PROC_MODBUS_CHECK;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Modbusモニタフレームリプライ作成							
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.2>													
  機能 			: Modbusモニタフレームのリプライフレームを作成する			
  				: データモニタリプライフレーム受信の処理を行う				
  呼出			: int make_mon_reply(void)									
  引数			: なし														
  戻り値		: 処理状態													
  				: 	MODBUS_PROC_IDLE			アイドル					
  				: 	MODBUS_PROC_MODBUS_READ		レジスタ読込み処理			
  				: 	MODBUS_PROC_MODBUS_SET		Modbus送信フレーム格納		
  備考			: 															
 ****************************************************************************/
int make_mon_reply(void)
{
	int						i;				/// ローカルデータ：カウンタ
	int						ret;			/// ローカルデータ：戻り値
	MODBUS_READ_REPLY		*modbus_rd_tx;	/// ローカルデータ：Modbus送信フレーム
	const REG_ADR_CHG_TBL	*addr_tbl;		/// ローカルデータ：レジスタアドレス変換テーブル
	MODBUS_ANL_BUF			*anl_rd;		/// ローカルデータ：Modbus読込みファンクション解析データ格納テーブルのポインタ

	/// Modbus送信フレームセット
	modbus_rd_tx = (MODBUS_READ_REPLY *)&modbus_com_data.modbus_tx.tx_frame;

	/// 1回のメインループで最大10個分のデータを処理する
	/// Loop 1 start
	for (i = 0; i < 10; i++)
	{
		//// Modbus読込みファンクション解析データ格納テーブルのポインタセット
		anl_rd = &modbus_buff.buff[modbus_buff.rx_p];

		//// レジスタアドレス変換テーブル取得
		addr_tbl = &RegAdrChgTbl[anl_rd->index_no];

		//// 戻り値初期化
		ret = OK;

		//// データパターンに対応する処理を行う
		//// 【データパターン】
		switch (addr_tbl->pattern)
		{
			case DATA_16BIT_MON:	///// 【16ビットモニタ】
				ret = make_mon_16bit(&modbus_rd_tx->data[anl_rd->offset]);						////// Modbusモニタフレームリプライ作成(16ビットモニタ)	<1.1.1.2.1>
				break;

			case DATA_ANLG_2BYTE:	///// 【アナログデータ(2バイト)】
				ret = make_mon_analog(addr_tbl->ch, &modbus_rd_tx->data[anl_rd->offset]);		////// Modbusモニタフレームリプライ作成(アナログデータ(2バイト))	<1.1.1.2.2>
				break;

//@ [M013] 2019-03-04 追加 (渡辺) start
			case DATA_ANLG_2BYTE_MUL:	///// 【アナログデータ(2バイト)乗率変換】
				ret = make_mon_analog_mul(addr_tbl->ch, &modbus_rd_tx->data[anl_rd->offset]);	////// Modbusモニタフレームリプライ作成(アナログデータ(2バイト)乗率変換)	<1.1.1.2.2.1>
				break;

			case DATA_ANLG_2BYTE_RATE_RM:	///// 【アナログデータ(2バイト)乗率除去】
				ret = make_mon_analog_rate_rm(addr_tbl->ch, &modbus_rd_tx->data[anl_rd->offset]);	////// Modbusモニタフレームリプライ作成(アナログデータ(2バイト)乗率除去)	<1.1.1.2.2.2>
				break;
//@ [M013] 2019-03-04 追加 (渡辺) end

			case DATA_ANLG_UPSET:	///// 【アナログデータ(上限値設定)】
				ret = make_mon_analog_upset(addr_tbl->ch, &modbus_rd_tx->data[anl_rd->offset]);	////// Modbusモニタフレームリプライ作成(アナログデータ(上限値設定))	<1.1.1.2.3>
				break;

			case DATA_ANLG_DWSET:	///// 【アナログデータ(下限値設定)】
				ret = make_mon_analog_dwset(addr_tbl->ch, &modbus_rd_tx->data[anl_rd->offset]);	////// Modbusモニタフレームリプライ作成(アナログデータ(下限値設定))	<1.1.1.2.4>
				break;

			case DATA_PLS_2BYTE:	///// 【パルスデータ(2バイト)】
				ret = make_mon_pulse_2byte(addr_tbl->reg_adr, addr_tbl->ch, &modbus_rd_tx->data[anl_rd->offset]);	////// Modbusモニタフレームリプライ作成(パルスデータ(2バイト))	<1.1.1.2.5>
				break;

			case DATA_PLS_4BYTE:	///// 【パルスデータ(4バイト)】
				ret = make_mon_pulse_4byte(addr_tbl->ch, &modbus_rd_tx->data[anl_rd->offset]);	////// Modbusモニタフレームリプライ作成(パルスデータ(4バイト))	<1.1.1.2.6>
				break;

			case DATA_DATE_YYMM:	///// 【日時データ(年月)】
				ret = make_mon_date(addr_tbl->ch, &modbus_rd_tx->data[anl_rd->offset]);			////// Modbusモニタフレームリプライ作成(年月日時分秒)	<1.1.1.2.7>
				break;

			case DATA_PLS_YYMM:		///// 【日時データ(パルスデータ)(年月)】
				ret = make_mon_pls_yymm(addr_tbl->ch, &modbus_rd_tx->data[anl_rd->offset]);		////// Modbusモニタフレームリプライ作成(パルス(年月))	<1.1.1.2.8>
				break;

			case DATA_PLS_DDHH:		///// 【日時データ(パルスデータ)(日時)】
				ret = make_mon_pls_ddhh(addr_tbl->ch, &modbus_rd_tx->data[anl_rd->offset]);		////// Modbusモニタフレームリプライ作成(パルス(日時))	<1.1.1.2.9>
				break;

			case DATA_PLS_MMSS:		///// 【日時データ(パルスデータ)(分秒)】
				ret = make_mon_pls_mmss(addr_tbl->ch, &modbus_rd_tx->data[anl_rd->offset]);		////// Modbusモニタフレームリプライ作成(パルス(分秒))	<1.1.1.2.10>
				break;

			case DATA_ANLG_YYMM:	///// 【日時データ(アナログデータ)(年月)】
				ret = make_mon_anlg_yymm(addr_tbl->ch, &modbus_rd_tx->data[anl_rd->offset]);	////// Modbusモニタフレームリプライ作成(アナログ(年月))	<1.1.1.2.11>
				break;

			case DATA_ANLG_DDHH:	///// 【日時データ(アナログデータ)(日時)】
				ret = make_mon_anlg_ddhh(addr_tbl->ch, &modbus_rd_tx->data[anl_rd->offset]);	////// Modbusモニタフレームリプライ作成(アナログ(日時))	<1.1.1.2.12>
				break;

			case DATA_ANLG_MMSS:	///// 【日時データ(アナログデータ)(分秒)】
				ret = make_mon_anlg_mmss(addr_tbl->ch, &modbus_rd_tx->data[anl_rd->offset]);	////// Modbusモニタフレームリプライ作成(アナログ(分秒))	<1.1.1.2.13>
				break;

			case DATA_FW_VERSION:	///// 【F/Wバージョン】
				ret = make_mon_fw_version(&modbus_rd_tx->data[anl_rd->offset]);					////// Modbusモニタフレームリプライ作成(F/Wバージョン)	<1.1.1.2.14>
				break;
//@ [K022] 2018-06-29 変更 (三並）start
			case DATA_FW_VERSION2_1:	///// 【F/Wバージョン：メジャー】
				////// 応答電文作成
				modbus_rd_tx->data[anl_rd->offset]		= 0;
				modbus_rd_tx->data[anl_rd->offset+1]	= ((FWVerTbl[0]-'0')*10)+(FWVerTbl[1]-'0');
				ret = OK;
				break;

			case DATA_FW_VERSION2_2:	///// 【F/Wバージョン：マイナー】
				////// 応答電文作成
				modbus_rd_tx->data[anl_rd->offset]		= 0;
				modbus_rd_tx->data[anl_rd->offset+1]	= ((FWVerTbl[3]-'0')*10)+(FWVerTbl[4]-'0');
				ret = OK;
				break;

			case DATA_FW_VERSION2_3:	///// 【F/Wバージョン：リビジョン】
				////// 応答電文作成
				modbus_rd_tx->data[anl_rd->offset]		= 0;
				modbus_rd_tx->data[anl_rd->offset+1]	= ((FWVerTbl[6]-'0')*10)+(FWVerTbl[7]-'0');
				ret = OK;
				break;
//@ [K022] 2018-06-29 変更 (三並）end
//@ [P001] 2020-02-19 追加 (大久保) start
			case DATA_MODEL_CODE:		///// 【機種コード(MODBUS)】
				////// 応答電文作成
				modbus_rd_tx->data[anl_rd->offset]		= model_code[0];
				modbus_rd_tx->data[anl_rd->offset+1]	= model_code[1];
				ret = OK;
				break;
//@ [P001] 2020-02-19 追加 (大久保) end
			default:				///// 【その他】
				////// 無処理
				break;
		}

		//// 【異常時】
		if (ret != OK)
		{
			///// エラーリプライフレームを作成する
			ret = make_reply_err(ret);		///// エラーリプライフレーム作成 <A.2>
			///// return (ret)
			return ret;
		}

		modbus_buff.rx_p++;
		//// 【リプライフレーム作成終了】
		if (modbus_buff.rx_p >= modbus_buff.num)
		{
			///// Modbus送信フレーム格納へ移行する
			///// return (MODBUS_PROC_MODBUS_SET)
			return MODBUS_PROC_MODBUS_SET;
		}
	/// Loop 1 end
	}
	/// return (MODBUS_PROC_MODBUS_READ)
	return MODBUS_PROC_MODBUS_READ;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Modbusモニタフレームリプライ作成(16ビットモニタ)			
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.2.1>												
  機能 			: Modbusモニタフレームのリプライフレーム(16ビットモニタ)を	
  				: 作成する													
  呼出			: int make_mon_16bit(uchar *tx_frame)						
  引数			: tx_frame	送信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK		正常											
  備考			: 															
 ****************************************************************************/
int make_mon_16bit(
uchar *tx_frame				// 送信フレームのポインタ
)
{
	uchar		bit16_mon[2];		/// ローカルデータ：16ビットモニタデータ
	
	/// 16ビットモニタデータクリア
	bit16_mon[0] = 0x00;
	bit16_mon[1] = 0x00;

	/// 【AX(ON/OFF状態)】
	if ((alarm_inf.alarm3 & ALARM_AX) != 0x0000)
	{
		bit16_mon[0] |= 0x01;
	}

	/// 【AL(遮断状態)】
	if ((alarm_inf.alarm3 & ALARM_AL) != 0x0000)
	{
		bit16_mon[0] |= 0x02;
	}

	/// 【PAL1(プレアラーム1)】
	if ((alarm_inf.alarm1 & ALARM_PAL1) != 0x0000)
	{
		bit16_mon[0] |= 0x04;
	}

	/// 【EPAL(漏電プレアラーム)】
	if ((alarm_inf.alarm1 & ALARM_EPAL) != 0x0000)
	{
		bit16_mon[0] |= 0x08;
	}

	/// 【ECA(漏電アラーム)】
	if ((alarm_inf.alarm1 & ALARM_ECA) != 0x0000)
	{
		bit16_mon[0] |= 0x10;
	}

	/// 【EAL(漏電遮断)】
	if ((trip_inf.trip_on_off == ON)
	 && (trip_inf.fault == FACT_ER))
	{
		bit16_mon[0] |= 0x20;
	}

	/// 【LTD(過電流遮断)】
	if ((trip_inf.trip_on_off == ON)
	 && (trip_inf.fault == FACT_LTD))
	{
		bit16_mon[0] |= 0x40;
	}

	/// 【STD/INST(短絡遮断)】
	if ((trip_inf.trip_on_off == ON)
	 && ((trip_inf.fault == FACT_INST) || (trip_inf.fault == FACT_STD)))
	{
		bit16_mon[0] |= 0x80;
	}

	/// 【電流デマンド下限警報】
	if ((alarm_inf.alarm3 & ALARM_IDM_LOWER) != 0x0000)
	{
		bit16_mon[1] |= 0x01;
	}

	/// 【電流デマンド上限警報】
	if ((alarm_inf.alarm3 & ALARM_IDM_UPPER) != 0x0000)
	{
		bit16_mon[1] |= 0x02;
	}

	/// 【電流デマンドアラーム】
	if ((alarm_inf.alarm1 & ALARM_I_DEMAND) != 0x0000)
	{
		bit16_mon[1] |= 0x04;
	}

	/// 【電流不平衡アラーム】
	if ((alarm_inf.alarm1 & ALARM_I_NOT_BALANCE) != 0x0000)
	{
		bit16_mon[1] |= 0x08;
	}

	/// 【OVER(過電流警報)】
	if ((alarm_inf.alarm1 & ALARM_OVER) != 0x0000)
	{
		bit16_mon[1] |= 0x10;
	}

	/// 【電流欠相アラーム】
	if ((alarm_inf.alarm1 & ALARM_I_CUT) != 0x0000)
	{
		bit16_mon[1] |= 0x20;
	}

	/// 【欠相トリップ】
	if ((trip_inf.trip_on_off == ON)
	 && (trip_inf.fault == FACT_OPPH))
	{
		bit16_mon[1] |= 0x40;
	}

	/// 【PAL2(プレアラーム2)】
	if ((alarm_inf.alarm1 & ALARM_PAL2) != 0x0000)
	{
		bit16_mon[1] |= 0x80;
	}

	/// 応答電文作成
	*(tx_frame + 0) = bit16_mon[1];
	*(tx_frame + 1) = bit16_mon[0];
	/// return (OK)
	return OK;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Modbusモニタフレームリプライ作成(アナログ(2バイト))		
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.2.2>												
  機能 			: Modbusモニタフレームのリプライフレーム(アナログ(2バイト))	
  				: を作成する												
  呼出			: int make_mon_analog(uchar ch, uchar *tx_frame)			
  引数			: ch		チャンネル										
  				: tx_frame	送信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK 					正常								
  備考			: 															
 ****************************************************************************/
int make_mon_analog(
uchar ch,					// チャンネル
uchar *tx_frame				// 送信フレームのポインタ
)
{
	uchar		bnet_frame[BNET_LEN_MAX];	/// ローカルデータ：B/NETフレーム

	/// B/NET電文を作成し、bnet.cのアナログモニタ処理を実行させ､B/NETリプライフレームを作成
	bnet_frame[D3] = ch;
	InAnalogMoni(bnet_frame);			/// アナログモニタ処理(bnet.cの関数)	<B.3>

	/// 【正常時】
	if (normal_proc_data.bnet_tx[CC] != BNET_CC_ERR)
	{
		//// 応答電文作成
		*(tx_frame + 0) = normal_proc_data.bnet_tx[D3];
		*(tx_frame + 1) = normal_proc_data.bnet_tx[D4];
	}
	/// return (OK)
	return OK;
}

//@ [M013] 2019-03-04 追加 (渡辺) start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Modbusモニタフレームリプライ作成(アナログ(2バイト)乗率変換)		
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.2.2.1>												
  機能 			: Modbusモニタフレームのリプライフレーム(アナログ(2バイト)乗率変換)	
  				: を作成する												
  呼出			: int make_mon_analog_mul(uchar ch, uchar *tx_frame)			
  引数			: ch チャンネル										
  				: tx_frame 送信フレームのポインタ							
  戻り値		: 処理結果	OK :		正常								
  備考			: 															
 ****************************************************************************/
int make_mon_analog_mul(uchar ch, uchar *tx_frame)
{
	uchar bnet_frame[BNET_LEN_MAX];	/// ローカルデータ：B/NETフレーム

	/// B/NET電文を作成し、bnet.cのアナログモニタ処理を実行させ､B/NETリプライフレームを作成
	bnet_frame[D3] = ch;
	InAnalogMoni(bnet_frame);			/// アナログモニタ処理(bnet.cの関数)	<B.3>

	/// 【正常時】
	if (normal_proc_data.bnet_tx[CC] != BNET_CC_ERR)
	{
		//// 整数値変換
		convert_to_integer(&normal_proc_data.bnet_tx[D3], &normal_proc_data.bnet_tx[D4]);

		//// 応答電文作成
		*(tx_frame + 0) = normal_proc_data.bnet_tx[D3];
		*(tx_frame + 1) = normal_proc_data.bnet_tx[D4];
	}
	/// return (OK)
	return OK;
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 整数値変換
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.2.2.2>
  機能 			: 極性・乗率付きを整数値に変換する
  呼出			: void convert_to_integer(uchar *p_data_h, uchar *p_data_l)
  引数			: p_data_h 上位
  				: p_data_l 下位
  戻り値		: 							
  備考			: 															
 ****************************************************************************/
void convert_to_integer(uchar *p_data_h, uchar *p_data_l)
{
    ushort data = (((ushort)(*p_data_h & 0x3f)) << 8) | *p_data_l;	///ローカルデータ：変換データ
    
    /// 乗率の反映
    if ((*p_data_h & 0x40) == 0x40)
    {
        data *= 10;
    }
    /// 極性の反映
    if ((*p_data_h & 0x80) == 0x80)
    {
        //// 極性がマイナスなので、２の補数表現にする
        data = (~data) + 1;
    }
    
    *p_data_h = (uchar)(data >> 8);
    *p_data_l = (uchar)(data & 0x00ff);

    return;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Modbusモニタフレームリプライ作成(アナログ(2バイト)乗率除去)		
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.2.2.3>												
  機能 			: Modbusモニタフレームのリプライフレーム(アナログ(2バイト)乗率除去)	
  				: を作成する												
  呼出			: int make_mon_analog_mul(uchar ch, uchar *tx_frame)			
  引数			: ch チャンネル										
  				: tx_frame 送信フレームのポインタ							
  戻り値		: 処理結果	OK :		正常								
  備考			: 															
 ****************************************************************************/
int make_mon_analog_rate_rm(uchar ch, uchar *tx_frame)
{
	uchar bnet_frame[BNET_LEN_MAX];	/// ローカルデータ：B/NETフレーム

	/// B/NET電文を作成し、bnet.cのアナログモニタ処理を実行させ､B/NETリプライフレームを作成
	bnet_frame[D3] = ch;
	InAnalogMoni(bnet_frame);			/// アナログモニタ処理(bnet.cの関数)	<B.3>

	/// 【正常時】
	if (normal_proc_data.bnet_tx[CC] != BNET_CC_ERR)
	{
		//// 極性・乗率(b15/b14)除去
		normal_proc_data.bnet_tx[D3] = normal_proc_data.bnet_tx[D3] & 0x3f;

		//// 応答電文作成
		*(tx_frame + 0) = normal_proc_data.bnet_tx[D3];
		*(tx_frame + 1) = normal_proc_data.bnet_tx[D4];
	}
	/// return (OK)
	return OK;
}
//@ [M013] 2019-03-04 追加 (渡辺) end

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Modbusモニタフレームリプライ作成(アナログ(上限値設定))	
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.2.3>												
  機能 			: Modbusモニタフレームのリプライフレーム(アナログ(上限値設	
  				: 定))を作成する											
  呼出			: int make_mon_analog_upset(uchar ch, uchar *tx_frame)		
  引数			: ch		チャンネル										
  				: tx_frame	送信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK 					正常								
  備考			: 															
 ****************************************************************************/
int make_mon_analog_upset(
uchar ch,					// チャンネル
uchar *tx_frame				// 送信フレームのポインタ
)
{
	uchar		bnet_frame[BNET_LEN_MAX];	/// ローカルデータ：B/NETフレーム

	/// B/NET電文を作成し、bnet.cの上限値モニタ処理を実行させ､B/NETリプライフレームを作成
	bnet_frame[D3] = ch;
	mon_overupdata(bnet_frame);			/// 上限値モニタ処理(bnet.cの関数)	<B.8>

	/// 【正常時】
	if (normal_proc_data.bnet_tx[CC] != BNET_CC_ERR)
	{
//@ [M013] 2019-03-04 追加 (渡辺) start
		//// 整数値変換
        convert_to_integer(&normal_proc_data.bnet_tx[D3], &normal_proc_data.bnet_tx[D4]);
//@ [M013] 2019-03-04 追加 (渡辺) end

		//// 応答電文作成
		*(tx_frame + 0) = 0x00;
		*(tx_frame + 1) = 0x00;
		*(tx_frame + 2) = normal_proc_data.bnet_tx[D3];
		*(tx_frame + 3) = normal_proc_data.bnet_tx[D4];
	}
	/// return (OK)
	return OK;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Modbusモニタフレームリプライ作成(アナログ(下限値設定))	
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.2.4>												
  機能 			: Modbusモニタフレームのリプライフレーム(アナログ(下限値設	
  				: 定))を作成する											
  呼出			: int make_mon_analog_dwset(uchar ch, uchar *tx_frame)		
  引数			: ch		チャンネル										
  				: tx_frame	送信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK 					正常								
  備考			: 															
 ****************************************************************************/
int make_mon_analog_dwset(
uchar ch,					// チャンネル
uchar *tx_frame				// 送信フレームのポインタ
)
{
	uchar		bnet_frame[BNET_LEN_MAX];	/// ローカルデータ：B/NETフレーム

	/// B/NET電文を作成し、bnet.cの下限値モニタ処理を実行させ､B/NETリプライフレームを作成
	bnet_frame[D3] = ch;
	mon_overdowndata(bnet_frame);			/// 下限値モニタ処理(bnet.cの関数)	<B.9>

	/// 【正常時】
	if (normal_proc_data.bnet_tx[CC] != BNET_CC_ERR)
	{
//@ [M013] 2019-03-04 追加 (渡辺) start
		//// 整数値変換
        convert_to_integer(&normal_proc_data.bnet_tx[D3], &normal_proc_data.bnet_tx[D4]);
//@ [M013] 2019-03-04 追加 (渡辺) end

		//// 応答電文作成
		*(tx_frame + 0) = 0x00;
		*(tx_frame + 1) = 0x00;
		*(tx_frame + 2) = normal_proc_data.bnet_tx[D3];
		*(tx_frame + 3) = normal_proc_data.bnet_tx[D4];
	}
	/// return (OK)
	return OK;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Modbusモニタフレームリプライ作成(パルス(2バイト))			
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.2.5>												
  機能 			: Modbusモニタフレームのリプライフレーム(パルス(2バイト))	
  				: 作成する													
  呼出			: int make_mon_pulse_2byte(uint reg_adr, uchar ch, 			
  				: 										uchar *tx_frame)	
  引数			: reg_adr	レジスタアドレス								
  				: ch		チャンネル										
  				: tx_frame	送信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK 					正常								
  備考			: 															
 ****************************************************************************/
int make_mon_pulse_2byte(
uint reg_adr,				// レジスタアドレス
uchar ch,					// チャンネル
uchar *tx_frame				// 送信フレームのポインタ
)
{
	uchar		bnet_frame[BNET_LEN_MAX];	/// ローカルデータ：B/NETフレーム
	CHG_DATA	chg_data;					/// ローカルデータ：変換データ

	/// B/NET電文を作成し、bnet.cのカウンタモニタ処理を実行させ､B/NETリプライフレームを作成
	bnet_frame[D3] = ch;
	count_mon(bnet_frame);			/// カウンタモニタ処理(bnet.cの関数)	<B.4>

	/// 【正常時】
	if (normal_proc_data.bnet_tx[CC] != BNET_CC_ERR)
	{
		//// 応答電文作成
		chg_data.cdat[0] = normal_proc_data.bnet_tx[D5];
		chg_data.cdat[1] = normal_proc_data.bnet_tx[D4];
		chg_data.cdat[2] = normal_proc_data.bnet_tx[D3] & 0x0f;
		chg_data.cdat[3] = 0x00;

//@ [Q04] 2023-11-17 削除 (山本拓) start
//@		//// 【乗率が1111bの場合】
//@		if ((normal_proc_data.bnet_tx[D3] & 0xf0) == 0xf0)
//@		{
//@			///// 0.1kWhのデータのため、値を10で割る
//@			chg_data.ldat /= 10;
//@		}
//@ [Q04] 2023-11-17 削除 (山本拓) end

		//// 【偶数アドレスの場合】
		if ((reg_adr % 2) == 0)
		{
			///// 下位
			///// 1000で割った余り
			chg_data.idat[0] = (ushort)(chg_data.ldat % 1000);
		}
		//// 【奇数アドレスの場合】
		else
		{
			///// 上位
			///// 1000で割った商を1000で割った余り
			chg_data.idat[0] = (ushort)(chg_data.ldat / 1000);
			chg_data.idat[0] %= 1000;
		}
		*(tx_frame + 0) = (uchar)chg_data.cdat[1];
		*(tx_frame + 1) = (uchar)chg_data.cdat[0];
	}
	/// return (OK)
	return OK;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Modbusモニタフレームリプライ作成(パルス(4バイト))			
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.2.6>												
  機能 			: Modbusモニタフレームのリプライフレーム(パルス(4バイト))を	
  				: 作成する													
  呼出			: int make_mon_pulse_4byte(uchar ch, uchar *tx_frame)		
  引数			: ch		チャンネル										
  				: tx_frame	送信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK 					正常								
  備考			: 															
  ★★★ 改修予定：モニタ電力量、テストモニタ電力量1、テストモニタ電力量2の値が
/  				   正常に出力されない件について、次改定にて対応予定。
 ****************************************************************************/
int make_mon_pulse_4byte(
uchar ch,					// チャンネル
uchar *tx_frame				// 送信フレームのポインタ
)
{
	uchar		bnet_frame[BNET_LEN_MAX];	/// ローカルデータ：B/NETフレーム
//@ [M011] 2019-03-04 削除 (渡辺) start
//	uchar		mul_rate;					/// ローカルデータ：乗率
//@ [M011] 2019-03-04 削除 (渡辺) end

	/// B/NET電文を作成し、bnet.cのカウンタモニタ処理を実行させ､B/NETリプライフレームを作成
	bnet_frame[D3] = ch;
	count_mon(bnet_frame);			/// カウンタモニタ処理(bnet.cの関数)

	/// 【正常時】
	if (normal_proc_data.bnet_tx[CC] != BNET_CC_ERR)
	{
//@ [M011] 2019-03-04 削除 (渡辺) start
//		//// 応答電文作成
//		//// 【モニタ電力量､モニタ無効電力量時】
//		if ((ch == 0x40) || (ch == 0x70))
//		{
//			///// 乗率はE0h固定
//			mul_rate = 0xe0;
//		}
//		//// 【テストモニタ電力量1､テストモニタ無効電力量1時】
//		else if ((ch == 0x41) || (ch == 0x71))
//		{
//			///// 乗率はD0h固定
//			mul_rate = 0xd0;
//		}
//		//// 【テストモニタ電力量2､テストモニタ無効電力量2時】
//		else if ((ch == 0x42) || (ch == 0x72))
//		{
//			///// 乗率はC0h固定
//			mul_rate = 0xc0;
//		}
//		//// 【その他】
//		else
//		{
//			///// B/NET応答電文の乗率をそのまま使用する
//			mul_rate = normal_proc_data.bnet_tx[D3] & 0xf0;
//		}
//@ [M011] 2019-03-04 削除 (渡辺) end
//@ [M011] 2019-03-04 変更 (渡辺) start
//		*(tx_frame + 0) = mul_rate;
		*(tx_frame + 0) = 0;
//@ [M011] 2019-03-04 変更 (渡辺) end
		*(tx_frame + 1) = normal_proc_data.bnet_tx[D3] & 0x0f;
		*(tx_frame + 2) = normal_proc_data.bnet_tx[D4];
		*(tx_frame + 3) = normal_proc_data.bnet_tx[D5];
	}
	/// return (OK)
	return OK;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Modbusモニタフレームリプライ作成(年月日時分秒)			
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.2.7>												
  機能 			: Modbusモニタフレームのリプライフレーム(年月日時分秒)を作	
  				: 成する													
  呼出			: int make_mon_date(uchar ch, uchar *tx_frame)				
  引数			: ch		チャンネル										
  				: tx_frame	送信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK 					正常								
  				: 	MODBUS_SLAVE_ERR	スレーブ異常						
  備考			: 															
 ****************************************************************************/
int make_mon_date(
uchar ch,					// チャンネル
uchar *tx_frame				// 送信フレームのポインタ
)
{
	uchar		bnet_frame[BNET_LEN_MAX];	/// ローカルデータ：B/NETフレーム

	/// 【時計IC異常時】
	if (sysinf.watch_err != OFF)
	{
		//// スレーブ異常とする
		//// return (MODBUS_SLAVE_ERR)
		return MODBUS_SLAVE_ERR;
	}

	/// B/NET電文を作成し、bnet.cのカウンタモニタ処理を実行させ､B/NETリプライフレームを作成
	bnet_frame[D3] = ch;
	count_mon(bnet_frame);			/// カウンタモニタ処理(bnet.cの関数)

	/// 【正常時】
	if (normal_proc_data.bnet_tx[CC] != BNET_CC_ERR)
	{
		//// 応答電文作成
		*(tx_frame + 0) = normal_proc_data.bnet_tx[D3];		//// 年
		*(tx_frame + 1) = normal_proc_data.bnet_tx[D4];		//// 月
		*(tx_frame + 2) = normal_proc_data.bnet_tx[D5];		//// 日

		//// B/NET電文を作成し、bnet.cのカウンタモニタ処理を実行させ､B/NETリプライフレームを作成
		bnet_frame[D3] = ch + 1;
		count_mon(bnet_frame);			//// カウンタモニタ処理(bnet.cの関数)
		//// 【正常時】
		if (normal_proc_data.bnet_tx[CC] != BNET_CC_ERR)
		{
			///// 応答電文作成
			*(tx_frame + 3) = normal_proc_data.bnet_tx[D3];		///// 時
			*(tx_frame + 4) = normal_proc_data.bnet_tx[D4];		///// 分
			*(tx_frame + 5) = normal_proc_data.bnet_tx[D5];		///// 秒
		}
	}
	/// return (OK)
	return OK;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Modbusモニタフレームリプライ作成(パルス(年月))			
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.2.8>												
  機能 			: Modbusモニタフレームのリプライフレーム(パルス(年月))を作	
  				: 成する													
  呼出			: int make_mon_pls_yymm(uchar ch, uchar *tx_frame)			
  引数			: ch		チャンネル										
  				: tx_frame	送信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK 					正常								
  備考			: 															
 ****************************************************************************/
int make_mon_pls_yymm(
uchar ch,					// チャンネル
uchar *tx_frame				// 送信フレームのポインタ
)
{
	uchar		bnet_frame[BNET_LEN_MAX];	/// ローカルデータ：B/NETフレーム

	/// B/NET電文を作成し、bnet.cのカウンタモニタ処理を実行させ､B/NETリプライフレームを作成
	bnet_frame[D3] = ch;
	count_mon(bnet_frame);			/// カウンタモニタ処理(bnet.cの関数)

	/// 【正常時】
	if (normal_proc_data.bnet_tx[CC] != BNET_CC_ERR)
	{
		//// 応答電文作成
		*(tx_frame + 0) = normal_proc_data.bnet_tx[D5];		//// 年

		//// B/NET電文を作成し、bnet.cのカウンタモニタ処理を実行させ､B/NETリプライフレームを作成
		bnet_frame[D3] = ch + 1;
		count_mon(bnet_frame);			//// カウンタモニタ処理(bnet.cの関数)
		//// 【正常時】
		if (normal_proc_data.bnet_tx[CC] != BNET_CC_ERR)
		{
			///// 応答電文作成
			*(tx_frame + 1) = normal_proc_data.bnet_tx[D4];		///// 月
		}
	}
	/// return (OK)
	return OK;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Modbusモニタフレームリプライ作成(パルス(日時))			
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.2.9>												
  機能 			: Modbusモニタフレームのリプライフレーム(パルス(日時))を作	
  				: 成する													
  呼出			: int make_mon_pls_ddhh(uchar ch, uchar *tx_frame)			
  引数			: ch		チャンネル										
  				: tx_frame	送信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK 					正常								
  備考			: 															
 ****************************************************************************/
int make_mon_pls_ddhh(
uchar ch,					// チャンネル
uchar *tx_frame				// 送信フレームのポインタ
)
{
	uchar		bnet_frame[BNET_LEN_MAX];	/// ローカルデータ：B/NETフレーム

	/// B/NET電文を作成し、bnet.cのカウンタモニタ処理を実行させ､B/NETリプライフレームを作成
	bnet_frame[D3] = ch;
	count_mon(bnet_frame);			/// カウンタモニタ処理(bnet.cの関数)

	/// 【正常時】
	if (normal_proc_data.bnet_tx[CC] != BNET_CC_ERR)
	{
		//// 応答電文作成
		*(tx_frame + 0) = normal_proc_data.bnet_tx[D5];			//// 日

		//// B/NET電文を作成し、bnet.cのカウンタモニタ処理を実行させ､B/NETリプライフレームを作成
		bnet_frame[D3] = ch + 1;
		count_mon(bnet_frame);			//// カウンタモニタ処理(bnet.cの関数)
		//// 【正常時】
		if (normal_proc_data.bnet_tx[CC] != BNET_CC_ERR)
		{
			///// 応答電文作成
			*(tx_frame + 1) = normal_proc_data.bnet_tx[D4];		///// 時
		}
	}
	/// return (OK)
	return OK;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Modbusモニタフレームリプライ作成(パルス(分秒))			
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.2.10>												
  機能 			: Modbusモニタフレームのリプライフレーム(パルス(分秒))を作	
  				: 成する													
  呼出			: int make_mon_pls_mmss(uchar ch, uchar *tx_frame)			
  引数			: ch		チャンネル										
  				: tx_frame	送信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK 					正常								
  備考			: 															
 ****************************************************************************/
int make_mon_pls_mmss(
uchar ch,					// チャンネル
uchar *tx_frame				// 送信フレームのポインタ
)
{
	uchar		bnet_frame[BNET_LEN_MAX];	/// ローカルデータ：B/NETフレーム

	/// B/NET電文を作成し、bnet.cのカウンタモニタ処理を実行させ､B/NETリプライフレームを作成
	bnet_frame[D3] = ch;
	count_mon(bnet_frame);			/// カウンタモニタ処理(bnet.cの関数)

	/// 【正常時】
	if (normal_proc_data.bnet_tx[CC] != BNET_CC_ERR)
	{
		//// 応答電文作成
		*(tx_frame + 0) = normal_proc_data.bnet_tx[D5];		//// 分
		*(tx_frame + 1) = 0x00;								//// 秒
	}
	/// return (OK)
	return OK;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Modbusモニタフレームリプライ作成(アナログ(年月))			
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.2.11>												
  機能 			: Modbusモニタフレームのリプライフレーム(アナログ(年月))を	
  				: 作成する													
  呼出			: int make_mon_anlg_yymm(uchar ch, uchar *tx_frame)			
  引数			: ch		チャンネル										
  				: tx_frame	送信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK 					正常								
  備考			: 															
 ****************************************************************************/
int make_mon_anlg_yymm(
uchar ch,					// チャンネル
uchar *tx_frame				// 送信フレームのポインタ
)
{
	uchar		bnet_frame[BNET_LEN_MAX];	/// ローカルデータ：B/NETフレーム

	/// B/NET電文を作成し、bnet.cのカウンタモニタ処理を実行させ､B/NETリプライフレームを作成
	bnet_frame[D3] = ch;
	InAnalogMoni(bnet_frame);			/// アナログモニタ処理(bnet.cの関数)

	/// 【正常時】
	if (normal_proc_data.bnet_tx[CC] != BNET_CC_ERR)
	{
		//// 応答電文作成
		*(tx_frame + 0) = normal_proc_data.bnet_tx[D4];		//// 年

		//// B/NET電文を作成し、bnet.cのカウンタモニタ処理を実行させ､B/NETリプライフレームを作成
		bnet_frame[D3] = ch + 1;
		InAnalogMoni(bnet_frame);			//// アナログモニタ処理(bnet.cの関数)
		//// 【正常時】
		if (normal_proc_data.bnet_tx[CC] != BNET_CC_ERR)
		{
			///// 応答電文作成
			*(tx_frame + 1) = normal_proc_data.bnet_tx[D3];		///// 月
		}
	}
	/// return (OK)
	return OK;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Modbusモニタフレームリプライ作成(アナログ(日時))			
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.2.12>												
  機能 			: Modbusモニタフレームのリプライフレーム(アナログ(日時))を	
  				: 作成する													
  呼出			: int make_mon_anlg_ddhh(uchar ch, uchar *tx_frame)			
  引数			: ch		チャンネル										
  				: tx_frame	送信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK 					正常								
  備考			: 															
 ****************************************************************************/
int make_mon_anlg_ddhh(
uchar ch,					// チャンネル
uchar *tx_frame				// 送信フレームのポインタ
)
{
	uchar		bnet_frame[BNET_LEN_MAX];	/// ローカルデータ：B/NETフレーム

	/// B/NET電文を作成し、bnet.cのカウンタモニタ処理を実行させ､B/NETリプライフレームを作成
	bnet_frame[D3] = ch;
	InAnalogMoni(bnet_frame);			/// アナログモニタ処理(bnet.cの関数)

	/// 【正常時】
	if (normal_proc_data.bnet_tx[CC] != BNET_CC_ERR)
	{
		//// 応答電文作成
		*(tx_frame + 0) = normal_proc_data.bnet_tx[D4];			//// 日

		//// B/NET電文を作成し、bnet.cのカウンタモニタ処理を実行させ､B/NETリプライフレームを作成
		bnet_frame[D3] = ch + 1;
		InAnalogMoni(bnet_frame);			//// アナログモニタ処理(bnet.cの関数)
		//// 【正常時】
		if (normal_proc_data.bnet_tx[CC] != BNET_CC_ERR)
		{
			///// 応答電文作成
			*(tx_frame + 1) = normal_proc_data.bnet_tx[D3];		///// 時
		}
	}
	/// return (OK)
	return OK;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Modbusモニタフレームリプライ作成(アナログ(分秒))			
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.2.13>												
  機能 			: Modbusモニタフレームのリプライフレーム(アナログ(分秒))を	
  				: 作成する													
  呼出			: int make_mon_anlg_mmss(uchar ch, uchar *tx_frame)			
  引数			: ch		チャンネル										
  				: tx_frame	送信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK 					正常								
  備考			: 															
 ****************************************************************************/
int make_mon_anlg_mmss(
uchar ch,					// チャンネル
uchar *tx_frame				// 送信フレームのポインタ
)
{
	uchar		bnet_frame[BNET_LEN_MAX];	/// ローカルデータ：B/NETフレーム

	/// B/NET電文を作成し、bnet.cのカウンタモニタ処理を実行させ､B/NETリプライフレームを作成
	bnet_frame[D3] = ch;
	InAnalogMoni(bnet_frame);			/// アナログモニタ処理(bnet.cの関数)

	/// 【正常時】
	if (normal_proc_data.bnet_tx[CC] != BNET_CC_ERR)
	{
		//// 応答電文作成
		*(tx_frame + 0) = normal_proc_data.bnet_tx[D4];		//// 分
		*(tx_frame + 1) = 0x00;								//// 秒
	}
	/// return (OK)
	return OK;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Modbusモニタフレームリプライ作成(F/Wバージョン)			
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.2.14>												
  機能 			: Modbusモニタフレームのリプライフレーム(F/Wバージョン)を作	
  				: 成する													
  呼出			: int make_mon_fw_version(uchar *tx_frame)					
  引数			: tx_frame	送信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK 					正常								
  備考			: 															
 ****************************************************************************/
int make_mon_fw_version(
uchar *tx_frame				// 送信フレームのポインタ
)
{
	/// 応答電文作成
	/// F/Wバージョンセット
	*(tx_frame + 0) = 0x00;
	*(tx_frame + 1) = fw_version;
	/// return (OK)
	return OK;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 書込みデータ範囲チェック									
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.3>													
  機能 			: レジスタ一括書込み処理で受信した設定データの範囲チェック	
  				: を行う													
  呼出			: int chk_setdata(void)										
  引数			: なし														
  戻り値		: 処理状態													
  				: 	MODBUS_PROC_IDLE			アイドル					
  				: 	MODBUS_PROC_MODBUS_CHECK:	書込みデータ範囲チェック	
  				: 	MODBUS_PROC_MODBUS_WRITE	レジスタ書込み処理			
  				: 	MODBUS_PROC_MODBUS_SET		Modbus送信フレーム格納		
  備考			: 															
 ****************************************************************************/
int chk_setdata(void)
{
	const REG_ADR_CHG_TBL	*adr_tbl;		/// ローカルデータ：レジスタアドレス変換テーブル
	MODBUS_ANL_BUF			*anl_d;			/// ローカルデータ：レジスタ読込みファンクション解析データバッファのポインタ
	int						i;				/// ローカルデータ：ループカウンタ
	int						ret;			/// ローカルデータ：戻り値

	/// 1回のメインループで最大20個分のデータを処理する
	/// Loop 1 start
	for (i = 0; i < 20; i++)
	{
		//// レジスタ一括書込みファンクション解析データバッファのポインタセット
		anl_d = &modbus_buff.buff[modbus_buff.rx_p];

		//// レジスタアドレス変換テーブルのポインタセット
		adr_tbl = &RegAdrChgTbl[anl_d->index_no];

		//// ライトデータの範囲チェックを行う
		ret = adr_tbl->chk_func(&frame_bk.frame[anl_d->offset + 7]);
		//// 【異常時】
		if (ret != OK)
		{
			///// 異常時はエラーリプライフレームを作成する
			ret = make_reply_err(ret);		///// エラーリプライフレーム作成 <A.2>
			///// return (ret)
			return ret;
		}

		modbus_buff.rx_p++;
		//// 【ライトデータチェック完了】
		if (modbus_buff.rx_p >= modbus_buff.num)
		{
			slv_err_stat = OK;					///// スレーブ異常状態初期化
			modbus_buff.rx_p = 0;				///// 送信ポインタクリア

			///// データセット処理へ移行する
			///// return (MODBUS_PROC_MODBUS_WRITE)
			return MODBUS_PROC_MODBUS_WRITE;
		}
	/// Loop 1 end
	}

	/// return (MODBUS_PROC_MODBUS_CHECK)
	return MODBUS_PROC_MODBUS_CHECK;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ダミー関数(範囲チェック)									
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.3.1>												
  機能 			: 範囲チェックのダミー関数									
  呼出			: int chk_dummy(uchar *rx_frame)							
  引数			: rx_frame	受信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK				正常									
  備考			: なし														
 ****************************************************************************/
int chk_dummy(
uchar *rx_frame				// 受信フレームのポインタ
)
{
	/// return (OK)
	return OK;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 16ビットセットリセット範囲チェック						
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.3.2>												
  機能 			: 受信した16ビットセットリセット値の範囲チェックを行う		
  呼出			: int chk_16bit_set(uchar *rx_frame)						
  引数			: rx_frame	受信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK				正常									
  備考			: なし														
 ****************************************************************************/
int chk_16bit_set(
uchar *rx_frame				// 受信フレームのポインタ
)
{
	/// return (OK)
	return OK;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: デマンド時限範囲チェック									
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.3.3>												
  機能 			: 受信したデマンド時限の範囲チェックを行う					
  呼出			: int chk_demd(uchar *rx_frame)								
  引数			: rx_frame	受信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK					正常								
  				: 	MODBUS_DATA_ERR		データ異常							
  備考			: なし														
 ****************************************************************************/
int chk_demd(
uchar *rx_frame				// 受信フレームのポインタ
)
{
	CHG_DATA	chg_data;					/// ローカルデータ：変換データ

	/// 設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(rx_frame + 0);	/// データ上位 
	chg_data.cdat[0] = *(rx_frame + 1);	/// データ下位 

	/// 範囲チェック
	/// 【デマンド時限最大値：0～15】
	if (chg_data.idat[0] <= DM_TIME_MAX_MODBUS)
	{
		//// 正常
		//// return (OK)
		return OK;
	}

	/// データ値エラーをセットする
	/// return (MODBUS_DATA_ERR)
	return MODBUS_DATA_ERR;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アラーム保持方式範囲チェック								
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.3.4>												
  機能 			: 受信したアラーム保持方式の範囲チェックを行う				
  呼出			: int chk_alarm_type(uchar *rx_frame)						
  引数			: rx_frame	受信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK					正常								
  				: 	MODBUS_DATA_ERR		データ異常							
  備考			: なし														
 ****************************************************************************/
int chk_alarm_type(
uchar *rx_frame				// 受信フレームのポインタ
)
{
	CHG_DATA	chg_data;					/// ローカルデータ：変換データ

	/// 設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(rx_frame + 0);	/// データ上位 
	chg_data.cdat[0] = *(rx_frame + 1);	/// データ下位 

	/// 範囲チェック
	/// 【アラーム保持方式：自動リセット、警報保持】
	if (chg_data.idat[0] <= 1)
	{
		//// 正常
		//// return (OK)
		return OK;
	}

	/// データ値エラーをセットする
	/// return (MODBUS_DATA_ERR)
	return MODBUS_DATA_ERR;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 相線式範囲チェック										
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.3.5>												
  機能 			: 受信した相線式の範囲チェックを行う						
  呼出			: int chk_phase(uchar *rx_frame)							
  引数			: rx_frame	受信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK					正常								
  				: 	MODBUS_DATA_ERR		データ異常							
  備考			: なし														
 ****************************************************************************/
int chk_phase(
uchar *rx_frame				// 受信フレームのポインタ
)
{
	CHG_DATA	chg_data;					/// ローカルデータ：変換データ

	/// 設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(rx_frame + 0);	/// データ上位 
	chg_data.cdat[0] = *(rx_frame + 1);	/// データ下位 

	/// 範囲チェック
	/// 【相線式：1P2W、1P3W、3P3W、3P4W】
	if ((chg_data.idat[0] >= PHASE_MODBUS_1P2W) && (chg_data.idat[0] <= PHASE_MODBUS_3P4W))
	{
		//// 【相線式：3P4W以外 または 極数：４極】
		if ((chg_data.idat[0] != PHASE_MODBUS_3P4W) || (set_mon.etr.etr1.pole == POLE_4))
		{
			///// 正常
			///// return (OK)
			return OK;
		}
	}
	/// データ値エラーをセットする
	/// return (MODBUS_DATA_ERR)
	return MODBUS_DATA_ERR;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 相切替設定値範囲チェック									
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.3.6>												
  機能 			: 受信した相切替設定値の範囲チェックを行う					
  呼出			: int chk_set_phase(uchar *rx_frame)						
  引数			: rx_frame	受信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK					正常								
  				: 	MODBUS_DATA_ERR		データ異常							
  備考			: なし														
 ****************************************************************************/
int chk_set_phase(
uchar *rx_frame				// 受信フレームのポインタ
)
{
	CHG_DATA	chg_data;					/// ローカルデータ：変換データ

	/// 設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(rx_frame + 0);	/// データ上位 
	chg_data.cdat[0] = *(rx_frame + 1);	/// データ下位 

	/// 範囲チェック
	/// 【相切替設定値：相切替なし、相切替あり】
	if (chg_data.idat[0] <= 1)
	{
		//// 正常
		//// return (OK)
		return OK;
	}

	/// データ値エラーをセットする
	/// return (MODBUS_DATA_ERR)
	return MODBUS_DATA_ERR;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: STDピックアップ電流範囲チェック							
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.3.7>												
  機能 			: 受信したSTDピックアップ電流の範囲チェックを行う			
  呼出			: int chk_is(uchar *rx_frame)								
  引数			: rx_frame	受信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK					正常								
  				: 	MODBUS_DATA_ERR		データ異常							
  備考			: なし														
 ****************************************************************************/
int chk_is(
uchar *rx_frame				// 受信フレームのポインタ
)
{
	CHG_DATA		chg_data;				/// ローカルデータ：変換データ
	const	ushort	*lpt;					/// ローカルデータ：アナログデータ出力STDピックアップ検索テーブル

	/// 設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(rx_frame + 0);	/// データ上位 
	chg_data.cdat[0] = *(rx_frame + 1);	/// データ下位 

	/// アナログデータ出力STDピックアップ検索テーブルのポインタセット
	lpt = bnet_analogout_is_tbl;
	/// 範囲チェック 
	/// Loop 1 start
	while (*lpt != (ushort)(-1))
	{
		//// 【STDピックアップ電流が範囲内】
		if (*lpt == chg_data.idat[0])
		{
			///// 正常
			///// return (OK)
			return OK;
		}
		++lpt;
	/// Loop 1 end
	}

	/// データ値エラーをセットする
	/// return (MODBUS_DATA_ERR)
	return MODBUS_DATA_ERR;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: STD動作時間範囲チェック									
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.3.8>												
  機能 			: 受信したSTD動作時間の範囲チェックを行う					
  呼出			: int chk_ts(uchar *rx_frame)								
  引数			: rx_frame	受信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK					正常								
  				: 	MODBUS_DATA_ERR		データ異常							
  備考			: なし														
 ****************************************************************************/
int chk_ts(
uchar *rx_frame				// 受信フレームのポインタ
)
{
	CHG_DATA	chg_data;					/// ローカルデータ：変換データ

	/// 設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(rx_frame + 0);	/// データ上位 
	chg_data.cdat[0] = *(rx_frame + 1);	/// データ下位 

	/// 範囲チェック
	/// 【STD動作時間：1～3】
	if ((chg_data.idat[0] >= 1) && (chg_data.idat[0] <= 3))
	{
		//// 正常
		//// return (OK)
		return OK;
	}

	/// データ値エラーをセットする
	/// return (MODBUS_DATA_ERR)
	return MODBUS_DATA_ERR;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: GFRピックアップ電流範囲チェック							
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.3.9>												
  機能 			: 受信したGFRピックアップ電流の範囲チェックを行う			
  呼出			: int chk_ig(uchar *rx_frame)								
  引数			: rx_frame	受信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK					正常								
  				: 	MODBUS_DATA_ERR		データ異常							
  備考			: なし														
 ****************************************************************************/
int chk_ig(
uchar *rx_frame				// 受信フレームのポインタ
)
{
	CHG_DATA	chg_data;					/// ローカルデータ：変換データ

	/// 設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(rx_frame + 0);	/// データ上位 
	chg_data.cdat[0] = *(rx_frame + 1);	/// データ下位 

	/// 範囲チェック
	/// 【GFRピックアップ電流：20～100】
	if ((chg_data.idat[0] >= 20) && (chg_data.idat[0] <= 100))
	{
		//// 正常
		//// return (OK)
		return OK;
	}

	/// データ値エラーをセットする
	/// return (MODBUS_DATA_ERR)
	return MODBUS_DATA_ERR;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: GFR動作時間範囲チェック									
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.3.10>												
  機能 			: 受信したGFR動作時間の範囲チェックを行う					
  呼出			: int chk_tg(uchar *rx_frame)								
  引数			: rx_frame	受信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK					正常								
  				: 	MODBUS_DATA_ERR		データ異常							
  備考			: なし														
 ****************************************************************************/
int chk_tg(
uchar *rx_frame				// 受信フレームのポインタ
)
{
	CHG_DATA	chg_data;					/// ローカルデータ：変換データ

	/// 設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(rx_frame + 0);	/// データ上位 
	chg_data.cdat[0] = *(rx_frame + 1);	/// データ下位 

	/// 範囲チェック
	/// 【GFR動作時間：1～3】
	if ((chg_data.idat[0] >= 1) && (chg_data.idat[0] <= 3))
	{
		//// 正常
		//// return (OK)
		return OK;
	}

	/// データ値エラーをセットする
	/// return (MODBUS_DATA_ERR)
	return MODBUS_DATA_ERR;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LTD時限設定電流範囲チェック								
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.3.11>												
  機能 			: 受信したLTD時限設定電流の範囲チェックを行う				
  呼出			: int chk_il(uchar *rx_frame)								
  引数			: rx_frame	受信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK					正常								
  				: 	MODBUS_DATA_ERR		データ異常							
  備考			: なし														
 ****************************************************************************/
int chk_il(
uchar *rx_frame				// 受信フレームのポインタ
)
{
	const ushort	*lpt;						/// ローカルデータ：アナログデータ出力LTD時限設定電流検索テーブル
	CHG_DATA		chg_data;					/// ローカルデータ：変換データ

	/// 設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(rx_frame + 0);	/// データ上位 
	chg_data.cdat[0] = *(rx_frame + 1);	/// データ下位 

	/// アナログデータ出力LTD時限設定電流検索テーブルのポインタセット
	lpt = bnet_analogout_il_tbl;
	/// 範囲チェック
	/// Loop 1 start
	while (*lpt != (ushort)(-1))
	{
		//// 【LTD時限設定電流が範囲内】
		if (*lpt == chg_data.idat[0])
		{
			///// 正常
			///// return (OK)
			return OK;
		}
		++lpt;
	/// Loop 1 end
	}

	/// データ値エラーをセットする
	/// return (MODBUS_DATA_ERR)
	return MODBUS_DATA_ERR;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LTD動作時間範囲チェック									
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.3.12>												
  機能 			: 受信したLTD動作時間の範囲チェックを行う					
  呼出			: int chk_tl(uchar *rx_frame)								
  引数			: rx_frame	受信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK					正常								
  				: 	MODBUS_DATA_ERR		データ異常							
  備考			: なし														
 ****************************************************************************/
int chk_tl(
uchar *rx_frame				// 受信フレームのポインタ
)
{
	CHG_DATA	chg_data;					/// ローカルデータ：変換データ

	/// 設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(rx_frame + 0);	/// データ上位 
	chg_data.cdat[0] = *(rx_frame + 1);	/// データ下位 

	/// 範囲チェック
	/// 【LTD動作時間：10～1500】
	if ((chg_data.idat[0] >= 10) && (chg_data.idat[0] <= 1500))
	{
		//// 正常
		//// return (OK)
		return OK;
	}

	/// データ値エラーをセットする
	/// return (MODBUS_DATA_ERR)
	return MODBUS_DATA_ERR;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アラーム設定情報範囲チェック								
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.3.13>												
  機能 			: 受信したアラーム設定情報の範囲チェックを行う				
  呼出			: int chk_al_sel(uchar *rx_frame)							
  引数			: rx_frame	受信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK				正常									
  備考			: なし														
 ****************************************************************************/
int chk_al_sel(
uchar *rx_frame				// 受信フレームのポインタ
)
{
	/// return (OK)
	return OK;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 電流デマンド設定値範囲チェック							
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.3.14>												
  機能 			: 受信した電流デマンド設定値の範囲チェックを行う			
  呼出			: int chk_ide_al_pu(uchar *rx_frame)						
  引数			: rx_frame	受信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK					正常								
  				: 	MODBUS_DATA_ERR		データ異常							
  備考			: なし														
 ****************************************************************************/
int chk_ide_al_pu(
uchar *rx_frame				// 受信フレームのポインタ
)
{
	CHG_DATA	chg_data;					/// ローカルデータ：変換データ

	/// 設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(rx_frame + 0);	/// データ上位 
	chg_data.cdat[0] = *(rx_frame + 1);	/// データ下位 

	/// 範囲チェック
	/// 【電流デマンド設定値：50～100】
	if ((chg_data.idat[0] >= 50) && (chg_data.idat[0] <= 100))
	{
		//// 正常
		//// return (OK)
		return OK;
	}

	/// データ値エラーをセットする
	/// return (MODBUS_DATA_ERR)
	return MODBUS_DATA_ERR;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 電流デマンド時限設定範囲チェック							
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.3.15>												
  機能 			: 受信した電流デマンド時限設定の範囲チェックを行う			
  呼出			: int chk_t_ide(uchar *rx_frame)							
  引数			: rx_frame	受信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK					正常								
  				: 	MODBUS_DATA_ERR		データ異常							
  備考			: なし														
 ****************************************************************************/
int chk_t_ide(
uchar *rx_frame				// 受信フレームのポインタ
)
{
	CHG_DATA	chg_data;					/// ローカルデータ：変換データ

	/// 設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(rx_frame + 0);	/// データ上位 
	chg_data.cdat[0] = *(rx_frame + 1);	/// データ下位 

	/// 範囲チェック
	/// 【電流デマンド時限設定：1～30】
	if ((chg_data.idat[0] >= 1) && (chg_data.idat[0] <= 30))
	{
		//// 正常
		//// return (OK)
		return OK;
	}

	/// データ値エラーをセットする
	/// return (MODBUS_DATA_ERR)
	return MODBUS_DATA_ERR;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 不平衡アラーム設定範囲チェック							
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.3.16>												
  機能 			: 受信した不平衡アラーム設定の範囲チェックを行う			
  呼出			: int chk_iub_al_pu(uchar *rx_frame)						
  引数			: rx_frame	受信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK					正常								
  				: 	MODBUS_DATA_ERR		データ異常							
  備考			: なし														
 ****************************************************************************/
int chk_iub_al_pu(
uchar *rx_frame				// 受信フレームのポインタ
)
{
	CHG_DATA	chg_data;					/// ローカルデータ：変換データ

	/// 設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(rx_frame + 0);	/// データ上位 
	chg_data.cdat[0] = *(rx_frame + 1);	/// データ下位 

	/// 範囲チェック
	/// 【不平衡アラーム設定：10～50】
	if ((chg_data.idat[0] >= 10) && (chg_data.idat[0] <= 50))
	{
		//// 正常
		//// return (OK)
		return OK;
	}

	/// データ値エラーをセットする
	/// return (MODBUS_DATA_ERR)
	return MODBUS_DATA_ERR;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 不平衡アラーム動作時間範囲チェック						
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.3.17>												
  機能 			: 受信した不平衡アラーム動作時間の範囲チェックを行う		
  呼出			: int chk_t_iub_al(uchar *rx_frame)							
  引数			: rx_frame	受信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK					正常								
  				: 	MODBUS_DATA_ERR		データ異常							
  備考			: なし														
 ****************************************************************************/
int chk_t_iub_al(
uchar *rx_frame				// 受信フレームのポインタ
)
{
	CHG_DATA	chg_data;					/// ローカルデータ：変換データ

	/// 設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(rx_frame + 0);	/// データ上位 
	chg_data.cdat[0] = *(rx_frame + 1);	/// データ下位 

	/// 範囲チェック
	/// 【不平衡アラーム動作時間：1～1200】
	if ((chg_data.idat[0] >= 1) && (chg_data.idat[0] <= 1200))
	{
		//// 正常
		//// return (OK)
		return OK;
	}

	/// データ値エラーをセットする
	/// return (MODBUS_DATA_ERR)
	return MODBUS_DATA_ERR;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 欠相アラーム設定範囲チェック								
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.3.18>												
  機能 			: 受信した欠相アラーム設定の範囲チェックを行う				
  呼出			: int chk_i_lal_pu(uchar *rx_frame)							
  引数			: rx_frame	受信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK					正常								
  				: 	MODBUS_DATA_ERR		データ異常							
  備考			: なし														
 ****************************************************************************/
int chk_i_lal_pu(
uchar *rx_frame				// 受信フレームのポインタ
)
{
	CHG_DATA	chg_data;					/// ローカルデータ：変換データ

	/// 設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(rx_frame + 0);	/// データ上位 
	chg_data.cdat[0] = *(rx_frame + 1);	/// データ下位 

	/// 範囲チェック
	/// 【欠相アラーム設定：10～50】
	if ((chg_data.idat[0] >= 10) && (chg_data.idat[0] <= 50))
	{
		//// 正常
		//// return (OK)
		return OK;
	}

	/// データ値エラーをセットする
	/// return (MODBUS_DATA_ERR)
	return MODBUS_DATA_ERR;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 欠相アラーム動作時間範囲チェック							
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.3.19>												
  機能 			: 受信した欠相アラーム動作時間の範囲チェックを行う			
  呼出			: int chk_t_i_lal(uchar *rx_frame)							
  引数			: rx_frame	受信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK					正常								
  				: 	MODBUS_DATA_ERR		データ異常							
  備考			: なし														
 ****************************************************************************/
int chk_t_i_lal(
uchar *rx_frame				// 受信フレームのポインタ
)
{
	CHG_DATA	chg_data;					/// ローカルデータ：変換データ

	/// 設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(rx_frame + 0);	/// データ上位 
	chg_data.cdat[0] = *(rx_frame + 1);	/// データ下位 

	/// 範囲チェック
	/// 【欠相アラーム動作時間：1～1200】
	if ((chg_data.idat[0] >= 1) && (chg_data.idat[0] <= 1200))
	{
		//// 正常
		//// return (OK)
		return OK;
	}

	/// データ値エラーをセットする
	/// return (MODBUS_DATA_ERR)
	return MODBUS_DATA_ERR;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: TALピックアップ温度範囲チェック							
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.3.20>												
  機能 			: 受信したTALピックアップ温度の範囲チェックを行う			
  呼出			: int chk_tal_pu_set(uchar *rx_frame)						
  引数			: rx_frame	受信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK					正常								
  				: 	MODBUS_DATA_ERR		データ異常							
  備考			: なし														
 ****************************************************************************/
int chk_tal_pu_set(
uchar *rx_frame				// 受信フレームのポインタ
)
{
	CHG_DATA	chg_data;					/// ローカルデータ：変換データ

	/// 設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(rx_frame + 0);	/// データ上位 
	chg_data.cdat[0] = *(rx_frame + 1);	/// データ下位 

	/// 範囲チェック
	/// 【TALピックアップ温度：1～200】
	if ((chg_data.idat[0] >= 1) && (chg_data.idat[0] <= 200))
	{
		//// 正常
		//// return (OK)
		return OK;
	}

	/// データ値エラーをセットする
	/// return (MODBUS_DATA_ERR)
	return MODBUS_DATA_ERR;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: TAL動作時間範囲チェック									
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.3.21>												
  機能 			: 受信したTAL動作時間の範囲チェックを行う					
  呼出			: int chk_t_tal(uchar *rx_frame)							
  引数			: rx_frame	受信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK					正常								
  				: 	MODBUS_DATA_ERR		データ異常							
  備考			: なし														
 ****************************************************************************/
int chk_t_tal(
uchar *rx_frame				// 受信フレームのポインタ
)
{
	CHG_DATA	chg_data;					/// ローカルデータ：変換データ

	/// 設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(rx_frame + 0);	/// データ上位 
	chg_data.cdat[0] = *(rx_frame + 1);	/// データ下位 

	/// 範囲チェック
	/// 【TAL動作時間：1～1200】
	if ((chg_data.idat[0] >= 1) && (chg_data.idat[0] <= 1200))
	{
		//// 正常
		//// return (OK)
		return OK;
	}

	/// データ値エラーをセットする
	/// return (MODBUS_DATA_ERR)
	return MODBUS_DATA_ERR;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 漏電プレアラーム感度電流範囲チェック						
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.3.22>												
  機能 			: 受信した漏電プレアラーム感度電流の範囲チェックを行う		
  呼出			: int chk_ie_pal(uchar *rx_frame)							
  引数			: rx_frame	受信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK					正常								
  				: 	MODBUS_DATA_ERR		データ異常							
  備考			: なし														
 ****************************************************************************/
int chk_ie_pal(
uchar *rx_frame				// 受信フレームのポインタ
)
{
	CHG_DATA	chg_data;					/// ローカルデータ：変換データ

	/// 【遮断器種別がNFの場合】
	if (set_mon.etr.etr1.btype == NF)
	{
		//// データ値エラーをセットする
		//// return (MODBUS_DATA_ERR)
		return MODBUS_DATA_ERR;
	}

	/// 設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(rx_frame + 0);	/// データ上位 
	chg_data.cdat[0] = *(rx_frame + 1);	/// データ下位 

	/// 範囲チェック
	/// 【漏電プレアラーム感度電流：0～1000】
	if (chg_data.idat[0] <= 1000)
	{
		//// 正常
		//// return (OK)
		return OK;
	}

	/// データ値エラーをセットする
	/// return (MODBUS_DATA_ERR)
	return MODBUS_DATA_ERR;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 漏電プレアラーム動作時間範囲チェック						
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.3.23>												
  機能 			: 受信した漏電プレアラーム動作時間の範囲チェックを行う		
  呼出			: int chk_te_pal(uchar *rx_frame)							
  引数			: rx_frame	受信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK					正常								
  				: 	MODBUS_DATA_ERR		データ異常							
  備考			: なし														
 ****************************************************************************/
int chk_te_pal(
uchar *rx_frame				// 受信フレームのポインタ
)
{
	CHG_DATA	chg_data;					/// ローカルデータ：変換データ

	/// 【遮断器種別がNFの場合】
	if (set_mon.etr.etr1.btype == NF)
	{
		//// データ値エラーをセットする
		//// return (MODBUS_DATA_ERR)
		return MODBUS_DATA_ERR;
	}

	/// 設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(rx_frame + 0);	/// データ上位 
	chg_data.cdat[0] = *(rx_frame + 1);	/// データ下位 

	/// 範囲チェック
	/// 【漏電プレアラーム動作時間：1～100】
	if ((chg_data.idat[0] >= 1) && (chg_data.idat[0] <= 100))
	{
		//// 正常
		//// return (OK)
		return OK;
	}

	/// データ値エラーをセットする
	/// return (MODBUS_DATA_ERR)
	return MODBUS_DATA_ERR;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 電流デマンド上限値範囲チェック							
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.3.24>												
  機能 			: 受信した電流デマンド上限設定値の範囲チェックを行う		
  呼出			: int 	chk_overup(uchar *rx_frame)							
  引数			: rx_frame	受信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK					正常								
  				: 	MODBUS_DATA_ERR		データ異常							
  備考			: 															
 ****************************************************************************/
int chk_overup(
uchar *rx_frame				// 受信フレームのポインタ
)
{
	ushort		lflg;						/// ローカルデータ：乗率
	CHG_DATA	chg_data;					/// ローカルデータ：変換データ

	/// 設定データ→ワークデータ転送 
	chg_data.cdat[3] = 0;
	chg_data.cdat[2] = 0;
	chg_data.cdat[1] = *(rx_frame + 2);	/// データ上位 
	chg_data.cdat[0] = *(rx_frame + 3);	/// データ下位 

	/// 乗率反映 
	lflg = chg_data.idat[0] & 0x4000;
	chg_data.idat[0] &= 0x3fff;
	/// 【乗率がON】 
	if (lflg != 0x0000)
	{
		//// 電流デマンド上限設定値×10
		chg_data.ldat *= 10;
	}

	/// 範囲チェック
	/// 【電流デマンド上限設定値が上限値、下限値の上限値以下】
	if (chg_data.ldat <= overupdown_data[set_mon.etr.etr1.ict])
	{
		//// 【電流デマンド上限設定値が電流デマンド下限警報設定値以上】
		if (chg_data.ldat >= set_mon.mdu.al_low_idm)
		{
			///// 正常
			///// return (OK)
			return OK;
		}
	}

	/// データ値エラーをセットする
	/// return (MODBUS_DATA_ERR)
	return MODBUS_DATA_ERR;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 電流デマンド下限値範囲チェック							
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.3.25>												
  機能 			: 受信した電流デマンド下限設定値の範囲チェックを行う		
  呼出			: int 	chk_overdown(uchar *rx_frame)						
  引数			: rx_frame	受信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK					正常								
  				: 	MODBUS_DATA_ERR		データ異常							
  備考			: 															
 ****************************************************************************/
int chk_overdown(
uchar *rx_frame				// 受信フレームのポインタ
)
{
	ushort		lflg;						/// ローカルデータ：乗率
	CHG_DATA	chg_data;					/// ローカルデータ：変換データ

	/// 設定データ→ワークデータ転送 
	chg_data.cdat[3] = 0;
	chg_data.cdat[2] = 0;
	chg_data.cdat[1] = *(rx_frame + 2);	/// データ上位 
	chg_data.cdat[0] = *(rx_frame + 3);	/// データ下位 

	/// 乗率反映 
	lflg = chg_data.idat[0] & 0x4000;
	chg_data.idat[0] &= 0x3fff;
	/// 【乗率がON】 
	if (lflg != 0x0000)
	{
		//// 電流デマンド下限値×10
		chg_data.ldat *= 10;
	}

	/// 範囲チェック
	/// 【電流デマンド下限値が上限値、下限値の上限値以下】
	if (chg_data.ldat <= overupdown_data[set_mon.etr.etr1.ict])
	{
		//// 【電流デマンド下限値が電流デマンド上限警報設定値以下】
		if (chg_data.ldat <= set_mon.mdu.al_hi_idm)
		{
			///// 正常
			///// return (OK)
			return OK;
		}
	}
	/// データ値エラーをセットする
	/// return (MODBUS_DATA_ERR)
	return MODBUS_DATA_ERR;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 電力量範囲チェック										
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.3.26>												
  機能 			: 受信した電力量/無効電力量の範囲チェックを行う				
  呼出			: int chk_whm(uchar *rx_frame)								
  引数			: rx_frame	受信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK					正常								
  				: 	MODBUS_DATA_ERR		データ異常							
  備考			: なし														
 ****************************************************************************/
int chk_whm(
uchar *rx_frame				// 受信フレームのポインタ
)
{
	CHG_DATA	chg_data;					/// ローカルデータ：変換データ

	/// 設定データ→ワークデータ転送 
	chg_data.cdat[3] = 0;
	chg_data.cdat[2] = *(rx_frame + 1);	/// データ上位 
	chg_data.cdat[1] = *(rx_frame + 2);	/// データ中位 
	chg_data.cdat[0] = *(rx_frame + 3);	/// データ下位 

	/// 【CT定格値が250A以下】
	if (set_mon.etr.etr1.ict <= CT_RATIO_250A)
	{
		//// 【指数部が0xf0】
		if (*(rx_frame + 0) == 0xf0)
		{
			///// 【電力量が999999以下】
			if (chg_data.ldat <= WH_VARH_DATA_MAX)
			{
				////// 正常
				////// return (OK)
				return OK;
			}
		}
	}
	/// 【CT定格値が400A以上】
	else
	{
		//// 【指数部が0x00】
		if (*(rx_frame + 0) == 0x00)
		{
			///// 【電力量が999999以下】
			if (chg_data.ldat <= WH_VARH_DATA_MAX)
			{
				////// 正常
				////// return (OK)
				return OK;
			}
		}
	}
	/// データ値エラーをセットする
	/// return (MODBUS_DATA_ERR)
	return MODBUS_DATA_ERR;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 日時範囲チェック											
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.3.27>												
  機能 			: 受信した年月日時分秒の範囲チェックを行う					
  呼出			: int chk_date(uchar *rx_frame)								
  引数			: rx_frame	受信フレームのポインタ							
  戻り値		: 処理結果													
  				: 	OK					正常								
  				: 	MODBUS_DATA_ERR		データ異常							
  備考			: なし														
 ****************************************************************************/
int chk_date(
uchar *rx_frame				// 受信フレームのポインタ
)
{
	uchar	ret;					/// ローカルデータ：戻り値

	ret = chk_datetime(rx_frame + 0);	/// 年月日のチェック(in bnet.c)	<B.10>

	/// 【年月日のチェックOK】
	if (ret == OK)
	{
		ret = chk_time(rx_frame + 3);	//// 時分秒のチェック(in bnet.c)	<B.11>
		//// 【時分秒のチェックOK】
		if (ret == OK)
		{
			///// 正常
			///// return (OK)
			return OK;
		}
	}

	/// データ値エラーをセットする
	/// return (MODBUS_DATA_ERR)
	return MODBUS_DATA_ERR;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: データセット処理											
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.4>													
  機能 			: 設定要求コマンド送信データの作成を行う					
  呼出			: int	set_data(void)										
  引数			: なし														
  戻り値		: 処理状態													
  				: 	MODBUS_PROC_IDLE			アイドル					
  				: 	MODBUS_PROC_MODBUS_WRITE	レジスタ書込み処理			
  				: 	MODBUS_PROC_MODBUS_SET		Modbus送信フレーム格納		
  備考			: なし														
 ****************************************************************************/
int set_data(void)
{
	int						i;				/// ローカルデータ：ループカウンタ
	int						ret;			/// ローカルデータ：戻り値
	const REG_ADR_CHG_TBL	*adr_tbl;		/// ローカルデータ：レジスタアドレス変換テーブル
	MODBUS_ANL_BUF			*anl_d;			/// ローカルデータ：レジスタ読込みファンクション解析データバッファのポインタ
	MODBUS_BASE				*modbus_rd_rx;	/// ローカルデータ：Modbus読込み受信フレームクエリーデータ

	/// 1回のメインループで最大10個分のデータを処理する
	/// Loop 1 start
	for (i = 0; i < 10; i++)
	{
		//// レジスタ一括書込みファンクション解析データバッファのポインタセット
		anl_d = &modbus_buff.buff[modbus_buff.rx_p];

		//// レジスタアドレス変換テーブルのポインタセット
		adr_tbl = &RegAdrChgTbl[anl_d->index_no];

		//// データパターンに対応する処理を行う
		//// 【データパターン】
		switch (adr_tbl->pattern)
		{
			case DATA_16BIT_SET:	///// 【16ビットセットリセット】
				set_16bit(&frame_bk.frame[anl_d->offset + 7]);						////// データセット処理(16ビットセットリセット)	<1.1.1.4.1>
				break;

			case DATA_ANLG_2BYTE:	///// 【アナログデータ(2バイト)】
				set_analog(adr_tbl->ch, &frame_bk.frame[anl_d->offset + 7]);		////// データセット処理(アナログ(2バイト))	<1.1.1.4.2>
				break;

			case DATA_ANLG_UPSET:	///// 【アナログデータ(上限値設定)】
				set_analog_upset(adr_tbl->ch, &frame_bk.frame[anl_d->offset + 7]);	////// データセット処理(アナログデータ(上限値設定))	<1.1.1.4.3>
				break;

			case DATA_ANLG_DWSET:	///// 【アナログデータ(下限値設定)】
				set_analog_dwset(adr_tbl->ch, &frame_bk.frame[anl_d->offset + 7]);	////// データセット処理(アナログデータ(下限値設定))	<1.1.1.4.4>
				break;

			case DATA_PLS_4BYTE:	///// 【パルスデータ(4バイト)】
				set_pulse_4byte(adr_tbl->ch, &frame_bk.frame[anl_d->offset + 7]);	////// データセット処理(パルスデータ(4バイト))	<1.1.1.4.5>
				break;

			case DATA_DATE_YYMM:	///// 【日時データ(年月)】
				slv_err_stat = sysinf.watch_err;									////// スレーブ異常状態セット
				set_date(adr_tbl->ch, &frame_bk.frame[anl_d->offset + 7]);			////// データセット処理(日時データ(年月日時分秒))	<1.1.1.4.6>
				break;

			default:				///// 【その他】
				////// 無処理
				break;
		}

		modbus_buff.rx_p++;
		//// 【リプライフレーム作成終了】
		if (modbus_buff.rx_p >= modbus_buff.num)
		{
			modbus_rd_rx = (MODBUS_BASE *)frame_bk.frame;
			///// 【受信フレームのアドレスが0の場合】
			if (modbus_rd_rx->address == 0)
			{
				////// ブロードキャストのためリプライを返さない
				////// return (MODBUS_PROC_IDLE)
				return MODBUS_PROC_IDLE;
			}

			///// 【日時のセットがあり、時計ICエラーが発生している場合】
			if (slv_err_stat != OFF)
			{
				////// スレーブ異常をリプライする
				ret = make_reply_err(MODBUS_SLAVE_ERR);		////// エラーリプライフレーム作成 <A.2>
				////// return (ret)
				return ret;
			}

			///// Modbus送信フレーム格納へ移行する
			///// return (MODBUS_PROC_MODBUS_SET)
			return MODBUS_PROC_MODBUS_SET;
		}
	/// Loop 1 end
	}

	/// return (MODBUS_PROC_MODBUS_WRITE)
	return MODBUS_PROC_MODBUS_WRITE;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: データセット処理(16ビットセットリセット)					
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.4.1>												
  機能 			: Modbusセットフレームに対するセット処理(16ビットセットリセ	
  				: ット)を行う												
  呼出			: void set_16bit(uchar *rx_frame)							
  引数			: rx_frame	受信フレームのポインタ							
  戻り値		: なし														
  備考			: 															
 ****************************************************************************/
void set_16bit(
uchar *rx_frame				// 受信フレームのポインタ
)
{
	uchar		bnet_frame[BNET_LEN_MAX];	/// ローカルデータ：B/NETフレーム

	/// B/NET電文を作成し、bnet.cの16ビットセット/リセットを実行させ､設定処理を行う
	bnet_frame[D3] = *(rx_frame + 0);
	bnet_frame[D4] = *(rx_frame + 1);
	bnet_frame[D5] = 0x00;
	bnet_frame[D6] = 0x00;
	InSetReset(bnet_frame);			/// 16ビットセット/リセット(bnet.cの関数)	<B.1>
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: データセット処理(アナログ(2バイト))						
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.4.2>												
  機能 			: Modbusセットフレームに対するセット処理(アナログ(2バイト))	
  		 		: を行う													
  呼出			: void set_analog(uchar ch, uchar *rx_frame)				
  引数			: ch		チャンネル										
  				: rx_frame	受信フレームのポインタ							
  戻り値		: なし														
  備考			: 															
 ****************************************************************************/
void set_analog(
uchar ch,					// チャンネル
uchar *rx_frame				// 受信フレームのポインタ
)
{
	uchar		bnet_frame[BNET_LEN_MAX];	/// ローカルデータ：B/NETフレーム

	/// B/NET電文を作成し、bnet.cのアナログ出力処理を実行させ､設定処理を行う
	bnet_frame[D3] = ch;
	bnet_frame[D4] = *(rx_frame + 0);
	bnet_frame[D5] = *(rx_frame + 1);
	InAnalogOut(bnet_frame);			/// アナログ出力処理(bnet.cの関数)	<B.2>
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: データセット処理(アナログデータ(上限値設定))				
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.4.3>												
  機能 			: Modbusセットフレームに対するセット処理(アナログ(上限値設	
  		 		: 定))を行う												
  呼出			: void set_analog_upset(uchar ch, uchar *rx_frame)			
  引数			: ch		チャンネル										
  				: rx_frame	受信フレームのポインタ							
  戻り値		: なし														
  備考			: 															
 ****************************************************************************/
void set_analog_upset(
uchar ch,					// チャンネル
uchar *rx_frame				// 受信フレームのポインタ
)
{
	uchar		bnet_frame[BNET_LEN_MAX];	/// ローカルデータ：B/NETフレーム

	/// B/NET電文を作成し、bnet.cの上限設定処理を実行させ､設定処理を行う
	bnet_frame[D3] = ch;
	bnet_frame[D4] = *(rx_frame + 2);
	bnet_frame[D5] = *(rx_frame + 3);
	set_overupdata(bnet_frame);			/// 上限設定処理(bnet.cの関数)	<B.6>
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: データセット処理(アナログデータ(下限値設定))				
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.4.4>												
  機能 			: Modbusセットフレームに対するセット処理(アナログ(下限値設	
  		 		: 定))を行う												
  呼出			: void set_analog_dwset(uchar ch, uchar *rx_frame)			
  引数			: ch		チャンネル										
  				: rx_frame	受信フレームのポインタ							
  戻り値		: なし														
  備考			: 															
 ****************************************************************************/
void set_analog_dwset(
uchar ch,					// チャンネル
uchar *rx_frame				// 受信フレームのポインタ
)
{
	uchar		bnet_frame[BNET_LEN_MAX];	/// ローカルデータ：B/NETフレーム

	/// B/NET電文を作成し、bnet.cの下限設定処理を実行させ､設定処理を行う
	bnet_frame[D3] = ch;
	bnet_frame[D4] = *(rx_frame + 2);
	bnet_frame[D5] = *(rx_frame + 3);
	set_overdowndata(bnet_frame);			/// 下限設定処理(bnet.cの関数)	<B.7>
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: データセット処理(パルスデータ(4バイト))					
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.4.5>												
  機能 			: Modbusセットフレームに対するセット処理(パルスデータ(4バイ	
  		 		: ト))を行う												
  呼出			: void set_pulse_4byte(uchar ch, uchar *rx_frame)			
  引数			: ch		チャンネル										
  				: rx_frame	受信フレームのポインタ							
  戻り値		: なし														
  備考			: 															
 ****************************************************************************/
void set_pulse_4byte(
uchar ch,					// チャンネル
uchar *rx_frame				// 受信フレームのポインタ
)
{
	uchar		bnet_frame[BNET_LEN_MAX];	/// ローカルデータ：B/NETフレーム

	/// B/NET電文を作成し、bnet.cのカウンタセット処理を実行させ､設定処理を行う
	bnet_frame[D3] = ch;

//@ [M012] 2019-03-04 変更 (渡辺) start
//	bnet_frame[D4] = (*(rx_frame + 0) & 0xf0) | (*(rx_frame + 1) & 0x0f);
    bnet_frame[D4] = (rx_frame[1] & 0x0f);
	/// 【CT定格値 <= 250】
	if (set_mon.etr.etr1.ict <= CT_RATIO_250A)
	{
        bnet_frame[D4] |= 0xf0;
	}
//@ [M012] 2019-03-04 変更 (渡辺) end
	bnet_frame[D5] = *(rx_frame + 2);
	bnet_frame[D6] = *(rx_frame + 3);
	count_set(bnet_frame);			/// カウンタセット処理(bnet.cの関数)	<B.5>
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: データセット処理(日時データ(年月日時分秒))				
  ﾓｼﾞｭｰﾙ番号	: <1.1.1.4.6>												
  機能 			: Modbusセットフレームに対するセット処理(日時データ(年月日	
  		 		: 時分秒))を行う											
  呼出			: void set_date(uchar ch, uchar *rx_frame)					
  引数			: ch		チャンネル										
  				: rx_frame	受信フレームのポインタ							
  戻り値		: なし														
  備考			: 															
 ****************************************************************************/
void set_date(
uchar ch,					// チャンネル
uchar *rx_frame				// 受信フレームのポインタ
)
{
	uchar		bnet_frame[BNET_LEN_MAX];	/// ローカルデータ：B/NETフレーム

	/// B/NET電文を作成し、bnet.cのカウンタセット処理を実行させ､設定処理を行う
	bnet_frame[D3] = ch;
	bnet_frame[D4] = *(rx_frame + 0);
	bnet_frame[D5] = *(rx_frame + 1);
	bnet_frame[D6] = *(rx_frame + 2);
	count_set(bnet_frame);			/// カウンタセット処理(bnet.cの関数)

	/// B/NET電文を作成し、bnet.cのカウンタセット処理を実行させ､設定処理を行う
	bnet_frame[D3] = ch + 1;
	bnet_frame[D4] = *(rx_frame + 3);
	bnet_frame[D5] = *(rx_frame + 4);
	bnet_frame[D6] = *(rx_frame + 5);
	count_set(bnet_frame);			/// カウンタセット処理(bnet.cの関数)
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Modbus送信処理											
  ﾓｼﾞｭｰﾙ番号	: <1.1.2>													
  機能 			: PC、PLCとの送信を行う										
  呼出			: void modbus_tx(void)										
  引数			: なし														
  戻り値		: なし														
  備考			: 															
 ****************************************************************************/
void modbus_tx(void)
{
//@ [K021-2] 2018-04-23 追加 (吉川）start
	istate_t	interrupt_flag;		/// ローカルデータ：ライブラリ指定の変数設定（割込み状態フラグ）
//@ [K021-2] 2018-04-23 追加 (吉川）end

	/// 【送信状態】
	switch (tx_proc.stat)
	{
		case MODBUS_TX_IDLE:		//// 【アイドル】
			///// クエリ受信から規定時間経過していない場合は送信開始しない
			///// 【クエリ受信から規定時間経過】
			if (ir_ta3ic != OFF)
			{
				////// 通信要求があるかどうか調べる
				////// 【要求あり(リプライなし)】
				if (bufModbusTx.stat == MODBUS_COM_STAT_NO_REPLY)
				{
					/////// Modbus送受信切替を送信に切り替える
//@ [K021-4] 2018-04-23 変更 (吉川）start
//@					p4_5 = LOW;
					MB_SEL_HIGH;
//@ [K021-4] 2018-04-23 変更 (吉川）end
					
					/////// タイマをセットする
					timer_a3_set(ModbusComInf.bps, TIM_A3_TX_WAIT);		/////// タイマ値設定(タイマA3用) <A.5>

					/////// 送信開始待ちに移行する
					tx_proc.stat = MODBUS_TX_START;
				}
			}
			break;

		case MODBUS_TX_START:		//// 【送信開始待ち】
			///// Modbus送受信切替を送信に切り替えてから規定時間経過していない場合は送信開始しない
			///// 【Modbus送受信切替を送信に切り替えてから規定時間経過】
			if (ir_ta3ic != OFF)
			{
				////// 送信フレーム送信開始
				
				////// 送信状態を送信にする
				tx_proc.stat = MODBUS_TX_ON;
				tx_proc.crc = crc_operate(CRC_DEF, bufModbusTx.tx_frame[0]);		////// CRC演算 <A.6>
				tx_proc.pos = 1;
				
//@ [K021-2] 2018-04-23 変更 (吉川）start
//@				// 送信割込み許可
//@				U7_TXEI();
//@				
//@				// UART7送信バッファレジスタにセット
//@				u7tb = bufModbusTx.tx_frame[0]; 
				////// 送信割込み許可
				UCA2IE |= UCTXIE;
				interrupt_flag = __get_interrupt_state();
				__disable_interrupt();						////// 割込み禁止
				////// 送信バッファレジスタにセット(送信割込みフラグ(UCTXIFG)もクリアされる)
				UCA2TXBUF = bufModbusTx.tx_frame[0];
				__set_interrupt_state(interrupt_flag);		////// 割込み許可
//@ [K021-2] 2018-04-23 変更 (吉川）end
				
				////// タイマカウンタ(modbus通信用:2500ms)セット
				LIB_com_tim_write_1ms(TIM_1MS_MODBUS_COM, TIM_TX_WAIT);
			}
			break;
			
		default:					//// 【送信中】
									//// 【CRC送信待ち(下位、上位)】
									//// 【送信終了時】
			///// 【Modbus通信用タイマが0の場合】
			if (LIB_com_tim_read_1ms(TIM_1MS_MODBUS_COM) <= 0)
			{
				////// 送信異常終了
//@ [K021-2] 2018-04-23 変更 (吉川）start
//@				// 送信割込み禁止
//@				U7_TXDI();
//@ 
//@				// 送信バッファ空割り込みに変更
//@				u7irs = OFF;
				interrupt_flag = __get_interrupt_state();
				__disable_interrupt();							////// 割込み禁止
				UCA2IE &= (uchar)((UCTXIE + UCTXCPTIE)^0xff);	////// 送信割込み・送信完了割込み禁止
				__set_interrupt_state(interrupt_flag);			////// 割込み許可
//@ [K021-2] 2018-04-23 変更 (吉川）end
			
				////// Modbus通信バッファを異常終了とする
				bufModbusTx.result = NG;			////// 通信結果
				bufModbusTx.stat = MODBUS_COM_STAT_END;		////// 通信終了状態
				
				////// エラー状態を送信異常にする
				ModbusErrorStat.com.bit.b0 = ON;
				
				////// modbus送受信切替を受信にする
//@ [K021-4] 2018-04-23 変更 (吉川）start
//@				p4_5 = HIGH;
				MB_SEL_LOW;
//@ [K021-4] 2018-04-23 変更 (吉川）end
			
//@ [K021-2] 2018-04-23 削除 (吉川）start	【備考】流用元は受信割込み許可処理を行っているが、受信停止状態に移行する事はない為、再度の受信割込み許可設定は不要。
//@				// 受信割込み許可
//@				U7_RXEI();
//@ [K021-2] 2018-04-23 削除 (吉川）end

				////// 送信状態をアイドルにする
				tx_proc.stat = MODBUS_TX_IDLE;
			}
			break;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Modbus受信処理											
  ﾓｼﾞｭｰﾙ番号	: <1.1.3>													
  機能 			: PC、PLCとの受信処理を行う									
  呼出			: void modbus_rx(void)										
  引数			: なし														
  戻り値		: なし														
  備考			: 															
 ****************************************************************************/
void modbus_rx(void)
{
//@ [K021-2] 2018-04-23 追加 (吉川）start
	istate_t	interrupt_flag;		/// ローカルデータ：ライブラリ指定の変数設定（割込み状態フラグ）
//@ [K021-2] 2018-04-23 追加 (吉川）end

	/// 1フレーム受信かどうか調べる
	/// 【受信状態】
	switch (rx_proc.stat)
	{
		case MODBUS_RX_IDLE:			//// 【アイドル】
			///// idleのときは何もしない
			break;
		
		case MODBUS_RX_FRAME:			//// 【1フレーム受信】
			///// 【CRCが正常の場合】
			if (rx_proc.crc == 0)
			{
				////// Modbus受信バッファの受信データに受信クエリを格納し、
				////// 受信フラグを受信ありとする
				ModbusErrorStat.com.bit.b2 = OFF;	////// CRCエラーなし
				bufModbusRx.flg = ON;			////// 受信あり
			}
			
			///// 【CRCが異常の場合】
			else
			{
				////// エラー状態をCRC異常に異常とする
				ModbusErrorStat.com.bit.b2 = ON;
			}
			
			rx_proc.pos = 0;					///// 受信データ位置をリセットする
			rx_proc.stat = MODBUS_RX_IDLE;		///// 受信状態をアイドルにする
			break;
			
		default:						//// 【ファンクション受信待ち】
										//// 【バイト数受信待ち】
										//// 【CRC上位受信待ち】
										//// 【フレーム終了待ち】
			///// タイムアウトが発生した場合、受信状態をアイドルにする
			///// 受信割込みによるデータ更新異常防止のため禁止する(重要！！！)
			///// 他電文受信時のフレーム空き検出は以下の判定と受信割込みの双方で動作する構造となっている
//@ [K021-2] 2018-04-23 変更 (吉川）start
//@			// pushc flg→popc flgは汎用性を考慮
//@			asm("pushc flg");
//@			asm("fclr i");
			interrupt_flag = __get_interrupt_state();
			__disable_interrupt();						///// 割込み禁止
//@ [K021-2] 2018-04-23 変更 (吉川）end
			///// 【タイムアウトが発生した場合】
			if (ir_ta2ic == ON)
			{
				rx_proc.pos = 0;					////// 受信データ位置をリセットする
				rx_proc.stat = MODBUS_RX_IDLE;		////// 受信状態をアイドルにする
			}
//@ [K021-2] 2018-04-23 変更 (吉川）start
//@			asm("popc flg");
			__set_interrupt_state(interrupt_flag);		///// 割込み許可
//@ [K021-2] 2018-04-23 変更 (吉川）end
			break;
		
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Modbus通信エラーLED制御									
  ﾓｼﾞｭｰﾙ番号	: <1.1.4>													
  機能 			: Modbus通信エラー時にLEDの点滅制御を行う。					
  				: また、Modbus設定スイッチ異常にてLEDを点灯する。			
  呼出			: void modbus_led_cntrol(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: 															
 ****************************************************************************/
void modbus_led_cntrol(void)
{
	/// Modbus通信用設定スイッチ判定
	/// 【Modbus通信情報エラー発生】
	if (ModbusErrorStat.inf.byte != 0x00)
	{
		//// アドレス設定及びボーレート設定値範囲外
//@ [K021-4] 2018-04-23 変更 (吉川）start
//@		p1_6 = LOW;		// LED点灯
		T_ERR_LED_ON;	// LED点灯
//@ [K021-4] 2018-04-23 変更 (吉川）end
		//// return
		return;
	}
	
	/// 【Modbus通信エラー発生 又は 時計ICエラー発生 又は 内部通信エラー発生】
	if ((ModbusErrorStat.com.byte != 0x00)
	 || (sysinf.watch_err != OFF)
	 || (sysinf.intcom_err != OFF))
	{
		//// 【Modbus通信エラーLED表示用タイマが0の場合】
		if (LIB_com_tim_read_1ms(TIM_1MS_MODBUS_LED) <= 0)
		{
//@ [K021-4] 2018-04-23 変更 (吉川）start
//@			p1_6 = ~p1_6;													// LED 反転
			///// LED 反転
			///// 【LED点灯中の場合】
			if (T_ERR_LED_STATE != OFF)
			{
				T_ERR_LED_OFF;	////// LED 消灯
			}
			///// 【LED消灯中の場合】
			else
			{
				T_ERR_LED_ON;	////// LED点灯
			}
//@ [K021-4] 2018-04-23 変更 (吉川）end
			LIB_com_tim_write_1ms(TIM_1MS_MODBUS_LED, TIM_ERR_LED_BLINK);	///// Modbus通信エラーLED表示用セット
		}
	}
	/// 【Modbus通信エラー、時計ICエラー、内部通信エラーが全て未発生】
	else
	{
//@ [K021-4] 2018-04-23 変更 (吉川）start
//@		p1_6 = HIGH;									// LED 消灯
		T_ERR_LED_OFF;									//// LED 消灯
//@ [K021-4] 2018-04-23 変更 (吉川）end
		LIB_com_tim_write_1ms(TIM_1MS_MODBUS_LED, 0);	//// Modbus通信エラーLED表示用クリア
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Modbus通信プログラム(初期化)								
  ﾓｼﾞｭｰﾙ番号	: <1.2>														
  機能 			: UART2を初期化する											
  				: モジュール間共通データを初期化する						
  呼出			: void modbus_init(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: 															
 ****************************************************************************/
void modbus_init(void)
{
//@ [K021-2] 2018-04-23 変更 (吉川）start
//@	uchar	mr_init;				/// ローカルデータ：制御レジスタ
	uchar	ctrl0_val;				/// ローカルデータ：制御レジスタ0設定値
	istate_t	interrupt_flag;		/// ローカルデータ：ライブラリ指定の変数設定（割込み状態フラグ）
//@ [K021-2] 2018-04-23 追加 (吉川）end
	
	/// 割込み禁止
//@ [K021-2] 2018-04-23 変更 (吉川）start
//@	asm("pushc flg");
//@	asm("fclr i");
	interrupt_flag = __get_interrupt_state();
	__disable_interrupt();
//@ [K021-2] 2018-04-23 変更 (吉川）end

	/// モジュール間共通データ初期化
	memset((uchar *)&ModbusComInf, 0x00, sizeof(ModbusComInf));			/// Modbus通信情報
	memset((uchar *)&ModbusErrorStat, 0x00, sizeof(ModbusErrorStat));	/// エラー情報
	memset((uchar *)&bufModbusTx, 0x00, sizeof(bufModbusTx));			/// Modbus送信バッファ
	memset((uchar *)&bufModbusRx, 0x00, sizeof(bufModbusRx));			/// Modbus受信バッファ
	memset((uchar *)&modbus_com_data, 0x00, sizeof(modbus_com_data));	/// 通常処理データ
	memset((uchar *)&modbus_buff, 0x00, sizeof(modbus_buff));			/// ファンクション解析処理データ
	memset((uchar *)&frame_bk, 0x00, sizeof(frame_bk));					/// 処理中のクエリー
	memset((uchar *)&tx_proc, 0x00, sizeof(tx_proc));					/// 送信データ
	memset((uchar *)&rx_proc, 0x00, sizeof(rx_proc));					/// 受信データ
	slv_err_stat = OFF;													/// スレーブ異常状態
//@ [K021-2] 2018-04-23 追加 (吉川）start
	ir_ta2ic = OFF;														/// タイマA2満了フラグ
	ir_ta3ic = OFF;														/// タイマA3満了フラグ
//@ [K021-2] 2018-04-23 追加 (吉川）end

	// 外部参照データ(bnet.c内)の初期化
	memset((uchar*)&normal_proc_data, 0x00, sizeof(normal_proc_data));	/// 通常処理データ
	memset((uchar*)&bnet_rx, 0x00, sizeof(bnet_rx));					/// B/NET受信データ 
	bnet_rx.reply = ON;													/// 応答有無を常に応答ありとする

//@ [K021-1] 2018-04-23 追加 (吉川）start
	makCrcTable();										/// CRCテーブルの作成 <A.7>
//@ [K021-1] 2018-04-23 追加 (吉川）end

	read_modbus_com_inf_read();							/// 通信情報読込み処理 <1.2.1>
	
//@ [K021-2] 2018-04-23 変更 (吉川）start
//@	// 割込み制御レジスタ初期化
//@	s7tic = 0x00;					// UART2送信割込み制御レジスタ	割込み禁止
//@	// 割込み制御レジスタ初期化
//@	s7ric = 0x00;					// UART2受信割込み制御レジスタ	割込み禁止
	UCA2IE &= (uchar)((UCRXIE + UCTXIE)^0xff);	/// 受信・送信割込み禁止
//@ [K021-2] 2018-04-23 変更 (吉川）end

	/// 【Modbus通信情報エラー未発生】
	if (ModbusErrorStat.inf.byte == 0x00)
	{
//@ [K021-2] 2018-04-23 変更 (吉川）start
//@		// UART7初期化
//@		// UART7送受信モードレジスタ
//@		mr_init = 0x05;					// 初期値は0x05
//@		switch (ModbusComInf.parity)
//@		{
//@			case PARITY_ODD:			// パリティビットが奇数
//@				mr_init |= 0x40;
//@				break;
//@			case PARITY_EVEN:			// パリティビットが偶数
//@				mr_init |= 0x60;
//@				break;
//@			case PARITY_NON:			// パリティビットがNON
//@			default:
//@				break;
//@		}
//@
//@		// ストップビット長が2ビットの場合
//@		if (ModbusComInf.stop_len == STOPBIT_2)
//@		{
//@			// ストップビット長選択ビットに1をセットする
//@			mr_init |= 0x10;		// パリディ許可ビット禁止:0x15
//@									// パリティビット奇数	 :0x55
//@									// パリティビット偶数	 :0x75
//@		}
//@
//@		// それ以外はストップビット長選択ビットが1ビットの場合
//@									// パリディ許可ビット禁止:0x05
//@									// パリティビット奇数	 :0x45
//@									// パリティビット偶数	 :0x65		
//@
//@		u7mr = mr_init;										// UART7モード制御レジスタ
//@		u7c0 = timer_table[ModbusComInf.bps].reg_speed;		// UART7送受信制御レジスタ0
//@		u7brg = timer_table[ModbusComInf.bps].speed;		// UART7ビットレートレジスタ
//@		u7smr = 0x00;										// UART7特殊モードレジスタ
//@
//@		// タイマ初期化
//@		tb1mr = 0x80;					// タイマモード､カウンタリリース選択:f32
//@		tb1ic = 0x01;					// 割込みレベル1
//@		
//@		ta2mr = 0x40;					// タイマモード､カウンタリリース選択:f8
//@		ta3mr = 0x40;					// タイマモード､カウンタリリース選択:f8
//@
//@		// CRC初期化
//@		crcmr = 0x01;					// CRCモードレジスタ(CRC多項式選択:X16+X15+X2+1 (CRC-16))
//@
//@		// 送信割込禁止/受信割り込み許可
//@		U7_TXDI_RXEI();
		//// <UART2初期化>
		UCA2CTL1 |= UCSWRST_L;			//// ソフトウェアリセットイネーブル

		ctrl0_val = 0;					//// 制御レジスタ0設定値 ← 初期値(パリティ無効、LSBファースト、8ビットデータ、ストップビット:1、USCIモード:UARTモード、同期モード:非同期)

		//// 【パリティビット】
		switch (ModbusComInf.parity)
		{
			case PARITY_ODD:			///// 【ODD】
				ctrl0_val |= UCPEN_H;				////// 制御レジスタ0設定値 ← パリティ有効、奇数パリティ
				break;
			case PARITY_EVEN:			///// 【EVEN】
				ctrl0_val |= (UCPEN_H + UCPAR_H);	////// 制御レジスタ0設定値 ← パリティ有効、偶数パリティ
				break;
			default:					///// 【NON】
				////// 処理なし
				break;
		}

		//// 【ストップビットが2の場合】
		if (ModbusComInf.stop_len == STOPBIT_2)
		{
			ctrl0_val |= UCSPB_H;		///// 制御レジスタ0設定値 ← ストップビット:2
		}

		//// 制御レジスタ0(UCA2CTL0) ← 制御レジスタ0設定値
		UCA2CTL0 = ctrl0_val;

		//// 制御レジスタ1(UCA2CTL1)設定 (クロック:SMCLK、UCRXEIE(1)、UCBRKIE(1)、UCSWRST(1))
		UCA2CTL1 = (UCSSEL1_L + UCRXEIE_L + UCBRKIE_L + UCSWRST_L);

		//// ボーレート制御レジスタ設定
		UCA2BR0 = timer_table[ModbusComInf.bps].baudrate_lower;
		UCA2BR1 = timer_table[ModbusComInf.bps].baudrate_upper;

		UCA2MCTLW = 0;							//// 変調制御レジスタ ← 0(未使用)
		UCA2STATW = 0;							//// ステータスレジスタ ← 0クリア

		UCA2CTL1 &= (uchar)(UCSWRST_L^0xff);	//// ソフトウェアリセットディセーブル

		UCA2IFG &= (uchar)(UCTXIFG^0xff);		//// 送信割込み要求フラグクリア
		UCA2IFG &= (uchar)(UCRXIFG^0xff);		//// 受信割込み要求フラグクリア

		UCA2IE |= UCRXIE;						//// 受信割込み許可

		//// <タイマ初期化>
		//// タイマA0初期化
		// 【備考】送信完了後の485ゲート切り替え処理用(500us待ち)で使用。500us設定時の誤差:18.798828125us(1/32.768K*17(タイマ値)=518.798828125us)
		TA0CTL = (TASSEL0 + TACLR + TAIE);	//// 制御レジスタ設定
											//// (ACLK/分周比1/停止モード/リセット/割込み許可)
		TA0CCR0 = 0;						//// タイマ値:0(停止)
		//// タイマA2初期化
		// 【備考】受信時の受信間隔(3.5キャラ)Waitで使用。誤差最大：30.517578125us
		TA2CTL = (TASSEL0 + TACLR + TAIE);	//// 制御レジスタ設定
											//// (ACLK/分周比1/停止モード/リセット/割込み許可)
		TA2CCR0 = 0;						//// タイマ値:0(停止)
		//// タイマA3初期化
		// 【備考】受信完了後の3.5キャラWaitとその後の送信開始Wait(20ms)で使用。誤差最大：30.517578125us
		TA3CTL = (TASSEL0 + TACLR + TAIE);	//// 制御レジスタ設定
											//// (ACLK/分周比1/停止モード/リセット/割込み許可)
		TA3CCR0 = 0;						//// タイマ値:0(停止)
//@ [K021-2] 2018-04-23 変更 (吉川）end
	}

	/// 割込み許可
//@ [K021-2] 2018-04-23 変更 (吉川）start
//@	asm("popc flg");
	__set_interrupt_state(interrupt_flag);
//@ [K021-2] 2018-04-23 変更 (吉川）end
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: Modbus通信情報読込み処理									
  ﾓｼﾞｭｰﾙ番号	: <1.2.1>													
  機能 			: Modbusアドレス､ボーレート設定､ストップビット設定､パリティ	
  				: 設定をリードし､Modbsu通信情報を決定する					
  呼出			: void read_modbus_com_inf_read(void)						
  引数			: なし														
  戻り値		: なし														
  備考			: 															
 ****************************************************************************/
void read_modbus_com_inf_read(void)
{
	uchar	dat1;				/// ローカルデータ：Modbus通信情報

	/// アドレス設定
//@ [K020] 2018-04-23 変更 (吉川）start
//@	dat1 = LIB_port_3rd((uchar *)&p0);
	dat1 = LIB_port_read((uchar *)&P7IN);
//@ [K020] 2018-04-23 変更 (吉川）end
	ModbusComInf.address = ~dat1 & 0x7f;
	
	/// ボーレート、ストップビット、パリティ設定
//@ [K020] 2018-04-23 変更 (吉川）start
//@	dat1 = LIB_port_3rd((uchar *)&p2);
	dat1 = LIB_port_read((uchar *)&P6IN);
//@ [K020] 2018-04-23 変更 (吉川）end
	dat1 = ~dat1;
//@ [K021-2] 2018-04-23 変更 (吉川）start
//@	ModbusComInf.bps = (dat1 >> 4) & 0x07;				// ボーレート設定
//@	ModbusComInf.parity = dat1 & 0x03;					// パリティビット長設定
//@	ModbusComInf.stop_len = (dat1 >> 2) & 0x01;			// ストップビット長設定
	ModbusComInf.bps = (dat1 & 0x07);					/// ボーレート設定
	///【SWB_P6.4がONの場合】
	if (((dat1 >> 4) & 0x01) == 0x01)
	{
		////【SWA_P6.3がONの場合】
		if (((dat1 >> 3) & 0x01) == 0x01)
		{
			///// パリティビット長設定をEVENとする。
			ModbusComInf.parity = PARITY_EVEN;
		}
		////【SWA_P6.3がOFFの場合】
		else
		{
			///// パリティビット長設定をODDとする。
			ModbusComInf.parity = PARITY_ODD;
		}
	}
	///【SWB_P6.4がOFFの場合】
	else
	{
		//// パリティビット長設定をNONとする。
		ModbusComInf.parity = PARITY_NON;
	}
	ModbusComInf.stop_len = (dat1 >> 5) & 0x01;			/// ストップビット長設定
//@ [K021-2] 2018-04-23 変更 (吉川）end

	/// 通信情報範囲チェック
	/// アドレス範囲チェック
	/// 【アドレス：0、248～255】
	if ((ModbusComInf.address < ADDRESS_MIN) || (ModbusComInf.address > ADDRESS_MAX))
	{
		//// エラー状態(Modbus通信情報エラー(設定スイッチ異常(アドレス))をエラー発生中にする
		ModbusErrorStat.inf.bit.b0 = ON;
	}
	/// ボーレート範囲チェック
	/// 【ボーレート：5～7】
	if (ModbusComInf.bps > MODBUS_BPS_38400)
	{
		//// エラー状態(Modbus通信情報エラー(設定スイッチ異常(ボーレート))をエラー発生中にする
		ModbusErrorStat.inf.bit.b1 = ON;
	}
//@ [K021-2] 2018-07-12 削除(三並) start
//@	/// パリティ範囲チェック
//@	/// 【パリティ：3】
//@	if (ModbusComInf.parity > PARITY_ODD)
//@	{
//@		//// エラー状態(Modbus通信情報エラー(設定スイッチ異常(パリティ))をエラー発生中にする
//@		ModbusErrorStat.inf.bit.b2 = ON;
//@	}
//@ [K021-2] 2018-07-12 削除(三並) end
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 送信割込み												
  ﾓｼﾞｭｰﾙ番号	: <1.3>														
  機能 			: 送信割込み処理を行う										
  呼出			: void modbus_tx_int(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: 															
 ****************************************************************************/
//@ [K020] 2018-04-23 削除 (吉川）start
//@#pragma INTERRUPT modbus_tx_int
//@ [K020] 2018-04-23 削除 (吉川）end
void modbus_tx_int(void)
{
	uchar	tx_d;	/// ローカルデータ：送信データ
	
	/// 【送信状態】
	switch (tx_proc.stat)
	{
		//// 【送信状態が送信の場合】
		case MODBUS_TX_ON:
			///// CRCを計算する
			///// 送信データ取出し
			tx_d = bufModbusTx.tx_frame[tx_proc.pos];
			
			///// CRC計算
			tx_proc.crc = crc_operate(tx_proc.crc, tx_d);		///// CRC演算 <A.6>
			tx_proc.pos++;
			
			///// 次送信ワードがCRCかどうか調べる
			///// 【次送信ワードがCRC】
			if (tx_proc.pos == (bufModbusTx.len - 2))
			{
				////// 送信状態をCRC送信待ち(下位)にする
				tx_proc.stat = MODBUS_TX_CRC_LO_WAIT;
			}
			break;
			
		//// 【CRC下位送信待ちだった場合】
		case MODBUS_TX_CRC_LO_WAIT:
			///// CRC(下位)を求める
			tx_d = (tx_proc.crc & 0x00ff);
			
			tx_proc.stat = MODBUS_TX_CRC_HI_WAIT;
			break;
		
		//// 【CRC上位送信待ちだった場合】
		case MODBUS_TX_CRC_HI_WAIT:
			///// CRC(上位)を求め、送信データに格納する
			///// CRCを計算する
			tx_d = (tx_proc.crc >> 8);
			
			///// 送信終了待ちに移行する
			tx_proc.stat = MODBUS_TX_END;
			break;
			
		//// 【送信終了待ちの場合】
		case MODBUS_TX_END:
//@ [K021-2] 2018-04-23 変更 (吉川）start
//@			// 送信完了割り込みに変更
//@			u7irs = ON;
			UCA2IE &= (uchar)(UCTXIE^0xff);			///// 送信割込み禁止
			UCA2IFG &= (uchar)(UCTXCPTIFG^0xff);	///// 送信完了割込みフラグクリア
			UCA2IE |= UCTXCPTIE;					///// 送信完了割込み許可
//@ [K021-2] 2018-04-23 変更 (吉川）end
			
			///// 送信完了待ちに移行する
			tx_proc.stat = MODBUS_TX_EMPTY;
			///// return
			return;

		//// 【送信完了待ちの場合】
		default:
			///// エラー状態(Modbus通信エラー(送信異常))を正常とする
			ModbusErrorStat.com.bit.b0 = OFF;
			
			///// Modbus通信バッファを正常終了とする
			bufModbusTx.result = OK;					///// 通信結果
			bufModbusTx.stat = MODBUS_COM_STAT_END;		///// 通信状態
			
//@ [K021-2] 2018-04-23 変更 (吉川）start
//@			// 送信割込み禁止
//@			U7_TXDI();
//@			
//@			// 送信バッファ空割り込みに変更
//@			u7irs = OFF;
			UCA2IE &= (uchar)(UCTXCPTIE^0xff);			///// 送信完了割込み禁止
//@ [K021-2] 2018-04-23 変更 (吉川）end
			
			///// 485ゲートを受信切替え待ち(500μsec)
//@ [K021-2] 2018-04-23 変更 (吉川）start
//@			tb1 = B1TIMER_C_VAL;
//@			tb1s = ON;
			timer_a0_set();		///// タイマ値格納関数(タイマA0)	<A.8>
//@ [K021-2] 2018-04-23 変更 (吉川）end
			///// return
			return;
	}
	
	/// 送信バッファレジスタに書込む
//@ [K021-2] 2018-04-23 変更 (吉川）start
//@	u7tb = tx_d;
	UCA2TXBUF = tx_d;
//@ [K021-2] 2018-04-23 変更 (吉川）end
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 受信割込み												
  ﾓｼﾞｭｰﾙ番号	: <1.4>														
  機能 			: 受信割込み処理を行う										
  呼出			: void modbus_rx_int(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: 															
 ****************************************************************************/
//@ [K020] 2018-04-23 削除 (吉川）start
//@#pragma INTERRUPT modbus_rx_int
//@ [K020] 2018-04-23 削除 (吉川）end
void modbus_rx_int(void)
{
//@ [K021-2] 2018-04-23 変更 (吉川）start
//@	uint		rd_rb;		// 受信バッファレジスタ読値
	uint		rx_sts;		/// ローカルデータ：受信ステータス
//@ [K021-2] 2018-04-23 変更 (吉川）end
	uchar		rx_d;		/// ローカルデータ：受信データ

//@ [K021-2] 2018-04-23 削除 (吉川）start
//@	// 伝送タイプがB/NETの場合、B/NET送受信割込みを実行する
//@	if (sysinf.com_type == SYS_BNET)
//@	{
//@		bnet_trx_int();		// B/NET送受信割込み <B.12> 
//@		return;
//@	}
//@ [K021-2] 2018-04-23 削除 (吉川）end

//@ [K021-2] 2018-04-23 変更 (吉川）start
//@	// 受信バッファレジスタリード
//@	rd_rb = u7rb;
	/// 受信ステータスと受信データをリード
	rx_sts = UCA2STATW;
	rx_d = UCA2RXBUF;
//@ [K021-2] 2018-04-23 変更 (吉川）end

//@ [K021-2] 2018-04-23 変更 (吉川）start
//@	// 受信エラーチェック
//@	if ((rd_rb & 0x8000) != 0x0000)
//@	{
//@		// エラーフラグクリア
//@		u7c1 = 0x01;
//@		u7c1 = 0x05;
//@		
//@		// エラー状態(Modbus通信エラー(クエリー異常)をエラー発生中にする
//@		ModbusErrorStat.com.bit.b1 = ON;
//@		return;
//@	}
	/// 受信エラーチェック
	if ((rx_sts & UCRXERR) != OFF)
	{
		/// 【受信エラーあり】
		//// エラー状態(Modbus通信エラー(クエリー異常)をエラー発生中にする
		ModbusErrorStat.com.bit.b1 = ON;
		// 【備考】受信データリードでUCRXERRはクリアされる為、エラーフラグのクリアは不要
		//// return
		return;
	}
//@ [K021-2] 2018-04-23 変更 (吉川）end

	/// 受信エラーがない場合はエラー状態(Modbus通信エラー(クエリー異常)を正常にする
	ModbusErrorStat.com.bit.b1 = OFF;
	
//@ [K021-2] 2018-04-23 削除 (吉川）start
//@	// 受信データセット
//@	rx_d = (uchar)rd_rb;
//@ [K021-2] 2018-04-23 削除 (吉川）end
	
	/// 【フレーム終了待ちの場合】
	if (rx_proc.stat == MODBUS_RX_FRAME_END_WAIT)
	{
		//// 【タイムアウトが発生したとき】
		if (ir_ta2ic == ON)
		{
			rx_proc.stat = MODBUS_RX_IDLE;			///// 受信状態をアイドルにする
			rx_proc.pos = 0;						///// 受信データ位置をリセットする
		}
		//// 【タイムアウトが発生しなかった場合】
		else
		{
			///// タイマをセットする
			timer_a2_set(ModbusComInf.bps);		///// タイマ値設定(タイマA2用) <A.4>
			///// return
			return;
		}
	}
	
	/// タイマをセットする
	timer_a2_set(ModbusComInf.bps);		/// タイマ値設定(タイマA2用) <A.4>
	
	/// 受信状態毎に処理を分岐する
	switch (rx_proc.stat)
	{
		case MODBUS_RX_IDLE:		//// 【アイドル】
			///// 【自アドレスの場合】
			if ((rx_d == 0) || (rx_d == ModbusComInf.address))
			{
				////// CRCの初期値を代入する
				rx_proc.crc = CRC_DEF;
				
				////// 受信状態をファンク待ちにする
				rx_proc.stat = MODBUS_RX_FUNC_WAIT;
			}
			///// 【自アドレス以外の場合】
			else
			{
				////// 受信状態をフレーム終了待ちにする
				rx_proc.stat = MODBUS_RX_FRAME_END_WAIT;
				////// return
				return;
			}
			break;
			
		case MODBUS_RX_FUNC_WAIT:	//// 【ファンクション受信待ちの場合】
			///// 【ファンクション】
			switch (rx_d)
			{
				////// 【一括書き込みの場合】
				case MODBUS_FUNC_WRITE_ALL:
					/////// 受信状態をバイト数受信待ちにする
					rx_proc.stat = MODBUS_RX_BYTE_WAIT;
					break;
				
				////// 【一括書き込みでない場合】
				default:
					/////// 受信フレーム長を決定する
					bufModbusRx.len = 8;
				
					/////// 受信状態をCRC受信待ちにする
					rx_proc.stat = MODBUS_RX_CRC_WAIT;
					break;
			}
			break;
			
		case MODBUS_RX_BYTE_WAIT:	//// 【バイト数受信待ちの場合】
			///// 【受信ワードがバイト数の場合】
			if (rx_proc.pos == BYTE_POS)
			{
				////// 受信フレーム長決定
				////// 受信ワードをint型にキャストしたあと、
				////// 受信フレーム長を設定する
				bufModbusRx.len = ((uint)rx_d + 9);
				
				////// 受信状態をCRC受信待ちにする
				rx_proc.stat = MODBUS_RX_CRC_WAIT;
			}
			break;
			
		case MODBUS_RX_CRC_WAIT:	//// 【CRC受信待ち】
			///// 【受信ワードがCRC(上位)の場合】
			if (rx_proc.pos == (bufModbusRx.len - 1))
			{
				////// 受信状態をフレーム受信にする
				rx_proc.stat = MODBUS_RX_FRAME;
				
				////// タイマ3に3.5キャラクタ分セットする
				timer_a3_set(ModbusComInf.bps, 0);		////// タイマ値設定(タイマA3用) <A.5>
			}
			break;
	}
	
	/// 受信ワードを1ワード格納する
	bufModbusRx.frame[rx_proc.pos] = rx_d;	
	rx_proc.pos++;
	
	/// CRCを計算する
	rx_proc.crc = crc_operate(rx_proc.crc,rx_d);		/// CRC演算 <A.6>
}

//@ [K021-2] 2018-04-23 変更 (吉川）start
//@#pragma INTERRUPT timb1_int
//@/****************************************************************************/
//@/*	ﾓｼﾞｭｰﾙ名	:	B1割込み処理											*/
//@/*	ﾓｼﾞｭｰﾙ番号	:	<1.5>													*/
//@/*	機能		:	485ｹﾞｰﾄ切り替えを行う。									*/
//@/*	呼出し		:	void timb1_int(void)									*/
//@/*	引数		:	なし													*/
//@/*	返値		:	なし													*/
//@/* 備考			: なし														*/
//@/****************************************************************************/
//@void timb1_int(void)
//@{
//@	tb1s = OFF;			// カウントストップ
//@
//@	// modbus送受信切替を受信にする
//@	p4_5 = HIGH;		// 485ゲートを受信	
//@
//@	// 受信割込み許可
//@	U7_RXEI();
//@
//@	// 送信状態をアイドルにする
//@	tx_proc.stat = MODBUS_TX_IDLE;
//@}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: タイマA0割込み処理										
  ﾓｼﾞｭｰﾙ番号	: <1.5>														
  機能			: 485ゲート切り替えを行う。									
  呼出し		: void modbus_timer_a0_int(void)							
  引数			: なし														
  返値			: なし														
  備考			: なし														
 ****************************************************************************/
void modbus_timer_a0_int(void)
{
	/// 割込みフラグクリア
	TA0CTL &= ~TAIFG;

	/// タイマA0停止(タイマ値←0)
	TA0CCR0 = 0;

	/// modbus送受信切替を受信にする
	MB_SEL_LOW;		/// 485ゲートを受信

	// 【備考】流用元は受信割込み許可処理を行っているが、受信停止状態に移行する事はない為、再度の受信割込み許可設定は不要。

	/// 送信状態をアイドルにする
	tx_proc.stat = MODBUS_TX_IDLE;
}
//@ [K021-2] 2018-04-23 変更 (吉川）end

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: レジスタアドレス変換テーブル検索							
  ﾓｼﾞｭｰﾙ番号	: <A.1>														
  機能 			: 一致したインデックスを返す								
  呼出			: int	register_read_buff(ushort address)					
  引数			: address	レジスタアドレス								
  戻り値		: 検索した変換テーブルのインデックス(エラー：-1)			
  備考			: なし														
 ****************************************************************************/
int register_read_buff(
ushort address				// レジスタアドレス
)
{
	int		low, high;			/// ローカルデータ：検索範囲の上限、下限
	int		index;				/// ローカルデータ：レジスタアドレス変換データのインデックス
	
	/// 変数の初期化
	low = 0;
	high = (sizeof(RegAdrChgTbl) / sizeof(REG_ADR_CHG_TBL)) - 1;
	
	/// Loop 1 start
	while (low <= high)
	{
		index = ((low + high) / 2);
		
		//// 【レジスタが見つかった場合】
		if (address == RegAdrChgTbl[index].reg_adr)
		{
			///// return (index)
			return index;
		}
		//// 【addressがRegAdrChgTbl[index].reg_adrより小さい場合】
		else if (address < RegAdrChgTbl[index].reg_adr)
		{
			high = index - 1;
		}
		//// 【addressがRegAdrChgTbl[index].reg_adrより大きい場合】
		else
		{
			low = index + 1;
		}
	/// Loop 1 end
	}
	
	/// 見つからなかった場合
	/// return (-1)
	return -1;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: エラーリプライフレーム作成								
  ﾓｼﾞｭｰﾙ番号	: <A.2>														
  機能 			: Modbusエラーフレームを作成する							
  呼出			: int make_reply_err(uchar err_code)						
  引数			: err_code		エラーコード								
  戻り値		: 処理状態													
  				: 	MODBUS_PROC_IDLE			アイドル					
  				: 	MODBUS_PROC_MODBUS_SET		Modbus送信フレーム格納		
  備考			: 															
 ****************************************************************************/
int make_reply_err(
uchar err_code				// エラーコード
)
{
	ERROR_RESPONSE		*err_response;		/// ローカルデータ：エラーレスポンスのポインタ
	MODBUS_BASE			*modbus_rd_rx;		/// ローカルデータ：Modbus読込み受信フレームクエリーデータ

	/// エラー状態(Modbus通信エラーをエラー発生中とする
	/// 【エラーコード】
	switch (err_code)
	{
		case MODBUS_ERR_ILLEGAL:		//// 【イリーガル異常】
			///// エラー状態(Modbus通信エラー(イリーガル異常)をエラー発生中にする
			ModbusErrorStat.com.bit.b3 = ON;
			break;
		
		case MODBUS_ERR_RG_ADRESS:		//// 【アドレス異常】
			///// エラー状態(Modbus通信エラー(アドレス異常)をエラー発生中にする
			ModbusErrorStat.com.bit.b4 = ON;
			break;
		
		case MODBUS_DATA_ERR:			//// 【データエラー】
			///// エラー状態(Modbus通信エラー(データエラー)をエラー発生中にする
			ModbusErrorStat.com.bit.b5 = ON;
			break;

		case MODBUS_SLAVE_BUSY:			//// 【スレーブBusy】
			///// エラー状態(Modbus通信エラー(スレーブBusy)をエラー発生中にする
			ModbusErrorStat.com.bit.b6 = ON;
			break;

		default:						//// 【その他】
			///// 無処理
			break;
	}

	/// Modbus受信フレームセット
	modbus_rd_rx = (MODBUS_BASE *)frame_bk.frame;
	/// 【受信フレームのアドレスが0の場合】
	if (modbus_rd_rx->address == 0)
	{
		//// ブロードキャストのためリプライを返さない
		//// return (MODBUS_PROC_IDLE)
		return MODBUS_PROC_IDLE;
	}

	/// Modbus受信フレームセット
	err_response = (ERROR_RESPONSE *)modbus_com_data.modbus_tx.tx_frame;
	err_response->address = modbus_rd_rx->address;					/// アドレス
	err_response->function = (modbus_rd_rx->function | 0x80);		/// エラーファンクションコード
	err_response->error_cd = err_code;								/// エラーコード
	modbus_com_data.modbus_tx.len = sizeof(ERROR_RESPONSE);
	/// return (MODBUS_PROC_MODBUS_SET)
	return MODBUS_PROC_MODBUS_SET;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 2バイトスワップ											
  ﾓｼﾞｭｰﾙ番号	: <A.3>														
  機能 			: int型の数値のバイトスワップを行う							
  呼出			: ushort	byte2_swap(uchar *src)							
  引数			: uchar *src 変換する値										
  戻り値		: 変換した値												
  備考			: 															
 ****************************************************************************/
ushort byte2_swap(
uchar *src					// 変換する値
)
{
	CHG_DATA			chg_data;	/// ローカルデータ：変換データ

	chg_data.idat[0] = 0;

	chg_data.cdat[0] = *(src + 1);
	chg_data.cdat[1] = *(src + 0);
	
	/// return (chg_data.idat[0])
	return chg_data.idat[0];
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: タイマ値格納関数(タイマA2)								
  ﾓｼﾞｭｰﾙ番号	: <A.4>														
  機能 			: タイマA2にタイマ値の格納を行う							
  呼出			: void timer_a2_set(uchar bps)								
  引数			: bps 通信速度												
  戻り値		: なし														
  備考			: 受信時の受信間隔(3.5キャラ)Waitで使用						
 ****************************************************************************/
void timer_a2_set(
uchar bps					// 通信速度
)
{
//@ [K021-2] 2018-04-23 変更 (吉川）start
//@	// 割込み禁止
//@	asm("pushc flg");
//@	asm("fclr i");
//@	
//@	ta2s = OFF;								// カウント開始フラグをカウント停止にする
//@	ir_ta2ic = OFF;							// 割込み制御レジスタの割込み要求ビットをクリアする
//@
//@	ta2 = timer_table[bps].timer;			// タイマ値をセットする
//@
//@	ta2s = ON;								// カウント開始フラグをカウント開始にする
//@	
//@	// 割込み許可
//@	asm("popc flg");
	istate_t	interrupt_flag;		/// ローカルデータ：ライブラリ指定の変数設定（割込み状態フラグ）

	/// 割込み禁止
	interrupt_flag = __get_interrupt_state();
	__disable_interrupt();

	/// タイマA2満了フラグ ← OFF
	ir_ta2ic = OFF;

	/// タイマA2初期化
	TA2CTL = (TASSEL0 + TACLR + TAIE);	/// 制御レジスタ設定
										/// (ACLK/分周比1/停止モード/リセット/割込み許可)
	/// タイマA2開始
	TA2CCR0 = timer_table[bps].timer;	/// タイマ値←通信速度別のタイマ値(3.5キャラクタ分)
	TA2CTL |= TACLR;					/// 制御レジスタ設定(リセット) 
	TA2CTL |= MC0;						/// 制御レジスタ設定(アップモード)
	TA2CTL &= ~TAIFG;					/// 割込みフラグクリア
	/// 割込み許可
	__set_interrupt_state(interrupt_flag);
//@ [K021-2] 2018-04-23 変更 (吉川）end
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: タイマ値格納関数(タイマA3)								
  ﾓｼﾞｭｰﾙ番号	: <A.5>														
  機能 			: タイマA3にタイマ値の格納を行う							
  呼出			: void timer_a3_set(uchar bps, uint tim_cnt)				
  引数			: bps 通信速度												
  				: tim_cntタイマ値											
  				: 	タイマ値≠0の場合この値をセットする。					
  戻り値		: なし														
  備考			: 受信完了後の3.5キャラWaitとその後の送信開始Wait(20ms)で使用
 ****************************************************************************/
void timer_a3_set(
uchar bps,					// 通信速度
uint tim_cnt				// タイマ値
)
{
//@ [K021-2] 2018-04-23 変更 (吉川）start
//@	// 割込み禁止
//@	asm("pushc flg");
//@	asm("fclr i");
//@	
//@	ta3s = OFF;								// カウント開始フラグをカウント停止にする
//@	ir_ta3ic = OFF;							// 割込み制御レジスタの割込み要求ビットをクリアする
//@
//@	if (tim_cnt == 0)
//@	{
//@		ta3 = timer_table[bps].timer;		// タイマ値をセットする
//@	}
//@	else
//@	{
//@		ta3 = tim_cnt;						// タイマ値をセットする
//@	}
//@
//@	ta3s = ON;								// カウント開始フラグをカウント開始にする
//@	
//@	// 割込み許可
//@	asm("popc flg");
	istate_t	interrupt_flag;		/// ローカルデータ：ライブラリ指定の変数設定（割込み状態フラグ）

	/// 割込み禁止
	interrupt_flag = __get_interrupt_state();
	__disable_interrupt();

	/// タイマA3満了フラグ ← OFF
	ir_ta3ic = OFF;

	/// タイマA3初期化
	TA3CTL = (TASSEL0 + TACLR + TAIE);		/// 制御レジスタ設定
											/// (ACLK/分周比1/停止モード/リセット/割込み許可)
	/// タイマA3開始
	if (tim_cnt == 0)
	{
		/// 【タイマ値＝0】
		TA3CCR0 = timer_table[bps].timer;	//// タイマ値←通信速度別のタイマ値(3.5キャラクタ分)
	}
	else
	{
		/// 【タイマ値≠0】
		TA3CCR0 = tim_cnt;					//// タイマ値←引数(タイマ値)
	}
	TA3CTL |= TACLR;						/// 制御レジスタ設定(リセット) 
	TA3CTL |= MC0;							/// 制御レジスタ設定(アップモード)
	TA3CTL &= ~TAIFG;						/// 割込みフラグクリア
	/// 割込み許可
	__set_interrupt_state(interrupt_flag);
//@ [K021-2] 2018-04-23 変更 (吉川）end
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: CRC算出													
  ﾓｼﾞｭｰﾙ番号	: <A.6>														
  機能 			: CRCの演算を行う											
  呼出			: void crc_operate(uint crcValue,uchar chr)					
  引数			: crcValue	:CRC値											
  				: chr		:データ											
  戻り値		: CRC値														
  備考			: 															
 ****************************************************************************/
uint crc_operate(
uint crcValue,				// CRC値
uchar chr					// データ
)
{
//@ [K021-1] 2018-04-23 変更 (吉川）start
//@//	return ((crcValue >> 8) ^ crc_table[(crcValue ^ chr) & 0xff]);
//@
//@	crcd = crcValue;	// CRCデータレジスタにCRC値をセット
//@	crcin = chr;		// CRCインプットレジスタにデータをセット
//@	asm("nop");			// 2サイクル待ち
//@	asm("nop");
//@
//@	return crcd;		// CRCデータレジスタを戻り値とする
	/// return (CRC値)
	return ((crcValue >> 8) ^ crc_table[(crcValue ^ chr) & 0xff]);
//@ [K021-1] 2018-04-23 変更 (吉川）end
}

//@ [K021-1] 2018-04-23 追加 (吉川）start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: CRCテーブル作成プログラム									
  ﾓｼﾞｭｰﾙ番号	: <A.7>														
  機能 			: CRCテーブルの作成を行う									
  呼出			: void makCrcTable(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: 															
 ****************************************************************************/
void makCrcTable(void)
{
	ushort i,j,r;
	/// Loop 1 start
	for (i = 0;i < CRC_TABLE_SIZE;i++)
	{
		r = i;
		//// Loop 2 start
		for (j = 0; j < 8; j++)
		{
			if ((r & 0x0001) != 0x0000)
			{
				r = (r >> 1) ^ CRCPOLY;
			}
			
			else
			{
				r >>= 1;
			}
		//// Loop 2 end
		}
		crc_table[i] = r;
	/// Loop 1 end
	}
}
//@ [K021-1] 2018-04-23 追加 (吉川）end

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: Modbusアドレス取得										
   ﾓｼﾞｭｰﾙ番号	: 1.6														
   機能 		: Modbusアドレスを取得する									
   呼出			: uchar get_modbus_address(uchar* p_address)				
   引数			: p_address：アドレス格納先ポインタ							
   戻り値		: チェック結果(ON:アドレス有効,OFF:アドレス無効)			
   備考			: なし														
 ****************************************************************************/
uchar get_modbus_address(
uchar* p_address			// アドレス格納先ポインタ
)
{
	/// Modbus通信情報読込み状態
	/// 【Modbus通信情報エラー未発生】
	if (ModbusErrorStat.inf.byte == 0x00)
	{
		*p_address = ModbusComInf.address;
		//// return (ON)
		return ON;
	}

	/// その他
	/// return (OFF)
	return OFF;
}

//@ [K021-2] 2018-04-23 追加 (吉川）start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: タイマ値格納関数(タイマA0)								
  ﾓｼﾞｭｰﾙ番号	: <A.8>														
  機能 			: タイマA0にタイマ値の格納を行う							
  呼出			: void timer_a0_set(uchar bps)								
  引数			: なし														
  戻り値		: なし														
  備考			: 485ゲート切り替え処理用のタイマ							
 ****************************************************************************/
void timer_a0_set(void)
{
	istate_t	interrupt_flag;		/// ローカルデータ：ライブラリ指定の変数設定（割込み状態フラグ）

	/// 割込み禁止
	interrupt_flag = __get_interrupt_state();
	__disable_interrupt();

	/// タイマA0初期化
	TA0CTL = (TASSEL0 + TACLR + TAIE);	/// 制御レジスタ設定
										/// (ACLK/分周比1/停止モード/リセット/割込み許可)
	/// タイマA0開始
	TA0CCR0 = 17;					/// タイマ値←17 (1/32.768K*17=518.798828125us)
	TA0CTL |= TACLR;					/// 制御レジスタ設定(リセット) 
	TA0CTL |= MC0;						/// 制御レジスタ設定(アップモード)
	TA0CTL &= ~TAIFG;					/// 割込みフラグクリア
	/// 割込み許可
	__set_interrupt_state(interrupt_flag);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: タイマA2割込み処理										
  ﾓｼﾞｭｰﾙ番号	: <1.7>														
  機能			: タイマを停止、タイマ満了フラグONを行う。					
  呼出し		: void modbus_timer_a2_int(void)							
  引数			: なし														
  返値			: なし														
  備考			: 受信時の受信間隔(3.5キャラ)Waitで使用						
 ****************************************************************************/
void modbus_timer_a2_int(void)
{
	/// 割込みフラグクリア
	TA2CTL &= ~TAIFG;
	/// タイマA2停止(タイマ値←0)
	TA2CCR0 = 0;
	/// タイマA2満了フラグ ← ON
	ir_ta2ic = ON;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: タイマA3割込み処理										
  ﾓｼﾞｭｰﾙ番号	: <1.8>														
  機能			: タイマを停止、タイマ満了フラグONを行う。					
  呼出し		: void modbus_timer_a3_int(void)							
  引数			: なし														
  返値			: なし														
  備考			: 受信完了後の3.5キャラWaitとその後の送信開始Wait(20ms)で使用
 ****************************************************************************/
void modbus_timer_a3_int(void)
{
	/// 割込みフラグクリア
	TA3CTL &= ~TAIFG;
	/// タイマA3停止(タイマ値←0)
	TA3CCR0 = 0;
	/// タイマA3満了フラグ ← ON
	ir_ta3ic = ON;
}
//@ [K021-2] 2018-04-23 追加 (吉川）end

//@ [K020] 2018-04-23 追加 (吉川）end
