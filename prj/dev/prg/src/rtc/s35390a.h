/****************************************************************/
/*																*/
/*	機種名		：電子式遮断器用MDU「計測表示ユニット」部		*/
/*				：												*/
/*	ファイル名	：s35390a.h										*/
/*	処理名		：s35390aデバイス定義							*/
/*																*/
/*	作成日		：2013-10-23	吉井							*/
/*																*/
/*	改定[ ]		：						 						*/
/*																*/
/****************************************************************/
/********************************************************************/
/*	＜改定履歴＞													*/
/*	[-90] 流用元からの変更(I2C通信)									*/
/*																	*/
/********************************************************************/
#ifndef	_S35390A_H_										// #ifndef	_S35390A_H_
#define	_S35390A_H_

/******************/
/* デバイスコード */
/******************/
#define	DEVCODE_RTC		(0x0030)						// 0b*********0110***

/************************/
/* ステータスレジスタ１ */
/************************/
#define RTCCMD_STSREG1			(DEVCODE_RTC | 0x0000)	// アクセスコマンド (ステータスレジスタ１アクセスコマンド=000b)
#define RTCCMD_STSREG1_DLEN		(1)						// アクセスデータバイト
#define	__STSREG1_RESET			(0x80)					//   w  1:initialize
#define	__STSREG1_12OR24		(0x40)					//   rw 0:12時間表示、1:24時間表示
#define	__STSREG1_SC0			(0x20)					//   rw ※for user.
#define	__STSREG1_SC1			(0x10)					//   rw ※for user.
#define	__STSREG1_INT1			(0x08)					//   r  1:occur、リードクリア
#define	__STSREG1_INT2			(0x04)					//   r  1:occur、リードクリア
#define	__STSREG1_BLD			(0x02)					//   r  1:電源電圧低下
#define	__STSREG1_POC			(0x01)					//   r  1:パワーオン検出、リードクリア

/************************/
/* ステータスレジスタ２ */
/************************/
#define RTCCMD_STSREG2			(DEVCODE_RTC | 0x0001)	//	アクセスコマンド (ステータスレジスタ２アクセスコマンド=001b)
#define RTCCMD_STSREG2_DLEN		(1)						//	アクセスデータバイト
#define	__STSREG2_INT1FE		(0x80)					//   w  (32kE,INT1AE,INT1ME,INT1FE) = (0,0,0,0):割込みなし、(0,*,0,1):周波数設定出力
#define	__STSREG2_INT1ME		(0x40)					//   rw                               (0,*,1,0):分単位エッジ割込み、(0,0,1,1):分単位定常割込み1
#define	__STSREG2_INT1AE		(0x20)					//   rw                               (0,1,0,0):アラーム１割込み、(0,1,1,1):分単位定常割込み2
#define	__STSREG2_32kE			(0x10)					//   rw                               (1,*,*,*):32.768kHz出力
#define	__STSREG2_INT2FE		(0x08)					//   rw (AE,ME,FE) = (0,0,0):割込みなし、(*,0,1):周波数設定出力
#define	__STSREG2_INT2ME		(0x04)					//   rw              (*,1,0):分単位エッジ割込み、(*,1,1):分単位定常割込み1
#define	__STSREG2_INT2AE		(0x02)					//   rw              (1,0,0):アラーム2割込み
#define	__STSREG2_TEST			(0x01)					//   r  ※for maker. 0で使用のこと。

/************************/
/* リアルタイムデータ１ */
/************************/
#define RTCCMD_REALTIME1		(DEVCODE_RTC | 0x0002)	// リアルタイムデータ１ (リアルタイムデータ１アクセスコマンド=010b)
#define RTCCMD_REALTIME1_DLEN	(7)						// リアルタイムデータ１データ長
enum{				// 時刻データ
	DPOS_YY = 0x00,	// 年
	DPOS_MM,		// 月
	DPOS_DD,		// 日
	DPOS_WW,		// 曜日
	DPOS_hh,		// 時
	DPOS_mm,		// 分
	DPOS_ss			// 秒
};

/************************/
/* リアルタイムデータ２ */
/************************/
#define RTCCMD_REALTIME2		(DEVCODE_RTC | 0x0003)	// リアルタイムデータ２ (リアルタイムデータ２アクセスコマンド=011b)
#define RTCCMD_REALTIME2_DLEN	(3)						// リアルタイムデータ２データ長

/****************/
/* INT1レジスタ */
/****************/
#define RTCCMD_INTREG1			(DEVCODE_RTC | 0x0004)	// INT1レジスタ (INT1レジスタアクセスコマンド=100b)
#define RTCCMD_INTREG1_DLEN		(3)						// INT1レジスタデータ長

/****************/
/* INT2レジスタ */
/****************/
#define RTCCMD_INTREG2			(DEVCODE_RTC | 0x0005)	// INT2レジスタ (INT2レジスタアクセスコマンド=101b)
#define RTCCMD_INTREG2_DLEN		(3)						// INT2レジスタデータ長

/************************/
/* クロック補正レジスタ */
/************************/
#define RTCCMD_CLKREG			(DEVCODE_RTC | 0x0006)	// クロック補正レジスタ (クロック補正レジスタアクセスコマンド=110b)
#define RTCCMD_CLKREG_DLEN		(1)						// クロック補正レジスタデータ長

/******************/
/* フリーレジスタ */
/******************/
#define RTCCMD_FREEREG			(DEVCODE_RTC | 0x0007)	// フリーレジスタ (フリーレジスタアクセスコマンド=111b)
#define RTCCMD_FREEREG_DLEN		(1)						// フリーレジスタデータ長

/**************/
/* マクロ定義 */
/**************/
/* 上位4ビット変換テーブル */
static const uchar rtc_chg_up_tbl[16] =
{
	0x00,0x80,0x40,0xC0,0x20,0xA0,0x60,0xE0,
	0x10,0x90,0x50,0xD0,0x30,0xB0,0x70,0xF0
};
/* 下位4ビット変換テーブル */
static const uchar rtc_chg_low_tbl[16] =
{
	0x00,0x08,0x04,0x0C,0x02,0x0A,0x06,0x0E,
	0x01,0x09,0x05,0x0D,0x03,0x0B,0x07,0x0F
};
#define RTCDEV_BITCONV(data)	( rtc_chg_up_tbl[ ( data & 0x0F ) ] | rtc_chg_low_tbl[ ( ( data >> 4 ) & 0x0F ) ] )	// ビット変換マクロ (B7→B0, B6→B1, B5→B2,……B0→B7)

#define RTC_OK		(0)		// 成功
#define RTC_NG		(1)		// 失敗
//@[-90] 2014-10-24 削除(吉川) start
//@#define RTC_WAIT	(2)		// 待機
//@[-90] 2014-10-24 削除(吉川) end

#endif													//# endif
