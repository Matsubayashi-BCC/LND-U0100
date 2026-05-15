/****************************************************************
																
	機種名		：電子式遮断器用MDU「計測表示ユニット」部		
																
	ファイル名	：bnet.c										
	処理名		：Ｂ／ＮＥＴ伝送プログラム						
																
	作成日		：2013-12-05 石坂								
																
	改定[-]		：2014-09-01 吉井								
	改定[A]		：2014-12-25 吉井								
	改定[B]		：2015-02-12 壬生								
	改定[K]		：2018-06-26 三並								
																
****************************************************************/

/********************************************************************
	＜改定履歴＞													
	[-]：シス仕(LND-B1016)対応										
	[-01] CPU変更に伴う修正											
																	
	<システム仕様書変更による改定>									
	[A]：シス仕(LND-B1016-A)対応									
	[A001]	B/NET送信データの書込み時にウェイトを追加。				
		※B/NET IF仕様に基づき、バイト間に2クロックのウェイトを追加。
		流用元														
			CPUクロック16M＋CLK分周で設計されていたため、			
			処理速度低かつクロックの揺らぎがなく、					
			上記IF仕様が暗黙的に満たされていた。					
		開発品														
			CPUクロック24M＋CLK逓倍で設計されているため、			
			処理速度高かつクロックの揺らぎがあり、					
			上記IF仕様が満たされない場合がある。					
			（この時、B/NET ASICからNGDTが応答され、				
			結果的に送信失敗の現象になる。）						

	<システム仕様書変更による改定>									
	[B]：シス仕(LND-B1016-B)対応									
	[B001]：外部通信（B/NET、CC-Link）へ電力量(回生), 相順の追加	
																	
	<システム仕様書変更による改定>									
	[K]：シス仕(LND-B1016-J)対応、外仕(LND-E1017-K)対応				
	[K032]：B/NET 伝送の16 ビットモニタをメーカー判別コードに応じた	
			16ビットモニタの項目に変更する。		
	[K033]：B/NET 伝送の16 ビットセット/リセットをメーカー判別コード
			に応じた16 ビットセット/リセットの項目に変更する。		
	[K034]：B/NET 伝送の負荷電流の桁数をメーカー判別コードに応じた	
			桁数に変更する。										
	[K035]：B/NET 伝送の線間電圧の桁数をメーカー判別コードに応じた	
			桁数に変更する。										
	[K037]：B/NET 伝送のバイトモニタのリプライをメーカー判別コード	
			に応じたバイトモニタのリプライに変更する。				
																	
********************************************************************/

/********************************************************************
		インクルードファイル部										
********************************************************************/
#include	"bnet.h"

/********************************************************************
	マクロ宣言部（マジックナンバ）									
********************************************************************/
///	レジスタ 
//@[-01] 2014-09-01 吉井(変更) start
//@#define	DEF_RCVREQL					(p8_2)		// RCVREQL
//@#define	DEF_INTXIC					(int0ic)	// intxic	(x=0～2) 
//@#define	DEF_SXRIC					(s7ric)		// sxric	(x=0～7) 
//@#define	DEF_SXTIC					(s7tic)		// sxtic	(x=0～7) 
//@#define	DEF_UXC0					(u7c0)		// uxc0		(x=0～7) 
//@#define	DEF_UXC1					(u7c1)		// uxc1		(x=0～7) 
//@#define	DEF_UXMR					(u7mr)		// uxmr		(x=0～7) 
//@#define	DEF_UXBRG					(u7brg)		// uxbrg	(x=0～7) 
//@#define	DEF_UXBRG_VAL				(53)		// 16MHz/(2*(53+1)=148.148Kbps 
//@#define	DEF_UXRBL					(u7rbl)		// uxrbl	(x=0～7) 
//@#define	DEF_UXTB					(u7tb)		// uxtb		(x=0～7) 
//@#define	DEF_UXSMR					(u7smr)		// uxsmr	(x=0～7) 
//@#define	DEF_UXSMR2					(u7smr2)	// uxsmr2	(x=0～7) 
//@#define	DEF_UXSMR3					(u7smr3)	// uxsmr3	(x=0～7) 
//@#define	DEF_UXSMR4					(u7smr4)	// uxsmr4	(x=0～7) 
//@#define	DEF_DENSOULED				(p1_5)		// 伝送LED

#define		LED_TXRX_ON					(P4OUT &= ~BIT5)	// 伝送LED 点灯		(P4.5←L)
#define		LED_TXRX_OFF				(P4OUT |= BIT5)		// 伝送LED 消灯		(P4.5←H)
#define		BNET_RESET_ON				(P4OUT &= ~BIT4)	// BNET ASIC RESET	(P4.4←L)
#define		BNET_RESET_OFF				(P4OUT |= BIT4)		// BNET ASIC RESET	(P4.4←H)
#define		INT_RCVREQL_SET_EDGE		(P2IES |= BIT7)		// RCVREQL H→L edge
#define		INT_RCVREQL_ENABLE			(P2IE |= BIT7)		// RCVREQL Enable
#define		INT_RCVREQL_DISABLE			(P2IE &= ~BIT7)		// RCVREQL Disable

#define		INT_BNET_TX_ENABLE			(UCA2IE |= BIT1)	// BNET送信割込み Enable(UART2 Tx)
#define		INT_BNET_TX_DISABLE			(UCA2IE &= ~BIT1)	// BNET送信割込み Disable(UART2 Tx)
#define		INT_BNET_RX_ENABLE			(UCA2IE |= BIT0)	// BNET受信割込み Enable(UART2 Rx)
#define		INT_BNET_RX_DISABLE			(UCA2IE &= ~BIT0)	// BNET受信割込み Disable(UART2 Rx)
//@[A001] 2014-12-25 吉井(削除) start
//@関数化したため、マクロを削除
//@#define		BNET_TX_BUF					(UCA2TXBUF)
//@[A001] 2014-12-25 吉井(削除) end
#define		BNET_RX_BUF					(UCA2RXBUF)

#define		BRCLK						(24576000)			// DCOCLK=SMCLK=BRCLK=24.576MHz
#define		BAUDRATE_BNETDEV			(150000)			// 150kbps
//@[-01] 2014-09-01 吉井(変更) end

// タイマ
#define	RTC_CYC_TIMEOUT		((ushort)500)			// 時計タイムアウト
#define	MASK_WH_VARH_MAG	((ulong)0x00f00000)		// 電力量/無効電力量の上位4bit(倍率)をマスク
#define	MASK_WH_VARH_DATA	((ulong)0x000fffff)		// 電力量/無効電力量のデータ部をマスク
#define	WH_VARH_DATA_MAX	((ulong)999999)			// 電力量/無効電力量最大値

/********************************************************************
	モジュール間共通データ typedef 宣言								
********************************************************************/
typedef struct _TX_BUFFER {							// 送信バッファ
	uchar	tp;									// 送信ポインタ
	uchar	buf[BNET_LEN_MAX];					// 送信フレーム
} TX_BUFFER;

typedef struct _RX_BUFFER {							// 受信バッファ
	uchar	wp;									// ライトポインタ
	uchar	rp;									// リードポインタ
	uchar	kak;								// 格納数
	uchar	buf[BNET_RX_SIZE][BNET_LEN_MAX];	// 受信フレーム
} RX_BUFFER;

typedef struct _TX_RX_DENBUN {						// 送受信電文データ
	uchar	sa;									// 自己アドレスデータ
	uchar	da;									// 相手アドレスデータ
	uchar	cc;									// 制御コードデータ
	uchar	bc;									// 電文長コードデータ
	uchar	ope;								// オペレーションデータ
	uchar	d3;									// サブアドレス
	uchar	d4;									// コマンド（サブアドレス）
} TX_RX_DENBUN;

typedef struct _BNET_TX_PROC {						// 送信処理用データ
	uchar			tx_ctrl;					// 送信制御データ
	uchar			retry_hand_tout;			// リトライカウンタ(転送ハンドシェークタイムアウト)
	uchar			retry_status_tout;			// リトライカウンタ(ステータス受信タイムアウト)
	uchar			retry_hwea;					// リトライカウンタ(ハードウェアエラー)
	uchar			retry_busy;					// リトライカウンタ(バスビジィエラー)
	uchar			retry_nack;					// リトライカウンタ(ACK無しエラー)
	uchar			retry_ngdt;					// リトライカウンタ(送信データエラー)
	uchar			sts_tx_mode;				// ステータス送信モード
	uchar			rx_err_code;				// 受信エラーコード
	uchar			reply_umu;					// リプライ応答有無
	TX_RX_DENBUN	send_dat;					// 送信電文データ
} BNET_TX_PROC;

typedef struct _BNET_RX_PROC {						// 受信処理用データ
	uchar	rx_ctrl;							// 受信制御データ
	uchar	rx_byte;							// 受信バイト数
	uchar	rx_mode;							// 受信モード
	uchar	fcc_err_cnt;						// FCCエラーカウンタ
	uchar	fcc_dat;							// FCCデータ
	uchar	rx_order_cnt;						// 受信手順カウンタ
	uchar	flg_rx_req;							// 受信要求受付フラグ
	uchar	flg_rx_trsh;						// 受け捨てフラグ
} BNET_RX_PROC;

typedef struct _ADR_DATA {			// アドレスデータ
	int		num;				// アドレス数		
	uchar	adr[ADR_DATA_MAX];	// アドレス			
} ADR_DATA;

typedef union _CHG_DATA {			// 型変換用データ
	uchar	cdat[4];			// バイトデータ		
	uint	idat[2];			// ワードデータ		
	ulong	ldat;				// ロングデータ		
} CHG_DATA;

typedef	struct	_BASIC_STAT{	// 伝送ASIC状態(B/NET) 
	int		resetReq;		// リセット要求 
	int		status;			// 状態 
	int		adr;			// 自己アドレス 
	int		reserve;		// 予備 
} BASIC_STAT;
 
typedef	struct	_BUF_BNET_COM {						// B/NET通信バッファ 
	int		stat;								// 通信状態 
	int		result;								// 通信結果 
	uchar	tx_frame[BNET_LEN_MAX];				// 送信フレーム 
	uchar	rx_frame[BNET_LEN_MAX];				// 受信フレーム 
} BUF_BNET_COM;

typedef	struct	_BUF_BNET_RX {						// B/NET受信バッファ 
	int		wr_p;								// ライトポインタ 
	int		rd_p;								// リードポインタ 
	int		num;								// 格納数 
	uchar	frame[BNET_RX_SIZE][BNET_LEN_MAX];	// 受信フレーム 
} BUF_BNET_RX;

typedef struct _BERROR_STAT {						// エラー状態(B/NET) 
	int		ddef;								// アドレス二重定義エラー 
	int		hw;									// ハードウェア異常 
} BERROR_STAT;

typedef struct _CHG16_BUF_DATA {											// 16ビット変化通報用データ 
	ushort			flg;												// 送信結果(b0～b3：'0'送信済 '1'送信未) 
	ushort			kind;												// 種別 
	ushort			data;												// データ 
} CHG16_BUF_DATA;

#define		DEF_CHG16_BUF_DATA			(32)							//32

typedef struct _CHG16_BUF {												// １６ビット変化通報用バッファ 
	uchar			read;												// リードポインタ 
	uchar			write;												// ライトポインタ 
	uchar			num;												// データ数 
	uchar			padding;											// 予備 
//@	CHG16_BUF_DATA  data[DEF_CHG16_BUF_DATA][ADR_DATA_MAX];				// データ 
	CHG16_BUF_DATA  data[DEF_CHG16_BUF_DATA];							// データ 
} CHG16_BUF;

typedef struct _CHG16 {													// １６ビット変化
	ushort			msk01;												// １６ビット0→1変化通報マスク値 
	ushort			msk10;												// １６ビット1→0変化通報マスク値 
	ushort			setreset;											// １６ビットセットリセット情報（b0：警報リセット、b7：事故リセット） 
	ushort			chg16now;											// １６ビット変化通報用今回値 
	ushort			chg16bef;											// １６ビット変化通報用前回値 
	ushort			accinfnow;											// 事故発生情報今回値 
	ushort			accinfaft;											// 事故発生情報前回値 
	ushort			trip_flg;											// 事故発生有無情報ラッチデータ 
	CHG16_BUF		data;												// １６ビット変化通報用バッファ 
} CHG16;

typedef struct _OVERUPDOWN_BUF_DATA {										// 上下限値オーバ通報用データ 
	ushort				flg;											// 送信結果(b0～b3：'0'送信済 '1'送信未) 
	ushort				kind;											// 種別 
	ushort				rd;												// データ 
} OVERUPDOWN_BUF_DATA;

#define		DEF_OVERUPDOWN_BUF_DATA		(4)								//4

typedef struct _OVERUPDOWN {											// 上下限値オーバデータ
	uchar				mskup;											// 上限値通報マスク値 
	uchar				mskdown;										// 下限値通報マスク値 
	ushort				befdata;										// 前回値 
	uchar				read;											// リードポインタ 
	uchar				write;											// ライトポインタ 
	uchar				num;											// データ数 
	uchar				padding;										// 予備 
//@	OVERUPDOWN_BUF_DATA	data[DEF_OVERUPDOWN_BUF_DATA][ADR_DATA_MAX];	// データ 
	OVERUPDOWN_BUF_DATA	data[DEF_OVERUPDOWN_BUF_DATA];					// データ 
} OVERUPDOWN;

/********************************************************************
	モジュール間共通データ											
********************************************************************/
__no_init	static	TX_BUFFER			bufTxBuf;									// 送信バッファ 
__no_init	static	RX_BUFFER			bufRxBuf;									// 受信バッファ 
__no_init	static	BNET_TX_PROC		BnetTxProc;									// B/NET送信処理データ 
__no_init	static	BNET_RX_PROC		BnetRxProc;									// B/NET受信処理データ 
__no_init	static	uchar				IntSelect;									// 割込みセレクト 
__no_init	static	uchar				DblDat;										// アドレス二重定義エラーデータ 
__no_init	static	uchar				err_code;									// 受信エラーコード 
__no_init	static	uchar				b_issei;									// 一斉同報フラグ 
__no_init	static	uchar				b_rxpnt;									// 受信ポインタ 

__no_init			NORMAL_PROC_DATA	normal_proc_data;							// 通常処理データ 
__no_init	static	ADR_DATA			notice_adr;									// 通報先アドレスデータ 
__no_init	static	ADR_DATA			da_adr;										// 相手アドレスデータ 
__no_init	static	int					tx_err_1f;									// 1Fエラーリプライフラグ 
__no_init			BNET_RX				bnet_rx;									// B/NET受信データ 
__no_init	static	CHG_DATA			chg_data;									// 型変換用データ 

__no_init	static	BASIC_STAT			BasicStat;									// 伝送ASIC状態(B/NET) 
__no_init	static	BUF_BNET_COM		bufBnetCom;									// B/NET通信バッファ 
__no_init	static	BUF_BNET_RX			bufBnetRx;									// B/NET受信バッファ 
__no_init	static	BERROR_STAT			BerrorStat;									// エラー状態(B/NET) 

__no_init	static	CHG16				gchg16; 									// １６ビット変化通報用データ 
__no_init	static	OVERUPDOWN			goverupdown;								// 上下限値オーバ通報用データ 
__no_init			uchar				gmonitorallch[ENM_MON_ALL_RATCH_MAX];		// 全チャンネルモニタ対象チャンネル 
__no_init			uchar 				error;										// エラーデータ 

/***********************************************************************
	 以下変数はROMデータをテーブル化した際、WARNINNGになるので   
	 RAMデータを介してデータをテーブル化させるようにするため定義 
***********************************************************************/
		uchar				gbnet_sw_version[ENUM_BNETSWVER_MAX];		// B/NET カウンタモニタ S/Wバージョン
		uchar				gbnet_amamon_0data_tbl[4];

/********************************************************************
	外部関数宣言部	（プロトタイプ宣言）							
********************************************************************/
//@[B001] 2015-02-09 壬生(追加) start
extern uchar	check_master_format_mdu(void);										// フォーマット判定処理(MDUメイン)								<COM.MDU.4>
//@[B001] 2015-02-09 壬生(追加) end

/********************************************************************
	内部関数宣言部	（プロトタイプ宣言）							
********************************************************************/
		void	bnet(void);															// B/NET伝送メイン処理											<1.1>
static	void 	led_cntrol_com(void);												// 伝送LED制御処理												<1.1><1>
static	void	bnet_judge_of_hwerr(void);											// H/W異常判定処理												<1.1><2>

static	void 	bnet_trx_frm(void);													// B/NETフレーム送受信処理										<1.1.1> 
static	void	data_analysis(void);												// 受信データ解析												<1.1.1.1> 
static	void	bnet_transfer(void);												// B/NET送信処理												<1.1.1.2> 
static	void	double_address_definition(void);									// アドレス二重定義処理											<1.1.1.2.1> 
static	void	bnet_transfer_start(void);											// B/NET送信開始処理											<1.1.1.2.2> 
static	void	bnet_transfer_retry(int err);										// B/NET送信リトライ											<1.1.1.2.3> 
static	void	bnet_check_rcvreq(void);											// 受信要求チェック処理											<1.1.1.3> 

static	void 	manage(void);														// 通信管理プログラム											<1.1.2>
static	int 	analysis(uchar *frame);												// B/NET受信フレーム解析										<1.1.2.1>
static	int 	search_adr(uchar da);												// 相手アドレス検索												<1.1.2.1><1>
static	int 	set_notice_adr(uchar *frame);										// 通報先アドレス設定											<1.1.2.1.1>
static	int 	del_notice_adr(uchar *frame);										// 通報先アドレス取消											<1.1.2.1.2>
static	int 	mon_notice_adr(uchar *frame);										// 通報先アドレスモニタ											<1.1.2.1.3>
static	int		InPropertyMoni(uchar *frame);										// 属性モニタ													<1.1.2.1.4>
static	int 	InByteMoni(uchar *frame);											// バイトモニタ													<1.1.2.1.5>
		int 	In16bitMoni(uchar *frame);											// １６ビットモニタ												<1.1.2.1.6>
static	int 	InChangeMask(uchar *frame);											// １６ビット変化通報マスク										<1.1.2.1.7>
		int 	InSetReset(uchar *frame);											// １６ビットセット／リセット									<1.1.2.1.8>

		int 	InAnalogOut(uchar *frame);											// アナログ出力													<1.1.2.1.9> 
static	int		aSet_demd(uchar *frame,int *des,schar index);						// アナログ出力（デマンド時限）									<1.1.2.1.9><1>
static	int		aSet_i_epal(uchar *frame,int *des,schar index);						// アナログ出力（EPAL設定値）									<1.1.2.1.9><2>
static	int		aSet_analog_ch1(uchar *frame,int *des,schar index);					// アナログ出力（特性設定（アナログｃｈ設定値1））				<1.1.2.1.9><3>
static	int		aSet_analog_ch2(uchar *frame,int *des,schar index);					// アナログ出力（特性設定（アナログｃｈ設定値2））				<1.1.2.1.9><4>
static	int		aSet_alarm_type(uchar *frame,int *des,schar index);					// アナログ出力（警報リセット方式設定値）						<1.1.2.1.9><5>
static	int		aSet_phase(uchar *frame,int *des,schar index);						// アナログ出力（相線式）										<1.1.2.1.9><6>
static	int		aSet_set_phase(uchar *frame,int *des,schar index);					// アナログ出力（相切替設定値）									<1.1.2.1.9><7>
static	int		aSet_is(uchar *frame,int *des,schar index);							// アナログ出力（STDピックアップ電流設定値）					<1.1.2.1.9><9>
static	int		aSet_ts(uchar *frame,int *des,schar index);							// アナログ出力（STD動作時間）									<1.1.2.1.9><10>
static	int		aSet_ig(uchar *frame,int *des,schar index);							// アナログ出力（GFRピックアップ電流）							<1.1.2.1.9><11>
static	int		aSet_tg(uchar *frame,int *des,schar index);							// アナログ出力（GFR動作時間）									<1.1.2.1.9><12>
static	int		aSet_il(uchar *frame,int *des,schar index);							// アナログ出力（LTD時限設定電流）								<1.1.2.1.9><13>
static	int		aSet_tl(uchar *frame,int *des,schar index);							// アナログ出力（LTD動作時間）									<1.1.2.1.9><14>
static	int		aSet_al_sel(uchar *frame,int *des,schar index);						// アナログ出力（アラーム設定情報）								<1.1.2.1.9><15>
static	int		aSet_ide_al_pu_set(uchar *frame,int *des,schar index);				// アナログ出力（電流デマンド設定値）							<1.1.2.1.9><16>
static	int		aSet_t_ide(uchar *frame,int *des,schar index);						// アナログ出力（電流デマンド時限設定）							<1.1.2.1.9><17>
static	int		aSet_iub_al_pu_set(uchar *frame,int *des,schar index);				// アナログ出力（不平衡アラーム設定）							<1.1.2.1.9><18>
static	int		aSet_t_iub_al(uchar *frame,int *des,schar index);					// アナログ出力（不平衡アラーム動作時間）						<1.1.2.1.9><19>
static	int		aSet_i_lal_pu_set(uchar *frame,int *des,schar index);				// アナログ出力（欠相アラーム設定）								<1.1.2.1.9><20>
static	int		aSet_t_i_lal(uchar *frame,int *des,schar index);					// アナログ出力（欠相アラーム動作時間）							<1.1.2.1.9><21>
static	int		aSet_tal_pu_set(uchar *frame,int *des,schar index);					// アナログ出力（TALピックアップ温度）							<1.1.2.1.9><22>
static	int		aSet_t_tal(uchar *frame,int *des,schar index);						// アナログ出力（TAL動作時間）									<1.1.2.1.9><23>
static	int		aSet_ie_pal(uchar *frame,int *des,schar index);						// アナログ出力（EPAL感度電流）									<1.1.2.1.9><24>
static	int		aSet_te_pal(uchar *frame,int *des,schar index);						// アナログ出力（EPAL動作時間）									<1.1.2.1.9><25>
static	int		aSet_bnet(uchar *frame, int *des, schar index);						// アナログ出力 (B/NET接続有無設定値)							<1.1.2.1.9><26>
static	int		aSet_chk_alarm(uchar *frame, int *des, schar index);				// アナログ出力 (上下限監視要否設定値)							<1.1.2.1.9><27>

		int 	InAnalogMoni(uchar *frame);											// アナログモニタ												<1.1.2.1.10> 
static	int		aMon_ifault(uchar *frame,int *des,schar index);						// アナログモニタ（事故電流）									<1.1.2.1.10><1>
static	int		aMon_i_data1_mdu(uchar *frame,int *des,schar index);				// アナログモニタ（1相電流現在値 MDUのとき）					<1.1.2.1.10><2>
static	int		aMon_i_data1_nonmdu(uchar *frame,int *des,schar index);				// アナログモニタ（1相電流現在値 MDU以外のとき）				<1.1.2.1.10><3>
static	int		aMon_i_data2_mdu(uchar *frame,int *des,schar index);				// アナログモニタ（2相電流現在値 MDUのとき）					<1.1.2.1.10><4>
static	int		aMon_i_data2_nonmdu(uchar *frame,int *des,schar index);				// アナログモニタ（2相電流現在値 MDU以外のとき）				<1.1.2.1.10><5>
static	int		aMon_i_data3_mdu(uchar *frame,int *des,schar index);				// アナログモニタ（3相電流現在値 MDUのとき）					<1.1.2.1.10><6>
static	int		aMon_i_data3_nonmdu(uchar *frame,int *des,schar index);				// アナログモニタ（3相電流現在値 MDU以外のとき）				<1.1.2.1.10><7>
static	int		aMon_i_datan_mdu(uchar *frame,int *des,schar index);				// アナログモニタ（N相電流現在値 MDUのとき）					<1.1.2.1.10><8>
static	int		aMon_i_datan_nonmdu(uchar *frame,int *des,schar index);				// アナログモニタ（N相電流現在値 MDU以外のとき）				<1.1.2.1.10><9>
static	int		aMon_v_data12(uchar *frame,int *des,schar index);					// アナログモニタ（1-2相間電圧現在値 MDUのとき）				<1.1.2.1.10><10>
static	int		aMon_v_data23(uchar *frame,int *des,schar index);					// アナログモニタ（2-3相間電圧現在値 MDUのとき）				<1.1.2.1.10><11>
static	int		aMon_v_data31(uchar *frame,int *des,schar index);					// アナログモニタ（3-1相間電圧現在値 MDUのとき）				<1.1.2.1.10><12>
static	int		aMon_igdata(uchar *frame,int *des,schar index);						// アナログモニタ（漏洩電流現在値 MDUのとき）					<1.1.2.1.10><13>
static	int		aMon_igd_data(uchar *frame,int *des,schar index);					// アナログモニタ（漏洩電流デマンド現在値 MDUのとき）			<1.1.2.1.10><14>
static	int		aMon_igd_max(uchar *frame,int *des,schar index);					// アナログモニタ（漏洩電流デマンド最大値 MDUのとき）			<1.1.2.1.10><15>
static	int		aMon_igd_max_year(uchar *frame,int *des,schar index);				// アナログモニタ（漏洩電流デマンド最大値発生年）				<1.1.2.1.10><16>
static	int		aMon_id_max(uchar *frame,int *des,schar index);						// アナログモニタ（電流デマンド最大値 MDUのとき）				<1.1.2.1.10><17>
static	int		aMon_id_max_year(uchar *frame,int *des,schar index);				// アナログモニタ（電流デマンド最大値発生年）					<1.1.2.1.10><18>
static	int		aMon_w_data(uchar *frame,int *des,schar index);						// アナログモニタ（電力現在値 MDUのとき）						<1.1.2.1.10><19>
static	int		aMon_wd_data(uchar *frame,int *des,schar index);					// アナログモニタ（電力デマンド現在値 MDUのとき）				<1.1.2.1.10><20>
static	int		aMon_wd_max(uchar *frame,int *des,schar index);						// アナログモニタ（電力デマンド最大値 MDUのとき）				<1.1.2.1.10><21>
static	int		aMon_wd_max_year(uchar *frame,int *des,schar index);				// アナログモニタ（電力デマンド最大値発生年）					<1.1.2.1.10><22>
static	int		aMon_pf_data(uchar *frame,int *des,schar index);					// アナログモニタ（力率 MDUのとき）								<1.1.2.1.10><23>
static	int		aMon_btype(uchar *frame,int *des,schar index);						// アナログモニタ（機種設定値）									<1.1.2.1.10><24>
static	int		aMon_ict(uchar *frame,int *des,schar index);						// アナログモニタ（CT定格設定値）								<1.1.2.1.10><25>
static	int		aMon_pole(uchar *frame,int *des,schar index);						// アナログモニタ（極数設定値）									<1.1.2.1.10><26>
static	int		aMon_emax_rat(uchar *frame,int *des,schar index);					// アナログモニタ（感度電流設定値）								<1.1.2.1.10><27>
static	int		aMon_dm(uchar *frame,int *des,schar index);							// アナログモニタ（デマンド時限）								<1.1.2.1.10><28>

static	int		aMon_analogch(uchar *frame,int *des,schar index);					// アナログモニタ（アナログch設定値）							<1.1.2.1.10><28-1>

static	int		aMon_phase(uchar *frame,int *des,schar index);						// アナログモニタ（相線式）										<1.1.2.1.10><29>
static	int		aMon_iaf(uchar *frame,int *des,schar index);						// アナログモニタ（本体アンペアフレーム）						<1.1.2.1.10><30>
static	int		aMon_ir(uchar *frame,int *des,schar index);							// アナログモニタ（本体設定定格電流）							<1.1.2.1.10><31>
static	int		aMon_var_data(uchar *frame,int *des,schar index);					// アナログモニタ（無効電力現在値 MDUのとき））					<1.1.2.1.10><32>
static	int		aMon_ph_max(uchar *frame,int *des,schar index);						// アナログモニタ（力率最大値 MDUのとき）						<1.1.2.1.10><33>
static	int		aMon_i_avr_data(uchar *frame,int *des,schar index);					// アナログモニタ（電流現在平均値 MDUのとき）					<1.1.2.1.10><34>
static	int		aMon_iap_max_data_mdu(uchar *frame,int *des,schar index);			// アナログモニタ（電流現在最大値 MDUのとき）					<1.1.2.1.10><35>
static	int		aMon_iap_max_data_nonmdu(uchar *frame,int *des,schar index);		// アナログモニタ（電流現在最大値 MDU以外のとき）				<1.1.2.1.10><36>
static	int		aMon_id_data1(uchar *frame,int *des,schar index);					// アナログモニタ（1相電流デマンド値 MDUのとき）				<1.1.2.1.10><37>
static	int		aMon_id_data2(uchar *frame,int *des,schar index);					// アナログモニタ（2相電流デマンド値 MDUのとき）				<1.1.2.1.10><38>
static	int		aMon_id_data3(uchar *frame,int *des,schar index);					// アナログモニタ（3相電流デマンド値 MDUのとき）				<1.1.2.1.10><39>
static	int		aMon_id_datan(uchar *frame,int *des,schar index);					// アナログモニタ（N相電流デマンド値 MDUのとき）				<1.1.2.1.10><40>
static	int		aMon_iapd_max_data(uchar *frame,int *des,schar index);				// アナログモニタ（最大相電流デマンド値 MDUのとき）				<1.1.2.1.10><41>
static	int		aMon_vi_max_year(uchar *frame,int *des,schar index);				// アナログモニタ（電圧最大値発生年）							<1.1.2.1.10><42>
static	int		aMon_freq(uchar *frame,int *des,schar index);						// アナログモニタ（周波数 MDUのとき）							<1.1.2.1.10><43>
static	int		aMon_vard_data(uchar *frame,int *des,schar index);					// アナログモニタ（無効電力デマンド値 MDUのとき）				<1.1.2.1.10><44>
static	int		aMon_vard_max(uchar *frame,int *des,schar index);					// アナログモニタ（無効電力デマンド最大値 MDUのとき）			<1.1.2.1.10><45>
static	int		aMon_vard_max_year(uchar *frame,int *des,schar index);				// アナログモニタ（無効電力デマンド最大値発生年）				<1.1.2.1.10><46>
static	int		aMon_v_data1n(uchar *frame,int *des,schar index);					// アナログモニタ（1-N相間電圧現在値 MDUのとき）				<1.1.2.1.10><47>
static	int		aMon_v_data2n(uchar *frame,int *des,schar index);					// アナログモニタ（2-N相間電圧現在値 MDUのとき）				<1.1.2.1.10><48>
static	int		aMon_v_data3n(uchar *frame,int *des,schar index);					// アナログモニタ（3-N相間電圧現在値 MDUのとき）				<1.1.2.1.10><49>
static	int		aMon_v_avr_data(uchar *frame,int *des,schar index);					// アナログモニタ（電圧現在平均値 MDUのとき）					<1.1.2.1.10><50>
static	int		aMon_vi_max	(uchar *frame,int *des,schar index);					// アナログモニタ（電圧最大値 MDUのとき）						<1.1.2.1.10><51>
static	int		aMon_ih_data19(uchar *frame,int *des,schar index);					// アナログモニタ（1相9次高調波電流現在値 MDUのとき）			<1.1.2.1.10><52>
static	int		aMon_ih_data111(uchar *frame,int *des,schar index);					// アナログモニタ（1相11次高調波電流現在値 MDUのとき）			<1.1.2.1.10><53>
static	int		aMon_ih_data113(uchar *frame,int *des,schar index);					// アナログモニタ（1相13次高調波電流現在値 MDUのとき）			<1.1.2.1.10><54>
static	int		aMon_ih_data115(uchar *frame,int *des,schar index);					// アナログモニタ（1相15次高調波電流現在値 MDUのとき）			<1.1.2.1.10><55>
static	int		aMon_ih_data117(uchar *frame,int *des,schar index);					// アナログモニタ（1相17次高調波電流現在値 MDUのとき）			<1.1.2.1.10><56>
static	int		aMon_ih_data119(uchar *frame,int *des,schar index);					// アナログモニタ（1相19次高調波電流現在値 MDUのとき）			<1.1.2.1.10><57>
static	int		aMon_ih_data29(uchar *frame,int *des,schar index);					// アナログモニタ（2相9次高調波電流現在値 MDUのとき）			<1.1.2.1.10><58>
static	int		aMon_ih_data211(uchar *frame,int *des,schar index);					// アナログモニタ（2相11次高調波電流現在値 MDUのとき）			<1.1.2.1.10><59>
static	int		aMon_ih_data213(uchar *frame,int *des,schar index);					// アナログモニタ（2相13次高調波電流現在値 MDUのとき）			<1.1.2.1.10><60>
static	int		aMon_ih_data215(uchar *frame,int *des,schar index);					// アナログモニタ（2相15次高調波電流現在値 MDUのとき）			<1.1.2.1.10><61>
static	int		aMon_ih_data217(uchar *frame,int *des,schar index);					// アナログモニタ（2相17次高調波電流現在値 MDUのとき）			<1.1.2.1.10><62>
static	int		aMon_ih_data219(uchar *frame,int *des,schar index);					// アナログモニタ（2相19次高調波電流現在値 MDUのとき）			<1.1.2.1.10><63>
static	int		aMon_ih_data39(uchar *frame,int *des,schar index);					// アナログモニタ（3相9次高調波電流現在値 MDUのとき）			<1.1.2.1.10><64>
static	int		aMon_ih_data311(uchar *frame,int *des,schar index);					// アナログモニタ（3相11次高調波電流現在値 MDUのとき）			<1.1.2.1.10><65>
static	int		aMon_ih_data313(uchar *frame,int *des,schar index);					// アナログモニタ（3相13次高調波電流現在値 MDUのとき）			<1.1.2.1.10><66>
static	int		aMon_ih_data315(uchar *frame,int *des,schar index);					// アナログモニタ（3相15次高調波電流現在値 MDUのとき）			<1.1.2.1.10><67>
static	int		aMon_ih_data317(uchar *frame,int *des,schar index);					// アナログモニタ（3相17次高調波電流現在値 MDUのとき）			<1.1.2.1.10><68>
static	int		aMon_ih_data319(uchar *frame,int *des,schar index);					// アナログモニタ（3相19次高調波電流現在値 MDUのとき）			<1.1.2.1.10><69>
static	int		aMon_ih_datan9(uchar *frame,int *des,schar index);					// アナログモニタ（N相9次高調波電流現在値 MDUのとき）			<1.1.2.1.10><70>
static	int		aMon_ih_datan11(uchar *frame,int *des,schar index);					// アナログモニタ（N相11次高調波電流現在値 MDUのとき）			<1.1.2.1.10><71>
static	int		aMon_ih_datan13(uchar *frame,int *des,schar index);					// アナログモニタ（N相13次高調波電流現在値 MDUのとき）			<1.1.2.1.10><72>
static	int		aMon_ih_datan15(uchar *frame,int *des,schar index);					// アナログモニタ（N相15次高調波電流現在値 MDUのとき）			<1.1.2.1.10><73>
static	int		aMon_ih_datan17(uchar *frame,int *des,schar index);					// アナログモニタ（N相17次高調波電流現在値 MDUのとき）			<1.1.2.1.10><74>
static	int		aMon_ih_datan19(uchar *frame,int *des,schar index);					// アナログモニタ（N相19次高調波電流現在値 MDUのとき）			<1.1.2.1.10><75>
static	int		aMon_i9h_max(uchar *frame,int *des,schar index);					// アナログモニタ（9次高調波電流最大値 MDUのとき）				<1.1.2.1.10><76>
static	int		aMon_i9h_max_year(uchar *frame,int *des,schar index);				// アナログモニタ（9次高調波電流最大値発生年）					<1.1.2.1.10><77>
static	int		aMon_i11h_max(uchar *frame,int *des,schar index);					// アナログモニタ（11次高調波電流最大値 MDUのとき）				<1.1.2.1.10><78>
static	int		aMon_i11h_max_year(uchar *frame,int *des,schar index);				// アナログモニタ（11次高調波電流最大値発生年）					<1.1.2.1.10><79>
static	int		aMon_i13h_max(uchar *frame,int *des,schar index);					// アナログモニタ（13次高調波電流最大値 MDUのとき）				<1.1.2.1.10><80>
static	int		aMon_i13h_max_year(uchar *frame,int *des,schar index);				// アナログモニタ（13次高調波電流最大値発生年）					<1.1.2.1.10><81>
static	int		aMon_i15h_max(uchar *frame,int *des,schar index);					// アナログモニタ（15次高調波電流最大値 MDUのとき）				<1.1.2.1.10><82>
static	int		aMon_i15h_max_year(uchar *frame,int *des,schar index);				// アナログモニタ（15次高調波電流最大値発生年）					<1.1.2.1.10><83>
static	int		aMon_i17h_max(uchar *frame,int *des,schar index);					// アナログモニタ（17次高調波電流最大値 MDUのとき）				<1.1.2.1.10><84>
static	int		aMon_i17h_max_year(uchar *frame,int *des,schar index);				// アナログモニタ（17次高調波電流最大値発生年）					<1.1.2.1.10><85>
static	int		aMon_i19h_max(uchar *frame,int *des,schar index);					// アナログモニタ（19次高調波電流最大値 MDUのとき）				<1.1.2.1.10><86>
static	int		aMon_i19h_max_year(uchar *frame,int *des,schar index);				// アナログモニタ（19次高調波電流最大値発生年）					<1.1.2.1.10><87>
static	int		aMon_igh_data(uchar *frame,int *des,schar index);					// アナログモニタ（高調波含有漏洩電流現在値 MDUのとき）			<1.1.2.1.10><88>
static	int		aMon_ighd_data(uchar *frame,int *des,schar index);					// アナログモニタ（高調波含有漏洩電流デマンド現在値 MDUのとき）	<1.1.2.1.10><89>
static	int		aMon_ighd_max(uchar *frame,int *des,schar index);					// アナログモニタ（高調波含有漏洩電流デマンド最大値 MDUのとき）	<1.1.2.1.10><90>
static	int		aMon_ighd_max_year(uchar *frame,int *des,schar index);				// アナログモニタ（高調波含有漏洩電流デマンド最大値発生年）		<1.1.2.1.10><91>
static	int		aMon_ih_data1(uchar *frame,int *des,schar index);					// アナログモニタ（1相基本波電流現在値 MDUのとき）				<1.1.2.1.10><92>
static	int		aMon_ih_data2(uchar *frame,int *des,schar index);					// アナログモニタ（2相基本波電流現在値 MDUのとき）				<1.1.2.1.10><93>
static	int		aMon_ih_data3(uchar *frame,int *des,schar index);					// アナログモニタ（3相基本波電流現在値 MDUのとき）				<1.1.2.1.10><94>
static	int		aMon_ih_datan(uchar *frame,int *des,schar index);					// アナログモニタ（N相基本波電流現在値 MDUのとき）				<1.1.2.1.10><95>
static	int		aMon_i1h_max(uchar *frame,int *des,schar index);					// アナログモニタ（基本波電流最大値 MDUのとき）					<1.1.2.1.10><96>
static	int		aMon_iah_max(uchar *frame,int *des,schar index);					// アナログモニタ（総合高調波電流デマンド最大値 MDUのとき）		<1.1.2.1.10><97>
static	int		aMon_iah_max_year(uchar *frame,int *des,schar index);				// アナログモニタ（総合高調波電流デマンド最大値発生年）			<1.1.2.1.10><98>
static	int		aMon_iahd_data1(uchar *frame,int *des,schar index);					// アナログモニタ（1相総合高調波電流デマンド値 MDUのとき）		<1.1.2.1.10><99>
static	int		aMon_iahd_data2(uchar *frame,int *des,schar index);					// アナログモニタ（2相総合高調波電流デマンド値 MDUのとき）		<1.1.2.1.10><100>
static	int		aMon_iahd_data3(uchar *frame,int *des,schar index);					// アナログモニタ（3相総合高調波電流デマンド値 MDUのとき）		<1.1.2.1.10><101>
static	int		aMon_iahd_datan(uchar *frame,int *des,schar index);					// アナログモニタ（N相総合高調波電流デマンド値 MDUのとき）		<1.1.2.1.10><102>
static	int		aMon_iah_data1(uchar *frame,int *des,schar index);					// アナログモニタ（1相総合高調波電流現在値 MDUのとき）			<1.1.2.1.10><103>
static	int		aMon_iah_data2(uchar *frame,int *des,schar index);					// アナログモニタ（2相総合高調波電流現在値 MDUのとき）			<1.1.2.1.10><104>
static	int		aMon_iah_data3(uchar *frame,int *des,schar index);					// アナログモニタ（3相総合高調波電流現在値 MDUのとき）			<1.1.2.1.10><105>
static	int		aMon_iah_datan(uchar *frame,int *des,schar index);					// アナログモニタ（N相総合高調波電流現在値 MDUのとき）			<1.1.2.1.10><106>
static	int		aMon_ih_data13(uchar *frame,int *des,schar index);					// アナログモニタ（1相3次高調波電流現在値 MDUのとき）			<1.1.2.1.10><107>
static	int		aMon_ih_data15(uchar *frame,int *des,schar index);					// アナログモニタ（1相5次高調波電流現在値 MDUのとき）			<1.1.2.1.10><108>
static	int		aMon_ih_data17(uchar *frame,int *des,schar index);					// アナログモニタ（1相7次高調波電流現在値 MDUのとき）			<1.1.2.1.10><109>
static	int		aMon_ih_data23(uchar *frame,int *des,schar index);					// アナログモニタ（2相3次高調波電流現在値 MDUのとき）			<1.1.2.1.10><110>
static	int		aMon_ih_data25(uchar *frame,int *des,schar index);					// アナログモニタ（2相5次高調波電流現在値 MDUのとき）			<1.1.2.1.10><111>
static	int		aMon_ih_data27(uchar *frame,int *des,schar index);					// アナログモニタ（2相7次高調波電流現在値 MDUのとき）			<1.1.2.1.10><112>
static	int		aMon_ih_data33(uchar *frame,int *des,schar index);					// アナログモニタ（3相3次高調波電流現在値 MDUのとき）			<1.1.2.1.10><113>
static	int		aMon_ih_data35(uchar *frame,int *des,schar index);					// アナログモニタ（3相5次高調波電流現在値 MDUのとき）			<1.1.2.1.10><114>
static	int		aMon_ih_data37(uchar *frame,int *des,schar index);					// アナログモニタ（3相7次高調波電流現在値 MDUのとき）			<1.1.2.1.10><115>
static	int		aMon_ih_datan3(uchar *frame,int *des,schar index);					// アナログモニタ（N相3次高調波電流現在値 MDUのとき）			<1.1.2.1.10><116>
static	int		aMon_ih_datan5(uchar *frame,int *des,schar index);					// アナログモニタ（N相5次高調波電流現在値 MDUのとき）			<1.1.2.1.10><117>
static	int		aMon_ih_datan7(uchar *frame,int *des,schar index);					// アナログモニタ（N相7次高調波電流現在値 MDUのとき）			<1.1.2.1.10><118>
static	int		aMon_i3h_max(uchar *frame,int *des,schar index);					// アナログモニタ（3次高調波電流最大値 MDUのとき）				<1.1.2.1.10><119>
static	int		aMon_i3h_max_year(uchar *frame,int *des,schar index);				//  アナログモニタ（3次高調波電流最大値発生年）					<1.1.2.1.10><120>
static	int		aMon_i5h_max(uchar *frame,int *des,schar index);					// アナログモニタ（5次高調波電流最大値 MDUのとき）				<1.1.2.1.10><121>
static	int		aMon_i5h_max_year(uchar *frame,int *des,schar index);				// アナログモニタ（5次高調波電流最大値発生年）					<1.1.2.1.10><122>
static	int		aMon_i7h_max(uchar *frame,int *des,schar index);					// アナログモニタ（7次高調波電流最大値 MDUのとき）				<1.1.2.1.10><123>
static	int		aMon_i7h_max_year(uchar *frame,int *des,schar index);				// アナログモニタ（7次高調波電流最大値発生年）					<1.1.2.1.10><124>
static	int		aMon_wh_data(uchar *frame,int *des,schar index);					// アナログモニタ（電力量現在値 MDUのとき）						<1.1.2.1.10><125>
static	int		aMon_varh_data(uchar *frame,int *des,schar index);					// アナログモニタ（無効電力量現在値 MDUのとき）					<1.1.2.1.10><126>
static	int		aMon_other(uchar *frame,int *des,schar index);						// アナログモニタ（汎用）										<1.1.2.1.10><127>
static	void	aMon_OkReplySet(schar index);										// アナログモニタの応答電文組立て								<1.1.2.1.10><128>

static	int 	mon_data_all(uchar *frame);											// 任意一括モニタ												<1.1.2.1.11>
static	int 	latch_cnt(uchar *frame);											// カウンタ指定ラッチ											<1.1.2.1.12>
		int 	count_mon(uchar *frame);											// カウンタモニタ												<1.1.2.1.13>

static	int 	cMon_wh_date(uchar *frame,void *des);								// カウンタモニタ（電力量)										<1.1.2.1.13><1>
static	int 	cMon_mon_wh_date(uchar *frame,void *des);							// カウンタモニタ（モニタ電力量)								<1.1.2.1.13><2>
static	int 	cMon_tstmon_wh_date1(uchar *frame,void *des);						// カウンタモニタ（テストモニタ電力量1)							<1.1.2.1.13><3>
static	int 	cMon_tstmon_wh_date2(uchar *frame,void *des);						// カウンタモニタ（テストモニタ電力量2)							<1.1.2.1.13><4>
static	int 	cMon_wh1_date(uchar *frame,void *des);								// カウンタモニタ(時間電力量)									<1.1.2.1.13><5>
static	int 	cMon_wh1max_data(uchar *frame,void *des);							// カウンタモニタ(時間電力量最大値)								<1.1.2.1.13><6>
static	int 	cMon_wh1max_data_year(uchar *frame,void *des);						// カウンタモニタ(時間電力量最大値発生年)						<1.1.2.1.13><7>
static	int 	cMon_var_data(uchar *frame,void *des);								// カウンタモニタ(無効電力量)									<1.1.2.1.13><8>
static	int 	cMon_mon_var_data(uchar *frame,void *des);							// カウンタモニタ(モニタ無効電力量)								<1.1.2.1.13><9>
static	int 	cMon_tstmon_var_data1(uchar *frame,void *des);						// カウンタモニタ(テストモニタ無効電力量1)						<1.1.2.1.13><10>
static	int 	cMon_tstmon_var_data2(uchar *frame,void *des);						// カウンタモニタ(テストモニタ無効電力量2)						<1.1.2.1.13><11>
static	int 	cMon_varh1_data(uchar *frame,void *des);							// カウンタモニタ(時間無効電力量)								<1.1.2.1.13><12>
static	int 	cMon_varh1max_data(uchar *frame,void *des);							// カウンタモニタ(時間無効電力量最大値)							<1.1.2.1.13><13>
static	int 	cMon_varh1max_data_year(uchar *frame,void *des);					// カウンタモニタ(時間無効電力量最大値発生年)					<1.1.2.1.13><14>
static	int 	cMon_other(uchar *frame,void *des);									// カウンタモニタ(汎用)											<1.1.2.1.13><15>
static	int 	cMon_time(uchar *frame,void *des);									// カウンタモニタ(時計IC読出しデータ)							<1.1.2.1.13><16>
static	int		cMon_sw_version(uchar *frame,void *des);							// カウンタモニタ(SWバージョン)									<1.1.2.1.13><17>
static	int 	mon_latch(uchar *frame);											// ラッチデータモニタ											<1.1.2.1.14>
		int 	count_set(uchar *frame);											// カウンタセット												<1.1.2.1.15>
static	int 	cSet_whm(uchar *frame);												// カウンタセット（電力量）										<1.1.2.1.15><1>
static	int 	cSet_varh(uchar *frame);											// カウンタセット（無効電力量）									<1.1.2.1.15><2>
static	int 	cSet_date(uchar *frame);											// カウンタセット（日付）										<1.1.2.1.15><3>
static	int 	cSet_time(uchar *frame);											// カウンタセット（時間）										<1.1.2.1.15><4>
static	int 	allchan_mon(uchar *frame);											// 全チャンネルモニタ											<1.1.2.1.16>
static	int 	latch_clr_cnt(uchar *frame);										// カウンタ指定ラッチ＆クリア処理								<1.1.2.1.17>

static	void	set_da(void);														// 相手アドレス更新 											<1.1.2.2> 

static	void	makechg16data(void);												// 16ビット変化通報データ作成									<1.1.3>
static	void	makechg16nowdata(void);												// 16ビット変化通報今回値作成									<1.1.3.1>
static	void	makechg16nowdatasub1(void);											// 自己保持反映処理												<1.1.3.1.1>
static	void	makechg16nowdatasub2(void);											// 事故発生有無反映処理											<1.1.3.1.2>
static	void	makechg16nowdatasub3(void);											// 警報消去指示反映処理											<1.1.3.1.3>
static	void	makechg16nowdatasub4(void);											// 警報リセット反映処理											<1.1.3.1.4>
static	void	makechg16nowdatasub5(void);											// 事故リセット反映処理											<1.1.3.1.5>
static	void	makechg16buffdata(void);											// 16ビット変化通報監視処理										<1.1.3.2>
static	void	makechg16buffdatasub1(ushort *ldt01,ushort *ldt10);					// 事故発生情報変化検出処理										<1.1.3.2.1>
static	ushort	makechg16buffdatasub2(void);										// 16ビット0→1変化検出処理										<1.1.3.2.2>
static	ushort	makechg16buffdatasub3(void);										// 16ビット1→0変化検出処理										<1.1.3.2.3>

static	void	makeoverupdowndata(void);											// 上下限オーバー監視処理										<1.1.4>
static	ushort	makeoverupdowndatasub1(void);										// 上限オーバー復帰検出処理										<1.1.4.1>
static	ushort	makeoverupdowndatasub2(void);										// 下限オーバー復帰検出処理										<1.1.4.2>
static	ushort	makeoverupdowndatasub3(void);										// 上限オーバー発生検出処理										<1.1.4.3>
static	ushort	makeoverupdowndatasub4(void);										// 下限オーバー発生検出処理										<1.1.4.4>
static	ushort	chg16_1_0(void);													// 16ビット1→0変化通報処理										<1.1.5>
static	ushort	chg16_0_1(void);													// 16ビット0→1変化通報処理										<1.1.6>
		int 	set_overupdata(uchar *frame);										// 上限設定処理													<1.1.7>
		int 	set_overdowndata(uchar *frame);										// 下限設定処理													<1.1.8>
		int 	mon_overupdata(uchar *frame);										// 上限値モニター処理											<1.1.9>
		int 	mon_overdowndata(uchar *frame);										// 下限値モニター処理											<1.1.10>
static	int 	set_overupdata_msk(uchar *frame);									// 上限値通報マスク処理											<1.1.11>
static	int 	set_overdowndata_msk(uchar *frame);									// 下限値通報マスク処理											<1.1.12>
static	ushort	chgoverupdown(void);												// 上下限値通報処理												<1.1.13>

		void	ini_bnet(void);														// B/NET通信プログラム(初期化)									<1.2> 
//@[-01] 2014-09-01 吉井(追加) start
static	void	init_usci2(void);													// USCI2初期化処理												<1.2.1>
//@[-01] 2014-09-01 吉井(追加) end

		void	bnet_req_int(void);													// B/NET受信要求割込み											<1.3> 
		void	bnet_trx_int(void);													// B/NET送受信割込み											<1.4> 
static	void	bnet_data_transfer(uchar rdr_d);									// B/NETデータ送信												<1.4.1> 
static	void	bnet_denbun_data_transfer(uchar rdr_d);								// B/NET電文データ送信											<1.4.1.1> 

static	void	bnet_asic_reset(int x);												// 伝送ASICリセット												<A.1> 
static	void	bnet_fcc_calculation(void);											// B/NETＦＣＣ計算処理											<A.2> 
static	void	bnet_status_receive(uchar rdr_d);									// B/NETステータス受信処理										<A.3> 
static	void	bnet_status_receive_end(uchar lerr_code);							// B/NETステータス受信完了処理									<A.3.1> 
static	void	bnet_data_receive(uchar rdr_d);										// B/NETデータ受信												<A.4> 
static	void	bnet_1frame_received(void);											// B/NET1フレーム受信完了処理									<A.4.1> 

static	int		AnalogTbleCheck(BNET_CHECK_TBL	*tblbase,uchar lflg);				// B/NET電文解析（ｱﾅﾛｸﾞ）ﾃｰﾌﾞﾙのﾁｪｯｸ							<A.5> 
static	int		BnetModuleCheck(ushort lsupport);									// モジュール対応チェック										<A.6> 
static	void 	CommonOkReplySet(void);												// 正常リプライ共通セット										<A.7> 
static	int 	make_reply_ok(void);												// 正常リプライフレーム作成										<A.8> 
static	int 	make_reply_err(uchar lerr_code);									// エラーリプライフレーム作成									<A.9> 
static	int		dummy_err(uchar *frame,int *des,	schar index);					// ダミー関数													<A.10> 

static	ushort	com_chg_bnet_from_uart1(ushort lround,ushort lthrshld,ushort ldat);	// 内部通信→B/NETのデータ変換 アナログモニタデータ、用途別種別＝MDU用 1				<A.11>
//@ [K034] 2018-06-29 追加(三並)start
																					// 内部通信→B/NETのデータ変換 アナログモニタデータ(トヨタ対応品)						<A.11.1>
static	ushort	com_chg_bnet_from_uart1_to(ushort lroundoff,ushort lthrshld,ushort lthrshld2,ushort ldat);
//@ [K034] 2018-06-29 追加(三並)end
static	ushort	com_chg_bnet_from_uart2(llong lround1,llong lround2,llong lthrshld,llong ldiv,llong ldat);
																					// 内部通信→B/NETのデータ変換 アナログモニタデータ、用途別種別＝MDU用 2				<A.12>
static	ushort	com_chg_bnet_from_uart3(short ldat);								// 内部通信→B/NETのデータ変換 アナログモニタデータ、用途別種別＝MDU用 3				<A.13>
static	ushort	com_chg_bnet_from_uart4(ulong ldat);								// 内部通信→B/NETのデータ変換 アナログモニタデータ、用途別種別＝MDU以外用 1			<A.14>
static	ushort	com_chg_bnet_from_uart5(ulong ldat);								// 内部通信→B/NETのデータ変換 アナログモニタデータ、用途別種別＝MDU、MDU以外用 共通1	<A.15>
static	ushort	com_chg_bnet_from_uart6(ushort lround,ushort lupper,ulong ldat);	// 内部通信→B/NETのデータ変換 アナログモニタデータ、用途別種別＝MDU、MDU以外用 共通2	<A.16>
static	ushort	com_chg_bnet_from_uart7(ushort ldat);								// 内部通信→B/NETのデータ変換 アナログモニタデータ、用途別種別＝MDU、MDU以外用 共通3	<A.17>
static	ulong	com_chg_bnet_from_uart8(ullong ldat);								// 内部通信→B/NETのデータ変換 カウンタモニタ 共通1				<A.18>
static	ulong	com_chg_bnet_from_uart9(ullong ldiv,ullong lmag,ullong ldat);		// 内部通信→B/NETのデータ変換 カウンタモニタ 共通2				<A.19>
static	ullong	com_chg_uart_from_bnet1(ulong ldat);								// B/NET→内部通信のデータ変換 カウンタセット 共通1				<A.20>
static	ushort	com_chg_bnet_from_uart10(ushort ldat);								// 内部通信→B/NETのデータ変換 年変換 共通						<A.21>
static	ushort	AnalogSetTbleCheck(BNET_ANALOG_SET_TBL *tblbase);					// B/NET電文解析（アナログ出力）テーブルのチェック				<A.22>
static	ushort	MoniCntTbleCheck(BNET_CNT_MON_TBL *tblbase);						// B/NET電文解析（カウンタモニタ）テーブルのチェック			<A.23>
static	ushort	SetCntTbleCheck(BNET_CNT_SET_TBL *tblbase);							// B/NET電文解析（カウンタセット）テーブルのチェック			<A.24>

		void	chg_data_init(void);												// 型変換用データを初期化										<SUB1> 

		ushort	chg_support_make(void);												// 対応機種をビットデータ化										<SUB2> 
		uchar	chk_datetime(uchar *lpt);											// 年月日のチェック												<SUB3> 
static	uchar	chk_bcd(uchar *ldata);												// BCD判定処理													<SUB3-1> 
		uchar	chk_time(uchar *lpt);												// 時分秒のチェック												<SUB4>
//@[-01] 2014-09-01 吉井(追加) start
static	uchar	chk_rcvreq(void);													// B/NET受信要求チェック										<SUB5>
        uchar	get_bnet_address(uchar* p_address);                                 // B/NETアドレス取得                                            <1.5>
//@[-01] 2014-09-01 吉井(追加) end
//@[-01] 2014-10-10 奥野(追加) start
static	ushort	make_data2byte(int *des);											// 2byteデータ取得												<SUB6>
//@[-01] 2014-10-10 奥野(追加) end
//@[A001] 2014-12-25 吉井(追加) start
static	void	set_bnet_txdata(uchar txdata);										// B/NET送信データセット										<SUB7>
//@[A001] 2014-12-25 吉井(追加) end

//@[B001] 2015-02-12 壬生(追加) start
static	int		aMon_req_seq(uchar *frame,int *des,schar index);					// アナログモニタ（相順）										<1.1.2.1.10><129>
static	int 	cMon_regwh_date(uchar *frame,void *des);							// カウンタモニタ（電力量(回生))								<1.1.2.1.13><18>
static	int 	cMon_mon_regwh_date(uchar *frame,void *des);						// カウンタモニタ（モニタ電力量(回生))							<1.1.2.1.13><19>
static	int 	cMon_tstmon_regwh_date1(uchar *frame,void *des);					// カウンタモニタ（テストモニタ電力量(回生)1)					<1.1.2.1.13><20>
static	int 	cMon_tstmon_regwh_date2(uchar *frame,void *des);					// カウンタモニタ（テストモニタ電力量(回生)2)					<1.1.2.1.13><21>
static	int 	cSet_regwhm(uchar *frame);											// カウンタセット（電力量(回生)）								<1.1.2.1.15><5>
//@[B001] 2015-02-12 壬生(追加) end
/****************************************************************************************************
		テーブル																					
****************************************************************************************************/
//----------------------------------------------------------------------------------------------------
//																									//
//	Ｂ／ＮＥＴ電文解析テーブル																		//
//																									//
//----------------------------------------------------------------------------------------------------
//----------------------------------------------------------------------------------------------------
//	コマンド解析テーブル																			//
//----------------------------------------------------------------------------------------------------
const BNET_COM_CHECK_TBL		bnet_com_check_tbl[] = {
	//対応機種	 ｺﾏﾝﾄﾞ						電文長	フレーム種別	予備		処理モジュール
	//(support)	（cmd）						（bc）	（sel）			(padding)	（proc）
	{DEF_ALL,	BNET_CMD_ADR_SET,			0x03,	FRAME_SET,		0x00,		(pFunc)set_notice_adr		},	// 通報先アドレス設定			(00h) 
	{DEF_ALL,	BNET_CMD_ADR_CLR,			0x03,	FRAME_SET,		0x00,		(pFunc)del_notice_adr		},	// 通報先アドレス取消			(01h) 
	{DEF_ALL,	BNET_CMD_ADR_MON,			0x02,	FRAME_MON,		0x00,		(pFunc)mon_notice_adr		},	// 通報先アドレスモニタ			(04h) 
	{DEF_ALL,	BNET_CMD_MON_ATTR,			0x02,	FRAME_MON,		0x00,		(pFunc)InPropertyMoni		},	// 属性モニタ					(08h) 
	{DEF_ALL,	BNET_CMD_MON_BYTE,			0x02,	FRAME_MON,		0x00,		(pFunc)InByteMoni			},	// バイトモニタ					(09h) 

	{DEF_ALL,	BNET_CMD_MON_16BIT,			0x02,	FRAME_MON,		0x00,		(pFunc)In16bitMoni			},	// 16ビットモニタ				(83h) 
	{DEF_ALL,	BNET_CMD_SET_MSK_16BIT_0_1,	0x05,	FRAME_SET,		0x00,		(pFunc)InChangeMask			},	// 16ビット0→1変化通報マスク	(91h) 
	{DEF_ALL,	BNET_CMD_SET_MSK_16BIT_1_0,	0x05,	FRAME_SET,		0x00,		(pFunc)InChangeMask			},	// 16ビット1→0変化通報マスク	(92h) 
	{DEF_ALL,	BNET_CMD_CTL_16BIT_SET_RST,	0x06,	FRAME_SET,		0x00,		(pFunc)InSetReset			},	// 16ビットセット/リセット		(9Eh) 

	{DEF_ALL,	BNET_CMD_CTL_AI,			0x05,	FRAME_SET,		0x00,		(pFunc)InAnalogOut			},	// アナログ出力					(C0h) 
	{DEF_ALL,	BNET_CMD_MON_AI,			0x03,	FRAME_MON,		0x00,		(pFunc)InAnalogMoni			},	// アナログモニタ				(C1h) 

	{DEF_MDU,	BNET_CMD_SET_UPDATA,		0x06,	FRAME_SET,		0x00,		(pFunc)set_overupdata		},	// 上限値設定					(C2h) 
	{DEF_MDU,	BNET_CMD_SET_DWDATA,		0x06,	FRAME_SET,		0x00,		(pFunc)set_overdowndata		},	// 下限値設定					(C3h) 
	{DEF_MDU,	BNET_CMD_MON_UPDATA,		0x03,	FRAME_MON,		0x00,		(pFunc)mon_overupdata		},	// 上限値モニター				(C4h) 
	{DEF_MDU,	BNET_CMD_MON_DWDATA,		0x03,	FRAME_MON,		0x00,		(pFunc)mon_overdowndata		},	// 下限値モニター				(C5h) 
	{DEF_MDU,	BNET_CMD_MSK_UPDATA,		0x04,	FRAME_SET,		0x00,		(pFunc)set_overupdata_msk	},	// 上限値通報マスク				(C6h) 
	{DEF_MDU,	BNET_CMD_MSK_DWDATA,		0x04,	FRAME_SET,		0x00,		(pFunc)set_overdowndata_msk	},	// 下限値通報マスク				(C9h) 

	{DEF_MDU,	BNET_CMD_MON_ALLCHAN,		0x02,	FRAME_MON,		0x00,		(pFunc)allchan_mon			},	// 全チャンネルモニタ			(CCh) 

	{DEF_ALL,	BNET_CMD_MON_ALL_OPT,		0x06,	FRAME_MON,		0x00,		(pFunc)mon_data_all			},	// 任意一括モニタ				(CDh) 

	{DEF_MDU,	BNET_CMD_CTL_LATCH,			0x03,	FRAME_SET,		0x00,		(pFunc)latch_cnt			},	// カウンタ指定ラッチ			(E1h) 
	{DEF_MDU,	BNET_CMD_CTL_LAT_CLR,		0x03,	FRAME_SET,		0x00,		(pFunc)latch_clr_cnt		},	// カウンタ指定ラッチ&クリア	(E3h) 
	{DEF_MDU,	BNET_CMD_MON_CNT,			0x03,	FRAME_MON,		0x00,		(pFunc)count_mon			},	// カウンタモニタ				(E4h) 
	{DEF_MDU,	BNET_CMD_MON_LAT,			0x03,	FRAME_MON,		0x00,		(pFunc)mon_latch			},	// ラッチデータモニタ			(E5h) 
	{DEF_MDU,	BNET_CMD_CTL_CNT,			0x06,	FRAME_SET,		0x00,		(pFunc)count_set			},	// カウンタセット				(E6h) 

	{0x0000,	BNET_TBL_END,				0x00,	0x00,			0x00,		(pFunc)NULL					}	// 終了コード
};

//----------------------------------------------------------------------------------------------------
//	アナログモニタ解析テーブル																		//
//----------------------------------------------------------------------------------------------------
	const uchar	bnet_amamon_0data_tbl[] = {
	(uchar)0x00,(uchar)0x00,(uchar)0x00,(uchar)0x00
};

const BNET_CHECK_TBL		bnet_mon_check_tbl[] = {
	//	(注)
	//	ｱﾅﾛｸﾞﾓﾆﾀﾁｬﾝﾈﾙ=00H(ｱﾅﾛｸﾞﾓﾆﾀでは未ｻﾎﾟｰﾄでBNET旧個別ｺﾏﾝﾄﾞ対象)
	//	ph=BNET_TBL_END(0xFF)はテーブル終了コードを示す
	//------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
	//	共通										|	MDU											|	MDU以外								 			 	| 						|
	//                      						|-----------------------------------------------|-------------------------------------------------------| 						|
	//												|処理モジュール				|データ格納先		|処理モジュール					|データ格納先			| 						|
	//----------------------|---------------|-------|---------------------------|-------------------|-------------------------------|-----------------------| 						|
	// 対応機種				|ﾁｬﾝﾈﾙ			|		|							|					|								|						| 新旧チェック			| 
	// support				|ch_a			|padding|proc_a			 			|*des_a				|proc_b							|*des_b					| *des_b				| 
	//------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ 
//@[B001] 2015-02-17 壬生(変更) start
//@	{DEF_ANAMON_SUP_000,	0,				0,		DEF_ANAMON_MDU_FUNC_000,	DEF_ANAMON_MDU_000,	DEF_ANAMON_NONMDU_FUNC_000,		DEF_ANAMON_NONMDU_000	},	// 000 未使用
//@
//@	{DEF_ANAMON_SUP_001,	1,				0,		DEF_ANAMON_MDU_FUNC_001,	DEF_ANAMON_MDU_001,	DEF_ANAMON_NONMDU_FUNC_001,		DEF_ANAMON_NONMDU_001	},	// 001 事故電流
//@	{DEF_ANAMON_SUP_002,	2,				0,		DEF_ANAMON_MDU_FUNC_002,	DEF_ANAMON_MDU_002,	DEF_ANAMON_NONMDU_FUNC_002,		DEF_ANAMON_NONMDU_002	},	// 002 1相電流現在値
//@	{DEF_ANAMON_SUP_003,	3,				0,		DEF_ANAMON_MDU_FUNC_003,	DEF_ANAMON_MDU_003,	DEF_ANAMON_NONMDU_FUNC_003,		DEF_ANAMON_NONMDU_003	},	// 003 2相電流現在値
//@	{DEF_ANAMON_SUP_004,	4,				0,		DEF_ANAMON_MDU_FUNC_004,	DEF_ANAMON_MDU_004,	DEF_ANAMON_NONMDU_FUNC_004,		DEF_ANAMON_NONMDU_004	},	// 004 3相電流現在値
//@	{DEF_ANAMON_SUP_005,	5,				0,		DEF_ANAMON_MDU_FUNC_005,	DEF_ANAMON_MDU_005,	DEF_ANAMON_NONMDU_FUNC_005,		DEF_ANAMON_NONMDU_005	},	// 005 N相電流現在値
//@	{DEF_ANAMON_SUP_006,	6,				0,		DEF_ANAMON_MDU_FUNC_006,	DEF_ANAMON_MDU_006,	DEF_ANAMON_NONMDU_FUNC_006,		DEF_ANAMON_NONMDU_006	},	// 006 1-2相間電圧現在値
//@	{DEF_ANAMON_SUP_007,	7,				0,		DEF_ANAMON_MDU_FUNC_007,	DEF_ANAMON_MDU_007,	DEF_ANAMON_NONMDU_FUNC_007,		DEF_ANAMON_NONMDU_007	},	// 007 2-3相間電圧現在値
//@	{DEF_ANAMON_SUP_008,	8,				0,		DEF_ANAMON_MDU_FUNC_008,	DEF_ANAMON_MDU_008,	DEF_ANAMON_NONMDU_FUNC_008,		DEF_ANAMON_NONMDU_008	},	// 008 3-1相間電圧現在値
//@	{DEF_ANAMON_SUP_009,	9,				0,		DEF_ANAMON_MDU_FUNC_009,	DEF_ANAMON_MDU_009,	DEF_ANAMON_NONMDU_FUNC_009,		DEF_ANAMON_NONMDU_009	},	// 009 未使用
//@	{DEF_ANAMON_SUP_010,	10,				0,		DEF_ANAMON_MDU_FUNC_010,	DEF_ANAMON_MDU_010,	DEF_ANAMON_NONMDU_FUNC_010,		DEF_ANAMON_NONMDU_010	},	// 010 未使用
//@	{DEF_ANAMON_SUP_011,	11,				0,		DEF_ANAMON_MDU_FUNC_011,	DEF_ANAMON_MDU_011,	DEF_ANAMON_NONMDU_FUNC_011,		DEF_ANAMON_NONMDU_011	},	// 011 漏洩電流現在値
//@	{DEF_ANAMON_SUP_012,	12,				0,		DEF_ANAMON_MDU_FUNC_012,	DEF_ANAMON_MDU_012,	DEF_ANAMON_NONMDU_FUNC_012,		DEF_ANAMON_NONMDU_012	},	// 012 漏洩電流デマンド値
//@	{DEF_ANAMON_SUP_013,	13,				0,		DEF_ANAMON_MDU_FUNC_013,	DEF_ANAMON_MDU_013,	DEF_ANAMON_NONMDU_FUNC_013,		DEF_ANAMON_NONMDU_013	},	// 013 漏洩電流デマンド最大値
//@	{DEF_ANAMON_SUP_014,	14,				0,		DEF_ANAMON_MDU_FUNC_014,	DEF_ANAMON_MDU_014,	DEF_ANAMON_NONMDU_FUNC_014,		DEF_ANAMON_NONMDU_014	},	// 014 上記発生年
//@	{DEF_ANAMON_SUP_015,	15,				0,		DEF_ANAMON_MDU_FUNC_015,	DEF_ANAMON_MDU_015,	DEF_ANAMON_NONMDU_FUNC_015,		DEF_ANAMON_NONMDU_015	},	// 015 上記発生月日
//@	{DEF_ANAMON_SUP_016,	16,				0,		DEF_ANAMON_MDU_FUNC_016,	DEF_ANAMON_MDU_016,	DEF_ANAMON_NONMDU_FUNC_016,		DEF_ANAMON_NONMDU_016	},	// 016 上記発生時分
//@	{DEF_ANAMON_SUP_017,	17,				0,		DEF_ANAMON_MDU_FUNC_017,	DEF_ANAMON_MDU_017,	DEF_ANAMON_NONMDU_FUNC_017,		DEF_ANAMON_NONMDU_017	},	// 017 電流デマンド最大値
//@	{DEF_ANAMON_SUP_018,	18,				0,		DEF_ANAMON_MDU_FUNC_018,	DEF_ANAMON_MDU_018,	DEF_ANAMON_NONMDU_FUNC_018,		DEF_ANAMON_NONMDU_018	},	// 018 上記発生年
//@	{DEF_ANAMON_SUP_019,	19,				0,		DEF_ANAMON_MDU_FUNC_019,	DEF_ANAMON_MDU_019,	DEF_ANAMON_NONMDU_FUNC_019,		DEF_ANAMON_NONMDU_019	},	// 019 上記発生月日
//@	{DEF_ANAMON_SUP_020,	20,				0,		DEF_ANAMON_MDU_FUNC_020,	DEF_ANAMON_MDU_020,	DEF_ANAMON_NONMDU_FUNC_020,		DEF_ANAMON_NONMDU_020	},	// 020 上記発生時分
//@	{DEF_ANAMON_SUP_021,	21,				0,		DEF_ANAMON_MDU_FUNC_021,	DEF_ANAMON_MDU_021,	DEF_ANAMON_NONMDU_FUNC_021,		DEF_ANAMON_NONMDU_021	},	// 021 電力現在値
//@	{DEF_ANAMON_SUP_022,	22,				0,		DEF_ANAMON_MDU_FUNC_022,	DEF_ANAMON_MDU_022,	DEF_ANAMON_NONMDU_FUNC_022,		DEF_ANAMON_NONMDU_022	},	// 022 電力デマンド値
//@	{DEF_ANAMON_SUP_023,	23,				0,		DEF_ANAMON_MDU_FUNC_023,	DEF_ANAMON_MDU_023,	DEF_ANAMON_NONMDU_FUNC_023,		DEF_ANAMON_NONMDU_023	},	// 023 電力デマンド最大値
//@	{DEF_ANAMON_SUP_024,	24,				0,		DEF_ANAMON_MDU_FUNC_024,	DEF_ANAMON_MDU_024,	DEF_ANAMON_NONMDU_FUNC_024,		DEF_ANAMON_NONMDU_024	},	// 024 上記発生年
//@	{DEF_ANAMON_SUP_025,	25,				0,		DEF_ANAMON_MDU_FUNC_025,	DEF_ANAMON_MDU_025,	DEF_ANAMON_NONMDU_FUNC_025,		DEF_ANAMON_NONMDU_025	},	// 025 上記発生年月
//@	{DEF_ANAMON_SUP_026,	26,				0,		DEF_ANAMON_MDU_FUNC_026,	DEF_ANAMON_MDU_026,	DEF_ANAMON_NONMDU_FUNC_026,		DEF_ANAMON_NONMDU_026	},	// 026 上記発生時分
//@	{DEF_ANAMON_SUP_027,	27,				0,		DEF_ANAMON_MDU_FUNC_027,	DEF_ANAMON_MDU_027,	DEF_ANAMON_NONMDU_FUNC_027,		DEF_ANAMON_NONMDU_027	},	// 027 力率
//@	{DEF_ANAMON_SUP_028,	28,				0,		DEF_ANAMON_MDU_FUNC_028,	DEF_ANAMON_MDU_028,	DEF_ANAMON_NONMDU_FUNC_028,		DEF_ANAMON_NONMDU_028	},	// 028 機種設定値（遮断器種別）
//@	{DEF_ANAMON_SUP_029,	29,				0,		DEF_ANAMON_MDU_FUNC_029,	DEF_ANAMON_MDU_029,	DEF_ANAMON_NONMDU_FUNC_029,		DEF_ANAMON_NONMDU_029	},	// 029 CT定格設定値（CT定格電流）
//@	{DEF_ANAMON_SUP_030,	30,				0,		DEF_ANAMON_MDU_FUNC_030,	DEF_ANAMON_MDU_030,	DEF_ANAMON_NONMDU_FUNC_030,		DEF_ANAMON_NONMDU_030	},	// 030 極数設定値（極数）
//@	{DEF_ANAMON_SUP_031,	31,				0,		DEF_ANAMON_MDU_FUNC_031,	DEF_ANAMON_MDU_031,	DEF_ANAMON_NONMDU_FUNC_031,		DEF_ANAMON_NONMDU_031	},	// 031 感度電流設定値（漏電最大定格感度電流値）
//@	{DEF_ANAMON_SUP_032,	32,				0,		DEF_ANAMON_MDU_FUNC_032,	DEF_ANAMON_MDU_032,	DEF_ANAMON_NONMDU_FUNC_032,		DEF_ANAMON_NONMDU_032	},	// 032 デマンド時限
//@	{DEF_ANAMON_SUP_033,	33,				0,		DEF_ANAMON_MDU_FUNC_033,	DEF_ANAMON_MDU_033,	DEF_ANAMON_NONMDU_FUNC_033,		DEF_ANAMON_NONMDU_033	},	// 033 EPAL設定値（EPAL感度電流）
//@	{DEF_ANAMON_SUP_034,	34,				0,		DEF_ANAMON_MDU_FUNC_034,	DEF_ANAMON_MDU_034,	DEF_ANAMON_NONMDU_FUNC_034,		DEF_ANAMON_NONMDU_034	},	// 034 アナログch設定値1
//@	{DEF_ANAMON_SUP_035,	35,				0,		DEF_ANAMON_MDU_FUNC_035,	DEF_ANAMON_MDU_035,	DEF_ANAMON_NONMDU_FUNC_035,		DEF_ANAMON_NONMDU_035	},	// 035 アナログch設定値2
//@	{DEF_ANAMON_SUP_036,	36,				0,		DEF_ANAMON_MDU_FUNC_036,	DEF_ANAMON_MDU_036,	DEF_ANAMON_NONMDU_FUNC_036,		DEF_ANAMON_NONMDU_036	},	// 036 警報リセット方式設定値（警報保持方式）
//@	{DEF_ANAMON_SUP_037,	37,				0,		DEF_ANAMON_MDU_FUNC_037,	DEF_ANAMON_MDU_037,	DEF_ANAMON_NONMDU_FUNC_037,		DEF_ANAMON_NONMDU_037	},	// 037 相線式
//@	{DEF_ANAMON_SUP_038,	38,				0,		DEF_ANAMON_MDU_FUNC_038,	DEF_ANAMON_MDU_038,	DEF_ANAMON_NONMDU_FUNC_038,		DEF_ANAMON_NONMDU_038	},	// 038 本体アンペアフレーム
//@	{DEF_ANAMON_SUP_039,	39,				0,		DEF_ANAMON_MDU_FUNC_039,	DEF_ANAMON_MDU_039,	DEF_ANAMON_NONMDU_FUNC_039,		DEF_ANAMON_NONMDU_039	},	// 039 本体設定定格電流
//@	{DEF_ANAMON_SUP_040,	40,				0,		DEF_ANAMON_MDU_FUNC_040,	DEF_ANAMON_MDU_040,	DEF_ANAMON_NONMDU_FUNC_040,		DEF_ANAMON_NONMDU_040	},	// 040 PALﾋﾟｯｸｱｯﾌﾟ設定値(PAL1ﾋﾟｯｸｱｯﾌﾟ電流)
//@	{DEF_ANAMON_SUP_041,	41,				0,		DEF_ANAMON_MDU_FUNC_041,	DEF_ANAMON_MDU_041,	DEF_ANAMON_NONMDU_FUNC_041,		DEF_ANAMON_NONMDU_041	},	// 041 用途別種別
//@	{DEF_ANAMON_SUP_042,	42,				0,		DEF_ANAMON_MDU_FUNC_042,	DEF_ANAMON_MDU_042,	DEF_ANAMON_NONMDU_FUNC_042,		DEF_ANAMON_NONMDU_042	},	// 042 未使用
//@	{DEF_ANAMON_SUP_043,	43,				0,		DEF_ANAMON_MDU_FUNC_043,	DEF_ANAMON_MDU_043,	DEF_ANAMON_NONMDU_FUNC_043,		DEF_ANAMON_NONMDU_043	},	// 043 未使用
//@	{DEF_ANAMON_SUP_044,	44,				0,		DEF_ANAMON_MDU_FUNC_044,	DEF_ANAMON_MDU_044,	DEF_ANAMON_NONMDU_FUNC_044,		DEF_ANAMON_NONMDU_044	},	// 044 相切替設定値(1-3相接続)
//@	{DEF_ANAMON_SUP_045,	45,				0,		DEF_ANAMON_MDU_FUNC_045,	DEF_ANAMON_MDU_045,	DEF_ANAMON_NONMDU_FUNC_045,		DEF_ANAMON_NONMDU_045	},	// 045 本体開閉回数
//@	{DEF_ANAMON_SUP_046,	46,				0,		DEF_ANAMON_MDU_FUNC_046,	DEF_ANAMON_MDU_046,	DEF_ANAMON_NONMDU_FUNC_046,		DEF_ANAMON_NONMDU_046	},	// 046 本体トリップ回数
//@	{DEF_ANAMON_SUP_047,	47,				0,		DEF_ANAMON_MDU_FUNC_047,	DEF_ANAMON_MDU_047,	DEF_ANAMON_NONMDU_FUNC_047,		DEF_ANAMON_NONMDU_047	},	// 047 未使用
//@	{DEF_ANAMON_SUP_048,	48,				0,		DEF_ANAMON_MDU_FUNC_048,	DEF_ANAMON_MDU_048,	DEF_ANAMON_NONMDU_FUNC_048,		DEF_ANAMON_NONMDU_048	},	// 048 未使用
//@	{DEF_ANAMON_SUP_049,	49,				0,		DEF_ANAMON_MDU_FUNC_049,	DEF_ANAMON_MDU_049,	DEF_ANAMON_NONMDU_FUNC_049,		DEF_ANAMON_NONMDU_049	},	// 049 未使用
//@	{DEF_ANAMON_SUP_050,	50,				0,		DEF_ANAMON_MDU_FUNC_050,	DEF_ANAMON_MDU_050,	DEF_ANAMON_NONMDU_FUNC_050,		DEF_ANAMON_NONMDU_050	},	// 050 未使用
//@	{DEF_ANAMON_SUP_051,	51,				0,		DEF_ANAMON_MDU_FUNC_051,	DEF_ANAMON_MDU_051,	DEF_ANAMON_NONMDU_FUNC_051,		DEF_ANAMON_NONMDU_051	},	// 051 未使用
//@	{DEF_ANAMON_SUP_052,	52,				0,		DEF_ANAMON_MDU_FUNC_052,	DEF_ANAMON_MDU_052,	DEF_ANAMON_NONMDU_FUNC_052,		DEF_ANAMON_NONMDU_052	},	// 052 無効電力現在値
//@	{DEF_ANAMON_SUP_053,	53,				0,		DEF_ANAMON_MDU_FUNC_053,	DEF_ANAMON_MDU_053,	DEF_ANAMON_NONMDU_FUNC_053,		DEF_ANAMON_NONMDU_053	},	// 053 未使用
//@	{DEF_ANAMON_SUP_054,	54,				0,		DEF_ANAMON_MDU_FUNC_054,	DEF_ANAMON_MDU_054,	DEF_ANAMON_NONMDU_FUNC_054,		DEF_ANAMON_NONMDU_054	},	// 054 未使用
//@	{DEF_ANAMON_SUP_055,	55,				0,		DEF_ANAMON_MDU_FUNC_055,	DEF_ANAMON_MDU_055,	DEF_ANAMON_NONMDU_FUNC_055,		DEF_ANAMON_NONMDU_055	},	// 055 力率最大値
//@	{DEF_ANAMON_SUP_056,	56,				0,		DEF_ANAMON_MDU_FUNC_056,	DEF_ANAMON_MDU_056,	DEF_ANAMON_NONMDU_FUNC_056,		DEF_ANAMON_NONMDU_056	},	// 056 未使用（力率最小値）
//@	{DEF_ANAMON_SUP_057,	57,				0,		DEF_ANAMON_MDU_FUNC_057,	DEF_ANAMON_MDU_057,	DEF_ANAMON_NONMDU_FUNC_057,		DEF_ANAMON_NONMDU_057	},	// 057 電流現在平均値
//@	{DEF_ANAMON_SUP_058,	58,				0,		DEF_ANAMON_MDU_FUNC_058,	DEF_ANAMON_MDU_058,	DEF_ANAMON_NONMDU_FUNC_058,		DEF_ANAMON_NONMDU_058	},	// 058 電流現在最大値
//@	{DEF_ANAMON_SUP_059,	59,				0,		DEF_ANAMON_MDU_FUNC_059,	DEF_ANAMON_MDU_059,	DEF_ANAMON_NONMDU_FUNC_059,		DEF_ANAMON_NONMDU_059	},	// 059 1相電流デマンド値
//@	{DEF_ANAMON_SUP_060,	60,				0,		DEF_ANAMON_MDU_FUNC_060,	DEF_ANAMON_MDU_060,	DEF_ANAMON_NONMDU_FUNC_060,		DEF_ANAMON_NONMDU_060	},	// 060 2相電流デマンド値
//@	{DEF_ANAMON_SUP_061,	61,				0,		DEF_ANAMON_MDU_FUNC_061,	DEF_ANAMON_MDU_061,	DEF_ANAMON_NONMDU_FUNC_061,		DEF_ANAMON_NONMDU_061	},	// 061 3相電流デマンド値
//@	{DEF_ANAMON_SUP_062,	62,				0,		DEF_ANAMON_MDU_FUNC_062,	DEF_ANAMON_MDU_062,	DEF_ANAMON_NONMDU_FUNC_062,		DEF_ANAMON_NONMDU_062	},	// 062 N相電流デマンド値
//@	{DEF_ANAMON_SUP_063,	63,				0,		DEF_ANAMON_MDU_FUNC_063,	DEF_ANAMON_MDU_063,	DEF_ANAMON_NONMDU_FUNC_063,		DEF_ANAMON_NONMDU_063	},	// 063 最大相電流デマンド現在値
//@	{DEF_ANAMON_SUP_064,	64,				0,		DEF_ANAMON_MDU_FUNC_064,	DEF_ANAMON_MDU_064,	DEF_ANAMON_NONMDU_FUNC_064,		DEF_ANAMON_NONMDU_064	},	// 064 未使用（電流デマンド最小値）
//@	{DEF_ANAMON_SUP_065,	65,				0,		DEF_ANAMON_MDU_FUNC_065,	DEF_ANAMON_MDU_065,	DEF_ANAMON_NONMDU_FUNC_065,		DEF_ANAMON_NONMDU_065	},	// 065 未使用
//@	{DEF_ANAMON_SUP_066,	66,				0,		DEF_ANAMON_MDU_FUNC_066,	DEF_ANAMON_MDU_066,	DEF_ANAMON_NONMDU_FUNC_066,		DEF_ANAMON_NONMDU_066	},	// 066 電圧最大値発生年
//@	{DEF_ANAMON_SUP_067,	67,				0,		DEF_ANAMON_MDU_FUNC_067,	DEF_ANAMON_MDU_067,	DEF_ANAMON_NONMDU_FUNC_067,		DEF_ANAMON_NONMDU_067	},	// 067 電圧最大値発生月日
//@	{DEF_ANAMON_SUP_068,	68,				0,		DEF_ANAMON_MDU_FUNC_068,	DEF_ANAMON_MDU_068,	DEF_ANAMON_NONMDU_FUNC_068,		DEF_ANAMON_NONMDU_068	},	// 068 電圧最大値発生時分
//@	{DEF_ANAMON_SUP_069,	69,				0,		DEF_ANAMON_MDU_FUNC_069,	DEF_ANAMON_MDU_069,	DEF_ANAMON_NONMDU_FUNC_069,		DEF_ANAMON_NONMDU_069	},	// 069 周波数
//@	{DEF_ANAMON_SUP_070,	70,				0,		DEF_ANAMON_MDU_FUNC_070,	DEF_ANAMON_MDU_070,	DEF_ANAMON_NONMDU_FUNC_070,		DEF_ANAMON_NONMDU_070	},	// 070 未使用
//@	{DEF_ANAMON_SUP_071,	71,				0,		DEF_ANAMON_MDU_FUNC_071,	DEF_ANAMON_MDU_071,	DEF_ANAMON_NONMDU_FUNC_071,		DEF_ANAMON_NONMDU_071	},	// 071 未使用
//@	{DEF_ANAMON_SUP_072,	72,				0,		DEF_ANAMON_MDU_FUNC_072,	DEF_ANAMON_MDU_072,	DEF_ANAMON_NONMDU_FUNC_072,		DEF_ANAMON_NONMDU_072	},	// 072 未使用
//@	{DEF_ANAMON_SUP_073,	73,				0,		DEF_ANAMON_MDU_FUNC_073,	DEF_ANAMON_MDU_073,	DEF_ANAMON_NONMDU_FUNC_073,		DEF_ANAMON_NONMDU_073	},	// 073 未使用
//@	{DEF_ANAMON_SUP_074,	74,				0,		DEF_ANAMON_MDU_FUNC_074,	DEF_ANAMON_MDU_074,	DEF_ANAMON_NONMDU_FUNC_074,		DEF_ANAMON_NONMDU_074	},	// 074 未使用
//@	{DEF_ANAMON_SUP_075,	75,				0,		DEF_ANAMON_MDU_FUNC_075,	DEF_ANAMON_MDU_075,	DEF_ANAMON_NONMDU_FUNC_075,		DEF_ANAMON_NONMDU_075	},	// 075 未使用
//@	{DEF_ANAMON_SUP_076,	76,				0,		DEF_ANAMON_MDU_FUNC_076,	DEF_ANAMON_MDU_076,	DEF_ANAMON_NONMDU_FUNC_076,		DEF_ANAMON_NONMDU_076	},	// 076 未使用
//@	{DEF_ANAMON_SUP_077,	77,				0,		DEF_ANAMON_MDU_FUNC_077,	DEF_ANAMON_MDU_077,	DEF_ANAMON_NONMDU_FUNC_077,		DEF_ANAMON_NONMDU_077	},	// 077 未使用
//@	{DEF_ANAMON_SUP_078,	78,				0,		DEF_ANAMON_MDU_FUNC_078,	DEF_ANAMON_MDU_078,	DEF_ANAMON_NONMDU_FUNC_078,		DEF_ANAMON_NONMDU_078	},	// 078 無効電力デマンド値
//@	{DEF_ANAMON_SUP_079,	79,				0,		DEF_ANAMON_MDU_FUNC_079,	DEF_ANAMON_MDU_079,	DEF_ANAMON_NONMDU_FUNC_079,		DEF_ANAMON_NONMDU_079	},	// 079 無効電力デマンド最大値
//@	{DEF_ANAMON_SUP_080,	80,				0,		DEF_ANAMON_MDU_FUNC_080,	DEF_ANAMON_MDU_080,	DEF_ANAMON_NONMDU_FUNC_080,		DEF_ANAMON_NONMDU_080	},	// 080 上記発生年
//@	{DEF_ANAMON_SUP_081,	81,				0,		DEF_ANAMON_MDU_FUNC_081,	DEF_ANAMON_MDU_081,	DEF_ANAMON_NONMDU_FUNC_081,		DEF_ANAMON_NONMDU_081	},	// 081 上記発生年月
//@	{DEF_ANAMON_SUP_082,	82,				0,		DEF_ANAMON_MDU_FUNC_082,	DEF_ANAMON_MDU_082,	DEF_ANAMON_NONMDU_FUNC_082,		DEF_ANAMON_NONMDU_082	},	// 082 上記発生時分
//@	{DEF_ANAMON_SUP_083,	83,				0,		DEF_ANAMON_MDU_FUNC_083,	DEF_ANAMON_MDU_083,	DEF_ANAMON_NONMDU_FUNC_083,		DEF_ANAMON_NONMDU_083	},	// 083 未使用
//@	{DEF_ANAMON_SUP_084,	84,				0,		DEF_ANAMON_MDU_FUNC_084,	DEF_ANAMON_MDU_084,	DEF_ANAMON_NONMDU_FUNC_084,		DEF_ANAMON_NONMDU_084	},	// 084 未使用
//@	{DEF_ANAMON_SUP_085,	85,				0,		DEF_ANAMON_MDU_FUNC_085,	DEF_ANAMON_MDU_085,	DEF_ANAMON_NONMDU_FUNC_085,		DEF_ANAMON_NONMDU_085	},	// 085 未使用
//@	{DEF_ANAMON_SUP_086,	86,				0,		DEF_ANAMON_MDU_FUNC_086,	DEF_ANAMON_MDU_086,	DEF_ANAMON_NONMDU_FUNC_086,		DEF_ANAMON_NONMDU_086	},	// 086 1-N相間電圧現在値
//@	{DEF_ANAMON_SUP_087,	87,				0,		DEF_ANAMON_MDU_FUNC_087,	DEF_ANAMON_MDU_087,	DEF_ANAMON_NONMDU_FUNC_087,		DEF_ANAMON_NONMDU_087	},	// 087 2-N相間電圧現在値
//@	{DEF_ANAMON_SUP_088,	88,				0,		DEF_ANAMON_MDU_FUNC_088,	DEF_ANAMON_MDU_088,	DEF_ANAMON_NONMDU_FUNC_088,		DEF_ANAMON_NONMDU_088	},	// 088 3-N相間電圧現在値
//@	{DEF_ANAMON_SUP_089,	89,				0,		DEF_ANAMON_MDU_FUNC_089,	DEF_ANAMON_MDU_089,	DEF_ANAMON_NONMDU_FUNC_089,		DEF_ANAMON_NONMDU_089	},	// 089 電圧現在平均値
//@	{DEF_ANAMON_SUP_090,	90,				0,		DEF_ANAMON_MDU_FUNC_090,	DEF_ANAMON_MDU_090,	DEF_ANAMON_NONMDU_FUNC_090,		DEF_ANAMON_NONMDU_090	},	// 090 電圧最大値
//@	{DEF_ANAMON_SUP_091,	91,				0,		DEF_ANAMON_MDU_FUNC_091,	DEF_ANAMON_MDU_091,	DEF_ANAMON_NONMDU_FUNC_091,		DEF_ANAMON_NONMDU_091	},	// 091 未使用
//@	{DEF_ANAMON_SUP_092,	92,				0,		DEF_ANAMON_MDU_FUNC_092,	DEF_ANAMON_MDU_092,	DEF_ANAMON_NONMDU_FUNC_092,		DEF_ANAMON_NONMDU_092	},	// 092 未使用
//@	{DEF_ANAMON_SUP_093,	93,				0,		DEF_ANAMON_MDU_FUNC_093,	DEF_ANAMON_MDU_093,	DEF_ANAMON_NONMDU_FUNC_093,		DEF_ANAMON_NONMDU_093	},	// 093 未使用
//@	{DEF_ANAMON_SUP_094,	94,				0,		DEF_ANAMON_MDU_FUNC_094,	DEF_ANAMON_MDU_094,	DEF_ANAMON_NONMDU_FUNC_094,		DEF_ANAMON_NONMDU_094	},	// 094 未使用（電圧最小値）
//@	{DEF_ANAMON_SUP_095,	95,				0,		DEF_ANAMON_MDU_FUNC_095,	DEF_ANAMON_MDU_095,	DEF_ANAMON_NONMDU_FUNC_095,		DEF_ANAMON_NONMDU_095	},	// 095 未使用
//@	{DEF_ANAMON_SUP_096,	96,				0,		DEF_ANAMON_MDU_FUNC_096,	DEF_ANAMON_MDU_096,	DEF_ANAMON_NONMDU_FUNC_096,		DEF_ANAMON_NONMDU_096	},	// 096 未使用
//@	{DEF_ANAMON_SUP_097,	97,				0,		DEF_ANAMON_MDU_FUNC_097,	DEF_ANAMON_MDU_097,	DEF_ANAMON_NONMDU_FUNC_097,		DEF_ANAMON_NONMDU_097	},	// 097 未使用
//@	{DEF_ANAMON_SUP_098,	98,				0,		DEF_ANAMON_MDU_FUNC_098,	DEF_ANAMON_MDU_098,	DEF_ANAMON_NONMDU_FUNC_098,		DEF_ANAMON_NONMDU_098	},	// 098 未使用
//@	{DEF_ANAMON_SUP_099,	99,				0,		DEF_ANAMON_MDU_FUNC_099,	DEF_ANAMON_MDU_099,	DEF_ANAMON_NONMDU_FUNC_099,		DEF_ANAMON_NONMDU_099	},	// 099 未使用
//@	{DEF_ANAMON_SUP_100,	100,			0,		DEF_ANAMON_MDU_FUNC_100,	DEF_ANAMON_MDU_100,	DEF_ANAMON_NONMDU_FUNC_100,		DEF_ANAMON_NONMDU_100	},	// 100 1相9次高調波電流現在値
//@	{DEF_ANAMON_SUP_101,	101,			0,		DEF_ANAMON_MDU_FUNC_101,	DEF_ANAMON_MDU_101,	DEF_ANAMON_NONMDU_FUNC_101,		DEF_ANAMON_NONMDU_101	},	// 101 1相11次高調波電流現在値
//@	{DEF_ANAMON_SUP_102,	102,			0,		DEF_ANAMON_MDU_FUNC_102,	DEF_ANAMON_MDU_102,	DEF_ANAMON_NONMDU_FUNC_102,		DEF_ANAMON_NONMDU_102	},	// 102 1相13次高調波電流現在値
//@	{DEF_ANAMON_SUP_103,	103,			0,		DEF_ANAMON_MDU_FUNC_103,	DEF_ANAMON_MDU_103,	DEF_ANAMON_NONMDU_FUNC_103,		DEF_ANAMON_NONMDU_103	},	// 103 1相15次高調波電流現在値
//@	{DEF_ANAMON_SUP_104,	104,			0,		DEF_ANAMON_MDU_FUNC_104,	DEF_ANAMON_MDU_104,	DEF_ANAMON_NONMDU_FUNC_104,		DEF_ANAMON_NONMDU_104	},	// 104 1相17次高調波電流現在値
//@	{DEF_ANAMON_SUP_105,	105,			0,		DEF_ANAMON_MDU_FUNC_105,	DEF_ANAMON_MDU_105,	DEF_ANAMON_NONMDU_FUNC_105,		DEF_ANAMON_NONMDU_105	},	// 105 1相19次高調波電流現在値
//@	{DEF_ANAMON_SUP_106,	106,			0,		DEF_ANAMON_MDU_FUNC_106,	DEF_ANAMON_MDU_106,	DEF_ANAMON_NONMDU_FUNC_106,		DEF_ANAMON_NONMDU_106	},	// 106 2相9次高調波電流現在値 
//@	{DEF_ANAMON_SUP_107,	107,			0,		DEF_ANAMON_MDU_FUNC_107,	DEF_ANAMON_MDU_107,	DEF_ANAMON_NONMDU_FUNC_107,		DEF_ANAMON_NONMDU_107	},	// 107 2相11次高調波電流現在値
//@	{DEF_ANAMON_SUP_108,	108,			0,		DEF_ANAMON_MDU_FUNC_108,	DEF_ANAMON_MDU_108,	DEF_ANAMON_NONMDU_FUNC_108,		DEF_ANAMON_NONMDU_108	},	// 108 2相13次高調波電流現在値
//@	{DEF_ANAMON_SUP_109,	109,			0,		DEF_ANAMON_MDU_FUNC_109,	DEF_ANAMON_MDU_109,	DEF_ANAMON_NONMDU_FUNC_109,		DEF_ANAMON_NONMDU_109	},	// 109 2相15次高調波電流現在値
//@	{DEF_ANAMON_SUP_110,	110,			0,		DEF_ANAMON_MDU_FUNC_110,	DEF_ANAMON_MDU_110,	DEF_ANAMON_NONMDU_FUNC_110,		DEF_ANAMON_NONMDU_110	},	// 110 2相17次高調波電流現在値
//@	{DEF_ANAMON_SUP_111,	111,			0,		DEF_ANAMON_MDU_FUNC_111,	DEF_ANAMON_MDU_111,	DEF_ANAMON_NONMDU_FUNC_111,		DEF_ANAMON_NONMDU_111	},	// 111 2相19次高調波電流現在値
//@	{DEF_ANAMON_SUP_112,	112,			0,		DEF_ANAMON_MDU_FUNC_112,	DEF_ANAMON_MDU_112,	DEF_ANAMON_NONMDU_FUNC_112,		DEF_ANAMON_NONMDU_112	},	// 112 未使用
//@	{DEF_ANAMON_SUP_113,	113,			0,		DEF_ANAMON_MDU_FUNC_113,	DEF_ANAMON_MDU_113,	DEF_ANAMON_NONMDU_FUNC_113,		DEF_ANAMON_NONMDU_113	},	// 113 3相9次高調波電流現在値 
//@	{DEF_ANAMON_SUP_114,	114,			0,		DEF_ANAMON_MDU_FUNC_114,	DEF_ANAMON_MDU_114,	DEF_ANAMON_NONMDU_FUNC_114,		DEF_ANAMON_NONMDU_114	},	// 114 3相11次高調波電流現在値
//@	{DEF_ANAMON_SUP_115,	115,			0,		DEF_ANAMON_MDU_FUNC_115,	DEF_ANAMON_MDU_115,	DEF_ANAMON_NONMDU_FUNC_115,		DEF_ANAMON_NONMDU_115	},	// 115 3相13次高調波電流現在値
//@	{DEF_ANAMON_SUP_116,	116,			0,		DEF_ANAMON_MDU_FUNC_116,	DEF_ANAMON_MDU_116,	DEF_ANAMON_NONMDU_FUNC_116,		DEF_ANAMON_NONMDU_116	},	// 116 3相15次高調波電流現在値
//@	{DEF_ANAMON_SUP_117,	117,			0,		DEF_ANAMON_MDU_FUNC_117,	DEF_ANAMON_MDU_117,	DEF_ANAMON_NONMDU_FUNC_117,		DEF_ANAMON_NONMDU_117	},	// 117 3相17次高調波電流現在値
//@	{DEF_ANAMON_SUP_118,	118,			0,		DEF_ANAMON_MDU_FUNC_118,	DEF_ANAMON_MDU_118,	DEF_ANAMON_NONMDU_FUNC_118,		DEF_ANAMON_NONMDU_118	},	// 118 3相19次高調波電流現在値
//@	{DEF_ANAMON_SUP_119,	119,			0,		DEF_ANAMON_MDU_FUNC_119,	DEF_ANAMON_MDU_119,	DEF_ANAMON_NONMDU_FUNC_119,		DEF_ANAMON_NONMDU_119	},	// 119 N相9次高調波電流現在値
//@	{DEF_ANAMON_SUP_120,	120,			0,		DEF_ANAMON_MDU_FUNC_120,	DEF_ANAMON_MDU_120,	DEF_ANAMON_NONMDU_FUNC_120,		DEF_ANAMON_NONMDU_120	},	// 120 N相11次高調波電流現在値
//@	{DEF_ANAMON_SUP_121,	121,			0,		DEF_ANAMON_MDU_FUNC_121,	DEF_ANAMON_MDU_121,	DEF_ANAMON_NONMDU_FUNC_121,		DEF_ANAMON_NONMDU_121	},	// 121 N相13次高調波電流現在値
//@	{DEF_ANAMON_SUP_122,	122,			0,		DEF_ANAMON_MDU_FUNC_122,	DEF_ANAMON_MDU_122,	DEF_ANAMON_NONMDU_FUNC_122,		DEF_ANAMON_NONMDU_122	},	// 122 N相15次高調波電流現在値
//@	{DEF_ANAMON_SUP_123,	123,			0,		DEF_ANAMON_MDU_FUNC_123,	DEF_ANAMON_MDU_123,	DEF_ANAMON_NONMDU_FUNC_123,		DEF_ANAMON_NONMDU_123	},	// 123 N相17次高調波電流現在値
//@	{DEF_ANAMON_SUP_124,	124,			0,		DEF_ANAMON_MDU_FUNC_124,	DEF_ANAMON_MDU_124,	DEF_ANAMON_NONMDU_FUNC_124,		DEF_ANAMON_NONMDU_124	},	// 124 N相19次高調波電流現在値
//@	{DEF_ANAMON_SUP_125,	125,			0,		DEF_ANAMON_MDU_FUNC_125,	DEF_ANAMON_MDU_125,	DEF_ANAMON_NONMDU_FUNC_125,		DEF_ANAMON_NONMDU_125	},	// 125 未使用
//@	{DEF_ANAMON_SUP_126,	126,			0,		DEF_ANAMON_MDU_FUNC_126,	DEF_ANAMON_MDU_126,	DEF_ANAMON_NONMDU_FUNC_126,		DEF_ANAMON_NONMDU_126	},	// 126 未使用
//@	{DEF_ANAMON_SUP_127,	127,			0,		DEF_ANAMON_MDU_FUNC_127,	DEF_ANAMON_MDU_127,	DEF_ANAMON_NONMDU_FUNC_127,		DEF_ANAMON_NONMDU_127	},	// 127 未使用
//@	{DEF_ANAMON_SUP_128,	128,			0,		DEF_ANAMON_MDU_FUNC_128,	DEF_ANAMON_MDU_128,	DEF_ANAMON_NONMDU_FUNC_128,		DEF_ANAMON_NONMDU_128	},	// 128 未使用
//@	{DEF_ANAMON_SUP_129,	129,			0,		DEF_ANAMON_MDU_FUNC_129,	DEF_ANAMON_MDU_129,	DEF_ANAMON_NONMDU_FUNC_129,		DEF_ANAMON_NONMDU_129	},	// 129 未使用
//@	{DEF_ANAMON_SUP_130,	130,			0,		DEF_ANAMON_MDU_FUNC_130,	DEF_ANAMON_MDU_130,	DEF_ANAMON_NONMDU_FUNC_130,		DEF_ANAMON_NONMDU_130	},	// 130 ETR機能有無
//@	{DEF_ANAMON_SUP_131,	131,			0,		DEF_ANAMON_MDU_FUNC_131,	DEF_ANAMON_MDU_131,	DEF_ANAMON_NONMDU_FUNC_131,		DEF_ANAMON_NONMDU_131	},	// 131 設定電流
//@	{DEF_ANAMON_SUP_132,	132,			0,		DEF_ANAMON_MDU_FUNC_132,	DEF_ANAMON_MDU_132,	DEF_ANAMON_NONMDU_FUNC_132,		DEF_ANAMON_NONMDU_132	},	// 132 瞬時引きはずし電流
//@	{DEF_ANAMON_SUP_133,	133,			0,		DEF_ANAMON_MDU_FUNC_133,	DEF_ANAMON_MDU_133,	DEF_ANAMON_NONMDU_FUNC_133,		DEF_ANAMON_NONMDU_133	},	// 133 INST基準値
//@	{DEF_ANAMON_SUP_134,	134,			0,		DEF_ANAMON_MDU_FUNC_134,	DEF_ANAMON_MDU_134,	DEF_ANAMON_NONMDU_FUNC_134,		DEF_ANAMON_NONMDU_134	},	// 134 漏電感度電流設定値
//@	{DEF_ANAMON_SUP_135,	135,			0,		DEF_ANAMON_MDU_FUNC_135,	DEF_ANAMON_MDU_135,	DEF_ANAMON_NONMDU_FUNC_135,		DEF_ANAMON_NONMDU_135	},	// 135 漏電動作時間設定値
//@	{DEF_ANAMON_SUP_136,	136,			0,		DEF_ANAMON_MDU_FUNC_136,	DEF_ANAMON_MDU_136,	DEF_ANAMON_NONMDU_FUNC_136,		DEF_ANAMON_NONMDU_136	},	// 136 プレアラーム設定情報
//@	{DEF_ANAMON_SUP_137,	137,			0,		DEF_ANAMON_MDU_FUNC_137,	DEF_ANAMON_MDU_137,	DEF_ANAMON_NONMDU_FUNC_137,		DEF_ANAMON_NONMDU_137	},	// 137 PAL1ピックアップﾟ電流
//@	{DEF_ANAMON_SUP_138,	138,			0,		DEF_ANAMON_MDU_FUNC_138,	DEF_ANAMON_MDU_138,	DEF_ANAMON_NONMDU_FUNC_138,		DEF_ANAMON_NONMDU_138	},	// 138 PAL1時限設定電流
//@	{DEF_ANAMON_SUP_139,	139,			0,		DEF_ANAMON_MDU_FUNC_139,	DEF_ANAMON_MDU_139,	DEF_ANAMON_NONMDU_FUNC_139,		DEF_ANAMON_NONMDU_139	},	// 139 PAL1動作時間
//@	{DEF_ANAMON_SUP_140,	140,			0,		DEF_ANAMON_MDU_FUNC_140,	DEF_ANAMON_MDU_140,	DEF_ANAMON_NONMDU_FUNC_140,		DEF_ANAMON_NONMDU_140	},	// 140 PAL2ピックアップﾟ電流
//@	{DEF_ANAMON_SUP_141,	141,			0,		DEF_ANAMON_MDU_FUNC_141,	DEF_ANAMON_MDU_141,	DEF_ANAMON_NONMDU_FUNC_141,		DEF_ANAMON_NONMDU_141	},	// 141 PAL2時限設定電流
//@	{DEF_ANAMON_SUP_142,	142,			0,		DEF_ANAMON_MDU_FUNC_142,	DEF_ANAMON_MDU_142,	DEF_ANAMON_NONMDU_FUNC_142,		DEF_ANAMON_NONMDU_142	},	// 142 PAL2動作時間
//@	{DEF_ANAMON_SUP_143,	143,			0,		DEF_ANAMON_MDU_FUNC_143,	DEF_ANAMON_MDU_143,	DEF_ANAMON_NONMDU_FUNC_143,		DEF_ANAMON_NONMDU_143	},	// 143 エラー情報
//@	{DEF_ANAMON_SUP_144,	144,			0,		DEF_ANAMON_MDU_FUNC_144,	DEF_ANAMON_MDU_144,	DEF_ANAMON_NONMDU_FUNC_144,		DEF_ANAMON_NONMDU_144	},	// 144 未使用
//@	{DEF_ANAMON_SUP_145,	145,			0,		DEF_ANAMON_MDU_FUNC_145,	DEF_ANAMON_MDU_145,	DEF_ANAMON_NONMDU_FUNC_145,		DEF_ANAMON_NONMDU_145	},	// 145 9次高調波電流最大値
//@	{DEF_ANAMON_SUP_146,	146,			0,		DEF_ANAMON_MDU_FUNC_146,	DEF_ANAMON_MDU_146,	DEF_ANAMON_NONMDU_FUNC_146,		DEF_ANAMON_NONMDU_146	},	// 146 上記発生年
//@	{DEF_ANAMON_SUP_147,	147,			0,		DEF_ANAMON_MDU_FUNC_147,	DEF_ANAMON_MDU_147,	DEF_ANAMON_NONMDU_FUNC_147,		DEF_ANAMON_NONMDU_147	},	// 147 上記発生月日
//@	{DEF_ANAMON_SUP_148,	148,			0,		DEF_ANAMON_MDU_FUNC_148,	DEF_ANAMON_MDU_148,	DEF_ANAMON_NONMDU_FUNC_148,		DEF_ANAMON_NONMDU_148	},	// 148 上記発生時分
//@	{DEF_ANAMON_SUP_149,	149,			0,		DEF_ANAMON_MDU_FUNC_149,	DEF_ANAMON_MDU_149,	DEF_ANAMON_NONMDU_FUNC_149,		DEF_ANAMON_NONMDU_149	},	// 149 11次高調波電流最大値
//@	{DEF_ANAMON_SUP_150,	150,			0,		DEF_ANAMON_MDU_FUNC_150,	DEF_ANAMON_MDU_150,	DEF_ANAMON_NONMDU_FUNC_150,		DEF_ANAMON_NONMDU_150	},	// 150 上記発生年
//@	{DEF_ANAMON_SUP_151,	151,			0,		DEF_ANAMON_MDU_FUNC_151,	DEF_ANAMON_MDU_151,	DEF_ANAMON_NONMDU_FUNC_151,		DEF_ANAMON_NONMDU_151	},	// 151 上記発生月日
//@	{DEF_ANAMON_SUP_152,	152,			0,		DEF_ANAMON_MDU_FUNC_152,	DEF_ANAMON_MDU_152,	DEF_ANAMON_NONMDU_FUNC_152,		DEF_ANAMON_NONMDU_152	},	// 152 上記発生時分
//@	{DEF_ANAMON_SUP_153,	153,			0,		DEF_ANAMON_MDU_FUNC_153,	DEF_ANAMON_MDU_153,	DEF_ANAMON_NONMDU_FUNC_153,		DEF_ANAMON_NONMDU_153	},	// 153 13次高調波電流最大値
//@	{DEF_ANAMON_SUP_154,	154,			0,		DEF_ANAMON_MDU_FUNC_154,	DEF_ANAMON_MDU_154,	DEF_ANAMON_NONMDU_FUNC_154,		DEF_ANAMON_NONMDU_154	},	// 154 上記発生年
//@	{DEF_ANAMON_SUP_155,	155,			0,		DEF_ANAMON_MDU_FUNC_155,	DEF_ANAMON_MDU_155,	DEF_ANAMON_NONMDU_FUNC_155,		DEF_ANAMON_NONMDU_155	},	// 155 上記発生月日
//@	{DEF_ANAMON_SUP_156,	156,			0,		DEF_ANAMON_MDU_FUNC_156,	DEF_ANAMON_MDU_156,	DEF_ANAMON_NONMDU_FUNC_156,		DEF_ANAMON_NONMDU_156	},	// 156 上記発生時分
//@	{DEF_ANAMON_SUP_157,	157,			0,		DEF_ANAMON_MDU_FUNC_157,	DEF_ANAMON_MDU_157,	DEF_ANAMON_NONMDU_FUNC_157,		DEF_ANAMON_NONMDU_157	},	// 157 15次高調波電流最大値
//@	{DEF_ANAMON_SUP_158,	158,			0,		DEF_ANAMON_MDU_FUNC_158,	DEF_ANAMON_MDU_158,	DEF_ANAMON_NONMDU_FUNC_158,		DEF_ANAMON_NONMDU_158	},	// 158 上記発生年
//@	{DEF_ANAMON_SUP_159,	159,			0,		DEF_ANAMON_MDU_FUNC_159,	DEF_ANAMON_MDU_159,	DEF_ANAMON_NONMDU_FUNC_159,		DEF_ANAMON_NONMDU_159	},	// 159 上記発生月日
//@	{DEF_ANAMON_SUP_160,	160,			0,		DEF_ANAMON_MDU_FUNC_160,	DEF_ANAMON_MDU_160,	DEF_ANAMON_NONMDU_FUNC_160,		DEF_ANAMON_NONMDU_160	},	// 160 上記発生時分
//@	{DEF_ANAMON_SUP_161,	161,			0,		DEF_ANAMON_MDU_FUNC_161,	DEF_ANAMON_MDU_161,	DEF_ANAMON_NONMDU_FUNC_161,		DEF_ANAMON_NONMDU_161	},	// 161 17次高調波電流最大値
//@	{DEF_ANAMON_SUP_162,	162,			0,		DEF_ANAMON_MDU_FUNC_162,	DEF_ANAMON_MDU_162,	DEF_ANAMON_NONMDU_FUNC_162,		DEF_ANAMON_NONMDU_162	},	// 162 上記発生年
//@	{DEF_ANAMON_SUP_163,	163,			0,		DEF_ANAMON_MDU_FUNC_163,	DEF_ANAMON_MDU_163,	DEF_ANAMON_NONMDU_FUNC_163,		DEF_ANAMON_NONMDU_163	},	// 163 上記発生月日
//@	{DEF_ANAMON_SUP_164,	164,			0,		DEF_ANAMON_MDU_FUNC_164,	DEF_ANAMON_MDU_164,	DEF_ANAMON_NONMDU_FUNC_164,		DEF_ANAMON_NONMDU_164	},	// 164 上記発生時分
//@	{DEF_ANAMON_SUP_165,	165,			0,		DEF_ANAMON_MDU_FUNC_165,	DEF_ANAMON_MDU_165,	DEF_ANAMON_NONMDU_FUNC_165,		DEF_ANAMON_NONMDU_165	},	// 165 19次高調波電流最大値
//@	{DEF_ANAMON_SUP_166,	166,			0,		DEF_ANAMON_MDU_FUNC_166,	DEF_ANAMON_MDU_166,	DEF_ANAMON_NONMDU_FUNC_166,		DEF_ANAMON_NONMDU_166	},	// 166 上記発生年
//@	{DEF_ANAMON_SUP_167,	167,			0,		DEF_ANAMON_MDU_FUNC_167,	DEF_ANAMON_MDU_167,	DEF_ANAMON_NONMDU_FUNC_167,		DEF_ANAMON_NONMDU_167	},	// 167 上記発生月日
//@	{DEF_ANAMON_SUP_168,	168,			0,		DEF_ANAMON_MDU_FUNC_168,	DEF_ANAMON_MDU_168,	DEF_ANAMON_NONMDU_FUNC_168,		DEF_ANAMON_NONMDU_168	},	// 168 上記発生時分
//@	{DEF_ANAMON_SUP_169,	169,			0,		DEF_ANAMON_MDU_FUNC_169,	DEF_ANAMON_MDU_169,	DEF_ANAMON_NONMDU_FUNC_169,		DEF_ANAMON_NONMDU_169	},	// 169 高調波含有漏洩電流現在値
//@	{DEF_ANAMON_SUP_170,	170,			0,		DEF_ANAMON_MDU_FUNC_170,	DEF_ANAMON_MDU_170,	DEF_ANAMON_NONMDU_FUNC_170,		DEF_ANAMON_NONMDU_170	},	// 170 高調波含有漏洩電流デマンド値
//@	{DEF_ANAMON_SUP_171,	171,			0,		DEF_ANAMON_MDU_FUNC_171,	DEF_ANAMON_MDU_171,	DEF_ANAMON_NONMDU_FUNC_171,		DEF_ANAMON_NONMDU_171	},	// 171 高調波含有漏洩電流デマンド最大値
//@	{DEF_ANAMON_SUP_172,	172,			0,		DEF_ANAMON_MDU_FUNC_172,	DEF_ANAMON_MDU_172,	DEF_ANAMON_NONMDU_FUNC_172,		DEF_ANAMON_NONMDU_172	},	// 172 上記発生年
//@	{DEF_ANAMON_SUP_173,	173,			0,		DEF_ANAMON_MDU_FUNC_173,	DEF_ANAMON_MDU_173,	DEF_ANAMON_NONMDU_FUNC_173,		DEF_ANAMON_NONMDU_173	},	// 173 上記発生月日
//@	{DEF_ANAMON_SUP_174,	174,			0,		DEF_ANAMON_MDU_FUNC_174,	DEF_ANAMON_MDU_174,	DEF_ANAMON_NONMDU_FUNC_174,		DEF_ANAMON_NONMDU_174	},	// 174 上記発生時分
//@	{DEF_ANAMON_SUP_175,	175,			0,		DEF_ANAMON_MDU_FUNC_175,	DEF_ANAMON_MDU_175,	DEF_ANAMON_NONMDU_FUNC_175,		DEF_ANAMON_NONMDU_175	},	// 175 1相基本波電流現在値
//@	{DEF_ANAMON_SUP_176,	176,			0,		DEF_ANAMON_MDU_FUNC_176,	DEF_ANAMON_MDU_176,	DEF_ANAMON_NONMDU_FUNC_176,		DEF_ANAMON_NONMDU_176	},	// 176 2相基本波電流現在値
//@	{DEF_ANAMON_SUP_177,	177,			0,		DEF_ANAMON_MDU_FUNC_177,	DEF_ANAMON_MDU_177,	DEF_ANAMON_NONMDU_FUNC_177,		DEF_ANAMON_NONMDU_177	},	// 177 3相基本波電流現在値
//@	{DEF_ANAMON_SUP_178,	178,			0,		DEF_ANAMON_MDU_FUNC_178,	DEF_ANAMON_MDU_178,	DEF_ANAMON_NONMDU_FUNC_178,		DEF_ANAMON_NONMDU_178	},	// 178 N相基本波電流現在値
//@	{DEF_ANAMON_SUP_179,	179,			0,		DEF_ANAMON_MDU_FUNC_179,	DEF_ANAMON_MDU_179,	DEF_ANAMON_NONMDU_FUNC_179,		DEF_ANAMON_NONMDU_179	},	// 179 基本波電流最大値
//@	{DEF_ANAMON_SUP_180,	180,			0,		DEF_ANAMON_MDU_FUNC_180,	DEF_ANAMON_MDU_180,	DEF_ANAMON_NONMDU_FUNC_180,		DEF_ANAMON_NONMDU_180	},	// 180 過電流引きはずし設定情報
//@	{DEF_ANAMON_SUP_181,	181,			0,		DEF_ANAMON_MDU_FUNC_181,	DEF_ANAMON_MDU_181,	DEF_ANAMON_NONMDU_FUNC_181,		DEF_ANAMON_NONMDU_181	},	// 181 STDピックアップﾟ電流
//@	{DEF_ANAMON_SUP_182,	182,			0,		DEF_ANAMON_MDU_FUNC_182,	DEF_ANAMON_MDU_182,	DEF_ANAMON_NONMDU_FUNC_182,		DEF_ANAMON_NONMDU_182	},	// 182 STD動作時間
//@	{DEF_ANAMON_SUP_183,	183,			0,		DEF_ANAMON_MDU_FUNC_183,	DEF_ANAMON_MDU_183,	DEF_ANAMON_NONMDU_FUNC_183,		DEF_ANAMON_NONMDU_183	},	// 183 GFRピックアップ電流
//@	{DEF_ANAMON_SUP_184,	184,			0,		DEF_ANAMON_MDU_FUNC_184,	DEF_ANAMON_MDU_184,	DEF_ANAMON_NONMDU_FUNC_184,		DEF_ANAMON_NONMDU_184	},	// 184 GFR動作時間
//@	{DEF_ANAMON_SUP_185,	185,			0,		DEF_ANAMON_MDU_FUNC_185,	DEF_ANAMON_MDU_185,	DEF_ANAMON_NONMDU_FUNC_185,		DEF_ANAMON_NONMDU_185	},	// 185 LTD時限設定電流
//@	{DEF_ANAMON_SUP_186,	186,			0,		DEF_ANAMON_MDU_FUNC_186,	DEF_ANAMON_MDU_186,	DEF_ANAMON_NONMDU_FUNC_186,		DEF_ANAMON_NONMDU_186	},	// 186 LTD動作時間
//@	{DEF_ANAMON_SUP_187,	187,			0,		DEF_ANAMON_MDU_FUNC_187,	DEF_ANAMON_MDU_187,	DEF_ANAMON_NONMDU_FUNC_187,		DEF_ANAMON_NONMDU_187	},	// 187 未使用
//@	{DEF_ANAMON_SUP_188,	188,			0,		DEF_ANAMON_MDU_FUNC_188,	DEF_ANAMON_MDU_188,	DEF_ANAMON_NONMDU_FUNC_188,		DEF_ANAMON_NONMDU_188	},	// 188 総合高調波電流デマンド最大値
//@	{DEF_ANAMON_SUP_189,	189,			0,		DEF_ANAMON_MDU_FUNC_189,	DEF_ANAMON_MDU_189,	DEF_ANAMON_NONMDU_FUNC_189,		DEF_ANAMON_NONMDU_189	},	// 189 上記発生年
//@	{DEF_ANAMON_SUP_190,	190,			0,		DEF_ANAMON_MDU_FUNC_190,	DEF_ANAMON_MDU_190,	DEF_ANAMON_NONMDU_FUNC_190,		DEF_ANAMON_NONMDU_190	},	// 190 上記発生月日
//@	{DEF_ANAMON_SUP_191,	191,			0,		DEF_ANAMON_MDU_FUNC_191,	DEF_ANAMON_MDU_191,	DEF_ANAMON_NONMDU_FUNC_191,		DEF_ANAMON_NONMDU_191	},	// 191 上記発生時分
//@	{DEF_ANAMON_SUP_192,	192,			0,		DEF_ANAMON_MDU_FUNC_192,	DEF_ANAMON_MDU_192,	DEF_ANAMON_NONMDU_FUNC_192,		DEF_ANAMON_NONMDU_192	},	// 192 未使用
//@	{DEF_ANAMON_SUP_193,	193,			0,		DEF_ANAMON_MDU_FUNC_193,	DEF_ANAMON_MDU_193,	DEF_ANAMON_NONMDU_FUNC_193,		DEF_ANAMON_NONMDU_193	},	// 193 未使用
//@	{DEF_ANAMON_SUP_194,	194,			0,		DEF_ANAMON_MDU_FUNC_194,	DEF_ANAMON_MDU_194,	DEF_ANAMON_NONMDU_FUNC_194,		DEF_ANAMON_NONMDU_194	},	// 194 1相総合高調波電流デマンド値
//@	{DEF_ANAMON_SUP_195,	195,			0,		DEF_ANAMON_MDU_FUNC_195,	DEF_ANAMON_MDU_195,	DEF_ANAMON_NONMDU_FUNC_195,		DEF_ANAMON_NONMDU_195	},	// 195 2相総合高調波電流デマンド値
//@	{DEF_ANAMON_SUP_196,	196,			0,		DEF_ANAMON_MDU_FUNC_196,	DEF_ANAMON_MDU_196,	DEF_ANAMON_NONMDU_FUNC_196,		DEF_ANAMON_NONMDU_196	},	// 196 3相総合高調波電流デマンド値
//@	{DEF_ANAMON_SUP_197,	197,			0,		DEF_ANAMON_MDU_FUNC_197,	DEF_ANAMON_MDU_197,	DEF_ANAMON_NONMDU_FUNC_197,		DEF_ANAMON_NONMDU_197	},	// 197 N相総合高調波電流デマンド値
//@	{DEF_ANAMON_SUP_198,	198,			0,		DEF_ANAMON_MDU_FUNC_198,	DEF_ANAMON_MDU_198,	DEF_ANAMON_NONMDU_FUNC_198,		DEF_ANAMON_NONMDU_198	},	// 198 1相総合高調波電流現在値
//@	{DEF_ANAMON_SUP_199,	199,			0,		DEF_ANAMON_MDU_FUNC_199,	DEF_ANAMON_MDU_199,	DEF_ANAMON_NONMDU_FUNC_199,		DEF_ANAMON_NONMDU_199	},	// 199 2相総合高調波電流現在値
//@	{DEF_ANAMON_SUP_200,	200,			0,		DEF_ANAMON_MDU_FUNC_200,	DEF_ANAMON_MDU_200,	DEF_ANAMON_NONMDU_FUNC_200,		DEF_ANAMON_NONMDU_200	},	// 200 3相総合高調波電流現在値
//@	{DEF_ANAMON_SUP_201,	201,			0,		DEF_ANAMON_MDU_FUNC_201,	DEF_ANAMON_MDU_201,	DEF_ANAMON_NONMDU_FUNC_201,		DEF_ANAMON_NONMDU_201	},	// 201 N相総合高調波電流現在値
//@	{DEF_ANAMON_SUP_202,	202,			0,		DEF_ANAMON_MDU_FUNC_202,	DEF_ANAMON_MDU_202,	DEF_ANAMON_NONMDU_FUNC_202,		DEF_ANAMON_NONMDU_202	},	// 202 1相3次高調波電流現在値
//@	{DEF_ANAMON_SUP_203,	203,			0,		DEF_ANAMON_MDU_FUNC_203,	DEF_ANAMON_MDU_203,	DEF_ANAMON_NONMDU_FUNC_203,		DEF_ANAMON_NONMDU_203	},	// 203 1相5次高調波電流現在値
//@	{DEF_ANAMON_SUP_204,	204,			0,		DEF_ANAMON_MDU_FUNC_204,	DEF_ANAMON_MDU_204,	DEF_ANAMON_NONMDU_FUNC_204,		DEF_ANAMON_NONMDU_204	},	// 204 1相7次高調波電流現在値
//@	{DEF_ANAMON_SUP_205,	205,			0,		DEF_ANAMON_MDU_FUNC_205,	DEF_ANAMON_MDU_205,	DEF_ANAMON_NONMDU_FUNC_205,		DEF_ANAMON_NONMDU_205	},	// 205 2相3次高調波電流現在値
//@	{DEF_ANAMON_SUP_206,	206,			0,		DEF_ANAMON_MDU_FUNC_206,	DEF_ANAMON_MDU_206,	DEF_ANAMON_NONMDU_FUNC_206,		DEF_ANAMON_NONMDU_206	},	// 206 2相5次高調波電流現在値
//@	{DEF_ANAMON_SUP_207,	207,			0,		DEF_ANAMON_MDU_FUNC_207,	DEF_ANAMON_MDU_207,	DEF_ANAMON_NONMDU_FUNC_207,		DEF_ANAMON_NONMDU_207	},	// 207 2相7次高調波電流現在値
//@	{DEF_ANAMON_SUP_208,	208,			0,		DEF_ANAMON_MDU_FUNC_208,	DEF_ANAMON_MDU_208,	DEF_ANAMON_NONMDU_FUNC_208,		DEF_ANAMON_NONMDU_208	},	// 208 3相3次高調波電流現在値
//@	{DEF_ANAMON_SUP_209,	209,			0,		DEF_ANAMON_MDU_FUNC_209,	DEF_ANAMON_MDU_209,	DEF_ANAMON_NONMDU_FUNC_209,		DEF_ANAMON_NONMDU_209	},	// 209 3相5次高調波電流現在値
//@	{DEF_ANAMON_SUP_210,	210,			0,		DEF_ANAMON_MDU_FUNC_210,	DEF_ANAMON_MDU_210,	DEF_ANAMON_NONMDU_FUNC_210,		DEF_ANAMON_NONMDU_210	},	// 210 3相7次高調波電流現在値
//@	{DEF_ANAMON_SUP_211,	211,			0,		DEF_ANAMON_MDU_FUNC_211,	DEF_ANAMON_MDU_211,	DEF_ANAMON_NONMDU_FUNC_211,		DEF_ANAMON_NONMDU_211	},	// 211 N相3次高調波電流現在値
//@	{DEF_ANAMON_SUP_212,	212,			0,		DEF_ANAMON_MDU_FUNC_212,	DEF_ANAMON_MDU_212,	DEF_ANAMON_NONMDU_FUNC_212,		DEF_ANAMON_NONMDU_212	},	// 212 N相5次高調波電流現在値
//@	{DEF_ANAMON_SUP_213,	213,			0,		DEF_ANAMON_MDU_FUNC_213,	DEF_ANAMON_MDU_213,	DEF_ANAMON_NONMDU_FUNC_213,		DEF_ANAMON_NONMDU_213	},	// 213 N相7次高調波電流現在値
//@	{DEF_ANAMON_SUP_214,	214,			0,		DEF_ANAMON_MDU_FUNC_214,	DEF_ANAMON_MDU_214,	DEF_ANAMON_NONMDU_FUNC_214,		DEF_ANAMON_NONMDU_214	},	// 214 3次高調波電流最大値
//@	{DEF_ANAMON_SUP_215,	215,			0,		DEF_ANAMON_MDU_FUNC_215,	DEF_ANAMON_MDU_215,	DEF_ANAMON_NONMDU_FUNC_215,		DEF_ANAMON_NONMDU_215	},	// 215 上記発生年
//@	{DEF_ANAMON_SUP_216,	216,			0,		DEF_ANAMON_MDU_FUNC_216,	DEF_ANAMON_MDU_216,	DEF_ANAMON_NONMDU_FUNC_216,		DEF_ANAMON_NONMDU_216	},	// 216 上記発生月日
//@	{DEF_ANAMON_SUP_217,	217,			0,		DEF_ANAMON_MDU_FUNC_217,	DEF_ANAMON_MDU_217,	DEF_ANAMON_NONMDU_FUNC_217,		DEF_ANAMON_NONMDU_217	},	// 217 上記発生時分
//@	{DEF_ANAMON_SUP_218,	218,			0,		DEF_ANAMON_MDU_FUNC_218,	DEF_ANAMON_MDU_218,	DEF_ANAMON_NONMDU_FUNC_218,		DEF_ANAMON_NONMDU_218	},	// 218 5次高調波電流最大値
//@	{DEF_ANAMON_SUP_219,	219,			0,		DEF_ANAMON_MDU_FUNC_219,	DEF_ANAMON_MDU_219,	DEF_ANAMON_NONMDU_FUNC_219,		DEF_ANAMON_NONMDU_219	},	// 219 上記発生年
//@	{DEF_ANAMON_SUP_220,	220,			0,		DEF_ANAMON_MDU_FUNC_220,	DEF_ANAMON_MDU_220,	DEF_ANAMON_NONMDU_FUNC_220,		DEF_ANAMON_NONMDU_220	},	// 220 上記発生月日
//@	{DEF_ANAMON_SUP_221,	221,			0,		DEF_ANAMON_MDU_FUNC_221,	DEF_ANAMON_MDU_221,	DEF_ANAMON_NONMDU_FUNC_221,		DEF_ANAMON_NONMDU_221	},	// 221 上記発生時分
//@	{DEF_ANAMON_SUP_222,	222,			0,		DEF_ANAMON_MDU_FUNC_222,	DEF_ANAMON_MDU_222,	DEF_ANAMON_NONMDU_FUNC_222,		DEF_ANAMON_NONMDU_222	},	// 222 7次高調波電流最大値
//@	{DEF_ANAMON_SUP_223,	223,			0,		DEF_ANAMON_MDU_FUNC_223,	DEF_ANAMON_MDU_223,	DEF_ANAMON_NONMDU_FUNC_223,		DEF_ANAMON_NONMDU_223	},	// 223 上記発生年
//@	{DEF_ANAMON_SUP_224,	224,			0,		DEF_ANAMON_MDU_FUNC_224,	DEF_ANAMON_MDU_224,	DEF_ANAMON_NONMDU_FUNC_224,		DEF_ANAMON_NONMDU_224	},	// 224 上記発生月日
//@	{DEF_ANAMON_SUP_225,	225,			0,		DEF_ANAMON_MDU_FUNC_225,	DEF_ANAMON_MDU_225,	DEF_ANAMON_NONMDU_FUNC_225,		DEF_ANAMON_NONMDU_225	},	// 225 上記発生時分
//@	{DEF_ANAMON_SUP_226,	226,			0,		DEF_ANAMON_MDU_FUNC_226,	DEF_ANAMON_MDU_226,	DEF_ANAMON_NONMDU_FUNC_226,		DEF_ANAMON_NONMDU_226	},	// 226 未使用(電力デマンド最小値)
//@	{DEF_ANAMON_SUP_227,	227,			0,		DEF_ANAMON_MDU_FUNC_227,	DEF_ANAMON_MDU_227,	DEF_ANAMON_NONMDU_FUNC_227,		DEF_ANAMON_NONMDU_227	},	// 227 未使用
//@	{DEF_ANAMON_SUP_228,	228,			0,		DEF_ANAMON_MDU_FUNC_228,	DEF_ANAMON_MDU_228,	DEF_ANAMON_NONMDU_FUNC_228,		DEF_ANAMON_NONMDU_228	},	// 228 未使用
//@	{DEF_ANAMON_SUP_229,	229,			0,		DEF_ANAMON_MDU_FUNC_229,	DEF_ANAMON_MDU_229,	DEF_ANAMON_NONMDU_FUNC_229,		DEF_ANAMON_NONMDU_229	},	// 229 未使用
//@	{DEF_ANAMON_SUP_230,	230,			0,		DEF_ANAMON_MDU_FUNC_230,	DEF_ANAMON_MDU_230,	DEF_ANAMON_NONMDU_FUNC_230,		DEF_ANAMON_NONMDU_230	},	// 230 未使用(漏洩電流デマンド最小値)
//@	{DEF_ANAMON_SUP_231,	231,			0,		DEF_ANAMON_MDU_FUNC_231,	DEF_ANAMON_MDU_231,	DEF_ANAMON_NONMDU_FUNC_231,		DEF_ANAMON_NONMDU_231	},	// 231 未使用
//@	{DEF_ANAMON_SUP_232,	232,			0,		DEF_ANAMON_MDU_FUNC_232,	DEF_ANAMON_MDU_232,	DEF_ANAMON_NONMDU_FUNC_232,		DEF_ANAMON_NONMDU_232	},	// 232 未使用
//@	{DEF_ANAMON_SUP_233,	233,			0,		DEF_ANAMON_MDU_FUNC_233,	DEF_ANAMON_MDU_233,	DEF_ANAMON_NONMDU_FUNC_233,		DEF_ANAMON_NONMDU_233	},	// 233 未使用
//@	{DEF_ANAMON_SUP_234,	234,			0,		DEF_ANAMON_MDU_FUNC_234,	DEF_ANAMON_MDU_234,	DEF_ANAMON_NONMDU_FUNC_234,		DEF_ANAMON_NONMDU_234	},	// 234 未使用(高調波含有漏洩電流ﾃﾞﾏﾝﾄﾞ最小値)
//@	{DEF_ANAMON_SUP_235,	235,			0,		DEF_ANAMON_MDU_FUNC_235,	DEF_ANAMON_MDU_235,	DEF_ANAMON_NONMDU_FUNC_235,		DEF_ANAMON_NONMDU_235	},	// 235 アラーム設定情報
//@	{DEF_ANAMON_SUP_236,	236,			0,		DEF_ANAMON_MDU_FUNC_236,	DEF_ANAMON_MDU_236,	DEF_ANAMON_NONMDU_FUNC_236,		DEF_ANAMON_NONMDU_236	},	// 236 電流デマンド設定値
//@	{DEF_ANAMON_SUP_237,	237,			0,		DEF_ANAMON_MDU_FUNC_237,	DEF_ANAMON_MDU_237,	DEF_ANAMON_NONMDU_FUNC_237,		DEF_ANAMON_NONMDU_237	},	// 237 電流デマンド時限設定
//@	{DEF_ANAMON_SUP_238,	238,			0,		DEF_ANAMON_MDU_FUNC_238,	DEF_ANAMON_MDU_238,	DEF_ANAMON_NONMDU_FUNC_238,		DEF_ANAMON_NONMDU_238	},	// 238 不平衡アラーム設定
//@	{DEF_ANAMON_SUP_239,	239,			0,		DEF_ANAMON_MDU_FUNC_239,	DEF_ANAMON_MDU_239,	DEF_ANAMON_NONMDU_FUNC_239,		DEF_ANAMON_NONMDU_239	},	// 239 不平衡アラーム動作時間
//@	{DEF_ANAMON_SUP_240,	240,			0,		DEF_ANAMON_MDU_FUNC_240,	DEF_ANAMON_MDU_240,	DEF_ANAMON_NONMDU_FUNC_240,		DEF_ANAMON_NONMDU_240	},	// 240 欠相アラーム設定
//@	{DEF_ANAMON_SUP_241,	241,			0,		DEF_ANAMON_MDU_FUNC_241,	DEF_ANAMON_MDU_241,	DEF_ANAMON_NONMDU_FUNC_241,		DEF_ANAMON_NONMDU_241	},	// 241 欠相アラーム動作時間
//@	{DEF_ANAMON_SUP_242,	242,			0,		DEF_ANAMON_MDU_FUNC_242,	DEF_ANAMON_MDU_242,	DEF_ANAMON_NONMDU_FUNC_242,		DEF_ANAMON_NONMDU_242	},	// 242 TALピックアップ温度
//@	{DEF_ANAMON_SUP_243,	243,			0,		DEF_ANAMON_MDU_FUNC_243,	DEF_ANAMON_MDU_243,	DEF_ANAMON_NONMDU_FUNC_243,		DEF_ANAMON_NONMDU_243	},	// 243 TAL動作時間
//@	{DEF_ANAMON_SUP_244,	244,			0,		DEF_ANAMON_MDU_FUNC_244,	DEF_ANAMON_MDU_244,	DEF_ANAMON_NONMDU_FUNC_244,		DEF_ANAMON_NONMDU_244	},	// 244 EPAL感度電流
//@	{DEF_ANAMON_SUP_245,	245,			0,		DEF_ANAMON_MDU_FUNC_245,	DEF_ANAMON_MDU_245,	DEF_ANAMON_NONMDU_FUNC_245,		DEF_ANAMON_NONMDU_245	},	// 245 EPAL動作時間
//@	{DEF_ANAMON_SUP_246,	246,			0,		DEF_ANAMON_MDU_FUNC_246,	DEF_ANAMON_MDU_246,	DEF_ANAMON_NONMDU_FUNC_246,		DEF_ANAMON_NONMDU_246	},	// 246 未使用
//@	{DEF_ANAMON_SUP_247,	247,			0,		DEF_ANAMON_MDU_FUNC_247,	DEF_ANAMON_MDU_247,	DEF_ANAMON_NONMDU_FUNC_247,		DEF_ANAMON_NONMDU_247	},	// 247 電力現在値（小数2桁、3桁）
//@	{DEF_ANAMON_SUP_248,	248,			0,		DEF_ANAMON_MDU_FUNC_248,	DEF_ANAMON_MDU_248,	DEF_ANAMON_NONMDU_FUNC_248,		DEF_ANAMON_NONMDU_248	},	// 248 未使用
//@	{DEF_ANAMON_SUP_249,	249,			0,		DEF_ANAMON_MDU_FUNC_249,	DEF_ANAMON_MDU_249,	DEF_ANAMON_NONMDU_FUNC_249,		DEF_ANAMON_NONMDU_249	},	// 249 未使用
//@	{DEF_ANAMON_SUP_250,	250,			0,		DEF_ANAMON_MDU_FUNC_250,	DEF_ANAMON_MDU_250,	DEF_ANAMON_NONMDU_FUNC_250,		DEF_ANAMON_NONMDU_250	},	// 250 未使用
//@	{DEF_ANAMON_SUP_251,	251,			0,		DEF_ANAMON_MDU_FUNC_251,	DEF_ANAMON_MDU_251,	DEF_ANAMON_NONMDU_FUNC_251,		DEF_ANAMON_NONMDU_251	},	// 251 無効電力現在値（小数2桁、3桁）
//@	{DEF_ANAMON_SUP_252,	252,			0,		DEF_ANAMON_MDU_FUNC_252,	DEF_ANAMON_MDU_252,	DEF_ANAMON_NONMDU_FUNC_252,		DEF_ANAMON_NONMDU_252	},	// 252 未使用
//@	{DEF_ANAMON_SUP_253,	253,			0,		DEF_ANAMON_MDU_FUNC_253,	DEF_ANAMON_MDU_253,	DEF_ANAMON_NONMDU_FUNC_253,		DEF_ANAMON_NONMDU_253	},	// 253 未使用
//@	{DEF_ANAMON_SUP_254,	254,			0,		DEF_ANAMON_MDU_FUNC_254,	DEF_ANAMON_MDU_254,	DEF_ANAMON_NONMDU_FUNC_254,		DEF_ANAMON_NONMDU_254	},	// 254 B/NET接続有無設定値
//@	{DEF_ANAMON_SUP_255,	255,			0,		DEF_ANAMON_MDU_FUNC_255,	DEF_ANAMON_MDU_255,	DEF_ANAMON_NONMDU_FUNC_255,		DEF_ANAMON_NONMDU_255	},	// 255 上下限監視要否設定値
//@	{(ushort)BNET_TBL_END,	BNET_TBL_END,	0,		(Settbl)dummy_err,			(int *)NULL,		(Settbl)dummy_err,				(int *)NULL				}	// 終了コード

	{DEF_ANAMON_SUP_000,	0,				0,		DEF_ANAMON_MDU_FUNC_000,	DEF_ANAMON_MDU_000,	DEF_ANAMON_NONMDU_FUNC_000,		DEF_ANAMON_NONMDU_000,	COM_VER1		},	// 000 未使用
	{DEF_ANAMON_SUP_001,	1,				0,		DEF_ANAMON_MDU_FUNC_001,	DEF_ANAMON_MDU_001,	DEF_ANAMON_NONMDU_FUNC_001,		DEF_ANAMON_NONMDU_001,	COM_VER1		},	// 001 事故電流
	{DEF_ANAMON_SUP_002,	2,				0,		DEF_ANAMON_MDU_FUNC_002,	DEF_ANAMON_MDU_002,	DEF_ANAMON_NONMDU_FUNC_002,		DEF_ANAMON_NONMDU_002,	COM_VER1		},	// 002 1相電流現在値
	{DEF_ANAMON_SUP_003,	3,				0,		DEF_ANAMON_MDU_FUNC_003,	DEF_ANAMON_MDU_003,	DEF_ANAMON_NONMDU_FUNC_003,		DEF_ANAMON_NONMDU_003,	COM_VER1		},	// 003 2相電流現在値
	{DEF_ANAMON_SUP_004,	4,				0,		DEF_ANAMON_MDU_FUNC_004,	DEF_ANAMON_MDU_004,	DEF_ANAMON_NONMDU_FUNC_004,		DEF_ANAMON_NONMDU_004,	COM_VER1		},	// 004 3相電流現在値
	{DEF_ANAMON_SUP_005,	5,				0,		DEF_ANAMON_MDU_FUNC_005,	DEF_ANAMON_MDU_005,	DEF_ANAMON_NONMDU_FUNC_005,		DEF_ANAMON_NONMDU_005,	COM_VER1		},	// 005 N相電流現在値
	{DEF_ANAMON_SUP_006,	6,				0,		DEF_ANAMON_MDU_FUNC_006,	DEF_ANAMON_MDU_006,	DEF_ANAMON_NONMDU_FUNC_006,		DEF_ANAMON_NONMDU_006,	COM_VER1		},	// 006 1-2相間電圧現在値
	{DEF_ANAMON_SUP_007,	7,				0,		DEF_ANAMON_MDU_FUNC_007,	DEF_ANAMON_MDU_007,	DEF_ANAMON_NONMDU_FUNC_007,		DEF_ANAMON_NONMDU_007,	COM_VER1		},	// 007 2-3相間電圧現在値
	{DEF_ANAMON_SUP_008,	8,				0,		DEF_ANAMON_MDU_FUNC_008,	DEF_ANAMON_MDU_008,	DEF_ANAMON_NONMDU_FUNC_008,		DEF_ANAMON_NONMDU_008,	COM_VER1		},	// 008 3-1相間電圧現在値
	{DEF_ANAMON_SUP_009,	9,				0,		DEF_ANAMON_MDU_FUNC_009,	DEF_ANAMON_MDU_009,	DEF_ANAMON_NONMDU_FUNC_009,		DEF_ANAMON_NONMDU_009,	COM_VER1		},	// 009 未使用
	{DEF_ANAMON_SUP_010,	10,				0,		DEF_ANAMON_MDU_FUNC_010,	DEF_ANAMON_MDU_010,	DEF_ANAMON_NONMDU_FUNC_010,		DEF_ANAMON_NONMDU_010,	COM_VER1		},	// 010 未使用
	{DEF_ANAMON_SUP_011,	11,				0,		DEF_ANAMON_MDU_FUNC_011,	DEF_ANAMON_MDU_011,	DEF_ANAMON_NONMDU_FUNC_011,		DEF_ANAMON_NONMDU_011,	COM_VER1		},	// 011 漏洩電流現在値
	{DEF_ANAMON_SUP_012,	12,				0,		DEF_ANAMON_MDU_FUNC_012,	DEF_ANAMON_MDU_012,	DEF_ANAMON_NONMDU_FUNC_012,		DEF_ANAMON_NONMDU_012,	COM_VER1		},	// 012 漏洩電流デマンド値
	{DEF_ANAMON_SUP_013,	13,				0,		DEF_ANAMON_MDU_FUNC_013,	DEF_ANAMON_MDU_013,	DEF_ANAMON_NONMDU_FUNC_013,		DEF_ANAMON_NONMDU_013,	COM_VER1		},	// 013 漏洩電流デマンド最大値
	{DEF_ANAMON_SUP_014,	14,				0,		DEF_ANAMON_MDU_FUNC_014,	DEF_ANAMON_MDU_014,	DEF_ANAMON_NONMDU_FUNC_014,		DEF_ANAMON_NONMDU_014,	COM_VER1		},	// 014 上記発生年
	{DEF_ANAMON_SUP_015,	15,				0,		DEF_ANAMON_MDU_FUNC_015,	DEF_ANAMON_MDU_015,	DEF_ANAMON_NONMDU_FUNC_015,		DEF_ANAMON_NONMDU_015,	COM_VER1		},	// 015 上記発生月日
	{DEF_ANAMON_SUP_016,	16,				0,		DEF_ANAMON_MDU_FUNC_016,	DEF_ANAMON_MDU_016,	DEF_ANAMON_NONMDU_FUNC_016,		DEF_ANAMON_NONMDU_016,	COM_VER1		},	// 016 上記発生時分
	{DEF_ANAMON_SUP_017,	17,				0,		DEF_ANAMON_MDU_FUNC_017,	DEF_ANAMON_MDU_017,	DEF_ANAMON_NONMDU_FUNC_017,		DEF_ANAMON_NONMDU_017,	COM_VER1		},	// 017 電流デマンド最大値
	{DEF_ANAMON_SUP_018,	18,				0,		DEF_ANAMON_MDU_FUNC_018,	DEF_ANAMON_MDU_018,	DEF_ANAMON_NONMDU_FUNC_018,		DEF_ANAMON_NONMDU_018,	COM_VER1		},	// 018 上記発生年
	{DEF_ANAMON_SUP_019,	19,				0,		DEF_ANAMON_MDU_FUNC_019,	DEF_ANAMON_MDU_019,	DEF_ANAMON_NONMDU_FUNC_019,		DEF_ANAMON_NONMDU_019,	COM_VER1		},	// 019 上記発生月日
	{DEF_ANAMON_SUP_020,	20,				0,		DEF_ANAMON_MDU_FUNC_020,	DEF_ANAMON_MDU_020,	DEF_ANAMON_NONMDU_FUNC_020,		DEF_ANAMON_NONMDU_020,	COM_VER1		},	// 020 上記発生時分
	{DEF_ANAMON_SUP_021,	21,				0,		DEF_ANAMON_MDU_FUNC_021,	DEF_ANAMON_MDU_021,	DEF_ANAMON_NONMDU_FUNC_021,		DEF_ANAMON_NONMDU_021,	COM_VER1		},	// 021 電力現在値
	{DEF_ANAMON_SUP_022,	22,				0,		DEF_ANAMON_MDU_FUNC_022,	DEF_ANAMON_MDU_022,	DEF_ANAMON_NONMDU_FUNC_022,		DEF_ANAMON_NONMDU_022,	COM_VER1		},	// 022 電力デマンド値
	{DEF_ANAMON_SUP_023,	23,				0,		DEF_ANAMON_MDU_FUNC_023,	DEF_ANAMON_MDU_023,	DEF_ANAMON_NONMDU_FUNC_023,		DEF_ANAMON_NONMDU_023,	COM_VER1		},	// 023 電力デマンド最大値
	{DEF_ANAMON_SUP_024,	24,				0,		DEF_ANAMON_MDU_FUNC_024,	DEF_ANAMON_MDU_024,	DEF_ANAMON_NONMDU_FUNC_024,		DEF_ANAMON_NONMDU_024,	COM_VER1		},	// 024 上記発生年
	{DEF_ANAMON_SUP_025,	25,				0,		DEF_ANAMON_MDU_FUNC_025,	DEF_ANAMON_MDU_025,	DEF_ANAMON_NONMDU_FUNC_025,		DEF_ANAMON_NONMDU_025,	COM_VER1		},	// 025 上記発生年月
	{DEF_ANAMON_SUP_026,	26,				0,		DEF_ANAMON_MDU_FUNC_026,	DEF_ANAMON_MDU_026,	DEF_ANAMON_NONMDU_FUNC_026,		DEF_ANAMON_NONMDU_026,	COM_VER1		},	// 026 上記発生時分
	{DEF_ANAMON_SUP_027,	27,				0,		DEF_ANAMON_MDU_FUNC_027,	DEF_ANAMON_MDU_027,	DEF_ANAMON_NONMDU_FUNC_027,		DEF_ANAMON_NONMDU_027,	COM_VER1		},	// 027 力率
	{DEF_ANAMON_SUP_028,	28,				0,		DEF_ANAMON_MDU_FUNC_028,	DEF_ANAMON_MDU_028,	DEF_ANAMON_NONMDU_FUNC_028,		DEF_ANAMON_NONMDU_028,	COM_VER1		},	// 028 機種設定値（遮断器種別）
	{DEF_ANAMON_SUP_029,	29,				0,		DEF_ANAMON_MDU_FUNC_029,	DEF_ANAMON_MDU_029,	DEF_ANAMON_NONMDU_FUNC_029,		DEF_ANAMON_NONMDU_029,	COM_VER1		},	// 029 CT定格設定値（CT定格電流）
	{DEF_ANAMON_SUP_030,	30,				0,		DEF_ANAMON_MDU_FUNC_030,	DEF_ANAMON_MDU_030,	DEF_ANAMON_NONMDU_FUNC_030,		DEF_ANAMON_NONMDU_030,	COM_VER1		},	// 030 極数設定値（極数）
	{DEF_ANAMON_SUP_031,	31,				0,		DEF_ANAMON_MDU_FUNC_031,	DEF_ANAMON_MDU_031,	DEF_ANAMON_NONMDU_FUNC_031,		DEF_ANAMON_NONMDU_031,	COM_VER1		},	// 031 感度電流設定値（漏電最大定格感度電流値）
	{DEF_ANAMON_SUP_032,	32,				0,		DEF_ANAMON_MDU_FUNC_032,	DEF_ANAMON_MDU_032,	DEF_ANAMON_NONMDU_FUNC_032,		DEF_ANAMON_NONMDU_032,	COM_VER1		},	// 032 デマンド時限
	{DEF_ANAMON_SUP_033,	33,				0,		DEF_ANAMON_MDU_FUNC_033,	DEF_ANAMON_MDU_033,	DEF_ANAMON_NONMDU_FUNC_033,		DEF_ANAMON_NONMDU_033,	COM_VER1		},	// 033 EPAL設定値（EPAL感度電流）
	{DEF_ANAMON_SUP_034,	34,				0,		DEF_ANAMON_MDU_FUNC_034,	DEF_ANAMON_MDU_034,	DEF_ANAMON_NONMDU_FUNC_034,		DEF_ANAMON_NONMDU_034,	COM_VER1		},	// 034 アナログch設定値1
	{DEF_ANAMON_SUP_035,	35,				0,		DEF_ANAMON_MDU_FUNC_035,	DEF_ANAMON_MDU_035,	DEF_ANAMON_NONMDU_FUNC_035,		DEF_ANAMON_NONMDU_035,	COM_VER1		},	// 035 アナログch設定値2
	{DEF_ANAMON_SUP_036,	36,				0,		DEF_ANAMON_MDU_FUNC_036,	DEF_ANAMON_MDU_036,	DEF_ANAMON_NONMDU_FUNC_036,		DEF_ANAMON_NONMDU_036,	COM_VER1		},	// 036 警報リセット方式設定値（警報保持方式）
	{DEF_ANAMON_SUP_037,	37,				0,		DEF_ANAMON_MDU_FUNC_037,	DEF_ANAMON_MDU_037,	DEF_ANAMON_NONMDU_FUNC_037,		DEF_ANAMON_NONMDU_037,	COM_VER1		},	// 037 相線式
	{DEF_ANAMON_SUP_038,	38,				0,		DEF_ANAMON_MDU_FUNC_038,	DEF_ANAMON_MDU_038,	DEF_ANAMON_NONMDU_FUNC_038,		DEF_ANAMON_NONMDU_038,	COM_VER1		},	// 038 本体アンペアフレーム
	{DEF_ANAMON_SUP_039,	39,				0,		DEF_ANAMON_MDU_FUNC_039,	DEF_ANAMON_MDU_039,	DEF_ANAMON_NONMDU_FUNC_039,		DEF_ANAMON_NONMDU_039,	COM_VER1		},	// 039 本体設定定格電流
	{DEF_ANAMON_SUP_040,	40,				0,		DEF_ANAMON_MDU_FUNC_040,	DEF_ANAMON_MDU_040,	DEF_ANAMON_NONMDU_FUNC_040,		DEF_ANAMON_NONMDU_040,	COM_VER1		},	// 040 PALﾋﾟｯｸｱｯﾌﾟ設定値(PAL1ﾋﾟｯｸｱｯﾌﾟ電流)
	{DEF_ANAMON_SUP_041,	41,				0,		DEF_ANAMON_MDU_FUNC_041,	DEF_ANAMON_MDU_041,	DEF_ANAMON_NONMDU_FUNC_041,		DEF_ANAMON_NONMDU_041,	COM_VER1		},	// 041 用途別種別
	{DEF_ANAMON_SUP_042,	42,				0,		DEF_ANAMON_MDU_FUNC_042,	DEF_ANAMON_MDU_042,	DEF_ANAMON_NONMDU_FUNC_042,		DEF_ANAMON_NONMDU_042,	COM_VER1		},	// 042 未使用
	{DEF_ANAMON_SUP_043,	43,				0,		DEF_ANAMON_MDU_FUNC_043,	DEF_ANAMON_MDU_043,	DEF_ANAMON_NONMDU_FUNC_043,		DEF_ANAMON_NONMDU_043,	COM_VER1		},	// 043 未使用
	{DEF_ANAMON_SUP_044,	44,				0,		DEF_ANAMON_MDU_FUNC_044,	DEF_ANAMON_MDU_044,	DEF_ANAMON_NONMDU_FUNC_044,		DEF_ANAMON_NONMDU_044,	COM_VER1		},	// 044 相切替設定値(1-3相接続)
	{DEF_ANAMON_SUP_045,	45,				0,		DEF_ANAMON_MDU_FUNC_045,	DEF_ANAMON_MDU_045,	DEF_ANAMON_NONMDU_FUNC_045,		DEF_ANAMON_NONMDU_045,	COM_VER1		},	// 045 本体開閉回数
	{DEF_ANAMON_SUP_046,	46,				0,		DEF_ANAMON_MDU_FUNC_046,	DEF_ANAMON_MDU_046,	DEF_ANAMON_NONMDU_FUNC_046,		DEF_ANAMON_NONMDU_046,	COM_VER1		},	// 046 本体トリップ回数
	{DEF_ANAMON_SUP_047,	47,				0,		DEF_ANAMON_MDU_FUNC_047,	DEF_ANAMON_MDU_047,	DEF_ANAMON_NONMDU_FUNC_047,		DEF_ANAMON_NONMDU_047,	COM_VER2		},	// 047 相順 ※コマンドVer対応により追加[B001]
	{DEF_ANAMON_SUP_048,	48,				0,		DEF_ANAMON_MDU_FUNC_048,	DEF_ANAMON_MDU_048,	DEF_ANAMON_NONMDU_FUNC_048,		DEF_ANAMON_NONMDU_048,	COM_VER1		},	// 048 未使用
	{DEF_ANAMON_SUP_049,	49,				0,		DEF_ANAMON_MDU_FUNC_049,	DEF_ANAMON_MDU_049,	DEF_ANAMON_NONMDU_FUNC_049,		DEF_ANAMON_NONMDU_049,	COM_VER1		},	// 049 未使用
	{DEF_ANAMON_SUP_050,	50,				0,		DEF_ANAMON_MDU_FUNC_050,	DEF_ANAMON_MDU_050,	DEF_ANAMON_NONMDU_FUNC_050,		DEF_ANAMON_NONMDU_050,	COM_VER1		},	// 050 未使用
	{DEF_ANAMON_SUP_051,	51,				0,		DEF_ANAMON_MDU_FUNC_051,	DEF_ANAMON_MDU_051,	DEF_ANAMON_NONMDU_FUNC_051,		DEF_ANAMON_NONMDU_051,	COM_VER1		},	// 051 未使用
	{DEF_ANAMON_SUP_052,	52,				0,		DEF_ANAMON_MDU_FUNC_052,	DEF_ANAMON_MDU_052,	DEF_ANAMON_NONMDU_FUNC_052,		DEF_ANAMON_NONMDU_052,	COM_VER1		},	// 052 無効電力現在値
	{DEF_ANAMON_SUP_053,	53,				0,		DEF_ANAMON_MDU_FUNC_053,	DEF_ANAMON_MDU_053,	DEF_ANAMON_NONMDU_FUNC_053,		DEF_ANAMON_NONMDU_053,	COM_VER1		},	// 053 未使用
	{DEF_ANAMON_SUP_054,	54,				0,		DEF_ANAMON_MDU_FUNC_054,	DEF_ANAMON_MDU_054,	DEF_ANAMON_NONMDU_FUNC_054,		DEF_ANAMON_NONMDU_054,	COM_VER1		},	// 054 未使用
	{DEF_ANAMON_SUP_055,	55,				0,		DEF_ANAMON_MDU_FUNC_055,	DEF_ANAMON_MDU_055,	DEF_ANAMON_NONMDU_FUNC_055,		DEF_ANAMON_NONMDU_055,	COM_VER1		},	// 055 力率最大値
	{DEF_ANAMON_SUP_056,	56,				0,		DEF_ANAMON_MDU_FUNC_056,	DEF_ANAMON_MDU_056,	DEF_ANAMON_NONMDU_FUNC_056,		DEF_ANAMON_NONMDU_056,	COM_VER1		},	// 056 未使用（力率最小値）
	{DEF_ANAMON_SUP_057,	57,				0,		DEF_ANAMON_MDU_FUNC_057,	DEF_ANAMON_MDU_057,	DEF_ANAMON_NONMDU_FUNC_057,		DEF_ANAMON_NONMDU_057,	COM_VER1		},	// 057 電流現在平均値
	{DEF_ANAMON_SUP_058,	58,				0,		DEF_ANAMON_MDU_FUNC_058,	DEF_ANAMON_MDU_058,	DEF_ANAMON_NONMDU_FUNC_058,		DEF_ANAMON_NONMDU_058,	COM_VER1		},	// 058 電流現在最大値
	{DEF_ANAMON_SUP_059,	59,				0,		DEF_ANAMON_MDU_FUNC_059,	DEF_ANAMON_MDU_059,	DEF_ANAMON_NONMDU_FUNC_059,		DEF_ANAMON_NONMDU_059,	COM_VER1		},	// 059 1相電流デマンド値
	{DEF_ANAMON_SUP_060,	60,				0,		DEF_ANAMON_MDU_FUNC_060,	DEF_ANAMON_MDU_060,	DEF_ANAMON_NONMDU_FUNC_060,		DEF_ANAMON_NONMDU_060,	COM_VER1		},	// 060 2相電流デマンド値
	{DEF_ANAMON_SUP_061,	61,				0,		DEF_ANAMON_MDU_FUNC_061,	DEF_ANAMON_MDU_061,	DEF_ANAMON_NONMDU_FUNC_061,		DEF_ANAMON_NONMDU_061,	COM_VER1		},	// 061 3相電流デマンド値
	{DEF_ANAMON_SUP_062,	62,				0,		DEF_ANAMON_MDU_FUNC_062,	DEF_ANAMON_MDU_062,	DEF_ANAMON_NONMDU_FUNC_062,		DEF_ANAMON_NONMDU_062,	COM_VER1		},	// 062 N相電流デマンド値
	{DEF_ANAMON_SUP_063,	63,				0,		DEF_ANAMON_MDU_FUNC_063,	DEF_ANAMON_MDU_063,	DEF_ANAMON_NONMDU_FUNC_063,		DEF_ANAMON_NONMDU_063,	COM_VER1		},	// 063 最大相電流デマンド現在値
	{DEF_ANAMON_SUP_064,	64,				0,		DEF_ANAMON_MDU_FUNC_064,	DEF_ANAMON_MDU_064,	DEF_ANAMON_NONMDU_FUNC_064,		DEF_ANAMON_NONMDU_064,	COM_VER1		},	// 064 未使用（電流デマンド最小値）
	{DEF_ANAMON_SUP_065,	65,				0,		DEF_ANAMON_MDU_FUNC_065,	DEF_ANAMON_MDU_065,	DEF_ANAMON_NONMDU_FUNC_065,		DEF_ANAMON_NONMDU_065,	COM_VER1		},	// 065 未使用
	{DEF_ANAMON_SUP_066,	66,				0,		DEF_ANAMON_MDU_FUNC_066,	DEF_ANAMON_MDU_066,	DEF_ANAMON_NONMDU_FUNC_066,		DEF_ANAMON_NONMDU_066,	COM_VER1		},	// 066 電圧最大値発生年
	{DEF_ANAMON_SUP_067,	67,				0,		DEF_ANAMON_MDU_FUNC_067,	DEF_ANAMON_MDU_067,	DEF_ANAMON_NONMDU_FUNC_067,		DEF_ANAMON_NONMDU_067,	COM_VER1		},	// 067 電圧最大値発生月日
	{DEF_ANAMON_SUP_068,	68,				0,		DEF_ANAMON_MDU_FUNC_068,	DEF_ANAMON_MDU_068,	DEF_ANAMON_NONMDU_FUNC_068,		DEF_ANAMON_NONMDU_068,	COM_VER1		},	// 068 電圧最大値発生時分
	{DEF_ANAMON_SUP_069,	69,				0,		DEF_ANAMON_MDU_FUNC_069,	DEF_ANAMON_MDU_069,	DEF_ANAMON_NONMDU_FUNC_069,		DEF_ANAMON_NONMDU_069,	COM_VER1		},	// 069 周波数
	{DEF_ANAMON_SUP_070,	70,				0,		DEF_ANAMON_MDU_FUNC_070,	DEF_ANAMON_MDU_070,	DEF_ANAMON_NONMDU_FUNC_070,		DEF_ANAMON_NONMDU_070,	COM_VER1		},	// 070 未使用
	{DEF_ANAMON_SUP_071,	71,				0,		DEF_ANAMON_MDU_FUNC_071,	DEF_ANAMON_MDU_071,	DEF_ANAMON_NONMDU_FUNC_071,		DEF_ANAMON_NONMDU_071,	COM_VER1		},	// 071 未使用
	{DEF_ANAMON_SUP_072,	72,				0,		DEF_ANAMON_MDU_FUNC_072,	DEF_ANAMON_MDU_072,	DEF_ANAMON_NONMDU_FUNC_072,		DEF_ANAMON_NONMDU_072,	COM_VER1		},	// 072 未使用
	{DEF_ANAMON_SUP_073,	73,				0,		DEF_ANAMON_MDU_FUNC_073,	DEF_ANAMON_MDU_073,	DEF_ANAMON_NONMDU_FUNC_073,		DEF_ANAMON_NONMDU_073,	COM_VER1		},	// 073 未使用
	{DEF_ANAMON_SUP_074,	74,				0,		DEF_ANAMON_MDU_FUNC_074,	DEF_ANAMON_MDU_074,	DEF_ANAMON_NONMDU_FUNC_074,		DEF_ANAMON_NONMDU_074,	COM_VER1		},	// 074 未使用
	{DEF_ANAMON_SUP_075,	75,				0,		DEF_ANAMON_MDU_FUNC_075,	DEF_ANAMON_MDU_075,	DEF_ANAMON_NONMDU_FUNC_075,		DEF_ANAMON_NONMDU_075,	COM_VER1		},	// 075 未使用
	{DEF_ANAMON_SUP_076,	76,				0,		DEF_ANAMON_MDU_FUNC_076,	DEF_ANAMON_MDU_076,	DEF_ANAMON_NONMDU_FUNC_076,		DEF_ANAMON_NONMDU_076,	COM_VER1		},	// 076 未使用
	{DEF_ANAMON_SUP_077,	77,				0,		DEF_ANAMON_MDU_FUNC_077,	DEF_ANAMON_MDU_077,	DEF_ANAMON_NONMDU_FUNC_077,		DEF_ANAMON_NONMDU_077,	COM_VER1		},	// 077 未使用
	{DEF_ANAMON_SUP_078,	78,				0,		DEF_ANAMON_MDU_FUNC_078,	DEF_ANAMON_MDU_078,	DEF_ANAMON_NONMDU_FUNC_078,		DEF_ANAMON_NONMDU_078,	COM_VER1		},	// 078 無効電力デマンド値
	{DEF_ANAMON_SUP_079,	79,				0,		DEF_ANAMON_MDU_FUNC_079,	DEF_ANAMON_MDU_079,	DEF_ANAMON_NONMDU_FUNC_079,		DEF_ANAMON_NONMDU_079,	COM_VER1		},	// 079 無効電力デマンド最大値
	{DEF_ANAMON_SUP_080,	80,				0,		DEF_ANAMON_MDU_FUNC_080,	DEF_ANAMON_MDU_080,	DEF_ANAMON_NONMDU_FUNC_080,		DEF_ANAMON_NONMDU_080,	COM_VER1		},	// 080 上記発生年
	{DEF_ANAMON_SUP_081,	81,				0,		DEF_ANAMON_MDU_FUNC_081,	DEF_ANAMON_MDU_081,	DEF_ANAMON_NONMDU_FUNC_081,		DEF_ANAMON_NONMDU_081,	COM_VER1		},	// 081 上記発生年月
	{DEF_ANAMON_SUP_082,	82,				0,		DEF_ANAMON_MDU_FUNC_082,	DEF_ANAMON_MDU_082,	DEF_ANAMON_NONMDU_FUNC_082,		DEF_ANAMON_NONMDU_082,	COM_VER1		},	// 082 上記発生時分
	{DEF_ANAMON_SUP_083,	83,				0,		DEF_ANAMON_MDU_FUNC_083,	DEF_ANAMON_MDU_083,	DEF_ANAMON_NONMDU_FUNC_083,		DEF_ANAMON_NONMDU_083,	COM_VER1		},	// 083 未使用
	{DEF_ANAMON_SUP_084,	84,				0,		DEF_ANAMON_MDU_FUNC_084,	DEF_ANAMON_MDU_084,	DEF_ANAMON_NONMDU_FUNC_084,		DEF_ANAMON_NONMDU_084,	COM_VER1		},	// 084 未使用
	{DEF_ANAMON_SUP_085,	85,				0,		DEF_ANAMON_MDU_FUNC_085,	DEF_ANAMON_MDU_085,	DEF_ANAMON_NONMDU_FUNC_085,		DEF_ANAMON_NONMDU_085,	COM_VER1		},	// 085 未使用
	{DEF_ANAMON_SUP_086,	86,				0,		DEF_ANAMON_MDU_FUNC_086,	DEF_ANAMON_MDU_086,	DEF_ANAMON_NONMDU_FUNC_086,		DEF_ANAMON_NONMDU_086,	COM_VER1		},	// 086 1-N相間電圧現在値
	{DEF_ANAMON_SUP_087,	87,				0,		DEF_ANAMON_MDU_FUNC_087,	DEF_ANAMON_MDU_087,	DEF_ANAMON_NONMDU_FUNC_087,		DEF_ANAMON_NONMDU_087,	COM_VER1		},	// 087 2-N相間電圧現在値
	{DEF_ANAMON_SUP_088,	88,				0,		DEF_ANAMON_MDU_FUNC_088,	DEF_ANAMON_MDU_088,	DEF_ANAMON_NONMDU_FUNC_088,		DEF_ANAMON_NONMDU_088,	COM_VER1		},	// 088 3-N相間電圧現在値
	{DEF_ANAMON_SUP_089,	89,				0,		DEF_ANAMON_MDU_FUNC_089,	DEF_ANAMON_MDU_089,	DEF_ANAMON_NONMDU_FUNC_089,		DEF_ANAMON_NONMDU_089,	COM_VER1		},	// 089 電圧現在平均値
	{DEF_ANAMON_SUP_090,	90,				0,		DEF_ANAMON_MDU_FUNC_090,	DEF_ANAMON_MDU_090,	DEF_ANAMON_NONMDU_FUNC_090,		DEF_ANAMON_NONMDU_090,	COM_VER1		},	// 090 電圧最大値
	{DEF_ANAMON_SUP_091,	91,				0,		DEF_ANAMON_MDU_FUNC_091,	DEF_ANAMON_MDU_091,	DEF_ANAMON_NONMDU_FUNC_091,		DEF_ANAMON_NONMDU_091,	COM_VER1		},	// 091 未使用
	{DEF_ANAMON_SUP_092,	92,				0,		DEF_ANAMON_MDU_FUNC_092,	DEF_ANAMON_MDU_092,	DEF_ANAMON_NONMDU_FUNC_092,		DEF_ANAMON_NONMDU_092,	COM_VER1		},	// 092 未使用
	{DEF_ANAMON_SUP_093,	93,				0,		DEF_ANAMON_MDU_FUNC_093,	DEF_ANAMON_MDU_093,	DEF_ANAMON_NONMDU_FUNC_093,		DEF_ANAMON_NONMDU_093,	COM_VER1		},	// 093 未使用
	{DEF_ANAMON_SUP_094,	94,				0,		DEF_ANAMON_MDU_FUNC_094,	DEF_ANAMON_MDU_094,	DEF_ANAMON_NONMDU_FUNC_094,		DEF_ANAMON_NONMDU_094,	COM_VER1		},	// 094 未使用（電圧最小値）
	{DEF_ANAMON_SUP_095,	95,				0,		DEF_ANAMON_MDU_FUNC_095,	DEF_ANAMON_MDU_095,	DEF_ANAMON_NONMDU_FUNC_095,		DEF_ANAMON_NONMDU_095,	COM_VER1		},	// 095 未使用
	{DEF_ANAMON_SUP_096,	96,				0,		DEF_ANAMON_MDU_FUNC_096,	DEF_ANAMON_MDU_096,	DEF_ANAMON_NONMDU_FUNC_096,		DEF_ANAMON_NONMDU_096,	COM_VER1		},	// 096 未使用
	{DEF_ANAMON_SUP_097,	97,				0,		DEF_ANAMON_MDU_FUNC_097,	DEF_ANAMON_MDU_097,	DEF_ANAMON_NONMDU_FUNC_097,		DEF_ANAMON_NONMDU_097,	COM_VER1		},	// 097 未使用
	{DEF_ANAMON_SUP_098,	98,				0,		DEF_ANAMON_MDU_FUNC_098,	DEF_ANAMON_MDU_098,	DEF_ANAMON_NONMDU_FUNC_098,		DEF_ANAMON_NONMDU_098,	COM_VER1		},	// 098 未使用
	{DEF_ANAMON_SUP_099,	99,				0,		DEF_ANAMON_MDU_FUNC_099,	DEF_ANAMON_MDU_099,	DEF_ANAMON_NONMDU_FUNC_099,		DEF_ANAMON_NONMDU_099,	COM_VER1		},	// 099 未使用
	{DEF_ANAMON_SUP_100,	100,			0,		DEF_ANAMON_MDU_FUNC_100,	DEF_ANAMON_MDU_100,	DEF_ANAMON_NONMDU_FUNC_100,		DEF_ANAMON_NONMDU_100,	COM_VER1		},	// 100 1相9次高調波電流現在値
	{DEF_ANAMON_SUP_101,	101,			0,		DEF_ANAMON_MDU_FUNC_101,	DEF_ANAMON_MDU_101,	DEF_ANAMON_NONMDU_FUNC_101,		DEF_ANAMON_NONMDU_101,	COM_VER1		},	// 101 1相11次高調波電流現在値
	{DEF_ANAMON_SUP_102,	102,			0,		DEF_ANAMON_MDU_FUNC_102,	DEF_ANAMON_MDU_102,	DEF_ANAMON_NONMDU_FUNC_102,		DEF_ANAMON_NONMDU_102,	COM_VER1		},	// 102 1相13次高調波電流現在値
	{DEF_ANAMON_SUP_103,	103,			0,		DEF_ANAMON_MDU_FUNC_103,	DEF_ANAMON_MDU_103,	DEF_ANAMON_NONMDU_FUNC_103,		DEF_ANAMON_NONMDU_103,	COM_VER1		},	// 103 1相15次高調波電流現在値
	{DEF_ANAMON_SUP_104,	104,			0,		DEF_ANAMON_MDU_FUNC_104,	DEF_ANAMON_MDU_104,	DEF_ANAMON_NONMDU_FUNC_104,		DEF_ANAMON_NONMDU_104,	COM_VER1		},	// 104 1相17次高調波電流現在値
	{DEF_ANAMON_SUP_105,	105,			0,		DEF_ANAMON_MDU_FUNC_105,	DEF_ANAMON_MDU_105,	DEF_ANAMON_NONMDU_FUNC_105,		DEF_ANAMON_NONMDU_105,	COM_VER1		},	// 105 1相19次高調波電流現在値
	{DEF_ANAMON_SUP_106,	106,			0,		DEF_ANAMON_MDU_FUNC_106,	DEF_ANAMON_MDU_106,	DEF_ANAMON_NONMDU_FUNC_106,		DEF_ANAMON_NONMDU_106,	COM_VER1		},	// 106 2相9次高調波電流現在値 
	{DEF_ANAMON_SUP_107,	107,			0,		DEF_ANAMON_MDU_FUNC_107,	DEF_ANAMON_MDU_107,	DEF_ANAMON_NONMDU_FUNC_107,		DEF_ANAMON_NONMDU_107,	COM_VER1		},	// 107 2相11次高調波電流現在値
	{DEF_ANAMON_SUP_108,	108,			0,		DEF_ANAMON_MDU_FUNC_108,	DEF_ANAMON_MDU_108,	DEF_ANAMON_NONMDU_FUNC_108,		DEF_ANAMON_NONMDU_108,	COM_VER1		},	// 108 2相13次高調波電流現在値
	{DEF_ANAMON_SUP_109,	109,			0,		DEF_ANAMON_MDU_FUNC_109,	DEF_ANAMON_MDU_109,	DEF_ANAMON_NONMDU_FUNC_109,		DEF_ANAMON_NONMDU_109,	COM_VER1		},	// 109 2相15次高調波電流現在値
	{DEF_ANAMON_SUP_110,	110,			0,		DEF_ANAMON_MDU_FUNC_110,	DEF_ANAMON_MDU_110,	DEF_ANAMON_NONMDU_FUNC_110,		DEF_ANAMON_NONMDU_110,	COM_VER1		},	// 110 2相17次高調波電流現在値
	{DEF_ANAMON_SUP_111,	111,			0,		DEF_ANAMON_MDU_FUNC_111,	DEF_ANAMON_MDU_111,	DEF_ANAMON_NONMDU_FUNC_111,		DEF_ANAMON_NONMDU_111,	COM_VER1		},	// 111 2相19次高調波電流現在値
	{DEF_ANAMON_SUP_112,	112,			0,		DEF_ANAMON_MDU_FUNC_112,	DEF_ANAMON_MDU_112,	DEF_ANAMON_NONMDU_FUNC_112,		DEF_ANAMON_NONMDU_112,	COM_VER1		},	// 112 未使用
	{DEF_ANAMON_SUP_113,	113,			0,		DEF_ANAMON_MDU_FUNC_113,	DEF_ANAMON_MDU_113,	DEF_ANAMON_NONMDU_FUNC_113,		DEF_ANAMON_NONMDU_113,	COM_VER1		},	// 113 3相9次高調波電流現在値 
	{DEF_ANAMON_SUP_114,	114,			0,		DEF_ANAMON_MDU_FUNC_114,	DEF_ANAMON_MDU_114,	DEF_ANAMON_NONMDU_FUNC_114,		DEF_ANAMON_NONMDU_114,	COM_VER1		},	// 114 3相11次高調波電流現在値
	{DEF_ANAMON_SUP_115,	115,			0,		DEF_ANAMON_MDU_FUNC_115,	DEF_ANAMON_MDU_115,	DEF_ANAMON_NONMDU_FUNC_115,		DEF_ANAMON_NONMDU_115,	COM_VER1		},	// 115 3相13次高調波電流現在値
	{DEF_ANAMON_SUP_116,	116,			0,		DEF_ANAMON_MDU_FUNC_116,	DEF_ANAMON_MDU_116,	DEF_ANAMON_NONMDU_FUNC_116,		DEF_ANAMON_NONMDU_116,	COM_VER1		},	// 116 3相15次高調波電流現在値
	{DEF_ANAMON_SUP_117,	117,			0,		DEF_ANAMON_MDU_FUNC_117,	DEF_ANAMON_MDU_117,	DEF_ANAMON_NONMDU_FUNC_117,		DEF_ANAMON_NONMDU_117,	COM_VER1		},	// 117 3相17次高調波電流現在値
	{DEF_ANAMON_SUP_118,	118,			0,		DEF_ANAMON_MDU_FUNC_118,	DEF_ANAMON_MDU_118,	DEF_ANAMON_NONMDU_FUNC_118,		DEF_ANAMON_NONMDU_118,	COM_VER1		},	// 118 3相19次高調波電流現在値
	{DEF_ANAMON_SUP_119,	119,			0,		DEF_ANAMON_MDU_FUNC_119,	DEF_ANAMON_MDU_119,	DEF_ANAMON_NONMDU_FUNC_119,		DEF_ANAMON_NONMDU_119,	COM_VER1		},	// 119 N相9次高調波電流現在値
	{DEF_ANAMON_SUP_120,	120,			0,		DEF_ANAMON_MDU_FUNC_120,	DEF_ANAMON_MDU_120,	DEF_ANAMON_NONMDU_FUNC_120,		DEF_ANAMON_NONMDU_120,	COM_VER1		},	// 120 N相11次高調波電流現在値
	{DEF_ANAMON_SUP_121,	121,			0,		DEF_ANAMON_MDU_FUNC_121,	DEF_ANAMON_MDU_121,	DEF_ANAMON_NONMDU_FUNC_121,		DEF_ANAMON_NONMDU_121,	COM_VER1		},	// 121 N相13次高調波電流現在値
	{DEF_ANAMON_SUP_122,	122,			0,		DEF_ANAMON_MDU_FUNC_122,	DEF_ANAMON_MDU_122,	DEF_ANAMON_NONMDU_FUNC_122,		DEF_ANAMON_NONMDU_122,	COM_VER1		},	// 122 N相15次高調波電流現在値
	{DEF_ANAMON_SUP_123,	123,			0,		DEF_ANAMON_MDU_FUNC_123,	DEF_ANAMON_MDU_123,	DEF_ANAMON_NONMDU_FUNC_123,		DEF_ANAMON_NONMDU_123,	COM_VER1		},	// 123 N相17次高調波電流現在値
	{DEF_ANAMON_SUP_124,	124,			0,		DEF_ANAMON_MDU_FUNC_124,	DEF_ANAMON_MDU_124,	DEF_ANAMON_NONMDU_FUNC_124,		DEF_ANAMON_NONMDU_124,	COM_VER1		},	// 124 N相19次高調波電流現在値
	{DEF_ANAMON_SUP_125,	125,			0,		DEF_ANAMON_MDU_FUNC_125,	DEF_ANAMON_MDU_125,	DEF_ANAMON_NONMDU_FUNC_125,		DEF_ANAMON_NONMDU_125,	COM_VER1		},	// 125 未使用
	{DEF_ANAMON_SUP_126,	126,			0,		DEF_ANAMON_MDU_FUNC_126,	DEF_ANAMON_MDU_126,	DEF_ANAMON_NONMDU_FUNC_126,		DEF_ANAMON_NONMDU_126,	COM_VER1		},	// 126 未使用
	{DEF_ANAMON_SUP_127,	127,			0,		DEF_ANAMON_MDU_FUNC_127,	DEF_ANAMON_MDU_127,	DEF_ANAMON_NONMDU_FUNC_127,		DEF_ANAMON_NONMDU_127,	COM_VER1		},	// 127 未使用
	{DEF_ANAMON_SUP_128,	128,			0,		DEF_ANAMON_MDU_FUNC_128,	DEF_ANAMON_MDU_128,	DEF_ANAMON_NONMDU_FUNC_128,		DEF_ANAMON_NONMDU_128,	COM_VER1		},	// 128 未使用
	{DEF_ANAMON_SUP_129,	129,			0,		DEF_ANAMON_MDU_FUNC_129,	DEF_ANAMON_MDU_129,	DEF_ANAMON_NONMDU_FUNC_129,		DEF_ANAMON_NONMDU_129,	COM_VER1		},	// 129 未使用
	{DEF_ANAMON_SUP_130,	130,			0,		DEF_ANAMON_MDU_FUNC_130,	DEF_ANAMON_MDU_130,	DEF_ANAMON_NONMDU_FUNC_130,		DEF_ANAMON_NONMDU_130,	COM_VER1		},	// 130 ETR機能有無
	{DEF_ANAMON_SUP_131,	131,			0,		DEF_ANAMON_MDU_FUNC_131,	DEF_ANAMON_MDU_131,	DEF_ANAMON_NONMDU_FUNC_131,		DEF_ANAMON_NONMDU_131,	COM_VER1		},	// 131 設定電流
	{DEF_ANAMON_SUP_132,	132,			0,		DEF_ANAMON_MDU_FUNC_132,	DEF_ANAMON_MDU_132,	DEF_ANAMON_NONMDU_FUNC_132,		DEF_ANAMON_NONMDU_132,	COM_VER1		},	// 132 瞬時引きはずし電流
	{DEF_ANAMON_SUP_133,	133,			0,		DEF_ANAMON_MDU_FUNC_133,	DEF_ANAMON_MDU_133,	DEF_ANAMON_NONMDU_FUNC_133,		DEF_ANAMON_NONMDU_133,	COM_VER1		},	// 133 INST基準値
	{DEF_ANAMON_SUP_134,	134,			0,		DEF_ANAMON_MDU_FUNC_134,	DEF_ANAMON_MDU_134,	DEF_ANAMON_NONMDU_FUNC_134,		DEF_ANAMON_NONMDU_134,	COM_VER1		},	// 134 漏電感度電流設定値
	{DEF_ANAMON_SUP_135,	135,			0,		DEF_ANAMON_MDU_FUNC_135,	DEF_ANAMON_MDU_135,	DEF_ANAMON_NONMDU_FUNC_135,		DEF_ANAMON_NONMDU_135,	COM_VER1		},	// 135 漏電動作時間設定値
	{DEF_ANAMON_SUP_136,	136,			0,		DEF_ANAMON_MDU_FUNC_136,	DEF_ANAMON_MDU_136,	DEF_ANAMON_NONMDU_FUNC_136,		DEF_ANAMON_NONMDU_136,	COM_VER1		},	// 136 プレアラーム設定情報
	{DEF_ANAMON_SUP_137,	137,			0,		DEF_ANAMON_MDU_FUNC_137,	DEF_ANAMON_MDU_137,	DEF_ANAMON_NONMDU_FUNC_137,		DEF_ANAMON_NONMDU_137,	COM_VER1		},	// 137 PAL1ピックアップﾟ電流
	{DEF_ANAMON_SUP_138,	138,			0,		DEF_ANAMON_MDU_FUNC_138,	DEF_ANAMON_MDU_138,	DEF_ANAMON_NONMDU_FUNC_138,		DEF_ANAMON_NONMDU_138,	COM_VER1		},	// 138 PAL1時限設定電流
	{DEF_ANAMON_SUP_139,	139,			0,		DEF_ANAMON_MDU_FUNC_139,	DEF_ANAMON_MDU_139,	DEF_ANAMON_NONMDU_FUNC_139,		DEF_ANAMON_NONMDU_139,	COM_VER1		},	// 139 PAL1動作時間
	{DEF_ANAMON_SUP_140,	140,			0,		DEF_ANAMON_MDU_FUNC_140,	DEF_ANAMON_MDU_140,	DEF_ANAMON_NONMDU_FUNC_140,		DEF_ANAMON_NONMDU_140,	COM_VER1		},	// 140 PAL2ピックアップﾟ電流
	{DEF_ANAMON_SUP_141,	141,			0,		DEF_ANAMON_MDU_FUNC_141,	DEF_ANAMON_MDU_141,	DEF_ANAMON_NONMDU_FUNC_141,		DEF_ANAMON_NONMDU_141,	COM_VER1		},	// 141 PAL2時限設定電流
	{DEF_ANAMON_SUP_142,	142,			0,		DEF_ANAMON_MDU_FUNC_142,	DEF_ANAMON_MDU_142,	DEF_ANAMON_NONMDU_FUNC_142,		DEF_ANAMON_NONMDU_142,	COM_VER1		},	// 142 PAL2動作時間
	{DEF_ANAMON_SUP_143,	143,			0,		DEF_ANAMON_MDU_FUNC_143,	DEF_ANAMON_MDU_143,	DEF_ANAMON_NONMDU_FUNC_143,		DEF_ANAMON_NONMDU_143,	COM_VER1		},	// 143 エラー情報
	{DEF_ANAMON_SUP_144,	144,			0,		DEF_ANAMON_MDU_FUNC_144,	DEF_ANAMON_MDU_144,	DEF_ANAMON_NONMDU_FUNC_144,		DEF_ANAMON_NONMDU_144,	COM_VER1		},	// 144 未使用
	{DEF_ANAMON_SUP_145,	145,			0,		DEF_ANAMON_MDU_FUNC_145,	DEF_ANAMON_MDU_145,	DEF_ANAMON_NONMDU_FUNC_145,		DEF_ANAMON_NONMDU_145,	COM_VER1		},	// 145 9次高調波電流最大値
	{DEF_ANAMON_SUP_146,	146,			0,		DEF_ANAMON_MDU_FUNC_146,	DEF_ANAMON_MDU_146,	DEF_ANAMON_NONMDU_FUNC_146,		DEF_ANAMON_NONMDU_146,	COM_VER1		},	// 146 上記発生年
	{DEF_ANAMON_SUP_147,	147,			0,		DEF_ANAMON_MDU_FUNC_147,	DEF_ANAMON_MDU_147,	DEF_ANAMON_NONMDU_FUNC_147,		DEF_ANAMON_NONMDU_147,	COM_VER1		},	// 147 上記発生月日
	{DEF_ANAMON_SUP_148,	148,			0,		DEF_ANAMON_MDU_FUNC_148,	DEF_ANAMON_MDU_148,	DEF_ANAMON_NONMDU_FUNC_148,		DEF_ANAMON_NONMDU_148,	COM_VER1		},	// 148 上記発生時分
	{DEF_ANAMON_SUP_149,	149,			0,		DEF_ANAMON_MDU_FUNC_149,	DEF_ANAMON_MDU_149,	DEF_ANAMON_NONMDU_FUNC_149,		DEF_ANAMON_NONMDU_149,	COM_VER1		},	// 149 11次高調波電流最大値
	{DEF_ANAMON_SUP_150,	150,			0,		DEF_ANAMON_MDU_FUNC_150,	DEF_ANAMON_MDU_150,	DEF_ANAMON_NONMDU_FUNC_150,		DEF_ANAMON_NONMDU_150,	COM_VER1		},	// 150 上記発生年
	{DEF_ANAMON_SUP_151,	151,			0,		DEF_ANAMON_MDU_FUNC_151,	DEF_ANAMON_MDU_151,	DEF_ANAMON_NONMDU_FUNC_151,		DEF_ANAMON_NONMDU_151,	COM_VER1		},	// 151 上記発生月日
	{DEF_ANAMON_SUP_152,	152,			0,		DEF_ANAMON_MDU_FUNC_152,	DEF_ANAMON_MDU_152,	DEF_ANAMON_NONMDU_FUNC_152,		DEF_ANAMON_NONMDU_152,	COM_VER1		},	// 152 上記発生時分
	{DEF_ANAMON_SUP_153,	153,			0,		DEF_ANAMON_MDU_FUNC_153,	DEF_ANAMON_MDU_153,	DEF_ANAMON_NONMDU_FUNC_153,		DEF_ANAMON_NONMDU_153,	COM_VER1		},	// 153 13次高調波電流最大値
	{DEF_ANAMON_SUP_154,	154,			0,		DEF_ANAMON_MDU_FUNC_154,	DEF_ANAMON_MDU_154,	DEF_ANAMON_NONMDU_FUNC_154,		DEF_ANAMON_NONMDU_154,	COM_VER1		},	// 154 上記発生年
	{DEF_ANAMON_SUP_155,	155,			0,		DEF_ANAMON_MDU_FUNC_155,	DEF_ANAMON_MDU_155,	DEF_ANAMON_NONMDU_FUNC_155,		DEF_ANAMON_NONMDU_155,	COM_VER1		},	// 155 上記発生月日
	{DEF_ANAMON_SUP_156,	156,			0,		DEF_ANAMON_MDU_FUNC_156,	DEF_ANAMON_MDU_156,	DEF_ANAMON_NONMDU_FUNC_156,		DEF_ANAMON_NONMDU_156,	COM_VER1		},	// 156 上記発生時分
	{DEF_ANAMON_SUP_157,	157,			0,		DEF_ANAMON_MDU_FUNC_157,	DEF_ANAMON_MDU_157,	DEF_ANAMON_NONMDU_FUNC_157,		DEF_ANAMON_NONMDU_157,	COM_VER1		},	// 157 15次高調波電流最大値
	{DEF_ANAMON_SUP_158,	158,			0,		DEF_ANAMON_MDU_FUNC_158,	DEF_ANAMON_MDU_158,	DEF_ANAMON_NONMDU_FUNC_158,		DEF_ANAMON_NONMDU_158,	COM_VER1		},	// 158 上記発生年
	{DEF_ANAMON_SUP_159,	159,			0,		DEF_ANAMON_MDU_FUNC_159,	DEF_ANAMON_MDU_159,	DEF_ANAMON_NONMDU_FUNC_159,		DEF_ANAMON_NONMDU_159,	COM_VER1		},	// 159 上記発生月日
	{DEF_ANAMON_SUP_160,	160,			0,		DEF_ANAMON_MDU_FUNC_160,	DEF_ANAMON_MDU_160,	DEF_ANAMON_NONMDU_FUNC_160,		DEF_ANAMON_NONMDU_160,	COM_VER1		},	// 160 上記発生時分
	{DEF_ANAMON_SUP_161,	161,			0,		DEF_ANAMON_MDU_FUNC_161,	DEF_ANAMON_MDU_161,	DEF_ANAMON_NONMDU_FUNC_161,		DEF_ANAMON_NONMDU_161,	COM_VER1		},	// 161 17次高調波電流最大値
	{DEF_ANAMON_SUP_162,	162,			0,		DEF_ANAMON_MDU_FUNC_162,	DEF_ANAMON_MDU_162,	DEF_ANAMON_NONMDU_FUNC_162,		DEF_ANAMON_NONMDU_162,	COM_VER1		},	// 162 上記発生年
	{DEF_ANAMON_SUP_163,	163,			0,		DEF_ANAMON_MDU_FUNC_163,	DEF_ANAMON_MDU_163,	DEF_ANAMON_NONMDU_FUNC_163,		DEF_ANAMON_NONMDU_163,	COM_VER1		},	// 163 上記発生月日
	{DEF_ANAMON_SUP_164,	164,			0,		DEF_ANAMON_MDU_FUNC_164,	DEF_ANAMON_MDU_164,	DEF_ANAMON_NONMDU_FUNC_164,		DEF_ANAMON_NONMDU_164,	COM_VER1		},	// 164 上記発生時分
	{DEF_ANAMON_SUP_165,	165,			0,		DEF_ANAMON_MDU_FUNC_165,	DEF_ANAMON_MDU_165,	DEF_ANAMON_NONMDU_FUNC_165,		DEF_ANAMON_NONMDU_165,	COM_VER1		},	// 165 19次高調波電流最大値
	{DEF_ANAMON_SUP_166,	166,			0,		DEF_ANAMON_MDU_FUNC_166,	DEF_ANAMON_MDU_166,	DEF_ANAMON_NONMDU_FUNC_166,		DEF_ANAMON_NONMDU_166,	COM_VER1		},	// 166 上記発生年
	{DEF_ANAMON_SUP_167,	167,			0,		DEF_ANAMON_MDU_FUNC_167,	DEF_ANAMON_MDU_167,	DEF_ANAMON_NONMDU_FUNC_167,		DEF_ANAMON_NONMDU_167,	COM_VER1		},	// 167 上記発生月日
	{DEF_ANAMON_SUP_168,	168,			0,		DEF_ANAMON_MDU_FUNC_168,	DEF_ANAMON_MDU_168,	DEF_ANAMON_NONMDU_FUNC_168,		DEF_ANAMON_NONMDU_168,	COM_VER1		},	// 168 上記発生時分
	{DEF_ANAMON_SUP_169,	169,			0,		DEF_ANAMON_MDU_FUNC_169,	DEF_ANAMON_MDU_169,	DEF_ANAMON_NONMDU_FUNC_169,		DEF_ANAMON_NONMDU_169,	COM_VER1		},	// 169 高調波含有漏洩電流現在値
	{DEF_ANAMON_SUP_170,	170,			0,		DEF_ANAMON_MDU_FUNC_170,	DEF_ANAMON_MDU_170,	DEF_ANAMON_NONMDU_FUNC_170,		DEF_ANAMON_NONMDU_170,	COM_VER1		},	// 170 高調波含有漏洩電流デマンド値
	{DEF_ANAMON_SUP_171,	171,			0,		DEF_ANAMON_MDU_FUNC_171,	DEF_ANAMON_MDU_171,	DEF_ANAMON_NONMDU_FUNC_171,		DEF_ANAMON_NONMDU_171,	COM_VER1		},	// 171 高調波含有漏洩電流デマンド最大値
	{DEF_ANAMON_SUP_172,	172,			0,		DEF_ANAMON_MDU_FUNC_172,	DEF_ANAMON_MDU_172,	DEF_ANAMON_NONMDU_FUNC_172,		DEF_ANAMON_NONMDU_172,	COM_VER1		},	// 172 上記発生年
	{DEF_ANAMON_SUP_173,	173,			0,		DEF_ANAMON_MDU_FUNC_173,	DEF_ANAMON_MDU_173,	DEF_ANAMON_NONMDU_FUNC_173,		DEF_ANAMON_NONMDU_173,	COM_VER1		},	// 173 上記発生月日
	{DEF_ANAMON_SUP_174,	174,			0,		DEF_ANAMON_MDU_FUNC_174,	DEF_ANAMON_MDU_174,	DEF_ANAMON_NONMDU_FUNC_174,		DEF_ANAMON_NONMDU_174,	COM_VER1		},	// 174 上記発生時分
	{DEF_ANAMON_SUP_175,	175,			0,		DEF_ANAMON_MDU_FUNC_175,	DEF_ANAMON_MDU_175,	DEF_ANAMON_NONMDU_FUNC_175,		DEF_ANAMON_NONMDU_175,	COM_VER1		},	// 175 1相基本波電流現在値
	{DEF_ANAMON_SUP_176,	176,			0,		DEF_ANAMON_MDU_FUNC_176,	DEF_ANAMON_MDU_176,	DEF_ANAMON_NONMDU_FUNC_176,		DEF_ANAMON_NONMDU_176,	COM_VER1		},	// 176 2相基本波電流現在値
	{DEF_ANAMON_SUP_177,	177,			0,		DEF_ANAMON_MDU_FUNC_177,	DEF_ANAMON_MDU_177,	DEF_ANAMON_NONMDU_FUNC_177,		DEF_ANAMON_NONMDU_177,	COM_VER1		},	// 177 3相基本波電流現在値
	{DEF_ANAMON_SUP_178,	178,			0,		DEF_ANAMON_MDU_FUNC_178,	DEF_ANAMON_MDU_178,	DEF_ANAMON_NONMDU_FUNC_178,		DEF_ANAMON_NONMDU_178,	COM_VER1		},	// 178 N相基本波電流現在値
	{DEF_ANAMON_SUP_179,	179,			0,		DEF_ANAMON_MDU_FUNC_179,	DEF_ANAMON_MDU_179,	DEF_ANAMON_NONMDU_FUNC_179,		DEF_ANAMON_NONMDU_179,	COM_VER1		},	// 179 基本波電流最大値
	{DEF_ANAMON_SUP_180,	180,			0,		DEF_ANAMON_MDU_FUNC_180,	DEF_ANAMON_MDU_180,	DEF_ANAMON_NONMDU_FUNC_180,		DEF_ANAMON_NONMDU_180,	COM_VER1		},	// 180 過電流引きはずし設定情報
	{DEF_ANAMON_SUP_181,	181,			0,		DEF_ANAMON_MDU_FUNC_181,	DEF_ANAMON_MDU_181,	DEF_ANAMON_NONMDU_FUNC_181,		DEF_ANAMON_NONMDU_181,	COM_VER1		},	// 181 STDピックアップﾟ電流
	{DEF_ANAMON_SUP_182,	182,			0,		DEF_ANAMON_MDU_FUNC_182,	DEF_ANAMON_MDU_182,	DEF_ANAMON_NONMDU_FUNC_182,		DEF_ANAMON_NONMDU_182,	COM_VER1		},	// 182 STD動作時間
	{DEF_ANAMON_SUP_183,	183,			0,		DEF_ANAMON_MDU_FUNC_183,	DEF_ANAMON_MDU_183,	DEF_ANAMON_NONMDU_FUNC_183,		DEF_ANAMON_NONMDU_183,	COM_VER1		},	// 183 GFRピックアップ電流
	{DEF_ANAMON_SUP_184,	184,			0,		DEF_ANAMON_MDU_FUNC_184,	DEF_ANAMON_MDU_184,	DEF_ANAMON_NONMDU_FUNC_184,		DEF_ANAMON_NONMDU_184,	COM_VER1		},	// 184 GFR動作時間
	{DEF_ANAMON_SUP_185,	185,			0,		DEF_ANAMON_MDU_FUNC_185,	DEF_ANAMON_MDU_185,	DEF_ANAMON_NONMDU_FUNC_185,		DEF_ANAMON_NONMDU_185,	COM_VER1		},	// 185 LTD時限設定電流
	{DEF_ANAMON_SUP_186,	186,			0,		DEF_ANAMON_MDU_FUNC_186,	DEF_ANAMON_MDU_186,	DEF_ANAMON_NONMDU_FUNC_186,		DEF_ANAMON_NONMDU_186,	COM_VER1		},	// 186 LTD動作時間
	{DEF_ANAMON_SUP_187,	187,			0,		DEF_ANAMON_MDU_FUNC_187,	DEF_ANAMON_MDU_187,	DEF_ANAMON_NONMDU_FUNC_187,		DEF_ANAMON_NONMDU_187,	COM_VER1		},	// 187 未使用
	{DEF_ANAMON_SUP_188,	188,			0,		DEF_ANAMON_MDU_FUNC_188,	DEF_ANAMON_MDU_188,	DEF_ANAMON_NONMDU_FUNC_188,		DEF_ANAMON_NONMDU_188,	COM_VER1		},	// 188 総合高調波電流デマンド最大値
	{DEF_ANAMON_SUP_189,	189,			0,		DEF_ANAMON_MDU_FUNC_189,	DEF_ANAMON_MDU_189,	DEF_ANAMON_NONMDU_FUNC_189,		DEF_ANAMON_NONMDU_189,	COM_VER1		},	// 189 上記発生年
	{DEF_ANAMON_SUP_190,	190,			0,		DEF_ANAMON_MDU_FUNC_190,	DEF_ANAMON_MDU_190,	DEF_ANAMON_NONMDU_FUNC_190,		DEF_ANAMON_NONMDU_190,	COM_VER1		},	// 190 上記発生月日
	{DEF_ANAMON_SUP_191,	191,			0,		DEF_ANAMON_MDU_FUNC_191,	DEF_ANAMON_MDU_191,	DEF_ANAMON_NONMDU_FUNC_191,		DEF_ANAMON_NONMDU_191,	COM_VER1		},	// 191 上記発生時分
	{DEF_ANAMON_SUP_192,	192,			0,		DEF_ANAMON_MDU_FUNC_192,	DEF_ANAMON_MDU_192,	DEF_ANAMON_NONMDU_FUNC_192,		DEF_ANAMON_NONMDU_192,	COM_VER1		},	// 192 未使用
	{DEF_ANAMON_SUP_193,	193,			0,		DEF_ANAMON_MDU_FUNC_193,	DEF_ANAMON_MDU_193,	DEF_ANAMON_NONMDU_FUNC_193,		DEF_ANAMON_NONMDU_193,	COM_VER1		},	// 193 未使用
	{DEF_ANAMON_SUP_194,	194,			0,		DEF_ANAMON_MDU_FUNC_194,	DEF_ANAMON_MDU_194,	DEF_ANAMON_NONMDU_FUNC_194,		DEF_ANAMON_NONMDU_194,	COM_VER1		},	// 194 1相総合高調波電流デマンド値
	{DEF_ANAMON_SUP_195,	195,			0,		DEF_ANAMON_MDU_FUNC_195,	DEF_ANAMON_MDU_195,	DEF_ANAMON_NONMDU_FUNC_195,		DEF_ANAMON_NONMDU_195,	COM_VER1		},	// 195 2相総合高調波電流デマンド値
	{DEF_ANAMON_SUP_196,	196,			0,		DEF_ANAMON_MDU_FUNC_196,	DEF_ANAMON_MDU_196,	DEF_ANAMON_NONMDU_FUNC_196,		DEF_ANAMON_NONMDU_196,	COM_VER1		},	// 196 3相総合高調波電流デマンド値
	{DEF_ANAMON_SUP_197,	197,			0,		DEF_ANAMON_MDU_FUNC_197,	DEF_ANAMON_MDU_197,	DEF_ANAMON_NONMDU_FUNC_197,		DEF_ANAMON_NONMDU_197,	COM_VER1		},	// 197 N相総合高調波電流デマンド値
	{DEF_ANAMON_SUP_198,	198,			0,		DEF_ANAMON_MDU_FUNC_198,	DEF_ANAMON_MDU_198,	DEF_ANAMON_NONMDU_FUNC_198,		DEF_ANAMON_NONMDU_198,	COM_VER1		},	// 198 1相総合高調波電流現在値
	{DEF_ANAMON_SUP_199,	199,			0,		DEF_ANAMON_MDU_FUNC_199,	DEF_ANAMON_MDU_199,	DEF_ANAMON_NONMDU_FUNC_199,		DEF_ANAMON_NONMDU_199,	COM_VER1		},	// 199 2相総合高調波電流現在値
	{DEF_ANAMON_SUP_200,	200,			0,		DEF_ANAMON_MDU_FUNC_200,	DEF_ANAMON_MDU_200,	DEF_ANAMON_NONMDU_FUNC_200,		DEF_ANAMON_NONMDU_200,	COM_VER1		},	// 200 3相総合高調波電流現在値
	{DEF_ANAMON_SUP_201,	201,			0,		DEF_ANAMON_MDU_FUNC_201,	DEF_ANAMON_MDU_201,	DEF_ANAMON_NONMDU_FUNC_201,		DEF_ANAMON_NONMDU_201,	COM_VER1		},	// 201 N相総合高調波電流現在値
	{DEF_ANAMON_SUP_202,	202,			0,		DEF_ANAMON_MDU_FUNC_202,	DEF_ANAMON_MDU_202,	DEF_ANAMON_NONMDU_FUNC_202,		DEF_ANAMON_NONMDU_202,	COM_VER1		},	// 202 1相3次高調波電流現在値
	{DEF_ANAMON_SUP_203,	203,			0,		DEF_ANAMON_MDU_FUNC_203,	DEF_ANAMON_MDU_203,	DEF_ANAMON_NONMDU_FUNC_203,		DEF_ANAMON_NONMDU_203,	COM_VER1		},	// 203 1相5次高調波電流現在値
	{DEF_ANAMON_SUP_204,	204,			0,		DEF_ANAMON_MDU_FUNC_204,	DEF_ANAMON_MDU_204,	DEF_ANAMON_NONMDU_FUNC_204,		DEF_ANAMON_NONMDU_204,	COM_VER1		},	// 204 1相7次高調波電流現在値
	{DEF_ANAMON_SUP_205,	205,			0,		DEF_ANAMON_MDU_FUNC_205,	DEF_ANAMON_MDU_205,	DEF_ANAMON_NONMDU_FUNC_205,		DEF_ANAMON_NONMDU_205,	COM_VER1		},	// 205 2相3次高調波電流現在値
	{DEF_ANAMON_SUP_206,	206,			0,		DEF_ANAMON_MDU_FUNC_206,	DEF_ANAMON_MDU_206,	DEF_ANAMON_NONMDU_FUNC_206,		DEF_ANAMON_NONMDU_206,	COM_VER1		},	// 206 2相5次高調波電流現在値
	{DEF_ANAMON_SUP_207,	207,			0,		DEF_ANAMON_MDU_FUNC_207,	DEF_ANAMON_MDU_207,	DEF_ANAMON_NONMDU_FUNC_207,		DEF_ANAMON_NONMDU_207,	COM_VER1		},	// 207 2相7次高調波電流現在値
	{DEF_ANAMON_SUP_208,	208,			0,		DEF_ANAMON_MDU_FUNC_208,	DEF_ANAMON_MDU_208,	DEF_ANAMON_NONMDU_FUNC_208,		DEF_ANAMON_NONMDU_208,	COM_VER1		},	// 208 3相3次高調波電流現在値
	{DEF_ANAMON_SUP_209,	209,			0,		DEF_ANAMON_MDU_FUNC_209,	DEF_ANAMON_MDU_209,	DEF_ANAMON_NONMDU_FUNC_209,		DEF_ANAMON_NONMDU_209,	COM_VER1		},	// 209 3相5次高調波電流現在値
	{DEF_ANAMON_SUP_210,	210,			0,		DEF_ANAMON_MDU_FUNC_210,	DEF_ANAMON_MDU_210,	DEF_ANAMON_NONMDU_FUNC_210,		DEF_ANAMON_NONMDU_210,	COM_VER1		},	// 210 3相7次高調波電流現在値
	{DEF_ANAMON_SUP_211,	211,			0,		DEF_ANAMON_MDU_FUNC_211,	DEF_ANAMON_MDU_211,	DEF_ANAMON_NONMDU_FUNC_211,		DEF_ANAMON_NONMDU_211,	COM_VER1		},	// 211 N相3次高調波電流現在値
	{DEF_ANAMON_SUP_212,	212,			0,		DEF_ANAMON_MDU_FUNC_212,	DEF_ANAMON_MDU_212,	DEF_ANAMON_NONMDU_FUNC_212,		DEF_ANAMON_NONMDU_212,	COM_VER1		},	// 212 N相5次高調波電流現在値
	{DEF_ANAMON_SUP_213,	213,			0,		DEF_ANAMON_MDU_FUNC_213,	DEF_ANAMON_MDU_213,	DEF_ANAMON_NONMDU_FUNC_213,		DEF_ANAMON_NONMDU_213,	COM_VER1		},	// 213 N相7次高調波電流現在値
	{DEF_ANAMON_SUP_214,	214,			0,		DEF_ANAMON_MDU_FUNC_214,	DEF_ANAMON_MDU_214,	DEF_ANAMON_NONMDU_FUNC_214,		DEF_ANAMON_NONMDU_214,	COM_VER1		},	// 214 3次高調波電流最大値
	{DEF_ANAMON_SUP_215,	215,			0,		DEF_ANAMON_MDU_FUNC_215,	DEF_ANAMON_MDU_215,	DEF_ANAMON_NONMDU_FUNC_215,		DEF_ANAMON_NONMDU_215,	COM_VER1		},	// 215 上記発生年
	{DEF_ANAMON_SUP_216,	216,			0,		DEF_ANAMON_MDU_FUNC_216,	DEF_ANAMON_MDU_216,	DEF_ANAMON_NONMDU_FUNC_216,		DEF_ANAMON_NONMDU_216,	COM_VER1		},	// 216 上記発生月日
	{DEF_ANAMON_SUP_217,	217,			0,		DEF_ANAMON_MDU_FUNC_217,	DEF_ANAMON_MDU_217,	DEF_ANAMON_NONMDU_FUNC_217,		DEF_ANAMON_NONMDU_217,	COM_VER1		},	// 217 上記発生時分
	{DEF_ANAMON_SUP_218,	218,			0,		DEF_ANAMON_MDU_FUNC_218,	DEF_ANAMON_MDU_218,	DEF_ANAMON_NONMDU_FUNC_218,		DEF_ANAMON_NONMDU_218,	COM_VER1		},	// 218 5次高調波電流最大値
	{DEF_ANAMON_SUP_219,	219,			0,		DEF_ANAMON_MDU_FUNC_219,	DEF_ANAMON_MDU_219,	DEF_ANAMON_NONMDU_FUNC_219,		DEF_ANAMON_NONMDU_219,	COM_VER1		},	// 219 上記発生年
	{DEF_ANAMON_SUP_220,	220,			0,		DEF_ANAMON_MDU_FUNC_220,	DEF_ANAMON_MDU_220,	DEF_ANAMON_NONMDU_FUNC_220,		DEF_ANAMON_NONMDU_220,	COM_VER1		},	// 220 上記発生月日
	{DEF_ANAMON_SUP_221,	221,			0,		DEF_ANAMON_MDU_FUNC_221,	DEF_ANAMON_MDU_221,	DEF_ANAMON_NONMDU_FUNC_221,		DEF_ANAMON_NONMDU_221,	COM_VER1		},	// 221 上記発生時分
	{DEF_ANAMON_SUP_222,	222,			0,		DEF_ANAMON_MDU_FUNC_222,	DEF_ANAMON_MDU_222,	DEF_ANAMON_NONMDU_FUNC_222,		DEF_ANAMON_NONMDU_222,	COM_VER1		},	// 222 7次高調波電流最大値
	{DEF_ANAMON_SUP_223,	223,			0,		DEF_ANAMON_MDU_FUNC_223,	DEF_ANAMON_MDU_223,	DEF_ANAMON_NONMDU_FUNC_223,		DEF_ANAMON_NONMDU_223,	COM_VER1		},	// 223 上記発生年
	{DEF_ANAMON_SUP_224,	224,			0,		DEF_ANAMON_MDU_FUNC_224,	DEF_ANAMON_MDU_224,	DEF_ANAMON_NONMDU_FUNC_224,		DEF_ANAMON_NONMDU_224,	COM_VER1		},	// 224 上記発生月日
	{DEF_ANAMON_SUP_225,	225,			0,		DEF_ANAMON_MDU_FUNC_225,	DEF_ANAMON_MDU_225,	DEF_ANAMON_NONMDU_FUNC_225,		DEF_ANAMON_NONMDU_225,	COM_VER1		},	// 225 上記発生時分
	{DEF_ANAMON_SUP_226,	226,			0,		DEF_ANAMON_MDU_FUNC_226,	DEF_ANAMON_MDU_226,	DEF_ANAMON_NONMDU_FUNC_226,		DEF_ANAMON_NONMDU_226,	COM_VER1		},	// 226 未使用(電力デマンド最小値)
	{DEF_ANAMON_SUP_227,	227,			0,		DEF_ANAMON_MDU_FUNC_227,	DEF_ANAMON_MDU_227,	DEF_ANAMON_NONMDU_FUNC_227,		DEF_ANAMON_NONMDU_227,	COM_VER1		},	// 227 未使用
	{DEF_ANAMON_SUP_228,	228,			0,		DEF_ANAMON_MDU_FUNC_228,	DEF_ANAMON_MDU_228,	DEF_ANAMON_NONMDU_FUNC_228,		DEF_ANAMON_NONMDU_228,	COM_VER1		},	// 228 未使用
	{DEF_ANAMON_SUP_229,	229,			0,		DEF_ANAMON_MDU_FUNC_229,	DEF_ANAMON_MDU_229,	DEF_ANAMON_NONMDU_FUNC_229,		DEF_ANAMON_NONMDU_229,	COM_VER1		},	// 229 未使用
	{DEF_ANAMON_SUP_230,	230,			0,		DEF_ANAMON_MDU_FUNC_230,	DEF_ANAMON_MDU_230,	DEF_ANAMON_NONMDU_FUNC_230,		DEF_ANAMON_NONMDU_230,	COM_VER1		},	// 230 未使用(漏洩電流デマンド最小値)
	{DEF_ANAMON_SUP_231,	231,			0,		DEF_ANAMON_MDU_FUNC_231,	DEF_ANAMON_MDU_231,	DEF_ANAMON_NONMDU_FUNC_231,		DEF_ANAMON_NONMDU_231,	COM_VER1		},	// 231 未使用
	{DEF_ANAMON_SUP_232,	232,			0,		DEF_ANAMON_MDU_FUNC_232,	DEF_ANAMON_MDU_232,	DEF_ANAMON_NONMDU_FUNC_232,		DEF_ANAMON_NONMDU_232,	COM_VER1		},	// 232 未使用
	{DEF_ANAMON_SUP_233,	233,			0,		DEF_ANAMON_MDU_FUNC_233,	DEF_ANAMON_MDU_233,	DEF_ANAMON_NONMDU_FUNC_233,		DEF_ANAMON_NONMDU_233,	COM_VER1		},	// 233 未使用
	{DEF_ANAMON_SUP_234,	234,			0,		DEF_ANAMON_MDU_FUNC_234,	DEF_ANAMON_MDU_234,	DEF_ANAMON_NONMDU_FUNC_234,		DEF_ANAMON_NONMDU_234,	COM_VER1		},	// 234 未使用(高調波含有漏洩電流ﾃﾞﾏﾝﾄﾞ最小値)
	{DEF_ANAMON_SUP_235,	235,			0,		DEF_ANAMON_MDU_FUNC_235,	DEF_ANAMON_MDU_235,	DEF_ANAMON_NONMDU_FUNC_235,		DEF_ANAMON_NONMDU_235,	COM_VER1		},	// 235 アラーム設定情報
	{DEF_ANAMON_SUP_236,	236,			0,		DEF_ANAMON_MDU_FUNC_236,	DEF_ANAMON_MDU_236,	DEF_ANAMON_NONMDU_FUNC_236,		DEF_ANAMON_NONMDU_236,	COM_VER1		},	// 236 電流デマンド設定値
	{DEF_ANAMON_SUP_237,	237,			0,		DEF_ANAMON_MDU_FUNC_237,	DEF_ANAMON_MDU_237,	DEF_ANAMON_NONMDU_FUNC_237,		DEF_ANAMON_NONMDU_237,	COM_VER1		},	// 237 電流デマンド時限設定
	{DEF_ANAMON_SUP_238,	238,			0,		DEF_ANAMON_MDU_FUNC_238,	DEF_ANAMON_MDU_238,	DEF_ANAMON_NONMDU_FUNC_238,		DEF_ANAMON_NONMDU_238,	COM_VER1		},	// 238 不平衡アラーム設定
	{DEF_ANAMON_SUP_239,	239,			0,		DEF_ANAMON_MDU_FUNC_239,	DEF_ANAMON_MDU_239,	DEF_ANAMON_NONMDU_FUNC_239,		DEF_ANAMON_NONMDU_239,	COM_VER1		},	// 239 不平衡アラーム動作時間
	{DEF_ANAMON_SUP_240,	240,			0,		DEF_ANAMON_MDU_FUNC_240,	DEF_ANAMON_MDU_240,	DEF_ANAMON_NONMDU_FUNC_240,		DEF_ANAMON_NONMDU_240,	COM_VER1		},	// 240 欠相アラーム設定
	{DEF_ANAMON_SUP_241,	241,			0,		DEF_ANAMON_MDU_FUNC_241,	DEF_ANAMON_MDU_241,	DEF_ANAMON_NONMDU_FUNC_241,		DEF_ANAMON_NONMDU_241,	COM_VER1		},	// 241 欠相アラーム動作時間
	{DEF_ANAMON_SUP_242,	242,			0,		DEF_ANAMON_MDU_FUNC_242,	DEF_ANAMON_MDU_242,	DEF_ANAMON_NONMDU_FUNC_242,		DEF_ANAMON_NONMDU_242,	COM_VER1		},	// 242 TALピックアップ温度
	{DEF_ANAMON_SUP_243,	243,			0,		DEF_ANAMON_MDU_FUNC_243,	DEF_ANAMON_MDU_243,	DEF_ANAMON_NONMDU_FUNC_243,		DEF_ANAMON_NONMDU_243,	COM_VER1		},	// 243 TAL動作時間
	{DEF_ANAMON_SUP_244,	244,			0,		DEF_ANAMON_MDU_FUNC_244,	DEF_ANAMON_MDU_244,	DEF_ANAMON_NONMDU_FUNC_244,		DEF_ANAMON_NONMDU_244,	COM_VER1		},	// 244 EPAL感度電流
	{DEF_ANAMON_SUP_245,	245,			0,		DEF_ANAMON_MDU_FUNC_245,	DEF_ANAMON_MDU_245,	DEF_ANAMON_NONMDU_FUNC_245,		DEF_ANAMON_NONMDU_245,	COM_VER1		},	// 245 EPAL動作時間
	{DEF_ANAMON_SUP_246,	246,			0,		DEF_ANAMON_MDU_FUNC_246,	DEF_ANAMON_MDU_246,	DEF_ANAMON_NONMDU_FUNC_246,		DEF_ANAMON_NONMDU_246,	COM_VER1		},	// 246 未使用
	{DEF_ANAMON_SUP_247,	247,			0,		DEF_ANAMON_MDU_FUNC_247,	DEF_ANAMON_MDU_247,	DEF_ANAMON_NONMDU_FUNC_247,		DEF_ANAMON_NONMDU_247,	COM_VER1		},	// 247 電力現在値（小数2桁、3桁）
	{DEF_ANAMON_SUP_248,	248,			0,		DEF_ANAMON_MDU_FUNC_248,	DEF_ANAMON_MDU_248,	DEF_ANAMON_NONMDU_FUNC_248,		DEF_ANAMON_NONMDU_248,	COM_VER1		},	// 248 未使用
	{DEF_ANAMON_SUP_249,	249,			0,		DEF_ANAMON_MDU_FUNC_249,	DEF_ANAMON_MDU_249,	DEF_ANAMON_NONMDU_FUNC_249,		DEF_ANAMON_NONMDU_249,	COM_VER1		},	// 249 未使用
	{DEF_ANAMON_SUP_250,	250,			0,		DEF_ANAMON_MDU_FUNC_250,	DEF_ANAMON_MDU_250,	DEF_ANAMON_NONMDU_FUNC_250,		DEF_ANAMON_NONMDU_250,	COM_VER1		},	// 250 未使用
	{DEF_ANAMON_SUP_251,	251,			0,		DEF_ANAMON_MDU_FUNC_251,	DEF_ANAMON_MDU_251,	DEF_ANAMON_NONMDU_FUNC_251,		DEF_ANAMON_NONMDU_251,	COM_VER1		},	// 251 無効電力現在値（小数2桁、3桁）
	{DEF_ANAMON_SUP_252,	252,			0,		DEF_ANAMON_MDU_FUNC_252,	DEF_ANAMON_MDU_252,	DEF_ANAMON_NONMDU_FUNC_252,		DEF_ANAMON_NONMDU_252,	COM_VER1		},	// 252 未使用
	{DEF_ANAMON_SUP_253,	253,			0,		DEF_ANAMON_MDU_FUNC_253,	DEF_ANAMON_MDU_253,	DEF_ANAMON_NONMDU_FUNC_253,		DEF_ANAMON_NONMDU_253,	COM_VER1		},	// 253 未使用
	{DEF_ANAMON_SUP_254,	254,			0,		DEF_ANAMON_MDU_FUNC_254,	DEF_ANAMON_MDU_254,	DEF_ANAMON_NONMDU_FUNC_254,		DEF_ANAMON_NONMDU_254,	COM_VER1		},	// 254 B/NET接続有無設定値
	{DEF_ANAMON_SUP_255,	255,			0,		DEF_ANAMON_MDU_FUNC_255,	DEF_ANAMON_MDU_255,	DEF_ANAMON_NONMDU_FUNC_255,		DEF_ANAMON_NONMDU_255,	COM_VER1		},	// 255 上下限監視要否設定値
	{(ushort)BNET_TBL_END,	BNET_TBL_END,	0,		(Settbl)dummy_err,			(int *)NULL,		(Settbl)dummy_err,				(int *)NULL,			COM_VER1		}	// 終了コード
//@[B001] 2015-02-17 壬生(変更) end
};

//----------------------------------------------------------------------------------------
//	アナログ出力解析テーブル															//
//----------------------------------------------------------------------------------------
const BNET_ANALOG_SET_TBL	bnet_analog_set_tbl[] = {
	//-------------------------------------------------------------------
	//	共通								|処理モジュール				|
	//----------------------|-------------------------------------------|
	// 対応機種				|ﾁｬﾝﾈﾙ			|							|
	// support				|ch				|proc			 			|
	//-------------------------------------------------------------------
	{DEF_ANASET_SUP_032,	32,				(Settbl)aSet_demd			},			// 032 デマンド時限
	{DEF_ANASET_SUP_033,	33,				(Settbl)aSet_i_epal			},			// 033 EPAL設定値
	{DEF_ANASET_SUP_034,	34,				(Settbl)aSet_analog_ch1		},			// 034 アナログch設定値1
	{DEF_ANASET_SUP_035,	35,				(Settbl)aSet_analog_ch2		},			// 035 アナログch設定値2
	{DEF_ANASET_SUP_036,	36,				(Settbl)aSet_alarm_type		},			// 036 警報リセット方式設定値
	{DEF_ANASET_SUP_037,	37,				(Settbl)aSet_phase			},			// 037 相線式
	{DEF_ANASET_SUP_044,	44,				(Settbl)aSet_set_phase		},			// 044 相切替設定値
	{DEF_ANASET_SUP_181,	181,			(Settbl)aSet_is				},			// 181 STDピックアップ電流
	{DEF_ANASET_SUP_182,	182,			(Settbl)aSet_ts				},			// 182 STD動作時間
	{DEF_ANASET_SUP_183,	183,			(Settbl)aSet_ig				},			// 183 GFRピックアップ電流
	{DEF_ANASET_SUP_184,	184,			(Settbl)aSet_tg				},			// 184 GFR動作時間
	{DEF_ANASET_SUP_185,	185,			(Settbl)aSet_il				},			// 185 LTD時限設定電流
	{DEF_ANASET_SUP_186,	186,			(Settbl)aSet_tl				},			// 186 LTD動作時間
	{DEF_ANASET_SUP_235,	235,			(Settbl)aSet_al_sel			},			// 235 アラーム設定情報
	{DEF_ANASET_SUP_236,	236,			(Settbl)aSet_ide_al_pu_set	},			// 236 電流デマンド設定値
	{DEF_ANASET_SUP_237,	237,			(Settbl)aSet_t_ide			},			// 237 電流デマンド時限設定
	{DEF_ANASET_SUP_238,	238,			(Settbl)aSet_iub_al_pu_set	},			// 238 不平衡アラーム設定
	{DEF_ANASET_SUP_239,	239,			(Settbl)aSet_t_iub_al		},			// 239 不平衡アラーム動作時間
	{DEF_ANASET_SUP_240,	240,			(Settbl)aSet_i_lal_pu_set	},			// 240 欠相アラーム設定
	{DEF_ANASET_SUP_241,	241,			(Settbl)aSet_t_i_lal		},			// 241 欠相アラーム動作時間
	{DEF_ANASET_SUP_242,	242,			(Settbl)aSet_tal_pu_set		},			// 242 TALピックアップ電流
	{DEF_ANASET_SUP_243,	243,			(Settbl)aSet_t_tal			},			// 243 TAL動作時間
	{DEF_ANASET_SUP_244,	244,			(Settbl)aSet_ie_pal			},			// 244 EPAL感度電流
	{DEF_ANASET_SUP_245,	245,			(Settbl)aSet_te_pal			},			// 245 EPAL動作時間
	{DEF_ANASET_SUP_254,	254,			(Settbl)aSet_bnet			},			// 254 B/NET接続有無設定値
	{DEF_ANASET_SUP_255,	255,			(Settbl)aSet_chk_alarm		},			// 255 上下限監視要否設定値
	{DEF_NON,				BNET_TBL_END,	(Settbl)(-1)				}			// 終了コード
};

//----------------------------------------------------------------------------------------
//	カウンタモニタ解析テーブル															//
//----------------------------------------------------------------------------------------
const BNET_CNT_MON_TBL	bnet_cnt_mon_tbl[] = {
	//--------------------------------------------------------------------------------------------------------------- ---------------------- 
	//	共通												|処理モジュール					|データ格納先			| 新旧チェック			| 
	//----------------------|---------------|---------------|-------------------------------|-----------------------| ----------------------| 
	// 対応機種				|ﾁｬﾝﾈﾙ			|時計ICｴﾗｰ		|								|						| 						| 
	// support				|ch				|watcherr		|proc			 				|*des					| *newold				|
	//--------------------------------------------------------------------------------------------------------------- ---------------------- 
//@[B001] 2015-02-17 壬生(変更) start
//@	{DEF_CNTMON_SUP_063,	63,				OFF,			(CntMon)cMon_wh_date,			DEF_CNTMON_063				},	//063 電力量（積算値）
//@	{DEF_CNTMON_SUP_064,	64,				OFF,			(CntMon)cMon_mon_wh_date,		DEF_CNTMON_064				},	//064 モニタ電力量（小数点以下2桁）
//@	{DEF_CNTMON_SUP_065,	65,				OFF,			(CntMon)cMon_tstmon_wh_date1,	DEF_CNTMON_065				},	//065 テストモニタ電力量1（小数点以下3桁）
//@	{DEF_CNTMON_SUP_066,	66,				OFF,			(CntMon)cMon_tstmon_wh_date2,	DEF_CNTMON_066				},	//066 テストモニタ電力量2（小数点以下4桁）
//@	{DEF_CNTMON_SUP_092,	92,				OFF,			(CntMon)cMon_wh1_date,			DEF_CNTMON_092				},	//092 時間電力量
//@	{DEF_CNTMON_SUP_093,	93,				OFF,			(CntMon)cMon_wh1max_data,		DEF_CNTMON_093				},	//093 時間電力量最大値
//@	{DEF_CNTMON_SUP_094,	94,				OFF,			(CntMon)cMon_wh1max_data_year,	DEF_CNTMON_094				},	//094 上記発生年
//@	{DEF_CNTMON_SUP_095,	95,				OFF,			(CntMon)cMon_other,				DEF_CNTMON_095				},	//095 上記発生月日
//@	{DEF_CNTMON_SUP_096,	96,				OFF,			(CntMon)cMon_other,				DEF_CNTMON_096				},	//096 上記発生時分
//@	{DEF_CNTMON_SUP_111,	111,			OFF,			(CntMon)cMon_var_data,			DEF_CNTMON_111				},	//111 無効電力量（積算値）
//@	{DEF_CNTMON_SUP_112,	112,			OFF,			(CntMon)cMon_mon_var_data,		DEF_CNTMON_112				},	//112 モニタ無効電力量（小数点以下2桁）
//@	{DEF_CNTMON_SUP_113,	113,			OFF,			(CntMon)cMon_tstmon_var_data1,	DEF_CNTMON_113				},	//113 テストモニタ無効電力量1（小数点以下3桁）
//@	{DEF_CNTMON_SUP_114,	114,			OFF,			(CntMon)cMon_tstmon_var_data2,	DEF_CNTMON_114				},	//114 テストモニタ無効電力量2（小数点以下4桁）
//@	{DEF_CNTMON_SUP_156,	156,			OFF,			(CntMon)cMon_varh1_data,		DEF_CNTMON_156				},	//156 時間無効電力量
//@	{DEF_CNTMON_SUP_157,	157,			OFF,			(CntMon)cMon_varh1max_data,		DEF_CNTMON_157				},	//157 時間無効電力量最大値
//@	{DEF_CNTMON_SUP_158,	158,			OFF,			(CntMon)cMon_varh1max_data_year,DEF_CNTMON_158				},	//158 上記発生年
//@	{DEF_CNTMON_SUP_159,	159,			OFF,			(CntMon)cMon_other,				DEF_CNTMON_159				},	//159 上記発生月日
//@	{DEF_CNTMON_SUP_160,	160,			OFF,			(CntMon)cMon_other,				DEF_CNTMON_160				},	//160 上記発生時分
//@	{DEF_CNTMON_SUP_250,	250,			OFF,			(CntMon)cMon_sw_version,		DEF_CNTMON_250				},	//250 S/Wバージョン
//@
//@	{DEF_CNTMON_SUP_253,	253,			ON,				(CntMon)cMon_time,				DEF_CNTMON_253				},	//253 日付モニタ
//@	{DEF_CNTMON_SUP_254,	254,			ON,				(CntMon)cMon_time,				DEF_CNTMON_254				},	//254 時刻モニタ
//@
//@	{(ushort)BNET_TBL_END,	BNET_TBL_END,	OFF,			(CntMon)(-1),					(int *)(-1)					}	// 終了コード
	
	{DEF_CNTMON_SUP_063,	63,				OFF,			(CntMon)cMon_wh_date,			DEF_CNTMON_063,			COM_VER1				},	//063 電力量（積算値）
	{DEF_CNTMON_SUP_064,	64,				OFF,			(CntMon)cMon_mon_wh_date,		DEF_CNTMON_064,			COM_VER1				},	//064 モニタ電力量（小数点以下2桁）
	{DEF_CNTMON_SUP_065,	65,				OFF,			(CntMon)cMon_tstmon_wh_date1,	DEF_CNTMON_065,			COM_VER1				},	//065 テストモニタ電力量1（小数点以下3桁）
	{DEF_CNTMON_SUP_066,	66,				OFF,			(CntMon)cMon_tstmon_wh_date2,	DEF_CNTMON_066,			COM_VER1				},	//066 テストモニタ電力量2（小数点以下4桁）
	{DEF_CNTMON_SUP_092,	92,				OFF,			(CntMon)cMon_wh1_date,			DEF_CNTMON_092,			COM_VER1				},	//092 時間電力量
	{DEF_CNTMON_SUP_093,	93,				OFF,			(CntMon)cMon_wh1max_data,		DEF_CNTMON_093,			COM_VER1				},	//093 時間電力量最大値
	{DEF_CNTMON_SUP_094,	94,				OFF,			(CntMon)cMon_wh1max_data_year,	DEF_CNTMON_094,			COM_VER1				},	//094 上記発生年
	{DEF_CNTMON_SUP_095,	95,				OFF,			(CntMon)cMon_other,				DEF_CNTMON_095,			COM_VER1				},	//095 上記発生月日
	{DEF_CNTMON_SUP_096,	96,				OFF,			(CntMon)cMon_other,				DEF_CNTMON_096,			COM_VER1				},	//096 上記発生時分
	{DEF_CNTMON_SUP_111,	111,			OFF,			(CntMon)cMon_var_data,			DEF_CNTMON_111,			COM_VER1				},	//111 無効電力量（積算値）
	{DEF_CNTMON_SUP_112,	112,			OFF,			(CntMon)cMon_mon_var_data,		DEF_CNTMON_112,			COM_VER1				},	//112 モニタ無効電力量（小数点以下2桁）
	{DEF_CNTMON_SUP_113,	113,			OFF,			(CntMon)cMon_tstmon_var_data1,	DEF_CNTMON_113,			COM_VER1				},	//113 テストモニタ無効電力量1（小数点以下3桁）
	{DEF_CNTMON_SUP_114,	114,			OFF,			(CntMon)cMon_tstmon_var_data2,	DEF_CNTMON_114,			COM_VER1				},	//114 テストモニタ無効電力量2（小数点以下4桁）
	{DEF_CNTMON_SUP_156,	156,			OFF,			(CntMon)cMon_varh1_data,		DEF_CNTMON_156,			COM_VER1				},	//156 時間無効電力量
	{DEF_CNTMON_SUP_157,	157,			OFF,			(CntMon)cMon_varh1max_data,		DEF_CNTMON_157,			COM_VER1				},	//157 時間無効電力量最大値
	{DEF_CNTMON_SUP_158,	158,			OFF,			(CntMon)cMon_varh1max_data_year,DEF_CNTMON_158,			COM_VER1				},	//158 上記発生年
	{DEF_CNTMON_SUP_159,	159,			OFF,			(CntMon)cMon_other,				DEF_CNTMON_159,			COM_VER1				},	//159 上記発生月日
	{DEF_CNTMON_SUP_160,	160,			OFF,			(CntMon)cMon_other,				DEF_CNTMON_160,			COM_VER1				},	//160 上記発生時分
	{DEF_CNTMON_SUP_250,	250,			OFF,			(CntMon)cMon_sw_version,		DEF_CNTMON_250,			COM_VER1				},	//250 S/Wバージョン
	{DEF_CNTMON_SUP_253,	253,			ON,				(CntMon)cMon_time,				DEF_CNTMON_253,			COM_VER1				},	//253 日付モニタ
	{DEF_CNTMON_SUP_254,	254,			ON,				(CntMon)cMon_time,				DEF_CNTMON_254,			COM_VER1				},	//254 時刻モニタ
	{DEF_CNTMON_SUP_067,	67,				OFF,			(CntMon)cMon_regwh_date,		DEF_CNTMON_067,			COM_VER2				},	//067 電力量（回生）※コマンドVer対応により追加[B001]
	{DEF_CNTMON_SUP_068,	68,				OFF,			(CntMon)cMon_mon_regwh_date,	DEF_CNTMON_068,			COM_VER2				},	//068 モニタ電力量(回生)（小数点以下2桁）※コマンドVer対応により追加[B001]
	{DEF_CNTMON_SUP_069,	69,				OFF,			(CntMon)cMon_tstmon_regwh_date1,DEF_CNTMON_069,			COM_VER2				},	//069 テストモニタ電力量1（小数点以下3桁）※コマンドVer対応により追加[B001]
	{DEF_CNTMON_SUP_070,	70,				OFF,			(CntMon)cMon_tstmon_regwh_date2,DEF_CNTMON_070,			COM_VER2				},	//070 テストモニタ電力量2（小数点以下4桁）※コマンドVer対応により追加[B001]
	{(ushort)BNET_TBL_END,	BNET_TBL_END,	OFF,			(CntMon)(-1),					(int *)(-1),			COM_VER1				}	// 終了コード
//@[B001] 2015-02-17 壬生(変更) end
};

//----------------------------------------------------------------------------------------
//	カウンタセット解析テーブル															//
//----------------------------------------------------------------------------------------
const BNET_CNT_SET_TBL	bnet_cnt_set_tbl[] = {
	//--------------------------------------------------------------------------------------------------
	//	共通											|処理モジュール			|新旧チェック			|
	//----------------------|---------------|-----------------------------------|-----------------------|
	// 対応機種				|ﾁｬﾝﾈﾙ			|時計ICｴﾗｰ	|						|						|
	// support				|ch				|watcherr	|proc			 		|newold			 		|
	//--------------------------------------------------------------------------------------------------
//@[B001] 2015-02-17 壬生(追加) start
//@	{DEF_CNTSET_SUP_063,	63,				OFF,		(CntSet)cSet_whm		},			//063 電力量（積算値）
//@	{DEF_CNTSET_SUP_111,	111,			OFF,		(CntSet)cSet_varh		},			//111 無効電力量（積算値）
//@	{DEF_CNTSET_SUP_253,	253,			ON,			(CntSet)cSet_date		},			//253 日付セット
//@	{DEF_CNTSET_SUP_254,	254,			ON,			(CntSet)cSet_time		},			//254 時刻セット
//@	{(ushort)BNET_TBL_END,	BNET_TBL_END,	OFF,		(CntSet)(-1)			}			// 終了コード
	
	{DEF_CNTSET_SUP_063,	63,				OFF,		(CntSet)cSet_whm,		COM_VER1				},			//063 電力量（積算値）
	{DEF_CNTSET_SUP_111,	111,			OFF,		(CntSet)cSet_varh,		COM_VER1				},			//111 無効電力量（積算値）
	{DEF_CNTSET_SUP_253,	253,			ON,			(CntSet)cSet_date,		COM_VER1				},			//253 日付セット
	{DEF_CNTSET_SUP_254,	254,			ON,			(CntSet)cSet_time,		COM_VER1				},			//254 時刻セット
	{DEF_CNTSET_SUP_067,	67,				OFF,		(CntSet)cSet_regwhm,	COM_VER2				},			//067 電力量(回生)（積算値）※コマンドVer対応により追加[B001]
	{(ushort)BNET_TBL_END,	BNET_TBL_END,	OFF,		(CntSet)(-1),			COM_VER1				}			// 終了コード
//@[B001] 2015-02-17 壬生(追加) end
};

//----------------------------------------------------------------------------------------
//	アナログデータ出力デマンド時限変換テーブル											//
//----------------------------------------------------------------------------------------
#define		DEF_DM_MAX					(0x000f)			//16
static const ushort	bnet_analogout_set_dm_tbl[] = {
	DM_TM_0S,DM_TM_60S,DM_TM_120S,DM_TM_180S,DM_TM_240S,DM_TM_300S,DM_TM_360S,DM_TM_420S,DM_TM_480S,DM_TM_540S,
	DM_TM_600S,DM_TM_660S,DM_TM_720S,DM_TM_780S,DM_TM_840S,DM_TM_900S
};

//----------------------------------------------------------------------------------------
//	アナログモニタデータデマンド時限変換テーブル										//
//----------------------------------------------------------------------------------------
#define		DEF_DM_MON_MAX				(0x0017)			//23
static const ushort	bnet_analogmon_set_dm_tbl[] = {
	0x0000,0x0002,0x0002,0x0002,0x0002,0x0002,0x0001,0x0002,0x0003,0x0004,
	0x0005,0x0006,0x0007,0x0008,0x0009,0x000a,0x000b,0x000c,0x000d,0x000e,
	0x000f,0x0002,0x0002,0x0002
};

//----------------------------------------------------------------------------------------
//	アナログデータ出力相線式変換テーブル												//
//----------------------------------------------------------------------------------------
#define		DEF_PHASE_UART_11			(0x0000)			//0
#define		DEF_PHASE_UART_13			(0x0001)			//1
#define		DEF_PHASE_UART_33			(0x0002)			//2
#define		DEF_PHASE_UART_34			(0x0003)			//3
static const ushort	bnet_analogout_set_phase_tbl[] = {
	0x0000,DEF_PHASE_UART_11,DEF_PHASE_UART_13,DEF_PHASE_UART_33,DEF_PHASE_UART_34
};

//----------------------------------------------------------------------------------------
//	アナログモニタ相線式変換テーブル													//
//----------------------------------------------------------------------------------------
#define		DEF_PHASE_BNET_11			(0x0001)			//0
#define		DEF_PHASE_BNET_13			(0x0002)			//1
#define		DEF_PHASE_BNET_33			(0x0003)			//2
#define		DEF_PHASE_BNET_34			(0x0004)			//3
static const ushort	bnet_analogmon_set_phase_tbl[] = {
	DEF_PHASE_BNET_11,DEF_PHASE_BNET_13,DEF_PHASE_BNET_33,DEF_PHASE_BNET_34
};

//----------------------------------------------------------------------------------------
//	アナログデータ出力STDピックアップ検索テーブル										//
//----------------------------------------------------------------------------------------
	const ushort	bnet_analogout_is_tbl[] = {
	10,15,20,25,30,35,40,50,60,70,80,90,100,(-1)
};

//----------------------------------------------------------------------------------------
//	アナログデータ出力LTD時限設定電流検索テーブル										//
//----------------------------------------------------------------------------------------
	const ushort	bnet_analogout_il_tbl[] = {
	200,300,400,500,600,(-1)
};

//----------------------------------------------------------------------------------------
//	アナログモニタ事故電流 漏電トリップ以外 計算用データテーブル						//
//----------------------------------------------------------------------------------------
typedef struct _ANALOGMON_CHG_ITRIP_DATA {	//トリップ設定値
	ushort				round;			// 四捨五入値 
	ushort				upper;			// 上限値 
} ANALOGMON_CHG_ITRIP_DATA;

static const ANALOGMON_CHG_ITRIP_DATA	analogmon_chg_itrip_data[] = {
	//四捨五入値	上限値
	{ 5,			16000	},			// INST
	{ 5,			16000	},			// STD
	{ 5,			0		},			// 地絡
	{ 5,			16000	},			// LTD
	{ 5,			0		},			// 漏電(未使用：仮の値)
	{ 5,			0		},			// 欠相
	{ 5,			0		},			// タイマ
	{ 5,			0		}			// IGR
};

// 機種設定値 
static const ushort	analogmon_chg_btype_data[] = {
	0x0001,0x0002,0x0003
};

typedef struct _ANALOGMON_CHG_ICT_DATA {	// CT定格設定値 
	ushort				bnet;			// B/NET値 
	ushort				uart;			// 内部通信値 
} ANALOGMON_CHG_ICT_DATA;

static const ANALOGMON_CHG_ICT_DATA	analogmon_chg_ict_data[] = {
	//B/NET値		内部通信値
	{0x00fa,		CT_RATIO_NONE	},	// 250A
	{0x0020,		CT_RATIO_32A	},	// 32A
	{0x003f,		CT_RATIO_63A	},	// 63A
	{0x0064,		CT_RATIO_100A	},	// 100A
	{0x007d,		CT_RATIO_125A	},	// 125A
	{0x00a0,		CT_RATIO_160A	},	// 160A
	{0x00e1,		CT_RATIO_225A	},	// 225A
	{0x00fa,		CT_RATIO_250A	},	// 250A
	{0x0190,		CT_RATIO_400A	},	// 400A
	{0x0258,		CT_RATIO_600A	},	// 600A
	{0x0276,		CT_RATIO_630A	},	// 630A
	{0x0320,		CT_RATIO_800A	},	// 800A
	{0x03e8,		CT_RATIO_1000A	},	// 1000A
	{0x04b0,		CT_RATIO_1200A	},	// 1200A
	{0x04e2,		CT_RATIO_1250A	},	// 1250A
	{0x0640,		CT_RATIO_1600A	},	// 1600A
	{0xffff,		0xffff			}
};

// 極数設定値 
static const ushort	analogmon_chg_pole_data[] = {
	0x0003,0x0004
};

typedef struct _ANALOGMON_CHG_EMAXRAT_DATA {	// 感度電流設定値 
	ushort				bnet;			// B/NET値 
	ushort				uart;			// 内部通信値 
} ANALOGMON_CHG_EMAXRAT_DATA;

static const ANALOGMON_CHG_EMAXRAT_DATA	analogmon_chg_emaxrat_data[] = {
	//B/NET値		内部通信値
	{0x001e,		SENSE_NONE		},	// 30mA 
	{0x001e,		SENSE_30MA		},	// 30mA 
	{0x0032,		SENSE_50MA		},	// 50mA 
	{0x01f4,		SENSE_500MA		},	// 500mA 
	{0x03e8,		SENSE_1000MA	},	// 1000mA 
	{0xffff,		0xffff			}
};

typedef struct _ANALOGMON_CHG_IAF_DATA {	// 本体アンペアフレーム設定値 
	ushort				bnet;			// B/NET値 
	ushort				uart;			// 内部通信値 
} ANALOGMON_CHG_IAF_DATA;

static const ANALOGMON_CHG_IAF_DATA	analogmon_chg_iaf_data[] = {
	//B/NET値		内部通信値
	{0x00fa,		0x0000			},// 250 
	{0x0020,		0x0001			},// 32 
	{0x003f,		0x0002			},// 63 
	{0x0064,		0x0003			},// 100 
	{0x007d,		0x0004			},// 125 
	{0x00a0,		0x0005			},// 160 
	{0x00e1,		0x0006			},// 225 
	{0x00fa,		0x0007			},// 250 
	{0x0190,		0x0008			},// 400 
	{0x0258,		0x0009			},// 600 
	{0x0276,		0x000a			},// 630 
	{0x0320,		0x000b			},// 800 
	{0x03e8,		0x000c			},// 1000 
	{0x04b0,		0x000d			},// 1200 
	{0x04e2,		0x000e			},// 1250 
	{0x0640,		0x000f			},// 1600 
	// 特殊定格
	{0x00fa,		0x0010			},// 250
	{0x0020,		0x0011			},// 32
	{0x003f,		0x0012			},// 63
	{0x0064,		0x0013			},// 100
	{0x007d,		0x0014			},// 125
	{0x00a0,		0x0015			},// 160
	{0x00e1,		0x0016			},// 225
	{0x00fa,		0x0017			},// 250
	{0x0190,		0x0018			},// 400
	{0x0258,		0x0019			},// 600
	{0x0276,		0x001a			},// 630
	{0x0320,		0x001b			},// 800
	{0x03e8,		0x001c			},// 1000
	{0x04b0,		0x001d			},// 1200
	{0x04e2,		0x001e			},// 1250
	{0x0640,		0x001f			},// 1600
	{0xffff,		0xffff			}
};

//  上下限値前回値 
static const ushort	overupdown_bef_data[] = {
	0x0000,0x0000,0x0000,ALARM_IDM_UPPER,ALARM_IDM_LOWER
};

static const ushort	overupdown_msk[] = {
	//ビットマスク値		データポインタ
	0x0000,
	MASK_RETURN_UPLIMIT,			// 上限オーバー復帰
	MASK_RETURN_DOWNLIMIT,			// 下限オーバー復帰
	MASK_OVER_UPLIMIT,				// 上限オーバー
	MASK_OVER_DOWNLIMIT,			// 下限オーバー
	0x0000
};

// 上限値、下限値の上限値 
	const ushort	overupdown_data[] = {
	5000,	// 250A(サーマルの場合)
	640,	// 32A
	1260,	// 63A
	2000,	// 100A
	2500,	// 125A
	3200,	// 160A
	4500,	// 225A
	5000,	// 250A
	8000,	// 400A
	12000,	// 600A
	12600,	// 630A
	16000,	// 800A
	20000,	// 1000A
	24000,	// 1200A
	25000,	// 1250A
	32000	// 1600A
};

// 上下限値通報のコマンド 
static const uchar	chgoverupdown_cmd[] = {
	(uchar)0x00,
	BNET_CMD_RES_UPDATA,	// 上限値復帰通報 
	BNET_CMD_RES_DWDATA,	// 下限値復帰通報 
	BNET_CMD_OVR_UPDATA,	// 上限値オーバー通報 
	BNET_CMD_OVR_DWDATA		// 下限値オーバー通報 
};

// CT定格電流値変換テーブル 
static const ushort	chgict[] = {
	250,	// 250A(サーマルの場合)
	32,		// 32A
	63,		// 63A
	100,	// 100A
	125,	// 125A
	160,	// 160A
	225,	// 225A
	250,	// 250A
	400,	// 400A
	600,	// 600A
	630,	// 630A
	800,	// 800A
	1000,	// 1000A
	1200,	// 1200A
	1250,	// 1250A
	1600	// 1600A
};

#define		SET_MONTH_MAX			(12)			//12
// 月末日テーブル
static const uchar		end_of_month_tbl[SET_MONTH_MAX] = {
	31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
};

/****************************************************************************
 ﾓｼﾞｭｰﾙ名		: B/NET伝送メイン処理										
 ﾓｼﾞｭｰﾙ番号		: 1.1														
 機能 			: B/NET伝送のメイン処理										
 呼出			: void 	bnet												
 引数			: なし														
 戻り値			: なし														
 備考			: なし														
****************************************************************************/
void bnet(void)
{
	ushort	lret;					///ローカルデータ：戻り値

	///H/W異常判定処理
	bnet_judge_of_hwerr();	/// H/W異常判定処理
	///	B/NET通信電文の解析、組立てを行う
	manage();				/// B/NET通信管理
	/// 16ビット変化通報データ作成
	makechg16data();
	/// 上下限オーバー監視処理
	makeoverupdowndata();
	/// 【通報処理】
	if (normal_proc_data.stat == PROC_IDLE)
	{
		////16ビット1→0変化通報処理
		lret = chg16_1_0();
		////【戻り値が無処理】
		if (lret == PROC_NOP)
		{
			/////16ビット0→1変化通報処理
			lret = chg16_0_1();
			/////【戻り値が無処理】
			if (lret == PROC_NOP)
			{
				////// 上下限値通報処理
				chgoverupdown();
			}
		}
	}
	///	B/NET通信処理を行う
	bnet_trx_frm();		///	B/NETフレーム送受信処理
	///	アドレス二重定義エラー、H/Wエラー状態を伝送LEDへ出力する
	led_cntrol_com();	///	伝送LED制御処理 <2>
}

/****************************************************************************
 ﾓｼﾞｭｰﾙ名		: 伝送LED制御処理											
 ﾓｼﾞｭｰﾙ番号		: 1															
 機能 			: アドレス二重定義エラー、H/Wエラー状態を伝送LEDへ出力する	
 呼出			: void 	led_control_com(viod)								
 引数			: なし														
 戻り値			: なし														
 備考			: HIGH_消灯/LOW_点灯										
 備考			: 標準品からポートのみ変更									
****************************************************************************/
void led_cntrol_com(void)
{
	/// 【アドレス二重定義又はハードウエアエラー発生なら伝送LED点灯】
	if((BerrorStat.ddef == ON) || (BerrorStat.hw == ON))
	{
//@[-01] 2014-09-01 吉井(変更) start
//@		DEF_DENSOULED = LOW;	/* 伝送LED 点灯:負論理	*/
		LED_TXRX_ON;			//// 伝送LED 点灯
//@[-01] 2014-09-01 吉井(変更) end
	}
	///【その他】
	else
	{
//@[-01] 2014-09-01 吉井(変更) start
//@		DEF_DENSOULED = HIGH;	/* 伝送LED 消灯			*/
		LED_TXRX_OFF;			//// 伝送LED 消灯
//@[-01] 2014-09-01 吉井(変更) end
	}
}

/****************************************************************************
 ﾓｼﾞｭｰﾙ名		: H/W異常判定処理											
 ﾓｼﾞｭｰﾙ番号		: 2															
 機能 			: H/W異常の発生／復旧をコントロールする						
 呼出			: void 	bnet_pd_init(void)									
 引数			: なし														
 戻り値			: なし														
 備考			: なし														
****************************************************************************/
void	bnet_judge_of_hwerr(void)
{
	ushort	ltim;				///ローカルデータ：タイム

	/// 【アドレス二重定義エラー(B/NET)発生中は未処理】 
	if (BerrorStat.ddef != ON) 
	{
		//// 【伝送ASIC状態 リセット中】 
		if (BasicStat.status == ASIC_RESET)
		{
			ltim = LIB_com_tim_read_1ms(TIM_1MS_ERROR_DISP);
			///// 【内部通信情報（初期通信状態）が以下、およびタイマカウンタ(内部通信用)が==0ならば】
			///// 【伝送ASICリセットモジュールを実行する】
			///// 【・MDU    ：23h以外】
			///// 【・MDU以外：1Fh以外】
			if ((sysinf.in_com_ini == ON) || (ltim <= 0))
			{
				////// BNET伝送ASICリセット要求セット 
//@				asm("fclr i");
				BasicStat.resetReq = ON;		////// 流用元から（必要ないが)
//@				asm("nop");
//@				asm("nop");
//@				asm("fset i");
				bnet_asic_reset(1);				////// 伝送ASICリセット
			}
		}
		//// 【内部通信情報（初期通信状態）が以下ならばエラーフラグをクリアする】
		//// 【・MDU    ：23h】
		//// 【・MDU以外：1Fh】
		else if (sysinf.intcom_err == OFF)
		{
			error = ENUM_NOERR;
		}
		//// 【それ以外は、エラー情報をH/Wエラーとする】
		else
		{
			error = ENUM_ERROR_HW;
		}
	}
	///return
	return;
}

/****************************************************************************
 ﾓｼﾞｭｰﾙ名		: B/NETフレーム送受信処理									
 ﾓｼﾞｭｰﾙ番号		: 1.1.1														
 機能 			: Ｂ／ＮＥＴフレームの送受信(コントロール)を行う			
 呼出			: void bnet_trx_frm(void)									
 引数			: なし														
 戻り値			: なし														
 備考			: 標準品からタイマカウンタのみ変更							
 ****************************************************************************/
void bnet_trx_frm(void)
{
//@[-01] 2014-09-01 吉井(追加) start
	istate_t	interrupt_flag;			/// ライブラリ指定の変数設定（割込み状態フラグ）
//@[-01] 2014-09-01 吉井(追加) end
//@[-01] 2014-10-30 荒木(追加) start
	ushort		ltim;					///ローカルデータ：タイム
//@[-01] 2014-10-30 荒木(追加) end

	/// 【B/NETASICリセット後､1秒経過しても自己アドレス受信できない場合はB/NETASICをリセットする】
	if (BasicStat.status == ASIC_START_WAIT)
	{

		////【表示用タイマカウンタが0以下】
//@[-01] 2014-10-30 荒木(変更) start
//		if (com_tim.tim_1ms[TIM_1MS_BNET_ADD_WAIT] <= 0)
		ltim = LIB_com_tim_read_1ms(TIM_1MS_BNET_ADD_WAIT);	//// ＜汎用タイマリード＞
		if (ltim <= 0)
//@[-01] 2014-10-30 荒木(変更) end
		{
			///// B/NETASICをリセット
			BasicStat.resetReq = ON;
			///// エラー情報セット
		}
	}
	///【伝送ASIC状態のリセット要求がある】
	if (BasicStat.resetReq == ON)
	{
		////【B/NET通信バッファが通信中】
		if (bufBnetCom.stat == COM_STAT_ON)
		{
			///// リプライ待ち
			BerrorStat.hw = ON;					///// ハードウエアエラー発生 
			bufBnetCom.stat = COM_STAT_END;		///// 通信終了	
			bufBnetCom.result = COM_ERR_HW;
		}
//@[-01] 2014-09-01 吉井(変更) start
//@		asm("fclr i");					// B/NET受信要求割込み禁止
//@		DEF_INTXIC = 0x00;
//@		asm("nop");
//@		asm("nop");
//@		asm("fset i");
		interrupt_flag = __get_interrupt_state();
		__disable_interrupt();						//// 割込み禁止
		INT_RCVREQL_DISABLE;						//// B/NET受信要求割込み禁止
		__set_interrupt_state(interrupt_flag);		//// 割込み許可
//@[-01] 2014-09-01 吉井(変更) end

		BnetTxProc.tx_ctrl = 0;			//// 送信制御データクリア 
		BnetRxProc.rx_ctrl = 0;			//// 受信制御データクリア 
		BnetTxProc.sts_tx_mode = 0;		//// ステータス送信モードクリア 
		IntSelect = 0;					//// 割込みセレクタクリア 

//@[-01] 2014-09-01 吉井(変更) start
//@		asm("fclr i");					// B/NET受信要求割込み許可
//@		DEF_INTXIC = BNET_INT_LEVEL;
//@		asm("nop");
//@		asm("nop");
//@		asm("fset i");
		interrupt_flag = __get_interrupt_state();
		__disable_interrupt();						//// 割込み禁止
		INT_RCVREQL_ENABLE;						//// B/NET受信要求割込み禁止
		__set_interrupt_state(interrupt_flag);		//// 割込み許可
//@[-01] 2014-09-01 吉井(変更) end

		bnet_asic_reset(1);			//// ＜伝送ASICリセット＞ 
	}
	data_analysis();			/// ＜受信データ解析＞ 
	bnet_transfer();			/// ＜B/NET送信処理＞ 
	bnet_check_rcvreq();		/// ＜受信要求チェック処理＞ 
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 受信データ解析											
  ﾓｼﾞｭｰﾙ番号	: 1.1.1.1													
  機能 			: 受信データをＢ／ＮＥＴ受信バッファ、通信バッファへ格納する。
  呼出			: void data_analysis(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: 標準品からポート、レジスタ、タイマカウンタのみ変更		
 ****************************************************************************/
void data_analysis(void)
{
//	uint 			t;				/// ローカルデータ：ウェイトループ用
	uchar			*rx_frame;		/// ローカルデータ：受信フレームのポインタ
	TX_RX_DENBUN	bufRxData;		/// ローカルデータ：受信電文データ
//@[-01] 2014-09-01 吉井(追加) start
	istate_t	interrupt_flag;		/// ライブラリ指定の変数設定（割込み状態フラグ）
//@[-01] 2014-09-01 吉井(追加) end

//@[-01] 2014-09-01 吉井(変更) start
//@	if (DEF_RCVREQL == LOW)
	if (chk_rcvreq() == REQ_ARI)
//@[-01] 2014-09-01 吉井(変更) end
	{
		/* RCVREQL = L なら終了（受信処理を先に行う） */
		return;
	}
	/// 【受信手順カウンタチェック】
	if (BnetRxProc.rx_order_cnt != 0)
	{
		//// オーダ確定待ちなら500us待ってLoop Exit（タイマ関連処理)
		//// Loop 1 start
//@[-01] 2014-09-10 吉井(変更) start
//@		for (t = 0; t < WAIT_500; t++)
//@		{
//@		//// Loop 1 end
//@		}
        SWTIMER_x10US(50);
//@[-01] 2014-09-10 吉井(変更) end
//@[-01] 2014-09-01 吉井(変更) start
//@		if (DEF_RCVREQL == LOW)
		if (chk_rcvreq() == REQ_ARI)
//@[-01] 2014-09-01 吉井(変更) end
		{
			/* RCVREQL = L なら終了（受信にならなければ先に解析を行う）*/
			return;
		}
		BnetRxProc.rx_order_cnt = 0;		//// 受信手順カウンタをクリア 
	}
	/// 【受信バッファ格納数が０なら終了】
	if (bufRxBuf.kak == 0)
	{
		//// return
		return;
	}
	/// 受信フレームのポインタをセットする
	rx_frame = bufRxBuf.buf[bufRxBuf.rp];

	/// 受信バッファよりデータ取得 
	bufRxData.sa = *(rx_frame + SA);		/// 自己アドレスデータに対応する受信データを格納 
	bufRxData.da = *(rx_frame + DA);		/// 相手アドレスデータに対応する受信データを格納 
	bufRxData.cc = *(rx_frame + CC);		/// 制御コードデータに対応する受信データを格納 
	/// 【ＰＲのビット６（同報種別）をチェック】
	if ((*(rx_frame + PR) & 0x40) != 0x00)
	{
		bufRxData.cc &= 0xF7;		//// 制御コードデータのビット3（応答要求）をクリア 
	}
	bufRxData.bc = *(rx_frame + BC);		/// 電文長コードデータに対応する受信データを格納 
	bufRxData.ope = *(rx_frame + CMD);		/// オペレーションデータに対応する受信データを格納 
	bufRxData.d3 = *(rx_frame + D3);		/// サブアドレスデータに対応する受信データを格納 
	bufRxData.d4 = *(rx_frame + D4);		/// サブアドレスのオペレーションデータに対応する受信データを格納
	/// 【受信データ解析】 
	if ((bufRxData.ope == BNET_CMD_SA_TX) &&
		(bufRxData.bc == 0x03) &&
		(bufRxData.sa == bufRxData.da) &&
		(bufRxData.sa == *(rx_frame + D3)))
	{
		//// オペレーションデータが自己アドレス転送コマンドか 
		BasicStat.adr = *(rx_frame + D3);	//// 本機アドレス←Ｄ３
		BasicStat.status = ASIC_START;		//// 伝送ASIC状態←起動 
//@[-01] 2014-10-30 荒木(変更) start
//		com_tim.tim_1ms[TIM_1MS_BNET_ADD_WAIT] = BNET_TX_WAIT;	//// 自己アドレス受信後送信待ち用タイマセット
		//// 自己アドレス受信後送信待ち用タイマセット
		LIB_com_tim_write_1ms(TIM_1MS_BNET_ADD_WAIT, BNET_TX_WAIT);			//// ＜汎用タイマライト＞
//@[-01] 2014-10-30 荒木(変更) end
	}
	///【その他】
	else
	{
		//// 【伝送ASICが起動中なら解析を行う】
		if (BasicStat.status == ASIC_START)
		{
			/////【受信電文データ ｱﾝﾄﾞ 0x04 が一致しない】
			if ((bufRxData.cc & 0x04) == 0x00)
			{
				////// リプライ 
				//////	【リプライ待ち中？】	
				if (BnetTxProc.tx_ctrl == 5)
				{
					///////	【送信先からの応答？】	
					if (BnetTxProc.send_dat.da == bufRxData.sa)
					{
						//////// 【オペコード一致？】 
						if (BnetTxProc.send_dat.ope == bufRxData.ope)
						{
							/////////	【サブアドレス指定？】	
							if (bufRxData.ope == 0xFF)
							{
								//////////【制御コード ｱﾝﾄﾞ 0x10 が一致 かつ 電文長コードが0x03】
								if (((bufRxData.cc & 0x10) != 0x00) && (bufRxData.bc == 0x03))
								{
									memcpy(bufBnetCom.rx_frame, rx_frame, sizeof(bufBnetCom.rx_frame));
									bufBnetCom.stat = COM_STAT_END;			/////////// 通信終了	
									bufBnetCom.result = OK;					/////////// 正常終了	

									BnetTxProc.tx_ctrl = 0;					/////////// 送信制御データをアイドルに戻す
								}
								//////////	【サブアドレスとコマンド一致？】
								else if ((BnetTxProc.send_dat.d3 == bufRxData.d3) && (BnetTxProc.send_dat.d4 == bufRxData.d4))
								{
									memcpy(bufBnetCom.rx_frame, rx_frame, sizeof(bufBnetCom.rx_frame));
									bufBnetCom.stat = COM_STAT_END;			/////////// 通信終了
									bufBnetCom.result = OK;					/////////// 正常終了

									BnetTxProc.tx_ctrl = 0;					/////////// 送信制御データをアイドルに戻す
								}
							}
							/////////【その他】
							else
							{
								memcpy(bufBnetCom.rx_frame, rx_frame, sizeof(bufBnetCom.rx_frame));
								bufBnetCom.stat = COM_STAT_END;			////////// 通信終了	
								bufBnetCom.result = OK;					////////// 正常終了	

								BnetTxProc.tx_ctrl = 0;					////////// 送信制御データをアイドルに戻す
							}
						}
					}
				}
			}
			/////【その他】
			else
			{
				////// 【B/NET受信バッファ格納数がB/NET受信バッファのサイズ以下】
				if (bufBnetRx.num < BNET_RX_SIZE)
				{
					memcpy(bufBnetRx.frame[bufBnetRx.wr_p], rx_frame, BNET_LEN_MAX);
					bufBnetRx.wr_p++;
					///////【B/NET受信バッファのライトポインタが8以上】
					if (bufBnetRx.wr_p >= BNET_RX_SIZE)
					{
						bufBnetRx.wr_p = 0;
					}
					bufBnetRx.num++;
				}
			}
		}
		////【その他】
		else
		{
			/* 自己アドレスを受信していない場合は伝送ASICをリセットする */
//@[-01] 2014-09-01 吉井(変更) start
//@			asm("fclr i");								// B/NET受信要求割込み禁止
//@			DEF_INTXIC = 0x00;
//@			asm("nop");
//@			asm("nop");
//@			asm("fset i");
//@			asm("fclr i");
//@			DEF_SXRIC = 0x00;							// UART1受信割込み禁止
//@			asm("nop");
//@			asm("nop");
//@			asm("fset i");
//@			DEF_UXC1 = 0x00;							// UART1送受信禁止
			interrupt_flag = __get_interrupt_state();
			__disable_interrupt();						///// 割込み禁止
			INT_RCVREQL_DISABLE;						///// B/NET受信要求割込み禁止
			INT_BNET_RX_DISABLE;						///// B/NET受信割込み禁止
			__set_interrupt_state(interrupt_flag);		///// 割込み許可
//@[-01] 2014-09-01 吉井(変更) end

			// リセット要求フラグセット
			BasicStat.resetReq = ON;
		}
	}
	/// 受信バッファを更新する
	bufRxBuf.kak--;				/// 格納数 
	bufRxBuf.rp ++;				/// リードポインタ 
	///【受信バッファライトポインタが8以上】
	if (bufRxBuf.rp >= BNET_RX_SIZE)
	{
		bufRxBuf.rp = 0;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: B/NET送信処理												
  ﾓｼﾞｭｰﾙ番号	: 1.1.1.2													
  機能	 		: Ｂ／ＮＥＴデータ送信の状態を管理する						
  呼出			: void bnet_transfer(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: 標準品からタイマカウンタのみ変更							
 ****************************************************************************/
void bnet_transfer(void)
{
//@[-01] 2014-10-30 荒木(追加) start
	ushort		ltim;					///ローカルデータ：タイム
//@[-01] 2014-10-30 荒木(追加) end

	/// 【伝送プロセッサ起動チェック】 
	if (BasicStat.status != ASIC_START)
	{
		////【未起動時に送信要求あり？】
		switch (bufBnetCom.stat)
		{
			/////【送信要求あり(リプライあり)】
			case COM_STAT_REPLY:		
			/////【送信要求あり(リプライなし)】
			case COM_STAT_NO_REPLY:		
				BerrorStat.hw = ON;					////// ハードウエアエラー発生 
				bufBnetCom.stat = COM_STAT_END;		////// 通信終了	
				bufBnetCom.result = COM_ERR_HW;
				break;
		}
		//// return
		return;
	}
	/// 【リセット要求フラグチェック】 
	if (BasicStat.resetReq == ON)
	{
		//// return
		return;
	}
	/// 【送信制御データの値で分岐】 
	switch (BnetTxProc.tx_ctrl)
	{
		////【送信開始待ち】
		case 0:				
			///// 【アドレス二重定義がある？】 
			if (DblDat != 0)
			{
				double_address_definition();	////// ＜アドレス二重定義処理＞ 
				BnetTxProc.tx_ctrl = 1;			////// 送信制御データを送信開始にする 
			}
			/////【その他】
			else
			{
				//////	【送信要求あり？】	
				switch (bufBnetCom.stat)
				{
					///////【送信要求あり(リプライあり)】
					case COM_STAT_REPLY:		
					///////【送信要求あり(リプライなし)】
					case COM_STAT_NO_REPLY:	
						memcpy(bufTxBuf.buf, bufBnetCom.tx_frame, BNET_LEN_MAX);	//////// バッファ 
						////////【B/NET通信バッファの通信状態が要求あり】
						if (bufBnetCom.stat == COM_STAT_REPLY)
						{
							BnetTxProc.reply_umu = ON;						///////// リプライ応答有
							BnetTxProc.send_dat.da = bufTxBuf.buf[DA];		///////// 送信先記憶	
							BnetTxProc.send_dat.ope = bufTxBuf.buf[CMD];	///////// コマンド		
							BnetTxProc.send_dat.d3 = bufTxBuf.buf[D3];		///////// サブアドレス	
							BnetTxProc.send_dat.d4 = bufTxBuf.buf[D4];		///////// コマンド（サブアドレス）	
						}
						////////【その他】
						else
						{
							BnetTxProc.reply_umu = OFF;						///////// リプライ応答なし	
						}
						bufBnetCom.stat = COM_STAT_ON;			//////// 送信中	
						bufBnetCom.result = OK;					//////// 正常終了	

						bnet_fcc_calculation();					//////// ＜B/NETＦＣＣ計算処理＞ 
						BnetTxProc.retry_hand_tout = 2;		//////// リトライカウンタ(転送ﾊﾝﾄﾞｼｪｰｸﾀｲﾑｱｳﾄ)を２にする 
						BnetTxProc.retry_status_tout = 2;	//////// リトライカウンタ(ｽﾃｰﾀｽ受信ﾀｲﾑｱｳﾄ)を２にする 
						BnetTxProc.retry_hwea = 9;			//////// リトライカウンタ(ﾊｰﾄﾞｳｪｱｴﾗｰ)を９にする 
						BnetTxProc.retry_busy = 9;			//////// リトライカウンタ(ﾊﾞｽﾋﾞｼﾞｨｴﾗｰ)を９にする 
						BnetTxProc.retry_nack = 9;			//////// リトライカウンタ(ACK無しｴﾗｰ)を９にする 
						BnetTxProc.retry_ngdt = 9;			//////// リトライカウンタ(送信ﾃﾞｰﾀｴﾗｰ)を９にする 

						BnetTxProc.tx_ctrl = 1;		//////// 送信制御データを送信開始にする 
						break;
				}
			}
			break;
		////【送信開始】
		case 1:				
			bnet_transfer_start();		///// ＜B/NET送信開始＞ 
			break;
		////【送信中】 
		case 2:
			///// 【B/NET用タイマカウンタが０なら （タイマ関連処理）】
//@[-01] 2014-10-30 荒木(変更) start
//			if (com_tim.tim_1ms[TIM_1MS_BNET_TXD_TRN] <= 0)
			ltim = LIB_com_tim_read_1ms(TIM_1MS_BNET_TXD_TRN);	//// ＜汎用タイマリード＞
			if (ltim <= 0)
//@[-01] 2014-10-30 荒木(変更) end
			{
				bnet_transfer_retry(HAND_TIMEOUT);		////// ＜B/NET送信リトライ＞
			}
			break;
		////【ステータス待ち】
		case 3:	
			/////【受信エラーコードの送信終了フラグ以外を見る】
			if (DblDat != 2)
			{
				//////【B/NET通信バッファが通信中以外】
				if (bufBnetCom.stat != COM_STAT_ON)
				{
					BnetTxProc.tx_ctrl = 0;							////// 送信開始待ち
					////// return
					return;
				}
			}
			/////【受信エラーコード ｱﾝﾄﾞ 0x01 が一致】
//@[-01] 2014-10-30 荒木(追加) start
			ltim = LIB_com_tim_read_1ms(TIM_1MS_BNET_TXD_TRN);	//// ＜汎用タイマリード＞
//@[-01] 2014-10-30 荒木(追加) end
			if ((BnetTxProc.rx_err_code & 0x01) != 0x00)
			{ 
				BerrorStat.hw = OFF;
				///// 【受信エラーコードの送信終了フラグを見る】
				if (DblDat == 2)
				{
					////// アドレス二重定義データがエラー発生中 
					bnet_asic_reset(0);		////// ＜伝送ASICリセット（復帰無し）＞
					BnetTxProc.tx_ctrl = 0;	////// 送信制御データクリア
					BerrorStat.ddef = ON;	////// エラー状態(アドレス二重定義エラー(B/NET))をエラー発生とする
				}
				//////【リプライ応答がある】
				else if (BnetTxProc.reply_umu == ON)
				{
					//////	リプライ受信有り	
//@[-01] 2014-10-30 荒木(変更) start
//					com_tim.tim_1ms[TIM_1MS_BNETREPLY] = BNET_REPLY_WAIT;	////// リプライ受信待ちタイマ
					////// リプライ受信待ちタイマ
					LIB_com_tim_write_1ms(TIM_1MS_BNETREPLY, BNET_REPLY_WAIT);	////// ＜汎用タイマライト＞
//@[-01] 2014-10-30 荒木(変更) end
					BnetTxProc.tx_ctrl = 5;									////// リプライ待ち
				}
				//////【その他】
				else
				{
					//////	送信完了	
					bufBnetCom.stat = COM_STAT_END;		////// 通信終了	
					bufBnetCom.result = OK;				////// 正常終了	
					BnetTxProc.tx_ctrl = 0;				////// 送信制御データクリア 
				}
			}
			/////【エラーコードが0x74】
			else if ((BnetTxProc.rx_err_code & 0x74) != 0x00)
			{
				bnet_transfer_retry(STATUS_ERROR);		///// ＜B/NET送信リトライ＞ 
			}
			/////【表示用タイマカウンタが0以下】
//@[-01] 2014-10-30 荒木(変更) start
//			else if (com_tim.tim_1ms[TIM_1MS_BNET_TXD_TRN] <= 0)
			else if (ltim <= 0)
//@[-01] 2014-10-30 荒木(変更) end
			{
				bnet_transfer_retry(STATUS_TIMEOUT);	///// ＜B/NET送信リトライ＞ 
			}
			break;
		////【送信待機中】 
		case 4:			

			BnetTxProc.tx_ctrl = 1;		///// 送信制御データを送信開始にする 
			break;
		////【リプライ待ち】	
		case 5:	
			/////【B/NET通信バッファが通信中以外】
			if (bufBnetCom.stat != COM_STAT_ON)
			{
				BnetTxProc.tx_ctrl = 0;							///// 送信開始待ち
				///// return
				return;
			}
			/////【表示用タイマカウンタが0以下】
//@[-01] 2014-10-30 荒木(変更) start
//			if (com_tim.tim_1ms[TIM_1MS_BNETREPLY] <= 0)
			ltim = LIB_com_tim_read_1ms(TIM_1MS_BNETREPLY);		///// ＜汎用タイマリード＞
			if (ltim <= 0)
//@[-01] 2014-10-30 荒木(変更) end
			{
				bufBnetCom.stat = COM_STAT_END;					///// 通信終了	
				bufBnetCom.result = COM_ERR_TIMEOUT_REPLY;
				BnetTxProc.tx_ctrl = 0;							///// 送信開始待ち 
			}
			break;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アドレス二重定義処理										
  ﾓｼﾞｭｰﾙ番号	: 1.1.1.2.1													
  機能 			: アドレス二重定義エラー電文を作成する						
  呼出			: void double_address_definition(void)						
  引数			: なし														
  戻り値		: なし														
  備考			: 標準品から変更無し										
 ****************************************************************************/
void double_address_definition(void)
{
	/// 受信バッファをクリアする
	bufRxBuf.wp = 0;
	bufRxBuf.rp = 0;
	bufRxBuf.kak = 0;

	/// アドレス二重定義通報フレームを作成する
	bufTxBuf.buf[PR] = BNET_PR_LEV3 | BNET_PR_DOUHO;	/// 再送、一斉同報、優先レベル3
	bufTxBuf.buf[SA] = BasicStat.adr;					/// 本機アドレス
	bufTxBuf.buf[DA] = 0xff;
	bufTxBuf.buf[CC] = BNET_CC_ORDER;					/// オーダ､応答不要､エラー無し､初回送信
	bufTxBuf.buf[BC] = 0x02;
	bufTxBuf.buf[D1] = 0xff;
	bufTxBuf.buf[CMD] = BNET_CMD_REP_DBL_ERR;

	bnet_fcc_calculation();								/// ＜B/NETＦＣＣ計算処理＞ 
	DblDat = 2;											/// アドレス二重定義エラーデータ←エラー発生中 
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: B/NET送信開始処理											
  ﾓｼﾞｭｰﾙ番号	: 1.1.2.2.2													
  機能 			: Ｂ／ＮＥＴのデータ送信を開始する							
  呼出			: void bnet_transfer_start(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: 標準品からポート、レジスタ、タイマカウンタのみ変更		
 ****************************************************************************/
void bnet_transfer_start(void)
{
//@	uint	t;		/// ローカルデータ：ウェイトループ用 
//@[-01] 2014-09-01 吉井(追加) start
	istate_t	interrupt_flag;			/// ライブラリ指定の変数設定（割込み状態フラグ）
//@[-01] 2014-09-01 吉井(追加) end
//@[-01] 2014-10-30 荒木(追加) start
	ushort		ltim;					///ローカルデータ：タイム
//@[-01] 2014-10-30 荒木(追加) end

	/// 【自己アドレス受信後､500ms経過していない場合は送信を開始しない】
//@[-01] 2014-10-30 荒木(変更) start
//	if (com_tim.tim_1ms[TIM_1MS_BNET_ADD_WAIT] > 0)
	ltim = LIB_com_tim_read_1ms(TIM_1MS_BNET_ADD_WAIT);	/// ＜汎用タイマリード＞
	if (ltim > 0)
//@[-01] 2014-10-30 荒木(変更) end
	{
		//// return
		return;
	}
	///【受信実行中？】 
	if (BnetRxProc.rx_ctrl != 0)
	{
		//// return
		return;			/* 送信処理せず */
	}
//@ RCVREQLがＬ？ 
//@[-01] 2014-09-01 吉井(変更) start
//@	if (DEF_RCVREQL == LOW)
	if (chk_rcvreq() == REQ_ARI)
//@[-01] 2014-09-01 吉井(変更) end
	{
		return;						/*受信要求があるので送信処理せず */
	}
	/// 500us待つ（タイマ関連） 
//@[-01] 2014-09-10 吉井(変更) start
//@	/// Loop 1 start
//@	for (t = 0; t < WAIT_500; t++)
//@	{
//@	/// Loop 1 end
//@	}
	SWTIMER_x10US(50);
//@[-01] 2014-09-10 吉井(変更) end
	/// B/NET受信要求割込み禁止
//@[-01] 2014-09-01 吉井(変更) start
//@	asm("fclr i");
//@	 優先ﾚﾍﾞﾙをゼロ（割込み禁止）
//@	REG_AND((uchar *)&DEF_INTXIC, 0xf8);
//@	asm("nop");
//@	asm("nop");
//@	asm("fset i");
	interrupt_flag = __get_interrupt_state();
	__disable_interrupt();						/// 割込み禁止
	INT_RCVREQL_DISABLE;						/// B/NET受信要求割込み禁止
	__set_interrupt_state(interrupt_flag);		/// 割込み許可
//@[-01] 2014-09-01 吉井(変更) end

	/// RCVREQLがH？
//@[-01] 2014-09-01 吉井(変更) start
//@	if (DEF_RCVREQL == HIGH)
	if (chk_rcvreq() == REQ_NASHI)
//@[-01] 2014-09-01 吉井(変更) end
	{
		/* 送信データセット */
		bufTxBuf.tp = SA;					/* 送信バッファ送信ポインタをＳＡにする */
		BnetTxProc.tx_ctrl = 2;				/* 送信制御データを送信中にする */
		/* 送信開始 */
		IntSelect = 1;						/* 割込みセレクタを送信中にする */
//@[-01] 2014-09-01 吉井(変更) start
//@		asm("fclr i");
//@		DEF_SXRIC = BNET_INT_LEVEL;			/* UART1受信割込み許可			*/
//@		asm("nop");
//@		asm("nop");
//@		asm("fset i");
		interrupt_flag = __get_interrupt_state();
		__disable_interrupt();						/// 割込み禁止
		INT_BNET_RX_ENABLE;							/// B/NET受信割込み許可
		__set_interrupt_state(interrupt_flag);		/// 割込み許可
//@[-01] 2014-09-01 吉井(変更) end

		// UART1送信バッファレジスタにPRを書込む
//@[-01] 2014-09-01 吉井(変更) start
//@		DEF_UXTB = bufTxBuf.buf[PR];
//@		// UART1送受信許可
//@		DEF_UXC1 = 0x05;
//@[A001] 2014-12-25 吉井(変更) start
//@		BNET_TX_BUF = bufTxBuf.buf[PR];
		////BNET送信データ(SUB7)を実行する。
		set_bnet_txdata( bufTxBuf.buf[PR] );
//@[A001] 2014-12-25 吉井(変更) end
//@[-01] 2014-09-01 吉井(変更) end
//@[-01] 2014-10-30 荒木(変更) start
//		com_tim.tim_1ms[TIM_1MS_BNET_TXD_TRN] = BNET_HANDSHAKE_TIME;	/* B/NET用タイマカウンタに1000msセット （タイマ関連）*/
		/* B/NET用タイマカウンタに1000msセット （タイマ関連）*/
		LIB_com_tim_write_1ms(TIM_1MS_BNET_TXD_TRN, BNET_HANDSHAKE_TIME);		//// ＜汎用タイマライト＞
//@[-01] 2014-10-30 荒木(変更) end
		BnetTxProc.rx_err_code = 0x00;									/* 受信エラーコードクリア */
	}
	/// B/NET受信要求割込み許可
//@[-01] 2014-09-01 吉井(変更) start
//@	asm("fclr i");
//@	REG_OR((uchar *)&DEF_INTXIC, BNET_INT_LEVEL);
//@	asm("nop");
//@	asm("nop");
//@	asm("fset i");
	interrupt_flag = __get_interrupt_state();
	__disable_interrupt();						/// 割込み禁止
	INT_RCVREQL_ENABLE;							/// B/NET受信要求割込み禁止
	__set_interrupt_state(interrupt_flag);		/// 割込み許可
//@[-01] 2014-09-01 吉井(変更) end
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: B/NET送信リトライ											
  ﾓｼﾞｭｰﾙ番号	: 1.1.1.2.3													
  機能	 		: Ｂ／ＮＥＴ送信のリトライを管理する。また、リトライ失敗時はエラーを通知する
  呼出			: void bnet_transfer_retry(int err)							
  引数			: err	エラー情報											
 					HAND_TIMEOUT	ハンドシェークタイムアウト				
 					STATUS_TIMEOUT	ステータス受信タイムアウト				
 					STATUS_ERROR	エラーステータス受信					
  戻り値		: なし														
  備考			: 標準品からレジスタのみ変更								
 ****************************************************************************/
void bnet_transfer_retry(
int err								///エラー情報
)
{
	ushort	com_end_f = 0;			///ローカルデータ：通信終了フラグ(0:未終了/1:終了)
//@[-01] 2014-09-01 吉井(追加) start
	istate_t	interrupt_flag;		/// ライブラリ指定の変数設定（割込み状態フラグ）
//@[-01] 2014-09-01 吉井(追加) end


	/// 【ハンドシェークタイムアウト時はB/NET割込みを禁止する】
	if (err == HAND_TIMEOUT)
	{
//@[-01] 2014-09-01 吉井(変更) start
//@		asm("fclr i");
//@		DEF_SXRIC = 0x00;							// UART1受信割込み禁止
//@		asm("nop");
//@		asm("nop");
//@		asm("fset i");
//@		DEF_UXC1 = 0x00;							// UART1送受信禁止
		interrupt_flag = __get_interrupt_state();
		__disable_interrupt();						//// 割込み禁止
		INT_BNET_RX_DISABLE;						//// BNET受信割込み禁止
		__set_interrupt_state(interrupt_flag);		//// 割込み許可
//@[-01] 2014-09-01 吉井(変更) end

	}
	/// 【ステータス受信でエラー発生ならリトライを行う】 
	if (DblDat == 2)
	{
		//// アドレス二重定義発生時はリトライする
		BnetTxProc.tx_ctrl = 1;
	}
	///【その他】
	else
	{
		//// 【ハードウェアエラーチェック】
		if (err == STATUS_ERROR)
		{
			/////【受信エラーコードが0x20】
			if ((BnetTxProc.rx_err_code & 0x20) != 0x00)
			{
				//////【リトライカウンタが0以外】
				if (BnetTxProc.retry_hwea != 0)
				{
					BnetTxProc.retry_hwea--;	/////// リトライカウンタ(ハードウェアエラー)－1 
					BnetTxProc.tx_ctrl = 1;		/////// 送信制御データを送信開始にする 
					/////// return
					return;
				}
				//////【その他】
				else
				{
					bnet_asic_reset(1);				/////// ＜伝送ASICリセット＞ 
					BerrorStat.hw = ON;				/////// ハードウエアエラー発生 
					bufBnetCom.result = COM_ERR_HW;
					bufBnetCom.stat = COM_STAT_END;	/////// 通信終了	
					BnetTxProc.tx_ctrl = 0;			/////// 送信制御データを送信開始待ちにする 
					/////// return
					return;
				}
			}
		}
		//// 【各エラーリトライカウンタ更新】
		switch (err)
			{
				/////【ハンドシェークタイムアウト】
				case HAND_TIMEOUT:		
					///////【リトライカウンタが0以外】
					if (BnetTxProc.retry_hand_tout != 0)
					{
						BnetTxProc.retry_hand_tout--;
					}
					///////【その他】
					else
					{
						bnet_asic_reset(1);					/////// ＜伝送ASICリセット＞
						bufBnetCom.result = COM_ERR_TIMEOUT_HAND_SHAKE;
						com_end_f = 1;						/////// 通信終了フラグ←終了
					}
					break;
				/////【ステータス受信タイムアウト】
				case STATUS_TIMEOUT:	
					///////【リトライカウンタが0以外】
					if (BnetTxProc.retry_status_tout != 0)
					{
						BnetTxProc.retry_status_tout--;
					}
					///////【その他】
					else
					{
						bnet_asic_reset(1);					/////// ＜伝送ASICリセット＞ 
						bufBnetCom.result = COM_ERR_TIMEOUT_TXEND;
						com_end_f = 1;						/////// 通信終了フラグ←終了
					}
					break;
				/////【エラーステータス受信】
				case STATUS_ERROR:		
					////// 【BUS BUSYエラーチェック】  
					if ((BnetTxProc.rx_err_code & 0x40) != 0x00)
					{
						////////【リトライカウンタが0以外】
						if (BnetTxProc.retry_busy != 0)
						{
							BnetTxProc.retry_busy--;
						}
						////////【その他】
						else
						{
							bufBnetCom.result = COM_ERR_BUS_BUSY;
							com_end_f = 1;						//////// 通信終了フラグ←終了	
						}
					}
					////// 【ACK無しエラーチェック】 
					else if ((BnetTxProc.rx_err_code & 0x10) != 0x00)
					{
						////////【リトライカウンタが0以外】
						if (BnetTxProc.retry_nack != 0)
						{
							BnetTxProc.retry_nack--;
						}
						////////【その他】
						else
						{
							bufBnetCom.result = COM_ERR_NON_ACK;
							com_end_f = 1;						//////// 通信終了フラグ←終了	
						}
					}
					////// 【送信データエラーチェック】  
					else if ((BnetTxProc.rx_err_code & 0x04) != 0x00)
					{
						////////【リトライカウンタが0以外】
						if (BnetTxProc.retry_ngdt != 0)
						{
							BnetTxProc.retry_ngdt--;
						}
						////////【その他】
						else
						{
							bufBnetCom.result = COM_ERR_TX_DAT;
							com_end_f = 1;						//////// 通信終了フラグ←終了	*/
						}
					}
					break;
			}
			/////【通信終了フラグが終了か判定する】
			if (com_end_f != 0)						
			{
				bufBnetCom.stat = COM_STAT_END;		////// 通信終了	
				BnetTxProc.tx_ctrl = 0;				////// 送信制御データを送信開始待ちにする 
			}
			/////【その他】
			else
			{
				BnetTxProc.tx_ctrl = 1;				////// 送信制御データを送信開始にする 
			}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 受信要求チェック処理										
  ﾓｼﾞｭｰﾙ番号	: 1.1.1.3													
  機能	 		: B/NET送信中受信要求が発生、かつ受信要求があれば受信体制に移行する
  呼出			: void bnet_check_rcvreq(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: 標準品からポート、レジスタ、タイマカウンタのみ変更		
 ****************************************************************************/
void bnet_check_rcvreq(void)
{
//@[-01] 2014-09-01 吉井(追加) start
	istate_t	interrupt_flag;		/// ライブラリ指定の変数設定（割込み状態フラグ）
//@[-01] 2014-09-01 吉井(追加) end

	/// 【受信要求受付フラグが立っていないなら終了】
	if (BnetRxProc.flg_rx_req == OFF)
	{
 		//// return
		return;
	}
	/// 【送信制御データが送信中なら終了】
	if (BnetTxProc.tx_ctrl == 2)
	{
		//// return
		return;
	}
// RCVREQL=Hなら 
//@[-01] 2014-09-01 吉井(変更) start
//@	if (DEF_RCVREQL == HIGH)
	if (chk_rcvreq() == REQ_NASHI)
//@[-01] 2014-09-01 吉井(変更) end
	{
		BnetRxProc.flg_rx_req = OFF;				/* 受信要求受付フラグをクリアして終了 */
		return;
	}
//	DEF_UXC1 = 0x00;									// UART1送受信禁止
	BnetRxProc.flg_rx_req = OFF;
	IntSelect = 2;										/// 割込みセレクタを受信モードにする 
	BnetRxProc.rx_byte = 0;								/// 受信バイト数クリア 
	BnetRxProc.flg_rx_trsh = OFF;						/// 受け捨てフラグクリア 
	BnetRxProc.rx_ctrl = 1;								/// 受信制御データを受信中にする 

//@[-01] 2014-09-01 吉井(変更) start
//@	asm("fclr i");										// 割込み禁止
//@	DEF_SXRIC = BNET_INT_LEVEL;							// UART1受信割込み許可
//@	asm("nop");
//@	asm("nop");
//@	asm("fset i");										// 割込み許可
//@	DEF_UXTB = 0x00;									// UART1送信バッファレジスタに00Hを書込む
//@	DEF_UXC1 = 0x05;									// UART1送受信許可
	interrupt_flag = __get_interrupt_state();
	__disable_interrupt();								/// 割込み禁止
	INT_BNET_RX_ENABLE;									/// BNET受信割込み許可
	__set_interrupt_state(interrupt_flag);				/// 割込み許可
//@[A001] 2014-12-25 吉井(変更) start
//@	BNET_TX_BUF = 0x00;
	///BNET送信データ(SUB7)を実行する。
	set_bnet_txdata( 0x00 );
//@[A001] 2014-12-25 吉井(変更) end
//@[-01] 2014-09-01 吉井(変更) end

}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 通信管理プログラム										
  ﾓｼﾞｭｰﾙ番号	: 1.1.2														
  機能	 		: 通信モジュールの処理を管理するプログラムである			
  呼出			: void manage(void)											
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void manage(void)
{
	///【通常処理開始】
	switch (normal_proc_data.stat)
	{
		////【B/NETオーダフレームを受信していればフレームに対応する処理を行う】
		case PROC_IDLE:			////	アイドル
			/////	【B/NET受信バッファ（格納数）が０の場合は何もしない】
			if (bufBnetRx.num == 0)
			{
				//////	return
				return;
			}
			/////	B/NETオーダフレームに対応する処理を行う
			normal_proc_data.stat
				= analysis(bufBnetRx.frame[bufBnetRx.rd_p]);	/////	B/NET受信フレーム解析 <1.1.2.1>
			
			/////	B/NET受信バッファ更新
			bufBnetRx.rd_p++;		/////	リードポインタ+1
			bufBnetRx.rd_p &= (BNET_RX_SIZE - 1);
			bufBnetRx.num--;		/////	格納数－１
			break;
			
		//// 【H/Wエラー時の送信リトライ】
		case PROC_HWERR_TX_RTRY:
			/////breakせず、B/NET送信フレーム格納へ移行
			
		////【B/NET送信フレーム格納】
		case PROC_BNET_SET:		
			///// B/NET通信バッファ（通信状態）が未使用であることを確認する
			///// 【B/NET通信バッファ（通信状態）がアイドルならば何もしない】
			if (bufBnetCom.stat != COM_STAT_IDLE)
			{
				////// return
				return;
			}
			/////	B/NET通信バッファ（送信フレーム）　←　通常処理データ（B/NET送信データ）
			memcpy(bufBnetCom.tx_frame, normal_proc_data.bnet_tx, sizeof(bufBnetCom.tx_frame));
			/////	B/NET通信バッファ（通信状態）　←　要求あり(リプライなし)
			bufBnetCom.stat = COM_STAT_NO_REPLY;
			/////	通常処理データ（処理状態）　←　B/NET送信終了待ち
			normal_proc_data.stat = PROC_BNET_TX;
			break;

		////【B/NET送信終了待ち】
		case PROC_BNET_TX:		
		////【その他】
		default:
			/////【B/NET通信が終了するまで待つ】
			if (bufBnetCom.stat != COM_STAT_END)
			{
				//////return
				return;
			}
			/////	B/NET通信バッファ　←　アイドル
			bufBnetCom.stat = COM_STAT_IDLE;
			/////【B/NET通信結果がハードウェアエラー】
			if (bufBnetCom.result == COM_ERR_HW)
			{
				//////	通常処理データ（処理状態）　←　H/Wエラー時の送信リトライ
				normal_proc_data.stat = PROC_HWERR_TX_RTRY;
				//////return
				return;
			}
			/////【B/NET通信バッファ（通信結果）が正常終了ならば、相手アドレスを更新する】
			if (bufBnetCom.result == OK)
			{
				//////	相手アドレスを更新する
				set_da();		//	相手アドレス更新	<1.1.2.2>
			}
			/////	通常処理データ（処理状態）　←　アイドル
			normal_proc_data.stat = PROC_IDLE;
			break;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: B/NET受信フレーム解析										
  ﾓｼﾞｭｰﾙ番号	: 1.1.2.1													
  機能  		: B/NET受信したフレームを解析する							
  呼出			: int analysis(uchar *frame)								
  引数			: *frame		受信フレーム								
  戻り値		: 処理状態													
 					PROC_IDLE			アイドル							
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int analysis(
uchar *frame							//受信フレーム
)
{
	int							ret;	/// ローカルデータ：戻り値
	const BNET_COM_CHECK_TBL	*tbl;	/// ローカルデータ：B/NET解析テーブルのポインタ
	ushort						lsup;	/// ローカルデータ：対応機種 

	/// B/NET受信データセット
	bnet_rx.pr = *(frame + PR);			/// 優先コード
	bnet_rx.sa = *(frame + SA);			/// 自己アドレス
	bnet_rx.da = *(frame + DA);			/// 相手アドレス
	bnet_rx.cc = *(frame + CC);			/// 制御コード
	bnet_rx.cmd = *(frame + CMD);		/// コマンド

	/// 【受信DAが設定データ(通信モジュールアドレス)と違う場合は受信フレーム破棄】
	if((bnet_rx.pr & BNET_PR_DOUHO) == 0x00)
	{
		////【相手アドレスが自己アドレスと違う】
		if (bnet_rx.da != BasicStat.adr)
		{
			/////【処理状態　←　アイドル】
			///// return(PROC_IDLE)
			return (PROC_IDLE);
		}
	}
	///【その他】
	else
	{
		////【相手アドレスが255以外】
		if (bnet_rx.da != 0xff)
		{
			/////	処理状態　←　アイドル
			///// return(PROC_IDLE)
			return (PROC_IDLE);
		}
	}
	/// 応答有無を応答なしとする
	bnet_rx.reply = OFF;
	///【優先コード と 同報プライオリティが違う】
	if ((bnet_rx.pr & BNET_PR_DOUHO) == 0x00)
	{
		//// 【応答要求ありの場合は相手アドレスの検索を行う】
		if ((bnet_rx.cc & BNET_CC_REPLY) != 0)
		{
			/////	応答有無を応答ありとする
			bnet_rx.reply = ON;
			/////	1度リプライした相手か検索する
			ret = search_adr(bnet_rx.sa);	//	相手アドレス検索	<1>
			/////【戻り値がOK】
			if (ret == OK)
			{
				//////	1度リプライした相手である
				tx_err_1f = OFF;					// 1Fエラーリプライフラグクリア
			}
			/////【その他】
			else
			{
				//////	1度もリプライていない相手である
				tx_err_1f = ON;								// 1Fエラーリプライフラグセット
				//////	B/NET機器が電源立上げ後および停電復帰後に最初に受信した一斉同報以外のコマンド
				ret = make_reply_err(REPLY_ERR_FIRST_CMD);	//	エラーリプライフレーム作成 
				////// return(ret)
				return (ret);
			}
		}
	}
	///	受信フレームをチェックする
	tbl = bnet_com_check_tbl;
	/// Loop 1 start
	for (;;)
	{
		////【コマンドが終了】
		if (tbl->cmd == BNET_TBL_END)
		{
			///// コマンドの該当なしの場合は、未定義エラーにする
			ret = make_reply_err(REPLY_ERR_NON_SUPPORT);	//	エラーリプライフレーム作成 
			///// return(ret)
			return (ret);
		}
		////【コマンドをチェックする】
		if (tbl->cmd == bnet_rx.cmd)
		{
			///// 【電文長をチェックする】
			if (tbl->bc == *(frame + BC))
			{
				lsup = chg_support_make();
				//////【サポート有無をチェックする】 
				if ((tbl->support & lsup) != 0x0000)
				{
					/////// 電文長正常
					break;
				}
				//////【その他】
				else
				{
					/////// 対応機種該当なしの場合は、未定義エラーにする
					ret = make_reply_err(REPLY_ERR_NON_SUPPORT);	//	エラーリプライフレーム作成 
					/////// return(ret)
					return (ret);
				}
			}
			/////【その他】
			else
			{
				////// 電文長エラーの場合は、未定義エラーにする
				ret = make_reply_err(REPLY_ERR_NON_SUPPORT);	//	エラーリプライフレーム作成 
				////// return(ret)
				return (ret);
			}
		}
		//// B/NET解析テーブルのポインタを更新する
		tbl++;
	/// Loop 1 end
	}
	/// 【モニタフレームで応答なし時は終了】
	if ((tbl->sel == FRAME_MON) && (bnet_rx.reply == OFF))
	{
		//// 応答なし時は終了
		//// return(PROC_IDLE)
		return (PROC_IDLE);
	}
	/// 【受信フレーム対応した処理を行う】
	if (error == ENUM_ERROR_HW)
	{
		////	H/W異常をセットする
		ret = make_reply_err(REPLY_ERR_HW);		//	エラーリプライフレーム作成 
	}
	///【その他】
	else
	{
		ret = tbl->proc(frame);
	}
	///return(ret)
	return (ret);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 相手アドレス検索											
  ﾓｼﾞｭｰﾙ番号	: 1															
  機能 			: 一度リプライを送信した相手アドレスであるか調べる			
  呼出			: int	search_adr(uchar da)								
  引数			: da	相手アドレス										
  戻り値		: OK	存在する											
 				  NG	存在しない											
  備考			: 標準品から変更無し										
 ****************************************************************************/
int search_adr(
uchar da					//相手アドレス
)
{
	int			i;			/// ローカルデータ：カウンタ
	ADR_DATA	*adr_data;	/// ローカルデータ：アドレスデータのポインタ

	adr_data = &da_adr;
	/// 【相手アドレス登録エリアがない場合は相手アドレス存在とする】
	if (adr_data->num >= ADR_DATA_MAX)
	{
		//// return(OK)
		return OK;
	}
	/// 相手アドレスが存在するか確認する
	/// Loop 1 start
	for (i = 0; i < adr_data->num; i++)
	{
		////【アドレスデータが自己アドレスと一緒】
		if (adr_data->adr[i] == bnet_rx.sa)
		{
			///// return(OK)
			return OK;
		}
	/// Loop 1 end
	}
	/// return(NG)
	return NG;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 通報先アドレス設定										
  ﾓｼﾞｭｰﾙ番号	: 1.1.2.1.1													
  機能 			: 通報先アドレス設定フレーム受信時の処理を行う				
  呼出			: int	set_notice_adr(uchar *frame)						
  引数			: *frame	受信フレームのポインタ							
  戻り値		: 処理状態													
 					PROC_IDLE			アイドル							
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: 標準品から変更無し										
 ****************************************************************************/
int set_notice_adr(
uchar *frame					//受信フレームのポインタ
)
{
	int			i;				/// ローカルデータ：カウンタ
	int			ret;			/// ローカルデータ：戻り値
	uchar		rx_adr;			/// ローカルデータ：設定通報先アドレス
	ADR_DATA	*adr;			/// ローカルデータ：アドレスデータのポインタ

	/// 通報先アドレスのポインタをセットする
	adr = &notice_adr;
	/// B/NET受信バッファ(通報先アドレス)をセットする
	rx_adr = *(frame + D3);
	/// Loop 1 start
	for (i = 0; i < adr->num ; i++)
	{
		//// 【設定済みアドレスの中を検索する】
		if (adr->adr[i] == rx_adr )
		{
			///// 既に登録されていれば正常リプライする
			ret = make_reply_ok();	/////	正常リプライフレーム作成 
			///// return(ret)
			return ret;
		}
	/// Loop 1 end
	}
	///【アドレスが4以下】
	if (adr->num < ADR_DATA_MAX)
	{
		////	通報先アドレスをセットする
		adr->adr[adr->num] = rx_adr;
		////	登録数+1する
		adr->num++;
		//// 正常リプライする
		ret = make_reply_ok();	////	正常リプライフレーム作成 
	}
	///【その他】
	else
	{
		//// "通報先アドレスの設定エリアがない"エラーコードをセットする
		ret = make_reply_err(REPLY_ERR_NON_AREA_REP_ADR);	//	エラーリプライフレーム作成 
	}
	/// return(ret)
	return ret;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 通報先アドレス取消										
  ﾓｼﾞｭｰﾙ番号	: 1.1.2.1.2													
  機能 			: 通報先アドレス取消フレーム受信時の処理を行う				
  呼出			: int	del_notice_adr(uchar *frame)						
  引数			: *frame	受信フレームのポインタ							
  戻り値		: 処理状態													
 				 	PROC_IDLE			アイドル							
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: 標準品から変更無し										
 ****************************************************************************/
int del_notice_adr(
uchar *frame					//受信フレームのポインタ
)
{
	int			i, j;			/// ローカルデータ：カウンタ
	int			ret;			/// ローカルデータ：戻り値
	uchar		rx_adr;			/// ローカルデータ：設定通報先アドレス
	ADR_DATA	*adr;			/// ローカルデータ：アドレスデータのポインタ

	/// 通報先アドレスのポインタをセットする
	adr = &notice_adr;
	/// B/NET受信バッファ(通報先アドレス)をセットする
	rx_adr = *(frame + D3);
	///【”登録数なし”ならばエラーリプライ】
	if( adr->num == 0 )
	{
		ret = make_reply_err(REPLY_ERR_APPOINT_REP_ADR);	////	エラーリプライフレーム作成 
	}
	///【その他】
	else
	{
		//// Loop 1 start
		for (i = 0; i < adr->num; i++)
		{
			/////【設定済みアドレスの中を検索する】
			if (adr->adr[i] == rx_adr )
			{
				//////	同じ物があればループから抜ける
				break;
			}
		//// Loop 1 end
		}
		////【カウンタが登録数以下】
		if (i < adr->num)
		{
			///// 同じ物があった場合
			///// Loop 2 start
			for (j = i; j < (adr->num - 1); j++)
			{
				////// 登録アドレスを取り消すため前に詰める
				adr->adr[j] = adr->adr[j + 1];
			///// Loop 2 end
			}
			///// 登録数-1
			adr->num--;
			///// 正常リプライする
			ret = make_reply_ok();	/////	正常リプライフレーム作成 
		}
		////【その他】
		else
		{
			/////	”取消しを指定された通報先アドレスが設定されていない”エラーリプライする
			ret = make_reply_err(REPLY_ERR_APPOINT_REP_ADR);	//	エラーリプライフレーム作成 
		}
	}
	/// return(ret)
	return ret;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 通報先アドレスモニタ										
  ﾓｼﾞｭｰﾙ番号	: 1.1.2.1.3													
  機能 			: 通報先アドレスモニタフレーム受信時の処理を行う			
  呼出			: int	mon_notice_adr(uchar *frame)						
  引数			: *frame	受信フレームのポインタ							
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: 標準品から変更無し										
 ****************************************************************************/
int mon_notice_adr(
uchar *frame				//受信フレームのポインタ
)
{
	int			i;			///ローカルデータ： カウンタ
	ADR_DATA	*adr;		///ローカルデータ： アドレスデータのポインタ

	/// 通報先アドレスのポインタをセットする
	adr = &notice_adr;
	///【通報先アドレスが一つも設定されていない】
	if (adr->num == 0)
	{
		make_reply_err(REPLY_ERR_NON_REP_ADR);	////	エラーリプライフレーム作成 
	}
	///【その他】
	else
	{
		//// リプライフレームをセットする
		CommonOkReplySet();			////	正常リプライ共通セット 
		normal_proc_data.bnet_tx[BC] = (uchar)(adr->num + 2);
		//// Loop 1 start
		for (i = 0; i < adr->num; i++)
		{
			normal_proc_data.bnet_tx[D3 + i] = adr->adr[i];
		//// Loop 1 end
		}
	}
	///return(PROC_BNET_SET)
	return PROC_BNET_SET;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 属性モニタ												
  ﾓｼﾞｭｰﾙ番号	: 1.1.2.1.4													
  機能 			: 属性モニタフレーム受信時の処理を行う						
  呼出			: int	InPropertyMoni(uchar *frame)						
  引数			: *frame	受信フレームのポインタ							
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: 標準品から変更無し										
 ****************************************************************************/
int InPropertyMoni(
uchar *frame					//受信フレームのポインタ
)
{
	/// 属性モニタリプライフレームをセットする
	CommonOkReplySet();			///	正常リプライ共通セット 
	normal_proc_data.bnet_tx[BC] = BNET_BC_5;
	/// 属性データセット
	normal_proc_data.bnet_tx[D3] = PRPY_SYU;
	normal_proc_data.bnet_tx[D4] = PRPY_DI;
	normal_proc_data.bnet_tx[D5] = PRPY_DO;

	///return(PROC_BNET_SET)
	return PROC_BNET_SET;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: バイトモニタ												
  ﾓｼﾞｭｰﾙ番号	: 1.1.2.1.5													
  機能 			: バイトモニタフレーム受信時の処理を行う					
  呼出			: int	InByteMoni(uchar *frame)							
  引数			: *frame	受信フレームのポインタ							
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: 標準品から変更無し										
 ****************************************************************************/
int InByteMoni(
uchar *frame					//受信フレームのポインタ
)
{
	/// バイトモニタリプライフレームをセットする
	CommonOkReplySet();			///	正常リプライ共通セット 
	normal_proc_data.bnet_tx[BC] = BNET_BC_5;
	/// バイトデータセット
	normal_proc_data.bnet_tx[D3] = BYTE_SYU;
	normal_proc_data.bnet_tx[D4] = BYTE_SDRD;
	normal_proc_data.bnet_tx[D5] = BYTE_TUH;

//@ [K037] 2018-06-26 追加(三並)start
	/// 【メーカー判別コードがトヨタ対応品かつB/NET伝送品の場合】
	if ((meter.mdu.etr_imax == MKCODE_TOYOTA) && (sysinf.com_type == SYS_BNET))
	{
		////バイトモニタをトヨタ対応品用に変更する。
		normal_proc_data.bnet_tx[D4] = BYTE_SDRD_TO;
		normal_proc_data.bnet_tx[D5] = BYTE_TUH_TO;
	}
//@ [K037] 2018-06-26 追加(三並)end

	///return(PROC_BNET_SET)
	return PROC_BNET_SET;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: １６ビットモニタ											
  ﾓｼﾞｭｰﾙ番号	: 1.1.2.1.6													
  機能 			: １６ビットモニタフレーム受信時の処理を行う				
  呼出			: int	In16bitMoni(uchar *frame)							
  引数			: *frame	受信フレームのポインタ							
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int In16bitMoni(
uchar *frame					//受信フレームのポインタ
)
{
	/// １６ビットモニタリプライフレームをセットする
	CommonOkReplySet();			///	正常リプライ共通セット 
	normal_proc_data.bnet_tx[BC] = BNET_BC_4;
	/// １６ビットモニタデータセット
	chg_data.idat[0] = gchg16.chg16now;
//@ [K032] 2018-06-26 追加(三並)start
	/// 【メーカー判別コードがトヨタ対応品かつB/NET伝送品の場合】
	if ((meter.mdu.etr_imax == MKCODE_TOYOTA) && (sysinf.com_type == SYS_BNET))
	{
		//// 上位ﾃﾞｰﾀ(b8～b15)の漏電動作モード(b8)/電力量乗率(b9)を固定値とする。
		//// 漏電動作モード(b8)を0にする、
		chg_data.cdat[1] &= 0xFE;
		//// 電力量乗率(b9)を1にする。
		chg_data.cdat[1] |= 0x02;
	}
//@ [K032] 2018-06-26 追加(三並)end
	normal_proc_data.bnet_tx[D3] = chg_data.cdat[1];	/// 上位ﾃﾞｰﾀｾｯﾄ
	normal_proc_data.bnet_tx[D4] = chg_data.cdat[0];	/// 下位ﾃﾞｰﾀｾｯﾄ

	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: １６ビット変化通報マスク									
  ﾓｼﾞｭｰﾙ番号	: 1.1.2.1.7													
  機能 			: １６ビット変化通報マスクフレーム受信時の処理を行う		
  呼出			: int	InChangeMask(uchar *frame)							
  引数			: *frame	受信フレームのポインタ							
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int InChangeMask(
uchar *frame			//受信フレームのポインタ
)
{
	int		ret;		///ローカルデータ： 戻り値 
	ushort	*lpt;		///ローカルデータ：ポインタ

	///【0→1変化通報マスク】 
	if (*(frame + CMD) == BNET_CMD_SET_MSK_16BIT_0_1)
	{
		lpt = &gchg16.msk01;
	}
	///【1→0変化通報マスク】 
	else
	{
		lpt = &gchg16.msk10;
	}
	/// データ抽出 
	chg_data.cdat[0] = *(frame + D4);
	chg_data.cdat[1] = *(frame + D3);
	///【マスクセット】 
	if ((*(frame + D5) & (uchar)0x01) == (uchar)0x00)
	{
		*lpt &= ~chg_data.idat[0];
	}
	///【マスクリセット】 
	else
	{
		*lpt |= chg_data.idat[0];
	}
	ret = make_reply_ok();	///	正常リプライフレーム作成 
	///return(ret)
	return (ret);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: １６ビットセット／リセット								
  ﾓｼﾞｭｰﾙ番号	: 1.1.2.1.8													
  機能 			: １６ビットセットリセットフレーム受信時の処理を行う		
  呼出			: int	InSetReset(uchar *frame)							
  引数			: *frame	受信フレームのポインタ							
  戻り値		: 処理状態													
 				 	PROC_IDLE			アイドル							
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int InSetReset(
uchar *frame								//受信フレームのポインタ
)
{
	int				ret;					/// ローカルデータ：戻り値
	union	SET_RESET_TEMP {				/// ローカルデータ：セット／リセットデータのテンポラリ
		uchar		bdata[2];
		ushort		bit_data;
	}StSetTemp,StResetTemp;
	ushort			aUsBitTemp;				/// ローカルデータ：ビットデータテンポラリ
	ushort			lsup;					/// ローカルデータ：対応機種 

	///	セット／リセットデータのテンポラリを初期化する
	StSetTemp.bit_data = 0;
	StResetTemp.bit_data = 0;

	/// B/NET受信バッファ(セットデータ)をセットする
	StSetTemp.bdata[1] = *(frame + D3);
	StSetTemp.bdata[0] = *(frame + D4);
	
	/// B/NET受信バッファ(リセットセットデータ)をセットする
	StResetTemp.bdata[1] = *(frame + D5);
	StResetTemp.bdata[0] = *(frame + D6);

	/// セットデータとリセットデータに両方セットしている無効ビット抽出
	aUsBitTemp = StSetTemp.bit_data & StResetTemp.bit_data;

//@ [K033] 2018-06-26 追加(三並)start
//@	/// セットデータの有効ビット抽出
//@	StSetTemp.bit_data = StSetTemp.bit_data & ~aUsBitTemp & BITMSK;
	///【メーカー判別コードがトヨタ対応品かつB/NET伝送品の場合】
	if ((meter.mdu.etr_imax == MKCODE_TOYOTA) && (sysinf.com_type == SYS_BNET))
	{
		//// セットデータの有効ビット抽出(未使用なし)
		StSetTemp.bit_data = StSetTemp.bit_data & ~aUsBitTemp;
	}
	///【標準品の場合】
	else
	{
		//// セットデータの有効ビット抽出(未使用(b3)はマスクする)
		StSetTemp.bit_data = StSetTemp.bit_data & ~aUsBitTemp & BITMSK;
	}
//@ [K033] 2018-06-26 追加(三並)end

	lsup = chg_support_make();

	// システム情報（マスタ種別）：MDUなら要求データを設定要求バッファ（MDU設定変更要求データ）該当ビットをORで格納する 
	// MDU以外なら16ビット変化通報用データ(１６ビットセットリセット情報)格納する 
	// データセットは対応機種（用途別種別、遮断種別、極数）により有効／無効があり、無効の場合は格納しない 

	/// 【MDU NV,NFZ,NV 共通】
	if ((lsup & DEF_MDU) != 0x0000)
	{
//@ [K033] 2018-06-26 追加(三並)start
		////【メーカー判別コードがトヨタ対応品かつB/NET伝送品の場合】
		if ((meter.mdu.etr_imax == MKCODE_TOYOTA) && (sysinf.com_type == SYS_BNET))
		{
			//※トヨタ対応品の差分を標準品に置換えて、内部通信データを作成する。
			//  対象：無効電力量(積算値)リセット、無効電力デマンド最大値リセット、力率最大値リセット
			//  漏電動作モード/電力量乗率は固定値の為処理なし。
			///// ビットデータテンポラリにセットデータをコピーする。
			aUsBitTemp = StSetTemp.bit_data;
			///// セットデータの置換対象領域をクリアする。対象データ：H(b8,b9)L(b3,b4)
			StSetTemp.bit_data &= 0xFCE7;
			/////【トヨタ対応品の無効電力量(積算値)リセットが要求有りの場合】
			if ((aUsBitTemp & DEF_16SET_VARHRST_TO) == DEF_16SET_VARHRST_TO)
			{
				////// 無効電力量(積算値)リセットをセットデータにセットする。
				StSetTemp.bit_data |= DEF_16SET_VARHRST;
			}
			/////【トヨタ対応品の無効電力デマンド最大値リセットに要求有りの場合】
			if ((aUsBitTemp & DEF_16SET_VARDRST_TO) == DEF_16SET_VARDRST_TO)
			{
				////// 無効電力デマンド最大値リセットををセットデータにセットする。
				StSetTemp.bit_data |= DEF_16SET_VARDRST;
			}
			/////【トヨタ対応品の力率最大値リセットが要求有りの場合】
			if ((aUsBitTemp & DEF_16SET_PFRST_TO) == DEF_16SET_PFRST_TO)
			{
				////// 力率最大値リセットををセットデータにセットする。
				StSetTemp.bit_data |= DEF_16SET_PFRST;
			}
		}
//@ [K033] 2018-06-26 追加(三並)end
		////16ビットセット(遮断器本体)
		aUsBitTemp = StSetTemp.bit_data & (DEF_16SET_ARMRST | DEF_16SET_ACIDNTRST);
		////【ビットデータテンポラリが0以外】
		if (aUsBitTemp != 0x0000)
		{
			set_req_buff.mdu.set_chg[SET_MDU_REQ_MDU2] |= SET_MDU2_16BIT_BR;
			set_req_buff.mdu.mdu2.set_16bit_br |= aUsBitTemp;
			set_req_buff.mdu_req = REQ_ARI;
		}
		////16ビットセット(警報・記憶リセット) 漏電電流デマンド最大値以外
		aUsBitTemp = StSetTemp.bit_data & DEF_16SET_NONIGDRST;
		////【ビットデータテンポラリが0以外】
		if (aUsBitTemp != 0x0000)
		{
			set_req_buff.mdu.set_chg[SET_MDU_REQ_MDU2] |= SET_MDU2_16BIT_RESET;
			set_req_buff.mdu.mdu2.set_16bit_reset |= aUsBitTemp;
			///// 全記憶消去要求がある場合は、事故情報(原因＋電流)消去の要求を追加設定する
			///// 全記憶消去要求がある場合は、無効電力量(積算値)消去、電力量(積算値)消去の
			///// 要求を追加設定する
			/////【全記憶消去要求あり】
			if ((aUsBitTemp & DEF_16SET_ALLRST) != 0x0000)		
			{
				set_req_buff.mdu.set_chg[SET_MDU_REQ_MDU2] |= SET_MDU2_16BIT_BR;
				set_req_buff.mdu.mdu2.set_16bit_br |= DEF_16SET_ACIDNTRST;
				set_req_buff.mdu.mdu2.set_16bit_reset |= (DEF_16SET_VARHRST | DEF_16SET_WHRST);
			}
			set_req_buff.mdu_req = REQ_ARI;
		}
		////【MDU NV,NFZ 共通】
		if ((lsup & (DEF_MDU_NV_34 | DEF_MDU_NFZ_34)) != 0x0000)
		{
			///// 16ビットセット(警報・記憶リセット) 漏電電流デマンド最大値以外 
			aUsBitTemp = StSetTemp.bit_data & DEF_16SET_IGDRST;
			/////【ビットデータテンポラリが0以外】
			if (aUsBitTemp != 0x0000)
			{
				set_req_buff.mdu.set_chg[SET_MDU_REQ_MDU2] |= SET_MDU2_16BIT_RESET;
				set_req_buff.mdu.mdu2.set_16bit_reset |= aUsBitTemp;
				set_req_buff.mdu_req = REQ_ARI;
			}
		}
	}
	///【MDU以外 NV,NFZ,NV 共通】
	else
	{
		aUsBitTemp = StSetTemp.bit_data & (DEF_16SET_ARMRST | DEF_16SET_ACIDNTRST);
		////【ビットデータテンポラリが0以外】
		if (aUsBitTemp != 0x0000)
		{
			gchg16.setreset = aUsBitTemp;
		}
	}
	/// 正常リプライ作成
	ret = make_reply_ok();	///	正常リプライフレーム作成 

	/// return(ret)
	return (ret);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログ出力処理											
  ﾓｼﾞｭｰﾙ番号	: 1.1.2.1.9													
  機能 			: アナログ出力フレーム受信時の処理を行う					
  呼出			: int	InAnalogOut(uchar *frame)							
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ（ダミー）							
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int InAnalogOut(
uchar *frame								//受信フレーム
)
{
	int							check;		///	ローカルデータ：チェックフラグ
	int							ret;		///	ローカルデータ：戻り値
	const BNET_ANALOG_SET_TBL	*tbl;		/// ローカルデータ：B/NETセットテーブルのポインタ

	/// B/NET受信データセット
	bnet_rx.ch = *(frame + D3);			/// チャンネル
	///	アナログ出力テーブル（チャンネル）をチェックする
	check = AnalogSetTbleCheck((BNET_ANALOG_SET_TBL *)bnet_analog_set_tbl);			///	B/NET電文解析（ｱﾅﾛｸﾞ出力）ﾃｰﾌﾞﾙのﾁｪｯｸ 
	///【B/NET電文解析（ｱﾅﾛｸﾞ出力）ﾃｰﾌﾞﾙ】
	switch (check)
	{
		////【正常】
		case OK:
			/////	アナログ出力テーブル（処理）を実行する
			chg_data_init();									/////	データ初期化 
			tbl = &bnet_analog_set_tbl[bnet_rx.index];
			ret = tbl->proc(frame, (int *)(-1), (schar)(-1));	/////	受信フレームに対応した処理
			break;
		////【Ｈ／Ｗエラー】
		case REPLY_ERR_HW:
			/////	ハードウェアエラーをセットする
			ret = make_reply_err(REPLY_ERR_HW);					/////	エラーリプライフレーム作成 
			break;
		////【チャンネルエラー】
		case REPLY_ERR_CHNO:
		////【その他】
		default:
			/////	チャンネルエラーをセットする
			ret = make_reply_err(REPLY_ERR_CHNO);				/////	エラーリプライフレーム作成 
			break;
	}
	///return(ret)
	return (ret);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログ出力（デマンド時限）								
  ﾓｼﾞｭｰﾙ番号	: 1															
  機能 			: アナログ出力（デマンド時限）フレーム受信時の処理を行う	
  呼出			: int aSet_demd(uchar *frame,int *des, schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ（ダミー）							
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int	aSet_demd(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ（ダミー）
schar index								//指数（ダミー）
)
{
	int	lret;							///ローカルデータ：戻り値

	///	設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(frame + D4);	/// データ上位 
	chg_data.cdat[0] = *(frame + D5);	/// データ下位 
	///【設定変更セット】
	if (chg_data.idat[0] <= DEF_DM_MAX)
	{
		set_req_buff.mdu.mdu1.dm = bnet_analogout_set_dm_tbl[chg_data.idat[0]];
		set_req_buff.mdu.set_chg[SET_MDU_REQ_MDU1] |= SET_MDU1_DM;
		set_req_buff.mdu_req = REQ_ARI;
		//// 正常リプライ作成
		lret = make_reply_ok();					////	正常リプライフレーム作成 
	}
	///【その他】
	else
	{
		////	設定範囲外エラーをセットする
		lret = make_reply_err(REPLY_ERR_SET);	////	エラーリプライフレーム作成 
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログ出力（EPAL設定値）								
  ﾓｼﾞｭｰﾙ番号	: 2															
  機能 			: アナログ出力（EPAL設定値）フレーム受信時の処理を行う		
  呼出			: int aSet_i_epal(uchar *frame,int *des, schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ（ダミー）							
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int	aSet_i_epal(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ（ダミー）
schar index								//指数（ダミー）
)
{
	int	lret;							///ローカルデータ：戻り値

	///	設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(frame + D4);	/// データ上位 
	chg_data.cdat[0] = *(frame + D5);	/// データ下位 
	/// 設定変更セット 
	///【型変換用データ(ワードデータ)が1000未満】
	if (chg_data.idat[0] <= 1000)
	{
		set_req_buff.etr.etr5.ie_pal = chg_data.idat[0];
		set_req_buff.etr.set_chg[SET_ETR_REQ_ETR5] |= SET_ETR5_EPAL;
		set_req_buff.etr_req = REQ_ARI;
		//// 正常リプライ作成
		lret = make_reply_ok();					////	正常リプライフレーム作成 
	}
	///【その他】
	else
	{
		////	設定範囲外エラーをセットする
		lret = make_reply_err(REPLY_ERR_SET);	////	エラーリプライフレーム作成 
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログ出力（特性設定（アナログｃｈ設定値1））			
  ﾓｼﾞｭｰﾙ番号	: 3															
  機能 			: アナログ出力（特性設定（アナログｃｈ設定値1）)フレーム受信時の処理を行う
  呼出			: int aSet_analog_ch1(uchar *frame,int *des, schar index)	
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ（ダミー）							
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int	aSet_analog_ch1(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ（ダミー）
schar index								//指数（ダミー）
)
{
	int							lret1,lret2;	///ローカルデータ：戻り値
	const BNET_CHECK_TBL		*tbl;			///ローカルデータ：B/NETセットテーブルのポインタ

	///	設定データ→ワークデータ転送 
	chg_data.cdat[0] = *(frame + D4);	/// データ上位 
	chg_data.cdat[1] = *(frame + D5);	/// データ下位 
	/// chと対応機種が有効ならば、受信chを記憶する 
	tbl = &bnet_mon_check_tbl[chg_data.cdat[0]];
	lret1 = BnetModuleCheck(tbl->support);
	tbl = &bnet_mon_check_tbl[chg_data.cdat[1]];
	lret2 = BnetModuleCheck(tbl->support);
	///【ﾓｼﾞｭｰﾙ対応セット(support)の両方がOKなら下の処理】
	if ((lret1 == OK) && (lret2 == OK))
	{
		gmonitorallch[ENM_MON_ALL_RATCH1] = chg_data.cdat[0];
		gmonitorallch[ENM_MON_ALL_RATCH2] = chg_data.cdat[1];
		//// 正常リプライ作成
		lret1 = make_reply_ok();				////	正常リプライフレーム作成 
	}
	///【その他】
	else
	{
		////	設定範囲外エラーをセットする
		lret1 = make_reply_err(REPLY_ERR_SET);	////	エラーリプライフレーム作成 
	}
	///return(lret1)
	return (lret1);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログ出力（特性設定（アナログｃｈ設定値2））			
  ﾓｼﾞｭｰﾙ番号	: 4															
  機能 			: アナログ出力（特性設定（アナログｃｈ設定値2））フレーム受信時の処理を行う
  呼出			: int aSet_analog_ch2(uchar *frame,int *des, schar index)	
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ（ダミー）							
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int	aSet_analog_ch2(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ（ダミー）
schar index								//指数（ダミー）
)
{
	int							lret,lret1,lret2;	///ローカルデータ：戻り値
	const BNET_CHECK_TBL		*tbl;				///ローカルデータ：B/NETセットテーブルのポインタ

	///	設定データ→ワークデータ転送 
	chg_data.cdat[0] = *(frame + D4);	/// データ上位 
	chg_data.cdat[1] = *(frame + D5);	/// データ下位 
	/// chと対応機種が有効ならば、受信chを記憶する 
	tbl = &bnet_mon_check_tbl[chg_data.cdat[0]];
	lret1 = BnetModuleCheck(tbl->support);
	tbl = &bnet_mon_check_tbl[chg_data.cdat[1]];
	lret2 = BnetModuleCheck(tbl->support);
	///【ﾓｼﾞｭｰﾙ対応セット(support)の両方がOKなら下の処理】
	if ((lret1 == OK) && (lret2 == OK))
	{
		gmonitorallch[ENM_MON_ALL_RATCH3] = chg_data.cdat[0];
		gmonitorallch[ENM_MON_ALL_RATCH4] = chg_data.cdat[1];
		//// 正常リプライ作成
		lret = make_reply_ok();					////	正常リプライフレーム作成 
	}
	///【その他】
	else
	{
		////	設定範囲外エラーをセットする
		lret = make_reply_err(REPLY_ERR_SET);	////	エラーリプライフレーム作成 
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログ出力（警報リセット方式設定値）					
  ﾓｼﾞｭｰﾙ番号	: 5															
  機能 			: アナログ出力（警報リセット方式設定値）フレーム受信時の処理を行う
  呼出			: int aSet_alarm_type(uchar *frame,int *des, schar index)	
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ（ダミー）							
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int	aSet_alarm_type(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ（ダミー）
schar index								//指数（ダミー）
)
{
	int	lret;							///ローカルデータ：戻り値

	///	設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(frame + D4);	/// データ上位 
	chg_data.cdat[0] = *(frame + D5);	/// データ下位 

	/// 【設定変更セット】 
	///【型変換用データ(ワードデータ)が1未満】
	if (chg_data.idat[0] <= 1)
	{
		set_req_buff.mdu.mdu1.alarm_type = chg_data.idat[0];
		set_req_buff.mdu.set_chg[SET_MDU_REQ_MDU1] |= SET_MDU1_ALARM;
		set_req_buff.mdu_req = REQ_ARI;
		//// 正常リプライ作成
		lret = make_reply_ok();					////	正常リプライフレーム作成 
	}
	///【その他】
	else
	{
		////	設定範囲外エラーをセットする
		lret = make_reply_err(REPLY_ERR_SET);	////	エラーリプライフレーム作成 
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログ出力（相線式）									
  ﾓｼﾞｭｰﾙ番号	: 6															
  機能 			: アナログ出力（警報リセット方式設定値）フレーム受信時の処理を行う
  呼出			: int aSet_phase(uchar *frame,int *des, schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ（ダミー）							
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int	aSet_phase(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ（ダミー）
schar index								//指数（ダミー）
)
{
	int	lret;							///ローカルデータ：戻り値

	///	設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(frame + D4);	/// データ上位 
	chg_data.cdat[0] = *(frame + D5);	/// データ下位 
	/// 【設定変更セット】 
	if ((chg_data.idat[0] >= DEF_PHASE_BNET_11) && (chg_data.idat[0] <= DEF_PHASE_BNET_34))
	{
		////【データ下位が3 かつ 極数が４極以外】
		if ((chg_data.idat[0] == DEF_PHASE_BNET_34) && (set_mon.etr.etr1.pole != POLE_4))
		{
			///// 相線式：三相４線で、極数：４極以外は設定範囲外エラーとする。
			lret = make_reply_err(REPLY_ERR_SET);	/////	エラーリプライフレーム作成 
		}
		////【その他】
		else
		{
			///// 相線式：三相４線以外は極数に関わらず正常。
			///// 相線式：三相４線は極数：４極においてのみ正常。
			set_req_buff.mdu.mdu1.phase = bnet_analogout_set_phase_tbl[chg_data.idat[0]];
			set_req_buff.mdu.set_chg[SET_MDU_REQ_MDU1] |= SET_MDU1_PHASE;
			set_req_buff.mdu_req = REQ_ARI;
			///// 正常リプライ作成
			lret = make_reply_ok();	/////	正常リプライフレーム作成 
		}
	}
	///【その他】
	else
	{
		////	設定範囲外エラーをセットする
		lret = make_reply_err(REPLY_ERR_SET);	////	エラーリプライフレーム作成 
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログ出力（相切替設定値）								
  ﾓｼﾞｭｰﾙ番号	: 7															
  機能 			: アナログ出力（相切替設定値）フレーム受信時の処理を行う
  呼出			: int aSet_set_phase(uchar *frame,int *des, schar index)	
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ（ダミー）							
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int	aSet_set_phase(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ（ダミー）
schar index								//指数（ダミー）
)
{
	int	lret;							///ローカルデータ：戻り値

	///	設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(frame + D4);	/// データ上位 
	chg_data.cdat[0] = *(frame + D5);	/// データ下位 
	/// 設定変更セット 
	///【型変換用データ(ワードデータ)が1未満】
	if (chg_data.idat[0] <= 1)
	{
		set_req_buff.mdu.mdu1.set_phase = chg_data.idat[0];
		set_req_buff.mdu.set_chg[SET_MDU_REQ_MDU1] |= SET_MDU1_SET_PHASE;
		set_req_buff.mdu_req = REQ_ARI;
		//// 正常リプライ作成
		lret = make_reply_ok();	////	正常リプライフレーム作成 
	}
	///【その他】
	else
	{
		////	設定範囲外エラーをセットする
		lret = make_reply_err(REPLY_ERR_SET);	////	エラーリプライフレーム作成 
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログ出力（STDピックアップ電流設定値）					
  ﾓｼﾞｭｰﾙ番号	: 9														
  機能 			: アナログ出力（STDピックアップ電流設定値）フレーム受信時の処理を行う
  呼出			: int aSet_is(uchar *frame,int *des, schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ（ダミー）							
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int	aSet_is(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ（ダミー）
schar index								//指数（ダミー）
)
{
	int				lret,lflg;			///ローカルデータ：戻り値,リプライフラグ
	const	ushort	*lpt;				///アナログデータ出力STDピックアップ検索テーブルのポインタ

	///	設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(frame + D4);	/// データ上位 
	chg_data.cdat[0] = *(frame + D5);	/// データ下位 
	/// 範囲チェック 
	lflg = OFF;
	lpt = bnet_analogout_is_tbl;
	/// Loop 1 start
	while ((*lpt != (ushort)(-1)) && (lflg == OFF))
	{
		////【STDピックアップ検索テーブルのポインタがデータ下位と同じ】
		if (*lpt == chg_data.idat[0])
		{
			lflg = ON;
		}
		++lpt;
	///Loop 1 end
	}
	/// 設定変更セット 
	///【*lptが型変換用データ(ワードデータ)と同じ時】
	if (lflg == ON)
	{
		set_req_buff.etr.etr4.is = chg_data.idat[0];
		set_req_buff.etr.set_chg[SET_ETR_REQ_ETR4] |= SET_ETR4_IS;
		set_req_buff.etr_req = REQ_ARI;
		//// 正常リプライ作成
		lret = make_reply_ok();	////	正常リプライフレーム作成 
	}
	///【その他】
	else
	{
		////	設定範囲外エラーをセットする
		lret = make_reply_err(REPLY_ERR_SET);	////	エラーリプライフレーム作成 
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログ出力（STD動作時間）								
  ﾓｼﾞｭｰﾙ番号	: 10														
  機能 			: アナログ出力（STD動作時間）フレーム受信時の処理を行う
  呼出			: int aSet_ts(uchar *frame,int *des, schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ（ダミー）							
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int	aSet_ts(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ（ダミー）
schar index								//指数（ダミー）
)
{
	int	lret;							///ローカルデータ：戻り値

	///	設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(frame + D4);	/// データ上位 
	chg_data.cdat[0] = *(frame + D5);	/// データ下位 
	/// 設定変更セット 
	///【型変換用データ(ワードデータ)が1以上3以下】
	if ((chg_data.idat[0] >= 1) && (chg_data.idat[0] <= 3))
	{
		set_req_buff.etr.etr4.ts = chg_data.idat[0];
		set_req_buff.etr.set_chg[SET_ETR_REQ_ETR4] |= SET_ETR4_TS;
		set_req_buff.etr_req = REQ_ARI;
		//// 正常リプライ作成
		lret = make_reply_ok();	////	正常リプライフレーム作成 
	}
	///【その他】
	else
	{
		////	設定範囲外エラーをセットする
		lret = make_reply_err(REPLY_ERR_SET);	////	エラーリプライフレーム作成 
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログ出力（GFRピックアップ電流）						
  ﾓｼﾞｭｰﾙ番号	: 11														
  機能 			: アナログ出力（GFRピックアップ電流）フレーム受信時の処理を行う
  呼出			: int aSet_ig(uchar *frame,int *des, schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ（ダミー）							
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int	aSet_ig(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ（ダミー）
schar index								//指数（ダミー）
)
{
	int	lret;							///ローカルデータ：戻り値

	///	設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(frame + D4);	/// データ上位 
	chg_data.cdat[0] = *(frame + D5);	/// データ下位 
	/// 設定変更セット 
	///【型変換用データ(ワードデータ)が20以上100以下】
	if ((chg_data.idat[0] >= 20) && (chg_data.idat[0] <= 100))
	{
		set_req_buff.etr.etr4.ig = chg_data.idat[0];
		set_req_buff.etr.set_chg[SET_ETR_REQ_ETR4] |= SET_ETR4_IG;
		set_req_buff.etr_req = REQ_ARI;
		//// 正常リプライ作成
		lret = make_reply_ok();	////	正常リプライフレーム作成 
	}
	///【その他】
	else
	{
		////	設定範囲外エラーをセットする
		lret = make_reply_err(REPLY_ERR_SET);	////	エラーリプライフレーム作成 
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログ出力（GFR動作時間）								
  ﾓｼﾞｭｰﾙ番号	: 12														
  機能 			: アナログ出力（GFR動作時間）フレーム受信時の処理を行う
  呼出			: int aSet_tg(uchar *frame,int *des, schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ（ダミー）							
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int	aSet_tg(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ（ダミー）
schar index								//指数（ダミー）
)
{
	int	lret;							///ローカルデータ：戻り値

	///	設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(frame + D4);	/// データ上位 
	chg_data.cdat[0] = *(frame + D5);	/// データ下位 
	/// 設定変更セット 
	///【型変換用データ(ワードデータ)が1以上3以下】
	if ((chg_data.idat[0] >= 1) && (chg_data.idat[0] <= 3))
	{
		set_req_buff.etr.etr4.tg = chg_data.idat[0];
		set_req_buff.etr.set_chg[SET_ETR_REQ_ETR4] |= SET_ETR4_TG;
		set_req_buff.etr_req = REQ_ARI;
		//// 正常リプライ作成
		lret = make_reply_ok();	////	正常リプライフレーム作成 
	}
	///【その他】
	else
	{
		////	設定範囲外エラーをセットする
		lret = make_reply_err(REPLY_ERR_SET);	////	エラーリプライフレーム作成 
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログ出力（LTD時限設定電流）							
  ﾓｼﾞｭｰﾙ番号	: 13														
  機能 			: アナログ出力（LTD時限設定電流）フレーム受信時の処理を行う
  呼出			: int aSet_il(uchar *frame,int *des, schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ（ダミー）							
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int	aSet_il(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ（ダミー）
schar index								//指数（ダミー）
)
{
	int				lret,lflg;			///ローカルデータ：戻り値,リプライフラグ
	const	ushort	*lpt;				///アナログデータ出力STDピックアップ検索テーブルのポインタ

	///	設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(frame + D4);	/// データ上位 
	chg_data.cdat[0] = *(frame + D5);	/// データ下位 
	/// 範囲チェック 
	lflg = OFF;
	lpt = bnet_analogout_il_tbl;
	///Loop 1 start
	while ((*lpt != (ushort)(-1)) && (lflg == OFF))
	{
		///【STDピックアップ検索テーブルのポインタがデータ下位と同じ】
		if (*lpt == chg_data.idat[0])
		{
			lflg = ON;
		}
		++lpt;
	///Loop 1 end
	}
	// 設定変更セット 
	///【*lptが型変換用データ(ワードデータ)と同じ時】
	if (lflg == ON)
	{
		set_req_buff.etr.etr4.il = chg_data.idat[0];
		set_req_buff.etr.set_chg[SET_ETR_REQ_ETR4] |= SET_ETR4_IT;
		set_req_buff.etr_req = REQ_ARI;
		//// 正常リプライ作成
		lret = make_reply_ok();	//	正常リプライフレーム作成 
	}
	///【その他】
	else
	{
		////	設定範囲外エラーをセットする
		lret = make_reply_err(REPLY_ERR_SET);	//	エラーリプライフレーム作成 
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログ出力（LTD動作時間）								
  ﾓｼﾞｭｰﾙ番号	: 14														
  機能 			: アナログ出力（LTD動作時間）フレーム受信時の処理を行う
  呼出			: int aSet_tl(uchar *frame,int *des, schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ（ダミー）							
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int	aSet_tl(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ（ダミー）
schar index								//指数（ダミー）
)
{
	int	lret;							///ローカルデータ：戻り値

	///	設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(frame + D4);	/// データ上位 
	chg_data.cdat[0] = *(frame + D5);	/// データ下位 
	/// 設定変更セット 
	///【型変換用データ(ワードデータ)が10以上1500以下】
	if ((chg_data.idat[0] >= 10) && (chg_data.idat[0] <= 1500))
	{
		set_req_buff.etr.etr4.tl = chg_data.idat[0];
		set_req_buff.etr.set_chg[SET_ETR_REQ_ETR4] |= SET_ETR4_TL;
		set_req_buff.etr_req = REQ_ARI;
		//// 正常リプライ作成
		lret = make_reply_ok();	////	正常リプライフレーム作成 
	}
	///【その他】
	else
	{
		////	設定範囲外エラーをセットする
		lret = make_reply_err(REPLY_ERR_SET);	////	エラーリプライフレーム作成 
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログ出力（アラーム設定情報）							
  ﾓｼﾞｭｰﾙ番号	: 15														
  機能 			: アナログ出力（アラーム設定情報）フレーム受信時の処理を行う
  呼出			: int aSet_al_sel(uchar *frame,int *des, schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ（ダミー）							
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int	aSet_al_sel(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ（ダミー）
schar index								//指数（ダミー）
)
{
	int	lret;							///ローカルデータ：戻り値

	///	設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(frame + D4);	/// データ上位 
	chg_data.cdat[0] = *(frame + D5);	/// データ下位 
	/// 設定変更セット 
	set_req_buff.etr.etr5.al_sel = chg_data.idat[0];
	set_req_buff.etr.set_chg[SET_ETR_REQ_ETR5] |= SET_ETR5_AL_SEL;
	set_req_buff.etr_req = REQ_ARI;
	/// 正常リプライ作成
	lret = make_reply_ok();	///	正常リプライフレーム作成 
	///return(lret)
	return (lret);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログ出力（電流デマンド設定値）						
  ﾓｼﾞｭｰﾙ番号	: 16														
  機能 			: アナログ出力（電流デマンド設定値）フレーム受信時の処理を行う
  呼出			: int aSet_ide_al_pu_set(uchar *frame,int *des, schar index)
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ（ダミー）							
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int	aSet_ide_al_pu_set(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ（ダミー）
schar index								//指数（ダミー）
)
{
	int	lret;							///ローカルデータ：戻り値

	///	設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(frame + D4);	/// データ上位 
	chg_data.cdat[0] = *(frame + D5);	/// データ下位 
	/// 設定変更セット 
	///【型変換用データ(ワードデータ)が50以上100以下】
	if ((chg_data.idat[0] >= 50) && (chg_data.idat[0] <= 100))
	{
		set_req_buff.etr.etr5.ide_al_pu_set = chg_data.idat[0];
		set_req_buff.etr.set_chg[SET_ETR_REQ_ETR5] |= SET_ETR5_IDE;
		set_req_buff.etr_req = REQ_ARI;
		//// 正常リプライ作成
		lret = make_reply_ok();	///	正常リプライフレーム作成 
	}
	///【その他】
	else
	{
		////	設定範囲外エラーをセットする
		lret = make_reply_err(REPLY_ERR_SET);	////	エラーリプライフレーム作成 
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログ出力（電流デマンド時限設定）						
  ﾓｼﾞｭｰﾙ番号	: 17														
  機能 			: アナログ出力（電流デマンド時限設定）フレーム受信時の処理を行う
  呼出			: int aSet_t_ide(uchar *frame,int *des, schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ（ダミー）							
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int	aSet_t_ide(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ（ダミー）
schar index								//指数（ダミー）
)
{
	int	lret;							///ローカルデータ：戻り値

	///	設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(frame + D4);	/// データ上位 
	chg_data.cdat[0] = *(frame + D5);	/// データ下位 
	/// 設定変更セット 
	///【型変換用データ(ワードデータ)が1以上30以下】
	if ((chg_data.idat[0] >= 1) && (chg_data.idat[0] <= 30))
	{
		set_req_buff.etr.etr5.t_ide = chg_data.idat[0];
		set_req_buff.etr.set_chg[SET_ETR_REQ_ETR5] |= SET_ETR5_IDET;
		set_req_buff.etr_req = REQ_ARI;
		//// 正常リプライ作成
		lret = make_reply_ok();	////	正常リプライフレーム作成 
	}
	///【その他】
	else
	{
		////	設定範囲外エラーをセットする
		lret = make_reply_err(REPLY_ERR_SET);	////	エラーリプライフレーム作成 
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログ出力（不平衡アラーム設定）						
  ﾓｼﾞｭｰﾙ番号	: 18														
  機能 			: アナログ出力（不平衡アラーム設定）フレーム受信時の処理を行う
  呼出			: int aSet_iub_al_pu_set(uchar *frame,int *des, schar index)
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ（ダミー）							
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int	aSet_iub_al_pu_set(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ（ダミー）
schar index								//指数（ダミー）
)
{
	int	lret;							///ローカルデータ：戻り値

	///	設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(frame + D4);	/// データ上位 
	chg_data.cdat[0] = *(frame + D5);	/// データ下位 
	/// 設定変更セット 
	///【型変換用データ(ワードデータ)が10以上50以下】
	if ((chg_data.idat[0] >= 10) && (chg_data.idat[0] <= 50))
	{
		set_req_buff.etr.etr5.iub_al_pu_set = chg_data.idat[0];
		set_req_buff.etr.set_chg[SET_ETR_REQ_ETR5] |= SET_ETR5_IUB;
		set_req_buff.etr_req = REQ_ARI;
		//// 正常リプライ作成
		lret = make_reply_ok();	////	正常リプライフレーム作成 
	}
	///【その他】
	else
	{
		////	設定範囲外エラーをセットする
		lret = make_reply_err(REPLY_ERR_SET);	////	エラーリプライフレーム作成 
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログ出力（不平衡アラーム動作時間）					
  ﾓｼﾞｭｰﾙ番号	: 19														
  機能 			: アナログ出力（不平衡アラーム動作時間）フレーム受信時の処理を行う
  呼出			: int aSet_t_iub_al(uchar *frame,int *des, schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ（ダミー）							
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int	aSet_t_iub_al(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ（ダミー）
schar index								//指数（ダミー）
)
{
	int	lret;							///ローカルデータ：戻り値

	///	設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(frame + D4);	/// データ上位 
	chg_data.cdat[0] = *(frame + D5);	/// データ下位 
	/// 設定変更セット 
	///【型変換用データ(ワードデータ)が1以上1200以下】
	if ((chg_data.idat[0] >= 1) && (chg_data.idat[0] <= 1200))
	{
		set_req_buff.etr.etr5.t_iub_al = chg_data.idat[0];
		set_req_buff.etr.set_chg[SET_ETR_REQ_ETR5] |= SET_ETR5_IUBT;
		set_req_buff.etr_req = REQ_ARI;
		//// 正常リプライ作成
		lret = make_reply_ok();	////	正常リプライフレーム作成 
	}
	///【その他】
	else
	{
		////	設定範囲外エラーをセットする
		lret = make_reply_err(REPLY_ERR_SET);	////	エラーリプライフレーム作成 
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログ出力（欠相アラーム設定）							
  ﾓｼﾞｭｰﾙ番号	: 20														
  機能 			: アナログ出力（欠相アラーム設定）フレーム受信時の処理を行う
  呼出			: int aSet_i_lal_pu_set(uchar *frame,int *des, schar index)	
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ（ダミー）							
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int	aSet_i_lal_pu_set(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ（ダミー）
schar index								//指数（ダミー）
)
{
	int	lret;							///ローカルデータ：戻り値

	///	設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(frame + D4);	/// データ上位 
	chg_data.cdat[0] = *(frame + D5);	/// データ下位 
	/// 設定変更セット 
	///【型変換用データ(ワードデータ)が10以上50以下】
	if ((chg_data.idat[0] >= 10) && (chg_data.idat[0] <= 50))
	{
		set_req_buff.etr.etr5.i_lal_pu_set = chg_data.idat[0];
		set_req_buff.etr.set_chg[SET_ETR_REQ_ETR5] |= SET_ETR5_I_LAL;
		set_req_buff.etr_req = REQ_ARI;
		// 正常リプライ作成
		lret = make_reply_ok();	//	正常リプライフレーム作成 
	}
	///【その他】
	else
	{
		//	設定範囲外エラーをセットする
		lret = make_reply_err(REPLY_ERR_SET);	//	エラーリプライフレーム作成 
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログ出力（欠相アラーム動作時間）						
  ﾓｼﾞｭｰﾙ番号	: 21														
  機能 			: アナログ出力（欠相アラーム動作時間）フレーム受信時の処理を行う
  呼出			: int aSet_t_i_lal(uchar *frame,int *des, schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ（ダミー）							
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int	aSet_t_i_lal(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ（ダミー）
schar index								//指数（ダミー）
)
{
	int	lret;							///ローカルデータ：戻り値

	///	設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(frame + D4);	/// データ上位 
	chg_data.cdat[0] = *(frame + D5);	/// データ下位 
	/// 設定変更セット 
	///【型変換用データ(ワードデータ)が1以上1200以下】
	if ((chg_data.idat[0] >= 1) && (chg_data.idat[0] <= 1200))
	{
		set_req_buff.etr.etr5.t_i_lal = chg_data.idat[0];
		set_req_buff.etr.set_chg[SET_ETR_REQ_ETR5] |= SET_ETR5_T_I_LAL;
		set_req_buff.etr_req = REQ_ARI;
		//// 正常リプライ作成
		lret = make_reply_ok();	////	正常リプライフレーム作成 
	}
	///【その他】
	else
	{
		////	設定範囲外エラーをセットする
		lret = make_reply_err(REPLY_ERR_SET);	////	エラーリプライフレーム作成 
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログ出力（TALピックアップ温度）						
  ﾓｼﾞｭｰﾙ番号	: 22														
  機能 			: アナログ出力（TALピックアップ温度）フレーム受信時の処理を行う
  呼出			: int aSet_tal_pu_set(uchar *frame,int *des, schar index)	
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ（ダミー）							
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int	aSet_tal_pu_set(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ（ダミー）
schar index								//指数（ダミー）
)
{
	int	lret;							///ローカルデータ：戻り値

	///	設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(frame + D4);	/// データ上位 
	chg_data.cdat[0] = *(frame + D5);	/// データ下位 
	/// 設定変更セット 
	///【型変換用データ(ワードデータ)が1以上200以下】
	if ((chg_data.idat[0] >= 1) && (chg_data.idat[0] <= 200))
	{
		set_req_buff.etr.etr5.tal_pu_set = chg_data.idat[0];
		set_req_buff.etr.set_chg[SET_ETR_REQ_ETR5] |= SET_ETR5_TAL;
		set_req_buff.etr_req = REQ_ARI;
		//// 正常リプライ作成
		lret = make_reply_ok();	////	正常リプライフレーム作成 
	}
	///【その他】
	else
	{
		////	設定範囲外エラーをセットする
		lret = make_reply_err(REPLY_ERR_SET);	////	エラーリプライフレーム作成 
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログ出力（TAL動作時間）								
  ﾓｼﾞｭｰﾙ番号	: 23														
  機能 			: アナログ出力（TAL動作時間）フレーム受信時の処理を行う
  呼出			: int aSet_t_tal(uchar *frame,int *des, schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ（ダミー）							
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int	aSet_t_tal(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ（ダミー）
schar index								//指数（ダミー）
)
{
	int	lret;							///ローカルデータ：戻り値
	
	///	設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(frame + D4);	/// データ上位 
	chg_data.cdat[0] = *(frame + D5);	/// データ下位 
	/// 設定変更セット 
	///【型変換用データ(ワードデータ)が1以上1200以下】
	if ((chg_data.idat[0] >= 1) && (chg_data.idat[0] <= 1200))
	{
		set_req_buff.etr.etr5.t_tal = chg_data.idat[0];
		set_req_buff.etr.set_chg[SET_ETR_REQ_ETR5] |= SET_ETR5_TTAL;
		set_req_buff.etr_req = REQ_ARI;
		//// 正常リプライ作成
		lret = make_reply_ok();	////	正常リプライフレーム作成 
	}
	///【その他】
	else
	{
		////	設定範囲外エラーをセットする
		lret = make_reply_err(REPLY_ERR_SET);	////	エラーリプライフレーム作成 
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログ出力（EPAL感度電流）								
  ﾓｼﾞｭｰﾙ番号	: 24														
  機能 			: アナログ出力（EPAL感度電流）フレーム受信時の処理を行う
  呼出			: int aSet_ie_pal(uchar *frame,int *des, schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ（ダミー）							
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int	aSet_ie_pal(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ（ダミー）
schar index								//指数（ダミー）
)
{
	int	lret;							///ローカルデータ：戻り値

	///	設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(frame + D4);	/// データ上位 
	chg_data.cdat[0] = *(frame + D5);	/// データ下位 
	/// 設定変更セット 
	///【型変換用データ(ワードデータ)が1000以下】
	if (chg_data.idat[0] <= 1000)
	{
		set_req_buff.etr.etr5.ie_pal = chg_data.idat[0];
		set_req_buff.etr.set_chg[SET_ETR_REQ_ETR5] |= SET_ETR5_EPAL;
		set_req_buff.etr_req = REQ_ARI;
		//// 正常リプライ作成
		lret = make_reply_ok();	////	正常リプライフレーム作成 
	}
	///【その他】
	else
	{
		////	設定範囲外エラーをセットする
		lret = make_reply_err(REPLY_ERR_SET);	////	エラーリプライフレーム作成 
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログ出力（EPAL動作時間）								
  ﾓｼﾞｭｰﾙ番号	: 25														
  機能 			: アナログ出力（EPAL動作時間）フレーム受信時の処理を行う
  呼出			: int aSet_te_pal(uchar *frame,int *des, schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ（ダミー）							
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int	aSet_te_pal(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ（ダミー）
schar index								//指数（ダミー）
)
{
	int	lret;							///ローカルデータ：戻り値

	///	設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(frame + D4);	/// データ上位 
	chg_data.cdat[0] = *(frame + D5);	/// データ下位 
	/// 設定変更セット 
	///【型変換用データ(ワードデータ)が1以上100以下】
	if ((chg_data.idat[0] >= 1) && (chg_data.idat[0] <= 100))
	{
		set_req_buff.etr.etr5.te_pal = chg_data.idat[0];
		set_req_buff.etr.set_chg[SET_ETR_REQ_ETR5] |= SET_ETR5_TEPAL;
		set_req_buff.etr_req = REQ_ARI;
		//// 正常リプライ作成
		lret = make_reply_ok();	////	正常リプライフレーム作成 
	}
	///【その他】
	else
	{
		////	設定範囲外エラーをセットする
		lret = make_reply_err(REPLY_ERR_SET);	////	エラーリプライフレーム作成 
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログ出力（B/NET接続有無設定値）						
  ﾓｼﾞｭｰﾙ番号	: 26														
  機能 			: アナログ出力（B/NET接続有無設定値)フレーム受信時の処理を行う
  呼出			: int aSet_bnet(uchar *frame,int *des, schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ（ダミー）							
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int	aSet_bnet(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ（ダミー）
schar index								//指数（ダミー）
)
{
	int	lret;							///ローカルデータ：戻り値
	
	///	設定データ→ワークデータ転送
	chg_data.cdat[1] = *(frame + D4);		/// データ上位
	chg_data.cdat[0] = *(frame + D5);		/// データ下位
	/// 設定値セット
	///【型変換用データ(ワードデータ)が接続無し　または　接続あり】
	if ((chg_data.idat[0] == BNET_CONNECT_NON) || (chg_data.idat[0] == BNET_CONNECT_ON))
	{
		set_req_buff.mdu.mdu1.bnet = chg_data.idat[0];
		set_req_buff.mdu.set_chg[SET_MDU_REQ_MDU1] |= SET_MDU1_BNET;
		set_req_buff.mdu_req = REQ_ARI;
		//// 正常リプライ作成
		lret = make_reply_ok();	//// 正常リプライフレーム作成
	}
	///【その他】
	else
	{
		////	設定範囲外エラーをセットする
		lret = make_reply_err(REPLY_ERR_SET);	////	エラーリプライフレーム作成
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログ出力（上下限監視要否設定値）						
  ﾓｼﾞｭｰﾙ番号	: 25														
  機能 			: アナログ出力（上下限監視要否設定値)フレーム受信時の処理を行う
  呼出			: int aSet_chk_alarm(uchar *frame,int *des, schar index)	
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ（ダミー）							
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int	aSet_chk_alarm(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ（ダミー）
schar index								//指数（ダミー）
)
{
	int	lret;							///ローカルデータ：戻り値
	
	///	設定データ→ワークデータ転送
	chg_data.cdat[1] = *(frame + D4);		/// データ上位
	chg_data.cdat[0] = *(frame + D5);		/// データ下位
	/// 設定値セット
	///【型変換用データ(ワードデータ)が要　または　否】
	if ((chg_data.idat[0] == CHK_ALARM_ON) || (chg_data.idat[0] == CHK_ALARM_OFF))
	{
		set_req_buff.mdu.mdu1.chk_alarm = chg_data.idat[0];
		set_req_buff.mdu.set_chg[SET_MDU_REQ_MDU1] |= SET_MDU1_CHK_ALARM;
		set_req_buff.mdu_req = REQ_ARI;
		//// 正常リプライ作成
		lret = make_reply_ok();	//// 正常リプライフレーム作成
	}
	///【その他】
	else
	{
		////	設定範囲外エラーをセットする
		lret = make_reply_err(REPLY_ERR_SET);	////	エラーリプライフレーム作成
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ処理										
  ﾓｼﾞｭｰﾙ番号	: 1.1.2.1.10												
  機能 			: アナログモニタフレーム受信時の処理を行う					
  呼出			: int	InAnalogMoni(uchar *frame)							
  引数			: *frame	受信フレームのポインタ							
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int InAnalogMoni(
uchar *frame					//受信フレームのポインタ
)
{
	int						check;									///ローカルデータ： チェックフラグ
	int						ret;									///ローカルデータ： 戻り値
	const BNET_CHECK_TBL	*tbl;									///ローカルデータ： B/NETセットテーブルのポインタ

	/// B/NET受信データセット
	bnet_rx.ch = *(frame + D3);										/// チャンネル
	///	アナログモニタテーブル（チャンネル）をチェックする
	check = AnalogTbleCheck((BNET_CHECK_TBL *)bnet_mon_check_tbl,(uchar)ON);			/// B/NET電文解析（ｱﾅﾛｸﾞ）ﾃｰﾌﾞﾙのﾁｪｯｸ 
	///【チェックフラグより下の処理を行う】
	switch (check)
	{
		////【正常(MDU)】
		case ENUM_MDU:				
			/////	アナログモニタテーブル（処理）を実行する
			chg_data_init();											/////	データ初期化
			tbl = &bnet_mon_check_tbl[bnet_rx.index];
			ret = tbl->proc_a(frame, tbl->des_a, (schar)INDEX_NON/*-1固定*/);	///// 受信フレームに対応した処理
			break;
		////【正常(MDU以外)】
		case ENUM_NONMDU:			
			/////	アナログモニタテーブル（処理）を実行する
			chg_data_init();											/////	データ初期化
			tbl = &bnet_mon_check_tbl[bnet_rx.index];
			ret = tbl->proc_b(frame, tbl->des_b, (schar)INDEX_NON/*-1固定*/);	///// 受信フレームに対応した処理
			break;
		////【Ｈ／Ｗエラー】
		case REPLY_ERR_HW:	
			/////	ハードウェアエラーをセットする
			ret = make_reply_err(REPLY_ERR_HW);							///// エラーリプライフレーム作成 
			break;
		////【チャンネルエラー】
		case REPLY_ERR_CHNO:
		////【その他】
		default:
			/////	チャンネルエラーをセットする
			ret = make_reply_err(REPLY_ERR_CHNO);					///// エラーリプライフレーム作成 
			break;
	}
	///return(lret)
	return (ret);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（事故電流）								
  ﾓｼﾞｭｰﾙ番号	: 1															
  機能 			: アナログモニタ（事故電流）フレーム受信時の処理を行う		
  呼出			: aMon_ifault(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)								
 ****************************************************************************/
int	aMon_ifault(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// 【事故原因:漏電トリップ】 
	if ((trip_inf.trip_on_off == ON) && (trip_inf.fault == (uchar)FACT_ER))
	{
		chg_data.idat[0] = com_chg_bnet_from_uart5(*((ulong *)(des)));
	}
	/// 【事故原因:漏電トリップ以外】 
	else if ((trip_inf.trip_on_off == ON) && (trip_inf.fault <= FACT_IGR))
	{
		chg_data.idat[0] = com_chg_bnet_from_uart6(analogmon_chg_itrip_data[trip_inf.fault].round,
												   analogmon_chg_itrip_data[trip_inf.fault].upper,
												   *((ulong *)(des)));
	}
	///【その他】
	else
	{
		//// 事故発生無しでも乗率反映してリプライする
		chg_data.idat[0] = 0x4000;
	}
	/// アナログモニタの応答電文を組立てる
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（1相電流現在値 MDUのとき）					
  ﾓｼﾞｭｰﾙ番号	: 2															
  機能 			: アナログモニタ（1相電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_i_data1_mdu(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_i_data1_mdu(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	///【データ変換】 
	if (sysinf.bnet_test == (uchar)0)
	{
//@ [K034] 2018-06-29 変更(三並)start
//@		chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_I,*((ushort *)(des)));
		////【メーカー判別コードがトヨタ対応品かつB/NET伝送品の場合】
		if ((meter.mdu.etr_imax == MKCODE_TOYOTA) && (sysinf.com_type == SYS_BNET))
		{
			///// データ変換(内部通信→B/NETのデータ変換 アナログモニタデータ(トヨタ対応品)) 
			//※99.9Aまではそのまま、999.9Aまでは小数点四捨五入1000.0A以上は10単位に2桁目を四捨五入。
			chg_data.idat[0] = com_chg_bnet_from_uart1_to(	DEF_ANAMON_MDU_ROUND, DEF_ANAMON_MDU_THRSHRD_I_TO, DEF_ANAMON_MDU_THRSHRD_I, *((ushort *)(des)));
		}
		////【標準品】
		else
		{
			///// データ変換(内部通信→B/NETのデータ変換 アナログモニタデータ) 
			//※0～999.9Aまではそのまま、1000A～1桁目を四捨五入。
			chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_I,*((ushort *)(des)));
		}
//@ [K034] 2018-06-29 変更(三並)end
	}
	///【伝送試験中】
	else
	{
		chg_data.idat[0] = DEF_ANAMON_TESTDATA1;
	}
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（1相電流現在値 MDU以外のとき）				
  ﾓｼﾞｭｰﾙ番号	: 3															
  機能 			: アナログモニタ（1相電流現在値 MDU以外のとき）フレーム受信時の処理を行う
  呼出			: aMon_i_data1_nonmdu(uchar *frame,int *des,schar index)	
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_i_data1_nonmdu(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// 【データ変換】 
	if (sysinf.bnet_test == (uchar)0)
	{
		chg_data.idat[0] = com_chg_bnet_from_uart4(*((ulong *)(des)));
	}
	///【伝送試験中】 
	else
	{
		chg_data.idat[0] = DEF_ANAMON_TESTDATA1;
	}
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（2相電流現在値 MDUのとき）					
  ﾓｼﾞｭｰﾙ番号	: 4															
  機能 			: アナログモニタ（2相電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_i_data2_mdu(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_i_data2_mdu(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	///【データ変換】 
	if (sysinf.bnet_test == (uchar)0)
	{
//@ [K034] 2018-06-29 変更(三並)start
//@		chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_I,*((ushort *)(des)));
		////【メーカー判別コードがトヨタ対応品かつB/NET伝送品の場合】
		if ((meter.mdu.etr_imax == MKCODE_TOYOTA) && (sysinf.com_type == SYS_BNET))
		{
			///// データ変換(内部通信→B/NETのデータ変換 アナログモニタデータ(トヨタ対応品)) 
			//※99.9Aまではそのまま、999.9Aまでは小数点四捨五入1000.0A以上は10単位に2桁目を四捨五入。
			chg_data.idat[0] = com_chg_bnet_from_uart1_to(	DEF_ANAMON_MDU_ROUND, DEF_ANAMON_MDU_THRSHRD_I_TO, DEF_ANAMON_MDU_THRSHRD_I, *((ushort *)(des)));
		}
		////【標準品】
		else
		{
			///// データ変換(内部通信→B/NETのデータ変換 アナログモニタデータ) 
			//※0～999.9Aまではそのまま、1000A～1桁目を四捨五入。
			chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_I,*((ushort *)(des)));
		}
//@ [K034] 2018-06-29 変更(三並)end
	}
	///【伝送試験中】
	else
	{
		chg_data.idat[0] = DEF_ANAMON_TESTDATA2;
	}
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（2相電流現在値 MDU以外のとき）				
  ﾓｼﾞｭｰﾙ番号	: 5															
  機能 			: アナログモニタ（2相電流現在値 MDU以外のとき）フレーム受信時の処理を行う
  呼出			: aMon_i_data2_nonmdu(uchar *frame,int *des,schar index)	
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_i_data2_nonmdu(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// 【データ変換】 
	if (sysinf.bnet_test == (uchar)0)
	{
		chg_data.idat[0] = com_chg_bnet_from_uart4(*((ulong *)(des)));
	}
	///【伝送試験中】
	else
	{
		chg_data.idat[0] = DEF_ANAMON_TESTDATA2;
	}
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（3相電流現在値 MDUのとき）					
  ﾓｼﾞｭｰﾙ番号	: 6															
  機能 			: アナログモニタ（3相電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_i_data3_mdu(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_i_data3_mdu(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// 【データ変換】 
	if (sysinf.bnet_test == (uchar)0)
	{
//@ [K034] 2018-06-29 変更(三並)start
//@		chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_I,*((ushort *)(des)));
		////【メーカー判別コードがトヨタ対応品かつB/NET伝送品の場合】
		if ((meter.mdu.etr_imax == MKCODE_TOYOTA) && (sysinf.com_type == SYS_BNET))
		{
			///// データ変換(内部通信→B/NETのデータ変換 アナログモニタデータ(トヨタ対応品)) 
			//※99.9Aまではそのまま、999.9Aまでは小数点四捨五入1000.0A以上は10単位に2桁目を四捨五入。
			chg_data.idat[0] = com_chg_bnet_from_uart1_to(	DEF_ANAMON_MDU_ROUND, DEF_ANAMON_MDU_THRSHRD_I_TO, DEF_ANAMON_MDU_THRSHRD_I, *((ushort *)(des)));
		}
		////【標準品】
		else
		{
			///// データ変換(内部通信→B/NETのデータ変換 アナログモニタデータ) 
			//※0～999.9Aまではそのまま、1000A～1桁目を四捨五入。
			chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_I,*((ushort *)(des)));
		}
//@ [K034] 2018-06-29 変更(三並)end
	}
	///【伝送試験中】
	else
	{
		chg_data.idat[0] = DEF_ANAMON_TESTDATA3;
	}
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（3相電流現在値 MDU以外のとき）				
  ﾓｼﾞｭｰﾙ番号	: 7 														
  機能 		: アナログモニタ（3相電流現在値 MDU以外のとき）フレーム受信時の処理を行う
  呼出			: aMon_i_data3_nonmdu(uchar *frame,int *des,schar index)	
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_i_data3_nonmdu(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// 【データ変換】 
	if (sysinf.bnet_test == (uchar)0)
	{
		chg_data.idat[0] = com_chg_bnet_from_uart4(*((ulong *)(des)));
	}
	///【伝送試験中】
	else
	{
		chg_data.idat[0] = DEF_ANAMON_TESTDATA3;
	}
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（N相電流現在値 MDUのとき）					
  ﾓｼﾞｭｰﾙ番号	: 8															
  機能 			: アナログモニタ（N相電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_i_datan_mdu(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_i_datan_mdu(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@ [K034] 2018-06-29 変更(三並)start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_I,*((ushort *)(des)));
	///【メーカー判別コードがトヨタ対応品かつB/NET伝送品の場合】
	if ((meter.mdu.etr_imax == MKCODE_TOYOTA) && (sysinf.com_type == SYS_BNET))
	{
		//// データ変換(内部通信→B/NETのデータ変換 アナログモニタデータ(トヨタ対応品)) 
		//※99.9Aまではそのまま、999.9Aまでは小数点四捨五入1000.0A以上は10単位に2桁目を四捨五入。
		chg_data.idat[0] = com_chg_bnet_from_uart1_to(	DEF_ANAMON_MDU_ROUND, DEF_ANAMON_MDU_THRSHRD_I_TO, DEF_ANAMON_MDU_THRSHRD_I, *((ushort *)(des)));
	}
	///【標準品】
	else
	{
		//// データ変換(内部通信→B/NETのデータ変換 アナログモニタデータ) 
		//※0～999.9Aまではそのまま、1000A～1桁目を四捨五入。
		chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_I,*((ushort *)(des)));
	}
//@ [K034] 2018-06-29 変更(三並)end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（N相電流現在値 MDU以外のとき）				
  ﾓｼﾞｭｰﾙ番号	: 9															
  機能 			: アナログモニタ（N相電流現在値 MDU以外のとき）フレーム受信時の処理を行う
  呼出			: aMon_i_datan_nonmdu(uchar *frame,int *des,schar index)	
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 				 	PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_i_datan_nonmdu(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart4(*((ulong *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（1-2相間電圧現在値 MDUのとき）				
  ﾓｼﾞｭｰﾙ番号	: 10 														
  機能	 		: アナログモニタ（1-2相間電圧現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_v_data12(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_v_data12(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@ [K035] 2018-06-26 変更(三並)start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_V,*((ushort *)(des)));
	///【メーカー判別コードがトヨタ対応品かつB/NET伝送品の場合】
	if ((meter.mdu.etr_imax == MKCODE_TOYOTA) && (sysinf.com_type == SYS_BNET))
	{
		//// データ変換 (必ず1桁目を四捨五入)
		chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_V_TO,*((ushort *)(des)));
	}
	///【標準品】
	else
	{
		//// データ変換 (0～99.9まではそのまま表示、100～759は1桁目を四捨五入)
		chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_V,*((ushort *)(des)));
	}
//@ [K035] 2018-06-26 変更(三並)end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（2-3相間電圧現在値 MDUのとき）				
  ﾓｼﾞｭｰﾙ番号	: 11 														
  機能 			: アナログモニタ（2-3相間電圧現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_v_data12(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 				 	PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_v_data23(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@ [K035] 2018-06-26 変更(三並)start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_V,*((ushort *)(des)));
	///【メーカー判別コードがトヨタ対応品かつB/NET伝送品の場合】
	if ((meter.mdu.etr_imax == MKCODE_TOYOTA) && (sysinf.com_type == SYS_BNET))
	{
		//// データ変換 (必ず1桁目を四捨五入)
		chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_V_TO,*((ushort *)(des)));
	}
	///【標準品】
	else
	{
		//// データ変換 (0～99.9まではそのまま表示、100～759は1桁目を四捨五入)
		chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_V,*((ushort *)(des)));
	}
//@ [K035] 2018-06-26 変更(三並)end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（3-1相間電圧現在値 MDUのとき）				
  ﾓｼﾞｭｰﾙ番号	: 12														
  機能	 		: アナログモニタ（3-1相間電圧現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_v_data31(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_v_data31(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@ [K035] 2018-06-26 変更(三並)start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_V,*((ushort *)(des)));
	///【メーカー判別コードがトヨタ対応品かつB/NET伝送品の場合】
	if ((meter.mdu.etr_imax == MKCODE_TOYOTA) && (sysinf.com_type == SYS_BNET))
	{
		//// データ変換 (必ず1桁目を四捨五入)
		chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_V_TO,*((ushort *)(des)));
	}
	///【標準品】
	else
	{
		//// データ変換 (0～99.9まではそのまま表示、100～759は1桁目を四捨五入)
		chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_V,*((ushort *)(des)));
	}
//@ [K035] 2018-06-26 変更(三並)end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（漏洩電流現在値 MDUのとき）				
  ﾓｼﾞｭｰﾙ番号	: 13														
  機能 			: アナログモニタ（漏洩電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_igdata(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_igdata(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IG,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（漏洩電流デマンド現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 14														
  機能 			: アナログモニタ（漏洩電流デマンド現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_igd_data(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_igd_data(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IG,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（漏洩電流デマンド最大値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 15														
  機能 			: アナログモニタ（漏洩電流デマンド最大値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_igd_max(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_igd_max(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IG,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納
	///return(PROC_BNET_SET) 
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（漏洩電流デマンド最大値発生年）			
  ﾓｼﾞｭｰﾙ番号	: 16 														
  機能 			: アナログモニタ（漏洩電流デマンド最大値発生年）フレーム受信時の処理を行う
  呼出			: aMon_igd_max_year(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 				 	PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_igd_max_year(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@[-01] 2014-10-10 奥野(変更) start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart10(*((ushort *)(des)));
	ushort des2byte;			//ローカルデータ：2byteデータ
	
	/// 2byteデータ作成
	des2byte = make_data2byte(des);
	/// データ変換
	chg_data.idat[0] = com_chg_bnet_from_uart10(des2byte);
//@[-01] 2014-10-10 奥野(変更) end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（電流デマンド最大値 MDUのとき）			
  ﾓｼﾞｭｰﾙ番号	: 17														
  機能 			: アナログモニタ（電流デマンド最大値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_id_max(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 				 	PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_id_max(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@ [K034] 2018-07-26 変更(長尾)start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_I,*((ushort *)(des)));
	///【メーカー判別コードがトヨタ対応品かつB/NET伝送品の場合】
	if ((meter.mdu.etr_imax == MKCODE_TOYOTA) && (sysinf.com_type == SYS_BNET))
	{
		//// データ変換(内部通信→B/NETのデータ変換 アナログモニタデータ(トヨタ対応品)) 
		//※99.9Aまではそのまま、999.9Aまでは小数点四捨五入1000.0A以上は10単位に2桁目を四捨五入。
		chg_data.idat[0] = com_chg_bnet_from_uart1_to(	DEF_ANAMON_MDU_ROUND, DEF_ANAMON_MDU_THRSHRD_I_TO, DEF_ANAMON_MDU_THRSHRD_I, *((ushort *)(des)));
	}
	///【標準品】
	else
	{
		//// データ変換(内部通信→B/NETのデータ変換 アナログモニタデータ) 
		//※0～999.9Aまではそのまま、1000A～1桁目を四捨五入。
		chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_I,*((ushort *)(des)));
	}
//@ [K034] 2018-07-26 変更(長尾)end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（電流デマンド最大値発生年）				
  ﾓｼﾞｭｰﾙ番号	: 18														
  機能 			: アナログモニタ（電流デマンド最大値発生年）フレーム受信時の処理を行う
  呼出			: aMon_id_max_year(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_id_max_year(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@[-01] 2014-10-10 奥野(変更) start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart10(*((ushort *)(des)));
	ushort des2byte;			//ローカルデータ：2byteデータ
	
	/// 2byteデータ作成
	des2byte = make_data2byte(des);
	/// データ変換
	chg_data.idat[0] = com_chg_bnet_from_uart10(des2byte);
//@[-01] 2014-10-10 奥野(変更) end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（電力現在値 MDUのとき）					
  ﾓｼﾞｭｰﾙ番号	: 19														
  機能 			: アナログモニタ（電力現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_w_data(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_w_data(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart2(DEF_ANAMON_MDU_ROUND_W,
											   (llong)DEF_ANAMON_MDU_ROUND,
											   DEF_ANAMON_MDU_THRSHRD_W,
											   DEF_ANAMON_MDU_DIV_W,
											   *((llong *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（電力デマンド現在値 MDUのとき）			
  ﾓｼﾞｭｰﾙ番号	: 20														
  機能 			: アナログモニタ（電力デマンド現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_wd_data(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_wd_data(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart2(DEF_ANAMON_MDU_ROUND_W,
											   (llong)DEF_ANAMON_MDU_ROUND,
											   DEF_ANAMON_MDU_THRSHRD_W,
											   DEF_ANAMON_MDU_DIV_W,
											   *((llong *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（電力デマンド最大値 MDUのとき）			
  ﾓｼﾞｭｰﾙ番号	: 21														
  機能 			: アナログモニタ（電力デマンド最大値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_wd_max(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_wd_max(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart2(DEF_ANAMON_MDU_ROUND_W,
											   (llong)DEF_ANAMON_MDU_ROUND,
											   DEF_ANAMON_MDU_THRSHRD_W,
											   DEF_ANAMON_MDU_DIV_W,
											   *((llong *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（電力デマンド最大値発生年）				
  ﾓｼﾞｭｰﾙ番号	: 22														
  機能 			: アナログモニタ（電力デマンド最大値発生年）フレーム受信時の処理を行う
  呼出			: aMon_wd_max_year(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_wd_max_year(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@[-01] 2014-10-10 奥野(変更) start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart10(*((ushort *)(des)));
	ushort des2byte;			//ローカルデータ：2byteデータ
	
	/// 2byteデータ作成
	des2byte = make_data2byte(des);
	/// データ変換
	chg_data.idat[0] = com_chg_bnet_from_uart10(des2byte);
//@[-01] 2014-10-10 奥野(変更) end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（力率 MDUのとき）							
  ﾓｼﾞｭｰﾙ番号	: 23														
  機能 			: アナログモニタ（力率 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_pf_data(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_pf_data(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart3(*des);
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（機種設定値）								
  ﾓｼﾞｭｰﾙ番号	: 24														
  機能 			: アナログモニタ（機種設定値）フレーム受信時の処理を行う
  呼出			: aMon_btype(uchar *frame,int *des,schar index)				
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 				 	PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_btype(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	///データ変換 
	///【*desが0以上かつ2以下】
	if ((*des >= NF) && (*des <= NFZ))
	{
		chg_data.idat[0] = analogmon_chg_btype_data[*des];
	}
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納
	///return(PROC_BNET_SET) 
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（CT定格設定値）							
  ﾓｼﾞｭｰﾙ番号	: 25														
  機能 			: アナログモニタ（CT定格設定値）フレーム受信時の処理を行う
  呼出			: aMon_ict(uchar *frame,int *des,schar index)				
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 				 	PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ict(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	ushort							lflg;	///ローカルデータ：フラグ
	const	ANALOGMON_CHG_ICT_DATA	*lpt;	///ローカルデータ：CT定格設定値のポインタ

	/// データ変換 
	lflg = OFF;
	lpt = analogmon_chg_ict_data;
	///Loop 1 start
	while ((lpt->uart != 0xffff) && (lflg == OFF))
	{
		////【CT定格設定値(uart)がモニタデータと同じ時】
		if (lpt->uart == *des)
		{
			chg_data.idat[0] = lpt->bnet;
			lflg = ON;
		}
		++lpt;
	///Loop 1 end
	}
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（極数設定値）								
  ﾓｼﾞｭｰﾙ番号	: 26														
  機能 			: アナログモニタ（極数設定値）フレーム受信時の処理を行う
  呼出			: aMon_pole(uchar *frame,int *des,schar index)				
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_pole(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	///【*desが0または1の時】
	if ((*des == POLE_3) || (*des == POLE_4))
	{
		chg_data.idat[0] = analogmon_chg_pole_data[*des];
	}
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（感度電流設定値）							
  ﾓｼﾞｭｰﾙ番号	: 27														
  機能 			: アナログモニタ（感度電流設定値）フレーム受信時の処理を行う
  呼出			: aMon_emax_rat(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_emax_rat(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	ushort								lflg;	///ローカルデータ：フラグ
	const	ANALOGMON_CHG_EMAXRAT_DATA	*lpt;	///ローカルデータ：感度電流設定値のポインタ

	/// データ変換 
	lflg = OFF;
	lpt = analogmon_chg_emaxrat_data;
	///Loop 1 start
	while ((lpt->uart != 0xffff) && (lflg == OFF))
	{
		////【感度電流設定値(uart)がモニタデータと同じ時】
		if (lpt->uart == *des)
		{
			chg_data.idat[0] = lpt->bnet;
			lflg = ON;
		}
		++lpt;
	///Loop 1 end
	}
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（デマンド時限）							
  ﾓｼﾞｭｰﾙ番号	: 28														
  機能 			: アナログモニタ（デマンド時限）フレーム受信時の処理を行う
  呼出			: aMon_dm(uchar *frame,int *des,schar index)				
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_dm(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	///【*desが0以上かつ0x0017(23)の時】
	if ((*des >= 0) && (*des <= DEF_DM_MON_MAX))
	{
		chg_data.idat[0] = bnet_analogmon_set_dm_tbl[*des];
	}
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（アナログch設定値）						
  ﾓｼﾞｭｰﾙ番号	: 28-1														
  機能 			: アナログモニタ（アナログch設定値）フレーム受信時の処理を行う
  呼出			: aMon_analogch(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_analogch(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	uchar	lbuf;						///ローカルデータ：モニタデータtemp用
//@[-01] 2014-10-15 奥野(変更) start
//@	/// データ変換 
//@	chg_data.idat[0] = *((ushort *)(des));
	ushort des2byte;			//ローカルデータ：2byteデータ
	
	/// 2byteデータ作成
	des2byte = make_data2byte(des);
	/// データ変換
	chg_data.idat[0] = des2byte;
//@[-01] 2014-10-15 奥野(変更) end
	lbuf = chg_data.cdat[0];
	chg_data.cdat[0] = chg_data.cdat[1];
	chg_data.cdat[1] = lbuf;
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（相線式）									
  ﾓｼﾞｭｰﾙ番号	: 29														
  機能 			: アナログモニタ（相線式）フレーム受信時の処理を行う
  呼出			: aMon_phase(uchar *frame,int *des,schar index)				
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_phase(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	///【*desが0以上かつ3以下の時】
	if ((*des >= DEF_PHASE_UART_11) && (*des <= DEF_PHASE_UART_34))
	{
		chg_data.idat[0] = bnet_analogmon_set_phase_tbl[*des];
	}
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（本体アンペアフレーム）					
  ﾓｼﾞｭｰﾙ番号	: 30														
  機能 			: アナログモニタ（本体アンペアフレーム）フレーム受信時の処理を行う
  呼出			: aMon_iaf(uchar *frame,int *des,schar index)				
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_iaf(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	ushort								lflg;	///ローカルデータ：フラグ
	const	ANALOGMON_CHG_IAF_DATA		*lpt;	///ローカルデータ：本体アンペアフレーム設定値のポインタ

	/// データ変換 
	lflg = OFF;
	lpt = analogmon_chg_iaf_data;
	///Loop 1 start
	while ((lpt->uart != 0xffff) && (lflg == OFF))
	{
		////【本体アンペアフレーム設定値(uart)がモニタデータと同じ時】
		if (lpt->uart == *des)
		{
			chg_data.idat[0] = lpt->bnet;
			lflg = ON;
		}
		++lpt;
	///Loop 1 end
	}
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（本体設定定格電流）						
  ﾓｼﾞｭｰﾙ番号	: 31														
  機能 			: アナログモニタ（本体設定定格電流）フレーム受信時の処理を行う
  呼出			: aMon_wd_ir(uchar *frame,int *des,schar index)				
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ir(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart7(*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（無効電力現在値 MDUのとき）				
  ﾓｼﾞｭｰﾙ番号	: 32														
  機能 			: アナログモニタ（無効電力現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_var_data(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_var_data(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart2(DEF_ANAMON_MDU_ROUND_VAR,
											   (llong)DEF_ANAMON_MDU_ROUND,
											   DEF_ANAMON_MDU_THRSHRD_VAR,
											   DEF_ANAMON_MDU_DIV_VAR,
											   *((llong *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（力率最大値 MDUのとき）					
  ﾓｼﾞｭｰﾙ番号	: 33														
  機能 			: アナログモニタ（力率最大値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ph_max(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ph_max(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart3(*des);
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（電流現在平均値 MDUのとき）				
  ﾓｼﾞｭｰﾙ番号	: 34														
  機能 			: アナログモニタ（電流現在平均値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_i_avr_data(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_i_avr_data(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@ [K034] 2018-06-29 変更(三並)start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_I,*((ushort *)(des)));
	///【メーカー判別コードがトヨタ対応品かつB/NET伝送品の場合】
	if ((meter.mdu.etr_imax == MKCODE_TOYOTA) && (sysinf.com_type == SYS_BNET))
	{
		//// データ変換(内部通信→B/NETのデータ変換 アナログモニタデータ(トヨタ対応品)) 
		//※99.9Aまではそのまま、999.9Aまでは小数点四捨五入1000.0A以上は10単位に2桁目を四捨五入。
		chg_data.idat[0] = com_chg_bnet_from_uart1_to(	DEF_ANAMON_MDU_ROUND, DEF_ANAMON_MDU_THRSHRD_I_TO, DEF_ANAMON_MDU_THRSHRD_I, *((ushort *)(des)));
	}
	///【標準品】
	else
	{
		//// データ変換(内部通信→B/NETのデータ変換 アナログモニタデータ) 
		//※0～999.9Aまではそのまま、1000A～1桁目を四捨五入。
		chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_I,*((ushort *)(des)));
	}
//@ [K034] 2018-06-29 変更(三並)end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（電流現在最大値 MDUのとき）				
  ﾓｼﾞｭｰﾙ番号	: 35														
  機能 			: アナログモニタ（電流現在最大値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_iap_max_data_mdu(uchar *frame,int *des,schar index)	
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 				 	PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_iap_max_data_mdu(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@ [K034] 2018-06-29 変更(三並)start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_I,*((ushort *)(des)));
	///【メーカー判別コードがトヨタ対応品かつB/NET伝送品の場合】
	if ((meter.mdu.etr_imax == MKCODE_TOYOTA) && (sysinf.com_type == SYS_BNET))
	{
		//// データ変換(内部通信→B/NETのデータ変換 アナログモニタデータ(トヨタ対応品)) 
		//※99.9Aまではそのまま、999.9Aまでは小数点四捨五入1000.0A以上は10単位に2桁目を四捨五入。
		chg_data.idat[0] = com_chg_bnet_from_uart1_to(	DEF_ANAMON_MDU_ROUND, DEF_ANAMON_MDU_THRSHRD_I_TO, DEF_ANAMON_MDU_THRSHRD_I, *((ushort *)(des)));
	}
	///【標準品】
	else
	{
		//// データ変換(内部通信→B/NETのデータ変換 アナログモニタデータ) 
		//※0～999.9Aまではそのまま、1000A～1桁目を四捨五入。
		chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_I,*((ushort *)(des)));
	}
//@ [K034] 2018-06-29 変更(三並)end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（電流現在最大値 MDU以外のとき）			
  ﾓｼﾞｭｰﾙ番号	: 36														
  機能 			: アナログモニタ（電流現在最大値 MDU以外のとき）フレーム受信時の処理を行う
  呼出			: aMon_iap_max_data_nonmdu(uchar *frame,int *des,schar index)
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_iap_max_data_nonmdu(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart4(*((ulong *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（1相電流デマンド値 MDUのとき）				
  ﾓｼﾞｭｰﾙ番号	: 37														
  機能 			: アナログモニタ（1相電流デマンド値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_id_data1(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_id_data1(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@ [K034] 2018-06-29 変更(三並)start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_I,*((ushort *)(des)));
	///【メーカー判別コードがトヨタ対応品かつB/NET伝送品の場合】
	if ((meter.mdu.etr_imax == MKCODE_TOYOTA) && (sysinf.com_type == SYS_BNET))
	{
		//// データ変換(内部通信→B/NETのデータ変換 アナログモニタデータ(トヨタ対応品)) 
		//※99.9Aまではそのまま、999.9Aまでは小数点四捨五入1000.0A以上は10単位に2桁目を四捨五入。
		chg_data.idat[0] = com_chg_bnet_from_uart1_to(	DEF_ANAMON_MDU_ROUND, DEF_ANAMON_MDU_THRSHRD_I_TO, DEF_ANAMON_MDU_THRSHRD_I, *((ushort *)(des)));
	}
	///【標準品】
	else
	{
		//// データ変換(内部通信→B/NETのデータ変換 アナログモニタデータ) 
		//※0～999.9Aまではそのまま、1000A～1桁目を四捨五入。
		chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_I,*((ushort *)(des)));
	}
//@ [K034] 2018-06-29 変更(三並)end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（2相電流デマンド値 MDUのとき）				
  ﾓｼﾞｭｰﾙ番号	: 38														
  機能 			: アナログモニタ（2相電流デマンド値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_id_data2(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_id_data2(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@ [K034] 2018-06-29 変更(三並)start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_I,*((ushort *)(des)));
	///【メーカー判別コードがトヨタ対応品かつB/NET伝送品の場合】
	if ((meter.mdu.etr_imax == MKCODE_TOYOTA) && (sysinf.com_type == SYS_BNET))
	{
		//// データ変換(内部通信→B/NETのデータ変換 アナログモニタデータ(トヨタ対応品)) 
		//※99.9Aまではそのまま、999.9Aまでは小数点四捨五入1000.0A以上は10単位に2桁目を四捨五入。
		chg_data.idat[0] = com_chg_bnet_from_uart1_to(	DEF_ANAMON_MDU_ROUND, DEF_ANAMON_MDU_THRSHRD_I_TO, DEF_ANAMON_MDU_THRSHRD_I, *((ushort *)(des)));
	}
	///【標準品】
	else
	{
		//// データ変換(内部通信→B/NETのデータ変換 アナログモニタデータ) 
		//※0～999.9Aまではそのまま、1000A～1桁目を四捨五入。
		chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_I,*((ushort *)(des)));
	}
//@ [K034] 2018-06-29 変更(三並)end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（3相電流デマンド値 MDUのとき）				
  ﾓｼﾞｭｰﾙ番号	: 39														
  機能 			: アナログモニタ（3相電流デマンド値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_id_data3(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_id_data3(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@ [K034] 2018-06-29 変更(三並)start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_I,*((ushort *)(des)));
	///【メーカー判別コードがトヨタ対応品かつB/NET伝送品の場合】
	if ((meter.mdu.etr_imax == MKCODE_TOYOTA) && (sysinf.com_type == SYS_BNET))
	{
		//// データ変換(内部通信→B/NETのデータ変換 アナログモニタデータ(トヨタ対応品)) 
		//※99.9Aまではそのまま、999.9Aまでは小数点四捨五入1000.0A以上は10単位に2桁目を四捨五入。
		chg_data.idat[0] = com_chg_bnet_from_uart1_to(	DEF_ANAMON_MDU_ROUND, DEF_ANAMON_MDU_THRSHRD_I_TO, DEF_ANAMON_MDU_THRSHRD_I, *((ushort *)(des)));
	}
	///【標準品】
	else
	{
		//// データ変換(内部通信→B/NETのデータ変換 アナログモニタデータ) 
		//※0～999.9Aまではそのまま、1000A～1桁目を四捨五入。
		chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_I,*((ushort *)(des)));
	}
//@ [K034] 2018-06-29 変更(三並)end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（N相電流デマンド値 MDUのとき）				
  ﾓｼﾞｭｰﾙ番号	: 40														
  機能 			: アナログモニタ（N相電流デマンド値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_id_datan(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_id_datan(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@ [K034] 2018-06-29 変更(三並)start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_I,*((ushort *)(des)));
	///【メーカー判別コードがトヨタ対応品かつB/NET伝送品の場合】
	if ((meter.mdu.etr_imax == MKCODE_TOYOTA) && (sysinf.com_type == SYS_BNET))
	{
		//// データ変換(内部通信→B/NETのデータ変換 アナログモニタデータ(トヨタ対応品)) 
		//※99.9Aまではそのまま、999.9Aまでは小数点四捨五入1000.0A以上は10単位に2桁目を四捨五入。
		chg_data.idat[0] = com_chg_bnet_from_uart1_to(	DEF_ANAMON_MDU_ROUND, DEF_ANAMON_MDU_THRSHRD_I_TO, DEF_ANAMON_MDU_THRSHRD_I, *((ushort *)(des)));
	}
	///【標準品】
	else
	{
		//// データ変換(内部通信→B/NETのデータ変換 アナログモニタデータ) 
		//※0～999.9Aまではそのまま、1000A～1桁目を四捨五入。
		chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_I,*((ushort *)(des)));
	}
//@ [K034] 2018-06-29 変更(三並)end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納
	///return(PROC_BNET_SET) 
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（最大相電流デマンド値 MDUのとき）			
  ﾓｼﾞｭｰﾙ番号	: 41														
  機能 			: アナログモニタ（最大相電流デマンド値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_iapd_max_data(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_iapd_max_data(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@ [K034] 2018-06-29 変更(三並)start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_I,*((ushort *)(des)));
	///【メーカー判別コードがトヨタ対応品かつB/NET伝送品の場合】
	if ((meter.mdu.etr_imax == MKCODE_TOYOTA) && (sysinf.com_type == SYS_BNET))
	{
		//// データ変換(内部通信→B/NETのデータ変換 アナログモニタデータ(トヨタ対応品)) 
		//※99.9Aまではそのまま、999.9Aまでは小数点四捨五入1000.0A以上は10単位に2桁目を四捨五入。
		chg_data.idat[0] = com_chg_bnet_from_uart1_to(	DEF_ANAMON_MDU_ROUND, DEF_ANAMON_MDU_THRSHRD_I_TO, DEF_ANAMON_MDU_THRSHRD_I, *((ushort *)(des)));
	}
	///【標準品】
	else
	{
		//// データ変換(内部通信→B/NETのデータ変換 アナログモニタデータ) 
		//※0～999.9Aまではそのまま、1000A～1桁目を四捨五入。
		chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_I,*((ushort *)(des)));
	}
//@ [K034] 2018-06-29 変更(三並)end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（電圧最大値発生年）						
  ﾓｼﾞｭｰﾙ番号	: 42														
  機能 			: アナログモニタ（電圧最大値発生年）フレーム受信時の処理を行う
  呼出			: aMon_vi_max_year(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_vi_max_year(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@[-01] 2014-10-10 奥野(変更) start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart10(*((ushort *)(des)));
	ushort des2byte;			//ローカルデータ：2byteデータ
	
	/// 2byteデータ作成
	des2byte = make_data2byte(des);
	/// データ変換
	chg_data.idat[0] = com_chg_bnet_from_uart10(des2byte);
//@[-01] 2014-10-10 奥野(変更) end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（周波数 MDUのとき）						
  ﾓｼﾞｭｰﾙ番号	: 43														
  機能 			: アナログモニタ（周波数 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_freq(uchar *frame,int *des,schar index)				
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_freq(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_FREQ,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（無効電力デマンド値 MDUのとき）			
  ﾓｼﾞｭｰﾙ番号	: 44														
  機能 			: アナログモニタ（無効電力デマンド値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_vard_data(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_vard_data(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart2(DEF_ANAMON_MDU_ROUND_VAR,
											   (llong)DEF_ANAMON_MDU_ROUND,
											   DEF_ANAMON_MDU_THRSHRD_VAR,
											   DEF_ANAMON_MDU_DIV_VAR,
											   *((llong *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（無効電力デマンド最大値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 45														
  機能 			: アナログモニタ（無効電力デマンド最大値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_vard_max(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_vard_max(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart2(DEF_ANAMON_MDU_ROUND_VAR,
											   (llong)DEF_ANAMON_MDU_ROUND,
											   DEF_ANAMON_MDU_THRSHRD_VAR,
											   DEF_ANAMON_MDU_DIV_VAR,
											   *((llong *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（無効電力デマンド最大値発生年）			
  ﾓｼﾞｭｰﾙ番号	: 46														
  機能 			: アナログモニタ（無効電力デマンド最大値発生年）フレーム受信時の処理を行う
  呼出			: aMon_vard_max_year(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_vard_max_year(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@[-01] 2014-10-10 奥野(変更) start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart10(*((ushort *)(des)));
	ushort des2byte;			//ローカルデータ：2byteデータ
	
	/// 2byteデータ作成
	des2byte = make_data2byte(des);
	/// データ変換
	chg_data.idat[0] = com_chg_bnet_from_uart10(des2byte);
//@[-01] 2014-10-10 奥野(変更) end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（1-N相間電圧現在値 MDUのとき）				
  ﾓｼﾞｭｰﾙ番号	: 47														
  機能 			: アナログモニタ（1-N相間電圧現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_v_data1n(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_v_data1n(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@ [K035] 2018-06-26 変更(三並)start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_V,*((ushort *)(des)));
	///【メーカー判別コードがトヨタ対応品かつB/NET伝送品の場合】
	if ((meter.mdu.etr_imax == MKCODE_TOYOTA) && (sysinf.com_type == SYS_BNET))
	{
		//// データ変換 (必ず1桁目を四捨五入)
		chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_V_TO,*((ushort *)(des)));
	}
	///【標準品】
	else
	{
		//// データ変換 (0～99.9まではそのまま表示、100～759は1桁目を四捨五入)
		chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_V,*((ushort *)(des)));
	}
//@ [K035] 2018-06-26 変更(三並)end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納
	///return(PROC_BNET_SET) 
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（2-N相間電圧現在値 MDUのとき）				
  ﾓｼﾞｭｰﾙ番号	: 48														
  機能 			: アナログモニタ（2-N相間電圧現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_v_data2n(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_v_data2n(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@ [K035] 2018-06-26 変更(三並)start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_V,*((ushort *)(des)));
	///【メーカー判別コードがトヨタ対応品かつB/NET伝送品の場合】
	if ((meter.mdu.etr_imax == MKCODE_TOYOTA) && (sysinf.com_type == SYS_BNET))
	{
		//// データ変換 (必ず1桁目を四捨五入)
		chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_V_TO,*((ushort *)(des)));
	}
	///【標準品】
	else
	{
		//// データ変換 (0～99.9まではそのまま表示、100～759は1桁目を四捨五入)
		chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_V,*((ushort *)(des)));
	}
//@ [K035] 2018-06-26 変更(三並)end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（3-N相間電圧現在値 MDUのとき）				
  ﾓｼﾞｭｰﾙ番号	: 49														
  機能 			: アナログモニタ（3-N相間電圧現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_v_data3n(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_v_data3n(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@ [K035] 2018-06-26 変更(三並)start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_V,*((ushort *)(des)));
	///【メーカー判別コードがトヨタ対応品かつB/NET伝送品の場合】
	if ((meter.mdu.etr_imax == MKCODE_TOYOTA) && (sysinf.com_type == SYS_BNET))
	{
		//// データ変換 (必ず1桁目を四捨五入)
		chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_V_TO,*((ushort *)(des)));
	}
	///【標準品】
	else
	{
		//// データ変換 (0～99.9まではそのまま表示、100～759は1桁目を四捨五入)
		chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_V,*((ushort *)(des)));
	}
//@ [K035] 2018-06-26 変更(三並)end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（電圧現在平均値 MDUのとき）				
  ﾓｼﾞｭｰﾙ番号	: 50														
  機能 			: アナログモニタ（電圧現在平均値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_v_avr_data(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_v_avr_data(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@ [K035] 2018-06-26 変更(三並)start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_V,*((ushort *)(des)));
	///【メーカー判別コードがトヨタ対応品かつB/NET伝送品の場合】
	if ((meter.mdu.etr_imax == MKCODE_TOYOTA) && (sysinf.com_type == SYS_BNET))
	{
		//// データ変換 (必ず1桁目を四捨五入)
		chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_V_TO,*((ushort *)(des)));
	}
	///【標準品】
	else
	{
		//// データ変換 (0～99.9まではそのまま表示、100～759は1桁目を四捨五入)
		chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_V,*((ushort *)(des)));
	}
//@ [K035] 2018-06-26 変更(三並)end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（電圧最大値 MDUのとき）					
  ﾓｼﾞｭｰﾙ番号	: 51														
  機能 			: アナログモニタ（電圧最大値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_vi_max(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_vi_max(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@ [K035] 2018-06-26 変更(三並)start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_V,*((ushort *)(des)));
	///【メーカー判別コードがトヨタ対応品かつB/NET伝送品の場合】
	if ((meter.mdu.etr_imax == MKCODE_TOYOTA) && (sysinf.com_type == SYS_BNET))
	{
		//// データ変換 (必ず1桁目を四捨五入)
		chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_V_TO,*((ushort *)(des)));
	}
	///【標準品】
	else
	{
		//// データ変換 (0～99.9まではそのまま表示、100～759は1桁目を四捨五入)
		chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_V,*((ushort *)(des)));
	}
//@ [K035] 2018-06-26 変更(三並)end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（1相9次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 52														
  機能 			: アナログモニタ（1相9次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_data19(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_data19(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（1相11次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 53														
  機能 			: アナログモニタ（1相11次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_data111(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_data111(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（1相13次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 54														
  機能 			: アナログモニタ（1相13次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_data113(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_data113(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（1相15次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 55														
  機能 			: アナログモニタ（1相15次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_data115(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_data115(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（1相17次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 56														
  機能 			: アナログモニタ（1相17次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_data117(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_data117(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（1相19次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 57														
  機能 			: アナログモニタ（1相19次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_data119(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_data119(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（2相9次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 58														
  機能 			: アナログモニタ（2相9次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_data29(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_data29(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（2相11次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 59														
  機能 			: アナログモニタ（2相11次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_data211(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_data211(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（2相13次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 60														
  機能 			: アナログモニタ（2相13次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_data213(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 				 	PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_data213(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（2相15次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 61														
  機能 			: アナログモニタ（2相15次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_data215(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_data215(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（2相17次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 62														
  機能 			: アナログモニタ（2相17次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_data217(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_data217(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納
	///return(PROC_BNET_SET) 
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（2相19次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 63														
  機能 			: アナログモニタ（2相19次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_data219(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_data219(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（3相9次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 64														
  機能 			: アナログモニタ（3相9次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_data39(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_data39(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（3相11次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 65														
  機能 			: アナログモニタ（3相11次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_data311(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_data311(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納
	///return(PROC_BNET_SET) 
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（3相13次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 66														
  機能 			: アナログモニタ（3相13次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_data311(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_data313(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（3相15次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 67														
  機能 			: アナログモニタ（3相15次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_data315(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_data315(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（3相17次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 68														
  機能 			: アナログモニタ（3相17次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_data317(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_data317(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納
	///return(PROC_BNET_SET) 
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（3相19次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 69														
  機能 			: アナログモニタ（3相19次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_data319(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_data319(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（N相9次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 70														
  機能 			: アナログモニタ（N相9次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_datan9(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_datan9(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（N相11次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 71														
  機能 			: アナログモニタ（N相11次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_datan11(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_datan11(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（N相13次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 72														
  機能 			: アナログモニタ（N相13次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_datan13(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_datan13(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（N相15次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 73														
  機能 			: アナログモニタ（N相15次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_datan15(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_datan15(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納
	///return(PROC_BNET_SET) 
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（N相17次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 74														
  機能 			: アナログモニタ（N相17次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_datan17(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_datan17(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（N相19次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 75														
  機能 			: アナログモニタ（N相19次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_datan19(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_datan19(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納
	///return(PROC_BNET_SET) 
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（9次高調波電流最大値 MDUのとき）			
  ﾓｼﾞｭｰﾙ番号	: 76														
  機能 			: アナログモニタ（9次高調波電流最大値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_i9h_max(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_i9h_max(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（9次高調波電流最大値発生年）				
  ﾓｼﾞｭｰﾙ番号	: 77														
  機能 			: アナログモニタ（9次高調波電流最大値発生年）フレーム受信時の処理を行う
  呼出			: aMon_i9h_max_year(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_i9h_max_year(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@[-01] 2014-10-10 奥野(変更) start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart10(*((ushort *)(des)));
	ushort des2byte;			//ローカルデータ：2byteデータ
	
	/// 2byteデータ作成
	des2byte = make_data2byte(des);
	/// データ変換
	chg_data.idat[0] = com_chg_bnet_from_uart10(des2byte);
//@[-01] 2014-10-10 奥野(変更) end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（11次高調波電流最大値 MDUのとき）			
  ﾓｼﾞｭｰﾙ番号	: 78														
  機能 			: アナログモニタ（11次高調波電流最大値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_i11h_max(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_i11h_max(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（11次高調波電流最大値発生年）				
  ﾓｼﾞｭｰﾙ番号	: 79														
  機能 			: アナログモニタ（11次高調波電流最大値発生年）フレーム受信時の処理を行う
  呼出			: aMon_i11h_max_year(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_i11h_max_year(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@[-01] 2014-10-10 奥野(変更) start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart10(*((ushort *)(des)));
	ushort des2byte;			//ローカルデータ：2byteデータ
	
	/// 2byteデータ作成
	des2byte = make_data2byte(des);
	/// データ変換
	chg_data.idat[0] = com_chg_bnet_from_uart10(des2byte);
//@[-01] 2014-10-10 奥野(変更) end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（13次高調波電流最大値 MDUのとき）			
  ﾓｼﾞｭｰﾙ番号	: 80														
  機能 			: アナログモニタ（13次高調波電流最大値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_i13h_max(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_i13h_max(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（13次高調波電流最大値発生年）				
  ﾓｼﾞｭｰﾙ番号	: 81														
  機能 			: アナログモニタ（13次高調波電流最大値発生年）フレーム受信時の処理を行う
  呼出			: aMon_i13h_max_year(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_i13h_max_year(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@[-01] 2014-10-10 奥野(変更) start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart10(*((ushort *)(des)));
	ushort des2byte;			//ローカルデータ：2byteデータ
	
	/// 2byteデータ作成
	des2byte = make_data2byte(des);
	/// データ変換
	chg_data.idat[0] = com_chg_bnet_from_uart10(des2byte);
//@[-01] 2014-10-10 奥野(変更) end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納
	///return(PROC_BNET_SET) 
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（15次高調波電流最大値 MDUのとき）			
  ﾓｼﾞｭｰﾙ番号	: 82														
  機能 			: アナログモニタ（15次高調波電流最大値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_i15h_max(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_i15h_max(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納
	///return(PROC_BNET_SET) 
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（15次高調波電流最大値発生年）				
  ﾓｼﾞｭｰﾙ番号	: 83														
  機能 			: アナログモニタ（15次高調波電流最大値発生年）フレーム受信時の処理を行う
  呼出			: aMon_i15h_max_year(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_i15h_max_year(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@[-01] 2014-10-10 奥野(変更) start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart10(*((ushort *)(des)));
	ushort des2byte;			//ローカルデータ：2byteデータ
	
	/// 2byteデータ作成
	des2byte = make_data2byte(des);
	/// データ変換
	chg_data.idat[0] = com_chg_bnet_from_uart10(des2byte);
//@[-01] 2014-10-10 奥野(変更) end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（17次高調波電流最大値 MDUのとき）			
  ﾓｼﾞｭｰﾙ番号	: 84														
  機能 			: アナログモニタ（17次高調波電流最大値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_i17h_max(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 				 	PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_i17h_max(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（17次高調波電流最大値発生年）				
  ﾓｼﾞｭｰﾙ番号	: 85														
  機能 			: アナログモニタ（17次高調波電流最大値発生年）フレーム受信時の処理を行う
  呼出			: aMon_i17h_max_year(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_i17h_max_year(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@[-01] 2014-10-10 奥野(変更) start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart10(*((ushort *)(des)));
	ushort des2byte;			//ローカルデータ：2byteデータ
	
	/// 2byteデータ作成
	des2byte = make_data2byte(des);
	/// データ変換
	chg_data.idat[0] = com_chg_bnet_from_uart10(des2byte);
//@[-01] 2014-10-10 奥野(変更) end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（19次高調波電流最大値 MDUのとき）			
  ﾓｼﾞｭｰﾙ番号	: 86														
  機能 			: アナログモニタ（19次高調波電流最大値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_i19h_max(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_i19h_max(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（19次高調波電流最大値発生年）				
  ﾓｼﾞｭｰﾙ番号	: 87														
  機能 			: アナログモニタ（19次高調波電流最大値発生年）フレーム受信時の処理を行う
  呼出			: aMon_i19h_max_year(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_i19h_max_year(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@[-01] 2014-10-10 奥野(変更) start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart10(*((ushort *)(des)));
	ushort des2byte;			//ローカルデータ：2byteデータ
	
	/// 2byteデータ作成
	des2byte = make_data2byte(des);
	/// データ変換
	chg_data.idat[0] = com_chg_bnet_from_uart10(des2byte);
//@[-01] 2014-10-10 奥野(変更) end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（高調波含有漏洩電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 88														
  機能 			: アナログモニタ（高調波含有漏洩電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_igh_data(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_igh_data(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IGH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ(高調波含有漏洩電流デマンド現在値 MDUのとき)
  ﾓｼﾞｭｰﾙ番号	: 89														
  機能 			: アナログモニタ(高調波含有漏洩電流デマンド現在値 MDUのとき)フレーム受信時の処理を行う
  呼出			: aMon_ighd_data(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ighd_data(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IGH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ(高調波含有漏洩電流デマンド最大値 MDUのとき)
  ﾓｼﾞｭｰﾙ番号	: 90														
  機能 			: アナログモニタ(高調波含有漏洩電流デマンド最大値 MDUのとき)フレーム受信時の処理を行う
  呼出			: aMon_ighd_max(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ighd_max(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IGH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（高調波含有漏洩電流デマンド最大値発生年）	
  ﾓｼﾞｭｰﾙ番号	: 91														
  機能 			: アナログモニタ（高調波含有漏洩電流デマンド最大値発生年）フレーム受信時の処理を行う
  呼出			: aMon_ighd_max_year(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ighd_max_year(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@[-01] 2014-10-10 奥野(変更) start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart10(*((ushort *)(des)));
	ushort des2byte;			//ローカルデータ：2byteデータ
	
	/// 2byteデータ作成
	des2byte = make_data2byte(des);
	/// データ変換
	chg_data.idat[0] = com_chg_bnet_from_uart10(des2byte);
//@[-01] 2014-10-10 奥野(変更) end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（1相基本波電流現在値 MDUのとき）			
  ﾓｼﾞｭｰﾙ番号	: 92														
  機能 			: アナログモニタ（1相基本波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_data1(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_data1(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（2相基本波電流現在値 MDUのとき）			
  ﾓｼﾞｭｰﾙ番号	: 93														
  機能 			: アナログモニタ（2相基本波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_data2(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_data2(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（3相基本波電流現在値 MDUのとき）			
  ﾓｼﾞｭｰﾙ番号	: 94														
  機能 			: アナログモニタ（3相基本波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_data3(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_data3(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（N相基本波電流現在値 MDUのとき）			
  ﾓｼﾞｭｰﾙ番号	: 95														
  機能 			: アナログモニタ（N相基本波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_datan(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_datan(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（基本波電流最大値 MDUのとき）				
  ﾓｼﾞｭｰﾙ番号	: 96														
  機能 			: アナログモニタ（基本波電流最大値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_i1h_max(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_i1h_max(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（総合高調波電流デマンド最大値 MDUのとき）	
  ﾓｼﾞｭｰﾙ番号	: 97														
  機能 			: アナログモニタ（総合高調波電流デマンド最大値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_iah_max(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_iah_max(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（総合高調波電流デマンド最大値発生年）		
  ﾓｼﾞｭｰﾙ番号	: 98														
  機能 			: アナログモニタ（総合高調波電流デマンド最大値発生年）フレーム受信時の処理を行う
  呼出			: aMon_iah_max_year(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_iah_max_year(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@[-01] 2014-10-10 奥野(変更) start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart10(*((ushort *)(des)));
	ushort des2byte;			//ローカルデータ：2byteデータ
	
	/// 2byteデータ作成
	des2byte = make_data2byte(des);
	/// データ変換
	chg_data.idat[0] = com_chg_bnet_from_uart10(des2byte);
//@[-01] 2014-10-10 奥野(変更) end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（1相総合高調波電流デマンド値 MDUのとき）	
  ﾓｼﾞｭｰﾙ番号	: 99														
  機能 			: アナログモニタ（1相総合高調波電流デマンド値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_iahd_data1(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_iahd_data1(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（2相総合高調波電流デマンド値 MDUのとき）	
  ﾓｼﾞｭｰﾙ番号	: 100														
  機能 			: アナログモニタ（2相総合高調波電流デマンド値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_iahd_data2(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_iahd_data2(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納
	///return(PROC_BNET_SET) 
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（3相総合高調波電流デマンド値 MDUのとき）	
  ﾓｼﾞｭｰﾙ番号	: 101														
  機能 			: アナログモニタ（3相総合高調波電流デマンド値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_iahd_data3(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_iahd_data3(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（N相総合高調波電流デマンド値 MDUのとき）	
  ﾓｼﾞｭｰﾙ番号	: 102														
  機能 			: アナログモニタ（N相総合高調波電流デマンド値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_iahd_datan(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_iahd_datan(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（1相総合高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 103														
  機能 			: アナログモニタ（1相総合高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_iah_data1(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_iah_data1(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（2相総合高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 104														
  機能 			: アナログモニタ（2相総合高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_iah_data2(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_iah_data2(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（3相総合高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 105														
  機能 			: アナログモニタ（3相総合高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_iah_data3(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_iah_data3(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（N相総合高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 106														
  機能 			: アナログモニタ（N相総合高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_iah_datan(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_iah_datan(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（1相3次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 107														
  機能 			: アナログモニタ（1相3次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_data13(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_data13(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（1相5次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 108														
  機能 			: アナログモニタ（1相5次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_data15(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_data15(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（1相7次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 109														
  機能 			: アナログモニタ（1相7次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_data17(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_data17(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（2相3次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 110														
  機能 			: アナログモニタ（2相3次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_data23(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_data23(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（2相5次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 111														
  機能 			: アナログモニタ（2相5次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_data25(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_data25(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（2相7次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 112														
  機能 			: アナログモニタ（2相7次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_data27(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_data27(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（3相3次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 113														
  機能 			: アナログモニタ（3相3次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_data33(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_data33(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（3相5次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 114														
  機能 			: アナログモニタ（3相5次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_data35(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_data35(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納
	///return(PROC_BNET_SET) 
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（3相7次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 115														
  機能 			: アナログモニタ（3相7次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_data37(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_data37(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（N相3次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 116														
  機能 			: アナログモニタ（N相3次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_datan3(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_datan3(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納
	///return(PROC_BNET_SET) 
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（N相5次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 117														
  機能 			: アナログモニタ（N相5次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_datan5(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_datan5(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（N相7次高調波電流現在値 MDUのとき）		
  ﾓｼﾞｭｰﾙ番号	: 118														
  機能 			: アナログモニタ（N相7次高調波電流現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_ih_datan7(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_ih_datan7(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（3次高調波電流最大値 MDUのとき）			
  ﾓｼﾞｭｰﾙ番号	: 119														
  機能 			: アナログモニタ（3次高調波電流最大値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_i3h_max(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_i3h_max(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー)
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（3次高調波電流最大値発生年）				
  ﾓｼﾞｭｰﾙ番号	: 120														
  機能 			: アナログモニタ（3次高調波電流最大値発生年）フレーム受信時の処理を行う
  呼出			: aMon_i3h_max_year(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_i3h_max_year(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@[-01] 2014-10-10 奥野(変更) start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart10(*((ushort *)(des)));
	ushort des2byte;			//ローカルデータ：2byteデータ
	
	/// 2byteデータ作成
	des2byte = make_data2byte(des);
	/// データ変換
	chg_data.idat[0] = com_chg_bnet_from_uart10(des2byte);
//@[-01] 2014-10-10 奥野(変更) end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納
	///return(PROC_BNET_SET) 
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（5次高調波電流最大値 MDUのとき）			
  ﾓｼﾞｭｰﾙ番号	: 121														
  機能 			: アナログモニタ（5次高調波電流最大値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_i5h_max(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_i5h_max(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（5次高調波電流最大値発生年）				
  ﾓｼﾞｭｰﾙ番号	: 122														
  機能 			: アナログモニタ（5次高調波電流最大値発生年）フレーム受信時の処理を行う
  呼出			: aMon_i5h_max_year(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_i5h_max_year(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@[-01] 2014-10-10 奥野(変更) start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart10(*((ushort *)(des)));
	ushort des2byte;			//ローカルデータ：2byteデータ
	
	/// 2byteデータ作成
	des2byte = make_data2byte(des);
	/// データ変換
	chg_data.idat[0] = com_chg_bnet_from_uart10(des2byte);
//@[-01] 2014-10-10 奥野(変更) end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（7次高調波電流最大値 MDUのとき）			
  ﾓｼﾞｭｰﾙ番号	: 123														
  機能 			: アナログモニタ（7次高調波電流最大値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_i7h_max(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_i7h_max(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_IH,*((ushort *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（7次高調波電流最大値発生年）				
  ﾓｼﾞｭｰﾙ番号	: 124														
  機能 			: アナログモニタ（7次高調波電流最大値発生年）フレーム受信時の処理を行う
  呼出			: aMon_i7h_max_year(uchar *frame,int *des,schar index)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_i7h_max_year(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@[-01] 2014-10-10 奥野(変更) start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart10(*((ushort *)(des)));
	ushort des2byte;			//ローカルデータ：2byteデータ
	
	/// 2byteデータ作成
	des2byte = make_data2byte(des);
	/// データ変換
	chg_data.idat[0] = com_chg_bnet_from_uart10(des2byte);
//@[-01] 2014-10-10 奥野(変更) end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（電力量現在値 MDUのとき）					
  ﾓｼﾞｭｰﾙ番号	: 125														
  機能 			: アナログモニタ（電力量現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_wh_data(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_wh_data(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart2(DEF_ANAMON_MDU_ROUND_W23,
											   (llong)DEF_ANAMON_MDU_ROUND,
											   DEF_ANAMON_MDU_THRSHRD_W,
											   DEF_ANAMON_MDU_DIV_W23,
											   *((llong *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（無効電力量現在値 MDUのとき）				
  ﾓｼﾞｭｰﾙ番号	: 126														
  機能 			: アナログモニタ（無効電力量現在値 MDUのとき）フレーム受信時の処理を行う
  呼出			: aMon_varh_data(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_varh_data(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	/// データ変換 
	chg_data.idat[0] = com_chg_bnet_from_uart2(DEF_ANAMON_MDU_ROUND_VAR23,
											   (llong)DEF_ANAMON_MDU_ROUND,
											   DEF_ANAMON_MDU_THRSHRD_VAR,
											   DEF_ANAMON_MDU_DIV_VAR23,
											   *((llong *)(des)));
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（汎用）									
  ﾓｼﾞｭｰﾙ番号	: 127														
  機能 			: アナログモニタ（汎用）フレーム受信時の処理を行う
  呼出			: aMon_other(uchar *frame,int *des,schar index)				
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	aMon_other(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
//@[-01] 2014-10-10 奥野(変更) start
//@	/// データ変換 
//@	chg_data.idat[0] = *((ushort *)(des));
	ushort des2byte;			//ローカルデータ：2byteデータ
	
	/// 2byteデータ作成
	des2byte = make_data2byte(des);
	/// データ変換
	chg_data.idat[0] = des2byte;
//@[-01] 2014-10-10 奥野(変更) end
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタの応答電文組立て							
  ﾓｼﾞｭｰﾙ番号	: 128														
  機能 			: アナログモニタの応答電文を組立てる						
  呼出			: int	aMon_OkReplySet(schar index)						
  引数			  index		指数											
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
void	aMon_OkReplySet(
schar index								//指数（ダミー）
)
{
	///	正常リプライデータセット
	CommonOkReplySet();									///	正常リプライ共通セット 
	normal_proc_data.bnet_tx[BC] = BNET_BC_4;			///	BC=4
	///	【指数を付加するか判定する】
	if(index != INDEX_NON)
	{
		////	データ上位の上位2ビットに指数付加
		chg_data.cdat[1] = (chg_data.cdat[1] & 0x3F) | index;
	}
	normal_proc_data.bnet_tx[D3] = chg_data.cdat[1];	///	データ上位
	normal_proc_data.bnet_tx[D4] = chg_data.cdat[0];	///	データ下位
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 任意一括モニタ処理										
  ﾓｼﾞｭｰﾙ番号	: 1.1.2.1.11												
  機能 			: 任意一括モニタフレーム受信時の処理を行う					
  呼出			: int	mon_data_all(uchar *frame)							
  引数			: *frame	受信フレームのポインタ							
  				  index		指数											
  戻り値		: 処理状態													
 				 	PROC_IDLE			アイドル							
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int	mon_data_all(
uchar *frame					//受信フレームのポインタ
)
{
	uchar					loop;		/// ローカルデータ：ループカウンタ
	uchar					dbuf[8];	/// ローカルデータ：データバッファ
	int						check;		/// ローカルデータ：チェックフラグ
	int						ret;		/// ローカルデータ：戻り値
	uchar					*plsrc,*pldst;	///ローカルデータ：B/NET送信データのポインタ,データバッファポインタ
	const BNET_CHECK_TBL	*tbl;		/// ローカルデータ：B/NETセットテーブルのポインタ

	///Loop 1 start
	for (loop = 0; loop < 4; loop++)
	{
		//// 任意チャンネルをアナログモニタチャンネルへ移動
		bnet_rx.ch = *(frame + D3 + loop);		
		////アナログモニタテーブル（チャンネル）をチェックする
		check = AnalogTbleCheck((BNET_CHECK_TBL *)bnet_mon_check_tbl,(uchar)OFF);	//	B/NET電文解析（ｱﾅﾛｸﾞ）ﾃｰﾌﾞﾙのﾁｪｯｸ 
		////【アナログモニタテーブルをチェックした結果により以下の処理を行う】
		switch (check)
		{
			/////【正常(MDU)】
			case ENUM_MDU:			
				//////	アナログモニタテーブル（処理）を実行する
				tbl = &bnet_mon_check_tbl[bnet_rx.index];
				ret = tbl->proc_a(frame, tbl->des_a, (schar)INDEX_NON/*-1固定*/);	////// 受信フレームに対応した処理
				dbuf[loop * 2] = chg_data.cdat[1];							//////	データ上位
				dbuf[loop * 2 + 1] = chg_data.cdat[0];						//////	データ下位
				break;
			/////【正常(MDU以外)】
			case ENUM_NONMDU:		
				//////	アナログモニタテーブル（処理）を実行する
				tbl = &bnet_mon_check_tbl[bnet_rx.index];
				ret = tbl->proc_b(frame, tbl->des_b, (schar)INDEX_NON/*-1固定*/);	////// 受信フレームに対応した処理
				dbuf[loop * 2] = chg_data.cdat[1];							//////	データ上位
				dbuf[loop * 2 + 1] = chg_data.cdat[0];						//////	データ下位
				break;
			/////【Ｈ／Ｗエラー】
			case REPLY_ERR_HW:		
				//////	ハードウェアエラーをセットする
				ret = make_reply_err(REPLY_ERR_HW);		//////	エラーリプライフレーム作成 
				//////return(ret)
				return (ret);
			/////【チャンネルエラー】
			case REPLY_ERR_CHNO:
			/////【その他】
			default:
				//////	チャンネルエラーをセットする
				ret = make_reply_err(REPLY_ERR_CHNO);	//////	エラーリプライフレーム作成 
				//////return(ret)
				return (ret);
		}
	///Loop 1 end
	}
//@	memcpy(&normal_proc_data.bnet_tx[D3], dbuf, sizeof(dbuf));	// D3～D10までアナログデータ格納
	plsrc = &normal_proc_data.bnet_tx[D3];
	pldst = dbuf;
	*(plsrc + 0) = *(pldst + 0);
	*(plsrc + 1) = *(pldst + 1);
	*(plsrc + 2) = *(pldst + 2);
	*(plsrc + 3) = *(pldst + 3);
	*(plsrc + 4) = *(pldst + 4);
	*(plsrc + 5) = *(pldst + 5);
	*(plsrc + 6) = *(pldst + 6);
	*(plsrc + 7) = *(pldst + 7);
	normal_proc_data.bnet_tx[BC] = BNET_BC_10;			///	BC=10
	///	B/NET送信フレーム格納
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: カウンタ指定ラッチ処理									
  ﾓｼﾞｭｰﾙ番号	: 1.1.2.1.12												
  機能 			: カウンタ指定ラッチフレーム受信時の処理を行う				
  呼出			: int	latch_cnt(uchar *frame)								
  引数			: *frame	受信フレームのポインタ							
  戻り値		: 処理状態													
 				 	PROC_IDLE			アイドル							
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int	latch_cnt(
uchar *frame					//受信フレームのポインタ
)
{
	int		lret;				///	ローカルデータ：戻り値

//@[B001] 2015-02-10 壬生(変更) start
//@	/// 【カウンタ指定ラッチ処理する】
//@	if ((*(frame + D3) == DEF_CNTRSV_WH)			/// 電力量
//@	 || (*(frame + D3) == DEF_CNTRSV_VARH))			/// 無効電力量
	 
	/// 【カウンタ指定ラッチ処理する】
	if ((*(frame + D3) == DEF_CNTRSV_WH)		/// 電力量
	 || (*(frame + D3) == DEF_CNTRSV_VARH)		/// 無効電力量
	 || ((*(frame + D3) == DEF_CNTRSV_REGWH) && (check_master_format_mdu() == ON)))		/// 電力量(回生)
//@[B001] 2015-02-10 壬生(変更) end
	{
		//// 【エラー無】 
		if (error == ENUM_NOERR)
		{
			///// 【電力量が一致していた時】
			if (*(frame + D3) == DEF_CNTRSV_WH)
			{
				set_req_buff.mdu.mdu2.latch |= 0x0001;
			}
//@[B001] 2015-02-12 壬生(追加) start
			/////【電力量(回生)が一致していた時】
			else if (*(frame + D3) == DEF_CNTRSV_REGWH)
			{
				set_req_buff.mdu.mdu2.latch |= 0x0010;
			}
//@[B001] 2015-02-12 壬生(追加) end
			///// 【無効電力量が一致していた時】
			else
			{
				set_req_buff.mdu.mdu2.latch |= 0x0004;
			}
			set_req_buff.mdu.set_chg[SET_MDU_REQ_MDU2] |= SET_MDU2_LATCH;
			set_req_buff.mdu_req = REQ_ARI;
			///// 正常リプライ作成
			lret = make_reply_ok();	/////	正常リプライフレーム作成 
		}
		////【エラー有】 
		else
		{
			/////	内部伝送異常エラーをセットする
			lret = make_reply_err(REPLY_ERR_HW);		/////	エラーリプライフレーム作成 
		}
	}
	///【その他】
	else
	{
		////	チャンネル範囲外エラーをセットする
		lret = make_reply_err(REPLY_ERR_CHNO);		////	エラーリプライフレーム作成 
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: カウンタモニタ処理										
  ﾓｼﾞｭｰﾙ番号	: 1.1.2.1.13												
  機能 			: カウンタモニタフレーム受信時の処理を行う					
  呼出			: int	count_mon(uchar *frame)								
  引数			: *frame	受信フレームのポインタ							
  戻り値		: 処理状態													
 				 	PROC_IDLE			アイドル							
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int count_mon(
uchar *frame							//受信フレーム
)
{
	int						lcheck;								/// ローカルデータ：チェックフラグ
	int						lret;								/// ローカルデータ：戻り値
	const BNET_CNT_MON_TBL	*ltbl;								/// ローカルデータ：カウンタモニタテーブルのポインタ

	/// B/NET受信データセット
	bnet_rx.ch = *(frame + D3);									/// チャンネル
	///	カウンタモニタテーブル（チャンネル）をチェックする
	lcheck = MoniCntTbleCheck((BNET_CNT_MON_TBL *)bnet_cnt_mon_tbl);
	///【カウンタモニタテーブルによって以下の処理を行う】
	switch (lcheck)
	{
		////【正常】
		case OK:				
			/////	カウンタモニタテーブル（処理）を実行する
			chg_data_init();									/////	データ初期化 
			ltbl = &bnet_cnt_mon_tbl[bnet_rx.index];
			lret = ltbl->proc(frame, ltbl->des);				///// 受信フレームに対応した処理
			/////	正常リプライデータセット
			CommonOkReplySet();									///// 正常リプライ共通セット 
			normal_proc_data.bnet_tx[BC] = BNET_BC_5;			///// BC=5 
			normal_proc_data.bnet_tx[D3] = chg_data.cdat[2];	///// データＨ 
			normal_proc_data.bnet_tx[D4] = chg_data.cdat[1];	///// データＭ 
			normal_proc_data.bnet_tx[D5] = chg_data.cdat[0];	///// データＬ 
			break;
		////【Ｈ／Ｗエラー】
		case REPLY_ERR_HW:		
			///// ハードウェアエラーをセットする
			lret = make_reply_err(REPLY_ERR_HW);				///// エラーリプライフレーム作成 
			break;
		////【チャンネルエラー】
		case REPLY_ERR_CHNO:	
		////【その他】
		default:
			///// チャンネルエラーをセットする
			lret = make_reply_err(REPLY_ERR_CHNO);				///// エラーリプライフレーム作成 
			break;
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: カウンタモニタ（電力量)									
  ﾓｼﾞｭｰﾙ番号	: 1															
  機能 			: カウンタモニタ（電力量)フレーム受信時の処理を行う
  呼出			: int	cMon_wh_date(uchar *frame,void *des)				
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    カウンタモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	cMon_wh_date(
uchar *frame,							//受信フレーム
void *des								//モニタデータ
)
{
	/// データ変換 
	chg_data.ldat = com_chg_bnet_from_uart8(*((ullong *)(des)));
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: カウンタモニタ（モニタ電力量)								
  ﾓｼﾞｭｰﾙ番号	: 2															
  機能 			: カウンタモニタ（モニタ電力量)フレーム受信時の処理を行う
  呼出			: int	cMon_mon_wh_date(uchar *frame,void *des)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    カウンタモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	cMon_mon_wh_date(
uchar *frame,							//受信フレーム
void *des								//モニタデータ
)
{
	/// データ変換 
	chg_data.ldat = com_chg_bnet_from_uart9(DEF_CNTMON_DIV_W,
											DEF_CNTMON_MAG_W,
											*((ullong *)(des)));
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: カウンタモニタ（テストモニタ電力量1)						
  ﾓｼﾞｭｰﾙ番号	: 3															
  機能 			: カウンタモニタ（テストモニタ電力量1)フレーム受信時の処理を行う
  呼出			: int	cMon_tstmon_wh_date1(uchar *frame,void *des)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    カウンタモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	cMon_tstmon_wh_date1(
uchar *frame,							//受信フレーム
void *des								//モニタデータ
)
{
	/// データ変換 
	chg_data.ldat = com_chg_bnet_from_uart9(DEF_CNTMON_DIV_TESTW,
											DEF_CNTMON_MAG_TESTW,
											*((ullong *)(des)));
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: カウンタモニタ（テストモニタ電力量2)						
  ﾓｼﾞｭｰﾙ番号	: 4															
  機能 			: カウンタモニタ（テストモニタ電力量2)フレーム受信時の処理を行う
  呼出			: int	cMon_tstmon_wh_date2(uchar *frame,void *des)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    カウンタモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	cMon_tstmon_wh_date2(
uchar *frame,							//受信フレーム
void *des								//モニタデータ
)
{
	/// データ変換 
	chg_data.ldat = com_chg_bnet_from_uart9(DEF_CNTMON_DIV_TESTW2,
											DEF_CNTMON_MAG_TESTW2,
											*((ullong *)(des)));
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: カウンタモニタ（時間電力量)								
  ﾓｼﾞｭｰﾙ番号	: 5															
  機能 			: カウンタモニタ（時間電力量)フレーム受信時の処理を行う
  呼出			: int	cMon_wh1_date(uchar *frame,void *des)				
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    カウンタモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	cMon_wh1_date(
uchar *frame,							//受信フレーム
void *des								//モニタデータ
)
{
	/// データ変換 
	chg_data.ldat = com_chg_bnet_from_uart8(*((ullong *)(des)));
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: カウンタモニタ（時間電力量最大値)							
  ﾓｼﾞｭｰﾙ番号	: 6	    													
  機能	 		: カウンタモニタ（時間電力量最大値)フレーム受信時の処理を行う
  呼出			: int	cMon_wh1max_data(uchar *frame,void *des)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    カウンタモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	cMon_wh1max_data(
uchar *frame,							//受信フレーム
void *des								//モニタデータ
)
{
	/// データ変換 
	chg_data.ldat = com_chg_bnet_from_uart8(*((ullong *)(des)));
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: カウンタモニタ（時間電力量最大値発生年)					
  ﾓｼﾞｭｰﾙ番号	: 7															
  機能 			: カウンタモニタ（時間電力量最大値発生年)フレーム受信時の処理を行う
  呼出			: int	cMon_wh1max_data_year(uchar *frame,void *des)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    カウンタモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	cMon_wh1max_data_year(
uchar *frame,							//受信フレーム
void *des								//モニタデータ
)
{
//@[-01] 2014-10-10 奥野(変更) start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart10(*((ushort *)(des)));
	ushort des2byte;			//ローカルデータ：2byteデータ
	
	/// 2byteデータ作成
	des2byte = make_data2byte((int*)des);
	/// データ変換
	chg_data.idat[0] = com_chg_bnet_from_uart10(des2byte);
//@[-01] 2014-10-10 奥野(変更) end
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: カウンタモニタ（無効電力量)								
  ﾓｼﾞｭｰﾙ番号	: 8															
  機能 			: カウンタモニタ（無効電力量)フレーム受信時の処理を行う
  呼出			: int	cMon_var_data(uchar *frame,void *des)				
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    カウンタモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	cMon_var_data(
uchar *frame,							//受信フレーム
void *des								//モニタデータ
)
{
	/// データ変換 
	chg_data.ldat = com_chg_bnet_from_uart8(*((ullong *)(des)));
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: カウンタモニタ（モニタ無効電力量)							
  ﾓｼﾞｭｰﾙ番号	: 9															
  機能 			: カウンタモニタ（モニタ無効電力量)フレーム受信時の処理を行う
  呼出			: int	cMon_mon_var_data(uchar *frame,void *des)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    カウンタモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	cMon_mon_var_data(
uchar *frame,							//受信フレーム
void *des								//モニタデータ
)
{
	/// データ変換 
	chg_data.ldat = com_chg_bnet_from_uart9(DEF_CNTMON_DIV_VAR,
											DEF_CNTMON_MAG_VAR,
											*((ullong *)(des)));
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: カウンタモニタ（テストモニタ無効電力量1)					
  ﾓｼﾞｭｰﾙ番号	: 10														
  機能 			: カウンタモニタ（テストモニタ無効電力量1)フレーム受信時の処理を行う
  呼出			: int	cMon_tstmon_var_data1(uchar *frame,void *des)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    カウンタモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	cMon_tstmon_var_data1(
uchar *frame,							//受信フレーム
void *des								//モニタデータ
)
{
	/// データ変換 
	chg_data.ldat = com_chg_bnet_from_uart9(DEF_CNTMON_DIV_TESTVAR,
											DEF_CNTMON_MAG_TESTVAR,
											*((ullong *)(des)));
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: カウンタモニタ（テストモニタ無効電力量2)					
  ﾓｼﾞｭｰﾙ番号	: 11														
  機能	 		: カウンタモニタ（テストモニタ無効電力量2)フレーム受信時の処理を行う
  呼出			: int	cMon_tstmon_var_data2(uchar *frame,void *des)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    カウンタモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	cMon_tstmon_var_data2(
uchar *frame,							//受信フレーム
void *des								//モニタデータ
)
{
	/// データ変換 
	chg_data.ldat = com_chg_bnet_from_uart9(DEF_CNTMON_DIV_TESTVAR2,
											DEF_CNTMON_MAG_TESTVAR2,
											*((ullong *)(des)));
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: カウンタモニタ（時間無効電力量)							
  ﾓｼﾞｭｰﾙ番号	: 12														
  機能	 		: カウンタモニタ（時間無効電力量)フレーム受信時の処理を行う
  呼出			: int	cMon_varh1_data(uchar *frame,void *des)				
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    カウンタモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	cMon_varh1_data(
uchar *frame,							//受信フレーム
void *des								//モニタデータ
)
{
	/// データ変換 
	chg_data.ldat = com_chg_bnet_from_uart8(*((ullong *)(des)));
	///	B/NET送信フレーム格納
	///return(PROC_BNET_SET) 
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: カウンタモニタ（時間無効電力量最大値)						
  ﾓｼﾞｭｰﾙ番号	: 13														
  機能 			: カウンタモニタ（時間無効電力量最大値)フレーム受信時の処理を行う
  呼出			: int	cMon_varh1max_data(uchar *frame,void *des)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    カウンタモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	cMon_varh1max_data(
uchar *frame,							//受信フレーム
void *des								//モニタデータ
)
{
	/// データ変換 
	chg_data.ldat = com_chg_bnet_from_uart8(*((ullong *)(des)));
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: カウンタモニタ（時間無効電力量最大値発生年)				
  ﾓｼﾞｭｰﾙ番号	: 14														
  機能 			: カウンタモニタ（時間無効電力量最大値発生年)フレーム受信時の処理を行う
  呼出			: int	cMon_varh1max_data_year(uchar *frame,void *des)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    カウンタモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	cMon_varh1max_data_year(
uchar *frame,							//受信フレーム
void *des								//モニタデータ
)
{
//@[-01] 2014-10-10 奥野(変更) start
//@	/// データ変換 
//@	chg_data.idat[0] = com_chg_bnet_from_uart10(*((ushort *)(des)));
	ushort des2byte;			//ローカルデータ：2byteデータ
	
	/// 2byteデータ作成
	des2byte = make_data2byte((int*)des);
	/// データ変換
	chg_data.idat[0] = com_chg_bnet_from_uart10(des2byte);
//@[-01] 2014-10-10 奥野(変更) end
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: カウンタモニタ（汎用)										
  ﾓｼﾞｭｰﾙ番号	: 15														
  機能 			: カウンタモニタ（汎用)フレーム受信時の処理を行う
  呼出			: int	cMon_other(uchar *frame,void *des)					
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    カウンタモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	cMon_other(
uchar *frame,							//受信フレーム
void *des								//モニタデータ
)
{
//@[-01] 2014-10-15 奥野(変更) start
//@	/// データ変換 
//@	chg_data.idat[0] = *((ulong *)(des));
	ushort des2byte;			//ローカルデータ：2byteデータ
	ulong  des4byte;			//ローカルデータ：4byteデータ
	
	/// 4byteデータ作成
	/// モニタデータの上位バイト、下位バイトからそれぞれ2byteデータを作成して、4byteデータを作成する
	des2byte = make_data2byte((int*)des+1);		// int型に変換しているため、+1で、2byteぶんアドレスがずれる
	des4byte = (ulong)des2byte;
	des4byte = des4byte << 16;
	des2byte = make_data2byte((int*)des);
	des4byte |= (ulong)des2byte;
	chg_data.idat[0] = des4byte;
//@[-01] 2014-10-15 奥野(変更) end
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: カウンタモニタ（時計IC読出しデータ)						
  ﾓｼﾞｭｰﾙ番号	: 16														
  機能 			: カウンタモニタ（時計IC読出しデータ)フレーム受信時の処理を行う
  呼出			: int	cMon_time(uchar *frame,void *des)					
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    カウンタモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	cMon_time(
uchar *frame,							//受信フレーム
void *des								//モニタデータ
)
{
	/// データ変換 
	chg_data.cdat[2] = *((uchar *)(des));
	chg_data.cdat[1] = *(((uchar *)(des)) + 1);
	chg_data.cdat[0] = *(((uchar *)(des)) + 2);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: カウンタモニタ（SWバージョン)								
  ﾓｼﾞｭｰﾙ番号	: 17														
  機能 			: カウンタモニタ（SWバージョン)フレーム受信時の処理を行う
  呼出			: int	cMon_sw_version(uchar *frame,void *des)				
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    カウンタモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	cMon_sw_version(
uchar *frame,							//受信フレーム
void *des								//モニタデータ
)
{
	/// データ変換 
	chg_data.cdat[2] = *((uchar *)(des));
	chg_data.cdat[1] = *(((uchar *)(des)) + 1);
	chg_data.cdat[0] = *(((uchar *)(des)) + 2);
	///	B/NET送信フレーム格納
	///return(PROC_BNET_SET) 
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ラッチデータモニタ処理									
  ﾓｼﾞｭｰﾙ番号	: 1.1.2.1.14												
  機能 			: ラッチデータモニタフレーム受信時の処理を行う				
  呼出			: int	mon_latch(uchar *frame)								
  引数			: *frame	受信フレームのポインタ							
  戻り値		: 処理状態													
 				 	PROC_IDLE			アイドル							
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: なし														
 ****************************************************************************/
int	mon_latch(
uchar *frame					//受信フレームのポインタ
)
{
	int		lret;									/// ローカルデータ：戻り値

//@[B001] 2015-02-12 壬生(変更) start
//@	/// 【カウンタ指定ラッチ処理する】
//@	if ((*(frame + D3) == DEF_CNTRSV_WH)			/// 電力量
//@	 || (*(frame + D3) == DEF_CNTRSV_VARH))			/// 無効電力量
	 
	/// 【カウンタ指定ラッチ処理する】
	if ((*(frame + D3) == DEF_CNTRSV_WH)			/// 電力量
	 || (*(frame + D3) == DEF_CNTRSV_VARH)			/// 無効電力量
	 || ((*(frame + D3) == DEF_CNTRSV_REGWH) && (check_master_format_mdu() == ON)))		/// 電力量(回生)
//@[B001] 2015-02-12 壬生(変更) end
	{
		//// 【エラー無の時】 
		if (error == ENUM_NOERR)
		{
			/////	データ初期化 
			chg_data_init();
			///// 【電力量の値が一緒だった時】
			if (*(frame + D3) == DEF_CNTRSV_WH)
			{
				////// データ変換 
				chg_data.ldat = com_chg_bnet_from_uart8(meter.mdu_max.latch_wh);
			}
//@[B001] 2015-02-12 壬生(追加) start
			///// 【電力量(回生)の値が一緒だった時】
			else if (*(frame + D3) == DEF_CNTRSV_REGWH)
			{
				////// データ変換 
				chg_data.ldat = com_chg_bnet_from_uart8(meter.mdu_max.ext.val.latch_regwh);
			}
//@[B001] 2015-02-12 壬生(追加) end
			///// 【無効電力量の値が一緒だった時】
			else
			{
				////// データ変換 
				chg_data.ldat = com_chg_bnet_from_uart8(meter.mdu_max.latch_varh);
			}
			/////	正常リプライデータセット
			CommonOkReplySet();									/////	正常リプライ共通セット 
			normal_proc_data.bnet_tx[BC] = BNET_BC_5;			/////	BC=5
			normal_proc_data.bnet_tx[D3] = chg_data.cdat[2];	/////	データＨ
			normal_proc_data.bnet_tx[D4] = chg_data.cdat[1];	/////	データＭ
			normal_proc_data.bnet_tx[D5] = chg_data.cdat[0];	/////	データＬ
			lret = PROC_BNET_SET;
		}
		//// 【エラー有】 
		else
		{
			/////	内部伝送異常エラーをセットする
			lret = make_reply_err(REPLY_ERR_HW);		/////	エラーリプライフレーム作成 
		}
	}
	///【その他】
	else
	{
		////	チャンネル範囲外エラーをセットする
		lret = make_reply_err(REPLY_ERR_CHNO);			/////	エラーリプライフレーム作成 
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: カウンタセット処理										
   ﾓｼﾞｭｰﾙ番号	: 1.1.2.1.15												
   機能 		: カウンタセットフレーム受信時の処理を行う					
   呼出			: int	count_set(uchar *frame)								
   引数			: *frame	受信フレームのポインタ							
   戻り値		: 処理状態													
 				 	PROC_IDLE			アイドル							
 					PROC_BNET_SET		B/NET送信フレーム格納				
   備考			: なし														
 ****************************************************************************/
int count_set(
uchar *frame					//受信フレームのポインタ
)
{
	int						lcheck;								/// ローカルデータ：チェックフラグ
	int						lret;								/// ローカルデータ：戻り値
	const BNET_CNT_SET_TBL	*ltbl;								/// ローカルデータ：カウンタモニタテーブルのポインタ

	/// B/NET受信データセット
	bnet_rx.ch = *(frame + D3);									/// チャンネル
	/// カウンタセット（チャンネル）をチェックする
	lcheck = SetCntTbleCheck((BNET_CNT_SET_TBL *)bnet_cnt_set_tbl);
	///【カウンタセットの値で以下の処理を行う】
	switch (lcheck)
	{
		////【正常】
		case OK:				
			/////	カウンタセットテーブル（処理）を実行する
			ltbl = &bnet_cnt_set_tbl[bnet_rx.index];
			lret = ltbl->proc(frame);							///// 受信フレームに対応した処理
			break;
		////【Ｈ／Ｗエラー】
		case REPLY_ERR_HW:		
			/////	時計書込みを行うため、カウンタセットテーブル（処理）を実行する。
			/////	ここで、正常リプライ又は範囲外のエラーリプライのフレーム作成を行うが、
			/////	次のＨ／Ｗエラーのリプライフレーム作成により上書きされる。
			ltbl = &bnet_cnt_set_tbl[bnet_rx.index];
			lret = ltbl->proc(frame);							///// 受信フレームに対応した処理
			///// ハードウェアエラーをセットする
			lret = make_reply_err(REPLY_ERR_HW);				///// エラーリプライフレーム作成 
			break;
		////【チャンネルエラー】
		case REPLY_ERR_CHNO:	
		////【その他】
		default:
			///// チャンネルエラーをセットする
			lret = make_reply_err(REPLY_ERR_CHNO);				///// エラーリプライフレーム作成 
			break;
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: カウンタセット（電力量）									
   ﾓｼﾞｭｰﾙ番号	: 1															
   機能 		: カウンタセット（電力量）フレーム受信時の処理を行う		
   呼出			: int cSet_whm(uchar *frame)								
   引数			: *frame	受信フレーム									
   戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
   備考			: なし														
 ****************************************************************************/
int	cSet_whm(
uchar *frame					//受信フレームのポインタ
)
{
	int		lret;				///ローカルデータ：戻り値
	ullong	ldat;				///ローカルデータ：ロングデータ

	///	データ初期化 
	chg_data_init();
	///	設定データ→ワークデータ転送 
	chg_data.cdat[2] = *(frame + D4);	/// データ上位 
	chg_data.cdat[1] = *(frame + D5);	/// データ中位 
	chg_data.cdat[0] = *(frame + D6);	/// データ下位 
	/// 倍率チェック
	/// 【CT定格値 <= 250】
	if (set_mon.etr.etr1.ict <= CT_RATIO_250A)
	{
		////【設定ロングデータ ｱﾝﾄﾞ 上位4bit(倍率)マスク が 上位4bit(倍率)マスクと同じ】
		if ((chg_data.ldat & MASK_WH_VARH_MAG) == MASK_WH_VARH_MAG)
		{
			/////【設定ロングデータ ｱﾝﾄﾞ データ部マスク が 上位4bit(倍率)マスク以下】
			if ((chg_data.ldat & MASK_WH_VARH_DATA) <= WH_VARH_DATA_MAX)
			{
				ldat = com_chg_uart_from_bnet1(chg_data.ldat & MASK_WH_VARH_DATA);
				set_req_buff.mdu.mdu2.wh_data = ldat;
				set_req_buff.mdu.set_chg[SET_MDU_REQ_MDU2] |= SET_MDU2_WH_DATA;
				set_req_buff.mdu_req = REQ_ARI;
				////// 正常リプライ作成
				lret = make_reply_ok();	//////	正常リプライフレーム作成 
			}
			/////【その他】
			else
			{
				//////	設定範囲外エラーをセットする
				lret = make_reply_err(REPLY_ERR_SET);		//////	エラーリプライフレーム作成 
			}
		}
		////【その他】
		else
		{
			/////	設定範囲外エラーをセットする
			lret = make_reply_err(REPLY_ERR_SET);			/////	エラーリプライフレーム作成 
		}
	}
	///【CT定格値 ≧ 400】
	else
	{
		////【設定ロングデータ ｱﾝﾄﾞ 上位4bit(倍率)マスク が ０】
		if ((chg_data.ldat & MASK_WH_VARH_MAG) == 0)
		{
			/////【設定ロングデータ ｱﾝﾄﾞ データ部マスク が 最大値以下】
			if ((chg_data.ldat & MASK_WH_VARH_DATA) <= WH_VARH_DATA_MAX)
			{
				ldat = com_chg_uart_from_bnet1(chg_data.ldat & MASK_WH_VARH_DATA);
				set_req_buff.mdu.mdu2.wh_data = ldat;
				set_req_buff.mdu.set_chg[SET_MDU_REQ_MDU2] |= SET_MDU2_WH_DATA;
				set_req_buff.mdu_req = REQ_ARI;
				////// 正常リプライ作成
				lret = make_reply_ok();	//////	正常リプライフレーム作成 
			}
			/////【その他】
			else
			{
				//////	設定範囲外エラーをセットする
				lret = make_reply_err(REPLY_ERR_SET);		//////	エラーリプライフレーム作成 
			}
		}
		////【その他】
		else
		{
			/////	設定範囲外エラーをセットする
			lret = make_reply_err(REPLY_ERR_SET);			/////	エラーリプライフレーム作成 
		}
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: カウンタセット（無効電力量）								
   ﾓｼﾞｭｰﾙ番号	: 2															
   機能 		: カウンタセット（無効電力量）フレーム受信時の処理を行う	
   呼出			: int cSet_varh(uchar *frame)								
   引数			: *frame	受信フレーム									
   戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
   備考			: なし														
 ****************************************************************************/
int	cSet_varh(
uchar *frame					//受信フレームのポインタ
)
{
	int		lret;				///ローカルデータ：戻り値
	ullong	ldat;				///ローカルデータ：ロングデータ

	///	データ初期化 
	chg_data_init();
	///	設定データ→ワークデータ転送 
	chg_data.cdat[2] = *(frame + D4);	/// データ上位 
	chg_data.cdat[1] = *(frame + D5);	/// データ中位 
	chg_data.cdat[0] = *(frame + D6);	/// データ下位 
	/// 倍率チェック
	///【CT定格値 <= 250】
	if (set_mon.etr.etr1.ict <= CT_RATIO_250A)
	{
		////【設定ロングデータ ｱﾝﾄﾞ 上位4bit(倍率)マスク が 上位4bit(倍率)マスクと同じ】
		if ((chg_data.ldat & MASK_WH_VARH_MAG) == MASK_WH_VARH_MAG)
		{
			/////【設定ロングデータ ｱﾝﾄﾞ データ部マスク が 上位4bit(倍率)マスク以下】
			if ((chg_data.ldat & MASK_WH_VARH_DATA) <= WH_VARH_DATA_MAX)
			{
				ldat = com_chg_uart_from_bnet1(chg_data.ldat & MASK_WH_VARH_DATA);
				set_req_buff.mdu.mdu2.varh_data = ldat;
				set_req_buff.mdu.set_chg[SET_MDU_REQ_MDU2] |= SET_MDU2_VARH_DATA;
				set_req_buff.mdu_req = REQ_ARI;
				////// 正常リプライ作成
				lret = make_reply_ok();	//////	正常リプライフレーム作成 
			}
			/////【その他】
			else
			{
				//////	設定範囲外エラーをセットする
				lret = make_reply_err(REPLY_ERR_SET);		//////	エラーリプライフレーム作成 
			}
		}
		////【その他】
		else
		{
			/////	設定範囲外エラーをセットする
			lret = make_reply_err(REPLY_ERR_SET);			/////	エラーリプライフレーム作成 
		}
	}
	///【CT定格値 ≧ 400】
	else
	{
		////【設定ロングデータ ｱﾝﾄﾞ 上位4bit(倍率)マスク が 0】
		if ((chg_data.ldat & MASK_WH_VARH_MAG) == 0)
		{
			/////【設定ロングデータ ｱﾝﾄﾞ データ部マスク が 最大値以下】
			if ((chg_data.ldat & MASK_WH_VARH_DATA) <= WH_VARH_DATA_MAX)
			{
				ldat = com_chg_uart_from_bnet1(chg_data.ldat & MASK_WH_VARH_DATA);
				set_req_buff.mdu.mdu2.varh_data = ldat;
				set_req_buff.mdu.set_chg[SET_MDU_REQ_MDU2] |= SET_MDU2_VARH_DATA;
				set_req_buff.mdu_req = REQ_ARI;
				////// 正常リプライ作成
				lret = make_reply_ok();	//////	正常リプライフレーム作成 
			}
			/////【その他】
			else
			{
				//////	設定範囲外エラーをセットする
				lret = make_reply_err(REPLY_ERR_SET);		//////	エラーリプライフレーム作成 
			}
		}
		////【その他】
		else
		{
			/////	設定範囲外エラーをセットする
			lret = make_reply_err(REPLY_ERR_SET);			/////	エラーリプライフレーム作成 
		}
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: カウンタセット（日付）									
   ﾓｼﾞｭｰﾙ番号	: 3															
   機能 		: カウンタセット（日付）フレーム受信時の処理を行う			
   呼出			: int cSet_date(uchar *frame)								
   引数			: *frame	受信フレーム									
   戻り値		: 処理状態													
					PROC_BNET_SET		B/NET送信フレーム格納				
   備考			: なし														
 ****************************************************************************/
int	cSet_date(
uchar *frame					//受信フレームのポインタ
)
{
	int		lret;				///ローカルデータ：戻り値
	uchar	ltimed[3];			///ローカルデータ：設定変更用配列

	/// 設定変更セット 
	ltimed[0] = *(frame + D4);			// 年
	ltimed[1] = *(frame + D5);			// 月
	ltimed[2] = *(frame + D6);			// 日
	lret = chk_datetime(ltimed);
	///【戻り値が1の時】
	if (lret == (uchar)OK)
	{
			//// 正常リプライ作成
			lret = make_reply_ok();	////	正常リプライフレーム作成 
			////【日付要求が無し かつ 時間要求が無し】
			if ((timed_set.date_req == REQ_NASHI) && (timed_set.time_req == REQ_NASHI))
			{
				LIB_com_tim_write_1ms(TIM_1MS_RTC_READ_CYC, RTC_CYC_TIMEOUT);			///// 500msセット
			}
			timed_set.timed_buff[0] = ltimed[0];		//// 年
			timed_set.timed_buff[1] = ltimed[1];		//// 月
			timed_set.timed_buff[2] = ltimed[2];		//// 日
			timed_set.date_req = REQ_ARI;				//// 日付変更要求あり
	}
	///【その他】
	else
	{
		////	設定範囲外エラーをセットする
		lret = make_reply_err(REPLY_ERR_SET);	//	エラーリプライフレーム作成 
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: カウンタセット（時間）									
   ﾓｼﾞｭｰﾙ番号	: 4															
   機能 		: カウンタセット（時間）フレーム受信時の処理を行う			
   呼出			: int cSet_time(uchar *frame)								
   引数			: *frame	受信フレーム									
   戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
   備考			: なし														
 ****************************************************************************/
int	cSet_time(
uchar *frame					//受信フレームのポインタ
)
{
	int		lret;				///ローカルデータ：戻り値
	uchar	ltimed[3];			///ローカルデータ：設定変更用配列

	/// 設定変更セット 
	ltimed[0] = *(frame + D4);			/// 時
	ltimed[1] = *(frame + D5);			/// 分
	ltimed[2] = *(frame + D6);			/// 秒
	lret = chk_time(ltimed);
	///【戻り値が1の時】	
	if (lret == (uchar)OK)
	{
			//// 正常リプライ作成
			lret = make_reply_ok();	////	正常リプライフレーム作成 
			////【日付要求が無し かつ 時間要求が無し】
			if ((timed_set.date_req == REQ_NASHI) && (timed_set.time_req == REQ_NASHI))
			{
				LIB_com_tim_write_1ms(TIM_1MS_RTC_READ_CYC, RTC_CYC_TIMEOUT);			///// 500msセット
			}
			timed_set.timed_buff[3] = ltimed[0];		//// 年
			timed_set.timed_buff[4] = ltimed[1];		//// 月
			timed_set.timed_buff[5] = ltimed[2];		//// 日
			timed_set.time_req = REQ_ARI;				//// 時刻変更要求あり
	}
	///【その他】
	else
	{
		////	設定範囲外エラーをセットする
		lret = make_reply_err(REPLY_ERR_SET);	//	エラーリプライフレーム作成 
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 全チャンネルモニタ										
   ﾓｼﾞｭｰﾙ番号	: 1.1.2.1.16												
   機能 		: アナログ出力フレーム受信時と同じようにアナログデータ出力の処理を行う
   呼出			: int allchan_mon(uchar *frame)								
   引数			: *frame	受信フレーム									
   戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
   備考			: なし														
 ****************************************************************************/
int	allchan_mon(
uchar *frame					//受信フレームのポインタ
)
{
	int						lcheck;									/// ローカルデータ：チェックフラグ
	int						lret;									/// ローカルデータ：戻り値
	const BNET_CHECK_TBL	*ltbl;									/// ローカルデータ：B/NETセットテーブルのポインタ
	schar					lloop;									/// ローカルデータ：ループ

	lret = PROC_BNET_SET;
	///Loop 1 start
	for (lloop = 3; lloop >= 0;--lloop)
	{
		//// B/NET受信データセット
		bnet_rx.ch = gmonitorallch[lloop];								//// チャンネル
		////	アナログモニタテーブル（チャンネル）をチェックする
		lcheck = AnalogTbleCheck((BNET_CHECK_TBL *)bnet_mon_check_tbl,(uchar)OFF);		//// B/NET電文解析（ｱﾅﾛｸﾞ）ﾃｰﾌﾞﾙのﾁｪｯｸ 
		///【アナログモニタテーブルの値で以下の処理を行う】
		switch (lcheck)
		{
			/////【正常(MDU)】
			case ENUM_MDU:			
				//////	アナログモニタテーブル（処理）を実行する
				ltbl = &bnet_mon_check_tbl[bnet_rx.index];
				lret = ltbl->proc_a(frame, ltbl->des_a, (schar)INDEX_NON/*-1固定*/);	////// 受信フレームに対応した処理
				//////【D3,D4のデータをD5～D10へ転記】
				if (lloop > 0)
				{
					normal_proc_data.bnet_tx[D3 + (lloop << 1)] = normal_proc_data.bnet_tx[D3];	///////	データ上位
					normal_proc_data.bnet_tx[D4 + (lloop << 1)] = normal_proc_data.bnet_tx[D4];	///////	データ下位
				}
				//////【FOR文継続確認(念のため)】
				if (lret != PROC_BNET_SET)
				{
					lloop = (schar)(-1);								/////// FOR文強制終了
				}
				break;
			/////【正常(MDU以外)】
			case ENUM_NONMDU:		
				//////	アナログモニタテーブル（処理）を実行する
				ltbl = &bnet_mon_check_tbl[bnet_rx.index];
				ltbl = (BNET_CHECK_TBL *)&bnet_mon_check_tbl[bnet_rx.index];
				lret = ltbl->proc_b(frame, ltbl->des_b, (schar)INDEX_NON/*-1固定*/);	////// 受信フレームに対応した処理
				//////【D3,D4のデータをD5～D10へ転記】
				if (lloop > 0)
				{
					normal_proc_data.bnet_tx[D3 + (lloop << 1)] = normal_proc_data.bnet_tx[D3];	///////	データ上位
					normal_proc_data.bnet_tx[D4 + (lloop << 1)] = normal_proc_data.bnet_tx[D4];	///////	データ下位
				}
				//////【FOR文継続確認(念のため)】
				if (lret != PROC_BNET_SET)
				{
					lloop = (schar)(-1);								/////// FOR文強制終了
				}
				break;
			/////【Ｈ／Ｗエラー】
			case REPLY_ERR_HW:		
				//////	ハードウェアエラーをセットする
				lret = make_reply_err(REPLY_ERR_HW);					////// エラーリプライフレーム作成 
				//////return(lret)
				return (lret);
			/////【チャンネルエラー】
			case REPLY_ERR_CHNO:	
			/////【その他】
			default:
				//////	チャンネルエラーをセットする
				lret = make_reply_err(REPLY_ERR_CHNO);					////// エラーリプライフレーム作成 
				//////return(lret)
				return (lret);
		}
	///Loop 1 end
	}
	/// 【FOR文強制終了確認(念のため)】
	if (lret == PROC_BNET_SET)
	{
		normal_proc_data.bnet_tx[BC] = BNET_BC_10;						////	BC=10
	}
	///【その他】
	else
	{
		////	チャンネルエラーをセットする
		lret = make_reply_err(REPLY_ERR_CHNO);							//// エラーリプライフレーム作成 
	}
	///return(lret)
	return	(lret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: カウンタ指定ラッチ&クリア処理								
   ﾓｼﾞｭｰﾙ番号	: 1.1.2.1.17												
   機能 		: カウンタ指定ラッチ&クリアフレーム受信時の処理を行う		
   呼出			: int	latch_clr_cnt(uchar *frame)							
   引数			: *frame	受信フレームのポインタ							
   戻り値		: 処理状態													
 				 	PROC_IDLE			アイドル							
 					PROC_BNET_SET		B/NET送信フレーム格納				
   備考			: なし														
 ****************************************************************************/
int	latch_clr_cnt(
uchar *frame					//受信フレームのポインタ
)
{
	int		lret;				///	ローカルデータ：戻り値

//@[B001] 2015-02-10 壬生(変更) start
//@	/// 【カウンタ指定ラッチ処理する】
//@	if ((*(frame + D3) == DEF_CNTRSV_WH)		/// 電力量
//@	 || (*(frame + D3) == DEF_CNTRSV_VARH))		/// 無効電力量
		
	/// 【カウンタ指定ラッチ処理する】
	if ((*(frame + D3) == DEF_CNTRSV_WH)		/// 電力量
	 || (*(frame + D3) == DEF_CNTRSV_VARH)		/// 無効電力量
	 || ((*(frame + D3) == DEF_CNTRSV_REGWH) && (check_master_format_mdu() == ON)))		/// 電力量(回生)
//@[B001] 2015-02-10 壬生(変更) end
	{
		//// 【エラー無の時】 
		if (error == ENUM_NOERR)
		{
			/////【電力量の値が一緒だった時】
			if (*(frame + D3) == DEF_CNTRSV_WH)
			{
				set_req_buff.mdu.mdu2.latch |= 0x0002;
			}
//@[B001] 2015-02-12 壬生(追加) start
			/////【電力量(回生)の値が一緒だった時】
			else if (*(frame + D3) == DEF_CNTRSV_REGWH)
			{
				set_req_buff.mdu.mdu2.latch |= 0x0020;
			}
//@[B001] 2015-02-12 壬生(追加) end
			/////【無効電力量の値が一緒だった時】
			else
			{
				set_req_buff.mdu.mdu2.latch |= 0x0008;
			}
			set_req_buff.mdu.set_chg[SET_MDU_REQ_MDU2] |= SET_MDU2_LATCH;
			set_req_buff.mdu_req = REQ_ARI;
			///// 正常リプライ作成
			lret = make_reply_ok();	/////	正常リプライフレーム作成 
		}
		//// 【エラー有】 
		else
		{
			/////	内部伝送異常エラーをセットする
			lret = make_reply_err(REPLY_ERR_HW);		/////	エラーリプライフレーム作成 
		}
	}
	///【その他】
	else
	{
		////	チャンネル範囲外エラーをセットする
		lret = make_reply_err(REPLY_ERR_CHNO);		////	エラーリプライフレーム作成 
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 相手アドレス更新											
   ﾓｼﾞｭｰﾙ番号	: 1.1.2.2													
   機能 		: リプライ送信した相手アドレスを格納する					
   呼出			: void set_da(void)											
   引数			: なし														
   戻り値		: なし														
   備考			: 標準品から変更無し										
 ****************************************************************************/
void set_da(void)
{
	ADR_DATA	*adr_data;	/// ローカルデータ：アドレスデータのポインタ

	///【1Fエラーリプライフラグがセットされている場合】
	if (tx_err_1f == ON)
	{
		adr_data = &da_adr;
		adr_data->adr[adr_data->num] = bnet_rx.sa;
		adr_data->num++;
	}
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 16ビット変化通報データ作成								
   ﾓｼﾞｭｰﾙ番号	: 1.1.3														
   機能 		: 16ビット変化通報バッファを作成する						
   呼出			: void makechg16data(void)									
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void	makechg16data(void)
{
	///【１６ビット変化通報用データが 30(32-2)以上の時】
	if (gchg16.data.num >= (DEF_CHG16_BUF_DATA - (ushort)2))
	{
		gchg16.trip_flg |= (ushort)sysinf.trip_flg;
	}
	///【その他】
	else
	{
		gchg16.trip_flg |= (ushort)sysinf.trip_flg;
		/// 16ビット変化通報今回値作成 
		makechg16nowdata();
		// 16ビット変化通報監視処理 
		makechg16buffdata();
		gchg16.trip_flg = OFF;
	}
	sysinf.trip_flg = OFF;
	///return
	return;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 16ビット変化通報今回値作成								
   ﾓｼﾞｭｰﾙ番号	: 1.1.3.1													
   機能 		: 今回値を作成する											
   呼出			: void makechg16nowdata(void)								
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void	makechg16nowdata(void)
{
	ushort			lsup;					/// ローカルデータ：対応機種 

	lsup = chg_support_make();
	/// 今回値クリア 
	/// 【MDU以外で自己保持以外はクリア】
	if ((((lsup & DEF_NOTMDU) != 0x0000)
	  && (sysinf.alarm_type_in == (uchar)0))
	  || ((lsup & DEF_MDU) != 0x0000))
	{
		gchg16.chg16now  = (ushort)0x0000;
		gchg16.accinfnow = (ushort)0x0000;
	}
	/// 事故のビットは警報保持方式(自動リセット/自己保持)に
	/// 関わらず、毎回最新状態をセットするため、一旦リセットする
	gchg16.chg16now &= DEF_ALLOFF_TRIP;
	gchg16.accinfnow = (ushort)0x0000;      /// 事故情報のみのビットのため、全クリアでOK
	/// 自己保持反映処理
	makechg16nowdatasub1();
	/// MDU以外は以下0にする 
	///  b0 AX（ON/OFF状態）
	///  b1 AL（遮断状態）
	///  b8 電流デマンド上下限警報 
	///【対応機種がMDU以外】
	if ((lsup & DEF_NOTMDU) != 0x0000)
	{
		gchg16.chg16now &= 0xfefc;	////0000000100000011b:0103hの反転FEFChで反転 
	}
	/// 事故発生有無反映処理
	makechg16nowdatasub2();
	/// 警報消去指示反映処理
	makechg16nowdatasub3();
	/// 警報リセット反映処理
	makechg16nowdatasub4();
	/// 事故リセット反映処理
	makechg16nowdatasub5();
	///return
	return;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 自己保持反映処理											
   ﾓｼﾞｭｰﾙ番号	: 1.1.3.1.1													
   機能 		: 自己保持ならば警報を反映する。							
   呼出			: void makechg16nowdata(void)								
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void	makechg16nowdatasub1(void)
{
	/// b0  AX（ON/OFF状態）情報作成 
	gchg16.chg16now |= DEF_ALARMINF3_MSK(ALARM_AX);
	/// b1  AL（遮断状態）情報作成 
	gchg16.chg16now |= DEF_ALARMINF3_MSK(ALARM_AL);
	/// b2  PAL1（プレアラーム１）情報作成 
	gchg16.chg16now |= DEF_ALARMINF1_RSFT(ALARM_PAL1,2);
	/// b3  EPAL（漏電プレアラーム）情報作成 
	gchg16.chg16now |= DEF_ALARMINF1_RSFT(ALARM_EPAL,5);
	/// b4  ECA（漏電アラーム）情報作成 
	gchg16.chg16now |= DEF_ALARMINF1_RSFT(ALARM_ECA,5);
	/// b15  PAL2（プレアラーム２）情報作成 
	gchg16.chg16now |= DEF_ALARMINF1_LSFT(ALARM_PAL2,10);
	/// b10 電流デマンドアラーム情報作成 
	gchg16.chg16now |= DEF_ALARMINF1_RSFT(ALARM_I_DEMAND,1);
	/// b11 電流不平衡アラーム情報作成 
	gchg16.chg16now |= DEF_ALARMINF1_RSFT(ALARM_I_NOT_BALANCE,1);
	/// b12 OVER(過電流警報)
	gchg16.chg16now &= 0xefff;
	gchg16.chg16now |= DEF_ALARMINF1_LSFT(ALARM_OVER,5);
	/// b13 電流欠相アラーム情報作成 
	gchg16.chg16now |= DEF_ALARMINF1_MSK(ALARM_I_CUT);
	///return
	return;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 事故発生有無反映処理										
   ﾓｼﾞｭｰﾙ番号	: 1.1.3.1.2													
   機能 		: 事故発生状態を反映する。									
   呼出			: void makechg16nowdatasub2(void)							
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void	makechg16nowdatasub2(void)
{
	/// 【事故情報有の場合のみ実施】
	if (trip_inf.trip_on_off == ON)
	{
		//// 【b5 EAL（漏電遮断）】
		if (trip_inf.fault == FACT_ER)
		{
			gchg16.chg16now  |= DEF_TRIPINF_EAL;
			gchg16.accinfnow |= DEF_TRIPINF_EAL;
		}
		//// 【b6 LTD（過電流遮断）】
		else if (trip_inf.fault == FACT_LTD)
		{
			gchg16.chg16now  |= DEF_TRIPINF_LTD;
			gchg16.accinfnow |= DEF_TRIPINF_LTD;
		}
		//// 【b7 STD/INST（短絡遮断）】
		else if ((trip_inf.fault == FACT_STD) || (trip_inf.fault == FACT_INST))
		{
			gchg16.chg16now  |= DEF_TRIPINF_STD_INST;
			gchg16.accinfnow |= DEF_TRIPINF_STD_INST;
		}
		//// 【b14 欠相トリップ】
		else if (trip_inf.fault == FACT_OPPH)
		{
			gchg16.chg16now  |= DEF_TRIPINF_OPPH;
			gchg16.accinfnow |= DEF_TRIPINF_OPPH;
		}
		////【その他】
		else
		{
			;
		}
	}
	///return
	return;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 警報消去指示反映処理										
   ﾓｼﾞｭｰﾙ番号	: 1.1.3.1.3													
   機能 		: 警報消去要求を反映する。									
   呼出			: void makechg16nowdatasub3(void)							
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void	makechg16nowdatasub3(void)
{
	uchar	lflg;				///ローカルデータ：フラグ

	/// 警報をリセットする
	lflg = sysinf.alres_req;
	sysinf.alres_req = (uchar)OFF;
	///【フラグが1の時】
	if (lflg == ON)
	{
		///・AX（ON/OFF状態）
		///・AL（遮断状態）
		///・PAL1（プレアラーム１）
		///・EPAL（漏電プレアラーム）
		///・ECA（漏電アラーム）
		///・EAL（漏電遮断）
		///・LTD（過電流遮断）
		///・STD/INST（短絡遮断）
		///・電流デマンド上下限警報
		///・PAL2（プレアラーム２）
		///・電流デマンドアラーム
		///・電流不平衡アラーム
		///・OVER（過電流警報）
		///・電流欠相アラーム
		///・欠相トリップ
		gchg16.chg16now &= DEF_ALLOFF;
		alarm_inf.alarm1 &= DEF_ALLOFF_ALARM_DATA1;
		alarm_inf.alarm3 &= DEF_ALLOFF_ALARM_DATA3;
		memset(&trip_inf,0x00,sizeof(TRIP_INF));
	}
	///return
	return;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 警報リセット反映処理										
   ﾓｼﾞｭｰﾙ番号	: 1.1.3.1.4													
   機能 		: １６ビットセット/リセットの警報リセット実行を反映する。	
   呼出			: void makechg16nowdatasub4(void)							
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void	makechg16nowdatasub4(void)
{
	ushort	lflg;			///ローカルデータ：フラグ

	/// MDU以外の判定は16ビットセット/リセットのフラグ格納時に行っているので
	/// ここではしない
	lflg = gchg16.setreset & DEF_16SETRESET_ALARM;
	gchg16.setreset &= ~DEF_16SETRESET_ALARM;
	///【フラグが0以外】
	if (lflg != 0x0000)
	{
		gchg16.chg16now &= DEF_ALLOFF_ALARM;
		alarm_inf.alarm1 &= DEF_ALLOFF_ALARM_DATA1;
		alarm_inf.alarm3 &= DEF_ALLOFF_ALARM_DATA3;
	}
	///return
	return;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 事故リセット反映処理										
   ﾓｼﾞｭｰﾙ番号	: 1.1.3.1.5													
   機能 		: １６ビットセット/リセットの事故リセット実行を反映する。	
   呼出			: void makechg16nowdatasub5(void)							
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void	makechg16nowdatasub5(void)
{
	ushort	lflg;			///ローカルデータ：フラグ

	/// MDU以外の判定は16ビットセット/リセットのフラグ格納時に行っているので
	/// ここではしない
	lflg = gchg16.setreset & DEF_16SETRESET_TRIP;
	gchg16.setreset &= ~DEF_16SETRESET_TRIP;
	///【フラグが0以外】
	if (lflg != 0x0000)
	{
		gchg16.chg16now  &= DEF_ALLOFF_TRIP;
		gchg16.accinfnow &= DEF_ALLOFF_TRIP;
		memset(&trip_inf,0x00,sizeof(TRIP_INF));
	}
	///return
	return;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 16ビット変化通報監視処理									
   ﾓｼﾞｭｰﾙ番号	: 1.1.3.2													
   機能 		: 16ビット変化通報バッファを作成する。						
   呼出			: void makechg16buffdata(void)								
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void	makechg16buffdata(void)
{
	ushort	ldt01[2],ldt10[2],ldt;		///ローカルデータ：ビット変化検出,ビット変化検出,変化通報
	uchar	lloop,lflg;					///ローカルデータ：ループ,フラグ

	///【システム情報(内部通信情報)が0かつ通報先アドレスデータが0以上】
	if ((sysinf.intcom_err == OFF) && (notice_adr.num > 0))
	{
		ldt01[0] = (ushort)0x0000;
		ldt01[1] = (ushort)0x0000;
		ldt10[0] = (ushort)0x0000;
		ldt10[1] = (ushort)0x0000;
		/// 事故発生情報変化検出処理
		makechg16buffdatasub1(&ldt01[0],&ldt10[0]);
		/// 16ビット0→1変化検出処理
		ldt01[1] = makechg16buffdatasub2();
		/// 16ビット1→0変化検出処理
		ldt10[1] = makechg16buffdatasub3();
		/// 1→0変化通報作成
		ldt = (ldt10[0] | ldt10[1]);
		///【変化通報が0以外の時】
		if (ldt != 0x0000)
		{
			gchg16.data.data[gchg16.data.write].data = ldt;
			gchg16.data.data[gchg16.data.write].kind = ENUM_16CHG_10;
			gchg16.data.data[gchg16.data.write].flg  = DEF_REPORT_ADR1_END;
			lflg = (uchar)0x02;
			////Loop 1 start
			for (lloop = (uchar)1;lloop < notice_adr.num;++lloop,lflg <<= 1)
			{
				gchg16.data.data[gchg16.data.write].flg |= lflg;
			////Loop 1 end
			}
			++gchg16.data.num;
			++gchg16.data.write;
			/////【１６ビット変化報告ライトデータが３２以上】
			if (gchg16.data.write >= DEF_CHG16_BUF_DATA)
			{
				gchg16.data.write = 0;
			}
		}
		/// 0→1変化通報作成
		ldt = (ldt01[0] | ldt01[1]);
		///【変化報告が0以外の時】
		if (ldt != 0x0000)
		{
			gchg16.data.data[gchg16.data.write].data = ldt;
			gchg16.data.data[gchg16.data.write].kind = ENUM_16CHG_01;
			gchg16.data.data[gchg16.data.write].flg  = DEF_REPORT_ADR1_END;
			lflg = (uchar)0x02;
			////Loop 2 start
			for (lloop = (uchar)1;lloop < notice_adr.num;++lloop,lflg <<= 1)
			{
				gchg16.data.data[gchg16.data.write].flg |= lflg;
			////Loop 2 end
			}
			++gchg16.data.num;
			++gchg16.data.write;
			/////【１６ビット変化報告ライトデータが３２以上】
			if (gchg16.data.write >= DEF_CHG16_BUF_DATA)
			{
				gchg16.data.write = 0;
			}
		}
	}
	/// 前回値更新
	gchg16.accinfaft = gchg16.accinfnow;
	gchg16.chg16bef  = gchg16.chg16now;
	///return
	return;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 事故発生情報変化検出処理									
   ﾓｼﾞｭｰﾙ番号	: 1.1.3.2.1													
   機能 		: 事故発生情報で前回、今回と連続発生した事故を検出する。	
   呼出			: void makechg16buffdatasub1(ushort *ldt01,ushort *ldt10)	
   引数			: 0→1変化通報値、1→0変化通報値							
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void	makechg16buffdatasub1(
ushort *ldt01,					//0→1変化通報値
ushort *ldt10					//1→0変化通報値
)
{
	/// 【今回値と前回値が同じなら、同一事故が連続発生（事故情報は複数原因発生することはない）】
	if ((gchg16.accinfaft == gchg16.accinfnow) && (gchg16.trip_flg == (ushort)ON))
	{
		*ldt01 = (gchg16.accinfnow & gchg16.msk01);
		*ldt10 = (gchg16.accinfnow & gchg16.msk10);
	}
	///return
	return;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 16ビット0→1変化検出処理									
   ﾓｼﾞｭｰﾙ番号	: 1.1.3.2.2													
   機能 		: 0→1変化を検出する。										
   呼出			: void makechg16buffdatasub2(void)							
   引数			: なし														
   戻り値		: 0→1変化通報値											
   備考			: なし														
 ****************************************************************************/
ushort	makechg16buffdatasub2(void)
{
	ushort	lret;						///ローカルデータ：戻り値

	/// 以下式にて変化を検出する。
	///  0→1変化状態データ=（今回値 xor 前回値 and 0→1変化マスク値） and 今回値
	lret = (gchg16.chg16bef ^ gchg16.chg16now);
	lret &= gchg16.msk01;
	lret &= gchg16.chg16now;
	/// 99hによる事故発生でない場合、0→1変化状態の事故情報関連データの変化はマスクする
	/// (99hによる事故発生で0→1変化通報を行う)
	///【事故発生有無情報ラッチデータが0の時】
	if (gchg16.trip_flg == OFF)
	{
		lret &= DEF_ALLOFF_TRIP;
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 16ビット1→0変化検出処理									
   ﾓｼﾞｭｰﾙ番号	: 1.1.3.2.3													
   機能 		: 1→0変化を検出する。										
   呼出			: void makechg16buffdatasub3(void)							
   引数			: なし														
   戻り値		: 1→0変化通報値											
   備考			: なし														
 ****************************************************************************/
ushort	makechg16buffdatasub3(void)
{
	ushort	lret;					///ローカルデータ：戻り値

	/// 以下式にて変化を検出する。
	///  1→0変化状態データ=（今回値 xor 前回値 and 0→1変化マスク値） and 今回値
	lret = (gchg16.chg16bef ^ gchg16.chg16now);
	lret &= gchg16.msk10;
	lret &= (~gchg16.chg16now);
	///return(lret)
	return (lret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 上下限オーバー監視処理									
   ﾓｼﾞｭｰﾙ番号	: 1.1.4														
   機能 		: 上下限オーバー通報バッファを作成する。					
   呼出			: void makeoverupdowndata(void)								
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void	makeoverupdowndata(void)
{
	ushort	lret;					///ローカルデータ：戻り値
	uchar	lloop,lflg;				///ローカルデータ：ループ,フラグ

	///【(システム情報(内部通信情報)が0かつ通報先アドレスデータが0以上)かつ(上下限値オーバ通報用データが4未満)】
	if ((sysinf.intcom_err == OFF) && (notice_adr.num > 0) && (goverupdown.num < DEF_OVERUPDOWN_BUF_DATA))
	{
		//// 上限オーバー復帰検出処理
		lret = makeoverupdowndatasub1();
		////【戻り値が０】
		if (lret == ENUM_OVERUPDOWN_OFF)
		{
			/////下限オーバー復帰検出処理
			lret = makeoverupdowndatasub2();
			/////【戻り値が０】
			if (lret == ENUM_OVERUPDOWN_OFF)
			{
				////// 上限オーバー発生検出処理
				lret = makeoverupdowndatasub3();
				//////【戻り値が０ または 戻り値が５】
				if ((lret == ENUM_OVERUPDOWN_OFF) || (lret == ENUM_OVERUPDOWN_NOCHG))
				{
					///////下限オーバー発生検出処理
					lret = makeoverupdowndatasub4();
				}
			}
		}
		////何らかの変化があったとき
		 ////【戻り値が０以外 または 戻り値が５以外】
		if ((lret != ENUM_OVERUPDOWN_OFF) && (lret != ENUM_OVERUPDOWN_NOCHG))
		{
			///// 【通報マスク時は破棄】 
			if ((overupdown_msk[lret] & set_mon.mdu.mask_alarm) != 0x0000)
			{
				goverupdown.data[goverupdown.write].rd
					= com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_I,meter.mdu.iapd_max_data);
				goverupdown.data[goverupdown.write].kind = lret;
				goverupdown.data[goverupdown.write].flg  = DEF_REPORT_ADR1_END;
				lflg = (uchar)0x02;
				//////Loop 1 start
				for (lloop = (uchar)1;lloop < notice_adr.num;++lloop,lflg <<= 1)
				{
					goverupdown.data[goverupdown.write].flg |= lflg;
				//////Loop 1 end
				}
				++goverupdown.num;
				++goverupdown.write;
				//////【上下限値オーバ通報用ライトデータが４以上】
				if (goverupdown.write >= DEF_OVERUPDOWN_BUF_DATA)
				{
					goverupdown.write = 0;
				}
			}
			///// 前回値更新
			goverupdown.befdata = overupdown_bef_data[lret];
		}
	}
	///return
	return;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 上限オーバー復帰検出処理									
   ﾓｼﾞｭｰﾙ番号	: 1.1.4.1													
   機能 		: 上限オーバー復帰を検出する。								
   呼出			: ushort	makeoverupdowndatasub1(void)					
   引数			: なし														
   戻り値		: 0_オーバー発生無 5_復帰なし 1_復帰あり					
   備考			: なし														
 ****************************************************************************/
ushort	makeoverupdowndatasub1(void)
{
	ushort	lret;					///ローカルデータ：戻り値

	lret = ENUM_OVERUPDOWN_OFF;
	///【(上下限値オーバ通報用データ前回値＆電流デマンド上限警報)が0の時】
	if ((goverupdown.befdata & ALARM_IDM_UPPER) != (ushort)0x0000)
	{
		////【アラーム３ ｱﾝﾄﾞ 電流デマンド上限警報 が０の時】
		if ((alarm_inf.alarm3 & ALARM_IDM_UPPER) == (ushort)0x0000)
		{
			lret = ENUM_OVERUPDOWN_RESUP;
		}
		////【その他】
		else
		{
			lret = ENUM_OVERUPDOWN_NOCHG;
		}
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 下限オーバー復帰検出処理									
   ﾓｼﾞｭｰﾙ番号	: 1.1.4.2													
   機能 		: 下限オーバー復帰を検出する。								
   呼出			: ushort	makeoverupdowndatasub2(void)					
   引数			: なし														
   戻り値		: 0_オーバー発生無 5_復帰なし 2_復帰あり					
   備考			: なし														
 ****************************************************************************/
ushort	makeoverupdowndatasub2(void)
{
	ushort	lret;					///ローカルデータ：戻り値

	lret = ENUM_OVERUPDOWN_OFF;
	///【(上下限値オーバ通報用データ前回値＆電流デマンド下限警報)が0の時】
	if ((goverupdown.befdata & ALARM_IDM_LOWER) != (ushort)0x0000)
	{
		////【アラーム３ ｱﾝﾄﾞ 電流デマンド下限警報 が０の時】
		if ((alarm_inf.alarm3 & ALARM_IDM_LOWER) == (ushort)0x0000)
		{
			lret = ENUM_OVERUPDOWN_RESDOWN;
		}
		////【その他】
		else
		{
			lret = ENUM_OVERUPDOWN_NOCHG;
		}
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 上限オーバー発生検出処理									
   ﾓｼﾞｭｰﾙ番号	: 1.1.4.3													
   機能 		: 上限オーバー発生を検出する。								
   呼出			: ushort	makeoverupdowndatasub3(void)					
   引数			: なし														
   戻り値		: 0_オーバー復旧無 5_発生なし 3_発生あり					
   備考			: なし														
 ****************************************************************************/
ushort	makeoverupdowndatasub3(void)
{
	ushort	lret;					///ローカルデータ：戻り値

	lret = ENUM_OVERUPDOWN_OFF;
	///【(上下限値オーバ通報用データ前回値＆電流デマンド上限警報)が0の時】
	if ((goverupdown.befdata & ALARM_IDM_UPPER) == (ushort)0x0000)
	{
		////【アラーム３ ｱﾝﾄﾞ 電流デマンド上限警報 が０の時】
		if ((alarm_inf.alarm3 & ALARM_IDM_UPPER) != (ushort)0x0000)
		{
			lret = ENUM_OVERUPDOWN_OBUP;
		}
		////【その他】
		else
		{
			lret = ENUM_OVERUPDOWN_NOCHG;
		}
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 下限オーバー発生検出処理									
   ﾓｼﾞｭｰﾙ番号	: 1.1.4.4													
   機能 		: 下限オーバー発生を検出する。								
   呼出			: ushort	makeoverupdowndatasub4(void)					
   引数			: なし														
   戻り値		: 0_オーバー復旧無 5_発生なし 4_発生あり					
   備考			: なし														
 ****************************************************************************/
ushort	makeoverupdowndatasub4(void)
{
	ushort	lret;					///ローカルデータ：戻り値

	lret = ENUM_OVERUPDOWN_OFF;
	///【(上下限値オーバ通報用データ前回値＆電流デマンド下限警報)が0の時】
	if ((goverupdown.befdata & ALARM_IDM_LOWER) == (ushort)0x0000)
	{
		////【アラーム３ ｱﾝﾄﾞ 電流デマンド下限警報 が０の時】
		if ((alarm_inf.alarm3 & ALARM_IDM_LOWER) != (ushort)0x0000)
		{
			lret = ENUM_OVERUPDOWN_OBDOWN;
		}
		////【その他】
		else
		{
			lret = ENUM_OVERUPDOWN_NOCHG;
		}
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 16ビット1→0変化通報処理									
   ﾓｼﾞｭｰﾙ番号	: 1.1.5														
   機能 		: 16ビット1→0変化通報を行う。								
   呼出			: ushort	chg16_1_0(void)									
   引数			: なし														
   戻り値		: PROC_NOP			処理なし								
 					PROC_BNET_SET		B/NET送信フレーム格納				
   備考			: なし														
 ****************************************************************************/
ushort	chg16_1_0(void)
{
	uchar	lloopout,lcnt;			///ローカルデータ：ループ脱出,カウント
	ushort	lret,lflg;				///ローカルデータ：戻り値,フラグ

	lret = PROC_NOP;
	///【通報先アドレスデータが0より大きい】
	if (notice_adr.num > 0)
	{
		lloopout = OFF;
		////Loop 1 start
		while (lloopout == OFF)
		{
			/////【16ビットデータが0超過 かつ 16ビットデータ種別が2】
			if ((gchg16.data.num > 0)
			 && (gchg16.data.data[gchg16.data.read].kind == ENUM_16CHG_10))
			{
				lflg = DEF_REPORT_ADR1_END;
				//////Loop 2 start
				for (lcnt = 0; lcnt < ADR_DATA_MAX; lflg <<= 1,++lcnt)
				{
					///////【16ビットデータ送信結果がフラグと同じ】
					if ((gchg16.data.data[gchg16.data.read].flg & lflg) != 0x0000)
					{
						normal_proc_data.bnet_tx[PR ] = BNET_PR_LEV3;
						normal_proc_data.bnet_tx[SA ] = BasicStat.adr;
						normal_proc_data.bnet_tx[DA ] = notice_adr.adr[lcnt];
						normal_proc_data.bnet_tx[CC ] = BNET_CC_ORDER;
						normal_proc_data.bnet_tx[BC ] = BNET_BC_4;
						normal_proc_data.bnet_tx[D1 ] = 0xff;
						normal_proc_data.bnet_tx[CMD] = BNET_CMD_SET_CHG_16BIT_1_0;
						chg_data.idat[0] = gchg16.data.data[gchg16.data.read].data;
						normal_proc_data.bnet_tx[D3 ] = chg_data.cdat[1];	////////	データ上位
						normal_proc_data.bnet_tx[D4 ] = chg_data.cdat[0];	////////	データ下位
						gchg16.data.data[gchg16.data.read].flg &= ~lflg;

						////////【このデータが全てのアドレスに送信した場合、リードポインタを進める】
						if (gchg16.data.data[gchg16.data.read].flg == 0x0000)
						{
							--gchg16.data.num;
							++gchg16.data.read;
							/////////【16ビットリードデータが32以上】
							if (gchg16.data.read >= DEF_CHG16_BUF_DATA)
							{
								gchg16.data.read = 0;
							}
						}
						//////【B/NET接続有無設定値が接続無】
						if (set_mon.mdu.bnet == BNET_CONNECT_NON)
						{
							lret = PROC_NOP;
							
							//////////	通常処理データ（処理状態）←アイドル
							normal_proc_data.stat = PROC_IDLE;
						}
						//////【その他】
						else
						{
							lret = PROC_BNET_SET;
							/////////	通常処理データ（処理状態）←B/NET送信フレーム格納
							normal_proc_data.stat = PROC_BNET_SET;
						}
						lloopout = ON;
						break;
					}
				//////Loop 2 end
				}
				//////【通報先アドレス減により、全てのアドレスに送信されていた場合、リードポインタを進める】
				if (lloopout == OFF)
				{
					gchg16.data.data[gchg16.data.read].flg = 0x0000;	///////強制クリア
					--gchg16.data.num;
					++gchg16.data.read;
					///////【16ビットリードデータが32以上】
					if (gchg16.data.read >= DEF_CHG16_BUF_DATA)
					{
						gchg16.data.read = 0;
					}
				}
			}
			/////【その他】
			else
			{
				lloopout = ON;
			}
		////Loop 1 end
		}
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 16ビット0→1変化通報処理									
   ﾓｼﾞｭｰﾙ番号	: 1.1.6														
   機能 		: 16ビット0→1変化通報を行う。								
   呼出			: ushort	chg16_0_1(void)									
   引数			: なし														
   戻り値		: PROC_NOP			処理なし								
					PROC_BNET_SET		B/NET送信フレーム格納				
   備考			: なし														
 ****************************************************************************/
ushort	chg16_0_1(void)
{
	uchar	lloopout,lcnt;			///ローカルデータ：ループ脱出,カウント
	ushort	lret,lflg;				///ローカルデータ：戻り値,フラグ

	lret = PROC_NOP;
	///【通報先アドレスデータが0より大きい】
	if (notice_adr.num > 0)
	{
		lloopout = OFF;
		////Loop 1 start
		while (lloopout == OFF)
		{
			/////【16ビットデータが0超過 かつ 16ビットデータ種別が1】
			if ((gchg16.data.num > 0)
			 && (gchg16.data.data[gchg16.data.read].kind == ENUM_16CHG_01))
			{
				lflg = DEF_REPORT_ADR1_END;
				//////Loop 2 start
				for (lcnt = 0; lcnt < ADR_DATA_MAX; lflg <<= 1,++lcnt)
				{
					///////【16ビットデータ送信結果がフラグと同じ】
					if ((gchg16.data.data[gchg16.data.read].flg & lflg) != 0x0000)
					{
						normal_proc_data.bnet_tx[PR ] = BNET_PR_LEV3;
						normal_proc_data.bnet_tx[SA ] = BasicStat.adr;
						normal_proc_data.bnet_tx[DA ] = notice_adr.adr[lcnt];
						normal_proc_data.bnet_tx[CC ] = BNET_CC_ORDER;
						normal_proc_data.bnet_tx[BC ] = BNET_BC_4;
						normal_proc_data.bnet_tx[D1 ] = 0xff;
						normal_proc_data.bnet_tx[CMD] = BNET_CMD_SET_CHG_16BIT_0_1;
						chg_data.idat[0] = gchg16.data.data[gchg16.data.read].data;
						normal_proc_data.bnet_tx[D3 ] = chg_data.cdat[1];	////////	データ上位
						normal_proc_data.bnet_tx[D4 ] = chg_data.cdat[0];	////////	データ下位
						gchg16.data.data[gchg16.data.read].flg &= ~lflg;

						////////【このデータが全てのアドレスに送信した場合、リードポインタを進める】
						if (gchg16.data.data[gchg16.data.read].flg == 0x0000)
						{
							--gchg16.data.num;
							++gchg16.data.read;
							/////////【16ビットリードデータが32以上】
							if (gchg16.data.read >= DEF_CHG16_BUF_DATA)
							{
								gchg16.data.read = 0;
							}
						}
						////////【B/NET接続有無設定値が接続無】
						if (set_mon.mdu.bnet == BNET_CONNECT_NON)
						{
							lret = PROC_NOP;
							
							/////////	通常処理データ（処理状態）←アイドル
							normal_proc_data.stat = PROC_IDLE;
						}
						////////【その他】
						else
						{
							lret = PROC_BNET_SET;
							/////////	通常処理データ（処理状態）←B/NET送信フレーム格納
							normal_proc_data.stat = PROC_BNET_SET;
						}
						lloopout = ON;
						break;
					}
					//////Loop 2 end
				}
				//////【通報先アドレス減により、全てのアドレスに送信されていた場合、リードポインタを進める】
				if (lloopout == OFF)
				{
					gchg16.data.data[gchg16.data.read].flg = 0x0000;	//強制クリア
					--gchg16.data.num;
					++gchg16.data.read;
					///////【16ビットリードデータが32以上】
					if (gchg16.data.read >= DEF_CHG16_BUF_DATA)
					{
						gchg16.data.read = 0;
					}
				}
			}
			/////【その他】
			else
			{
				lloopout = ON;
			}
		////Loop 1 end
		}
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 上限設定処理												
   ﾓｼﾞｭｰﾙ番号	: 1.1.7														
   機能 		: 上限設定受信時の処理を行う。								
   呼出			: int 	set_overupdata(uchar *frame)						
   引数			: *frame	受信フレームのポインタ							
   戻り値		: 処理状態													
 				 	PROC_IDLE			アイドル							
 					PROC_BNET_SET		B/NET送信フレーム格納				
   備考			: なし														
 ****************************************************************************/
int set_overupdata(
uchar *frame					//受信フレームのポインタ
)
{
	int		lret;				///ローカルデータ：戻り値
	ushort	lflg;				///ローカルデータ：フラグ

	///【受信フレーム+7のポインタが、上下限値関連のチャンネル以外の時】
	if (*(frame + D3) != DEF_UPDOWN_CH)
	{
		//// チャンネルエラーをセットする
		lret = make_reply_err(REPLY_ERR_CHNO);		//// エラーリプライフレーム作成 
		////return(lret)
		return (lret);
	}
	//	データ初期化 
	chg_data_init();
	//	設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(frame + D4);	// データ上位 
	chg_data.cdat[0] = *(frame + D5);	// データ下位 
	// 乗率反映 
	lflg = chg_data.idat[0] & 0x4000;
	chg_data.idat[0] &= 0x3fff;
	///【フラグが0以外】
	if (lflg != 0x0000)
	{
		chg_data.ldat *= (ulong)10;
	}
	///【設定変更セット】 
	if (chg_data.ldat <= overupdown_data[set_mon.etr.etr1.ict])
	{
		////【型変換ロングデータが電流デマンド下限警報設定値以上】
		if (chg_data.ldat >= set_mon.mdu.al_low_idm)
		{
			set_req_buff.mdu.set_chg[SET_MDU_REQ_MDU1] |= SET_MDU1_AL_HI_IDM;
			set_req_buff.mdu.mdu1.al_hi_idm = (ushort)chg_data.ldat;		//	ここの時点で32000以下なのでushortにキャスティングしても問題なし
			set_req_buff.mdu_req = REQ_ARI;
			// リプライフレームをセットする
			CommonOkReplySet();						//	正常リプライ共通セット 
			normal_proc_data.bnet_tx[BC] = BNET_BC_2;
			lret = PROC_BNET_SET;
		}
		////【その他】
		else
		{
			//	クロス異常エラーをセットする
			lret = make_reply_err(REPLY_ERR_CROSS);	//	エラーリプライフレーム作成 
		}
	}
	///【その他】
	else
	{
		//	設定範囲外エラーをセットする
		lret = make_reply_err(REPLY_ERR_SET);		//	エラーリプライフレーム作成 
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 下限設定処理												
   ﾓｼﾞｭｰﾙ番号	: 1.1.8														
   機能 		: 下限設定受信時の処理を行う。								
   呼出			: int 	set_overdowndata(uchar *frame)						
   引数			: *frame	受信フレームのポインタ							
   戻り値		: 処理状態													
 				 	PROC_IDLE			アイドル							
 					PROC_BNET_SET		B/NET送信フレーム格納				
   備考			: なし														
 ****************************************************************************/
int set_overdowndata(
uchar *frame					//受信フレームのポインタ
)
{
	int		lret;				///ローカルデータ：戻り値
	ushort	lflg;				///ローカルデータ：フラグ

	///【受信フレーム+7のポインタが、上下限値関連のチャンネル以外の時】
	if (*(frame + D3) != DEF_UPDOWN_CH)
	{
		//// チャンネルエラーをセットする
		lret = make_reply_err(REPLY_ERR_CHNO);		//// エラーリプライフレーム作成 
		////return(lret)
		return (lret);
	}
	///	データ初期化 
	chg_data_init();
	///	設定データ→ワークデータ転送 
	chg_data.cdat[1] = *(frame + D4);	/// データ上位 
	chg_data.cdat[0] = *(frame + D5);	/// データ下位 
	/// 乗率反映 
	lflg = chg_data.idat[0] & 0x4000;
	chg_data.idat[0] &= 0x3fff;
	///【フラグが0以外】
	if (lflg != 0x0000)
	{
		chg_data.ldat *= (ushort)10;
	}
	///【設定変更セット】
	if (chg_data.ldat <= overupdown_data[set_mon.etr.etr1.ict])
	{
		////【型変換ロングデータが電流デマンド上限警報設定値以上】	
		if (chg_data.ldat <= set_mon.mdu.al_hi_idm)
		{
			set_req_buff.mdu.set_chg[SET_MDU_REQ_MDU1] |= SET_MDU1_AL_LOW_IDM;
			set_req_buff.mdu.mdu1.al_low_idm = (ushort)chg_data.ldat;	/////	ここの時点で32000以下なのでushortにキャスティングしても問題なし
			set_req_buff.mdu_req = REQ_ARI;
			///// リプライフレームをセットする
			CommonOkReplySet();						/////	正常リプライ共通セット 
			normal_proc_data.bnet_tx[BC] = BNET_BC_2;
			lret = PROC_BNET_SET;
		}
		////【その他】
		else
		{
			/////	クロス異常エラーをセットする
			lret = make_reply_err(REPLY_ERR_CROSS);	/////	エラーリプライフレーム作成 
		}
	}
	///【その他】
	else
	{
		////	設定範囲外エラーをセットする
		lret = make_reply_err(REPLY_ERR_SET);		////	エラーリプライフレーム作成 
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 上限値モニター処理										
   ﾓｼﾞｭｰﾙ番号	: 1.1.9														
   機能 		: 上限値モニター受信時の処理を行う。						
   呼出			: int 	mon_overupdata(uchar *frame)						
   引数			: *frame	受信フレームのポインタ							
   戻り値		: 処理状態													
 				 	PROC_IDLE			アイドル							
 					PROC_BNET_SET		B/NET送信フレーム格納				
   備考			: なし														
 ****************************************************************************/
int mon_overupdata(
uchar *frame					//受信フレームのポインタ
)
{
	uchar	lflg;				///ローカルデータ：フラグ
	int		lret;				///ローカルデータ：戻り値

	///【受信フレーム+7のポインタが、上下限値関連のチャンネル以外の時】
	if (*(frame + D3) == DEF_UPDOWN_CH)
	{
		//// モニタデータ設定
		chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_I,set_mon.mdu.al_hi_idm);
		normal_proc_data.bnet_tx[D3] = chg_data.cdat[1];	////	データ上位
		normal_proc_data.bnet_tx[D4] = chg_data.cdat[0];	////	データ下位
		//// ヒステリシス設定
		lflg = (uchar)0x00;
		//// 上限値警報・下限値警報マスクのオーバー通報マスク、復帰通報マスクは
		//// 双方0又は双方1なので、オーバー通報マスクの値をリプライの
		//// オーバー/復帰通報マスクに設定する。
		lflg |= (uchar)(set_mon.mdu.mask_alarm & MASK_OVER_UPLIMIT);				//// 上限値オーバー/復帰通報マスク
		lflg |= (uchar)((set_mon.mdu.mask_alarm & MASK_OVER_DOWNLIMIT) >> 1);		//// 下限値オーバー/復帰通報マスク
		lflg |= (uchar)((alarm_inf.alarm3 & ALARM_IDM_UPPER) >> 6);
		lflg |= (uchar)((alarm_inf.alarm3 & ALARM_IDM_LOWER) >> 6);
		normal_proc_data.bnet_tx[D5] = lflg;
		//// リプライフレームをセットする
		CommonOkReplySet();						////	正常リプライ共通セット 
		normal_proc_data.bnet_tx[BC] = BNET_BC_5;
		lret = PROC_BNET_SET;
	}
	///【その他】
	else
	{
		//// チャンネルエラーをセットする
		lret = make_reply_err(REPLY_ERR_CHNO);		//// エラーリプライフレーム作成 
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 下限値モニター処理										
   ﾓｼﾞｭｰﾙ番号	: 1.1.10													
   機能 		: 下限値モニター受信時の処理を行う。						
   呼出			: int 	mon_overdowndata(uchar *frame)						
   引数			: *frame	受信フレームのポインタ							
   戻り値		: 処理状態													
 				 	PROC_IDLE			アイドル							
 					PROC_BNET_SET		B/NET送信フレーム格納				
   備考			: なし														
 ****************************************************************************/
int mon_overdowndata(
uchar *frame					//受信フレームのポインタ
)
{
	uchar	lflg;				///ローカルデータ：フラグ
	int		lret;				///ローカルデータ：戻り値

	///【受信フレーム+7のポインタが、上下限値関連のチャンネル以外の時】
	if (*(frame + D3) == DEF_UPDOWN_CH)
	{
		//// モニタデータ設定
		chg_data.idat[0] = com_chg_bnet_from_uart1(DEF_ANAMON_MDU_ROUND,DEF_ANAMON_MDU_THRSHRD_I,set_mon.mdu.al_low_idm);
		normal_proc_data.bnet_tx[D3] = chg_data.cdat[1];	////	データ上位
		normal_proc_data.bnet_tx[D4] = chg_data.cdat[0];	////	データ下位
		//// ヒステリシス設定
		lflg = (uchar)0x00;
		//// 上限値警報・下限値警報マスクのオーバー通報マスク、復帰通報マスクは
		//// 双方0又は双方1なので、オーバー通報マスクの値をリプライの
		//// オーバー/復帰通報マスクに設定する。
		lflg |= (uchar)(set_mon.mdu.mask_alarm & MASK_OVER_UPLIMIT);				//// 上限値オーバー/復帰通報マスク
		lflg |= (uchar)((set_mon.mdu.mask_alarm & MASK_OVER_DOWNLIMIT) >> 1);		//// 下限値オーバー/復帰通報マスク
		lflg |= (uchar)((alarm_inf.alarm3 & ALARM_IDM_UPPER) >> 6);
		lflg |= (uchar)((alarm_inf.alarm3 & ALARM_IDM_LOWER) >> 6);
		normal_proc_data.bnet_tx[D5] = lflg;
		//// リプライフレームをセットする
		CommonOkReplySet();						////	正常リプライ共通セット 
		normal_proc_data.bnet_tx[BC] = BNET_BC_5;
		lret = PROC_BNET_SET;
	}
	///【その他】
	else
	{
		//// チャンネルエラーをセットする
		lret = make_reply_err(REPLY_ERR_CHNO);		//// エラーリプライフレーム作成 
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 上限値通報マスク処理										
   ﾓｼﾞｭｰﾙ番号	: 1.1.11													
   機能 		: 上限値通報マスク受信時の処理を行う。						
   呼出			: int 	set_overupdata_msk(uchar *frame)					
   引数			: *frame	受信フレームのポインタ							
   戻り値		: 処理状態													
 				 	PROC_IDLE			アイドル							
 					PROC_BNET_SET		B/NET送信フレーム格納				
   備考			: なし														
 ****************************************************************************/
int set_overupdata_msk(
uchar *frame					//受信フレームのポインタ
)
{
	uchar	lret,lflg,lerr;		///ローカルデータ：戻り値,フラグ,エラー

	///【受信フレーム+7のポインタが、上下限値関連のチャンネル以外の時】
	if (*(frame + D3) == DEF_UPDOWN_CH)
	{
		lflg = (*(frame + D4) & DEF_OVERUPDOWN_MSK);
		lerr = (*(frame + D4) & ~DEF_OVERUPDOWN_MSK);
		////【lflgが0または上下限通報マスクと同値の時】
		if ((lflg == (uchar)0x00) || (lflg == DEF_OVERUPDOWN_MSK))
		{
			goverupdown.mskup = lflg;			///// 上限値警報マスク値をセット
			sysinf.mskup_chg = ON;				///// 上限値警報マスク変更要求フラグをセット
			
			///// 設定変更要求バッファに上限値警報・下限値警報マスクの設定変更を設定
			set_req_buff.mdu.set_chg[SET_MDU_REQ_MDU1] |= SET_MDU1_MASK_ALARM;
			/////【上限値警報マスク変更要求フラグがOFF】
			if (sysinf.mskdown_chg == OFF)
			{
				////// 下限値通報マスクを受信していない場合は、現在の値に上限値通報マスクを設定する。
				set_req_buff.mdu.mdu1.mask_alarm = (set_mon.mdu.mask_alarm & (~MASK_OVERRETURN_UPLIMIT)) | ((ushort)goverupdown.mskup);
			}
			///【その他】
			else
			{
				////// 下限値通報マスクを受信している場合は、上限値通報マスク・下限値通報マスクの双方を設定する。
				set_req_buff.mdu.mdu1.mask_alarm = (ushort)(goverupdown.mskup | goverupdown.mskdown);
			}
			set_req_buff.mdu_req = REQ_ARI;
			/////【lerrの値が0の時】
			if (lerr == (uchar)0x00)
			{
				////// リプライフレームをセットする
				CommonOkReplySet();							//////	正常リプライ共通セット 
				normal_proc_data.bnet_tx[BC] = BNET_BC_2;
				lret = PROC_BNET_SET;
			}
			///【その他】
			else
			{
				//////	設定範囲外エラーをセットする
				lret = make_reply_err(REPLY_ERR_SET);		//////	エラーリプライフレーム作成 
			}
		}
		///【その他】
		else
		{
			/////	設定範囲外エラーをセットする
			lret = make_reply_err(REPLY_ERR_SET);		/////	エラーリプライフレーム作成 
		}
	}
	///【その他】
	else
	{
		//// チャンネルエラーをセットする
		lret = make_reply_err(REPLY_ERR_CHNO);		//// エラーリプライフレーム作成 
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 下限値通報マスク処理										
   ﾓｼﾞｭｰﾙ番号	: 1.1.12													
   機能 		: 下限値通報マスク受信時の処理を行う。						
   呼出			: int 	set_overdowndata_msk(uchar *frame)					
   引数			: *frame	受信フレームのポインタ							
   戻り値		: 処理状態													
 				 	PROC_IDLE			アイドル							
 					PROC_BNET_SET		B/NET送信フレーム格納				
   備考			: なし														
 ****************************************************************************/
int set_overdowndata_msk(
uchar *frame					//受信フレームのポインタ
)
{
	uchar	lret,lflg,lerr;		///ローカルデータ：戻り値,フラグ,エラー

	///【受信フレーム+7のポインタが、上下限値関連のチャンネル以外の時】
	if (*(frame + D3) == (uchar)DEF_UPDOWN_CH)
	{
		lflg = (*(frame + D4) & DEF_OVERUPDOWN_MSK);
		lerr = (*(frame + D4) & ~DEF_OVERUPDOWN_MSK);
		////【lflgが0または上下限通報マスクと同値の時】
		if ((lflg == (uchar)0x00) || (lflg == DEF_OVERUPDOWN_MSK))
		{
			goverupdown.mskdown = lflg << 2;	///// 下限値警報マスク値をセット
			sysinf.mskdown_chg = ON;			///// 下限値警報マスク変更要求フラグをセット
			
			///// 設定変更要求バッファに上限値警報・下限値警報マスクの設定変更を設定
			set_req_buff.mdu.set_chg[SET_MDU_REQ_MDU1] |= SET_MDU1_MASK_ALARM;
			/////【上限値警報マスク変更要求フラグがOFF】
			if (sysinf.mskup_chg == OFF)
			{
				////// 上限値通報マスクを受信していない場合は、現在の値に下限値通報マスクを設定する。
				set_req_buff.mdu.mdu1.mask_alarm = (set_mon.mdu.mask_alarm & (~MASK_OVERRETURN_DOWNLIMIT)) | ((ushort)goverupdown.mskdown);
			}
			/////【その他】
			else
			{
				////// 上限値通報マスクを受信している場合は、上限値通報マスク・下限値通報マスクの双方を設定する。
				set_req_buff.mdu.mdu1.mask_alarm = (ushort)(goverupdown.mskup | goverupdown.mskdown);
			}
			set_req_buff.mdu_req = REQ_ARI;
			/////【lerrの値が0の時】
			if (lerr == (uchar)0x00)
			{
				////// リプライフレームをセットする
				CommonOkReplySet();							//////	正常リプライ共通セット 
				normal_proc_data.bnet_tx[BC] = BNET_BC_2;
				lret = PROC_BNET_SET;
			}
			/////【その他】
			else
			{
				//////	設定範囲外エラーをセットする
				lret = make_reply_err(REPLY_ERR_SET);		//////	エラーリプライフレーム作成 
			}
		}
		////【その他】
		else
		{
			//////	設定範囲外エラーをセットする
			lret = make_reply_err(REPLY_ERR_SET);		//////	エラーリプライフレーム作成 
		}
	}
	///【その他】
	else
	{
		//// チャンネルエラーをセットする
		lret = make_reply_err(REPLY_ERR_CHNO);		//// エラーリプライフレーム作成 
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 上下限値通報処理											
   ﾓｼﾞｭｰﾙ番号	: 1.1.13													
   機能 		: 上下限値通報変化通報を行う。								
   呼出			: ushort	chgoverupdown(void)								
   引数			: なし														
   戻り値		: PROC_NOP			処理なし								
 					PROC_BNET_SET		B/NET送信フレーム格納				
   備考			: なし														
 ****************************************************************************/
ushort	chgoverupdown(void)
{
	uchar	lloopout,lcnt;			///ローカルデータ：ループ脱出,カウント
	ushort	lret,lflg;				///ローカルデータ：戻り値,フラグ

	lret = PROC_NOP;
	///【通報先アドレスデータが0より大きい】
	if (notice_adr.num > 0)
	{
		lloopout = OFF;
		////Loop 1 start
		while (lloopout == OFF)
		{
			/////【上下限値オーバデータ数が0以上】
			if (goverupdown.num > 0)
			{
				lflg = DEF_REPORT_ADR1_END;
				//////Loop 2 start
				for (lcnt = 0; lcnt < ADR_DATA_MAX; lflg <<= 1,++lcnt)
				{
					///////【上下限値オーバデータ送信結果とフラグが同じ】
					if ((goverupdown.data[goverupdown.read].flg & lflg) != 0x0000)
					{
						normal_proc_data.bnet_tx[PR ] = BNET_PR_LEV3;
						normal_proc_data.bnet_tx[SA ] = BasicStat.adr;
						normal_proc_data.bnet_tx[DA ] = notice_adr.adr[lcnt];
						normal_proc_data.bnet_tx[CC ] = BNET_CC_ORDER;
						normal_proc_data.bnet_tx[BC ] = BNET_BC_5;
						normal_proc_data.bnet_tx[D1 ] = 0xff;
						normal_proc_data.bnet_tx[CMD] = chgoverupdown_cmd[goverupdown.data[goverupdown.read].kind];
						normal_proc_data.bnet_tx[D3 ] = DEF_UPDOWN_CH;

						chg_data.idat[0] = goverupdown.data[goverupdown.read].rd;
						normal_proc_data.bnet_tx[D4 ] = chg_data.cdat[1];	////////	データ上位
						normal_proc_data.bnet_tx[D5 ] = chg_data.cdat[0];	////////	データ下位
						goverupdown.data[goverupdown.read].flg &= ~lflg;
						////////【このデータが全てのアドレスに送信した場合、リードポインタを進める】
						if (goverupdown.data[goverupdown.read].flg == 0x0000)
						{
							--goverupdown.num;
							++goverupdown.read;
							/////////【上下限値オーバリードポインタが4以上】
							if (goverupdown.read >= DEF_OVERUPDOWN_BUF_DATA)
							{
								goverupdown.read = 0;
							}
						}
						////////【B/NET接続有無設定値が接続無 または アラーム接続設定値が否】
						if ((set_mon.mdu.bnet == BNET_CONNECT_NON) || (set_mon.mdu.chk_alarm == CHK_ALARM_OFF))
						{
							lret = PROC_NOP;
							
							/////////	通常処理データ（処理状態）←アイドル
							normal_proc_data.stat = PROC_IDLE;
						}
						////////【その他】
						else
						{
							lret = PROC_BNET_SET;
							/////////	通常処理データ（処理状態）←B/NET送信フレーム格納
							normal_proc_data.stat = PROC_BNET_SET;
						}
						lloopout = ON;
						break;
					}
				//////Loop 2 end
				}
				//////【通報先アドレス減により、全てのアドレスに送信されていた場合、リードポインタを進める】
				if (lloopout == OFF)
				{
					goverupdown.data[goverupdown.read].flg = 0x0000;	///////強制クリア
					--goverupdown.num;
					++goverupdown.read;
					///////【上下限値オーバリードポインタが4以上】
					if (goverupdown.read >= DEF_OVERUPDOWN_BUF_DATA)
					{
						goverupdown.read = 0;
					}
				}
			}
			/////【その他】
			else
			{
				lloopout = ON;
			}
		////Loop 1 end
		}
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: B/NET伝送プログラム(初期化)								
   ﾓｼﾞｭｰﾙ番号	: 1.2														
   機能 		: リセットスタート時に実行され、B/NET伝送プログラムの初期化を行う
   呼出			: void ini_bnet(void)										
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void ini_bnet(void)
{
	/// PROFIBUS-DP伝送ﾕﾆｯﾄ 以外は割込み禁止とする
//@[-01] 2014-09-01 吉井(変更) start
//@	DEF_INTXIC = 0;												// INTi割込み制御ﾚｼﾞｽﾀ (ﾚﾍﾞﾙ0) 
	INT_RCVREQL_DISABLE;
//@[-01] 2014-09-01 吉井(変更) end

	// 割込み制御レジスタ初期化
//@[-01] 2014-09-01 吉井(変更) start
//@	DEF_INTXIC = BNET_INT_LEVEL;								// INTi割込み制御レジスタ 
//@	DEF_SXTIC = 0x00;											// UARTi送信割込み制御レジスタ 
//@	DEF_SXRIC = 0x00;											// UARTi受信割込み制御レジスタ 
	INT_RCVREQL_SET_EDGE;										/// RCVREQLエッジ設定
	P2IFG = 0x00;
	INT_RCVREQL_ENABLE;											/// B/NET受信要求割り込み許可
//@[-01] 2014-09-01 吉井(変更) end

	// UART1初期化
//@[-01] 2014-09-01 吉井(変更) start
//@	DEF_UXMR   = 0x01;											// UARTi送受信モードレジスタ(クロック同期､内部クロック) 
//@	DEF_UXC0   = 0x10;											// UARTi送受信制御レジスタ0(f1､立下りでデータ出力､立上りでデータ入力､LSBファースト) 
//@	DEF_UXC1   = 0x00;											// UARTi送受信制御レジスタ1(送受信禁止) 
//@	DEF_UXBRG  = DEF_UXBRG_VAL;									// UARTi転送速度レジスタ 
//@	DEF_UXSMR  = 0x00;											// UARTi特殊モードレジスタ 
//@	DEF_UXSMR2 = 0x00;											// UARTi特殊モードレジスタ2 
//@	DEF_UXSMR3 = 0x00;											// UARTi特殊モードレジスタ3 
//@	DEF_UXSMR4 = 0x00;											// UARTi特殊モードレジスタ4 
	init_usci2();
//@[-01] 2014-09-01 吉井(変更) end

	/// 伝送ASICをリセット状態とする
	bnet_asic_reset(0);

	/// モジュール間共通データを初期化する
	memset(&bufTxBuf, 0x00, sizeof(bufTxBuf));					/// 送信バッファ初期化 
	memset(&bufRxBuf, 0x00, sizeof(bufRxBuf));					/// 受信バッファ初期化 
	memset(&BnetTxProc, 0x00, sizeof(BnetTxProc));				/// B/NET送信処理データ 
	memset(&BnetRxProc, 0x00, sizeof(BnetRxProc));				/// B/NET受信処理データ 
	DblDat = 0;													/// アドレス二重定義エラーデータ 
	IntSelect = 0;												/// 割込みセレクト 
	error = ENUM_ERROR_HW;										/// エラーデータ 
	memset(&normal_proc_data, 0x00, sizeof(normal_proc_data));	/// 通常処理データ 
	memset(&notice_adr, 0x00, sizeof(notice_adr));				/// 通報先アドレスデータ 
	memset(&da_adr, 0x00, sizeof(da_adr));						/// 相手アドレスデータ 
	tx_err_1f = 0;												/// 1Fエラーリプライフラグ 
	memset(&bnet_rx, 0x00, sizeof(bnet_rx));					/// B/NET受信データ 
	chg_data.ldat = 0;											/// 型変換用データ 
	memset(&BasicStat,	0x00,	sizeof(BASIC_STAT));			/// 伝送ASIC状態(B/NET) 
	memset(&bufBnetCom,	0x00,	sizeof(BUF_BNET_COM));			/// B/NET通信バッファ 
	memset(&bufBnetRx,	0x00,	sizeof(BUF_BNET_RX));			/// B/NET受信バッファ 
	memset(&BerrorStat,	0x00,	sizeof(BERROR_STAT));			/// エラー状態(B/NET) 
	memset(&gchg16,		0x00,	sizeof(CHG16)); 				/// １６ビット変化通報用データ 
	memset(&goverupdown,0x00,	sizeof(OVERUPDOWN));			/// 上下限値オーバ通報用データ 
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
	///return
	return;
}

//@[-01] 2014-09-01 吉井(追加) start
/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: USCI2初期化処理											
   ﾓｼﾞｭｰﾙ番号	: 1.2.1														
   機能 		: USCI2初期化を行う											
   呼出			: uchar	init_usci2(void)									
   引数			: なし														
   戻り値		: なし														
   備考			: SPIモードで初期化を行う。									
 ****************************************************************************/
void	init_usci2(void)
{
//@	UCA2CTLW0  = UCSWRST;					/// **Put state machine in reset**
//@	UCA2CTLW0 |= UCMST+UCSYNC/*+UCCKPL+UCCKPH*/; 		/// 3-pin, 8-bit SPI master,LSB
//@	UCA2CTLW0 |= UCSSEL_2;                  /// SMCLK
//@	UCA2BRW = BRCLK / BAUDRATE_BNETDEV;		/// fBRCLK/x = fBitClock, x = 24.576MHz/150kbps = 163.84
//@	UCA2MCTLW = 0x0000;
//@	UCA2CTLW0 &= ~UCSWRST;					/// **Initialize USCI state machine**

	/// ソフトウェアリセットイネーブル
//@	UCA2CTL1 = 0x01;

	/// SPIモード選択(マスタ、同期)
//@	UCA2CTL0 = 0x09;

	/// SMCLOCK選択
//@	UCA2CTL1 |= 0x80;

	UCA2CTLW0 = UCCKPL + UCMST + UCSYNC + UCSSEL_2 + UCSWRST;

	/// ボーレート設定
	/// INT(N) = fBRCLK/BAUDRATE = 24.576MHz/150kbps = 163.84
	UCA2BRW = BRCLK / BAUDRATE_BNETDEV;
	UCA2MCTLW = 0x0000;

	/// ステータスレジスタクリア
	UCA2STATW &= (uchar)0x00;

	/// ソフトウェアリセットディセーブル
//@	UCA2CTL1 &= ~0x01;
	UCA2CTL1 &= (uchar)(UCSWRST^0xff);			// Clear SW reset,resume operation
	/// ステータスレジスタクリア
//@	UCA2STATW = 0x00;

	/// 送受信割込み要求フラグクリア
//@	UCA2IFG = 0x00;
//@	UCA2IFG = 0x00;

	/// 送受信割込み禁止
//@	UCA2IE = 0x00;
//@	UCA2IE = 0x00;
	UCA2IFG &= (uchar)(UCTXIFG^0xff);			// 送受信割込み要求フラグクリア
	UCA2IFG &= (uchar)(UCRXIFG^0xff);
	UCA2IE &= (uchar)(UCTXIE^0xff);				// 送受信割込み禁止
	UCA2IE &= (uchar)(UCRXIE^0xff);
	return;
}
//@[-01] 2014-09-01 吉井(追加) end

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: B/NET受信要求割込み										
   ﾓｼﾞｭｰﾙ番号	: 1.3														
   機能 		: 受信要求発生時、送信中でなければ受信体制に移行する		
   呼出			: void bnet_req_int(void)									
   引数			: なし														
   戻り値		: なし														
   備考			: 標準品からレジスタのみ変更								
 ****************************************************************************/
void bnet_req_int(void)
{
	///【B/NET送信制御データが2の時】
	if (BnetTxProc.tx_ctrl == 2)
	{
		BnetRxProc.flg_rx_req = ON;					/// 受信要求受付フラグセット 
	}
	///【その他】
	else
	{
//@[-01] 2014-09-01 吉井(変更) start
//@		DEF_INTXIC = 0x00;									/// RCVREQLの割込み禁止
//@		DEF_UXC1 = 0x00;									/// UART1送受信禁止
		INT_RCVREQL_DISABLE;								/// RCVREQLの割込み禁止
//@[-01] 2014-09-01 吉井(変更) end
		BnetRxProc.rx_byte = 0;								/// 受信バイト数クリア
		BnetRxProc.flg_rx_trsh = OFF;						/// 受け捨てフラグクリア
		IntSelect = 2;										/// 割込みセレクタを受信モードにする
		BnetRxProc.rx_ctrl = 1;								/// 受信制御データ←受信中
//@[-01] 2014-09-01 吉井(変更) start
//@		DEF_SXRIC = BNET_INT_LEVEL;							/// UART1受信割込み許可
//@		DEF_UXTB = 0x00;									/// UART1送信バッファレジスタに00Hを書込む
//@		DEF_UXC1 = 0x05;									/// UART1送受信許可
		INT_BNET_RX_ENABLE;									/// B/NET受信割込み許可
//@[A001] 2014-12-25 吉井(変更) start
//@		BNET_TX_BUF = 0x00;									/// UART1送信バッファレジスタに00Hを書込む→受信クロック生成
		set_bnet_txdata( 0x00 );							/// UART1送信バッファレジスタに00Hを書込む→受信クロック生成
//@[A001] 2014-12-25 吉井(変更) end
		BnetRxProc.flg_rx_req = OFF;						/// 受信要求受付フラグクリア
//@[-01] 2014-09-01 吉井(変更) start
//@		DEF_INTXIC =BNET_INT_LEVEL;							/// RCVREQLの割込み許可
		INT_RCVREQL_ENABLE;									/// RCVREQLの割込み許可
//@[-01] 2014-09-01 吉井(変更) end
	}
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: B/NET送受信割込み											
   ﾓｼﾞｭｰﾙ番号	: 1.4														
   機能 		: 割込み発生時、現在の処理状態を確認し、受信又は送信の制御処理へ処理を振り分ける
   呼出			: void bnet_trx_int(void)									
   引数			: なし														
   戻り値		: なし														
   備考			: 標準品からレジスタのみ変更								
 ****************************************************************************/
void bnet_trx_int(void)
{
	uchar	rdr_d;			// 受信データ

//@[-01] 2014-09-01 吉井(変更) start
//@	rdr_d = DEF_UXRBL;		/* 受信データを読込む */
	rdr_d = BNET_RX_BUF;	/// 受信データを読込む
//@[-01] 2014-09-01 吉井(変更) end
	/// 割込みセレクトチェック（送信or受信？）
	///【割込みセレクトが2以外の時】
	if (IntSelect != 2)
	{
		//// 受信モードではない 
		bnet_data_transfer(rdr_d);		/* ＜B/NETデータ送信＞ */
	}
	///【その他】
	else
	{
		//// 受信モード 
//@[-01] 2014-09-01 吉井(変更) start
//@		if (DEF_RCVREQL == HIGH)
		if (chk_rcvreq() == REQ_NASHI)
//@[-01] 2014-09-01 吉井(変更) end
		{
			/* RCVREQL = H の時 */
			BnetRxProc.rx_ctrl = 0;						///// 受信制御データクリア
//@[-01] 2014-09-01 吉井(変更) start
//@			DEF_SXRIC = 0x00;							///// UART1受信割込み禁止
//@			DEF_UXC1 = 0x00;							// UART1送受信禁止
			INT_BNET_RX_DISABLE;						///// B/NET受信割込み禁止
//@[-01] 2014-09-01 吉井(変更) end
		}
		else
		{
			//// RCVREQL = L の時 
			//// 受信モードチェック 
			////【B/NET受信処理データ受信モードが0以外(ステータス受信)の時 】
			if (BnetRxProc.rx_mode != 0)
			{
				bnet_status_receive(rdr_d);	/* ＜B/NETステータス受信＞ */
			}
			////【その他】
			else
			{
				bnet_data_receive(rdr_d);	/* ＜B/NETデータ受信＞ */
			}
		}
	}
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: B/NETデータ送信											
   ﾓｼﾞｭｰﾙ番号	: 1.4.1														
   機能 		: B/NETデータ送信の制御を行う								
   呼出			: void bnet_data_transfer(uchar rdr_d)						
   引数			: rdr_d	受信データ											
   戻り値		: なし														
   備考			: 標準品からレジスタのみ変更								
 ****************************************************************************/
void bnet_data_transfer(
uchar rdr_d					//受信データ
)
{
	///【B/NET受信処理データ受信モードが0(送信モード解除時)の時 】
	if (BnetTxProc.sts_tx_mode == 0)
	{
		////ステータス送信モードではない 
		bnet_denbun_data_transfer(rdr_d);	//// ＜電文データ送信＞ 
	}
	///【その他】
	else
	{
//@[-01] 2014-09-01 吉井(変更) start
//@		DEF_SXRIC = 0x00;							// UART1受信割込み禁止
//@		DEF_UXC1 = 0x00;							// UART1送受信禁止
		INT_BNET_RX_DISABLE;						//// B/NET受信割込み禁止
//@[-01] 2014-09-01 吉井(変更) end
		IntSelect = 0;								//// 割込みセレクタ = 0 
		BnetTxProc.sts_tx_mode = 0;					//// ステータス送信モード解除 
		BnetRxProc.rx_ctrl = 0;						//// 受信制御データ破棄 
	}
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: B/NET電文データ送信										
   ﾓｼﾞｭｰﾙ番号	: 1.4.1.1													
   機能 		: 1バイト送信する											
   呼出			: void bnet_denbun_data_transfer(uchar rdr_d)				
   引数			: rdr_d	受信データ											
   戻り値		: なし														
   備考			: 標準品からレジスタ、タイマカウンタのみ変更				
 ****************************************************************************/
void bnet_denbun_data_transfer(
uchar rdr_d					//受信データ
)
{
//@	uint	s;			/// ローカルデータ：ウェイト用 

	/// 【伝送ASICの状態を確認】 
	if (bufTxBuf.tp == 1)
	{
		//// 【受信データによって分岐】 
		switch (rdr_d)
		{
			/////【00hなら送信続行】
			case 0x00:			
				break;
			/////【FFhなら異常】
			case 0xFF:				
//@[-01] 2014-09-01 吉井(変更) start
//@				DEF_SXRIC = 0x00;							// UART1受信割込み禁止
//@				DEF_UXC1 = 0x00;							// UART1送受信禁止
//@				DEF_INTXIC = 0x00;							// B/NET受信要求割込み禁止
				INT_BNET_RX_DISABLE;						// B/NET受信割込み禁止
				INT_RCVREQL_DISABLE;						/// B/NET受信要求割込み禁止
//@[-01] 2014-09-01 吉井(変更) end
				IntSelect = 0;								////// 割込みセレクタをクリア 
				BasicStat.resetReq = ON;					////// リセット要求フラグセット 
				//////return
				return;
			/////【00h,FFh以外なら受信要求あり】
			default:				
				BnetRxProc.rx_byte = 0;				////// 受信バイト数クリア 
				BnetRxProc.flg_rx_trsh = OFF;		////// 受け捨てフラグクリア 
				BnetRxProc.flg_rx_req = OFF;		////// 受信要求受付フラグクリア 
				IntSelect = 2;						////// 割込みセレクタを受信モードにする
				BnetRxProc.rx_ctrl = 1;				////// 受信制御データを受診中にする 
				BnetTxProc.tx_ctrl = 4;				////// 送信制御データを待機にする 
				//////【PRがC3h？】 
				if (rdr_d == 0xC3)
				{
					bnet_status_receive(rdr_d);	/////// B/NETステータス受信処理 */
				}
				//////【その他】
				else
				{
					bnet_data_receive(rdr_d);	/////// B/NETデータ受信処理 */
				}
				//////return
				return;
		}
	}
	///【その他】
	else
	{
		////【受信データチェック】 
		if (rdr_d != 0x00)
		{
//@[-01] 2014-09-01 吉井(変更) start
//@			DEF_SXRIC = 0x00;											// UART1受信割込み禁止
//@			DEF_UXC1 = 0x00;											// UART1送受信禁止
			INT_BNET_RX_DISABLE;										///// B/NET受信割込み禁止
//@[-01] 2014-09-01 吉井(変更) end
			IntSelect = 0;												///// 割込みセレクタをクリア 
			BnetTxProc.tx_ctrl = 3;										///// 送信制御データをステータス待ちにする 
//@[-01] 2014-10-30 荒木(変更) start
//			com_tim.tim_1ms[TIM_1MS_BNET_TXD_TRN] = BNET_STATUS_TIME;	///// B/NETタイマ500msセット 
			///// B/NETタイマ500msセット
			LIB_com_tim_write_1ms(TIM_1MS_BNET_TXD_TRN, BNET_STATUS_TIME);	///// ＜汎用タイマライト＞
//@[-01] 2014-10-30 荒木(変更) end
			/////return
			return;
		}
	}
	/// 【22バイト送信済み？】
	if (bufTxBuf.tp >= BNET_LEN_MAX)
	{
//@[-01] 2014-09-01 吉井(変更) start
//@		DEF_SXRIC = 0x00;						// UART1受信割込み禁止
//@		DEF_UXC1 = 0x00;						// UART1送受信禁止
		INT_BNET_RX_DISABLE;											//// B/NET受信割込み禁止
//@[-01] 2014-09-01 吉井(変更) end
		IntSelect = 0;													//// 割込みセレクタをクリア 
		BnetTxProc.tx_ctrl = 3;											//// 送信制御データを待機にする 
//@[-01] 2014-10-30 荒木(変更) start
//		com_tim.tim_1ms[TIM_1MS_BNET_TXD_TRN] = BNET_STATUS_TIME;		//// B/NETタイマ500msセット 
		//// B/NETタイマ500msセット
		LIB_com_tim_write_1ms(TIM_1MS_BNET_TXD_TRN, BNET_STATUS_TIME);	//// ＜汎用タイマライト＞
//@[-01] 2014-10-30 荒木(変更) end
//@[-01] 2014-09-10 吉井(変更) start
//@		////Loop 1 start
//@		for (s = 0; s < WAIT_200; s++)									//// 200usウェイト 
//@		{
//@		////Loop 1 end
//@		}
		SWTIMER_x10US(20);
//@[-01] 2014-09-10 吉井(変更) end
	}
	///【その他】
	else
	{
//@[-01] 2014-09-01 吉井(変更) start
//@		DEF_UXTB = bufTxBuf.buf[bufTxBuf.tp];	// UART1送信バッファレジスタに書込む
//@[A001] 2014-12-25 吉井(変更) start
//@		BNET_TX_BUF = bufTxBuf.buf[bufTxBuf.tp];		//// UART1送信バッファレジスタに書込む
		set_bnet_txdata( bufTxBuf.buf[bufTxBuf.tp] );	//// UART1送信バッファレジスタに書込む
//@[A001] 2014-12-25 吉井(変更) end
//@[-01] 2014-09-01 吉井(変更) end
		bufTxBuf.tp++;									//// 送信バッファ送信ポインタ＋１ 
	}
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 伝送ASICリセット											
   ﾓｼﾞｭｰﾙ番号	: A.1														
   機能 		: 伝送ＡＳＩＣにリセットを行う								
   呼出			: void bnet_asic_reset(int x)								
   引数			: x   0_ASICﾘｾｯﾄ(復帰なし)	1_ASICﾘｾｯﾄ(復帰あり)			
   戻り値		: なし														
   備考			: 標準品からタイマカウンタのみ変更							
 ****************************************************************************/
void bnet_asic_reset(
int x					//0:ASICﾘｾｯﾄ(復帰なし)	1:ASICﾘｾｯﾄ(復帰あり)
)
{
//@[-01] 2014-09-01 吉井(変更) start
//@	uint	t;		///ローカルデータ：ウェイトループ用
//@
//@	p1_6 = LOW;		/* 伝送ASICリセット(P16←0) */
//@	///20us間ウェイト（タイマ関連）
//@	///Loop 1 start 
//@	for (t=0; t < WAIT_20; t++)
//@	{
//@	///Loop 1 end
//@	}
	BNET_RESET_ON;		/// 伝送ASICリセット
	SWTIMER_x10US(2);	/// 20us間ウェイト
//@[-01] 2014-09-01 吉井(変更) end
	///【ASICリセット(復帰あり)】
	if (x == 1)
	{
//@[-01] 2014-09-01 吉井(変更) start
//@		p1_6 = HIGH;							/* 伝送ASICリセット(P16←1) */
		BNET_RESET_OFF;							//// 伝送ASICリセット
//@[-01] 2014-09-01 吉井(変更) end
		BasicStat.status = ASIC_START_WAIT;		//// 伝送ASIC状態←起動待ち 
//@[-01] 2014-10-30 荒木(変更) start
//		com_tim.tim_1ms[TIM_1MS_BNET_ADD_WAIT] = BNET_SA_WAIT;	//// 自己アドレス受信待ち用タイマセット
		//// 自己アドレス受信待ち用タイマセット
		LIB_com_tim_write_1ms(TIM_1MS_BNET_ADD_WAIT, BNET_SA_WAIT);		//// ＜汎用タイマライト＞
//@[-01] 2014-10-30 荒木(変更) end
	}
	///【その他】
	else
	{
		BasicStat.status = ASIC_RESET;			//// 伝送ASIC状態←リセット中 
	}
	BasicStat.resetReq = OFF;				/// 伝送ASICリセット要求←要求なし 
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: B/NETＦＣＣ計算処理										
   ﾓｼﾞｭｰﾙ番号	: A.2														
   機能 		: 送信電文のＦＣＣを計算する								
   呼出			: void bnet_fcc_calculation(void)							
   引数			: なし														
   戻り値		: なし														
   備考			: 標準品から変更なし										
 ****************************************************************************/
void bnet_fcc_calculation(void)
{
	uchar	fcc;		///ローカルデータ：FCC計算用
	int		i,j;		///ローカルデータ：ループ用 

	j = bufTxBuf.buf[BC] + 5;		/// jに電文長BC+5をセット 
	fcc = 0;
	///Loop 1 start
	for (i = 0; i < j; i++)
	{
		fcc += bufTxBuf.buf[i];		//// FCCに加算 
	///Loop 1 end
	}
	///Loop 2 start
	for (i = j; i < 21; i++)
	{
		bufTxBuf.buf[i] = 0x00;		//// 空き領域に00hをセット 
	///Loop 2 end
	}
	bufTxBuf.buf[FCC] = (uchar)(~fcc + 1);	 ///送信バッファのFCCの領域に算出したFCCの２の補数の値を書込む 
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: B/NETステータス受信処理									
   ﾓｼﾞｭｰﾙ番号	: A.3														
   機能 		: 送信完了後のステータス電文の受信を行う（１バイトずつ）	
   呼出			: void bnet_status_receive(uchar rdr_d)						
   引数			: rdr_d	受信データ											
   戻り値		: なし														
   備考			: 標準品から変更なし										
 ****************************************************************************/
void bnet_status_receive(
uchar rdr_d					//受信データ
)
{
	///【受信バイト数により分岐】
	switch (BnetRxProc.rx_byte)
	{
		////【バイト数が0】
		case 0:
			BnetRxProc.rx_mode = 1;			//// 受信モード←ステータス受信 
			BnetRxProc.rx_byte = 0;			//// 受信バイト数をクリア 
			BnetRxProc.fcc_dat = 0;			//// FCCデータクリア 
			break;
		////【バイト数が1】
		case 1:
			err_code = (uchar)(rdr_d & 0xf5);	//// 受信エラーコードに格納 
			break;
	}
	BnetRxProc.fcc_dat += rdr_d;			/// FCCに受信データを加算 
	BnetRxProc.rx_byte++;					/// 受信バイト数＋１ 
	///【受信バイト数が22以上】
	if (BnetRxProc.rx_byte >= BNET_LEN_MAX)
	{
		//// 22バイト受信完了 
		bnet_status_receive_end(err_code);	//// ＜ステータス電文受信完了処理＞ 
	}
	///【その他】
	else
	{
//@[-01] 2014-09-01 吉井(変更) start
//@		DEF_UXTB = 0x00;					// UART1送信バッファレジスタに00hを書込む
//@[A001] 2014-12-25 吉井(変更) start
//@		BNET_TX_BUF = 0x00;					//// UART1送信バッファレジスタに00hを書込む
		set_bnet_txdata( 0x00 );			//// UART1送信バッファレジスタに00hを書込む
//@[A001] 2014-12-25 吉井(変更) end
//@[-01] 2014-09-01 吉井(変更) end
	}
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: B/NETステータス受信完了処理								
   ﾓｼﾞｭｰﾙ番号	: A.3.1														
   機能 		: ステータス受信後、送信エラーのチェックを行う				
   呼出			: void bnet_status_receive_end(uchar lerr_code)				
   引数			: lerr_code	受信エラーコード								
   戻り値		: なし														
   備考			: 標準品からポート、レジスタのみ変更						
 ****************************************************************************/
void bnet_status_receive_end(
uchar lerr_code					//受信エラーコード
)
{
//@	uint	t;					///ローカルデータ：カウンタ

	BnetRxProc.rx_ctrl = 1;		/// 受信制御データを受信中に 
	BnetRxProc.rx_byte = 0;		/// 受信バイト数クリア 
	BnetRxProc.rx_mode = 0;		/// 受信モードをデータ受信モードに 

	/// 10us待ち
//@[-01] 2014-09-10 吉井(変更) start
//@	///Loop 1 start
//@	for (t=0; t < WAIT_10; t++)
//@	{
//@	///Loop 1 end
//@	}
	SWTIMER_x10US(1);
//@[-01] 2014-09-10 吉井(変更) end

	/// 【FCCのチェック】
	if (BnetRxProc.fcc_dat == 0)
	{
		//// 【受信エラーコードのビット７（DDEF)をチェック】
		if ((lerr_code & 0x80) != 0x00)
		{
			/////【アドレス二重定義エラーデータが無】
			if (DblDat == 0)
			{
				////// ターミナルモード時
				DblDat = 1;				////// アドレス二重定義エラーデータをセット 
			}
		}
//@[-01] 2014-09-01 吉井(変更) start
//@		DEF_UXTB = RCVACK;				// UART1送信バッファレジスタにRCVACKを書込む
//@[A001] 2014-12-25 吉井(変更) start
//@		BNET_TX_BUF = RCVACK;			//// UART1送信バッファレジスタにRCVACKを書込む
		set_bnet_txdata( RCVACK );		//// UART1送信バッファレジスタにRCVACKを書込む
//@[A001] 2014-12-25 吉井(変更) end
//@[-01] 2014-09-01 吉井(変更) end
		BnetTxProc.rx_err_code = (uchar)(lerr_code & 0x75);	//// 受信エラーコードをマスク 
		BnetRxProc.fcc_err_cnt = 0;							//// エラーカウンタクリア 
		//// 【受信手順カウンタがオーダー確定待ち？】 
		if (BnetRxProc.rx_order_cnt != 0)
		{
			/////【エラーがある？】
			if ((BnetTxProc.rx_err_code & 0xFE) != 0x00)
			{
				BnetRxProc.rx_order_cnt = 0;		////// 受信手順カウンタクリア 
				
				////// 受信バッファを更新する
				bufRxBuf.kak--;						///// 格納数-１ 
				//////【ライトポインタ】
				if (bufRxBuf.wp <= 0)				
				{
					bufRxBuf.wp = BNET_RX_SIZE - 1;
				}
				//////【その他】
				else
				{
					bufRxBuf.wp--;
				}
			}
		}
	}
	///【その他】
	else
	{
		BnetRxProc.fcc_err_cnt++;					//// エラーカウンタ+１ 
		//// 【エラーカウンタが４？】
		if (BnetRxProc.fcc_err_cnt >= 4)
		{
			BnetRxProc.fcc_err_cnt = 0;					///// エラーカウンタクリア 
//@[-01] 2014-09-01 吉井(変更) start
//@			DEF_SXRIC = 0x00;							// UART1受信割込み禁止
//@			DEF_INTXIC = 0x00;							// B/NET受信要求割込み禁止
//@			DEF_UXC1 = 0x00;							// UART1送受信禁止
			INT_BNET_RX_DISABLE;						///// B/NET受信割込み禁止
			INT_RCVREQL_DISABLE;						///// B/NET受信要求割込み禁止
//@[-01] 2014-09-01 吉井(変更) end
			BasicStat.resetReq = ON;					///// リセット要求フラグセット 
			/////return
			return;
		}
		////【その他】
		else
		{
//@[-01] 2014-09-01 吉井(変更) start
//@			DEF_UXTB = RCVNAK;		// UART1送信バッファレジスタにRCVNAKを書込む
//@[A001] 2014-12-25 吉井(変更) start
//@			BNET_TX_BUF = RCVNAK;	//// UART1送信バッファレジスタにRCVNAKを書込む
			set_bnet_txdata( RCVNAK );	//// UART1送信バッファレジスタにRCVNAKを書込む
//@[A001] 2014-12-25 吉井(変更) end
//@[-01] 2014-09-01 吉井(変更) end
		}
	}
	BnetTxProc.sts_tx_mode = 1;		/// ステータス送信モードを送信中に 
	IntSelect = 1;					/// 割込みセレクタを送信中に 
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: B/NETデータ受信											
   ﾓｼﾞｭｰﾙ番号	: A.4														
   機能 		: 1バイト受信する											
   呼出			: void bnet_data_receive(uchar rdr_d)						
   引数			: rdr_d	受信データ											
   戻り値		: なし														
   備考			: 標準品から変更なし										
 ****************************************************************************/
void bnet_data_receive(
uchar rdr_d					//受信データ
)
{
	uchar	cc_msk;		/// ローカルデータ：CCマスクデータ
	uchar	cc_chk;		/// ローカルデータ：CCチェックデータ

	/// 【もし受信バッファフルなら受け捨てフラグセット】
	if (bufRxBuf.kak >= BNET_RX_SIZE)
	{
		BnetRxProc.flg_rx_trsh = ON;
	}
	///【受信処理用データ受け捨てフラグが0の時】
	if (BnetRxProc.flg_rx_trsh == OFF)
	{
		//// 受信エラーは発生していない 
		//// 【受信バイト数によって分岐】 
		switch (BnetRxProc.rx_byte)
		{
			/////【バイト数が0】
			case 0:
				////// 【先頭バイト(PR)がC3Hならステータス電文である】 
				if (rdr_d == 0xC3)
				{
					bnet_status_receive(rdr_d);	/////// ＜B/NETステータス受信処理＞ 
					///////return
					return;
				}
				//////【６ビット目が１なら 一斉同報フラグセット】
				if ((rdr_d & 0x40) != 0x00)
				{
					b_issei = ON;
				}
				//////【その他】
				else
				{
					b_issei = OFF;			  	///////０なら 一斉同報フラグクリア 
				}
				b_rxpnt = 0;					/////// 受信ポインタ←先頭 
				BnetRxProc.fcc_dat = 0;			/////// ＦＣＣデータクリア 
				break;
			/////【バイト数が2】
			case 2:
				//////【一斉同報フラグが0以外の時】
				if (b_issei != 0)
				{
					///////【受信データが255以外の時】
					if (rdr_d != 0xFF)
					{
						//////// 一斉同報なのにDAがFFHではない 
						BnetRxProc.flg_rx_trsh = ON;	//////// 受け捨てフラグセット 
					}
				}
				break;
			/////【バイト数が3】
			case 3:
				////// ターミナルモード時
				cc_msk = 0x37;		////// CCマスクデータ
				cc_chk = 0x25;		////// CCチェックデータ
				//////【受信データが (0x45)または(0x25) 以外】
				if ((rdr_d & cc_msk) != cc_chk)
				{
					/////// CCが規定以外
					BnetRxProc.flg_rx_trsh = ON;		/////// 受け捨てフラグセット 
				}
				break;
			/////【バイト数が4】
			case 4:
				//////【受信データが2未満 または 16超過】
				if ((rdr_d < 2) || (rdr_d > 16))
				{
					/////// BC（電文長）が異常値の場合 
					BnetRxProc.flg_rx_trsh = ON;				/////// 受け捨てフラグセット 
				}
				break;
		}
	}
	///【受信処理用データ受け捨てフラグが0の時】
	if (BnetRxProc.flg_rx_trsh == OFF)
	{
		bufRxBuf.buf[bufRxBuf.wp][b_rxpnt] = rdr_d;		//// 受信バッファに受信データを格納 
	}
	b_rxpnt++;									/// 受信ポインタ＋１ 
	BnetRxProc.fcc_dat += rdr_d;				/// FCCデータに受信データを加算 
	BnetRxProc.rx_byte++;						/// 受信バイト数＋１ 
	///【受信バイト数が22以上】
	if (BnetRxProc.rx_byte >= BNET_LEN_MAX)
	{
		//// 22バイト受信完了 
		bnet_1frame_received();			//// ＜B/NET1フレーム受信完了処理＞ 
	}
	///【その他】
	else
	{
//@[-01] 2014-09-01 吉井(変更) start
//@		DEF_UXTB = 0x00;				// UART1送信バッファレジスタに00hを書込む
//@[A001] 2014-12-25 吉井(変更) start
//@		BNET_TX_BUF = 0x00;				//// UART1送信バッファレジスタに00hを書込む
		set_bnet_txdata( 0x00 );		//// UART1送信バッファレジスタに00hを書込む
//@[A001] 2014-12-25 吉井(変更) end
//@[-01] 2014-09-01 吉井(変更) end
	}
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: B/NET1フレーム受信完了処理								
   ﾓｼﾞｭｰﾙ番号	: A.4.1														
   機能 		: 1フレーム受信完了時、受信データのチェックを行う			
   呼出			: void bnet_1frame_received(void)							
   引数			: なし														
   戻り値		: なし														
   備考			: 標準品からレジスタのみ変更								
 ****************************************************************************/
void bnet_1frame_received(void)
{
//@	uint	t;						///ローカルデータ：ウェイトループ用 

	BnetTxProc.sts_tx_mode = 1;		/// ステータス送信モードを送信中にする 
	IntSelect = 1;					/// 割込みセレクタを送信中にする 
	BnetRxProc.rx_ctrl = 1;			/// 受信制御データを受信中にする 
	BnetRxProc.rx_byte = 0;			/// 受信バイト数クリア 
	/// 10us待つ （タイマ関連
//@[-01] 2014-09-10 吉井(変更) start
//@	///Loop 1 start
//@	for (t=0; t < WAIT_10; t++)
//@	{
//@	///Loop 1 end
//@	}
	SWTIMER_x10US(1);
//@[-01] 2014-09-10 吉井(変更) end

	///【FCCデータが0の時】
	if (BnetRxProc.fcc_dat == 0)
	{
		//// FCCデータが0 
//@[-01] 2014-09-01 吉井(変更) start
//@		DEF_UXTB = RCVACK;								// UART1送信バッファレジスタにRCVACKを書込む
//@[A001] 2014-12-25 吉井(変更) start
//@		BNET_TX_BUF = RCVACK;							//// UART1送信バッファレジスタにRCVACKを書込む
		set_bnet_txdata( RCVACK );						//// UART1送信バッファレジスタにRCVACKを書込む
//@[A001] 2014-12-25 吉井(変更) end
//@[-01] 2014-09-01 吉井(変更) end
		BnetRxProc.fcc_err_cnt = 0;						//// FCCエラーカウンタクリア 
		//// 【受信エラーが発生していないならば電文採用】 
		if (BnetRxProc.flg_rx_trsh == OFF)
		{
			BnetRxProc.rx_order_cnt = 1;	///// 受信手順カウンタをオーダ確定待ちにする 
			
			///// 受信バッファを更新する
			bufRxBuf.kak++;					///// 格納数＋１ 
			bufRxBuf.wp++;					///// ライトポインタ＋１ 
			/////【受信バッファのライトポインタが8以上】
			if (bufRxBuf.wp >= BNET_RX_SIZE)
			{
				bufRxBuf.wp = 0;
			}
		}
	}
	///【その他】
	else
	{
		BnetRxProc.fcc_err_cnt++;					//// FCCエラーカウンタ＋１ 
		////【FCCエラーカウンタが4以上の時】
		if (BnetRxProc.fcc_err_cnt >= 4)
		{
			///// エラーが4回発生 
			BnetRxProc.fcc_err_cnt = 0;					///// エラーカウンタクリア 
//@[-01] 2014-09-01 吉井(変更) start
//@			DEF_SXRIC  = 0x00;							// UART1受信割込み禁止
//@			DEF_INTXIC = 0x00;							// B/NET受信要求割込み禁止
//@			DEF_UXC1   = 0x00;							// UART1送受信禁止
			INT_BNET_RX_DISABLE;						///// B/NET受信割込み禁止
			INT_RCVREQL_DISABLE;						///// B/NET受信要求割込み禁止
//@[-01] 2014-09-01 吉井(変更) end
			BasicStat.resetReq = ON;					///// リセット要求フラグセット 
		}
		////【その他】
		else
		{
//@[-01] 2014-09-01 吉井(変更) start
//@			DEF_UXTB = RCVNAK;						// UART1送信バッファレジスタにRCVNAKを書込む
//@[A001] 2014-12-25 吉井(変更) start
//@			BNET_TX_BUF = RCVNAK;					///// UART1送信バッファレジスタにRCVNAKを書込む
			set_bnet_txdata( RCVNAK );				///// UART1送信バッファレジスタにRCVNAKを書込む
//@[A001] 2014-12-25 吉井(変更) end
//@[-01] 2014-09-01 吉井(変更) end
		}
	}
	BnetRxProc.flg_rx_trsh = OFF;			/// 受け捨てフラグクリア 
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: Ｂ／ＮＥＴ電文解析（アナログ）テーブルのチェック			
   ﾓｼﾞｭｰﾙ番号	: A.5														
   機能 		: データモニタフレーム受信時の処理を行う					
   呼出			: int	AnalogTbleCheck(BNET_CHECK_TBL	far *tblbase,uchar lflg)
   引数			: *iUcFrameBuf	受信フレームのポインタ						
				  lflg			OFF_0有効 ON_0無効							
   戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
   備考			: なし														
 ****************************************************************************/
int	AnalogTbleCheck(
BNET_CHECK_TBL	*tblbase,			//B/NETセットテーブルのポインタ
uchar lflg							//OFF:0有効 ON:0無効
)
{
	const 	BNET_CHECK_TBL	*tbl;	///ローカルデータ：B/NETセットテーブルのポインタ
	int		check;					///ローカルデータ： 戻り値

	bnet_rx.index = 0;
	///Loop 1 start
	for (tbl = tblbase; ;++tbl,++bnet_rx.index)
	{
		////【モニタ変換テーブルポインタセット】
		if ((tbl->ch_a  == BNET_TBL_END)
		 && ((tbl->des_a == (int *)NULL) && (tbl->des_b == (int *)NULL)))
		{
			/////	チャンネルエラーフレーム作成処理
			break;
		}
		////【0ch無効時で0ch要求時ははチャンネルエラー】
		if ((lflg == ON) && (bnet_rx.ch == 0))
		{
			/////	チャンネルエラーフレーム作成処理
			break;
		}
		////【チャンネルをチェックする】
		if (tbl->ch_a == bnet_rx.ch)
		{
			///// チャンネル番号あり
			/////	モジュール対応をチェックする
			check = BnetModuleCheck(tbl->support);			/////	モジュール対応チェック 
			/////【ﾓｼﾞｭｰﾙ対応がOK】
			if (check == OK)
			{
//@[B001] 2015-02-17 壬生(追加) start
				//////【新旧チェックがVer2対応】
				if(tbl->newold == COM_VER2)
				{
					///////【旧フォーマットの場合】
					if(check_master_format_mdu() == OFF)
					{
						////////チャンネルエラーフレーム作成処理
						break;
					}
				}
//@[B001] 2015-02-17 壬生(追加) end
				//////【H/Wエラー発生か】
				if (error == ENUM_ERROR_HW) 
				{
					/////// エラーデータ=H/Wエラーでここに来ることはないため、
					/////// ここの処理を行うことはない。
					///////	内部伝送異常
					///////return(REPLY_ERR_HW)
					return (REPLY_ERR_HW);	///////	ハードウェアエラーフレーム作成
				}
				//////【その他】
				else
				{
					///////return(sysinf.mas_type)
					return (sysinf.mas_type);
				}
			}
			/////【その他】
			else
			{
				//////	チャンネルエラーフレーム作成処理
				//////return(REPLY_ERR_CHNO)
				return (REPLY_ERR_CHNO);		//////	チャンネルエラーフレーム作成
			}
		}
	///Loop 1 end
	}
	///return(REPLY_ERR_CHNO)
	return (REPLY_ERR_CHNO);		//	チャンネルエラーフレーム作成
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: モジュール対応チェック									
   ﾓｼﾞｭｰﾙ番号	: A.6														
   機能 		: フレーム受信に従い、モジュール対応のチェックを行う		
   呼出			: int	BnetModuleCheck(ushort lsupport)					
   引数			: ushort lsupport	対応機種								
   戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
   備考			: なし														
 ****************************************************************************/
int	BnetModuleCheck(
ushort lsupport								//対応機種
)
{
	ushort			lsup;					/// ローカルデータ：対応機種 

	lsup = chg_support_make();
	///【対応機種が同じ】
	if ((lsup & lsupport) == 0x0000)
	{
		///return(NG)
		return (NG);
	}
	///return(OK)
	return (OK);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 正常リプライ共通セット									
   ﾓｼﾞｭｰﾙ番号	: A.7														
   機能 		: 正常リプライの共通部分をセットする(アナログ/データモニタ時の正常リプライ共通セット)
   呼出			: void CommonOkReplySet(void)								
   引数			: なし														
   戻り値		: なし														
   備考			: 標準品から変更なし										
 ****************************************************************************/
void CommonOkReplySet(void)
{
	normal_proc_data.bnet_tx[PR] = BNET_PR_LEV3;
	normal_proc_data.bnet_tx[SA] = bnet_rx.da;
	normal_proc_data.bnet_tx[DA] = bnet_rx.sa;
	normal_proc_data.bnet_tx[CC] = BNET_CC_OK;
	normal_proc_data.bnet_tx[D1] = 0xff;
	normal_proc_data.bnet_tx[CMD] = bnet_rx.cmd;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 正常リプライフレーム作成									
   ﾓｼﾞｭｰﾙ番号	: A.8														
   機能 		: 正常リプライフレームを作成する(設定要求時の正常リプライフレーム作成)
   呼出			: int make_reply_ok(void)									
   引数			: なし														
   戻り値		: 処理状態													
 				 	PROC_IDLE			アイドル							
 					PROC_BNET_SET		B/NET送信フレーム格納				
   備考			: 標準品からデータセットコマンドを削除						
 ****************************************************************************/
int make_reply_ok(void)
{
	///【応答有無が無い時】
	if (bnet_rx.reply == OFF)
	{
		//// 応答なし時は終了
		////return(PROC_IDLE)
		return (PROC_IDLE);
	}
	/// 正常リプライフレームを作成する
	normal_proc_data.bnet_tx[PR]  = BNET_PR_LEV3;
	normal_proc_data.bnet_tx[SA]  = bnet_rx.da;
	normal_proc_data.bnet_tx[DA]  = bnet_rx.sa;
	normal_proc_data.bnet_tx[CC]  = BNET_CC_OK;
	normal_proc_data.bnet_tx[BC]  = 2;
	normal_proc_data.bnet_tx[D1]  = 0xff;
	normal_proc_data.bnet_tx[CMD] = bnet_rx.cmd;
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: エラーリプライフレーム作成								
   ﾓｼﾞｭｰﾙ番号	: A.9														
   機能 		: B/NETエラーフレームを作成する(全コマンド共通のエラーリプライフレーム作成)
   呼出			: int make_reply_err(uchar lerr_code)						
   引数			: lerr_code		エラーコード								
   戻り値		: 処理状態													
 				 	PROC_IDLE			アイドル							
 					PROC_BNET_SET		B/NET送信フレーム格納				
   備考			: なし														
 ****************************************************************************/
int make_reply_err(
uchar lerr_code					//エラーコード
)
{
	///【応答有無が無い時】
	if (bnet_rx.reply == OFF)
	{
		//// 応答なし時は終了
		////return(PROC_IDLE)
		return (PROC_IDLE);
	}
	/// エラーリプライフレームを作成する
	normal_proc_data.bnet_tx[PR] = BNET_PR_LEV3;
	normal_proc_data.bnet_tx[SA] = bnet_rx.da;
	normal_proc_data.bnet_tx[DA] = bnet_rx.sa;
	normal_proc_data.bnet_tx[CC] = BNET_CC_ERR;
	normal_proc_data.bnet_tx[BC] = 3;
	normal_proc_data.bnet_tx[D1] = 0xff;
	normal_proc_data.bnet_tx[CMD] = bnet_rx.cmd;
	normal_proc_data.bnet_tx[D3] = lerr_code;
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: ダミー関数												
   ﾓｼﾞｭｰﾙ番号	: A.10														
   機能 		: データセット、アナログ出力、データモニタ、アナログモニタを受信した際、エラーの場合にダミー関数として定義している。
   呼出			: int	dummy_err(uchar *frame,	int *des,	schar index)	
   引数			: *frame	受信フレーム（ダミー）							
  				  *des		モニタデータ									
  				  index		指数											
   戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
   備考			: 標準品から変更なし										
				   ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    各モニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	dummy_err(
uchar *frame,								//受信フレーム(ダミー)
int *des,									//モニタデータ
schar index									//指数
)
{
	int		ret;	///ローカルデータ：戻り値

	///	チャンネルエラーをセットする
	ret = make_reply_err(REPLY_ERR_CHNO);	///	エラーリプライフレーム作成 
	///	B/NET送信フレーム格納
	///return(ret)
	return ret;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 内部通信→B/NETのデータ変換 アナログモニタデータ			
  				  用途別種別＝MDU用 1										
   ﾓｼﾞｭｰﾙ番号	: A.11														
   機能 		: 負荷電流、線間電圧、漏電電流・高調波含有漏洩電流、周波数、高調波電流用汎用モジュール。
   呼出			: ushort	com_chg_bnet_from_uart1(ushort lround,			
  				 			ushort lthrshld,ushort ldat)					
   引数			: lround	四捨五入値										
  				  lthrshld	閾値											
  				  ldat		処理するデータ									
   戻り値		: 処理したデータ											
   備考			: なし														
 ****************************************************************************/
ushort	com_chg_bnet_from_uart1(
ushort lround,							//四捨五入値
ushort lthrshld,						//閾値
ushort ldat								//処理するデータ
)
{
	ushort	lret,ldiv;					///ローカルデータ：戻り値,除数

	/// 【閾値 > 処理する値　または　閾値が65535の時】 
	if ((lthrshld > ldat) || (lthrshld == (ushort)65535))
	{
		////戻り値 = 処理する値 and 0x3fff 
		lret = (ldat & 0x3fff);
	}
	/// 【閾値 <= 処理する値】 
	else
	{
		//// 戻り値 = ((処理する値+四捨五入値)/(四捨五入値*2)) and 0x3fff) or 0x4000 
		//// step1:処理する値+四捨五入値
		ldat += lround;
		//// step2:処理する値/(四捨五入値*2)
		ldiv = (lround << 1);
		lret = ldat / ldiv;
		//// step3:処理する値 and 0x3fff 
		lret &= 0x3fff;
		//// step4:処理する値 or 0x4000 
		lret |= 0x4000;
	}
	///return(lret)
	return (lret);
}

//@ [K034] 2018-06-29 変更(三並)start
/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 内部通信→B/NETのデータ変換 アナログモニタデータ(トヨタ対応品)
  				  用途別種別＝MDU用 1										
   ﾓｼﾞｭｰﾙ番号	: A.11.1													
   機能 		: 負荷電流用汎用モジュール。								
   呼出			: ushort	com_chg_bnet_from_uart1_to(ushort lroundoff,	
  				 			ushort lthrshld,ushort lthrshld2,ushort ldat)	
   引数			: lround	四捨五入値										
  				  lthrshld	閾値											
  				  lthrshld2	閾値2											
  				  ldat		処理するデータ									
   戻り値		: 処理したデータ											
   備考			: トヨタ仕様対応にて、1000A以上の場合、10A単位の1A表示の特別仕様のため
  				: 閾値2を追加し、本閾値以上の場合、1Aの位(2桁目)を四捨五入後、1A単位とする。
  				: (100xAのx位置は0Aになる(1000A、1010A、1020A・・・)
 ****************************************************************************/
ushort	com_chg_bnet_from_uart1_to(
ushort lroundoff,						//四捨五入値
ushort lthrshld,						//閾値
ushort lthrshld2,						//閾値2(2桁目を四捨五入の閾値)
ushort ldat								//処理するデータ
)
{
	ushort	lret,ldivid;					///ローカルデータ：戻り値,除数
	///【閾値2(2桁目を四捨五入の閾値)より小さい場合】
	if (lthrshld2 > ldat)
	{
		//// 標準品と同じモジュールを実行する。
		lret = com_chg_bnet_from_uart1(lroundoff, lthrshld, ldat);
	}
	///【閾値2(2桁目を四捨五入の閾値)以下の場合】
	else
	{
		//// 戻り値 = 処理する値の2桁目を四捨五入後、1A表示にする。
		//// 四捨五入値を10倍(2桁目四捨五入)(例5→50)
		lroundoff *= 10;
		//// step1:処理する値+四捨五入値(例①12345+50=12395 ②12355+50=12405)
		ldat += lroundoff;
		//// step2:処理する値/(四捨五入値*2)(50→100)
		ldivid = (lroundoff << 1);
		//// 処理する値の2桁以下を切り捨て(例①12395/100=123 ②12405/100=124)
		lret = ldat / ldivid;
		//// 2桁に1A単位に戻す。(例①123*10=1230 ②124*10=1240)
		lret *= 10;
		//// step3:処理する値 and 0x3fff
		lret &= 0x3fff;
		//// step4:処理する値 or 0x4000
		lret |= 0x4000;
	}
	///return(lret)
	return (lret);
}
//@ [K034] 2018-06-29 変更(三並)end

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 内部通信→B/NETのデータ変換 アナログモニタデータ			
  				  用途別種別＝MDU用 2										
   ﾓｼﾞｭｰﾙ番号	: A.12														
   機能 		: 電力、無効電力用汎用モジュール。							
   呼出			: ushort	com_chg_bnet_from_uart2(llong lround1,llong lround2,
  				 			llong lthrshld,llong ldiv,llong ldat)			
   引数			: lround1	四捨五入値1										
  				  lround2	四捨五入値2										
  				  lthrshld	閾値											
  				  ldiv		除数											
  				  ldat		処理するデータ									
   戻り値		: 処理したデータ											
   備考			: なし														
 ****************************************************************************/
ushort	com_chg_bnet_from_uart2(
llong lround1,							//四捨五入値1
llong lround2,							//四捨五入値2
llong lthrshld,							//閾値
llong ldiv,								//除数
llong ldat								//処理するデータ
)
{
	llong	llldt,ldiv1;				///ローカルデータ：データ,除数
	ushort	lret,lor;					///ローカルデータ：戻り値,正値

	///【処理する値が正】
	if (ldat >= 0)
	{
		lor = (ushort)0x0000;
	}
	///【処理する値が負】
	else
	{
		ldat *= (llong)(-1);			//// 正にする(2の補数が早い？) 
		lor = (ushort)0x8000;
	}
	///【四捨五入1で四捨五入】
	if (lround1 > 0)
	{
		ldat += lround1;
		ldiv1 = (lround1 << 1);
		ldat /= ldiv1;
	}
	///【処理する値/除算値】
	if (ldiv > 1)
	{
		lret = ldat / ldiv;
		ldat = (llong)lret;
	}
	///【閾値 > 処理する値】 
	if (lthrshld > ldat)
	{
		//// 戻り値 = (処理する値/除算値)
		lret = (ushort)ldat;
	}
	///【閾値 <= 処理する値】
	else
	{
		lor |= (ushort)0x4000;
		//// 戻り値 = ((処理する値+四捨五入値)/(四捨五入値*2))/除算値
		//// step1:処理する値/(四捨五入値*2)
		ldat += lround2;
		ldiv1 = (lround2 << 1);
		llldt = ldat / ldiv1;
		lret = (ushort)llldt;
	}
	/// and 0x3fff or 0xX0000
	lret &= (ushort)0x3fff;
	lret |= lor;
	///return(lret)
	return (lret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 内部通信→B/NETのデータ変換 アナログモニタデータ			
  				  用途別種別＝MDU用 3										
   ﾓｼﾞｭｰﾙ番号	: A.13														
   機能 		: 力率用汎用モジュール。									
   呼出			: ushort	com_chg_bnet_from_uart3(short ldat)				
   引数			: ldat		処理するデータ									
   戻り値		: 処理したデータ											
   備考			: なし														
 ****************************************************************************/
ushort	com_chg_bnet_from_uart3(
short ldat								//処理するデータ
)
{
	ushort	lret,lor;					///ローカルデータ：戻り値,正値

	///【処理する値が正】
	if (ldat >= 0)
	{
		lor = (ushort)0x0000;
	}
	///【処理する値が負】
	else
	{
		ldat *= (short)(-1);			//// 正にする(2の補数が早い？) 
		lor = (ushort)0x8000;
	}
	/// and 0x3fff or 0xX0000
	lret = ldat & (ushort)0x3fff;
	lret |= lor;
	///return(lret)
	return (lret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 内部通信→B/NETのデータ変換 アナログモニタデータ			
  				  用途別種別＝MDU以外用 1									
   ﾓｼﾞｭｰﾙ番号	: A.14														
   機能 		: 負荷電流用汎用モジュール。								
   呼出			: ushort	com_chg_bnet_from_uart4(ulong ldat)				
   引数			: ldat		処理するデータ									
   戻り値		: 処理したデータ											
   備考			: なし														
 ****************************************************************************/
ushort	com_chg_bnet_from_uart4(
ulong ldat									//処理するデータ
)
{
	ushort	lret,lusdt,lor;					///ローカルデータ：戻り値,電流現在値,正値
	double	lddt,lddt1;						///ローカルデータ：ルート,パーセント値

	/// step1：パーセント値算出、および1/100処理
	///  処理する値(double) = (処理する値*2)の平方根/5/(1/100)
	///   = (処理する値*2) の平方根/500
	lddt = (double)(ldat << 1);
	lddt = sqrt(lddt);
	lddt1 = lddt / (double)500.0;
	/// step2：電流現在値算出
	///  処理する値(ushort) = 処理する値(double)*CT定格電流
	lusdt = (ushort)(lddt1 * (double)chgict[set_mon.etr.etr1.ict] + (double)0.5);
	/// step3：乗率反映
	/// 【10000 > 処理する値(ushort)】
	if (10000 > lusdt)
	{
		//// 戻り値 = 処理する値(ushort)
		lor = (ushort)0x0000;
		lret = lusdt;
	}
	/// 【10000 <= 処理する値(ushort)】
	else
	{
		//// 戻り値 = (処理する値+5)/10
		lusdt += 5;
		lret = lusdt / (ushort)10;
		lor = (ushort)0x4000;
	}
	/// 
	/// and 0x3fff or 0xX0000
	lret &= (ushort)0x3fff;
	lret |= lor;
	///return(lret)
	return (lret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 内部通信→B/NETのデータ変換 アナログモニタデータ			
  				  用途別種別＝MDU、MDU以外用 共通1							
   ﾓｼﾞｭｰﾙ番号	: A.15														
   機能 		: 事故原因_漏電トリップ用モジュール。						
   呼出			: ushort	com_chg_bnet_from_uart5(ulong ldat)				
   引数			: ldat		処理するデータ									
   戻り値		: 処理したデータ											
   備考			: なし														
 ****************************************************************************/
ushort	com_chg_bnet_from_uart5(
ulong ldat							//処理するデータ
)
{
	ushort	lret;					///ローカルデータ：戻り値

	/// step1：四捨五入
	/// 処理する値 = (処理する値+5)/10
	ldat += (ulong)5;
	lret = (ushort)(ldat / (ulong)10);
	/// step2：上限値補正(0x3fff)
	///【戻り値>0x3fffの時】
	if (lret > (ushort)0x3fff)
	{
		lret = (ushort)0x3fff;
	}
	/// or 0x4000
	lret |= (ushort)0x4000;
	///return(lret)
	return (lret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 内部通信→B/NETのデータ変換 アナログモニタデータ			
  				  用途別種別＝MDU、MDU以外用 共通2							
   ﾓｼﾞｭｰﾙ番号	: A.16  													
   機能 		: 事故電流 漏電トリップ以外用汎用モジュール。				
   呼出			: ushort	com_chg_bnet_from_uart6(ushort lround			
  				 			ushort lupper,ulong ldat)						
   引数			: lround	四捨五入値										
  				  lupper	上限値											
  				  ldat		処理するデータ									
   戻り値		: 処理したデータ											
   備考			: なし														
 ****************************************************************************/
ushort	com_chg_bnet_from_uart6(
ushort lround,							//四捨五入値
ushort lupper,							//上限値
ulong ldat								//処理するデータ
)
{

	ushort	lret,lusdt;					///ローカルデータ：戻り値,データ

	/// step1：四捨五入
	/// 処理する値 = (処理する値+四捨五入値)/(四捨五入値*2)
	ldat += (ulong)lround;
	lusdt = (lround << 1);
	lret = (ushort)(ldat / (ulong)lusdt);		/// ldatのMAXは256005のため、MAX演算結果は25600(6400h)(ushort範囲内。オーバーフローせず)
	/// step2：乗率反映
	/// 上限値 = 0
	///【上限値=0の時】
	if (lupper == (ushort)0)
	{
		//// 戻り値 = 0
		lret = (ushort)0;
	}
	///【上限値 ≠ 0の時】
	else
	{
		//// 上限値補正(0x3fff)
		////【戻り値＞0x3fffの時】
		if (lret > (ushort)0x3fff)
		{
			lret = (ushort)0x3fff;
		}
	}
	/// or 0x4000
	lret |= (ushort)0x4000;
	///return(lret)
	return (lret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 内部通信→B/NETのデータ変換 アナログモニタデータ			
  				: 用途別種別＝MDU、MDU以外用 共通3							
   ﾓｼﾞｭｰﾙ番号	: A.17														
   機能 		: 本体設定定格電流用汎用モジュール。						
   呼出			: ushort	com_chg_bnet_from_uart7(ushort ldat)			
   引数			: ldat		処理するデータ									
   戻り値		: 処理したデータ											
   備考			: なし														
 ****************************************************************************/
ushort	com_chg_bnet_from_uart7(
ushort ldat									//処理するデータ
)
{
	ulong	luldt;							///ローカルデータ：Ir*CT定格電流データ
	ushort	mod;							///ローカルデータ：余り値
	ushort	us_work;						///ローカルデータ：戻り値
	
	/// 処理する値(Ir,単位:%)
	/// 0.1A単位の値を返す
	/// CT定格電流 = 250A
	///【CT定格電流=0 または CT定格電流=250Aの時】
	if ((set_mon.etr.etr1.ict == CT_RATIO_NONE)
	 || (set_mon.etr.etr1.ict == CT_RATIO_250A))
	{
		//-----------------------------------------------
		// 0.1A単位の値算出
		//-----------------------------------------------
		//// 算出式：(Ir*CT定格電流)/10 (小数点以下四捨五入)
		luldt = ((ulong)ldat * (ulong)(chgict[set_mon.etr.etr1.ict])) + (ulong)5;
		us_work = (ushort)(luldt / (ulong)10);
	}
	/// CT定格電流 = 32A
	///【CT定格電流=32Aの時】
	else if (set_mon.etr.etr1.ict == CT_RATIO_32A)
	{
		//-----------------------------------------------
		// 0.1A単位を二捨三入、七捨八入する
		//-----------------------------------------------
		//// ① 二捨三入、七捨八入前の値(0.1A単位)を算出 (i)
		////    算出式：(Ir*CT定格電流)/10 (小数点以下切捨て)
		luldt = ((ulong)ldat * (ulong)(chgict[set_mon.etr.etr1.ict]));
		us_work = (ushort)(luldt / (ulong)10);
		
		//// ② 1A未満の端数を算出 (ii)
		mod = us_work % 10;
		
		//// ③ (i)-(ii)より、(i)の1A未満の端数を除去する
		us_work = us_work - mod;
		
		//// ④ 端数に応じて、二捨三入、七捨八入用の加算処理を行う。
		////【余りが3未満の時】
		if (mod < 3)					//// 0～2
		{
			///// 無処理
										///// 加算値 0
		}
		////【余りが8未満の時】
		else if (mod < 8)				//// 3～7
		{
			us_work = us_work + 5;		///// 加算値 5
		}
		////【その他】
		else							//// 8～9
		{
			us_work = us_work + 10;		///// 加算値 10
		}
	}
// [F011] '16-11-21 追加 (石坂) start
	else if(set_mon.etr.etr1.ict == CT_RATIO_400A)
	{
		// ICT * Ir / 50 (小数点以下、切捨て)
		luldt = (ulong)ldat * (ulong)(chgict[set_mon.etr.etr1.ict]);
		us_work = (ushort)(luldt / (ulong)50);
		// ワークの割り算端数を格納
		mod = us_work % 10;
		// 【余りが5未満】
		if (mod < 5)
		{
			// 端数切捨て
			us_work = us_work - mod;
		}
		//【その他】
		else
		{
			// 1桁目をくりあげ
			us_work = us_work + (10 - mod);
		}
		// ワークを1/2する
		us_work = us_work / 2;
		// 10倍し、0.1A単位の値にする。
		us_work = us_work * 10;
	}
	else if(set_mon.etr.etr1.ict >= CT_RATIO_630A)
	{
		// ICT * Ir / 100 (小数点以下、切捨て)
		luldt = (ulong)ldat * (ulong)(chgict[set_mon.etr.etr1.ict]);
		us_work = (ushort)(luldt / (ulong)100);
		// ワークの割り算端数を格納
		mod = us_work % 10;
		//【CT定格電流=630A且つIr=50の場合】
		if( (set_mon.etr.etr1.ict == CT_RATIO_630A) && (ldat == 50 ) )
		{
			// In=315Aとするため、四捨五入しない。
		}
		else
		{
			//【余りが5未満】
			if (mod < 5)
			{
				// 端数切捨て
				us_work = us_work - mod;
			}
			//【その他】
			else
			{
				// 1桁目をくりあげ
				us_work = us_work + (10 - mod);
			}
		}
		// 10倍し、0.1A単位の値にする。
		us_work = us_work * 10;
	}
// [F011] '16-11-21 追加 (石坂) end
	///【CT定格電流 = その他】
	else
	{
		//-----------------------------------------------
		// 1A単位の値を算出後、10倍して0.1A単位にする
		// (表示器、テスタは1A単位で算出しており、
		// 値を合わせるため、一旦1A単位の数値を求める)
		//-----------------------------------------------
		//// ① 1A単位の値を算出(小数点以下四捨五入)
		////    算出式：(Ir*CT定格電流)/100 (小数点以下四捨五入)
		luldt = ((ulong)ldat * (ulong)(chgict[set_mon.etr.etr1.ict])) + (ulong)50;
		us_work = (ushort)(luldt / (ulong)100);
		
		//// ② 10倍し、0.1A単位の値にする。
		us_work = us_work * 10;
	}
	///return(us_work)
	return (us_work);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 内部通信→B/NETのデータ変換 カウンタモニタ 共通1			
   ﾓｼﾞｭｰﾙ番号	: A.18														
   機能 		: 電力量、時間電力量、時間電力量最大値、無効電力量、時間無効電力量、時間無効電力量最大値用汎用モジュール
   呼出			: ulong	com_chg_bnet_from_uart8(ullong ldat)				
   引数			: ldat		処理するデータ									
   戻り値		: 処理したデータ											
   備考			: なし														
 ****************************************************************************/
ulong	com_chg_bnet_from_uart8(
ullong ldat								//処理するデータ
)
{
	ulong	lret;						///ローカルデータ：戻り値

	/// CT定格値 <= 250
	///【CT定格値が250A以下の時】
	if (set_mon.etr.etr1.ict <= CT_RATIO_250A)
	{
		//// 戻り値 = ((処理する値 / 10^5) and 0x00ffffff) or 0x00f00000
		lret = ldat / (ullong)100000;
		lret &= (ulong)0x00ffffff;
		lret |= (ulong)0x00f00000;
	}
	/// 【CT定格値 >= 400の時】
	else if (set_mon.etr.etr1.ict >= CT_RATIO_400A)
	{
		//// 戻り値 = ((処理する値 / 10^6) and 0x00ffffff)
		lret = ldat / (ullong)1000000;
		lret &= (ulong)0x00ffffff;
	}
	///【その他】
	else
	{
		//// 戻り値 = 処理する値 and 0x00ffffff
		ldat &= (ullong)0x0000000000ffffff;
		lret = (ulong)ldat;
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 内部通信→B/NETのデータ変換 カウンタモニタ 共通2			
   ﾓｼﾞｭｰﾙ番号	: A.19														
   機能 		: 電力量、時間電力量、時間電力量最大値、無効電力量、時間無効電力量、時間無効電力量最大値用汎用モジュール。
   呼出			: ulong	com_chg_bnet_from_uart9(ullong ldiv					
  				  			ullong lmag,ullong ldat)						
   引数			: ldiv		除算値											
  				  lmag		倍率											
  				  ldat		処理するデータ									
   戻り値		: 処理したデータ											
   備考			: なし														
 ****************************************************************************/
ulong	com_chg_bnet_from_uart9(
ullong ldiv,							//除算値
ullong lmag,							//倍率
ullong ldat								//処理データ
)
{
	ulong	lret;						///ローカルデータ：戻り値

	///戻り値 = ((処理する値 /除算値)and 0x00000000000fffff) or 倍率
	ldat /= ldiv;
	lret = (ulong)(ldat & (ullong)0x00000000000fffff);
	lret |= (ulong)lmag;
	///return(lret)
	return (lret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: B/NET→内部通信のデータ変換 カウンタセット 共通1			
   ﾓｼﾞｭｰﾙ番号	: A.20														
   機能 		: 電力量（積算値）、無効電力量（積算値）用汎用モジュール	
   呼出			: ullong	com_chg_uart_from_bnet1(ulong ldat)				
   引数			: ldat		処理するデータ									
   戻り値		: 処理したデータ											
   備考			: なし														
 ****************************************************************************/
ullong	com_chg_uart_from_bnet1(
ulong ldat									//処理するデータ
)
{
	ullong	lret;							///ローカルデータ：戻り値

	///【CT定格値 <= 250】
	if (set_mon.etr.etr1.ict <= CT_RATIO_250A)
	{
		//// 戻り値 = 処理する値 * 10^5
		lret = (ullong)ldat * (ullong)100000;
	}
	///【CT定格値 >= 400】
	else if (set_mon.etr.etr1.ict >= CT_RATIO_400A)
	{
		//// 戻り値 = 処理する値 * 10^6)
		lret = (ullong)ldat * (ullong)1000000;
	}
	///【その他】
	else
	{
		//// 戻り値 = 処理する値
		lret = (ullong)ldat;
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 内部通信→B/NETのデータ変換 年変換 共通					
   ﾓｼﾞｭｰﾙ番号	: A.21														
   機能 		: 各種年用作成汎用モジュール。								
   呼出			: ushort	com_chg_bnet_from_uart10(ushort ldat)			
   引数			: ldat		変換前年データ									
   戻り値		: 変換後年データ											
   備考			: なし														
 ****************************************************************************/
ushort	com_chg_bnet_from_uart10(
ushort ldat							//変換前年データ
)
{
	ushort	lret;					///ローカルデータ：戻り値

	lret = (ldat & (ushort)0x00ff) | (ushort)0x2000;
	///return(lret)
	return (lret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: Ｂ／ＮＥＴ電文解析（アナログ出力）テーブルのチェック		
   ﾓｼﾞｭｰﾙ番号	: A.22														
   機能 		: アナログ出力フレーム受信時の処理を行う					
   呼出			: int	AnalogSetTbleCheck(BNET_ANALOG_SET_TBL far *tblbase)
   引数			: *tblbase	テーブルのポインタ								
   戻り値		: 処理状態													
 				 	OK					チェックOK							
 					REPLY_ERR_CHNO		チャンネルエラー					
 					REPLY_ERR_HW		ハードウェアエラー					
 					REPLY_ERR_CHNO		チャンネルエラー					
   備考			: なし														
 ****************************************************************************/
ushort	AnalogSetTbleCheck(
BNET_ANALOG_SET_TBL *tblbase			//テーブルのポインタ
)
{
	const 	BNET_ANALOG_SET_TBL	*tbl;	//ローカルデータ： B/NETセットテーブルのポインタ
	int							check;	//ローカルデータ： ﾓｼﾞｭｰﾙ対応チェック

	bnet_rx.index = 0;
	///Loop 1 start
	for (tbl = tblbase; ;++tbl,++bnet_rx.index)
	{
		////【モニタ変換テーブルポインタセット】
		if (tbl->support == DEF_NON)
		{
			/////	チャンネルエラーフレーム作成処理
			break;
		}
		////【チャンネルをチェックする】
		if ((tbl->ch == bnet_rx.ch) && (bnet_rx.ch != 0))	////	チャンネル0は未使用を示す
		{
			///// チャンネル番号あり
			/////	モジュール対応をチェックする
			check = BnetModuleCheck(tbl->support);			/////	モジュール対応チェック 
			/////【チェックがOKの時】
			if (check == OK)
			{
				//////【H/Wエラー発生か】
				if ( error == ENUM_ERROR_HW )
				{
					/////// エラーデータ=H/Wエラーでここに来ることはないため、
					/////// ここの処理を行うことはない。
					///////	内部伝送異常
					///////return(REPLY_ERR_HW)
					return (REPLY_ERR_HW);	///////	ハードウェアエラーフレーム作成
				}
				//////【その他】
				else
				{
					///////return(OK)
					return (OK);
				}
			}
			/////【その他】
			else
			{
				//////	チャンネルエラーフレーム作成処理
				break;
			}
		}
	///Loop 1 end
	}
	///return(REPLY_ERR_CHNO)
	return (REPLY_ERR_CHNO);		//	チャンネルエラーフレーム作成
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: Ｂ／ＮＥＴ電文解析（カウンタモニタ）テーブルのチェック	
   ﾓｼﾞｭｰﾙ番号	: A.23														
   機能 		: カウンタモニタ受信時の処理を行う							
   呼出			: ushort	MoniCntTbleCheck(BNET_CNT_MON_TBL far *tblbase)	
   引数			: *tblbase	テーブルのポインタ								
   戻り値		: 処理状態													
 					OK					チェックOK							
 					REPLY_ERR_CHNO		チャンネルエラー					
 					REPLY_ERR_HW		ハードウェアエラー					
 					REPLY_ERR_CHNO		チャンネルエラー					
   備考			: なし														
 ****************************************************************************/
ushort	MoniCntTbleCheck(
BNET_CNT_MON_TBL *tblbase				//テーブルのポインタ
)
{
	const 	BNET_CNT_MON_TBL	*tbl;	///ローカルデータ： B/NETセットテーブルのポインタ
	int							check;	///ローカルデータ： ﾓｼﾞｭｰﾙ対応チェック

	///BNET受信電文の解析テーブルのインデックスを0クリア
	bnet_rx.index = 0;
	///Loop 1 start
	for (tbl = tblbase; ;++tbl,++bnet_rx.index)
	{
		////【モニタ変換テーブルポインタセット】
		if (tbl->ch == BNET_TBL_END)
		{
			/////	チャンネルエラーフレーム作成処理
			break;
		}
		////【チャンネルをチェックする】
		if ((tbl->ch == bnet_rx.ch) && (bnet_rx.ch != 0))	////	チャンネル0は未使用を示す
		{
			///// チャンネル番号あり
			/////	モジュール対応をチェックする
			check = BnetModuleCheck(tbl->support);			/////	モジュール対応チェック 
			/////【チェックがOKの時】
			if (check == OK)
			{
//@[B001] 2015-02-17 壬生(追加) start
				//////【新旧チェックがVer2対応】
				if(tbl->newold == COM_VER2)
				{
					///////【旧フォーマットの場合】
					if(check_master_format_mdu() == OFF)
					{
						////////チャンネルエラーフレーム作成処理
						break;
					}
				}
//@[B001] 2015-02-17 壬生(追加) end
				//////	H/Wエラー発生か時計ICエラー時はH/Wエラーを返す
				//////エラーデータ=H/Wエラーでここに来ることは実際にはない
				//////【エラーデータ=H/Wエラー または 時計icエラー】
				if ((error == ENUM_ERROR_HW)
				 || ((tbl->watcherr == ON) && (sysinf.watch_err == ON)))
				{
					///////	内部伝送異常
					///////return(REPLY_ERR_HW)
					return (REPLY_ERR_HW);	///////	ハードウェアエラーフレーム作成
				}
				//////【その他】
				else
				{
					///////return(OK)
					return (OK);
				}
			}
			/////【その他】
			else
			{
				//////	チャンネルエラーフレーム作成処理
				break;
			}
		}
	///Loop 1 end
	}
	///return(REPLY_ERR_CHNO)
	return (REPLY_ERR_CHNO);		//	チャンネルエラーフレーム作成
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: Ｂ／ＮＥＴ電文解析（カウンタセット）テーブルのチェック	
   ﾓｼﾞｭｰﾙ番号	: A.24														
   機能 		: カウンタセット受信時の処理を行う							
   呼出			: ushort	SetCntTbleCheck(BNET_CNT_SET_TBL far *tblbase)	
   引数			: *tblbase	テーブルのポインタ								
   戻り値		: 処理状態													
 					OK					チェックOK							
 					REPLY_ERR_CHNO		チャンネルエラー					
 					REPLY_ERR_HW		ハードウェアエラー					
 					REPLY_ERR_CHNO		チャンネルエラー					
   備考			: なし														
 ****************************************************************************/
ushort	SetCntTbleCheck(
BNET_CNT_SET_TBL *tblbase				//テーブルのポインタ
)
{
	const 	BNET_CNT_SET_TBL	*tbl;	/// ローカルデータ：B/NETセットテーブルのポインタ
	int							check;	/// ローカルデータ：戻り値

	bnet_rx.index = 0;
	///Loop 1 start
	for (tbl = tblbase; ;++tbl,++bnet_rx.index)
	{
		////【モニタ変換テーブルポインタセット】
		if (tbl->ch == BNET_TBL_END)
		{
			/////	チャンネルエラーフレーム作成処理
			break;
		}
		////【チャンネルをチェックする】
		if ((tbl->ch == bnet_rx.ch) && (bnet_rx.ch != 0))	////	チャンネル0は未使用を示す
		{
			///// チャンネル番号あり
			/////	モジュール対応をチェックする
			check = BnetModuleCheck(tbl->support);			/////	モジュール対応チェック 
			/////【チェックがOKの時】
			if (check == OK)
			{
//@[B001] 2015-02-17 壬生(追加) start
				//////【新旧チェックがVer2対応】
				if(tbl->newold == COM_VER2)
				{
					///////【旧フォーマットの場合】
					if(check_master_format_mdu() == OFF)
					{
						////////チャンネルエラーフレーム作成処理
						break;
					}
				}
//@[B001] 2015-02-17 壬生(追加) end
				//////	H/Wエラー発生か時計ICエラー時はH/Wエラーを返す
				//////	エラーデータ=H/Wエラーでここに来ることは実際にはない
				//////【エラーデータ=H/Wエラー または 時計icエラー】
				if ((error == ENUM_ERROR_HW)
				 || ((tbl->watcherr == ON) && (sysinf.watch_err == ON)))
				{
					///////	内部伝送異常
					///////return(REPLY_ERR_HW)
					return (REPLY_ERR_HW);	///////	ハードウェアエラーフレーム作成
				}
				//////【その他】
				else
				{
					//////return(OK)
					return (OK);
				}
			}
			/////【その他】
			else
			{
				//////	チャンネルエラーフレーム作成処理
				break;
			}
		}
	///Loop 1 end
	}
	///return(REPLY_ERR_CHNO)
	return (REPLY_ERR_CHNO);		///	チャンネルエラーフレーム作成
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 型変換用データを初期化									
   ﾓｼﾞｭｰﾙ番号	: SUB1														
   機能 		: 型変換用データを初期化する								
   呼出			: void	chg_data_init(void)									
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void	chg_data_init(void)
{
	///	ワークデータ初期化
	chg_data.ldat	 = 0;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 対応機種をビットデータ化									
   ﾓｼﾞｭｰﾙ番号	: SUB2														
   機能 		: 用途別種別、遮断種別、極数をビット化する					
   呼出			: ushort	chg_support_make(void)							
   引数			: なし														
   戻り値		: 対応機種ビットデータ										
   備考			: なし														
 ****************************************************************************/
ushort	chg_support_make(void)
{
	ushort	lret;					////ローカルデータ：戻り値

	lret = 0x0000;

	/// NF
	///【機種設定値（遮断器種別）=0の時】
	if (set_mon.etr.etr1.btype == NF)
	{
		//// 3極
		///【極数設定値（極数）=0】
		if (set_mon.etr.etr1.pole == POLE_3)
		{
			lret = DEF_NOTMDU_NF_3;
		}
		////【4極】
		else
		{
			lret = DEF_NOTMDU_NF_4;
		}
	}
	/// NV
	///【機種設定値（遮断器種別）=1の時】
	else if (set_mon.etr.etr1.btype == NV)
	{
		//// 3極
		///【極数設定値（極数）=0】
		if (set_mon.etr.etr1.pole == POLE_3)
		{
			lret = DEF_NOTMDU_NV_3;
		}
		////【4極】
		else
		{
			lret = DEF_NOTMDU_NV_4;
		}
	}
	///【NFZ】
	else
	{
		//// 3極
		///【極数設定値（極数）=0】
		if (set_mon.etr.etr1.pole == POLE_3)
		{
			lret = DEF_NOTMDU_NFZ_3;
		}
		////【4極】
		else
		{
			lret = DEF_NOTMDU_NFZ_4;
		}
	}
	/// MDU 
	///【マスタ種別=1の時】
	if (sysinf.mas_type == ENUM_MDU)
	{
		lret <<= 8;
	}
	///return(lret)
	return (lret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 年月日のチェック											
   ﾓｼﾞｭｰﾙ番号	: SUB3														
   機能 		: BCDチェックを行う											
   呼出			: uchar	chk_datetime(uchar *lpt)							
   引数			: uchar 年月日												
   戻り値		: BCDチェック結果(0OK,1NG)								
   備考			: 2000年～2099年のため、4で割切れる年は全て閏年となる。100で割切れる年(2000年)は400でも割切れ閏年となるため。
 ****************************************************************************/
uchar	chk_datetime(
uchar *lpt							//年月日
)
{
	uchar	lflg;					///ローカルデータ：フラグ
	uchar	ret;					///ローカルデータ：戻り値
	uchar	year_bin;				///ローカルデータ：年
	uchar	mon_bin;				///ローカルデータ：月
	uchar	day_bin;				///ローカルデータ：日
	
	ret = (uchar)OK;
	
	/// BCDチェック
	lflg = chk_bcd(lpt + 0);
	lflg |= chk_bcd(lpt + 1);
	lflg |= chk_bcd(lpt + 2);
	///【フラグがOKの時】
	if (lflg == (uchar)OK)
	{
		//// 年月日をBCD→BIN変換する
		year_bin = ((((*(lpt + 0) & 0xf0) >> 4) * 10) + (*(lpt + 0) & 0x0f));
		mon_bin = ((((*(lpt + 1) & 0xf0) >> 4) * 10) + (*(lpt + 1) & 0x0f));
		day_bin = ((((*(lpt + 2) & 0xf0) >> 4) * 10) + (*(lpt + 2) & 0x0f));
		
		//// 年チェック
		////【年<=99の時】
		if (year_bin <= 99)
		{
			///// 月チェック
			/////【月が1以上かつ12以下の時】
			if ((mon_bin >= 1) && (mon_bin <= 12))
			{
				////// 日チェック
				//////【日が1以上かつ最終日以下の時】
				if ((day_bin >= 1) && (day_bin <= end_of_month_tbl[mon_bin-1]))
				{
					ret = (uchar)OK;
				}
				//////【その他】
				else
				{
					/////// 閏年の場合は2月29日はOKとする
					///////【年/4の余りが0 かつ 月が2 かつ 日が29の時】
					if (((year_bin % 4) == 0) && (mon_bin == 2) && (day_bin == 29))
					{
						ret = (uchar)OK;
					}
					///////【その他】
					else
					{
						ret = (uchar)NG;
					}
				}
			}
			/////【その他】
			else
			{
				ret = (uchar)NG;
			}
		}
		////【その他】
		else
		{
			ret = (uchar)NG;
		}
	}
	///【その他】
	else
	{
		ret = (uchar)NG;
	}
	///return(ret)
	return (ret);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 時分秒のチェック											
   ﾓｼﾞｭｰﾙ番号	: SUB4														
   機能 		: BCDチェックを行う											
   呼出			: uchar	chk_time(uchar *lpt)								
   引数			: uchar 時分秒												
   戻り値		: BCDチェック結果(0_OK,1_NG)								
   備考			: なし														
 ****************************************************************************/
uchar	chk_time(
uchar *lpt							//年月日
)
{
	uchar lflg;						//ローカルデータ：フラグ
	
	lflg = chk_bcd((lpt + 0));
	lflg |= chk_bcd((lpt + 1));
	lflg |= chk_bcd((lpt + 2));
	///【フラグがOK以外の時】
	if (lflg != (uchar)OK)
	{
		////return((uchar)OK)
		return (uchar)NG;
	}
	///【時判定】
	if (*(lpt + 0) > (uchar)0x23)
	{
		////return((uchar)NG)
		return ((uchar)NG);
	}
	///【分判定】 
	if (*(lpt + 1) > (uchar)0x59)
	{
		////return((uchar)NG)
		return ((uchar)NG);
	}
	///【秒判定】 
	if (*(lpt + 2) > (uchar)0x59)
	{
		////return((uchar)NG)
		return ((uchar)NG);
	}
	///return((uchar)OK)
	return ((uchar)OK);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: BCD判定処理												
   ﾓｼﾞｭｰﾙ番号	: SUB3-1													
   機能 		: BCD範囲判定を行う											
   呼出			: uchar	chk_bcd(uchar *ldata)								
   引数			: uchar *ldata	チェック対象データアドレス				
   戻り値		: チェック結果(0正常／1異常)							
   備考			: なし														
 ****************************************************************************/
uchar	chk_bcd(
uchar *ldata							//年月日
)
{
	///【BCD範囲を確認する】
	if ((((*ldata & (uchar)0xf0) >> 4) > (uchar)0x09) || ((*ldata & (uchar)0x0f) > (uchar)0x09))
	{
		////return((uchar)NG)
		return ((uchar)NG);
	}
	///return((uchar)OK)
	return ((uchar)OK);
}

//@[-01] 2014-09-01 吉井(追加) start
/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: B/NET受信要求チェック										
   ﾓｼﾞｭｰﾙ番号	: SUB5														
   機能 		: B/NET受信チェックを行う									
   呼出			: uchar	chk_rcvreq(void)									
   引数			: なし														
   戻り値		: チェック結果(0:REQ_NASHI,1:REQ_ARI)						
   備考			: なし														
 ****************************************************************************/
uchar	chk_rcvreq(void)
{
	///P2.7がHigh→受信要求無し
	if ((P2IN & 0x80) == 0x80)
	{
		return ((uchar)REQ_NASHI);
	}
	return ((uchar)REQ_ARI);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: B/NETアドレス取得											
   ﾓｼﾞｭｰﾙ番号	: 1.5														
   機能 		: B/NETアドレスを取得する									
   呼出			: uchar	get_bnet_address(uchar* p_address)					
   引数			: p_address：アドレス格納ポインタ							
   戻り値		: チェック結果(ON:アドレス有効,OFF:アドレス無効)			
   備考			: なし														
 ****************************************************************************/
uchar	get_bnet_address(uchar* p_address)
{
    /// 伝送ASIC状態＝起動
    if (BasicStat.status == ASIC_START)
    {
        *p_address = BasicStat.adr;
        return ON;
    }

    /// その他
    return OFF;
}
//@[-01] 2014-09-01 吉井(追加) end

//@[-01] 2014-10-10 奥野(追加) start
/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 2byteデータ作成											
   ﾓｼﾞｭｰﾙ番号	: SUB6														
   機能 		: アドレスの番地(奇数/偶数)に応じた方法で2byteデータを作成する
   呼出			: ushort	make_data2byte(int*)							
   引数			: データアドレス											
   戻り値		: 2byteデータ												
   備考			: ※単体試験時の注意事項：									
  				    ・入力条件desの実データサイズは、						
  				      アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				      (intではないこともあるため)							
  				    ・アドレスが奇数番地のデータの試験をする場合は、		
  				      char型配列の偶数番目の配列(配列[1]、[3]など)のアドレス、
  				      または、TIME_DATA構造体の偶数番目のchar型メンバ変数	
  				      (meter.mdu.id_max.time.day、meter.mdu.id_max.time.yearなど)
  				      のアドレスを、引数に設定する。						
 ****************************************************************************/
ushort	make_data2byte(
int *des								// データアドレス
)
{
	ushort sdat;						// ローカルデータ：戻り値(2byteデータ)
    ulong  addr;                        // ローカルデータ：アドレス数値
    char* addrpt;						// ローカルデータ：char*型アドレスポインタ
	
	/// char型の奇数番地に配置してあるメモリへWordアクセスを行うと、
	/// アドレスが偶数に変換され、目的の値が取れない(TI製CPUの特徴)。
	/// よってアドレスの番地(奇数/偶数)に応じた方法で2byteデータを作成する。
    
    /// アドレスを4バイト型の数値に変換
    addr = (ulong)des;

	/// 【アドレスが奇数番地にある場合】
	if(addr % 2 == 1)
	{
		//// char型でデータを取得して2bytesデータを作成する。
		//// (引数のデータアドレス+1のデータを上位byteに、
		////  引数のデータアドレスのデータを下位byteに設定する)
		// char*変数にデータアドレスを代入して行う。
		// (代入したchar*変数を使用しないと、アドレスを進める時にint型として2バイト進んでしまうため)
		addrpt = (char*)des;
		sdat = *(addrpt+1);
		sdat <<= 8;
		sdat |= *(addrpt);
	}
	/// 【アドレスが偶数番地にある場合】
	else
	{
		//// short型でデータを取得して2bytesデータを作成する。
		sdat = *((ushort *)(des));
	}
	return sdat;
}
//@[-01] 2014-10-10 奥野(追加) end

//@[A001] 2014-12-25 吉井(追加) start
/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: B/NET送信データ設定										
   ﾓｼﾞｭｰﾙ番号	: SUB7														
   機能 		: B/NET送信データを送信レジスタにセットする					
   呼出			: uchar	set_bnet_txdata(uchar txdata)						
   引数			: txdata：送信データ										
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void set_bnet_txdata(uchar txdata)
{
	SWTIMER_5US;			/// B/NET IF仕様に基づき、2クロック以上のウェイトを入れる(約3u以上)
	UCA2TXBUF = txdata;		/// 送信データをレジスタに設定する
}
//@[A001] 2014-12-25 吉井(追加) end

//@[B001] 2015-02-12 壬生(追加) start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アナログモニタ（相順）									
  ﾓｼﾞｭｰﾙ番号	: 129														
  機能 			: アナログモニタ（相順）フレーム受信時の処理を行う			
  呼出			: aMon_req_seq(uchar *frame,int *des,schar index)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  				  index		指数（ダミー）									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    アナログモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)								
 ****************************************************************************/
int	aMon_req_seq(
uchar *frame,							//受信フレーム
int *des,								//モニタデータ
schar index								//指数（ダミー）
)
{
	ushort des2byte;			///ローカルデータ：2byteデータ

	/// 2byteデータ作成
	des2byte = make_data2byte(des);
	/// データ変換
	chg_data.idat[0] = des2byte;
	/// アナログモニタの応答電文を組立てる 
	aMon_OkReplySet(index);
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: カウンタモニタ（電力量(回生))								
  ﾓｼﾞｭｰﾙ番号	: 18														
  機能 			: カウンタモニタ（電力量(回生))フレーム受信時の処理を行う	
  呼出			: int	cMon_regwh_date(uchar *frame,void *des)				
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    カウンタモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	cMon_regwh_date(
uchar *frame,							//受信フレーム
void *des								//モニタデータ
)
{
	/// データ変換 
	chg_data.ldat = com_chg_bnet_from_uart8(*((ullong *)(des)));
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: カウンタモニタ（モニタ電力量(回生))						
  ﾓｼﾞｭｰﾙ番号	: 19														
  機能 			: カウンタモニタ（モニタ電力量(回生))フレーム受信時の処理を行う
  呼出			: int	cMon_mon_regwh_date(uchar *frame,void *des)			
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    カウンタモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	cMon_mon_regwh_date(
uchar *frame,							//受信フレーム
void *des								//モニタデータ
)
{
	/// データ変換 
	chg_data.ldat = com_chg_bnet_from_uart9(DEF_CNTMON_DIV_REGW,
											DEF_CNTMON_MAG_REGW,
											*((ullong *)(des)));
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: カウンタモニタ（テストモニタ電力量(回生)1)				
  ﾓｼﾞｭｰﾙ番号	: 20														
  機能 			: カウンタモニタ（テストモニタ電力量(回生)1)フレーム受信時の処理を行う
  呼出			: int	cMon_tstmon_regwh_date1(uchar *frame,void *des)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    カウンタモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	cMon_tstmon_regwh_date1(
uchar *frame,							//受信フレーム
void *des								//モニタデータ
)
{
	/// データ変換 
	chg_data.ldat = com_chg_bnet_from_uart9(DEF_CNTMON_DIV_TESTREGW,
											DEF_CNTMON_MAG_TESTREGW,
											*((ullong *)(des)));
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: カウンタモニタ（テストモニタ電力量(回生)2)				
  ﾓｼﾞｭｰﾙ番号	: 21														
  機能 			: カウンタモニタ（テストモニタ電力量(回生)2)フレーム受信時の処理を行う
  呼出			: int	cMon_tstmon_regwh_date2(uchar *frame,void *des)		
  引数			: *frame	受信フレーム									
  				  *des		モニタデータ									
  戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
  備考			: ※単体試験時の注意事項：									
  				    入力条件desの実データサイズは、							
  				    カウンタモニタ解析テーブルの各データ格納先のサイズを参照。
  				    (intではないこともあるため)						
 ****************************************************************************/
int	cMon_tstmon_regwh_date2(
uchar *frame,							//受信フレーム
void *des								//モニタデータ
)
{
	/// データ変換 
	chg_data.ldat = com_chg_bnet_from_uart9(DEF_CNTMON_DIV_TESTWREG2,
											DEF_CNTMON_MAG_TESTWREG2,
											*((ullong *)(des)));
	///	B/NET送信フレーム格納 
	///return(PROC_BNET_SET)
	return (PROC_BNET_SET);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: カウンタセット（電力量(回生)）							
   ﾓｼﾞｭｰﾙ番号	: 5															
   機能 		: カウンタセット（電力量(回生)）フレーム受信時の処理を行う	
   呼出			: int cSet_regwhm(uchar *frame)								
   引数			: *frame	受信フレーム									
   戻り値		: 処理状態													
 					PROC_BNET_SET		B/NET送信フレーム格納				
   備考			: なし														
 ****************************************************************************/
int	cSet_regwhm(
uchar *frame					//受信フレームのポインタ
)
{
	int		lret;				///ローカルデータ：戻り値
	ullong	ldat;				///ローカルデータ：ロングデータ

	///	データ初期化 
	chg_data_init();
	///	設定データ→ワークデータ転送 
	chg_data.cdat[2] = *(frame + D4);	/// データ上位 
	chg_data.cdat[1] = *(frame + D5);	/// データ中位 
	chg_data.cdat[0] = *(frame + D6);	/// データ下位 
	/// 倍率チェック
	/// 【CT定格値 <= 250】
	if (set_mon.etr.etr1.ict <= CT_RATIO_250A)
	{
		////【設定ロングデータ ｱﾝﾄﾞ 上位4bit(倍率)マスク が 上位4bit(倍率)マスクと同じ】
		if ((chg_data.ldat & MASK_WH_VARH_MAG) == MASK_WH_VARH_MAG)
		{
			/////【設定ロングデータ ｱﾝﾄﾞ データ部マスク が 上位4bit(倍率)マスク以下】
			if ((chg_data.ldat & MASK_WH_VARH_DATA) <= WH_VARH_DATA_MAX)
			{
				ldat = com_chg_uart_from_bnet1(chg_data.ldat & MASK_WH_VARH_DATA);
				set_req_buff.mdu.mdu2.regwh_data = ldat;
				set_req_buff.mdu.set_chg[SET_MDU_REQ_MDU2] |= SET_MDU2_REG_WH_DATA;
				set_req_buff.mdu_req = REQ_ARI;
				////// 正常リプライ作成
				lret = make_reply_ok();	//////	正常リプライフレーム作成 
			}
			/////【その他】
			else
			{
				//////	設定範囲外エラーをセットする
				lret = make_reply_err(REPLY_ERR_SET);		//////	エラーリプライフレーム作成 
			}
		}
		////【その他】
		else
		{
			/////	設定範囲外エラーをセットする
			lret = make_reply_err(REPLY_ERR_SET);			/////	エラーリプライフレーム作成 
		}
	}
	///【CT定格値 ≧ 400】
	else
	{
		////【設定ロングデータ ｱﾝﾄﾞ 上位4bit(倍率)マスク が ０】
		if ((chg_data.ldat & MASK_WH_VARH_MAG) == 0)
		{
			/////【設定ロングデータ ｱﾝﾄﾞ データ部マスク が 最大値以下】
			if ((chg_data.ldat & MASK_WH_VARH_DATA) <= WH_VARH_DATA_MAX)
			{
				ldat = com_chg_uart_from_bnet1(chg_data.ldat & MASK_WH_VARH_DATA);
				set_req_buff.mdu.mdu2.regwh_data = ldat;
				set_req_buff.mdu.set_chg[SET_MDU_REQ_MDU2] |= SET_MDU2_REG_WH_DATA;
				set_req_buff.mdu_req = REQ_ARI;
				////// 正常リプライ作成
				lret = make_reply_ok();	//////	正常リプライフレーム作成 
			}
			/////【その他】
			else
			{
				//////	設定範囲外エラーをセットする
				lret = make_reply_err(REPLY_ERR_SET);		//////	エラーリプライフレーム作成 
			}
		}
		////【その他】
		else
		{
			/////	設定範囲外エラーをセットする
			lret = make_reply_err(REPLY_ERR_SET);			/////	エラーリプライフレーム作成 
		}
	}
	///return(lret)
	return (lret);
}
//@[B001] 2015-02-12 壬生(追加) end
/**************************************************************************/
/* END OF FILE                                                            */
/**************************************************************************/
