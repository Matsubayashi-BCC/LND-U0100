/****************************************************************/
/*																*/
/*	機種名		：電子式遮断器用MDU「計測表示ユニット」部		*/
/*				：												*/
/*	ファイル名	：in_com.h										*/
/*	処理名		：内部通信プログラム用ヘッダファイル			*/
/*																*/
/*	作成日		：2014-10-06 吉井								*/
/*																*/
/*	改定[-]		：xxxx-xx-xx			 						*/
/*																*/
/*																*/
/****************************************************************/
/********************************************************************/
/*	＜改定履歴＞													*/
/*	[-]：シス仕(LND-B1016、LND-B1016-A)対応							*/
/*	[-80] 流用元からの変更(内部通信)								*/
/*																	*/
/********************************************************************/

/********************************************************************/
/*                  インクルードファイル部                        	*/
/********************************************************************/
#ifndef	IN_COM_H
#define	IN_COM_H
#include	"../extern.h"
#include	"../fa-network/bnet/bnet.h"
#include	"../rtc/s35390a.h"

/********************************************************************
*					マクロ宣言部(内部通信共通)
********************************************************************/
/**********************/
/* 内部通信ステータス */
/**********************/
// 内部通信ステータス構造体
typedef	struct	_IN_COM_STS {
	uchar		cmd;						// コマンド番号
	uchar		rep_no;						// リプライ送信番号
	uchar		status;						// ステータス
	uchar		result;						// 処理結果
	uchar		port_adr;					// ポートアドレス
	uchar		sa_adr;						// SA
	uchar		da_adr;						// DA
	uchar		reserve;					// 予備
}IN_COM_STS;

//	データ部解析テーブル構造体 
typedef uchar (*act_m)(void);
typedef struct _SL_ORD_F_CHK {
	uchar		cmd;						// コマンド
	uchar		chk_sub;					// D1,D2コマンドあり(ON:あり,OFF:なし)
	uchar		d1_cmd;						// D1コマンド(必要ない場合は00ｈとする)
	uchar		d2_cmd;						// D2コマンド(必要ない場合は00ｈとする)
	uchar		len;						// データ長 
//@[-80] 2014-10-11 吉井(変更) start
//	uchar		reserve;					// 予備 
	uchar		len_new;					// データ長(新フォーマット)
//@[-80] 2014-10-11 吉井(変更) end
	act_m		len_chk_adr;				// データ長解析処理モジュール 
	act_m		m_adr;						// 処理モジュール 
} SL_ORD_F_CHK;

// リプライ用データテーブル
typedef struct _REP_DATA {
	uchar	send_byte;						// 送信バイト数
	uchar	len;							// データ長
//@[-80] 2014-10-11 吉井(追加) start
	uchar	send_byte_new;					// 送信バイト数(新フォーマット)
	uchar	len_new;						// データ長(新フォーマット)
//@[-80] 2014-10-11 吉井(追加) end
	uchar	cmd;							// コマンド
} REP_DATA;

/**************/
/* タイマ関連 */
/**************/
#define		TIMEOUT_RX				((ushort) (10+1))	// 受信電文タイムアウト（10ms）
#define		TIMEOUT_EMG				((ushort) (50+1))	// 受信電文タイムアウト（50ms）
#define		TIMEOUT_SEND			((ushort) (125+1))	// 送信電文タイムアウト（125ms）
#define		TIMEOUT_RTCTEST			((ushort) (2000+1))	// 時計IC試験完了タイムアウト（2s）

/****************/
/* 通信制御関連 */
/****************/
#define		CMD_THROU_TEST_MON		((uchar)0xb2)		// モニタ要求/リプライ（個別テスト用）コマンド
#define		CMD_THROU_TEST_SET		((uchar)0xc2)		// 設定要求/リプライ  （個別テスト用）コマンド

//	電文フォーマット
#define		COMU_HEAD				((uchar)0xcc)		// ヘッダ値
#define		HEAD_LOOP_NO			((uchar)0x03)		// ヘッダ値検出ループ回数
#define		COMU_FT_NORMAL			((uchar)0x00)		// FT(通常フォーマット)
#define		COMU_FT_SPECIAL			((uchar)0xff)		// FT(特殊フォーマット)
#define		COMU_EMG_COMM			((uchar)0x99)		// 事故情報通報コマンド

#define		COMU_FOOTER				((uchar)0x03)		// フッタ値

#define		COM_EMG_COMM_OFF		(4)					// 事故情報コマンドオフセット
#define		COM_EMG_DATA_OFF		(5)					// 事故情報データオフセット
#define		COM_EMG_CSUM_OFF		(8)					// 事故情報チェックサムオフセット

#define		OFS_HEAD1				(0)					// ヘッダオフセット1
#define		OFS_HEAD2				(1)					// ヘッダオフセット2
#define		OFS_HEAD3				(2)					// ヘッダオフセット3
#define		OFS_FT					(3)					// FTオフセット
#define		OFS_SA					(4)					// SAオフセット
#define		OFS_DA					(5)					// DAオフセット
#define		OFS_DLEN				(6)					// データ長オフセット
#define		OFS_CMD					(7)					// コマンドの先頭オフセット
#define		OFS_DFRONT				(8)					// データの先頭オフセット
#define		OFS_BASE_CSUM			(8)					// 電文長=0の時のチェックサムのオフセット

#define		OFS_ALM_KEI				((uchar)8)			// 警報データ受信オフセット
#define		OFS_ALM_MDU				((uchar)210)		// 計測データMDU現在値：警報データ受信オフセット
#define		OFS_ALM_ETR				((uchar)48)			// 計測データETR/NV通報：警報データ受信オフセット

#define		DATA_LEN_ETR_REQ		((uchar)0x38)		// 設定要求(ETR設定変更要求データ)データ長56byte
#define		DATA_LEN_MDU_REQ		((uchar)0x26)		// 設定要求(MDU設定変更要求データ)データ長38byte(電力量/無効電力量除く)

// NACKエラー状態
#define		COM_NO_ERROR			((uchar)(0x00))		// エラーなし
#define		COM_ERROR_HEADER		((uchar)(0x02))		// ヘッダー、フッタ、通信オーバーフローエラー
#define		COM_NON_COMM			((uchar)(0x04))		// 未定義コマンド
#define		COM_ERR_DATA			((uchar)(0x08))		// データ異常
#define		COM_NON_INFO			((uchar)(0x10))		// 情報なし
#define		COM_ERR_FUNC			((uchar)(0x40))		// 機能異常
#define		COM_ERR_EEP				((uchar)(0x80))		// FRAM異常

#define		COM_FIN					((uchar)0)			// 設定完了
#define		COM_REQ_RESET			((uchar)2)			// 設定要求リセット
#define		COM_NO_FIN				((uchar)3)			// 設定継続

// スレーブ受信エラー(破棄) 
#define		DEF_COM_ERR_DESTRUCTION	((uchar)(0xff))		// 破棄

#define		DEF_COM_CONTINUE		((uchar)(0x01))		// 処理中

typedef void (*incom_fun         )(void);				// 実行モジュール

enum {			// 受信バッファデータ配列番号
	DATA_TBL_0 = 0,	// 配列番号0
	DATA_TBL_1,		// 配列番号1
	DATA_MAX		// 配列番号数
};

enum {			// 事故情報データバッファオフセット
	EMG_BUF_LOW = 5,	// 事故情報データバッファオフセット配列5
	EMG_BUF_MID,		// 事故情報データバッファオフセット配列6
	EMG_BUF_HIGH		// 事故情報データバッファオフセット配列7
};

#define		TRIP_IFAULT_ER_MAX		((ulong)10000)		// 事故電流最大値(漏電トリップ)

#define 	RCV_SUM_ERROR			((ushort)0x8000)	// 受信データエラーサム

enum {								// スレーブ通信ステータス
	SLAVE_IDLE = 0x00,				// アイドル 
	SLAVE_ANA_ORDF,					// オーダーフレーム解析 
	SLAVE_WAIT_REPF,				// リプライフレーム送信待ち
	SLAVE_MAKE_REPF,				// リプライフレーム作成 
	SLAVE_SEND_REPF,				// リプライフレーム送信 
	SLAVE_END						// 処理完了（未使用） 
};

//	6Byte->llong変換マスク値
#define		INCOM_2BYTE_DATA_MASK	(0x0000ffffffffffffLL)		// 上位2バイトマスク
#define		INCOM_6BYTE_SIGN_CHK	(0x00007fffffffffffLL)		// 6Byteデータ符号判定値
#define		INCOM_6BYTE_SIGN_MASK	(0xffff000000000000ULL)		// 6Byteデータ符号マスク

#define		TRIP_MAX_AMP			((ushort)16000)		// 事故電流最大値

enum {								// マスタ種別
	MAS_NONMDU = 0x00,				// MDU以外
	MAS_MDU							// MDU
};

#define		RPL_TBL_ALM_MAX			((uchar)4)			// 警報データテーブル数
#define		RPL_TBL_ETR_MAX			((uchar)38)			// 設定値モニタ(ETR)テーブル数
#define		RPL_TBL_MDU_MAX			((uchar)11)			// 設定値モニタ(MDU)テーブル数
#define		RPL_TBL_MDU_VAL_MAX		((uchar)86)			// 計測データ(MDU現在値)テーブル数
#define		RPL_TBL_MDU_VMAX_MAX	((uchar)48)			// 計測データ(MDU最大値)テーブル数
//@[-80] 2014-10-11 吉井(追加) start
#define		RPL_TBL_MDU_EXT_VAL_MAX		((uchar)4)		// 計測データ(MDU現在値拡張)テーブル数
#define		RPL_TBL_MDU_EXT_VMAX_MAX	((uchar)2)		// 計測データ(MDU最大値拡張)テーブル数
//@[-80] 2014-10-11 吉井(追加) end
#define		RPL_TBL_ETRNV_VAL_MAX	((uchar)13)			// 計測データ(ETR/NV)テーブル数
#define		ETRMDU_REQ_MAX			((uchar)3)			// ETR/MDU設定要求送信完了テーブル数

/***********************************/
/* ETR/MDU設定要求送信完了テーブル */
/***********************************/
typedef	struct	_CHECK_DATA{			// ETR/MDU設定要求送信完了構造体
	ushort*		p_req_data;				// 設定変更要求データのポインタ
	ushort*		p_req_etrmdudata;		// 設定変更データのポインタ
	ushort*		p_set_etrmdudata;		// 設定値モニタデータのポインタ
	uchar		loop_cnt_max;			// データ最大数
}CHECK_DATA;

#define		MODE_UNTEN				(0)					//	通常運転モード
#define		MODE_TEST				(1)					//	試験モード

/********************************************************************
*					変数宣言部(内部通信共通)
********************************************************************/
#ifdef __INCOM_MAIN__
#define GLOBALVAL	__no_init
#else
#define GLOBALVAL	extern
#endif

GLOBALVAL	IN_COM_STS		in_com_sts_mdu;		//	内部通信ステータス(MDUメイン)
GLOBALVAL	uchar			stop_tx_flag_mdu;	//	送信停止フラグ(MDUメイン)
GLOBALVAL	IN_COM_STS		in_com_sts_pnl;		//	内部通信ステータス(パネルカット)
GLOBALVAL	uchar			stop_tx_flag_pnl;	//	送信停止フラグ(パネルカット)

/********************************************************************
*					外部関数宣言部(内部通信共通)
********************************************************************/
//@ in_com_mdu.c
void	in_com_mdu(void);									// 内部通信プログラム(MDUメイン)	<COM.MDU.1>
void	ini_in_com_mdu(void);								// イニシャル処理(MDUメイン)		<COM.MDU.2>
void	rx_func_mdu(uchar ucrx_stat, uchar ucrx_data);		// 受信処理(MDUメイン)				<COM.MDU.3>
//[-80] 2014-10-11 追加(吉井) start
uchar	check_master_format_mdu(void);						// フォーマット判定処理(MDUメイン)	<COM.MDU.4>
//[-80] 2014-10-11 追加(吉井) end

//@ in_com_pnl.c
void	in_com_pnl(void);									// 内部通信プログラム(パネルカット)	<COM.PNL.1>
void	ini_in_com_pnl(void);								// イニシャル処理(パネルカット)		<COM.PNL.2>
void	rx_func_pnl(uchar ucrx_stat, uchar ucrx_data);		// 受信処理(パネルカット)			<COM.PNL.3>
//[-80] 2014-10-11 追加(吉井) start
uchar	check_master_format_pnl(void);						// フォーマット判定処理(パネルカット)<COM.PNL.4>
//[-80] 2014-10-11 追加(吉井) end

//@ in_com_pulse.c
void	ini_in_com_pulse(void);								// イニシャル処理(電力量パルス出力)	<COM.PLS.1>
void	calc_out_cnt(void);									// 出力パルス数算出処理				<COM.PLS.2>
void	pulse_out(void);									// 電力量パルス出力処理				<COM.PLS.3>
void	pulse_out_test(void);								// 試験用電力量パルス出力処理		<COM.PLS.4>
void	pulse_reset(void);									// 電力量パルス出力リセット処理		<COM.PLS.5>

//@ in_com_lib.c
void	chg_6byte2llong(llong *data_adr);					// 符号付6バイト->llong変換			<COM.LIB.1>
void	chg_8byte6byte(llong *data_adr,uchar *set_adr);		// 8バイト6バイト変換				<COM.LIB.2>
void	head_rcv(uchar ucrx_buf,IN_COM_INF* p_inf);			// ヘッダ受信待ち処理				<COM.LIB.3>
void	format_rcv(uchar ucrx_buf,IN_COM_INF* p_inf);		// フォーマット受信処理				<COM.LIB.4>
void	command_rcv(uchar ucrx_buf,IN_COM_INF* p_inf,ushort* p_tim, uchar* p_flg);
															// 電文受信処理						<COM.LIB.5>
void	data_rcv(uchar ucrx_buf,IN_COM_INF* p_inf);			// データ受信処理					<COM.LIB.6>
void	emg_frame_rcv(uchar ucrx_buf,IN_COM_INF* p_inf);	// 事故通報フレーム受信処理			<COM.LIB.7>
void	emg_frame_rcv2(uchar ucrx_buf,IN_COM_INF* p_inf);	// 事故通報フレーム受信処理２		<COM.LIB.8>
void	ini_in_com_lib(void);								// イニシャル処理(共通)				<COM.LIB.9>

//@ in_com_uart.c
void	uart3_ini(void);									// UART3初期化						<COM.UART.1>
void	int_uart3_tx(void);									// UART3送信割込み					<COM.UART.2>
void	int_uart3_rx(void);									// UART3受信割込み					<COM.UART.3>
void	uart3_stop(void);									// UART3停止処理					<COM.UART.4>

#endif	// #ifndef_COM_EXTERN_H_
