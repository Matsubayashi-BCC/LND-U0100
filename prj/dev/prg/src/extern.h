/****************************************************************/
/*																*/
/*	機種名		：電子式遮断器用MDU「計測表示ユニット」部		*/
/*				：												*/
/*	ファイル名	：extern.h										*/
/*	処理名		：共通データ外部参照宣言ファイル				*/
/*																*/
/*	作成日		：2013-12-11 石坂								*/
/*																*/
/*	改定[-]		：xxxx-xx-xx			 						*/
/*	改定[D]		：2016-07-19 香川								*/
/*																*/
/*																*/
/****************************************************************/
/********************************************************************/
/*	＜改定履歴＞													*/
/*	[-]：シス仕(LND-B1016、LND-B1016-A)対応							*/
/*	[-50] 流用元からの変更(共通)									*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[D]：シス仕(LND-B1016-D)対応									*/
/*		 改定番号-1についても、同じ改定番号に含む					*/
/*	[D032-1]：インフォメーションのMODELの情報頁で					*/
/*			 Enterを5秒押下でF/Wバージョンを表示する				*/
/*																	*/
/********************************************************************/

/********************************************************************/
/*                  インクルードファイル部                        	*/
/********************************************************************/
#ifndef	COM_EXTERN_H
#define	COM_EXTERN_H
#include	<msp430f6746.h>
#include	<string.h>
#include	<math.h>
#include	<stdio.h>
#include	"typedef.h"
#include	"struct.h"
#include	"common/lib_com.h"

/********************************************************************/
/*	プログラム間共通データ(extern 宣言)								*/
/********************************************************************/
//@ 共通
extern	SYSINF			sysinf;					// (1)システム情報
extern	COM_TIM			com_tim;				// (2)タイマカウンタ
extern	ushort			err_status;				// (3)エラー情報
extern	ushort			err_status_bef;			// (4)前回エラー情報
extern	LCD_SET			lcd_set;				// (5)LCD設定値
extern	ushort			sw_data;				// (6)スイッチ判定値
//@ [-50] 2014-10-02 追加(吉井) start
extern	ushort			sw_time;				// (7)スイッチ押下時間(秒)
//@ [-50] 2014-10-02 追加(吉井) end
extern	REQ_INF			req_inf;				// (8)リクエスト情報
extern	SIG_INF			sig_inf;				// (9)信号監視情報
extern	LCD_DRV_INF		lcd_drv_inf;			// (10)LCDドライバ送信情報
extern	TEST_INF		test_inf;				// (11)試験情報
extern	ERR_CNT			err_cnt;				// (12)エラー情報カウンタ
extern	DEMO_INF		demo_inf;				// (13)デモモード情報
extern	I2C_CTL_INF		i2c_ctl_inf;			// (14)I2C制御情報
extern	TIME_INF		time_inf;				// (15)時刻情報
extern	TIMED_SET		timed_set;				// (16)時計設定データ(外部通信用)
extern	INCOM_TIMED_SET	incom_timed_set;		// (17)時計設定データ(内部通信用)
extern	DISPSTS			dispsts;				// (18)表示状態
extern	DISPCNT			dispcnt;				// (19)表示制御

//@ MDUメイン用共通データ(流用元：LND-E1006)
extern	METER			meter;					// (31)計測値データ
extern	SET_MON			set_mon;				// (32)設定値モニタデータ
extern	TRIP_INF		trip_inf;				// (33)事故情報データ
extern	ALARM_INF		alarm_inf;				// (34)警報情報データ
extern	IN_COM_INF		in_com_inf;				// (35)内部通信情報
extern	SET_REQ			set_req;				// (36)設定要求
extern	SET_REQ			set_req_buff;			// (37)設定要求バッファ

//@ パネルカット用共通データ(流用元：LND-E1007)
extern	METER			d_meter;				// (41)計測値データ
extern	SET_MON			d_set_mon;				// (42)設定値モニタデータ
extern	TRIP_INF		d_trip_inf;				// (43)事故情報データ
extern	ALARM_INF		d_alarm_inf;			// (44)警報情報データ
extern	IN_COM_INF		d_in_com_inf;			// (45)内部通信情報
extern	SET_REQ			d_set_req;				// (46)設定要求

//@ [-50]2014-10-27 追加(三並) start
extern	ushort			sw_last_status;			// (51)スイッチ入力前回状態
//@ [-50]2014-10-27 追加(三並) end

/********************************************************************/
/*	プログラム間共通テーブル(extern 宣言)							*/
/********************************************************************/
extern		const uchar		fw_version;					// F/Wバージョン
														
enum {								// B/NET カウンタモニタ S/Wバージョン 
	ENUM_BNETSWVER_H = 0,			//H
	ENUM_BNETSWVER_M,				//M
	ENUM_BNETSWVER_L,				//L
	ENUM_BNETSWVER_MAX				//MAX
};

extern const CHECK_USDATA eeprom_lcd_chk_tbl[];			// LCD設定値データ範囲テーブル
extern const CHECK_UCDATA eeprom_disp_chk_tbl[];		// 表示状態データ範囲テーブル
extern const CHECK_DATA1 disp_status_chk[];				// データ範囲テーブル
extern const ushort ct_ratio_tbl[];						// CT定格電流値テーブル
//@ [D032-1] 2016-07-19 変更(香川)start
extern const uchar FWVerTbl[];							// 大型表示器F/Wバージョン
//@ [D032-1] 2016-07-19 変更(香川)end

//@[P001] 2020-02-19 追加(大久保) start
//	機種コード
extern const uchar model_code[2]; 						// 機種コード
//@[P001] 2020-02-19 追加(大久保) end

#endif	// #ifndef_COM_EXTERN_H_
