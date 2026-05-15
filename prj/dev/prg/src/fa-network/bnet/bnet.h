/****************************************************************/
/*																*/
/*	機種名		：電子式遮断器用MDU「計測表示ユニット」部		*/
/*				：												*/
/*	ファイル名	：bnet.h										*/
/*	処理名		：Ｂ／ＮＥＴ伝送プログラム ヘッダファイル		*/
/*																*/
/*	作成日		：2013-11-11 石坂								*/
/*																*/
/*	改定[B]		：2015-02-09	壬生	 						*/
/*	改定[G]		：2017-01-13	三並	 						*/
/*	改定[K]		：2018-06-26	三並	 						*/
/*																*/
/****************************************************************/

/********************************************************************/
/*	＜改定履歴＞													*/
/*	[-]：シス仕(LND-B1016)対応										*/
/*	[-01] CPU変更に伴う修正											*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[B]：シス仕(LND-B1016-B)対応									*/
/*	[B001]：外部通信（B/NET、CC-Link）へ電力量(回生), 相順の追加	*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[G]：シス仕(LND-B1016-F)対応									*/
/*	[G001]：外部通信（B/NET、CC-Link）								*/
/*		用途別種別：MDUにて極数が４極時は、遮断器種別がNF以外の		*/
/*		場合も、N相関連計測値を外部通信のチャンネル対象とする。		*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[K]：シス仕(LND-B1016-J)対応、外仕(LND-E1017-K)対応				*/
/*	[K033]：B/NET 伝送の16 ビットセット/リセットをメーカー判別コード*/
/*			に応じた16 ビットセット/リセットの項目に変更する。		*/
/*	[K034]：B/NET 伝送の負荷電流の桁数をメーカー判別コードに応じた	*/
/*			桁数に変更する。										*/
/*	[K035]：B/NET 伝送の線間電圧の桁数をメーカー判別コードに応じた	*/
/*			桁数に変更する。										*/
/*	[K037]：B/NET 伝送のバイトモニタのリプライをメーカー判別コード	*/
/*			に応じたバイトモニタのリプライに変更する。				*/
/*																	*/
/********************************************************************/

#ifndef		BNET_H
#define		BNET_H									//B/NET伝送プログラムヘッダ

#include	"../../typedef.h"
#include	"../../extern.h"
//@[B001] 2015-02-09 壬生(追加) start
#include	"../../comm/in_com.h"
//@[B001] 2015-02-09 壬生(追加) end

//	タイマ値 
#define		BNET_HANDSHAKE_TIME			(1000 + 1)	// ハンドシェーク終了待ち時間(1s)
#define		BNET_STATUS_TIME			(500 + 1)	// ステータス受信待ち時間(500ms)
#define		BNET_REPLY_WAIT				(500 + 1)	// リプライ受信待ち時間(500ms)
#define		BNET_SA_WAIT				(1000 + 1)	// 自己アドレス受信待ち時間(1s)
#define		BNET_TX_WAIT				(500 + 1)	// 自己アドレス受信後､送信待ち(500ms)

//@[-01]2014-09-22 削除(吉井) start
//@ソフトウェアタイマライブラリを使用するため削除。
//@	ウェイト用マクロ(ソフトウェアタイマ) 
//@#define	WAIT_500					(455)		// 500us待ち用(727*0.625(切上げ))
//@#define	WAIT_200					(182)		// 200us待ち用(291*0.625(切上げ))
//@#define	WAIT_20						(19)		// 20us待ち用(30*0.625(切上げ))
//@#define	WAIT_10						(10)		// 10us待ち用(15*0.625(切上げ))
//@[-01]2014-09-22 削除(吉井) end

#define		RCVACK						0x06		// RCVACK
#define		RCVNAK						0x15		// RCVNAK

// B/NET割込み優先レベル
#define		BNET_INT_LEVEL				0x03		// 優先レベル3


enum {												// 送信異常
	HAND_TIMEOUT = 0,								// ハンドシェークタイムアウト
	STATUS_TIMEOUT,									// ステータス受信タイムアウト
	STATUS_ERROR									// エラーステータス受信
};

#define		BITMSK						(0xfff7)	// 16ビットセットリセットマスク値		
#define		LED_ON_T					(1000+1)	// B/NETエラーLED制御時間設定			
#define		TIME_BACK_T					(2000+1)	// 年月日のバックアップ時間セット		
#define		ADR_DATA_MAX				(4)			// アドレスデータの最大値				
#define		INDEX_NON					(-1)		// 指数無し								

#define		GP_I_DEMAND					(0x02)		// 電流デマンドグループ		
#define		GP_POWER_DEMAND				(0x08)		// 電力デマンドグループ		

#define		MTYPE						(0x11)		// AE-SW用機種情報			

//	通常処理データ（リプライ有無）
enum {								//	処理状態
	PROC_IDLE	= 0,				// アイドル					

	PROC_HWERR_TX_RTRY,				// H/Wエラー時の送信リトライ 

	PROC_BNET_SET,					// B/NET送信フレーム格納	
	PROC_BNET_TX,					// B/NET送信終了待ち		
	PROC_NOP						// 無処理					
};


enum {								// フレーム種別
	FRAME_MON	= 0,				// モニタフレーム		
	FRAME_SET						// 設定フレーム			
};


enum {								// 相線サポート状態
	PW_OK	= 0,					// 相線関係なしでチャンネルサポート		
	PW_NG							// 3P3Wは未サポートチャンネル			
};


enum {								// VTサポート状態
	VT_OK	= 0,					// VT有無関係なしでチャンネルサポート	
	VT_NG							// VT無しは未サポートチャンネル			
};


enum {								// 漏電モジュールサポート状態
	E1E2_OK	= 0,					// 漏電モジュール有無関係なしでチャンネルサポート	
	E1E2_NG							// 漏電モジュール無しは未サポートチャンネル			
};

enum {								// チャンネルモニタ対象チャンネル数
	ENM_MON_ALL_RATCH1 = 0,			//0
	ENM_MON_ALL_RATCH2,				//1
	ENM_MON_ALL_RATCH3,				//2
	ENM_MON_ALL_RATCH4,				//3
	ENM_MON_ALL_RATCH_MAX			//4
};


enum {								//年月日時分秒 
	ENM_TIME_YEAR = 0,				//0
	ENM_TIME_MON,					//1
	ENM_TIME_DAY,					//2
	ENM_TIME_HOR,					//3
	ENM_TIME_MIN,					//4
	ENM_TIME_SEC,					//5
	ENM_TIME_MAX					//6
};

//@[B001] 2015-02-17 壬生(追加) start
enum {								// コマンドバージョン
	COM_VER1	= 1,				// Ver1
	COM_VER2						// Ver2
};
//@[B001] 2015-02-17 壬生(追加) end

#define		DEF_MON_ALL_RATCH_DEF1		((uchar)0x01)	// チャンネルモニタ対象チャンネルデフォルト値1
#define		DEF_MON_ALL_RATCH_DEF2		((uchar)0x02)	// チャンネルモニタ対象チャンネルデフォルト値2 
#define		DEF_MON_ALL_RATCH_DEF3		((uchar)0x03)	// チャンネルモニタ対象チャンネルデフォルト値3 
#define		DEF_MON_ALL_RATCH_DEF4		((uchar)0x11)	// チャンネルモニタ対象チャンネルデフォルト値4 


enum {					// エラー情報 
	ENUM_NOERR = 0,		//0
	ERROR_OCR,			//1
	ENUM_ERROR_HW		//2
};


enum {					// 機種 
	ENUM_NONMDU = 0,	//0
	ENUM_MDU			//2
};


enum {					// ASIC状態(状態)
	ASIC_RESET = 0,		// リセット中
	ASIC_START_WAIT,	// 起動待ち
	ASIC_START			// 起動
};


enum {					// 送信バッファ(送信状態)
	COM_STAT_IDLE = 0,	// アイドル
	COM_STAT_REPLY,		// 要求あり(リプライあり)
	COM_STAT_NO_REPLY,	// 要求あり(リプライなし)
	COM_STAT_ON,		// 通信中
	COM_STAT_END		// 通信終了
};

// B/NETフレーム関連 ---------------------------------------------- 
// B/NET電文のコマンド 
#define		BNET_CMD_ADR_SET			((uchar)0x00)	// 通報先アドレス設定 
#define		BNET_CMD_ADR_CLR			((uchar)0x01)	// 通報先アドレス取消 
#define		BNET_CMD_ADR_MON			((uchar)0x04)	// 通報先アドレスモニタ 
#define		BNET_CMD_REP_DBL_ERR		((uchar)0x05)	// アドレス二重定義通報 
#define		BNET_CMD_MON_ATTR			((uchar)0x08)	// 属性モニタ 
#define		BNET_CMD_MON_BYTE			((uchar)0x09)	// バイトモニタ 
#define		BNET_CMD_SA_TX				((uchar)0x1e)	// 自己アドレス転送 

#define		BNET_CMD_MON_16BIT			((uchar)0x83)	// 16ビットモニタ 
#define		BNET_CMD_SET_MSK_16BIT_0_1	((uchar)0x91)	// 16ビット0→1変化通報マスク 
#define		BNET_CMD_SET_MSK_16BIT_1_0	((uchar)0x92)	// 16ビット1→0変化通報マスク 
#define		BNET_CMD_SET_CHG_16BIT_0_1	((uchar)0x98)	// 16ビット0→1変化通報 
#define		BNET_CMD_SET_CHG_16BIT_1_0	((uchar)0x99)	// 16ビット1→0変化通報 
#define		BNET_CMD_CTL_16BIT_SET_RST	((uchar)0x9e)	// 16ビットセット/リセット 

#define		BNET_CMD_CTL_AI				((uchar)0xc0)	// アナログ出力 
#define		BNET_CMD_MON_AI				((uchar)0xc1)	// アナログモニタ 
#define		BNET_CMD_SET_UPDATA			((uchar)0xc2)	// 上限値設定 
#define		BNET_CMD_SET_DWDATA			((uchar)0xc3)	// 下限値設定 
#define		BNET_CMD_MON_UPDATA			((uchar)0xc4)	// 上限値モニタ 
#define		BNET_CMD_MON_DWDATA			((uchar)0xc5)	// 下限値モニタ 
#define		BNET_CMD_MSK_UPDATA			((uchar)0xc6)	// 上限値通報マスク 
#define		BNET_CMD_OVR_UPDATA			((uchar)0xc7)	// 上限値オーバー通報 
#define		BNET_CMD_RES_UPDATA			((uchar)0xc8)	// 上限値復帰通報 
#define		BNET_CMD_MSK_DWDATA			((uchar)0xc9)	// 下限値通報マスク 
#define		BNET_CMD_OVR_DWDATA			((uchar)0xca)	// 下限値オーバー通報 
#define		BNET_CMD_RES_DWDATA			((uchar)0xcb)	// 下限値復帰通報 
#define		BNET_CMD_MON_ALLCHAN		((uchar)0xcc)	// 全チャンネルモニタ 
#define		BNET_CMD_MON_ALL_OPT		((uchar)0xcd)	// 任意一括モニタ 

#define		BNET_CMD_CTL_LATCH			((uchar)0xe1)	// カウンタ指定ラッチ 
#define		BNET_CMD_CTL_LAT_CLR		((uchar)0xe3)	// カウンタ指定ラッチ&クリア 
#define		BNET_CMD_MON_CNT			((uchar)0xe4)	// カウンタモニタ 
#define		BNET_CMD_MON_LAT			((uchar)0xe5)	// ラッチデータモニタ 
#define		BNET_CMD_CTL_CNT			((uchar)0xe6)	// カウンタセット 

#define		BNET_TBL_END				((uchar)0xff)	// コマンドエラー(該当なし) 

// B/NET電文のエラーコード 
#define		REPLY_ERR_NON_SUPPORT		((uchar)0x01)	// 未定義コマンドである 
												// コマンドに対してデータ長が一致しない 
#define		REPLY_ERR_NON_AREA_REP_ADR	((uchar)0x02)	// 通報先アドレスの設定エリアがない 
#define		REPLY_ERR_APPOINT_REP_ADR	((uchar)0x03)	// 取消しを指定された通報先アドレスが設定されていない 
#define		REPLY_ERR_NON_REP_ADR		((uchar)0x04)	// 通報先アドレスが設定されていない 
#define		REPLY_ERR_EXP_BUF_OVERFLOW	((uchar)0x06)	// 受信バッファフル 
#define		REPLY_ERR_MODULE_ID_NO_SET	((uchar)0x10)	// モジュールID未設定 
#define		REPLY_ERR_MODULE_ID			((uchar)0x11)	// モジュールID異常 
#define		REPLY_ERR_INITIAL			((uchar)0x1e)	// イニシャル処理中 
#define		REPLY_ERR_FIRST_CMD			((uchar)0x1f)	// B/NET機器が電源立上げ後および停電復帰後に最初に受信した一斉同報以外のコマンドである 
#define		REPLY_ERR_TRIP_ONOFF		((uchar)0x20)	// トリップ/断線デバイスに対してON/OFF要求がきた 
#define		REPLY_ERR_SHORT_ONOFF		((uchar)0x21)	// ショート/未使用デバイスに対してON/OFF要求がきた 
#define		REPLY_ERR_BITNO_OUTSIDE		((uchar)0x80)	// ビット番号が指定範囲を超えている 
#define		REPLY_ERR_INPUT_OUTPUT		((uchar)0x81)	// 入力ポートにアサインされていないポートに対して入力コマンドがきた 
														// 出力ポートにアサインされていないポートに対して出力コマンドがきた 
														// 入力ポートにアサインされていないポートに対して変化通報マスクがきた 
#define		REPLY_ERR_HW				((uchar)0xc0)	// ハードウェア異常 
#define		REPLY_ERR_CHNO				((uchar)0xc1)	// グループ番号、チャンネル番号が指定範囲を超えている 
#define		REPLY_ERR_SET				((uchar)0xc2)	// 設定値がが指定範囲を超えている 
#define		REPLY_ERR_UNREGISTERED		((uchar)0xc3)	// 管理点が登録されていない、データ未登録 
#define		REPLY_ERR_UP_LOW_NON_SET	((uchar)0xd0)	// 上限値/下限値が設定されていない 
#define		REPLY_ERR_UP_LOW_CROSS		((uchar)0xd1)	// 上限値＜下限値である 
#define		REPLY_ERR_HYSTERISIS		((uchar)0xd2)	// 上限値-上限値ヒステリシス値＜下限値＋下限値ヒステリシス値である 
#define		REPLY_ERR_UN_MEASURE		((uchar)0xe0)	// 未接続、未計測エラー 
#define		REPLY_ERR_OVER_RANGE		((uchar)0xe1)	// オーバレンジ、オーバフロー 
#define		REPLY_ERR_BURN_OUT			((uchar)0xe2)	// バーンアウト、断線 
#define		REPLY_ERR_TX_UNIT_ERR		((uchar)0xe3)	// 発信部異常 
#define		REPLY_ERR_NO_SET			((uchar)0x43)	// 設定不可	機器マイコンが設定処理不可状態である 
#define		REPLY_ERR_RESET_WAIT		((uchar)0x44)	// 設定後､リセット待ち	機器マイコンが設定処理後、リセット待ち状態 
#define		REPLY_ERR_UNIT				((uchar)0x45)	// ユニット異常	未定義のユニットを受信 
#define		REPLY_ERR_CROSS				((uchar)0xd1)	// 上下限クロス異常 

#define		BNET_CH_WH					((uchar)0x3f)	// 受信側積算電力量 
#define		BNET_CH_VARH_LAG			((uchar)0x44)	// 受信側無効電力量（遅れ） 
#define		BNET_CH_VARH_LEAD			((uchar)0x46)	// 受信側無効電力量（進み） 
#define		BNET_CH_DATE_MONI			((uchar)0xfd)	// 現在日付 
#define		BNET_CH_TIME_MONI			((uchar)0xfe)	// 現在時刻 

// B/NET優先コード(PR) 
#define			BNET_PR_LEV3			((uchar)0x3D)	// 優先レベル3､個別 
#define			BNET_PR_DOUHO			((uchar)0x40)	// 同報プライオリティ(0:個別､1:一斉同報） 

// B/NET制御コード(CC) 
#define			BNET_CC_OK				((uchar)0x21)	// エラーなし､リプライ 
#define			BNET_CC_ERR				((uchar)0x31)	// エラーあり､リプライ 
#define			BNET_CC_ORDER			((uchar)0x25)	// 応答不要､エラーなし､オーダ 
#define			BNET_CC_REPLY			((uchar)0x08)	// 応答要求(0:応答不要､1:応答要求) 

// B/NET電文長コード(BC) 
#define			BNET_BC_2				((uchar)0x02)	// 電文長２ 
#define			BNET_BC_5				((uchar)0x05)	// 電文長５ 
#define			BNET_BC_4				((uchar)0x04)	// 電文長４ 
#define			BNET_BC_10				((uchar)0x0a)	// 電文長１０ 

#define			PRPY_SYU				((uchar)0xe3)	//属性データ(227)
#define			PRPY_DI					((uchar)0x10)	//属性データ(16)
#define			PRPY_DO					((uchar)0x10)	//属性データ(16)

	
#define			BYTE_SYU				((uchar)0xe3)	// バイトモニタ(227)
#define			BYTE_SDRD				((uchar)0x0a)	// バイトモニタ(10)
#define			BYTE_TUH				((uchar)0x05)	// バイトモニタ(5)
//@ [K037] 2018-06-26 追加(三並)start
#define			BYTE_SDRD_TO			((uchar)0x06)	// バイトモニタ(6)トヨタ対応品
#define			BYTE_TUH_TO				((uchar)0x04)	// バイトモニタ(4)トヨタ対応品
//@ [K037] 2018-06-26 追加(三並)end

#define			DATA_ZERO				((uchar)0x00)	// データ０ 
	
// 16ビットセットリセット
#define			DEF_16SET_ARMRST		((ushort)0x0001)		// アラームリセット
#define			DEF_16SET_ACIDNTRST		((ushort)0x0080)		// ACIDNTリセット
#define			DEF_16SET_NONIGDRST		((ushort)0xff5e)		// NONIGDリセット
#define			DEF_16SET_IGDRST		((ushort)0x0020)		// IGDリセット
#define			DEF_16SET_ALLRST		((ushort)0x0002)		// 全記憶消去
#define			DEF_16SET_VARHRST		((ushort)0x0200)		// 無効電力量(積算値)消去
#define			DEF_16SET_WHRST			((ushort)0x4000)		// 電力量(積算値)消去
//@ [K033] 2018-06-26 追加(三並)start
#define			DEF_16SET_VARHRST_TO	((ushort)0x0010)		// 無効電力量(積算値)消去(トヨタ対応品)
#define			DEF_16SET_VARDRST		((ushort)0x0100)		// 無効電力デマンド最大値消去
#define			DEF_16SET_VARDRST_TO	((ushort)0x0008)		// 無効電力デマンド最大値消去(トヨタ対応品)
#define			DEF_16SET_PFRST			((ushort)0x0010)		// 力率最大値消去
#define			DEF_16SET_PFRST_TO		((ushort)0x0040)		// 力率最大値消去(トヨタ対応品)
//@ [K033] 2018-06-26 追加(三並)end



// ラッチ関連のチャンネル 
#define			DEF_CNTRSV_WH			((uchar)63)		// 電力量 
//@[B001] 2015-02-10 壬生(追加) start
#define			DEF_CNTRSV_REGWH		((uchar)67)		// 電力量(回生) 
//@[B001] 2015-02-10 壬生(追加) end
#define			DEF_CNTRSV_VARH			((uchar)111)	// 無効電力量 

#define			DEF_UPDOWN_CH			((uchar)1)		// 上下限値関連のチャンネル 

/********************************************************************/
/*		B/NET電文のフォーマット										*/
/********************************************************************/
enum {											// B/NET電文フォーマット
	PR	=	0,									// PR:優先コード				 0 
	SA,											// SA:自己アドレス				 1 
	DA,											// PR:相手アドレス				 2 
	CC,											// CC:制御コード				 3 
	BC,											// BC:電文長					 4 
	D1,											// D1:リザーブ					 5 
	CMD,										// D2:コマンンド				 6 
	D3,											// D3～Dn:データ				 7 
	D4,											// D4:サブアドレス時のコマンド	 8 
	D5,											// D5:							 9 
	D6,											// D6:							10 
	D7,											// D7:							11 
	D8,											// D8:							12 
	D9,											// D9:							13 
	D10,										// D10:							14 
	D11,										// D11:							15 
	D12,										// D12:							16 
	D13,										// D13:							17 
	D14,										// D14:							18 
	D15,										// D15:							19 
	D16,										// D16:							20 
	FCC,										// FCC							21 
	ENUM_BNET_TRX_BUF_MAX						// 電文長						22 
};

// Ｂ／ＮＥＴ通信関連
#define		BNET_RX_SIZE				8			// B/NET受信バッファのサイズ
#define		BNET_LEN_MAX				22			// B/NETフレーム長の最大値

// B/NETのエラーコード
#define		COM_ERR_NON_ACK				0x0105		// ACKなしエラー
#define		COM_ERR_BUS_BUSY			0x0106		// BUS BUSYエラー
#define		COM_ERR_TX_DAT				0x0107		// 送信データエラー
#define		COM_ERR_TIMEOUT_HAND_SHAKE	0x0108		// 送信データのハンドシェーク時にタイムアウトエラー発生
#define		COM_ERR_TIMEOUT_TXEND		0x0109		// 送信終了タイムアウトエラー
#define		COM_ERR_HW					0x010a		// ハードウェアエラー
#define		COM_ERR_TIMEOUT_REPLY		0x0112		// 規定時間内に応答が返ってこない
#define		COM_ERR_DDEF				0x0119		// アドレス二重定義エラー

// 対応機種 
#define		DEF_NON						(0x0000)	// 対応機種なし
#define		DEF_NOTMDU_NF_3				(0x0001)	// MDU以外 NF  3極 
#define		DEF_NOTMDU_NF_4				(0x0002)	// MDU以外 NF  4極 
#define		DEF_NOTMDU_NV_3				(0x0004)	// MDU以外 NV  3極 
#define		DEF_NOTMDU_NV_4				(0x0008)	// MDU以外 NV  4極 
#define		DEF_NOTMDU_NFZ_3			(0x0010)	// MDU以外 NFZ 3極 
#define		DEF_NOTMDU_NFZ_4			(0x0020)	// MDU以外 NFZ 4極 
#define		DEF_MDU_NF_3				(0x0100)	// MDU NF  3極 
#define		DEF_MDU_NF_4				(0x0200)	// MDU NF  4極 
#define		DEF_MDU_NV_3				(0x0400)	// MDU NV  3極 
#define		DEF_MDU_NV_4				(0x0800)	// MDU NV  4極 
#define		DEF_MDU_NFZ_3				(0x1000)	// MDU NFZ 3極 
#define		DEF_MDU_NFZ_4				(0x2000)	// MDU NFZ 4極 

#define		DEF_NOTMDU					(DEF_NOTMDU_NF_3|DEF_NOTMDU_NF_4|DEF_NOTMDU_NV_3|DEF_NOTMDU_NV_4|DEF_NOTMDU_NFZ_3|DEF_NOTMDU_NFZ_4 )	// MDU以外 
#define		DEF_MDU						(DEF_MDU_NF_3   |DEF_MDU_NF_4   |DEF_MDU_NV_3   |DEF_MDU_NV_4   |DEF_MDU_NFZ_3   |DEF_MDU_NFZ_4    )	// MDU 
#define		DEF_ALL						(DEF_NOTMDU|DEF_MDU)																					// 全て 

#define		DEF_NOTMDU_NF_34			(DEF_NOTMDU_NF_3 |DEF_NOTMDU_NF_4 )		//NF34
#define		DEF_NOTMDU_NV_34			(DEF_NOTMDU_NV_3 |DEF_NOTMDU_NV_4 )		//NV34
#define		DEF_NOTMDU_NFZ_34			(DEF_NOTMDU_NFZ_3|DEF_NOTMDU_NFZ_4)		//NFZ34
#define		DEF_MDU_NF_34				(DEF_MDU_NF_3    |DEF_MDU_NF_4    )		//MDU_NF34
#define		DEF_MDU_NV_34				(DEF_MDU_NV_3    |DEF_MDU_NV_4    )		//MDU_NV34
#define		DEF_MDU_NFZ_34				(DEF_MDU_NFZ_3   |DEF_MDU_NFZ_4   )		//MDU_NFZ34

//=====================================================================================================================================================
//***************
// 通報先アドレス
//***************
#define		DEF_REPORT_ADR1_END			((ushort)0x0001)			//通報先アドレス1
#define		DEF_REPORT_ADR2_END			((ushort)0x0002)			//通報先アドレス2
#define		DEF_REPORT_ADR3_END			((ushort)0x0004)			//通報先アドレス4
#define		DEF_REPORT_ADR4_END			((ushort)0x0008)			//通報先アドレス8
#define		DEF_REPORT_ADR_MAX			(DEF_REPORT_ADR1_END | DEF_REPORT_ADR2_END | DEF_REPORT_ADR3_END | DEF_REPORT_ADR4_END)	//通報先アドレス全て

// アナログモニタコマンド MDU時処理データ 
#define		DEF_ANAMON_MDU_000		((int *)(gbnet_amamon_0data_tbl))						// 000 未使用 △ 

#define		DEF_ANAMON_MDU_001		((int *)(&trip_inf.ifault_calc))						// 001 事故電流
#define		DEF_ANAMON_MDU_002		((int *)(&meter.mdu.i_data[ENM_ASPECT_1]))				// 002 1相電流現在値
#define		DEF_ANAMON_MDU_003		((int *)(&meter.mdu.i_data[ENM_ASPECT_2]))				// 003 2相電流現在値
#define		DEF_ANAMON_MDU_004		((int *)(&meter.mdu.i_data[ENM_ASPECT_3]))				// 004 3相電流現在値
#define		DEF_ANAMON_MDU_005		((int *)(&meter.mdu.i_data[ENM_ASPECT_N]))				// 005 N相電流現在値
#define		DEF_ANAMON_MDU_006		((int *)(&meter.mdu.v_data[ENM_ASPECT_12]))				// 006 1-2相間電圧現在値
#define		DEF_ANAMON_MDU_007		((int *)(&meter.mdu.v_data[ENM_ASPECT_23]))				// 007 2-3相間電圧現在値
#define		DEF_ANAMON_MDU_008		((int *)(&meter.mdu.v_data[ENM_ASPECT_31]))				// 008 3-1相間電圧現在値
#define		DEF_ANAMON_MDU_009		((int *)(-1))											// 009 未使用
#define		DEF_ANAMON_MDU_010		((int *)(-1))											// 010 未使用
#define		DEF_ANAMON_MDU_011		((int *)(&meter.mdu.ig_data))							// 011 漏洩電流現在値
#define		DEF_ANAMON_MDU_012		((int *)(&meter.mdu.igd_data))							// 012 漏洩電流デマンド値
#define		DEF_ANAMON_MDU_013		((int *)(&meter.mdu_max.igd_max.data))					// 013 漏洩電流デマンド最大値
#define		DEF_ANAMON_MDU_014		((int *)(&meter.mdu_max.igd_max.time.year))				// 014 上記発生年
#define		DEF_ANAMON_MDU_015		((int *)(&meter.mdu_max.igd_max.time.day))				// 015 上記発生月日
#define		DEF_ANAMON_MDU_016		((int *)(&meter.mdu_max.igd_max.time.min))				// 016 上記発生時分
#define		DEF_ANAMON_MDU_017		((int *)(&meter.mdu_max.id_max.data))					// 017 電流デマンド最大値
#define		DEF_ANAMON_MDU_018		((int *)(&meter.mdu_max.id_max.time.year))				// 018 上記発生年
#define		DEF_ANAMON_MDU_019		((int *)(&meter.mdu_max.id_max.time.day))				// 019 上記発生月日
#define		DEF_ANAMON_MDU_020		((int *)(&meter.mdu_max.id_max.time.min))				// 020 上記発生時分
#define		DEF_ANAMON_MDU_021		((int *)(&meter.mdu.w_data))							// 021 電力現在値
#define		DEF_ANAMON_MDU_022		((int *)(&meter.mdu.wd_data))							// 022 電力デマンド値
#define		DEF_ANAMON_MDU_023		((int *)(&meter.mdu_max.wd_max.data))					// 023 電力デマンド最大値
#define		DEF_ANAMON_MDU_024		((int *)(&meter.mdu_max.wd_max.time.year))				// 024 上記発生年
#define		DEF_ANAMON_MDU_025		((int *)(&meter.mdu_max.wd_max.time.day))				// 025 上記発生年月
#define		DEF_ANAMON_MDU_026		((int *)(&meter.mdu_max.wd_max.time.min))				// 026 上記発生時分
#define		DEF_ANAMON_MDU_027		((int *)(&meter.mdu.pf_data))							// 027 力率
#define		DEF_ANAMON_MDU_028		((int *)(&set_mon.etr.etr1.btype))						// 028 機種設定値（遮断器種別）
#define		DEF_ANAMON_MDU_029		((int *)(&set_mon.etr.etr1.ict))						// 029 CT定格設定値（CT定格電流）
#define		DEF_ANAMON_MDU_030		((int *)(&set_mon.etr.etr1.pole))						// 030 極数設定値（極数）
#define		DEF_ANAMON_MDU_031		((int *)(&set_mon.etr.etr1.emax_rat))					// 031 感度電流設定値（漏電最大定格感度電流値）
#define		DEF_ANAMON_MDU_032		((int *)(&set_mon.mdu.dm))								// 032 デマンド時限
#define		DEF_ANAMON_MDU_033		((int *)(&set_mon.etr.etr5.ie_pal))						// 033 EPAL設定値（EPAL感度電流）
#define		DEF_ANAMON_MDU_034		((int *)(&gmonitorallch[ENM_MON_ALL_RATCH1]))			// 034 アナログch設定値1
#define		DEF_ANAMON_MDU_035		((int *)(&gmonitorallch[ENM_MON_ALL_RATCH3]))			// 035 アナログch設定値2
#define		DEF_ANAMON_MDU_036		((int *)(&set_mon.mdu.alarm_type))						// 036 警報リセット方式設定値（警報保持方式）
#define		DEF_ANAMON_MDU_037		((int *)(&set_mon.mdu.phase))							// 037 相線式
#define		DEF_ANAMON_MDU_038		((int *)(&set_mon.etr.etr1.iaf))						// 038 本体アンペアフレーム
#define		DEF_ANAMON_MDU_039		((int *)(&set_mon.etr.etr2.ir))							// 039 本体設定定格電流
#define		DEF_ANAMON_MDU_040		((int *)(&set_mon.etr.etr3.ip1))						// 040 PALピックアップ設定値（PAL1ピックアップ電流）
#define		DEF_ANAMON_MDU_041		((int *)(&set_mon.etr.etr1.utype))						// 041 用途別種別
#define		DEF_ANAMON_MDU_042		((int *)(-1))											// 042 未使用
#define		DEF_ANAMON_MDU_043		((int *)(-1))											// 043 未使用
#define		DEF_ANAMON_MDU_044		((int *)(&set_mon.mdu.set_phase))						// 044 相切替設定値(1-3相接続)
#define		DEF_ANAMON_MDU_045		((int *)(&meter.mdu_max.set_phase))						// 045 本体開閉回数
#define		DEF_ANAMON_MDU_046		((int *)(&meter.mdu_max.ctrip))							// 046 本体トリップ回数
//@[B001] 2015-02-10 壬生(追加) start
//@#define		DEF_ANAMON_MDU_047		((int *)(-1))										// 047 未使用
#define		DEF_ANAMON_MDU_047		((int *)(&meter.mdu.ext.val.linec_sts))					// 047 相順
//@[B001] 2015-02-10 壬生(追加) end
#define		DEF_ANAMON_MDU_048		((int *)(-1))											// 048 未使用
#define		DEF_ANAMON_MDU_049		((int *)(-1))											// 049 未使用
#define		DEF_ANAMON_MDU_050		((int *)(-1))											// 050 未使用
#define		DEF_ANAMON_MDU_051		((int *)(-1))											// 051 未使用
#define		DEF_ANAMON_MDU_052		((int *)(&meter.mdu.var_data))							// 052 無効電力現在値
#define		DEF_ANAMON_MDU_053		((int *)(-1))											// 053 未使用
#define		DEF_ANAMON_MDU_054		((int *)(-1))											// 054 未使用
#define		DEF_ANAMON_MDU_055		((int *)(&meter.mdu_max.ph_max.data))					// 055 力率最大値
#define		DEF_ANAMON_MDU_056		((int *)(gbnet_amamon_0data_tbl))						// 056 未使用（力率最小値）△ 
#define		DEF_ANAMON_MDU_057		((int *)(&meter.mdu.i_avr_data))						// 057 電流現在平均値
#define		DEF_ANAMON_MDU_058		((int *)(&meter.mdu.iap_max_data))						// 058 電流現在最大値
#define		DEF_ANAMON_MDU_059		((int *)(&meter.mdu.id_data[ENM_ASPECT_1]))				// 059 1相電流デマンド値
#define		DEF_ANAMON_MDU_060		((int *)(&meter.mdu.id_data[ENM_ASPECT_2]))				// 060 2相電流デマンド値
#define		DEF_ANAMON_MDU_061		((int *)(&meter.mdu.id_data[ENM_ASPECT_3]))				// 061 3相電流デマンド値
#define		DEF_ANAMON_MDU_062		((int *)(&meter.mdu.id_data[ENM_ASPECT_N]))				// 062 N相電流デマンド値
#define		DEF_ANAMON_MDU_063		((int *)(&meter.mdu.iapd_max_data))						// 063 最大相電流デマンド現在値
#define		DEF_ANAMON_MDU_064		((int *)(gbnet_amamon_0data_tbl))						// 064 未使用（電流デマンド最小値）△ 
#define		DEF_ANAMON_MDU_065		((int *)(-1))											// 065 未使用
#define		DEF_ANAMON_MDU_066		((int *)(&meter.mdu_max.vi_max.time.year))				// 066 電圧最大値発生年
#define		DEF_ANAMON_MDU_067		((int *)(&meter.mdu_max.vi_max.time.day))				// 067 電圧最大値発生月日
#define		DEF_ANAMON_MDU_068		((int *)(&meter.mdu_max.vi_max.time.min))				// 068 電圧最大値発生時分
#define		DEF_ANAMON_MDU_069		((int *)(&meter.mdu.freq))								// 069 周波数
#define		DEF_ANAMON_MDU_070		((int *)(-1))											// 070 未使用
#define		DEF_ANAMON_MDU_071		((int *)(-1))											// 071 未使用
#define		DEF_ANAMON_MDU_072		((int *)(gbnet_amamon_0data_tbl))						// 072 未使用 △ 
#define		DEF_ANAMON_MDU_073		((int *)(gbnet_amamon_0data_tbl))						// 073 未使用 △ 
#define		DEF_ANAMON_MDU_074		((int *)(-1))											// 074 未使用
#define		DEF_ANAMON_MDU_075		((int *)(-1))											// 075 未使用
#define		DEF_ANAMON_MDU_076		((int *)(-1))											// 076 未使用
#define		DEF_ANAMON_MDU_077		((int *)(-1))											// 077 未使用
#define		DEF_ANAMON_MDU_078		((int *)(&meter.mdu.vard_data))							// 078 無効電力デマンド値
#define		DEF_ANAMON_MDU_079		((int *)(&meter.mdu_max.vard_max.data))					// 079 無効電力デマンド最大値
#define		DEF_ANAMON_MDU_080		((int *)(&meter.mdu_max.vard_max.time.year))			// 080 上記発生年
#define		DEF_ANAMON_MDU_081		((int *)(&meter.mdu_max.vard_max.time.day))				// 081 上記発生年月
#define		DEF_ANAMON_MDU_082		((int *)(&meter.mdu_max.vard_max.time.min))				// 082 上記発生時分
#define		DEF_ANAMON_MDU_083		((int *)(-1))											// 083 未使用
#define		DEF_ANAMON_MDU_084		((int *)(-1))											// 084 未使用
#define		DEF_ANAMON_MDU_085		((int *)(-1))											// 085 未使用
#define		DEF_ANAMON_MDU_086		((int *)(&meter.mdu.v_data[ENM_ASPECT_1N]))				// 086 1-N相間電圧現在値
#define		DEF_ANAMON_MDU_087		((int *)(&meter.mdu.v_data[ENM_ASPECT_2N]))				// 087 2-N相間電圧現在値
#define		DEF_ANAMON_MDU_088		((int *)(&meter.mdu.v_data[ENM_ASPECT_3N]))				// 088 3-N相間電圧現在値
#define		DEF_ANAMON_MDU_089		((int *)(&meter.mdu.v_avr_data))						// 089 電圧現在平均値
#define		DEF_ANAMON_MDU_090		((int *)(&meter.mdu_max.vi_max.data))					// 090 電圧最大値
#define		DEF_ANAMON_MDU_091		((int *)(-1))											// 091 未使用
#define		DEF_ANAMON_MDU_092		((int *)(-1))											// 092 未使用
#define		DEF_ANAMON_MDU_093		((int *)(-1))											// 093 未使用
#define		DEF_ANAMON_MDU_094		((int *)(gbnet_amamon_0data_tbl))						// 094 未使用（電圧最小値）△ 
#define		DEF_ANAMON_MDU_095		((int *)(-1))											// 095 未使用
#define		DEF_ANAMON_MDU_096		((int *)(-1))											// 096 未使用
#define		DEF_ANAMON_MDU_097		((int *)(-1))											// 097 未使用
#define		DEF_ANAMON_MDU_098		((int *)(-1))											// 098 未使用
#define		DEF_ANAMON_MDU_099		((int *)(-1))											// 099 未使用
#define		DEF_ANAMON_MDU_100		((int *)(&meter.mdu.ih_data[ENM_ASPECT_1][ENM_HMN_09]))	// 100 1相9次高調波電流現在値
#define		DEF_ANAMON_MDU_101		((int *)(&meter.mdu.ih_data[ENM_ASPECT_1][ENM_HMN_11]))	// 101 1相11次高調波電流現在値
#define		DEF_ANAMON_MDU_102		((int *)(&meter.mdu.ih_data[ENM_ASPECT_1][ENM_HMN_13]))	// 102 1相13次高調波電流現在値
#define		DEF_ANAMON_MDU_103		((int *)(&meter.mdu.ih_data[ENM_ASPECT_1][ENM_HMN_15]))	// 103 1相15次高調波電流現在値
#define		DEF_ANAMON_MDU_104		((int *)(&meter.mdu.ih_data[ENM_ASPECT_1][ENM_HMN_17]))	// 104 1相17次高調波電流現在値
#define		DEF_ANAMON_MDU_105		((int *)(&meter.mdu.ih_data[ENM_ASPECT_1][ENM_HMN_19]))	// 105 1相19次高調波電流現在値
#define		DEF_ANAMON_MDU_106		((int *)(&meter.mdu.ih_data[ENM_ASPECT_2][ENM_HMN_09]))	// 106 2相9次高調波電流現在値 
#define		DEF_ANAMON_MDU_107		((int *)(&meter.mdu.ih_data[ENM_ASPECT_2][ENM_HMN_11]))	// 107 2相11次高調波電流現在値
#define		DEF_ANAMON_MDU_108		((int *)(&meter.mdu.ih_data[ENM_ASPECT_2][ENM_HMN_13]))	// 108 2相13次高調波電流現在値
#define		DEF_ANAMON_MDU_109		((int *)(&meter.mdu.ih_data[ENM_ASPECT_2][ENM_HMN_15]))	// 109 2相15次高調波電流現在値
#define		DEF_ANAMON_MDU_110		((int *)(&meter.mdu.ih_data[ENM_ASPECT_2][ENM_HMN_17]))	// 110 2相17次高調波電流現在値
#define		DEF_ANAMON_MDU_111		((int *)(&meter.mdu.ih_data[ENM_ASPECT_2][ENM_HMN_19]))	// 111 2相19次高調波電流現在値
#define		DEF_ANAMON_MDU_112		((int *)(-1))											// 112 未使用
#define		DEF_ANAMON_MDU_113		((int *)(&meter.mdu.ih_data[ENM_ASPECT_3][ENM_HMN_09]))	// 113 3相9次高調波電流現在値 
#define		DEF_ANAMON_MDU_114		((int *)(&meter.mdu.ih_data[ENM_ASPECT_3][ENM_HMN_11]))	// 114 3相11次高調波電流現在値
#define		DEF_ANAMON_MDU_115		((int *)(&meter.mdu.ih_data[ENM_ASPECT_3][ENM_HMN_13]))	// 115 3相13次高調波電流現在値
#define		DEF_ANAMON_MDU_116		((int *)(&meter.mdu.ih_data[ENM_ASPECT_3][ENM_HMN_15]))	// 116 3相15次高調波電流現在値
#define		DEF_ANAMON_MDU_117		((int *)(&meter.mdu.ih_data[ENM_ASPECT_3][ENM_HMN_17]))	// 117 3相17次高調波電流現在値
#define		DEF_ANAMON_MDU_118		((int *)(&meter.mdu.ih_data[ENM_ASPECT_3][ENM_HMN_19]))	// 118 3相19次高調波電流現在値
#define		DEF_ANAMON_MDU_119		((int *)(&meter.mdu.ih_data[ENM_ASPECT_N][ENM_HMN_09]))	// 119 N相9次高調波電流現在値
#define		DEF_ANAMON_MDU_120		((int *)(&meter.mdu.ih_data[ENM_ASPECT_N][ENM_HMN_11]))	// 120 N相11次高調波電流現在値
#define		DEF_ANAMON_MDU_121		((int *)(&meter.mdu.ih_data[ENM_ASPECT_N][ENM_HMN_13]))	// 121 N相13次高調波電流現在値
#define		DEF_ANAMON_MDU_122		((int *)(&meter.mdu.ih_data[ENM_ASPECT_N][ENM_HMN_15]))	// 122 N相15次高調波電流現在値
#define		DEF_ANAMON_MDU_123		((int *)(&meter.mdu.ih_data[ENM_ASPECT_N][ENM_HMN_17]))	// 123 N相17次高調波電流現在値
#define		DEF_ANAMON_MDU_124		((int *)(&meter.mdu.ih_data[ENM_ASPECT_N][ENM_HMN_19]))	// 124 N相19次高調波電流現在値
#define		DEF_ANAMON_MDU_125		((int *)(-1))											// 125 未使用
#define		DEF_ANAMON_MDU_126		((int *)(-1))											// 126 未使用
#define		DEF_ANAMON_MDU_127		((int *)(-1))											// 127 未使用
#define		DEF_ANAMON_MDU_128		((int *)(-1))											// 128 未使用
#define		DEF_ANAMON_MDU_129		((int *)(-1))											// 129 未使用
#define		DEF_ANAMON_MDU_130		((int *)(&set_mon.etr.etr1.etrsw))						// 130 ETR機能有無
#define		DEF_ANAMON_MDU_131		((int *)(&set_mon.etr.etr2.ir))							// 131 設定電流
#define		DEF_ANAMON_MDU_132		((int *)(&set_mon.etr.etr2.ii))							// 132 瞬時引きはずし電流
#define		DEF_ANAMON_MDU_133		((int *)(&set_mon.etr.etr2.inst_ir))					// 133 INST基準値
#define		DEF_ANAMON_MDU_134		((int *)(&set_mon.etr.etr2.idn))						// 134 漏電感度電流設定値
#define		DEF_ANAMON_MDU_135		((int *)(&set_mon.etr.etr2.te))							// 135 漏電動作時間設定値
#define		DEF_ANAMON_MDU_136		((int *)(&set_mon.etr.etr3.pal_sel))					// 136 プレアラーム設定情報
#define		DEF_ANAMON_MDU_137		((int *)(&set_mon.etr.etr3.ip1))						// 137 PAL1ピックアップﾟ電流
#define		DEF_ANAMON_MDU_138		((int *)(&set_mon.etr.etr3.ip1t))						// 138 PAL1時限設定電流
#define		DEF_ANAMON_MDU_139		((int *)(&set_mon.etr.etr3.tp1))						// 139 PAL1動作時間
#define		DEF_ANAMON_MDU_140		((int *)(&set_mon.etr.etr3.ip2))						// 140 PAL2ピックアップﾟ電流
#define		DEF_ANAMON_MDU_141		((int *)(&set_mon.etr.etr3.ip2t))						// 141 PAL2時限設定電流
#define		DEF_ANAMON_MDU_142		((int *)(&set_mon.etr.etr3.tp2))						// 142 PAL2動作時間
#define		DEF_ANAMON_MDU_143		((int *)(&meter.mdu_max.err_info))						// 143 エラー情報
#define		DEF_ANAMON_MDU_144		((int *)(-1))											// 144 未使用
#define		DEF_ANAMON_MDU_145		((int *)(&meter.mdu_max.i9h_max.data))					// 145 9次高調波電流最大値
#define		DEF_ANAMON_MDU_146		((int *)(&meter.mdu_max.i9h_max.time.year))				// 146 上記発生年
#define		DEF_ANAMON_MDU_147		((int *)(&meter.mdu_max.i9h_max.time.day))				// 147 上記発生月日
#define		DEF_ANAMON_MDU_148		((int *)(&meter.mdu_max.i9h_max.time.min))				// 148 上記発生時分
#define		DEF_ANAMON_MDU_149		((int *)(&meter.mdu_max.i11h_max.data))					// 149 11次高調波電流最大値
#define		DEF_ANAMON_MDU_150		((int *)(&meter.mdu_max.i11h_max.time.year))			// 150 上記発生年
#define		DEF_ANAMON_MDU_151		((int *)(&meter.mdu_max.i11h_max.time.day))				// 151 上記発生月日
#define		DEF_ANAMON_MDU_152		((int *)(&meter.mdu_max.i11h_max.time.min))				// 152 上記発生時分
#define		DEF_ANAMON_MDU_153		((int *)(&meter.mdu_max.i13h_max.data))					// 153 13次高調波電流最大値
#define		DEF_ANAMON_MDU_154		((int *)(&meter.mdu_max.i13h_max.time.year))			// 154 上記発生年
#define		DEF_ANAMON_MDU_155		((int *)(&meter.mdu_max.i13h_max.time.day))				// 155 上記発生月日
#define		DEF_ANAMON_MDU_156		((int *)(&meter.mdu_max.i13h_max.time.min))				// 156 上記発生時分
#define		DEF_ANAMON_MDU_157		((int *)(&meter.mdu_max.i15h_max.data))					// 157 15次高調波電流最大値
#define		DEF_ANAMON_MDU_158		((int *)(&meter.mdu_max.i15h_max.time.year))			// 158 上記発生年
#define		DEF_ANAMON_MDU_159		((int *)(&meter.mdu_max.i15h_max.time.day))				// 159 上記発生月日
#define		DEF_ANAMON_MDU_160		((int *)(&meter.mdu_max.i15h_max.time.min))				// 160 上記発生時分
#define		DEF_ANAMON_MDU_161		((int *)(&meter.mdu_max.i17h_max.data))					// 161 17次高調波電流最大値
#define		DEF_ANAMON_MDU_162		((int *)(&meter.mdu_max.i17h_max.time.year))			// 162 上記発生年
#define		DEF_ANAMON_MDU_163		((int *)(&meter.mdu_max.i17h_max.time.day))				// 163 上記発生月日
#define		DEF_ANAMON_MDU_164		((int *)(&meter.mdu_max.i17h_max.time.min))				// 164 上記発生時分
#define		DEF_ANAMON_MDU_165		((int *)(&meter.mdu_max.i19h_max.data))					// 165 19次高調波電流最大値
#define		DEF_ANAMON_MDU_166		((int *)(&meter.mdu_max.i19h_max.time.year))			// 166 上記発生年
#define		DEF_ANAMON_MDU_167		((int *)(&meter.mdu_max.i19h_max.time.day))				// 167 上記発生月日
#define		DEF_ANAMON_MDU_168		((int *)(&meter.mdu_max.i19h_max.time.min))				// 168 上記発生時分
#define		DEF_ANAMON_MDU_169		((int *)(&meter.mdu.igh_data))							// 169 高調波含有漏洩電流現在値
#define		DEF_ANAMON_MDU_170		((int *)(&meter.mdu.ighd_data))							// 170 高調波含有漏洩電流デマンド値
#define		DEF_ANAMON_MDU_171		((int *)(&meter.mdu_max.ighd_max.data))					// 171 高調波含有漏洩電流デマンド最大値
#define		DEF_ANAMON_MDU_172		((int *)(&meter.mdu_max.ighd_max.time.year))			// 172 上記発生年
#define		DEF_ANAMON_MDU_173		((int *)(&meter.mdu_max.ighd_max.time.day))				// 173 上記発生月日
#define		DEF_ANAMON_MDU_174		((int *)(&meter.mdu_max.ighd_max.time.min))				// 174 上記発生時分
#define		DEF_ANAMON_MDU_175		((int *)(&meter.mdu.ih_data[ENM_ASPECT_1][ENM_HMN_01]))	// 175 1相基本波電流現在値
#define		DEF_ANAMON_MDU_176		((int *)(&meter.mdu.ih_data[ENM_ASPECT_2][ENM_HMN_01]))	// 176 2相基本波電流現在値
#define		DEF_ANAMON_MDU_177		((int *)(&meter.mdu.ih_data[ENM_ASPECT_3][ENM_HMN_01]))	// 177 3相基本波電流現在値
#define		DEF_ANAMON_MDU_178		((int *)(&meter.mdu.ih_data[ENM_ASPECT_N][ENM_HMN_01]))	// 178 N相基本波電流現在値
#define		DEF_ANAMON_MDU_179		((int *)(&meter.mdu_max.i1h_max.data))					// 179 基本波電流最大値
#define		DEF_ANAMON_MDU_180		((int *)(&set_mon.etr.etr4.trip_sel))					// 180 過電流引きはずし設定情報
#define		DEF_ANAMON_MDU_181		((int *)(&set_mon.etr.etr4.is))							// 181 STDピックアップﾟ電流
#define		DEF_ANAMON_MDU_182		((int *)(&set_mon.etr.etr4.ts))							// 182 STD動作時間
#define		DEF_ANAMON_MDU_183		((int *)(&set_mon.etr.etr4.ig))							// 183 GFRピックアップ電流
#define		DEF_ANAMON_MDU_184		((int *)(&set_mon.etr.etr4.tg))							// 184 GFR動作時間
#define		DEF_ANAMON_MDU_185		((int *)(&set_mon.etr.etr4.il))							// 185 LTD時限設定電流
#define		DEF_ANAMON_MDU_186		((int *)(&set_mon.etr.etr4.tl))							// 186 LTD動作時間
#define		DEF_ANAMON_MDU_187		((int *)(-1))											// 187 未使用
#define		DEF_ANAMON_MDU_188		((int *)(&meter.mdu_max.iah_max.data))					// 188 総合高調波電流デマンド最大値
#define		DEF_ANAMON_MDU_189		((int *)(&meter.mdu_max.iah_max.time.year))				// 189 上記発生年
#define		DEF_ANAMON_MDU_190		((int *)(&meter.mdu_max.iah_max.time.day))				// 190 上記発生月日
#define		DEF_ANAMON_MDU_191		((int *)(&meter.mdu_max.iah_max.time.min))				// 191 上記発生時分
#define		DEF_ANAMON_MDU_192		((int *)(-1))											// 192 未使用
#define		DEF_ANAMON_MDU_193		((int *)(-1))											// 193 未使用
#define		DEF_ANAMON_MDU_194		((int *)(&meter.mdu.iahd_data[ENM_ASPECT_1]))			// 194 1相総合高調波電流デマンド値
#define		DEF_ANAMON_MDU_195		((int *)(&meter.mdu.iahd_data[ENM_ASPECT_2]))			// 195 2相総合高調波電流デマンド値
#define		DEF_ANAMON_MDU_196		((int *)(&meter.mdu.iahd_data[ENM_ASPECT_3]))			// 196 3相総合高調波電流デマンド値
#define		DEF_ANAMON_MDU_197		((int *)(&meter.mdu.iahd_data[ENM_ASPECT_N]))			// 197 N相総合高調波電流デマンド値
#define		DEF_ANAMON_MDU_198		((int *)(&meter.mdu.iah_data[ENM_ASPECT_1]))			// 198 1相総合高調波電流現在値
#define		DEF_ANAMON_MDU_199		((int *)(&meter.mdu.iah_data[ENM_ASPECT_2]))			// 199 2相総合高調波電流現在値
#define		DEF_ANAMON_MDU_200		((int *)(&meter.mdu.iah_data[ENM_ASPECT_3]))			// 200 3相総合高調波電流現在値
#define		DEF_ANAMON_MDU_201		((int *)(&meter.mdu.iah_data[ENM_ASPECT_N]))			// 201 N相総合高調波電流現在値
#define		DEF_ANAMON_MDU_202		((int *)(&meter.mdu.ih_data[ENM_ASPECT_1][ENM_HMN_03]))	// 202 1相3次高調波電流現在値
#define		DEF_ANAMON_MDU_203		((int *)(&meter.mdu.ih_data[ENM_ASPECT_1][ENM_HMN_05]))	// 203 1相5次高調波電流現在値
#define		DEF_ANAMON_MDU_204		((int *)(&meter.mdu.ih_data[ENM_ASPECT_1][ENM_HMN_07]))	// 204 1相7次高調波電流現在値
#define		DEF_ANAMON_MDU_205		((int *)(&meter.mdu.ih_data[ENM_ASPECT_2][ENM_HMN_03]))	// 205 2相3次高調波電流現在値
#define		DEF_ANAMON_MDU_206		((int *)(&meter.mdu.ih_data[ENM_ASPECT_2][ENM_HMN_05]))	// 206 2相5次高調波電流現在値
#define		DEF_ANAMON_MDU_207		((int *)(&meter.mdu.ih_data[ENM_ASPECT_2][ENM_HMN_07]))	// 207 2相7次高調波電流現在値
#define		DEF_ANAMON_MDU_208		((int *)(&meter.mdu.ih_data[ENM_ASPECT_3][ENM_HMN_03]))	// 208 3相3次高調波電流現在値
#define		DEF_ANAMON_MDU_209		((int *)(&meter.mdu.ih_data[ENM_ASPECT_3][ENM_HMN_05]))	// 209 3相5次高調波電流現在値
#define		DEF_ANAMON_MDU_210		((int *)(&meter.mdu.ih_data[ENM_ASPECT_3][ENM_HMN_07]))	// 210 3相7次高調波電流現在値
#define		DEF_ANAMON_MDU_211		((int *)(&meter.mdu.ih_data[ENM_ASPECT_N][ENM_HMN_03]))	// 211 N相3次高調波電流現在値
#define		DEF_ANAMON_MDU_212		((int *)(&meter.mdu.ih_data[ENM_ASPECT_N][ENM_HMN_05]))	// 212 N相5次高調波電流現在値
#define		DEF_ANAMON_MDU_213		((int *)(&meter.mdu.ih_data[ENM_ASPECT_N][ENM_HMN_07]))	// 213 N相7次高調波電流現在値
#define		DEF_ANAMON_MDU_214		((int *)(&meter.mdu_max.i3h_max.data))					// 214 3次高調波電流最大値
#define		DEF_ANAMON_MDU_215		((int *)(&meter.mdu_max.i3h_max.time.year))				// 215 上記発生年
#define		DEF_ANAMON_MDU_216		((int *)(&meter.mdu_max.i3h_max.time.day))				// 216 上記発生月日
#define		DEF_ANAMON_MDU_217		((int *)(&meter.mdu_max.i3h_max.time.min))				// 217 上記発生時分
#define		DEF_ANAMON_MDU_218		((int *)(&meter.mdu_max.i5h_max.data))					// 218 5次高調波電流最大値
#define		DEF_ANAMON_MDU_219		((int *)(&meter.mdu_max.i5h_max.time.year))				// 219 上記発生年
#define		DEF_ANAMON_MDU_220		((int *)(&meter.mdu_max.i5h_max.time.day))				// 220 上記発生月日
#define		DEF_ANAMON_MDU_221		((int *)(&meter.mdu_max.i5h_max.time.min))				// 221 上記発生時分
#define		DEF_ANAMON_MDU_222		((int *)(&meter.mdu_max.i7h_max.data))					// 222 7次高調波電流最大値
#define		DEF_ANAMON_MDU_223		((int *)(&meter.mdu_max.i7h_max.time.year))				// 223 上記発生年
#define		DEF_ANAMON_MDU_224		((int *)(&meter.mdu_max.i7h_max.time.day))				// 224 上記発生月日
#define		DEF_ANAMON_MDU_225		((int *)(&meter.mdu_max.i7h_max.time.min))				// 225 上記発生時分
#define		DEF_ANAMON_MDU_226		((int *)(gbnet_amamon_0data_tbl))						// 226 未使用（電力デマンド最小値）△ 
#define		DEF_ANAMON_MDU_227		((int *)(-1))											// 227 未使用
#define		DEF_ANAMON_MDU_228		((int *)(-1))											// 228 未使用
#define		DEF_ANAMON_MDU_229		((int *)(-1))											// 229 未使用
#define		DEF_ANAMON_MDU_230		((int *)(gbnet_amamon_0data_tbl))						// 230 未使用（漏洩電流デマンド最小値）△ 
#define		DEF_ANAMON_MDU_231		((int *)(-1))											// 231 未使用
#define		DEF_ANAMON_MDU_232		((int *)(-1))											// 232 未使用
#define		DEF_ANAMON_MDU_233		((int *)(-1))											// 233 未使用
#define		DEF_ANAMON_MDU_234		((int *)(gbnet_amamon_0data_tbl))						// 234 未使用（高調波含有漏洩電流デマンド最小値）△ 
#define		DEF_ANAMON_MDU_235		((int *)(&set_mon.etr.etr5.al_sel))						// 235 アラーム設定情報
#define		DEF_ANAMON_MDU_236		((int *)(&set_mon.etr.etr5.ide_al_pu_set))				// 236 電流デマンド設定値
#define		DEF_ANAMON_MDU_237		((int *)(&set_mon.etr.etr5.t_ide))						// 237 電流デマンド時限設定
#define		DEF_ANAMON_MDU_238		((int *)(&set_mon.etr.etr5.iub_al_pu_set))				// 238 不平衡アラーム設定
#define		DEF_ANAMON_MDU_239		((int *)(&set_mon.etr.etr5.t_iub_al))					// 239 不平衡アラーム動作時間
#define		DEF_ANAMON_MDU_240		((int *)(&set_mon.etr.etr5.i_lal_pu_set))				// 240 欠相アラーム設定
#define		DEF_ANAMON_MDU_241		((int *)(&set_mon.etr.etr5.t_i_lal))					// 241 欠相アラーム動作時間
#define		DEF_ANAMON_MDU_242		((int *)(&set_mon.etr.etr5.tal_pu_set))					// 242 TALピックアップ温度
#define		DEF_ANAMON_MDU_243		((int *)(&set_mon.etr.etr5.t_tal))						// 243 TAL動作時間
#define		DEF_ANAMON_MDU_244		((int *)(&set_mon.etr.etr5.ie_pal))						// 244 EPAL感度電流
#define		DEF_ANAMON_MDU_245		((int *)(&set_mon.etr.etr5.te_pal))						// 245 EPAL動作時間
#define		DEF_ANAMON_MDU_246		((int *)(-1))											// 246 未使用
#define		DEF_ANAMON_MDU_247		((int *)(&meter.mdu.w_data))							// 247 電力現在値（小数2桁、3桁）
#define		DEF_ANAMON_MDU_248		((int *)(-1))											// 248 未使用
#define		DEF_ANAMON_MDU_249		((int *)(-1))											// 249 未使用
#define		DEF_ANAMON_MDU_250		((int *)(-1))											// 250 未使用
#define		DEF_ANAMON_MDU_251		((int *)(&meter.mdu.var_data))							// 251 無効電力現在値（小数2桁、3桁）
#define		DEF_ANAMON_MDU_252		((int *)(-1))											// 252 未使用
#define		DEF_ANAMON_MDU_253		((int *)(-1))											// 253 未使用
#define		DEF_ANAMON_MDU_254		((int *)(&set_mon.mdu.bnet))							// 254 B/NET接続有無設定値
#define		DEF_ANAMON_MDU_255		((int *)(&set_mon.mdu.chk_alarm))						// 255 上下限監視要否設定値

// アナログモニタコマンド MDU以外時処理データ 
#define		DEF_ANAMON_NONMDU_000	DEF_ANAMON_MDU_000										// 009 未使用
#define		DEF_ANAMON_NONMDU_001	DEF_ANAMON_MDU_001										// 001 事故電流
#define		DEF_ANAMON_NONMDU_002	((int *)(&meter.etr.sdi2_m_ave[ENM_ASPECT_1]))			// 002 1相電流現在値
#define		DEF_ANAMON_NONMDU_003	((int *)(&meter.etr.sdi2_m_ave[ENM_ASPECT_2]))			// 003 2相電流現在値
#define		DEF_ANAMON_NONMDU_004	((int *)(&meter.etr.sdi2_m_ave[ENM_ASPECT_3]))			// 004 3相電流現在値
#define		DEF_ANAMON_NONMDU_005	((int *)(&meter.etr.sdi2_m_ave[ENM_ASPECT_N]))			// 005 N相電流現在値
#define		DEF_ANAMON_NONMDU_006	DEF_ANAMON_MDU_006										// 006 1-2相間電圧現在値
#define		DEF_ANAMON_NONMDU_007	DEF_ANAMON_MDU_007										// 007 2-3相間電圧現在値
#define		DEF_ANAMON_NONMDU_008	DEF_ANAMON_MDU_008										// 008 3-1相間電圧現在値
#define		DEF_ANAMON_NONMDU_009	DEF_ANAMON_MDU_009										// 009 未使用
#define		DEF_ANAMON_NONMDU_010	DEF_ANAMON_MDU_010										// 010 未使用
#define		DEF_ANAMON_NONMDU_011	DEF_ANAMON_MDU_011										// 011 漏洩電流現在値
#define		DEF_ANAMON_NONMDU_012	DEF_ANAMON_MDU_012										// 012 漏洩電流デマンド値
#define		DEF_ANAMON_NONMDU_013	DEF_ANAMON_MDU_013										// 013 漏洩電流デマンド最大値
#define		DEF_ANAMON_NONMDU_014	DEF_ANAMON_MDU_014										// 014 上記発生年
#define		DEF_ANAMON_NONMDU_015	DEF_ANAMON_MDU_015										// 015 上記発生月日
#define		DEF_ANAMON_NONMDU_016	DEF_ANAMON_MDU_016										// 016 上記発生時分
#define		DEF_ANAMON_NONMDU_017	DEF_ANAMON_MDU_017										// 017 電流デマンド最大値
#define		DEF_ANAMON_NONMDU_018	DEF_ANAMON_MDU_018										// 018 上記発生年
#define		DEF_ANAMON_NONMDU_019	DEF_ANAMON_MDU_019										// 019 上記発生月日
#define		DEF_ANAMON_NONMDU_020	DEF_ANAMON_MDU_020										// 020 上記発生時分
#define		DEF_ANAMON_NONMDU_021	DEF_ANAMON_MDU_021										// 021 電力現在値
#define		DEF_ANAMON_NONMDU_022	DEF_ANAMON_MDU_022										// 022 電力デマンド値
#define		DEF_ANAMON_NONMDU_023	DEF_ANAMON_MDU_023										// 023 電力デマンド最大値
#define		DEF_ANAMON_NONMDU_024	DEF_ANAMON_MDU_024										// 024 上記発生年
#define		DEF_ANAMON_NONMDU_025	DEF_ANAMON_MDU_025										// 025 上記発生年月
#define		DEF_ANAMON_NONMDU_026	DEF_ANAMON_MDU_026										// 026 上記発生時分
#define		DEF_ANAMON_NONMDU_027	DEF_ANAMON_MDU_027										// 027 力率
#define		DEF_ANAMON_NONMDU_028	DEF_ANAMON_MDU_028										// 028 機種設定値（遮断器種別）
#define		DEF_ANAMON_NONMDU_029	DEF_ANAMON_MDU_029										// 029 CT定格設定値（CT定格電流）
#define		DEF_ANAMON_NONMDU_030	DEF_ANAMON_MDU_030										// 030 極数設定値（極数）
#define		DEF_ANAMON_NONMDU_031	DEF_ANAMON_MDU_031										// 031 感度電流設定値（漏電最大定格感度電流値）
#define		DEF_ANAMON_NONMDU_032	DEF_ANAMON_MDU_032										// 032 デマンド時限
#define		DEF_ANAMON_NONMDU_033	DEF_ANAMON_MDU_033										// 033 EPAL設定値（EPAL感度電流）
#define		DEF_ANAMON_NONMDU_034	DEF_ANAMON_MDU_034										// 034 アナログch設定値1
#define		DEF_ANAMON_NONMDU_035	DEF_ANAMON_MDU_035										// 035 アナログch設定値2
#define		DEF_ANAMON_NONMDU_036	DEF_ANAMON_MDU_036										// 036 警報リセット方式設定値（警報保持方式）
#define		DEF_ANAMON_NONMDU_037	DEF_ANAMON_MDU_037										// 037 相線式
#define		DEF_ANAMON_NONMDU_038	DEF_ANAMON_MDU_038										// 038 本体アンペアフレーム
#define		DEF_ANAMON_NONMDU_039	DEF_ANAMON_MDU_039										// 039 本体設定定格電流
#define		DEF_ANAMON_NONMDU_040	DEF_ANAMON_MDU_040										// 040 PALピックアップ設定値（PAL1ピックアップ電流）
#define		DEF_ANAMON_NONMDU_041	DEF_ANAMON_MDU_041										// 041 用途別種別
#define		DEF_ANAMON_NONMDU_042	DEF_ANAMON_MDU_042										// 042 未使用
#define		DEF_ANAMON_NONMDU_043	DEF_ANAMON_MDU_043										// 043 未使用
#define		DEF_ANAMON_NONMDU_044	DEF_ANAMON_MDU_044										// 044 相切替設定値(1-3相接続)
#define		DEF_ANAMON_NONMDU_045	DEF_ANAMON_MDU_045										// 045 本体開閉回数
#define		DEF_ANAMON_NONMDU_046	DEF_ANAMON_MDU_046										// 046 本体トリップ回数
#define		DEF_ANAMON_NONMDU_047	DEF_ANAMON_MDU_047										// 047 未使用
#define		DEF_ANAMON_NONMDU_048	DEF_ANAMON_MDU_048										// 048 未使用
#define		DEF_ANAMON_NONMDU_049	DEF_ANAMON_MDU_049										// 049 未使用
#define		DEF_ANAMON_NONMDU_050	DEF_ANAMON_MDU_050										// 050 未使用
#define		DEF_ANAMON_NONMDU_051	DEF_ANAMON_MDU_051										// 051 未使用
#define		DEF_ANAMON_NONMDU_052	DEF_ANAMON_MDU_052										// 052 無効電力現在値
#define		DEF_ANAMON_NONMDU_053	DEF_ANAMON_MDU_053										// 053 未使用
#define		DEF_ANAMON_NONMDU_054	DEF_ANAMON_MDU_054										// 054 未使用
#define		DEF_ANAMON_NONMDU_055	DEF_ANAMON_MDU_055										// 055 力率最大値
#define		DEF_ANAMON_NONMDU_056	DEF_ANAMON_MDU_056										// 056 未使用（力率最小値）△ 
#define		DEF_ANAMON_NONMDU_057	DEF_ANAMON_MDU_057										// 057 電流現在平均値
#define		DEF_ANAMON_NONMDU_058	((int *)(&meter.etr.sdi2_ave_max))						// 058 電流現在最大値
#define		DEF_ANAMON_NONMDU_059	DEF_ANAMON_MDU_059										// 059 1相電流デマンド値
#define		DEF_ANAMON_NONMDU_060	DEF_ANAMON_MDU_060										// 060 2相電流デマンド値
#define		DEF_ANAMON_NONMDU_061	DEF_ANAMON_MDU_061										// 061 3相電流デマンド値
#define		DEF_ANAMON_NONMDU_062	DEF_ANAMON_MDU_062										// 062 N相電流デマンド値
#define		DEF_ANAMON_NONMDU_063	DEF_ANAMON_MDU_063										// 063 最大相電流デマンド現在値
#define		DEF_ANAMON_NONMDU_064	DEF_ANAMON_MDU_064										// 064 未使用（電流デマンド最小値）△ 
#define		DEF_ANAMON_NONMDU_065	DEF_ANAMON_MDU_065										// 065 未使用
#define		DEF_ANAMON_NONMDU_066	DEF_ANAMON_MDU_066										// 066 電圧最大値発生年
#define		DEF_ANAMON_NONMDU_067	DEF_ANAMON_MDU_067										// 067 電圧最大値発生月日
#define		DEF_ANAMON_NONMDU_068	DEF_ANAMON_MDU_068										// 068 電圧最大値発生時分
#define		DEF_ANAMON_NONMDU_069	DEF_ANAMON_MDU_069										// 069 周波数
#define		DEF_ANAMON_NONMDU_070	DEF_ANAMON_MDU_070										// 070 未使用
#define		DEF_ANAMON_NONMDU_071	DEF_ANAMON_MDU_071										// 071 未使用
#define		DEF_ANAMON_NONMDU_072	DEF_ANAMON_MDU_072										// 072 未使用 △ 
#define		DEF_ANAMON_NONMDU_073	DEF_ANAMON_MDU_073										// 073 未使用 △ 
#define		DEF_ANAMON_NONMDU_074	DEF_ANAMON_MDU_074										// 074 未使用
#define		DEF_ANAMON_NONMDU_075	DEF_ANAMON_MDU_075										// 075 未使用
#define		DEF_ANAMON_NONMDU_076	DEF_ANAMON_MDU_076										// 076 未使用
#define		DEF_ANAMON_NONMDU_077	DEF_ANAMON_MDU_077										// 077 未使用
#define		DEF_ANAMON_NONMDU_078	DEF_ANAMON_MDU_078										// 078 無効電力デマンド値
#define		DEF_ANAMON_NONMDU_079	DEF_ANAMON_MDU_079										// 079 無効電力デマンド最大値
#define		DEF_ANAMON_NONMDU_080	DEF_ANAMON_MDU_080										// 080 上記発生年
#define		DEF_ANAMON_NONMDU_081	DEF_ANAMON_MDU_081										// 081 上記発生年月
#define		DEF_ANAMON_NONMDU_082	DEF_ANAMON_MDU_082										// 082 上記発生時分
#define		DEF_ANAMON_NONMDU_083	DEF_ANAMON_MDU_083										// 083 未使用
#define		DEF_ANAMON_NONMDU_084	DEF_ANAMON_MDU_084										// 084 未使用
#define		DEF_ANAMON_NONMDU_085	DEF_ANAMON_MDU_085										// 085 未使用
#define		DEF_ANAMON_NONMDU_086	DEF_ANAMON_MDU_086										// 086 1-N相間電圧現在値
#define		DEF_ANAMON_NONMDU_087	DEF_ANAMON_MDU_087										// 087 2-N相間電圧現在値
#define		DEF_ANAMON_NONMDU_088	DEF_ANAMON_MDU_088										// 088 3-N相間電圧現在値
#define		DEF_ANAMON_NONMDU_089	DEF_ANAMON_MDU_089										// 089 電圧現在平均値
#define		DEF_ANAMON_NONMDU_090	DEF_ANAMON_MDU_090										// 090 電圧最大値
#define		DEF_ANAMON_NONMDU_091	DEF_ANAMON_MDU_091										// 091 未使用
#define		DEF_ANAMON_NONMDU_092	DEF_ANAMON_MDU_092										// 092 未使用
#define		DEF_ANAMON_NONMDU_093	DEF_ANAMON_MDU_093										// 093 未使用
#define		DEF_ANAMON_NONMDU_094	DEF_ANAMON_MDU_094										// 094 未使用（電圧最小値）△ 
#define		DEF_ANAMON_NONMDU_095	DEF_ANAMON_MDU_095										// 095 未使用
#define		DEF_ANAMON_NONMDU_096	DEF_ANAMON_MDU_096										// 096 未使用
#define		DEF_ANAMON_NONMDU_097	DEF_ANAMON_MDU_097										// 097 未使用
#define		DEF_ANAMON_NONMDU_098	DEF_ANAMON_MDU_098										// 098 未使用
#define		DEF_ANAMON_NONMDU_099	DEF_ANAMON_MDU_099										// 099 未使用
#define		DEF_ANAMON_NONMDU_100	DEF_ANAMON_MDU_100										// 100 1相9次高調波電流現在値
#define		DEF_ANAMON_NONMDU_101	DEF_ANAMON_MDU_101										// 101 1相11次高調波電流現在値
#define		DEF_ANAMON_NONMDU_102	DEF_ANAMON_MDU_102										// 102 1相13次高調波電流現在値
#define		DEF_ANAMON_NONMDU_103	DEF_ANAMON_MDU_103										// 103 1相15次高調波電流現在値
#define		DEF_ANAMON_NONMDU_104	DEF_ANAMON_MDU_104										// 104 1相17次高調波電流現在値
#define		DEF_ANAMON_NONMDU_105	DEF_ANAMON_MDU_105										// 105 1相19次高調波電流現在値
#define		DEF_ANAMON_NONMDU_106	DEF_ANAMON_MDU_106										// 106 2相9次高調波電流現在値 
#define		DEF_ANAMON_NONMDU_107	DEF_ANAMON_MDU_107										// 107 2相11次高調波電流現在値
#define		DEF_ANAMON_NONMDU_108	DEF_ANAMON_MDU_108										// 108 2相13次高調波電流現在値
#define		DEF_ANAMON_NONMDU_109	DEF_ANAMON_MDU_109										// 109 2相15次高調波電流現在値
#define		DEF_ANAMON_NONMDU_110	DEF_ANAMON_MDU_110										// 110 2相17次高調波電流現在値
#define		DEF_ANAMON_NONMDU_111	DEF_ANAMON_MDU_111										// 111 2相19次高調波電流現在値
#define		DEF_ANAMON_NONMDU_112	DEF_ANAMON_MDU_112										// 112 未使用
#define		DEF_ANAMON_NONMDU_113	DEF_ANAMON_MDU_113										// 113 3相9次高調波電流現在値 
#define		DEF_ANAMON_NONMDU_114	DEF_ANAMON_MDU_114										// 114 3相11次高調波電流現在値
#define		DEF_ANAMON_NONMDU_115	DEF_ANAMON_MDU_115										// 115 3相13次高調波電流現在値
#define		DEF_ANAMON_NONMDU_116	DEF_ANAMON_MDU_116										// 116 3相15次高調波電流現在値
#define		DEF_ANAMON_NONMDU_117	DEF_ANAMON_MDU_117										// 117 3相17次高調波電流現在値
#define		DEF_ANAMON_NONMDU_118	DEF_ANAMON_MDU_118										// 118 3相19次高調波電流現在値
#define		DEF_ANAMON_NONMDU_119	DEF_ANAMON_MDU_119										// 119 N相9次高調波電流現在値
#define		DEF_ANAMON_NONMDU_120	DEF_ANAMON_MDU_120										// 120 N相11次高調波電流現在値
#define		DEF_ANAMON_NONMDU_121	DEF_ANAMON_MDU_121										// 121 N相13次高調波電流現在値
#define		DEF_ANAMON_NONMDU_122	DEF_ANAMON_MDU_122										// 122 N相15次高調波電流現在値
#define		DEF_ANAMON_NONMDU_123	DEF_ANAMON_MDU_123										// 123 N相17次高調波電流現在値
#define		DEF_ANAMON_NONMDU_124	DEF_ANAMON_MDU_124										// 124 N相19次高調波電流現在値
#define		DEF_ANAMON_NONMDU_125	DEF_ANAMON_MDU_125										// 125 未使用
#define		DEF_ANAMON_NONMDU_126	DEF_ANAMON_MDU_126										// 126 未使用
#define		DEF_ANAMON_NONMDU_127	DEF_ANAMON_MDU_127										// 127 未使用
#define		DEF_ANAMON_NONMDU_128	DEF_ANAMON_MDU_128										// 128 未使用
#define		DEF_ANAMON_NONMDU_129	DEF_ANAMON_MDU_129										// 129 未使用
#define		DEF_ANAMON_NONMDU_130	DEF_ANAMON_MDU_130										// 130 ETR機能有無
#define		DEF_ANAMON_NONMDU_131	DEF_ANAMON_MDU_131										// 131 設定電流
#define		DEF_ANAMON_NONMDU_132	DEF_ANAMON_MDU_132										// 132 瞬時引きはずし電流
#define		DEF_ANAMON_NONMDU_133	DEF_ANAMON_MDU_133										// 133 INST基準値
#define		DEF_ANAMON_NONMDU_134	DEF_ANAMON_MDU_134										// 134 漏電感度電流設定値
#define		DEF_ANAMON_NONMDU_135	DEF_ANAMON_MDU_135										// 135 漏電動作時間設定値
#define		DEF_ANAMON_NONMDU_136	DEF_ANAMON_MDU_136										// 136 プレアラーム設定情報
#define		DEF_ANAMON_NONMDU_137	DEF_ANAMON_MDU_137										// 137 PAL1ピックアップﾟ電流
#define		DEF_ANAMON_NONMDU_138	DEF_ANAMON_MDU_138										// 138 PAL1時限設定電流
#define		DEF_ANAMON_NONMDU_139	DEF_ANAMON_MDU_139										// 139 PAL1動作時間
#define		DEF_ANAMON_NONMDU_140	DEF_ANAMON_MDU_140										// 140 PAL2ピックアップﾟ電流
#define		DEF_ANAMON_NONMDU_141	DEF_ANAMON_MDU_141										// 141 PAL2時限設定電流
#define		DEF_ANAMON_NONMDU_142	DEF_ANAMON_MDU_142										// 142 PAL2動作時間
#define		DEF_ANAMON_NONMDU_143	DEF_ANAMON_MDU_143										// 143 エラー情報
#define		DEF_ANAMON_NONMDU_144	DEF_ANAMON_MDU_144										// 144 未使用
#define		DEF_ANAMON_NONMDU_145	DEF_ANAMON_MDU_145										// 145 9次高調波電流最大値
#define		DEF_ANAMON_NONMDU_146	DEF_ANAMON_MDU_146										// 146 上記発生年
#define		DEF_ANAMON_NONMDU_147	DEF_ANAMON_MDU_147										// 147 上記発生月日
#define		DEF_ANAMON_NONMDU_148	DEF_ANAMON_MDU_148										// 148 上記発生時分
#define		DEF_ANAMON_NONMDU_149	DEF_ANAMON_MDU_149										// 149 11次高調波電流最大値
#define		DEF_ANAMON_NONMDU_150	DEF_ANAMON_MDU_150										// 150 上記発生年
#define		DEF_ANAMON_NONMDU_151	DEF_ANAMON_MDU_151										// 151 上記発生月日
#define		DEF_ANAMON_NONMDU_152	DEF_ANAMON_MDU_152										// 152 上記発生時分
#define		DEF_ANAMON_NONMDU_153	DEF_ANAMON_MDU_153										// 153 13次高調波電流最大値
#define		DEF_ANAMON_NONMDU_154	DEF_ANAMON_MDU_154										// 154 上記発生年
#define		DEF_ANAMON_NONMDU_155	DEF_ANAMON_MDU_155										// 155 上記発生月日
#define		DEF_ANAMON_NONMDU_156	DEF_ANAMON_MDU_156										// 156 上記発生時分
#define		DEF_ANAMON_NONMDU_157	DEF_ANAMON_MDU_157										// 157 15次高調波電流最大値
#define		DEF_ANAMON_NONMDU_158	DEF_ANAMON_MDU_158										// 158 上記発生年
#define		DEF_ANAMON_NONMDU_159	DEF_ANAMON_MDU_159										// 159 上記発生月日
#define		DEF_ANAMON_NONMDU_160	DEF_ANAMON_MDU_160										// 160 上記発生時分
#define		DEF_ANAMON_NONMDU_161	DEF_ANAMON_MDU_161										// 161 17次高調波電流最大値
#define		DEF_ANAMON_NONMDU_162	DEF_ANAMON_MDU_162										// 162 上記発生年
#define		DEF_ANAMON_NONMDU_163	DEF_ANAMON_MDU_163										// 163 上記発生月日
#define		DEF_ANAMON_NONMDU_164	DEF_ANAMON_MDU_164										// 164 上記発生時分
#define		DEF_ANAMON_NONMDU_165	DEF_ANAMON_MDU_165										// 165 19次高調波電流最大値
#define		DEF_ANAMON_NONMDU_166	DEF_ANAMON_MDU_166										// 166 上記発生年
#define		DEF_ANAMON_NONMDU_167	DEF_ANAMON_MDU_167										// 167 上記発生月日
#define		DEF_ANAMON_NONMDU_168	DEF_ANAMON_MDU_168										// 168 上記発生時分
#define		DEF_ANAMON_NONMDU_169	DEF_ANAMON_MDU_169										// 169 高調波含有漏洩電流現在値
#define		DEF_ANAMON_NONMDU_170	DEF_ANAMON_MDU_170										// 170 高調波含有漏洩電流デマンド値
#define		DEF_ANAMON_NONMDU_171	DEF_ANAMON_MDU_171										// 171 高調波含有漏洩電流デマンド最大値
#define		DEF_ANAMON_NONMDU_172	DEF_ANAMON_MDU_172										// 172 上記発生年
#define		DEF_ANAMON_NONMDU_173	DEF_ANAMON_MDU_173										// 173 上記発生月日
#define		DEF_ANAMON_NONMDU_174	DEF_ANAMON_MDU_174										// 174 上記発生時分
#define		DEF_ANAMON_NONMDU_175	DEF_ANAMON_MDU_175										// 175 1相基本波電流現在値
#define		DEF_ANAMON_NONMDU_176	DEF_ANAMON_MDU_176										// 176 2相基本波電流現在値
#define		DEF_ANAMON_NONMDU_177	DEF_ANAMON_MDU_177										// 177 3相基本波電流現在値
#define		DEF_ANAMON_NONMDU_178	DEF_ANAMON_MDU_178										// 178 N相基本波電流現在値
#define		DEF_ANAMON_NONMDU_179	DEF_ANAMON_MDU_179										// 179 基本波電流最大値
#define		DEF_ANAMON_NONMDU_180	DEF_ANAMON_MDU_180										// 180 過電流引きはずし設定情報
#define		DEF_ANAMON_NONMDU_181	DEF_ANAMON_MDU_181										// 181 STDピックアップﾟ電流
#define		DEF_ANAMON_NONMDU_182	DEF_ANAMON_MDU_182										// 182 STD動作時間
#define		DEF_ANAMON_NONMDU_183	DEF_ANAMON_MDU_183										// 183 GFRピックアップ電流
#define		DEF_ANAMON_NONMDU_184	DEF_ANAMON_MDU_184										// 184 GFR動作時間
#define		DEF_ANAMON_NONMDU_185	DEF_ANAMON_MDU_185										// 185 LTD時限設定電流
#define		DEF_ANAMON_NONMDU_186	DEF_ANAMON_MDU_186										// 186 LTD動作時間
#define		DEF_ANAMON_NONMDU_187	DEF_ANAMON_MDU_187										// 187 未使用
#define		DEF_ANAMON_NONMDU_188	DEF_ANAMON_MDU_188										// 188 総合高調波電流デマンド最大値
#define		DEF_ANAMON_NONMDU_189	DEF_ANAMON_MDU_189										// 189 上記発生年
#define		DEF_ANAMON_NONMDU_190	DEF_ANAMON_MDU_190										// 190 上記発生月日
#define		DEF_ANAMON_NONMDU_191	DEF_ANAMON_MDU_191										// 191 上記発生時分
#define		DEF_ANAMON_NONMDU_192	DEF_ANAMON_MDU_192										// 192 未使用
#define		DEF_ANAMON_NONMDU_193	DEF_ANAMON_MDU_193										// 193 未使用
#define		DEF_ANAMON_NONMDU_194	DEF_ANAMON_MDU_194										// 194 1相総合高調波電流デマンド値
#define		DEF_ANAMON_NONMDU_195	DEF_ANAMON_MDU_195										// 195 2相総合高調波電流デマンド値
#define		DEF_ANAMON_NONMDU_196	DEF_ANAMON_MDU_196										// 196 3相総合高調波電流デマンド値
#define		DEF_ANAMON_NONMDU_197	DEF_ANAMON_MDU_197										// 197 N相総合高調波電流デマンド値
#define		DEF_ANAMON_NONMDU_198	DEF_ANAMON_MDU_198										// 198 1相総合高調波電流現在値
#define		DEF_ANAMON_NONMDU_199	DEF_ANAMON_MDU_199										// 199 2相総合高調波電流現在値
#define		DEF_ANAMON_NONMDU_200	DEF_ANAMON_MDU_200										// 200 3相総合高調波電流現在値
#define		DEF_ANAMON_NONMDU_201	DEF_ANAMON_MDU_201										// 201 N相総合高調波電流現在値
#define		DEF_ANAMON_NONMDU_202	DEF_ANAMON_MDU_202										// 202 1相3次高調波電流現在値
#define		DEF_ANAMON_NONMDU_203	DEF_ANAMON_MDU_203										// 203 1相5次高調波電流現在値
#define		DEF_ANAMON_NONMDU_204	DEF_ANAMON_MDU_204										// 204 1相7次高調波電流現在値
#define		DEF_ANAMON_NONMDU_205	DEF_ANAMON_MDU_205										// 205 2相3次高調波電流現在値
#define		DEF_ANAMON_NONMDU_206	DEF_ANAMON_MDU_206										// 206 2相5次高調波電流現在値
#define		DEF_ANAMON_NONMDU_207	DEF_ANAMON_MDU_207										// 207 2相7次高調波電流現在値
#define		DEF_ANAMON_NONMDU_208	DEF_ANAMON_MDU_208										// 208 3相3次高調波電流現在値
#define		DEF_ANAMON_NONMDU_209	DEF_ANAMON_MDU_209										// 209 3相5次高調波電流現在値
#define		DEF_ANAMON_NONMDU_210	DEF_ANAMON_MDU_210										// 210 3相7次高調波電流現在値
#define		DEF_ANAMON_NONMDU_211	DEF_ANAMON_MDU_211										// 211 N相3次高調波電流現在値
#define		DEF_ANAMON_NONMDU_212	DEF_ANAMON_MDU_212										// 212 N相5次高調波電流現在値
#define		DEF_ANAMON_NONMDU_213	DEF_ANAMON_MDU_213										// 213 N相7次高調波電流現在値
#define		DEF_ANAMON_NONMDU_214	DEF_ANAMON_MDU_214										// 214 3次高調波電流最大値
#define		DEF_ANAMON_NONMDU_215	DEF_ANAMON_MDU_215										// 215 上記発生年
#define		DEF_ANAMON_NONMDU_216	DEF_ANAMON_MDU_216										// 216 上記発生月日
#define		DEF_ANAMON_NONMDU_217	DEF_ANAMON_MDU_217										// 217 上記発生時分
#define		DEF_ANAMON_NONMDU_218	DEF_ANAMON_MDU_218										// 218 5次高調波電流最大値
#define		DEF_ANAMON_NONMDU_219	DEF_ANAMON_MDU_219										// 219 上記発生年
#define		DEF_ANAMON_NONMDU_220	DEF_ANAMON_MDU_220										// 220 上記発生月日
#define		DEF_ANAMON_NONMDU_221	DEF_ANAMON_MDU_221										// 221 上記発生時分
#define		DEF_ANAMON_NONMDU_222	DEF_ANAMON_MDU_222										// 222 7次高調波電流最大値
#define		DEF_ANAMON_NONMDU_223	DEF_ANAMON_MDU_223										// 223 上記発生年
#define		DEF_ANAMON_NONMDU_224	DEF_ANAMON_MDU_224										// 224 上記発生月日
#define		DEF_ANAMON_NONMDU_225	DEF_ANAMON_MDU_225										// 225 上記発生時分
#define		DEF_ANAMON_NONMDU_226	DEF_ANAMON_MDU_226										// 226 未使用（電力デマンド最小値）△ 
#define		DEF_ANAMON_NONMDU_227	DEF_ANAMON_MDU_227										// 227 未使用
#define		DEF_ANAMON_NONMDU_228	DEF_ANAMON_MDU_228										// 228 未使用
#define		DEF_ANAMON_NONMDU_229	DEF_ANAMON_MDU_229										// 229 未使用
#define		DEF_ANAMON_NONMDU_230	DEF_ANAMON_MDU_230										// 230 未使用（漏洩電流デマンド最小値）△ 
#define		DEF_ANAMON_NONMDU_231	DEF_ANAMON_MDU_231										// 231 未使用
#define		DEF_ANAMON_NONMDU_232	DEF_ANAMON_MDU_232										// 232 未使用
#define		DEF_ANAMON_NONMDU_233	DEF_ANAMON_MDU_233										// 233 未使用
#define		DEF_ANAMON_NONMDU_234	DEF_ANAMON_MDU_234										// 234 未使用（高調波含有漏洩電流デマンド最小値）△ 
#define		DEF_ANAMON_NONMDU_235	DEF_ANAMON_MDU_235										// 235 アラーム設定情報
#define		DEF_ANAMON_NONMDU_236	DEF_ANAMON_MDU_236										// 236 電流デマンド設定値
#define		DEF_ANAMON_NONMDU_237	DEF_ANAMON_MDU_237										// 237 電流デマンド時限設定
#define		DEF_ANAMON_NONMDU_238	DEF_ANAMON_MDU_238										// 238 不平衡アラーム設定
#define		DEF_ANAMON_NONMDU_239	DEF_ANAMON_MDU_239										// 239 不平衡アラーム動作時間
#define		DEF_ANAMON_NONMDU_240	DEF_ANAMON_MDU_240										// 240 欠相アラーム設定
#define		DEF_ANAMON_NONMDU_241	DEF_ANAMON_MDU_241										// 241 欠相アラーム動作時間
#define		DEF_ANAMON_NONMDU_242	DEF_ANAMON_MDU_242										// 242 TALピックアップ温度
#define		DEF_ANAMON_NONMDU_243	DEF_ANAMON_MDU_243										// 243 TAL動作時間
#define		DEF_ANAMON_NONMDU_244	DEF_ANAMON_MDU_244										// 244 EPAL感度電流
#define		DEF_ANAMON_NONMDU_245	DEF_ANAMON_MDU_245										// 245 EPAL動作時間
#define		DEF_ANAMON_NONMDU_246	DEF_ANAMON_MDU_246										// 246 未使用
#define		DEF_ANAMON_NONMDU_247	DEF_ANAMON_MDU_247										// 247 電力現在値（小数2桁、3桁）
#define		DEF_ANAMON_NONMDU_248	DEF_ANAMON_MDU_248										// 248 未使用
#define		DEF_ANAMON_NONMDU_249	DEF_ANAMON_MDU_249										// 249 未使用
#define		DEF_ANAMON_NONMDU_250	DEF_ANAMON_MDU_250										// 250 未使用
#define		DEF_ANAMON_NONMDU_251	DEF_ANAMON_MDU_251										// 251 無効電力現在値（小数2桁、3桁）
#define		DEF_ANAMON_NONMDU_252	DEF_ANAMON_MDU_252										// 252 未使用
#define		DEF_ANAMON_NONMDU_253	DEF_ANAMON_MDU_253										// 253 未使用
#define		DEF_ANAMON_NONMDU_254	DEF_ANAMON_MDU_254										// 254 B/NET接続有無設定値（予約）
#define		DEF_ANAMON_NONMDU_255	DEF_ANAMON_MDU_255										// 255 上下限監視要否設定値（予約）

// アナログモニタコマンド MDU時処理モジュール 
#define		DEF_ANAMON_MDU_FUNC_000		(Settbl)aMon_other									// 000 未使用

#define		DEF_ANAMON_MDU_FUNC_001		(Settbl)aMon_ifault									// 001 事故電流
#define		DEF_ANAMON_MDU_FUNC_002		(Settbl)aMon_i_data1_mdu							// 002 1相電流現在値
#define		DEF_ANAMON_MDU_FUNC_003		(Settbl)aMon_i_data2_mdu							// 003 2相電流現在値
#define		DEF_ANAMON_MDU_FUNC_004		(Settbl)aMon_i_data3_mdu							// 004 3相電流現在値
#define		DEF_ANAMON_MDU_FUNC_005		(Settbl)aMon_i_datan_mdu							// 005 N相電流現在値
#define		DEF_ANAMON_MDU_FUNC_006		(Settbl)aMon_v_data12								// 006 1-2相間電圧現在値
#define		DEF_ANAMON_MDU_FUNC_007		(Settbl)aMon_v_data23								// 007 2-3相間電圧現在値
#define		DEF_ANAMON_MDU_FUNC_008		(Settbl)aMon_v_data31								// 008 3-1相間電圧現在値
#define		DEF_ANAMON_MDU_FUNC_009		(Settbl)dummy_err									// 009 未使用
#define		DEF_ANAMON_MDU_FUNC_010		(Settbl)dummy_err									// 010 未使用
#define		DEF_ANAMON_MDU_FUNC_011		(Settbl)aMon_igdata									// 011 漏洩電流現在値
#define		DEF_ANAMON_MDU_FUNC_012		(Settbl)aMon_igd_data								// 012 漏洩電流デマンド値
#define		DEF_ANAMON_MDU_FUNC_013		(Settbl)aMon_igd_max								// 013 漏洩電流デマンド最大値
#define		DEF_ANAMON_MDU_FUNC_014		(Settbl)aMon_igd_max_year							// 014 上記発生年
#define		DEF_ANAMON_MDU_FUNC_015		(Settbl)aMon_other									// 015 上記発生月日
#define		DEF_ANAMON_MDU_FUNC_016		(Settbl)aMon_other									// 016 上記発生時分
#define		DEF_ANAMON_MDU_FUNC_017		(Settbl)aMon_id_max									// 017 電流デマンド最大値
#define		DEF_ANAMON_MDU_FUNC_018		(Settbl)aMon_id_max_year							// 018 上記発生年
#define		DEF_ANAMON_MDU_FUNC_019		(Settbl)aMon_other									// 019 上記発生月日
#define		DEF_ANAMON_MDU_FUNC_020		(Settbl)aMon_other									// 020 上記発生時分
#define		DEF_ANAMON_MDU_FUNC_021		(Settbl)aMon_w_data									// 021 電力現在値
#define		DEF_ANAMON_MDU_FUNC_022		(Settbl)aMon_wd_data								// 022 電力デマンド値
#define		DEF_ANAMON_MDU_FUNC_023		(Settbl)aMon_wd_max									// 023 電力デマンド最大値
#define		DEF_ANAMON_MDU_FUNC_024		(Settbl)aMon_wd_max_year							// 024 上記発生年
#define		DEF_ANAMON_MDU_FUNC_025		(Settbl)aMon_other									// 025 上記発生年月
#define		DEF_ANAMON_MDU_FUNC_026		(Settbl)aMon_other									// 026 上記発生時分
#define		DEF_ANAMON_MDU_FUNC_027		(Settbl)aMon_pf_data								// 027 力率
#define		DEF_ANAMON_MDU_FUNC_028		(Settbl)aMon_btype									// 028 機種設定値（遮断器種別）
#define		DEF_ANAMON_MDU_FUNC_029		(Settbl)aMon_ict									// 029 CT定格設定値（CT定格電流）
#define		DEF_ANAMON_MDU_FUNC_030		(Settbl)aMon_pole									// 030 極数設定値（極数）
#define		DEF_ANAMON_MDU_FUNC_031		(Settbl)aMon_emax_rat								// 031 感度電流設定値（漏電最大定格感度電流値）
#define		DEF_ANAMON_MDU_FUNC_032		(Settbl)aMon_dm										// 032 デマンド時限
#define		DEF_ANAMON_MDU_FUNC_033		(Settbl)aMon_other									// 033 EPAL設定値（EPAL感度電流）

#define		DEF_ANAMON_MDU_FUNC_034		(Settbl)aMon_analogch								// 034 アナログch設定値1
#define		DEF_ANAMON_MDU_FUNC_035		(Settbl)aMon_analogch								// 035 アナログch設定値2

#define		DEF_ANAMON_MDU_FUNC_036		(Settbl)aMon_other									// 036 警報リセット方式設定値（警報保持方式）
#define		DEF_ANAMON_MDU_FUNC_037		(Settbl)aMon_phase									// 037 相線式
#define		DEF_ANAMON_MDU_FUNC_038		(Settbl)aMon_iaf									// 038 本体アンペアフレーム
#define		DEF_ANAMON_MDU_FUNC_039		(Settbl)aMon_ir										// 039 本体設定定格電流
#define		DEF_ANAMON_MDU_FUNC_040		(Settbl)aMon_other									// 040 PALピックアップ設定値（PAL1ピックアップ電流）
#define		DEF_ANAMON_MDU_FUNC_041		(Settbl)aMon_other									// 041 用途別種別
#define		DEF_ANAMON_MDU_FUNC_042		(Settbl)dummy_err									// 042 未使用
#define		DEF_ANAMON_MDU_FUNC_043		(Settbl)dummy_err									// 043 未使用
#define		DEF_ANAMON_MDU_FUNC_044		(Settbl)aMon_other									// 044 相切替設定値(1-3相接続)
#define		DEF_ANAMON_MDU_FUNC_045		(Settbl)aMon_other									// 045 本体開閉回数
#define		DEF_ANAMON_MDU_FUNC_046		(Settbl)aMon_other									// 046 本体トリップ回数
//@[B001] 2015-02-12 壬生(変更) start
//@#define		DEF_ANAMON_MDU_FUNC_047		(Settbl)dummy_err									// 047 未使用
#define		DEF_ANAMON_MDU_FUNC_047		(Settbl)aMon_req_seq								// 047 相順
//@[B001] 2015-02-12 壬生(変更) end
#define		DEF_ANAMON_MDU_FUNC_048		(Settbl)dummy_err									// 048 未使用
#define		DEF_ANAMON_MDU_FUNC_049		(Settbl)dummy_err									// 049 未使用
#define		DEF_ANAMON_MDU_FUNC_050		(Settbl)dummy_err									// 050 未使用
#define		DEF_ANAMON_MDU_FUNC_051		(Settbl)dummy_err									// 051 未使用
#define		DEF_ANAMON_MDU_FUNC_052		(Settbl)aMon_var_data								// 052 無効電力現在値
#define		DEF_ANAMON_MDU_FUNC_053		(Settbl)dummy_err									// 053 未使用
#define		DEF_ANAMON_MDU_FUNC_054		(Settbl)dummy_err									// 054 未使用
#define		DEF_ANAMON_MDU_FUNC_055		(Settbl)aMon_ph_max									// 055 力率最大値
#define		DEF_ANAMON_MDU_FUNC_056		(Settbl)aMon_other									// 056 未使用（力率最小値）△ 
#define		DEF_ANAMON_MDU_FUNC_057		(Settbl)aMon_i_avr_data								// 057 電流現在平均値
#define		DEF_ANAMON_MDU_FUNC_058		(Settbl)aMon_iap_max_data_mdu						// 058 電流現在最大値
#define		DEF_ANAMON_MDU_FUNC_059		(Settbl)aMon_id_data1								// 059 1相電流デマンド値
#define		DEF_ANAMON_MDU_FUNC_060		(Settbl)aMon_id_data2								// 060 2相電流デマンド値
#define		DEF_ANAMON_MDU_FUNC_061		(Settbl)aMon_id_data3								// 061 3相電流デマンド値
#define		DEF_ANAMON_MDU_FUNC_062		(Settbl)aMon_id_datan								// 062 N相電流デマンド値
#define		DEF_ANAMON_MDU_FUNC_063		(Settbl)aMon_iapd_max_data							// 063 最大相電流デマンド現在値
#define		DEF_ANAMON_MDU_FUNC_064		(Settbl)aMon_other									// 064 未使用（電流デマンド最小値）△ 
#define		DEF_ANAMON_MDU_FUNC_065		(Settbl)dummy_err									// 065 未使用
#define		DEF_ANAMON_MDU_FUNC_066		(Settbl)aMon_vi_max_year							// 066 電圧最大値発生年
#define		DEF_ANAMON_MDU_FUNC_067		(Settbl)aMon_other									// 067 電圧最大値発生月日
#define		DEF_ANAMON_MDU_FUNC_068		(Settbl)aMon_other									// 068 電圧最大値発生時分
#define		DEF_ANAMON_MDU_FUNC_069		(Settbl)aMon_freq									// 069 周波数
#define		DEF_ANAMON_MDU_FUNC_070		(Settbl)dummy_err									// 070 未使用
#define		DEF_ANAMON_MDU_FUNC_071		(Settbl)dummy_err									// 071 未使用
#define		DEF_ANAMON_MDU_FUNC_072		(Settbl)aMon_other									// 072 未使用 △ 
#define		DEF_ANAMON_MDU_FUNC_073		(Settbl)aMon_other									// 073 未使用 △ 
#define		DEF_ANAMON_MDU_FUNC_074		(Settbl)dummy_err									// 074 未使用
#define		DEF_ANAMON_MDU_FUNC_075		(Settbl)dummy_err									// 075 未使用
#define		DEF_ANAMON_MDU_FUNC_076		(Settbl)dummy_err									// 076 未使用
#define		DEF_ANAMON_MDU_FUNC_077		(Settbl)dummy_err									// 077 未使用
#define		DEF_ANAMON_MDU_FUNC_078		(Settbl)aMon_vard_data								// 078 無効電力デマンド値
#define		DEF_ANAMON_MDU_FUNC_079		(Settbl)aMon_vard_max								// 079 無効電力デマンド最大値
#define		DEF_ANAMON_MDU_FUNC_080		(Settbl)aMon_vard_max_year							// 080 上記発生年
#define		DEF_ANAMON_MDU_FUNC_081		(Settbl)aMon_other									// 081 上記発生年月
#define		DEF_ANAMON_MDU_FUNC_082		(Settbl)aMon_other									// 082 上記発生時分
#define		DEF_ANAMON_MDU_FUNC_083		(Settbl)dummy_err									// 083 未使用
#define		DEF_ANAMON_MDU_FUNC_084		(Settbl)dummy_err									// 084 未使用
#define		DEF_ANAMON_MDU_FUNC_085		(Settbl)dummy_err									// 085 未使用
#define		DEF_ANAMON_MDU_FUNC_086		(Settbl)aMon_v_data1n								// 086 1-N相間電圧現在値
#define		DEF_ANAMON_MDU_FUNC_087		(Settbl)aMon_v_data2n								// 087 2-N相間電圧現在値
#define		DEF_ANAMON_MDU_FUNC_088		(Settbl)aMon_v_data3n								// 088 3-N相間電圧現在値
#define		DEF_ANAMON_MDU_FUNC_089		(Settbl)aMon_v_avr_data								// 089 電圧現在平均値
#define		DEF_ANAMON_MDU_FUNC_090		(Settbl)aMon_vi_max									// 090 電圧最大値
#define		DEF_ANAMON_MDU_FUNC_091		(Settbl)dummy_err									// 091 未使用
#define		DEF_ANAMON_MDU_FUNC_092		(Settbl)dummy_err									// 092 未使用
#define		DEF_ANAMON_MDU_FUNC_093		(Settbl)dummy_err									// 093 未使用
#define		DEF_ANAMON_MDU_FUNC_094		(Settbl)aMon_other									// 094 未使用（電圧最小値）△ 
#define		DEF_ANAMON_MDU_FUNC_095		(Settbl)dummy_err									// 095 未使用
#define		DEF_ANAMON_MDU_FUNC_096		(Settbl)dummy_err									// 096 未使用
#define		DEF_ANAMON_MDU_FUNC_097		(Settbl)dummy_err									// 097 未使用
#define		DEF_ANAMON_MDU_FUNC_098		(Settbl)dummy_err									// 098 未使用
#define		DEF_ANAMON_MDU_FUNC_099		(Settbl)dummy_err									// 099 未使用
#define		DEF_ANAMON_MDU_FUNC_100		(Settbl)aMon_ih_data19								// 100 1相9次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_101		(Settbl)aMon_ih_data111								// 101 1相11次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_102		(Settbl)aMon_ih_data113								// 102 1相13次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_103		(Settbl)aMon_ih_data115								// 103 1相15次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_104		(Settbl)aMon_ih_data117								// 104 1相17次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_105		(Settbl)aMon_ih_data119								// 105 1相19次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_106		(Settbl)aMon_ih_data29								// 106 2相9次高調波電流現在値 
#define		DEF_ANAMON_MDU_FUNC_107		(Settbl)aMon_ih_data211								// 107 2相11次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_108		(Settbl)aMon_ih_data213								// 108 2相13次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_109		(Settbl)aMon_ih_data215								// 109 2相15次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_110		(Settbl)aMon_ih_data217								// 110 2相17次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_111		(Settbl)aMon_ih_data219								// 111 2相19次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_112		(Settbl)dummy_err									// 112 未使用
#define		DEF_ANAMON_MDU_FUNC_113		(Settbl)aMon_ih_data39								// 113 3相9次高調波電流現在値 
#define		DEF_ANAMON_MDU_FUNC_114		(Settbl)aMon_ih_data311								// 114 3相11次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_115		(Settbl)aMon_ih_data313								// 115 3相13次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_116		(Settbl)aMon_ih_data315								// 116 3相15次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_117		(Settbl)aMon_ih_data317								// 117 3相17次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_118		(Settbl)aMon_ih_data319								// 118 3相19次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_119		(Settbl)aMon_ih_datan9								// 119 N相9次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_120		(Settbl)aMon_ih_datan11								// 120 N相11次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_121		(Settbl)aMon_ih_datan13								// 121 N相13次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_122		(Settbl)aMon_ih_datan15								// 122 N相15次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_123		(Settbl)aMon_ih_datan17								// 123 N相17次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_124		(Settbl)aMon_ih_datan19								// 124 N相19次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_125		(Settbl)dummy_err									// 125 未使用
#define		DEF_ANAMON_MDU_FUNC_126		(Settbl)dummy_err									// 126 未使用
#define		DEF_ANAMON_MDU_FUNC_127		(Settbl)dummy_err									// 127 未使用
#define		DEF_ANAMON_MDU_FUNC_128		(Settbl)dummy_err									// 128 未使用
#define		DEF_ANAMON_MDU_FUNC_129		(Settbl)dummy_err									// 129 未使用
#define		DEF_ANAMON_MDU_FUNC_130		(Settbl)aMon_other									// 130 ETR機能有無
#define		DEF_ANAMON_MDU_FUNC_131		(Settbl)aMon_other									// 131 設定電流
#define		DEF_ANAMON_MDU_FUNC_132		(Settbl)aMon_other									// 132 瞬時引きはずし電流
#define		DEF_ANAMON_MDU_FUNC_133		(Settbl)aMon_other									// 133 INST基準値
#define		DEF_ANAMON_MDU_FUNC_134		(Settbl)aMon_other									// 134 漏電感度電流設定値
#define		DEF_ANAMON_MDU_FUNC_135		(Settbl)aMon_other									// 135 漏電動作時間設定値
#define		DEF_ANAMON_MDU_FUNC_136		(Settbl)aMon_other									// 136 プレアラーム設定情報
#define		DEF_ANAMON_MDU_FUNC_137		(Settbl)aMon_other									// 137 PAL1ピックアップﾟ電流
#define		DEF_ANAMON_MDU_FUNC_138		(Settbl)aMon_other									// 138 PAL1時限設定電流
#define		DEF_ANAMON_MDU_FUNC_139		(Settbl)aMon_other									// 139 PAL1動作時間
#define		DEF_ANAMON_MDU_FUNC_140		(Settbl)aMon_other									// 140 PAL2ピックアップﾟ電流
#define		DEF_ANAMON_MDU_FUNC_141		(Settbl)aMon_other									// 141 PAL2時限設定電流
#define		DEF_ANAMON_MDU_FUNC_142		(Settbl)aMon_other									// 142 PAL2動作時間
#define		DEF_ANAMON_MDU_FUNC_143		(Settbl)aMon_other									// 143 エラー情報
#define		DEF_ANAMON_MDU_FUNC_144		(Settbl)dummy_err									// 144 未使用
#define		DEF_ANAMON_MDU_FUNC_145		(Settbl)aMon_i9h_max								// 145 9次高調波電流最大値
#define		DEF_ANAMON_MDU_FUNC_146		(Settbl)aMon_i9h_max_year							// 146 上記発生年
#define		DEF_ANAMON_MDU_FUNC_147		(Settbl)aMon_other									// 147 上記発生月日
#define		DEF_ANAMON_MDU_FUNC_148		(Settbl)aMon_other									// 148 上記発生時分
#define		DEF_ANAMON_MDU_FUNC_149		(Settbl)aMon_i11h_max								// 149 11次高調波電流最大値
#define		DEF_ANAMON_MDU_FUNC_150		(Settbl)aMon_i11h_max_year							// 150 上記発生年
#define		DEF_ANAMON_MDU_FUNC_151		(Settbl)aMon_other									// 151 上記発生月日
#define		DEF_ANAMON_MDU_FUNC_152		(Settbl)aMon_other									// 152 上記発生時分
#define		DEF_ANAMON_MDU_FUNC_153		(Settbl)aMon_i13h_max								// 153 13次高調波電流最大値
#define		DEF_ANAMON_MDU_FUNC_154		(Settbl)aMon_i13h_max_year							// 154 上記発生年
#define		DEF_ANAMON_MDU_FUNC_155		(Settbl)aMon_other									// 155 上記発生月日
#define		DEF_ANAMON_MDU_FUNC_156		(Settbl)aMon_other									// 156 上記発生時分
#define		DEF_ANAMON_MDU_FUNC_157		(Settbl)aMon_i15h_max								// 157 15次高調波電流最大値
#define		DEF_ANAMON_MDU_FUNC_158		(Settbl)aMon_i15h_max_year							// 158 上記発生年
#define		DEF_ANAMON_MDU_FUNC_159		(Settbl)aMon_other									// 159 上記発生月日
#define		DEF_ANAMON_MDU_FUNC_160		(Settbl)aMon_other									// 160 上記発生時分
#define		DEF_ANAMON_MDU_FUNC_161		(Settbl)aMon_i17h_max								// 161 17次高調波電流最大値
#define		DEF_ANAMON_MDU_FUNC_162		(Settbl)aMon_i17h_max_year							// 162 上記発生年
#define		DEF_ANAMON_MDU_FUNC_163		(Settbl)aMon_other									// 163 上記発生月日
#define		DEF_ANAMON_MDU_FUNC_164		(Settbl)aMon_other									// 164 上記発生時分
#define		DEF_ANAMON_MDU_FUNC_165		(Settbl)aMon_i19h_max								// 165 19次高調波電流最大値
#define		DEF_ANAMON_MDU_FUNC_166		(Settbl)aMon_i19h_max_year							// 166 上記発生年
#define		DEF_ANAMON_MDU_FUNC_167		(Settbl)aMon_other									// 167 上記発生月日
#define		DEF_ANAMON_MDU_FUNC_168		(Settbl)aMon_other									// 168 上記発生時分
#define		DEF_ANAMON_MDU_FUNC_169		(Settbl)aMon_igh_data								// 169 高調波含有漏洩電流現在値
#define		DEF_ANAMON_MDU_FUNC_170		(Settbl)aMon_ighd_data								// 170 高調波含有漏洩電流デマンド値
#define		DEF_ANAMON_MDU_FUNC_171		(Settbl)aMon_ighd_max								// 171 高調波含有漏洩電流デマンド最大値
#define		DEF_ANAMON_MDU_FUNC_172		(Settbl)aMon_ighd_max_year							// 172 上記発生年
#define		DEF_ANAMON_MDU_FUNC_173		(Settbl)aMon_other									// 173 上記発生月日
#define		DEF_ANAMON_MDU_FUNC_174		(Settbl)aMon_other									// 174 上記発生時分
#define		DEF_ANAMON_MDU_FUNC_175		(Settbl)aMon_ih_data1								// 175 1相基本波電流現在値
#define		DEF_ANAMON_MDU_FUNC_176		(Settbl)aMon_ih_data2								// 176 2相基本波電流現在値
#define		DEF_ANAMON_MDU_FUNC_177		(Settbl)aMon_ih_data3								// 177 3相基本波電流現在値
#define		DEF_ANAMON_MDU_FUNC_178		(Settbl)aMon_ih_datan								// 178 N相基本波電流現在値
#define		DEF_ANAMON_MDU_FUNC_179		(Settbl)aMon_i1h_max								// 179 基本波電流最大値
#define		DEF_ANAMON_MDU_FUNC_180		(Settbl)aMon_other									// 180 過電流引きはずし設定情報
#define		DEF_ANAMON_MDU_FUNC_181		(Settbl)aMon_other									// 181 STDピックアップﾟ電流
#define		DEF_ANAMON_MDU_FUNC_182		(Settbl)aMon_other									// 182 STD動作時間
#define		DEF_ANAMON_MDU_FUNC_183		(Settbl)aMon_other									// 183 GFRピックアップ電流
#define		DEF_ANAMON_MDU_FUNC_184		(Settbl)aMon_other									// 184 GFR動作時間
#define		DEF_ANAMON_MDU_FUNC_185		(Settbl)aMon_other									// 185 LTD時限設定電流
#define		DEF_ANAMON_MDU_FUNC_186		(Settbl)aMon_other									// 186 LTD動作時間
#define		DEF_ANAMON_MDU_FUNC_187		(Settbl)dummy_err									// 187 未使用
#define		DEF_ANAMON_MDU_FUNC_188		(Settbl)aMon_iah_max								// 188 総合高調波電流デマンド最大値
#define		DEF_ANAMON_MDU_FUNC_189		(Settbl)aMon_iah_max_year							// 189 上記発生年
#define		DEF_ANAMON_MDU_FUNC_190		(Settbl)aMon_other									// 190 上記発生月日
#define		DEF_ANAMON_MDU_FUNC_191		(Settbl)aMon_other									// 191 上記発生時分
#define		DEF_ANAMON_MDU_FUNC_192		(Settbl)dummy_err									// 192 未使用
#define		DEF_ANAMON_MDU_FUNC_193		(Settbl)dummy_err									// 193 未使用
#define		DEF_ANAMON_MDU_FUNC_194		(Settbl)aMon_iahd_data1								// 194 1相総合高調波電流デマンド値
#define		DEF_ANAMON_MDU_FUNC_195		(Settbl)aMon_iahd_data2								// 195 2相総合高調波電流デマンド値
#define		DEF_ANAMON_MDU_FUNC_196		(Settbl)aMon_iahd_data3								// 196 3相総合高調波電流デマンド値
#define		DEF_ANAMON_MDU_FUNC_197		(Settbl)aMon_iahd_datan								// 197 N相総合高調波電流デマンド値
#define		DEF_ANAMON_MDU_FUNC_198		(Settbl)aMon_iah_data1								// 198 1相総合高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_199		(Settbl)aMon_iah_data2								// 199 2相総合高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_200		(Settbl)aMon_iah_data3								// 200 3相総合高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_201		(Settbl)aMon_iah_datan								// 201 N相総合高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_202		(Settbl)aMon_ih_data13								// 202 1相3次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_203		(Settbl)aMon_ih_data15								// 203 1相5次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_204		(Settbl)aMon_ih_data17								// 204 1相7次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_205		(Settbl)aMon_ih_data23								// 205 2相3次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_206		(Settbl)aMon_ih_data25								// 206 2相5次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_207		(Settbl)aMon_ih_data27								// 207 2相7次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_208		(Settbl)aMon_ih_data33								// 208 3相3次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_209		(Settbl)aMon_ih_data35								// 209 3相5次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_210		(Settbl)aMon_ih_data37								// 210 3相7次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_211		(Settbl)aMon_ih_datan3								// 211 N相3次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_212		(Settbl)aMon_ih_datan5								// 212 N相5次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_213		(Settbl)aMon_ih_datan7								// 213 N相7次高調波電流現在値
#define		DEF_ANAMON_MDU_FUNC_214		(Settbl)aMon_i3h_max								// 214 3次高調波電流最大値
#define		DEF_ANAMON_MDU_FUNC_215		(Settbl)aMon_i3h_max_year							// 215 上記発生年
#define		DEF_ANAMON_MDU_FUNC_216		(Settbl)aMon_other									// 216 上記発生月日
#define		DEF_ANAMON_MDU_FUNC_217		(Settbl)aMon_other									// 217 上記発生時分
#define		DEF_ANAMON_MDU_FUNC_218		(Settbl)aMon_i5h_max								// 218 5次高調波電流最大値
#define		DEF_ANAMON_MDU_FUNC_219		(Settbl)aMon_i5h_max_year							// 219 上記発生年
#define		DEF_ANAMON_MDU_FUNC_220		(Settbl)aMon_other									// 220 上記発生月日
#define		DEF_ANAMON_MDU_FUNC_221		(Settbl)aMon_other									// 221 上記発生時分
#define		DEF_ANAMON_MDU_FUNC_222		(Settbl)aMon_i7h_max								// 222 7次高調波電流最大値
#define		DEF_ANAMON_MDU_FUNC_223		(Settbl)aMon_i7h_max_year							// 223 上記発生年
#define		DEF_ANAMON_MDU_FUNC_224		(Settbl)aMon_other									// 224 上記発生月日
#define		DEF_ANAMON_MDU_FUNC_225		(Settbl)aMon_other									// 225 上記発生時分
#define		DEF_ANAMON_MDU_FUNC_226		(Settbl)aMon_other									// 226 未使用（電力デマンド最小値）△ 
#define		DEF_ANAMON_MDU_FUNC_227		(Settbl)dummy_err									// 227 未使用
#define		DEF_ANAMON_MDU_FUNC_228		(Settbl)dummy_err									// 228 未使用
#define		DEF_ANAMON_MDU_FUNC_229		(Settbl)dummy_err									// 229 未使用
#define		DEF_ANAMON_MDU_FUNC_230		(Settbl)aMon_other									// 230 未使用（漏洩電流デマンド最小値）△ 
#define		DEF_ANAMON_MDU_FUNC_231		(Settbl)dummy_err									// 231 未使用
#define		DEF_ANAMON_MDU_FUNC_232		(Settbl)dummy_err									// 232 未使用
#define		DEF_ANAMON_MDU_FUNC_233		(Settbl)dummy_err									// 233 未使用
#define		DEF_ANAMON_MDU_FUNC_234		(Settbl)aMon_other									// 234 未使用（高調波含有漏洩電流デマンド最小値）△ 
#define		DEF_ANAMON_MDU_FUNC_235		(Settbl)aMon_other									// 235 アラーム設定情報
#define		DEF_ANAMON_MDU_FUNC_236		(Settbl)aMon_other									// 236 電流デマンド設定値
#define		DEF_ANAMON_MDU_FUNC_237		(Settbl)aMon_other									// 237 電流デマンド時限設定
#define		DEF_ANAMON_MDU_FUNC_238		(Settbl)aMon_other									// 238 不平衡アラーム設定
#define		DEF_ANAMON_MDU_FUNC_239		(Settbl)aMon_other									// 239 不平衡アラーム動作時間
#define		DEF_ANAMON_MDU_FUNC_240		(Settbl)aMon_other									// 240 欠相アラーム設定
#define		DEF_ANAMON_MDU_FUNC_241		(Settbl)aMon_other									// 241 欠相アラーム動作時間
#define		DEF_ANAMON_MDU_FUNC_242		(Settbl)aMon_other									// 242 TALピックアップ温度
#define		DEF_ANAMON_MDU_FUNC_243		(Settbl)aMon_other									// 243 TAL動作時間
#define		DEF_ANAMON_MDU_FUNC_244		(Settbl)aMon_other									// 244 EPAL感度電流
#define		DEF_ANAMON_MDU_FUNC_245		(Settbl)aMon_other									// 245 EPAL動作時間
#define		DEF_ANAMON_MDU_FUNC_246		(Settbl)dummy_err									// 246 未使用
#define		DEF_ANAMON_MDU_FUNC_247		(Settbl)aMon_wh_data								// 247 電力現在値（小数2桁、3桁）
#define		DEF_ANAMON_MDU_FUNC_248		(Settbl)dummy_err									// 248 未使用
#define		DEF_ANAMON_MDU_FUNC_249		(Settbl)dummy_err									// 249 未使用
#define		DEF_ANAMON_MDU_FUNC_250		(Settbl)dummy_err									// 250 未使用
#define		DEF_ANAMON_MDU_FUNC_251		(Settbl)aMon_varh_data								// 251 無効電力現在値（小数2桁、3桁）
#define		DEF_ANAMON_MDU_FUNC_252		(Settbl)dummy_err									// 252 未使用
#define		DEF_ANAMON_MDU_FUNC_253		(Settbl)dummy_err									// 253 未使用
#define		DEF_ANAMON_MDU_FUNC_254		(Settbl)aMon_other									// 254 B/NET接続有無設定値
#define		DEF_ANAMON_MDU_FUNC_255		(Settbl)aMon_other									// 255 上下限監視要否設定値

// アナログモニタコマンド MDU以外時処理モジュール 
#define		DEF_ANAMON_NONMDU_FUNC_000	DEF_ANAMON_MDU_FUNC_000								// 000 未使用

#define		DEF_ANAMON_NONMDU_FUNC_001	DEF_ANAMON_MDU_FUNC_001								// 001 事故電流
#define		DEF_ANAMON_NONMDU_FUNC_002	(Settbl)aMon_i_data1_nonmdu							// 002 1相電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_003	(Settbl)aMon_i_data2_nonmdu							// 003 2相電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_004	(Settbl)aMon_i_data3_nonmdu							// 004 3相電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_005	(Settbl)aMon_i_datan_nonmdu							// 005 N相電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_006	DEF_ANAMON_MDU_FUNC_006								// 006 1-2相間電圧現在値
#define		DEF_ANAMON_NONMDU_FUNC_007	DEF_ANAMON_MDU_FUNC_007								// 007 2-3相間電圧現在値
#define		DEF_ANAMON_NONMDU_FUNC_008	DEF_ANAMON_MDU_FUNC_008								// 008 3-1相間電圧現在値
#define		DEF_ANAMON_NONMDU_FUNC_009	DEF_ANAMON_MDU_FUNC_009								// 009 未使用
#define		DEF_ANAMON_NONMDU_FUNC_010	DEF_ANAMON_MDU_FUNC_010								// 010 未使用
#define		DEF_ANAMON_NONMDU_FUNC_011	DEF_ANAMON_MDU_FUNC_011								// 011 漏洩電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_012	DEF_ANAMON_MDU_FUNC_012								// 012 漏洩電流デマンド値
#define		DEF_ANAMON_NONMDU_FUNC_013	DEF_ANAMON_MDU_FUNC_013								// 013 漏洩電流デマンド最大値
#define		DEF_ANAMON_NONMDU_FUNC_014	DEF_ANAMON_MDU_FUNC_014								// 014 上記発生年
#define		DEF_ANAMON_NONMDU_FUNC_015	DEF_ANAMON_MDU_FUNC_015								// 015 上記発生月日
#define		DEF_ANAMON_NONMDU_FUNC_016	DEF_ANAMON_MDU_FUNC_016								// 016 上記発生時分
#define		DEF_ANAMON_NONMDU_FUNC_017	DEF_ANAMON_MDU_FUNC_017								// 017 電流デマンド最大値
#define		DEF_ANAMON_NONMDU_FUNC_018	DEF_ANAMON_MDU_FUNC_018								// 018 上記発生年
#define		DEF_ANAMON_NONMDU_FUNC_019	DEF_ANAMON_MDU_FUNC_019								// 019 上記発生月日
#define		DEF_ANAMON_NONMDU_FUNC_020	DEF_ANAMON_MDU_FUNC_020								// 020 上記発生時分
#define		DEF_ANAMON_NONMDU_FUNC_021	DEF_ANAMON_MDU_FUNC_021								// 021 電力現在値
#define		DEF_ANAMON_NONMDU_FUNC_022	DEF_ANAMON_MDU_FUNC_022								// 022 電力デマンド値
#define		DEF_ANAMON_NONMDU_FUNC_023	DEF_ANAMON_MDU_FUNC_023								// 023 電力デマンド最大値
#define		DEF_ANAMON_NONMDU_FUNC_024	DEF_ANAMON_MDU_FUNC_024								// 024 上記発生年
#define		DEF_ANAMON_NONMDU_FUNC_025	DEF_ANAMON_MDU_FUNC_025								// 025 上記発生年月
#define		DEF_ANAMON_NONMDU_FUNC_026	DEF_ANAMON_MDU_FUNC_026								// 026 上記発生時分
#define		DEF_ANAMON_NONMDU_FUNC_027	DEF_ANAMON_MDU_FUNC_027								// 027 力率
#define		DEF_ANAMON_NONMDU_FUNC_028	DEF_ANAMON_MDU_FUNC_028								// 028 機種設定値（遮断器種別）
#define		DEF_ANAMON_NONMDU_FUNC_029	DEF_ANAMON_MDU_FUNC_029								// 029 CT定格設定値（CT定格電流）
#define		DEF_ANAMON_NONMDU_FUNC_030	DEF_ANAMON_MDU_FUNC_030								// 030 極数設定値（極数）
#define		DEF_ANAMON_NONMDU_FUNC_031	DEF_ANAMON_MDU_FUNC_031								// 031 感度電流設定値（漏電最大定格感度電流値）
#define		DEF_ANAMON_NONMDU_FUNC_032	DEF_ANAMON_MDU_FUNC_032								// 032 デマンド時限
#define		DEF_ANAMON_NONMDU_FUNC_033	DEF_ANAMON_MDU_FUNC_033								// 033 EPAL設定値（EPAL感度電流）
#define		DEF_ANAMON_NONMDU_FUNC_034	DEF_ANAMON_MDU_FUNC_034								// 034 アナログch設定値1
#define		DEF_ANAMON_NONMDU_FUNC_035	DEF_ANAMON_MDU_FUNC_035								// 035 アナログch設定値2
#define		DEF_ANAMON_NONMDU_FUNC_036	DEF_ANAMON_MDU_FUNC_036								// 036 警報リセット方式設定値（警報保持方式）
#define		DEF_ANAMON_NONMDU_FUNC_037	DEF_ANAMON_MDU_FUNC_037								// 037 相線式
#define		DEF_ANAMON_NONMDU_FUNC_038	DEF_ANAMON_MDU_FUNC_038								// 038 本体アンペアフレーム
#define		DEF_ANAMON_NONMDU_FUNC_039	DEF_ANAMON_MDU_FUNC_039								// 039 本体設定定格電流
#define		DEF_ANAMON_NONMDU_FUNC_040	DEF_ANAMON_MDU_FUNC_040								// 040 PALピックアップ設定値（PAL1ピックアップ電流）
#define		DEF_ANAMON_NONMDU_FUNC_041	DEF_ANAMON_MDU_FUNC_041								// 041 用途別種別
#define		DEF_ANAMON_NONMDU_FUNC_042	DEF_ANAMON_MDU_FUNC_042								// 042 未使用
#define		DEF_ANAMON_NONMDU_FUNC_043	DEF_ANAMON_MDU_FUNC_043								// 043 未使用
#define		DEF_ANAMON_NONMDU_FUNC_044	DEF_ANAMON_MDU_FUNC_044								// 044 相切替設定値(1-3相接続)
#define		DEF_ANAMON_NONMDU_FUNC_045	DEF_ANAMON_MDU_FUNC_045								// 045 本体開閉回数
#define		DEF_ANAMON_NONMDU_FUNC_046	DEF_ANAMON_MDU_FUNC_046								// 046 本体トリップ回数
#define		DEF_ANAMON_NONMDU_FUNC_047	DEF_ANAMON_MDU_FUNC_047								// 047 未使用
#define		DEF_ANAMON_NONMDU_FUNC_048	DEF_ANAMON_MDU_FUNC_048								// 048 未使用
#define		DEF_ANAMON_NONMDU_FUNC_049	DEF_ANAMON_MDU_FUNC_049								// 049 未使用
#define		DEF_ANAMON_NONMDU_FUNC_050	DEF_ANAMON_MDU_FUNC_050								// 050 未使用
#define		DEF_ANAMON_NONMDU_FUNC_051	DEF_ANAMON_MDU_FUNC_051								// 051 未使用
#define		DEF_ANAMON_NONMDU_FUNC_052	DEF_ANAMON_MDU_FUNC_052								// 052 無効電力現在値
#define		DEF_ANAMON_NONMDU_FUNC_053	DEF_ANAMON_MDU_FUNC_053								// 053 未使用
#define		DEF_ANAMON_NONMDU_FUNC_054	DEF_ANAMON_MDU_FUNC_054								// 054 未使用
#define		DEF_ANAMON_NONMDU_FUNC_055	DEF_ANAMON_MDU_FUNC_055								// 055 力率最大値
#define		DEF_ANAMON_NONMDU_FUNC_056	DEF_ANAMON_MDU_FUNC_056								// 056 未使用（力率最小値）△ 
#define		DEF_ANAMON_NONMDU_FUNC_057	DEF_ANAMON_MDU_FUNC_057								// 057 電流現在平均値
#define		DEF_ANAMON_NONMDU_FUNC_058	(Settbl)aMon_iap_max_data_nonmdu					// 058 電流現在最大値
#define		DEF_ANAMON_NONMDU_FUNC_059	DEF_ANAMON_MDU_FUNC_059								// 059 1相電流デマンド値
#define		DEF_ANAMON_NONMDU_FUNC_060	DEF_ANAMON_MDU_FUNC_060								// 060 2相電流デマンド値
#define		DEF_ANAMON_NONMDU_FUNC_061	DEF_ANAMON_MDU_FUNC_061								// 061 3相電流デマンド値
#define		DEF_ANAMON_NONMDU_FUNC_062	DEF_ANAMON_MDU_FUNC_062								// 062 N相電流デマンド値
#define		DEF_ANAMON_NONMDU_FUNC_063	DEF_ANAMON_MDU_FUNC_063								// 063 最大相電流デマンド現在値
#define		DEF_ANAMON_NONMDU_FUNC_064	DEF_ANAMON_MDU_FUNC_064								// 064 未使用（電流デマンド最小値）△ 
#define		DEF_ANAMON_NONMDU_FUNC_065	DEF_ANAMON_MDU_FUNC_065								// 065 未使用
#define		DEF_ANAMON_NONMDU_FUNC_066	DEF_ANAMON_MDU_FUNC_066								// 066 電圧最大値発生年
#define		DEF_ANAMON_NONMDU_FUNC_067	DEF_ANAMON_MDU_FUNC_067								// 067 電圧最大値発生月日
#define		DEF_ANAMON_NONMDU_FUNC_068	DEF_ANAMON_MDU_FUNC_068								// 068 電圧最大値発生時分
#define		DEF_ANAMON_NONMDU_FUNC_069	DEF_ANAMON_MDU_FUNC_069								// 069 周波数
#define		DEF_ANAMON_NONMDU_FUNC_070	DEF_ANAMON_MDU_FUNC_070								// 070 未使用
#define		DEF_ANAMON_NONMDU_FUNC_071	DEF_ANAMON_MDU_FUNC_071								// 071 未使用
#define		DEF_ANAMON_NONMDU_FUNC_072	DEF_ANAMON_MDU_FUNC_072								// 072 未使用 △ 
#define		DEF_ANAMON_NONMDU_FUNC_073	DEF_ANAMON_MDU_FUNC_073								// 073 未使用 △ 
#define		DEF_ANAMON_NONMDU_FUNC_074	DEF_ANAMON_MDU_FUNC_074								// 074 未使用
#define		DEF_ANAMON_NONMDU_FUNC_075	DEF_ANAMON_MDU_FUNC_075								// 075 未使用
#define		DEF_ANAMON_NONMDU_FUNC_076	DEF_ANAMON_MDU_FUNC_076								// 076 未使用
#define		DEF_ANAMON_NONMDU_FUNC_077	DEF_ANAMON_MDU_FUNC_077								// 077 未使用
#define		DEF_ANAMON_NONMDU_FUNC_078	DEF_ANAMON_MDU_FUNC_078								// 078 無効電力デマンド値
#define		DEF_ANAMON_NONMDU_FUNC_079	DEF_ANAMON_MDU_FUNC_079								// 079 無効電力デマンド最大値
#define		DEF_ANAMON_NONMDU_FUNC_080	DEF_ANAMON_MDU_FUNC_080								// 080 上記発生年
#define		DEF_ANAMON_NONMDU_FUNC_081	DEF_ANAMON_MDU_FUNC_081								// 081 上記発生年月
#define		DEF_ANAMON_NONMDU_FUNC_082	DEF_ANAMON_MDU_FUNC_082								// 082 上記発生時分
#define		DEF_ANAMON_NONMDU_FUNC_083	DEF_ANAMON_MDU_FUNC_083								// 083 未使用
#define		DEF_ANAMON_NONMDU_FUNC_084	DEF_ANAMON_MDU_FUNC_084								// 084 未使用
#define		DEF_ANAMON_NONMDU_FUNC_085	DEF_ANAMON_MDU_FUNC_085								// 085 未使用
#define		DEF_ANAMON_NONMDU_FUNC_086	DEF_ANAMON_MDU_FUNC_086								// 086 1-N相間電圧現在値
#define		DEF_ANAMON_NONMDU_FUNC_087	DEF_ANAMON_MDU_FUNC_087								// 087 2-N相間電圧現在値
#define		DEF_ANAMON_NONMDU_FUNC_088	DEF_ANAMON_MDU_FUNC_088								// 088 3-N相間電圧現在値
#define		DEF_ANAMON_NONMDU_FUNC_089	DEF_ANAMON_MDU_FUNC_089								// 089 電圧現在平均値
#define		DEF_ANAMON_NONMDU_FUNC_090	DEF_ANAMON_MDU_FUNC_090								// 090 電圧最大値
#define		DEF_ANAMON_NONMDU_FUNC_091	DEF_ANAMON_MDU_FUNC_091								// 091 未使用
#define		DEF_ANAMON_NONMDU_FUNC_092	DEF_ANAMON_MDU_FUNC_092								// 092 未使用
#define		DEF_ANAMON_NONMDU_FUNC_093	DEF_ANAMON_MDU_FUNC_093								// 093 未使用
#define		DEF_ANAMON_NONMDU_FUNC_094	DEF_ANAMON_MDU_FUNC_094								// 094 未使用（電圧最小値）△ 
#define		DEF_ANAMON_NONMDU_FUNC_095	DEF_ANAMON_MDU_FUNC_095								// 095 未使用
#define		DEF_ANAMON_NONMDU_FUNC_096	DEF_ANAMON_MDU_FUNC_096								// 096 未使用
#define		DEF_ANAMON_NONMDU_FUNC_097	DEF_ANAMON_MDU_FUNC_097								// 097 未使用
#define		DEF_ANAMON_NONMDU_FUNC_098	DEF_ANAMON_MDU_FUNC_098								// 098 未使用
#define		DEF_ANAMON_NONMDU_FUNC_099	DEF_ANAMON_MDU_FUNC_099								// 099 未使用
#define		DEF_ANAMON_NONMDU_FUNC_100	DEF_ANAMON_MDU_FUNC_100								// 100 1相9次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_101	DEF_ANAMON_MDU_FUNC_101								// 101 1相11次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_102	DEF_ANAMON_MDU_FUNC_102								// 102 1相13次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_103	DEF_ANAMON_MDU_FUNC_103								// 103 1相15次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_104	DEF_ANAMON_MDU_FUNC_104								// 104 1相17次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_105	DEF_ANAMON_MDU_FUNC_105								// 105 1相19次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_106	DEF_ANAMON_MDU_FUNC_106								// 106 2相9次高調波電流現在値 
#define		DEF_ANAMON_NONMDU_FUNC_107	DEF_ANAMON_MDU_FUNC_107								// 107 2相11次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_108	DEF_ANAMON_MDU_FUNC_108								// 108 2相13次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_109	DEF_ANAMON_MDU_FUNC_109								// 109 2相15次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_110	DEF_ANAMON_MDU_FUNC_110								// 110 2相17次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_111	DEF_ANAMON_MDU_FUNC_111								// 111 2相19次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_112	DEF_ANAMON_MDU_FUNC_112								// 112 未使用
#define		DEF_ANAMON_NONMDU_FUNC_113	DEF_ANAMON_MDU_FUNC_113								// 113 3相9次高調波電流現在値 
#define		DEF_ANAMON_NONMDU_FUNC_114	DEF_ANAMON_MDU_FUNC_114								// 114 3相11次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_115	DEF_ANAMON_MDU_FUNC_115								// 115 3相13次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_116	DEF_ANAMON_MDU_FUNC_116								// 116 3相15次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_117	DEF_ANAMON_MDU_FUNC_117								// 117 3相17次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_118	DEF_ANAMON_MDU_FUNC_118								// 118 3相19次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_119	DEF_ANAMON_MDU_FUNC_119								// 119 N相9次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_120	DEF_ANAMON_MDU_FUNC_120								// 120 N相11次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_121	DEF_ANAMON_MDU_FUNC_121								// 121 N相13次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_122	DEF_ANAMON_MDU_FUNC_122								// 122 N相15次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_123	DEF_ANAMON_MDU_FUNC_123								// 123 N相17次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_124	DEF_ANAMON_MDU_FUNC_124								// 124 N相19次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_125	DEF_ANAMON_MDU_FUNC_125								// 125 未使用
#define		DEF_ANAMON_NONMDU_FUNC_126	DEF_ANAMON_MDU_FUNC_126								// 126 未使用
#define		DEF_ANAMON_NONMDU_FUNC_127	DEF_ANAMON_MDU_FUNC_127								// 127 未使用
#define		DEF_ANAMON_NONMDU_FUNC_128	DEF_ANAMON_MDU_FUNC_128								// 128 未使用
#define		DEF_ANAMON_NONMDU_FUNC_129	DEF_ANAMON_MDU_FUNC_129								// 129 未使用
#define		DEF_ANAMON_NONMDU_FUNC_130	DEF_ANAMON_MDU_FUNC_130								// 130 ETR機能有無
#define		DEF_ANAMON_NONMDU_FUNC_131	DEF_ANAMON_MDU_FUNC_131								// 131 設定電流
#define		DEF_ANAMON_NONMDU_FUNC_132	DEF_ANAMON_MDU_FUNC_132								// 132 瞬時引きはずし電流
#define		DEF_ANAMON_NONMDU_FUNC_133	DEF_ANAMON_MDU_FUNC_133								// 133 INST基準値
#define		DEF_ANAMON_NONMDU_FUNC_134	DEF_ANAMON_MDU_FUNC_134								// 134 漏電感度電流設定値
#define		DEF_ANAMON_NONMDU_FUNC_135	DEF_ANAMON_MDU_FUNC_135								// 135 漏電動作時間設定値
#define		DEF_ANAMON_NONMDU_FUNC_136	DEF_ANAMON_MDU_FUNC_136								// 136 プレアラーム設定情報
#define		DEF_ANAMON_NONMDU_FUNC_137	DEF_ANAMON_MDU_FUNC_137								// 137 PAL1ピックアップﾟ電流
#define		DEF_ANAMON_NONMDU_FUNC_138	DEF_ANAMON_MDU_FUNC_138								// 138 PAL1時限設定電流
#define		DEF_ANAMON_NONMDU_FUNC_139	DEF_ANAMON_MDU_FUNC_139								// 139 PAL1動作時間
#define		DEF_ANAMON_NONMDU_FUNC_140	DEF_ANAMON_MDU_FUNC_140								// 140 PAL2ピックアップﾟ電流
#define		DEF_ANAMON_NONMDU_FUNC_141	DEF_ANAMON_MDU_FUNC_141								// 141 PAL2時限設定電流
#define		DEF_ANAMON_NONMDU_FUNC_142	DEF_ANAMON_MDU_FUNC_142								// 142 PAL2動作時間
#define		DEF_ANAMON_NONMDU_FUNC_143	DEF_ANAMON_MDU_FUNC_143								// 143 エラー情報
#define		DEF_ANAMON_NONMDU_FUNC_144	DEF_ANAMON_MDU_FUNC_144								// 144 未使用
#define		DEF_ANAMON_NONMDU_FUNC_145	DEF_ANAMON_MDU_FUNC_145								// 145 9次高調波電流最大値
#define		DEF_ANAMON_NONMDU_FUNC_146	DEF_ANAMON_MDU_FUNC_146								// 146 上記発生年
#define		DEF_ANAMON_NONMDU_FUNC_147	DEF_ANAMON_MDU_FUNC_147								// 147 上記発生月日
#define		DEF_ANAMON_NONMDU_FUNC_148	DEF_ANAMON_MDU_FUNC_148								// 148 上記発生時分
#define		DEF_ANAMON_NONMDU_FUNC_149	DEF_ANAMON_MDU_FUNC_149								// 149 11次高調波電流最大値
#define		DEF_ANAMON_NONMDU_FUNC_150	DEF_ANAMON_MDU_FUNC_150								// 150 上記発生年
#define		DEF_ANAMON_NONMDU_FUNC_151	DEF_ANAMON_MDU_FUNC_151								// 151 上記発生月日
#define		DEF_ANAMON_NONMDU_FUNC_152	DEF_ANAMON_MDU_FUNC_152								// 152 上記発生時分
#define		DEF_ANAMON_NONMDU_FUNC_153	DEF_ANAMON_MDU_FUNC_153								// 153 13次高調波電流最大値
#define		DEF_ANAMON_NONMDU_FUNC_154	DEF_ANAMON_MDU_FUNC_154								// 154 上記発生年
#define		DEF_ANAMON_NONMDU_FUNC_155	DEF_ANAMON_MDU_FUNC_155								// 155 上記発生月日
#define		DEF_ANAMON_NONMDU_FUNC_156	DEF_ANAMON_MDU_FUNC_156								// 156 上記発生時分
#define		DEF_ANAMON_NONMDU_FUNC_157	DEF_ANAMON_MDU_FUNC_157								// 157 15次高調波電流最大値
#define		DEF_ANAMON_NONMDU_FUNC_158	DEF_ANAMON_MDU_FUNC_158								// 158 上記発生年
#define		DEF_ANAMON_NONMDU_FUNC_159	DEF_ANAMON_MDU_FUNC_159								// 159 上記発生月日
#define		DEF_ANAMON_NONMDU_FUNC_160	DEF_ANAMON_MDU_FUNC_160								// 160 上記発生時分
#define		DEF_ANAMON_NONMDU_FUNC_161	DEF_ANAMON_MDU_FUNC_161								// 161 17次高調波電流最大値
#define		DEF_ANAMON_NONMDU_FUNC_162	DEF_ANAMON_MDU_FUNC_162								// 162 上記発生年
#define		DEF_ANAMON_NONMDU_FUNC_163	DEF_ANAMON_MDU_FUNC_163								// 163 上記発生月日
#define		DEF_ANAMON_NONMDU_FUNC_164	DEF_ANAMON_MDU_FUNC_164								// 164 上記発生時分
#define		DEF_ANAMON_NONMDU_FUNC_165	DEF_ANAMON_MDU_FUNC_165								// 165 19次高調波電流最大値
#define		DEF_ANAMON_NONMDU_FUNC_166	DEF_ANAMON_MDU_FUNC_166								// 166 上記発生年
#define		DEF_ANAMON_NONMDU_FUNC_167	DEF_ANAMON_MDU_FUNC_167								// 167 上記発生月日
#define		DEF_ANAMON_NONMDU_FUNC_168	DEF_ANAMON_MDU_FUNC_168								// 168 上記発生時分
#define		DEF_ANAMON_NONMDU_FUNC_169	DEF_ANAMON_MDU_FUNC_169								// 169 高調波含有漏洩電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_170	DEF_ANAMON_MDU_FUNC_170								// 170 高調波含有漏洩電流デマンド値
#define		DEF_ANAMON_NONMDU_FUNC_171	DEF_ANAMON_MDU_FUNC_171								// 171 高調波含有漏洩電流デマンド最大値
#define		DEF_ANAMON_NONMDU_FUNC_172	DEF_ANAMON_MDU_FUNC_172								// 172 上記発生年
#define		DEF_ANAMON_NONMDU_FUNC_173	DEF_ANAMON_MDU_FUNC_173								// 173 上記発生月日
#define		DEF_ANAMON_NONMDU_FUNC_174	DEF_ANAMON_MDU_FUNC_174								// 174 上記発生時分
#define		DEF_ANAMON_NONMDU_FUNC_175	DEF_ANAMON_MDU_FUNC_175								// 175 1相基本波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_176	DEF_ANAMON_MDU_FUNC_176								// 176 2相基本波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_177	DEF_ANAMON_MDU_FUNC_177								// 177 3相基本波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_178	DEF_ANAMON_MDU_FUNC_178								// 178 N相基本波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_179	DEF_ANAMON_MDU_FUNC_179								// 179 基本波電流最大値
#define		DEF_ANAMON_NONMDU_FUNC_180	DEF_ANAMON_MDU_FUNC_180								// 180 過電流引きはずし設定情報
#define		DEF_ANAMON_NONMDU_FUNC_181	DEF_ANAMON_MDU_FUNC_181								// 181 STDピックアップﾟ電流
#define		DEF_ANAMON_NONMDU_FUNC_182	DEF_ANAMON_MDU_FUNC_182								// 182 STD動作時間
#define		DEF_ANAMON_NONMDU_FUNC_183	DEF_ANAMON_MDU_FUNC_183								// 183 GFRピックアップ電流
#define		DEF_ANAMON_NONMDU_FUNC_184	DEF_ANAMON_MDU_FUNC_184								// 184 GFR動作時間
#define		DEF_ANAMON_NONMDU_FUNC_185	DEF_ANAMON_MDU_FUNC_185								// 185 LTD時限設定電流
#define		DEF_ANAMON_NONMDU_FUNC_186	DEF_ANAMON_MDU_FUNC_186								// 186 LTD動作時間
#define		DEF_ANAMON_NONMDU_FUNC_187	DEF_ANAMON_MDU_FUNC_187								// 187 未使用
#define		DEF_ANAMON_NONMDU_FUNC_188	DEF_ANAMON_MDU_FUNC_188								// 188 総合高調波電流デマンド最大値
#define		DEF_ANAMON_NONMDU_FUNC_189	DEF_ANAMON_MDU_FUNC_189								// 189 上記発生年
#define		DEF_ANAMON_NONMDU_FUNC_190	DEF_ANAMON_MDU_FUNC_190								// 190 上記発生月日
#define		DEF_ANAMON_NONMDU_FUNC_191	DEF_ANAMON_MDU_FUNC_191								// 191 上記発生時分
#define		DEF_ANAMON_NONMDU_FUNC_192	DEF_ANAMON_MDU_FUNC_192								// 192 未使用
#define		DEF_ANAMON_NONMDU_FUNC_193	DEF_ANAMON_MDU_FUNC_193								// 193 未使用
#define		DEF_ANAMON_NONMDU_FUNC_194	DEF_ANAMON_MDU_FUNC_194								// 194 1相総合高調波電流デマンド値
#define		DEF_ANAMON_NONMDU_FUNC_195	DEF_ANAMON_MDU_FUNC_195								// 195 2相総合高調波電流デマンド値
#define		DEF_ANAMON_NONMDU_FUNC_196	DEF_ANAMON_MDU_FUNC_196								// 196 3相総合高調波電流デマンド値
#define		DEF_ANAMON_NONMDU_FUNC_197	DEF_ANAMON_MDU_FUNC_197								// 197 N相総合高調波電流デマンド値
#define		DEF_ANAMON_NONMDU_FUNC_198	DEF_ANAMON_MDU_FUNC_198								// 198 1相総合高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_199	DEF_ANAMON_MDU_FUNC_199								// 199 2相総合高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_200	DEF_ANAMON_MDU_FUNC_200								// 200 3相総合高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_201	DEF_ANAMON_MDU_FUNC_201								// 201 N相総合高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_202	DEF_ANAMON_MDU_FUNC_202								// 202 1相3次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_203	DEF_ANAMON_MDU_FUNC_203								// 203 1相5次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_204	DEF_ANAMON_MDU_FUNC_204								// 204 1相7次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_205	DEF_ANAMON_MDU_FUNC_205								// 205 2相3次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_206	DEF_ANAMON_MDU_FUNC_206								// 206 2相5次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_207	DEF_ANAMON_MDU_FUNC_207								// 207 2相7次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_208	DEF_ANAMON_MDU_FUNC_208								// 208 3相3次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_209	DEF_ANAMON_MDU_FUNC_209								// 209 3相5次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_210	DEF_ANAMON_MDU_FUNC_210								// 210 3相7次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_211	DEF_ANAMON_MDU_FUNC_211								// 211 N相3次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_212	DEF_ANAMON_MDU_FUNC_212								// 212 N相5次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_213	DEF_ANAMON_MDU_FUNC_213								// 213 N相7次高調波電流現在値
#define		DEF_ANAMON_NONMDU_FUNC_214	DEF_ANAMON_MDU_FUNC_214								// 214 3次高調波電流最大値
#define		DEF_ANAMON_NONMDU_FUNC_215	DEF_ANAMON_MDU_FUNC_215								// 215 上記発生年
#define		DEF_ANAMON_NONMDU_FUNC_216	DEF_ANAMON_MDU_FUNC_216								// 216 上記発生月日
#define		DEF_ANAMON_NONMDU_FUNC_217	DEF_ANAMON_MDU_FUNC_217								// 217 上記発生時分
#define		DEF_ANAMON_NONMDU_FUNC_218	DEF_ANAMON_MDU_FUNC_218								// 218 5次高調波電流最大値
#define		DEF_ANAMON_NONMDU_FUNC_219	DEF_ANAMON_MDU_FUNC_219								// 219 上記発生年
#define		DEF_ANAMON_NONMDU_FUNC_220	DEF_ANAMON_MDU_FUNC_220								// 220 上記発生月日
#define		DEF_ANAMON_NONMDU_FUNC_221	DEF_ANAMON_MDU_FUNC_221								// 221 上記発生時分
#define		DEF_ANAMON_NONMDU_FUNC_222	DEF_ANAMON_MDU_FUNC_222								// 222 7次高調波電流最大値
#define		DEF_ANAMON_NONMDU_FUNC_223	DEF_ANAMON_MDU_FUNC_223								// 223 上記発生年
#define		DEF_ANAMON_NONMDU_FUNC_224	DEF_ANAMON_MDU_FUNC_224								// 224 上記発生月日
#define		DEF_ANAMON_NONMDU_FUNC_225	DEF_ANAMON_MDU_FUNC_225								// 225 上記発生時分
#define		DEF_ANAMON_NONMDU_FUNC_226	DEF_ANAMON_MDU_FUNC_226								// 226 未使用（電力デマンド最小値）△ 
#define		DEF_ANAMON_NONMDU_FUNC_227	DEF_ANAMON_MDU_FUNC_227								// 227 未使用
#define		DEF_ANAMON_NONMDU_FUNC_228	DEF_ANAMON_MDU_FUNC_228								// 228 未使用
#define		DEF_ANAMON_NONMDU_FUNC_229	DEF_ANAMON_MDU_FUNC_229								// 229 未使用
#define		DEF_ANAMON_NONMDU_FUNC_230	DEF_ANAMON_MDU_FUNC_230								// 230 未使用（漏洩電流デマンド最小値）△ 
#define		DEF_ANAMON_NONMDU_FUNC_231	DEF_ANAMON_MDU_FUNC_231								// 231 未使用
#define		DEF_ANAMON_NONMDU_FUNC_232	DEF_ANAMON_MDU_FUNC_232								// 232 未使用
#define		DEF_ANAMON_NONMDU_FUNC_233	DEF_ANAMON_MDU_FUNC_233								// 233 未使用
#define		DEF_ANAMON_NONMDU_FUNC_234	DEF_ANAMON_MDU_FUNC_234								// 234 未使用（高調波含有漏洩電流デマンド最小値）△ 
#define		DEF_ANAMON_NONMDU_FUNC_235	DEF_ANAMON_MDU_FUNC_235								// 235 アラーム設定情報
#define		DEF_ANAMON_NONMDU_FUNC_236	DEF_ANAMON_MDU_FUNC_236								// 236 電流デマンド設定値
#define		DEF_ANAMON_NONMDU_FUNC_237	DEF_ANAMON_MDU_FUNC_237								// 237 電流デマンド時限設定
#define		DEF_ANAMON_NONMDU_FUNC_238	DEF_ANAMON_MDU_FUNC_238								// 238 不平衡アラーム設定
#define		DEF_ANAMON_NONMDU_FUNC_239	DEF_ANAMON_MDU_FUNC_239								// 239 不平衡アラーム動作時間
#define		DEF_ANAMON_NONMDU_FUNC_240	DEF_ANAMON_MDU_FUNC_240								// 240 欠相アラーム設定
#define		DEF_ANAMON_NONMDU_FUNC_241	DEF_ANAMON_MDU_FUNC_241								// 241 欠相アラーム動作時間
#define		DEF_ANAMON_NONMDU_FUNC_242	DEF_ANAMON_MDU_FUNC_242								// 242 TALピックアップ温度
#define		DEF_ANAMON_NONMDU_FUNC_243	DEF_ANAMON_MDU_FUNC_243								// 243 TAL動作時間
#define		DEF_ANAMON_NONMDU_FUNC_244	DEF_ANAMON_MDU_FUNC_244								// 244 EPAL感度電流
#define		DEF_ANAMON_NONMDU_FUNC_245	DEF_ANAMON_MDU_FUNC_245								// 245 EPAL動作時間
#define		DEF_ANAMON_NONMDU_FUNC_246	DEF_ANAMON_MDU_FUNC_246								// 246 未使用
#define		DEF_ANAMON_NONMDU_FUNC_247	DEF_ANAMON_MDU_FUNC_247								// 247 電力現在値（小数2桁、3桁）
#define		DEF_ANAMON_NONMDU_FUNC_248	DEF_ANAMON_MDU_FUNC_248								// 248 未使用
#define		DEF_ANAMON_NONMDU_FUNC_249	DEF_ANAMON_MDU_FUNC_249								// 249 未使用
#define		DEF_ANAMON_NONMDU_FUNC_250	DEF_ANAMON_MDU_FUNC_250								// 250 未使用
#define		DEF_ANAMON_NONMDU_FUNC_251	DEF_ANAMON_MDU_FUNC_251								// 251 無効電力現在値（小数2桁、3桁）
#define		DEF_ANAMON_NONMDU_FUNC_252	DEF_ANAMON_MDU_FUNC_252								// 252 未使用
#define		DEF_ANAMON_NONMDU_FUNC_253	DEF_ANAMON_MDU_FUNC_253								// 253 未使用
#define		DEF_ANAMON_NONMDU_FUNC_254	DEF_ANAMON_MDU_FUNC_254								// 254 B/NET接続有無設定値（予約）
#define		DEF_ANAMON_NONMDU_FUNC_255	DEF_ANAMON_MDU_FUNC_255								// 255 上下限監視要否設定値（予約）
#define		DEF_ANAMON_NONMDU_FUNC_254	DEF_ANAMON_MDU_FUNC_254								// 254 B/NET接続有無設定値
#define		DEF_ANAMON_NONMDU_FUNC_255	DEF_ANAMON_MDU_FUNC_255								// 255 上下限監視要否設定値

// アナログモニタコマンド 対応機種 
#define		DEF_ANAMON_SUP_000		DEF_ALL																// 000 未使用 

#define		DEF_ANAMON_SUP_001		DEF_ALL																// 001 事故電流
#define		DEF_ANAMON_SUP_002		DEF_ALL																// 002 1相電流現在値
#define		DEF_ANAMON_SUP_003		DEF_ALL																// 003 2相電流現在値
#define		DEF_ANAMON_SUP_004		DEF_ALL																// 004 3相電流現在値
//@[G001] 2017-01-13 三並(変更) start
//@#define		DEF_ANAMON_SUP_005		(DEF_NOTMDU_NF_4|DEF_MDU_NF_4)										// 005 N相電流現在値
#define		DEF_ANAMON_SUP_005		(DEF_NOTMDU_NF_4|DEF_MDU_NF_4|DEF_MDU_NV_4|DEF_MDU_NFZ_4)			// 005 N相電流現在値
//@[G001] 2017-01-13 三並(変更) end
#define		DEF_ANAMON_SUP_006		DEF_MDU																// 006 1-2相間電圧現在値
#define		DEF_ANAMON_SUP_007		DEF_MDU																// 007 2-3相間電圧現在値
#define		DEF_ANAMON_SUP_008		DEF_MDU																// 008 3-1相間電圧現在値
#define		DEF_ANAMON_SUP_009		(0x0000)															// 009 未使用
#define		DEF_ANAMON_SUP_010		(0x0000)															// 010 未使用
#define		DEF_ANAMON_SUP_011		(DEF_MDU_NV_34|DEF_MDU_NFZ_34)										// 011 漏洩電流現在値
#define		DEF_ANAMON_SUP_012		(DEF_MDU_NV_34|DEF_MDU_NFZ_34)										// 012 漏洩電流デマンド値
#define		DEF_ANAMON_SUP_013		(DEF_MDU_NV_34|DEF_MDU_NFZ_34)										// 013 漏洩電流デマンド最大値
#define		DEF_ANAMON_SUP_014		(DEF_MDU_NV_34|DEF_MDU_NFZ_34)										// 014 上記発生年
#define		DEF_ANAMON_SUP_015		(DEF_MDU_NV_34|DEF_MDU_NFZ_34)										// 015 上記発生月日
#define		DEF_ANAMON_SUP_016		(DEF_MDU_NV_34|DEF_MDU_NFZ_34)										// 016 上記発生時分
#define		DEF_ANAMON_SUP_017		DEF_MDU																// 017 電流デマンド最大値
#define		DEF_ANAMON_SUP_018		DEF_MDU																// 018 上記発生年
#define		DEF_ANAMON_SUP_019		DEF_MDU																// 019 上記発生月日
#define		DEF_ANAMON_SUP_020		DEF_MDU																// 020 上記発生時分
#define		DEF_ANAMON_SUP_021		DEF_MDU																// 021 電力現在値
#define		DEF_ANAMON_SUP_022		DEF_MDU																// 022 電力デマンド値
#define		DEF_ANAMON_SUP_023		DEF_MDU																// 023 電力デマンド最大値
#define		DEF_ANAMON_SUP_024		DEF_MDU																// 024 上記発生年
#define		DEF_ANAMON_SUP_025		DEF_MDU																// 025 上記発生年月
#define		DEF_ANAMON_SUP_026		DEF_MDU																// 026 上記発生時分
#define		DEF_ANAMON_SUP_027		DEF_MDU																// 027 力率
#define		DEF_ANAMON_SUP_028		DEF_ALL																// 028 機種設定値（遮断器種別）
#define		DEF_ANAMON_SUP_029		DEF_ALL																// 029 CT定格設定値（CT定格電流）
#define		DEF_ANAMON_SUP_030		DEF_ALL																// 030 極数設定値（極数）
#define		DEF_ANAMON_SUP_031		(DEF_NOTMDU_NV_34|DEF_NOTMDU_NFZ_34|DEF_MDU_NV_34|DEF_MDU_NFZ_34)	// 031 感度電流設定値（漏電最大定格感度電流値）
#define		DEF_ANAMON_SUP_032		DEF_MDU																// 032 デマンド時限
#define		DEF_ANAMON_SUP_033		(DEF_NOTMDU_NV_34|DEF_NOTMDU_NFZ_34|DEF_MDU_NV_34|DEF_MDU_NFZ_34)	// 033 EPAL設定値（EPAL感度電流）
#define		DEF_ANAMON_SUP_034		DEF_MDU																// 034 アナログch設定値1
#define		DEF_ANAMON_SUP_035		DEF_MDU																// 035 アナログch設定値2
#define		DEF_ANAMON_SUP_036		DEF_MDU																// 036 警報リセット方式設定値（警報保持方式）
#define		DEF_ANAMON_SUP_037		DEF_MDU																// 037 相線式
#define		DEF_ANAMON_SUP_038		DEF_ALL																// 038 本体アンペアフレーム
#define		DEF_ANAMON_SUP_039		DEF_ALL																// 039 本体設定定格電流
#define		DEF_ANAMON_SUP_040		DEF_ALL																// 040 PALピックアップ設定値（PAL1ピックアップ電流）
#define		DEF_ANAMON_SUP_041		DEF_ALL																// 041 用途別種別
#define		DEF_ANAMON_SUP_042		(0x0000)															// 042 未使用
#define		DEF_ANAMON_SUP_043		(0x0000)															// 043 未使用
#define		DEF_ANAMON_SUP_044		DEF_MDU																// 044 相切替設定値(1-3相接続)
#define		DEF_ANAMON_SUP_045		DEF_MDU																// 045 本体開閉回数
#define		DEF_ANAMON_SUP_046		DEF_MDU																// 046 本体トリップ回数
//@[B001] 2015-02-09 壬生(変更) start
//@#define		DEF_ANAMON_SUP_047		(0x0000)															// 047 未使用
#define		DEF_ANAMON_SUP_047		DEF_MDU																// 047 相順
//@[B001] 2015-02-09 壬生(変更) end
#define		DEF_ANAMON_SUP_048		(0x0000)															// 048 未使用
#define		DEF_ANAMON_SUP_049		(0x0000)															// 049 未使用
#define		DEF_ANAMON_SUP_050		(0x0000)															// 050 未使用
#define		DEF_ANAMON_SUP_051		(0x0000)															// 051 未使用
#define		DEF_ANAMON_SUP_052		DEF_MDU																// 052 無効電力現在値
#define		DEF_ANAMON_SUP_053		(0x0000)															// 053 未使用
#define		DEF_ANAMON_SUP_054		(0x0000)															// 054 未使用
#define		DEF_ANAMON_SUP_055		DEF_MDU																// 055 力率最大値
#define		DEF_ANAMON_SUP_056		DEF_ALL																// 056 未使用（力率最小値）△ 
#define		DEF_ANAMON_SUP_057		DEF_MDU																// 057 電流現在平均値
#define		DEF_ANAMON_SUP_058		DEF_ALL																// 058 電流現在最大値
#define		DEF_ANAMON_SUP_059		DEF_MDU																// 059 1相電流デマンド値
#define		DEF_ANAMON_SUP_060		DEF_MDU																// 060 2相電流デマンド値
#define		DEF_ANAMON_SUP_061		DEF_MDU																// 061 3相電流デマンド値
//@[G001] 2017-01-13 三並(変更) start
//#define		DEF_ANAMON_SUP_062		DEF_MDU_NF_4														// 062 N相電流デマンド値
#define		DEF_ANAMON_SUP_062		(DEF_MDU_NF_4|DEF_MDU_NV_4|DEF_MDU_NFZ_4)							// 062 N相電流デマンド値
//@[G001] 2017-01-13 三並(変更) end
#define		DEF_ANAMON_SUP_063		DEF_MDU																// 063 最大相電流デマンド現在値
#define		DEF_ANAMON_SUP_064		DEF_ALL																// 064 未使用（電流デマンド最小値）△ 
#define		DEF_ANAMON_SUP_065		(0x0000)															// 065 未使用
#define		DEF_ANAMON_SUP_066		DEF_MDU																// 066 電圧最大値発生年
#define		DEF_ANAMON_SUP_067		DEF_MDU																// 067 電圧最大値発生月日
#define		DEF_ANAMON_SUP_068		DEF_MDU																// 068 電圧最大値発生時分
#define		DEF_ANAMON_SUP_069		DEF_MDU																// 069 周波数
#define		DEF_ANAMON_SUP_070		(0x0000)															// 070 未使用
#define		DEF_ANAMON_SUP_071		(0x0000)															// 071 未使用
#define		DEF_ANAMON_SUP_072		DEF_ALL																// 072 未使用 △ 
#define		DEF_ANAMON_SUP_073		DEF_ALL																// 073 未使用 △ 
#define		DEF_ANAMON_SUP_074		(0x0000)															// 074 未使用
#define		DEF_ANAMON_SUP_075		(0x0000)															// 075 未使用
#define		DEF_ANAMON_SUP_076		(0x0000)															// 076 未使用
#define		DEF_ANAMON_SUP_077		(0x0000)															// 077 未使用
#define		DEF_ANAMON_SUP_078		DEF_MDU																// 078 無効電力デマンド値
#define		DEF_ANAMON_SUP_079		DEF_MDU																// 079 無効電力デマンド最大値
#define		DEF_ANAMON_SUP_080		DEF_MDU																// 080 上記発生年
#define		DEF_ANAMON_SUP_081		DEF_MDU																// 081 上記発生年月
#define		DEF_ANAMON_SUP_082		DEF_MDU																// 082 上記発生時分
#define		DEF_ANAMON_SUP_083		(0x0000)															// 083 未使用
#define		DEF_ANAMON_SUP_084		(0x0000)															// 084 未使用
#define		DEF_ANAMON_SUP_085		(0x0000)															// 085 未使用
//@[G001] 2017-01-13 三並(変更) start
//@#define		DEF_ANAMON_SUP_086		DEF_MDU_NF_4														// 086 1-N相間電圧現在値
//@#define		DEF_ANAMON_SUP_087		DEF_MDU_NF_4														// 087 2-N相間電圧現在値
//@#define		DEF_ANAMON_SUP_088		DEF_MDU_NF_4														// 088 3-N相間電圧現在値
#define		DEF_ANAMON_SUP_086		(DEF_MDU_NF_4|DEF_MDU_NV_4|DEF_MDU_NFZ_4)							// 086 1-N相間電圧現在値
#define		DEF_ANAMON_SUP_087		(DEF_MDU_NF_4|DEF_MDU_NV_4|DEF_MDU_NFZ_4)							// 087 2-N相間電圧現在値
#define		DEF_ANAMON_SUP_088		(DEF_MDU_NF_4|DEF_MDU_NV_4|DEF_MDU_NFZ_4)							// 088 3-N相間電圧現在値
//@[G001] 2017-01-13 三並(変更) end
#define		DEF_ANAMON_SUP_089		DEF_MDU																// 089 電圧現在平均値
#define		DEF_ANAMON_SUP_090		DEF_MDU																// 090 電圧最大値
#define		DEF_ANAMON_SUP_091		(0x0000)															// 091 未使用
#define		DEF_ANAMON_SUP_092		(0x0000)															// 092 未使用
#define		DEF_ANAMON_SUP_093		(0x0000)															// 093 未使用
#define		DEF_ANAMON_SUP_094		DEF_ALL																// 094 未使用（電圧最小値）△ 
#define		DEF_ANAMON_SUP_095		(0x0000)															// 095 未使用
#define		DEF_ANAMON_SUP_096		(0x0000)															// 096 未使用
#define		DEF_ANAMON_SUP_097		(0x0000)															// 097 未使用
#define		DEF_ANAMON_SUP_098		(0x0000)															// 098 未使用
#define		DEF_ANAMON_SUP_099		(0x0000)															// 099 未使用
#define		DEF_ANAMON_SUP_100		DEF_MDU																// 100 1相9次高調波電流現在値
#define		DEF_ANAMON_SUP_101		DEF_MDU																// 101 1相11次高調波電流現在値
#define		DEF_ANAMON_SUP_102		DEF_MDU																// 102 1相13次高調波電流現在値
#define		DEF_ANAMON_SUP_103		DEF_MDU																// 103 1相15次高調波電流現在値
#define		DEF_ANAMON_SUP_104		DEF_MDU																// 104 1相17次高調波電流現在値
#define		DEF_ANAMON_SUP_105		DEF_MDU																// 105 1相19次高調波電流現在値
#define		DEF_ANAMON_SUP_106		DEF_MDU																// 106 2相9次高調波電流現在値 
#define		DEF_ANAMON_SUP_107		DEF_MDU																// 107 2相11次高調波電流現在値
#define		DEF_ANAMON_SUP_108		DEF_MDU																// 108 2相13次高調波電流現在値
#define		DEF_ANAMON_SUP_109		DEF_MDU																// 109 2相15次高調波電流現在値
#define		DEF_ANAMON_SUP_110		DEF_MDU																// 110 2相17次高調波電流現在値
#define		DEF_ANAMON_SUP_111		DEF_MDU																// 111 2相19次高調波電流現在値
#define		DEF_ANAMON_SUP_112		(0x0000)															// 112 未使用
#define		DEF_ANAMON_SUP_113		DEF_MDU																// 113 3相9次高調波電流現在値 
#define		DEF_ANAMON_SUP_114		DEF_MDU																// 114 3相11次高調波電流現在値
#define		DEF_ANAMON_SUP_115		DEF_MDU																// 115 3相13次高調波電流現在値
#define		DEF_ANAMON_SUP_116		DEF_MDU																// 116 3相15次高調波電流現在値
#define		DEF_ANAMON_SUP_117		DEF_MDU																// 117 3相17次高調波電流現在値
#define		DEF_ANAMON_SUP_118		DEF_MDU																// 118 3相19次高調波電流現在値
//@[G001] 2017-01-13 三並(変更) start
//@#define		DEF_ANAMON_SUP_119		DEF_MDU_NF_4														// 119 N相9次高調波電流現在値
//@#define		DEF_ANAMON_SUP_120		DEF_MDU_NF_4														// 120 N相11次高調波電流現在値
//@#define		DEF_ANAMON_SUP_121		DEF_MDU_NF_4														// 121 N相13次高調波電流現在値
//@#define		DEF_ANAMON_SUP_122		DEF_MDU_NF_4														// 122 N相15次高調波電流現在値
//@#define		DEF_ANAMON_SUP_123		DEF_MDU_NF_4														// 123 N相17次高調波電流現在値
//@#define		DEF_ANAMON_SUP_124		DEF_MDU_NF_4														// 124 N相19次高調波電流現在値
#define		DEF_ANAMON_SUP_119		(DEF_MDU_NF_4|DEF_MDU_NV_4|DEF_MDU_NFZ_4)							// 119 N相9次高調波電流現在値
#define		DEF_ANAMON_SUP_120		(DEF_MDU_NF_4|DEF_MDU_NV_4|DEF_MDU_NFZ_4)							// 120 N相11次高調波電流現在値
#define		DEF_ANAMON_SUP_121		(DEF_MDU_NF_4|DEF_MDU_NV_4|DEF_MDU_NFZ_4)							// 121 N相13次高調波電流現在値
#define		DEF_ANAMON_SUP_122		(DEF_MDU_NF_4|DEF_MDU_NV_4|DEF_MDU_NFZ_4)							// 122 N相15次高調波電流現在値
#define		DEF_ANAMON_SUP_123		(DEF_MDU_NF_4|DEF_MDU_NV_4|DEF_MDU_NFZ_4)							// 123 N相17次高調波電流現在値
#define		DEF_ANAMON_SUP_124		(DEF_MDU_NF_4|DEF_MDU_NV_4|DEF_MDU_NFZ_4)							// 124 N相19次高調波電流現在値
//@[G001] 2017-01-13 三並(変更) end
#define		DEF_ANAMON_SUP_125		(0x0000)															// 125 未使用
#define		DEF_ANAMON_SUP_126		(0x0000)															// 126 未使用
#define		DEF_ANAMON_SUP_127		(0x0000)															// 127 未使用
#define		DEF_ANAMON_SUP_128		(0x0000)															// 128 未使用
#define		DEF_ANAMON_SUP_129		(0x0000)															// 129 未使用
#define		DEF_ANAMON_SUP_130		DEF_ALL																// 130 ETR機能有無
#define		DEF_ANAMON_SUP_131		DEF_ALL																// 131 設定電流
#define		DEF_ANAMON_SUP_132		DEF_ALL																// 132 瞬時引きはずし電流
#define		DEF_ANAMON_SUP_133		DEF_ALL																// 133 INST基準値
#define		DEF_ANAMON_SUP_134		(DEF_NOTMDU_NV_34|DEF_NOTMDU_NFZ_34|DEF_MDU_NV_34|DEF_MDU_NFZ_34)	// 134 漏電感度電流設定値
#define		DEF_ANAMON_SUP_135		(DEF_NOTMDU_NV_34|DEF_NOTMDU_NFZ_34|DEF_MDU_NV_34|DEF_MDU_NFZ_34)	// 135 漏電動作時間設定値
#define		DEF_ANAMON_SUP_136		DEF_ALL																// 136 プレアラーム設定情報
#define		DEF_ANAMON_SUP_137		DEF_ALL																// 137 PAL1ピックアップﾟ電流
#define		DEF_ANAMON_SUP_138		DEF_ALL																// 138 PAL1時限設定電流
#define		DEF_ANAMON_SUP_139		DEF_ALL																// 139 PAL1動作時間
#define		DEF_ANAMON_SUP_140		DEF_ALL																// 140 PAL2ピックアップﾟ電流
#define		DEF_ANAMON_SUP_141		DEF_ALL																// 141 PAL2時限設定電流
#define		DEF_ANAMON_SUP_142		DEF_ALL																// 142 PAL2動作時間
#define		DEF_ANAMON_SUP_143		DEF_MDU																// 143 エラー情報
#define		DEF_ANAMON_SUP_144		(0x0000)															// 144 未使用
#define		DEF_ANAMON_SUP_145		DEF_MDU																// 145 9次高調波電流最大値
#define		DEF_ANAMON_SUP_146		DEF_MDU																// 146 上記発生年
#define		DEF_ANAMON_SUP_147		DEF_MDU																// 147 上記発生月日
#define		DEF_ANAMON_SUP_148		DEF_MDU																// 148 上記発生時分
#define		DEF_ANAMON_SUP_149		DEF_MDU																// 149 11次高調波電流最大値
#define		DEF_ANAMON_SUP_150		DEF_MDU																// 150 上記発生年
#define		DEF_ANAMON_SUP_151		DEF_MDU																// 151 上記発生月日
#define		DEF_ANAMON_SUP_152		DEF_MDU																// 152 上記発生時分
#define		DEF_ANAMON_SUP_153		DEF_MDU																// 153 13次高調波電流最大値
#define		DEF_ANAMON_SUP_154		DEF_MDU																// 154 上記発生年
#define		DEF_ANAMON_SUP_155		DEF_MDU																// 155 上記発生月日
#define		DEF_ANAMON_SUP_156		DEF_MDU																// 156 上記発生時分
#define		DEF_ANAMON_SUP_157		DEF_MDU																// 157 15次高調波電流最大値
#define		DEF_ANAMON_SUP_158		DEF_MDU																// 158 上記発生年
#define		DEF_ANAMON_SUP_159		DEF_MDU																// 159 上記発生月日
#define		DEF_ANAMON_SUP_160		DEF_MDU																// 160 上記発生時分
#define		DEF_ANAMON_SUP_161		DEF_MDU																// 161 17次高調波電流最大値
#define		DEF_ANAMON_SUP_162		DEF_MDU																// 162 上記発生年
#define		DEF_ANAMON_SUP_163		DEF_MDU																// 163 上記発生月日
#define		DEF_ANAMON_SUP_164		DEF_MDU																// 164 上記発生時分
#define		DEF_ANAMON_SUP_165		DEF_MDU																// 165 19次高調波電流最大値
#define		DEF_ANAMON_SUP_166		DEF_MDU																// 166 上記発生年
#define		DEF_ANAMON_SUP_167		DEF_MDU																// 167 上記発生月日
#define		DEF_ANAMON_SUP_168		DEF_MDU																// 168 上記発生時分
#define		DEF_ANAMON_SUP_169		(DEF_MDU_NV_34|DEF_MDU_NFZ_34)										// 169 高調波含有漏洩電流現在値
#define		DEF_ANAMON_SUP_170		(DEF_MDU_NV_34|DEF_MDU_NFZ_34)										// 170 高調波含有漏洩電流デマンド値
#define		DEF_ANAMON_SUP_171		(DEF_MDU_NV_34|DEF_MDU_NFZ_34)										// 171 高調波含有漏洩電流デマンド最大値
#define		DEF_ANAMON_SUP_172		(DEF_MDU_NV_34|DEF_MDU_NFZ_34)										// 172 上記発生年
#define		DEF_ANAMON_SUP_173		(DEF_MDU_NV_34|DEF_MDU_NFZ_34)										// 173 上記発生月日
#define		DEF_ANAMON_SUP_174		(DEF_MDU_NV_34|DEF_MDU_NFZ_34)										// 174 上記発生時分
#define		DEF_ANAMON_SUP_175		DEF_MDU																// 175 1相基本波電流現在値
#define		DEF_ANAMON_SUP_176		DEF_MDU																// 176 2相基本波電流現在値
#define		DEF_ANAMON_SUP_177		DEF_MDU																// 177 3相基本波電流現在値
//@[G001] 2017-01-13 三並(変更) start
//@#define		DEF_ANAMON_SUP_178		DEF_MDU_NF_4														// 178 N相基本波電流現在値
#define		DEF_ANAMON_SUP_178		(DEF_MDU_NF_4|DEF_MDU_NV_4|DEF_MDU_NFZ_4)							// 178 N相基本波電流現在値
//@[G001] 2017-01-13 三並(変更) end
#define		DEF_ANAMON_SUP_179		DEF_MDU																// 179 基本波電流最大値
#define		DEF_ANAMON_SUP_180		DEF_ALL																// 180 過電流引きはずし設定情報
#define		DEF_ANAMON_SUP_181		DEF_ALL																// 181 STDピックアップﾟ電流
#define		DEF_ANAMON_SUP_182		DEF_ALL																// 182 STD動作時間
#define		DEF_ANAMON_SUP_183		DEF_ALL																// 183 GFRピックアップ電流
#define		DEF_ANAMON_SUP_184		DEF_ALL																// 184 GFR動作時間
#define		DEF_ANAMON_SUP_185		DEF_ALL																// 185 LTD時限設定電流
#define		DEF_ANAMON_SUP_186		DEF_ALL																// 186 LTD動作時間
#define		DEF_ANAMON_SUP_187		(0x0000)															// 187 未使用
#define		DEF_ANAMON_SUP_188		DEF_MDU																// 188 総合高調波電流デマンド最大値
#define		DEF_ANAMON_SUP_189		DEF_MDU																// 189 上記発生年
#define		DEF_ANAMON_SUP_190		DEF_MDU																// 190 上記発生月日
#define		DEF_ANAMON_SUP_191		DEF_MDU																// 191 上記発生時分
#define		DEF_ANAMON_SUP_192		(0x0000)															// 192 未使用
#define		DEF_ANAMON_SUP_193		(0x0000)															// 193 未使用
#define		DEF_ANAMON_SUP_194		DEF_MDU																// 194 1相総合高調波電流デマンド値
#define		DEF_ANAMON_SUP_195		DEF_MDU																// 195 2相総合高調波電流デマンド値
#define		DEF_ANAMON_SUP_196		DEF_MDU																// 196 3相総合高調波電流デマンド値
//@[G001] 2017-01-13 三並(変更) start
//@#define		DEF_ANAMON_SUP_197		DEF_MDU_NF_4														// 197 N相総合高調波電流デマンド値
#define		DEF_ANAMON_SUP_197		(DEF_MDU_NF_4|DEF_MDU_NV_4|DEF_MDU_NFZ_4)							// 197 N相総合高調波電流デマンド値
//@[G001] 2017-01-13 三並(変更) end
#define		DEF_ANAMON_SUP_198		DEF_MDU																// 198 1相総合高調波電流現在値
#define		DEF_ANAMON_SUP_199		DEF_MDU																// 199 2相総合高調波電流現在値
#define		DEF_ANAMON_SUP_200		DEF_MDU																// 200 3相総合高調波電流現在値
//@[G001] 2017-01-13 三並(変更) start
//@#define		DEF_ANAMON_SUP_201		DEF_MDU_NF_4														// 201 N相総合高調波電流現在値
#define		DEF_ANAMON_SUP_201		(DEF_MDU_NF_4|DEF_MDU_NV_4|DEF_MDU_NFZ_4)							// 201 N相総合高調波電流現在値
//@[G001] 2017-01-13 三並(変更) end
#define		DEF_ANAMON_SUP_202		DEF_MDU																// 202 1相3次高調波電流現在値
#define		DEF_ANAMON_SUP_203		DEF_MDU																// 203 1相5次高調波電流現在値
#define		DEF_ANAMON_SUP_204		DEF_MDU																// 204 1相7次高調波電流現在値
#define		DEF_ANAMON_SUP_205		DEF_MDU																// 205 2相3次高調波電流現在値
#define		DEF_ANAMON_SUP_206		DEF_MDU																// 206 2相5次高調波電流現在値
#define		DEF_ANAMON_SUP_207		DEF_MDU																// 207 2相7次高調波電流現在値
#define		DEF_ANAMON_SUP_208		DEF_MDU																// 208 3相3次高調波電流現在値
#define		DEF_ANAMON_SUP_209		DEF_MDU																// 209 3相5次高調波電流現在値
#define		DEF_ANAMON_SUP_210		DEF_MDU																// 210 3相7次高調波電流現在値
//@[G001] 2017-01-13 三並(変更) start
//@#define		DEF_ANAMON_SUP_211		DEF_MDU_NF_4														// 211 N相3次高調波電流現在値
//@#define		DEF_ANAMON_SUP_212		DEF_MDU_NF_4														// 212 N相5次高調波電流現在値
//@#define		DEF_ANAMON_SUP_213		DEF_MDU_NF_4														// 213 N相7次高調波電流現在値
#define		DEF_ANAMON_SUP_211		(DEF_MDU_NF_4|DEF_MDU_NV_4|DEF_MDU_NFZ_4)							// 211 N相3次高調波電流現在値
#define		DEF_ANAMON_SUP_212		(DEF_MDU_NF_4|DEF_MDU_NV_4|DEF_MDU_NFZ_4)							// 212 N相5次高調波電流現在値
#define		DEF_ANAMON_SUP_213		(DEF_MDU_NF_4|DEF_MDU_NV_4|DEF_MDU_NFZ_4)							// 213 N相7次高調波電流現在値
//@[G001] 2017-01-13 三並(変更) end
#define		DEF_ANAMON_SUP_214		DEF_MDU																// 214 3次高調波電流最大値
#define		DEF_ANAMON_SUP_215		DEF_MDU																// 215 上記発生年
#define		DEF_ANAMON_SUP_216		DEF_MDU																// 216 上記発生月日
#define		DEF_ANAMON_SUP_217		DEF_MDU																// 217 上記発生時分
#define		DEF_ANAMON_SUP_218		DEF_MDU																// 218 5次高調波電流最大値
#define		DEF_ANAMON_SUP_219		DEF_MDU																// 219 上記発生年
#define		DEF_ANAMON_SUP_220		DEF_MDU																// 220 上記発生月日
#define		DEF_ANAMON_SUP_221		DEF_MDU																// 221 上記発生時分
#define		DEF_ANAMON_SUP_222		DEF_MDU																// 222 7次高調波電流最大値
#define		DEF_ANAMON_SUP_223		DEF_MDU																// 223 上記発生年
#define		DEF_ANAMON_SUP_224		DEF_MDU																// 224 上記発生月日
#define		DEF_ANAMON_SUP_225		DEF_MDU																// 225 上記発生時分
#define		DEF_ANAMON_SUP_226		DEF_ALL																// 226 未使用（電力デマンド最小値）△ 
#define		DEF_ANAMON_SUP_227		(0x0000)															// 227 未使用
#define		DEF_ANAMON_SUP_228		(0x0000)															// 228 未使用
#define		DEF_ANAMON_SUP_229		(0x0000)															// 229 未使用
#define		DEF_ANAMON_SUP_230		DEF_ALL																// 230 未使用（漏洩電流デマンド最小値）△ 
#define		DEF_ANAMON_SUP_231		(0x0000)															// 231 未使用
#define		DEF_ANAMON_SUP_232		(0x0000)															// 232 未使用
#define		DEF_ANAMON_SUP_233		(0x0000)															// 233 未使用
#define		DEF_ANAMON_SUP_234		DEF_ALL																// 234 未使用（高調波含有漏洩電流デマンド最小値）△ 
#define		DEF_ANAMON_SUP_235		DEF_ALL																// 235 アラーム設定情報
#define		DEF_ANAMON_SUP_236		DEF_ALL																// 236 電流デマンド設定値
#define		DEF_ANAMON_SUP_237		DEF_ALL																// 237 電流デマンド時限設定
#define		DEF_ANAMON_SUP_238		DEF_ALL																// 238 不平衡アラーム設定
#define		DEF_ANAMON_SUP_239		DEF_ALL																// 239 不平衡アラーム動作時間
#define		DEF_ANAMON_SUP_240		DEF_ALL																// 240 欠相アラーム設定
#define		DEF_ANAMON_SUP_241		DEF_ALL																// 241 欠相アラーム動作時間
#define		DEF_ANAMON_SUP_242		DEF_ALL																// 242 TALピックアップ温度
#define		DEF_ANAMON_SUP_243		DEF_ALL																// 243 TAL動作時間
#define		DEF_ANAMON_SUP_244		(DEF_NOTMDU_NV_34|DEF_NOTMDU_NFZ_34|DEF_MDU_NV_34|DEF_MDU_NFZ_34)	// 244 EPAL感度電流
#define		DEF_ANAMON_SUP_245		(DEF_NOTMDU_NV_34|DEF_NOTMDU_NFZ_34|DEF_MDU_NV_34|DEF_MDU_NFZ_34)	// 245 EPAL動作時間
#define		DEF_ANAMON_SUP_246		(0x0000)															// 246 未使用
#define		DEF_ANAMON_SUP_247		DEF_MDU																// 247 電力現在値（小数2桁、3桁）
#define		DEF_ANAMON_SUP_248		(0x0000)															// 248 未使用
#define		DEF_ANAMON_SUP_249		(0x0000)															// 249 未使用
#define		DEF_ANAMON_SUP_250		(0x0000)															// 250 未使用
#define		DEF_ANAMON_SUP_251		DEF_MDU																// 251 無効電力現在値（小数2桁、3桁）
#define		DEF_ANAMON_SUP_252		(0x0000)															// 252 未使用
#define		DEF_ANAMON_SUP_253		(0x0000)															// 253 未使用
#define		DEF_ANAMON_SUP_254		DEF_MDU																// 254 B/NET接続有無設定値
#define		DEF_ANAMON_SUP_255		DEF_MDU																// 255 上下限監視要否設定値

#define		DEF_ANAMON_TESTDATA1	((ushort)2450)					//テストデータ(2450)
#define		DEF_ANAMON_TESTDATA2	((ushort)2500)					//テストデータ(2500)
#define		DEF_ANAMON_TESTDATA3	((ushort)2550)					//テストデータ(2550)

#define		DEF_ANAMON_MDU_ROUND	((ushort)5)						//四捨五入

#define		DEF_ANAMON_MDU_THRSHRD_I	((ushort)10000)				//I10000
#define		DEF_ANAMON_MDU_THRSHRD_V	((ushort)1000)				//V1000
//@ [K034][K035] 2018-06-26 追加(三並)start							//トヨタ対応品
#define		DEF_ANAMON_MDU_THRSHRD_I_TO	((ushort)1000)				//I1000 :999までそのまま表示
#define		DEF_ANAMON_MDU_THRSHRD_V_TO	((ushort)0)					//V0 	:必ず1桁目から四捨五入
//@ [K034][K035] 2018-06-26 追加(三並)end

#define		DEF_ANAMON_MDU_THRSHRD_IG	((ushort)10000)				//IG10000
#define		DEF_ANAMON_MDU_THRSHRD_IGH	((ushort)10000)				//IGH10000
#define		DEF_ANAMON_MDU_THRSHRD_FREQ	((ushort)65535)				//FREQ65535
#define		DEF_ANAMON_MDU_THRSHRD_IH	((ushort)1000)				//IH1000

#define		DEF_ANAMON_MDU_THRSHRD_W	((ushort)10000)				//W10000
#define		DEF_ANAMON_MDU_THRSHRD_VAR	((ushort)10000)				//VAR10000

#define		DEF_ANAMON_MDU_DIV_W		((llong)1)					//W除数
#define		DEF_ANAMON_MDU_DIV_W23		((llong)1)					//W23除数
#define		DEF_ANAMON_MDU_DIV_VAR		((llong)1)					//VAR除数
#define		DEF_ANAMON_MDU_DIV_VAR23	((llong)1)					//VAR23除数

#define		DEF_ANAMON_MDU_ROUND_W		((llong)50000)				//W四捨五入
#define		DEF_ANAMON_MDU_ROUND_W23	((llong)500)				//W23四捨五入
#define		DEF_ANAMON_MDU_ROUND_VAR	((llong)50000)				//VAR四捨五入
#define		DEF_ANAMON_MDU_ROUND_VAR23	((llong)500)				//VAR23四捨五入

//*********************
// アナログ出力コマンド
//*********************
// アナログ出力コマンド 対応機種 
#define		DEF_ANASET_SUP_032		DEF_MDU																// 032 デマンド時限
#define		DEF_ANASET_SUP_033		(DEF_NOTMDU_NV_34|DEF_NOTMDU_NFZ_34|DEF_MDU_NV_34|DEF_MDU_NFZ_34)	// 033 EPAL設定値
#define		DEF_ANASET_SUP_034		DEF_MDU																// 034 アナログch設定値1
#define		DEF_ANASET_SUP_035		DEF_MDU																// 035 アナログch設定値2
#define		DEF_ANASET_SUP_036		DEF_MDU																// 036 警報リセット方式設定値
#define		DEF_ANASET_SUP_037		DEF_MDU																// 037 相線式
#define		DEF_ANASET_SUP_044		DEF_MDU																// 044 相切替設定値
#define		DEF_ANASET_SUP_181		DEF_ALL																// 181 STDピックアップ電流
#define		DEF_ANASET_SUP_182		DEF_ALL																// 182 STD動作時間
#define		DEF_ANASET_SUP_183		DEF_ALL																// 183 GFRピックアップ電流
#define		DEF_ANASET_SUP_184		DEF_ALL																// 184 GFR動作時間
#define		DEF_ANASET_SUP_185		DEF_ALL																// 185 LTD時限設定電流
#define		DEF_ANASET_SUP_186		DEF_ALL																// 186 LTD動作時間
#define		DEF_ANASET_SUP_235		DEF_ALL																// 235 アラーム設定情報
#define		DEF_ANASET_SUP_236		DEF_ALL																// 236 電流デマンド設定値
#define		DEF_ANASET_SUP_237		DEF_ALL																// 237 電流デマンド時限設定
#define		DEF_ANASET_SUP_238		DEF_ALL																// 238 不平衡アラーム設定
#define		DEF_ANASET_SUP_239		DEF_ALL																// 239 不平衡アラーム動作時間
#define		DEF_ANASET_SUP_240		DEF_ALL																// 240 欠相アラーム設定
#define		DEF_ANASET_SUP_241		DEF_ALL																// 241 欠相アラーム動作時間
#define		DEF_ANASET_SUP_242		DEF_ALL																// 242 TALピックアップ電流
#define		DEF_ANASET_SUP_243		DEF_ALL																// 243 TAL動作時間
#define		DEF_ANASET_SUP_244		(DEF_NOTMDU_NV_34|DEF_NOTMDU_NFZ_34|DEF_MDU_NV_34|DEF_MDU_NFZ_34)	// 244 EPAL感度電流
#define		DEF_ANASET_SUP_245		(DEF_NOTMDU_NV_34|DEF_NOTMDU_NFZ_34|DEF_MDU_NV_34|DEF_MDU_NFZ_34)	// 245 EPAL動作時間
#define		DEF_ANASET_SUP_254		DEF_MDU																// 254 B/NET接続有無設定値
#define		DEF_ANASET_SUP_255		DEF_MDU																// 255 上下限監視要否設定値

//***************
// カウンタモニタ
//***************
// カウンタモニタ解析テーブル 
#define		DEF_CNTMON_SUP_063		DEF_MDU																//063 電力量（積算値）
#define		DEF_CNTMON_SUP_064		DEF_MDU																//064 モニタ電力量（小数点以下2桁）
#define		DEF_CNTMON_SUP_065		DEF_MDU																//065 テストモニタ電力量1（小数点以下3桁）
#define		DEF_CNTMON_SUP_066		DEF_MDU																//066 テストモニタ電力量2（小数点以下4桁）
//@[B001] 2015-02-09 壬生(追加) start
#define		DEF_CNTMON_SUP_067		DEF_MDU																//063 電力量（回生）
#define		DEF_CNTMON_SUP_068		DEF_MDU																//064 モニタ電力量(回生)（小数点以下2桁）
#define		DEF_CNTMON_SUP_069		DEF_MDU																//065 テストモニタ電力量1（小数点以下3桁）
#define		DEF_CNTMON_SUP_070		DEF_MDU																//066 テストモニタ電力量2（小数点以下4桁）
//@[B001] 2015-02-09 壬生(追加) end
#define		DEF_CNTMON_SUP_092		DEF_MDU																//092 時間電力量
#define		DEF_CNTMON_SUP_093		DEF_MDU																//093 時間電力量最大値
#define		DEF_CNTMON_SUP_094		DEF_MDU																//094 上記発生年
#define		DEF_CNTMON_SUP_095		DEF_MDU																//095 上記発生月日
#define		DEF_CNTMON_SUP_096		DEF_MDU																//096 上記発生時分
#define		DEF_CNTMON_SUP_111		DEF_MDU																//111 無効電力量（積算値）
#define		DEF_CNTMON_SUP_112		DEF_MDU																//112 モニタ無効電力量（小数点以下2桁）
#define		DEF_CNTMON_SUP_113		DEF_MDU																//113 テストモニタ無効電力量1（小数点以下3桁）
#define		DEF_CNTMON_SUP_114		DEF_MDU																//114 テストモニタ無効電力量2（小数点以下4桁）
#define		DEF_CNTMON_SUP_156		DEF_MDU																//156 時間無効電力量
#define		DEF_CNTMON_SUP_157		DEF_MDU																//157 時間無効電力量最大値
#define		DEF_CNTMON_SUP_158		DEF_MDU																//158 上記発生年
#define		DEF_CNTMON_SUP_159		DEF_MDU																//159 上記発生月日
#define		DEF_CNTMON_SUP_160		DEF_MDU																//160 上記発生時分
#define		DEF_CNTMON_SUP_250		DEF_MDU																//250 S/Wバージョン
#define		DEF_CNTMON_SUP_253		DEF_MDU																//253 日付モニタ
#define		DEF_CNTMON_SUP_254		DEF_MDU																//254 時刻モニタ

// カウンタモニタコマンド 処理データ 
#define		DEF_CNTMON_063			((void *)(&meter.mdu.wh_data))										//063 電力量（積算値）
#define		DEF_CNTMON_064			((void *)(&meter.mdu.wh_data))										//064 モニタ電力量（小数点以下2桁）
#define		DEF_CNTMON_065			((void *)(&meter.mdu.wh_data))										//065 テストモニタ電力量1（小数点以下3桁）
#define		DEF_CNTMON_066			((void *)(&meter.mdu.wh_data))										//066 テストモニタ電力量2（小数点以下4桁）
//@[B001] 2015-02-09 壬生(追加) start
#define		DEF_CNTMON_067			((void *)(&meter.mdu.ext.val.regwh_data))							//067 電力量（回生）
#define		DEF_CNTMON_068			((void *)(&meter.mdu.ext.val.regwh_data))							//068 モニタ電力量(回生)（小数点以下2桁）
#define		DEF_CNTMON_069			((void *)(&meter.mdu.ext.val.regwh_data))							//069 テストモニタ電力量1（小数点以下3桁）
#define		DEF_CNTMON_070			((void *)(&meter.mdu.ext.val.regwh_data))							//070 テストモニタ電力量2（小数点以下4桁）
//@[B001] 2015-02-09 壬生(追加) end
#define		DEF_CNTMON_092			((void *)(&meter.mdu_max.wh1_data))									//092 時間電力量
#define		DEF_CNTMON_093			((void *)(&meter.mdu_max.wh1max_data))								//093 時間電力量最大値
#define		DEF_CNTMON_094			((void *)(&meter.mdu_max.wh1max_time.year))							//094 上記発生年
#define		DEF_CNTMON_095			((void *)(&meter.mdu_max.wh1max_time.day))							//095 上記発生月日
#define		DEF_CNTMON_096			((void *)(&meter.mdu_max.wh1max_time.min))							//096 上記発生時分
#define		DEF_CNTMON_111			((void *)(&meter.mdu.varh_data))									//111 無効電力量（積算値）
#define		DEF_CNTMON_112			((void *)(&meter.mdu.varh_data))									//112 モニタ無効電力量（小数点以下2桁）
#define		DEF_CNTMON_113			((void *)(&meter.mdu.varh_data))									//113 テストモニタ無効電力量1（小数点以下3桁）
#define		DEF_CNTMON_114			((void *)(&meter.mdu.varh_data))									//114 テストモニタ無効電力量2（小数点以下4桁）
#define		DEF_CNTMON_156			((void *)(&meter.mdu_max.varh1_data))								//156 時間無効電力量
#define		DEF_CNTMON_157			((void *)(&meter.mdu_max.varh1max_data))							//157 時間無効電力量最大値
#define		DEF_CNTMON_158			((void *)(&meter.mdu_max.varh1max_time.year))						//158 上記発生年
#define		DEF_CNTMON_159			((void *)(&meter.mdu_max.varh1max_time.day))						//159 上記発生月日
#define		DEF_CNTMON_160			((void *)(&meter.mdu_max.varh1max_time.min))						//160 上記発生時分
#define		DEF_CNTMON_250			((void *)(gbnet_sw_version))										//250 S/Wバージョン
#define		DEF_CNTMON_253			((void *)(&time_inf.rtctime[0]))									//253 日付モニタ
#define		DEF_CNTMON_254			((void *)(&time_inf.rtctime[3]))									//254 時刻モニタ

#define		DEF_CNTMON_DIV_W		((ullong)10000)					//W除数
#define		DEF_CNTMON_DIV_VAR		((ullong)10000)					//VAR除数
#define		DEF_CNTMON_DIV_TESTW	((ullong)1000)					//TESTW除数
#define		DEF_CNTMON_DIV_TESTW2	((ullong)100)					//TESTW2除数
#define		DEF_CNTMON_DIV_TESTVAR	((ullong)1000)					//TESTVAR除数
#define		DEF_CNTMON_DIV_TESTVAR2	((ullong)100)					//TESTVAR2除数
//@[B001] 2015-02-09 壬生(追加) start
#define		DEF_CNTMON_DIV_REGW		((ullong)10000)					//REGW除数
#define		DEF_CNTMON_DIV_TESTREGW	((ullong)1000)					//TESTREGW除数
#define		DEF_CNTMON_DIV_TESTWREG2	((ullong)100)				//TESTREGW2除数
//@[B001] 2015-02-09 壬生(追加) end
#define		DEF_CNTMON_MAG_W		((ulong)0x00e00000)				//W倍率224
#define		DEF_CNTMON_MAG_VAR		((ulong)0x00e00000)				//VAR倍率224
#define		DEF_CNTMON_MAG_TESTW	((ulong)0x00d00000)				//TEST_W倍率208
#define		DEF_CNTMON_MAG_TESTW2	((ulong)0x00c00000)				//TEST_W2倍率192
#define		DEF_CNTMON_MAG_TESTVAR	((ulong)0x00d00000)				//TESTVAR倍率208
#define		DEF_CNTMON_MAG_TESTVAR2	((ulong)0x00c00000)				//TESTVAR2倍率192
//@[B001] 2015-02-09 壬生(追加) start
#define		DEF_CNTMON_MAG_REGW		((ulong)0x00e00000)				//REGW倍率224
#define		DEF_CNTMON_MAG_TESTREGW	((ulong)0x00d00000)				//TEST_REGW倍率208
#define		DEF_CNTMON_MAG_TESTWREG2	((ulong)0x00c00000)			//TEST_REGW2倍率192
//@[B001] 2015-02-09 壬生(追加) end
//***************
// カウンタセット
//***************
// カウンタセット解析テーブル 
#define		DEF_CNTSET_SUP_063		DEF_MDU																//063 電力量（積算値）
//@[B001] 2015-02-12 壬生(追加) start
#define		DEF_CNTSET_SUP_067		DEF_MDU																//067 電力量(回生)
//@[B001] 2015-02-12 壬生(追加) end
#define		DEF_CNTSET_SUP_111		DEF_MDU																//111 無効電力量（積算値）
#define		DEF_CNTSET_SUP_253		DEF_MDU																//253 日付セット
#define		DEF_CNTSET_SUP_254		DEF_MDU																//254 時刻セット

//***********************
// 16ビットセットリセット
//***********************
#define		DEF_16SETRESET_ALARM			((ushort)(0x0001))			//16ビットアラームリセット
#define		DEF_16SETRESET_TRIP				((ushort)(0x0080))			//16ビットトリップリセット

//*****************
// 16ビット変化通報
//*****************
#define		DEF_ALARMINF1_MSK(msk)			((ushort)(alarm_inf.alarm1 & (ushort)(msk)))	//16ビット変化マスク(アラーム1)
#define		DEF_ALARMINF1_LSFT(msk,num)		((ushort)(DEF_ALARMINF1_MSK(msk) << (num)))		//16ビットLシフト(アラーム1)
#define		DEF_ALARMINF1_RSFT(msk,num)		((ushort)(DEF_ALARMINF1_MSK(msk) >> (num)))		//16ビットRシフト(アラーム1)

#define		DEF_ALARMINF3_MSK(msk)			((ushort)(alarm_inf.alarm3 & (ushort)(msk)))	//16ビット変化マスク(アラーム3)
#define		DEF_ALARMINF3_LSFT(msk,num)		((ushort)(DEF_ALARMINF3_MSK(msk) << (num)))		//16ビットLシフト(アラーム3)
#define		DEF_ALARMINF3_RSFT(msk,num)		((ushort)(DEF_ALARMINF3_MSK(msk) >> (num)))		//16ビットRシフト(アラーム3)

#define		DEF_ALARMINF_AX					((ushort)(0x0001))								//16ビットリセットAX
#define		DEF_ALARMINF_AL					((ushort)(0x0002))								//16ビットアラームAL
#define		DEF_ALARMINF_PAL1				((ushort)(0x0004))								//16ビットアラームPAL1
#define		DEF_ALARMINF_EPAL				((ushort)(0x0008))								//16ビットアラームEPAL
#define		DEF_ALARMINF_ECA				((ushort)(0x0010))								//16ビットアラームECA
#define		DEF_ALARMINF_PAL2				((ushort)(0x8000))								//16ビットアラームPAL2
#define		DEF_ALARMINF_ALDM				((ushort)(0x0400))								//16ビットアラームALDM
#define		DEF_ALARMINF_ALNB				((ushort)(0x0800))								//16ビットアラームALNB
#define		DEF_ALARMINF_OVER				((ushort)(0x1000))								//16ビットアラームOVER
#define		DEF_ALARMINF_CUT				((ushort)(0x2000))								//16ビットアラームCUT

#define		DEF_TRIPINF_EAL					((ushort)(0x0020))								//16ビットトリップEAL
#define		DEF_TRIPINF_LTD					((ushort)(0x0040))								//16ビットトリップLTD
#define		DEF_TRIPINF_STD_INST			((ushort)(0x0080))								//16ビットトリップSTD
#define		DEF_TRIPINF_OPPH				((ushort)(0x4000))								//16ビットトリップOPPH

#define		DEF_ALLOFF						((ushort)(~(\
											DEF_ALARMINF_AX|\
											DEF_ALARMINF_AL|\
											DEF_ALARMINF_PAL1|\
											DEF_ALARMINF_EPAL|\
											DEF_ALARMINF_ECA|\
											DEF_ALARMINF_PAL2|\
											DEF_ALARMINF_ALDM|\
											DEF_ALARMINF_ALNB|\
											DEF_ALARMINF_OVER|\
											DEF_ALARMINF_CUT|\
											DEF_TRIPINF_EAL|\
											DEF_TRIPINF_LTD|\
											DEF_TRIPINF_STD_INST|\
											DEF_TRIPINF_OPPH)))         //リセット用

#define		DEF_ALLOFF_ALARM				((ushort)(~(\
											DEF_ALARMINF_AX|\
											DEF_ALARMINF_AL|\
											DEF_ALARMINF_PAL1|\
											DEF_ALARMINF_EPAL|\
											DEF_ALARMINF_ECA|\
											DEF_ALARMINF_PAL2|\
											DEF_ALARMINF_ALDM|\
											DEF_ALARMINF_ALNB|\
											DEF_ALARMINF_OVER|\
											DEF_ALARMINF_CUT)))         //アラームリセット用

#define		DEF_ALLOFF_TRIP					((ushort)(~(\
											DEF_TRIPINF_EAL|\
											DEF_TRIPINF_LTD|\
											DEF_TRIPINF_STD_INST|\
											DEF_TRIPINF_OPPH)))         //トリップリセット用

#define		DEF_ALLOFF_ALARM_DATA1			((ushort)(~(\
											ALARM_PAL1|\
											ALARM_PAL2|\
											ALARM_OVER|\
											ALARM_EPAL|\
											ALARM_ECA|\
											ALARM_I_DEMAND|\
											ALARM_I_NOT_BALANCE|\
											ALARM_I_CUT|\
											ALARM_TEMP)))               //アラームデータ1リセット用

#define		DEF_ALLOFF_ALARM_DATA3			((ushort)(~(\
											ALARM_AX|\
											ALARM_AL|\
											ALARM_NEUTRAL_CUT|\
											ALARM_IDM_UPPER|\
											ALARM_IDM_LOWER)))          //アラームデータ2リセット用

enum {					//種別
	ENUM_NON = 0,		//0
	ENUM_16CHG_01,		//0→1
	ENUM_16CHG_10		//1→0
};

//***********
// 上下限通報
//***********
enum {				//上下限通報
	ENUM_OVERUPDOWN_OFF = 0,		//0
	ENUM_OVERUPDOWN_RESUP,			//1
	ENUM_OVERUPDOWN_RESDOWN,		//2
	ENUM_OVERUPDOWN_OBUP,			//3
	ENUM_OVERUPDOWN_OBDOWN,			//4
	ENUM_OVERUPDOWN_NOCHG			//5
};

//*****************
// 上下限通報マスク
//*****************
#define		DEF_OVERUPDOWN_MSK_OB			((ushort)0x0001)				//上下限通報マスク01
#define		DEF_OVERUPDOWN_MSK_RES			((ushort)0x0002)				//上下限通報マスク02
#define		DEF_OVERUPDOWN_MSK				(DEF_OVERUPDOWN_MSK_OB | DEF_OVERUPDOWN_MSK_RES)	//上下限通報マスク

/********************************************************************/
/*	モジュール間共通データ typedef 宣言								*/
/********************************************************************/

typedef struct _BN_NORMAL_PROC_DATA {	// 通常処理データ
	int		stat;					// リプライ有無
	uchar	bnet_tx[BNET_LEN_MAX];	// B/NET送信データ
} NORMAL_PROC_DATA;


typedef int (*pFunc)(uchar *frame);
typedef struct _BNET_COM_CHECK_TBL{		// BNETモニタ電文解析(コマンド)テーブル
	ushort	support;		// 対応機種
	uchar	cmd;			// コマンド
	uchar	bc;				// 電文長
	uchar	sel;			// フレーム種別
	uchar	padding;		// 予備
	pFunc	proc;			// 処理モジュール
} BNET_COM_CHECK_TBL;


typedef int (*Settbl)(uchar *frame, int *des, schar index);
typedef struct _BNET_CHECK_TBL{		// B/NETアナログモニタ解析テーブル
	ushort	support;		// 対応機種						2
	uchar	ch_a;			// チャンネル番号				1
	uchar	padding;		// 予備							1
	Settbl	proc_a;			// MDUの処理モジュール			4
	int		*des_a;			// MDUの格納元アドレス			4
	Settbl	proc_b;			// MDU以外の処理モジュール		4
	int		*des_b;			// MDU以外の格納元アドレス		4
//@[B001] 2015-02-12 壬生(追加) start
	uchar	newold;			// 新旧チェック					1
//@[B001] 2015-02-12 壬生(追加) end
} BNET_CHECK_TBL;


typedef struct _BNET_ANALOG_SET_TBL{		// B/NETアナログ出力解析テーブル
	ushort	support;		// 対応機種						2
	uchar	ch;				// チャンネル番号				1
	Settbl	proc;			// 処理モジュール				4
} BNET_ANALOG_SET_TBL;


typedef int (*CntMon)(uchar *frame, void *des);
typedef struct _BNET_CNT_MON_TBL{		// B/NETカウンタモニタ解析テーブル
	ushort	support;		// 対応機種						2
	uchar	ch;				// チャンネル番号				1
	uchar	watcherr;		// 時計ICエラーチェック有無		1
	CntMon	proc;			// 処理モジュール				4
	void	*des;			// 格納元アドレス				4
//@[B001] 2015-02-12 壬生(追加) start
	uchar	newold;			// 新旧チェック					1
//@[B001] 2015-02-12 壬生(追加) end
} BNET_CNT_MON_TBL;


typedef int (*CntSet)(uchar *frame);
typedef struct _BNET_CNT_SET_TBL{		// B/NETカウンタセット解析テーブル
	ushort	support;		// 対応機種						2
	uchar	ch;				// チャンネル番号				1
	uchar	watcherr;		// 時計ICエラーチェック有無		1
	CntSet	proc;			// 処理モジュール				4
//@[B001] 2015-02-12 壬生(追加) start
	uchar	newold;			// 新旧チェック					1
//@[B001] 2015-02-12 壬生(追加) end
} BNET_CNT_SET_TBL;


typedef struct _BNET_RX {		// BNET受信データ
	uchar	reply;				// リプライ有無
	uchar	pr;					// 優先コード
	uchar	sa;					// 自己アドレス
	uchar	da;					// 相手アドレス
	uchar	cc;					// 制御コード
	uchar	cmd;				// コマンド
	uchar	unit;				// ユニット
	uchar	gp;					// グループ
	uchar	ch;					// チャンネル
	uchar	index;				// BNET受信電文の解析テーブルのインデックス
} BNET_RX;

#endif	/* #ifndef BNET_H */
/**************************************************************************/
/* END OF FILE                                                            */
/**************************************************************************/
