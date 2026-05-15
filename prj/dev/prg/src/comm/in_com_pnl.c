/****************************************************************/
/*																*/
/*	機種名		：電子式遮断器用MDU「計測表示ユニット」部		*/
/*				：												*/
/*	ファイル名	：in_com_pnl.c									*/
/*	処理名		：内部通信プログラム(パネルカット)				*/
/*																*/
/*	作成日		：2014-01-07 石坂								*/
/*	改定[-]		：2014-10-10 吉井、三並							*/
/*	改定[A]		：2014-11-25 荒木								*/
/*	改定[B]		：2015-02-13 三並								*/
/*	改定[C]		：2015-05-15 香川、三並							*/
/*	改定[D]		：2016-06-09 正岡、香川							*/
/*	改定[K]		：2018-06-26 三並								*/
/*																*/
/****************************************************************/
/********************************************************************/
/*	＜改定履歴＞													*/
/*	[-]：シス仕(LND-B1016、LND-B1016-A)対応							*/
/*	[-05] シス仕改定A対応(EEPROMマップ変更、[A5])					*/
/*	[-10] 流用元からの変更(表示機能)								*/
/*	[-11] シス仕改定A対応											*/
/*		(表示機能、[A3][A11][A12][A13][A14][A15][A17][A19][A20][A24])*/
/*	[-80] 流用元からの変更(内部通信)								*/
/*	[-90] 流用元からの変更(I2C通信)									*/
/*																	*/
/*	<組合わせ試験不具合による改定>									*/
/*	[A]：シス仕(LND-B1016-A)、外仕(LND-E1017-A)対応					*/
/*	[A102] 表示方向による不要な判定不具合修正						*/
/*		   [障害通知書番号：NS00214]								*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[B]：シス仕(LND-B1016-B)対応									*/
/*	[B027] ：本体変更時にFSELを初期化する。							*/
/*	[B040] ：FRAM二重化対応											*/
/*																	*/
/*	<システム試験障害・組合せ試験障害による改定>					*/
/*	[C]：シス仕(LND-B1016-C)対応									*/
/*	[C102] 内部通信のコマンドバージョン不一致時の動作。				*/
/*			[障害通知書番号：N00051]								*/
/*	[C103] FREE_S設定F-RAM記憶不具合修正							*/
/*			[障害通知書番号：NS00237]								*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[D]：シス仕(LND-B1016-D)対応									*/
/*	[D002] ：メインメニュー画面でMENUを押下で						*/
/*			 計測画面に戻るように変更								*/
/*	[D006] ：LCDの反転表示機能を追加								*/
/*	[D033] ：警報バックライト設定を追加								*/
/*	[D090] ：白色/赤色LED 輝度調整値の初期値を3から4に変更			*/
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
#include	"in_com.h"

/********************************************************************/
/*					マクロ宣言部									*/
/********************************************************************/
// ポート番号
enum {
	PORT_NO_1 = 1,								// ポート１
	PORT_NO_2,									// ポート２
	PORT_NO_3,									// ポート３
	PORT_NO_4,									// ポート４
	PORT_NO_5,									// ポート５
	PORT_NO_6,									// ポート６
	PORT_NO_7,									// ポート７
	PORT_NO_8									// ポート８
};


// 設定コマンド(個別スルーテスト用コマンド)のデータ部構造体
typedef	struct	_SETCMD_REQ {
	ushort	set_chg;				// 変更要求データ
//@ [-05] 2014-10-30 変更(三並) start
//@	ushort	chg_data[16];			// 変更データ
	ushort	chg_data[23];			// 変更データ
//@ [-05] 2014-10-30 変更(三並) end
} SETCMD_REQ;

// 変更要求データ
#define	SET_CONTRAST		((ushort)0x0001)	// コントラスト調整値
#define	SET_DIRECTIN		((ushort)0x0002)	// 表示方向設定値
#define	SET_LCDBL			((ushort)0x0004)	// バックライト点灯方式設定
//@ [D006] 2016-06-10 追加(正岡) start
#define	SET_REV_BW			((ushort)0x0008)	// LCD反転表示設定値
//@ [D006] 2016-06-10 追加(正岡) end
#define	SET_BR_W			((ushort)0x0010)	// 白色LED輝度調整値
#define	SET_BR_R			((ushort)0x0020)	// 赤色LED輝度調整値
//@ [D033] 2016-07-19 追加(三並) start
#define	SET_AL_BL			((ushort)0x0040)	// 警報バックライト設定値
//@ [D033] 2016-07-19 追加(三並) end
#define	SET_DIPS_STATUS_H	((ushort)0x0100)	// 表示状態記憶値：上位
#define	SET_DIPS_STATUS_L	((ushort)0x0200)	// 表示状態記憶値：下位
#define	SET_BEF_MODEL_H		((ushort)0x0400)	// 前回機種情報値：上位
#define	SET_BEF_MODEL_L		((ushort)0x0800)	// 前回機種情報値：下位
#define	SET_ERR				((ushort)0x1000)	// エラー発生情報
//@ [-05] 2014-10-30 追加(三並) start
#define	SET_ITEM_S			((ushort)0x4000)	// ITEM_S設定値
#define	SET_FREE_S			((ushort)0x8000)	// FREE_S設定値
//@ [-05] 2014-10-30 追加(三並) end

//@ [-05] 2014-10-30 変更(三並) start
//@ #define		SET_REQ_MASK 	(SET_CONTRAST | SET_DIRECTIN | SET_LCDBL | SET_BR_W | SET_BR_R | SET_DIPS_STATUS_H | SET_DIPS_STATUS_L | SET_BEF_MODEL_H | SET_BEF_MODEL_L | SET_ERR )
//@ [D006] 2016-06-10 変更(正岡) start
//@#define		SET_REQ_MASK 	(SET_CONTRAST | SET_DIRECTIN | SET_LCDBL | SET_BR_W | \
//@							 SET_BR_R | SET_DIPS_STATUS_H | SET_DIPS_STATUS_L | SET_BEF_MODEL_H | \
//@							 SET_BEF_MODEL_L | SET_ERR | SET_ITEM_S | SET_FREE_S )
//@ [D033] 2016-07-19 変更(三並) start
//@#define		SET_REQ_MASK 	(SET_CONTRAST | SET_DIRECTIN | SET_LCDBL | SET_REV_BW | SET_BR_W | \
//@							 SET_BR_R | SET_DIPS_STATUS_H | SET_DIPS_STATUS_L | SET_BEF_MODEL_H | \
//@							 SET_BEF_MODEL_L | SET_ERR | SET_ITEM_S | SET_FREE_S )
#define		SET_REQ_MASK 	( SET_CONTRAST | SET_DIRECTIN | SET_LCDBL | SET_REV_BW | SET_BR_W | SET_BR_R | \
							  SET_AL_BL | SET_DIPS_STATUS_H | SET_DIPS_STATUS_L | SET_BEF_MODEL_H | \
							  SET_BEF_MODEL_L | SET_ERR | SET_ITEM_S | SET_FREE_S )
//@ [D033] 2016-07-19 変更(三並) end
//@ [D006] 2016-06-10 変更(正岡) end
//@ [-05] 2014-10-30 変更(三並) end

// 変更データインデックス
enum {
	SET_IDX_CONTRAST = 0,								// コントラスト調整値
	SET_IDX_DIRECTIN,									// 表示方向設定値
	SET_IDX_LCDBL,										// バックライト点灯方式設定
//@ [D006] 2016-06-10 変更(正岡) start
//@	SET_IDX_3,											// (未使用)
	SET_IDX_REV_BW,										// LCD反転表示設定値
//@ [D006] 2016-06-10 変更(正岡) end
	SET_IDX_BR_W,										// 白色LED輝度調整値
	SET_IDX_BR_R,										// 赤色LED輝度調整値
//@ [D033] 2016-07-19 変更(三並) start
//@	SET_IDX_6,											// (未使用)
	SET_IDX_AL_BL,										// 警報バックライト設定値
//@ [D033] 2016-07-19 変更(三並) end
	SET_IDX_7,											// (未使用)
	SET_IDX_DIPS_STATUS_H,								// 表示状態記憶値：上位
	SET_IDX_DIPS_STATUS_L,								// 表示状態記憶値：下位
	SET_IDX_BEF_MODEL_H,								// 前回機種情報値：上位
	SET_IDX_BEF_MODEL_L,								// 前回機種情報値：下位
	SET_IDX_ERR,										// エラー発生情報
	SET_IDX_13,											// (未使用)
//@ [-05] 2014-10-30 変更(三並) start
//@	SET_IDX_14,											// (未使用)
//@	SET_IDX_15											// (未使用)
	SET_IDX_ITEM_S,										// ITEM_S設定値
	SET_IDX_FREE_S										// FREE_S設定値
//@ [-05] 2014-10-30 追加(三並) end
};

/************************************************/
/*		タイマ関連(表示特有のものを定義)		*/
/************************************************/
#define		TIMEOUT_RESET		((ushort) (10+1))		// 試験モード終了タイムアウト（10ms）

/************************************************/
/*		通信制御関連(表示特有のものを定義)		*/
/************************************************/
//@ [B040] 2015-02-13 変更(三並)start
//@#define		COM_TEST_EEPROM_WR_LEN_5	(5)				// 5byte
//@#define		COM_TEST_EEPROM_WR_LEN_6	(6)				// 6byte
//@#define		COM_TEST_EEPROM_WR_LEN_8	(8)				// 8byte
//@#define		COM_TEST_EEPROM_WR_LEN_12	(12)			// 12byte
//@//@ [-05] 2014-10-30 追加(三並) start
//@#define		COM_SET_CMD_LEN_36			(36)			// 36byte
//@#define		COM_SET_CMD_LEN_50			(50)			// 50byte
//@//@ [-05] 2014-10-30 追加(三並) end
#define		COM_TEST_EEPROM_WR_LEN_6	(6)				// 6byte
#define		COM_TEST_EEPROM_WR_LEN_7	(7)				// 7byte
#define		COM_TEST_EEPROM_WR_LEN_9	(9)				// 9byte
#define		COM_TEST_EEPROM_WR_LEN_13	(13)			// 13byte
//@ [B040] 2015-02-13 変更(三並)end

// FRAM最大使用領域
//@ [B040] 2015-02-13 変更(三並)start
//@#define		EEPROM_MAX				((uchar)4)
#define		EEPROM_MAX				(EEP_ALL_PAGE)
//@ [B040] 2015-02-13 変更(三並)end
//	電文フォーマット
#define		TEST_START				((ushort)0x1234)	// 調整／試験 モード移行
#define		TEST_END				((ushort)0xffff)	// 調整／試験 終了

#define		LCD_ORD_PATTERN_1		((ushort)0x0000)	// パターン１表示 
#define		LCD_ORD_PATTERN_2		((ushort)0x0001)	// パターン２表示 

#define		ETR1_IAF_MASK			((ushort)0x000F)	// ETR1：アンペアフレームマスク値 

/********************************************************************/
/*      			外部関数宣言部                                  */
/********************************************************************/
extern	void	lcd_contrast(uchar contrast);								// コントラスト調整処理						<Z.112>
extern	void	lcd_directn(uchar dire);									// 表示方向設定値処理						<Z.113>
//@[-90] 2014-10-24 変更(吉川) start
//@extern	char 	i2c_com(ushort type);										// I2C通信プログラム						<1.1>
extern	char 	i2c_com(void);												// I2C通信プログラム						<1.1>
//@[-90] 2014-10-24 変更(吉川) end
//@ [D002] 2016-06-21 追加(香川)start
extern	void	init_dispsts_meter_lcd(void);								// LCD表示状態初期化関数					<A.49>
//@ [D002] 2016-06-21 追加(香川)end

/********************************************************************/
/*                  内部関数宣言部  （プロトタイプ宣言）            */
/********************************************************************/
static	void	emg_data_chk(void);											// 事故情報通報処理							<COM.PNL.1.1>
static	void	emg_data_ana(void);											// 事故データ解析処理						<COM.PNL.1.1.1>
static	uchar	emg_data_calc(void);										// 事故電流算出処理							<COM.PNL.1.1.1.1>
static	void	com_data_chk(void);											// 通信処理									<COM.PNL.1.2>
static	void	in_com_idle(void);											// アイドル通信処理							<COM.PNL.1.2.1>
static	void	in_com_odrf(void);											// オーダフレーム解析						<COM.PNL.1.2.2>
static	uchar	in_com_odrf_ana(void);										// オーダフレーム解析処理					<COM.PNL.1.2.2.1>
static	uchar	in_com_odrf_ana_ft_da(void);								// ヘッダフレーム解析						<COM.PNL.1.2.2.1.1>
static	uchar	in_com_odrf_ana_cmd_data(void);								// コマンド解析処理							<COM.PNL.1.2.2.1.2>
//@[-80] 2014-10-11 吉井(追加) start
static	void	update_format_info(uchar cmdpos, uchar info);				// フォーマット更新処理						<COM.PNL.1.2.2.1.2.1>
//@[-80] 2014-10-11 吉井(追加) end
static	uchar	ana_len_test_eep_wr(void);									// FRAMデータ書込み要求データ長解析処理		<COM.PNL.1.2.2.1.2.1>
//@[B040]2015-02-27 削除(三並) start
//@//@ [-05] 2014-10-30 追加(三並) start
//@static	uchar	ana_len_cmd_set(void);										// 設定要求コマンドデータ長解析処理			<COM.PNL.1.2.2.1.2.2>
//@//@ [-05] 2014-10-30 追加(三並) end
//@[B040]2015-02-27 削除(三並) end
//@[C102] 2015-05-15 追加(香川) start
static	uchar	in_com_check_cmd(const uchar cmd_no, const uchar length, const uchar isSpecialFormat);
																			// コマンドチェック処理						<COM.PNL.1.2.2.1.2.3>
//@[C102] 2015-05-15 追加(香川) end
static	void	in_com_wait_repf(void);										// リプライフレーム送信待ち					<COM.PNL.1.2.3>
static	uchar	in_com_odrf_ana_cmd_moni_attr(void);						// 属性モニタ交信処理						<COM.PNL.1.2.3.1>
static	uchar	in_com_odrf_ana_cmd_moni_alrm(void);						// 警報データ通報処理						<COM.PNL.1.2.3.2>
static	uchar	in_com_odrf_ana_cmd_moni_etr(void);							// 設定データ(ETR)通報処理					<COM.PNL.1.2.3.3>
static	void	in_com_disp_ini(void);										// 表示データ初期化処理						<COM.PNL.1.2.3.3.1>
static	void	in_com_etrreq_end(void);									// ETR設定要求送信完了確認					<COM.PNL.1.2.3.3.2>
static	uchar	in_com_odrf_ana_cmd_moni_mdu(void);							// 設定データ(MDU)通報処理					<COM.PNL.1.2.3.4>
static	void	in_com_mdureq_end(void);									// MDU設定要求送信完了確認					<COM.PNL.1.2.3.4.1>
static	uchar	in_com_odrf_ana_cmd_moni_mdu_val(void);						// 計測データ(MDU現在値)通報処理			<COM.PNL.1.2.3.5>
static	uchar	in_com_odrf_ana_cmd_moni_mdu_max(void);						// 計測データ(MDU最大値)通報処理			<COM.PNL.1.2.3.6>
static	uchar	in_com_odrf_ana_cmd_moni_mdu_etrnv(void);					// 計測データ(ETR/NV)通報処理				<COM.PNL.1.2.3.7>
static	uchar	in_com_odrf_ana_cmd_moni_attrmon(void);						// 属性モニタ処理							<COM.PNL.1.2.3.8>
static	uchar	in_com_odrf_ana_cmd_moni_portmon(void);						// ポート状態モニタ処理						<COM.PNL.1.2.3.9>
static	uchar	in_com_odrf_ana_cmd_moni_start(void);						// 起動開始通報処理							<COM.PNL.1.2.3.10>
static	uchar	in_com_odrf_ana_cmd_set_etr_req(void);						// 設定変更要求(ETR)交信処理				<COM.PNL.1.2.3.11>
static	uchar	in_com_odrf_ana_cmd_set_mdu_req(void);						// 設定変更要求(MDU)交信処理				<COM.PNL.1.2.3.12>
static	uchar	in_com_odrf_ana_cmd_set_eeprom(void);						// 子局個別試験処理							<COM.PNL.1.2.3.13>
static	uchar	in_com_odrf_ana_cmd_set_port(void);							// ポート状態設定処理						<COM.PNL.1.2.3.14>

static	uchar	in_com_odrf_ana_cmd_set(void);								// 設定コマンド処理							<COM.PNL.1.2.3.15>
static	uchar	in_com_odrf_ana_cmd_set_ana(void);							// 設定コマンド解析処理						<COM.PNL.1.2.3.15.1>
static	uchar	in_com_contrast_chk(SETCMD_REQ *setcmd_req);				// コントラスト調整値範囲チェック処理		<COM.PNL.1.2.3.15.1.1>
static	uchar	in_com_directin_chk(SETCMD_REQ *setcmd_req);				// 表示方向設定値範囲チェック処理			<COM.PNL.1.2.3.15.1.2>
static	uchar	in_com_lcdbl_chk(SETCMD_REQ *setcmd_req);					// バックライト点灯方式設定範囲チェック処理	<COM.PNL.1.2.3.15.1.3>
static	uchar	in_com_br_w_chk(SETCMD_REQ *setcmd_req);					// 白色LED輝度調整値範囲チェック処理		<COM.PNL.1.2.3.15.1.4>
static	uchar	in_com_br_r_chk(SETCMD_REQ *setcmd_req);					// 赤色LED輝度調整値範囲チェック処理		<COM.PNL.1.2.3.15.1.5>
static	uchar	in_com_dips_status_chk(SETCMD_REQ *setcmd_req);				// 表示状態記憶値範囲チェック処理			<COM.PNL.1.2.3.15.1.6>
static	uchar	in_com_bef_model_chk(SETCMD_REQ *setcmd_req);				// 前回機種情報値範囲チェック処理			<COM.PNL.1.2.3.15.1.7>
static	uchar	in_com_err_chk(SETCMD_REQ *setcmd_req);						// エラー発生情報範囲チェック処理			<COM.PNL.1.2.3.15.1.8>
//@ [-05] 2014-10-30 追加(三並) start
static	uchar	in_com_ItemS_chk(SETCMD_REQ *setcmd_req);					// ITEM_S設定値範囲チェック処理				<COM.PNL.1.2.3.15.1.9>
static	uchar	in_com_FreeS_chk(SETCMD_REQ *setcmd_req);					// FREE_S設定値範囲チェック処理				<COM.PNL.1.2.3.15.1.10>
//@ [-05] 2014-10-30 追加(三並) end
//@ [D006] 2016-06-10 追加(正岡) start
static	uchar	in_com_rev_bw_chk(SETCMD_REQ *setcmd_req);					// LCD反転表示設定値範囲チェック処理		<COM.PNL.1.2.3.15.1.11>
//@ [D006] 2016-06-10 追加(正岡) end
//@ [D033] 2016-07-19 追加(三並) start
static	uchar	in_com_al_bl_chk(SETCMD_REQ *setcmd_req);					// 警報バックライト設定値範囲チェック処理	<COM.PNL.1.2.3.15.1.12>
//@ [D033] 2016-07-19 追加(三並) end
static	uchar	in_com_odrf_ana_cmd_set_dat_set(void);						// 設定コマンドデータ設定処理				<COM.PNL.1.2.3.15.2>
static	uchar	in_com_contrast_set(SETCMD_REQ *setcmd_req);				// コントラスト調整値データ設定処理			<COM.PNL.1.2.3.15.2.1>
static	uchar	in_com_directin_set(SETCMD_REQ *setcmd_req);				// 表示方向設定値データ設定処理				<COM.PNL.1.2.3.15.2.2>
static	uchar	in_com_lcdbl_set(SETCMD_REQ *setcmd_req);					// バックライト点灯方式設定データ設定処理	<COM.PNL.1.2.3.15.2.3>
static	uchar	in_com_br_w_set(SETCMD_REQ *setcmd_req);					// 白色LED輝度調整値データ設定処理			<COM.PNL.1.2.3.15.2.4>
static	uchar	in_com_br_r_set(SETCMD_REQ *setcmd_req);					// 赤色LED輝度調整値データ設定処理			<COM.PNL.1.2.3.15.2.5>
static	uchar	in_com_dips_status_set(SETCMD_REQ *setcmd_req);				// 表示状態記憶値データ設定処理				<COM.PNL.1.2.3.15.2.6>
static	uchar	in_com_bef_model_set(SETCMD_REQ *setcmd_req);				// 前回機種情報値データ設定処理				<COM.PNL.1.2.3.15.2.7>
static	uchar	in_com_err_set(SETCMD_REQ *setcmd_req);						// エラー発生情報データ設定処理				<COM.PNL.1.2.3.15.2.8>
//@ [-05] 2014-10-30 追加(三並) start
static	uchar	in_com_ItemS_set(SETCMD_REQ *setcmd_req);					// ITEM_S設定値データ設定処理				<COM.PNL.1.2.3.15.2.9>
static	uchar	in_com_FreeS_set(SETCMD_REQ *setcmd_req);					// FREE_S設定値データ設定処理				<COM.PNL.1.2.3.15.2.10>
//@ [-05] 2014-10-30 追加(三並) end
//@ [D006] 2016-06-10 追加(正岡) start
static	uchar	in_com_rev_bw_set(SETCMD_REQ *setcmd_req);					// LCD反転表示設定値設定処理				<COM.PNL.1.2.3.15.2.11>
//@ [D006] 2016-06-10 追加(正岡) end
//@ [D033] 2016-07-19 追加(三並) start
static	uchar	in_com_al_bl_set(SETCMD_REQ *setcmd_req);					// 警報バックライト設定値設定処理			<COM.PNL.1.2.3.15.2.12>
//@ [D033] 2016-07-19 追加(三並) end
static	uchar	in_com_odrf_ana_cmd_test_mode_req(void);					// 調整／試験(モード移行／終了)処理			<COM.PNL.1.2.3.16>
static	uchar	in_com_odrf_ana_cmd_test_mode_ana(void);					// 調整／試験コマンド解析処理				<COM.PNL.1.2.3.16.1>
static	uchar	in_com_odrf_ana_cmd_test_lcd_disp(void);					// LCD表示テスト処理						<COM.PNL.1.2.3.17>
//@[B040]2015-02-26 変更(三並) start
//@static	uchar	in_com_odrf_ana_cmd_test_eep_rd(void);						// FRAMデータ読出し要求処理					<COM.PNL.1.2.3.18>
//@static	uchar	in_com_odrf_ana_cmd_test_eep_rd_ana(void);					// FRAMデータ読出し要求コマンド解析処理		<COM.PNL.1.2.3.18.1>
//@static	uchar	in_com_odrf_ana_cmd_test_eep_wr(void);						// FRAMデータ書込み要求処理					<COM.PNL.1.2.3.19>
//@static	uchar	in_com_odrf_ana_cmd_test_eep_wr_ana(void);					// FRAMデータ書込み要求コマンド解析処理		<COM.PNL.1.2.3.19.1>
static	uchar	in_com_odrf_ana_cmd_test_eep_rd_ex(void);					// FRAMデータ読出し要求処理(拡張)			<COM.PNL.1.2.3.18.2>
static	uchar	in_com_odrf_ana_cmd_test_eep_rd_ana_ex(void);				// FRAMデータ読出し要求コマンド解析処理(拡張)<COM.PNL.1.2.3.18.3>
static	uchar	in_com_odrf_ana_cmd_test_eep_wr_ex(void);					// FRAMデータ書込み要求処理(拡張)			<COM.PNL.1.2.3.19.2>
static	uchar	in_com_odrf_ana_cmd_test_eep_wr_ana_ex(void);				// FRAMデータ書込み要求コマンド解析処理(拡張)<COM.PNL.1.2.3.19.3>
//@[B040]2015-02-26 追加(三並) end
static	void	in_com_odrf_ana_cmd_rep_attrmon_test(void);					// 属性モニタリプライ受信処理				<COM.PNL.1.2.3.20>

static	void	in_com_make_repf(void);										// リプライフレーム作成						<COM.PNL.1.2.4>
static	void	in_com_make_port_data(void);								// ポート状態データ作成						<COM.PNL.1.2.4.1>
static	void	in_com_tx_repf(void);										// リプライフレーム送信						<COM.PNL.1.2.5>
static	void	set_req_reset(void);										// 設定要求リセット処理						<A.1>
static	void	set_alrm_data(uchar offs);									// 警報データ設定処理						<A.2>
static	void	make_header(void);											// リプライヘッダ作成						<A.3>
static	void	make_footer(void);											// リプライフッタ作成						<A.4>
static	void	set_error_timer(void);										// 異常表示タイマ設定処理					<A.5>
//@[B040]2015-02-26 変更(三並) start
//@static	uchar	eeprom_wr_order_area(uchar adr, uchar byte, uchar *pdata);	// FRAM指定領域書込み処理					<A.6>
static	uchar	eeprom_wr_order_area(ushort adr, uchar byte, uchar *pdata);	// FRAM指定領域書込み処理					<A.6>
//@[B040]2015-02-26 変更(三並) end

/********************************************************************/
/*					プログラム間共通データ外部参照宣言部			*/
/********************************************************************/

/********************************************************************/
/*					モジュール間共通データ							*/
/********************************************************************/
//	内部変数構造体 

////////////////////////////////
// モード情報構造体
////////////////////////////////
typedef	struct	_D_MODE {			// モード情報
	uchar	active_mode;			// 有効モード情報
	uchar	test_end_req;			// 試験モード終了要求
} D_MODE;

__no_init	static	D_MODE			mode;				//	モード情報

//@[C102] 2015-05-15 追加(香川) start
static	uchar	isVersionError;							// 内部通信バージョンエラー
//@[C102] 2015-05-15 追加(香川) end

/********************************************************************/
/*					テーブル宣言部									*/
/********************************************************************/
//===================================================
//	属性
//		・本体表示（パネルカット内表示）：'D1'
//		・大形表示（外部表示）			：'D2'
//===================================================
static const uchar	attribute_tbl[2][2] = {
	{'1','D'},
	{'2','D'}
};


//	スレーブ通信処理テーブル 
static const incom_fun incom_slave_tbl[] = {	//	内部通信通信ステータス		実行モジュール 
	&in_com_idle,								//	0:アイドル					アイドル通信処理
	&in_com_odrf,								//	1:オーダーフレーム解析		オーダーフレーム解析
	&in_com_wait_repf,							//	2:リプライフレーム送信待ち	リプライフレーム送信待ち
	&in_com_make_repf,							//	3:リプライフレーム作成		リプライフレーム作成
	&in_com_tx_repf								//	4:リプライフレーム送信		リプライフレーム送信
};

//@[-80] 2014-10-11 吉井(変更) start
//@//	データ部解析テーブル構造体 
//@typedef uchar (*act_m)(void);
//@typedef struct _SL_ORD_F_CHK {
//@	uchar		cmd;							// コマンド
//@	uchar		chk_sub;						// D1,D2コマンドあり(ON:あり,OFF:なし)
//@	uchar		d1_cmd;							// D1コマンド(必要ない場合は00ｈとする)
//@	uchar		d2_cmd;							// D2コマンド(必要ない場合は00ｈとする)
//@	uchar		len;							// データ長 
//@	uchar		reserve;						// 予備 
//@	act_m		len_chk_adr;					// データ長解析処理モジュール 
//@	act_m		m_adr;							// 処理モジュール 
//@} SL_ORD_F_CHK;
//@
//@#define		SLV_CMD_NUM		((uchar)19)
//@
//@static const SL_ORD_F_CHK slv_ordf_tbl[SLV_CMD_NUM] = {
//@	{	0x01,OFF,0x00,0x00,0x00,0,NULL			,&in_com_odrf_ana_cmd_moni_attr				},	// 属性モニタ交信処理
//@	{	0x11,OFF,0x00,0x00,0x00,0,NULL			,&in_com_odrf_ana_cmd_moni_start			},	// 起動開始通報処理
//@	{	0x21,OFF,0x00,0x00,0x06,0,NULL			,&in_com_odrf_ana_cmd_moni_alrm				},	// 警報データ通報処理
//@	{	0x31,OFF,0x00,0x00,0x4A,0,NULL			,&in_com_odrf_ana_cmd_moni_etr				},	// 設定データ(ETR)通報処理
//@	{	0x36,OFF,0x00,0x00,0x14,0,NULL			,&in_com_odrf_ana_cmd_moni_mdu				},	// 設定データ(MDU)通報処理
//@	{	0x41,OFF,0x00,0x00,0xD0,0,NULL			,&in_com_odrf_ana_cmd_moni_mdu_val			},	// 計測データ(MDU現在値)通報処理
//@	{	0x42,OFF,0x00,0x00,0xCE,0,NULL			,&in_com_odrf_ana_cmd_moni_mdu_max			},	// 計測データ(MDU最大値)通報処理
//@	{	0x49,OFF,0x00,0x00,0x2E,0,NULL			,&in_com_odrf_ana_cmd_moni_mdu_etrnv		},	// 計測データ(ETR/NV)通報処理
//@	{	0xA3,OFF,0x00,0x00,0x00,0,NULL			,&in_com_odrf_ana_cmd_set_etr_req			},	// 設定変更要求(ETR)交信処理
//@	{	0xA6,OFF,0x00,0x00,0x00,0,NULL			,&in_com_odrf_ana_cmd_set_mdu_req			},	// 設定変更要求(MDU)交信処理
//@	{	0xB2,ON, 0x01,0x01,0x02,0,NULL			,&in_com_odrf_ana_cmd_moni_attrmon			},	// 属性モニタ処理
//@	{	0xB2,ON, 0x01,0x61,0x03,0,NULL			,&in_com_odrf_ana_cmd_moni_portmon			},	// ポート状態モニタ処理
//@	{	0xC2,ON, 0x11,0x01,0x24,0,NULL			,&in_com_odrf_ana_cmd_set					},	// 設定コマンド処理
//@	{	0xC2,ON, 0x11,0x61,0x04,0,NULL			,&in_com_odrf_ana_cmd_set_port				},	// ポート状態設定処理
//@	{	0xC2,ON, 0x14,0x01,0x04,0,NULL			,&in_com_odrf_ana_cmd_test_mode_req			},	// 調整／試験(モード移行／終了)処理
//@	{	0xC2,ON, 0x51,0x01,0x02,0,NULL			,&in_com_odrf_ana_cmd_set_eeprom			},	// 子局個別試験処理
//@	{	0xC2,ON, 0x51,0x04,0x04,0,NULL			,&in_com_odrf_ana_cmd_test_lcd_disp			},	// LCD表示テスト処理
//@	{	0xC2,ON, 0x51,0x06,0x04,0,NULL			,&in_com_odrf_ana_cmd_test_eep_rd			},	// FRAMデータ読出し要求処理
//@	{	0xC2,ON, 0x51,0x07,0x04,0,&ana_len_test_eep_wr	,&in_com_odrf_ana_cmd_test_eep_wr	} 	// FRAMデータ書込み要求処理
//@};
enum {
	SLV_CMD_MONI_ATTR = 0,																				// 属性モニタ交信
	SLV_CMD_MONI_START,																					// 起動開始通報処理
	SLV_CMD_MONI_ALRM,																					// 警報データ通報処理
	SLV_CMD_MONI_ETR,																					// 設定データ(ETR)通報処理
	SLV_CMD_MONI_MDU,																					// 設定データ(MDU)通報処理
	SLV_CMD_MONI_MDU_VAL,																				// 計測データ(MDU現在値)通報処理
	SLV_CMD_MONI_MDU_MAX,																				// 計測データ(MDU最大値)通報処理
	SLV_CMD_MONI_MDU_ETRNV,																				// 計測データ(ETR/NV)通報処理
	SLV_CMD_SET_ETR_REQ,																				// 設定変更要求(ETR)交信処理
	SLV_CMD_SET_MDU_REQ,																				// 設定変更要求(MDU)交信処理
	SLV_CMD_MONI_ATTRMON,																				// 属性モニタ処理
	SLV_CMD_MONI_PORTMON,																				// ポート状態モニタ処理
	SLV_CMD_SET,																						// 設定コマンド処理
	SLV_CMD_SET_PORT,																					// ポート状態設定処理
	SLV_CMD_TEST_MODE_REQ,																				// 調整／試験(モード移行／終了)処理
	SLV_CMD_SET_EEPROM,																					// 子局個別試験処理
	SLV_CMD_TEST_LCD_DISP,																				// LCD表示テスト処理
	SLV_CMD_TEST_EEP_RD,																				// FRAMデータ読出し要求処理
	SLV_CMD_TEST_EEP_WR, 																				// FRAMデータ書込み要求処理
	SLV_CMD_NUM
};
static const SL_ORD_F_CHK slv_ordf_tbl[SLV_CMD_NUM] = {
	{	0x01,OFF,0x00,0x00,0x00,0x00,NULL					,&in_com_odrf_ana_cmd_moni_attr			},	// 属性モニタ交信処理
	{	0x11,OFF,0x00,0x00,0x00,0x00,NULL					,&in_com_odrf_ana_cmd_moni_start		},	// 起動開始通報処理
	{	0x21,OFF,0x00,0x00,0x06,0x06,NULL					,&in_com_odrf_ana_cmd_moni_alrm			},	// 警報データ通報処理
	{	0x31,OFF,0x00,0x00,0x4A,0x4A,NULL					,&in_com_odrf_ana_cmd_moni_etr			},	// 設定データ(ETR)通報処理
	{	0x36,OFF,0x00,0x00,0x14,0x14,NULL					,&in_com_odrf_ana_cmd_moni_mdu			},	// 設定データ(MDU)通報処理
	{	0x41,OFF,0x00,0x00,0xD0,0xDA,NULL					,&in_com_odrf_ana_cmd_moni_mdu_val		},	// 計測データ(MDU現在値)通報処理
	{	0x42,OFF,0x00,0x00,0xCE,0xD4,NULL					,&in_com_odrf_ana_cmd_moni_mdu_max		},	// 計測データ(MDU最大値)通報処理
	{	0x49,OFF,0x00,0x00,0x2E,0x2E,NULL					,&in_com_odrf_ana_cmd_moni_mdu_etrnv	},	// 計測データ(ETR/NV)通報処理
	{	0xA3,OFF,0x00,0x00,0x00,0x00,NULL					,&in_com_odrf_ana_cmd_set_etr_req		},	// 設定変更要求(ETR)交信処理
	{	0xA6,OFF,0x00,0x00,0x00,0x00,NULL					,&in_com_odrf_ana_cmd_set_mdu_req		},	// 設定変更要求(MDU)交信処理
	{	0xB2,ON, 0x01,0x01,0x02,0x02,NULL					,&in_com_odrf_ana_cmd_moni_attrmon		},	// 属性モニタ処理
	{	0xB2,ON, 0x01,0x61,0x03,0x03,NULL					,&in_com_odrf_ana_cmd_moni_portmon		},	// ポート状態モニタ処理
//@ [-05] 2014-10-30 変更(三並) start
//@	{	0xC2,ON, 0x11,0x01,0x24,0x24,NULL					,&in_com_odrf_ana_cmd_set				},	// 設定コマンド処理
//@[B040]2015-02-25 変更(三並) start
//@	{	0xC2,ON, 0x11,0x01,0x24,0x24,&ana_len_cmd_set		,&in_com_odrf_ana_cmd_set				},	// 設定コマンド処理
	{	0xC2,ON, 0x11,0x01,0x32,0x32,NULL					,&in_com_odrf_ana_cmd_set				},	// 設定コマンド処理
//@[B040]2015-02-25 変更(三並) end
//@ [-05] 2014-10-30 変更(三並) end
	{	0xC2,ON, 0x11,0x61,0x04,0x04,NULL					,&in_com_odrf_ana_cmd_set_port			},	// ポート状態設定処理
	{	0xC2,ON, 0x14,0x01,0x04,0x04,NULL					,&in_com_odrf_ana_cmd_test_mode_req		},	// 調整／試験(モード移行／終了)処理
	{	0xC2,ON, 0x51,0x01,0x02,0x02,NULL					,&in_com_odrf_ana_cmd_set_eeprom		},	// 子局個別試験処理
	{	0xC2,ON, 0x51,0x04,0x04,0x04,NULL					,&in_com_odrf_ana_cmd_test_lcd_disp		},	// LCD表示テスト処理
//@[B040]2015-02-26 変更(三並) start
//@	{	0xC2,ON, 0x51,0x06,0x04,0x04,NULL					,&in_com_odrf_ana_cmd_test_eep_rd		},	// FRAMデータ読出し要求処理
//@	{	0xC2,ON, 0x51,0x07,0x04,0x04,&ana_len_test_eep_wr	,&in_com_odrf_ana_cmd_test_eep_wr		} 	// FRAMデータ書込み要求処理
	{	0xC2,ON, 0x51,0x08,0x05,0x05,NULL					,&in_com_odrf_ana_cmd_test_eep_rd_ex	},	// FRAMデータ読出し要求処理(拡張)
	{	0xC2,ON, 0x51,0x09,0x05,0x05,&ana_len_test_eep_wr	,&in_com_odrf_ana_cmd_test_eep_wr_ex	}	// FRAMデータ書込み要求処理(拡張)
//@[B040]2015-02-26 変更(三並) end


};
__no_init	static	uchar		fmtinfo[SLV_CMD_NUM];													// フォーマット情報
//@[-80] 2014-10-11 吉井(変更) end

//@[-80] 2014-10-11 吉井(変更) start
//@static const REP_DATA req_send_data_tbl[] = {
//@	{	0, 		0,   	0   	},				// リプライなし
//@	{	13,		0x03,	0x01	},				// 属性モニタリプライ
//@	{	13,		0x03,	0xb2	},				// 属性モニタリプライ
//@	{	11,		0x01,	0xb2	},				// ポート状態モニタリプライ
//@	{	10,		0x00,	0x06	},				// ACK電文
//@	{	11,		0x01,	0x15	},				// NACK電文
//@	{	10,		0x00,	0xa3	},				// 設定データ(ETR/NV)：設定要求なし
//@	{	66,		0x38,	0xa3	},				// 設定データ(ETR/NV)：設定要求あり
//@	{	10,		0x00,	0xa6	},				// 設定データ(MDU)：設定要求なし
//@	{	60,		0x32,	0xa6	},				// 設定データ(MDU)：設定要求あり
//@	{	10,		0x00,	0x07	},				// ACK電文（個別スルーテスト用）
//@	{	11,		0x01,	0x16	},				// NACK電文（個別スルーテスト用）
//@	{	10,		0x02,	0xc2	}				// FRAMデータ読出し要求リプライ	※送信バイト数は、データ数を除いた数値（可変のため）
//@};
static const REP_DATA req_send_data_tbl[] = {
	{	0,		0,   	0,		0,		0   	},		// リプライなし
	{	13,		0x03,	13,		0x03,	0x01	},		// 属性モニタリプライ
	{	13,		0x03,	13,		0x03,	0xb2	},		// 属性モニタリプライ
	{	11,		0x01,	11,		0x01,	0xb2	},		// ポート状態モニタリプライ
	{	10,		0x00,	10,		0x00,	0x06	},		// ACK電文
	{	11,		0x01,	11,		0x01,	0x15	},		// NACK電文
	{	10,		0x00,	10,		0x00,	0xa3	},		// 設定データ(ETR/NV)：設定要求なし
	{	66,		0x38,	66,		0x38,	0xa3	},		// 設定データ(ETR/NV)：設定要求あり
	{	10,		0x00,	10,		0x00,	0xa6	},		// 設定データ(MDU)：設定要求なし
	{	60,		0x32,	66,		0x38,	0xa6	},		// 設定データ(MDU)：設定要求あり
	{	10,		0x00,	10,		0x00,	0x07	},		// ACK電文（個別スルーテスト用）
	{	11,		0x01,	11,		0x01,	0x16	},		// NACK電文（個別スルーテスト用）
	{	10,		0x02,	10,		0x02,	0xc2	}		// FRAMデータ読出し要求リプライ	※送信バイト数は、データ数を除いた数値（可変のため）
};
//@[-80] 2014-10-11 吉井(変更) end

enum {
	REP_NONE = 0,								// リプライなし
	REP_MON_ATR_01,								// 属性モニタリプライ
	REP_MON_ATR_b2,								// 属性モニタリプライ
	REP_MON_PORT,								// ポート状態モニタリプライ
	REP_MON_ACK,								// ACK電文
	REP_MON_NACK,								// NACK電文
	REP_SET_ETR_NOREQ,							// 設定データ(ETR/NV)：設定要求なし
	REP_SET_ETR_REQ,							// 設定データ(ETR/NV)：設定要求あり
	REP_SET_MDU_NOREQ,							// 設定データ(MDU)：設定要求なし
	REP_SET_MDU_REQ,							// 設定データ(MDU)：設定要求あり
	REP_MON_ACK_TEST,							// 10:ACK電文（個別スルーテスト用）
	REP_MON_NACK_TEST,							// 11:NACK電文（個別スルーテスト用）
	REP_MON_EEP_RD								// 12:FRAMデータ読出し要求リプライ
};
//==================================================================
// 警報モニタテーブル
//==================================================================
static const SET_TBL	rep_alm_type_set_tbl[RPL_TBL_ALM_MAX] =				// 警報データ設定テーブル
{
	//	size	adr
	{	2,		(uchar *)&d_alarm_inf.alarm1},	// 警報データ１
	{	2,		(uchar *)&d_alarm_inf.alarm2},	// 警報データ２
	{	2,		(uchar *)&d_alarm_inf.alarm3},	// 警報データ３
	{	0,		(uchar *)NULL}
};

//==================================================================
// 設定値モニタ(ETR)テーブル
//==================================================================
static const SET_TBL	rep_etr_type_set_tbl[RPL_TBL_ETR_MAX] =				// 設定値モニタ(ETR)設定テーブル
{
	//	size	adr
															// ETR1設定データ構造体
	{	2,		(uchar *)&d_set_mon.etr.etr1.btype},		// 遮断器種別
	{	2,		(uchar *)&d_set_mon.etr.etr1.pole},			// 極数
	{	2,		(uchar *)&d_set_mon.etr.etr1.utype},		// 用途別種別
	{	2,		(uchar *)&d_set_mon.etr.etr1.etrsw},		// ETR機能有無
	{	2,		(uchar *)&d_set_mon.etr.etr1.iaf},			// アンペアフレーム
	{	2,		(uchar *)&d_set_mon.etr.etr1.ict},			// CT定格電流
	{	2,		(uchar *)&d_set_mon.etr.etr1.emax_rat},		// 漏電最大定格感度電流
															// ETR2設定データ構造体
	{	2,		(uchar *)&d_set_mon.etr.etr2.ir},			// 設定電流Ir
	{	2,		(uchar *)&d_set_mon.etr.etr2.ii},			// 瞬時引きはずし電流Ii
	{	2,		(uchar *)&d_set_mon.etr.etr2.inst_ir},		// INST基準値
	{	2,		(uchar *)&d_set_mon.etr.etr2.idn},			// 漏電感度電流設定値
	{	2,		(uchar *)&d_set_mon.etr.etr2.te},			// 漏電動作時間設定値
															// ETR3設定データ構造体
	{	2,		(uchar *)&d_set_mon.etr.etr3.pal_sel},		// プレアラ－ム設定情報
	{	2,		(uchar *)&d_set_mon.etr.etr3.ip1},			// PAL1ピックアップ電流
	{	2,		(uchar *)&d_set_mon.etr.etr3.ip1t},			// PAL1時限設定電流
	{	2,		(uchar *)&d_set_mon.etr.etr3.tp1},			// PAL1動作時間
	{	2,		(uchar *)&d_set_mon.etr.etr3.ip2},			// PAL2ピックアップ電流
	{	2,		(uchar *)&d_set_mon.etr.etr3.ip2t},			// PAL2時限設定電流
	{	2,		(uchar *)&d_set_mon.etr.etr3.tp2},			// PAL2動作時間
															// ETR4設定データ構造体
	{	2,		(uchar *)&d_set_mon.etr.etr4.trip_sel},		// 過電流引きはずし設定情報
	{	2,		(uchar *)&d_set_mon.etr.etr4.is},			// STDピックアップ電流設定値
	{	2,		(uchar *)&d_set_mon.etr.etr4.ts},			// STD動作時間設定値
	{	2,		(uchar *)&d_set_mon.etr.etr4.ig},			// GFRピックアップ電流設定値
	{	2,		(uchar *)&d_set_mon.etr.etr4.tg},			// GFR動作時間設定値
	{	2,		(uchar *)&d_set_mon.etr.etr4.il},			// LTD設定電流値
	{	2,		(uchar *)&d_set_mon.etr.etr4.tl},			// LTD動作時間設定値
															// ETR5設定データ構造体
	{	2,		(uchar *)&d_set_mon.etr.etr5.al_sel},		// アラーム設定情報
	{	2,		(uchar *)&d_set_mon.etr.etr5.ide_al_pu_set},// 電流デマンド設定値
	{	2,		(uchar *)&d_set_mon.etr.etr5.t_ide},		// 電流デマンド時限設定
	{	2,		(uchar *)&d_set_mon.etr.etr5.iub_al_pu_set},// 不平衡アラーム設定
	{	2,		(uchar *)&d_set_mon.etr.etr5.t_iub_al},		// 不平衡アラーム動作時間
	{	2,		(uchar *)&d_set_mon.etr.etr5.i_lal_pu_set},	// 欠相アラーム設定
	{	2,		(uchar *)&d_set_mon.etr.etr5.t_i_lal},		// 欠相アラーム動作時間
	{	2,		(uchar *)&d_set_mon.etr.etr5.tal_pu_set},	// TALピックアップ温度
	{	2,		(uchar *)&d_set_mon.etr.etr5.t_tal},		// TAL動作時間
	{	2,		(uchar *)&d_set_mon.etr.etr5.ie_pal},		// EPAL感度電流
	{	2,		(uchar *)&d_set_mon.etr.etr5.te_pal},		// EPAL動作時間
	{	0,		(uchar *)NULL}
};

//==================================================================
// 設定値モニタ(MDU)テーブル
//==================================================================
static const SET_TBL	rep_mdu_type_set_tbl[RPL_TBL_MDU_MAX] =				// 設定値モニタ(MDU)設定テーブル
{
	//	size	adr
															// 設定値モニタ(MDU)データ構造体
	{	2,		(uchar *)&d_set_mon.mdu.phase},					// 相線式
	{	2,		(uchar *)&d_set_mon.mdu.set_phase},				// 相切替設定値
	{	2,		(uchar *)&d_set_mon.mdu.alarm_type},			// 警報保持方式
	{	2,		(uchar *)&d_set_mon.mdu.dm},					// デマンド時限
	{	2,		(uchar *)&d_set_mon.mdu.al_hi_idm},				// 電流デマンド上限警報設定値
	{	2,		(uchar *)&d_set_mon.mdu.al_low_idm},			// 電流デマンド下限警報設定値
	{	2,		(uchar *)&d_set_mon.mdu.chk_alarm},				// 上下限通報監視要否
	{	2,		(uchar *)&d_set_mon.mdu.mask_alarm},			// 上限値警報・下限値警報マスク
	{	2,		(uchar *)&d_set_mon.mdu.pulse},					// パルス単位
	{	2,		(uchar *)&d_set_mon.mdu.bnet},					// B/NET接続有無
	{	0,		(uchar *)NULL}
};

//==================================================================
// 計測データ(MDU現在値)テーブル
//==================================================================
static const SET_TBL	rep_mdu_type_val_tbl[RPL_TBL_MDU_VAL_MAX] =			// 計測データ(MDU現在値)設定テーブル
{
	//	size	adr
															// 計測データ(MDU現在値)構造体
	{	2,		(uchar *)&d_meter.mdu.i_data[0]},				// 負荷電流現在値[0]
	{	2,		(uchar *)&d_meter.mdu.i_data[1]},				// 負荷電流現在値[1]
	{	2,		(uchar *)&d_meter.mdu.i_data[2]},				// 負荷電流現在値[2]
	{	2,		(uchar *)&d_meter.mdu.i_data[3]},				// 負荷電流現在値[3]
	{	2,		(uchar *)&d_meter.mdu.i_avr_data},				// 負荷平均電流現在値
	{	2,		(uchar *)&d_meter.mdu.iap_max_data},			// 最大相電流現在値
	{	2,		(uchar *)&d_meter.mdu.id_data[0]},				// 負荷電流デマンド現在値[0]
	{	2,		(uchar *)&d_meter.mdu.id_data[1]},				// 負荷電流デマンド現在値[1]
	{	2,		(uchar *)&d_meter.mdu.id_data[2]},				// 負荷電流デマンド現在値[2]
	{	2,		(uchar *)&d_meter.mdu.id_data[3]},				// 負荷電流デマンド現在値[3]
	{	2,		(uchar *)&d_meter.mdu.iapd_max_data},			// 最大相電流デマンド現在値
	{	2,		(uchar *)&d_meter.mdu.v_data[0]},				// 線間電圧現在値[0]
	{	2,		(uchar *)&d_meter.mdu.v_data[1]},				// 線間電圧現在値[1]
	{	2,		(uchar *)&d_meter.mdu.v_data[2]},				// 線間電圧現在値[2]
	{	2,		(uchar *)&d_meter.mdu.v_data[3]},				// 線間電圧現在値[3]
	{	2,		(uchar *)&d_meter.mdu.v_data[4]},				// 線間電圧現在値[4]
	{	2,		(uchar *)&d_meter.mdu.v_data[5]},				// 線間電圧現在値[5]
	{	2,		(uchar *)&d_meter.mdu.v_avr_data},				// 電圧現在平均値
	{	6,		(uchar *)&d_meter.mdu.w_data},					// 電力現在値
	{	6,		(uchar *)&d_meter.mdu.wd_data},					// 電力デマンド現在値
	{	6,		(uchar *)&d_meter.mdu.var_data},				// 無効電力現在値
	{	6,		(uchar *)&d_meter.mdu.vard_data},				// 無効電力デマンド現在値
	{	2,		(uchar *)&d_meter.mdu.ig_data},					// 漏洩電流現在値
	{	2,		(uchar *)&d_meter.mdu.igd_data},				// 漏洩電流デマンド現在値
	{	2,		(uchar *)&d_meter.mdu.igh_data},				// 高調波含有漏洩電流現在値
	{	2,		(uchar *)&d_meter.mdu.ighd_data},				// 高調波含有漏洩電流デマンド現在値
	{	2,		(uchar *)&d_meter.mdu.pf_data},					// 力率現在値
	{	2,		(uchar *)&d_meter.mdu.freq},					// 周波数現在値
	{	6,		(uchar *)&d_meter.mdu.wh_data},					// 電力量現在値
	{	6,		(uchar *)&d_meter.mdu.varh_data},				// 無効電力量現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[0][0]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[0][1]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[0][2]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[0][3]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[0][4]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[0][5]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[0][6]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[0][7]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[0][8]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[0][9]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[1][0]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[1][1]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[1][2]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[1][3]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[1][4]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[1][5]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[1][6]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[1][7]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[1][8]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[1][9]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[2][0]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[2][1]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[2][2]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[2][3]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[2][4]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[2][5]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[2][6]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[2][7]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[2][8]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[2][9]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[3][0]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[3][1]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[3][2]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[3][3]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[3][4]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[3][5]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[3][6]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[3][7]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[3][8]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.ih_data[3][9]},			// 1～N相高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.iah_data[0]},				// 1～N相総合高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.iah_data[1]},				// 1～N相総合高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.iah_data[2]},				// 1～N相総合高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.iah_data[3]},				// 1～N相総合高調波電流現在値
	{	2,		(uchar *)&d_meter.mdu.iahd_data[0]},			// 1～N相総合高調波電流デマンド現在値
	{	2,		(uchar *)&d_meter.mdu.iahd_data[1]},			// 1～N相総合高調波電流デマンド現在値
	{	2,		(uchar *)&d_meter.mdu.iahd_data[2]},			// 1～N相総合高調波電流デマンド現在値
	{	2,		(uchar *)&d_meter.mdu.iahd_data[3]},			// 1～N相総合高調波電流デマンド現在値
	{	4,		(uchar *)&d_meter.mdu.etr_imax},				// メーカー判別コード [K030](旧電流現在最大値(ETR))
	{	8,		(uchar *)&d_meter.mdu.ltd},						// LTDカウンタ現在値(ETR)
	{	6,		(uchar *)&d_meter.mdu.time_data.sec},			// 現在時刻:秒,分,時,日,月,年
	{	4,		(uchar *)&d_meter.mdu.mdu_fault.ifault},		// 事故情報:事故電流
	{	2,		(uchar *)&d_meter.mdu.mdu_alarm[0]},			// 警報データ
	{	2,		(uchar *)&d_meter.mdu.mdu_alarm[1]},			// 警報データ
	{	2,		(uchar *)&d_meter.mdu.mdu_alarm[2]},			// 警報データ
	{	0,		(uchar *)NULL}
};

//@[-80] 2014-10-11 吉井(追加) start
static const SET_TBL	rep_mdu_type_val_ext_tbl[RPL_TBL_MDU_EXT_VAL_MAX] =	// 計測データ(MDU現在値拡張)設定テーブル
{
	//	size	adr
	// 計測データ(MDU現在値拡張)構造体
	{	6,		(uchar *)&d_meter.mdu.ext.val.regwh_data	},	// 電力量(回生)現在値
	{	2,		(uchar *)&d_meter.mdu.ext.val.cominf		},	// 伝送情報
	{	2,		(uchar *)&d_meter.mdu.ext.val.linec_sts		},	// 相順情報
	{	0,		(uchar *)NULL								}
};
//@[-80] 2014-10-11 吉井(追加) end

//==================================================================
// 計測データ(MDU最大値)テーブル
//==================================================================
static const SET_TBL	rep_mdu_type_vmax_tbl[RPL_TBL_MDU_VMAX_MAX] =		// 計測データ(MDU最大値)設定テーブル
{
	//	size	adr
															// 計測データ(MDU最大値)構造体
	{	2,		(uchar *)&d_meter.mdu_max.id_max.data},			// 全相電流デマンド最大値
	{	6,		(uchar *)&d_meter.mdu_max.id_max.time.sec},		// 現在時刻:秒,分,時,日,月,年
	{	2,		(uchar *)&d_meter.mdu_max.vi_max.data},			// 全線間電圧最大値
	{	6,		(uchar *)&d_meter.mdu_max.vi_max.time.sec},		// 現在時刻:秒,分,時,日,月,年
	{	6,		(uchar *)&d_meter.mdu_max.wd_max.data},			// 電力デマンド最大値
	{	6,		(uchar *)&d_meter.mdu_max.wd_max.time.sec},		// 現在時刻:秒,分,時,日,月,年
	{	6,		(uchar *)&d_meter.mdu_max.vard_max.data},		// 無効電力デマンド最大値
	{	6,		(uchar *)&d_meter.mdu_max.vard_max.time.sec},	// 現在時刻:秒,分,時,日,月,年
	{	2,		(uchar *)&d_meter.mdu_max.igd_max.data},		// 漏洩電流デマンド最大値
	{	6,		(uchar *)&d_meter.mdu_max.igd_max.time.sec},	// 現在時刻:秒,分,時,日,月,年
	{	2,		(uchar *)&d_meter.mdu_max.ighd_max.data},		// 高調波含有漏洩電流デマンド最大値
	{	6,		(uchar *)&d_meter.mdu_max.ighd_max.time.sec},	// 現在時刻:秒,分,時,日,月,年
	{	2,		(uchar *)&d_meter.mdu_max.ph_max.data},			// 力率最大値
	{	6,		(uchar *)&d_meter.mdu_max.ph_max.time.sec},		// 現在時刻:秒,分,時,日,月,年
	{	2,		(uchar *)&d_meter.mdu_max.i1h_max.data},		// 基本波電流最大値
	{	6,		(uchar *)&d_meter.mdu_max.i1h_max.time.sec},	// 現在時刻:秒,分,時,日,月,年
	{	2,		(uchar *)&d_meter.mdu_max.i3h_max.data},		// 3次高調波電流最大値
	{	6,		(uchar *)&d_meter.mdu_max.i3h_max.time.sec},	// 現在時刻:秒,分,時,日,月,年
	{	2,		(uchar *)&d_meter.mdu_max.i5h_max.data},		// 5次高調波電流最大値
	{	6,		(uchar *)&d_meter.mdu_max.i5h_max.time.sec},	// 現在時刻:秒,分,時,日,月,年
	{	2,		(uchar *)&d_meter.mdu_max.i7h_max.data},		// 7次高調波電流最大値
	{	6,		(uchar *)&d_meter.mdu_max.i7h_max.time.sec},	// 現在時刻:秒,分,時,日,月,年
	{	2,		(uchar *)&d_meter.mdu_max.i9h_max.data},		// 9次高調波電流最大値
	{	6,		(uchar *)&d_meter.mdu_max.i9h_max.time.sec},	// 現在時刻:秒,分,時,日,月,年
	{	2,		(uchar *)&d_meter.mdu_max.i11h_max.data},		// 11次高調波電流最大値
	{	6,		(uchar *)&d_meter.mdu_max.i11h_max.time.sec},	// 現在時刻:秒,分,時,日,月,年
	{	2,		(uchar *)&d_meter.mdu_max.i13h_max.data},		// 13次高調波電流最大値
	{	6,		(uchar *)&d_meter.mdu_max.i13h_max.time.sec},	// 現在時刻:秒,分,時,日,月,年
	{	2,		(uchar *)&d_meter.mdu_max.i15h_max.data},		// 15次高調波電流最大値
	{	6,		(uchar *)&d_meter.mdu_max.i15h_max.time.sec},	// 現在時刻:秒,分,時,日,月,年
	{	2,		(uchar *)&d_meter.mdu_max.i17h_max.data},		// 17次高調波電流最大値
	{	6,		(uchar *)&d_meter.mdu_max.i17h_max.time.sec},	// 現在時刻:秒,分,時,日,月,年
	{	2,		(uchar *)&d_meter.mdu_max.i19h_max.data},		// 19次高調波電流最大値
	{	6,		(uchar *)&d_meter.mdu_max.i19h_max.time.sec},	// 現在時刻:秒,分,時,日,月,年
	{	2,		(uchar *)&d_meter.mdu_max.iah_max.data},		// 総合高調波電流デマンド最大値
	{	6,		(uchar *)&d_meter.mdu_max.iah_max.time.sec},	// 現在時刻:秒,分,時,日,月,年
	{	6,		(uchar *)&d_meter.mdu_max.wh1_data},			// 最新１時間電力量
	{	6,		(uchar *)&d_meter.mdu_max.wh1max_data},			// １時間電力量最大値
	{	6,		(uchar *)&d_meter.mdu_max.wh1max_time.sec},		// １時間電力量最大値発生時刻:秒,分,時,日,月,年
	{	6,		(uchar *)&d_meter.mdu_max.varh1_data},			// 最新１時間無効電力量
	{	6,		(uchar *)&d_meter.mdu_max.varh1max_data},		// １時間無効電力量最大値
	{	6,		(uchar *)&d_meter.mdu_max.varh1max_time.sec},	// １時間無効電力量最大値発生時刻:秒,分,時,日,月,年
	{	6,		(uchar *)&d_meter.mdu_max.latch_wh},			// ラッチデータ（電力量）
	{	6,		(uchar *)&d_meter.mdu_max.latch_varh},			// ラッチデータ（無効電力量）
	{	2,		(uchar *)&d_meter.mdu_max.ctrip},				// 遮断器トリップ回数
	{	2,		(uchar *)&d_meter.mdu_max.set_phase},			// 遮断器開閉回数
	{	2,		(uchar *)&d_meter.mdu_max.err_info},			// エラー情報
	{	0,		(uchar *)NULL}
};

//@[-80] 2014-10-11 吉井(追加) start
static const SET_TBL	rep_mdu_type_vmax_ext_tbl[RPL_TBL_MDU_EXT_VMAX_MAX] =	// 計測データ(MDU最大値拡張)設定テーブル
{
	//	size	adr
	// 計測データ(MDU最大値拡張)構造体
	{	6,		(uchar *)&d_meter.mdu_max.ext.val.latch_regwh	},	// ラッチデータ（電力量(回生)）
	{	0,		(uchar *)NULL									}
};
//@[-80] 2014-10-11 吉井(追加) end

//==================================================================
// 計測データ(ETR/NV)テーブル
//==================================================================
static const SET_TBL	rep_etrnv_type_val_tbl[RPL_TBL_ETRNV_VAL_MAX] =			// 計測データ(ETR/NV)設定テーブル
{
	//	size	adr
															// 計測データ(ETR/NV)構造体
	{	4,		(uchar *)&d_meter.etr.sdi2_m_ave[0]},			// ETR1～N相I2現在値
	{	4,		(uchar *)&d_meter.etr.sdi2_m_ave[1]},			// ETR1～N相I2現在値
	{	4,		(uchar *)&d_meter.etr.sdi2_m_ave[2]},			// ETR1～N相I2現在値
	{	4,		(uchar *)&d_meter.etr.sdi2_m_ave[3]},			// ETR1～N相I2現在値
	{	4,		(uchar *)&d_meter.etr.sdi2_ave_max},			// 電流現在値最大値
	{	8,		(uchar *)&d_meter.etr.ltd_co},					// LTDカウンタ積算値
	{	4,		(uchar *)&d_meter.etr.sdie_r},					// 漏洩電流現在値
	{	4,		(uchar *)&d_meter.etr.harmonic},				// 高調波含有漏洩電流現在値
	{	4,		(uchar *)&d_meter.etr.trip},					// 事故原因・電流
	{	2,		(uchar *)&d_meter.etr.alarm_inf[0]},			// 警報データ1
	{	2,		(uchar *)&d_meter.etr.alarm_inf[1]},			// 警報データ2
	{	2,		(uchar *)&d_meter.etr.alarm_inf[2]},			// 警報データ3
	{	0,		(uchar *)NULL}
};

//==================================================================
// ポートチェックテーブル
//==================================================================
static const uchar	port_check_tbl[8] =
{0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};		// 出力：P1～P8まで全て対象とする(マスクしない)

static const uchar	port_input_tbl[8] =
{0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff};		// 入力：P1～P8まで全て対象とする(マスクしない)

//==================================================================
// ETR/MDU設定要求送信完了テーブル
//==================================================================
static const CHECK_DATA etr_req_tbl[ETRMDU_REQ_MAX] =	// ETR設定要求送信完了テーブル
{
	{&d_set_req.etr.set_chg[0], &d_set_req.etr.etr3.pal_sel, &d_set_mon.etr.etr3.pal_sel,7},		// 設定変更要求ETR3
	{&d_set_req.etr.set_chg[1], &d_set_req.etr.etr4.trip_sel, &d_set_mon.etr.etr4.trip_sel,7},		// 設定変更要求ETR4
	{&d_set_req.etr.set_chg[2], &d_set_req.etr.etr5.al_sel, &d_set_mon.etr.etr5.al_sel,11}			// 設定変更要求ETR5
};

static const CHECK_DATA mdu_req_tbl =	// MDU設定要求送信完了テーブル
{
	&d_set_req.mdu.set_chg[0], &d_set_req.mdu.mdu1.phase, &d_set_mon.mdu.phase,10					// 設定変更要求MDU1
};

//==================================================================
// 設定コマンドチェックテーブル
//==================================================================
//	データ部解析テーブル構造体 
typedef uchar (*proc_m)(SETCMD_REQ *setcmd_req);

typedef struct _SET_CHG_DATA_CHK {	// データ部解析テーブル構造体
	proc_m		m_chk_adr;		// 範囲チェック処理モジュール 
	proc_m		m_set_adr;		// データ設定処理モジュール 
} SET_CHG_DATA_CHK;

//@ [-05] 2014-10-30 変更(三並) start
//@ #define		SET_CHG_DATA_NUM		((uchar)8)
//@ [D006] 2016-06-15 追加(香川) start
//@#define		SET_CHG_DATA_NUM		((uchar)10)
//@ [D033] 2016-07-19 変更(三並) start
//@#define		SET_CHG_DATA_NUM		((uchar)11)
#define		SET_CHG_DATA_NUM		((uchar)12)
//@ [D033] 2016-07-19 変更(三並) end
//@ [D006] 2016-06-15 追加(香川) end
//@ [-05] 2014-10-30 変更(三並) end

static const SET_CHG_DATA_CHK set_chg_data_tbl[SET_CHG_DATA_NUM] = {
	{	&in_com_contrast_chk		,&in_com_contrast_set			},	// コントラスト調整値
	{	&in_com_directin_chk		,&in_com_directin_set			},	// 表示方向設定値
	{	&in_com_lcdbl_chk			,&in_com_lcdbl_set				},	// バックライト点灯方式設定
//@ [D006] 2016-06-10 追加(正岡) start
	{	&in_com_rev_bw_chk			,&in_com_rev_bw_set				},	// LCD反転表示設定値
//@ [D006] 2016-06-10 追加(正岡) end
	{	&in_com_br_w_chk			,&in_com_br_w_set				},	// 白色LED輝度調整値
	{	&in_com_br_r_chk			,&in_com_br_r_set				},	// 赤色LED輝度調整値
//@ [D033] 2016-07-19 追加(三並) start
	{	&in_com_al_bl_chk			,&in_com_al_bl_set				},	// 警報バックライト設定値
//@ [D033] 2016-07-19 追加(三並) end
	{	&in_com_dips_status_chk		,&in_com_dips_status_set		},	// 表示状態記憶値
	{	&in_com_bef_model_chk		,&in_com_bef_model_set			},	// 前回機種情報値
//@ [-05] 2014-10-30 変更(三並) start
//@	{	&in_com_err_chk				,&in_com_err_set				}	// エラー発生情報
	{	&in_com_err_chk				,&in_com_err_set				},	// エラー発生情報
	{	&in_com_ItemS_chk			,&in_com_ItemS_set				},	// ITEM_S設定値
	{	&in_com_FreeS_chk			,&in_com_FreeS_set				}	// FREE_S設定値
//@ [-05] 2014-10-30 変更(三並) end
};

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 内部通信プログラム(パネルカット)							
	ﾓｼﾞｭｰﾙ番号	: COM.PNL.1													
	機能 		: 通信処理を行う											
	呼出し		: void in_com_pnl(void)										
	引数		: なし														
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void in_com_pnl(void)
{
	istate_t	interrupt_flag;				///ローカルデータ：割込み状態フラグ
	uchar	chk_emg;						///ローカルデータ：事故通報情報
	
	/// フラグレジスタ退避(割込み禁止) 
	interrupt_flag = __get_interrupt_state();
	/// 割込み禁止
	__disable_interrupt();						
	/// リクエストチェックに内部通信情報(事故通報受信フラグ)の取得
	chk_emg = d_in_com_inf.control.emg_inf;
	/// フラグレジスタ復帰(割込み許可) 
	__set_interrupt_state(interrupt_flag);	

	/// 【事故情報なし】
	if ( chk_emg != ON )
	{
		////通信処理(COM.PNL.1.2)を実行する
		com_data_chk();								
	}
	///【事故情報あり】
	else
	{
		//// 事故情報通報処理(COM.PNL.1.1)を実行する
		emg_data_chk();								
	}
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 事故情報通報処理											
	ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.1												
	機能 		: 事故情報の受信監視を行い事故通報処理を行う				
	呼出し		: void emg_data_chk(void)									
	引数		: なし														
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void emg_data_chk(void)
{
	istate_t	interrupt_flag;		///ローカルデータ：割込み状態フラグ
	ushort		tim_read;			///ローカルデータ：タイマカウンタ読出し値	
	uchar		chk_req;			///ローカルデータ：リクエストチェック
	
	/// フラグレジスタ退避(割込み禁止) 
	interrupt_flag = __get_interrupt_state();
	/// 割込み禁止
	__disable_interrupt();					
	/// リクエストチェックに内部通信情報(制御データ：受信完了要求)の取得
	chk_req = d_in_com_inf.control.rx.req_end;
	/// 内部通信情報(制御データ：受信完了要求)のリセット
	d_in_com_inf.control.rx.req_end = OFF;
	// フラグレジスタ復帰(割込み許可) 
	__set_interrupt_state(interrupt_flag);		// 割込み復活

	/// 汎用タイマリード<LIB.3>を実行する
	/// 事故情報通報タイマ値取得
	tim_read = LIB_com_tim_read_1ms(D_TIM_1MS_ETR_COM_99);			
	
	///【タイムアウトまたは受信完了】
	if ( ( tim_read <= TIME_UP ) || ( chk_req == ON ) )
	{
		//// フラグレジスタ退避(割込み禁止) 
		interrupt_flag = __get_interrupt_state();
		//// 割込み禁止
		__disable_interrupt();					
		//// 内部通信情報(制御データ：事故通報受信フラグ)のリセット
		d_in_com_inf.control.emg_inf = OFF;
		//// 内部通信情報(制御データ：受信フレーム解析ステータス)を事故情報通報フレーム解析中にセット
		d_in_com_inf.control.rx_ana_sts = RX_ANA_ALM;
		//// フラグレジスタ復帰(割込み許可) 
		__set_interrupt_state(interrupt_flag);	

		////【事故情報タイマ値がタイムアウト】
		if ( tim_read <= TIME_UP )
		{
			///// UART3初期化処理(COM.UART.1)
			uart3_ini();		
		}
		//// 事故データの解析を行う
		//// 事故データ解析処理(COM.PNL.1.1.1)を実行する
		emg_data_ana();											
		//// 事故情報通報処理完了で内部通信ステータスをアイドルに設定
		in_com_sts_pnl.status = SLAVE_IDLE;
		//// 内部通信情報(制御データ:受信フレーム解析ステータス)をアイドルに設定
		d_in_com_inf.control.rx_ana_sts = RX_ANA_IDLE;
	}
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 事故データ解析処理										
	ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.1.1												
	機能 		: 事故情報データの解析を行う								
	呼出し		: void emg_data_ana(void)									
	引数		: なし														
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void emg_data_ana(void)
{
	istate_t	interrupt_flag;			/// ローカルデータ：割込み状態フラグ
	uchar		dat_offset;				/// ローカルデータ：配列オフセット
	uchar		emg_flg = ON;			/// ローカルデータ：事故情報エラー(初期値：ON)

	/// 受信データ(事故情報)の2回データ比較を行う
	/// 【1回目と2回目の受信状態(データ部)が正常】
	if ( (d_in_com_inf.control.keep_rx[DATA_TBL_0] == YES) && (d_in_com_inf.control.keep_rx[DATA_TBL_1] == YES) )
	{
		//// 【事故情報(データ)が一致する場合】
		if ( (d_in_com_inf.rx_trip_buf[DATA_TBL_0][EMG_BUF_LOW] == d_in_com_inf.rx_trip_buf[DATA_TBL_1][EMG_BUF_LOW]) &&
			 (d_in_com_inf.rx_trip_buf[DATA_TBL_0][EMG_BUF_MID] == d_in_com_inf.rx_trip_buf[DATA_TBL_1][EMG_BUF_MID]) &&
			 (d_in_com_inf.rx_trip_buf[DATA_TBL_0][EMG_BUF_HIGH] == d_in_com_inf.rx_trip_buf[DATA_TBL_1][EMG_BUF_HIGH]) )
		{
			///// 配列オフセットに0を代入
			dat_offset = DATA_TBL_0;
			///// 事故情報エラーなしを設定
			emg_flg = OFF;
		}
		////【事故情報(データ)が一致しない場合】
		else
		{
			///// 配列オフセットに0を代入
			dat_offset = DATA_TBL_0;
		}
	}
	///【その他】
	else
	{
		////【1回目のみ正常】
		if ( d_in_com_inf.control.keep_rx[DATA_TBL_0] == YES )
		{
			///// 配列オフセットに0を代入
			dat_offset = DATA_TBL_0;
		}
		////【2回目のみ正常】
		else if ( d_in_com_inf.control.keep_rx[DATA_TBL_1] == YES )
		{
			///// 配列オフセットに1を代入
			dat_offset = DATA_TBL_1;
		}
		////【1回目、2回目共に異常】
		else
		{
			///// 配列オフセットに2を代入
			dat_offset = DATA_MAX;
		}
	}
	///【受信データを事故情報データに設定する】
	if ( dat_offset < DATA_MAX )
	{
		//// 事故原因の設定
		d_trip_inf.fault = ((d_in_com_inf.rx_trip_buf[dat_offset][EMG_BUF_HIGH]) >> 4) & 0x07;
		//// CT定格/最大定格感度電流の設定
		d_trip_inf.ict = (d_in_com_inf.rx_trip_buf[dat_offset][EMG_BUF_HIGH]) & 0x0f;
		//// 事故電流(受信データ)の設定
		d_trip_inf.ifault = ((ushort)(d_in_com_inf.rx_trip_buf[dat_offset][EMG_BUF_MID]) << 8) + (ushort)(d_in_com_inf.rx_trip_buf[dat_offset][EMG_BUF_LOW]);
		//// 事故電流(算出データ)の設定
		//// 事故電流算出処理(COM.PNL.1.1.1.1)を実行し、事故情報エラーに戻り値を設定する
		emg_flg |= emg_data_calc();													
		//// 事故情報データ(事故発生有無)を事故有りにセットする
		d_trip_inf.trip_on_off = ON;
		//// 事故情報発生表示中フラグを表示中にセットする。
		dispcnt.tr_disp = ON;
	}
	///【事故電流算出処理結果がOFFでない】
	if ( emg_flg != OFF )
	{
		//// エラー情報(事故情報エラービット)をセットする
		err_status |= ERR_INF_ALARM;
	}
	/// 内部通信情報(制御データ:受信格納状態)をリセット
	d_in_com_inf.control.keep_rx[DATA_TBL_0] = NO;
	d_in_com_inf.control.keep_rx[DATA_TBL_1] = NO;

	/// フラグレジスタ退避(割込み禁止) 
	interrupt_flag = __get_interrupt_state();
	/// 割込み禁止
	__disable_interrupt();						
	///	送信停止フラグをクリアする
	stop_tx_flag_pnl = OFF;			
	/// 割込み復活
	__set_interrupt_state(interrupt_flag);	
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 事故電流算出処理											
	ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.1.1.1												
	機能 		: 事故電流の算出を行う										
	呼出し		: uchar emg_data_calc(void)									
	引数		: なし														
	戻り値		: 正常:0、異常:1											
	備考		: なし														
****************************************************************************/
uchar emg_data_calc(void)
{		
	ulong		ct_data;				///ローカルデータ：電流値
	uchar		ret_st = OK;			///ローカルデータ：戻り値(初期値:0) 
	
	///【事故情報データ(事故原因)がINST,STD,GFR,LTDの場合】
	if ( d_trip_inf.fault <= FACT_LTD )
	{
		/// CT定格電流値テーブルから電流値を取得する
		ct_data = ct_ratio_tbl[d_trip_inf.ict];
		
		////【事故情報データ(事故原因)が事故電流最大値を超過】
		if (d_trip_inf.ifault > TRIP_MAX_AMP)
		{
			// 算出結果を事故情報データ(事故電流算出データ)に格納する(値は四捨五入する)
			d_trip_inf.ifault_calc = ((ct_data * TRIP_MAX_AMP) + 50) / 100;
		}
		////【その他】
		else
		{
			// 算出結果を事故情報データ(事故電流算出データ)に格納する(値は四捨五入する)
			d_trip_inf.ifault_calc = ((ct_data * d_trip_inf.ifault) + 50) / 100;
		}
	}
	///【事故情報データ(事故原因)が漏電トリップの場合】
	else if ( d_trip_inf.fault == FACT_ER )
	{
		//// 算出結果を事故情報データ(事故電流算出データ)に格納する
		d_trip_inf.ifault_calc = ((ulong)d_trip_inf.ifault * 53895) >> 15;
		////【事故情報データ(事故電流算出データ)が事故電流最大値(漏電トリップ)を超過】
		if ( d_trip_inf.ifault_calc > TRIP_IFAULT_ER_MAX )
		{
			/////事故情報データ(事故電流算出データ)に事故電流最大値(漏電トリップ)を代入
			d_trip_inf.ifault_calc = TRIP_IFAULT_ER_MAX;
		}
		////【事故情報データ(CT定格/最大定格感度電流)が160A以上の場合は事故情報エラーとする】
		if ( d_trip_inf.ict >= CT_RATIO_160A )
		{
			/////戻り値にNGを代入
			ret_st = NG;
		}
	}
	///【事故情報データ(事故原因)が欠相,タイマ,IGRの場合】
	else
	{
		//// 事故情報データ(事故電流算出データ)を0クリア（算出しない)
		d_trip_inf.ifault_calc = 0;
	}
	///戻り値(ret_st)で返す
	///return(ret_st)
	return(ret_st);
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 通信処理													
	ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2>												
	機能 		: 電文に対応した送受信処理を行う							
	呼出し		: void com_data_chk(void)									
	引数		: なし														
	戻り値		: なし														
	備考		:															
****************************************************************************/
void com_data_chk(void)
{
	///【表示用内部通信ステータスが 処理完了】
	if (in_com_sts_pnl.status >= SLAVE_END)
	{
		////表示用内部通信ステータスをｱｲﾄﾞﾙ状態にする
		in_com_sts_pnl.status = SLAVE_IDLE;
	}
	///【その他】
	else
	{
		////表示用内部通信ステータスの値から、スレーブ通信処理の内容を実行する
		incom_slave_tbl[in_com_sts_pnl.status]();
	}
}
/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: アイドル通信処理											
	ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.1												
	機能 		: 受信電文の検出及び通信機能の設定を行う					
	呼出し		: void in_com_idle(void)									
	引数		: なし														
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void in_com_idle(void)
{
	istate_t	interrupt_flag;				///ローカルデータ：割込み状態フラグ
	uchar		chk_req;					///ローカルデータ：要求ﾁｪｯｸ

	/// 電文の受信チェックする 
	/// フラグレジスタ退避(割込み禁止) 
	interrupt_flag = __get_interrupt_state();
	/// 割込み禁止
	__disable_interrupt();		
	///要求ﾁｪｯｸに内部通信情報(制御データ：受信完了要求)の取得
	chk_req = d_in_com_inf.control.rx.req_end;
	///内部通信情報(制御データ：受信完了要求)をリセット
	d_in_com_inf.control.rx.req_end = OFF;
	/// フラグレジスタ復帰(割込み許可) 
	__set_interrupt_state(interrupt_flag);	

	///【要求があり】
	if (chk_req != OFF)
	{
		////内部通信ステータスをオーダフレーム解析に設定する
		in_com_sts_pnl.status = (uchar)SLAVE_ANA_ORDF;	
	}
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: オーダーフレーム解析										
	ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.2												
	機能 		: オーダーフレームを解析する。								
	呼出し		: void in_com_odrf(void)									
	引数		: なし														
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void in_com_odrf(void)
{
	uchar	error_flag;								///ローカルデータ：エラーチェックフラグ

	///オーダーフレーム解析処理(COM.PNL.1.2.2.1)を実行し戻り値をエラーチェックフラグに格納
	error_flag = in_com_odrf_ana();
	
	/// 【コマンド、データ長解析正常の場合】
	if (error_flag == COM_NO_ERROR)
	{
		//// 解析結果をOKとする
		in_com_sts_pnl.result = OK;
		////リプライフレーム送信待ちに設定する
		in_com_sts_pnl.status = (uchar)SLAVE_WAIT_REPF;

		////【通報の場合】
		if ( in_com_sts_pnl.da_adr == DA_ALL )
		{
			///// UART3エラーカウンタ初期化
			err_cnt.uart = 0;
		}
	}

	///【エラー】
	else if (error_flag != DEF_COM_ERR_DESTRUCTION)
	{
		//// FRAM異常又は機能異常の場合は、UART3エラーを設定しない
		if ((error_flag != COM_ERR_EEP) && (error_flag != COM_ERR_FUNC))
		{
			///// UART3エラーカウンタをインクリメント
			err_cnt.uart++;
		}

		//// 解析結果にエラーコードを設定する
		in_com_sts_pnl.result = error_flag;
		//// リプライ送信番号をNACK送信に設定
		if (( CMD_THROU_TEST_SET == d_in_com_inf.rx_buf[OFS_CMD]) 
		      || ( CMD_THROU_TEST_MON == d_in_com_inf.rx_buf[OFS_CMD]))
		{
			///// NACK電文（個別スルーテスト用）
			in_com_sts_pnl.rep_no = REP_MON_NACK_TEST;
		}
		////【その他】
		else
		{
			///// NACK電文
			///// リプライ送信番号セット
			in_com_sts_pnl.rep_no = REP_MON_NACK;
		}
		////リプライフレーム作成に設定する
		in_com_sts_pnl.status = (uchar)SLAVE_MAKE_REPF;
		//// 内部通信情報(制御データ:受信フレーム解析ステータス)をアイドルに設定
		d_in_com_inf.control.rx_ana_sts = RX_ANA_IDLE;
	}
	///【破棄】
	else 
	{
		//// アイドルに戻す 
		in_com_sts_pnl.status = (uchar)SLAVE_IDLE;
		//// 内部通信情報(制御データ:受信フレーム解析ステータス)をアイドルに設定
		d_in_com_inf.control.rx_ana_sts = RX_ANA_IDLE;
	}
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: オーダーフレーム解析処理									
	ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.2.1											
	機能 		: 受信したオーダーフレームを解析する。						
	呼出し		: uchar in_com_odrf_ana(void)								
	引数		: なし														
	戻り値		: エラー情報												
	備考		: なし														
****************************************************************************/
uchar in_com_odrf_ana(void)
{
	uchar	lerr_info;								///ローカルデータ：エラー情報 

	///	FT～DAの解析を行う 
	///	ヘッダフレーム解析(COM.MDU.1.2.2.1.1)を実行しエラー情報へ格納する
	lerr_info = in_com_odrf_ana_ft_da();
	///【エラー情報がない】
	if (lerr_info == (uchar)COM_NO_ERROR)
	{
		////コマンドの解析を行う 
		////コマンド解析処理(COM.PNL.1.2.2.1.2)を実行し、エラー情報へ格納する
		lerr_info = in_com_odrf_ana_cmd_data();
	}
	///エラー情報を戻り値として返す
	///return(lerr_info)
	return (lerr_info);
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: ヘッダフレーム解析										
	ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.2.1.1											
	機能 		: 受信したオーダーフレームのFT～DAを解析する。				
	呼出し		: uchar in_com_odrf_ana_ft_da(void)							
	引数		: なし														
	戻り値		: エラー情報												
						= COM_NO_ERROR：エラーなし							
						= DEF_COM_ERR_DESTRUCTION：データ破棄				
	備考		:															
****************************************************************************/
uchar in_com_odrf_ana_ft_da(void)
{
	uchar	ret_st = COM_NO_ERROR;					///ローカルデータ：戻り値(初期値：エラーなし(0)) 
	
	///FT部解析(受信割込み内でチェックされるため異常ケースは無い)
	///【内部通信情報受信バッファが 特殊フォーマットではない かつ 通常フォーマットでない】
	if ( (d_in_com_inf.rx_buf[OFS_FT] != COMU_FT_SPECIAL) && (d_in_com_inf.rx_buf[OFS_FT] != COMU_FT_NORMAL) )
	{
		////フォーマットが通常及び特殊以外の場合は破棄する
		ret_st = DEF_COM_ERR_DESTRUCTION;
	}

	///	SA部解析 
	///【その他】
	else
	{
		////内部通信ステータス(SA)に受信バッファを格納
		in_com_sts_pnl.sa_adr = d_in_com_inf.rx_buf[OFS_SA];
		////内部通信ステータス(DA)に受信バッファを格納
		in_com_sts_pnl.da_adr = d_in_com_inf.rx_buf[OFS_DA];

		//// 【送信元アドレスがETR,MV,MDU以外の場合】
		if ((in_com_sts_pnl.sa_adr != SA_ETR)
		 && (in_com_sts_pnl.sa_adr != SA_MDU)
		 && (in_com_sts_pnl.sa_adr != SA_NV)
		 && (in_com_sts_pnl.sa_adr != SA_S_TES)
		 && (in_com_sts_pnl.sa_adr != SA_TES)
		 && (in_com_sts_pnl.sa_adr != SA_PC)
		 && (in_com_sts_pnl.sa_adr != SA_ALL))
		{
			/////破棄する
			ret_st = DEF_COM_ERR_DESTRUCTION;
		}

		//// DA部解析 
		////【その他】
		else
		{
			///// 【DA=A1h(簡易テスタ)、A2h(テスタ)、EEh(ＰＣ)の場合】
			if ((d_in_com_inf.rx_buf[OFS_CMD] == 0xB1) 
				&& (in_com_sts_pnl.sa_adr == SA_ETR) 
				&& ((in_com_sts_pnl.da_adr == SA_S_TES) 
					|| (in_com_sts_pnl.da_adr == SA_TES) 
					|| (in_com_sts_pnl.da_adr == SA_PC)))
			{
				//////テスタ接続とする
				////// 属性リプライコマンド処理
				////// 属性モニタリプライ受信処理(COM.PNL.1.2.3.20)を実行する
				in_com_odrf_ana_cmd_rep_attrmon_test();
				//////戻り値(破棄)を返す	
				//////return (DEF_COM_ERR_DESTRUCTION)
				return (DEF_COM_ERR_DESTRUCTION);
			}
			/////【表示動作モードが本体表示】
			if (dispcnt.disp_mode == DISP_MODE_INSIDE)
			{
				//////【 本体表示（パネルカット内表示）の場合】
				if ( (in_com_sts_pnl.da_adr != DA_DIS)
				  && (in_com_sts_pnl.da_adr != DA_ALL) )
				{
					//////戻り値に破棄を格納
					ret_st = DEF_COM_ERR_DESTRUCTION;
				}
			}
			/////【その他】
			else
			{
				//////【大形表示（外部表示）の場合】
				if ( (in_com_sts_pnl.da_adr != DA_DIS)
				  && (in_com_sts_pnl.da_adr != DA_ALL) )
				{
					///////戻り値に破棄を格納
					ret_st = DEF_COM_ERR_DESTRUCTION;
				}
			}

//@[-80] 2014-10-21 吉井(追加) start
			///// MDUメイン側でテストモードを検出している場合は、
			///// パネルカット側のすべてのコマンドを破棄する。
			if (sysinf.test_mode == ON)
			{
				////// パネルカット側のすべてのコマンドを破棄する。
				//////戻り値に破棄を格納
				ret_st = DEF_COM_ERR_DESTRUCTION;
			}
//@[-80] 2014-10-21 吉井(追加) end
		}
	}
	///戻り値(ret_st)を返す
	///return(ret_st)
	return (ret_st);
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: コマンド解析処理											
	ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.2.1.2											
	機能 		: 受信したオーダーフレームのコマンド～データ部を解析する。	
	呼出し		: uchar in_com_odrf_ana_cmd_data(void)						
	引数		: なし														
	戻り値		: エラー情報												
						= COM_NO_ERROR：エラーなし							
						= COM_NON_COMM：未定義コマンド						
						= COM_ERROR_HEADER：ﾍｯﾀﾞｰ､ﾌｯﾀ､通信ｵｰﾊﾞｰﾌﾛｰｴﾗｰ		
						= DEF_COM_ERR_DESTRUCTION：破棄						
	備考		:															
****************************************************************************/
uchar in_com_odrf_ana_cmd_data(void)
{
	istate_t	interrupt_flag;				///ローカルデータ: 割込み状態フラグ
	uchar		chk_len;					///ローカルデータ: データ長チェック
//@[C102] 2015-05-15 変更(香川) start
//@	uchar		ret_st;						///ローカルデータ: 戻り値
	uchar		ret_st = COM_NON_COMM;		///ローカルデータ: 戻り値(初期値：未定義コマンド(4)) 
//@[C102] 2015-05-15 変更(香川) end

	///コマンド解析テーブルを検索する
	///Loop 1 start
	for (in_com_sts_pnl.cmd = 0; in_com_sts_pnl.cmd < SLV_CMD_NUM; in_com_sts_pnl.cmd++)
	{
		////コマンド一致チェック
		////【受信バッファの値がデータ部解析テーブルのコマンドと一致】
		if (d_in_com_inf.rx_buf[OFS_CMD] == slv_ordf_tbl[in_com_sts_pnl.cmd].cmd)
		{
			/////【D1,D2がコマンドの場合】
			if (slv_ordf_tbl[in_com_sts_pnl.cmd].chk_sub == (uchar)ON)
			{
				//////【コマンド(D1,D2)がそれぞれの受信バッファと一致】
				if ( (slv_ordf_tbl[in_com_sts_pnl.cmd].d1_cmd == d_in_com_inf.rx_buf[OFS_DFRONT]) &&
					 (slv_ordf_tbl[in_com_sts_pnl.cmd].d2_cmd == d_in_com_inf.rx_buf[OFS_DFRONT + 1]) )
				{
					/////// データ長が可変の有無をチェックする。
					///////【データ長解析処理モジュールがNULL以外】
					if (slv_ordf_tbl[in_com_sts_pnl.cmd].len_chk_adr != NULL)
					{
						//////// 戻り値にNULLを代入
						ret_st = slv_ordf_tbl[in_com_sts_pnl.cmd].len_chk_adr();
						////////戻り値(ret_st)で返す
						////////return (ret_st)
						return (ret_st);
					}
					///////【その他】
					else
					{
//@[C102] 2015-05-15 変更(香川) start
//@//@[-80] 2014-10-11 吉井(変更) start
//@//@						// データ長固定
//@//@						if ( d_in_com_inf.rx_buf[OFS_DLEN] != slv_ordf_tbl[in_com_sts_pnl.cmd].len )
//@//@						{
//@//@							// データ長異常のため、ヘッダ異常を返す
//@//@							return ((uchar)COM_ERROR_HEADER);
//@//@						}
//@//@						else
//@//@						{
//@//@							// コマンド、データ長正常
//@//@							return ((uchar)COM_NO_ERROR);
//@//@						}
//@						////////コマンドが一致している場合、データ長のチェックを行う。
//@
//@						////////【データ長チェック(旧フォーマット)】
//@						if ( d_in_com_inf.rx_buf[OFS_DLEN] == slv_ordf_tbl[in_com_sts_pnl.cmd].len )
//@						{
//@							/////////対応コマンドのフォーマット情報を更新(旧)
//@							update_format_info(in_com_sts_pnl.cmd,OFF);
//@							/////////戻り値←正常
//@							/////////return((uchar)COM_NO_ERROR)
//@							return ((uchar)COM_NO_ERROR);
//@						}
//@
//@						////////【データ長チェック(新フォーマット)】
//@						if ( d_in_com_inf.rx_buf[OFS_DLEN] == slv_ordf_tbl[in_com_sts_pnl.cmd].len_new )
//@						{
//@							/////////対応コマンドのフォーマット情報を更新(新)
//@							update_format_info(in_com_sts_pnl.cmd,ON);
//@							/////////戻り値←正常
//@							/////////return ((uchar)COM_NO_ERROR)
//@							return ((uchar)COM_NO_ERROR);
//@						}
//@
//@						////////【その他】
//@						////////戻り値←異常
//@						////////return ((uchar)COM_ERROR_HEADER)
//@						return ((uchar)COM_ERROR_HEADER);
//@//@[-80] 2014-10-11 吉井(変更) end
						//////// 受信対象の電文かチェックする
						ret_st = in_com_check_cmd(in_com_sts_pnl.cmd, d_in_com_inf.rx_buf[OFS_DLEN], COMU_FT_NORMAL);
						break;
//@[C102] 2015-05-15 変更(香川) end
					}
				}
			}
			/////【その他】
			else
			{
				////// フラグレジスタ退避(割込み禁止) 
				interrupt_flag = __get_interrupt_state();
				////// 割込み禁止
				__disable_interrupt();						
				//////データ長チェックに内部通信制御データ(バイト数)を格納
				chk_len = d_in_com_inf.control.rx.bn;
				////// フラグレジスタ復帰(割込み許可) 
				__set_interrupt_state(interrupt_flag);	
//@[C102] 2015-05-15 変更(香川) start
//@//@[-80] 2014-10-11 吉井(変更) start
//@//@				if ( chk_len != slv_ordf_tbl[in_com_sts_pnl.cmd].len )
//@//@				{
//@//@					// データ長異常のため、ヘッダ異常を返す
//@//@					return ((uchar)COM_ERROR_HEADER);
//@//@				}
//@//@				else
//@//@				{
//@//@					// コマンド、データ長正常
//@//@					return ((uchar)COM_NO_ERROR);
//@//@				}
//@				//////コマンドが一致している場合、データ長のチェックを行う。
//@
//@				///////【データ長チェック(旧フォーマット)】
//@				if ( chk_len == slv_ordf_tbl[in_com_sts_pnl.cmd].len )
//@				{
//@					///////データ長一致時は、対応コマンドのフォーマット情報を更新(旧)
//@					update_format_info(in_com_sts_pnl.cmd,OFF);
//@					///////戻り値←正常
//@					///////return ((uchar)COM_NO_ERROR)
//@					return ((uchar)COM_NO_ERROR);
//@				}
//@
//@				///////【データ長チェック(新フォーマット)】
//@				if ( chk_len == slv_ordf_tbl[in_com_sts_pnl.cmd].len_new )
//@				{
//@					///////データ長一致時は、対応コマンドのフォーマット情報を更新(新)
//@					update_format_info(in_com_sts_pnl.cmd,ON);
//@					///////戻り値←正常
//@					///////return ((uchar)COM_NO_ERROR)
//@					return ((uchar)COM_NO_ERROR);
//@				}
//@				///////戻り値←異常
//@				///////return ((uchar)COM_ERROR_HEADER)
//@				return ((uchar)COM_ERROR_HEADER);
//@//@[-80] 2014-10-11 吉井(変更) end
				/////// 受信対象の電文かチェックする
				ret_st = in_com_check_cmd(in_com_sts_pnl.cmd, chk_len, COMU_FT_NORMAL);
				break;
//@[C102] 2015-05-15 変更(香川) end
			}
		}
	}
	///Loop 1 end
//@[C102] 2015-05-15 変更(香川) start
//@	/// コマンド異常
//@	///戻り値(未定義コマンド(0x04))を返す
//@	///return ((uchar)COM_NON_COMM)
//@	return ((uchar)COM_NON_COMM);
	return (ret_st);
//@[C102] 2015-05-15 変更(香川) end
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: FRAMデータ書込み要求コマンドデータ長解析処理				
	ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.2.1.2.1										
	機能 		: 受信したFRAMデータ書込み要求のテータ長を解析する。		
	呼出し		: uchar ana_len_test_eep_wr(void)							
	引数		: なし														
	戻り値		: エラー情報												
						= COM_NO_ERROR：エラーなし							
						= COM_ERROR_HEADER：ﾍｯﾀﾞｰ､ﾌｯﾀ､通信ｵｰﾊﾞｰﾌﾛｰｴﾗｰ		
	備考		: なし														
****************************************************************************/
uchar ana_len_test_eep_wr(void)
{
	uchar	ret_st;								///ローカルデータ：戻り値

	///戻り値にヘッダー、フッタ、通信オーバーフローエラーを返す
	ret_st = COM_ERROR_HEADER;
	
//@[B040]2015-02-27 変更(三並) start
//@	///【データ長＝5/6/8/12byteの場合】
//@	if ((d_in_com_inf.rx_buf[OFS_DLEN] == COM_TEST_EEPROM_WR_LEN_5)
//@		|| ((d_in_com_inf.rx_buf[OFS_DLEN] == COM_TEST_EEPROM_WR_LEN_6))
//@		|| ((d_in_com_inf.rx_buf[OFS_DLEN] == COM_TEST_EEPROM_WR_LEN_8))
//@		|| ((d_in_com_inf.rx_buf[OFS_DLEN] == COM_TEST_EEPROM_WR_LEN_12)))
	///【データ長＝6/7/9/13byteの場合】
	if ((d_in_com_inf.rx_buf[OFS_DLEN] == (COM_TEST_EEPROM_WR_LEN_6))
		|| ((d_in_com_inf.rx_buf[OFS_DLEN] == (COM_TEST_EEPROM_WR_LEN_7)))
		|| ((d_in_com_inf.rx_buf[OFS_DLEN] == (COM_TEST_EEPROM_WR_LEN_9)))
		|| ((d_in_com_inf.rx_buf[OFS_DLEN] == (COM_TEST_EEPROM_WR_LEN_13))))
//@[B040]2015-02-27 変更(三並) end
	{
		////戻り値にエラーなしを返す
		ret_st = COM_NO_ERROR;	
	}
	///戻り値(ret_st)を返す
	///return(ret_st)
	return (ret_st);
}

//@[B040]2015-02-27 削除(三並) start
//@//@ [-05] 2014-10-30 追加(三並) start
//@/****************************************************************************
//@	ﾓｼﾞｭｰﾙ名	: 設定要求コマンドデータ長解析処理							
//@	ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.2.1.2.2										
//@	機能 		: 受信した設定要求コマンドのテータ長を解析する。			
//@	呼出し		: uchar ana_len_cmd_set(void)								
//@	引数		: なし														
//@	戻り値		: エラー情報												
//@						= COM_NO_ERROR：エラーなし							
//@						= COM_ERROR_HEADER：ﾍｯﾀﾞｰ､ﾌｯﾀ､通信ｵｰﾊﾞｰﾌﾛｰｴﾗｰ		
//@	備考		: なし														
//@****************************************************************************/
//@uchar ana_len_cmd_set(void)
//@{
//@	uchar	ret_st;							///ローカルデータ：戻り値
//@	SETCMD_REQ	*setcmd_req;				///ローカルデータ：設定コマンドデータ
//@
//@	///戻り値にヘッダー、フッタ、通信オーバーフローエラーを格納
//@	ret_st = COM_ERROR_HEADER;
//@	
//@	/// FRAM読出し/書込み情報を設定する
//@	setcmd_req = (SETCMD_REQ *)&d_in_com_inf.rx_buf[OFS_DFRONT + 2];
//@
//@	///【FREE_S設定要求時】
//@	if ((setcmd_req->set_chg & SET_FREE_S) != 0)
//@	{
//@		////【データ長＝50byteの場合正常】
//@		if (d_in_com_inf.rx_buf[OFS_DLEN] == COM_SET_CMD_LEN_50)
//@		{
//@			/////戻り値に エラーなし をセット
//@			ret_st = COM_NO_ERROR;
//@		}
//@	}
//@	/// 【FREE_S設定要求なし時】
//@	else
//@	{	
//@		////【データ長＝36byteの場合正常】
//@		if (d_in_com_inf.rx_buf[OFS_DLEN] == COM_SET_CMD_LEN_36)
//@		{
//@			/////戻り値に エラーなし をセット
//@			ret_st = COM_NO_ERROR;	
//@		}
//@	}
//@	///戻り値(ret_st)を返す
//@	///return(ret_st)
//@	return (ret_st);
//@}
//@//@ [-05] 2014-10-30 追加(三並) end
//@[B040]2015-02-27 削除(三並) end

//@[C102] 2015-05-15 追加(香川) start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: コマンドチェック処理										
  ﾓｼﾞｭｰﾙ番号	: OM.PNL.1.2.2.1.2.3										
  機能 			: 受信対象の電文かチェックする。							
  呼出し		: uchar in_com_check_cmd(const uchar cmd_no, 				
  						const uchar length, const uchar isSpecialFormat)	
  引数			: cmd_no 受信コマンド番号									
 				: length 受信データ長										
 				: isSpecialFormat 特殊フォーマット							
  戻り値		: エラー情報												
  						= COM_NO_ERROR：エラーなし							
  						= COM_ERROR_HEADER：ヘッダ異常						
  						= DEF_COM_ERR_DESTRUCTION：破棄						
  備考			: なし														
****************************************************************************/
uchar in_com_check_cmd(const uchar cmd_no, const uchar length, const uchar isSpecialFormat)
{
	uchar ver1_length = slv_ordf_tbl[in_com_sts_pnl.cmd].len;
	uchar ver2_length = slv_ordf_tbl[in_com_sts_pnl.cmd].len_new;
	uchar version = OFF;
	uchar ret = COM_NO_ERROR;
	uchar master_version = OFF;

	/// 正しいデータ長か確認し、データ長からコマンドバージョンを判定する.
	/// データ長が異常の場合はヘッダ異常を返す.
	/// 特殊フォーマットの場合、比較元データ長を２倍で比較する
	if (isSpecialFormat != COMU_FT_NORMAL)
	{
		ver1_length = ver1_length << 1;
		ver2_length = ver2_length << 1;
	}

	/// データ長チェック(コマンドVer1)
	if (length == ver1_length)
	{
		version = OFF;
	}
	/// データ長チェック(コマンドVer2)
	else if (length == ver2_length)
	{
		version = ON;
	}
	else
	{
		return(COM_ERROR_HEADER);
	}

	/// フォーマット情報の更新
	update_format_info(cmd_no, version);

	/// 初期通信完了かつVer.2対応コマンド(Ver.1とVer.2でデータ長が違うコマンド)で
	/// マスタと受信コマンドのバージョンチェックを行う.
	/// バージョン不一致ならバージョンエラー状態とし、破棄を返す.
	if ((d_in_com_inf.control.ini_com & d_in_com_inf.control.ini_com_data) == d_in_com_inf.control.ini_com_data)
	{
		if (ver1_length != ver2_length)
		{
			master_version = check_master_format_pnl();
			if (master_version != version)
			{
				ret = DEF_COM_ERR_DESTRUCTION;
				isVersionError = ON;
			}
		}

		//// バージョンエラー中は属性交信(CMD:01h)以外は、データ破棄を返す.
		if ((isVersionError == ON) && (cmd_no != SLV_CMD_MONI_ATTR))
		{
			ret = DEF_COM_ERR_DESTRUCTION;
		}
	}

	return(ret);
}
//@[C102] 2015-05-15 追加(香川) end

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: リプライフレーム送信待ち									
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3												
  機能 			: リプライフレーム送信を待つ。								
  呼出し		: void	in_com_wait_repf(void)								
  引数			: なし														
  戻り値		: なし														
  備考			:															
 ****************************************************************************/
void	in_com_wait_repf(void)
{
	uchar	ret_st;					///ローカルデータ：処理モジュール戻り値
	
	/// データ部解析テーブルより処理モジュールを実行し、処理モジュール戻り値に格納する
	ret_st = slv_ordf_tbl[in_com_sts_pnl.cmd].m_adr();
	
	///【戻り値が破棄】
	if ( ret_st == DEF_COM_ERR_DESTRUCTION )
	{
		//// アイドルに戻す 
		in_com_sts_pnl.status = (uchar)SLAVE_IDLE;
	}
	///【その他】
	else
	{
		//// エラーありでUART3エラーを設定する。
		//// 但しFRAM異常又は機能異常の場合は、UART0エラーを設定しない
		////【戻り値が エラーなし以外 かつ FRAM以上以外 かつ 機能異常以外 の場合】
		if ((ret_st != COM_NO_ERROR ) && (ret_st != COM_ERR_EEP) && (ret_st != COM_ERR_FUNC))
		{
			///// エラー情報(UART3エラービット)をセットする
			err_cnt.uart++;		
		}
		////内部通信ステータスにリプライフレーム作成を設定する
		in_com_sts_pnl.status = (uchar)SLAVE_MAKE_REPF;		
		////内部通信処理結果に戻り値を設定する
		in_com_sts_pnl.result = ret_st;
	}
	/// 内部通信情報(制御データ:受信フレーム解析ステータス)をアイドルに設定
	d_in_com_inf.control.rx_ana_sts = RX_ANA_IDLE;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 属性モニタ交信処理										
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.1											
  機能 			: モニタ系電文 属性モニタ交信処理を行う。					
  呼出し		: uchar	in_com_odrf_ana_cmd_moni_attr(void)					
  引数			: なし														
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_NON_COMM：未定義コマンド						
  備考			: なし														
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_moni_attr(void)
{
//@[-80] 2014-10-30 削除(荒木) start
//@	istate_t	interrupt_flag;					///ローカルデータ: 割込み状態フラグ
//@[-80] 2014-10-30 削除(荒木) end

	///【通常運転モード以外】
	if (mode.active_mode != MODE_UNTEN)
	{
		//// リプライ送信番号をNACKに設定
		in_com_sts_pnl.rep_no = REP_MON_NACK;
		//// 戻り値(未定義コマンド)で返す
		////return ( COM_NON_COMM )
		return ( COM_NON_COMM );
	}

	/// 内部通信情報(送信元情報) ← 受信電文(SA)
	d_in_com_inf.sa_inf = in_com_sts_pnl.sa_adr;

	/// リプライ送信番号を属性モニタリプライに設定
	in_com_sts_pnl.rep_no = REP_MON_ATR_01;

//@[-80] 2014-10-30 変更(荒木) start
//@ 割込み対象データではなく、排他制御不要のため削除
//@	interrupt_flag = __get_interrupt_state();
//@	__disable_interrupt();						// 割込み禁止
//@	d_in_com_inf.control.ini_com = INI_COM_ATTR;
//@	__set_interrupt_state(interrupt_flag);		// 割込み復活

	/// 内部通信情報(初期通信状態)に属性交信を設定
	d_in_com_inf.control.ini_com = INI_COM_ATTR;
//@[-80] 2014-10-30 変更(荒木) end

//@[-80] 2014-10-09 追加(吉井) start
	///フォーマットインフォをリセット
	memset(fmtinfo, OFF, sizeof(uchar) * SLV_CMD_NUM);
//@[-80] 2014-10-09 追加(吉井) end

//@[C102] 2015-05-15 追加(香川) start
	/// イニシャル交信開始なので、バージョンエラーを解除する
	isVersionError = OFF;
//@[C102] 2015-05-15 追加(香川) end

	/// 送信元情報により初期通信完了判定用データを設定する
	///【送信元情報（親局）がMDU】
	if ( d_in_com_inf.sa_inf == SA_MDU )
	{
		////初期通信状態を MDUの初期通信完了状態にする
		d_in_com_inf.control.ini_com_data = INI_COM_MDU_END;
	}
	///【送信元がMDU以外の場合】
	else
	{
		////初期通信状態を ETRの初期通信完了状態にする
		d_in_com_inf.control.ini_com_data = INI_COM_ETR_END;
	}
	/// MDU設定要求リセット(A.2)を実行する
	set_req_reset();										
	/// 異常表示タイマ設定処理(A.5)を実行する
	set_error_timer();									

	///戻り値(エラーなし)を返す
	///return ( COM_NO_ERROR )
	return ( COM_NO_ERROR );
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 警報データ通報処理										
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.2											
  機能 			: モニタ系電文 警報データ処理を行う。						
  呼出し		: uchar	in_com_odrf_ana_cmd_moni_alrm(void)					
  引数			: なし														
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= DEF_COM_ERR_DESTRUCTION：データ破棄				
 				:		= COM_NON_COMM：未定義コマンド						
  備考			: なし														
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_moni_alrm(void)
{
//@[-80] 2014-10-30 削除(荒木) start
//@	istate_t	interrupt_flag;				// 割込み状態フラグ
//@[-80] 2014-10-30 削除(荒木) end
	uchar		ini_com;					///ローカルデータ: 初期通信状態

	/// 通常運転モード以外の受信は、無効とする
	///【有効モード情報 が 通常運転モード以外】
	if (mode.active_mode != MODE_UNTEN)
	{
		//// リプライ送信番号をNACKに設定
		in_com_sts_pnl.rep_no = REP_MON_NACK;	
		////戻り値(未定義コマンド)を返す
		////return ( COM_NON_COMM )
		return ( COM_NON_COMM );	
	}
//@[-80] 2014-10-30 変更(荒木) start
//@ 割込み対象データではなく、排他制御不要のため削除
//@	interrupt_flag = __get_interrupt_state();
//@	__disable_interrupt();						// 割込み禁止
//@	ini_com = d_in_com_inf.control.ini_com;
//@	__set_interrupt_state(interrupt_flag);		// 割込み復活
	///初期通信状態に 初期通信完了判定用データをセット
	ini_com = d_in_com_inf.control.ini_com;
//@[-80] 2014-10-30 変更(荒木) end

	/// 初期通信が完了していない場合は破棄する
	///【初期通信状態 が 初期通信完了判定用データ と 異なる】
	if ( ini_com != d_in_com_inf.control.ini_com_data )
	{
		////戻り値(破棄)を返す
		////return ( DEF_COM_ERR_DESTRUCTION )
		return ( DEF_COM_ERR_DESTRUCTION );
	}
	
	/// 警報データ設定を行う
	/// 警報データ設定処理 (A.3)を実行する
	set_alrm_data(OFS_ALM_KEI);											
	/// リプライ送信番号をなしに設定
	in_com_sts_pnl.rep_no = REP_NONE;

	/// MDU設定要求リセット(A.2)を実行する
	set_req_reset();									
	/// 異常表示タイマ設定処理(A.5)を実行する
	set_error_timer();									

	///戻り値(エラーなし)を返す
	///return( COM_NO_ERROR )
	return ( COM_NO_ERROR );
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 設定データ(ETR)通報処理									
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.3											
  機能 			: モニタ系電文 設定データ(ETR)通報処理を行う。				
  呼出し		: uchar	in_com_odrf_ana_cmd_moni_etr(void)					
  引数			: なし														
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= DEF_COM_ERR_DESTRUCTION：データ破棄				
 				:		= COM_NON_COMM：未定義コマンド						
  備考			: なし														
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_moni_etr(void)
{
//@[-80] 2014-10-30 削除(荒木) start
//@	istate_t	interrupt_flag;				// 割込み状態フラグ
//@[-80] 2014-10-30 削除(荒木) end
	uchar		ini_com;					///ローカルデータ: 初期通信状態

	/// 通常運転モード以外の受信は、無効とする
	///【有効モード情報 が 通常運転モード以外】
	if (mode.active_mode != MODE_UNTEN)
	{
		//// リプライ送信番号をNACKに設定
		in_com_sts_pnl.rep_no = REP_MON_NACK;	
		////戻り値(未定義コマンド)を返す
		////return ( COM_NON_COMM )		
		return ( COM_NON_COMM );			
	}
//@[-80] 2014-10-30 変更(荒木) start
//@ 割込み対象データではなく、排他制御不要のため削除
//@	interrupt_flag = __get_interrupt_state();
//@	__disable_interrupt();						// 割込み禁止
//@	ini_com = d_in_com_inf.control.ini_com;
//@	__set_interrupt_state(interrupt_flag);		// 割込み復活
	///初期通信状態に 初期通信完了判定用データをセット
	ini_com = d_in_com_inf.control.ini_com;
//@[-80] 2014-10-30 変更(荒木) end
	///【内部通信情報(初期通信状態)に属性交信でない場合】
	if ( (ini_com & INI_COM_ATTR) == OFF )
	{
		////戻り値(破棄)を返す
		////return ( DEF_COM_ERR_DESTRUCTION )		
		return ( DEF_COM_ERR_DESTRUCTION );
	}

	/// 受信データを設定値モニタデータへコピーする
	/// 受信電文データセット(Z.5)を実行する
	LIB_rx_data_set(rep_etr_type_set_tbl, &d_in_com_inf.rx_buf[OFS_DFRONT] );		
	/// ETR1のアンペアフレームは、下位4ビットの値のみ保持する 
	d_set_mon.etr.etr1.iaf &= ETR1_IAF_MASK;

	///【 設定要求(ETR設定変更要求有無)が要求有りの場合】
	if ( d_set_req.etr_req == ON )
	{
		//// ETR設定要求送信完了確認(COM.PNL.1.2.3.3.2)を実行する
		in_com_etrreq_end();													
	}
	//// リプライ送信番号をなしに設定(ここではリプライしない)
	in_com_sts_pnl.rep_no = REP_NONE;

//@[-80] 2014-10-30 変更(荒木) start
//@ 割込み対象データではなく、排他制御不要のため削除
//@	interrupt_flag = __get_interrupt_state();
//@	__disable_interrupt();						// 割込み禁止
//@	ini_com = d_in_com_inf.control.ini_com;
//@	__set_interrupt_state(interrupt_flag);		// 割込み復活
	///初期通信状態に 初期通信完了判定用データをセット
	ini_com = d_in_com_inf.control.ini_com;
//@[-80] 2014-10-30 変更(荒木) end
	/// 【内部通信情報(初期通信状態)全電文未受信の場合】
	if ( ini_com != d_in_com_inf.control.ini_com_data )
	{
		//// 比較処理を行い不一致の場合初期化する
		//// 表示データ初期化処理(COM.PNL.1.2.3.3.1)を実行する
		in_com_disp_ini();														
	}

	/// 内部通信情報(初期通信状態)に設定データETR通報を設定
//@[-80] 2014-10-30 変更(荒木) start
//@ 割込み対象データではなく、排他制御不要のため削除
//@	interrupt_flag = __get_interrupt_state();
//@	__disable_interrupt();						// 割込み禁止
//@	d_in_com_inf.control.ini_com |= INI_COM_ETR_SET;
//@	__set_interrupt_state(interrupt_flag);		// 割込み復活
	d_in_com_inf.control.ini_com |= INI_COM_ETR_SET;
//@[-80] 2014-10-30 変更(荒木) end

	//// MDU設定要求リセット(A.2)を実行する
	set_req_reset();										// MDU設定要求リセット		<A.2>
	/// 異常表示タイマ設定処理(A.5)を実行する
	set_error_timer();								

	///戻り値(エラーなし)を返す
	///return ( COM_NO_ERROR )
	return ( COM_NO_ERROR );
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 表示データ初期化処理										
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.3.1											
  機能 			: データ比較を行い表示データの初期化を行う					
  呼出し		: void	in_com_disp_ini(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void	in_com_disp_ini(void)
{
//@ [B027] 2015-02-13 追加(三並)start
	uchar	loop_cnt;					///ローカルデータ：ループカウント
	char	ret_sts;					///ローカルデータ：戻り値
//@ [B027] 2015-02-13 追加(三並)end

	///設定値モニタと表示状態を比較する
	///【表示画面(種別)とETR1設定(種別)が異なる または
	///	 表示画面(極数)とETR1設定(極数)が異なる または
	///	 表示画面(用途種別)とETR1設定(用途種別)が異なる】
	if ( (dispsts.meter.lcd.btype != d_set_mon.etr.etr1.btype)
		|| (dispsts.meter.lcd.pole != d_set_mon.etr.etr1.pole)
		|| (dispsts.meter.lcd.utype != d_set_mon.etr.etr1.utype) )
	{
//@ [D002] 2016-06-21 変更(香川)start
//@		//// メインメニュー番号を計測値表示に設定
//@		dispsts.meter.lcd.main_menu = MENU1_METER;				
//@		//// 計測値表示有無を非表示中に設定
//@		dispsts.meter.lcd.disp_on_off = OFF;					
//@//@ [-10] 2014-10-27 変更(三並) start
//@//@		dispsts.meter.lcd.meter_num = DISP_I_EP;				// 計測値種別番号を電力量/複合に設定
//@		//// 計測値種別番号を電流に設定
//@		dispsts.meter.lcd.meter_num = DISP_I;					
//@//@ [-10] 2014-10-27 変更(三並) end
//@		//// 画面番号を０に設定
//@		dispsts.meter.lcd.disp_num = 0;							
		//// LCD表示状態の初期化
		init_dispsts_meter_lcd();	//// LCD表示状態初期化関数	<A.49>
//@ [D002] 2016-06-21 変更(香川)end
		///計測値表示をリセット
		memset(dispsts.lcdset,0,sizeof(dispsts.lcdset));

		/// 設定要求(MDU設定変更要求データ(変更要求データ[0]～[2]))の初期化
		d_set_req.mdu.set_chg[0] = 0;
		d_set_req.mdu.set_chg[1] = 0;
		d_set_req.mdu.set_chg[2] = 0;
		
		/// 設定要求(MDU設定変更要求有無)を要求なしに設定
		d_set_req.mdu_req = OFF;

		/// 設定要求(ETR設定変更要求データ(変更要求データ[0]～[2]))の初期化
		d_set_req.etr.set_chg[0] = 0;
		d_set_req.etr.set_chg[1] = 0;
		d_set_req.etr.set_chg[2] = 0;
		
		/// 設定要求(ETR設定変更要求有無)を要求なしに設定
		d_set_req.etr_req = OFF;

//@ [B040] 2015-02-13 追加(三並)start
		dispsts.meter.lcd.btype = (uchar)d_set_mon.etr.etr1.btype;	//// 遮断器種別
		dispsts.meter.lcd.pole  = (uchar)d_set_mon.etr.etr1.pole;	//// 極数
		dispsts.meter.lcd.utype = (uchar)d_set_mon.etr.etr1.utype;	//// 用途別種別
		//// リクエスト情報(EEPROM書込み要求)をON
		req_inf.request.eeprom_write = ON;
		//// リクエスト情報(EEPROM読書き項目)を表示状態記憶に設定
		req_inf.req_detail.eeprom_rw = EEP_DISPSTS;
		//// I2Cプログラムメイン処理(B.2)を実行する
		ret_sts = i2c_com();
//@ [B040] 2015-02-13 追加(三並)end
//@ [B027] 2015-02-19 追加(三並)start
        ///FREE_S設定値を登録なしにリセット
        memset(&lcd_set.lcd3.meter_free_sel[0][0],0x00,24);
		////Loop 1 start
		for ( loop_cnt = EEP_FREE_SET1P; loop_cnt <= EEP_FREE_SET4P; loop_cnt++ )
		{
			///// リクエスト情報(FRAM読書き項目)にデータ設定
			req_inf.req_detail.eeprom_rw = loop_cnt;
			///// リクエスト情報(FRAM書込み要求)をON
			req_inf.request.eeprom_write = ON;
			///// I2Cプログラムメイン処理(B.2)を実行する
			ret_sts = i2c_com();
			///// 戻り値が異常な場合は処理終了する
			if ( ret_sts != RET_COMPLETE )
			{
				//////関数を終了する
				//////return
				return;
			}
		}
		////Loop 1 end
//@ [B027] 2015-02-19 追加(三並)end


	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ETR設定要求送信完了確認									
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.3.2											
  機能 			: ETR設定要求送信完了確認処理を行う。						
  呼出し		: void	in_com_etrreq_end(void)								
  引数			: なし														
  戻り値		: なし														
  備考			:															
 ****************************************************************************/
void in_com_etrreq_end(void)
{
	ushort*		preq_data;					///ローカルデータ：変更要求データ
	ushort*		preq_etrdata;				///ローカルデータ：変更ETRデータ
	ushort*		pset_etrdata;				///ローカルデータ：モニタデータ
	uchar		etr_cnt;					///ローカルデータ：カウンタetr
	uchar		data_cnt;					///ローカルデータ：カウンタdata
	
	/// 設定変更要求[0]～[2]までチェック
	///Loop 1 start
	for ( etr_cnt = 0; etr_cnt < ETRMDU_REQ_MAX; etr_cnt++ )
	{
		//// 設定要求(ETR設定変更要求データ)のポインタセット
		preq_data = etr_req_tbl[etr_cnt].p_req_data;
		//// 設定要求(ETR設定変更データ)のポインタセット
		preq_etrdata = etr_req_tbl[etr_cnt].p_req_etrmdudata;
		//// 設定値モニタデータのポインタセット
		pset_etrdata = etr_req_tbl[etr_cnt].p_set_etrmdudata;
		////Loop 2 start
		for ( data_cnt = 0; data_cnt < etr_req_tbl[etr_cnt].loop_cnt_max; data_cnt++ )
		{
			///// 【設定変更要求あり】
			if ( ((*preq_data >> data_cnt) & 0x01) == ON )
			{
				////// 【データ不一致の場合】
				if ( *preq_etrdata != *pset_etrdata )
				{
					///////関数を終了する
					///////return
					return;
				}
			}
			///// 次データへポインタの更新
			/////変更要求データをインクリメント
			/////変更ETRデータをインクリメント
			preq_etrdata++;
			pset_etrdata++;
		}
		////Loop 2 end
	}
	///Loop 1 end
	/// 設定要求(ETR設定変更要求データ(ETR設定変更要求有無))をクリア
	d_set_req.etr_req = OFF;
	/// 設定要求(ETR設定変更要求データ(変更要求データ)[0]～[2])をクリア
	d_set_req.etr.set_chg[0] = 0;
	d_set_req.etr.set_chg[1] = 0;
	d_set_req.etr.set_chg[2] = 0;
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 設定データ(MDU)通報処理									
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.4>											
  機能 			: モニタ系電文 設定データ(MDU)通報処理を行う。				
  呼出し		: uchar	in_com_odrf_ana_cmd_moni_mdu(void)					
  引数			: なし														
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= DEF_COM_ERR_DESTRUCTION：データ破棄				
 				:		= COM_NON_COMM：未定義コマンド						
  備考			: なし														
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_moni_mdu(void)
{
//@[-80] 2014-10-30 削除(荒木) start
//@	istate_t	interrupt_flag;				// 割込み状態フラグ
//@[-80] 2014-10-30 削除(荒木) end
	uchar		ini_com;					///ローカルデータ：内部通信情報

	/// 【通常運転モード以外】
	if (mode.active_mode != MODE_UNTEN)
	{
		//// リプライ送信番号をNACKに設定
		in_com_sts_pnl.rep_no = REP_MON_NACK;	
		////戻り値(未定義コマンド)を返す
		////return ( COM_NON_COMM )
		return ( COM_NON_COMM );		
	}

//@[-80] 2014-10-30 変更(荒木) start
//@ 割込み対象データではなく、排他制御不要のため削除
//@	interrupt_flag = __get_interrupt_state();
//@	__disable_interrupt();						// 割込み禁止
//@	ini_com = d_in_com_inf.control.ini_com;
//@	__set_interrupt_state(interrupt_flag);		// 割込み復活
	///初期通信状態に 初期通信完了判定用データをセット
	ini_com = d_in_com_inf.control.ini_com;
//@[-80] 2014-10-30 変更(荒木) end
	/// 【内部通信情報(初期通信状態)に属性交信でない場合】
	if ( (ini_com & INI_COM_ATTR) == OFF )
	{
		////戻り値(破棄)を返す
		////return ( DEF_COM_ERR_DESTRUCTION )
		return ( DEF_COM_ERR_DESTRUCTION );
	}

	/// 受信データを設定値モニタデータへコピーする
	/// 受信電文データセット(Z.5)を実行する
	LIB_rx_data_set(rep_mdu_type_set_tbl, &d_in_com_inf.rx_buf[OFS_DFRONT] );	

	/// 【設定要求(MDU設定変更要求有無)が要求有りの場合】
	if ( d_set_req.mdu_req == ON )
	{
		//// MDU設定要求送信完了確認(COM.PNL.1.2.3.4.1)を実行する
		in_com_mdureq_end();													
	}
	/// リプライ送信番号をなしに設定(ここではリプライしない)
	in_com_sts_pnl.rep_no = REP_NONE;
	/// 内部通信情報(初期通信状態)に設定データMDU通報を設定
//@[-80] 2014-10-30 変更(荒木) start
//@ 割込み対象データではなく、排他制御不要のため削除
//@	interrupt_flag = __get_interrupt_state();
//@	__disable_interrupt();						// 割込み禁止
//@	d_in_com_inf.control.ini_com |= INI_COM_MDU_SET;
//@	__set_interrupt_state(interrupt_flag);		// 割込み復活
	d_in_com_inf.control.ini_com |= INI_COM_MDU_SET;
//@[-80] 2014-10-30 変更(荒木) end

	//// MDU設定要求リセット(A.2)を実行する
	set_req_reset();										// MDU設定要求リセット		<A.2>
	/// 異常表示タイマ設定処理(A.5)を実行する
	set_error_timer();									// 異常表示タイマ設定処理	<A.5>

	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )
	return ( COM_NO_ERROR );
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: MDU設定要求送信完了確認									
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.4.1											
  機能 			: MDU設定要求送信完了確認処理を行う。						
  呼出し		: void	in_com_mdureq_end(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void in_com_mdureq_end(void)
{
	ushort		*preq_data;					///ローカルデータ：変更要求データ
	ushort		*preq_etrdata;				///ローカルデータ：変更ETRデータ
	ushort		*pset_etrdata;				///ローカルデータ：モニタデータ
	uchar		data_cnt;					///ローカルデータ：カウンタ
	
	/// 設定要求(MDU設定変更要求データ)のポインタセット
	preq_data = mdu_req_tbl.p_req_data;
	/// 設定要求(MDU設定変更データ)のポインタセット
	preq_etrdata = mdu_req_tbl.p_req_etrmdudata;
	/// 設定値モニタデータのポインタセット
	pset_etrdata = mdu_req_tbl.p_set_etrmdudata;
	
	///Loop 1 start
	for ( data_cnt = 0; data_cnt < mdu_req_tbl.loop_cnt_max; data_cnt++ )
	{
		////(相線式、相切替設定値、警報保持方式、デマンド時限、パルス単位のみチェック)
		//// 【設定変更要求がある】
		if ( ((*preq_data >> data_cnt) & 0x01) == ON )
		{
			/////【データ不一致の場合】
			if ( *preq_etrdata != *pset_etrdata )
			{
				////// 関数を終了する
				//////return 
				return;
			}
		}
		//// 次データへポインタの更新
		////変更要求データをインクリメント
		preq_etrdata++;
		////変更ETRデータをインクリメント		
		pset_etrdata++;
	}
	///Loop 1 end

	// 設定要求(MDU設定変更要求データ(変更要求データ))をクリア
	d_set_req.mdu.set_chg[0] = 0;
	d_set_req.mdu.set_chg[2] = 0;
	///【変更要求データ[1]が0】
	if ( d_set_req.mdu.set_chg[1] == 0 )
	{
		//// 設定要求(MDU設定変更要求データ(MDU設定変更要求有無))をクリア
		d_set_req.mdu_req = OFF;
	}
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 計測データ(MDU現在値)通報処理								
   ﾓｼﾞｭｰﾙ番号	: 1.1.2.3.5													
   機能 		: モニタ系電文 計測データ(MDU現在値)通報処理を行う。		
   呼出し		: uchar	in_com_odrf_ana_cmd_moni_mdu_val(void)				
   引数			: なし														
   戻り値		: ステータス												
 						= COM_NO_ERROR				エラーなし				
 						= DEF_COM_ERR_DESTRUCTION	データ破棄				
 						= COM_NON_COMM：未定義コマンド						
   備考			: なし														
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_moni_mdu_val(void)
{
//@[-80] 2014-10-30 削除(荒木) start
//@	istate_t	interrupt_flag;			///ローカルデータ：割込み状態フラグ
//@[-80] 2014-10-30 削除(荒木) end
	uchar		ini_com;				///ローカルデータ：内部通信情報
	uchar		emg_flg = ON;			///ローカルデータ：事故情報エラーフラグ
	uchar		oldLen;					///ローカルデータ：データ長(旧フォーマット)

	/// 【通常運転モード以外】
	if (mode.active_mode != MODE_UNTEN)
	{
		//// リプライ送信番号をNACKに設定
		in_com_sts_pnl.rep_no = REP_MON_NACK;	
		
		//// 戻り値(未定義コマンド)で返す
		////return ( COM_NON_COMM )
		return ( COM_NON_COMM );	
	}

	///属性交信でない場合は破棄
//@[-80] 2014-10-30 変更(荒木) start
//@ 割込み対象データではなく、排他制御不要のため削除
//@	interrupt_flag = __get_interrupt_state();
//@	__disable_interrupt();						/// 割込み禁止
//@	ini_com = d_in_com_inf.control.ini_com;
//@	__set_interrupt_state(interrupt_flag);		/// 割込み復活
	///内部通信情報に(制御データ：初期通信状態)をセット
	ini_com = d_in_com_inf.control.ini_com;
//@[-80] 2014-10-30 変更(荒木) end
	///【属性交信受信でない】
	if ( (ini_com & INI_COM_ATTR) == OFF )
	{
		//// 戻り値(破棄)で返す
		////return ( DEF_COM_ERR_DESTRUCTION )
		return ( DEF_COM_ERR_DESTRUCTION );	
	}

	/// 新旧フォーマット共通処理
	/// 受信データを計測値データ(MDU計測値現在値)へコピーする
	/// 受信電文データセット(Z.5)を実行する
	LIB_rx_data_set(rep_mdu_type_val_tbl, &d_in_com_inf.rx_buf[OFS_DFRONT] );

	/// 下記のデータは負の値を考慮するため再格納する
	///符号付6バイト->llong変換(COM.LIB.1)を実行する(電力現在値)
	chg_6byte2llong( (llong *)&d_meter.mdu.w_data );	
	///符号付6バイト->llong変換(COM.LIB.1)を実行する(電力デマンド現在値)
	chg_6byte2llong( (llong *)&d_meter.mdu.wd_data );	
	///符号付6バイト->llong変換(COM.LIB.1)を実行する(無効電力現在値)
	chg_6byte2llong( (llong *)&d_meter.mdu.var_data );	
	///符号付6バイト->llong変換(COM.LIB.1)を実行する(無効電力デマンド現在値)
	chg_6byte2llong( (llong *)&d_meter.mdu.vard_data );		

//@[-80] 2014-10-11 吉井(追加) start
	/// 新フォーマット処理
	///【新フォーマットの場合】
	if (fmtinfo[in_com_sts_pnl.cmd] == ON)
	{
		//// 拡張分の受信データを計測値データ(MDU計測値現在値)へコピーする
		oldLen = slv_ordf_tbl[in_com_sts_pnl.cmd].len;
		//// 受信電文データセット(Z.5)を実行する
		LIB_rx_data_set(rep_mdu_type_val_ext_tbl, &d_in_com_inf.rx_buf[OFS_DFRONT+oldLen] );

		//// 拡張データを有効とする
		d_meter.mdu.ext.en = ON;
	}
	///【旧フォーマットの場合】
	else
	{
		//// 拡張データを無効とする
		d_meter.mdu.ext.en = OFF;
	}
//@[-80] 2014-10-11 吉井(追加) end

	/// 事故情報データ設定
	d_trip_inf.trip_on_off = (d_meter.mdu.mdu_fault.fault >> 7) & 0x01;
	/// 事故発生の有無チェック
	///【事故発生がOFF】
	if (d_trip_inf.trip_on_off == OFF)
	{
		//// 事故情報発生表示中フラグを非表示中にセットする。
		dispcnt.tr_disp = OFF;
	}
	///【事故発生がON】
	else
	{
		//// 事故原因の設定
		d_trip_inf.fault = (d_meter.mdu.mdu_fault.fault >> 4) & 0x0007;
		//// CT定格/最大定格感度電流の設定
		d_trip_inf.ict = (d_meter.mdu.mdu_fault.fault) & 0x000f;
		//// 事故電流(受信データ)の設定
		d_trip_inf.ifault = d_meter.mdu.mdu_fault.ifault;
		//// 事故電流(算出データ)の設定
		//// 事故電流算出処理(COM.PNL.1.1.1.1)を実行する
		emg_flg = emg_data_calc();						
		////【事故情報エラーフラグがOFFでない】
		if ( emg_flg != OFF )
		{
			///// エラー情報(事故情報エラービット)をセットする
			err_status |= ERR_INF_ALARM;
		}
	}

	/// 警報データ設定
	/// 警報データ設定処理(A.3)を実行する
	set_alrm_data(OFS_ALM_MDU);										

	/// リプライ送信番号をなしに設定(ここではリプライしない)
	in_com_sts_pnl.rep_no = REP_NONE;

	/// 内部通信情報(初期通信状態)に計測データ(MDU現在値)通報を設定
//@[-80] 2014-10-30 変更(荒木) start
//@ 割込み対象データではなく、排他制御不要のため削除
//@	interrupt_flag = __get_interrupt_state();
//@	__disable_interrupt();						/// 割込み禁止
//@	d_in_com_inf.control.ini_com |= INI_COM_MDU_METER;
//@	__set_interrupt_state(interrupt_flag);		/// 割込み復活
	d_in_com_inf.control.ini_com |= INI_COM_MDU_METER;
//@[-80] 2014-10-30 変更(荒木) end

	//// MDU設定要求リセット(A.2)を実行する
	set_req_reset();														/// MDU設定要求リセット		<A.2>
	/// 異常表示タイマ設定処理(A.5)を実行する
	set_error_timer();														/// 異常表示タイマ設定処理	<A.5>

	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )
	return ( COM_NO_ERROR );
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 計測データ(MDU最大値)通報処理								
   ﾓｼﾞｭｰﾙ番号	: 1.1.2.3.6													
   機能 		: モニタ系電文 計測データ(MDU最大値)通報処理を行う。		
   呼出し		: uchar	in_com_odrf_ana_cmd_moni_mdu_max(void)				
   引数			: なし														
   戻り値		: ステータス												
 						= COM_NO_ERROR				エラーなし				
 						= DEF_COM_ERR_DESTRUCTION	データ破棄				
						= COM_NON_COMM：未定義コマンド						
   備考			: なし														
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_moni_mdu_max(void)
{
//@[-80] 2014-10-30 削除(荒木) start
//@	istate_t	interrupt_flag;			/// 割込み状態フラグ
//@[-80] 2014-10-30 削除(荒木) end
	uchar		ini_com;				///ローカルデータ：内部通信情報
	uchar		oldLen;					///ローカルデータ：データ長(旧フォーマット)

	/// 通常運転モード以外は、無効
	if (mode.active_mode != MODE_UNTEN)
	{
		//// リプライ送信番号をNACKに設定
		in_com_sts_pnl.rep_no = REP_MON_NACK;
			
		//// 戻り値(未定義コマンド)で返す
		////return ( COM_NON_COMM )		
		return ( COM_NON_COMM );		
	}

	///属性交信でない場合は破棄
//@[-80] 2014-10-30 変更(荒木) start
//@ 割込み対象データではなく、排他制御不要のため削除
//@	interrupt_flag = __get_interrupt_state();
//@	__disable_interrupt();						/// 割込み禁止
//@	ini_com = d_in_com_inf.control.ini_com;
//@	__set_interrupt_state(interrupt_flag);		/// 割込み復活
	///内部通信情報に(制御データ：初期通信状態)をセット
	ini_com = d_in_com_inf.control.ini_com;
//@[-80] 2014-10-30 変更(荒木) end
	///【属性交信でない場合】
	if ( (ini_com & INI_COM_ATTR) == OFF )
	{
		//// 戻り値(破棄)で返す
		////return ( DEF_COM_ERR_DESTRUCTION )		
		return ( DEF_COM_ERR_DESTRUCTION );		
	}

	/// 新旧フォーマット共通処理
	/// 受信データを計測値データ(MDU計測値最大値)へコピーする
	/// 受信電文データセット(Z.5)を実行する
	LIB_rx_data_set(rep_mdu_type_vmax_tbl, &d_in_com_inf.rx_buf[OFS_DFRONT] );	

	/// 下記のデータは負の値を考慮するため再格納する	
	///符号付6バイト->llong変換(COM.LIB.1)を実行する(電力デマンド最大値)
	chg_6byte2llong( (llong *)&d_meter.mdu_max.wd_max.data );	
	///符号付6バイト->llong変換(COM.LIB.1)を実行する(無効電力デマンド最大値)
	chg_6byte2llong( (llong *)&d_meter.mdu_max.vard_max.data );	

//@[-80] 2014-10-11 吉井(追加) start
	/// 新フォーマット処理
	///【新フォーマットの場合】
	if (fmtinfo[in_com_sts_pnl.cmd] == ON)
	{
		//// 新フォーマット時は、拡張分の受信データを計測値データ(MDU計測値現在値)へコピーする
		oldLen = slv_ordf_tbl[in_com_sts_pnl.cmd].len;
		//// 受信電文データセット(Z.5)を実行する
		LIB_rx_data_set(rep_mdu_type_vmax_ext_tbl, &d_in_com_inf.rx_buf[OFS_DFRONT+oldLen] );
		//// 拡張データを有効とする
		d_meter.mdu_max.ext.en = ON;
	}
	///【旧フォーマットの場合】
	else
	{
		//// 拡張データを無効とする
		d_meter.mdu_max.ext.en = OFF;
	}
//@[-80] 2014-10-11 吉井(追加) end

	/// リプライ送信番号をなしに設定(ここではリプライしない)
	in_com_sts_pnl.rep_no = REP_NONE;

	/// 内部通信情報(初期通信状態)に計測データ(MDU最大値)通報を設定
//@[-80] 2014-10-30 変更(荒木) start
//@ 割込み対象データではなく、排他制御不要のため削除
//@	interrupt_flag = __get_interrupt_state();
//@	__disable_interrupt();						/// 割込み禁止
//@	d_in_com_inf.control.ini_com |= INI_COM_MDU_METER_MAX;
//@	__set_interrupt_state(interrupt_flag);		/// 割込み復活
	d_in_com_inf.control.ini_com |= INI_COM_MDU_METER_MAX;
//@[-80] 2014-10-30 変更(荒木) end

	//// MDU設定要求リセット(A.2)を実行する
	set_req_reset();												/// MDU設定要求リセット		<A.2>
	/// 異常表示タイマ設定処理(A.5)を実行する
	set_error_timer();												/// 異常表示タイマ設定処理	<A.5>
	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )
	return ( COM_NO_ERROR );
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 計測データ(ETR/NV)通報処理								
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.7											
  機能 			: モニタ系電文 計測データ(ETR/NV)通報処理を行う。			
  呼出し		: uchar	in_com_odrf_ana_cmd_moni_mdu_etrnv(void)			
  引数			: なし														
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= DEF_COM_ERR_DESTRUCTION：データ破棄				
 				:		= COM_NON_COMM：未定義コマンド						
  備考			: なし															
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_moni_mdu_etrnv(void)
{
//@[-80] 2014-10-30 削除(荒木) start
//@	istate_t	interrupt_flag;				// 割込み状態フラグ
//@[-80] 2014-10-30 削除(荒木) end
	uchar		ini_com;					///ローカルデータ：内部通信情報

	/// 通常運転モード以外の受信は、無効とする
	if (mode.active_mode != MODE_UNTEN)
	{
		//// リプライ送信番号をNACKに設定
		in_com_sts_pnl.rep_no = REP_MON_NACK;	
		//// 戻り値(未定義コマンド)で返す
		////return ( COM_NON_COMM )	
		return ( COM_NON_COMM );				
	}

//@[-80] 2014-10-30 変更(荒木) start
//@ 割込み対象データではなく、排他制御不要のため削除
//@	interrupt_flag = __get_interrupt_state();
//@	__disable_interrupt();						// 割込み禁止
//@	ini_com = d_in_com_inf.control.ini_com;
//@	__set_interrupt_state(interrupt_flag);		// 割込み復活
	///内部通信情報に(制御データ：初期通信状態)をセット
	ini_com = d_in_com_inf.control.ini_com;
//@[-80] 2014-10-30 変更(荒木) end
	///【内部通信情報(初期通信状態)が属性交信でない場合】
	if ( (ini_com & INI_COM_ATTR) == OFF )
	{
		//// 戻り値(破棄)で返す
		////return ( DEF_COM_ERR_DESTRUCTION )			
		return ( DEF_COM_ERR_DESTRUCTION );
	}

	/// 受信データを計測値データ(ETR/NV)へコピーする
	/// 受信電文データセット(Z.5)を実行する
	LIB_rx_data_set(rep_etrnv_type_val_tbl, &d_in_com_inf.rx_buf[OFS_DFRONT] );	

	/// 警報データ設定
	/// 警報データ設定処理(A.3)を実行する
	set_alrm_data(OFS_ALM_ETR);													

	/// リプライ送信番号をなしに設定(ここではリプライしない)
	in_com_sts_pnl.rep_no = REP_NONE;

	/// 内部通信情報(初期通信状態)に計測データ(ETR/NV)通報を設定
//@[-80] 2014-10-30 変更(荒木) start
//@ 割込み対象データではなく、排他制御不要のため削除
//@	interrupt_flag = __get_interrupt_state();
//@	__disable_interrupt();						// 割込み禁止
//@	d_in_com_inf.control.ini_com |= INI_COM_ETR_METER;
//@	__set_interrupt_state(interrupt_flag);		// 割込み復活
	d_in_com_inf.control.ini_com |= INI_COM_ETR_METER;
//@[-80] 2014-10-30 変更(荒木) end

	//// MDU設定要求リセット(A.2)を実行する
	set_req_reset();																// MDU設定要求リセット		<A.2>
	/// 異常表示タイマ設定処理(A.5)を実行する
	set_error_timer();															// 異常表示タイマ設定処理	<A.5>

	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )
	return ( COM_NO_ERROR );
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 属性モニタ処理											
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.8											
  機能 			: モニタ系電文 属性モニタ処理を行う。						
  呼出し		: uchar	in_com_odrf_ana_cmd_moni_attrmon(void)				
  引数			: なし														
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
  備考			: なし														
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_moni_attrmon(void)
{
	/// リプライ送信番号を属性モニタに設定
	in_com_sts_pnl.rep_no = REP_MON_ATR_b2;

	/// 異常表示タイマ設定処理(A.5)を実行する
	set_error_timer();						

	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )
	return ( COM_NO_ERROR );
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ポート状態モニタ処理										
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.9											
  機能 			: モニタ系電文 ポート状態モニタ処理を行う。					
  呼出し		: uchar	in_com_odrf_ana_cmd_moni_portmon(void)				
  引数			: なし														
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_NON_COMM：未定義コマンド						
 				:		= COM_ERR_DATA：データ異常							
  備考			: なし														
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_moni_portmon(void)
{
	uchar	mon_port;						///ローカルデータ： 読出しポート

	/// 【通常運転モード】の受信は、無効とする
	if (mode.active_mode == MODE_UNTEN)
	{
		/// リプライ送信番号をNACKに設定（個別スルーテスト用）
		in_com_sts_pnl.rep_no = REP_MON_NACK_TEST;
		//// 戻り値(未定義コマンド)で返す
		////return ( COM_NON_COMM )	
		return ( COM_NON_COMM );	
	}
	/// モニタするポート番号読出し
	mon_port = d_in_com_inf.rx_buf[OFS_DFRONT + 2];

	///【ポート範囲が01h～08h以外】
	if ((mon_port != PORT_NO_1)
	 && (mon_port != PORT_NO_2)
	 && (mon_port != PORT_NO_3)
	 && (mon_port != PORT_NO_4)
	 && (mon_port != PORT_NO_5)
	 && (mon_port != PORT_NO_6)
	 && (mon_port != PORT_NO_7)
	 && (mon_port != PORT_NO_8))
	{
		//// リプライ送信番号をNACKに設定（個別スルーテスト用）
		in_com_sts_pnl.rep_no = REP_MON_NACK_TEST;

		////戻り値(データ異常)を返す
		////return ( COM_ERR_DATA )
		return ( COM_ERR_DATA );
	}

	/// ポートアドレスを格納する
	in_com_sts_pnl.port_adr = d_in_com_inf.rx_buf[OFS_DFRONT+2];
	
	/// リプライ送信番号をポートモニタに設定
	in_com_sts_pnl.rep_no = REP_MON_PORT;

	/// 異常表示タイマ設定処理(A.5)を実行する
	set_error_timer();				

	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )
	return ( COM_NO_ERROR );
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 起動開始通報処理											
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.10											
  機能 			: その他電文 起動開始通報処理を行う。						
  呼出し		: uchar	in_com_odrf_ana_cmd_moni_start(void)				
  引数			: なし														
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= DEF_COM_ERR_DESTRUCTION：データ破棄				
 				:		= COM_NON_COMM：未定義コマンド						
  備考			: なし														
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_moni_start(void)
{
	/// 【通常運転モード以外】
	if (mode.active_mode != MODE_UNTEN)
	{
		//// リプライ送信番号をNACKに設定
		in_com_sts_pnl.rep_no = REP_MON_NACK;	
		//// 戻り値(未定義コマンド)で返す
		////return ( COM_NON_COMM )			
		return ( COM_NON_COMM );	
	}

	/// リプライ送信番号をなしに設定(ここではリプライしない)
	in_com_sts_pnl.rep_no = REP_NONE;

	/// MDU設定要求リセット(A.2)を実行する
	set_req_reset();						
	/// 異常表示タイマ設定処理(A.5)を実行する
	set_error_timer();						

	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )
	return ( COM_NO_ERROR );
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 設定変更要求(ETR)交信処理									
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.11											
  機能 			: 設定系電文 設定変更要求(ETR)交信処理を行う。				
  呼出し		: uchar	in_com_odrf_ana_cmd_set_etr_req(void)				
  引数			: なし														
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= DEF_COM_ERR_DESTRUCTION：データ破棄				
 				:		= COM_NON_COMM：未定義コマンド						
  備考			: なし														
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_set_etr_req(void)
{
//@[-80] 2014-10-30 削除(荒木) start
//@	istate_t	interrupt_flag;				// 割込み状態フラグ
//@[-80] 2014-10-30 削除(荒木) end
	uchar		ini_com;					///ローカルデータ：内部通信情報

	/// 【通常運転モード以外】
	if (mode.active_mode != MODE_UNTEN)
	{
		//// リプライ送信番号をNACKに設定
		in_com_sts_pnl.rep_no = REP_MON_NACK;	
		//// 戻り値(未定義コマンド)で返す
		////return ( COM_NON_COMM )	
		return ( COM_NON_COMM );	
	}

//@[-80] 2014-10-30 変更(荒木) start
//@ 割込み対象データではなく、排他制御不要のため削除
//@	interrupt_flag = __get_interrupt_state();
//@	__disable_interrupt();						// 割込み禁止
//@	ini_com = d_in_com_inf.control.ini_com;
//@	__set_interrupt_state(interrupt_flag);		// 割込み復活
	///内部通信情報に(制御データ：初期通信状態)をセット
	ini_com = d_in_com_inf.control.ini_com;
//@[-80] 2014-10-30 変更(荒木) end
	/// 【内部通信情報(初期通信状態)に属性交信でない場合】
	if ( (ini_com & INI_COM_ATTR) == OFF )
	{
		//// 戻り値(破棄)で返す
		////return ( DEF_COM_ERR_DESTRUCTION )			
		return ( DEF_COM_ERR_DESTRUCTION );
	}

	///【設定要求(MDU設定変更要求有無)がONの場合】
	if ( d_set_req.mdu_req == ON )
	{
		//// 設定要求(MDU設定変更要求データ(変更要求データ[0]～[2]))の初期化
		d_set_req.mdu.set_chg[0] = 0;
		d_set_req.mdu.set_chg[1] = 0;
		d_set_req.mdu.set_chg[2] = 0;
		//// 設定要求(MDU設定変更要求有無)を要求なしに設定
		d_set_req.mdu_req = OFF;
	}

	////【設定要求(ETR設定変更要求データ)がある場合】
	if ( (d_set_req.etr.set_chg[0] != 0) ||
	     (d_set_req.etr.set_chg[1] != 0) ||
	     (d_set_req.etr.set_chg[2] != 0) )
	{
		//// リプライ送信番号をETR変更要求ありに設定
		in_com_sts_pnl.rep_no = REP_SET_ETR_REQ;
	}
	////【その他】
	else
	{
		//// リプライ送信番号をETR変更要求なしに設定
		in_com_sts_pnl.rep_no = REP_SET_ETR_NOREQ;
	}

	//// MDU設定要求リセット(A.2)を実行する
	set_req_reset();							
	/// 異常表示タイマ設定処理(A.5)を実行する
	set_error_timer();							

	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )
	return ( COM_NO_ERROR );
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 設定変更要求(MDU)交信処理									
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.12>											
  機能 			: 設定系電文 設定変更要求(MDU)交信処理を行う。				
  呼出し		: uchar	in_com_odrf_ana_cmd_set_mdu_req(void)				
  引数			: なし														
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= DEF_COM_ERR_DESTRUCTION：データ破棄				
 				:		= COM_NON_COMM：未定義コマンド						
  備考			: なし														
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_set_mdu_req(void)
{
//@[-80] 2014-10-30 削除(荒木) start
//@	istate_t	interrupt_flag;				// 割込み状態フラグ
//@[-80] 2014-10-30 削除(荒木) end
	uchar		ini_com;					///ローカルデータ：内部通信情報

	/// 【通常運転モード以外】
	if (mode.active_mode != MODE_UNTEN)
	{
		//// リプライ送信番号をNACKに設定
		in_com_sts_pnl.rep_no = REP_MON_NACK;	
		//// 戻り値(未定義コマンド)で返す
		////return ( COM_NON_COMM )			
		return ( COM_NON_COMM );	
	}

//@[-80] 2014-10-30 変更(荒木) start
//@ 割込み対象データではなく、排他制御不要のため削除
//@	interrupt_flag = __get_interrupt_state();
//@	__disable_interrupt();						// 割込み禁止
//@	ini_com = d_in_com_inf.control.ini_com;
//@	__set_interrupt_state(interrupt_flag);		// 割込み復活
	///内部通信情報に(制御データ：初期通信状態)をセット
	ini_com = d_in_com_inf.control.ini_com;
//@[-80] 2014-10-30 変更(荒木) end
	/// 【内部通信情報(初期通信状態)に属性交信でない場合】
	if ( (ini_com & INI_COM_ATTR) == OFF )
	{
		//// 戻り値(破棄)で返す
		////return ( DEF_COM_ERR_DESTRUCTION )			
		return ( DEF_COM_ERR_DESTRUCTION );
	}

	/// デモモード通信状態が設定されていれば、該当する設定要求(MDU設定変更要求データ1)を設定する。
	/// 一旦該当ビットをクリア
	d_set_req.mdu.set_chg[0] &= SET_MDU1_DEMOBIT_CLRMASK;		
	
	///【デモモード通信状態チェック】
	switch (demo_inf.com_data.sts)
	{
		//// ID1送信待ち(1回目)または
		case DEMOCOM_ID1_TURN1:				
		//// ID1送信待ち(2回目)の時
		case DEMOCOM_ID1_TURN2:	
			/////変更要求データ[0]にID1(0001b)をセット
            d_set_req.mdu.set_chg[0] |= SET_MDU1_DEMOBIT_ID1;
			break;
		//// ID2送信待ち(1回目)または
		case DEMOCOM_ID2_TURN1:				
		//// ID2送信待ち(2回目)の時
		case DEMOCOM_ID2_TURN2:				
			/////変更要求データ[0]にID1(0010b)をセット
			d_set_req.mdu.set_chg[0] |= SET_MDU1_DEMOBIT_ID2;
			break;
		//// ID3送信待ち(1回目)または
		case DEMOCOM_ID3_TURN1:				
		//// ID3送信待ち(2回目)の時
		case DEMOCOM_ID3_TURN2:				
			/////変更要求データ[0]にID1(0011b)をセット
			d_set_req.mdu.set_chg[0] |= SET_MDU1_DEMOBIT_ID3;
			break;
		//// モード送信待ち(1回目)または
		case DEMOCOM_MODE_TURN1:		
		//// モード送信待ち(2回目)の時		
		case DEMOCOM_MODE_TURN2:		
			/////【デモモード0開始】
			if (demo_inf.com_data.mode == DEMO_SELECT_MODE0)	
			{
				//////変更要求データ[0]にデモモード0開始許可をセット
				d_set_req.mdu.set_chg[0] |= SET_MDU1_DEMOBIT_MODE0;
			}
			/////【デモモード1開始】
			else if (demo_inf.com_data.mode == DEMO_SELECT_MODE1)	
			{
				//////変更要求データ[0]にデモモード1開始許可をセット
				d_set_req.mdu.set_chg[0] |= SET_MDU1_DEMOBIT_MODE1;
			}
			/////【デモモード終了許可】
			else													
			{
				//////変更要求データ[0]にデモモード終了許可をセット
				d_set_req.mdu.set_chg[0] |= SET_MDU1_DEMOBIT_DEMOEND;
			}
			break;
		//// その他(通信なし)
		default:
			
			///// 無処理
			break;
	}
	///【デモモード通信状態が通信ありの場合】
	if (demo_inf.com_data.sts != DEMOCOM_NONE)
	{
		////デモモード通信状態をインクリメント
		demo_inf.com_data.sts++;
		////【でもモード通信状態がモード送信待ち(2回目)超過】
		if (demo_inf.com_data.sts > DEMOCOM_MODE_TURN2)
		{
			///// 全て終了であれば通信なしに戻す
			demo_inf.com_data.sts = DEMOCOM_NONE;
		}
	}
	
	/// 【設定要求(ETR設定変更要求有無)がONの場合】
	if ( d_set_req.etr_req == ON )
	{
		//// 設定要求(ETR設定変更要求データ(変更要求データ[0]～[2]))の初期化
		d_set_req.etr.set_chg[0] = 0;
		d_set_req.etr.set_chg[1] = 0;
		d_set_req.etr.set_chg[2] = 0;
		//// 設定要求(ETR設定変更要求有無)を要求なしに設定
		d_set_req.etr_req = OFF;
	}
	///【設定要求(MDU設定変更要求データ)がある場合】
	if ( (d_set_req.mdu.set_chg[0] != 0) ||
	     (d_set_req.mdu.set_chg[1] != 0) ||
	     (d_set_req.mdu.set_chg[2] != 0) )
	{
		//// リプライ送信番号をMDU変更要求ありに設定
		in_com_sts_pnl.rep_no = REP_SET_MDU_REQ;
	}
	///【その他】
	else
	{
		//// リプライ送信番号をMDU変更要求なしに設定
		in_com_sts_pnl.rep_no = REP_SET_MDU_NOREQ;
	}

	/// 異常表示タイマ設定処理(A.5)を実行する
	set_error_timer();		

	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )
	return ( COM_NO_ERROR );
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 子局個別試験処理											
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.13											
  機能 			: 設定系電文 子局個別試験(FRAM初期化)処理を行う。			
  呼出し		: uchar	in_com_odrf_ana_cmd_set_eeprom(void)				
  引数			: なし														
  戻り値		: ステータス												
 				:		= COM_NO_ERROR:正常									
 				:		= COM_ERR_EEP :FRAM異常								
 				:		= COM_NON_COMM：未定義コマンド						
  備考			: なし														
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_set_eeprom(void)
{
	uchar	loop_cnt;					///ローカルデータ：ループカウント
	char	ret_sts;					///ローカルデータ：戻り値

	///【通常運転モードの受信】
	if (mode.active_mode == MODE_UNTEN)
	{
		//// リプライ送信番号をNACKに設定（個別スルーテスト用）
		in_com_sts_pnl.rep_no = REP_MON_NACK_TEST;
		//// 戻り値(未定義コマンド)で返す
		////return ( COM_NON_COMM )			
		return ( COM_NON_COMM );	
	}

	/// 異常表示タイマ設定処理(A.5)を実行する
	set_error_timer();	

	/// 表示状態データゼロクリア
	memset(dispsts.lcdset,0,sizeof(dispsts.lcdset));	
	
	/// LCD設定値(LCD1：コントラスト)に2をセット
	lcd_set.lcd1.contrast			= 2;				
	/// LCD設定値(LCD1：表示方向)リセット
	lcd_set.lcd1.directin			= 0;				
	// LCD設定値(LCD1：バックライト点灯方式)リセット
	lcd_set.lcd1.lcdbl				= 0;				
//@ [D006] 2016-06-10 追加(正岡) start
	/// LCD設定値(LCD1：LCD反転表示設定値)リセット
	lcd_set.lcd1.rev_bw				= 0;
//@ [D006] 2016-06-10 追加(正岡) end
//@ [D090] 2016-06-30 変更(香川) start
//@	/// LCD設定値(LCD2：白色LED輝度調整値)に2をセット
//@	lcd_set.lcd2.br_w				= 3;				
//@	/// LCD設定値(LCD2：赤色LED輝度調整値)に3をセット
//@	lcd_set.lcd2.br_r				= 3;			
	/// LCD設定値(LCD2：白色LED輝度調整値)に4をセット
	lcd_set.lcd2.br_w				= 4;				
	/// LCD設定値(LCD2：赤色LED輝度調整値)に4をセット
	lcd_set.lcd2.br_r				= 4;			
//@ [D090] 2016-06-30 変更(香川) end
//@ [D033] 2016-07-19 追加(三並) start
	/// LCD設定値(LCD2：警報バックライト設定値)に0をセット
	lcd_set.lcd2.al_bl				= 0;
//@ [D033] 2016-07-19 追加(三並) end
	/// LCD設定値(LCD2：In/Ir表示切替設定)リセット
	lcd_set.lcd2.InIr_chg			= 0;				
//@ [D002] 2016-06-21 変更(香川)start
//@	/// 表示状態(メインメニュー番号)リセット
//@	dispsts.meter.lcd.main_menu		= 0;				
//@	/// 表示状態(計測値表示有無)リセット
//@	dispsts.meter.lcd.disp_on_off	= 0;				
//@	/// 表示状態(計測値種別番号)リセット
//@	dispsts.meter.lcd.meter_num		= 0;				
//@	/// 表示状態(画面番号)初期化リセット
//@	dispsts.meter.lcd.disp_num 		= 0;				
//@	/// 表示状態(遮断器種別)に0xFFをセット
//@	dispsts.meter.lcd.btype			= 0xFF;				
//@	/// 表示状態(極数)に0xFFをセット
//@	dispsts.meter.lcd.pole			= 0xFF;				
//@	/// 表示状態(用途別種別)に0xFFをセット
//@	dispsts.meter.lcd.utype			= 0xFF;				
	/// LCD表示状態の初期化
	init_dispsts_meter_lcd();	/// LCD表示状態初期化関数	<A.49>
//@ [D002] 2016-06-21 変更(香川)end
	/// エラー情報リセット
	err_status 						= 0;				
//@ [-05] 2014-10-30 追加(三並) start
	///ITEM_S設定値をすべて表示にリセット
	lcd_set.lcd3.meter_view = SET_ISEL_DEFAULT;			
	///FREE_S設定値を登録なしにリセット
	memset(&lcd_set.lcd3.meter_free_sel[0][0],0x00,24);
//@ [-05] 2014-10-30 追加(三並) end

	///【表示動作モードが大形表示（外部表示）】
	if (dispcnt.disp_mode == DISP_MODE_OUTSIDE)
	{
	
//@ [-11] 2014-10-27 変更(三並) start
//@		lcd_set.lcd1.directin		= SET_LCD_CORSS2;	// LCD設定値(LCD1：表示方向)＝横方向-2
		//// LCD設定値(LCD1：表示方向)＝横方向-2
		lcd_set.lcd1.directin		= SET_LCD_CORSS;	
//@ [-11] 2014-10-27 変更(三並) end
	}

	/// 初期化に伴い、関連データへ反映
	/// 前回エラー情報に現エラー情報を格納
	err_status_bef					= err_status;

	///ETR1設定(遮断器種別)に表示画面(遮断器種別)を格納
	d_set_mon.etr.etr1.btype        = (ushort)dispsts.meter.lcd.btype;
	///ETR1設定(極数)に表示画面(極数)を格納
	d_set_mon.etr.etr1.pole         = (ushort)dispsts.meter.lcd.pole;
	///ETR1設定(用途別種別)に表示画面(用途別種別)を格納
	d_set_mon.etr.etr1.utype        = (ushort)dispsts.meter.lcd.utype;

	/// UART3エラーカウンタ初期化
	err_cnt.uart = 0;				
	/// FRAM読出しエラーカウンタ初期化
	err_cnt.eeprom_rd = 0;			
	/// FRAM書込みエラーカウンタ初期化
	err_cnt.eeprom_wr = 0;			

	/// 白色LED輝度変更要求フラグ ON
	dispcnt.backled_w_req_flg = ON;						
	/// コントラスト変更要求フラグ ON
	dispcnt.contrast_req_flg = ON;						
	/// 表示方向変更要求フラグ ON
	dispcnt.directin_req_flg = ON;						

	/// FRAM初期化処理を行う
	///Loop 1 start
	for ( loop_cnt = 0; loop_cnt < EEPROM_MAX; loop_cnt++ )
	{
		/// WDTリセット(Z.3)を実行する
		LIB_wdt_reset();										

		/// リクエスト情報(FRAM読書き項目)にデータ設定
		req_inf.req_detail.eeprom_rw = loop_cnt;
		/// リクエスト情報(FRAM書込み要求)をON
		req_inf.request.eeprom_write = ON;

//@[-90] 2014-10-24 変更(吉川) start
//@		ret_sts = i2c_com(ON);									// I2Cプログラムメイン処理の実行	<B.2>
		//// I2Cプログラムメイン処理(B.2)を実行する
		ret_sts = i2c_com();									
//@[-90] 2014-10-24 変更(吉川) end
		
		//// 戻り値が異常な場合は処理終了する
		if ( ret_sts != RET_COMPLETE )
		{
			///// リプライ送信番号をNACKに設定
			in_com_sts_pnl.rep_no = REP_MON_NACK_TEST;
			///// 戻り値(FRAM異常)で返す
			/////return ( COM_ERR_EEP )	
			return ( COM_ERR_EEP );
		}
	}
	///Loop 1 end

	/// リプライ送信番号をACKに設定
	in_com_sts_pnl.rep_no = REP_MON_ACK_TEST;

	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )
	return ( COM_NO_ERROR );
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ポート状態設定処理										
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.14											
  機能 			: 設定系電文 ポート状態設定処理を行う。						
  呼出し		: uchar	in_com_odrf_ana_cmd_set_port(void)					
  引数			: なし														
  戻り値		: ステータス												
 				:		= COM_NO_ERROR:正常									
 				:		= COM_ERR_DATA :データ異常							
 				:		= COM_NON_COMM：未定義コマンド						
  備考			: なし														
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_set_port(void)
{
	uchar	port_adr;					///ローカルデータ：ポートアドレス
	uchar	port_data;					///ローカルデータ：ポートデータ

	///【通常運転モードの受信】
	if (mode.active_mode == MODE_UNTEN)
	{
		//// リプライ送信番号をNACKに設定（個別スルーテスト用）
		in_com_sts_pnl.rep_no = REP_MON_NACK_TEST;
		//// 戻り値(未定義コマンド)で返す
		////return ( COM_NON_COMM )			
		return ( COM_NON_COMM );	
	}

	/// 受信データ(ポートアドレス、データ)の取得
	port_adr = d_in_com_inf.rx_buf[OFS_DFRONT + 2];
	port_data = d_in_com_inf.rx_buf[OFS_DFRONT + 3];
	
	/// 異常表示タイマ設定処理(A.5)を実行する
	set_error_timer();							

	/// 【ポート範囲が01h～08h以外】
	if ((port_adr != PORT_NO_1)
	 && (port_adr != PORT_NO_2)
	 && (port_adr != PORT_NO_3)
	 && (port_adr != PORT_NO_4)
	 && (port_adr != PORT_NO_5)
	 && (port_adr != PORT_NO_6)
	 && (port_adr != PORT_NO_7)
	 && (port_adr != PORT_NO_8))
	{
		//// リプライ送信番号をNACKに設定
		in_com_sts_pnl.rep_no = REP_MON_NACK_TEST;

		////戻り値(データ異常)を返す
		////return ( COM_ERR_DATA )		
		return ( COM_ERR_DATA );
	}
	
	///【ポートデータチェックが異常】
	if ( (port_data & port_check_tbl[port_adr - 1]) != (uchar)0x00 )
	{
		//// リプライ送信番号をNACKに設定
		in_com_sts_pnl.rep_no = REP_MON_NACK_TEST;

		////戻り値(データ異常)を返す
		////return ( COM_ERR_DATA )		
		return ( COM_ERR_DATA );
	}
	///【ポートデータチェックが正常】
	else
	{
		////【出力ポートへデータ設定(出力ポートのみ)】
		switch ( port_adr )
		{
			///// ポートP1のセット
			case PORT_NO_1:
				////ポート1にポートデータをセット
				P1OUT = port_data;			
				break;
			///// ポートP2のセット
			case PORT_NO_2:
				////ポート2にポートデータをセット
				P2OUT = port_data;			
				break;
			///// ポートP3のセット
			case PORT_NO_3:
				////ポート3にポートデータをセット
				P3OUT = port_data;		
				break;
			///// ポートP4のセット
			case PORT_NO_4:
				////ポート4にポートデータをセット
				P4OUT = port_data;			
				break;
			///// ポートP5のセット
			case PORT_NO_5:
				////ポート5にポートデータをセット
				P5OUT = port_data;			
				break;
			///// ポートP6のセット
			case PORT_NO_6:
				////ポート6にポートデータをセット
				P6OUT = port_data;			
				break;
			///// ポートP7のセット
			case PORT_NO_7:
				////ポート7にポートデータをセット
				P7OUT = port_data;			
				break;
			///// ポートP8のセットまたは
			case PORT_NO_8:
			/////その他
			default:
				////ポート8にポートデータをセット
				P8OUT = port_data;			
				break;
		}
	}
	/// リプライ送信番号をACKに設定
	in_com_sts_pnl.rep_no = REP_MON_ACK_TEST;
	
	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )
	return ( COM_NO_ERROR );
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 設定コマンド処理											
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.15											
  機能 			: 設定コマンド処理を行う。									
  呼出し		: uchar	in_com_odrf_ana_cmd_set(void)						
  引数			: なし														
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_NON_COMM：未定義コマンド						
  備考			: なし														
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_set(void)
{
	uchar		proc_res;							///ローカルデータ： 処理結果

	/// 【通常運転モード以外】
	if (mode.active_mode != MODE_UNTEN)
	{
		//// リプライ送信番号をNACKに設定(個別スルーテスト用コマンド)
		in_com_sts_pnl.rep_no = REP_MON_NACK_TEST;
		//// 戻り値(未定義コマンド)で返す
		////return ( COM_NON_COMM )			
		return ( COM_NON_COMM );	
	}

	/// 異常表示タイマ設定処理(A.5)を実行する
	set_error_timer();			

	/// 設定コマンド解析処理(COM.PNL.1.2.3.15.1)を実行し、処理結果に格納する
	proc_res = in_com_odrf_ana_cmd_set_ana();	
	///【処理結果がエラーなし以外】
	if (proc_res != COM_NO_ERROR)
	{
		//// 解析エラーあり
		//// リプライ送信番号をNACKに設定(個別スルーテスト用コマンド)
		in_com_sts_pnl.rep_no = REP_MON_NACK_TEST;
		//// 戻り値(データ異常)を返す
		////return ( proc_res )
		return ( proc_res );						
	}

	/// 設定コマンドデータ設定処理(COM.PNL.1.2.3.15.2)を実行し、処理結果に格納する
	proc_res = in_com_odrf_ana_cmd_set_dat_set();
	
	///【処理結果がエラーなし以外】
	if (proc_res != COM_NO_ERROR)
	{
		//// 設定エラーあり
		//// リプライ送信番号をNACKに設定(個別スルーテスト用コマンド)
		in_com_sts_pnl.rep_no = REP_MON_NACK_TEST;
		//// 戻り値(FRAM異常)を返す
		////return ( proc_res )
		return ( proc_res );		
	}

	/// リプライ送信番号をACKに設定(個別スルーテスト用コマンド))
	in_com_sts_pnl.rep_no = REP_MON_ACK_TEST;
	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )
	return ( COM_NO_ERROR );			
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 設定コマンド解析処理										
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.15.1										
  機能 			: 設定コマンドデータの解析を行う。							
  呼出し		: uchar	in_com_odrf_ana_cmd_set_ana(void)					
  引数			: なし														
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_ERR_DATA：データ異常							
  備考			: 設定コマンド解析時の設定コマンドデータはshort配列に置換。	
				  先頭は偶数番地であること。								
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_set_ana(void)
{
	SETCMD_REQ	*setcmd_req;				///ローカルデータ： 設定コマンドデータ
	uchar		ret_sts;					///ローカルデータ： 戻り値（ステータス情報）
	uchar		cnt;						///ローカルデータ： ループカウンタ

	/// 戻り値にエラーなしを設定
	ret_sts = COM_NO_ERROR;					

	/// FRAM読出し/書込み情報を設定する
 	setcmd_req = (SETCMD_REQ *)&d_in_com_inf.rx_buf[OFS_DFRONT + 2];

	/// 【有効ビットが全て０でない場合】
	if ((setcmd_req->set_chg & SET_REQ_MASK) != 0)
	{
		//// 有効ビットあり
		////Loop 1 start
		for (cnt = 0 ; cnt < SET_CHG_DATA_NUM ; cnt++)
		{
			///// データ部解析テーブルより範囲チェック処理モジュールを実行し、戻り値に格納
			ret_sts = set_chg_data_tbl[cnt].m_chk_adr(setcmd_req);
			/////【戻り値がエラーなし以外】
			if (ret_sts != COM_NO_ERROR)
			{
				//////break
				break;
			}
		}
		////Loop 1 end
	}
	///【有効ビットが全て０の場合】
	else
	{
		////戻り値に(データ異常)をセット
		ret_sts = COM_ERR_DATA;		
	}
	///戻り値(ret_sts)を返す
	///return ( ret_sts )
	return ( ret_sts );
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: コントラスト調整値範囲チェック処理						
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.15.1.1										
  機能 			: コントラスト調整値の範囲チェックを行う。					
  呼出し		: uchar	in_com_contrast_chk(SETCMD_REQ *setcmd_req)			
  引数			: 設定コマンドデータ										
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_ERR_DATA：データ異常							
  備考			: なし														
 ****************************************************************************/
uchar in_com_contrast_chk(
SETCMD_REQ *setcmd_req					//設定コマンドデータ
)
{
	ushort		chg_data1;				///ローカルデータ： 変更データ1

	/// 変更要求データ確認
	///【設定コマンド(変更要求データ)がコントラスト調整値以外】
	if ((setcmd_req->set_chg & SET_CONTRAST) == 0)
	{
		//// 変更要求なし
		//// 戻り値(エラーなし)で返す
		////return ( COM_NO_ERROR )	
		return ( COM_NO_ERROR );
	}

	/// 変更データのコントラスト調整値を変更データ1に格納
	chg_data1 = setcmd_req->chg_data[SET_IDX_CONTRAST];

	/// コントラスト調整値範囲チェック
	///【変更データ1が LCD設定値データ範囲の最小未満 または 最大超過】
	if ((chg_data1 < eeprom_lcd_chk_tbl[USDATA_IDX_CONTRAST].min_data)
	 || (chg_data1 > eeprom_lcd_chk_tbl[USDATA_IDX_CONTRAST].max_data))
	{
		////戻り値(データ異常)を返す
		////return ( COM_ERR_DATA )
		return ( COM_ERR_DATA );
	}
	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )
	return ( COM_NO_ERROR );
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 表示方向設定値範囲チェック処理							
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.15.1.2										
  機能 			: 表示方向設定値の範囲チェックを行う。						
  呼出し		: uchar	in_com_directin_chk(SETCMD_REQ *setcmd_req)			
  引数			: 設定コマンドデータ										
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_ERR_DATA：データ異常							
  備考			: なし														
 ****************************************************************************/
uchar in_com_directin_chk(
SETCMD_REQ *setcmd_req					//設定コマンドデータ
)
{
	ushort		chg_data1;				///ローカルデータ： 変更データ1

	/// 変更要求データ確認
	////【設定コマンド(変更要求データ)が表示方向設定値以外】
	if ((setcmd_req->set_chg & SET_DIRECTIN) == 0)
	{
		// 変更要求なし
		//// 戻り値(エラーなし)で返す
		////return ( COM_NO_ERROR )
		return ( COM_NO_ERROR );		// エラーなし
	}

	/// 変更データの表示方向設定値を変更データ1に格納
	chg_data1 = setcmd_req->chg_data[SET_IDX_DIRECTIN];

//@ [A102] 2014-11-25 変更(荒木) start
//@	/// 表示方向設定値範囲チェック
//@	///【表示動作モードが大型表示】
//@	if ( dispcnt.disp_mode == DISP_MODE_OUTSIDE)
//@	{
//@ [-11] 2014-10-27 変更(三並) start
//@		if (chg_data1 != SET_LCD_CORSS2)
//@		////【変更データ1が横方向以外】
//@		if (chg_data1 != SET_LCD_CORSS)
//@ [-11] 2014-10-27 変更(三並) end
//@		{
//@			//// 横方向-2以外は異常
//@			////戻り値(データ異常)を返す
//@			////return ( COM_ERR_DATA )		
//@			return ( COM_ERR_DATA );
//@		}
//@	}
//@	///【表示制御(表示動作モード)が0:本体表示の場合】
//@	else
//@	{
//@		////【変更データ1が LCD設定値データ範囲の最小未満 または 最大超過】
//@		if ((chg_data1 < eeprom_lcd_chk_tbl[USDATA_IDX_DIRECTIN].min_data)
//@		 || (chg_data1 > eeprom_lcd_chk_tbl[USDATA_IDX_DIRECTIN].max_data))
//@		{
//@			////戻り値(データ異常)を返す
//@			////return ( COM_ERR_DATA )	
//@			return ( COM_ERR_DATA );	
//@		}
//@	}
	////【変更データ1が LCD設定値データ範囲の最小未満 または 最大超過】
	if ((chg_data1 < eeprom_lcd_chk_tbl[USDATA_IDX_DIRECTIN].min_data)
	 || (chg_data1 > eeprom_lcd_chk_tbl[USDATA_IDX_DIRECTIN].max_data))
	{
		////戻り値(データ異常)を返す
		////return ( COM_ERR_DATA )	
		return ( COM_ERR_DATA );	
	}
//@ [A102] 2014-11-25 変更(荒木) end

	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )
	return ( COM_NO_ERROR );	
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: バックライト点灯方式設定範囲チェック処理					
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.15.1.3										
  機能 			: バックライト点灯方式設定の範囲チェックを行う。			
  呼出し		: uchar	in_com_lcdbl_chk(SETCMD_REQ *setcmd_req)			
  引数			: 設定コマンドデータ										
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_ERR_DATA：データ異常							
  備考			: なし														
 ****************************************************************************/
uchar in_com_lcdbl_chk(
SETCMD_REQ *setcmd_req					//設定コマンドデータ
)
{
	ushort		chg_data1;				///ローカルデータ： 変更データ1

	/// 変更要求データ確認
	///【設定コマンドデータ(変更要求データ)がバックライト点灯方式設定以外】
	if ((setcmd_req->set_chg & SET_LCDBL) == 0)
	{
		//// 変更要求なし
		//// 戻り値(エラーなし)で返す
		////return ( COM_NO_ERROR )
		return ( COM_NO_ERROR );
	}

	/// 変更データのバックライト点灯方式設定を変更データ1に格納
	chg_data1 = setcmd_req->chg_data[SET_IDX_LCDBL];

	/// バックライト点灯方式設定範囲チェック
	///【変更データ1が LCD設定値データ範囲の最小未満 または 最大超過】
	if ((chg_data1 < eeprom_lcd_chk_tbl[USDATA_IDX_LCDBL].min_data)
	 || (chg_data1 > eeprom_lcd_chk_tbl[USDATA_IDX_LCDBL].max_data))
	{
		////戻り値(データ異常)を返す
		////return ( COM_ERR_DATA )	
		return ( COM_ERR_DATA );
	}
	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )	
	return ( COM_NO_ERROR );	
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 白色LED輝度調整値範囲チェック処理							
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.15.1.4										
  機能 			: 白色LED輝度調整値の範囲チェックを行う。					
  呼出し		: uchar	in_com_br_w_chk(SETCMD_REQ *setcmd_req)				
  引数			: 設定コマンドデータ										
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_ERR_DATA：データ異常							
  備考			: なし														
 ****************************************************************************/
uchar in_com_br_w_chk(
SETCMD_REQ *setcmd_req					//設定コマンドデータ
)
{
	ushort		chg_data1;				///ローカルデータ： 変更データ1

	/// 変更要求データ確認
	///【設定コマンドデータ(変更要求データ)が白色LED輝度調整値以外】
	if ((setcmd_req->set_chg & SET_BR_W) == 0)
	{
		//// 変更要求なし
		/// 戻り値(エラーなし)で返す
		///return ( COM_NO_ERROR )	
		return ( COM_NO_ERROR );	
	}

	//// 変更データの白色LED輝度調整値を変更データ1に格納
	chg_data1 = setcmd_req->chg_data[SET_IDX_BR_W];

	/// 白色LED輝度調整値範囲チェック
	///【変更データ1が LCD設定値データ範囲の最小未満 または 最大超過】
	if ((chg_data1 < eeprom_lcd_chk_tbl[USDATA_IDX_BR_W].min_data)
	 || (chg_data1 > eeprom_lcd_chk_tbl[USDATA_IDX_BR_W].max_data))
	{
		////戻り値(データ異常)を返す
		////return ( COM_ERR_DATA )
		return ( COM_ERR_DATA );	
	}
	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )	
	return ( COM_NO_ERROR );		
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 赤色LED輝度調整値範囲チェック処理							
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.15.1.5										
  機能 			: 赤色LED輝度調整値の範囲チェックを行う。					
  呼出し		: uchar	in_com_br_r_chk(SETCMD_REQ *setcmd_req)				
  引数			: 設定コマンドデータ										
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_ERR_DATA：データ異常							
  備考			: なし														
 ****************************************************************************/
uchar in_com_br_r_chk(
SETCMD_REQ *setcmd_req					//設定コマンドデータ
)
{
	ushort		chg_data1;				///ローカルデータ： 変更データ1

	/// 変更要求データ確認
	///【設定コマンドデータ(変更要求データ)が赤色LED輝度調整値以外】
	if ((setcmd_req->set_chg & SET_BR_R) == 0)
	{
		//// 変更要求なし
		/// 戻り値(エラーなし)で返す
		///return ( COM_NO_ERROR )	
		return ( COM_NO_ERROR );	
	}

	/// 変更データの赤色LED輝度調整値を変更データ1に格納
	chg_data1 = setcmd_req->chg_data[SET_IDX_BR_R];

	/// 赤色LED輝度調整値範囲チェック
	///【変更データ1が LCD設定値データ範囲の最小未満 または 最大超過】
	if ((chg_data1 < eeprom_lcd_chk_tbl[USDATA_IDX_BR_R].min_data)
	 || (chg_data1 > eeprom_lcd_chk_tbl[USDATA_IDX_BR_R].max_data))
	{
		////戻り値(データ異常)を返す
		////return ( COM_ERR_DATA )
		return ( COM_ERR_DATA );	
	}
		/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )
	return ( COM_NO_ERROR );	
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 表示状態記憶値範囲チェック処理							
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.15.1.6										
  機能 			: 表示状態記憶値の範囲チェックを行う。						
  呼出し		: uchar	in_com_dips_status_chk(SETCMD_REQ *setcmd_req)		
  引数			: 設定コマンドデータ										
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_ERR_DATA：データ異常							
  備考			: なし														
 ****************************************************************************/
uchar in_com_dips_status_chk(
SETCMD_REQ *setcmd_req					//設定コマンドデータ
)
{
	uchar		*pdata;					///ローカルデータ： 変更データへのポインタ
	ushort		chg_data1;				///ローカルデータ： 変更データ1
	ushort		chg_data2;				///ローカルデータ： 変更データ2
	ushort		chg_data3;				///ローカルデータ： 変更データ3
	ushort		chg_data4;				///ローカルデータ： 変更データ4

	/// 変更要求データ確認
	///【設定コマンドデータ(変更要求データ)が(表示状態記憶値：上位)以外】
	if ((setcmd_req->set_chg & SET_DIPS_STATUS_H) == 0)
	{
		////【設定コマンドデータ(変更要求データ)が(表示状態記憶値：下位)以外】
		if ((setcmd_req->set_chg & SET_DIPS_STATUS_L) == 0)
		{
			///// 変更要求なし
			///// 戻り値(エラーなし)で返す
			/////return ( COM_NO_ERROR )
			return ( COM_NO_ERROR );
		}
		////【その他】
		else
		{
			///// 変更要求不正
			/////戻り値(データ異常)を返す
			/////return ( COM_ERR_DATA )		
			return ( COM_ERR_DATA );
		}
	}
	///【その他】
	else
	{
		////【設定コマンドデータ(変更要求データ)が(表示状態記憶値：下位)以外】
		if ((setcmd_req->set_chg & SET_DIPS_STATUS_L) == 0)
		{
			///// 変更要求不正
			/////戻り値(データ異常)を返す
			/////return ( COM_ERR_DATA )	
			return ( COM_ERR_DATA );
		}
		////【その他】
		else
		{
			///// 変更要求あり。処理継続
		}
	}

	/// 変更データの表示状態記憶値を変更データへのポインタに格納
	pdata = (uchar *)(&setcmd_req->chg_data[SET_IDX_DIPS_STATUS_H]);
	///変更データ1にメインメニュー番号 をセット
	chg_data1 = (ushort)(*pdata);		
	///変更データ2に計測値表示有無 をセット
	chg_data2 = (ushort)(*(pdata + 1));
	///変更データ3に計測値種別番号 をセット
	chg_data3 = (ushort)(*(pdata + 2));
	///変更データ4に画面番号 をセット
	chg_data4 = (ushort)(*(pdata + 3));

	/// メインメニュー番号範囲チェック
	///【変更データ1が LCD設定値データ範囲の最小未満 または 最大超過】
	if ((chg_data1 < eeprom_disp_chk_tbl[UCDATA_IDX_MAIN_MENU].min_data)
	 || (chg_data1 > eeprom_disp_chk_tbl[UCDATA_IDX_MAIN_MENU].max_data))
	{
		////戻り値(データ異常)を返す
		////return ( COM_ERR_DATA )		
		return ( COM_ERR_DATA );	
	}

	/// 計測値表示有無範囲チェック
	///【変更データ2が LCD設定値データ範囲の最小未満 または 最大超過】
	if ((chg_data2 < eeprom_disp_chk_tbl[UCDATA_IDX_DISP_ON_OFF].min_data)
	 || (chg_data2 > eeprom_disp_chk_tbl[UCDATA_IDX_DISP_ON_OFF].max_data))
	{
		////戻り値(データ異常)を返す
		////return ( COM_ERR_DATA )
		return ( COM_ERR_DATA );	
	}

	/// 計測値種別番号範囲チェック
	///【変更データ3が LCD設定値データ範囲の最小未満 または 最大超過】
	if ((chg_data3 < eeprom_disp_chk_tbl[UCDATA_IDX_METER_NUM].min_data)
	 || (chg_data3 > eeprom_disp_chk_tbl[UCDATA_IDX_METER_NUM].max_data))
	{
		////戻り値(データ異常)を返す
		////return ( COM_ERR_DATA )
		return ( COM_ERR_DATA );	
	}

	/// 画面番号範囲チェック
	///【変更データ4が LCD設定値データ範囲の最小未満 または 最大超過】
	if ((chg_data4 < disp_status_chk[chg_data3].min_data)
	 || (chg_data4 > disp_status_chk[chg_data3].max_data))
	{
		////戻り値(データ異常)を返す
		////return ( COM_ERR_DATA )
		return ( COM_ERR_DATA );	
	}
	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )	
	return ( COM_NO_ERROR );		
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 前回機種情報値範囲チェック処理							
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.15.1.7										
  機能 			: 前回機種情報値の範囲チェックを行う。						
  呼出し		: uchar	in_com_bef_model_chk(SETCMD_REQ *setcmd_req)		
  引数			: 設定コマンドデータ										
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_ERR_DATA：データ異常							
  備考			: なし														
 ****************************************************************************/
uchar in_com_bef_model_chk(
SETCMD_REQ *setcmd_req					//設定コマンドデータ
)
{
	uchar		*pdata;					///ローカルデータ： 変更データへのポインタ
	ushort		chg_data1;				///ローカルデータ： 変更データ1
	ushort		chg_data2;				///ローカルデータ： 変更データ2
	ushort		chg_data3;				///ローカルデータ： 変更データ3
	ushort		chg_data4;				///ローカルデータ： 変更データ4

	/// 変更要求データ確認
	///【設定コマンドデータ(変更要求データ)が(前回機種情報値：上位)以外】
	if ((setcmd_req->set_chg & SET_BEF_MODEL_H) == 0)
	{
		////【設定コマンドデータ(変更要求データ)が(前回機種情報値：下位)以外】
		if ((setcmd_req->set_chg & SET_BEF_MODEL_L) == 0)
		{
			///// 変更要求なし
			///// 戻り値(エラーなし)で返す
			/////return ( COM_NO_ERROR )	
			return ( COM_NO_ERROR );	
		}
		////【その他】
		else
		{
			///// 変更要求不正
			/////戻り値(データ異常)を返す
			/////return ( COM_ERR_DATA )
			return ( COM_ERR_DATA );
		}
	}
	///【その他】
	else
	{
		////【設定コマンドデータ(変更要求データ)が(前回機種情報値：下位)以外】
		if ((setcmd_req->set_chg & SET_BEF_MODEL_L) == 0)
		{
			///// 変更要求不正
			/////戻り値(データ異常)を返す
			/////return ( COM_ERR_DATA )		
			return ( COM_ERR_DATA );
		}
		////【その他】
		else
		{
			///// 変更要求あり。処理継続
		}
	}

	/// 変更データの前回機種情報値を変更データへのポインタに格納
	pdata = (uchar *)(&setcmd_req->chg_data[SET_IDX_BEF_MODEL_H]);
	///変更データ1に遮断器種別 をセット
	chg_data1 = (ushort)(*pdata);	
	///変更データ2に極数 をセット
	chg_data2 = (ushort)(*(pdata + 1));
	///変更データ3に用途別種別 をセット
	chg_data3 = (ushort)(*(pdata + 2));
	///変更データ4に予備 をセット
	chg_data4 = (ushort)(*(pdata + 3));

	/// 遮断器種別範囲チェック
	///【変更データ1が LCD設定値データ範囲の最小未満 または 最大超過】
	if ((chg_data1 < eeprom_disp_chk_tbl[UCDATA_IDX_BTYPE].min_data)
	 || (chg_data1 > eeprom_disp_chk_tbl[UCDATA_IDX_BTYPE].max_data))
	{
		////戻り値(データ異常)を返す
		////return ( COM_ERR_DATA )		
		return ( COM_ERR_DATA );	
	}

	/// 極数範囲チェック
	///【変更データ2が LCD設定値データ範囲の最小未満 または 最大超過】
	if ((chg_data2 < eeprom_disp_chk_tbl[UCDATA_IDX_POLE].min_data)
	 || (chg_data2 > eeprom_disp_chk_tbl[UCDATA_IDX_POLE].max_data))
	{
		////戻り値(データ異常)を返す
		////return ( COM_ERR_DATA )
		return ( COM_ERR_DATA );	
	}

	/// 用途別種別範囲チェック
	///【変更データ3が LCD設定値データ範囲の最小未満 または 最大超過】
	if ((chg_data3 < eeprom_disp_chk_tbl[UCDATA_IDX_UTYPE].min_data)
	 || (chg_data3 > eeprom_disp_chk_tbl[UCDATA_IDX_UTYPE].max_data))
	{
		////戻り値(データ異常)を返す
		////return ( COM_ERR_DATA )
		return ( COM_ERR_DATA );	
	}

	// 予備範囲チェック
	///【変更データ4が0以外】
	if (chg_data4 != 0x0000)
	{
		////戻り値(データ異常)を返す
		////return ( COM_ERR_DATA )
		return ( COM_ERR_DATA );	
	}
	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )	
	return ( COM_NO_ERROR );		
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: エラー発生情報範囲チェック処理							
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.15.1.8										
  機能 			: エラー発生情報の範囲チェックを行う。						
  呼出し		: uchar	in_com_err_chk(SETCMD_REQ *setcmd_req)				
  引数			: 設定コマンドデータ										
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_ERR_DATA：データ異常							
  備考			: なし														
 ****************************************************************************/
uchar in_com_err_chk(
SETCMD_REQ *setcmd_req					//設定コマンドデータ
)
{
	ushort		chg_data1;				///ローカルデータ： 変更データ1

	/// 変更要求データ確認
	///【設定コマンドデータ(変更要求データ)がエラー発生情報以外】
	if ((setcmd_req->set_chg & SET_ERR) == 0)
	{
		//// 変更要求なし
		//// 戻り値(エラーなし)で返す
		////return ( COM_NO_ERROR )	
		return ( COM_NO_ERROR );	
	}

	/// 変更データのエラー発生情報を変更データ1に格納
	chg_data1 = setcmd_req->chg_data[SET_IDX_ERR];

	/// エラー発生情報範囲チェック(規定外のエラー設定要求有無を確認)
	///【エラーが発生している場合】
	if ((chg_data1 & (~(ushort)(ERR_INF_UART | ERR_INF_ALARM | ERR_INF_WREEP | ERR_INF_RDEEP))) != 0)
	{
		////戻り値(データ異常)を返す
		////return ( COM_ERR_DATA )
		return ( COM_ERR_DATA );	
	}
	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )	
	return ( COM_NO_ERROR );	
}
//@ [-05] 2014-10-30 追加(三並) start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ITEM_S設定値範囲チェック処理								
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.15.1.9										
  機能 			: ITEM_S設定値の範囲チェックを行う。						
  呼出し		: uchar	in_com_ItemS_chk(SETCMD_REQ *setcmd_req)			
  引数			: 設定コマンドデータ										
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_ERR_DATA：データ異常							
  備考			: なし															
 ****************************************************************************/
uchar in_com_ItemS_chk(
SETCMD_REQ *setcmd_req					//設定コマンドデータ
)
{
	ushort		chg_data1;				///ローカルデータ： 変更データ1

	/// 変更要求データ確認
	///【設定コマンドデータ(変更要求データ)がITEM_S設定値以外】
	if ((setcmd_req->set_chg & SET_ITEM_S) == 0)
	{
		//// 変更要求なし
		//// 戻り値(エラーなし)で返す
		////return ( COM_NO_ERROR )
		return ( COM_NO_ERROR );		// エラーなし
	}
	/// 変更データのITEM_S設定値を変更データ1に格納
	chg_data1 = setcmd_req->chg_data[SET_IDX_ITEM_S];

	/// ITEM_S設定値範囲チェック(最大値チェック)
	///【変更データ1がデフォルト超過】
	if ( chg_data1 > SET_ISEL_DEFAULT )
	{
		////戻り値(データ異常)を返す
		////return ( COM_ERR_DATA )
		return ( COM_ERR_DATA );		// データ異常
	}
	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )
	return ( COM_NO_ERROR );			// エラーなし
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: FREE_S設定値範囲チェック処理								
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.15.1.10										
  機能 			: FREE_S設定値の範囲チェックを行う。						
  呼出し		: uchar	in_com_FreeS_chk(SETCMD_REQ *setcmd_req)			
  引数			: 設定コマンドデータ										
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_ERR_DATA：データ異常							
  備考			: なし														
 ****************************************************************************/
uchar in_com_FreeS_chk(
SETCMD_REQ *setcmd_req					//設定コマンドデータ
)
{
	ushort		chg_data[8];			///ローカルデータ： 変更データ
	uchar		i;						///ローカルデータ： カウンタi

	/// 変更要求データ確認
	///【設定コマンドデータ(変更要求データ)がFREE_S設定値以外】
	if ((setcmd_req->set_chg & SET_FREE_S) == 0)
	{
		//// 変更要求なし
		//// 戻り値(エラーなし)で返す
		////return ( COM_NO_ERROR )	
		return ( COM_NO_ERROR );	
	}
	/// 変更データのFREE_S設定値を変更データに格納
	memcpy( chg_data ,&setcmd_req->chg_data[SET_IDX_FREE_S],(SET_DSP_FREE_PAGE_MAX*2));

	/// FREE_S設定値範囲チェック(最大値チェック)
	///Loop 1 start
	for(i = 0; i < SET_DSP_FREE_PAGE_MAX;i++)
	{
		////ITEMチェック
		////【変更データがアイテム設定MAX以上】
//@ [D006] 2016-09-08 変更(三並)start
//@		if ( ((chg_data[i]&0xF000)>>12) >= SET_FREE_ITEM_MAX  )
		if ( ((chg_data[i]&0x00F0)>>4) >= SET_FREE_ITEM_MAX  )
//@ [D006] 2016-09-08 変更(三並)end
		{
			/////戻り値(データ異常)を返す
			/////return ( COM_ERR_DATA )	
			return ( COM_ERR_DATA );	
		}
		////PHASEチェック
		////【変更データがフェイズ設定MAX以上】
//@ [D006] 2016-09-08 変更(三並)start
//@		if ( ((chg_data[i]&0x0F00)>>8) >= SET_FREE_PHASE_MAX  )
		if ( (chg_data[i]&0x000F) >= SET_FREE_PHASE_MAX  )
//@ [D006] 2016-09-08 変更(三並)end
		{
			/////戻り値(データ異常)を返す
			/////return ( COM_ERR_DATA )		
			return ( COM_ERR_DATA );	
		}
		////VALUEチェック
		////【変更データがバリュー設定MAX以上】
//@ [D006] 2016-09-08 変更(三並)start
//@		if ( (chg_data[i]&0x00FF) >= SET_FREE_VALUE_MAX  )
		if ( ((chg_data[i]&0xFF00)>>8) >= SET_FREE_VALUE_MAX )
//@ [D006] 2016-09-08 変更(三並)end
		{
			/////戻り値(データ異常)を返す
			/////return ( COM_ERR_DATA )		
			return ( COM_ERR_DATA );
		}
		
	}
	///Loop 1 end
	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )
	return ( COM_NO_ERROR );	
}
//@ [-05] 2014-10-30 追加(三並) end

//@ [D006] 2016-06-10 追加(正岡) start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LCD反転表示設定値範囲チェック処理							
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.15.1.11										
  機能 			: LCD反転表示設定値の範囲チェックを行う。					
  呼出し		: uchar	in_com_rev_bw_chk(SETCMD_REQ *setcmd_req)			
  引数			: 設定コマンドデータ										
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_ERR_DATA：データ異常							
  備考			: 本モジュールの入力範囲は以下の通り	[D006]				
  				: [IN]:setcmd_req			設定ｺﾏﾝﾄﾞﾃﾞｰﾀ(引数)				
  				:		>set_chg			・変更要求ﾃﾞ-ﾀ					
  				:			= 0～0xFFFF		【4bit目:LCD反転表示設定値		
  				:									 変更要求の有無(H/L)】	
  				:		>chg_data[3]		・変更ﾃﾞ-ﾀ[LCD反転表示設定値]	
  				:			= 0～0xFFFF		【0,1:範囲内、その他：範囲外】	
  				: [OUT]:戻り値												
  				:		 = 0x00, 0x08		【0x00:ｴﾗｰなし、0x08:ﾃﾞｰﾀ異常】	
 ****************************************************************************/
uchar in_com_rev_bw_chk(
SETCMD_REQ *setcmd_req					//設定コマンドデータ
)
{
	ushort		chg_data1;				///ローカルデータ： 変更データ1

	/// 変更要求データ確認
	///【設定コマンドデータ(変更要求データ)がLCD反転表示設定値以外】
	if ((setcmd_req->set_chg & SET_REV_BW) == 0)
	{
		//// 変更要求なし
		//// 戻り値(エラーなし:0x00)で返す
		return ( COM_NO_ERROR );
	}

	/// 変更データのLCD反転表示設定値を変更データ1に格納
	chg_data1 = setcmd_req->chg_data[SET_IDX_REV_BW];

	/// LCD反転表示設定値範囲チェック
	///【変更データ1が LCD設定値データ範囲の最小未満 または 最大超過】
	if ((chg_data1 < eeprom_lcd_chk_tbl[USDATA_IDX_REV_BW].min_data)
	 || (chg_data1 > eeprom_lcd_chk_tbl[USDATA_IDX_REV_BW].max_data))
	{
		////戻り値(データ異常:0x08)を返す
		return ( COM_ERR_DATA );
	}
	/// 戻り値(エラーなし:0x00)で返す
	return ( COM_NO_ERROR );	
}
//@ [D006] 2016-06-10 追加(正岡) end
//@ [D033] 2016-07-19 追加(三並) start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 警報バックライト設定値範囲チェック処理					
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.15.1.12										
  機能 			: 警報バックライト設定値の範囲チェックを行う。				
  呼出し		: uchar	in_com_al_bl_chk(SETCMD_REQ *setcmd_req)			
  引数			: 設定コマンドデータ										
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_ERR_DATA：データ異常							
  備考			: 本モジュールの入力範囲は以下の通り	[D033]				
  				: [IN]:setcmd_req			設定ｺﾏﾝﾄﾞﾃﾞｰﾀ(引数)				
  				:		>set_chg			・変更要求ﾃﾞ-ﾀ					
  				:			= 0～0xFFFF		【6bit目:警報バックライト設定値	
  				:									 変更要求の有無(H/L)】	
  				:		>chg_data[6]		・変更ﾃﾞ-ﾀ[警報バックライト設定値]
  				:			= 0～0xFFFF		【0,1:範囲内、その他：範囲外】	
  				: [OUT]:戻り値												
  				:		 = 0x00, 0x08		【0x00:ｴﾗｰなし、0x08:ﾃﾞｰﾀ異常】	
 ****************************************************************************/
uchar in_com_al_bl_chk(
SETCMD_REQ *setcmd_req					//設定コマンドデータ
)
{
	ushort		chg_data1;				///ローカルデータ： 変更データ1

	/// 変更要求データ確認
	///【設定コマンドデータ(変更要求データ)が警報バックライト設定値以外】
	if ((setcmd_req->set_chg & SET_AL_BL) == 0)
	{
		//// 変更要求なし
		//// 戻り値(エラーなし:0x00)で返す
		return ( COM_NO_ERROR );
	}

	/// 変更データの警報バックライト設定値を変更データ1に格納
	chg_data1 = setcmd_req->chg_data[SET_IDX_AL_BL];

	/// 警報バックライト設定値範囲チェック
	///【変更データ1が LCD設定値データ範囲の最小未満 または 最大超過】
	if ((chg_data1 < eeprom_lcd_chk_tbl[USDATA_IDX_ALBL].min_data)
	 || (chg_data1 > eeprom_lcd_chk_tbl[USDATA_IDX_ALBL].max_data))
	{
		////戻り値(データ異常:0x08)を返す
		return ( COM_ERR_DATA );
	}
	/// 戻り値(エラーなし:0x00)で返す
	return ( COM_NO_ERROR );	
}
//@ [D033] 2016-07-19 追加(三並) end

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 設定コマンドデータ設定処理								
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.15.2										
  機能 			: 設定コマンドデータのFRAM書込み、RAM展開を行う。			
  呼出し		: uchar	in_com_odrf_ana_cmd_set_dat_set(void)				
  引数			: なし														
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_ERR_EEP ：FRAM異常							
  備考			: なし														
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_set_dat_set(void)
{
//@[-90] 2014-10-24 削除(吉川) start
//@	char		i2c_ret;					// I2C通信プログラムの戻り値
//@[-90] 2014-10-24 削除(吉川) end
	uchar		ret_sts;					///ローカルデータ： 戻り値（ステータス情報）
	uchar		cnt;						///ローカルデータ： ループカウンタ

	/// 戻り値にエラーなしをセット
	ret_sts = COM_NO_ERROR;					

	// FRAM書込みを行う
//@[-90] 2014-10-24 変更(吉川) start
//@	// 書込み完了をまつ
//@	for (;;)
//@	{
//@		i2c_ret = i2c_com(OFF);				// I2C通信プログラム	<B.1>
//@
//@		if (i2c_ret != RET_CONTINUE)
//@		{
//@			break;							// 	エラー発生時は、書込み終了
//@		}
//@	}
	/// I2C通信プログラム(B.1)を実行する
	i2c_com();								
//@[-90] 2014-10-24 変更(吉川) end

	///Loop 1 start
	for (cnt = 0 ; cnt < SET_CHG_DATA_NUM ; cnt++)
	{
		//// WDTリセットの実行する
		LIB_wdt_reset();	

		//// データ部解析テーブルよりデータ設定処理モジュールを実行し、戻り値に格納する
		ret_sts = set_chg_data_tbl[cnt].m_set_adr((SETCMD_REQ *)&d_in_com_inf.rx_buf[OFS_DFRONT + 2]);
		////【戻り値がエラーなし以外】
		if (ret_sts != COM_NO_ERROR)
		{
			/////break
			break;
		}
	}
	///Loop 1 end
	///戻り値(ret_sts)を返す
	///return ( ret_sts )
	return ( ret_sts );
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: コントラスト調整値データ設定処理							
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.15.2.1										
  機能 			: コントラスト調整値のFRAM書込み、RAM展開を行う。			
  呼出し		: uchar	in_com_contrast_set(SETCMD_REQ *setcmd_req)			
  引数			: 設定コマンドデータ										
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_ERR_EEP ：FRAM異常							
  備考			: なし														
 ****************************************************************************/
uchar in_com_contrast_set(
SETCMD_REQ *setcmd_req					//設定コマンドデータ
)
{
//@ [B040] 2015-02-13 変更(三並)start
//@	uchar		ret_sts;				///ローカルデータ： 戻り値（ステータス情報）
	char		ret_sts;					///ローカルデータ： 戻り値（ステータス情報）
	ushort		contrast_bk;				/// ローカルデータ： コントラスト調整値(バックアップ)
//@ [B040] 2015-02-13 変更(三並)end

	/// 変更要求データ確認
	///【設定コマンドデータ(変更要求データ)がコントラスト調整値以外】
	if ((setcmd_req->set_chg & SET_CONTRAST) == 0)
	{
		//// 変更要求なし
		//// 戻り値(エラーなし)で返す
		////return ( COM_NO_ERROR )	
		return ( COM_NO_ERROR );
	}

//@ [B040] 2015-02-13 変更(三並)start
//@	/// FRAMの指定領域書込み実施
//@	/// FRAM指定領域書込み処理(A.8)を実行し、戻り値に格納
//@	ret_sts = eeprom_wr_order_area(0x00, 0x02,	
//@								  (uchar *)&setcmd_req->chg_data[SET_IDX_CONTRAST]);
//@	///【戻り値がエラーなし以外】
//@	if (ret_sts != COM_NO_ERROR)
//@	{
//@		////戻り値(FRAM異常)を返す
//@		////return ( ret_sts )
//@		return ( ret_sts );
//@	}
//@	/// RAM展開実施
//@	lcd_set.lcd1.contrast = setcmd_req->chg_data[SET_IDX_CONTRAST];
	/// 書込みエラーのため設定値をバックアップしておく。
	contrast_bk = lcd_set.lcd1.contrast;
	/// EEPROMへのLCD設定値書込み要求
	req_inf.req_detail.eeprom_rw = EEP_LCD_SET;
	///リクエスト情報(FRAM書込み要求)をON
	req_inf.request.eeprom_write = ON;
	/// RAM展開実施
	lcd_set.lcd1.contrast = setcmd_req->chg_data[SET_IDX_CONTRAST];
	/// I2Cプログラムメイン処理(B.1)を実行し、戻り値に格納
	ret_sts = i2c_com();
	///【戻り値がエラーなし以外】
	if (ret_sts != RET_COMPLETE)
	{
		//// 設定値をバックアップの状態に戻す。
		lcd_set.lcd1.contrast = contrast_bk;
		////戻り値(FRAM異常)を返す
		////return ( ret_sts )
		return ( COM_ERR_EEP );
	}
//@ [B040] 2015-02-13 変更(三並)end
	/// コントラスト変更要求フラグ ON
	dispcnt.contrast_req_flg = ON;

	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )
	return ( COM_NO_ERROR );
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 表示方向設定値データ設定処理								
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.15.2.2										
  機能 			: 表示方向設定値のFRAM書込み、RAM展開を行う。				
  呼出し		: uchar	in_com_directin_set(SETCMD_REQ *setcmd_req)			
  引数			: 設定コマンドデータ										
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_ERR_EEP ：FRAM異常							
  備考			: なし														
 ****************************************************************************/
uchar in_com_directin_set(
SETCMD_REQ *setcmd_req					//設定コマンドデータ
)
{
//@ [B040] 2015-02-13 変更(三並)start
//@	uchar		ret_sts;				///ローカルデータ： 戻り値（ステータス情報）
	char		ret_sts;					///ローカルデータ： 戻り値（ステータス情報）
	ushort		directin_bk;				/// ローカルデータ： 表示方向設定値(バックアップ)
//@ [B040] 2015-02-13 変更(三並)end

	/// 変更要求データ確認
	///【設定コマンドデータ(変更要求データ)が表示方向設定値以外】
	if ((setcmd_req->set_chg & SET_DIRECTIN) == 0)
	{
		//// 変更要求なし
		//// 戻り値(エラーなし)で返す
		////return ( COM_NO_ERROR )	
		return ( COM_NO_ERROR );
	}

	/// FRAMの指定領域書込み実施
//@ [B040] 2015-02-13 変更(三並)start
//@	/// FRAM指定領域書込み処理(A.8)を実行し、戻り値に格納
//@	ret_sts = eeprom_wr_order_area(0x02, 0x02,	
//@								  (uchar *)&setcmd_req->chg_data[SET_IDX_DIRECTIN]);
//@	if (ret_sts != COM_NO_ERROR)
//@	{
//@		////戻り値(FRAM異常)を返す
//@		////return ( ret_sts )
//@		return ( ret_sts );
//@	}
//@
//@	/// RAM展開実施
//@	lcd_set.lcd1.directin = setcmd_req->chg_data[SET_IDX_DIRECTIN];
	/// 書込みエラーのため設定値をバックアップしておく。
	directin_bk = lcd_set.lcd1.directin;
	/// EEPROMへのLCD設定値書込み要求
	req_inf.req_detail.eeprom_rw = EEP_LCD_SET;
	///リクエスト情報(FRAM書込み要求)をON
	req_inf.request.eeprom_write = ON;
	/// RAM展開実施
	lcd_set.lcd1.directin = setcmd_req->chg_data[SET_IDX_DIRECTIN];
	/// I2Cプログラムメイン処理(B.1)を実行し、戻り値に格納
	ret_sts = i2c_com();
	///【戻り値がエラーなし以外】
	if (ret_sts != RET_COMPLETE)
	{
		//// 設定値をバックアップの状態に戻す。
		lcd_set.lcd1.directin = directin_bk;
		////戻り値(FRAM異常)を返す
		////return ( ret_sts )
		return ( COM_ERR_EEP );
	}
//@ [B040] 2015-02-13 変更(三並)end


	/// 表示方向変更要求フラグ ON
	dispcnt.directin_req_flg = ON;

	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )
	return ( COM_NO_ERROR );
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: バックライト点灯方式設定処理								
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.15.2.3>										
  機能 			: バックライト点灯方式設定のFRAM書込み、RAM展開を行う。		
  呼出し		: uchar	in_com_lcdbl_set(SETCMD_REQ *setcmd_req)			
  引数			: 設定コマンドデータ										
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_ERR_EEP ：FRAM異常							
  備考			: なし														
 ****************************************************************************/
uchar in_com_lcdbl_set(
SETCMD_REQ *setcmd_req					//設定コマンドデータ
)
{
//@ [B040] 2015-02-13 変更(三並)start
//@	uchar		ret_sts;				///ローカルデータ： 戻り値（ステータス情報）
	char		ret_sts;					///ローカルデータ： 戻り値（ステータス情報）
	ushort		lcdbl_bk;					/// ローカルデータ： バックライト点灯方式設定(バックアップ)
//@ [B040] 2015-02-13 変更(三並)end

	/// 変更要求データ確認
	///【設定コマンドデータ(変更要求データ)がバックライト点灯方式設定以外】
	if ((setcmd_req->set_chg & SET_LCDBL) == 0)
	{
		//// 変更要求なし
		/// 戻り値(エラーなし)で返す
		///return ( COM_NO_ERROR )
		return ( COM_NO_ERROR );
	}

	/// FRAMの指定領域書込み実施
//@ [B040] 2015-02-13 変更(三並)start
//@	/// FRAM指定領域書込み処理(A.8)を実行し、戻り値に格納
//@	ret_sts = eeprom_wr_order_area(0x04, 0x02,
//@								  (uchar *)&setcmd_req->chg_data[SET_IDX_LCDBL]);
//@	///【戻り値が エラーなし以外】
//@	if (ret_sts != COM_NO_ERROR)
//@	{
//@		////戻り値(FRAM異常)を返す
//@		////return ( ret_sts )
//@		return ( ret_sts );
//@	}
//@
//@	/// RAM展開実施
//@	lcd_set.lcd1.lcdbl = setcmd_req->chg_data[SET_IDX_LCDBL];
	/// 書込みエラーのため設定値をバックアップしておく。
	lcdbl_bk = lcd_set.lcd1.lcdbl;
	/// EEPROMへのLCD設定値書込み要求
	req_inf.req_detail.eeprom_rw = EEP_LCD_SET;
	///リクエスト情報(FRAM書込み要求)をON
	req_inf.request.eeprom_write = ON;
	/// RAM展開実施
	lcd_set.lcd1.lcdbl = setcmd_req->chg_data[SET_IDX_LCDBL];
	/// I2Cプログラムメイン処理(B.1)を実行し、戻り値に格納
	ret_sts = i2c_com();
	///【戻り値がエラーなし以外】
	if (ret_sts != RET_COMPLETE)
	{
		//// 設定値をバックアップの状態に戻す。
		lcd_set.lcd1.lcdbl = lcdbl_bk;
		////戻り値(FRAM異常)を返す
		////return ( ret_sts )
		return ( COM_ERR_EEP );
	}
//@ [B040] 2015-02-13 変更(三並)end
	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )
	return ( COM_NO_ERROR );
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 白色LED輝度調整値データ設定処理							
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.15.2.4										
  機能 			: 白色LED輝度調整値のFRAM書込み、RAM展開を行う。			
  呼出し		: uchar	in_com_br_w_set(SETCMD_REQ *setcmd_req)				
  引数			: 設定コマンドデータ										
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_ERR_EEP ：FRAM異常							
  備考			: なし														
 ****************************************************************************/
uchar in_com_br_w_set(
SETCMD_REQ *setcmd_req					//設定コマンドデータ
)
{
//@ [B040] 2015-02-13 変更(三並)start
//@	uchar		ret_sts;				///ローカルデータ： 戻り値（ステータス情報）
	char		ret_sts;					///ローカルデータ： 戻り値（ステータス情報）
	ushort		br_w_bk;					/// ローカルデータ： 白色LED輝度調整値(バックアップ)
//@ [B040] 2015-02-13 変更(三並)end

	/// 変更要求データ確認
	///【設定コマンドデータ(変更要求データ)が白色LED輝度調整値以外】
	if ((setcmd_req->set_chg & SET_BR_W) == 0)
	{
		//// 変更要求なし
		/// 戻り値(エラーなし)で返す
		///return ( COM_NO_ERROR )
		return ( COM_NO_ERROR );
	}

	// FRAMの指定領域書込み実施
//@ [B040] 2015-02-13 変更(三並)start
//@	/// FRAM指定領域書込み処理(A.8)を実行し、戻り値に格納
//@	ret_sts = eeprom_wr_order_area(0x08, 0x02,
//@								  (uchar *)&setcmd_req->chg_data[SET_IDX_BR_W]);
//@	///【戻り値が エラーなし以外】
//@	if (ret_sts != COM_NO_ERROR)
//@	{
//@		////戻り値(FRAM異常)を返す
//@		////return ( ret_sts )
//@		return ( ret_sts );
//@	}
//@
//@	/// RAM展開実施
//@	lcd_set.lcd2.br_w = setcmd_req->chg_data[SET_IDX_BR_W];
	/// 書込みエラーのため設定値をバックアップしておく。
	br_w_bk = lcd_set.lcd2.br_w;
	/// EEPROMへのLED輝度調整値書込み要求
	req_inf.req_detail.eeprom_rw = EEP_LCD_BR;
	///リクエスト情報(FRAM書込み要求)をON
	req_inf.request.eeprom_write = ON;
	/// RAM展開実施
	lcd_set.lcd2.br_w = setcmd_req->chg_data[SET_IDX_BR_W];
	/// I2Cプログラムメイン処理(B.1)を実行し、戻り値に格納
	ret_sts = i2c_com();
	///【戻り値がエラーなし以外】
	if (ret_sts != RET_COMPLETE)
	{
		//// 設定値をバックアップの状態に戻す。
		lcd_set.lcd2.br_w  = br_w_bk;
		////戻り値(FRAM異常)を返す
		////return ( ret_sts )
		return ( COM_ERR_EEP );
	}
//@ [B040] 2015-02-13 変更(三並)end
	/// 白色LED輝度変更要求フラグ ON
	dispcnt.backled_w_req_flg = ON;

	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )
	return ( COM_NO_ERROR );
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 赤色LED輝度調整値データ設定処理							
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.15.2.5										
  機能 			: 赤色LED輝度調整値のFRAM書込み、RAM展開を行う。			
  呼出し		: uchar	in_com_br_r_set(SETCMD_REQ *setcmd_req)				
  引数			: 設定コマンドデータ										
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_ERR_EEP ：FRAM異常							
  備考			: なし														
 ****************************************************************************/
uchar in_com_br_r_set(
SETCMD_REQ *setcmd_req					//設定コマンドデータ
)
{
//@ [B040] 2015-02-13 変更(三並)start
//@	uchar		ret_sts;				///ローカルデータ： 戻り値（ステータス情報）
	char		ret_sts;				///ローカルデータ： 戻り値（ステータス情報）
	ushort		br_r_bk;				///ローカルデータ： 赤色LED輝度調整値(バックアップ)
//@ [B040] 2015-02-13 変更(三並)end

	/// 変更要求データ確認
	///【設定コマンドデータ(変更要求データ)が赤色LED輝度調整値以外】
	if ((setcmd_req->set_chg & SET_BR_R) == 0)
	{
		//// 変更要求なし
		/// 戻り値(エラーなし)で返す
		///return ( COM_NO_ERROR )
		return ( COM_NO_ERROR );
	}

	/// FRAMの指定領域書込み実施
//@ [B040] 2015-02-13 変更(三並)start
//@	/// FRAM指定領域書込み処理(A.8)を実行し、戻り値に格納
//@	ret_sts = eeprom_wr_order_area(0x0A, 0x02,	
//@								  (uchar *)&setcmd_req->chg_data[SET_IDX_BR_R]);
//@	///【戻り値が エラーなし以外】
//@	if (ret_sts != COM_NO_ERROR)
//@	{
//@		////戻り値(FRAM異常)を返す
//@		////return ( ret_sts )
//@		return ( ret_sts );
//@	}
//@
//@	/// RAM展開実施
//@	lcd_set.lcd2.br_r = setcmd_req->chg_data[SET_IDX_BR_R];
	/// 書込みエラーのため設定値をバックアップしておく。
	br_r_bk = lcd_set.lcd2.br_r;
	/// EEPROMへのLED輝度調整値書込み要求
	req_inf.req_detail.eeprom_rw = EEP_LCD_BR;
	///リクエスト情報(FRAM書込み要求)をON
	req_inf.request.eeprom_write = ON;
	/// RAM展開実施
	lcd_set.lcd2.br_r = setcmd_req->chg_data[SET_IDX_BR_R];
	/// I2Cプログラムメイン処理(B.1)を実行し、戻り値に格納
	ret_sts = i2c_com();
	///【戻り値がエラーなし以外】
	if (ret_sts != RET_COMPLETE)
	{
		//// 設定値をバックアップの状態に戻す。
		lcd_set.lcd2.br_r  = br_r_bk;
		////戻り値(FRAM異常)を返す
		////return ( ret_sts )
		return ( COM_ERR_EEP );
	}
//@ [B040] 2015-02-13 変更(三並)end
	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )
	return ( COM_NO_ERROR );
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 表示状態記憶値データ設定処理								
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.15.2.6										
  機能 			: 表示状態記憶値のFRAM書込み、RAM展開を行う。				
  呼出し		: uchar	in_com_dips_status_set(SETCMD_REQ *setcmd_req)		
  引数			: 設定コマンドデータ										
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_ERR_EEP ：FRAM異常							
  備考			: なし														
 ****************************************************************************/
uchar in_com_dips_status_set(
SETCMD_REQ *setcmd_req					//設定コマンドデータ
)
{
//@ [B040] 2015-02-13 変更(三並)start
//@	uchar		ret_sts;				///ローカルデータ： 戻り値（ステータス情報）
//@	uchar		*pdata;								///ローカルデータ： 変更データへのポインタ
	char		ret_sts;					///ローカルデータ： 戻り値（ステータス情報）
	uchar		*pdata;						///ローカルデータ： 変更データへのポインタ
	uchar		main_menu_bk;					/// ローカルデータ： メインメニュー番号(バックアップ)
	uchar		disp_on_off_bk;					/// ローカルデータ： 計測値表示有無(バックアップ)
	uchar		meter_num_bk;					/// ローカルデータ： 計測値種別番号(バックアップ)
	uchar		disp_num_bk;					/// ローカルデータ： 画面番号(バックアップ)
//@ [B040] 2015-02-13 変更(三並)end

	/// 変更要求データ確認
	///【設定コマンドデータ(変更要求データ)が表示状態記憶値以外】
	if ((setcmd_req->set_chg & (SET_DIPS_STATUS_H | SET_DIPS_STATUS_L)) == 0)
	{
		//// 変更要求なし
		/// 戻り値(エラーなし)で返す
		///return ( COM_NO_ERROR )	
		return ( COM_NO_ERROR );
	}

	/// FRAMの指定領域書込み実施
//@ [B040] 2015-02-13 変更(三並)start
//@	/// FRAM指定領域書込み処理(A.8)を実行し、戻り値に格納
//@	ret_sts = eeprom_wr_order_area(0x10, 0x04,	
//@								  (uchar *)&setcmd_req->chg_data[SET_IDX_DIPS_STATUS_H]);
//@	///【戻り値が エラーなし以外】
//@	if (ret_sts != COM_NO_ERROR)
//@	{
//@		////戻り値(FRAM異常)を返す
//@		////return ( ret_sts )
//@		return ( ret_sts );	
//@	}
//@
//@	/// RAM展開実施
//@	pdata = (uchar *)(&setcmd_req->chg_data[SET_IDX_DIPS_STATUS_H]);
//@	
//@	///メインメニュー番号に変更データの先頭の値を格納
//@	dispsts.meter.lcd.main_menu   = (*pdata);	
//@	///計測値表示有無に変更データの2番目の値を格納
//@	dispsts.meter.lcd.disp_on_off = (*(pdata + 1));
//@	///計測値種別番号に変更データの3番目の値を格納
//@	dispsts.meter.lcd.meter_num   = (*(pdata + 2));
//@	///画面番号に変更データの4番目の値を格納
//@	dispsts.meter.lcd.disp_num    = (*(pdata + 3)); 
	/// 書込みエラーのため設定値をバックアップしておく。
	main_menu_bk = dispsts.meter.lcd.main_menu;	
	disp_on_off_bk = dispsts.meter.lcd.disp_on_off;	
	meter_num_bk = dispsts.meter.lcd.meter_num;	
	disp_num_bk = dispsts.meter.lcd.disp_num;	
	/// EEPROMへの表示状態記憶値書込み要求
	req_inf.req_detail.eeprom_rw = EEP_DISPSTS;
	///リクエスト情報(FRAM書込み要求)をON
	req_inf.request.eeprom_write = ON;
	/// RAM展開実施
	pdata = (uchar *)(&setcmd_req->chg_data[SET_IDX_DIPS_STATUS_H]);
	///メインメニュー番号に変更データの先頭の値を格納
	dispsts.meter.lcd.main_menu   = (*pdata);	
	///計測値表示有無に変更データの2番目の値を格納
	dispsts.meter.lcd.disp_on_off = (*(pdata + 1));
	///計測値種別番号に変更データの3番目の値を格納
	dispsts.meter.lcd.meter_num   = (*(pdata + 2));
	///画面番号に変更データの4番目の値を格納
	dispsts.meter.lcd.disp_num    = (*(pdata + 3)); 
	/// I2Cプログラムメイン処理(B.1)を実行し、戻り値に格納
	ret_sts = i2c_com();
	///【戻り値がエラーなし以外】
	if (ret_sts != RET_COMPLETE)
	{
		//// 設定値をバックアップの状態に戻す。
		dispsts.meter.lcd.main_menu = main_menu_bk;	
		dispsts.meter.lcd.disp_on_off = disp_on_off_bk;	
		dispsts.meter.lcd.meter_num = meter_num_bk;	
		dispsts.meter.lcd.disp_num = disp_num_bk;	
		////戻り値(FRAM異常)を返す
		////return ( COM_ERR_EEP )
		return ( COM_ERR_EEP );
	}
//@ [B040] 2015-02-13 変更(三並)end

	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )
	return ( COM_NO_ERROR );
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 前回機種情報値データ設定処理								
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.15.2.7										
  機能 			: 前回機種情報値のFRAM書込み、RAM展開を行う。				
  呼出し		: uchar	in_com_bef_model_set(SETCMD_REQ *setcmd_req)		
  引数			: 設定コマンドデータ										
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_ERR_EEP ：FRAM異常							
  備考			: なし														
 ****************************************************************************/
uchar in_com_bef_model_set(
SETCMD_REQ *setcmd_req					//設定コマンドデータ
)
{
//@ [B040] 2015-02-13 変更(三並)start
//@	uchar		ret_sts;				///ローカルデータ： 戻り値（ステータス情報）
//@	uchar		*pdata;								///ローカルデータ： 変更データへのポインタ
	char		ret_sts;					///ローカルデータ： 戻り値（ステータス情報）
	uchar		*pdata;						///ローカルデータ： 変更データへのポインタ
	uchar		btype_bk;					/// ローカルデータ： 遮断器種別(バックアップ)
	uchar		pole_bk;					/// ローカルデータ： 極数(バックアップ)
	uchar		utype_bk;					/// ローカルデータ： 用途別種別(バックアップ)
//@ [B040] 2015-02-13 変更(三並)end

	/// 変更要求データ確認
	///【設定コマンドデータ(変更要求データ)が前回機種情報値以外】
	if ((setcmd_req->set_chg & (SET_BEF_MODEL_H | SET_BEF_MODEL_L)) == 0)
	{
		//// 変更要求なし
		/// 戻り値(エラーなし)で返す
		///return ( COM_NO_ERROR )
		return ( COM_NO_ERROR );
	}

	/// FRAMの指定領域書込み実施
//@ [B040] 2015-02-13 変更(三並)start
//@	/// FRAM指定領域書込み処理(A.8)を実行し、戻り値に格納
//@	ret_sts = eeprom_wr_order_area(0x14, 0x04,	
//@								  (uchar *)&setcmd_req->chg_data[SET_IDX_BEF_MODEL_H]);
//@	///【戻り値が エラーなし以外】
//@	if (ret_sts != COM_NO_ERROR)
//@	{
//@		////戻り値(FRAM異常)を返す
//@		////return ( ret_sts )
//@		return ( ret_sts );
//@	}
//@
//@	/// RAM展開実施
//@	pdata = (uchar *)(&setcmd_req->chg_data[SET_IDX_BEF_MODEL_H]);
//@	///表示状態データ(遮断器種別)に変更データの先頭を格納
//@	dispsts.meter.lcd.btype = (*pdata);	
//@	///表示状態データ(極数)に変更データの2番目を格納
//@	dispsts.meter.lcd.pole  = (*(pdata + 1));
//@	///表示状態データ(用途別種別)に変更データの3番目を格納
//@	dispsts.meter.lcd.utype = (*(pdata + 2));
	/// 書込みエラーのため設定値をバックアップしておく。
	btype_bk = dispsts.meter.lcd.btype;	
	pole_bk = dispsts.meter.lcd.pole;	
	utype_bk = dispsts.meter.lcd.utype;	
	/// EEPROMへの表示状態記憶値書込み要求
	req_inf.req_detail.eeprom_rw = EEP_DISPSTS;
	///リクエスト情報(FRAM書込み要求)をON
	req_inf.request.eeprom_write = ON;
	/// RAM展開実施
	pdata = (uchar *)(&setcmd_req->chg_data[SET_IDX_BEF_MODEL_H]);
	///表示状態データ(遮断器種別)に変更データの先頭を格納
	dispsts.meter.lcd.btype = (*pdata);	
	///表示状態データ(極数)に変更データの2番目を格納
	dispsts.meter.lcd.pole  = (*(pdata + 1));
	///表示状態データ(用途別種別)に変更データの3番目を格納
	dispsts.meter.lcd.utype = (*(pdata + 2));
	/// I2Cプログラムメイン処理(B.1)を実行し、戻り値に格納
	ret_sts = i2c_com();
	///【戻り値がエラーなし以外】
	if (ret_sts != RET_COMPLETE)
	{
		//// 設定値をバックアップの状態に戻す。
		dispsts.meter.lcd.btype = btype_bk;
		dispsts.meter.lcd.pole = pole_bk;
		dispsts.meter.lcd.utype = utype_bk;
		////戻り値(FRAM異常)を返す
		////return ( ret_sts )
		return ( COM_ERR_EEP );
	}
//@ [B040] 2015-02-13 変更(三並)end

	/// 設定値モニタデータへコピー
	///ETR設定データ(遮断器種別)に表示状態データ(遮断器種別)を格納
	d_set_mon.etr.etr1.btype = (ushort)dispsts.meter.lcd.btype;
	///ETR設定データ(極数)に表示状態データ(極数)を格納
	d_set_mon.etr.etr1.pole  = (ushort)dispsts.meter.lcd.pole;
	///ETR設定データ(用途別種別)に表示状態データ(用途別種別)を格納
	d_set_mon.etr.etr1.utype = (ushort)dispsts.meter.lcd.utype;

	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )
	return ( COM_NO_ERROR );
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: エラー発生情報データ設定処理								
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.15.2.8										
  機能 			: エラー発生情報のFRAM書込み、RAM展開を行う。				
  呼出し		: uchar	in_com_err_set(SETCMD_REQ *setcmd_req)				
  引数			: 設定コマンドデータ										
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_ERR_EEP ：FRAM異常							
  備考			: なし														
 ****************************************************************************/
uchar in_com_err_set(
SETCMD_REQ *setcmd_req					//設定コマンドデータ
)
{
//@ [B040] 2015-02-13 変更(三並)start
//@	uchar		ret_sts;				///ローカルデータ： 戻り値（ステータス情報）
	char		ret_sts;				///ローカルデータ： 戻り値（ステータス情報）
	ushort		err_status_bk;			///ローカルデータ： エラー発生情報(バックアップ)
//@ [B040] 2015-02-13 変更(三並)end

	/// 変更要求データ確認
	///【設定コマンドデータ(変更要求データ)がエラー発生情報以外】
	if ((setcmd_req->set_chg & SET_ERR) == 0)
	{
		//// 変更要求なし
		/// 戻り値(エラーなし)で返す
		///return ( COM_NO_ERROR )	
		return ( COM_NO_ERROR );
	}

	/// FRAMの指定領域書込み実施
//@ [B040] 2015-02-13 変更(三並)start
//@	/// FRAM指定領域書込み処理(A.8)を実行し、戻り値に格納
//@	ret_sts = eeprom_wr_order_area(0x18, 0x02,	
//@								  (uchar *)&setcmd_req->chg_data[SET_IDX_ERR]);
//@	///【戻り値が エラーなし以外】
//@	if (ret_sts != COM_NO_ERROR)
//@	{
//@		////戻り値(FRAM異常)を返す
//@		////return ( ret_sts )
//@		return ( ret_sts );
//@	}
//@
//@	/// RAM展開実施
//@	err_status = setcmd_req->chg_data[SET_IDX_ERR];
	/// 書込みエラーのため設定値をバックアップしておく。
	err_status_bk = err_status;	
	/// EEPROMへのエラー情報書込み要求
	req_inf.req_detail.eeprom_rw = EEP_ERROR_INFO;
	///リクエスト情報(FRAM書込み要求)をON
	req_inf.request.eeprom_write = ON;
	/// RAM展開実施
	err_status = setcmd_req->chg_data[SET_IDX_ERR];
	/// I2Cプログラムメイン処理(B.1)を実行し、戻り値に格納
	ret_sts = i2c_com();
	///【戻り値がエラーなし以外】
	if (ret_sts != RET_COMPLETE)
	{
		//// 設定値をバックアップの状態に戻す。
		err_status = err_status_bk;	
		////戻り値(FRAM異常)を返す
		////return ( ret_sts )
		return ( COM_ERR_EEP );
	}
//@ [B040] 2015-02-13 変更(三並)end
	/// 前回エラー情報へコピー
	err_status_bef = err_status;

	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )
	return ( COM_NO_ERROR );
}
//@ [-05] 2014-10-30 追加(三並) start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ITEM_S設定値データ設定処理								
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.15.2.9										
  機能 			: ITEM_S設定値のFRAM書込み、RAM展開を行う。					
  呼出し		: uchar	in_com_ItemS_set(SETCMD_REQ *setcmd_req)			
  引数			: 設定コマンドデータ										
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_ERR_DATA：データ異常							
  備考			: なし														
 ****************************************************************************/
uchar in_com_ItemS_set(
SETCMD_REQ *setcmd_req					//設定コマンドデータ
)
{
//@ [B040] 2015-02-13 変更(三並)start
//@	uchar		ret_sts;				///ローカルデータ： 戻り値（ステータス情報）
	char		ret_sts;				///ローカルデータ： 戻り値（ステータス情報）
	ushort		meter_view_bk;			// ローカルデータ： ITEM_S設定値(バックアップ)
//@ [B040] 2015-02-13 変更(三並)end

    /// 変更要求データ確認
	///【設定コマンドデータ(変更要求データ)がITEM_S設定値以外】
	if ((setcmd_req->set_chg & SET_ITEM_S) == 0)
	{
		//// 変更要求なし
		/// 戻り値(エラーなし)で返す
		///return ( COM_NO_ERROR )	
		return ( COM_NO_ERROR );
	}
	/// FRAMの指定領域書込み実施
//@ [B040] 2015-02-13 変更(三並)start
//@	/// FRAM指定領域書込み処理(A.8)を実行し、戻り値に格納
//@	ret_sts = eeprom_wr_order_area(0x20, 0x02,	
//@								  (uchar *)&setcmd_req->chg_data[SET_IDX_ITEM_S]);
//@	///【戻り値が エラーなし以外】
//@	if (ret_sts != COM_NO_ERROR)
//@	{
//@		////戻り値(FRAM異常)を返す
//@		////return ( ret_sts )
//@		return ( ret_sts );
//@	}
//@
//@	/// RAM展開実施
//@	lcd_set.lcd3.meter_view = setcmd_req->chg_data[SET_IDX_ITEM_S];
	/// 書込みエラーのため設定値をバックアップしておく。
	meter_view_bk = lcd_set.lcd3.meter_view;	
	/// EEPROMへのITEM_S設定値書込み要求
	req_inf.req_detail.eeprom_rw = EEP_ITEM_SET;
	///リクエスト情報(FRAM書込み要求)をON
	req_inf.request.eeprom_write = ON;
	/// RAM展開実施
	lcd_set.lcd3.meter_view = setcmd_req->chg_data[SET_IDX_ITEM_S];
	/// I2Cプログラムメイン処理(B.1)を実行し、戻り値に格納
	ret_sts = i2c_com();
	///【戻り値がエラーなし以外】
	if (ret_sts != RET_COMPLETE)
	{
		//// 設定値をバックアップの状態に戻す。
		lcd_set.lcd3.meter_view = meter_view_bk;	
		////戻り値(FRAM異常)を返す
		////return ( ret_sts )
		return ( COM_ERR_EEP );
	}
//@ [B040] 2015-02-13 変更(三並)end
	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )
	return ( COM_NO_ERROR );
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: FREE_S設定値データ設定処理								
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.15.2.10										
  機能 			: FREE_S設定値の範囲チェックを行う。						
  呼出し		: uchar	in_com_FreeS_set(SETCMD_REQ *setcmd_req)			
  引数			: 設定コマンドデータ										
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_ERR_DATA：データ異常							
  備考			: なし														
 ****************************************************************************/
uchar in_com_FreeS_set(
SETCMD_REQ *setcmd_req					//設定コマンドデータ
)
{
	uchar		set_data[8][3];			///ローカルデータ： 変更データ
	uchar		i;						///ローカルデータ： カウンタ
//@ [B040] 2015-02-13 変更(三並)start
//@	uchar		ret_sts;				///ローカルデータ： 戻り値（ステータス情報）
	char		ret_sts;				///ローカルデータ： 戻り値（ステータス情報）
	uchar		set_data_bk[2][3];		///ローカルデータ： 変更データ(バックアップ)
//@ [B040] 2015-02-13 変更(三並)end

	/// 変更要求データ確認
	///【設定コマンドデータ(変更要求データ)がFREE_S設定値以外】
	if ((setcmd_req->set_chg & SET_FREE_S) == 0)
	{
		//// 変更要求なし
		/// 戻り値(エラーなし)で返す
		///return ( COM_NO_ERROR )
		return ( COM_NO_ERROR );
	}

	/// FRAMの指定領域書込み実施
	///Loop 1 start
	for(i = 0; i < SET_DSP_FREE_PAGE_MAX;i++)
	{
//@ [D006] 2016-09-08 変更(三並)start
//@		////ITEM用変更データへセットする。
//@		set_data[i][SET_FREE_ITEM] = (uchar)((setcmd_req->chg_data[SET_IDX_FREE_S+i]&0xF000)>>12);
//@		////PHASE用変更データへセットする。
//@		set_data[i][SET_FREE_PHASE] = (uchar)((setcmd_req->chg_data[SET_IDX_FREE_S+i]&0x0F00)>>8);
//@		////VALUE用変更データへセットする。
//@		set_data[i][SET_FREE_VALUE] = (uchar)(setcmd_req->chg_data[SET_IDX_FREE_S+i]&0x00FF);
		////ITEM用変更データへセットする。
		set_data[i][SET_FREE_ITEM] = (uchar)((setcmd_req->chg_data[SET_IDX_FREE_S+i]&0x00F0)>>4);
		////PHASE用変更データへセットする。
		set_data[i][SET_FREE_PHASE] = (uchar)(setcmd_req->chg_data[SET_IDX_FREE_S+i]&0x000F);
		////VALUE用変更データへセットする。
		set_data[i][SET_FREE_VALUE] = (uchar)((setcmd_req->chg_data[SET_IDX_FREE_S+i]&0xFF00)>>8);
//@ [D006] 2016-09-08 変更(三並)end

		////2ページ分書込みのため、揃ってない為スキップする。
		////【カウンタi が奇数】
		if(( i & 0x01 ) == 0x01)
		{
//@ [B040] 2015-02-13 追加(三並)start
//@			///// FRAM指定領域書込み処理(A.8)を実行し、戻り値に格納
//@			ret_sts = eeprom_wr_order_area(0x28+((i-1)*0x08), 0x06,	
//@										  (uchar *)&set_data[i-1][SET_FREE_ITEM]);
//@			/////【戻り値が エラーなし以外】
//@			if (ret_sts != COM_NO_ERROR)
//@			{
//@				//////戻り値(FRAM異常)を返す
//@				//////return ( ret_sts )
//@			    return ( ret_sts );	
//@			}
//@			///// RAM展開実施
//@			memcpy( &lcd_set.lcd3.meter_free_sel[i-1][SET_FREE_ITEM],
//@					&set_data[i-1][SET_FREE_ITEM],6);
			///// 書込みエラーのため設定値をバックアップしておく。
			memcpy( &set_data_bk[0][0],
					&lcd_set.lcd3.meter_free_sel[i-1][SET_FREE_ITEM],6);
//@ [C103] 2015-06-15 三並(変更)start
//@			///// EEPROMへのLCD設定値書込み要求
//@			req_inf.req_detail.eeprom_rw = EEP_ITEM_SET;
			///// EEPROMへのFREE_S設定値書込み要求(ページ毎)
			req_inf.req_detail.eeprom_rw = EEP_FREE_SET1P+(i/2);
//@ [C103] 2015-06-15 三並(変更)end
			///// リクエスト情報(FRAM書込み要求)をON
			req_inf.request.eeprom_write = ON;
			///// RAM展開実施
			memcpy( &lcd_set.lcd3.meter_free_sel[i-1][SET_FREE_ITEM],
					&set_data[i-1][SET_FREE_ITEM],6);
			///// I2Cプログラムメイン処理(B.1)を実行し、戻り値に格納
			ret_sts = i2c_com();
			/////【戻り値がエラーなし以外】
			if (ret_sts != RET_COMPLETE)
			{
				////// 設定値をバックアップの状態に戻す。
				memcpy( &lcd_set.lcd3.meter_free_sel[i-1][SET_FREE_ITEM],&set_data_bk[0][0],6);
				////// 戻り値(FRAM異常)を返す
				////// return ( ret_sts )
				return ( COM_ERR_EEP );
			}
//@ [B040] 2015-02-13 追加(三並)end
		}
		////【その他】
		else
		{
			/////無処理
		}
	}
	///Loop 1 end
	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )
	return ( COM_NO_ERROR );	
}
//@ [-05] 2014-10-30 追加(三並) end

//@ [D006] 2016-06-10 追加(正岡) start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LCD反転表示設定値データ設定処理							
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.15.2.11										
  機能 			: LCD反転表示設定値のFRAM書込み、RAM展開を行う。			
  呼出し		: uchar	in_com_rev_bw_set(SETCMD_REQ *setcmd_req)			
  引数			: 設定コマンドデータ										
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_ERR_EEP ：FRAM異常							
  備考			: 本モジュールの入出力範囲は以下の通り	[D006]				
   				: [IN]:setcmd_req			設定ｺﾏﾝﾄﾞﾃﾞｰﾀ(引数)				
  				:		>set_chg			・変更要求ﾃﾞ-ﾀ					
  				:			= 0～0xFFFF		【4bit目:LCD反転表示設定値		
  				:									 変更要求の有無(H/L)】	
  				:		>chg_data[3]		・変更ﾃﾞ-ﾀ[LCD反転表示設定値]	
  				:			= 0～0xFFFF		【0,1:範囲内、その他：範囲外】	
  				: [IN/OUT]:lcd_set.lcd1.rev_bw			LCD反転表示設定値	
  				:			= 0～1		【0:NORMAL(通常), 1:INVERCE(反転)】	
  				: [OUT]:req_inf.req_detail.eeprom_rw	FRAM読書き項目		
   				:		= 0～10			【0:LCD設定値, 0以外:その他】		
   				: [OUT]:req_inf.request.eeprom_write	FRAM書込み要求		
   						= 0,1			【0:OFF, 1:ON】						
  				: [OUT]:戻り値												
  				:		 = 0x00, 0x08	【0x00:ｴﾗｰなし、0x08:ﾃﾞｰﾀ異常】		
 ****************************************************************************/
uchar in_com_rev_bw_set(
SETCMD_REQ *setcmd_req					//設定コマンドデータ
)
{
	char		ret_sts;					/// ローカルデータ： 戻り値（ステータス情報）
	ushort		rev_bw_bk;					/// ローカルデータ： LCD反転表示設定値(バックアップ)

	/// 変更要求データ確認
	///【設定コマンドデータ(変更要求データ)がLCD反転表示設定値以外】
	if ((setcmd_req->set_chg & SET_REV_BW) == 0)
	{
		//// 変更要求なし
		//// 戻り値(エラーなし:0x00)で返す
		return ( COM_NO_ERROR );
	}

	/// FRAMの指定領域書込み実施
	/// 書込みエラーのため設定値をバックアップしておく。
	rev_bw_bk = lcd_set.lcd1.rev_bw;
	/// EEPROMへのLCD設定値書込み要求
	req_inf.req_detail.eeprom_rw = EEP_LCD_SET;
	///リクエスト情報(FRAM書込み要求)をON
	req_inf.request.eeprom_write = ON;
	/// RAM展開実施
	lcd_set.lcd1.rev_bw = setcmd_req->chg_data[SET_IDX_REV_BW];
	/// I2Cプログラムメイン処理(B.1)を実行し、戻り値に格納
	ret_sts = i2c_com();
	///【戻り値がエラーなし以外】
	if (ret_sts != RET_COMPLETE)
	{
		//// 設定値をバックアップの状態に戻す。
		lcd_set.lcd1.rev_bw = rev_bw_bk;
		////戻り値(FRAM異常:0x08)を返す
		return ( COM_ERR_EEP );
	}

	/// 戻り値(エラーなし:0x00)で返す
	return ( COM_NO_ERROR );
}
//@ [D006] 2016-06-10 追加(正岡) end
//@ [D033] 2016-07-19 追加(三並) start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 警報バックライト設定値データ設定処理						
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.15.2.12										
  機能 			: 警報バックライト設定値のFRAM書込み、RAM展開を行う。		
  呼出し		: uchar	in_com_al_bl_set(SETCMD_REQ *setcmd_req)			
  引数			: 設定コマンドデータ										
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_ERR_EEP ：FRAM異常							
  備考			: 本モジュールの入出力範囲は以下の通り	[D033]				
   				: [IN]:setcmd_req			設定ｺﾏﾝﾄﾞﾃﾞｰﾀ(引数)				
  				:		>set_chg			・変更要求ﾃﾞ-ﾀ					
  				:			= 0～0xFFFF		【6bit目:警報バックライト設定値	
  				:									 変更要求の有無(H/L)】	
  				:		>chg_data[6]		・変更ﾃﾞ-ﾀ[警報バックライト設定値]	
  				:			= 0～0xFFFF		【0,1:範囲内、その他：範囲外】	
  				: [IN/OUT]:lcd_set.lcd2.al_bl		警報バックライト設定値	
  				:			= 0～1		【0:LIGHT(点灯), 1:BLINK(点滅)】	
  				: [OUT]:req_inf.req_detail.eeprom_rw	FRAM読書き項目		
   				:		= 0～10			【0:LCD設定値, 0以外:その他】		
   				: [OUT]:req_inf.request.eeprom_write	FRAM書込み要求		
   						= 0,1			【0:OFF, 1:ON】						
  				: [OUT]:戻り値												
  				:		 = 0x00, 0x08	【0x00:ｴﾗｰなし、0x08:ﾃﾞｰﾀ異常】		
 ****************************************************************************/
uchar in_com_al_bl_set(
SETCMD_REQ *setcmd_req					//設定コマンドデータ
)
{
	char		ret_sts;					/// ローカルデータ： 戻り値（ステータス情報）
	ushort		al_bl_bk;					/// ローカルデータ： 警報バックライト設定値(バックアップ)

	/// 変更要求データ確認
	///【設定コマンドデータ(変更要求データ)が警報バックライト設定値以外】
	if ((setcmd_req->set_chg & SET_AL_BL) == 0)
	{
		//// 変更要求なし
		//// 戻り値(エラーなし:0x00)で返す
		return ( COM_NO_ERROR );
	}

	/// FRAMの指定領域書込み実施
	/// 書込みエラーのため設定値をバックアップしておく。
	al_bl_bk = lcd_set.lcd2.al_bl;
	/// EEPROMへのLCD設定値書込み要求
	req_inf.req_detail.eeprom_rw = EEP_LCD_BR;
	///リクエスト情報(FRAM書込み要求)をON
	req_inf.request.eeprom_write = ON;
	/// RAM展開実施
	lcd_set.lcd2.al_bl = setcmd_req->chg_data[SET_IDX_AL_BL];
	/// I2Cプログラムメイン処理(B.1)を実行し、戻り値に格納
	ret_sts = i2c_com();
	///【戻り値がエラーなし以外】
	if (ret_sts != RET_COMPLETE)
	{
		//// 設定値をバックアップの状態に戻す。
		lcd_set.lcd2.al_bl = al_bl_bk;
		////戻り値(FRAM異常:0x08)を返す
		return ( COM_ERR_EEP );
	}

	/// 戻り値(エラーなし:0x00)で返す
	return ( COM_NO_ERROR );
}
//@ [D033] 2016-07-19 追加(三並) end

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 調整／試験(モード移行／終了)処理							
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.16											
  機能 			: 調整／試験(モード移行／終了)処理を行う。					
  呼出し		: uchar	in_com_odrf_ana_cmd_test_mode_req(void)			
  引数			: なし														
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_ERR_DATA :データ異常							
  備考			: なし															
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_test_mode_req(void)
{
	uchar		ana_res;							///ローカルデータ： 解析結果

	/// 異常表示タイマ設定処理(A.5)を実行する
	set_error_timer();		

	/// 調整／試験(モード移行／終了)コマンド解析処理(COM.PNL.1.2.3.16.1)を実行し、解析結果に格納
	ana_res = in_com_odrf_ana_cmd_test_mode_ana();	
	///【解析結果がエラーなし以外】
	if (ana_res != COM_NO_ERROR)
	{
		//// 解析エラーあり
		//// リプライ送信番号をNACKに設定(個別スルーテスト用コマンド))
		in_com_sts_pnl.rep_no = REP_MON_NACK_TEST;
		////戻り値(データ異常)を返す
		////return ( ana_res )
		return ( ana_res );		
	}

	/// リプライ送信番号をACKに設定(個別スルーテスト用コマンド))
	in_com_sts_pnl.rep_no = REP_MON_ACK_TEST;
	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )	
	return ( COM_NO_ERROR );
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 調整／試験(モード移行／終了)コマンド解析処理				
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.16.1										
  機能 			: 調整／試験(モード移行／終了)コマンドの解析を行う。		
  呼出し		: uchar	in_com_odrf_ana_cmd_test_mode_ana(void)				
  引数			: なし														
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_ERR_DATA :データ異常							
  備考			: なし														
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_test_mode_ana(void)
{
	uchar		ret_sts;						///ローカルデータ： 戻り値（ステータス情報）
	uchar		*test_cmd;						///ローカルデータ： 調整/試験コマンド

	/// 戻り値にデータ異常をセット
	ret_sts = COM_ERR_DATA;						
	///試験コマンドに内部通信情報の受信バッファを格納
	test_cmd = (uchar *)&d_in_com_inf.rx_buf[OFS_DFRONT + 2];
	
	///【通常運転モードの場合】
	if (mode.active_mode == MODE_UNTEN)
	{
		////試験開始コマンド確認
		////【試験コマンドが、開始コマンド】
		if ((*test_cmd == 0x34)
			&& (*(test_cmd + 1) == 0x12))
		{
			///// 試験モード移行
			mode.active_mode = MODE_TEST;
			///// 戻り値にエラーなしをセット
			ret_sts = COM_NO_ERROR;
		}
	}
	///【その他】
	else
	{
		//// 試験終了コマンド確認
		////【試験コマンドが 終了コマンド】
		if ((*test_cmd == 0xFF)
			&& (*(test_cmd + 1) == 0xFF))
		{
			///// 試験モード終了
			///// 試験モード終了要求あり
			mode.test_end_req = ON;
			///// エラーなし
			ret_sts = COM_NO_ERROR;
		}
	}
	///戻り値(ret_sts)を返す
	///return ( ret_sts )
	return ( ret_sts );
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: LCD表示テスト処理											
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.17											
  機能 			: LCD表示テスト処理を行う。									
  呼出し		: uchar	in_com_odrf_ana_cmd_test_lcd_disp(void)				
  引数			: なし														
  戻り値		: ステータス												
 				:		= COM_NO_ERROR:正常									
 				:		= COM_ERR_DATA:データ異常							
 				:		= COM_NON_COMM：未定義コマンド						
  備考			: なし														
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_test_lcd_disp(void)
{
	uchar	*ord_pattern;									///ローカルデータ： LCD表示パターン指示

	/// 【通常運転モードの場合】
	if (mode.active_mode == MODE_UNTEN)
	{
		//// リプライ送信番号をNACKに設定（個別スルーテスト用）
		in_com_sts_pnl.rep_no = REP_MON_NACK_TEST;
		//// 戻り値(未定義コマンド)で返す
		////return ( COM_NON_COMM )
		return ( COM_NON_COMM );
	}

	/// 異常表示タイマ設定処理(A.5)を実行する
	set_error_timer();

	/// LCD表示パターン取得
	ord_pattern = (uchar *)&d_in_com_inf.rx_buf[OFS_DFRONT + 2];

	/// LCD表示パターン判定
	///【LCD表示パターンが0x00】
	if ((*ord_pattern == 0x00)
		&& (*(ord_pattern + 1) == 0x00))
	{
		// パターン１表示 
		test_inf.lcd_disp_pattern = LCD_DISP_PATTERN_1;	
	}
	///【LCD表示パターンが0x01】
	else if ((*ord_pattern == 0x01)
			&& (*(ord_pattern + 1) == 0x00))
	{
		// パターン２表示 
		test_inf.lcd_disp_pattern = LCD_DISP_PATTERN_2;	
	}
//@ [-80] 2014-11-12 追加(三並) start
	///【LCD表示パターンが0x01】
	else if ((*ord_pattern == 0x02)
			&& (*(ord_pattern + 1) == 0x00))
	{
		// パターン３表示 
		test_inf.lcd_disp_pattern = LCD_DISP_PATTERN_3;	
	}
	///【LCD表示パターンが0x01】
	else if ((*ord_pattern == 0x03)
			&& (*(ord_pattern + 1) == 0x00))
	{
		// パターン４表示 
		test_inf.lcd_disp_pattern = LCD_DISP_PATTERN_4;	
	}
	///【LCD表示パターンが0x01】
	else if ((*ord_pattern == 0x04)
			&& (*(ord_pattern + 1) == 0x00))
	{
		// パターン５表示 
		test_inf.lcd_disp_pattern = LCD_DISP_PATTERN_5;	
	}
//@ [-80] 2014-11-12 追加(三並) end
	///【その他】
	else
	{
		//// 範囲外
		//// リプライ送信番号をNACKに設定（個別スルーテスト用）
		in_com_sts_pnl.rep_no = REP_MON_NACK_TEST;
		////戻り値(データ異常)を返す
		////return ( COM_ERR_DATA )
		return ( COM_ERR_DATA );
	}

	/// リプライ送信番号をACKに設定(個別スルーテスト用コマンド))
	in_com_sts_pnl.rep_no = REP_MON_ACK_TEST;
	
	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )
	return ( COM_NO_ERROR );
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: FRAMデータ読出し要求処理(拡張)							
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.18.2										
  機能 			: 設定系電文 FRAMデータ読出し要求処理を行う。				
  呼出し		: uchar	in_com_odrf_ana_cmd_test_eep_rd_ex(void)			
  引数			: なし														
  戻り値		: ステータス												
 				:		= COM_NO_ERROR:正常									
 				:		= COM_ERR_DATA:データ異常							
 				:		= COM_ERR_EEP :FRAM異常								
 				:		= COM_NON_COMM：未定義コマンド						
  備考			:															
 ****************************************************************************/
//@[B040]2015-02-26 変更(三並) start
//@uchar in_com_odrf_ana_cmd_test_eep_rd(void)
uchar in_com_odrf_ana_cmd_test_eep_rd_ex(void)
//@[B040]2015-02-26 変更(三並) end
{
	uchar		ana_res;				///ローカルデータ： 解析結果
	char		err_st;					///ローカルデータ： 読込み結果
//@[-90] 2014-10-24 削除(吉川) start
//@	char		i2c_ret;				// I2C通信プログラムの戻り値
//@[-90] 2014-10-24 削除(吉川) end

	/// 【通常運転モードの場合】
	if (mode.active_mode == MODE_UNTEN)
	{
		//// リプライ送信番号をNACKに設定（個別スルーテスト用）
		in_com_sts_pnl.rep_no = REP_MON_NACK_TEST;
		//// 戻り値(未定義コマンド)で返す
		////return ( COM_NON_COMM )			
		return ( COM_NON_COMM );	
	}

	/// 異常表示タイマ設定処理(A.5)を実行する
	set_error_timer();	

	/// FRAMデータ読出し要求コマンド解析処理(COM.PNL.1.2.3.18.1)を実行し解析結果に格納
//@[B040]2015-02-26 変更(三並) start
//@	ana_res = in_com_odrf_ana_cmd_test_eep_rd_ana();
	ana_res = in_com_odrf_ana_cmd_test_eep_rd_ana_ex();
//@[B040]2015-02-26 変更(三並) end
	///【解析結果がエラーなし以外】
	if (ana_res != COM_NO_ERROR)
	{
		//// 解析エラーあり
		//// リプライ送信番号をNACKに設定(個別スルーテスト用コマンド))
		in_com_sts_pnl.rep_no = REP_MON_NACK_TEST;
		////戻り値(未定義コマンド)を返す
		////return ( ana_res )
		return ( ana_res );
	}

	// FRAM読出しを行う
//@[-90] 2014-10-24 変更(吉川) start
//@	// 書込み完了をまつ
//@	for (;;)
//@	{
//@		i2c_ret = i2c_com(OFF);										// I2C通信プログラム	<B.1>
//@		
//@		if (i2c_ret != RET_CONTINUE)
//@		{
//@			break;	// 	エラー発生時は、書込み終了
//@		}
//@	}
	/// I2C通信プログラム(B.1)を実行する
	i2c_com();
//@[-90] 2014-10-24 変更(吉川) end

	/// FRAM読出し要求設定
	/// リクエスト情報(バイト数)にFRAM読込みバイト数セット
	req_inf.req_detail.byte = d_in_com_inf.rx_buf[OFS_DFRONT + 2];	
	/// リクエスト情報(アドレス)にFRAM読込みアドレスセット
//@[B040]2015-02-26 変更(三並) start
//@	req_inf.req_detail.adr = d_in_com_inf.rx_buf[OFS_DFRONT + 3];	
	req_inf.req_detail.adr =(ushort)( ( d_in_com_inf.rx_buf[OFS_DFRONT + 3] & 0x00FF ) |
									  ( ( d_in_com_inf.rx_buf[OFS_DFRONT + 4] << 8 ) & 0xFF00 ) );
//@[B040]2015-02-26 変更(三並) end
	/// リクエスト情報(FRAM読み書き項目)にFRAM読書き項目セット（指定領域）
	req_inf.req_detail.eeprom_rw = EEP_ORDER_AREA;					
	/// リクエスト情報(FRAM読み込み要求)にFRAM読込み要求セット
	req_inf.request.eeprom_read = ON;								
	
//@[-90] 2014-10-24 変更(吉川) start
//@	err_st = i2c_com(ON);		// I2Cプログラムメイン処理の実行 <B.1>
	/// I2Cプログラムメイン処理(B.1)を実行し、読み込み情報に格納する
	err_st = i2c_com();			
//@[-90] 2014-10-24 変更(吉川) end
	///【読み込み情報が完了以外】
	if ( err_st != RET_COMPLETE)
	{
		//// 異常終了
		//// リプライ送信番号をNACKに設定(個別スルーテスト用コマンド))
		in_com_sts_pnl.rep_no = REP_MON_NACK_TEST;
		//// 戻り値(FRAM異常)で返す
		////return ( COM_ERR_EEP )
		return ( COM_ERR_EEP );
	}

	/// リプライ送信番号をFRAMデータ読出し要求リプライに設定
	in_com_sts_pnl.rep_no = REP_MON_EEP_RD;
	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )
	return ( COM_NO_ERROR );
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: FRAMデータ読出し要求コマンド解析処理(解析)				
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.18.3										
  機能 			: FRAMデータ読出し要求コマンドの解析を行う。				
  呼出し		: uchar	in_com_odrf_ana_cmd_test_eep_rd_ana_ex(void)		
  引数			: なし														
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_ERR_DATA :データ異常							
  備考			: なし														
 ****************************************************************************/
//@[B040]2015-02-26 変更(三並) start
//@uchar in_com_odrf_ana_cmd_test_eep_rd_ana(void)
uchar in_com_odrf_ana_cmd_test_eep_rd_ana_ex(void)
//@[B040]2015-02-26 変更(三並) end
{
	uchar		ret_sts;				///ローカルデータ： 戻り値（ステータス情報）
	uchar		rd_num;					///ローカルデータ： 読出しバイト数
	uchar		rd_adr;					///ローカルデータ： 読出し先頭アドレス
//@[B040]2015-02-26 追加(三並) start
	uchar		rd_ps;					///ローカルデータ： 読出しページセレクト
//@[B040]2015-02-26 追加(三並) end

	/// 戻り値にエラーなしをセット
	ret_sts = COM_NO_ERROR;

	///読出しバイト数にFRAM読込みバイト数をセット
	rd_num = d_in_com_inf.rx_buf[OFS_DFRONT + 2];
	///読出し先頭アドレスにFRAM読込みアドレスをセット
	rd_adr = d_in_com_inf.rx_buf[OFS_DFRONT + 3];
//@[B040]2015-02-26 追加(三並) start
	///読出しページセレクトにFRAM読込みページセレクトをセット
	rd_ps = d_in_com_inf.rx_buf[OFS_DFRONT + 4];
//@[B040]2015-02-26 追加(三並) end

	/// バイト数の範囲チェックを行う
	///【読出しバイト数が 2未満 または 20超過】
	if ((rd_num < 2) || (rd_num > 20))
	{
		////戻り値にデータ異常をセット
		ret_sts = COM_ERR_DATA;
	}
	
	///【読込みアドレス＋バイト数が256を超えた場合】
//@[B040]2015-02-26 変更(三並) start
//@	if ((rd_adr + rd_num) > 128)
	if ((rd_adr + rd_num) > 256)
//@[B040]2015-02-26 変更(三並) end
	{
		////戻り値にデータ異常をセット
		ret_sts = COM_ERR_DATA;
	}

//@[B040]2015-02-26 追加(三並) start
	///【読込みページセレクトが7を超えた場合】
	if (rd_ps > 7)
	{
		////戻り値にデータ異常をセット
		ret_sts = COM_ERR_DATA;
	}
//@[B040]2015-02-26 追加(三並) end

	///戻り値(ret_sts)を返す
	///return ( ret_sts )
	return ( ret_sts );
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: FRAMデータ書込み要求処理(拡張)							
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.19											
  機能 			: 設定系電文 FRAMデータ書込み要求の処理を行う。				
  呼出し		: uchar	in_com_odrf_ana_cmd_test_eep_wr_ex(void)			
  引数			: なし														
  戻り値		: ステータス												
 				:		= COM_NO_ERROR:正常									
 				:		= COM_ERR_EEP :FRAM異常								
 				:		= COM_NON_COMM：未定義コマンド						
  備考			: なし														
 ****************************************************************************/
//@[B040]2015-02-26 変更(三並) start
//@uchar in_com_odrf_ana_cmd_test_eep_wr(void)
uchar in_com_odrf_ana_cmd_test_eep_wr_ex(void)
//@[B040]2015-02-26 変更(三並) end
{
	uchar	ana_res;		///ローカルデータ： 解析結果
	uchar	ret_sts;		///ローカルデータ： 戻り値（ステータス情報）
//@[-90] 2014-10-24 削除(吉川) start
//@	char	i2c_ret;		// I2C通信プログラムの戻り値
//@[-90] 2014-10-24 削除(吉川) end

	/// 【通常運転モードの場合】
	if (mode.active_mode == MODE_UNTEN)
	{
		//// リプライ送信番号をNACKに設定（個別スルーテスト用）
		in_com_sts_pnl.rep_no = REP_MON_NACK_TEST;
		//// 戻り値(未定義コマンド)で返す
		////return ( COM_NON_COMM )
		return ( COM_NON_COMM );
	}

	/// 異常表示タイマ設定処理(A.5)を実行する
	set_error_timer();
	/// FRAMデータ書込み要求コマンド解析処理(COM.PNL.1.2.3.19.3)を実行し、解析結果に格納
//@[B040]2015-02-26 変更(三並) start
//@	ana_res = in_com_odrf_ana_cmd_test_eep_wr_ana();
	ana_res = in_com_odrf_ana_cmd_test_eep_wr_ana_ex();
//@[B040]2015-02-26 変更(三並) end
	///【解析結果が エラーなし 以外】
	if (ana_res != COM_NO_ERROR)
	{
		//// 解析エラーあり
		//// リプライ送信番号をNACKに設定(個別スルーテスト用コマンド))
		in_com_sts_pnl.rep_no = REP_MON_NACK_TEST;
		////戻り値(データ異常)を返す
		////return ( ana_res )
		return ( ana_res );
	}

	/// FRAM書込みを行う
//@[-90] 2014-10-24 変更(吉川) start
//@	// 書込み完了をまつ
//@	for (;;)
//@	{
//@		i2c_ret = i2c_com(OFF);			// I2C通信プログラム	<B.1>
//@
//@		if (i2c_ret != RET_CONTINUE)
//@		{
//@			break;	// 	エラー発生時は、書込み終了
//@		}
//@	}
	/// I2C通信プログラム(B.1)を実行する
	i2c_com();
//@[-90] 2014-10-24 変更(吉川) end

	/// FRAMの指定領域書込み実施
	/// FRAM指定領域書込み処理(A.8)を実行し、戻り値に格納
//@[B040]2015-02-26 変更(三並) start
//@	ret_sts = eeprom_wr_order_area(d_in_com_inf.rx_buf[OFS_DFRONT + 3],	
//@								   d_in_com_inf.rx_buf[OFS_DFRONT + 2],
//@								  (uchar *)&d_in_com_inf.rx_buf[OFS_DFRONT + 4]);
	ret_sts = eeprom_wr_order_area(((d_in_com_inf.rx_buf[OFS_DFRONT + 3])|((d_in_com_inf.rx_buf[OFS_DFRONT + 4]<<8)&0xFF00)),	
								   d_in_com_inf.rx_buf[OFS_DFRONT + 2],
								  (uchar *)&d_in_com_inf.rx_buf[OFS_DFRONT + 5]);
//@[B040]2015-02-26 変更(三並) end

	///【戻り値が エラーなし以外】
	if (ret_sts != COM_NO_ERROR)
	{
		//// 異常終了
		//// リプライ送信番号をNACKに設定(個別スルーテスト用コマンド))
		in_com_sts_pnl.rep_no = REP_MON_NACK_TEST;
		////戻り値(FRAM異常)を返す
		////return ( ret_sts )
		return ( ret_sts );
	}

	//// リプライ送信番号をACKに設定(個別スルーテスト用コマンド))
	in_com_sts_pnl.rep_no = REP_MON_ACK_TEST;
	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )
	return ( COM_NO_ERROR );
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: FRAMデータ書込み要求コマンド解析処理						
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.19.1										
  機能 			: FRAMデータ書込み要求コマンドの解析を行う。				
  呼出し		: uchar	in_com_odrf_ana_cmd_test_eep_wr_ana(void)			
  引数			: なし														
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_ERR_DATA :データ異常							
  備考			: なし														
 ****************************************************************************/
//@[B040]2015-02-26 変更(三並) start
//@uchar in_com_odrf_ana_cmd_test_eep_wr_ana(void)
uchar in_com_odrf_ana_cmd_test_eep_wr_ana_ex(void)
//@[B040]2015-02-26 変更(三並) end
{
	uchar		ret_sts;				///ローカルデータ： 戻り値（ステータス情報）
	uchar		rw_num;					///ローカルデータ： 書込みバイト数
	uchar		wr_adr;					///ローカルデータ： 書込み先頭アドレス
//@[B040]2015-02-26 追加(三並) start
	uchar		wr_ps;					///ローカルデータ： 書込み先頭アドレス
//@[B040]2015-02-26 追加(三並) end

	/// 戻り値にデータ異常をセット
	ret_sts = COM_ERR_DATA;

	///書込みバイト数に FRAM書込みバイト数をセット
	rw_num = d_in_com_inf.rx_buf[OFS_DFRONT + 2];
	///書込み先頭アドレスにFRAM書込みアドレスをセット
	wr_adr = d_in_com_inf.rx_buf[OFS_DFRONT + 3];
//@[B040]2015-02-26 追加(三並) start
	///書込み先頭アドレスにFRAM書込みアドレスをセット
	wr_ps = d_in_com_inf.rx_buf[OFS_DFRONT + 4];
//@[B040]2015-02-26 追加(三並) end

	/// バイト数の範囲チェックを行う
	///【書込みバイト数が 1,2,4,8 のいずれか】
	if ((rw_num == 1) || (rw_num == 2) || (rw_num == 4) || (rw_num == 8))
	{
//@[B040]2015-02-26 変更(三並) start
//@		//// 【書込みアドレス＋バイト数が128以下】
//@		if ((wr_adr + rw_num) <= 128)
//@		{
//@			/////【書込みアドレスがバイト数の倍数】
//@			if ((wr_adr % rw_num) == 0)
//@			{
//@				//////戻り値にエラーなしをセット
//@				ret_sts = COM_NO_ERROR;
//@			}
//@		}
		//// 【書込みアドレス＋バイト数が256以下】
		if ((wr_adr + rw_num) <= 256)
		{
			/////【書込みアドレスがバイト数の倍数且つ、書込みページセレクトが7以下の場合】
			if ( ( (wr_adr % rw_num) == 0 ) && ( wr_ps <= 7 ))
			{
				//////戻り値にエラーなしをセット
				ret_sts = COM_NO_ERROR;
			}
		}
//@[B040]2015-02-26 変更(三並) end
	}
	///戻り値(ret_sts)を返す
	///return ( ret_sts )
	return ( ret_sts );
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 属性モニタリプライ受信処理（個別テスト用コマンド）		
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.3.20											
  機能 			: モニタ系電文 属性モニタリプライ受信処理を行う。			
  呼出し		: void	in_com_odrf_ana_cmd_rep_attrmon_test(void)			
  引数			: なし														
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_NON_COMM：未定義コマンド						
  備考			: なし														
 ****************************************************************************/
void in_com_odrf_ana_cmd_rep_attrmon_test(void)
{
	/// 初期通信状態初期化
	d_in_com_inf.control.ini_com = 0;

	/// "Now Test"表示時間設定
	/// 汎用タイマライト<LIB.4>を実行する
	LIB_com_tim_write_1ms(D_TIM_1MS_NOW_TEST,COM_NOW_TEST_DSP);

	/// MDU設定要求リセット(A.2)を実行する
	set_req_reset();

	/// 異常表示用タイマの設定(1分)を行う
	/// 汎用タイマライト<LIB.4>を実行する
	LIB_com_tim_write_1ms(D_TIM_1MS_ERROR_DISP,COM_ERROR_TIME_VALUE);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: リプライフレーム作成										
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.4												
  機能 			: リプライフレームを作成する。								
  呼出し		: void in_com_make_repf(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void in_com_make_repf(void)
{
	/// 【リプライ送信がない場合】
	if ( in_com_sts_pnl.rep_no == REP_NONE )
	{
		////内部通信ステータス(パネルカット)をアイドル状態にする
		in_com_sts_pnl.status = (uchar)SLAVE_IDLE;
		////関数を終了する
		////return
		return;
	}
	///【受信したDAが通報の場合】
	if ( in_com_sts_pnl.da_adr == DA_ALL )
	{
		////内部通信ステータス(パネルカット)をアイドル状態にする
		in_com_sts_pnl.status = (uchar)SLAVE_IDLE;
		////関数を終了する
		////return		
		return;
	}
	/// リプライヘッダの作成(STX～コマンド)
	// リプライヘッダ作成(A.4)を実行する
	make_header();
	///データ部の作成
	///【リプライ送信番号チェック】
	switch ( in_com_sts_pnl.rep_no )
	{
		//// 属性モニタリプライ
		case REP_MON_ATR_01:
		case REP_MON_ATR_b2:
			///// 本体表示（パネルカット内表示）として属性を返すことで通信を成立させる
			///// 内部通信情報(送信バッファ：データ部)に固定ﾃﾞｰﾀを格納
			d_in_com_inf.tx_buf[OFS_DFRONT] = attribute_tbl[DISP_MODE_INSIDE][0];
			///// 内部通信情報(送信バッファ：データ部)に固定ﾃﾞｰﾀを格納
			d_in_com_inf.tx_buf[OFS_DFRONT+1] = attribute_tbl[DISP_MODE_INSIDE][1];
			///// 内部通信情報(送信バッファ：データ部)にF/Wバージョンを格納
			d_in_com_inf.tx_buf[OFS_DFRONT+2] = fw_version;
			
			break;
		//// ポート状態モニタリプライ
		case REP_MON_PORT:
			///// ポート状態データ作成(COM.PNL.1.2.4.1)を実行する
			in_com_make_port_data();
			break;
		//// NACK電文
		case REP_MON_NACK:
		case REP_MON_NACK_TEST:
			///// 内部通信情報(送信バッファ：データ部)にエラー情報を格納
			d_in_com_inf.tx_buf[OFS_DFRONT] = in_com_sts_pnl.result;
			break;
		//// 設定データ(ETR/NV)：設定要求あり
		case REP_SET_ETR_REQ:
			///// 設定要求(ETR設定変更要求有無)を要求有りに設定
			d_set_req.etr_req = ON;
			///// 内部通信情報(送信バッファ：データ部)に設定要求(ETR設定変更要求データ)を格納
			memcpy((uchar *)&d_in_com_inf.tx_buf[OFS_DFRONT], (uchar *)&d_set_req.etr.set_chg[0], DATA_LEN_ETR_REQ);
			break;
		//// 設定データ(MDU)：設定要求あり
		case REP_SET_MDU_REQ:
			///// 内部通信情報(送信バッファ：データ部)に設定要求(MDU設定変更要求データ)を格納
			memcpy(&d_in_com_inf.tx_buf[OFS_DFRONT], &d_set_req.mdu.set_chg[0], DATA_LEN_MDU_REQ );
			//// 電力量セットを変換(8バイト → 6バイト)し、送信バッファに格納
			chg_8byte6byte((llong *)&d_set_req.mdu.mdu2.wh_data,(uchar *)&d_in_com_inf.tx_buf[(OFS_DFRONT + DATA_LEN_MDU_REQ)] );
			///// 無効電力量セットを変換(8バイト → 6バイト)し、送信バッファに格納
			chg_8byte6byte((llong *)&d_set_req.mdu.mdu2.varh_data,(uchar *)&d_in_com_inf.tx_buf[(OFS_DFRONT + DATA_LEN_MDU_REQ + 6)] );
			///// 設定要求(MDU設定変更要求データ1)のデモモード用のビットはクリアする
//@[-80] 2014-10-11 吉井(追加) start
			///// フォーマットを判定する
			/////【フォーマット判定処理(パネルカット)(COM.PNL.4)の戻り値が ON】
			if( check_master_format_pnl() == ON )
			{
				////// 無効電力量セットを変換(8バイト → 6バイト)し、送信バッファに格納
				chg_8byte6byte((llong *)&d_set_req.mdu.mdu2.regwh_data,(uchar *)&d_in_com_inf.tx_buf[(OFS_DFRONT + DATA_LEN_MDU_REQ + 12)] );
			}
//@[-80] 2014-10-11 吉井(追加) end
			///// 後の処理で設定変更に関わる処理を動作させないようにするため
			///// 設定要求(MDU設定変更要求有無)を要求有りに設定
			///// 但し、デモモード用のビットのみが存在していた場合は設定しない
			///// 設定変更要求データ(変更要求データ) を デモモード用ビットクリアマスクでマスク処理
			d_set_req.mdu.set_chg[0] &= SET_MDU1_DEMOBIT_CLRMASK;
			/////【設定変更要求データ(変更要求データ)の配列の値が0以外のものがある場合】
			if ( (d_set_req.mdu.set_chg[0] != 0) ||
			     (d_set_req.mdu.set_chg[1] != 0) ||
			     (d_set_req.mdu.set_chg[2] != 0) )
			{
				//////MDU設定変更要求有無を変更ありにする
				d_set_req.mdu_req = ON;
			}
			break;

		//// FRAMデータ読出し要求リプライ
		case REP_MON_EEP_RD:
			///// 内部通信情報(送信バッファ：データ部)にFRAMデータ読出しデータ(I2C通信情報(受信バッファ))を格納
			memcpy(&d_in_com_inf.tx_buf[OFS_DFRONT], &i2c_ctl_inf.rx_buf[0], req_inf.req_detail.byte);
			break;
		////その他
		default:
			/////無処理
			break;
	}
	/// フッタ部のデータ作成
//@[-80] 2014-10-11 吉井(変更) start
//@	// FRAMデータ読出し要求リプライの送信バイト数は、可変のため設定が異なる。
//@	if (in_com_sts_pnl.rep_no == REP_MON_EEP_RD)
//@	{
//@		// 内部通信情報(制御データ：送信バイト数)の設定
//@		d_in_com_inf.control.tx.bn = req_send_data_tbl[in_com_sts_pnl.rep_no].send_byte + req_inf.req_detail.byte;
//@
//@		// チェックサム作成
//@		d_in_com_inf.tx_buf[d_in_com_inf.control.tx.bn - 2] =
//@			LIB_make_chksum( (uchar *)&d_in_com_inf.tx_buf[OFS_FT],( (OFS_DFRONT - OFS_FT) + req_inf.req_detail.byte ) );	//	チェックサム作成 <Z.4> 
//@	}
//@	else
//@	{
//@		// 内部通信情報(制御データ：送信バイト数)の設定
//@		d_in_com_inf.control.tx.bn = req_send_data_tbl[in_com_sts_pnl.rep_no].send_byte;
//@	
//@		// チェックサム作成
//@		d_in_com_inf.tx_buf[d_in_com_inf.control.tx.bn - 2] =
//@		LIB_make_chksum( (uchar *)&d_in_com_inf.tx_buf[OFS_FT],( (OFS_DFRONT - OFS_FT) + req_send_data_tbl[in_com_sts_pnl.rep_no].len ) );	//	チェックサム作成 <Z.4> 
//@	}
//@
//@	// ETX格納 
//@	d_in_com_inf.tx_buf[d_in_com_inf.control.tx.bn-1] = (uchar)COMU_FOOTER;
	///リプライフッタ作成(A.4)を実行する
	make_footer();
//@[-80] 2014-10-11 吉井(変更) end

	/// 内部通信情報(制御データ：送信カウンタ)リセット
	d_in_com_inf.control.tx.cnt = 0;
	/// 内部通信情報(制御データ：送信完了要求)リセット
	d_in_com_inf.control.tx.req_end = OFF;
	/// 内部通信情報(制御データ：送信ステータス)リセット
	d_in_com_inf.control.tx.sts = TX_IDLE;

	///内部通信ステータス(パネルカット)にリプライフレーム送信をセット
	in_com_sts_pnl.status = (uchar)SLAVE_SEND_REPF;

}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ポート状態データ作成										
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.4.1											
  機能 			: ポート状態のデータを作成する								
  呼出し		: void in_com_make_port_data(void)							
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void in_com_make_port_data(void)
{
	uchar		port_inp_data = 0;		///ローカルデータ：ポートインプットデータ(初期値:0)
	
	/// 指定ポートの読込み
	///【内部通信ポートアドレスチェック】
	switch ( in_com_sts_pnl.port_adr )
	{
		////ポート1
		case PORT_NO_1:
			///// ポートインプットデータにポート1読込み
            port_inp_data = LIB_port_read((uchar *)&P1IN);
			break;
		////ポート2
		case PORT_NO_2:
            ///// ポートインプットデータにポート2読込み
            port_inp_data = LIB_port_read((uchar *)&P2IN);
			break;
		////ポート3
		case PORT_NO_3:
            ///// ポートインプットデータにポート3読込み
            port_inp_data = LIB_port_read((uchar *)&P3IN);
			break;          
        ////ポート4
        case PORT_NO_4:
            ///// ポートインプットデータにポート4読込み
            port_inp_data = LIB_port_read((uchar *)&P4IN);
			break;
		////ポート5
		case PORT_NO_5:
            ///// ポートインプットデータにポート5読込み
            port_inp_data = LIB_port_read((uchar *)&P5IN);
			break;
		////ポート6
		case PORT_NO_6:
			///// ポートインプットデータにポート6読込み
			port_inp_data = LIB_port_read((uchar *)&P6IN);
			break;
		////ポート7
		case PORT_NO_7:
			///// ポートインプットデータにポート7読込み
			port_inp_data = LIB_port_read((uchar *)&P7IN);
			break;
		////ポート8
		case PORT_NO_8:
   			///// ポートインプットデータにポート8読込み
   			port_inp_data = LIB_port_read((uchar *)&P8IN);
			break;
		////その他
		default:
			/////無処理
			break;
	}
	/// 出力ポート及び未使用ポートのマスクし、内部通信情報(送信バッファ：データ部)に格納
	d_in_com_inf.tx_buf[OFS_DFRONT] = (port_inp_data & port_input_tbl[(in_com_sts_pnl.port_adr)-1]);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: リプライフレーム送信										
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.1.2.5												
  機能 			: リプライフレームの送信及び送信完了を監視する。			
  呼出し		: void in_com_tx_repf(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
 ****************************************************************************/
void in_com_tx_repf(void)
{
	istate_t	interrupt_flag;				///ローカルデータ： 割込み状態フラグ
	ushort		tim_read;					///ローカルデータ： タイマリード
	uchar		chk_req_end;				///ローカルデータ： 終了要求チェック
	
	///【内部通信(MDUメイン)がアクティブ】
	if(in_com_sts_mdu.status != SLAVE_IDLE)
	{
		////関数を終了する
		////return		
		return;		
	}
	/// 【送信ステータスチェック】
	switch (d_in_com_inf.control.tx.sts)
	{
		//// アイドル
		case TX_IDLE:	
			///// 送信カウンタの更新(インクリメント)
			d_in_com_inf.control.tx.cnt++;
			///// 送信ステータスの更新(インクリメント)
			d_in_com_inf.control.tx.sts++;
			///// 送信バッファ←送信データ(これで要求フラグはクリアされる)
			UCA3TXBUF = d_in_com_inf.tx_buf[d_in_com_inf.control.tx.cnt-1];	
			///// 送信割込み許可
			UCA3IE |= 0x02;
			///// 送信タイムアウト(125ms)の設定
			///// 汎用タイマライト<LIB.4>を実行する
			LIB_com_tim_write_1ms(D_TIM_1MS_INTER_COM,TIMEOUT_SEND);	
			break;
		//// 送信終了待ち
		default:		 
			///// フラグレジスタ退避(割込み禁止) 
			interrupt_flag = __get_interrupt_state();
			///// 割込み禁止
			__disable_interrupt();
			/////終了要求チェックに完了要求をセット
			chk_req_end = d_in_com_inf.control.tx.req_end;
			/////内部通信情報(完了要求)をOFF
			d_in_com_inf.control.tx.req_end = OFF;
			///// 割込み復活
			__set_interrupt_state(interrupt_flag);

			///// タイマ読込み
			///// 汎用タイマライト<LIB.3>を実行し、タイマリードに格納
			tim_read = LIB_com_tim_read_1ms(D_TIM_1MS_INTER_COM);
			/////【終了要求ﾁｪｯｸがON】
			if (chk_req_end == ON)
			{
				////// 送信処理用データ初期化 
				in_com_sts_pnl.status = SLAVE_IDLE;
				//////【NACK電文以外の場合】
				if ((in_com_sts_pnl.rep_no != REP_MON_NACK) && (in_com_sts_pnl.rep_no != REP_MON_NACK_TEST))
				{
					///////UART3エラーカウンタを初期化する。
					err_cnt.uart = 0;
				}
			}
			/////【タイムアウト】
			else if (tim_read <= 0)
			{
				////// エラー情報(UART3エラービット)をセットする
				err_cnt.uart++;			
				//////	UART3初期化(COM.UART.1)を実行する
				uart3_ini();
				////// 送信処理用データ初期化 
				in_com_sts_pnl.status = SLAVE_IDLE;
			}
			/////【その他】
			else
			{
				//////無処理
			}

			/////【試験モード終了要求ありの場合】
			if (mode.test_end_req == ON)
			{
				////// 10ms待ち
				////// 送信タイムアウト(10ms)の設定
				////// 汎用タイマライト<LIB.4>を実行する
				LIB_com_tim_write_1ms(D_TIM_1MS_INTER_COM,TIMEOUT_RESET);
				//////Loop 1 start
				for(;;)
				{
					/////// 汎用タイマリード<LIB.3>を実行し、タイマリードに格納
					tim_read = LIB_com_tim_read_1ms(D_TIM_1MS_INTER_COM);
					///////【タイマリードが0異常】
					if (tim_read <= 0)
					{
						////////break
						break;
					}
				}
				//////Loop 1 end
				//////Loop 2 start
				for (;;)
				{
					/////// ソフトウェアリセットまではまり込む
				}
				//////Loop 2 end
			}
			/////break
			break;
	}
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 受信処理(パネルカット)									
	ﾓｼﾞｭｰﾙ番号	: COM.PNL.3													
	機能 		: パネルカットの受信処理を行う								
	呼出し		: void rx_func_pnl(uchar ucrx_stat, uchar ucrx_data)		
	引数		: uchar	ucrx_stat(受信ステータス)							
				: uchar	ucrx_data (受信データ)								
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void rx_func_pnl(
uchar ucrx_stat, 			//受信ステータス
uchar ucrx_data				//受信データ
)
{
	///【受信解析中の場合】
	if( d_in_com_inf.control.rx.req_end != OFF )
	{
		////バッファが壊れるので読み捨てする
		////関数を終了する
		////return
		return;
	}

	/// タイムアウト(10ms)の場合は最初から受信を行う
	/// 受信間隔が10ms以上ならヘッダ受信待ちとする 
	///【１秒毎タイマ[内部通信用(割込み用)]がタイムアップ】
	if (com_tim.tim_1ms[D_TIM_1MS_INTER_COM_REV] <= (ushort)TIME_UP)
	{
		//// 受信ステータスをヘッダ待ち(アイドル)に設定
		d_in_com_inf.control.rx.sts = RX_IDLE;
		//// 受信カウンタのリセット
		d_in_com_inf.control.rx.cnt = 0;
	}
	/// 受信間隔タイマ(10ms)の設定
	/// タイマリセット(UART受信バイト間隔監視用)
	///１秒毎タイマ[内部通信用(割込み用)]に受信電文タイムアウトをセット
	com_tim.tim_1ms[D_TIM_1MS_INTER_COM_REV] = TIMEOUT_RX;
	
	/// エラーサムフラグ(対象:UCFE/UCOE/UCPE/UCBRKの何れかがエラーならセットされる)正常状態を判定
	///【受信ステータスが 何かしらのエラー(USCI RX Error Flag) でない】
	if((ucrx_stat & UCRXERR) == OFF )
	{
		////受信ステータスにて処理を振り分ける
		////【受信ステータスチェック】
		switch ( d_in_com_inf.control.rx.sts )
		{
			///// ヘッダ待ちの場合
			case RX_IDLE:
				////// ヘッダ受信待ち処理(COM.LIB.3)を実行する
				head_rcv(ucrx_data, &d_in_com_inf);
				break;
			///// フォーマット待ちの場合
			case RX_FT:
				////// フォーマット受信処理(COM.LIB.4)を実行する
				format_rcv(ucrx_data, &d_in_com_inf);
				break;
			///// その他
			default:
				////// 電文受信処理(COM.LIB.5)を実行する
				command_rcv(ucrx_data, &d_in_com_inf, &com_tim.tim_1ms[D_TIM_1MS_ETR_COM_99], &stop_tx_flag_pnl);
				break;
		}
		////【事故通報受信フラグがON】
		if (d_in_com_inf.control.emg_inf == ON )
		{
			/////【内部通信情報(バッファ切替え) が 配列番号0の場合】
			if(d_in_com_inf.control.page == DATA_TBL_0)
			{
				////// 事故通報フレーム受信処理(COM.LIB.8)を実行する
				emg_frame_rcv2(ucrx_data, &d_in_com_inf);
			}
		}
	}
	///【その他】
	else
	{		
		//// 再度ヘッダからの受信とする
		////受信ステータスをｱｲﾄﾞﾙに
		d_in_com_inf.control.rx.sts = RX_IDLE;
		////受信カウントを0クリア
		d_in_com_inf.control.rx.cnt = 0;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: イニシャル処理(パネルカット)								
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.2													
  機能 			: データのイニシャル処理を行う								
  呼出し		: void ini_in_com_pnl(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
****************************************************************************/
void ini_in_com_pnl(void)
{
	/// モジュール間共通データ初期化
	memset(&in_com_sts_pnl, 0x00, sizeof(IN_COM_STS));
	///	送信停止フラグ
	stop_tx_flag_pnl = OFF;
//@[-80] 2014-10-09 追加(吉井) start
	/// フォーマット情報を初期化
	memset(fmtinfo, OFF, sizeof(uchar) * SLV_CMD_NUM);
//@[-80] 2014-10-09 追加(吉井) end

	/// モード情報
	/// 有効モード情報 に 運転モードをセット
	mode.active_mode = MODE_UNTEN;
	/// 試験モード終了要求をOFFにする
	mode.test_end_req = OFF;

//@[C102] 2015-05-15 追加(香川) start
	isVersionError = OFF;							/// バージョンエラー
//@[C102] 2015-05-15 追加(香川) end
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 設定要求リセット処理										
	ﾓｼﾞｭｰﾙ番号	: A.1														
	機能 		: 設定要求リセット処理を行う								
	呼出		: void	set_req_reset(void)									
	引数		: なし														
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void	set_req_reset(void)
{
	///【MDU設定変更要求有無が変更あり】
	if(d_set_req.mdu_req == ON)
	{
		//// 設定要求(MDU設定変更要求データ(変更要求データ[1]))を０に設定
		d_set_req.mdu.set_chg[1] = 0;
		////【変更要求データ[0]と変更要求データ[2]の値が両方とも0の場合】
		if ( (d_set_req.mdu.set_chg[0] == 0) && (d_set_req.mdu.set_chg[2] == 0) )
		{
			///// 設定要求(設定変更データ(MDU設定変更要求有無))を要求なしに設定
			d_set_req.mdu_req = OFF;
		}
	}
}

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 警報データ設定処理										
	ﾓｼﾞｭｰﾙ番号	: A.2														
	機能 		: 警報データ設定処理を行う									
	呼出		: void	set_alrm_data(uchar offs)							
	引数		: データオフセット											
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void	set_alrm_data(
uchar offs					//データオフセット
)
{
	/// 警報情報データに受信データをコピーする
	/// 受信電文データセット(Z.5)を実行する
	LIB_rx_data_set(rep_alm_type_set_tbl, &d_in_com_inf.rx_buf[offs] );
	
	/// 警報情報データ(ﾃﾞｰﾀ1)と表示制御データ(前回警報情報データ)ANDをとり解除された警報ビットをクリアする
	dispcnt.al_disp_data.alarm1 &= d_alarm_inf.alarm1;
	/// 警報情報データ(ﾃﾞｰﾀ3)と表示制御データ(前回警報情報データ)ANDをとり解除された警報ビットをクリアする
	dispcnt.al_disp_data.alarm3 &= d_alarm_inf.alarm3;

}
/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: リプライヘッダ作成										
	ﾓｼﾞｭｰﾙ番号	: A.3														
	機能 		: ヘッダ作成処理を行う										
	呼出		: void	make_header(void)									
	引数		: なし														
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void	make_header(void)
{
	/// STX
	/// 内部通信情報送信バッファ[0]～[2]にヘッダ値をセット
	d_in_com_inf.tx_buf[OFS_HEAD1]  = (uchar)COMU_HEAD;
	d_in_com_inf.tx_buf[OFS_HEAD2]  = (uchar)COMU_HEAD;
	d_in_com_inf.tx_buf[OFS_HEAD3]  = (uchar)COMU_HEAD;
	/// FTを設定する
	/// 注）FT異常でNAK電文作成時問題　　通常固定ででＯＫ
	/// 内部通信情報送信バッファ[3]にFT(通常フォーマット)をセット
	d_in_com_inf.tx_buf[OFS_FT]     = COMU_FT_NORMAL;
	
	/// SA,DAを設定する
	/// SA(受信したDA→SAにて格納) 
	d_in_com_inf.tx_buf[OFS_SA]     = in_com_sts_pnl.da_adr;
	/// DA(受信したSA→DAにて格納)
	d_in_com_inf.tx_buf[OFS_DA]     = in_com_sts_pnl.sa_adr;

	/// FRAMデータ読出し要求リプライの送信バイト数は、可変のため設定が異なる。
	///【リプライ送信番号が FRAMデータ読出し要求リプライの場合】
	if (in_com_sts_pnl.rep_no == REP_MON_EEP_RD)
	{
		//// データ長設定
		d_in_com_inf.tx_buf[OFS_DLEN]   = req_inf.req_detail.byte;
	}
	///【その他】
	else
	{
//@[-80] 2014-10-11 吉井(変更) start
//@		// データ長設定
//@		d_in_com_inf.tx_buf[OFS_DLEN]   = req_send_data_tbl[in_com_sts_pnl.rep_no].len;	// データ長設定
		//// フォーマットを判定する
		////【フォーマット判定処理(パネルカット)(COM.PNL.4)の戻り値がOFF】
		if( check_master_format_pnl() == OFF )
		{
			///// フォーマット(旧)時は、データ長(旧)を設定する
			d_in_com_inf.tx_buf[OFS_DLEN]   = req_send_data_tbl[in_com_sts_pnl.rep_no].len;
		}
		////【その他】
		else
		{
			///// フォーマット(新)時は、データ長(新)を設定する
			d_in_com_inf.tx_buf[OFS_DLEN]   = req_send_data_tbl[in_com_sts_pnl.rep_no].len_new;
		}
//@[-80] 2014-10-11 吉井(変更) end
	}

	//// コマンド設定
	d_in_com_inf.tx_buf[OFS_CMD]    = req_send_data_tbl[in_com_sts_pnl.rep_no].cmd;	
}

//@[-80] 2014-10-11 吉井(追加) start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: リプライフッタ作成										
  ﾓｼﾞｭｰﾙ番号	: A.4														
  機能 			: フッタ作成処理を行う										
  呼出			: void	make_footer(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
****************************************************************************/
void	make_footer(void)
{
	uchar send_byte;				///ローカルデータ：送信バイト
	uchar len;						///ローカルデータ：データ長

	/// FRAMデータ読出し要求リプライの送信バイト数は、可変のため設定が異なる。
	///【リプライ送信番号が FRAMデータ読出し要求リプライの場合
	if (in_com_sts_pnl.rep_no == REP_MON_EEP_RD)
	{
		//// 内部通信情報(制御データ：送信バイト数)の設定
		send_byte = req_send_data_tbl[in_com_sts_pnl.rep_no].send_byte + req_inf.req_detail.byte;
		//// データ長にリクエスト詳細(バイト数)をセット
		len = req_inf.req_detail.byte;
	}
	///【その他】
	else
	{
		//// フォーマットを判定する
		////【フォーマット判定処理(パネルカット)(COM.PNL.4)の戻り値がOFF】
		if( check_master_format_pnl() == OFF )
		{
			///// フォーマット(旧)時は、データ長(旧)バイト数(旧)を設定する
			send_byte =	req_send_data_tbl[in_com_sts_pnl.rep_no].send_byte;
			len =		req_send_data_tbl[in_com_sts_pnl.rep_no].len;
		}
		else
		{
			///// フォーマット(新)時は、データ長(新)バイト数(新)を設定する
			send_byte =	req_send_data_tbl[in_com_sts_pnl.rep_no].send_byte_new;
			len =		req_send_data_tbl[in_com_sts_pnl.rep_no].len_new;
		}
	}

	/// フッタ部のデータ作成
	/// 内部通信情報(制御データ：送信バイト数)の設定
	d_in_com_inf.control.tx.bn = send_byte;

	///	チェックサム作成 (Z.4)を実行する 
	d_in_com_inf.tx_buf[d_in_com_inf.control.tx.bn - 2] =
	LIB_make_chksum( (uchar *)&d_in_com_inf.tx_buf[OFS_FT],( (OFS_DFRONT - OFS_FT) + len ) );

	/// ETX格納 
	d_in_com_inf.tx_buf[d_in_com_inf.control.tx.bn-1] = (uchar)COMU_FOOTER;
}
//@[-80] 2014-10-11 吉井(追加) end

/****************************************************************************
	ﾓｼﾞｭｰﾙ名	: 異常表示タイマ設定処理									
	ﾓｼﾞｭｰﾙ番号	: A.5														
	機能 		: 異常表示用タイマ設定処理を行う							
	呼出		: void	set_error_timer(void)								
	引数		: なし														
	戻り値		: なし														
	備考		: なし														
****************************************************************************/
void	set_error_timer(void)
{
//@[-80] 2014-10-30 削除(荒木) start
//@	istate_t	interrupt_flag;				// 割込み状態フラグ
//@[-80] 2014-10-30 削除(荒木) end
	uchar		ini_com;				///ローカルデータ：内部通信情報

//@[-80] 2014-10-30 変更(荒木) start
//@ 割込み対象データではなく、排他制御不要のため削除
//@	interrupt_flag = __get_interrupt_state();
//@	__disable_interrupt();						// 割込み禁止
//@	ini_com = d_in_com_inf.control.ini_com;
//@	__set_interrupt_state(interrupt_flag);		// 割込み復活
	///内部通信情報に(制御データ：初期通信状態)をセット
	ini_com = d_in_com_inf.control.ini_com;
//@[-80] 2014-10-30 変更(荒木) end

	///【初期通信状態が完了している場合】
	if ((ini_com & d_in_com_inf.control.ini_com_data) == d_in_com_inf.control.ini_com_data)
	{
		//// 異常表示用タイマの設定(1分)を行う
		//// 汎用タイマライト<LIB.4>を実行する
		LIB_com_tim_write_1ms(D_TIM_1MS_ERROR_DISP, COM_ERROR_TIME_VALUE);	
	}

}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: FRAM指定領域書込み処理									
  ﾓｼﾞｭｰﾙ番号	: A.8														
  機能 			: 	指定データをFRAMの指定領域に書込む。					
  呼出し		: 	uchar	eeprom_wr_order_area(							
 				:		 			ushort adr, uchar byte, uchar *pdata)	
  引数			: 	FRAM書込みアドレス（開始アドレス）						
  				:	FRAM書込みバイト数										
  				:	FRAM書込みデータ										
  戻り値		: ステータス												
 				:		= COM_NO_ERROR：エラーなし							
 				:		= COM_ERR_EEP ：FRAM異常							
  備考			:	書込みバイト数は32まで。								
 ****************************************************************************/
uchar	eeprom_wr_order_area(
//@[B040]2015-02-26 追加(三並) start
//@uchar adr, 						//FRAM書込みアドレス（開始アドレス）
ushort adr, 						//FRAM書込みアドレス（開始アドレス）
//@[B040]2015-02-26 追加(三並) end
uchar byte, 					//FRAM書込みバイト数
uchar *pdata					//FRAM書込みデータ
)
{
	char		i2c_ret;							///ローカルデータ： I2C通信プログラムの戻り値

	/// FRAM書込み要求設定
	/// FRAM書込みアドレスセット
	req_inf.req_detail.adr = adr;
	/// FRAM書込みバイト数セット
	req_inf.req_detail.byte = byte;
	// 書込みデータセット
	memcpy((uchar *)req_inf.req_detail.data, pdata, req_inf.req_detail.byte);
	/// FRAM読書き項目セット（指定領域）
	req_inf.req_detail.eeprom_rw = EEP_ORDER_AREA;
	/// FRAM書込み要求セット
	req_inf.request.eeprom_write = ON;

//@[-90] 2014-10-24 変更(吉川) start
//@	i2c_ret = i2c_com(ON);							/// I2Cプログラムメイン処理の実行 <B.1>
	/// I2Cプログラムメイン処理(B.1)を実行し、戻り値に格納
	i2c_ret = i2c_com();
//@[-90] 2014-10-24 変更(吉川) end

	///【戻り値が完了以外】
	if (i2c_ret != RET_COMPLETE)
	{
		//// 戻り値(FRAM異常)で返す
		////return ( COM_ERR_EEP )
		return ( COM_ERR_EEP );
	}
	/// 戻り値(エラーなし)で返す
	///return ( COM_NO_ERROR )
	return ( COM_NO_ERROR );
}

//@[-80] 2014-10-11 吉井(追加) start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: フォーマット更新処理										
  ﾓｼﾞｭｰﾙ番号	: 1.1.2.2.1.2.1												
  機能 			: 通信シーケンス状態を参照し、フォーマット情報の更新を行う	
  呼出			: void	update_format_info(uchar cmdpos,uchar info)			
  引数			: uchar cmdpos：コマンド番号								
  				: uchar info：フォーマット情報(ON:新、OFF:旧)				
  戻り値		: なし														
  備考			: なし														
****************************************************************************/
void	update_format_info(uchar cmdpos, uchar info)
{
	///【通信状態がイニシャル交信の場合】
	if ((d_in_com_inf.control.ini_com & d_in_com_inf.control.ini_com_data) != d_in_com_inf.control.ini_com_data)
	{
		////対応コマンドのフォーマット情報を更新
		fmtinfo[cmdpos] = info;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: フォーマット判定処理(パネルカット)						
  ﾓｼﾞｭｰﾙ番号	: COM.PNL.4													
  機能 			: フォーマット情報を参照し、フォーマット判定を行う			
  呼出			: uchar	check_master_format_pnl(void)						
  引数			: なし														
  戻り値		: OFF(旧フォーマット)、ON(新フォーマット)					
  備考			: なし														
****************************************************************************/
uchar	check_master_format_pnl(void)
{
//@	///初期通信状態が完了している場合のみ、新旧判定を行う
//@	if ((d_in_com_inf.control.ini_com & d_in_com_inf.control.ini_com_data) == d_in_com_inf.control.ini_com_data)
//@	{
	///【計測データ(MDU現在値)通報(41h)と計測データ(MDU最大値)通報(42h)が新フォーマットの場合】
	if( (fmtinfo[SLV_CMD_MONI_MDU_VAL] == ON) && (fmtinfo[SLV_CMD_MONI_MDU_MAX] == ON) )
	{
		////戻り値←ON
		////return(ON)
		return ON;
	}
//@	}

	///上記以外
	///戻り値←OFF
	///return(OFF)
	return OFF;
}
//@[-80] 2014-10-11 吉井(追加) end
