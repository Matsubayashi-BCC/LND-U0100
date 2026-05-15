/********************************************************************/
/*																	*/
/*	機種名		：電子式遮断器用MDU「計測表示ユニット」部			*/
/*																	*/
/*	ファイル名	：cclink.c											*/
/*	処理名		：CC-Link通信プログラム								*/
/*																	*/
/*	作成日		：2014-02-03  石坂									*/
/*																	*/
/*	改定[-]		：2014-09-01 吉井、石坂								*/
/*	改定[B]		：2015-02-18 壬生									*/
/*	改定[F]		：2016-12-14 吉井									*/
/*	改定[N]		：2019-04-15 正岡             						*/
/*	改定[Q]		：2023-11-20 山本拓            						*/
/*																	*/
/********************************************************************/

/********************************************************************
	＜変更履歴＞													
	[-]：シス仕(LND-B1016)対応										
	[-01] CPU変更に伴う修正											
	[-50] 流用元からの変更(共通)									
	[-70] 流用元からの変更(CCLink)									
																	
	<システム仕様書変更による改定>									
	[B]：シス仕(LND-B1016-B)対応									
	[B001]：外部通信（B/NET、CC-Link）へ電力量(回生), 相順の追加	
																	
	<システム仕様書変更による改定>									
	[F]：シス仕(LND-B1016-E)対応									
	[F009]：外部通信(CC-LINK)の機種間標準コマンドに「相順」を追加。	
																	
	<システム仕様書変更による改定>									
	[N]：シス仕(LND-B1016-M)対応)、外仕(LND-E1017-N)対応			
	[N02] ：機種間標準コマンド01h(4ワードデータ)の					
			負の数のモニタにおいて、上位2ワードを0h⇒FFFFhに変更。	
																	
	<システム仕様書変更による改定>									
	[Q]：シス仕(LND-B1016-P)対応)、外仕(LND-E1017-Q)対応			
	[Q05] ：250A以下の相順について、応答を変更(機種間標準コマンド)	
********************************************************************/

/********************************************************************/
/*		インクルードファイル部										*/
/********************************************************************/
#include	"../../extern.h"
#include	"../bnet/bnet.h"

/********************************************************************/
/*	デファイン定義（マジックナンバ）								*/
/********************************************************************/
// 関数ポインタ定義
typedef void (*cclink_func1)(void);					// 関数ポインタ定義
typedef void (*cclink_func2)(uchar cycle);			// 関数ポインタ定義

// レジスタ 
//@ [-01] 2013-11-11 変更 (石坂）start
//@#define	SIG_RX_ENABLE				(p1_5)		// 受信許可
//@#define	SIG_ASIC_RESET				(p1_6)		// 伝送ASICリセット信号 
#define		SIG_ASIC_RESET				0x10		// 伝送ASICリセット信号(P5.4)
#define		SIG_RX_ENABLE				0x20		// 受信許可(P5.5)
//@ [-01] 2013-11-11 変更 (石坂）end

// CC-Link エラーコード
#define		DEVICE_ERR_CMD				0x40		// コマンド異常	未定義のコマンドを受信
#define		DEVICE_ERR_UNIT				0x45		// ユニット異常	未定義のユニット番号を受信 → [D1]により未使用に変更
#define		DEVICE_ERR_GROUP			0x41		// グループ異常	未定義のグループを受信
#define		DEVICE_ERR_CHANNEL			0x42		// チャンネル異常	未定義のチャンネルを受信
#define		DEVICE_ERR_HW				0x10		// H/W異常	内部通信エラー及び時計ICエラーが発生
#define		DEVICE_ERR_DATA				0x51		// データ異常	範囲外のデータを受信
#define		DEVICE_ERR_CROSS			0x53		// 上下限異常	上下限の関係が上限<下限を受信

//@ [B001] 2015-02-18 壬生(追加) start
// CC-Link 新旧フォーマット群
#define		CCLINK_FORM_SEQREQ			0x2F		// 相順
#define		CCLINK_FORM_REG				0x43		// 電力量(回生)
#define		CCLINK_FORM_MONREG			0x44		// モニタ電力量(回生)
#define		CCLINK_FORM_TESREG1			0x45		// テストモニタ電力量(回生)1
#define		CCLINK_FORM_TESREG2			0x46		// テストモニタ電力量(回生)2
#define		CCLINK_FORM_MON_REG			0x82		// 電力量(回生)(グループ番号) ※データモニタ/セット
//@ [B001] 2015-02-18 壬生(追加) end
//@ [Q05] 2023-11-20 追加 (山本拓) start
#define		CCLINK_FORM_MON_SEQ_GR		0xF0		// 相順(グループ番号) ※データモニタ/セット
#define		CCLINK_FORM_MON_SEQ_CH		0x87		// 相順(チャンネル番号) ※データモニタ/セット
//@ [Q05] 2023-11-20 追加 (山本拓) end

// CCLINK電文のコマンド
#define		CCLINK_CMD_DATA_MON			0x01		// データモニタ
#define		CCLINK_CMD_DATA_SET			0x02		// データセット
#define		CCLINK_CMD_TIME_SET			0x03		// 時計データセット

#define		CCLINK_TBL_END				0x00		// テーブル終端判定値

#define		CCLINK_LEN_MAX				8			// CCLINKフレーム長の最大値

#define		YAMA_CODE					0x12		// メーカコード
#define		KISYU						0x24		// 機種コード
#define		VERSION						0x01		// バージョン
//@ [-01] 2013-11-11 変更 (石坂）start
//@#define	WAIT_ASIC_RESET				4500	// 伝送ASICリセット時ウェイト時間(3.3ms以上)
//@ [-70] 2014-09-30 変更 (吉井）start
//#define		WAIT_ASIC_RESET				9000		// 伝送ASICリセット時ウェイト時間(3.3ms以上) ※SWウェイトは約2倍とする。
#define		WAIT_ASIC_RESET				(330)		// 伝送ASICリセット時ウェイト時間(3.3ms以上)
//@ [-70] 2014-09-30 変更 (吉井）end
//@ [-01] 2013-11-11 変更 (石坂）end

#define		KEEP						0			// Reset 状態保持
#define		RELEASE						1			// Reset 状態解除
#define		FIRST						0			// タイムオーバー初期化時
#define		SETRUN						1			// タイムオーバー通常時

#define		RETRY_CNT					5			// CC-LINK ASIC 送受信バッファ読書リトライ回数

#define		SDLED_INIT					0x00		// 送信期間中
#define		SDLED_RUN					0xf0		// 209.7～419.5ms

#define		READ_NUM					6			// CC-LINKリードデータ数
#define		WRITE_NUM					4			// CC-LINKライトデータ数

//@ [-01] 2013-11-11 変更 (石坂）start
//@#define	WAIT_ASIC_INIT				90			// 伝送ASICイニシャル時ウェイト時間
//@ [-70] 2014-09-30 変更 (吉井）start
//@#define	WAIT_ASIC_INIT				180			// 伝送ASICイニシャル時ウェイト時間
#define		WAIT_ASIC_INIT				6			// 伝送ASICイニシャル時ウェイト時間(60us)
//@ [-70] 2014-09-30 変更 (吉井）end
//@ [-01] 2013-11-11 変更 (石坂）end

#define		ERR_CHG_TOTAL	5						// エラーコード変換テーブル総数

// 電文検索状態コード
#define		GROUP_NON					(0x00)		// グループ番号なし
#define		CHANNEL_NON					(0x01)		// チャンネル番号なし

// B/NET変換処理実行回数
#define		BNET_CNT_MAX				(4)			// 実行回数MAX


enum {									// 設定データ(CC-LINK通信速度)
	CC_LINK_NON			= 0,			// 設定なし
	CC_LINK_BPS_156K,					// 156kbps
	CC_LINK_BPS_625K,					// 625kbps
	CC_LINK_BPS_2_5M,					// 2.5Mkbps
	CC_LINK_BPS_5M,						// 5Mkbps
	CC_LINK_BPS_10M						// 10Mkbps
};


enum {									// CC-LINK通信バッファ(通信状態)
	CCLINK_STAT_IDLE	= 0,			// アイドル
	CCLINK_STAT_RX,						// 受信あり
	CCLINK_STAT_REPLY_OK,				// 正常応答
	CCLINK_STAT_REPLY_NG				// 異常応答
};


enum {									// CCLINK ASIC状態(状態)
	CC_ASIC_RESET			= 0,		// リセット中
	CC_ASIC_START_WAIT,					// 起動待ち
	CC_ASIC_START						// 起動
};


enum {									// 状態
	COMMAND_WAIT	= 0,				// 受信データ待ち
	TXDAT_WAIT,							// 送信データ待ち
	TXDAT_MAKE,							// 送信データ作成完了
	ERROR_MAKE,							// エラー情報作成開始
	ERROR_END,							// エラー情報作成完了
	RESET_WAIT,							// エラーリセット要求待ち
	RESET_END							// エラーリセット情報作成完了
};

// 受信電文範囲チェック状態
#define	RX_RNG_CHK_OK					(0x00)		// 正常範囲
// その他の値は機種間標準コマンドのエラーコードとする

// 検索用テーブル選択テーブル内定義　コマンド種別
#define		CMD_TYPE_STD				0x00		// 機種間標準コマンド
#define		CMD_TYPE_OLD				0x01		// 旧コマンド

//@ [-01] 2013-11-11 追加 (石坂）start
#define		DATA_OUT					0x10		// (CC-LINK通信)DATA_OUT
#define		DATA_IN						0x20		// (CC-LINK通信)DATA_IN
#define		MFP3_RD						0x02		// (CC-LINK通信)MFP3/RD
#define		MFP3_WR						0x04		// (CC-LINK通信)MFP3/WR
#define		MFP3_CS						0x08		// (CC-LINK通信)MFP3/CS
//@ [-01] 2013-11-11 追加 (石坂）end

/********************************************************************/
/*	マクロ(define 宣言)												*/
/********************************************************************/
//@ [-01] 2013-11-11 削除 (石坂）start
//@//割込み禁止
//@#define INT_OFF \
//@	asm("pushc flg");	\
//@	asm("fclr i")
//@
//@//割込み許可
//@#define INT_ON \
//@	asm("nop");			\
//@	asm("nop");			\
//@	asm("popc flg")
//@ [-01] 2013-11-11 削除 (石坂）end

/********************************************************************/
/*	モジュール間共通データ typedef 宣言								*/
/********************************************************************/

typedef union _CHG_DATA {				// 型変換用データ
	uchar	cdat[4];					/* バイトデータ		*/
	uint	idat[2];					/* ワードデータ		*/
	ulong	ldat;						/* ロングデータ		*/
} CHG_DATA;

//@ [-01] 2013-11-11 削除 (石坂）start
//@// CC-LINKリード/ライトテーブル
//@typedef struct _CC_LINK_RD_WR_TBL {
//@	uchar	*des;						// 格納先
//@	uchar	*src;						// 格納元
//@	uchar	len;						// データ長
//@} CC_LINK_RD_WR_TBL;
//@ [-01] 2013-11-11 削除 (石坂）end

//@ [-01] 2013-11-11 追加 (石坂）start
typedef struct _CC_LINK_RD_TBL {		// CC-LINKリードテーブル
	uchar	*des;						// 格納先(ポインタ指定)
	uchar	src;						// 格納元(ポインタ指定)
	uchar	len;						// データ長
} CC_LINK_RD_TBL;


typedef struct _CC_LINK_WR_TBL {		// CC-LINKライトテーブル
	uchar	des;						// 格納先
	uchar	*src;						// 格納元(ポインタ指定)
	uchar	len;						// データ長
} CC_LINK_WR_TBL;
//@ [-01] 2013-11-11 追加 (石坂）end

typedef struct _CCLINK_CHECK_TBL{					// 受信電文解析・リプライ電文作成テーブル
	uchar			gp;								// グループ番号
	uchar			ch;								// チャンネル番号
	uchar			bnet_cnt;						// B/NET変換処理実行回数
	uchar			bnet_cmd;						// B/NET電文コマンド
	uchar			bnet_ch[BNET_CNT_MAX];			// B/NET電文チャンネル([3]は拡張用予備)
	cclink_func2	proc_bnet_order;				// B/NETオーダー電文作成モジュール
	cclink_func1	proc_cclink_reply;				// CC-Linkリプライ電文作成モジュール
} CCLINK_CHECK_TBL;


typedef struct _CCLINK_RX {							// CC-LINK受信データ
	uchar	cmd;									// コマンド
	uchar	gp;										// グループ
	uchar	ch;										// チャンネル
	uchar	reserve;								// 予備
	const CCLINK_CHECK_TBL* serch_tbl_adr;			// 検索一致テーブルアドレス
} CCLINK_RX;


typedef struct _BNET_CHG {							// B/NET変換データ
	uchar	cmd_idx;								// BNETコマンド解析テーブルのインデックス
	uchar	ch_idx[BNET_CNT_MAX];					// BNETチャンネル解析テーブルのインデックス
	uchar	rx_frame[BNET_LEN_MAX];					// 受信フレーム
	uchar	tx_frame[BNET_CNT_MAX][BNET_LEN_MAX];	// 送信フレーム(変換処理実行回数×フレーム長)
} BNET_CHG;


typedef	struct	_BUF_CCLINK_COM {					// CC-LINK通信バッファ
	uchar	stat;									// 通信状態
	uchar	rx_frame[CCLINK_LEN_MAX];				// 受信フレーム
	uchar	tx_frame[CCLINK_LEN_MAX];				// 送信フレーム
} BUF_CCLINK_COM;


typedef	struct	_CCLINK_BIT_INF {					// CC-LINKビット情報
	uchar	bit_rd[2];								// リードデータ(未使用)
	uchar	bit_wr[2];								// ライトデータ
} CCLINK_BIT_INF;

typedef	struct	_ASIC_STAT{							// 伝送ASIC状態
	uchar		resetReq;							// リセット要求
	uchar		status;								// 状態
} ASIC_STAT;


typedef struct _CC_LINK_READ {						// CC-LINKリードデータ
	uchar	mr_y1;									// M→R Y00-Y07
	uchar	mr_y2;									// M→R Y08-Y0F
	uchar	mr_y4;									// M→R Y18-Y1F
	uchar	mr_buff[8];								// M→R バッファメモリ
	uchar	mr_st1;									// M→R ST1
	uchar	mr_st2;									// M→R ST2
} CC_LINK_READ;


typedef struct _CC_LINK_WRITE {						// CC-LINKライトデータ
	uchar	rm_x1;									// R→M X00-X07
	uchar	rm_x2;									// R→M X08-X0F
	uchar	rm_x4;									// R→M X18-X1F
	uchar	rm_buff[8];								// R→M バッファメモリ
} CC_LINK_WRITE;


typedef struct _MFP3_MAP {		// MFP3メモリマップ
	uchar	tx_ene;				// 送信データ書込みイネーブル情報			// 00	読出し
	uchar	rx_chg;				// 受信データ交信有無情報 					// 01	  ↑
	uchar	k_sw_no;			// 局番SW情報 								// 02	  ↑	（未使用）
	uchar	bprsw;				// ボーレートSW/占有局数情報 				// 03	  ↑
	uchar	error1;				// エラー情報1 								// 04	  ↑	（未使用）
	uchar	error2;				// エラー情報2 								// 05	  ↑
	uchar	error3;				// エラー情報3 								// 06	  ↑	（未使用）
	uchar	ver_info;			// バージョン情報 							// 07	  ↑	（未使用）
//@	uchar	mr_st1;				// M→R ST1 								// 08	  ↑
//@	uchar	mr_st2;				// M→R ST2 								// 09	  ↑
//@	uchar	mr_y07;				// M→R Y00-07 								// 0A	  ↑
//@	uchar	mr_y0f;				// M→R Y08-0F 								// 0B	  ↑
//@	uchar	mr_y17;				// M→R Y10-17 								// 0C	  ↑	（未使用）
//@	uchar	mr_y1f; 			// M→R Y18-1F 								// 0D	  ↑
//@	uchar	yobi1[12];			// 予備 									// 0E	  ↑	（未使用）
//@	uchar	mr_buf[8];			// M→R バッファメモリ 0～7 				// 1A	  ↑
//@	uchar	yobi2[30];			// 予備 									// 2A	  ↑	（未使用）
	uchar	tx_w_end;			// 送信データ書込み完了 					// 40	書込み
	uchar	rx_r_req;			// 受信データ読出し要求 					// 41	  ↑
	uchar	meker[2];			// メーカコード 							// 42	  ↑
	uchar	k_code;				// 機種コード 								// 44	  ↑
	uchar	ver;				// バージョン 								// 45	  ↑
	uchar	sdled;				// SDLED点灯時間設定 						// 46	  ↑
	uchar	r_reset;			// リモートリセット許可/タイムオーバー設定	// 47	  ↑
//@	uchar	rm_st1;				// R→M ST1 								// 48	  ↑	（未使用）
//@	uchar	rm_st2;				// R→M ST2 								// 49	  ↑	（未使用）
//@	uchar	rm_x07;				// R→M X00-07 								// 4A	  ↑
//@	uchar	rm_x0f;				// R→M X08-0F 								// 4B	  ↑
//@	uchar	rm_x17;				// R→M X10-17 								// 4C	  ↑	（未使用）
//@	uchar	rm_x1f; 			// R→M X18-1F 								// 4D	  ↑
//@	uchar	yobi3[12];			// 予備 									// 4E	  ↑	（未使用）
//@	uchar	rm_buf[8];			// R→Mバッファメモリ 0～7 					// 5A	  ↑
//@	uchar	yobi4[24];			// 予備 									// 6A	  ↑	（未使用）
	uchar	hold;				// HOLD/CLR情報設定 						// 7A	  ↑
	uchar	yobi5[5];			// 予備 									// 7B	  ↑	（未使用）
} MFP3_MAP;

//@ [-01] 2013-11-08 削除 (石坂）start
//@#define		MFP3	(*(volatile MFP3_MAP *)0xD800)   // CC-link ASIC Address
//@ [-01] 2013-11-08 削除 (石坂）end

//@ [-01] 2013-11-08 追加 (石坂）start
typedef struct _MFP3_CNT {		// MFP3制御データ
	uchar	wradr;				// MFP3書込みアドレス格納用
	uchar	wrdat;				// MFP3書込みデータ格納用
	uchar	rdadr;				// MFP3読込みアドレス格納用
	uchar	rddat;				// MFP3読込みデータ格納用
} MFP3_CNT;

// MFP3メモリアドレス
#define		A_TX_ENE		0x00			// 送信データ書込みイネーブル情報 			// 00	読出し
#define		A_RX_CHG		0x01			// 受信データ交信有無情報 					// 01	  ↑
#define		A_K_SW_NO		0x02			// 局番SW情報 								// 02	  ↑	（未使用）
#define		A_BPRSW			0x03			// ボーレートSW/占有局数情報 				// 03	  ↑
#define		A_ERROR1		0x04			// エラー情報1 								// 04	  ↑	（未使用）
#define		A_ERROR2		0x05			// エラー情報2 								// 05	  ↑
#define		A_ERROR3		0x06			// エラー情報3 								// 06	  ↑	（未使用）
#define		A_VER_INFO		0x07			// バージョン情報 							// 07	  ↑	（未使用）
#define		A_MR_ST1		0x08			// M→R ST1 								// 08	  ↑
#define		A_MR_ST2		0x09			// M→R ST2 								// 09	  ↑
#define		A_MR_Y07		0x0A			// M→R Y00-07 								// 0A	  ↑
#define		A_MR_Y0F		0x0B			// M→R Y08-0F 								// 0B	  ↑
#define		A_MR_Y17		0x0C			// M→R Y10-17 								// 0C	  ↑	（未使用）
#define		A_MR_Y1F		0x0D 			// M→R Y18-1F 								// 0D	  ↑
#define		A_YOBI1			0x0E			// 予備 									// 0E	  ↑	（未使用）
#define		A_MR_BUF_8		0x1A			// M→R バッファメモリ 0～7 				// 1A	  ↑
#define		A_YOBI2			0x22			// 予備 									// 22	  ↑	（未使用）
#define		A_TX_W_END		0x40			// 送信データ書込み完了 					// 40	書込み
#define		A_RX_R_REQ		0x41			// 受信データ読出し要求 					// 41	  ↑
#define		A_MEKER_0		0x42			// メーカコード 							// 42	  ↑
#define		A_MEKER_1		0x43			// メーカコード 							// 43	  ↑
#define		A_K_CODE		0x44			// 機種コード 								// 44	  ↑
#define		A_VER			0x45			// バージョン 								// 45	  ↑
#define		A_SELED			0x46			// SDLED点灯時間設定 						// 46	  ↑
#define		A_R_RESET		0x47			// リモートリセット許可/タイムオーバー設定 	// 47	  ↑
#define		A_RM_ST1		0x48			// R→M ST1 								// 48	  ↑	（未使用）
#define		A_RM_ST2		0x49			// R→M ST2 								// 49	  ↑	（未使用）
#define		A_RM_X07		0x4A			// R→M X00-07 								// 4A	  ↑
#define		A_RM_X0F		0x4B			// R→M X08-0F 								// 4B	  ↑
#define		A_RM_X17		0x4C			// R→M X10-17 								// 4C	  ↑	（未使用）
#define		A_RM_X1F		0x4D 			// R→M X18-1F 								// 4D	  ↑
#define		A_YOBI3			0x4E			// 予備 									// 4E	  ↑	（未使用）
#define		A_RM_BUF_0		0x5A			// R→Mバッファメモリ 0～7 					// 5A	  ↑
#define		A_RM_BUF_1		0x5B			// R→Mバッファメモリ 0～7 					// 5B	  ↑
#define		A_RM_BUF_2		0x5C			// R→Mバッファメモリ 0～7 					// 5C	  ↑
#define		A_RM_BUF_3		0x5D			// R→Mバッファメモリ 0～7 					// 5D	  ↑
#define		A_RM_BUF_4		0x5E			// R→Mバッファメモリ 0～7 					// 5E	  ↑
#define		A_RM_BUF_5		0x5F			// R→Mバッファメモリ 0～7 					// 5F	  ↑
#define		A_RM_BUF_6		0x60			// R→Mバッファメモリ 0～7 					// 60	  ↑
#define		A_RM_BUF_7		0x61			// R→Mバッファメモリ 0～7 					// 61	  ↑
#define		A_YOBI4			0x62			// 予備 									// 62	  ↑	（未使用）
#define		A_HOLD			0x7A			// HOLD/CLR情報設定 						// 7A	  ↑
#define		A_YOBI5			0x7B			// 予備 									// 7B	  ↑	（未使用）
//@ [-01] 2013-11-08 追加 (石坂）end

/********************************************************************/
/*	モジュール間共通データ											*/
/********************************************************************/
__no_init	static	CCLINK_RX			cclink_rx;							// CC-LINK受信データ
__no_init	static	BNET_CHG			bnet_chg;							// B/NET変換データ
__no_init	static	BUF_CCLINK_COM		bufCCLinkCom;						// CC-LINK通信バッファ
__no_init	static	CCLINK_BIT_INF		CCLinkBitInf;						// CC-LINKビット情報
__no_init	static	uchar				asic_reset_end;						// 初回ASICリセット完了フラグ

__no_init	static	ASIC_STAT			AsicStat;							// 伝送ASIC状態
__no_init	static	CC_LINK_READ		cclink_rd;							// CC-LINKリードデータ
__no_init	static	CC_LINK_WRITE		cclink_wr;							// CC-LINKライトデータ
__no_init	static	uchar				cmd_sts;							// 状態
__no_init	static	uchar				trans_f;							// 初回交信完了フラグ

__no_init	static	uchar				rx_data_rng_chk;					// 受信電文範囲チェック状態

//@ [-01] 2013-11-08 追加 (石坂）start
__no_init	static	MFP3_MAP			mfp3_map;							// MFP3メモリ
__no_init	static	MFP3_CNT			mfp3_cnt;							// MFP3制御データ
//@ [-01] 2013-11-08 追加 (石坂）end

// 外部参照データ(bnet.c)
extern	NORMAL_PROC_DATA	normal_proc_data;								// 通常処理データ 

extern	BNET_RX				bnet_rx;										// B/NET受信データ 

extern	uchar				gmonitorallch[ENM_MON_ALL_RATCH_MAX];			// 全チャンネルモニタ対象チャンネル 
extern	uchar 				error;											// エラーデータ 
extern	uchar				gbnet_sw_version[ENUM_BNETSWVER_MAX];			// B/NET カウンタモニタ S/Wバージョン
extern	uchar				gbnet_amamon_0data_tbl[4];						// アナログモニタ0リプライ用データ
extern	const	uchar		bnet_amamon_0data_tbl[4];						// アナログモニタ0リプライ用テーブル


/********************************************************************/
/*	外部関数宣言部													*/
/********************************************************************/
extern	ushort	chg_support_make(void);							// 対応機種をビットデータ化						<B.1>
extern	void	chg_data_init(void);							// データ初期化									<B.2>
extern	uchar	chk_datetime(uchar *lpt);						// 年月日のチェック								<B.3>
extern	uchar	chk_time(uchar *lpt);							// 時分秒のチェック								<B.4>
//@ [-50] 2014-09-30 削除(吉井) start
//extern	void	LIB_wait_1us(void);								// 1us待ち										<Z.6> 
//@ [-50] 2014-09-30 削除(吉井) end
//@[B001] 2015-02-09 壬生(追加) start
extern uchar	check_master_format_mdu(void);					// フォーマット判定処理(MDUメイン)								<COM.MDU.4>
//@[B001] 2015-02-09 壬生(追加) end

/********************************************************************/
/*	内部関数宣言部	（プロトタイプ宣言）							*/
/********************************************************************/
		void	cclink(void);									// CC-Link通信メイン処理						<1.1>
static	void	cclink_manage(void);							// CC-Link通信データ管理処理					<1.1.1>
static	uchar	cclink_analysis(uchar *frame);					// CC-Link受信フレーム解析						<1.1.1.1>
static	uchar	bnet_support_chk(void);							// B/NETサポートチェック処理					<1.1.1.2>
static	ushort	support_chk_ctl_ai(uchar cycle);				// B/NETサポートチェック処理(アナログ出力)		<1.1.1.2.1>
static	ushort	support_chk_mon_ai(uchar cycle);				// B/NETサポートチェック処理(アナログモニタ)	<1.1.1.2.2>
static	ushort	support_chk_mon_cnt(uchar cycle);				// B/NETサポートチェック処理(カウンタモニタ)	<1.1.1.2.3>
static	ushort	support_chk_ctl_cnt(uchar cycle);				// B/NETサポートチェック処理(カウンタセット)	<1.1.1.2.4>
static	void	make_normal_reply(void);						// 通常リプライ作成処理							<1.1.1.3>
static	void	make_bnet_mon_order(uchar cycle);				// B/NETモニタオーダー電文作成					<1.1.1.3.1>
static	void	make_bnet_set_order1_a(uchar cycle);			// B/NETセットオーダー電文作成1A				<1.1.1.3.2>
static	void	make_bnet_set_order1_b(uchar cycle);			// B/NETセットオーダー電文作成1B				<1.1.1.3.3>
static	void	make_bnet_set_order2(uchar cycle);				// B/NETセットオーダー電文作成2					<1.1.1.3.4>
static	void	make_bnet_set_order3(uchar cycle);				// B/NETセットオーダー電文作成3					<1.1.1.3.5>
static	void	make_bnet_timeset_order(uchar cycle);			// B/NET時計データセットオーダー電文作成		<1.1.1.3.6>
static	void	make_bnet_reply(uchar cycle);					// B/NETリプライ電文作成						<1.1.1.3.7>
static	void	chg_err_reply(void);							// エラーリプライ変換処理						<1.1.1.3.8>
static	void	make_mon_reply1_a(void);						// モニタデータリプライ電文作成1A				<1.1.1.3.9>
static	void	make_mon_reply2(void);							// モニタデータリプライ電文作成2				<1.1.1.3.10>
static	void	make_mon_reply3(void);							// モニタデータリプライ電文作成3				<1.1.1.3.11>
static	void	make_mon_reply4(void);							// モニタデータリプライ電文作成4				<1.1.1.3.12>
static	void	make_mon_reply5(void);							// モニタデータリプライ電文作成5				<1.1.1.3.13>
static	void	make_mon_reply6(void);							// モニタデータリプライ電文作成6				<1.1.1.3.14>
static	void	make_mon_reply1_b(void);						// モニタデータリプライ電文作成1B				<1.1.1.3.15>
static	void	make_set_reply(void);							// データセットリプライ電文作成					<1.1.1.3.16>
static	void	make_timeset_reply(void);						// 時計データセットリプライ電文作成				<1.1.1.3.17>
static	void	make_bnet_order_dummy(uchar cycle);				// B/NETオーダー電文作成ダミー(旧コマンド対応)		<1.1.1.3.18>
static	void	make_bnet_set_order_from_old1(uchar cycle);		// B/NETセットオーダー電文作成1(旧コマンド対応)		<1.1.1.3.19>
static	void	make_bnet_set_order_from_old2(uchar cycle);		// B/NETセットオーダー電文作成2(旧コマンド対応)		<1.1.1.3.20>
static	void	make_bnet_set_order_from_old3(uchar cycle);		// B/NETセットオーダー電文作成3(旧コマンド対応)		<1.1.1.3.21>
static	void	make_bnet_set_order_from_old4(uchar cycle);		// B/NETセットオーダー電文作成4(旧コマンド対応)		<1.1.1.3.22>
static	void	make_bnet_set_order_from_old5(uchar cycle);		// B/NETセットオーダー電文作成5(旧コマンド対応)		<1.1.1.3.23>
static	void	make_mon_reply_old1(void);						// モニタデータリプライ電文作成1(旧コマンド対応)	<1.1.1.3.24>
static	void	make_mon_reply_old2_dt(void);					// モニタデータリプライ電文作成2(旧コマンド対応)	<1.1.1.3.25>
static	void	make_mon_reply_old3(void);						// モニタデータリプライ電文作成3(旧コマンド対応)	<1.1.1.3.26>
static	void	make_mon_reply_old4_dt(void);					// モニタデータリプライ電文作成4(旧コマンド対応)	<1.1.1.3.27>
static	void	make_mon_reply_old5_dt(void);					// モニタデータリプライ電文作成5(旧コマンド対応)	<1.1.1.3.28>
static	void	make_mon_reply_old6(void);						// モニタデータリプライ電文作成6(旧コマンド対応)	<1.1.1.3.29>
static	void	make_mon_reply_old7(void);						// モニタデータリプライ電文作成7(旧コマンド対応)	<1.1.1.3.30>
static	void	make_set_reply_old(void);						// セット系リプライ電文作成(旧コマンド対応)			<1.1.1.3.31>
static	void	write_bit(void);								// ビット情報書込み処理							<1.1.1.4>
static	ushort	make_mon_breaker(void);							// 遮断器情報モニタフレームデータ組立て（16ﾋﾞｯﾄﾓﾆﾀ）	<1.1.1.4.1>
static	void	cclink_com(void);								// CC-link通信処理								<1.1.2>
static	void	dataInitSet(void);								// 伝送ASICイニシャル設定処理					<1.1.2.1>
static	uchar	command1(void);									// コマンド処理1(データ受信)					<1.1.2.2>
static	uchar	rxdat_get(void);								// 受信データ読出し処理							<1.1.2.2.1>
static	uchar	command2(void);									// コマンド処理2(送信データ収集)				<1.1.2.3>
static	uchar	command3(void);									// コマンド処理3(データ送信)					<1.1.2.4>
static	uchar	err_contact1(void);								// エラー交信1処理(エラー情報作成)				<1.1.2.5>
static	uchar	err_contact2(void);								// エラー交信2処理(エラー情報送信)				<1.1.2.6>
static	uchar	err_contact3(void);								// エラー交信3処理(エラーリセット情報作成)		<1.1.2.7>
static	uchar	err_contact4(void);								// エラー交信4処理(エラーリセット情報送信)		<1.1.2.8>
		void	ini_cclink(void);								// CC-LINK通信イニシャル						<1.2>
static	void	make_reply_err(uchar err_code);					// エラーリプライフレーム作成					<A.1>
static	void	make_reply_err_std(uchar err_code);				// エラーリプライフレーム作成(機種間標準コマンド)	<A.1.1>
static	void	make_reply_err_old(uchar err_code);				// エラーリプライフレーム作成(旧コマンド)		<A.1.2>
static	void	cclink_asic_reset(uchar x);						// 伝送ASICリセット								<A.2>
static	void	time_over(uchar offset);						// タイムオーバー時間変更処理					<A.3>
static	uchar	data_write(void);								// データ書込み処理								<A.4>
//@ [-01] 2013-11-11 削除 (石坂）start
//@static	uchar	MFP3_mem_access(const CC_LINK_RD_WR_TBL *tbl);	// MFP3メモリリード／ライト						<A.5>
//@ [-01] 2013-11-11 削除 (石坂）end
//@ [-01] 2013-11-11 追加 (石坂）start
static	uchar	MFP3_read_access(const CC_LINK_RD_TBL *tbl);	// MFP3リード									<A.5>
static	uchar	MFP3_write_access(const CC_LINK_WR_TBL *tbl);	// MFP3ライト									<A.5-1>
//@ [-01] 2013-11-11 追加 (石坂）end
static	uchar	analog_mon_ch_check(uchar ch);					// アナログモニタチャンネルチェック				<A.6>
//@ [-01] 2013-11-08 追加 (石坂）start
static	void	wr_mfp3(void);									// MFP3書込み処理								<A.7>
static	void	rd_mfp3(void);									// MFP3読出し処理								<A.8>
//@ [-01] 2013-11-08 追加 (石坂）end
//@ [-50] 2014-10-15 追加(吉井) start
        uchar	get_cclink_address(uchar* p_address);           // CCLINKアドレス取得                           <1.3>
//@ [-50] 2014-10-15 追加(吉井) end

/********************************************************************/
/*		テーブル													*/
/********************************************************************/
// 外部参照テーブル(bnet.c)
// 配列要素数を1としているのは、QAC対策。実際の要素数とは異なる。
extern	const	BNET_COM_CHECK_TBL		bnet_com_check_tbl[];		// コマンド解析テーブル
extern	const	BNET_CHECK_TBL			bnet_mon_check_tbl[];		// アナログモニタ解析テーブル
extern	const	BNET_ANALOG_SET_TBL		bnet_analog_set_tbl[];		// アナログ出力解析テーブル
extern	const	BNET_CNT_MON_TBL		bnet_cnt_mon_tbl[];	    	// カウンタモニタ解析テーブル
extern	const	BNET_CNT_SET_TBL		bnet_cnt_set_tbl[];		    // カウンタセット解析テーブル

// 受信電文解析・リプライ電文作成テーブル(データモニタ)
static const CCLINK_CHECK_TBL		cclink_mon_check_tbl[] = {
	//ｸﾞﾙｰﾌﾟﾁｬﾝﾈﾙ	B/NET変換処	BNETｺﾏﾝﾄﾞ/ﾁｬﾝﾈﾙ							B/NETオーダー電文作成モジュール
	//				理実行回数	ｺﾏﾝﾄﾞ	ch1		ch2		ch3		ch4									CC-Linkリプライ電文作成モジュール
	{0x01,	0x21,	1,			0xC1,	{0x02,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 1相電流現在値
	{0x01,	0x41,	1,			0xC1,	{0x03,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 2相電流現在値
	{0x01,	0x61,	1,			0xC1,	{0x04,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 3相電流現在値
	{0x01,	0x81,	1,			0xC1,	{0x05,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// N相電流現在値
	{0x02,	0x21,	1,			0xC1,	{0x3B,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 1相電流デマンド現在値
	{0x02,	0x41,	1,			0xC1,	{0x3C,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 2相電流デマンド現在値
	{0x02,	0x61,	1,			0xC1,	{0x3D,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 3相電流デマンド現在値
	{0x02,	0x81,	1,			0xC1,	{0x3E,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// N相電流デマンド現在値
	{0x01,	0xA1,	1,			0xC1,	{0x3A,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 電流現在最大値
	{0x02,	0xA1,	1,			0xC1,	{0x3F,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 最大相電流デマンド現在値
	{0x02,	0xA2,	1,			0xC1,	{0x11,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 電流デマンド最大値
	{0x02,	0xA3,	3,			0xC1,	{0x12,	0x13,	0x14,	0x00},	&make_bnet_mon_order,		&make_mon_reply2	},		// 電流デマンド最大値発生年月日時分秒
	{0x01,	0x01,	1,			0xC1,	{0x39,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 電流現在平均値
	{0x05,	0x21,	1,			0xC1,	{0x06,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 1-2相間電圧現在値
	{0x05,	0x41,	1,			0xC1,	{0x07,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 2-3相間電圧現在値
	{0x05,	0x61,	1,			0xC1,	{0x08,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 3-1相間電圧現在値
	{0x03,	0x21,	1,			0xC1,	{0x56,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 1-N相間電圧現在値
	{0x03,	0x41,	1,			0xC1,	{0x57,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 2-N相間電圧現在値
	{0x03,	0x61,	1,			0xC1,	{0x58,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 3-N相間電圧現在値
	{0x05,	0xA2,	1,			0xC1,	{0x5A,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 電圧最大値
	{0x05,	0xA3,	3,			0xC1,	{0x42,	0x43,	0x44,	0x00},	&make_bnet_mon_order,		&make_mon_reply2	},		// 電圧最大値発生年月日時分秒
	{0x05,	0x01,	1,			0xC1,	{0x59,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 電圧現在平均値
	{0x07,	0x01,	1,			0xC1,	{0x15,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 電力現在値
	{0x08,	0x01,	1,			0xC1,	{0x16,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 電力デマンド値
	{0x08,	0x02,	1,			0xC1,	{0x17,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 電力デマンド最大値
	{0x08,	0x03,	3,			0xC1,	{0x18,	0x19,	0x1A,	0x00},	&make_bnet_mon_order,		&make_mon_reply2	},		// 電力デマンド最大値発生年月日時分秒
	{0x09,	0x01,	1,			0xC1,	{0x34,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 無効電力現在値
	{0x0A,	0x01,	1,			0xC1,	{0x4E,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 無効電力デマンド値
	{0x0A,	0x02,	1,			0xC1,	{0x4F,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 無効電力デマンド最大値
	{0x0A,	0x03,	3,			0xC1,	{0x50,	0x51,	0x52,	0x00},	&make_bnet_mon_order,		&make_mon_reply2	},		// 無効電力デマンド最大値発生年月日時分秒
	{0x80,	0x01,	1,			0xE4,	{0x3F,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply3	},		// 電力量(積算値)
	{0x80,	0x21,	1,			0xE4,	{0x5C,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply3	},		// 時間電力量
	{0x80,	0x22,	1,			0xE4,	{0x5D,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply3	},		// 時間電力量最大値
	{0x80,	0x23,	3,			0xE4,	{0x5E,	0x5F,	0x60,	0x00},	&make_bnet_mon_order,		&make_mon_reply4	},		// 時間電力量最大値発生年月日時分秒
	{0x81,	0x01,	1,			0xE4,	{0x6F,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply3	},		// 無効電力量(積算値)
	{0x81,	0x21,	1,			0xE4,	{0x9C,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply3	},		// 時間無効電力量
	{0x81,	0x22,	1,			0xE4,	{0x9D,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply3	},		// 時間無効電力量最大値
	{0x81,	0x23,	3,			0xE4,	{0x9E,	0x9F,	0xA0,	0x00},	&make_bnet_mon_order,		&make_mon_reply4	},		// 時間無効電力量最大値発生年月日時分秒
	{0x11,	0x01,	1,			0xC1,	{0x0B,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 漏洩電流現在値
	{0x12,	0x01,	1,			0xC1,	{0x0C,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 漏洩電流デマンド値
	{0x12,	0x02,	1,			0xC1,	{0x0D,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 漏洩電流デマンド最大値
	{0x12,	0x03,	3,			0xC1,	{0x0E,	0x0F,	0x10,	0x00},	&make_bnet_mon_order,		&make_mon_reply2	},		// 漏洩電流デマンド最大値発生年月日時分秒
	{0x13,	0x01,	1,			0xC1,	{0xA9,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 高調波含有漏洩電流現在値
	{0x14,	0x01,	1,			0xC1,	{0xAA,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 高調波含有漏洩電流デマンド値
	{0x14,	0x02,	1,			0xC1,	{0xAB,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 高調波含有漏洩電流デマンド最大値
	{0x14,	0x03,	3,			0xC1,	{0xAC,	0xAD,	0xAE,	0x00},	&make_bnet_mon_order,		&make_mon_reply2	},		// 高調波含有漏洩電流デマンド最大値発生年月日時分秒
	{0x0D,	0x01,	1,			0xC1,	{0x1B,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 力率
	{0x0D,	0x02,	1,			0xC1,	{0x37,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 力率最大値
	{0x0F,	0x01,	1,			0xC1,	{0x45,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 周波数
	{0x15,	0x01,	1,			0xC1,	{0x01,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 事故電流
	{0x1D,	0x21,	1,			0xC1,	{0xAF,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 1相基本波電流現在値
	{0x1D,	0x41,	1,			0xC1,	{0xB0,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 2相基本波電流現在値
	{0x1D,	0x61,	1,			0xC1,	{0xB1,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 3相基本波電流現在値
	{0x1D,	0x81,	1,			0xC1,	{0xB2,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// N相基本波電流現在値
	{0x1D,	0xA2,	1,			0xC1,	{0xB3,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 基本波電流最大値
	{0x1F,	0x21,	1,			0xC1,	{0xCA,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 1相3次高調波電流現在値
	{0x1F,	0x41,	1,			0xC1,	{0xCD,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 2相3次高調波電流現在値
	{0x1F,	0x61,	1,			0xC1,	{0xD0,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 3相3次高調波電流現在値
	{0x1F,	0x81,	1,			0xC1,	{0xD3,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// N相3次高調波電流現在値
	{0x1F,	0xA2,	1,			0xC1,	{0xD6,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 3次高調波電流最大値
	{0x1F,	0xA3,	3,			0xC1,	{0xD7,	0xD8,	0xD9,	0x00},	&make_bnet_mon_order,		&make_mon_reply2	},		// 3次高調波電流最大値発生年月日時分秒
	{0x21,	0x21,	1,			0xC1,	{0xCB,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 1相5次高調波電流現在値
	{0x21,	0x41,	1,			0xC1,	{0xCE,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 2相5次高調波電流現在値
	{0x21,	0x61,	1,			0xC1,	{0xD1,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 3相5次高調波電流現在値
	{0x21,	0x81,	1,			0xC1,	{0xD4,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// N相5次高調波電流現在値
	{0x21,	0xA2,	1,			0xC1,	{0xDA,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 5次高調波電流最大値
	{0x21,	0xA3,	3,			0xC1,	{0xDB,	0xDC,	0xDD,	0x00},	&make_bnet_mon_order,		&make_mon_reply2	},		// 5次高調波電流最大値発生年月日時分秒
	{0x23,	0x21,	1,			0xC1,	{0xCC,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 1相7次高調波電流現在値
	{0x23,	0x41,	1,			0xC1,	{0xCF,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 2相7次高調波電流現在値
	{0x23,	0x61,	1,			0xC1,	{0xD2,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 3相7次高調波電流現在値
	{0x23,	0x81,	1,			0xC1,	{0xD5,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// N相7次高調波電流現在値
	{0x23,	0xA2,	1,			0xC1,	{0xDE,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 7次高調波電流最大値
	{0x23,	0xA3,	3,			0xC1,	{0xDF,	0xE0,	0xE1,	0x00},	&make_bnet_mon_order,		&make_mon_reply2	},		// 7次高調波電流最大値発生年月日時分秒
	{0x25,	0x21,	1,			0xC1,	{0x64,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 1相9次高調波電流現在値
	{0x25,	0x41,	1,			0xC1,	{0x6A,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 2相9次高調波電流現在値
	{0x25,	0x61,	1,			0xC1,	{0x71,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 3相9次高調波電流現在値
	{0x25,	0x81,	1,			0xC1,	{0x77,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// N相9次高調波電流現在値
	{0x25,	0xA2,	1,			0xC1,	{0x91,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 9次高調波電流最大値
	{0x25,	0xA3,	3,			0xC1,	{0x92,	0x93,	0x94,	0x00},	&make_bnet_mon_order,		&make_mon_reply2	},		// 9次高調波電流最大値発生年月日時分秒
	{0x27,	0x21,	1,			0xC1,	{0x65,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 1相11次高調波電流現在値
	{0x27,	0x41,	1,			0xC1,	{0x6B,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 2相11次高調波電流現在値
	{0x27,	0x61,	1,			0xC1,	{0x72,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 3相11次高調波電流現在値
	{0x27,	0x81,	1,			0xC1,	{0x78,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// N相11次高調波電流現在値
	{0x27,	0xA2,	1,			0xC1,	{0x95,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 11次高調波電流最大値
	{0x27,	0xA3,	3,			0xC1,	{0x96,	0x97,	0x98,	0x00},	&make_bnet_mon_order,		&make_mon_reply2	},		// 11次高調波電流最大値発生年月日時分秒
	{0x29,	0x21,	1,			0xC1,	{0x66,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 1相13次高調波電流現在値
	{0x29,	0x41,	1,			0xC1,	{0x6C,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 2相13次高調波電流現在値
	{0x29,	0x61,	1,			0xC1,	{0x73,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 3相13次高調波電流現在値
	{0x29,	0x81,	1,			0xC1,	{0x79,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// N相13次高調波電流現在値
	{0x29,	0xA2,	1,			0xC1,	{0x99,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 13次高調波電流最大値
	{0x29,	0xA3,	3,			0xC1,	{0x9A,	0x9B,	0x9C,	0x00},	&make_bnet_mon_order,		&make_mon_reply2	},		// 13次高調波電流最大値発生年月日時分秒
	{0x2B,	0x21,	1,			0xC1,	{0x67,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 1相15次高調波電流現在値
	{0x2B,	0x41,	1,			0xC1,	{0x6D,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 2相15次高調波電流現在値
	{0x2B,	0x61,	1,			0xC1,	{0x74,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 3相15次高調波電流現在値
	{0x2B,	0x81,	1,			0xC1,	{0x7A,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// N相15次高調波電流現在値
	{0x2B,	0xA2,	1,			0xC1,	{0x9D,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 15次高調波電流最大値
	{0x2B,	0xA3,	3,			0xC1,	{0x9E,	0x9F,	0xA0,	0x00},	&make_bnet_mon_order,		&make_mon_reply2	},		// 15次高調波電流最大値発生年月日時分秒
	{0x2D,	0x21,	1,			0xC1,	{0x68,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 1相17次高調波電流現在値
	{0x2D,	0x41,	1,			0xC1,	{0x6E,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 2相17次高調波電流現在値
	{0x2D,	0x61,	1,			0xC1,	{0x75,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 3相17次高調波電流現在値
	{0x2D,	0x81,	1,			0xC1,	{0x7B,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// N相17次高調波電流現在値
	{0x2D,	0xA2,	1,			0xC1,	{0xA1,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 17次高調波電流最大値
	{0x2D,	0xA3,	3,			0xC1,	{0xA2,	0xA3,	0xA4,	0x00},	&make_bnet_mon_order,		&make_mon_reply2	},		// 17次高調波電流最大値発生年月日時分秒
	{0x2F,	0x21,	1,			0xC1,	{0x69,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 1相19次高調波電流現在値
	{0x2F,	0x41,	1,			0xC1,	{0x6F,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 2相19次高調波電流現在値
	{0x2F,	0x61,	1,			0xC1,	{0x76,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 3相19次高調波電流現在値
	{0x2F,	0x81,	1,			0xC1,	{0x7C,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// N相19次高調波電流現在値
	{0x2F,	0xA2,	1,			0xC1,	{0xA5,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 19次高調波電流最大値
	{0x2F,	0xA3,	3,			0xC1,	{0xA6,	0xA7,	0xA8,	0x00},	&make_bnet_mon_order,		&make_mon_reply2	},		// 19次高調波電流最大値発生年月日時分秒
	{0x33,	0x21,	1,			0xC1,	{0xC6,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 1相総合高調波電流現在値
	{0x33,	0x41,	1,			0xC1,	{0xC7,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 2相総合高調波電流現在値
	{0x33,	0x61,	1,			0xC1,	{0xC8,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 3相総合高調波電流現在値
	{0x33,	0x81,	1,			0xC1,	{0xC9,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// N相総合高調波電流現在値
	{0x34,	0x21,	1,			0xC1,	{0xC2,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 1相総合高調波電流デマンド値
	{0x34,	0x41,	1,			0xC1,	{0xC3,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 2相総合高調波電流デマンド値
	{0x34,	0x61,	1,			0xC1,	{0xC4,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 3相総合高調波電流デマンド値
	{0x34,	0x81,	1,			0xC1,	{0xC5,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// N相総合高調波電流現在値
	{0x34,	0xA2,	1,			0xC1,	{0xBC,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 総合高調波電流デマンド最大値
	{0x34,	0xA3,	3,			0xC1,	{0xBD,	0xBE,	0xBF,	0x00},	&make_bnet_mon_order,		&make_mon_reply2	},		// 総合高調波電流デマンド最大値発生年月日時分秒
	{0x02,	0x14,	1,			0xC4,	{0x01,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 電流デマンド警報上限値
	{0x02,	0x15,	1,			0xC5,	{0x01,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_a	},		// 電流デマンド警報下限値
	{0xAE,	0x80,	1,			0x83,	{0x00,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply6	},		// 16ビットモニタ
	{0xF0,	0x80,	1,			0xC1,	{0x1C,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// 機種設定値
	{0xE0,	0x70,	1,			0xC1,	{0x1D,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// CT定格設定値(計測定格)
	{0xE0,	0x72,	1,			0xC1,	{0x1E,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// 極数設定値(極数)
	{0xE0,	0x86,	1,			0xC1,	{0x1F,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// 感度電流設定値(計測定格)
	{0xE0,	0x16,	1,			0xC1,	{0x20,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// デマンド時限(一括)
	{0xE0,	0x88,	1,			0xC1,	{0x24,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// 警報リセット方式設定値
	{0xE0,	0x13,	1,			0xC1,	{0x25,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// 相線式
	{0xF0,	0x81,	1,			0xC1,	{0x26,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// 本体アンペアフレーム
	{0xF0,	0xA0,	1,			0xC1,	{0x29,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// 用途別種別
	{0xE0,	0x87,	1,			0xC1,	{0x2C,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// 相切替設定値(1-3相接続)
	{0xF0,	0x85,	1,			0xC1,	{0x2D,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// 本体開閉回数
	{0xF0,	0x86,	1,			0xC1,	{0x2E,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// 本体トリップ回数
	{0xF0,	0xA1,	1,			0xC1,	{0x82,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// ETR機能有無
	{0xE0,	0x71,	1,			0xC1,	{0x27,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// 本体設定定格電流(Ir)
	{0xE0,	0x7E,	1,			0xC1,	{0x84,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// 瞬時引きはずし電流
	{0xF0,	0xA2,	1,			0xC1,	{0x85,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// INST基準値
	{0xE0,	0x83,	1,			0xC1,	{0x86,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// 漏電感度電流設定値
	{0xE0,	0x84,	1,			0xC1,	{0x87,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// 漏電動作時間設定値
	{0xF0,	0xB0,	1,			0xC1,	{0x88,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// プレアラーム設定情報
	{0xE0,	0x76,	1,			0xC1,	{0x89,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// PAL1ピックアップ電流
	{0xF0,	0xB1,	1,			0xC1,	{0x8A,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// PAL1時限設定電流
	{0xE0,	0x77,	1,			0xC1,	{0x8B,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// PAL1動作時間
	{0xE0,	0x74,	1,			0xC1,	{0x8C,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// PAL2ピックアップ電流
	{0xF0,	0xB2,	1,			0xC1,	{0x8D,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// PAL2時限設定電流
	{0xE0,	0x75,	1,			0xC1,	{0x8E,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// PAL2動作時間
	{0xF0,	0xFC,	1,			0xC1,	{0x8F,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// エラー情報
	{0xF0,	0xC0,	1,			0xC1,	{0xB4,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// 過電流引きはずし設定情報
	{0xE0,	0x7C,	1,			0xC1,	{0xB5,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// STDピックアップ電流
	{0xE0,	0x7D,	1,			0xC1,	{0xB6,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// STD動作時間
	{0xF0,	0xC1,	1,			0xC1,	{0xB7,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// GFRピックアップ電流
	{0xF0,	0xC2,	1,			0xC1,	{0xB8,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// GFR動作時間
	{0xF0,	0xC3,	1,			0xC1,	{0xB9,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// LTD時限設定電流
	{0xE0,	0x7B,	1,			0xC1,	{0xBA,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// LTD動作時間
	{0xF0,	0xD0,	1,			0xC1,	{0xEB,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// アラーム設定情報
	{0xF0,	0xD1,	1,			0xC1,	{0xEC,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// 電流デマンド設定値
	{0xF0,	0xD2,	1,			0xC1,	{0xED,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// 電流デマンド時限設定
	{0xF0,	0xD3,	1,			0xC1,	{0xEE,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// 不平衡アラーム設定
	{0xF0,	0xD4,	1,			0xC1,	{0xEF,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// 不平衡アラーム動作時間
	{0xF0,	0xD5,	1,			0xC1,	{0xF0,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// 欠相アラーム設定
	{0xF0,	0xD6,	1,			0xC1,	{0xF1,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// 欠相アラーム動作時間
	{0xF0,	0xD7,	1,			0xC1,	{0xF2,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// TALピックアップ温度
	{0xF0,	0xD8,	1,			0xC1,	{0xF3,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// TAL動作時間
	{0xE0,	0x81,	1,			0xC1,	{0xF4,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// EPAL感度電流
	{0xE0,	0x82,	1,			0xC1,	{0xF5,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b	},		// EPAL動作時間
	{0xE0,	0x01,	2,			0xE4,	{0xFD,	0xFE,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply5	},		// 現在時刻
//@[B001] 2015-02-12 壬生(追加) start
	{0x82,	0x01,	1,			0xE4,	{0x43,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply3	},		// 電力量(回生)(積算値)
//@[B001] 2015-02-12 壬生(追加) end
//@[F009] 2016-12-14 追加 (吉井) start
	{0xF0,	0x87,	1,			0xC1,	{0x2F,	0x00,	0x00,	0x00},	&make_bnet_mon_order,		&make_mon_reply1_b,	},		// 相順方向
//@[F009] 2016-12-14 追加 (吉井) end
	{CCLINK_TBL_END,0x00,	0,	0x00,	{0x00,	0x00,	0x00,	0x00},	(cclink_func2)NULL,			(cclink_func1)NULL	}		// テーブル終端
};

// 受信電文解析・リプライ電文作成テーブル(データセット)
static const CCLINK_CHECK_TBL		cclink_set_check_tbl[] = {
	//ｸﾞﾙｰﾌﾟﾁｬﾝﾈﾙ	B/NET変換処	BNETｺﾏﾝﾄﾞ/ﾁｬﾝﾈﾙ							B/NETオーダー電文作成モジュール
	//				理実行回数	ｺﾏﾝﾄﾞ	ch1		ch2		ch3		ch4									CC-Linkリプライ電文作成モジュール
	{0x80,	0x01,	1,			0xE6,	{0x3F,	0x00,	0x00,	0x00},	&make_bnet_set_order2,		&make_set_reply		},		// 電力量(積算値)
	{0x81,	0x01,	1,			0xE6,	{0x6F,	0x00,	0x00,	0x00},	&make_bnet_set_order2,		&make_set_reply		},		// 無効電力量(積算値)
	{0x02,	0x14,	1,			0xC2,	{0x01,	0x00,	0x00,	0x00},	&make_bnet_set_order1_a,	&make_set_reply		},		// 電流デマンド警報上限値
	{0x02,	0x15,	1,			0xC3,	{0x01,	0x00,	0x00,	0x00},	&make_bnet_set_order1_a,	&make_set_reply		},		// 電流デマンド警報下限値
	{0xAF,	0x80,	1,			0x9E,	{0x00,	0x00,	0x00,	0x00},	&make_bnet_set_order3,		&make_set_reply		},		// 16ビットセット/リセット
	{0xE0,	0x16,	1,			0xC0,	{0x20,	0x00,	0x00,	0x00},	&make_bnet_set_order1_b,	&make_set_reply		},		// デマンド時限(一括)
	{0xE0,	0x88,	1,			0xC0,	{0x24,	0x00,	0x00,	0x00},	&make_bnet_set_order1_b,	&make_set_reply		},		// 警報リセット方式設定値
	{0xE0,	0x13,	1,			0xC0,	{0x25,	0x00,	0x00,	0x00},	&make_bnet_set_order1_b,	&make_set_reply		},		// 相線式
	{0xE0,	0x87,	1,			0xC0,	{0x2C,	0x00,	0x00,	0x00},	&make_bnet_set_order1_b,	&make_set_reply		},		// 相切替設定値(1-3相接続)
	{0xE0,	0x7C,	1,			0xC0,	{0xB5,	0x00,	0x00,	0x00},	&make_bnet_set_order1_b,	&make_set_reply		},		// STDピックアップ電流
	{0xE0,	0x7D,	1,			0xC0,	{0xB6,	0x00,	0x00,	0x00},	&make_bnet_set_order1_b,	&make_set_reply		},		// STD動作時間
	{0xF0,	0xC1,	1,			0xC0,	{0xB7,	0x00,	0x00,	0x00},	&make_bnet_set_order1_b,	&make_set_reply		},		// GFRピックアップ電流
	{0xF0,	0xC2,	1,			0xC0,	{0xB8,	0x00,	0x00,	0x00},	&make_bnet_set_order1_b,	&make_set_reply		},		// GFR動作時間
	{0xF0,	0xC3,	1,			0xC0,	{0xB9,	0x00,	0x00,	0x00},	&make_bnet_set_order1_b,	&make_set_reply		},		// LTD時限設定電流
	{0xE0,	0x7B,	1,			0xC0,	{0xBA,	0x00,	0x00,	0x00},	&make_bnet_set_order1_b,	&make_set_reply		},		// LTD動作時間
	{0xF0,	0xD0,	1,			0xC0,	{0xEB,	0x00,	0x00,	0x00},	&make_bnet_set_order1_b,	&make_set_reply		},		// アラーム設定情報
	{0xF0,	0xD1,	1,			0xC0,	{0xEC,	0x00,	0x00,	0x00},	&make_bnet_set_order1_b,	&make_set_reply		},		// 電流デマンド設定値
	{0xF0,	0xD2,	1,			0xC0,	{0xED,	0x00,	0x00,	0x00},	&make_bnet_set_order1_b,	&make_set_reply		},		// 電流デマンド時限設定
	{0xF0,	0xD3,	1,			0xC0,	{0xEE,	0x00,	0x00,	0x00},	&make_bnet_set_order1_b,	&make_set_reply		},		// 不平衡アラーム設定
	{0xF0,	0xD4,	1,			0xC0,	{0xEF,	0x00,	0x00,	0x00},	&make_bnet_set_order1_b,	&make_set_reply		},		// 不平衡アラーム動作時間
	{0xF0,	0xD5,	1,			0xC0,	{0xF0,	0x00,	0x00,	0x00},	&make_bnet_set_order1_b,	&make_set_reply		},		// 欠相アラーム設定
	{0xF0,	0xD6,	1,			0xC0,	{0xF1,	0x00,	0x00,	0x00},	&make_bnet_set_order1_b,	&make_set_reply		},		// 欠相アラーム動作時間
	{0xF0,	0xD7,	1,			0xC0,	{0xF2,	0x00,	0x00,	0x00},	&make_bnet_set_order1_b,	&make_set_reply		},		// TALピックアップ温度
	{0xF0,	0xD8,	1,			0xC0,	{0xF3,	0x00,	0x00,	0x00},	&make_bnet_set_order1_b,	&make_set_reply		},		// TAL動作時間
	{0xE0,	0x81,	1,			0xC0,	{0xF4,	0x00,	0x00,	0x00},	&make_bnet_set_order1_b,	&make_set_reply		},		// EPAL感度電流
	{0xE0,	0x82,	1,			0xC0,	{0xF5,	0x00,	0x00,	0x00},	&make_bnet_set_order1_b,	&make_set_reply		},		// EPAL動作時間
//@[B001] 2015-02-17 壬生(追加) start
	{0x82,	0x01,	1,			0xE6,	{0x43,	0x00,	0x00,	0x00},	&make_bnet_set_order2,		&make_set_reply		},		// 電力量(回生)(積算値)
//@[B001] 2015-02-17 壬生(追加) end
	{CCLINK_TBL_END,0x00,	0,	0x00,	{0x00,	0x00,	0x00,	0x00},	(cclink_func2)NULL,			(cclink_func1)NULL	}		// テーブル終端
};

// 受信電文解析・リプライ電文作成テーブル(時計データセット)
static const CCLINK_CHECK_TBL		cclink_timeset_check_tbl[] = {
	//ｸﾞﾙｰﾌﾟﾁｬﾝﾈﾙ	B/NET変換処	BNETｺﾏﾝﾄﾞ/ﾁｬﾝﾈﾙ							B/NETオーダー電文作成モジュール
	//				理実行回数	ｺﾏﾝﾄﾞ	ch1		ch2		ch3		ch4									CC-Linkリプライ電文作成モジュール
	{0xE0,	0x01,	2,			0xE6,	{0xFD,	0xFE,	0x00,	0x00},	&make_bnet_timeset_order,	&make_timeset_reply},		// 現在時刻
	{CCLINK_TBL_END,0x00,	0,	0x00,	{0x00,	0x00,	0x00,	0x00},	(cclink_func2)NULL,			(cclink_func1)NULL	}		// テーブル終端
};

// エラーコード変換テーブル
static const uchar ErrChgTbl[ERR_CHG_TOTAL][2] = {
	//	B/NET					CC-Link							B/NET					CC-Link
	{	REPLY_ERR_CHNO,			DEVICE_ERR_CHANNEL	},		//	チャンネル番号範囲外	チャンネル異常	※ここでの一致は実際にはない
	{	REPLY_ERR_SET,			DEVICE_ERR_DATA		},		//	設定値範囲外			データ異常
	{	REPLY_ERR_HW,			DEVICE_ERR_HW		},		//	ハードウェア異常		H/W異常
	{	REPLY_ERR_CROSS,		DEVICE_ERR_CROSS	},		//	上下限クロス			上下限異常
	{	REPLY_ERR_NON_SUPPORT,	DEVICE_ERR_CMD		}		//	未定義コマンド			コマンド異常	※ここでの一致は実際にはない
};

// タイムオーバー時間設定用
static const uchar time_ovr_table[2][5] = {
	/* イニシャル設定時間 156K(3355.4432ms), 625K～10M(1677.7216ms) */
	{0xf0, 0x90, 0xb0, 0xd0, 0xd0},
	/* 通常設定時間  156K(838.8608ms), 625K(419.4304ms), 2.5M(104.8576ms), 5M 10M(52,4288ms) */
	{0xc0, 0xd0, 0xd0, 0xd0, 0xe0}
};

// CC-LINKリードテーブル
//@ [-01] 2013-11-11 変更 (石坂）start
//@static const CC_LINK_RD_WR_TBL CCLinkReadTbl[READ_NUM] = {
//@	// 格納先			格納元			データ長
//@	{&cclink_rd.mr_y1,  (uchar *)&MFP3.mr_y07, sizeof(MFP3.mr_y07)},	/* MR Y00-Y07 読込み */
//@	{&cclink_rd.mr_y2,  (uchar *)&MFP3.mr_y0f, sizeof(MFP3.mr_y0f)},	/* MR Y08-Y0F 読込み */
//@	{&cclink_rd.mr_y4,  (uchar *)&MFP3.mr_y1f, sizeof(MFP3.mr_y1f)},	/* MR Y18-Y1F 読込み */
//@	{cclink_rd.mr_buff, (uchar *)MFP3.mr_buf,  sizeof(MFP3.mr_buf)},	/* MR Buffer 読込み */
//@	{&cclink_rd.mr_st1, (uchar *)&MFP3.mr_st1, sizeof(MFP3.mr_st1)},	/* MR ST1 読込み */
//@	{&cclink_rd.mr_st2, (uchar *)&MFP3.mr_st2, sizeof(MFP3.mr_st2)}		/* MR ST2 読込み */
//@}:
static const CC_LINK_RD_TBL CCLinkReadTbl[READ_NUM] = {
	// 格納先				格納元					データ長
	{&cclink_rd.mr_y1,  	A_MR_Y07, 				sizeof(cclink_rd.mr_y1)},	// MR Y00-Y07 読込み
	{&cclink_rd.mr_y2,  	A_MR_Y0F, 				sizeof(cclink_rd.mr_y2)},	// MR Y08-Y0F 読込み
	{&cclink_rd.mr_y4,  	A_MR_Y1F, 				sizeof(cclink_rd.mr_y4)},	// MR Y18-Y1F 読込み
	{cclink_rd.mr_buff, 	A_MR_BUF_8,  			sizeof(cclink_rd.mr_buff)},	// MR Buffer 読込み
	{&cclink_rd.mr_st1, 	A_MR_ST1, 				sizeof(cclink_rd.mr_st1)},	// MR ST1 読込み
	{&cclink_rd.mr_st2, 	A_MR_ST2, 				sizeof(cclink_rd.mr_st2)}	// MR ST2 読込み
};
//@ [-01] 2013-11-11 変更 (石坂）end

// CC-LINKライトテーブル
//@ [-01] 2013-11-11 変更 (石坂）start
//@static const CC_LINK_RD_WR_TBL CCLinkWriteTbl[WRITE_NUM] = {
//@	// 格納先			格納元			データ長
//@	{(uchar *)MFP3.rm_buf,  cclink_wr.rm_buff, sizeof(MFP3.rm_buf)},	/* RM Buffer 書込み */
//@	{(uchar *)&MFP3.rm_x07, &cclink_wr.rm_x1,  sizeof(MFP3.rm_x07)},	/* RM X00-X07 書込み */
//@	{(uchar *)&MFP3.rm_x0f, &cclink_wr.rm_x2,  sizeof(MFP3.rm_x0f)},	/* RM X08-X0F 書込み */
//@	{(uchar *)&MFP3.rm_x1f, &cclink_wr.rm_x4,  sizeof(MFP3.rm_x1f)}		/* RM X18-X1F 書込み */
//@};
static const CC_LINK_WR_TBL CCLinkWriteTbl[WRITE_NUM] = {
	// 格納先				格納元					データ長
	{A_RM_BUF_0,	  		cclink_wr.rm_buff, 		sizeof(cclink_wr.rm_buff)},	// RM Buffer 書込み
	{A_RM_X07, 				&cclink_wr.rm_x1,  		sizeof(cclink_wr.rm_x1)},	// RM X00-X07 書込み
	{A_RM_X0F, 				&cclink_wr.rm_x2,  		sizeof(cclink_wr.rm_x2)},	// RM X08-X0F 書込み
	{A_RM_X1F, 				&cclink_wr.rm_x4,  		sizeof(cclink_wr.rm_x4)}	// RM X18-X1F 書込み
};
//@ [-01] 2013-11-11 変更 (石坂）end

enum {								// CC-LINKリードテーブル位置
	RD_TBL_POS_Y00_Y07	= 0,		// MR Y00-Y07 読込み
	RD_TBL_POS_Y08_Y0F,				// MR Y08-Y0F 読込み
	RD_TBL_POS_Y18_Y1F,				// MR Y18-Y1F 読込み
	RD_TBL_POS_MR_BUFF,				// MR Buffer 読込み
	RD_TBL_POS_MR_ST1,				// MR ST1 読込み
	RD_TBL_POS_MR_ST2				// MR ST2 読込み
};

enum {								// CC-LINKライトテーブル位置
	WR_TBL_POS_RM_BUFF	= 0,		// RM Buffer 読込み
	WR_TBL_POS_X00_X07,				// RM X00-X07 読込み
	WR_TBL_POS_X08_X0F,				// RM X08-X0F 読込み
	WR_TBL_POS_X18_X1F				// RM X18-X1F 読込み
};

/********************************************************************/
/*		旧コマンド対応用の追加										*/
/********************************************************************/
// 受信電文解析・リプライ電文作成テーブル(16ビットモニタ)
static const CCLINK_CHECK_TBL		cclink_old_16mon_check_tbl[] = {
	//ｸﾞﾙｰﾌﾟﾁｬﾝﾈﾙ	B/NET変換処	BNETｺﾏﾝﾄﾞ/ﾁｬﾝﾈﾙ							B/NETオーダー電文作成モジュール
	//				理実行回数	ｺﾏﾝﾄﾞ	ch1		ch2		ch3		ch4										CC-Linkリプライ電文作成モジュール
	{0x00,	0x00,	1,			0x83,	{0x00,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old7	},		// 16ビットモニタ
	{0x00,	CCLINK_TBL_END,	0,	0x00,	{0x00,	0x00,	0x00,	0x00},	(cclink_func2)NULL,				(cclink_func1)NULL		}		// テーブル終端
};

// 受信電文解析・リプライ電文作成テーブル(16ビットセット/リセット)
static const CCLINK_CHECK_TBL		cclink_old_16set_check_tbl[] = {
	//ｸﾞﾙｰﾌﾟﾁｬﾝﾈﾙ	B/NET変換処	BNETｺﾏﾝﾄﾞ/ﾁｬﾝﾈﾙ							B/NETオーダー電文作成モジュール
	//				理実行回数	ｺﾏﾝﾄﾞ	ch1		ch2		ch3		ch4										CC-Linkリプライ電文作成モジュール
	{0x00,	0x00,	1,			0x9E,	{0x00,	0x00,	0x00,	0x00},	&make_bnet_set_order_from_old1,	&make_set_reply_old		},		// 16ビットセット/リセット
	{0x00,	CCLINK_TBL_END,	0,	0x00,	{0x00,	0x00,	0x00,	0x00},	(cclink_func2)NULL,				(cclink_func1)NULL		}		// テーブル終端
};

// 受信電文解析・リプライ電文作成テーブル(アナログデータ設定)
static const CCLINK_CHECK_TBL		cclink_old_anaset_check_tbl[] = {
	//ｸﾞﾙｰﾌﾟﾁｬﾝﾈﾙ	B/NET変換処	BNETｺﾏﾝﾄﾞ/ﾁｬﾝﾈﾙ							B/NETオーダー電文作成モジュール
	//				理実行回数	ｺﾏﾝﾄﾞ	ch1		ch2		ch3		ch4										CC-Linkリプライ電文作成モジュール
	{0x00,	0x20,	1,			0xC0,	{0x20,	0x00,	0x00,	0x00},	&make_bnet_set_order_from_old2,	&make_set_reply_old		},		// デマンド時限(一括)
	{0x00,	0x21,	1,			0xC0,	{0x21,	0x00,	0x00,	0x00},	&make_bnet_set_order_from_old2,	&make_set_reply_old		},		// EPAL設定値★
	{0x00,	0x22,	1,			0xC0,	{0x22,	0x00,	0x00,	0x00},	&make_bnet_set_order_from_old5,	&make_set_reply_old		},		// アナログch設定値1★
	{0x00,	0x23,	1,			0xC0,	{0x23,	0x00,	0x00,	0x00},	&make_bnet_set_order_from_old5,	&make_set_reply_old		},		// アナログch設定値2★
	{0x00,	0x24,	1,			0xC0,	{0x24,	0x00,	0x00,	0x00},	&make_bnet_set_order_from_old2,	&make_set_reply_old		},		// 警報リセット方式設定値
	{0x00,	0x25,	1,			0xC0,	{0x25,	0x00,	0x00,	0x00},	&make_bnet_set_order_from_old2,	&make_set_reply_old		},		// 相線式
	{0x00,	0x2C,	1,			0xC0,	{0x2C,	0x00,	0x00,	0x00},	&make_bnet_set_order_from_old2,	&make_set_reply_old		},		// 相切替設定値
	{0x00,	0xB5,	1,			0xC0,	{0xB5,	0x00,	0x00,	0x00},	&make_bnet_set_order_from_old2,	&make_set_reply_old		},		// STDピックアップ電流
	{0x00,	0xB6,	1,			0xC0,	{0xB6,	0x00,	0x00,	0x00},	&make_bnet_set_order_from_old2,	&make_set_reply_old		},		// STD動作時間
	{0x00,	0xB7,	1,			0xC0,	{0xB7,	0x00,	0x00,	0x00},	&make_bnet_set_order_from_old2,	&make_set_reply_old		},		// GFRピックアップ電流
	{0x00,	0xB8,	1,			0xC0,	{0xB8,	0x00,	0x00,	0x00},	&make_bnet_set_order_from_old2,	&make_set_reply_old		},		// GFR動作時間
	{0x00,	0xB9,	1,			0xC0,	{0xB9,	0x00,	0x00,	0x00},	&make_bnet_set_order_from_old2,	&make_set_reply_old		},		// LTD時限設定電流
	{0x00,	0xBA,	1,			0xC0,	{0xBA,	0x00,	0x00,	0x00},	&make_bnet_set_order_from_old2,	&make_set_reply_old		},		// LTD動作時間
	{0x00,	0xEB,	1,			0xC0,	{0xEB,	0x00,	0x00,	0x00},	&make_bnet_set_order_from_old2,	&make_set_reply_old		},		// アラーム設定情報
	{0x00,	0xEC,	1,			0xC0,	{0xEC,	0x00,	0x00,	0x00},	&make_bnet_set_order_from_old2,	&make_set_reply_old		},		// 電流デマンド設定値
	{0x00,	0xED,	1,			0xC0,	{0xED,	0x00,	0x00,	0x00},	&make_bnet_set_order_from_old2,	&make_set_reply_old		},		// 電流デマンド時限設定
	{0x00,	0xEE,	1,			0xC0,	{0xEE,	0x00,	0x00,	0x00},	&make_bnet_set_order_from_old2,	&make_set_reply_old		},		// 不平衡アラーム設定
	{0x00,	0xEF,	1,			0xC0,	{0xEF,	0x00,	0x00,	0x00},	&make_bnet_set_order_from_old2,	&make_set_reply_old		},		// 不平衡アラーム動作時間
	{0x00,	0xF0,	1,			0xC0,	{0xF0,	0x00,	0x00,	0x00},	&make_bnet_set_order_from_old2,	&make_set_reply_old		},		// 欠相アラーム設定
	{0x00,	0xF1,	1,			0xC0,	{0xF1,	0x00,	0x00,	0x00},	&make_bnet_set_order_from_old2,	&make_set_reply_old		},		// 欠相アラーム動作時間
	{0x00,	0xF2,	1,			0xC0,	{0xF2,	0x00,	0x00,	0x00},	&make_bnet_set_order_from_old2,	&make_set_reply_old		},		// TALピックアップ温度
	{0x00,	0xF3,	1,			0xC0,	{0xF3,	0x00,	0x00,	0x00},	&make_bnet_set_order_from_old2,	&make_set_reply_old		},		// TAL動作時間
	{0x00,	0xF4,	1,			0xC0,	{0xF4,	0x00,	0x00,	0x00},	&make_bnet_set_order_from_old2,	&make_set_reply_old		},		// EPAL感度電流
	{0x00,	0xF5,	1,			0xC0,	{0xF5,	0x00,	0x00,	0x00},	&make_bnet_set_order_from_old2,	&make_set_reply_old		},		// EPAL動作時間
	{0x00,	CCLINK_TBL_END,	0,	0x00,	{0x00,	0x00,	0x00,	0x00},	(cclink_func2)NULL,				(cclink_func1)NULL		}		// テーブル終端
};

// 受信電文解析・リプライ電文作成テーブル(アナログモニタ)
static const CCLINK_CHECK_TBL		cclink_old_anamon_check_tbl[] = {
	//ｸﾞﾙｰﾌﾟﾁｬﾝﾈﾙ	B/NET変換処	BNETｺﾏﾝﾄﾞ/ﾁｬﾝﾈﾙ							B/NETオーダー電文作成モジュール
	//				理実行回数	ｺﾏﾝﾄﾞ	ch1		ch2		ch3		ch4										CC-Linkリプライ電文作成モジュール
	{0x00,	0x01,	1,			0xC1,	{0x01,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 事故電流
	{0x00,	0x02,	1,			0xC1,	{0x02,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 1相電流現在値
	{0x00,	0x03,	1,			0xC1,	{0x03,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 2相電流現在値
	{0x00,	0x04,	1,			0xC1,	{0x04,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 3相電流現在値
	{0x00,	0x05,	1,			0xC1,	{0x05,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// N相電流現在値
	{0x00,	0x06,	1,			0xC1,	{0x06,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 1-2相間電圧現在値
	{0x00,	0x07,	1,			0xC1,	{0x07,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 2-3相間電圧現在値
	{0x00,	0x08,	1,			0xC1,	{0x08,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 3-1相間電圧現在値
	{0x00,	0x0B,	1,			0xC1,	{0x0B,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 漏洩電流現在値
	{0x00,	0x0C,	1,			0xC1,	{0x0C,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 漏洩電流デマンド値
	{0x00,	0x0D,	1,			0xC1,	{0x0D,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 漏洩電流デマンド最大値
	{0x00,	0x0E,	3,			0xC1,	{0x0E,	0x0F,	0x10,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old2_dt	},		// 漏洩電流デマンド最大値発生年月日時分秒
	{0x00,	0x11,	1,			0xC1,	{0x11,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 電流デマンド最大値
	{0x00,	0x12,	3,			0xC1,	{0x12,	0x13,	0x14,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old2_dt	},		// 電流デマンド最大値発生年月日時分秒
	{0x00,	0x15,	1,			0xC1,	{0x15,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 電力現在値
	{0x00,	0x16,	1,			0xC1,	{0x16,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 電力デマンド値
	{0x00,	0x17,	1,			0xC1,	{0x17,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 電力デマンド最大値
	{0x00,	0x18,	3,			0xC1,	{0x18,	0x19,	0x1A,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old2_dt	},		// 電力デマンド最大値発生年月日時分秒
	{0x00,	0x1B,	1,			0xC1,	{0x1B,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 力率
	{0x00,	0x1C,	1,			0xC1,	{0x1C,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 機種設定値
	{0x00,	0x1D,	1,			0xC1,	{0x1D,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// CT定格設定値(計測定格)
	{0x00,	0x1E,	1,			0xC1,	{0x1E,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 極数設定値(極数)
	{0x00,	0x1F,	1,			0xC1,	{0x1F,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 感度電流設定値(計測定格)
	{0x00,	0x20,	1,			0xC1,	{0x20,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// デマンド時限(一括)
	{0x00,	0x21,	1,			0xC1,	{0x21,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// EPAL設定値★
	{0x00,	0x22,	1,			0xC1,	{0x22,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// アナログch設定値1★
	{0x00,	0x23,	1,			0xC1,	{0x23,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// アナログch設定値2★
	{0x00,	0x24,	1,			0xC1,	{0x24,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 警報リセット方式設定値
	{0x00,	0x25,	1,			0xC1,	{0x25,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 相線式
	{0x00,	0x26,	1,			0xC1,	{0x26,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 本体アンペアフレーム
	{0x00,	0x27,	1,			0xC1,	{0x27,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 本体設定定格電流
	{0x00,	0x28,	1,			0xC1,	{0x28,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// PALピックアップ設定値(PAL1ピックアップ電流)★
	{0x00,	0x29,	1,			0xC1,	{0x29,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 用途別種別
	{0x00,	0x2C,	1,			0xC1,	{0x2C,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 相切替設定値(1-3相接続)
	{0x00,	0x2D,	1,			0xC1,	{0x2D,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 本体開閉回数
	{0x00,	0x2E,	1,			0xC1,	{0x2E,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 本体トリップ回数
	{0x00,	0x34,	1,			0xC1,	{0x34,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 無効電力現在値
	{0x00,	0x37,	1,			0xC1,	{0x37,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 力率最大値
	{0x00,	0x38,	1,			0xC1,	{0x38,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// △ 未使用(力率最小値)
	{0x00,	0x39,	1,			0xC1,	{0x39,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 電流現在平均値
	{0x00,	0x3A,	1,			0xC1,	{0x3A,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 電流現在最大値
	{0x00,	0x3B,	1,			0xC1,	{0x3B,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 1相電流デマンド現在値
	{0x00,	0x3C,	1,			0xC1,	{0x3C,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 2相電流デマンド現在値
	{0x00,	0x3D,	1,			0xC1,	{0x3D,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 3相電流デマンド現在値
	{0x00,	0x3E,	1,			0xC1,	{0x3E,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// N相電流デマンド現在値
	{0x00,	0x3F,	1,			0xC1,	{0x3F,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 最大相電流デマンド現在値
	{0x00,	0x40,	1,			0xC1,	{0x40,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// △ 未使用(電流デマンド最小値)
	{0x00,	0x42,	3,			0xC1,	{0x42,	0x43,	0x44,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old2_dt	},		// 電圧最大値発生年月日時分秒
	{0x00,	0x45,	1,			0xC1,	{0x45,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 周波数
	{0x00,	0x48,	1,			0xC1,	{0x48,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// △ 未使用(デマンド時限(電流))
	{0x00,	0x49,	1,			0xC1,	{0x49,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// △ 未使用(デマンド時限(電力))
	{0x00,	0x4E,	1,			0xC1,	{0x4E,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 無効電力デマンド値
	{0x00,	0x4F,	1,			0xC1,	{0x4F,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 無効電力デマンド最大値
	{0x00,	0x50,	3,			0xC1,	{0x50,	0x51,	0x52,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old2_dt	},		// 無効電力デマンド最大値発生年月日時分秒
	{0x00,	0x56,	1,			0xC1,	{0x56,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 1-N相間電圧現在値
	{0x00,	0x57,	1,			0xC1,	{0x57,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 2-N相間電圧現在値
	{0x00,	0x58,	1,			0xC1,	{0x58,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 3-N相間電圧現在値
	{0x00,	0x59,	1,			0xC1,	{0x59,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 電圧現在平均値
	{0x00,	0x5A,	1,			0xC1,	{0x5A,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 電圧最大値
	{0x00,	0x5E,	1,			0xC1,	{0x5E,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// △ 未使用(電圧最小値)
	{0x00,	0x64,	1,			0xC1,	{0x64,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 1相9次高調波電流現在値
	{0x00,	0x65,	1,			0xC1,	{0x65,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 1相11次高調波電流現在値
	{0x00,	0x66,	1,			0xC1,	{0x66,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 1相13次高調波電流現在値
	{0x00,	0x67,	1,			0xC1,	{0x67,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 1相15次高調波電流現在値
	{0x00,	0x68,	1,			0xC1,	{0x68,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 1相17次高調波電流現在値
	{0x00,	0x69,	1,			0xC1,	{0x69,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 1相19次高調波電流現在値
	{0x00,	0x6A,	1,			0xC1,	{0x6A,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 2相9次高調波電流現在値
	{0x00,	0x6B,	1,			0xC1,	{0x6B,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 2相11次高調波電流現在値
	{0x00,	0x6C,	1,			0xC1,	{0x6C,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 2相13次高調波電流現在値
	{0x00,	0x6D,	1,			0xC1,	{0x6D,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 2相15次高調波電流現在値
	{0x00,	0x6E,	1,			0xC1,	{0x6E,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 2相17次高調波電流現在値
	{0x00,	0x6F,	1,			0xC1,	{0x6F,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 2相19次高調波電流現在値
	{0x00,	0x71,	1,			0xC1,	{0x71,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 3相9次高調波電流現在値
	{0x00,	0x72,	1,			0xC1,	{0x72,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 3相11次高調波電流現在値
	{0x00,	0x73,	1,			0xC1,	{0x73,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 3相13次高調波電流現在値
	{0x00,	0x74,	1,			0xC1,	{0x74,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 3相15次高調波電流現在値
	{0x00,	0x75,	1,			0xC1,	{0x75,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 3相17次高調波電流現在値
	{0x00,	0x76,	1,			0xC1,	{0x76,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 3相19次高調波電流現在値
	{0x00,	0x77,	1,			0xC1,	{0x77,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// N相9次高調波電流現在値
	{0x00,	0x78,	1,			0xC1,	{0x78,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// N相11次高調波電流現在値
	{0x00,	0x79,	1,			0xC1,	{0x79,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// N相13次高調波電流現在値
	{0x00,	0x7A,	1,			0xC1,	{0x7A,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// N相15次高調波電流現在値
	{0x00,	0x7B,	1,			0xC1,	{0x7B,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// N相17次高調波電流現在値
	{0x00,	0x7C,	1,			0xC1,	{0x7C,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// N相19次高調波電流現在値
	{0x00,	0x82,	1,			0xC1,	{0x82,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// ETR機能有無
	{0x00,	0x83,	1,			0xC1,	{0x83,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 設定電流★
	{0x00,	0x84,	1,			0xC1,	{0x84,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 瞬時引きはずし電流
	{0x00,	0x85,	1,			0xC1,	{0x85,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// INST基準値
	{0x00,	0x86,	1,			0xC1,	{0x86,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 漏電感度電流設定値
	{0x00,	0x87,	1,			0xC1,	{0x87,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 漏電動作時間設定値
	{0x00,	0x88,	1,			0xC1,	{0x88,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// プレアラーム設定情報
	{0x00,	0x89,	1,			0xC1,	{0x89,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// PAL1ピックアップ電流
	{0x00,	0x8A,	1,			0xC1,	{0x8A,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// PAL1時限設定電流
	{0x00,	0x8B,	1,			0xC1,	{0x8B,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// PAL1動作時間
	{0x00,	0x8C,	1,			0xC1,	{0x8C,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// PAL2ピックアップ電流
	{0x00,	0x8D,	1,			0xC1,	{0x8D,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// PAL2時限設定電流
	{0x00,	0x8E,	1,			0xC1,	{0x8E,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// PAL2動作時間
	{0x00,	0x8F,	1,			0xC1,	{0x8F,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// エラー情報
	{0x00,	0x91,	1,			0xC1,	{0x91,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 9次高調波電流最大値
	{0x00,	0x92,	3,			0xC1,	{0x92,	0x93,	0x94,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old2_dt	},		// 9次高調波電流最大値発生年月日時分秒
	{0x00,	0x95,	1,			0xC1,	{0x95,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 11次高調波電流最大値
	{0x00,	0x96,	3,			0xC1,	{0x96,	0x97,	0x98,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old2_dt	},		// 11次高調波電流最大値発生年月日時分秒
	{0x00,	0x99,	1,			0xC1,	{0x99,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 13次高調波電流最大値
	{0x00,	0x9A,	3,			0xC1,	{0x9A,	0x9B,	0x9C,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old2_dt	},		// 13次高調波電流最大値発生年月日時分秒
	{0x00,	0x9D,	1,			0xC1,	{0x9D,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 15次高調波電流最大値
	{0x00,	0x9E,	3,			0xC1,	{0x9E,	0x9F,	0xA0,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old2_dt	},		// 15次高調波電流最大値発生年月日時分秒
	{0x00,	0xA1,	1,			0xC1,	{0xA1,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 17次高調波電流最大値
	{0x00,	0xA2,	3,			0xC1,	{0xA2,	0xA3,	0xA4,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old2_dt	},		// 17次高調波電流最大値発生年月日時分秒
	{0x00,	0xA5,	1,			0xC1,	{0xA5,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 19次高調波電流最大値
	{0x00,	0xA6,	3,			0xC1,	{0xA6,	0xA7,	0xA8,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old2_dt	},		// 19次高調波電流最大値発生年月日時分秒
	{0x00,	0xA9,	1,			0xC1,	{0xA9,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 高調波含有漏洩電流現在値
	{0x00,	0xAA,	1,			0xC1,	{0xAA,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 高調波含有漏洩電流デマンド値
	{0x00,	0xAB,	1,			0xC1,	{0xAB,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 高調波含有漏洩電流デマンド最大値
	{0x00,	0xAC,	3,			0xC1,	{0xAC,	0xAD,	0xAE,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old2_dt	},		// 高調波含有漏洩電流デマンド最大値発生年月日時分秒
	{0x00,	0xAF,	1,			0xC1,	{0xAF,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 1相基本波電流現在値
	{0x00,	0xB0,	1,			0xC1,	{0xB0,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 2相基本波電流現在値
	{0x00,	0xB1,	1,			0xC1,	{0xB1,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 3相基本波電流現在値
	{0x00,	0xB2,	1,			0xC1,	{0xB2,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// N相基本波電流現在値
	{0x00,	0xB3,	1,			0xC1,	{0xB3,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 基本波電流最大値
	{0x00,	0xB4,	1,			0xC1,	{0xB4,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 過電流引きはずし設定情報
	{0x00,	0xB5,	1,			0xC1,	{0xB5,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// STDピックアップ電流
	{0x00,	0xB6,	1,			0xC1,	{0xB6,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// STD動作時間
	{0x00,	0xB7,	1,			0xC1,	{0xB7,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// GFRピックアップ電流
	{0x00,	0xB8,	1,			0xC1,	{0xB8,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// GFR動作時間
	{0x00,	0xB9,	1,			0xC1,	{0xB9,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// LTD時限設定電流
	{0x00,	0xBA,	1,			0xC1,	{0xBA,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// LTD動作時間
	{0x00,	0xBC,	1,			0xC1,	{0xBC,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 総合高調波電流デマンド最大値
	{0x00,	0xBD,	3,			0xC1,	{0xBD,	0xBE,	0xBF,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old2_dt	},		// 総合高調波電流デマンド最大値発生年月日時分秒
	{0x00,	0xC2,	1,			0xC1,	{0xC2,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 1相総合高調波電流デマンド値
	{0x00,	0xC3,	1,			0xC1,	{0xC3,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 2相総合高調波電流デマンド値
	{0x00,	0xC4,	1,			0xC1,	{0xC4,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 3相総合高調波電流デマンド値
	{0x00,	0xC5,	1,			0xC1,	{0xC5,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// N相総合高調波電流現在値
	{0x00,	0xC6,	1,			0xC1,	{0xC6,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 1相総合高調波電流現在値
	{0x00,	0xC7,	1,			0xC1,	{0xC7,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 2相総合高調波電流現在値
	{0x00,	0xC8,	1,			0xC1,	{0xC8,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 3相総合高調波電流現在値
	{0x00,	0xC9,	1,			0xC1,	{0xC9,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// N相総合高調波電流現在値
	{0x00,	0xCA,	1,			0xC1,	{0xCA,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 1相3次高調波電流現在値
	{0x00,	0xCB,	1,			0xC1,	{0xCB,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 1相5次高調波電流現在値
	{0x00,	0xCC,	1,			0xC1,	{0xCC,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 1相7次高調波電流現在値
	{0x00,	0xCD,	1,			0xC1,	{0xCD,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 2相3次高調波電流現在値
	{0x00,	0xCE,	1,			0xC1,	{0xCE,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 2相5次高調波電流現在値
	{0x00,	0xCF,	1,			0xC1,	{0xCF,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 2相7次高調波電流現在値
	{0x00,	0xD0,	1,			0xC1,	{0xD0,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 3相3次高調波電流現在値
	{0x00,	0xD1,	1,			0xC1,	{0xD1,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 3相5次高調波電流現在値
	{0x00,	0xD2,	1,			0xC1,	{0xD2,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 3相7次高調波電流現在値
	{0x00,	0xD3,	1,			0xC1,	{0xD3,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// N相3次高調波電流現在値
	{0x00,	0xD4,	1,			0xC1,	{0xD4,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// N相5次高調波電流現在値
	{0x00,	0xD5,	1,			0xC1,	{0xD5,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// N相7次高調波電流現在値
	{0x00,	0xD6,	1,			0xC1,	{0xD6,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 3次高調波電流最大値
	{0x00,	0xD7,	3,			0xC1,	{0xD7,	0xD8,	0xD9,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old2_dt	},		// 3次高調波電流最大値発生年月日時分秒
	{0x00,	0xDA,	1,			0xC1,	{0xDA,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 5次高調波電流最大値
	{0x00,	0xDB,	3,			0xC1,	{0xDB,	0xDC,	0xDD,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old2_dt	},		// 5次高調波電流最大値発生年月日時分秒
	{0x00,	0xDE,	1,			0xC1,	{0xDE,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 7次高調波電流最大値
	{0x00,	0xDF,	3,			0xC1,	{0xDF,	0xE0,	0xE1,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old2_dt	},		// 7次高調波電流最大値発生年月日時分秒
	{0x00,	0xE2,	1,			0xC1,	{0xE2,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// △ 未使用(電力デマンド最小値)
	{0x00,	0xE6,	1,			0xC1,	{0xE6,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// △ 未使用(漏洩電流デマンド最小値)
	{0x00,	0xEA,	1,			0xC1,	{0xEA,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// △ 未使用(高調波含有漏洩電流デマンド最小値)
	{0x00,	0xEB,	1,			0xC1,	{0xEB,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// アラーム設定情報
	{0x00,	0xEC,	1,			0xC1,	{0xEC,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 電流デマンド設定値
	{0x00,	0xED,	1,			0xC1,	{0xED,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 電流デマンド時限設定
	{0x00,	0xEE,	1,			0xC1,	{0xEE,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 不平衡アラーム設定
	{0x00,	0xEF,	1,			0xC1,	{0xEF,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 不平衡アラーム動作時間
	{0x00,	0xF0,	1,			0xC1,	{0xF0,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 欠相アラーム設定
	{0x00,	0xF1,	1,			0xC1,	{0xF1,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 欠相アラーム動作時間
	{0x00,	0xF2,	1,			0xC1,	{0xF2,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// TALピックアップ温度
	{0x00,	0xF3,	1,			0xC1,	{0xF3,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// TAL動作時間
	{0x00,	0xF4,	1,			0xC1,	{0xF4,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// EPAL感度電流
	{0x00,	0xF5,	1,			0xC1,	{0xF5,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// EPAL動作時間
	{0x00,	0xF7,	1,			0xC1,	{0xF7,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 電力現在値(小数2桁、3桁)★
	{0x00,	0xFB,	1,			0xC1,	{0xFB,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 無効電力現在値(小数2桁、3桁)★
//@[B001] 2015-02-12 壬生(追加) start
	{0x00,	0x2F,	1,			0xC1,	{0x2F,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 相順
//@[B001] 2015-02-12 壬生(追加) end
	{0x00,	CCLINK_TBL_END,	0,	0x00,	{0x00,	0x00,	0x00,	0x00},	(cclink_func2)NULL,				(cclink_func1)NULL		}		// テーブル終端
};

// 受信電文解析・リプライ電文作成テーブル(上限値設定)
static const CCLINK_CHECK_TBL		cclink_old_upperset_check_tbl[] = {
	//ｸﾞﾙｰﾌﾟﾁｬﾝﾈﾙ	B/NET変換処	BNETｺﾏﾝﾄﾞ/ﾁｬﾝﾈﾙ							B/NETオーダー電文作成モジュール
	//				理実行回数	ｺﾏﾝﾄﾞ	ch1		ch2		ch3		ch4									CC-Linkリプライ電文作成モジュール
	{0x00,	0x01,	1,			0xC2,	{0x01,	0x00,	0x00,	0x00},	&make_bnet_set_order_from_old2,	&make_set_reply_old		},		// 電流デマンド警報上限値
	{0x00,	CCLINK_TBL_END,	0,	0x00,	{0x00,	0x00,	0x00,	0x00},	(cclink_func2)NULL,				(cclink_func1)NULL		}		// テーブル終端
};

// 受信電文解析・リプライ電文作成テーブル(下限値設定)
static const CCLINK_CHECK_TBL		cclink_old_lowerset_check_tbl[] = {
	//ｸﾞﾙｰﾌﾟﾁｬﾝﾈﾙ	B/NET変換処	BNETｺﾏﾝﾄﾞ/ﾁｬﾝﾈﾙ							B/NETオーダー電文作成モジュール
	//				理実行回数	ｺﾏﾝﾄﾞ	ch1		ch2		ch3		ch4										CC-Linkリプライ電文作成モジュール
	{0x00,	0x01,	1,			0xC3,	{0x01,	0x00,	0x00,	0x00},	&make_bnet_set_order_from_old2,	&make_set_reply_old		},		// 電流デマンド警報下限値
	{0x00,	CCLINK_TBL_END,	0,	0x00,	{0x00,	0x00,	0x00,	0x00},	(cclink_func2)NULL,				(cclink_func1)NULL		}		// テーブル終端
};

// 受信電文解析・リプライ電文作成テーブル(上限値モニタ)
static const CCLINK_CHECK_TBL		cclink_old_uppermon_check_tbl[] = {
	//ｸﾞﾙｰﾌﾟﾁｬﾝﾈﾙ	B/NET変換処	BNETｺﾏﾝﾄﾞ/ﾁｬﾝﾈﾙ							B/NETオーダー電文作成モジュール
	//				理実行回数	ｺﾏﾝﾄﾞ	ch1		ch2		ch3		ch4										CC-Linkリプライ電文作成モジュール
	{0x00,	0x01,	1,			0xC4,	{0x01,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 電流デマンド警報上限値
	{0x00,	CCLINK_TBL_END,	0,	0x00,	{0x00,	0x00,	0x00,	0x00},	(cclink_func2)NULL,				(cclink_func1)NULL		}		// テーブル終端
};

// 受信電文解析・リプライ電文作成テーブル(下限値モニタ)
static const CCLINK_CHECK_TBL		cclink_old_lowermon_check_tbl[] = {
	//ｸﾞﾙｰﾌﾟﾁｬﾝﾈﾙ	B/NET変換処	BNETｺﾏﾝﾄﾞ/ﾁｬﾝﾈﾙ							B/NETオーダー電文作成モジュール
	//				理実行回数	ｺﾏﾝﾄﾞ	ch1		ch2		ch3		ch4										CC-Linkリプライ電文作成モジュール
	{0x00,	0x01,	1,			0xC5,	{0x01,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old1	},		// 電流デマンド警報下限値
	{0x00,	CCLINK_TBL_END,	0,	0x00,	{0x00,	0x00,	0x00,	0x00},	(cclink_func2)NULL,				(cclink_func1)NULL		}		// テーブル終端
};

// 受信電文解析・リプライ電文作成テーブル(全チャンネルモニタ)
static const CCLINK_CHECK_TBL		cclink_old_allmon_check_tbl[] = {
	//ｸﾞﾙｰﾌﾟﾁｬﾝﾈﾙ	B/NET変換処	BNETｺﾏﾝﾄﾞ/ﾁｬﾝﾈﾙ							B/NETオーダー電文作成モジュール
	//				理実行回数	ｺﾏﾝﾄﾞ	ch1		ch2		ch3		ch4										CC-Linkリプライ電文作成モジュール
	{0x00,	0x00,	1,			0xCC,	{0x00,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old6	},		// 全チャンネルモニタ
	{0x00,	CCLINK_TBL_END,	0,	0x00,	{0x00,	0x00,	0x00,	0x00},	(cclink_func2)NULL,				(cclink_func1)NULL		}		// テーブル終端
};

// 受信電文解析・リプライ電文作成テーブル(任意一括モニタ)
static const CCLINK_CHECK_TBL		cclink_old_selmon_check_tbl[] = {
	//ｸﾞﾙｰﾌﾟﾁｬﾝﾈﾙ	B/NET変換処	BNETｺﾏﾝﾄﾞ/ﾁｬﾝﾈﾙ							B/NETオーダー電文作成モジュール
	//				理実行回数	ｺﾏﾝﾄﾞ	ch1		ch2		ch3		ch4										CC-Linkリプライ電文作成モジュール
	{0x00,	0x00,	1,			0xCD,	{0x00,	0x00,	0x00,	0x00},	&make_bnet_set_order_from_old3,	&make_mon_reply_old6	},		// 任意一括モニタ
	{0x00,	CCLINK_TBL_END,	0,	0x00,	{0x00,	0x00,	0x00,	0x00},	(cclink_func2)NULL,				(cclink_func1)NULL		}		// テーブル終端
};

// 受信電文解析・リプライ電文作成テーブル(カウンタ指定ラッチ)
static const CCLINK_CHECK_TBL		cclink_old_cntlatch_check_tbl[] = {
	//ｸﾞﾙｰﾌﾟﾁｬﾝﾈﾙ	B/NET変換処	BNETｺﾏﾝﾄﾞ/ﾁｬﾝﾈﾙ							B/NETオーダー電文作成モジュール
	//				理実行回数	ｺﾏﾝﾄﾞ	ch1		ch2		ch3		ch4										CC-Linkリプライ電文作成モジュール
	{0x00,	0x3F,	1,			0xE1,	{0x3F,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_set_reply_old		},		// 電力量(積算値)
	{0x00,	0x6F,	1,			0xE1,	{0x6F,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_set_reply_old		},		// 無効電力量(積算値)
//@[B001] 2015-02-13 壬生(追加) start
	{0x00,	0x43,	1,			0xE1,	{0x43,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_set_reply_old		},		// 電力量(回生)(積算値)
//@[B001] 2015-02-13 壬生(追加) end
	{0x00,	CCLINK_TBL_END,	0,	0x00,	{0x00,	0x00,	0x00,	0x00},	(cclink_func2)NULL,				(cclink_func1)NULL		}		// テーブル終端
};

// 受信電文解析・リプライ電文作成テーブル(カウンタ指定ラッチ＆クリア)
static const CCLINK_CHECK_TBL		cclink_old_cntlatchclr_check_tbl[] = {
	//ｸﾞﾙｰﾌﾟﾁｬﾝﾈﾙ	B/NET変換処	BNETｺﾏﾝﾄﾞ/ﾁｬﾝﾈﾙ							B/NETオーダー電文作成モジュール
	//				理実行回数	ｺﾏﾝﾄﾞ	ch1		ch2		ch3		ch4										CC-Linkリプライ電文作成モジュール
	{0x00,	0x3F,	1,			0xE3,	{0x3F,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_set_reply_old		},		// 電力量(積算値)
	{0x00,	0x6F,	1,			0xE3,	{0x6F,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_set_reply_old		},		// 無効電力量(積算値)
//@[B001] 2015-02-13 壬生(追加) start
	{0x00,	0x43,	1,			0xE3,	{0x43,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_set_reply_old		},		// 電力量(回生)(積算値)
//@[B001] 2015-02-13 壬生(追加) end
	{0x00,	CCLINK_TBL_END,	0,	0x00,	{0x00,	0x00,	0x00,	0x00},	(cclink_func2)NULL,				(cclink_func1)NULL		}		// テーブル終端
};

// 受信電文解析・リプライ電文作成テーブル(カウンタモニタ)
static const CCLINK_CHECK_TBL		cclink_old_cntmon_check_tbl[] = {
	//ｸﾞﾙｰﾌﾟﾁｬﾝﾈﾙ	B/NET変換処	BNETｺﾏﾝﾄﾞ/ﾁｬﾝﾈﾙ							B/NETオーダー電文作成モジュール
	//				理実行回数	ｺﾏﾝﾄﾞ	ch1		ch2		ch3		ch4										CC-Linkリプライ電文作成モジュール
	{0x00,	0x3F,	1,			0xE4,	{0x3F,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old3	},		// 電力量(積算値)
	{0x00,	0x40,	1,			0xE4,	{0x40,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old3	},		// モニタ電力量
	{0x00,	0x41,	1,			0xE4,	{0x41,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old3	},		// テストモニタ電力量1
	{0x00,	0x42,	1,			0xE4,	{0x42,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old3	},		// テストモニタ電力量2
	{0x00,	0x5C,	1,			0xE4,	{0x5C,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old3	},		// 時間電力量
	{0x00,	0x5D,	1,			0xE4,	{0x5D,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old3	},		// 時間電力量最大値
	{0x00,	0x5E,	3,			0xE4,	{0x5E,	0x5F,	0x60,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old4_dt	},		// 時間電力量最大値発生年月日時分
	{0x00,	0x6F,	1,			0xE4,	{0x6F,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old3	},		// 無効電力量(積算値)
	{0x00,	0x70,	1,			0xE4,	{0x70,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old3	},		// モニタ無効電力量
	{0x00,	0x71,	1,			0xE4,	{0x71,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old3	},		// テストモニタ無効電力量1
	{0x00,	0x72,	1,			0xE4,	{0x72,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old3	},		// テストモニタ無効電力量2
	{0x00,	0x9C,	1,			0xE4,	{0x9C,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old3	},		// 時間無効電力量
	{0x00,	0x9D,	1,			0xE4,	{0x9D,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old3	},		// 時間無効電力量最大値
	{0x00,	0x9E,	3,			0xE4,	{0x9E,	0x9F,	0xA0,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old4_dt	},		// 時間無効電力量最大値発生年月日時分
	{0x00,	0xFA,	1,			0xE4,	{0xFA,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old3	},		// S/Wバージョン
	{0x00,	0xFD,	2,			0xE4,	{0xFD,	0xFE,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old5_dt	},		// 日付時刻モニタ
//@[B001] 2015-02-12 壬生(追加) start
	{0x00,	0x43,	1,			0xE4,	{0x43,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old3	},		// 電力量(回生)(積算値)
	{0x00,	0x44,	1,			0xE4,	{0x44,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old3	},		// モニタ電力量(回生)
	{0x00,	0x45,	1,			0xE4,	{0x45,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old3	},		// テストモニタ電力量(回生)1
	{0x00,	0x46,	1,			0xE4,	{0x46,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old3	},		// テストモニタ電力量(回生)2
//@[B001] 2015-02-12 壬生(追加) end
	{0x00,	CCLINK_TBL_END,	0,	0x00,	{0x00,	0x00,	0x00,	0x00},	(cclink_func2)NULL,				(cclink_func1)NULL		}		// テーブル終端
};

// 受信電文解析・リプライ電文作成テーブル(ラッチデータモニタ)
static const CCLINK_CHECK_TBL		cclink_old_latchmon_check_tbl[] = {
	//ｸﾞﾙｰﾌﾟﾁｬﾝﾈﾙ	B/NET変換処	BNETｺﾏﾝﾄﾞ/ﾁｬﾝﾈﾙ							B/NETオーダー電文作成モジュール
	//				理実行回数	ｺﾏﾝﾄﾞ	ch1		ch2		ch3		ch4										CC-Linkリプライ電文作成モジュール
	{0x00,	0x3F,	1,			0xE5,	{0x3F,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old3	},		// 電力量(積算値)
	{0x00,	0x6F,	1,			0xE5,	{0x6F,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old3	},		// 無効電力量(積算値)
//@[B001] 2015-02-13 壬生(追加) start
	{0x00,	0x43,	1,			0xE5,	{0x43,	0x00,	0x00,	0x00},	&make_bnet_order_dummy,			&make_mon_reply_old3	},		// 電力量(回生)(積算値)
//@[B001] 2015-02-13 壬生(追加) end
	{0x00,	CCLINK_TBL_END,	0,	0x00,	{0x00,	0x00,	0x00,	0x00},	(cclink_func2)NULL,				(cclink_func1)NULL		}		// テーブル終端
};

// 受信電文解析・リプライ電文作成テーブル(カウンタセット)
static const CCLINK_CHECK_TBL		cclink_old_cntset_check_tbl[] = {
	//ｸﾞﾙｰﾌﾟﾁｬﾝﾈﾙ	B/NET変換処	BNETｺﾏﾝﾄﾞ/ﾁｬﾝﾈﾙ							B/NETオーダー電文作成モジュール
	//				理実行回数	ｺﾏﾝﾄﾞ	ch1		ch2		ch3		ch4										CC-Linkリプライ電文作成モジュール
	{0x00,	0x3F,	1,			0xE6,	{0x3F,	0x00,	0x00,	0x00},	&make_bnet_set_order_from_old4,	&make_set_reply_old		},		// 電力量(積算値)
	{0x00,	0x6F,	1,			0xE6,	{0x6F,	0x00,	0x00,	0x00},	&make_bnet_set_order_from_old4,	&make_set_reply_old		},		// 無効電力量(積算値)
	{0x00,	0xFD,	2,			0xE6,	{0xFD,	0xFE,	0x00,	0x00},	&make_bnet_timeset_order,		&make_set_reply_old		},		// 日付時刻セット
//@[B001] 2015-02-12 壬生(追加) start
	{0x00,	0x43,	1,			0xE6,	{0x43,	0x00,	0x00,	0x00},	&make_bnet_set_order_from_old4,	&make_set_reply_old		},		// 電力量(回生)(積算値)
//@[B001] 2015-02-12 壬生(追加) end
	{0x00,	CCLINK_TBL_END,	0,	0x00,	{0x00,	0x00,	0x00,	0x00},	(cclink_func2)NULL,				(cclink_func1)NULL		}		// テーブル終端
};

#define	CHECKTBL_TOTAL		18				// テーブル総数
typedef struct _CHECKTBL_SELECT {			// 検索用テーブル選択テーブル
	uchar						cmd;		// コマンド
	uchar						cmd_type;	// コマンド種別(機種間標準コマンドor旧コマンド)
	uchar						ch_chk;		// チャンネルチェック有無(旧コマンドにおいて使用)(あり：ON、なし：OFF)
	uchar						reserve;	// 予備
	const	CCLINK_CHECK_TBL	*tbl;		// 検索用テーブルアドレス
} CHECKTBL_SELECT;
static const CHECKTBL_SELECT checktbl_select_tbl[CHECKTBL_TOTAL] = 
{
	//	コマンド	コマンド種別	チャンネルチェック有無
	//										予備	検索用テーブル
	{	0x01,		CMD_TYPE_STD,	ON,		0x00,	&cclink_mon_check_tbl[0]				},		// データモニタ					(機種間標準コマンド)
	{	0x02,		CMD_TYPE_STD,	ON,		0x00,	&cclink_set_check_tbl[0]				},		// データセット					(機種間標準コマンド)
	{	0x03,		CMD_TYPE_STD,	OFF,	0x00,	&cclink_timeset_check_tbl[0]			},		// 時計データセット				(機種間標準コマンド)
	{	0x83,		CMD_TYPE_OLD,	OFF,	0x00,	&cclink_old_16mon_check_tbl[0]			},		// 16ビットモニタ				(旧コマンド)
	{	0x9E,		CMD_TYPE_OLD,	OFF,	0x00,	&cclink_old_16set_check_tbl[0]			},		// 16ビットセット/リセット		(旧コマンド)
	{	0xC0,		CMD_TYPE_OLD,	ON,		0x00,	&cclink_old_anaset_check_tbl[0]			},		// アナログデータ設定			(旧コマンド)
	{	0xC1,		CMD_TYPE_OLD,	ON,		0x00,	&cclink_old_anamon_check_tbl[0]			},		// アナログモニタ				(旧コマンド)
	{	0xC2,		CMD_TYPE_OLD,	ON,		0x00,	&cclink_old_upperset_check_tbl[0]		},		// 上限値設定					(旧コマンド)
	{	0xC3,		CMD_TYPE_OLD,	ON,		0x00,	&cclink_old_lowerset_check_tbl[0]		},		// 下限値設定					(旧コマンド)
	{	0xC4,		CMD_TYPE_OLD,	ON,		0x00,	&cclink_old_uppermon_check_tbl[0]		},		// 上限値モニタ					(旧コマンド)
	{	0xC5,		CMD_TYPE_OLD,	ON,		0x00,	&cclink_old_lowermon_check_tbl[0]		},		// 下限値モニタ					(旧コマンド)
	{	0xCC,		CMD_TYPE_OLD,	OFF,	0x00,	&cclink_old_allmon_check_tbl[0]			},		// 全チャンネルモニタ			(旧コマンド)
	{	0xCD,		CMD_TYPE_OLD,	OFF,	0x00,	&cclink_old_selmon_check_tbl[0]			},		// 任意一括モニタ				(旧コマンド)
	{	0xE1,		CMD_TYPE_OLD,	ON,		0x00,	&cclink_old_cntlatch_check_tbl[0]		},		// カウンタ指定ラッチ			(旧コマンド)
	{	0xE3,		CMD_TYPE_OLD,	ON,		0x00,	&cclink_old_cntlatchclr_check_tbl[0]	},		// カウンタ指定ラッチ＆クリア	(旧コマンド)
	{	0xE4,		CMD_TYPE_OLD,	ON,		0x00,	&cclink_old_cntmon_check_tbl[0]			},		// カウンタモニタ				(旧コマンド)
	{	0xE5,		CMD_TYPE_OLD,	ON,		0x00,	&cclink_old_latchmon_check_tbl[0]		},		// ラッチデータモニタ			(旧コマンド)
	{	0xE6,		CMD_TYPE_OLD,	ON,		0x00,	&cclink_old_cntset_check_tbl[0]			}		// カウンタセット				(旧コマンド)
};

/****************************************************************************
 ﾓｼﾞｭｰﾙ名		: CC-Link通信メイン処理										
 ﾓｼﾞｭｰﾙ番号		: 1.1														
 機能 			: CC-Link通信メイン処理。									
 呼出			: void 	cclink(void)										
 引数			: なし														
 戻り値			: なし														
 備考			: なし														
****************************************************************************/
void cclink(void)
{
	ushort	tm_read;						///ローカルデータ：タイムリード

	/// CC-Link伝送ASICリセット未実施
	///【初回ASICリセット完了フラグがOFFの時】
	if (asic_reset_end == OFF)
	{
		tm_read = LIB_com_tim_read_1ms(TIM_1MS_ERROR_DISP);
		
		//// 内部通信情報（初期通信状態）が以下、およびタイマカウンタ(内部通信用)が==0ならば
		//// 伝送ASICリセットモジュールを実行する
		//// ・MDU    ：23h以外
		//// ・MDU以外：1Fh以外
		////【内部通信初期化が完了している　または　タイムリードが0以下の時】
		if ((sysinf.in_com_ini == ON) || (tm_read <= 0))
		{
			///// 【親局がMDUの場合のみASICリセットを実施して、CC-Link通信を有効にする】
			if (sysinf.mas_type == ENUM_MDU)
			{
				//////CC-LINK伝送ASICリセット要求セット 
				AsicStat.resetReq = ON;
				
				////// CC-Link伝送ASICリセットを実施済みにする
				asic_reset_end = ON;
			}
		}
	}
	
	/// CC-Link通信データ管理
	cclink_manage();			/// CC-Link通信データ管理処理 <1.1.1>

	///	CC-Link通信
	cclink_com();				/// CC-Link通信処理 <1.1.2>

}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: CC-Link通信データ管理処理									
   ﾓｼﾞｭｰﾙ番号	: 1.1.1														
   機能 		: 送受信データを管理する。									
   呼出			: void cclink_manage(void)									
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void cclink_manage(void)
{
	uchar		ret;			/// ローカルデータ：チェック結果

	///【CC-LINKオーダフレームを受信していればフレームに対応する処理を行う】
	if (bufCCLinkCom.stat == CCLINK_STAT_RX)
	{
		//// CC-LINK通信バッファ(送信フレーム)クリア
//@ [-01] 2013-11-11 変更 (石坂）start
//@		sstr_b(0x00, &bufCCLinkCom.tx_frame[0], sizeof(bufCCLinkCom.tx_frame));
		memset(&bufCCLinkCom.tx_frame[0], 0x00, sizeof(bufCCLinkCom.tx_frame));
//@ [-01] 2013-11-11 変更 (石坂）end
		chg_data_init();											////	データ初期化	<B.2>
		
		//// 受信フレームの解析を行う。
		//// 受信フレームエラーであれば、内部でエラーリプライを作成する。
		//// 該当エラー：
		////     コマンド異常		(優先順位1)
		////     ユニット異常		(優先順位2)
		////     グループ異常		(優先順位3)
		////     チャンネル異常		(優先順位4)
		ret = cclink_analysis(bufCCLinkCom.rx_frame);			//// CC-Link受信フレーム解析	<1.1.1.1>
		
		////【受信フレームエラーがない場合の処理を行う】
		if ( ret == OK )
		{
			///// B/NET伝送プログラムのテーブルを利用して、遮断器種別、極数
			///// に対するコマンドのサポートをチェックする。
			///// サポート対象外であれば、内部でエラーリプライを作成する。
			///// 該当エラー：
			///// 　　チャンネル異常	(優先順位4)
			ret = bnet_support_chk();						///// B/NETサポートチェック処理	<1.1.1.2>
			
			/////【サポートコマンドである場合の処理を行う】
			if (ret == OK)
			{
				//////	内部通信エラーを調べる。
				//////【(内部通信タイムアウト後、全電文受信完了前は内部通信エラー)】
				if (sysinf.intcom_err == ON)
				{
					/////// 内部通信エラーであれば、エラーリプライを作成する。
					/////// 該当エラー：
					/////// 　　H/W異常(優先順位5)
					make_reply_err(DEVICE_ERR_HW);	// エラーリプライフレーム作成	<A.1>
				}
				//////【その他】
				else
				{
					//////// 内部通信エラーでない場合
					
					//////// B/NET電文よりデータのチェックを行い、
					//////// データが正常であれば、CC-Link通信の正常リプライを作成する。
					//////// データに異常があれば、内部でエラーリプライを作成する。
					//////// 該当エラー：
					////////     H/W異常(優先順位5) ※時計ICエラーによる
					////////     データ異常(優先順位6)
					////////     上下限異常(優先順位7)
					make_normal_reply();					//////// 通常リプライ作成処理	<1.1.1.3>
				}
			}
		}
	}
	write_bit();	/// ビット情報書込み処理	<1.1.1.4>
	
	/// ビット情報読込みは行わない
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: CC-Link受信フレーム解析									
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.1													
   機能 		: CC-Link通信で受信したフレームを解析する					
   呼出			: uchar cclink_analysis(uchar *frame)						
   引数			: *frame		受信フレーム								
   戻り値		: 処理状態													
 				   0_エラーリプライなし(OK)									
 				   1_エラーリプライあり(NG)									
   備考			: なし														
 ****************************************************************************/
uchar cclink_analysis(
uchar *frame								//受信フレーム
)
{
	const	CCLINK_CHECK_TBL	*tbl;		/// ローカルデータ：CC-LINK解析テーブルのポインタ
			uchar				check_f;	/// ローカルデータ：受信フレーム検索フラグ
			uchar				lp_cnt;		/// ローカルデータ：ループカウンタ
			uchar				cmd_type;	/// ローカルデータ：コマンド種別
			uchar				ch_chk;		/// ローカルデータ：チャンネルチェック有無

	/// CC-LINK受信データセット
	cclink_rx.cmd = *(frame + 0);		/// コマンド
	cclink_rx.gp  = 0x00;				/// グループ番号 初期化
	cclink_rx.ch  = 0x00;				/// チャンネル番号 初期化
	check_f = 0;
	cclink_rx.serch_tbl_adr = (const CCLINK_CHECK_TBL*)NULL;
	
	/// コマンド種別、チャンネルチェック有無、検索用テーブルを選択
	cmd_type = CMD_TYPE_STD;
	ch_chk = OFF;
	tbl = (const CCLINK_CHECK_TBL*)NULL;
	
	///Loop 1 start
	for (lp_cnt = 0; lp_cnt < CHECKTBL_TOTAL; lp_cnt++)
	{
		////【CC-LINK受信データコマンドが検索用テーブルコマンドと一緒の時】
		if (cclink_rx.cmd == checktbl_select_tbl[lp_cnt].cmd)
		{
			cmd_type = checktbl_select_tbl[lp_cnt].cmd_type;		///// コマンド種別(機種間標準コマンドor旧コマンド)
			ch_chk = checktbl_select_tbl[lp_cnt].ch_chk;			///// チャンネルチェック有無(旧コマンドにおいて使用)
			tbl = checktbl_select_tbl[lp_cnt].tbl;					///// 検索用テーブルアドレス
			break;
		}
	///Loop 1 end
	}
	
	///【該当コマンドがない場合はコマンド異常リプライとする】
	if (tbl == (const CCLINK_CHECK_TBL*)NULL)
	{
		////コマンド異常リプライ
		make_reply_err(DEVICE_ERR_CMD);			//// エラーリプライフレーム作成	<A.1>
		////return(NG)
		return NG;
	}
	
	///【コマンド種別毎処理】
	if (cmd_type == CMD_TYPE_STD)				//// 機種間標準コマンド
	{
		//// グループ番号、チャンネル番号の設定
		//// 時計データセットコマンドの場合、グループ番号
		//// チャンネル番号は存在しない。
		//// この場合、他のコマンドと同様にグループ番号、
		//// チャンネル番号の設定を行うが、以降の処理で
		//// 使用しないため、問題なし
		cclink_rx.gp  = *(frame + 1);		//// グループ番号
		cclink_rx.ch  = *(frame + 2);		//// チャンネル番号
		////Loop 2 start
		for (;;)
		{
			/////【テーブル終端チェック】
			if (tbl->gp == CCLINK_TBL_END)
			{
				//////【受信フレーム検索エラーリプライフレーム作成処理】
				if (check_f == GROUP_NON)
				{
					/////// グループ異常
					make_reply_err(DEVICE_ERR_GROUP);	///////	エラーリプライフレーム作成	<A.1>
				}
				//////【その他】
				else
				{
					/////// チャンネル異常
					make_reply_err(DEVICE_ERR_CHANNEL);	///////	エラーリプライフレーム作成	<A.1>
				}
				//////return(NG)
				return NG;
			}
			/////【CC-LINK受信データコマンドが時計データセットと異なる時】
			if (cclink_rx.cmd != CCLINK_CMD_TIME_SET)
			{
				////// データモニタ、データセットコマンドの場合
				////// チャンネルとグループが有効かを確認する
				//////【グループが有効か？】
				if (tbl->gp == cclink_rx.gp)
				{
					/////// グループ番号あり 
					check_f |= 0x01;
					///////【チャンネルは有効か？】
					if (tbl->ch == cclink_rx.ch)
					{
//@[B001] 2015-02-18 壬生(追加) start
//@[Q05]  2023-11-20 山本拓(変更) start
//@						////////【フォーマットが旧フォーマットの場合】
//@						if((tbl->gp == CCLINK_FORM_MON_REG) && (check_master_format_mdu() == OFF))
//@						{
//@							///////// グループ異常
//@							make_reply_err(DEVICE_ERR_GROUP);	///////	エラーリプライフレーム作成	<A.1>
//@							/////////return(NG)
//@							return NG;
//@						}
						////////【フォーマットが旧フォーマットの場合】 ※↑で時計データセット以外の判定があるためコマンドの判定は不要
						if(check_master_format_mdu() == OFF)
						{
							/////////【データモニタ/セット（電力量（回生））の場合】
							if(tbl->gp == CCLINK_FORM_MON_REG)
							{
								make_reply_err(DEVICE_ERR_GROUP);	//////////	エラーリプライフレーム作成	<A.1>								
								//////////return(NG)
								return NG;
							}
							/////////【データモニタ/セット（相順）の場合】
							else if((tbl->gp == CCLINK_FORM_MON_SEQ_GR) && (tbl->ch == CCLINK_FORM_MON_SEQ_CH))
							{
								make_reply_err(DEVICE_ERR_CHANNEL);	//////////	エラーリプライフレーム作成	<A.1>								
								//////////return(NG)
								return NG;
							}
							else
							{
								////////// 無処理
							}
						}
//@[Q05]  2023-11-20 山本拓(変更) end
//@[B001] 2015-02-18 壬生(追加) end
						//////// チャンネル番号あり 
						break;
					}
				}
			}
			/////【その他】
			else 
			{
				////// 時計データセットコマンド時
				break;
			}
			///// CC-LINK解析テーブルのポインタを更新する
			tbl++;
		////Loop 2 end
		}
		//// 検索一致したテーブルのアドレスを格納
		cclink_rx.serch_tbl_adr = tbl;
	}
	///【旧コマンド】
	else									
	{
		//// チャンネル番号の設定
		//// チャンネルチェックしないコマンドの場合でも、
		//// チャンネル番号の設定を行うが、以降の処理で
		//// 使用しないため、問題なし
		cclink_rx.ch  = *(frame + 1);			//// チャンネル番号
		////【チャンネルチェック有無＝あり】
		if (ch_chk == ON)						
		{
			/////Loop 3 start
			for (;;)
			{
				//////テーブル終端チェック(チャンネルで判定)
				//////【テーブル終端判定値と同じ時】
				if (tbl->ch == CCLINK_TBL_END)
				{
					/////// チャンネル異常
					make_reply_err(DEVICE_ERR_CHANNEL);	///////	エラーリプライフレーム作成	<A.1>
					///////return(NG)
					return NG;
				}
				//////【CC-LINK受信データチャンネル値と同じ時】
				if (tbl->ch == cclink_rx.ch)
				{
//@[B001] 2015-02-16 壬生(追加) start
					///////【フォーマットが旧フォーマットの場合】
					if(((tbl->ch == CCLINK_FORM_SEQREQ)  ||
						(tbl->ch == CCLINK_FORM_REG)	 ||
						(tbl->ch == CCLINK_FORM_MONREG)  ||
						(tbl->ch == CCLINK_FORM_TESREG1) ||
						(tbl->ch == CCLINK_FORM_TESREG2)) && (check_master_format_mdu() == OFF))
					{
						//////// チャンネル異常
						make_reply_err(DEVICE_ERR_CHANNEL);	///////	エラーリプライフレーム作成	<A.1>
						////////return(NG)
						return NG;
					}
//@[B001] 2015-02-16 壬生(追加) end
					/////// チャンネル番号あり
					break;
				}
				////// CC-LINK解析テーブルのポインタを更新する
				tbl++;
			/////Loop 3 end
			}
		}
		//// 検索一致したテーブルのアドレスを格納
		cclink_rx.serch_tbl_adr = tbl;
	}
	///return(OK)
	return OK;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: B/NETサポートチェック処理									
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.2													
   機能 		: B/NET受信電文のコマンド、チャンネルが現在の用途別種別・機種・極数をサポートするか調べる。
   呼出			: uchar bnet_support_chk(void)								
   引数			: なし														
   戻り値		: 処理状態													
 				   0_エラーリプライなし(OK)									
 				   1_エラーリプライあり(NG)									
   備考			: なし														
 ****************************************************************************/
uchar bnet_support_chk(void)
{
	const	BNET_COM_CHECK_TBL		*tbl;				/// ローカルデータ：コマンド解析テーブルのポインタ
			ushort					support;			/// ローカルデータ：サポート用途別種別・機種・極数
			ushort					now_set;			/// ローカルデータ：現在の用途別種別・機種・極数設定
			uchar					bnet_cmd_idx;		/// ローカルデータ：テーブル検索インデックス
			uchar					lp_cnt;				/// ローカルデータ：ループカウンタ
			uchar					ret;				/// ローカルデータ：戻り値
	
	/// B/NET受信コマンドを元にデータチェックを行う
	support = DEF_NON;
	ret = OK;
	bnet_cmd_idx = 0;
	bnet_chg.cmd_idx = 0;
//@ [-01] 2013-11-11 変更 (石坂）start
//@	sstr_b(0x00, &bnet_chg.ch_idx[0], sizeof(bnet_chg.ch_idx));
	memset(&bnet_chg.ch_idx[0], 0x00, sizeof(bnet_chg.ch_idx));
//@ [-01] 2013-11-11 変更 (石坂）end

	///Loop 1 start
	for (tbl = bnet_com_check_tbl; ; tbl++, bnet_cmd_idx++)
	{
		////【テーブル終了コードと同じ時】
		if (tbl->cmd == BNET_TBL_END)
		{
			///// コマンドの該当なしの場合は、チャンネル異常にする。
			///// テーブルにてサポートするコマンドを設定するため、
			///// 実際にはここにくることはない。
			ret = NG;
			break;
		}
		////【コマンドをチェックする】
		if (tbl->cmd == cclink_rx.serch_tbl_adr->bnet_cmd)
		{
			///// 検索したテーブルインデックスを保存(B/NETリプライ電文作成時に使用)
			bnet_chg.cmd_idx = bnet_cmd_idx;
			
			///// 現在の機種設定状態を取得
			now_set = chg_support_make();
			
			///// 実行回数分ループ
			/////Loop 2 start
			for (lp_cnt = 0; lp_cnt < cclink_rx.serch_tbl_adr->bnet_cnt; lp_cnt++)
			{
				//////【コマンド、チャンネルに対するサポート対応をチェックする】 
				switch (cclink_rx.serch_tbl_adr->bnet_cmd)	////// コマンド毎
				{
					///////【アナログ出力(C0h)】
					case BNET_CMD_CTL_AI:		
						//////// チャンネルに応じたサポート有無設定を取得
						support = support_chk_ctl_ai(lp_cnt);		//////// B/NETサポートチェック処理(アナログ出力)	<1.1.1.2.1>
						break;
					///////【アナログモニタ(C1h)】
					case BNET_CMD_MON_AI:		
						//////// チャンネルに応じたサポート有無設定を取得
						support = support_chk_mon_ai(lp_cnt);		//////// B/NETサポートチェック処理(アナログモニタ)	<1.1.1.2.2>
						break;
					///////【カウンタモニタ(E4h)】
					case BNET_CMD_MON_CNT:		
						//////// チャンネルに応じたサポート有無設定を取得
						support = support_chk_mon_cnt(lp_cnt);		//////// B/NETサポートチェック処理(カウンタモニタ)	<1.1.1.2.3>
						break;
					///////【カウンタセット(E6h)】
					case BNET_CMD_CTL_CNT:		
						//////// チャンネルに応じたサポート有無設定を取得
						support = support_chk_ctl_cnt(lp_cnt);		//////// B/NETサポートチェック処理(カウンタセット)	<1.1.1.2.4>
						break;
					///////【その他】
					default:				
												/////// 16ビットモニタ(83h)
												/////// 16ビットセット/リセット(9Eh)
												/////// 上限値設定(C2h)
												/////// 下限値設定(C3h)
												/////// 上限値モニタ(C4h)
												/////// 下限値モニタ(C5h)
												/////// 全チャンネルモニタ(CCh)
												/////// 任意一括モニタ(CDh)
												/////// カウンタ指定ラッチ(E1h)
												/////// カウンタ指定ラッチ＆クリア(E3h)
												/////// ラッチデータモニタ(E5h)

						//////// コマンドに応じたサポート有無設定を取得
						support = tbl->support;
						break;
				}
				////// ループを抜ける
				//////【対応機種該当なしの場合は、チャンネル異常】
				if ((support & now_set) == 0x0000)
				{
					ret = NG;
					break;
				}
			/////Loop 2 end
			}
			break;
		}
	///Loop 1 end
	}
	///【戻り値がNGの時】
	if (ret == NG)
	{
		//// 対応機種該当なしの場合は、チャンネル異常にする
		make_reply_err(DEVICE_ERR_CHANNEL);	//	エラーリプライフレーム作成	<A.1>
	}
	///return(ret)
	return ret;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: B/NETサポートチェック処理(アナログ出力)					
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.2.1													
   機能 		: アナログ出力のチャンネルに対する、用途別種別・機種・極数のサポートを取得する
   呼出			: ushort support_chk_ctl_ai(uchar cycle)					
   引数			: cycle		実行回数										
   戻り値		: support  サポート用途別種別・機種・極数					
   備考			: なし														
 ****************************************************************************/
ushort support_chk_ctl_ai(
uchar cycle										//実行回数
)
{
	const 	BNET_ANALOG_SET_TBL	*tbl;			/// ローカルデータ：B/NETセットテーブルのポインタ
			ushort				support;		/// ローカルデータ：サポート用途別種別・機種・極数
			uchar				bnet_ch_idx;	/// ローカルデータ：テーブル検索インデックス
	
	// B/NET受信チャンネルを元にデータチェックを行う
	support = DEF_NON;
	bnet_ch_idx = 0;
	///Loop 1 start
	for (tbl = bnet_analog_set_tbl; ; tbl++, bnet_ch_idx++)
	{
		////【B/NETテーブルの対応機種が無し】
		if (tbl->support == DEF_NON)
		{
			// テーブルにて検索できなかった場合、サポートなしを戻す
			// テーブルにてサポートするチャンネルを設定するため、
			// 実際にはここにくることはない。
			break;
		}
		//【チャンネルをチェックする】
		if (tbl->ch == cclink_rx.serch_tbl_adr->bnet_ch[cycle])
		{
			// チャンネル番号あり
			support = tbl->support;
			
			// 検索したテーブルインデックスを保存(B/NETリプライ電文作成時に使用)
			bnet_chg.ch_idx[cycle] = bnet_ch_idx;
			
			break;
		}
	///Loop 1 end
	}
	///return(support)
	return support;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: B/NETサポートチェック処理(アナログモニタ)					
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.2.2													
   機能 		: アナログモニタのチャンネルに対する、用途別種別・機種・極数のサポートを取得する
   呼出			: ushort support_chk_mon_ai(uchar cycle)					
   引数			: cycle		実行回数										
   戻り値		: support  サポート用途別種別・機種・極数					
   備考			: なし														
 ****************************************************************************/
ushort support_chk_mon_ai(
uchar cycle										//実行回数
)
{
	const 		BNET_CHECK_TBL	*tbl;			/// ローカルデータ：B/NETモニタテーブルのポインタ
				ushort			support;		/// ローカルデータ：サポート用途別種別・機種・極数
				uchar			bnet_ch_idx;	/// ローカルデータ：テーブル検索インデックス
	
	/// B/NET受信チャンネルを元にデータチェックを行う
	support = DEF_NON;
	bnet_ch_idx = 0;
	///Loop 1 start
	for (tbl = bnet_mon_check_tbl; ; tbl++, bnet_ch_idx++)
	{
		////【モニタ変換テーブルポインタセット】
		if ((tbl->ch_a  == BNET_TBL_END)
		 && ((tbl->des_a == (int *)NULL) && (tbl->des_b == (int *)NULL)))
		{
			///// テーブルにて検索できなかった場合、サポートなしを戻す
			///// テーブルにてサポートするチャンネルを設定するため、
			///// 実際にはここにくることはない。
			break;
		}
		////【チャンネルをチェックする】
		if (tbl->ch_a == cclink_rx.serch_tbl_adr->bnet_ch[cycle])
		{
			///// チャンネル番号あり
			support = tbl->support;
			
			///// 検索したテーブルインデックスを保存(B/NETリプライ電文作成時に使用)
			bnet_chg.ch_idx[cycle] = bnet_ch_idx;
			
			break;
		}
	///Loop 1 end
	}
	///return(support)
	return support;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: B/NETサポートチェック処理(カウンタモニタ)					
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.2.3													
   機能 		: カウンタモニタのチャンネルに対する、用途別種別・機種・極数のサポートを取得する
   呼出			: ushort support_chk_mon_cnt(uchar cycle)					
   引数			: cycle		実行回数										
   戻り値		: support  サポート用途別種別・機種・極数					
   備考			: なし														
 ****************************************************************************/
ushort support_chk_mon_cnt(
uchar cycle											//実行回数
)
{
	const 		BNET_CNT_MON_TBL	*tbl;			/// ローカルデータ：B/NETカウンタモニタテーブルのポインタ
				ushort				support;		/// ローカルデータ：サポート用途別種別・機種・極数
				uchar				bnet_ch_idx;	/// ローカルデータ：テーブル検索インデックス
	
	/// B/NET受信チャンネルを元にデータチェックを行う
	support = DEF_NON;
	bnet_ch_idx = 0;
	///Loop 1 start
	for (tbl = bnet_cnt_mon_tbl; ; tbl++, bnet_ch_idx++)
	{
		////【モニタ変換テーブルポインタセット】
		if (tbl->ch == BNET_TBL_END)
		{
			///// テーブルにて検索できなかった場合、サポートなしを戻す
			///// テーブルにてサポートするチャンネルを設定するため、
			///// 実際にはここにくることはない。
			break;
		}
		////【チャンネルをチェックする】
		if (tbl->ch == cclink_rx.serch_tbl_adr->bnet_ch[cycle])
		{
			///// チャンネル番号あり
			support = tbl->support;
			
			///// 検索したテーブルインデックスを保存(B/NETリプライ電文作成時に使用)
			bnet_chg.ch_idx[cycle] = bnet_ch_idx;
			
			break;
		}
	///Loop 1 end
	}
	/// return(support)
	return support;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: B/NETサポートチェック処理(カウンタセット)					
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.2.4													
   機能 		: カウンタセットのチャンネルに対する、用途別種別・機種・極数のサポートを取得する
   呼出			: ushort support_chk_ctl_cnt(uchar cycle)					
   引数			: cycle		実行回数										
   戻り値		: support  サポート用途別種別・機種・極数					
   備考			: なし														
 ****************************************************************************/
ushort support_chk_ctl_cnt(
uchar cycle												//実行回数
)
{
	const 		BNET_CNT_SET_TBL	*tbl;				/// B/NETカウンタセットテーブルのポインタ
				ushort				support;			/// サポート用途別種別・機種・極数
				uchar				bnet_ch_idx;		/// テーブル検索インデックス
	
	/// B/NET受信チャンネルを元にデータチェックを行う
	support = DEF_NON;
	bnet_ch_idx = 0;
	///Loop 1 start
	for (tbl = bnet_cnt_set_tbl; ; tbl++, bnet_ch_idx++)
	{
		////【モニタ変換テーブルポインタセット】
		if (tbl->ch == BNET_TBL_END)
		{
			///// テーブルにて検索できなかった場合、サポートなしを戻す
			///// テーブルにてサポートするチャンネルを設定するため、
			///// 実際にはここにくることはない。
			break;
		}
		////【チャンネルをチェックする】
		if (tbl->ch == cclink_rx.serch_tbl_adr->bnet_ch[cycle])
		{
			///// チャンネル番号あり
			support = tbl->support;
			
			///// 検索したテーブルインデックスを保存(B/NETリプライ電文作成時に使用)
			bnet_chg.ch_idx[cycle] = bnet_ch_idx;
			
			break;
		}
	///Loop 1 end
	}
	///return(support)
	return support;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 通常リプライ作成処理										
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.3													
   機能 		: データ範囲正常であれば、CC-Link通信の通常リプライ電文を作成する
   呼出			: void make_normal_reply(void)								
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void make_normal_reply(void)
{
	uchar	bnet_cnt;		/// B/NET変換処理実行回数
	uchar	lp_cnt;			/// ループカウンタ
	
	/// B/NET受信電文の固定部セット
//@ [-01] 2013-11-11 変更 (石坂）start
//@	sstr_b(0x00, &bnet_chg.rx_frame[0], (uchar)sizeof(bnet_chg.rx_frame));		// 全領域のクリア
	memset(&bnet_chg.rx_frame[0], 0x00, (uchar)sizeof(bnet_chg.rx_frame));		/// 全領域のクリア
//@ [-01] 2013-11-11 変更 (石坂）end
	bnet_chg.rx_frame[D1]  = 0xFF;												/// D1：FFh固定
	bnet_chg.rx_frame[CMD] = cclink_rx.serch_tbl_adr->bnet_cmd;					/// コマンド
	
	/// B/NET変換処理実行回数の取得
	bnet_cnt = cclink_rx.serch_tbl_adr->bnet_cnt;
	///Loop 1 start
	for (lp_cnt = 0; lp_cnt < bnet_cnt; lp_cnt++)
	{
		//// B/NET受信電文のチャンネルを設定
		bnet_chg.rx_frame[D3]  = cclink_rx.serch_tbl_adr->bnet_ch[lp_cnt];	//// チャンネル

		rx_data_rng_chk = RX_RNG_CHK_OK;						//// 受信電文範囲チェック状態＝正常
		
		//// その他のB/NET受信電文のデータを設定
		cclink_rx.serch_tbl_adr->proc_bnet_order(lp_cnt);		//// <1.1.1.3.1> ～ <1.1.1.3.6>, [D1]で<1.1.1.3.18>～<1.1.1.3.23>追加 
		
		////【受信データが範囲外の場合エラーリプライを作成する】
		if (rx_data_rng_chk != RX_RNG_CHK_OK)
		{
			///// データ異常	
			make_reply_err(rx_data_rng_chk);	///// エラーリプライフレーム作成	<A.1>	
			/////return
			return;
		}
		
		//// B/NET受信電文を元にB/NETのリプライフレームを作成する。
//@ [-01] 2013-11-11 変更 (石坂）start
//@		sstr_b(0x00, &normal_proc_data.bnet_tx[0], sizeof(normal_proc_data.bnet_tx));		// B/NET送信データクリア
		memset(&normal_proc_data.bnet_tx[0], 0x00, sizeof(normal_proc_data.bnet_tx));		//// B/NET送信データクリア
//@ [-01] 2013-11-11 変更 (石坂）end
		make_bnet_reply(lp_cnt);										//// B/NETリプライ電文作成	<1.1.1.3.7>
		
		////【エラーリプライフレームが作成された場合(CCのb4=1で判定)】
		if ((normal_proc_data.bnet_tx[CC] & 0x10) == 0x10)
		{
			///// 全ての実行回数を消化していなくてもCC-Link通信エラーリプライ
			///// を作成し、終了する。
			///// (例外)
			///// カウンタセットにて日付時刻設定を行う際、H/Wエラーの場合は時計ICエラーだが、
			///// 日付、時刻の双方の書込み要求を受付けるために、途中で終了させない。
			///// (最終の実行回では終了させる。)
			/////【B/NET電文コマンド＝カウンタセットかつ B/NET電文チャンネル[0]＝日付セットかつH/WエラーかつH/Wエラーかつ最終の実行回ではない】
			if ((cclink_rx.serch_tbl_adr->bnet_cmd == BNET_CMD_CTL_CNT)		///// B/NET電文コマンド＝カウンタセット
			 && (cclink_rx.serch_tbl_adr->bnet_ch[0] == 0xFD)				///// B/NET電文チャンネル[0]＝日付セット
			 && (normal_proc_data.bnet_tx[D3] == REPLY_ERR_HW)		///// H/Wエラー
			 && (lp_cnt < (bnet_cnt - 1)))							///// 最終の実行回ではない
			{
				////// 無処理 (処理を継続)
			}
			/////【その他】
			else
			{
				////// B/NET伝送のエラーリプライをCC-Link通信エラーリプライに変換
				chg_err_reply();									////// エラーリプライ変換処理	<1.1.1.3.8>
				//////return
				return;
			}
		}
		
		//// 作成したリプライフレームを保存
//@ [-01] 2013-11-11 変更 (石坂）start
//@		smovf_b(&normal_proc_data.bnet_tx[0], &bnet_chg.tx_frame[lp_cnt][0], sizeof(normal_proc_data.bnet_tx));
		memcpy(&bnet_chg.tx_frame[lp_cnt][0], &normal_proc_data.bnet_tx[0], sizeof(normal_proc_data.bnet_tx));
//@ [-01] 2013-11-11 変更 (石坂）end
	///Loop 1 end
	}
	
	/// 作成したB/NETリプライフレームを元に、CC-Linkの送信データフォーマットに変換する。
	cclink_rx.serch_tbl_adr->proc_cclink_reply();				/// <1.1.1.3.9> ～ <1.1.1.3.17>, [D1]で<1.1.1.3.24>～<1.1.1.3.31>追加 

	/// CC-LINK通信バッファ(通信状態)に正常応答セット
	bufCCLinkCom.stat = CCLINK_STAT_REPLY_OK;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: B/NETモニタオーダー電文作成								
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.1													
   機能 		: CC-Link受信電文をB/NET受信電文に変換する。データ部設定不要のため、無処理。
   呼出			: void make_bnet_mon_order(uchar cycle)						
   引数			: cycle		実行回数										
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void make_bnet_mon_order(
uchar cycle						//実行回数
)
{
	/// 無処理
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: B/NETセットオーダー電文作成1A								
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.2													
   機能 		: CC-Link受信電文(データ=2バイト)をB/NET受信電文(上限値設定、下限値設定)に変換する	
   呼出			: void make_bnet_set_order1_a(uchar cycle)					
   引数			: cycle		実行回数										
   戻り値		: なし														
   備考			: 電流デマンド警報上限値/下限値対象							
 ****************************************************************************/
void make_bnet_set_order1_a(
uchar cycle											//実行回数
)
{
	uchar		frame_data;							///ローカルデータ：フレームデータ
	
	/// データ中上位及びデータ上位が00h以外の場合、データ異常とする	
	/// また、指数部が00h、FFh以外の場合もデータ異常とする		
	/// また、データ中下位のb7,b6が00b以外もデータ異常とする。
	///【データの値から、データ異常を読み取る】
	if ((bufCCLinkCom.rx_frame[6] != 0) || (bufCCLinkCom.rx_frame[7] != 0)
		|| ((bufCCLinkCom.rx_frame[3] != 0) && (bufCCLinkCom.rx_frame[3] != 0xFF))
		|| ((bufCCLinkCom.rx_frame[5] & 0xC0) != 0 ) )
	{
		rx_data_rng_chk = DEVICE_ERR_DATA;						//// 受信電文範囲チェック状態＝データ異常
		////return
		return;
	}
	/// データH設定データのb7,b6(2バイトデータのb15,b14)をマスク
	frame_data = bufCCLinkCom.rx_frame[5] & 0x3F;
	
	///【指数部のチェック】
	if (bufCCLinkCom.rx_frame[3] == 0x00)
	{
		//// 指数部=00h
		//// データH設定データのb6(2バイトデータのb14)に1を付加
		frame_data |= 0x40;
	}
	bnet_chg.rx_frame[D4] = frame_data;						/// B/NET受信電文 データH
	bnet_chg.rx_frame[D5] = bufCCLinkCom.rx_frame[4];		/// B/NET受信電文 データL
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: B/NETセットオーダー電文作成1B								
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.3													
   機能 		: CC-Link受信電文(データ=2バイト)をB/NET受信電文(アナログ出力)に変換する
   呼出			: void make_bnet_set_order1_b(uchar cycle)					
   引数			: cycle		実行回数										
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void make_bnet_set_order1_b(
uchar cycle											//実行回数
)
{
	/// データ中上位及びデータ上位が00h以外の場合、データ異常とする	
	/// また、指数部が00h以外の場合もデータ異常とする	
	///【データの値から、データ異常を読み取る】	
	if ((bufCCLinkCom.rx_frame[6] != 0) || (bufCCLinkCom.rx_frame[7] != 0)
		|| (bufCCLinkCom.rx_frame[3] != 0))
	{
		rx_data_rng_chk = DEVICE_ERR_DATA;						//// 受信電文範囲チェック状態＝データ異常
		////return
		return;
	}
	bnet_chg.rx_frame[D4] = bufCCLinkCom.rx_frame[5];		/// B/NET受信電文 データH
	bnet_chg.rx_frame[D5] = bufCCLinkCom.rx_frame[4];		/// B/NET受信電文 データL
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: B/NETセットオーダー電文作成2								
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.4													
   機能 		: CC-Link受信電文(指数部=1バイト、データ=3バイト)をB/NET受信電文(カウンタセット)に変換する
   呼出			: void make_bnet_set_order2(uchar cycle)					
   引数			: cycle		実行回数										
   戻り値		: なし														
   備考			: 電力量(積算値)/無効電力量(積算値)が対象					
 ****************************************************************************/
void make_bnet_set_order2(
uchar cycle											//実行回数
)
{
	uchar		frame_data;							///ローカルデータ：フレームデータ

	/// データ上位が00h以外の場合、データ異常とする	
	/// また、指数部が00h、FFh以外の場合もデータ異常とする		
	/// また、データ中上位のb7～b4が0000b以外もデータ異常とする。
	///【データの値から、データ異常を読み取る】
	if ((bufCCLinkCom.rx_frame[7] != 0)
		|| ((bufCCLinkCom.rx_frame[3] != 0) && (bufCCLinkCom.rx_frame[3] != 0xFF))
		|| ((bufCCLinkCom.rx_frame[6] & 0xF0) != 0 ) )
	{
		rx_data_rng_chk = DEVICE_ERR_DATA;						/// 受信電文範囲チェック状態＝データ異常
		////return
		return;
	}
	frame_data = bufCCLinkCom.rx_frame[6] & 0x0F;	/// データHのb7～b4を0クリア
	///【データHには指数部の内容を反映する】
	if (bufCCLinkCom.rx_frame[3] == 0xFF)
	{
		//// 指数部＝FFhの場合、データHのb7～b4は1111b
		frame_data |= 0xF0;
	}
	
	bnet_chg.rx_frame[D4] = frame_data;						/// B/NET受信電文 データH
	bnet_chg.rx_frame[D5] = bufCCLinkCom.rx_frame[5];		/// B/NET受信電文 データM
	bnet_chg.rx_frame[D6] = bufCCLinkCom.rx_frame[4];		/// B/NET受信電文 データL
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: B/NETセットオーダー電文作成3								
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.5													
   機能 		: CC-Link受信電文(16ビットセット／リセット)をB/NET受信電文に変換する
   呼出			: void make_bnet_set_order3(uchar cycle)					
   引数			: cycle		実行回数										
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void make_bnet_set_order3(
uchar cycle											//実行回数
)
{
	/// データ下位及びデータ中下位が00h以外の場合、データ異常とする	
	/// また、指数部が00h以外の場合もデータ異常とする	
	///【データの値から、データ異常を読み取る】	
	if ((bufCCLinkCom.rx_frame[4] != 0) || (bufCCLinkCom.rx_frame[5] != 0)
		|| (bufCCLinkCom.rx_frame[3] != 0))
	{
		rx_data_rng_chk = DEVICE_ERR_DATA;						//// 受信電文範囲チェック状態＝データ異常
		///return
		return;
	}

	bnet_chg.rx_frame[D3] = bufCCLinkCom.rx_frame[7];		/// B/NET受信電文 D3(セットH)
	bnet_chg.rx_frame[D4] = bufCCLinkCom.rx_frame[6];		/// B/NET受信電文 D3(セットL)
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: B/NET時計データセットオーダー電文作成						
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.6													
   機能 		: CC-Link受信電文(時計データセット)をB/NET受信電文に変換する
   呼出			: void make_bnet_timeset_order(uchar cycle)					
   引数			: cycle		実行回数										
   戻り値		: なし														
   備考			: CC-Linkコマンド(旧)のカウンタセット(E6h)の日付時刻データ	
  				  セットにも使用する。										
 ****************************************************************************/
void make_bnet_timeset_order(
uchar cycle											//実行回数
)
{
	uchar	frame[3];			/// ローカルデータ：年月日時分秒チェック用データ
	uchar	proc_ret;			/// ローカルデータ：実行関数戻り値

	///【実行回数が0の時】
	if (cycle == 0)
	{
		//// 1回目
		
		//// まずは年月日時分秒に異常がないかチェックする
		frame[0] = bufCCLinkCom.rx_frame[3];		//// 年
		frame[1] = bufCCLinkCom.rx_frame[2];		//// 月
		frame[2] = bufCCLinkCom.rx_frame[5];		//// 日
		proc_ret = chk_datetime(&frame[0]);			//// 年月日のチェック(in bnet.c)
		////【実行関数戻り値がOK以外の場合】
		if (proc_ret != OK)
		{
			rx_data_rng_chk = DEVICE_ERR_DATA;		///// 受信電文範囲チェック状態＝データ異常
			/////return
			return;
		}
		
		frame[0] = bufCCLinkCom.rx_frame[4];		//// 時
		frame[1] = bufCCLinkCom.rx_frame[7];		//// 分
		frame[2] = bufCCLinkCom.rx_frame[6];		//// 秒
		proc_ret = chk_time(&frame[0]);				//// 時分秒のチェック(in bnet.c)
		////【実行関数戻り値がOK以外の場合】
		if (proc_ret != OK)
		{
			rx_data_rng_chk = DEVICE_ERR_DATA;		///// 受信電文範囲チェック状態＝データ異常
			/////return
			return;
		}
		
		bnet_chg.rx_frame[D4] = bufCCLinkCom.rx_frame[3];		//// 年 B/NET受信電文 D4(セットH)
		bnet_chg.rx_frame[D5] = bufCCLinkCom.rx_frame[2];		//// 月 B/NET受信電文 D5(セットM)
		bnet_chg.rx_frame[D6] = bufCCLinkCom.rx_frame[5];		//// 日 B/NET受信電文 D6(セットL)
	}
	///【その他】
	else
	{
		//// 2回目
		bnet_chg.rx_frame[D4] = bufCCLinkCom.rx_frame[4];		//// 時 B/NET受信電文 D4(セットH)
		bnet_chg.rx_frame[D5] = bufCCLinkCom.rx_frame[7];		//// 分 B/NET受信電文 D5(セットM)
		bnet_chg.rx_frame[D6] = bufCCLinkCom.rx_frame[6];		//// 秒 B/NET受信電文 D6(セットL)
	}
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: B/NETリプライ電文作成										
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.7													
   機能 		: B/NET伝送プログラムを使用し、B/NETリプライ電文を作成する	
   呼出			: void make_bnet_reply(uchar cycle)							
   引数			: cycle		実行回数										
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void make_bnet_reply(
uchar cycle											//実行回数
)
{
	const	BNET_CHECK_TBL	*tbl_mon_ai;				/// ローカルデータ：アナログモニタテーブルのポインタ
			uchar			ch_idx;						/// ローカルデータ：チャンネルインデックス
	
	/// 記憶しているチャンネル解析テーブルのインデックスを取得(実行回数に応じて異なる)
	ch_idx = bnet_chg.ch_idx[cycle];
	
	///【コマンド、チャンネルに応じた処理を行う(テーブルから呼び出す)】
	switch (bnet_chg.rx_frame[CMD])		/// コマンド毎
	{
		////【アナログ出力(C0h)】
		case BNET_CMD_CTL_AI:	
			///// チャンネルに応じた処理
			bnet_analog_set_tbl[ch_idx].proc(&bnet_chg.rx_frame[0], (int *)(-1), (schar)(-1));
			break;
		////【アナログモニタ(C1h)】
		case BNET_CMD_MON_AI:		
			///// チャンネルに応じた処理
			tbl_mon_ai = &bnet_mon_check_tbl[ch_idx];
			tbl_mon_ai->proc_a(&bnet_chg.rx_frame[0], tbl_mon_ai->des_a, (schar)INDEX_NON/*-1固定*/);
			break;
		////【その他】
		default:					
									//// 16ビットモニタ(83h)
									//// 16ビットセット/リセット(9Eh)
									//// 上限値設定(C2h)
									//// 下限値設定(C3h)
									//// 上限値モニタ(C4h)
									//// 下限値モニタ(C5h)
									//// カウンタモニタ(E4h)
									//// カウンタセット(E6h)
									//// 全チャンネルモニタ(CCh)
									//// 任意一括モニタ(CDh)
									//// カウンタ指定ラッチ(E1h)
									//// カウンタ指定ラッチ＆クリア(E3h)
									//// ラッチデータモニタ(E5h)
			//// コマンドに応じた処理
			//// <メモ>
			////   カウンタモニタ(E4h)及びカウンタセット(E6h)はチャンネル毎の
			////   テーブルを持ち、チャンネル毎の処理を行うことができる。
			////   しかし、以下の理由により、チャンネル毎の処理ではなく、
			////   1階層上のコマンド毎の処理から実行する必要がある。
			////
			////   <カウンタモニタ(E4h)>
			////   normal_proc_data.bnet_tx[]のデータ部設定がチャンネル毎の処理で
			////   完了するようになっていない。
			////   (アナログモニタ等他のコマンドはデータ部設定完了まで行っている)
			//// 
			////   <カウンタモニタ(E4h)及びカウンタセット(E6h)>
			////   時計ICエラーのチェックはコマンド毎の処理から行っており、
			////   チャンネル毎の処理の実行のみでは、時計ICエラー時のH/Wエラーの
			////   リプライ作成が行えない。
			//// 
			////   コマンド毎の処理から実行することで、既に行っているチャンネル
			////   チェックや機種対応チェックを再度行ってしまうが、処理上問題はない。
			bnet_com_check_tbl[bnet_chg.cmd_idx].proc(&bnet_chg.rx_frame[0]);
			break;
	}
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: エラーリプライ変換処理									
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.8													
   機能 		: B/NET伝送のエラーリプライのエラーコードを元にCC-Link通信のエラーリプライ電文を作成する
   呼出			: void chg_err_reply(void)									
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void chg_err_reply(void)
{
	uchar	err_code;			/// ローカルデータ：エラーコード
	uchar	lp_cnt;				/// ローカルデータ：ループカウンタ
	
	/// CC-Linkのエラーコード初期値設定=コマンド異常
	/// 変換テーブルから変換できなかった場合、このエラー
	/// コードにて、エラーリプライフレームを作成する。
	/// 実際には、変換テーブルで検索できない場合はない。
	err_code = DEVICE_ERR_CMD;
	
	/// 変換テーブルより、B/NETエラーリプライのエラーコード(D3)
	/// に対応するCC-Linkのエラーコードを取得する
	///Loop 1 start
	for (lp_cnt = 0; lp_cnt < ERR_CHG_TOTAL; lp_cnt++)
	{
		////【B/NETエラーリプライのエラーコードに対応する】
		if (ErrChgTbl[lp_cnt][0] == normal_proc_data.bnet_tx[D3])
		{
			err_code = ErrChgTbl[lp_cnt][1];
			break;
		}
	///Loop 1 end
	}
	
	make_reply_err(err_code);		/// エラーリプライフレーム作成	<A.1>
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: モニタデータリプライ電文作成1A							
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.9													
   機能 		: B/NET送信電文(電文数=1、データ=2バイト(アナログモニタ(計測値))、上限値モニタ、下限値モニタ)をCC-Link送信電文に変換する
   呼出			: void make_mon_reply1_a(void)								
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void make_mon_reply1_a(void)
{
//@[N02] 2019-04-15 変更(正岡) start
//@	ushort		num;			/// ローカルデータ：データ値
	ulong		num;			/// ローカルデータ：データ値
//@[N02] 2019-04-15 変更(正岡) end
	CHG_DATA	chg_data;		/// ローカルデータ：変換データ
	
	bufCCLinkCom.tx_frame[0] = cclink_rx.gp;	/// グループ番号
	bufCCLinkCom.tx_frame[1] = cclink_rx.ch;	/// チャンネル番号
	
	///【指数部設定乗数部 b14(データHのb6)が1】
	if ((bnet_chg.tx_frame[0][D3] & 0x40) == 0x40)
	{
		bufCCLinkCom.tx_frame[3] = 0x00;
	}
	///【その他】
	else
	{
		bufCCLinkCom.tx_frame[3] = 0xFF;
	}
	
	/// データ下位、中下位設定
	chg_data.cdat[0] = bnet_chg.tx_frame[0][D4];		/// B/NET送信電文 データL
	chg_data.cdat[1] = bnet_chg.tx_frame[0][D3];		/// B/NET送信電文 データH
	
	/// b15,14をマスク
//@[N02] 2019-04-15 変更(正岡) start
//@	num = ((ushort)chg_data.idat[0]) & 0x3FFF;
	num = (ulong)(((ushort)chg_data.idat[0]) & 0x3FFF);
//@[N02] 2019-04-15 変更(正岡) end
	
	///【負極性時の変換 極数 b15(データHのb7)が1】
	if ((bnet_chg.tx_frame[0][D3] & 0x80) == 0x80)	 
	{
		//// 値を2の補数変換して設定
		num = (~num) + 1;
	}
	
//@[N02] 2019-04-15 変更(正岡) start
//@	chg_data.idat[0] = num;
	chg_data.ldat = num;
//@[N02] 2019-04-15 変更(正岡) end
	
	bufCCLinkCom.tx_frame[4] = chg_data.cdat[0];			/// データ下位
	bufCCLinkCom.tx_frame[5] = chg_data.cdat[1];			/// データ中下位
//@[N02] 2019-04-15 追加(正岡) start
	bufCCLinkCom.tx_frame[6] = chg_data.cdat[2];			/// データ中上位
	bufCCLinkCom.tx_frame[7] = chg_data.cdat[3];			/// データ上位
//@[N02] 2019-04-15 追加(正岡) end
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: モニタデータリプライ電文作成2								
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.10												
   機能 		: B/NET送信電文(電文数=3、データ=2バイト(アナログモニタ(最大値発生年月日時分秒)))をCC-Link送信電文に変換する
   呼出			: void make_mon_reply2(void)								
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void make_mon_reply2(void)
{
	bufCCLinkCom.tx_frame[0] = cclink_rx.gp;			/// グループ番号
	bufCCLinkCom.tx_frame[1] = cclink_rx.ch;			/// チャンネル番号
	
	/// 月
	bufCCLinkCom.tx_frame[2] = bnet_chg.tx_frame[1][D3];		/// 2つ目の送信電文 D3
	
	/// 年
	bufCCLinkCom.tx_frame[3] = bnet_chg.tx_frame[0][D4];		/// 1つ目の送信電文 D4
	
	/// 時
	bufCCLinkCom.tx_frame[4] = bnet_chg.tx_frame[2][D3];		/// 3つ目の送信電文 D3
	
	/// 日
	bufCCLinkCom.tx_frame[5] = bnet_chg.tx_frame[1][D4];		/// 2つ目の送信電文 D4
	
	/// 秒は0固定のため、設定なし(0クリア済み)
	
	/// 分
	bufCCLinkCom.tx_frame[7] = bnet_chg.tx_frame[2][D4];		/// 3つ目の送信電文 D4
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: モニタデータリプライ電文作成3								
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.11												
   機能 		: B/NET送信電文(電文数=1、データ=3バイト(カウンタモニタ))をCC-Link送信電文に変換する
   呼出			: void make_mon_reply3(void)								
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void make_mon_reply3(void)
{
	bufCCLinkCom.tx_frame[0] = cclink_rx.gp;		/// グループ番号
	bufCCLinkCom.tx_frame[1] = cclink_rx.ch;		/// チャンネル番号
	
	///【指数部設定 倍率部 b23～b20(データHのb7～b4)が1111b】
	if ((bnet_chg.tx_frame[0][D3] & 0xF0) == 0xF0)	
	{
		bufCCLinkCom.tx_frame[3] = 0xFF;
	}
	///【その他】
	else											/// 倍率部 b23～b20(データHのb7～b4)が1111b以外
	{
		bufCCLinkCom.tx_frame[3] = 0x00;
	}

	/// データ下位、中下位、中上位設定
	bufCCLinkCom.tx_frame[4] = bnet_chg.tx_frame[0][D5];				/// データ下位
	bufCCLinkCom.tx_frame[5] = bnet_chg.tx_frame[0][D4];				/// データ中下位
	bufCCLinkCom.tx_frame[6] = bnet_chg.tx_frame[0][D3] & 0x0F;			/// データ中上位
																		/// 倍率部 b23～b20(データHのb7～b4)はマスク
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: モニタデータリプライ電文作成4								
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.12												
   機能 		: B/NET送信電文(電文数=3、データ=3バイト(カウンタモニタ(最大値発生年月日時分秒)))をCC-Link送信電文に変換する
   呼出			: void make_mon_reply4(void)								
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void make_mon_reply4(void)
{
	bufCCLinkCom.tx_frame[0] = cclink_rx.gp;			/// グループ番号
	bufCCLinkCom.tx_frame[1] = cclink_rx.ch;			/// チャンネル番号
	
	/// 月
	bufCCLinkCom.tx_frame[2] = bnet_chg.tx_frame[1][D4];		/// 2つ目の送信電文 D4
	
	/// 年
	bufCCLinkCom.tx_frame[3] = bnet_chg.tx_frame[0][D5];		/// 1つ目の送信電文 D5
	
	/// 時
	bufCCLinkCom.tx_frame[4] = bnet_chg.tx_frame[2][D4];		/// 3つ目の送信電文 D4
	
	/// 日
	bufCCLinkCom.tx_frame[5] = bnet_chg.tx_frame[1][D5];		/// 2つ目の送信電文 D5
	
	/// 秒は0固定のため、設定なし(0クリア済み)
	
	/// 分
	bufCCLinkCom.tx_frame[7] = bnet_chg.tx_frame[2][D5];		/// 3つ目の送信電文 D5
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: モニタデータリプライ電文作成5								
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.13												
   機能 		: B/NET送信電文(電文数=2、データ=3バイト(カウンタモニタ(日付、時刻)))をCC-Link送信電文に変換する
   呼出			: void make_mon_reply5(void)								
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void make_mon_reply5(void)
{
	bufCCLinkCom.tx_frame[0] = cclink_rx.gp;			/// グループ番号
	bufCCLinkCom.tx_frame[1] = cclink_rx.ch;			/// チャンネル番号
	
	/// 月
	bufCCLinkCom.tx_frame[2] = bnet_chg.tx_frame[0][D4];		/// 1つ目の送信電文 D4
	
	/// 年
	bufCCLinkCom.tx_frame[3] = bnet_chg.tx_frame[0][D3];		/// 1つ目の送信電文 D3
	
	/// 時
	bufCCLinkCom.tx_frame[4] = bnet_chg.tx_frame[1][D3];		/// 2つ目の送信電文 D3
	
	/// 日
	bufCCLinkCom.tx_frame[5] = bnet_chg.tx_frame[0][D5];		/// 1つ目の送信電文 D5
	
	/// 秒
	bufCCLinkCom.tx_frame[6] = bnet_chg.tx_frame[1][D5];		/// 2つ目の送信電文 D5
	
	/// 分
	bufCCLinkCom.tx_frame[7] = bnet_chg.tx_frame[1][D4];		/// 2つ目の送信電文 D4
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: モニタデータリプライ電文作成6								
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.14												
   機能 		: 16ビットデータをCC-Link送信電文に設定する					
   呼出			: void make_mon_reply6(void)								
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void make_mon_reply6(void)
{
	bufCCLinkCom.tx_frame[0] = cclink_rx.gp;					/// グループ番号
	bufCCLinkCom.tx_frame[1] = cclink_rx.ch;					/// チャンネル番号
	
	bufCCLinkCom.tx_frame[6] = CCLinkBitInf.bit_wr[0];			// データ中上位
	bufCCLinkCom.tx_frame[7] = CCLinkBitInf.bit_wr[1];			// データ上位
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: モニタデータリプライ電文作成1B							
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.15												
   機能 		: B/NET送信電文(電文数=1、データ=2バイト(アナログモニタ(計測値以外)))をCC-Link送信電文に変換する
   呼出			: void make_mon_reply1_b(void)								
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void make_mon_reply1_b(void)
{
	bufCCLinkCom.tx_frame[0] = cclink_rx.gp;	//// グループ番号
	bufCCLinkCom.tx_frame[1] = cclink_rx.ch;	/// チャンネル番号
	
	/// 指数部設定
	bufCCLinkCom.tx_frame[3] = 0x00;			/// 00h固定
	
	/// データ下位、中下位設定
	bufCCLinkCom.tx_frame[4] = bnet_chg.tx_frame[0][D4];	/// データ下位
	bufCCLinkCom.tx_frame[5] = bnet_chg.tx_frame[0][D3];	/// データ中下位
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: データセットリプライ電文作成								
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.16												
   機能 		: B/NET送信電文(電文数=1、データ=2バイト)をCC-Link送信電文に変換する
   呼出			: void make_set_reply(void)									
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void make_set_reply(void)
{
	bufCCLinkCom.tx_frame[0] = cclink_rx.gp;	/// グループ番号
	bufCCLinkCom.tx_frame[1] = cclink_rx.ch;	/// チャンネル番号
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 時計データセットリプライ電文作成							
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.17												
   機能 		: B/NET送信電文(電文数=1、データ=なし)をCC-Link送信電文に変換する
   呼出			: void make_timeset_reply(void)								
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void make_timeset_reply(void)
{
	bufCCLinkCom.tx_frame[0] = cclink_rx.cmd;	/// コマンド
}

/********************************************************************/
/*		旧コマンド用電文作成処理									*/
/********************************************************************/
/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: B/NETオーダー電文作成ダミー(旧コマンド対応)				
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.18												
   機能 		: CC-Link受信電文をB/NET受信電文に変換する。変換処理不要なものに対してのダミー処理。
  		 		  対象CC-Linkコマンド(旧)									
  		 		  		16ビットモニタ				(83h)					
  		 		 		アナログモニタ				(C1h)					
  		 		 		上限値モニタ				(C4h)					
  		 		 		下限値モニタ				(C5h)					
  		 		 		全チャンネルモニタ			(CCh)					
  		 		 		カウンタ指定ラッチ			(E1h)					
  		 		 		カウンタ指定ラッチ＆クリア	(E3h)					
  		 		 		カウンタモニタ				(E4h)					
  		 		 		ラッチデータモニタ			(E5h)					
   呼出			: void make_bnet_order_dummy(uchar cycle)					
   引数			: cycle		実行回数										
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void make_bnet_order_dummy(
uchar cycle											//実行回数
)
{
	/// 無処理
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: B/NETセットオーダー電文作成1(旧コマンド対応)				
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.19												
   機能 		: CC-Link受信電文(データ=2バイト)をB/NET受信電文(チャンネルなし、データ=2バイト)に変換する
  		 		  対象CC-Linkコマンド(旧)									
  		 		  		16ビットセット/リセット(9Eh)						
   呼出			: void make_bnet_set_order_from_old1(uchar cycle)			
   引数			: cycle		実行回数										
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void make_bnet_set_order_from_old1(
uchar cycle											//実行回数
)
{
	/// 上位、下位を入れ替える
	bnet_chg.rx_frame[D3] = bufCCLinkCom.rx_frame[3];		/// B/NET受信電文 データH
	bnet_chg.rx_frame[D4] = bufCCLinkCom.rx_frame[2];		/// B/NET受信電文 データL
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: B/NETセットオーダー電文作成2(旧コマンド対応)				
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.20												
   機能 		: CC-Link受信電文(データ=2バイト)をB/NET受信電文 (チャンネルあり、データ=2バイト)に変換する
  		 		  対象CC-Linkコマンド(旧)									
  		 		 		アナログデータ設定	(C0h)							
  		 		 							(但しアナログch設定値1,2除く)	
  		 		 		上限値設定			(C2h)							
  		 		 		下限値設定			(C3h)							
  		 		  ※上限値設定、下限値設定のB/NET電文[D6]は00h(ヒステリ		
  		 		  　シス)だが、既に00hでクリア済みのため、ここでは設定		
  		 		  　しない													
   呼出			: void make_bnet_set_order_from_old2(uchar cycle)			
   引数			: cycle		実行回数										
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void make_bnet_set_order_from_old2(
uchar cycle											//実行回数
)
{
	/// B/NET受信電文[D3]はチャンネル設定済みのため、ここではセットしない
	
	/// 上位、下位を入れ替える
	bnet_chg.rx_frame[D4] = bufCCLinkCom.rx_frame[3];		/// B/NET受信電文 データH
	bnet_chg.rx_frame[D5] = bufCCLinkCom.rx_frame[2];		/// B/NET受信電文 データL
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: B/NETセットオーダー電文作成3(旧コマンド対応)				
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.21												
   機能 		: CC-Link受信電文(チャンネルなし、データ=4バイト)をB/NET受信電文(チャンネルなし、データ=4バイト)に変換する
  		 		  対象CC-Linkコマンド(旧)									
  		 		 		任意一括モニタ(CDh)									
   呼出			: void make_bnet_set_order_from_old3(uchar cycle)			
   引数			: cycle		実行回数										
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void make_bnet_set_order_from_old3(
uchar cycle											//実行回数
)
{
	uchar	proc_ret;			/// ローカルデータ：関数戻り値
	uchar	lp_cnt;				/// ローカルデータ：ループカウンタ
	
	/// 受信データのチャンネル範囲チェック
	///Loop 1 start
	for (lp_cnt = 0; lp_cnt < 4; lp_cnt++)
	{
		proc_ret = analog_mon_ch_check(bufCCLinkCom.rx_frame[1 + lp_cnt]);	//// 4つのチャンネルをチェック
		////【関数戻り値がOKでない時】
		if (proc_ret != OK)
		{
			rx_data_rng_chk = DEVICE_ERR_CHANNEL;							///// 受信電文範囲チェック状態＝チャンネル異常
			/////return
			return;
		}
	///Loop 1 end
	}
	
	bnet_chg.rx_frame[D3] = bufCCLinkCom.rx_frame[1];		/// B/NET受信電文 データ1
	bnet_chg.rx_frame[D4] = bufCCLinkCom.rx_frame[2];		/// B/NET受信電文 データ2
	bnet_chg.rx_frame[D5] = bufCCLinkCom.rx_frame[3];		/// B/NET受信電文 データ3
	bnet_chg.rx_frame[D6] = bufCCLinkCom.rx_frame[4];		/// B/NET受信電文 データ4
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: B/NETセットオーダー電文作成4(旧コマンド対応)				
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.22												
   機能 		: CC-Link受信電文(チャンネルあり、データ=3バイト)をB/NET受信電文(チャンネルあり、データ=3バイト)に変換する
  		 		  対象CC-Linkコマンド(旧)									
  		 		 		カウンタセット(E6h)(日付時刻データ以外)				
   呼出			: void make_bnet_set_order_from_old4(uchar cycle)			
   引数			: cycle		実行回数										
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void make_bnet_set_order_from_old4(
uchar cycle											//実行回数
)
{
	/// [D3](チャンネル)は設定済みなので、ここではセットしない
	
	bnet_chg.rx_frame[D4] = bufCCLinkCom.rx_frame[4];		/// B/NET受信電文 データH
	bnet_chg.rx_frame[D5] = bufCCLinkCom.rx_frame[3];		/// B/NET受信電文 データM
	bnet_chg.rx_frame[D6] = bufCCLinkCom.rx_frame[2];		/// B/NET受信電文 データL
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: B/NETセットオーダー電文作成5(旧コマンド対応)				
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.23												
   機能 		: CC-Link受信電文(データ=2バイト)をB/NET受信電文(チャンネルあり、データ=2バイト)に変換する
  		 		  対象CC-Linkコマンド(旧)									
  		 		 		アナログデータ設定	(C0h)							
  		 		 							(但しアナログch設定値1,2限定)	
   呼出			: void make_bnet_set_order_from_old5(uchar cycle)			
   引数			: cycle		実行回数										
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void make_bnet_set_order_from_old5(
uchar cycle											//実行回数
)
{
	uchar	proc_ret;			/// ローカルデータ：関数戻り値
	uchar	lp_cnt;				/// ローカルデータ：ループカウンタ
	
	/// 受信データのチャンネル範囲チェック
	///Loop 1 start
	for (lp_cnt = 0; lp_cnt < 2; lp_cnt++)
	{
		proc_ret = analog_mon_ch_check(bufCCLinkCom.rx_frame[2 + lp_cnt]);	/// 2つのチャンネルをチェック
		////【関数戻り値がOK以外の時】
		if (proc_ret != OK)
		{
			rx_data_rng_chk = DEVICE_ERR_DATA;								/// 受信電文範囲チェック状態＝データ異常
			/////return
			return;
		}
	///Loop 1 end
	}

	/// 上位、下位を入れ替える
	bnet_chg.rx_frame[D4] = bufCCLinkCom.rx_frame[3];		/// B/NET受信電文 データH
	bnet_chg.rx_frame[D5] = bufCCLinkCom.rx_frame[2];		/// B/NET受信電文 データL
}

/********************************************************************/
/*		旧コマンド用リプライ作成処理								*/
/********************************************************************/
/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: モニタデータリプライ電文作成1(旧コマンド対応)				
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.24												
   機能 		: B/NET送信電文(電文数=1、データ=2バイト)をCC-Link送信電文(旧)に変換する
  		 		  対象CC-Linkコマンド(旧)									
  		 		 		アナログモニタ		(C1h)(但し、日付時刻データ以外)	
  		 		 		上限値モニタ		(C4h)							
  		 		 		下限値モニタ		(C5h)							
   呼出			: void make_mon_reply_old1(void)							
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void make_mon_reply_old1(void)
{
	bufCCLinkCom.tx_frame[0] = bnet_chg.tx_frame[0][D4];		/// データ下位
	bufCCLinkCom.tx_frame[1] = bnet_chg.tx_frame[0][D3];		/// データ上位
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: モニタデータリプライ電文作成2(旧コマンド対応)				
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.25												
   機能 		: B/NET送信電文(電文数=3、データ=2バイト)をCC-Link送信電文(旧)に変換する
  		 		  対象CC-Linkコマンド(旧)									
  		 		 		アナログモニタ(C1h)(但し、日付時刻データに限る)		
   呼出			: void make_mon_reply_old2_dt(void)							
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void make_mon_reply_old2_dt(void)
{
	/// 月
	bufCCLinkCom.tx_frame[0] = bnet_chg.tx_frame[1][D3];		/// 2つ目の送信電文 D3
	
	/// 年
	bufCCLinkCom.tx_frame[1] = bnet_chg.tx_frame[0][D4];		/// 1つ目の送信電文 D4
	
	/// 時
	bufCCLinkCom.tx_frame[2] = bnet_chg.tx_frame[2][D3];		/// 3つ目の送信電文 D3
	
	/// 日
	bufCCLinkCom.tx_frame[3] = bnet_chg.tx_frame[1][D4];		/// 2つ目の送信電文 D4
	
	/// 秒は0固定のため、設定なし(0クリア済み)
	
	/// 分
	bufCCLinkCom.tx_frame[5] = bnet_chg.tx_frame[2][D4];		/// 3つ目の送信電文 D4
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: モニタデータリプライ電文作成3(旧コマンド対応)				
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.26												
   機能 		: B/NET送信電文(電文数=1、データ=3バイト)をCC-Link送信電文(旧)に変換する
  		 		  対象CC-Linkコマンド(旧)									
  		 		 		カウンタモニタ		(E4h)(但し、日付時刻データ以外)	
  		 		 		ラッチデータモニタ	(E5h)							
   呼出			: void make_mon_reply_old3(void)							
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void make_mon_reply_old3(void)
{
	bufCCLinkCom.tx_frame[0] = bnet_chg.tx_frame[0][D5];		/// データ下位
	bufCCLinkCom.tx_frame[1] = bnet_chg.tx_frame[0][D4];		/// データ中位
	bufCCLinkCom.tx_frame[2] = bnet_chg.tx_frame[0][D3];		/// データ上位
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: モニタデータリプライ電文作成4(旧コマンド対応)				
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.27												
   機能 		: B/NET送信電文(電文数=3、データ=3バイト)をCC-Link送信電文(旧)に変換する
  		 		  対象CC-Linkコマンド(旧)									
  		 		 	(但し、日付時刻モニタ(ch=FDh)を除く日付時刻データに限る)
   呼出			: void make_mon_reply_old4_dt(void)							
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void make_mon_reply_old4_dt(void)
{
	/// 月
	bufCCLinkCom.tx_frame[0] = bnet_chg.tx_frame[1][D4];		/// 2つ目の送信電文 D4
	
	/// 年
	bufCCLinkCom.tx_frame[1] = bnet_chg.tx_frame[0][D5];		/// 1つ目の送信電文 D5
	
	/// 時
	bufCCLinkCom.tx_frame[2] = bnet_chg.tx_frame[2][D4];		/// 3つ目の送信電文 D4
	
	/// 日
	bufCCLinkCom.tx_frame[3] = bnet_chg.tx_frame[1][D5];		/// 2つ目の送信電文 D5
	
	/// 秒は0固定のため、設定なし(0クリア済み)
	
	/// 分
	bufCCLinkCom.tx_frame[5] = bnet_chg.tx_frame[2][D5];		/// 3つ目の送信電文 D5
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: モニタデータリプライ電文作成5(旧コマンド対応)				
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.28												
   機能 		: B/NET送信電文(電文数=2、データ=3バイト)をCC-Link送信電文(旧)に変換する
  		 		  対象CC-Linkコマンド(旧)									
  		 		 		カウンタモニタ(E4h)									
 		 		 					(但し、日付時刻モニタ(ch=FDh)に限る)	
   呼出			: void make_mon_reply_old5_dt(void)							
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void make_mon_reply_old5_dt(void)
{
	/// 月
	bufCCLinkCom.tx_frame[0] = bnet_chg.tx_frame[0][D4];		/// 1つ目の送信電文 D4
	
	/// 年
	bufCCLinkCom.tx_frame[1] = bnet_chg.tx_frame[0][D3];		/// 1つ目の送信電文 D3
	
	/// 時
	bufCCLinkCom.tx_frame[2] = bnet_chg.tx_frame[1][D3];		/// 2つ目の送信電文 D3
	
	/// 日
	bufCCLinkCom.tx_frame[3] = bnet_chg.tx_frame[0][D5];		/// 1つ目の送信電文 D5
	
	/// 秒
	bufCCLinkCom.tx_frame[4] = bnet_chg.tx_frame[1][D5];		/// 2つ目の送信電文 D5
	
	/// 分
	bufCCLinkCom.tx_frame[5] = bnet_chg.tx_frame[1][D4];		/// 2つ目の送信電文 D4
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: モニタデータリプライ電文作成6(旧コマンド対応)				
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.29												
   機能 		: B/NET送信電文(電文数=1、データ=8バイト)をCC-Link送信電文(旧)に変換する
  		 		  対象CC-Linkコマンド(旧)									
  		 		  		全チャンネルモニタ		(CCh)						
  		 		 		任意一括モニタ			(CDh)						
   呼出			: void make_mon_reply_old6(void)							
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void make_mon_reply_old6(void)
{
	bufCCLinkCom.tx_frame[0] = bnet_chg.tx_frame[0][D4];		/// 1ch	データ下位
	bufCCLinkCom.tx_frame[1] = bnet_chg.tx_frame[0][D3];		/// 		データ上位
	bufCCLinkCom.tx_frame[2] = bnet_chg.tx_frame[0][D6];		/// 2ch	データ下位
	bufCCLinkCom.tx_frame[3] = bnet_chg.tx_frame[0][D5];		/// 		データ上位
	bufCCLinkCom.tx_frame[4] = bnet_chg.tx_frame[0][D8];		/// 3ch	データ下位
	bufCCLinkCom.tx_frame[5] = bnet_chg.tx_frame[0][D7];		/// 		データ上位
	bufCCLinkCom.tx_frame[6] = bnet_chg.tx_frame[0][D10];		/// 4ch	データ下位
	bufCCLinkCom.tx_frame[7] = bnet_chg.tx_frame[0][D9];		/// 		データ上位
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: モニタデータリプライ電文作成7(旧コマンド対応)				
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.30												
   機能 		: 16ビットデータをCC-Link送信電文(旧)に設定する
  		 		  対象CC-Linkコマンド(旧)									
  		 		  		16ビットモニタ		(83h)							
   呼出			: void make_mon_reply_old7(void)							
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void make_mon_reply_old7(void)
{
	bufCCLinkCom.tx_frame[0] = CCLinkBitInf.bit_wr[0];		/// データ下位
	bufCCLinkCom.tx_frame[1] = CCLinkBitInf.bit_wr[1];		/// データ上位
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: セット系リプライ電文作成(旧コマンド対応)					
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.3.31												
   機能 		: 旧コマンドセット系電文に対するCC-Link送信電文を作成する	
  		 		  対象CC-Linkコマンド(旧)									
  		 		 		16ビットセット/リセット		(9Eh)					
  		 		 		アナログデータ設定			(C0h)					
  		 		 		上限値設定					(C2h)					
  		 		 		下限値設定					(C3h)					
  		 		 		カウンタ指定ラッチ			(E1h)					
  		 		 		カウンタ指定ラッチ＆クリア	(E3h)					
  		 		 		カウンタセット				(E6h)					
   呼出			: void make_set_reply_old(void)								
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void make_set_reply_old(void)
{
	/// 電文作成処理の先頭で送信電文ALL0クリアするため、無処理
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: ビット情報書込み処理										
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.4													
   機能 		: 定期的にビット情報を取得する								
   呼出			: void write_bit(void)										
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void write_bit(void)
{
	CHG_DATA		chg_data;		///ローカルデータ：変換データ 

	/// 【起動後全データ受信が完了している場合】
	if ( sysinf.in_com_ini == ON )
	{
		//// ビット情報の更新
		//// 内部通信エラー発生時(タイムアウト後、全電文受信完了前)はビット情報を更新しない
		////【内部情報通信エラー正常時】
		if ( sysinf.intcom_err == OFF )
		{
			///// 遮断器情報モニタフレームデータ組立て
			chg_data.idat[0] = make_mon_breaker();		///// 遮断器情報モニタフレームデータ組立て（16ﾋﾞｯﾄﾓﾆﾀ）	<1.1.1.4.1>
			CCLinkBitInf.bit_wr[0] = chg_data.cdat[0];
			CCLinkBitInf.bit_wr[1] = chg_data.cdat[1];
		}
	}
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 遮断器情報モニタフレームデータ組立て（16ﾋﾞｯﾄﾓﾆﾀ）			
   ﾓｼﾞｭｰﾙ番号	: 1.1.1.4.1													
   機能 		: マスタからの遮断器情報モニタ要求に応じてそのモニタデータを作成する。
   呼出			: ushort	make_mon_breaker(void)							
   引数			: なし														
   戻り値		: 遮断器情報モニタデータ（16ﾋﾞｯﾄﾓﾆﾀ）						
   備考			: なし														
 ****************************************************************************/
ushort	make_mon_breaker(void)
{
	ushort		breaker;		/// ローカルデータ：遮断器情報モニタデータ
	
	/// 遮断器情報モニタデータクリア
	breaker = 0;
	
	/// b0 AX(ON/OFF状態)
	breaker |= DEF_ALARMINF3_MSK(ALARM_AX);
	
	/// b1 AL(遮断状態)
	breaker |= DEF_ALARMINF3_MSK(ALARM_AL);
	
	/// b2 PAL1(プレアラーム1)
	breaker |= DEF_ALARMINF1_RSFT(ALARM_PAL1,2);
	
	/// b3 EPAL(漏電プレアラーム)
	breaker |= DEF_ALARMINF1_RSFT(ALARM_EPAL,5);
	
	/// b4 ECA(漏電アラーム)
	breaker |= DEF_ALARMINF1_RSFT(ALARM_ECA,5);
	
	/// b8 電流デマンド下限警報
	breaker |= DEF_ALARMINF3_RSFT(ALARM_IDM_LOWER,1);

	/// b9 電流デマンド上限警報
	breaker |= DEF_ALARMINF3_LSFT(ALARM_IDM_UPPER,1);
	
	/// b10 電流デマンドアラーム
	breaker |= DEF_ALARMINF1_RSFT(ALARM_I_DEMAND,1);
	
	/// b11 電流不平衡アラーム
	breaker |= DEF_ALARMINF1_RSFT(ALARM_I_NOT_BALANCE,1);
	
	/// b12 OVER(過電流警報)
	breaker |= DEF_ALARMINF1_LSFT(ALARM_OVER,5);
	
	/// b13 電流欠相アラーム
	breaker |= DEF_ALARMINF1_MSK(ALARM_I_CUT);
	
	/// b15 PAL2(プレアラーム2)
	/// 本ビットは16ビットモニタのリプライ電文用にセット
	/// ビット情報書込みの場合は本ビットではなく、
	/// コマンド完了応答フラグが設定される。
	breaker |= DEF_ALARMINF1_LSFT(ALARM_PAL2,10);
	
	///【事故情報有の場合のみ実施】
	if (trip_inf.trip_on_off == ON)
	{
		////【下位バイト b5 EAL(漏電遮断)】
		if (trip_inf.fault == FACT_ER)
		{
			breaker |= DEF_TRIPINF_EAL;
		}
		////【下位バイト b6 LTD(過電流遮断)】
		else if (trip_inf.fault == FACT_LTD)
		{
			breaker |= DEF_TRIPINF_LTD;
		}
		////【下位バイト b7 STD/INST(短絡遮断)】
		else if ((trip_inf.fault == FACT_STD) || (trip_inf.fault == FACT_INST))
		{
			breaker |= DEF_TRIPINF_STD_INST;
		}
		////【上位バイト b6 欠相トリップ】
		else if (trip_inf.fault == FACT_OPPH)
		{
			breaker |= DEF_TRIPINF_OPPH;
		}
		////【その他】
		else
		{
			///// 無処理
		}
	}
	///return(breaker)
	return breaker;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名 	: CC-link通信処理											
   ﾓｼﾞｭｰﾙ番号	: 1.1.2														
   機能 		: CC-LINK伝送ASICとのハンドシェークによりCC-LINK通信を実現する
   呼出			: void cclink_com(void)										
   引数			: なし														
   返値			: なし														
 ****************************************************************************/
void cclink_com(void)
{
	uchar	err = OK;							///ローカルデータ：エラー
	///【伝送ASICリセット要求あり時】
	if (AsicStat.resetReq == ON)				
	{
		cclink_asic_reset(RELEASE);				//// 伝送ASICリセット(リセット解除) <A.2>
		dataInitSet();							//// 伝送ASICイニシャル設定処理 <1.1.2.1>
	}
	///【伝送ASIC状態 起動 または 起動待ち】
	else if ((AsicStat.status == CC_ASIC_START) ||	
				(AsicStat.status == CC_ASIC_START_WAIT))
	{
		////【状態フラグ判別】
		switch(cmd_sts)							
		{
			////【受信データ待ち】
			case COMMAND_WAIT:					
				err = command1();				///// コマンド処理１(データ受信) <1.1.2.2>
				break;
			////【送信データ待ち】
			case TXDAT_WAIT:					
				err = command2();				///// コマンド処理2(送信データ収集) <1.1.2.3>
				break;
			////【送信データ作成完了】
			case TXDAT_MAKE:					
				err = command3();				///// コマンド処理3(データ送信) <1.1.2.4>
				break;
			////【エラー情報作成開始】
			case ERROR_MAKE:					
				err = err_contact1();			///// エラー交信1(エラー情報作成) <1.1.2.5>
				break;
			////【エラー情報作成完了】
			case ERROR_END:						
				err = err_contact2();			///// エラー交信2(エラー情報送信) <1.1.2.6>
				break;
			////【エラーリセット要求待ち】
			case RESET_WAIT:					
				err = err_contact3();			///// エラー交信3(エラーリセット情報作成) <1.1.2.7>
				break;
			////【エラーリセット情報作成完了】
			case RESET_END:						
			/////【その他】
			default:
				err = err_contact4();			///// エラー交信4(エラーリセット情報送信) <1.1.2.8>
				break;
		}
	}
	///【その他】
	else
	{
		/// 無処理
	}
	///【エラーが無い時】
	if (err != OK)								/// MFP3ﾒﾓﾘ Read/Write エラー時
	{
		AsicStat.resetReq = ON;					//// 伝送ASICリセット要求 set
	}
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名 	: 伝送ASICイニシャル設定処理								
   ﾓｼﾞｭｰﾙ番号	: 1.1.2.1													
   機能 		: MFP3に対してイニシャル設定を行う							
   呼出			: void dataInitSet(void)									
   引数			: なし														
   返値			: なし														
 ****************************************************************************/
void dataInitSet(void)
{
	trans_f = OFF;						/// 初回交信完了フラグ

//@ [-01] 2013-11-08 変更 (石坂）start
//@	INT_OFF; 			//割込み禁止
//@	MFP3.meker[0] = YAMA_CODE;			// 山電コード設定
//@	MFP3.meker[1] = 0x00;
//@	MFP3.k_code = KISYU;				// 機種コード設定
//@	MFP3.ver = VERSION;					// バージョン設定
//@	MFP3.sdled = SDLED_INIT;			// SDLED点灯時間設定
//@	MFP3.sdled = SDLED_RUN;
//@	INT_ON;				//割込み許可
	mfp3_cnt.wradr = A_MEKER_0;			/// 山電コード設定
	mfp3_cnt.wrdat = YAMA_CODE;
	mfp3_map.meker[0] = YAMA_CODE;
	wr_mfp3();

	mfp3_cnt.wradr = A_MEKER_1;
	mfp3_cnt.wrdat = 0;
	mfp3_map.meker[1] = 0;
	wr_mfp3();

	mfp3_cnt.wradr = A_K_CODE;			/// 機種コード設定
	mfp3_cnt.wrdat = KISYU;
	mfp3_map.k_code = KISYU;
	wr_mfp3();

	mfp3_cnt.wradr = A_VER;	        	/// バージョン設定
	mfp3_cnt.wrdat = VERSION;
	mfp3_map.ver = VERSION;
	wr_mfp3();

	mfp3_cnt.wradr = A_SELED;			/// SDLED点灯時間設定
	mfp3_cnt.wrdat = SDLED_INIT;
	mfp3_map.sdled = SDLED_INIT;
	wr_mfp3();

	mfp3_cnt.wradr = A_SELED;
	mfp3_cnt.wrdat = SDLED_RUN;
	mfp3_map.sdled = SDLED_RUN;
	wr_mfp3();
//@ [-01] 2013-11-08 変更 (石坂）end

	/// 60us間ウェイト
	///Loop 1 start
//@ [-70] 2014-09-30 変更 (吉井）start
//@	for(t = 0; t < WAIT_ASIC_INIT; t++)
//@	{
//@	///Loop 1 end
//@	}
	SWTIMER_x10US(WAIT_ASIC_INIT);
//@ [-70] 2014-09-30 変更 (吉井）end
	time_over(FIRST);   				/// タイムオーバー処理 <A.3>

	cclink_wr.rm_x1 = 0x00;
	cclink_wr.rm_x2 = 0x00;
	cclink_wr.rm_x4 = 0x01;
	
//@ [-01] 2013-11-11 変更 (石坂）start
//@	sstr_b(0x00, (uchar*)&cclink_wr.rm_buff, sizeof(cclink_wr.rm_buff));
	memset((uchar*)&cclink_wr.rm_buff, 0x00, sizeof(cclink_wr.rm_buff));
//@ [-01] 2013-11-11 変更 (石坂）end

	data_write();						/// データ書込み <A.4>

//@ [-01] 2013-11-08 変更 (石坂）start
//@	INT_OFF; 			//割込み禁止
//@	MFP3.hold = 0x01;					// HOLD/CLR情報設定
//@	MFP3.tx_w_end = 0x01;   			// 送信許可
//@	INT_ON;				//割込み許可
	mfp3_cnt.wradr = A_HOLD;			/// HOLD/CLR情報設定
	mfp3_cnt.wrdat = 0x01;
	mfp3_map.hold = 0x01;
	wr_mfp3();

	mfp3_cnt.wradr = A_TX_W_END;		/// 送信許可
	mfp3_cnt.wrdat = 0x01;
	mfp3_map.tx_w_end = 0x01;
	wr_mfp3();
//@ [-01] 2013-11-08 変更 (石坂）end

//@ [-01] 2013-11-11 変更 (石坂）start
//@	SIG_RX_ENABLE = LOW;				// 受信許可(LOWにて許可)
	P5OUT &= (uchar)(~SIG_RX_ENABLE);	/// 受信許可(LOWにて許可)
//@ [-01] 2013-11-11 変更 (石坂）end
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名 	: コマンド処理1(データ受信) 								
   ﾓｼﾞｭｰﾙ番号	: 1.1.2.2													
   機能 		: 更新データがある場合は､受信データを取り込む				
   呼出			: uchar command1 (void)										
   引数			: なし														
   返値			: 結果(0_正常終了, 0以外_異常)								
 ****************************************************************************/
uchar command1(void)
{
	uchar	  err = OK;					///ローカルデータ：戻り値

//@ [-01] 2013-11-08 追加 (石坂）start
	mfp3_cnt.rdadr = A_ERROR2;			/// エラー情報2
	rd_mfp3();
	mfp3_map.error2 = mfp3_cnt.rddat;
//@ [-01] 2013-11-08 追加 (石坂）end

	///【タイムオーバー時】
	if ((mfp3_map.error2 & 0x02) != 0x00)
	{
		time_over(FIRST);   					//// 初期時 タイムオーバー処理 <A.3>
		trans_f = OFF;							//// 初回交信完了フラグ
		////return(err)
		return err;
	}
	///【CRCエラー時】
	if ((mfp3_map.error2 & 0x01) != 0x00)
	{
		////return(err)
		return err;
	}

//@ [-01] 2013-11-08 追加 (石坂）start
	mfp3_cnt.rdadr = A_RX_CHG;					/// 受信データ交信有無情報
	rd_mfp3();
	mfp3_map.rx_chg = mfp3_cnt.rddat;
//@ [-01] 2013-11-08 追加 (石坂）end

	///【更新データなし時】
	if (mfp3_map.rx_chg != 0x01)
	{
		////return(err
		return err;
	}
	
	///【更新データなし時】
	if (trans_f == OFF)							/// 初回交信未完了時
	{
		time_over(SETRUN);   					//// タイムオーバー処理 <A.3>
		trans_f = ON;							//// 初回交信完了フラグ set
	}

	err = rxdat_get();							/// 受信データ取込み <1.1.2.2.1>
	///【読込みエラー時】
	if(err != OK)								
	{
		////return(err)
		return err;								//// 異常終了
	}
	///【シーケンサCPU STOP 時 または シーケンサCPU 異常 時】
	if (((cclink_rd.mr_st1 & 0x01) == 0) ||				
		((cclink_rd.mr_st1 & 0x02) != 0))			
	{
		cclink_wr.rm_x1 = 0x00;							//// シーケンサCPU停止
		cclink_wr.rm_x2 = 0x00;
		cclink_wr.rm_x4 = 0x01;							//// イニシャルデータ処理要求フラグをONにする X18=1
//@ [-01] 2013-11-11 変更 (石坂）start
//@		sstr_b(0x00, (uchar*)&cclink_wr.rm_buff[0], sizeof(cclink_wr.rm_buff));		// 送信バッファ ALL 0x00 ｾｯﾄ
		memset((uchar*)&cclink_wr.rm_buff[0], 0x00, sizeof(cclink_wr.rm_buff));		//// 送信バッファ ALL 0x00 ｾｯﾄ
//@ [-01] 2013-11-11 変更 (石坂）end
		cmd_sts = TXDAT_MAKE;							//// 状態を送信データ作成完了にする
		////return(err)
		return err;
	}
	///【イニシャルデータ処理完了フラグON時 Y18=1】
	if ((cclink_rd.mr_y4 & 0x01) != 0)					
	{
		cclink_wr.rm_x4 &= 0xfe;						//// イニシャルデータ処理要求フラグを完了にする X18=0
		cclink_wr.rm_x4 |= 0x08;						//// リモートREADYを通常更新開始にする X1B=1
		cmd_sts = TXDAT_MAKE;							//// 状態を送信データ作成完了にする
		AsicStat.status = CC_ASIC_START;				//// 伝送ASIC状態←起動
	}
	///【リモートREADY ON時 X1B=1】
	if ((cclink_wr.rm_x4 & 0x08) != 0)					
	{
		////【コマンド実行要求フラグ確認 Y0F=1】
		if ((cclink_rd.mr_y2 & 0x80) != 0)				
		{
			/////【コマンド完了応答フラグ確認 X0F=0】
			if ((cclink_wr.rm_x2 & 0x80) == 0)			
			{
				////// 受信フレーム set
//@ [-01] 2013-11-11 変更 (石坂）start
//@				smovf_b(cclink_rd.mr_buff, bufCCLinkCom.rx_frame, sizeof(bufCCLinkCom.rx_frame));
				memcpy(bufCCLinkCom.rx_frame, cclink_rd.mr_buff, sizeof(bufCCLinkCom.rx_frame));
//@ [-01] 2013-11-11 変更 (石坂）end
				bufCCLinkCom.stat = CCLINK_STAT_RX;		////// 受信あり set
				cmd_sts = TXDAT_WAIT;					////// 状態を送信データ待ちにする
			}
		}
		////【その他】
		else
		{
			//////【コマンド完了応答フラグ確認 X0F=1】
			if ((cclink_wr.rm_x2 & 0x80) != 0)			
			{
				cclink_wr.rm_x2 &= 0x7f;				/////// コマンド完了応答フラグを0にする X0F=0
//@ [-01] 2013-11-11 変更 (石坂）start
//@				sstr_b(0x00, (uchar*)&cclink_wr.rm_buff[0], sizeof(cclink_wr.rm_buff));	// 送信バッファ ALL 0x00 ｾｯﾄ
				memset((uchar*)&cclink_wr.rm_buff[0], 0x00, sizeof(cclink_wr.rm_buff));	////// 送信バッファ ALL 0x00 ｾｯﾄ
//@ [-01] 2013-11-11 変更 (石坂）end
				cmd_sts = TXDAT_MAKE;					/////// 状態を送信データ作成完了にする
			}
			/////【その他】
			else
			{
				//////【ビット情報セット】
				if ((cclink_wr.rm_x1 != CCLinkBitInf.bit_wr[0]) ||
					(cclink_wr.rm_x2 != (CCLinkBitInf.bit_wr[1] & 0x7f)))
				{
					cclink_wr.rm_x1 = CCLinkBitInf.bit_wr[0];
					cclink_wr.rm_x2 = (CCLinkBitInf.bit_wr[1] & 0x7f);
//@ [-01] 2014-02-03 削除 (石坂）start 「障害通知書M00186」水平展開
//@					cclink_wr.rm_x2 |= 0x80;			// コマンド完了応答フラグを1にする X0F=1
//@					sstr_b(0x00, (uchar*)&cclink_wr.rm_buff[0], sizeof(cclink_wr.rm_buff));	// 送信バッファ ALL 0x00 ｾｯﾄ
//@					memset((uchar*)&cclink_wr.rm_buff[0], 0x00, sizeof(cclink_wr.rm_buff));	// 送信バッファ ALL 0x00 ｾｯﾄ
//@ [-01] 2014-02-03 削除 (石坂）end
					cmd_sts = TXDAT_MAKE;					/////// 状態を送信データ作成完了にする
				}
			}
		}
	}
	///return(err)
	return err;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 受信データ読出し処理 										
   ﾓｼﾞｭｰﾙ番号	: 1.1.2.2.1													
   機能 		: 受信データを読み出す										
   呼出			: uchar rxdat_get(void)										
   引数			: なし														
   返値			: 結果(0_正常終了, 0以外_異常)								
 ****************************************************************************/
uchar rxdat_get(void)
{
	uchar	err;								///ローカルデータ：エラー
	uchar	count;								///ローカルデータ：カウント

//@ [-01] 2013-11-08 変更 (石坂）start
//@	INT_OFF; 			//割込み禁止
//@	MFP3.rx_r_req = 0x01; 						// 読出し開始
//@	INT_ON;				//割込み許可
	mfp3_cnt.wradr = A_RX_R_REQ;				/// 読出し開始
	mfp3_cnt.wrdat = 0x01;
	mfp3_map.rx_r_req = 0x01;
	wr_mfp3();
//@ [-01] 2013-11-08 変更 (石坂）end

	/// 受信データ読込
	///Loop 1 start
	for (count = 0; count < READ_NUM; count++)	
	{
		/// CC-LINK ASIC 受信バッファ読込み処理 <A.5>
//@ [-01] 2013-11-11 変更 (石坂）start
//@		err = MFP3_mem_access(&CCLinkReadTbl[count]);
		err = MFP3_read_access(&CCLinkReadTbl[count]);
//@ [-01] 2013-11-11 変更 (石坂）end
		///【異常時】
		if(err != OK)							
		{
			////return(err)
			return err;
		}
	///Loop 1 end
	}

//@ [-01] 2013-11-08 変更 (石坂）start
//@	INT_OFF; 			//割込み禁止
//@	MFP3.rx_r_req = 0x00; 						// 読出し終了
//@	INT_ON;				//割込み許可
	mfp3_cnt.wradr = A_RX_R_REQ;				/// 読出し終了
	mfp3_cnt.wrdat = 0x00;
	mfp3_map.rx_r_req = 0x00;
	wr_mfp3();
//@ [-01] 2013-11-08 変更 (石坂）end

	/// CC-LINKビット情報(リードデータ)セット
	CCLinkBitInf.bit_rd[0] = cclink_rd.mr_y1;
	CCLinkBitInf.bit_rd[1] = (cclink_rd.mr_y2 & 0x7f);
	///return(OK)
	return OK;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名 	: コマンド処理2(送信データ収集)								
   ﾓｼﾞｭｰﾙ番号	: 1.1.2.3													
   機能 		: 送信データを通信管理処理が収集するまで待つ				
   呼出			: uchar command2 (void)										
   引数			: なし														
   返値			: 結果(0_正常終了, 0以外_異常)								
 ****************************************************************************/
uchar command2(void)
{
	///【受信フレーム格納可能時】
	switch (bufCCLinkCom.stat)
	{
		////【正常応答】
		case CCLINK_STAT_REPLY_OK:		
		////【異常応答】
		case CCLINK_STAT_REPLY_NG:		
			///// 送信フレーム set
//@ [-01] 2013-11-11 変更 (石坂）start
//@			smovf_b(bufCCLinkCom.tx_frame, cclink_wr.rm_buff, sizeof(cclink_wr.rm_buff));
			memcpy(cclink_wr.rm_buff, bufCCLinkCom.tx_frame, sizeof(cclink_wr.rm_buff));
//@ [-01] 2013-11-11 変更 (石坂）end

			/////【正常フレーム時】
			if (bufCCLinkCom.stat == CCLINK_STAT_REPLY_OK)	
			{
				cclink_wr.rm_x2 |= 0x80;	////// コマンド完了応答フラグを1にする X0F=1
				cmd_sts = TXDAT_MAKE;		////// 状態を送信データ作成完了にする
			}
			/////【異常フレーム時】	
			else							
			{
				cmd_sts = ERROR_MAKE;		////// 状態をエラー情報作成開始にする
			}
			
			///// CC-LINK通信バッファ(通信状態)をアイドルに戻す
			bufCCLinkCom.stat = CCLINK_STAT_IDLE;
			break;
	}
	///return(OK)
	return OK;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名 	: コマンド処理3(データ送信) 								
   ﾓｼﾞｭｰﾙ番号	: 1.1.2.4													
   機能 		: 送信データを送信する										
   呼出			: uchar command3 (void)										
   引数			: なし														
   返値			: 結果(0_正常終了, 0以外_異常)								
 ****************************************************************************/
uchar command3(void)
{
	uchar	err = OK;						///ローカルデータ：戻り値

//@ [-01] 2013-11-08 追加 (石坂）start
	mfp3_cnt.rdadr = A_TX_ENE;				/// 送信データ書込みイネーブル情報
	rd_mfp3();
	mfp3_map.tx_ene = mfp3_cnt.rddat;
//@ [-01] 2013-11-08 追加 (石坂）end

	///【送信イネーブルの時】
	if (mfp3_map.tx_ene == 0)				
	{
		err = data_write();					//// データ書込み <A.4>

//@ [-01] 2013-11-08 変更 (石坂）start
//@		INT_OFF; 			//割込み禁止
//@		MFP3.tx_w_end = 0x01;				// 送信許可
//@		INT_ON;				//割込み許可
		mfp3_cnt.wradr = A_TX_W_END;		//// 送信許可
		mfp3_cnt.wrdat = 0x01;
		mfp3_map.tx_w_end = 0x01;
		wr_mfp3();
//@ [-01] 2013-11-08 変更 (石坂）end

		////【書込みエラー時】
		if (err != OK)						
		{
			/////return(err)
			return err;						///// 異常終了
		}

		cmd_sts = COMMAND_WAIT;				//// 状態をコマンド待ちにする
	}
	///return(err)
	return err;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名 	: エラー交信1処理(エラー情報作成) 							
   ﾓｼﾞｭｰﾙ番号	: 1.1.2.5													
   機能 		: エラー送信データを作成する								
   呼出			: uchar err_contact1(void)									
   引数			: なし														
   返値			: 結果(0_正常終了, 0以外_異常)								
 ****************************************************************************/
uchar err_contact1(void)
{
	uchar	err = OK;						///ローカルデータ：戻り値

	cclink_wr.rm_x4 &= 0xf7;				/// リモートREADYを通常交信停止にする X1B=0
	cclink_wr.rm_x4 |= 0x04;				/// エラー状態フラグをエラー発生にする X1A=1
	///【コマンド実行要求フラグ確認】
	if ((cclink_rd.mr_y2 & 0x80) != 0)		
	{
		cclink_wr.rm_x2 |= 0x80;			//// コマンド完了応答に１を設定 X0F=1
	}
	cmd_sts = ERROR_END;					/// 状態をエラー送信データ作成完了にする
	///return(err)
	return err;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名 	: エラー交信2処理(エラー情報送信) 							
   ﾓｼﾞｭｰﾙ番号	: 1.1.2.6													
   機能 		: エラー送信データを送信する								
   呼出			: uchar err_contact2(void)									
   引数			: なし														
   返値			: 結果(0_正常終了, 0以外_異常)								
 ****************************************************************************/
uchar err_contact2(void)
{
	uchar	err = OK;					///ローカルデータ：戻り値

//@ [-01] 2013-11-08 追加 (石坂）start
	mfp3_cnt.rdadr = A_TX_ENE;			/// 送信データ書込みイネーブル情報
	rd_mfp3();
	mfp3_map.tx_ene = mfp3_cnt.rddat;
//@ [-01] 2013-11-08 追加 (石坂）end

	///【送信イネーブルの時】
	if (mfp3_map.tx_ene == 0)			
	{
		err = data_write();				//// データ書込み <A.4>

//@ [-01] 2013-11-08 変更 (石坂）start
//@		INT_OFF; 			//割込み禁止
//@		MFP3.tx_w_end = 0x01;			// 送信許可
//@		INT_ON;				//割込み許可
		mfp3_cnt.wradr = A_TX_W_END;	//// 送信許可
		mfp3_cnt.wrdat = 0x01;
		mfp3_map.tx_w_end = 0x01;
		wr_mfp3();
//@ [-01] 2013-11-08 変更 (石坂）end

		////【書込みエラー時】
		if(err != OK)				
		{
			/////return(err)
			return err;					///// 異常終了
		}

		cmd_sts = RESET_WAIT;			//// 状態をリセット要求待ちにする
	}
	///return(err)
	return err;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名 	: エラー交信3処理(エラーリセット情報作成) 					
   ﾓｼﾞｭｰﾙ番号	: 1.1.2.7													
   機能 		: エラーリセット情報を作成する								
   呼出			: uchar err_contact3(void)									
   引数			: なし														
   返値			: 結果(0_正常終了, 0以外_異常)								
 ****************************************************************************/
uchar err_contact3(void)
{
	uchar	err = OK;						///ローカルデータ：戻り値

//@ [-01] 2013-11-08 追加 (石坂）start
	mfp3_cnt.rdadr = A_RX_CHG;				/// 受信データ交信有無情報
	rd_mfp3();
	mfp3_map.rx_chg = mfp3_cnt.rddat;
//@ [-01] 2013-11-08 追加 (石坂）end

	///【更新データ確認】
	if (mfp3_map.rx_chg == 0x01)			
	{
//@ [-01] 2013-11-08 変更 (石坂）start
//@		INT_OFF; 			//割込み禁止
//@		MFP3.rx_r_req = 0x01; 				// 読出し開始
//@		INT_ON;				//割込み許可
		mfp3_cnt.wradr = A_RX_R_REQ;		//// 読出し開始
		mfp3_cnt.wrdat = 0x01;
		mfp3_map.rx_r_req = 0x01;
		wr_mfp3();
//@ [-01] 2013-11-08 変更 (石坂）end

		//// CC-LINK ASIC 受信バッファ読込み処理 <A.5>
//@ [-01] 2013-11-11 変更 (石坂）start
//@		err = MFP3_mem_access(&CCLinkReadTbl[RD_TBL_POS_Y18_Y1F]);
		err = MFP3_read_access(&CCLinkReadTbl[RD_TBL_POS_Y18_Y1F]);
//@ [-01] 2013-11-11 変更 (石坂）end

//@ [-01] 2013-11-08 変更 (石坂）start
//@		INT_OFF; 			//割込み禁止
//@		MFP3.rx_r_req = 0x00; 				// 読出し終了
//@		INT_ON;				//割込み許可
		mfp3_cnt.wradr = A_RX_R_REQ;		//// 読出し終了
		mfp3_cnt.wrdat = 0x00;
		mfp3_map.rx_r_req = 0x00;
		wr_mfp3();
//@ [-01] 2013-11-08 変更 (石坂）end

		////【読込みエラー時】
		if(err != OK)						
		{
			/////return(err)
			return err;						///// 異常終了
		}
		////【エラーリセット要求フラグ確認】
 		if ((cclink_rd.mr_y4 & 0x04) != 0)	
		{
			/////【エラー状態フラグ確認】
	 		if ((cclink_wr.rm_x4 & 0x04) == 0)	
			{
				//////return(err)
				return err;						////// 異常終了
			}
//@ [-01] 2013-11-11 変更 (石坂）start
//@			sstr_b(0x00, (uchar*)&cclink_wr.rm_buff, sizeof(cclink_wr.rm_buff));	// エラーﾒｯｾｰｼﾞ作成
			memset((uchar*)&cclink_wr.rm_buff, 0x00, sizeof(cclink_wr.rm_buff));	///// エラーﾒｯｾｰｼﾞ作成
//@ [-01] 2013-11-11 変更 (石坂）end
			cclink_wr.rm_x4 &= 0xfb;		///// エラー状態フラグを0にする X1A=0
			cmd_sts = RESET_END;			///// 状態をリセット送信データ作成完了にする
		}
		////【その他】
		else
		{
			/////【エラー状態フラグ確認】
	 		if ((cclink_wr.rm_x4 & 0x04) == 0)	
			{
//@ [-01] 2013-11-11 変更 (石坂）start
//@				sstr_b(0x00, (uchar*)&cclink_wr.rm_buff[0], sizeof(cclink_wr.rm_buff));	// エラーﾒｯｾｰｼﾞ作成
				memset((uchar*)&cclink_wr.rm_buff[0], 0x00, sizeof(cclink_wr.rm_buff));	////// エラーﾒｯｾｰｼﾞ作成
//@ [-01] 2013-11-11 変更 (石坂）end
				cclink_wr.rm_x4 |= 0x08;		////// リモートREADYを通常更新開始にする X1B=1
				cmd_sts = RESET_END;			////// 状態をリセット送信データ作成完了にする
			}
		}
	}
	///return(err)
	return err;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名 	: エラー交信4処理(エラーリセット情報送信)					
   ﾓｼﾞｭｰﾙ番号	: 1.1.2.8													
   機能 		: エラーリセット情報を送信する								
   呼出			: uchar err_contact4(void)									
   引数			: なし														
   返値			: 結果(0_正常終了, 0以外_異常)								
 ****************************************************************************/
uchar err_contact4(void)
{
	uchar	err = OK;					///ローカルデータ：戻り値

//@ [-01] 2013-11-08 追加 (石坂）start
	mfp3_cnt.rdadr = A_TX_ENE;			/// 送信データ書込みイネーブル情報
	rd_mfp3();
	mfp3_map.tx_ene = mfp3_cnt.rddat;
//@ [-01] 2013-11-08 追加 (石坂）end

	///【送信イネーブルの時】
	if (mfp3_map.tx_ene == 0)			
	{
		err = data_write();					//// データ書込み <A.4>

//@ [-01] 2013-11-08 変更 (石坂）start
//@		INT_OFF; 			//割込み禁止
//@		MFP3.tx_w_end = 0x01;				// 送信許可
//@		INT_ON;				//割込み許可
		mfp3_cnt.wradr = A_TX_W_END;		//// 送信許可
		mfp3_cnt.wrdat = 0x01;
		mfp3_map.tx_w_end = 0x01;
		wr_mfp3();
//@ [-01] 2013-11-08 変更 (石坂）end

		////【書込みエラー時】
		if(err != OK)						
		{
			/////return(err)
			return err;						///// 異常終了
		}
		////【リモートREADY ON時 X1B=1】
		if ((cclink_wr.rm_x4 & 0x08) != 0)					
		{
			cmd_sts = COMMAND_WAIT;				///// 状態をコマンド待ちにする
		}
		////【その他】
		else
		{
			cmd_sts = RESET_WAIT;				///// エラーリセット要求待ちにする
		}
	}
	///return(err)
	return err;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名 	: CC-LINK通信イニシャル										
   ﾓｼﾞｭｰﾙ番号	: 1.2														
   機能 		: リセットスタート時に実行され、CC-LINK通信プログラムの初期化を行う。
   呼出			: void ini_cclink(void)										
   引数			: なし														
   返値			: なし														
 ****************************************************************************/
void ini_cclink(void)
{
//@ [-01] 2013-11-11削除 (石坂）start
//@	prcr = 0x03;	/* プロテクトレジスタ(b1,b0)←書込み許可*/
//@	pm0 = 0x40;		/* プロセッサモードレジスタ０ 		  	*/
//@	pm0 = 0x41;		/* プロセッサモードレジスタ０ 		  	*/
//@					/* メモリ拡張モード			  		  	*/
//@					/* セパレートバス			  		  	*/
//@					/* P40-P43:ポート機能		  		  	*/
//@	pm1 = 0x8C;		/* プロセッサモードレジスタ１ 		  	*/
//@					/* ウェイトあり				  		  	*/
//@	prcr = 0x00;	/* プロテクトレジスタ(b1,b0)←書込み禁止*/
//@	csr = 0x04;		/* チップセレクト制御レジスタ 		  	*/
//@					/* ＣＳ２のみ許可、ウェイトあり		  	*/
//@	cse = 0x10;		/* チップセレクト拡張制御レジスタ 		*/
//@					/* CS2を2ウェイト						*/
//@ [-01] 2013-11-11 削除 (石坂）end

//@ [-01] 2013-11-11 変更 (石坂）start
//@	sstr_b(0x00, (uchar*)&cclink_rx, sizeof(cclink_rx));			// CC-LINK受信データ
//@	sstr_b(0x00, (uchar*)&bnet_chg, sizeof(bnet_chg));				// B/NET変換データ
//@	sstr_b(0x00, (uchar*)&bufCCLinkCom, sizeof(bufCCLinkCom));		// CC-LINK通信バッファ
//@	sstr_b(0x00, (uchar*)&CCLinkBitInf, sizeof(CCLinkBitInf));		// CC-LINKビット情報
	memset((uchar*)&cclink_rx, 0x00, sizeof(cclink_rx));			/// CC-LINK受信データ
	memset((uchar*)&bnet_chg, 0x00, sizeof(bnet_chg));				/// B/NET変換データ
	memset((uchar*)&bufCCLinkCom, 0x00, sizeof(bufCCLinkCom));		/// CC-LINK通信バッファ
	memset((uchar*)&CCLinkBitInf, 0x00, sizeof(CCLinkBitInf));		/// CC-LINKビット情報
//@ [-01] 2013-11-11 変更 (石坂）end
	asic_reset_end = OFF;											/// 初回ASICリセット完了フラグ
//@ [-01] 2013-11-11 変更 (石坂）start
//@	sstr_b(0x00, (uchar*)&AsicStat, sizeof(AsicStat));				// 伝送ASIC状態
//@	sstr_b(0x00, (uchar*)&cclink_rd, sizeof(cclink_rd));			// CC-LINKリードデータ
//@	sstr_b(0x00, (uchar*)&cclink_wr, sizeof(cclink_wr));			// CC-LINKライトデータ
	memset((uchar*)&AsicStat, 0x00, sizeof(AsicStat));				/// 伝送ASIC状態
	memset((uchar*)&cclink_rd, 0x00, sizeof(cclink_rd));			/// CC-LINKリードデータ
	memset((uchar*)&cclink_wr, 0x00, sizeof(cclink_wr));			/// CC-LINKライトデータ
//@ [-01] 2013-11-11 変更 (石坂）end
	cmd_sts = COMMAND_WAIT;											/// 状態
	trans_f = OFF;													/// 初回交信完了フラグ

	rx_data_rng_chk = RX_RNG_CHK_OK;								/// 受信電文範囲チェック状態

	/// 外部参照データ(bnet.c内)の初期化
//@ [-01] 2013-11-11 変更 (石坂）start
//@	sstr_b(0x00, (uchar*)&normal_proc_data, sizeof(normal_proc_data));	// 通常処理データ
//@	sstr_b(0x00, (uchar*)&bnet_rx, sizeof(bnet_rx));	// B/NET受信データ 
	memset((uchar*)&normal_proc_data, 0x00, sizeof(normal_proc_data));	/// 通常処理データ
	memset((uchar*)&bnet_rx, 0x00, sizeof(bnet_rx));	/// B/NET受信データ 
//@ [-01] 2013-11-11 変更 (石坂）end
	bnet_rx.reply = ON;				///	応答有無を常に応答ありとする

	error = ENUM_NOERR;											/// エラーデータ 

	gmonitorallch[ENM_MON_ALL_RATCH1] = DEF_MON_ALL_RATCH_DEF1;	/// 全チャンネルモニタ対象チャンネル 
	gmonitorallch[ENM_MON_ALL_RATCH2] = DEF_MON_ALL_RATCH_DEF2;
	gmonitorallch[ENM_MON_ALL_RATCH3] = DEF_MON_ALL_RATCH_DEF3;
	gmonitorallch[ENM_MON_ALL_RATCH4] = DEF_MON_ALL_RATCH_DEF4;

	gbnet_sw_version[ENUM_BNETSWVER_H] = 0x00;	/// B/NET カウンタモニタ S/Wバージョン
	gbnet_sw_version[ENUM_BNETSWVER_M] = 0x00;
	gbnet_sw_version[ENUM_BNETSWVER_L] = fw_version;

	gbnet_amamon_0data_tbl[0] = bnet_amamon_0data_tbl[0];
	gbnet_amamon_0data_tbl[1] = bnet_amamon_0data_tbl[1];
	gbnet_amamon_0data_tbl[2] = bnet_amamon_0data_tbl[2];
	gbnet_amamon_0data_tbl[3] = bnet_amamon_0data_tbl[3];

	/// システム情報(マスタ種別)はMDUを初期設定値とする
	/// (理由)
	///  起動後、内部通信全受信前の1分経過判定のエラー時にASICリセットを
	///  行うため。
	sysinf.mas_type = ENUM_MDU;

	cclink_asic_reset(KEEP);										/// 伝送ASICリセット(リセット保持)<A.2>
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: エラーリプライフレーム作成								
   ﾓｼﾞｭｰﾙ番号	: A.1														
   機能 		: CC-LINKエラーフレームを作成する							
   呼出			: void make_reply_err(uchar err_code)						
   引数			: err_code  エラーコード									
  				  		(機種間標準コマンドに対するエラーコードを指定する)	
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void make_reply_err(
uchar err_code							//エラーコード
)
{
	uchar		err_code_old;			/// ローカルデータ：旧コマンドでのエラーコード
	uchar		lp_cnt;					/// ローカルデータ：ループカウンタ
	
	/// 仕様変更により、機種間標準コマンド(元々存在)、旧コマンド双方の
	/// エラーリプライフレームが混在することとなった。
	/// 本関数の使用箇所は以前のままとし、旧コマンドに対するエラーリプライも
	/// 対応できるように、本関数内で機種間標準コマンドと旧コマンドに応じた
	/// エラーリプライフォーマットを選択する。
	/// なお、旧コマンドのエラーコードはB/NETのエラーコードと同一のため、
	/// 変換用テーブルとして、既存のB/NETエラーコード→CC-Linkエラーコード変換テーブル
	/// (ErrChgTbl)が使用可能。
	
	///【機種間標準コマンド＝データモニタ または ＝データセット または ＝時計データセット】
	if ((cclink_rx.cmd == CCLINK_CMD_DATA_MON)		
	 || (cclink_rx.cmd == CCLINK_CMD_DATA_SET)		
	 || (cclink_rx.cmd == CCLINK_CMD_TIME_SET))		
	{
		//------------------------------------------------------------
		// 機種間標準コマンド受信時のエラーリプライ
		//------------------------------------------------------------
		make_reply_err_std(err_code);
	}
	///【その他】
	else
	{
		//------------------------------------------------------------
		// 旧コマンド受信時または未定義コマンド受信時のエラーリプライ
		//------------------------------------------------------------
		err_code_old = REPLY_ERR_NON_SUPPORT;		//// 旧コマンドでのエラーコード初期値を未定義コマンドとする。
													//// 以下でエラーコードが決定されないケースでは未定義コマンドのエラーリプライとなる。
													//// (運用上はそのようなケースはない)
		
		////機種間標準コマンドのエラーコードに該当する旧コマンドのエラーコードを決定
		////Loop 1 start
		for (lp_cnt = 0; lp_cnt < ERR_CHG_TOTAL; lp_cnt++)
		{
			/////【引数のエラーコードとテーブルに一致あり】
			if (ErrChgTbl[lp_cnt][1] == err_code)		
			{
				////// 旧コマンドのエラーコード決定
				err_code_old = ErrChgTbl[lp_cnt][0];
				
				break;
			}
		////Loop 1 end
		}
		
		//// 旧コマンドのフォーマットでエラーリプライフレームを作成
		make_reply_err_old(err_code_old);
	}
	/// CC-LINK通信バッファ(通信状態)に異常応答セット
	bufCCLinkCom.stat = CCLINK_STAT_REPLY_NG;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: エラーリプライフレーム作成(機種間標準コマンド)			
   ﾓｼﾞｭｰﾙ番号	: A.1.1														
   機能 		: CC-LINKエラーフレーム(機種間標準コマンド用)を作成する		
   呼出			: void make_reply_err_std(uchar err_code)					
   引数			: err_code  エラーコード(機種間標準コマンド用)				
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void make_reply_err_std(
uchar err_code												//エラーコード
)
{
	///【1,2バイト目は時計データセットとそれ以外で設定が異なる】
	if (cclink_rx.cmd == CCLINK_CMD_TIME_SET)
	{
		//// 時計データセットの場合
		bufCCLinkCom.tx_frame[0] = cclink_rx.cmd;			//// 1バイト目：コマンド [D1]によりb7～b4(ユニット番号)は0000b固定となる
		bufCCLinkCom.tx_frame[1] = 0x00;					//// 2バイト目：00h
	}
	///【その他】
	else
	{
		//// 時計データセット以外
		bufCCLinkCom.tx_frame[0] = cclink_rx.gp;			//// 1バイト目：グループ番号
		bufCCLinkCom.tx_frame[1] = cclink_rx.ch;			//// 2バイト目：チャンネル番号
	}
	
	bufCCLinkCom.tx_frame[4] = err_code;					/// エラーコード
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: エラーリプライフレーム作成(旧コマンド)					
   ﾓｼﾞｭｰﾙ番号	: A.1.2														
   機能 		: CC-LINKエラーフレーム(旧コマンド用)を作成する				
   呼出			: void make_reply_err_old(uchar err_code)					
   引数			: err_code  エラーコード									
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void make_reply_err_old(
uchar err_code												//エラーコード
)
{
	bufCCLinkCom.tx_frame[0] = err_code;					/// エラーコード
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名 	: 伝送ASICリセット											
   ﾓｼﾞｭｰﾙ番号	: A.2														
   機能 		: CC-LINK伝送ASICをリセットする								
   呼出			: void cclink_asic_reset(uchar x)							
   引数			: 処理後リセット状態 0_リセット保持 1_リセット解除			
   返値			: なし														
 ****************************************************************************/
void cclink_asic_reset(
uchar x										//処理後リセット状態
)
{

//@ [-01] 2013-11-11 変更 (石坂）start
//@	SIG_ASIC_RESET = HIGH;					// 伝送ASICリセット(P16←1)
	P5OUT |= SIG_ASIC_RESET;				/// 伝送ASICリセット(P5.4←1)
//@ [-01] 2013-11-11 変更 (石坂）end

//@ [-70] 2014-09-30 変更 (吉井）start
//@	///Loop 1 start
//@	for (t = 0; t < WAIT_ASIC_RESET; t++)	/// 3.3ms間ウェイト
//@	{
//@	///Loop 1 end
//@	}
	SWTIMER_x10US(WAIT_ASIC_RESET);
//@ [-70] 2014-09-30 変更 (吉井）end

	///【処理後リセット状態が解除されている時】
	if (x == RELEASE)
	{
//@ [-01] 2013-11-11 変更 (石坂）start
//@		SIG_ASIC_RESET = LOW;					// 伝送ASICリセット(P16←0)
		P5OUT &= (uchar)(~SIG_ASIC_RESET);		//// 伝送ASICリセット(P5.4←0)
//@ [-01] 2013-11-11 変更 (石坂）end
		AsicStat.status = CC_ASIC_START_WAIT;	//// 伝送ASIC状態←起動待ち
	}
	///【その他】
	else
	{
		AsicStat.status = CC_ASIC_RESET;		//// 伝送ASIC状態←リセット中
	}

	AsicStat.resetReq = OFF;			 	/// 伝送ASICリセット要求←要求なし
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名 	: タイムオーバー時間変更処理								
   ﾓｼﾞｭｰﾙ番号	: A.3														
   機能 		: タイムオーバー時間を変更する								
   呼出			: void time_over(uchar offset)								
   引数			: 設定状態 0_初期 1_初期でない								
   返値			: なし														
 ****************************************************************************/
void time_over(
uchar offset							//設定状態
)
{
	uchar	work;						///ローカルデータ：占有局数情報
	uchar	t_data;						///ローカルデータ：タイムデータ
	uchar	w_data;						///ローカルデータ：ワークデータ

//@ [-01] 2013-11-08 追加 (石坂）start
	mfp3_cnt.rdadr = A_BPRSW;			/// ボーレートSW情報ﾘｰﾄﾞ
	rd_mfp3();
	mfp3_map.bprsw = mfp3_cnt.rddat;
//@ [-01] 2013-11-08 追加 (石坂）end

	work = mfp3_map.bprsw;				/// ボーレートSW情報ﾘｰﾄﾞ
	work &= 0x0f;
	///【workが156K～10M 以外(4以上)の時】
	if (work > (CC_LINK_BPS_10M - 1))	
	{
		work = CC_LINK_BPS_156K - 1;	//// 範囲外は 156K
	}
										/// タイムオーバー時間 set
	t_data = time_ovr_table[offset][work];
	///【設定状態が1の時】
	if (offset == SETRUN)
	{
		//// TIM3を0にしたﾃﾞｰﾀ値作成
		w_data = t_data & 0x7f;

//@ [-01] 2013-11-08 変更 (石坂）start
//@		INT_OFF; 			//割込み禁止
//@		MFP3.r_reset = w_data;	// TIM3 = 0
//@		MFP3.r_reset = t_data;	// TIM3 = 1
//@		MFP3.r_reset = w_data;	// TIM3 = 0
//@		INT_ON;				//割込み許可
		mfp3_cnt.wradr = A_R_RESET;		//// リモートリセット許可/タイムオーバー設定
		mfp3_cnt.wrdat = w_data;		//// TIM3 = 0
		mfp3_map.r_reset = w_data;
		wr_mfp3();

		mfp3_cnt.wradr = A_R_RESET;		//// リモートリセット許可/タイムオーバー設定
		mfp3_cnt.wrdat = t_data;		//// TIM3 = 1
		mfp3_map.r_reset = t_data;
		wr_mfp3();

		mfp3_cnt.wradr = A_R_RESET;		//// リモートリセット許可/タイムオーバー設定
		mfp3_cnt.wrdat = w_data;		//// TIM3 = 0
		mfp3_map.r_reset = w_data;
		wr_mfp3();
//@ [-01] 2013-11-08 変更 (石坂）end
	}
	///【その他】
	else
	{
//@ [-01] 2013-11-08 変更 (石坂）start
//@		INT_OFF; 			//割込み禁止
//@		MFP3.r_reset = t_data;
//@		INT_ON;				//割込み許可
		mfp3_cnt.wradr = A_R_RESET;		//// リモートリセット許可/タイムオーバー設定
		mfp3_cnt.wrdat = t_data;		//// TIM3 = 1
		mfp3_map.r_reset = t_data;
		wr_mfp3();
//@ [-01] 2013-11-08 変更 (石坂）end
	}
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名 	: データ書込み処理											
   ﾓｼﾞｭｰﾙ番号	: A.4														
   機能 		: MFP3メモリへ書き込む										
   呼出			: uchar data_write (void)									
   引数			: なし														
   返値			: 結果(0_正常終了, 0以外_異常)								
 ****************************************************************************/
uchar data_write(void)
{
	uchar	err = OK;							//ローカルデータ：戻り値
	uchar	count;								//ローカルデータ：カウント
	///Loop 1 start
	for (count = 0; count < WRITE_NUM; count++)	// 送信データ書込み
	{									// CC-LINK ASIC 送信バッファ書込み処理 <A.5>
//@ [-01] 2013-11-11 変更 (石坂）start
//@		err = MFP3_mem_access(&CCLinkWriteTbl[count]);
		err = MFP3_write_access(&CCLinkWriteTbl[count]);
//@ [-01] 2013-11-11 変更 (石坂）end
		////【異常時】
		if (err != OK)			
		{
			break;
		}
	///Loop 1 end
	}
	///return(err)
	return err;
}

//@ [-01] 2013-11-11 削除 (石坂）start
//@/****************************************************************************
//@ * モジュール名 : MFP3メモリリード／ライト									*
//@ * ﾓｼﾞｭｰﾙ番号	: <A.5>														*
//@ * 機能 		: MFP3メモリのリードを行う(2度読み一致)						*
//@ *		 		: MFP3メモリのライトを行う(ライト/リードチェック)			*
//@ *	 			: 異常時はリトライ5回行う									*
//@ * 呼出			: uchar MFP3_mem_access(const CC_LINK_RD_WR_TBL *tbl)		*
//@ * 引数			: tbl CC-LINKリード/ライトテーブルのポインタ				*
//@ * 返値			: 結果(0:正常終了, 0以外:異常)								*
//@ ****************************************************************************/
//@uchar MFP3_mem_access(const CC_LINK_RD_WR_TBL *tbl)
//@{
//@	uchar	retry;
//@	uchar	len;
//@	uchar	*src;
//@	uchar	*des;
//@
//@	for (retry = 0; retry <= RETRY_CNT; retry++)	/* リトライ回数分行う */
//@	{
//@		src = tbl->src;								/* 格納元 */
//@		des = tbl->des;								/* 格納先 */
//@		
//@		for (len = 0; len < tbl->len; len++)		/* コピー数分行う */
//@		{
//@			INT_OFF; 			//割込み禁止
//@
//@			*des = *src;							/* 元データを先データにコピー */
//@
//@			INT_ON;				//割込み許可
//@
//@			src++;									/* 格納元アドレス更新 */
//@			des++;									/* 格納先アドレス更新 */
//@		}
//@													/* 元データと先データが一致 */
//@		if (memcmp(tbl->des, tbl->src, tbl->len) == OK)
//@		{
//@			return OK;							/* 正常終了 */
//@		}
//@	}
//@
//@	return NG;									/* 異常終了 */
//@}
//@ [-01] 2013-11-11 削除 (石坂）end

//@ [-01] 2013-11-11 追加 (石坂）start
/****************************************************************************
   ﾓｼﾞｭｰﾙ名 	: MFP3リード												
   ﾓｼﾞｭｰﾙ番号	: A.5														
   機能 		: MFP3のリードを行う(2度読み一致)	異常時はリトライ5回行う
   呼出			: uchar MFP3_read_access(const CC_LINK_RD_TBL *tbl)			
   引数			: tbl CC-LINKリードテーブルのポインタ						
   返値			: 結果(0_正常終了, 0以外_異常)								
 ****************************************************************************/
uchar MFP3_read_access(
const CC_LINK_RD_TBL *tbl									//リードテーブルのポインタ
)
{
	uchar	retry;									///ローカルデータ：リトライ
	uchar	len;									///ローカルデータ：データ長
	uchar	src;									///ローカルデータ：格納元(MFP3)
	uchar	*des;									///ローカルデータ：格納先(内部RAM)のポインタ
	uchar	cmpwork[8];								///ローカルデータ： 二度読み一致比較用ワーク

	///Loop 1 start
	for (retry = 0; retry <= RETRY_CNT; retry++)	/// リトライ回数分行う
	{
		src = tbl->src;										//// 格納元(MFP3)
		des = tbl->des;										//// 格納先(内部RAM)
		////Loop 2 start
		for (len = 0; len < tbl->len; len++)				//// コピー数分行う
		{
			mfp3_cnt.rdadr = src;
			rd_mfp3();
			*des = mfp3_cnt.rddat;							///// １回目リード値格納
			rd_mfp3();
			cmpwork[len] = mfp3_cnt.rddat;					///// ２回目リード値格納

			src++;											///// 格納元アドレス更新
			des++;											///// 格納先アドレス更新
		////Loop 2 end
		}
		////【１回目リード値と２回目リード値が一致】
		if (memcmp(tbl->des, cmpwork, tbl->len) == OK)		
		{
			/////return(OK)
			return OK;										///// 正常終了
		}
	///Loop 1 end
	}
	///return(NG)
	return NG;										/// 異常終了
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名 	: MFP3ライト												
   ﾓｼﾞｭｰﾙ番号	: A.5-1														
   機能 		: MFP3のライトを行う(ライト/リードチェック)	異常時はリトライ5回行う
   呼出			: uchar MFP3_write_access(const CC_LINK_WR_TBL *tbl)		
   引数			: tbl CC-LINKライトテーブルのポインタ						
   返値			: 結果(0_正常終了, 0以外_異常)								
 ****************************************************************************/
uchar MFP3_write_access(
const CC_LINK_WR_TBL *tbl							//CC-LINKライトテーブルのポインタ
)
{
	uchar	retry;									///ローカルデータ：リトライ
	uchar	len;									///ローカルデータ：データ長
	uchar	*src;									///ローカルデータ：格納元(MFP3)のポインタ
	uchar	des;									///ローカルデータ：格納先(内部RAM)
	uchar	cmpwork[8];								///ローカルデータ： 二度読み一致比較用ワーク
	///Loop 1 start
	for (retry = 0; retry <= RETRY_CNT; retry++)	// リトライ回数分行う
	{
		src = tbl->src;										//// 格納元(内部RAM)
		des = tbl->des;										//// 格納先(MFP3)
		////Loop 2 start
		for (len = 0; len < tbl->len; len++)				//// コピー数分行う
		{
			mfp3_cnt.wradr = des;							///// 書込み
			mfp3_cnt.wrdat = *src;
			wr_mfp3();

			mfp3_cnt.rdadr = des;							///// 読出し
			rd_mfp3();
			cmpwork[len] = mfp3_cnt.rddat;

			src++;											///// 格納元アドレス更新
			des++;											///// 格納先アドレス更新
		////Loop 2 end
		}
		////【 書込み値と読出し値が一致】
		if (memcmp(tbl->src, cmpwork, tbl->len) == OK)		
		{
			/////return(OK)
			return OK;										///// 正常終了
		}
	///Loop 1 end
	}
	///return(NG)
	return NG;										/// 異常終了
}
//@ [-01] 2013-11-11 追加 (石坂）end

/****************************************************************************
   ﾓｼﾞｭｰﾙ名 	: アナログモニタチャンネルチェック							
   ﾓｼﾞｭｰﾙ番号	: A.6														
   機能 		: 全チャンネルモニタ、任意一括モニタ用のチャンネルチェック処理
   呼出			: uchar analog_mon_ch_check(uchar ch)						
   引数			: ch チェックするチャンネル									
   返値			: 結果(OK_正常, NG_異常)									
 ****************************************************************************/
uchar analog_mon_ch_check(
uchar ch									//チェックするチャンネル
)
{
	const	CCLINK_CHECK_TBL	*tbl;		/// ローカルデータ：CC-LINK解析テーブルのポインタ
			uchar				ret;		/// ローカルデータ：戻り値
	
	ret = OK;
	
	///【チャンネル指定00hは有効とする】
	if (ch == 0x00)
	{
		//// 無処理(ret = OK)
	}
	///【その他】
	else
	{
		//// 受信電文解析・リプライ電文作成テーブルに定義されている
		//// チャンネルで、B/NET変換処理実行回数が1回のものが有効チャンネル
		tbl = (const CCLINK_CHECK_TBL*)&cclink_old_anamon_check_tbl[0];
		////Loop 1 start
		for (;;)
		{
			/////【テーブル終端チェック(チャンネルで判定)】
			if (tbl->ch == CCLINK_TBL_END)
			{
				ret = NG;
				break;
			}
			/////【チャンネル番号一致 かつ BNET変換処理実行回数＝1】
			if ((ch == tbl->ch)		
			 && (tbl->bnet_cnt == 1))		
			{
				////// 正常なのでループを抜ける(ret = OK)
				break;
			}
			///// CC-LINK解析テーブルのポインタを更新する
			tbl++;
		////Loop 1 end
		}
	}
	///return(ret)
	return ret;
}

//@ [-01] 2013-11-08 追加 (石坂）start
/****************************************************************************
   ﾓｼﾞｭｰﾙ名 	: MFP3書込み処理											
   ﾓｼﾞｭｰﾙ番号	: A.7														
   機能 		: MFP3の指定のアドレスへ、データ１バイトを書込む。			
   呼出			: void wr_mfp3(void)										
   引数			: なし														
   返値			: なし														
 ****************************************************************************/
void wr_mfp3(void)
{
	P6OUT = mfp3_cnt.wradr;					/// 書込み対象アドレス出力
	P7OUT = mfp3_cnt.wrdat;					/// 書込みデータ出力
	P6DIR = 0xFF;							/// ポート(P6)方向レジスタを出力に設定
	P7DIR = 0xFF;							/// ポート(P7)方向レジスタを出力に設定
	P4OUT &= (uchar)(~DATA_IN);				/// DATA_IN(to asic)信号Low
//@ [-50] 2014-09-30 変更(吉井) start
//@	LIB_wait_1us();
	SWTIMER_1US;
//@ [-50] 2014-09-30 変更(吉井) end
	P5OUT &= (uchar)(~MFP3_CS);				/// CS:Low
	P5OUT &= (uchar)(~MFP3_WR);				/// WR:Low
//@ [-50] 2014-09-30 変更(吉井) start
//@	LIB_wait_1us();
	SWTIMER_1US;
//@ [-50] 2014-09-30 変更(吉井) end
	P5OUT |= MFP3_WR;						/// WR:High
//@ [-50] 2014-09-30 変更(吉井) start
//@	LIB_wait_1us();
	SWTIMER_1US;
//@ [-50] 2014-09-30 変更(吉井) end
	P5OUT |= MFP3_CS;						/// CS:High
	P4OUT |= DATA_IN;						/// DATA_IN(to asic):High
	P6OUT = 0;          					/// 書込み対象アドレス出力
	P7OUT = 0;			            		/// 書込みデータ出力
//@ [-50] 2014-09-30 変更(吉井) start
//@	LIB_wait_1us();
	SWTIMER_1US;
//@ [-50] 2014-09-30 変更(吉井) end
	P6DIR = 0x00;							/// ポート(P6)方向レジスタを入力に設定
	P7DIR = 0x00;							/// ポート(P7)方向レジスタを入力に設定
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名 	: MFP3読込み処理											
   ﾓｼﾞｭｰﾙ番号	: A.8														
   機能 		: MFP3の指定のアドレスから、データ１バイトを読出す。		
   呼出			: void rd_mfp3(void)										
   引数			: なし														
   返値			: なし														
 ****************************************************************************/
void rd_mfp3(void)
{
	P6OUT = mfp3_cnt.rdadr;					/// 読込み対象アドレスへ出力
	P6DIR = 0xFF;							/// ポート(P6)方向レジスタを出力に設定
	P7DIR = 0x00;							/// ポート(P7)方向レジスタを入力に設定
	P4OUT &= (uchar)(~DATA_OUT);			/// DATA_OUT(from asic)信号Low
//@ [-50] 2014-09-30 変更(吉井) start
//@	LIB_wait_1us();
	SWTIMER_1US;
//@ [-50] 2014-09-30 変更(吉井) end
	P5OUT &= (uchar)(~MFP3_CS);				/// CS:Low
	P5OUT &= (uchar)(~MFP3_RD);				/// RD:Low
//@ [-50] 2014-09-30 変更(吉井) start
//@	LIB_wait_1us();
	SWTIMER_1US;
//@ [-50] 2014-09-30 変更(吉井) end
	mfp3_cnt.rddat = P7IN;					/// ポート(P7)を読み出す
	P5OUT |= MFP3_RD;						/// RD:High
	P5OUT |= MFP3_CS;						/// CS:High
	P4OUT |= DATA_OUT;						/// DATA_OUT(from asic):High
	P6OUT = 0;					/// 読込み対象アドレスへ出力
//@ [-50] 2014-09-30 変更(吉井) start
//@	LIB_wait_1us();
	SWTIMER_1US;
//@ [-50] 2014-09-30 変更(吉井) end
	P6DIR = 0x00;							/// ポート(P6)の方向レジスタを入力に設定
}
//@ [-01] 2013-11-08 追加 (石坂）end

//@ [-50] 2014-10-15 追加(吉井) start
/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: CCLINKアドレス取得										
   ﾓｼﾞｭｰﾙ番号	: 1.3														
   機能 		: CCLINKアドレスを取得する									
   呼出			: uchar	get_cclink_address(uchar* p_address)									
   引数			: p_address：アドレス格納ポインタ							
   戻り値		: チェック結果(ON:アドレス有効,OFF:アドレス無効)						
   備考			: なし														
 ****************************************************************************/
uchar	get_cclink_address(uchar* p_address)
{
	/// 伝送ASIC状態 起動 または 起動待ち
	if ((AsicStat.status == CC_ASIC_START) ||	
				(AsicStat.status == CC_ASIC_START_WAIT))
	{
		mfp3_cnt.rdadr = A_K_SW_NO;			/// 局番SW情報
		rd_mfp3();
		mfp3_map.k_sw_no = mfp3_cnt.rddat;
		*p_address = mfp3_map.k_sw_no;
		return ON;
	}

	/// その他
	return OFF;
}
//@ [-50] 2014-10-15 追加(吉井) end
