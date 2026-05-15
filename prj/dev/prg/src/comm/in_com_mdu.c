/********************************************************************/
/*																	*/
/*	機種名		：電子式遮断器用MDU「計測表示ユニット」部			*/
/*																	*/
/*	ファイル名	：in_com_mdu.c										*/
/*	処理名		：内部通信プログラム(MDUメイン)						*/
/*																	*/
/*	作成日		：2014-02-05  石坂									*/
/*																	*/
/*	改定[-]		：xxxx-xx-xx  			 							*/
/*	改定[C]		：2015-05-15  香川		 							*/
/*	改定[F]		：2016-12-13  吉井		 							*/
/*	改定[K]		：2018-04-23  吉川		 							*/
/*																	*/
/********************************************************************/
/********************************************************************/
/*	＜変更履歴＞													*/
/*	[-]：シス仕(LND-B1016、LND-B1016-A)対応							*/
/*	[-80] 流用元からの変更(内部通信)								*/
/*																	*/
/*	<組合わせ試験不具合による改定>									*/
/*	[A101] 異常電文受信時にFRAMにUARTエラーが書き込まれない不具合	*/
/*		   修正														*/
/*		   [障害通知書番号：NS00205]								*/
/*																	*/
/*	<システム試験障害・組合せ試験障害による改定>					*/
/*	[C]：シス仕(LND-B1016-C)対応									*/
/*	[C102] 内部通信のコマンドバージョン不一致時の動作。				*/
/*		   [障害通知書番号：N00051]									*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[F]：シス仕(LND-B1016-E)対応									*/
/*	[F010] ：	外部出力機能設定が電力量パルス出力の場合、			*/
/*				伝送種別：電力量パルス出力(04h) をリプライする。	*/
/*																	*/
/*	<システム仕様書変更による改定>									*/
/*	[K]：シス仕(LND-B1016-K)対応									*/
/*	[K020]：流用元からの変更(modbus)に伴う修正						*/
/*	[K030]：計測データ(MDU 現在値)通報受信時、						*/
/*			ETR 計測値(電流現在最大値)をメーカー判別コードとする。	*/
/*			(処理・定義名は変えず、コメントのみ変更)				*/
/*																	*/
/********************************************************************/

/********************************************************************/
/*                  インクルードファイル部                          */
/********************************************************************/
#include	"in_com.h"

enum {															// 設定用ステータス
	SET_IDLE = 0x00,											// 設定アイドル
	SET_END_WAIT												// 設定終了待ち
};

/********************************************************************
*      			外部関数宣言部                                  *
********************************************************************/
extern uchar	get_bnet_address(uchar* p_address);				// B/NETアドレス取得					<1.5>
extern uchar	get_cclink_address(uchar* p_address);			// CCLINKアドレス取得					<1.3>
//@ [K020] 2018-04-23 追加 (吉川）start
extern uchar	get_modbus_address(uchar* p_address);			// Modbusアドレス取得					<1.6>
//@ [K020] 2018-04-23 追加 (吉川）end

/*******************************************************************
*                  内部関数宣言部  （プロトタイプ宣言）            *
********************************************************************/
static	void	emg_data_chk(void);								// 事故情報通報処理						<COM.MDU.1.1>
static	void	emg_data_ana(void);								// 事故データ解析処理					<COM.MDU.1.1.1>
static	uchar	emg_data_calc(void);							// 事故電流算出処理						<COM.MDU.1.1.1.1>
static	void	com_data_chk(void);								// 通信処理								<COM.MDU.1.2>
static	void	in_com_idle(void);								// アイドル通信処理						<COM.MDU.1.2.1>
static	void	in_com_odrf(void);								// オーダフレーム解析					<COM.MDU.1.2.2>
static	uchar	in_com_odrf_ana(void);							// オーダフレーム解析処理				<COM.MDU.1.2.2.1>
static	uchar	in_com_odrf_ana_ft_da(void);					// ヘッダフレーム解析					<COM.MDU.1.2.2.1.1>
static	void	in_com_odrf_ana_cmd_rep_tester(void);			// テスタ用個別テスト用コマンド受信処理	<COM.MDU.1.2.2.1.1.1>
static	uchar	in_com_odrf_ana_cmd_data(void);					// コマンド解析処理						<COM.MDU.1.2.2.1.2>
//@[-80] 2014-10-11 吉井(追加) start
static	void	update_format_info(uchar cmdpos, uchar info);	// フォーマット更新処理					<COM.MDU.1.2.2.1.2.1>
//@[-80] 2014-10-11 吉井(追加) end
//@[C102] 2015-05-15 追加(香川) start
static	uchar	in_com_check_cmd(const uchar cmd_no, const uchar length, const uchar isSpecialFormat);
																// コマンドチェック処理					<COM.MDU.1.2.2.1.2.2>
//@[C102] 2015-05-15 追加(香川) end
static	void	in_com_wait_repf(void);							// リプライフレーム送信待ち				<COM.MDU.1.2.3>
static	uchar	in_com_odrf_ana_cmd_moni_attr(void);			// 属性モニタ交信処理					<COM.MDU.1.2.3.1>
static	uchar	in_com_odrf_ana_cmd_moni_alrm(void);			// 警報データ通報処理					<COM.MDU.1.2.3.2>
static	uchar	in_com_odrf_ana_cmd_moni_etr(void);				// 設定データ(ETR)通報処理				<COM.MDU.1.2.3.3>
static	uchar	in_com_odrf_ana_cmd_moni_mdu(void);				// 設定データ(MDU)通報処理				<COM.MDU.1.2.3.4>
static	uchar	in_com_odrf_ana_cmd_moni_mdu_val(void);			// 計測データ(MDU現在値)通報処理		<COM.MDU.1.2.3.5>
static	uchar	in_com_odrf_ana_cmd_moni_mdu_max(void);			// 計測データ(MDU最大値)通報処理		<COM.MDU.1.2.3.6>
static	uchar	in_com_odrf_ana_cmd_moni_mdu_etrnv(void);		// 計測データ(ETR/NV)通報処理			<COM.MDU.1.2.3.7>
static	uchar	in_com_odrf_ana_cmd_moni_attrmon(void);			// 属性モニタ処理						<COM.MDU.1.2.3.8>
static	uchar	in_com_odrf_ana_cmd_set_etr_req(void);			// 設定変更要求(ETR)交信処理			<COM.MDU.1.2.3.11>
static	uchar	in_com_odrf_ana_cmd_set_mdu_req(void);			// 設定変更要求(MDU)交信処理			<COM.MDU.1.2.3.12>
static	uchar	in_com_odrf_ana_cmd_moni_time(void);			// 現在時刻モニタ交信処理				<COM.MDU.1.2.3.15>
static	uchar	in_com_odrf_ana_cmd_set_time(void);				// 現在時刻セット交信処理				<COM.MDU.1.2.3.16>
static	uchar	in_com_odrf_ana_cmd_set_time_test(void);		// 時計IC試験処理						<COM.MDU.1.2.3.17>
static	uchar	in_com_odrf_ana_cmd_set_bnet_test(void);		// B/NET伝送機能試験処理				<COM.MDU.1.2.3.18>
static	uchar	in_com_odrf_ana_cmd_moni_alrm_test(void);		// 警報通報処理（個別テスト用コマンド）	<COM.MDU.1.2.3.19>

static	void	in_com_make_repf(void);							// リプライフレーム作成					<COM.MDU.1.2.4>
static	void	in_com_tx_repf(void);							// リプライフレーム送信					<COM.MDU.1.2.5>
static	void	bnet_test_chk(void);							// B/NET伝送機能試験監視				<COM.MDU.1.3>
static	void	in_com_err_chk(void);							// 内部通信異常監視						<COM.MDU.1.4>
static	void	test_mode_chk(void);							// テストモード監視						<COM.MDU.1.6>
static	void	set_req_reset(void);							// 設定要求リセット処理					<A.1>
static	void	set_alrm_data(uchar offs);						// 警報データ設定処理					<A.2>
static	void	make_header(void);								// リプライヘッダ作成					<A.3>
static	void	make_footer(void);								// リプライフッタ作成					<A.4>
static	void	set_error_timer(void);							// 異常表示タイマ設定処理				<A.5>
static	void	make_data_cominfo(void);						// データ作成処理(伝送情報)				<A.6>

/********************************************************************
*					プログラム間共通データ外部参照宣言部			*
********************************************************************/

/********************************************************************
*					モジュール間共通データ							*
********************************************************************/
__no_init	static	uchar		set_time_sts;					//	現在時刻セット用ステータス
__no_init	static	uchar		set_time_test_sts;				//	時計IC試験用ステータス

//@[C102] 2015-05-15 追加(香川) start
static	uchar	isVersionError;									// 内部通信バージョンエラー
//@[C102] 2015-05-15 追加(香川) end

/********************************************************************
*					テーブル宣言部									*
********************************************************************/
//===================================================
//	属性('UM')
//===================================================
static const uchar	attribute_tbl[2] = {
	'M','U'
};

//	スレーブ通信処理テーブル 
static const incom_fun incom_slave_tbl[] = {					//	内部通信通信ステータス		実行モジュール 
	&in_com_idle,												//	0:アイドル					アイドル通信処理
	&in_com_odrf,												//	1:オーダーフレーム解析		オーダーフレーム解析
	&in_com_wait_repf,											//	2:リプライフレーム送信待ち	リプライフレーム送信待ち
	&in_com_make_repf,											//	3:リプライフレーム作成		リプライフレーム作成
	&in_com_tx_repf												//	4:リプライフレーム送信		リプライフレーム送信
};

//@[-80] 2014-10-11 吉井(変更) start
//@typedef uchar (*act_m)(void);
//@typedef struct _SL_ORD_F_CHK {									//	データ部解析テーブル構造体 
//@	uchar		cmd;											// コマンド
//@	uchar		chk_sub;										// D1,D2コマンドあり(ON:あり,OFF:なし)
//@	uchar		d1_cmd;											// D1コマンド(必要ない場合は00ｈとする)
//@	uchar		d2_cmd;											// D2コマンド(必要ない場合は00ｈとする)
//@	uchar		len;											// データ長 
//@	act_m		m_adr;											// 処理モジュール 
//@} SL_ORD_F_CHK;
//@
//@#define		SLV_CMD_NUM		((uchar)15)							//15
//@
//@static const SL_ORD_F_CHK slv_ordf_tbl[SLV_CMD_NUM] = {
//@	{	0x01,OFF,0x00,0x00,0x00,&in_com_odrf_ana_cmd_moni_attr			},			// 属性モニタ交信処理
//@	{	0x21,OFF,0x00,0x00,0x06,&in_com_odrf_ana_cmd_moni_alrm			},			// 警報データ通報処理
//@	{	0x31,OFF,0x00,0x00,0x4A,&in_com_odrf_ana_cmd_moni_etr			},			// 設定データ(ETR)通報処理
//@	{	0x36,OFF,0x00,0x00,0x14,&in_com_odrf_ana_cmd_moni_mdu			},			// 設定データ(MDU)通報処理
//@	{	0x41,OFF,0x00,0x00,0xD0,&in_com_odrf_ana_cmd_moni_mdu_val		},			// 計測データ(MDU現在値)通報処理
//@	{	0x42,OFF,0x00,0x00,0xCE,&in_com_odrf_ana_cmd_moni_mdu_max		},			// 計測データ(MDU最大値)通報処理
//@	{	0x49,OFF,0x00,0x00,0x2E,&in_com_odrf_ana_cmd_moni_mdu_etrnv		},			// 計測データ(ETR/NV)通報処理
//@	{	0xB2,ON, 0x01,0x01,0x02,&in_com_odrf_ana_cmd_moni_attrmon		},			// 属性モニタ交信処理
//@	{	0x39,OFF,0x00,0x00,0x00,&in_com_odrf_ana_cmd_moni_time			},			// 現在時刻モニタ交信処理
//@	{	0xA3,OFF,0x00,0x00,0x00,&in_com_odrf_ana_cmd_set_etr_req		},			// 設定変更要求(ETR)交信処理
//@	{	0xA6,OFF,0x00,0x00,0x00,&in_com_odrf_ana_cmd_set_mdu_req		},			// 設定変更要求(MDU)交信処理
//@	{	0xAD,OFF,0x00,0x00,0x06,&in_com_odrf_ana_cmd_set_time			},			// 現在時刻セット交信処理
//@	{	0xC2,ON, 0x51,0x02,0x02,&in_com_odrf_ana_cmd_set_time_test		},			// 時計IC試験処理
//@	{	0xC2,ON, 0x51,0x03,0x02,&in_com_odrf_ana_cmd_set_bnet_test		},			// B/NET伝送機能試験処理
//@	{	0xC2,ON, 0x11,0x21,0x08,&in_com_odrf_ana_cmd_moni_alrm_test		}			// 警報通報処理
//@};
enum {
	SLV_CMD_MONI_ATTR = 0,																// 属性モニタ交信
	SLV_CMD_MONI_ALRM,																	// 警報データ通報
	SLV_CMD_MONI_ETR,																	// 設定データ(ETR)通報
	SLV_CMD_MONI_MDU,																	// 設定データ(MDU)通報
	SLV_CMD_MONI_MDU_VAL,																// 計測データ(MDU現在値)通報
	SLV_CMD_MONI_MDU_MAX,																// 計測データ(MDU最大値)通報
	SLV_CMD_MONI_MDU_ETRNV,																// 計測データ(ETR/NV)通報
	SLV_CMD_MONI_ATTRMON,																// 属性モニタ交信
	SLV_CMD_MONI_TIME,																	// 現在時刻モニタ交信
	SLV_CMD_SET_ETR_REQ,																// 設定変更要求(ETR)交信
	SLV_CMD_SET_MDU_REQ,																// 設定変更要求(MDU)交信
	SLV_CMD_SET_TIME,																	// 現在時刻セット交信
	SLV_CMD_SET_TIME_TEST,																// 時計IC試験
	SLV_CMD_SET_BNET_TEST,																// B/NET伝送機能試験
	SLV_CMD_MONI_ALRM_TEST,																// 警報通報処理
	SLV_CMD_NUM
};
static const SL_ORD_F_CHK slv_ordf_tbl[SLV_CMD_NUM] = {
	{	0x01,OFF,0x00,0x00,0x00,0x00,NULL,&in_com_odrf_ana_cmd_moni_attr		},		// 属性モニタ交信処理
	{	0x21,OFF,0x00,0x00,0x06,0x06,NULL,&in_com_odrf_ana_cmd_moni_alrm		},		// 警報データ通報処理
	{	0x31,OFF,0x00,0x00,0x4A,0x4A,NULL,&in_com_odrf_ana_cmd_moni_etr			},		// 設定データ(ETR)通報処理
	{	0x36,OFF,0x00,0x00,0x14,0x14,NULL,&in_com_odrf_ana_cmd_moni_mdu			},		// 設定データ(MDU)通報処理
	{	0x41,OFF,0x00,0x00,0xD0,0xDA,NULL,&in_com_odrf_ana_cmd_moni_mdu_val		},		// 計測データ(MDU現在値)通報処理
	{	0x42,OFF,0x00,0x00,0xCE,0xD4,NULL,&in_com_odrf_ana_cmd_moni_mdu_max		},		// 計測データ(MDU最大値)通報処理
	{	0x49,OFF,0x00,0x00,0x2E,0x2E,NULL,&in_com_odrf_ana_cmd_moni_mdu_etrnv	},		// 計測データ(ETR/NV)通報処理
	{	0xB2,ON, 0x01,0x01,0x02,0x02,NULL,&in_com_odrf_ana_cmd_moni_attrmon		},		// 属性モニタ交信処理
	{	0x39,OFF,0x00,0x00,0x00,0x00,NULL,&in_com_odrf_ana_cmd_moni_time		},		// 現在時刻モニタ交信処理
	{	0xA3,OFF,0x00,0x00,0x00,0x00,NULL,&in_com_odrf_ana_cmd_set_etr_req		},		// 設定変更要求(ETR)交信処理
	{	0xA6,OFF,0x00,0x00,0x00,0x00,NULL,&in_com_odrf_ana_cmd_set_mdu_req		},		// 設定変更要求(MDU)交信処理
	{	0xAD,OFF,0x00,0x00,0x06,0x06,NULL,&in_com_odrf_ana_cmd_set_time			},		// 現在時刻セット交信処理
	{	0xC2,ON, 0x51,0x02,0x02,0x02,NULL,&in_com_odrf_ana_cmd_set_time_test	},		// 時計IC試験処理
	{	0xC2,ON, 0x51,0x03,0x02,0x02,NULL,&in_com_odrf_ana_cmd_set_bnet_test	},		// B/NET伝送機能試験処理
	{	0xC2,ON, 0x11,0x21,0x08,0x08,NULL,&in_com_odrf_ana_cmd_moni_alrm_test	}		// 警報通報処理
};
__no_init	static	uchar		fmtinfo[SLV_CMD_NUM];									// フォーマット情報
//@[-80] 2014-10-11 吉井(変更) end

//@[-80] 2014-10-11 吉井(変更) start
//@static const REP_DATA req_send_data_tbl[] = {
//@	{	0, 		0,   	0   	},				// リプライなし
//@	{	13,		0x03,	0x01	},				// 属性モニタリプライ
//@	{	13,		0x03,	0xb2	},				// 属性モニタリプライ
//@	{	11,		0x01,	0xb2	},				// ポート状態モニタリプライ
//@	{	10,		0x00,	0x06	},				// 子局個別試験ACK電文
//@	{	11,		0x01,	0x15	},				// 子局個別試験NACK電文
//@	{	10,		0x00,	0xa3	},				// 設定データ(ETR/NV)：設定要求なし
//@	{	66,		0x38,	0xa3	},				// 設定データ(ETR/NV)：設定要求あり
//@	{	10,		0x00,	0xa6	},				// 設定データ(MDU)：設定要求なし
//@	{	60,		0x32,	0xa6	},				// 設定データ(MDU)：設定要求あり
//@	{	16,		0x06,	0x39	},				// 現在時刻モニタリプライ
//@	{	10,		0x00,	0x07	},				// 子局個別試験ACK電文
//@	{	11,		0x01,	0x16	}				// 子局個別試験NACK電文
//@};
static const REP_DATA req_send_data_tbl[] = {
	{	0,		0,   	0,		0,   	0   	},				// リプライなし
	{	13,		0x03,	13,		0x03,	0x01	},				// 属性モニタリプライ
	{	13,		0x03,	13,		0x03,	0xb2	},				// 属性モニタリプライ
	{	11,		0x01,	11,		0x01,	0xb2	},				// ポート状態モニタリプライ
	{	10,		0x00,	10,		0x00,	0x06	},				// 子局個別試験ACK電文
	{	11,		0x01,	11,		0x01,	0x15	},				// 子局個別試験NACK電文
	{	10,		0x00,	10,		0x00,	0xa3	},				// 設定データ(ETR/NV)：設定要求なし
	{	66,		0x38,	66,		0x38,	0xa3	},				// 設定データ(ETR/NV)：設定要求あり
	{	10,		0x00,	10,		0x00,	0xa6	},				// 設定データ(MDU)：設定要求なし
	{	60,		0x32,	66,		0x38,	0xa6	},				// 設定データ(MDU)：設定要求あり
	{	16,		0x06,	18,		0x08,	0x39	},				// 現在時刻モニタリプライ
	{	10,		0x00,	10,		0x00,	0x07	},				// 子局個別試験ACK電文
	{	11,		0x01,	11,		0x01,	0x16	}				// 子局個別試験NACK電文
};
//@[-80] 2014-10-11 吉井(変更) end

enum {											// リプライ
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
	REP_MON_TIME,								// 現在時刻モニタリプライ
	REP_MON_ACK_TEST,							// 13:ACK電文（個別スルーテスト用）
	REP_MON_NACK_TEST							// 14:NACK電文（個別スルーテスト用）
};

//==================================================================
// 警報モニタテーブル
//==================================================================
static const SET_TBL	rep_alm_type_set_tbl[RPL_TBL_ALM_MAX] =		// 警報データ設定テーブル
{
	//	size	adr
	{	2,		(uchar *)&alarm_inf.alarm1					},		// 警報データ１
	{	2,		(uchar *)&alarm_inf.alarm2					},		// 警報データ２
	{	2,		(uchar *)&alarm_inf.alarm3					},		// 警報データ３
	{	0,		(uchar *)NULL								}
};

//==================================================================
// 設定値モニタ(ETR)テーブル
//==================================================================
static const SET_TBL	rep_etr_type_set_tbl[RPL_TBL_ETR_MAX] =		// 設定値モニタ(ETR)設定テーブル
{
	//	size	adr
	// ETR1設定データ構造体
	{	2,		(uchar *)&set_mon.etr.etr1.btype			},		// 遮断器種別
	{	2,		(uchar *)&set_mon.etr.etr1.pole				},		// 極数
	{	2,		(uchar *)&set_mon.etr.etr1.utype			},		// 用途別種別
	{	2,		(uchar *)&set_mon.etr.etr1.etrsw			},		// ETR機能有無
	{	2,		(uchar *)&set_mon.etr.etr1.iaf				},		// アンペアフレーム
	{	2,		(uchar *)&set_mon.etr.etr1.ict				},		// CT定格電流
	{	2,		(uchar *)&set_mon.etr.etr1.emax_rat			},		// 漏電最大定格感度電流
	// ETR2設定データ構造体
	{	2,		(uchar *)&set_mon.etr.etr2.ir				},		// 設定電流Ir
	{	2,		(uchar *)&set_mon.etr.etr2.ii				},		// 瞬時引きはずし電流Ii
	{	2,		(uchar *)&set_mon.etr.etr2.inst_ir			},		// INST基準値
	{	2,		(uchar *)&set_mon.etr.etr2.idn				},		// 漏電感度電流設定値
	{	2,		(uchar *)&set_mon.etr.etr2.te				},		// 漏電動作時間設定値
	// ETR3設定データ構造体
	{	2,		(uchar *)&set_mon.etr.etr3.pal_sel			},		// プレアラ－ム設定情報
	{	2,		(uchar *)&set_mon.etr.etr3.ip1				},		// PAL1ピックアップ電流
	{	2,		(uchar *)&set_mon.etr.etr3.ip1t				},		// PAL1時限設定電流
	{	2,		(uchar *)&set_mon.etr.etr3.tp1				},		// PAL1動作時間
	{	2,		(uchar *)&set_mon.etr.etr3.ip2				},		// PAL2ピックアップ電流
	{	2,		(uchar *)&set_mon.etr.etr3.ip2t				},		// PAL2時限設定電流
	{	2,		(uchar *)&set_mon.etr.etr3.tp2				},		// PAL2動作時間
	// ETR4設定データ構造体
	{	2,		(uchar *)&set_mon.etr.etr4.trip_sel			},		// 過電流引きはずし設定情報
	{	2,		(uchar *)&set_mon.etr.etr4.is				},		// STDピックアップ電流設定値
	{	2,		(uchar *)&set_mon.etr.etr4.ts				},		// STD動作時間設定値
	{	2,		(uchar *)&set_mon.etr.etr4.ig				},		// GFRピックアップ電流設定値
	{	2,		(uchar *)&set_mon.etr.etr4.tg				},		// GFR動作時間設定値
	{	2,		(uchar *)&set_mon.etr.etr4.il				},		// LTD設定電流値
	{	2,		(uchar *)&set_mon.etr.etr4.tl				},		// LTD動作時間設定値
	// ETR5設定データ構造体
	{	2,		(uchar *)&set_mon.etr.etr5.al_sel			},		// アラーム設定情報
	{	2,		(uchar *)&set_mon.etr.etr5.ide_al_pu_set	},		// 電流デマンド設定値
	{	2,		(uchar *)&set_mon.etr.etr5.t_ide			},		// 電流デマンド時限設定
	{	2,		(uchar *)&set_mon.etr.etr5.iub_al_pu_set	},		// 不平衡アラーム設定
	{	2,		(uchar *)&set_mon.etr.etr5.t_iub_al			},		// 不平衡アラーム動作時間
	{	2,		(uchar *)&set_mon.etr.etr5.i_lal_pu_set		},		// 欠相アラーム設定
	{	2,		(uchar *)&set_mon.etr.etr5.t_i_lal			},		// 欠相アラーム動作時間
	{	2,		(uchar *)&set_mon.etr.etr5.tal_pu_set		},		// TALピックアップ温度
	{	2,		(uchar *)&set_mon.etr.etr5.t_tal			},		// TAL動作時間
	{	2,		(uchar *)&set_mon.etr.etr5.ie_pal			},		// EPAL感度電流
	{	2,		(uchar *)&set_mon.etr.etr5.te_pal			},		// EPAL動作時間
	{	0,		(uchar *)NULL								}
};

//==================================================================
// 設定値モニタ(MDU)テーブル
//==================================================================
static const SET_TBL	rep_mdu_type_set_tbl[RPL_TBL_MDU_MAX] =		// 設定値モニタ(MDU)設定テーブル
{
	//	size	adr
	// 設定値モニタ(MDU)データ構造体
	{	2,		(uchar *)&set_mon.mdu.phase					},		// 相線式
	{	2,		(uchar *)&set_mon.mdu.set_phase				},		// 相切替設定値
	{	2,		(uchar *)&set_mon.mdu.alarm_type			},		// 警報保持方式
	{	2,		(uchar *)&set_mon.mdu.dm					},		// デマンド時限
	{	2,		(uchar *)&set_mon.mdu.al_hi_idm				},		// 電流デマンド上限警報設定値
	{	2,		(uchar *)&set_mon.mdu.al_low_idm			},		// 電流デマンド下限警報設定値
	{	2,		(uchar *)&set_mon.mdu.chk_alarm				},		// 上下限通報監視要否
	{	2,		(uchar *)&set_mon.mdu.mask_alarm			},		// 上限値警報・下限値警報マスク
	{	2,		(uchar *)&set_mon.mdu.pulse					},		// パルス単位
	{	2,		(uchar *)&set_mon.mdu.bnet					},		// B/NET接続有無設定値
	{	0,		(uchar *)NULL								}
};

//==================================================================
// 計測データ(MDU現在値)テーブル
//==================================================================
static const SET_TBL	rep_mdu_type_val_tbl[RPL_TBL_MDU_VAL_MAX] =	// 計測データ(MDU現在値)設定テーブル
{
	//	size	adr
	// 計測データ(MDU現在値)構造体
	{	2,		(uchar *)&meter.mdu.i_data[0]				},		// 負荷電流現在値[0]
	{	2,		(uchar *)&meter.mdu.i_data[1]				},		// 負荷電流現在値[1]
	{	2,		(uchar *)&meter.mdu.i_data[2]				},		// 負荷電流現在値[2]
	{	2,		(uchar *)&meter.mdu.i_data[3]				},		// 負荷電流現在値[3]
	{	2,		(uchar *)&meter.mdu.i_avr_data				},		// 負荷平均電流現在値
	{	2,		(uchar *)&meter.mdu.iap_max_data			},		// 最大相電流現在値
	{	2,		(uchar *)&meter.mdu.id_data[0]				},		// 負荷電流デマンド現在値[0]
	{	2,		(uchar *)&meter.mdu.id_data[1]				},		// 負荷電流デマンド現在値[1]
	{	2,		(uchar *)&meter.mdu.id_data[2]				},		// 負荷電流デマンド現在値[2]
	{	2,		(uchar *)&meter.mdu.id_data[3]				},		// 負荷電流デマンド現在値[3]
	{	2,		(uchar *)&meter.mdu.iapd_max_data			},		// 最大相電流デマンド現在値
	{	2,		(uchar *)&meter.mdu.v_data[0]				},		// 線間電圧現在値[0]
	{	2,		(uchar *)&meter.mdu.v_data[1]				},		// 線間電圧現在値[1]
	{	2,		(uchar *)&meter.mdu.v_data[2]				},		// 線間電圧現在値[2]
	{	2,		(uchar *)&meter.mdu.v_data[3]				},		// 線間電圧現在値[3]
	{	2,		(uchar *)&meter.mdu.v_data[4]				},		// 線間電圧現在値[4]
	{	2,		(uchar *)&meter.mdu.v_data[5]				},		// 線間電圧現在値[5]
	{	2,		(uchar *)&meter.mdu.v_avr_data				},		// 電圧現在平均値
	{	6,		(uchar *)&meter.mdu.w_data					},		// 電力現在値
	{	6,		(uchar *)&meter.mdu.wd_data					},		// 電力デマンド現在値
	{	6,		(uchar *)&meter.mdu.var_data				},		// 無効電力現在値
	{	6,		(uchar *)&meter.mdu.vard_data				},		// 無効電力デマンド現在値
	{	2,		(uchar *)&meter.mdu.ig_data					},		// 漏洩電流現在値
	{	2,		(uchar *)&meter.mdu.igd_data				},		// 漏洩電流デマンド現在値
	{	2,		(uchar *)&meter.mdu.igh_data				},		// 高調波含有漏洩電流現在値
	{	2,		(uchar *)&meter.mdu.ighd_data				},		// 高調波含有漏洩電流デマンド現在値
	{	2,		(uchar *)&meter.mdu.pf_data					},		// 力率現在値
	{	2,		(uchar *)&meter.mdu.freq					},		// 周波数現在値
	{	6,		(uchar *)&meter.mdu.wh_data					},		// 電力量現在値
	{	6,		(uchar *)&meter.mdu.varh_data				},		// 無効電力量現在値
	{	2,		(uchar *)&meter.mdu.ih_data[0][0]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[0][1]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[0][2]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[0][3]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[0][4]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[0][5]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[0][6]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[0][7]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[0][8]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[0][9]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[1][0]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[1][1]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[1][2]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[1][3]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[1][4]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[1][5]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[1][6]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[1][7]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[1][8]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[1][9]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[2][0]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[2][1]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[2][2]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[2][3]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[2][4]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[2][5]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[2][6]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[2][7]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[2][8]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[2][9]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[3][0]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[3][1]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[3][2]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[3][3]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[3][4]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[3][5]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[3][6]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[3][7]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[3][8]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.ih_data[3][9]			},		// 1～N相高調波電流現在値
	{	2,		(uchar *)&meter.mdu.iah_data[0]				},		// 1～N相総合高調波電流現在値
	{	2,		(uchar *)&meter.mdu.iah_data[1]				},		// 1～N相総合高調波電流現在値
	{	2,		(uchar *)&meter.mdu.iah_data[2]				},		// 1～N相総合高調波電流現在値
	{	2,		(uchar *)&meter.mdu.iah_data[3]				},		// 1～N相総合高調波電流現在値
	{	2,		(uchar *)&meter.mdu.iahd_data[0]			},		// 1～N相総合高調波電流デマンド現在値
	{	2,		(uchar *)&meter.mdu.iahd_data[1]			},		// 1～N相総合高調波電流デマンド現在値
	{	2,		(uchar *)&meter.mdu.iahd_data[2]			},		// 1～N相総合高調波電流デマンド現在値
	{	2,		(uchar *)&meter.mdu.iahd_data[3]			},		// 1～N相総合高調波電流デマンド現在値
	{	4,		(uchar *)&meter.mdu.etr_imax				},		// メーカー判別コード [K030](旧電流現在最大値(ETR))
	{	8,		(uchar *)&meter.mdu.ltd						},		// LTDカウンタ現在値(ETR)
	{	6,		(uchar *)&meter.mdu.time_data.sec			},		// 現在時刻:秒,分,時,日,月,年
	{	4,		(uchar *)&meter.mdu.mdu_fault.ifault		},		// 事故情報:事故電流
	{	2,		(uchar *)&meter.mdu.mdu_alarm[0]			},		// 警報データ
	{	2,		(uchar *)&meter.mdu.mdu_alarm[1]			},		// 警報データ
	{	2,		(uchar *)&meter.mdu.mdu_alarm[2]			},		// 警報データ
	{	0,		(uchar *)NULL								}
};

//@[-80] 2014-10-11 吉井(追加) start
static const SET_TBL	rep_mdu_type_val_ext_tbl[RPL_TBL_MDU_EXT_VAL_MAX] =	// 計測データ(MDU現在値拡張)設定テーブル
{
	//	size	adr
	// 計測データ(MDU現在値拡張)構造体
	{	6,		(uchar *)&meter.mdu.ext.val.regwh_data		},		// 電力量(回生)現在値
	{	2,		(uchar *)&meter.mdu.ext.val.cominf			},		// 伝送情報
	{	2,		(uchar *)&meter.mdu.ext.val.linec_sts		},		// 相順情報
	{	0,		(uchar *)NULL								}
};
//@[-80] 2014-10-11 吉井(追加) end

//==================================================================
// 計測データ(MDU最大値)テーブル
//==================================================================
static const SET_TBL	rep_mdu_type_vmax_tbl[RPL_TBL_MDU_VMAX_MAX] =	// 計測データ(MDU最大値)設定テーブル
{
	//	size	adr
	// 計測データ(MDU最大値)構造体
	{	2,		(uchar *)&meter.mdu_max.id_max.data			},		// 全相電流デマンド最大値
	{	6,		(uchar *)&meter.mdu_max.id_max.time.sec		},		// 現在時刻:秒,分,時,日,月,年
	{	2,		(uchar *)&meter.mdu_max.vi_max.data			},		// 全線間電圧最大値
	{	6,		(uchar *)&meter.mdu_max.vi_max.time.sec		},		// 現在時刻:秒,分,時,日,月,年
	{	6,		(uchar *)&meter.mdu_max.wd_max.data			},		// 電力デマンド最大値
	{	6,		(uchar *)&meter.mdu_max.wd_max.time.sec		},		// 現在時刻:秒,分,時,日,月,年
	{	6,		(uchar *)&meter.mdu_max.vard_max.data		},		// 無効電力デマンド最大値
	{	6,		(uchar *)&meter.mdu_max.vard_max.time.sec	},		// 現在時刻:秒,分,時,日,月,年
	{	2,		(uchar *)&meter.mdu_max.igd_max.data		},		// 漏洩電流デマンド最大値
	{	6,		(uchar *)&meter.mdu_max.igd_max.time.sec	},		// 現在時刻:秒,分,時,日,月,年
	{	2,		(uchar *)&meter.mdu_max.ighd_max.data		},		// 高調波含有漏洩電流デマンド最大値
	{	6,		(uchar *)&meter.mdu_max.ighd_max.time.sec	},		// 現在時刻:秒,分,時,日,月,年
	{	2,		(uchar *)&meter.mdu_max.ph_max.data			},		// 力率最大値
	{	6,		(uchar *)&meter.mdu_max.ph_max.time.sec		},		// 現在時刻:秒,分,時,日,月,年
	{	2,		(uchar *)&meter.mdu_max.i1h_max.data		},		// 基本波電流最大値
	{	6,		(uchar *)&meter.mdu_max.i1h_max.time.sec	},		// 現在時刻:秒,分,時,日,月,年
	{	2,		(uchar *)&meter.mdu_max.i3h_max.data		},		// 3次高調波電流最大値
	{	6,		(uchar *)&meter.mdu_max.i3h_max.time.sec	},		// 現在時刻:秒,分,時,日,月,年
	{	2,		(uchar *)&meter.mdu_max.i5h_max.data		},		// 5次高調波電流最大値
	{	6,		(uchar *)&meter.mdu_max.i5h_max.time.sec	},		// 現在時刻:秒,分,時,日,月,年
	{	2,		(uchar *)&meter.mdu_max.i7h_max.data		},		// 7次高調波電流最大値
	{	6,		(uchar *)&meter.mdu_max.i7h_max.time.sec	},		// 現在時刻:秒,分,時,日,月,年
	{	2,		(uchar *)&meter.mdu_max.i9h_max.data		},		// 9次高調波電流最大値
	{	6,		(uchar *)&meter.mdu_max.i9h_max.time.sec	},		// 現在時刻:秒,分,時,日,月,年
	{	2,		(uchar *)&meter.mdu_max.i11h_max.data		},		// 11次高調波電流最大値
	{	6,		(uchar *)&meter.mdu_max.i11h_max.time.sec	},		// 現在時刻:秒,分,時,日,月,年
	{	2,		(uchar *)&meter.mdu_max.i13h_max.data		},		// 13次高調波電流最大値
	{	6,		(uchar *)&meter.mdu_max.i13h_max.time.sec	},		// 現在時刻:秒,分,時,日,月,年
	{	2,		(uchar *)&meter.mdu_max.i15h_max.data		},		// 15次高調波電流最大値
	{	6,		(uchar *)&meter.mdu_max.i15h_max.time.sec	},		// 現在時刻:秒,分,時,日,月,年
	{	2,		(uchar *)&meter.mdu_max.i17h_max.data		},		// 17次高調波電流最大値
	{	6,		(uchar *)&meter.mdu_max.i17h_max.time.sec	},		// 現在時刻:秒,分,時,日,月,年
	{	2,		(uchar *)&meter.mdu_max.i19h_max.data		},		// 19次高調波電流最大値
	{	6,		(uchar *)&meter.mdu_max.i19h_max.time.sec	},		// 現在時刻:秒,分,時,日,月,年
	{	2,		(uchar *)&meter.mdu_max.iah_max.data		},		// 総合高調波電流デマンド最大値
	{	6,		(uchar *)&meter.mdu_max.iah_max.time.sec	},		// 現在時刻:秒,分,時,日,月,年
	{	6,		(uchar *)&meter.mdu_max.wh1_data			},		// 最新１時間電力量
	{	6,		(uchar *)&meter.mdu_max.wh1max_data			},		// １時間電力量最大値
	{	6,		(uchar *)&meter.mdu_max.wh1max_time.sec		},		// １時間電力量最大値発生時刻:秒,分,時,日,月,年
	{	6,		(uchar *)&meter.mdu_max.varh1_data			},		// 最新１時間無効電力量
	{	6,		(uchar *)&meter.mdu_max.varh1max_data		},		// １時間無効電力量最大値
	{	6,		(uchar *)&meter.mdu_max.varh1max_time.sec	},		// １時間無効電力量最大値発生時刻:秒,分,時,日,月,年
	{	6,		(uchar *)&meter.mdu_max.latch_wh			},		// ラッチデータ（電力量）
	{	6,		(uchar *)&meter.mdu_max.latch_varh			},		// ラッチデータ（無効電力量）
	{	2,		(uchar *)&meter.mdu_max.ctrip				},		// 遮断器トリップ回数
	{	2,		(uchar *)&meter.mdu_max.set_phase			},		// 遮断器開閉回数
	{	2,		(uchar *)&meter.mdu_max.err_info			},		// エラー情報
	{	0,		(uchar *)NULL								}
};

//@[-80] 2014-10-11 吉井(追加) start
static const SET_TBL	rep_mdu_type_vmax_ext_tbl[RPL_TBL_MDU_EXT_VMAX_MAX] =	// 計測データ(MDU最大値拡張)設定テーブル
{
	//	size	adr
	// 計測データ(MDU最大値拡張)構造体
	{	6,		(uchar *)&meter.mdu_max.ext.val.latch_regwh	},		// ラッチデータ（電力量(回生)）
	{	0,		(uchar *)NULL								}
};
//@[-80] 2014-10-11 吉井(追加) end

//==================================================================
// 計測データ(ETR/NV)テーブル
//==================================================================
static const SET_TBL	rep_etrnv_type_val_tbl[RPL_TBL_ETRNV_VAL_MAX] =	// 計測データ(ETR/NV)設定テーブル
{
	//	size	adr
	// 計測データ(ETR/NV)構造体
	{	4,		(uchar *)&meter.etr.sdi2_m_ave[0]			},		// ETR1～N相I2現在値
	{	4,		(uchar *)&meter.etr.sdi2_m_ave[1]			},		// ETR1～N相I2現在値
	{	4,		(uchar *)&meter.etr.sdi2_m_ave[2]			},		// ETR1～N相I2現在値
	{	4,		(uchar *)&meter.etr.sdi2_m_ave[3]			},		// ETR1～N相I2現在値
	{	4,		(uchar *)&meter.etr.sdi2_ave_max			},		// 電流現在値最大値
	{	8,		(uchar *)&meter.etr.ltd_co					},		// LTDカウンタ積算値
	{	4,		(uchar *)&meter.etr.sdie_r					},		// 漏洩電流現在値
	{	4,		(uchar *)&meter.etr.harmonic				},		// 高調波含有漏洩電流現在値
	{	4,		(uchar *)&meter.etr.trip					},		// 事故原因・電流
	{	2,		(uchar *)&meter.etr.alarm_inf[0]			},		// 警報データ1
	{	2,		(uchar *)&meter.etr.alarm_inf[1]			},		// 警報データ2
	{	2,		(uchar *)&meter.etr.alarm_inf[2]			},		// 警報データ3
	{	0,		(uchar *)NULL								}
};

//==================================================================
// ETR/MDU設定要求送信完了テーブル
//==================================================================
static const CHECK_DATA etr_req_tbl[ETRMDU_REQ_MAX] =	// ETR設定要求送信完了テーブル
{
	{&set_req.etr.set_chg[0], &set_req.etr.etr3.pal_sel, &set_mon.etr.etr3.pal_sel,7},		// 設定変更要求ETR3
	{&set_req.etr.set_chg[1], &set_req.etr.etr4.trip_sel, &set_mon.etr.etr4.trip_sel,7},	// 設定変更要求ETR4
	{&set_req.etr.set_chg[2], &set_req.etr.etr5.al_sel, &set_mon.etr.etr5.al_sel,11}		// 設定変更要求ETR5
};

static const CHECK_DATA mdu_req_tbl =	// MDU設定要求送信完了テーブル
{
	&set_req.mdu.set_chg[0], &set_req.mdu.mdu1.phase, &set_mon.mdu.phase,10				// 設定変更要求MDU1
};

//==================================================================
// 時計IC試験用テーブル
//==================================================================
static uchar	time_test_tbl[6] = {
	0x09,		// 年
	0x01,		// 月
	0x23,		// 日
	0x12,		// 時
	0x34,		// 分
	0x00		// 秒
};

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 内部通信プログラム(MDUメイン)								
  ﾓｼﾞｭｰﾙ番号	: COM.MDU.1													
  機能 			: 通信処理を行う											
  呼出し		: void in_com_mdu(void)										
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
****************************************************************************/
void in_com_mdu(void)
{
	istate_t	interrupt_flag;					///ローカルデータ：割込み状態フラグ
	uchar		chk_teiden;						///ローカルデータ：停電状態情報
	uchar		chk_emg;						///ローカルデータ：自己通報情報
	
	/// フラグレジスタ退避(割込み禁止) 
	interrupt_flag = __get_interrupt_state();
	__disable_interrupt();						/// 割込み禁止
	/// システム情報(停電状態)の取得
	chk_teiden = sysinf.lop_flg;
	/// 内部通信情報(事故通報受信フラグ)の取得
	chk_emg = in_com_inf.control.emg_inf;
	/// フラグレジスタ復帰(割込み許可) 
	__set_interrupt_state(interrupt_flag);		/// 割込み復活

	bnet_test_chk();							/// B/NET伝送機能試験監視		<COM.MDU.1.3>

	test_mode_chk();							/// テストモード監視			<COM.MDU.1.6>

	///【停電状態の場合処理しない】
	if ( chk_teiden != TEISTS_TEIDEN )
	{
		////【事故情報なし？】
		if ( chk_emg != ON )
		{
			///// 通信処理を行う
			com_data_chk();						///// 通信処理					<COM.MDU.1.2>
		}
		////【その他】
		else
		{
			///// 事故情報通報処理を行う
			emg_data_chk();						///// 事故情報通報処理			<COM.MDU.1.1>
		}
		////【B/NET伝送機能試験が待機中】
		if (sysinf.bnet_test != ON)
		{
			///// 外部出力機能試験が起動していない場合
			pulse_out();						///// 電力量パルス出力処理		<COM.PLS.3>
		}
		////【その他】
		else
		{
			///// 外部出力機能試験が起動している場合
			///// 試験用の電力量パルス出力を行う
			pulse_out_test();					///// 試験用電力量パルス出力処理<COM.PLS.4>
		}
	}
	in_com_err_chk();			/// 内部通信異常監視							<COM.MDU.1.4>
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 事故情報通報処理											
  ﾓｼﾞｭｰﾙ番号	: COM.MDU.1.1												
  機能 			: 事故情報の受信監視を行い事故通報処理を行う				
  呼出し		: void emg_data_chk(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
****************************************************************************/
void emg_data_chk(void)
{
	istate_t	interrupt_flag;						///ローカルデータ：割込み状態フラグ
	ushort		tim_read;							///ローカルデータ：タイマカウンタ読出し値	
	uchar		chk_req;							///ローカルデータ：リクエストチェック
	
	/// フラグレジスタ退避(割込み禁止) 
	interrupt_flag = __get_interrupt_state();
	__disable_interrupt();							/// 割込み禁止
	chk_req = in_com_inf.control.rx.req_end;
	/// 内部通信情報(制御データ：受信完了要求)のリセット
	in_com_inf.control.rx.req_end = OFF;
	/// フラグレジスタ復帰(割込み許可) 
	__set_interrupt_state(interrupt_flag);			/// 割込み復活

	/// 事故情報通報タイマ値取得
	tim_read = LIB_com_tim_read_1ms(TIM_1MS_ETR_COM_99);	/// 汎用タイマリード	<LIB.3>
	
	/// タイムアウトまたは受信完了したら事故情報設定を行う
	if ( ( tim_read <= TIME_UP ) || ( chk_req == ON ) )
	{
		//// フラグレジスタ退避(割込み禁止) 
		interrupt_flag = __get_interrupt_state();
		__disable_interrupt();						//// 割込み禁止
		//// 内部通信情報(制御データ：事故通報受信フラグ)のリセット
		in_com_inf.control.emg_inf = OFF;
		//// 内部通信情報(制御データ：受信フレーム解析ステータス)を事故情報通報フレーム解析中にセット
		in_com_inf.control.rx_ana_sts = RX_ANA_ALM;
		//// フラグレジスタ復帰(割込み許可) 
		__set_interrupt_state(interrupt_flag);		//// 割込み復活
		////【事故情報タイマ値がタイムアウト】
		if ( tim_read <= TIME_UP )
		{
			uart3_ini();							///// UART3初期化処理		<COM.UART.1>
		}
		//// 事故データの解析を行う
		emg_data_ana();								//// 事故データ解析処理	<COM.MDU.1.1.1>
		//// 事故情報通報処理完了で内部通信ステータスをアイドルに設定
		in_com_sts_mdu.status = SLAVE_IDLE;
		//// 内部通信情報(制御データ:受信フレーム解析ステータス)をアイドルに設定
		in_com_inf.control.rx_ana_sts = RX_ANA_IDLE;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 事故データ解析処理										
  ﾓｼﾞｭｰﾙ番号	: COM.MDU.1.1.1												
  機能 			: 事故情報データの解析を行う								
  呼出し		: void emg_data_ana(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
****************************************************************************/
void emg_data_ana(void)
{
	istate_t	interrupt_flag;				/// ローカルデータ：割込み状態フラグ
	uchar		dat_offset;					/// ローカルデータ：配列オフセット
	uchar		emg_flg = ON;				/// ローカルデータ：事故情報エラー

	///【受信データ(事故情報)の2回データ比較を行う】
	if ( (in_com_inf.control.keep_rx[DATA_TBL_0] == YES) && (in_com_inf.control.keep_rx[DATA_TBL_1] == YES) )
	{
		////【1回目と2回目の受信状態(データ部)が正常】
		if ( (in_com_inf.rx_trip_buf[DATA_TBL_0][EMG_BUF_LOW] == in_com_inf.rx_trip_buf[DATA_TBL_1][EMG_BUF_LOW]) &&
			 (in_com_inf.rx_trip_buf[DATA_TBL_0][EMG_BUF_MID] == in_com_inf.rx_trip_buf[DATA_TBL_1][EMG_BUF_MID]) &&
			 (in_com_inf.rx_trip_buf[DATA_TBL_0][EMG_BUF_HIGH] == in_com_inf.rx_trip_buf[DATA_TBL_1][EMG_BUF_HIGH]) )
		{
			dat_offset = DATA_TBL_0;	///// 事故情報(データ)が一致する場合
		}
		////【その他】
		else
		{
			dat_offset = DATA_TBL_0;	///// 事故情報(データ)が一致しない場合
		}
	}
	///【その他】
	else
	{
		////【1回目のみ正常】
		if ( in_com_inf.control.keep_rx[DATA_TBL_0] == YES )
		{
			dat_offset = DATA_TBL_0;
		}
		////【2回目のみ正常】
		else if ( in_com_inf.control.keep_rx[DATA_TBL_1] == YES )
		{
			dat_offset = DATA_TBL_1;
		}
		////【1回目、2回目共に異常】
		else
		{
			dat_offset = DATA_MAX;
		}
	}
	///【受信データを事故情報データに設定する】
	if ( dat_offset < DATA_MAX )
	{
		trip_inf.fault = ((in_com_inf.rx_trip_buf[dat_offset][EMG_BUF_HIGH]) >> 4) & 0x07;	//// 事故原因の設定
		trip_inf.ict = (in_com_inf.rx_trip_buf[dat_offset][EMG_BUF_HIGH]) & 0x0f;			//// CT定格/最大定格感度電流の設定
		//// 事故電流(受信データ)の設定
		trip_inf.ifault = ((ushort)(in_com_inf.rx_trip_buf[dat_offset][EMG_BUF_MID]) << 8) + (ushort)(in_com_inf.rx_trip_buf[dat_offset][EMG_BUF_LOW]);
		//// 計測データ(MDU現在値)通報(41h)のデータも99h受信値で上書き
		//// 99hの優先送信による、事故情報の戻りを回避するため
		meter.mdu.mdu_fault.ifault = trip_inf.ifault;
		//// 計測データ(MDU現在値)通報(41h)のデータも99h受信値で上書き
		//// 99hの優先送信による、事故情報の戻りを回避するため
		meter.mdu.mdu_fault.fault = in_com_inf.rx_trip_buf[dat_offset][EMG_BUF_HIGH];
		//// 事故電流(算出データ)の設定
		emg_flg = emg_data_calc();			//// 事故電流算出処理		<COM.MDU.1.1.1.1>
		trip_inf.trip_on_off = ON;			//// 事故情報データ(事故発生有無)を事故有りにセットする
		sysinf.trip_flg = ON;				//// システム情報(事故発生フラグ)を発生にセットする
		sysinf.trip_flg_disp = ON;			//// システム情報(事故発生フラグ(表示器通信用))を発生にセットする
		////【事故電流算出処理結果がOFFでない】
		if ( emg_flg != OFF )
		{
			///// エラー情報(事故情報エラービット)をセットする
			err_status |= ERR_INF_ALARM;
		}
	}

	/// 内部通信情報(制御データ:受信格納状態)をリセット
	in_com_inf.control.keep_rx[DATA_TBL_0] = NO;
	in_com_inf.control.keep_rx[DATA_TBL_1] = NO;
	interrupt_flag = __get_interrupt_state();
	__disable_interrupt();						/// 割込み禁止
	stop_tx_flag_mdu = OFF;						///	送信停止フラグをクリアする
	__set_interrupt_state(interrupt_flag);		/// 割込み復活
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 事故電流算出処理											
  ﾓｼﾞｭｰﾙ番号	: COM.MDU.1.1.1.1											
  機能 			: 事故電流の算出を行う										
  呼出し		: uchar emg_data_calc(void)									
  引数			: なし														
  戻り値		: 正常0、異常1												
  備考			: なし														
****************************************************************************/
uchar emg_data_calc(void)
{
	ulong		ct_data;							///ローカルデータ：電流値
	uchar		ret_st = OK;						///ローカルデータ：戻り値
	
	///【事故情報データ(事故原因)がINST,STD,GFR,LTDの場合】
	if ( trip_inf.fault <= FACT_LTD )
	{
		ct_data = ct_ratio_tbl[trip_inf.ict];		//// CT定格電流値テーブルから電流値を取得する
		////【事故情報データ(事故原因)が事故電流最大値を超過】
		if (trip_inf.ifault > TRIP_MAX_AMP)
		{
			///// 算出結果を事故情報データ(事故電流算出データ)に格納する(値は四捨五入する)
			trip_inf.ifault_calc = ((ct_data * TRIP_MAX_AMP) + 50) / 100;
		}
		////【その他】
		else
		{
			///// 算出結果を事故情報データ(事故電流算出データ)に格納する(値は四捨五入する)
			trip_inf.ifault_calc = ((ct_data * trip_inf.ifault) + 50) / 100;
		}
	}
	///【事故情報データ(事故原因)が漏電トリップの場合】
	else if ( trip_inf.fault == FACT_ER )
	{
		//// 算出結果を事故情報データ(事故電流算出データ)に格納する
		trip_inf.ifault_calc = ((ulong)trip_inf.ifault * 53895) >> 15;
		////【事故電流(算出データ)が事故電流最大値(漏電トリップ)を超過】
		if ( trip_inf.ifault_calc > TRIP_IFAULT_ER_MAX )
		{
			trip_inf.ifault_calc = TRIP_IFAULT_ER_MAX;
		}
		////【事故情報データ(CT定格/最大定格感度電流)が160A以上の場合は事故情報エラーとする】
		if ( trip_inf.ict >= CT_RATIO_160A )
		{
			ret_st = NG;
		}
	}
	///【事故情報データ(事故原因)が欠相,タイマ,IGRの場合】
	else
	{
		trip_inf.ifault_calc = 0;		//// 算出しない
	}
	return(ret_st);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 通信処理													
  ﾓｼﾞｭｰﾙ番号	: COM.MDU.1.2												
  機能 			: 電文に対応した送受信処理を行う							
  呼出し		: void com_data_chk(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
****************************************************************************/
void com_data_chk(void)
{
	///【表示用内部通信ステータスが 処理完了】
	if (in_com_sts_mdu.status >= SLAVE_END)
	{
		in_com_sts_mdu.status = SLAVE_IDLE;
	}
	///【その他】
	else
	{
		incom_slave_tbl[in_com_sts_mdu.status]();
	}
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: アイドル通信処理											
  ﾓｼﾞｭｰﾙ番号	: COM.MDU.1.2.1												
  機能 			: 受信電文の検出及び通信機能の設定を行う					
  呼出し		: void in_com_idle(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
****************************************************************************/
void in_com_idle(void)
{
	istate_t	interrupt_flag;				///ローカルデータ：割込み状態フラグ
	uchar	    chk_req;					///ローカルデータ：要求ﾁｪｯｸ

	/// 電文の受信チェックする 
	/// フラグレジスタ退避(割込み禁止) 
	interrupt_flag = __get_interrupt_state();
	__disable_interrupt();						/// 割込み禁止
	chk_req = in_com_inf.control.rx.req_end;
	in_com_inf.control.rx.req_end = OFF;
	/// フラグレジスタ復帰(割込み許可) 
	__set_interrupt_state(interrupt_flag);		/// 割込み復活
	///【要求があり】
	if (chk_req != OFF)
	{
		in_com_sts_mdu.status = (uchar)SLAVE_ANA_ORDF;		////	内部通信ステータスをオーダフレーム解析に設定する
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: オーダーフレーム解析										
  ﾓｼﾞｭｰﾙ番号	: COM.MDU.1.2.2												
  機能 			: オーダーフレームを解析する。								
  呼出し		: void in_com_odrf(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
****************************************************************************/
void in_com_odrf(void)
{

	uchar	error_flag;										///ローカルデータ：
	
	error_flag = in_com_odrf_ana();							///	オーダーフレーム解析処理 <COM.MDU.1.2.2.1>

	///【コマンド、データ長解析正常の場合】
	if (error_flag == COM_NO_ERROR)
	{
		in_com_sts_mdu.result = OK;							//// 解析結果をOKとする
		in_com_sts_mdu.status = (uchar)SLAVE_WAIT_REPF;		//// リプライフレーム送信待ちに設定する

//@[A101] 2014-11-18 荒木(追加) start
		////【通報の場合】
		if ( in_com_sts_mdu.da_adr == DA_ALL )
		{
			///// UART3エラーカウンタ初期化
			err_cnt.uart = 0;
		}
//@[A101] 2014-11-18 荒木(追加) end
	}

	///【エラー】
	else if (error_flag != DEF_COM_ERR_DESTRUCTION)
	{
//@[A101] 2014-11-18 荒木(追加) start
		//// FRAM異常又は機能異常の場合は、UART3エラーを設定しない
		if ((error_flag != COM_ERR_EEP) && (error_flag != COM_ERR_FUNC))
		{
			///// UART3エラーカウンタをインクリメント
			err_cnt.uart++;
		}
//@[A101] 2014-11-18 荒木(追加) end
		
		in_com_sts_mdu.result = error_flag;					//// 解析結果にエラーコードを設定する
		////【リプライ送信番号をNACK送信に設定】
		if (( CMD_THROU_TEST_SET == in_com_inf.rx_buf[OFS_CMD]) 
		      || ( CMD_THROU_TEST_MON == in_com_inf.rx_buf[OFS_CMD]))
		{
			in_com_sts_mdu.rep_no = REP_MON_NACK_TEST;		///// NACK電文（個別スルーテスト用）
		}
		////【その他】
		else
		{
			in_com_sts_mdu.rep_no = REP_MON_NACK;			///// NACK電文 
		}
		in_com_sts_mdu.status = (uchar)SLAVE_MAKE_REPF;		//// リプライフレーム作成に設定する
		in_com_inf.control.rx_ana_sts = RX_ANA_IDLE;		//// 内部通信情報(制御データ:受信フレーム解析ステータス)←アイドル
	}
	///【破棄】
	else 
	{
		in_com_sts_mdu.status = (uchar)SLAVE_IDLE;			//// アイドルに戻す 
		in_com_inf.control.rx_ana_sts = RX_ANA_IDLE;		//// 内部通信情報(制御データ:受信フレーム解析ステータス)←アイドル
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: オーダーフレーム解析処理									
  ﾓｼﾞｭｰﾙ番号	: COM.MDU.1.2.2.1											
  機能 			: 受信したオーダーフレームを解析する。						
  呼出し		: uchar in_com_odrf_ana(void)								
  引数			: なし														
  戻り値		: エラー情報												
  備考			: なし														
****************************************************************************/
uchar in_com_odrf_ana(void)
{
	uchar	lerr_info;										///ローカルデータ：エラー情報 

	///	FT～DAの解析を行う 
	lerr_info = in_com_odrf_ana_ft_da();					///	ヘッダフレーム解析		<COM.MDU.1.2.2.1.1>
	///【エラー情報が無い】
	if (lerr_info == (uchar)COM_NO_ERROR)
	{
		////	コマンドの解析を行う 
		lerr_info = in_com_odrf_ana_cmd_data();				////	コマンド解析処理	<COM.MDU.1.2.2.1.2>
	}
	return (lerr_info);
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ヘッダフレーム解析										
  ﾓｼﾞｭｰﾙ番号	: COM.MDU.1.2.2.1.1											
  機能 			: 受信したオーダーフレームのFT～DAを解析する。				
  呼出し		: uchar in_com_odrf_ana_ft_da(void)							
  引数			: なし														
  戻り値		: エラー情報												
						= COM_NO_ERROR				エラーなし				
						= DEF_COM_ERR_DESTRUCTION	データ破棄				
  備考			: なし														
****************************************************************************/
uchar in_com_odrf_ana_ft_da(void)
{
	uchar	ret_st = COM_NO_ERROR;							///ローカルデータ：戻り値
	
	///【FT部解析(受信割込み内でチェックされるため異常ケースは無い)】	
	if ( (in_com_inf.rx_buf[OFS_FT] != COMU_FT_SPECIAL) && (in_com_inf.rx_buf[OFS_FT] != COMU_FT_NORMAL) )
	{
		//// フォーマットが通常及び特殊以外の場合は破棄する
		ret_st = DEF_COM_ERR_DESTRUCTION;
	}

	///【SA部解析】 	
	else
	{
		in_com_sts_mdu.sa_adr = in_com_inf.rx_buf[OFS_SA];
		in_com_sts_mdu.da_adr = in_com_inf.rx_buf[OFS_DA];

		////【送信元アドレスがETR,MV,MDU以外の場合は破棄する】
		if ((in_com_sts_mdu.sa_adr != SA_ETR)
		 && (in_com_sts_mdu.sa_adr != SA_MDU)
		 && (in_com_sts_mdu.sa_adr != SA_NV)
		 && (in_com_sts_mdu.sa_adr != SA_S_TES)
		 && (in_com_sts_mdu.sa_adr != SA_TES)
		 && (in_com_sts_mdu.sa_adr != SA_PC)
		 && (in_com_sts_mdu.sa_adr != SA_ALL))
		{
			ret_st = DEF_COM_ERR_DESTRUCTION;
		}

		////	DA部解析 	
		////【送信先アドレスがMDUメイン(11ｈ),通報(ffｈ)以外の場合破棄する】
		else
		{
			/////【属性(リプライ)コマンドかつDA=A1h(簡易テスタ)、A2h(テスタ)、EEh(ＰＣ)の場合は受信する】
			if ((in_com_sts_mdu.da_adr == SA_S_TES) 
				|| (in_com_sts_mdu.da_adr == SA_TES) 
				|| (in_com_sts_mdu.da_adr == SA_PC))
			{
				in_com_odrf_ana_cmd_rep_tester();		////// テスタ用個別テスト用コマンド受信処理
				return (DEF_COM_ERR_DESTRUCTION);
			}
			/////【DAがMDUメインでなく かつ DAが一括でない】
			if ( (in_com_sts_mdu.da_adr != DA_MDU_M)
			  && (in_com_sts_mdu.da_adr != DA_ALL) )
			{
				ret_st = DEF_COM_ERR_DESTRUCTION;
			}
		}
	}
	return (ret_st);
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: テスタ用個別テスト用コマンド受信処理						
   ﾓｼﾞｭｰﾙ番号	: COM.MDU.1.2.2.1.1.1										
   機能 		: テスタへのリプライコマンド受信処理を行う。				
   呼出し		: void	in_com_odrf_ana_cmd_rep_tester(void)				
   引数			: なし														
   戻り値		: ステータス												
 						= COM_NO_ERROR	エラーなし							
 						= COM_NON_COMM	未定義コマンド						
   備考			: なし														
 ****************************************************************************/
void in_com_odrf_ana_cmd_rep_tester(void)
{
	///【テストモード以外（最初の受信）の場合警報情報データ、事故情報データの初期化を行う。】
	if (sysinf.test_mode == OFF)
	{
		memset((uchar*)&alarm_inf, 0x00, sizeof(ALARM_INF));	//// 警報情報データ初期化

		//// 事故情報データ初期化
		memset((uchar*)&trip_inf, 0x00, sizeof(TRIP_INF));		//// (4)事故情報データ
	}
	in_com_inf.control.ini_com = 0;			/// 初期通信状態初期化

	/// テスタモード時間設定
	LIB_com_tim_write_1ms(TIM_1MS_TESTER_COM,COM_TESTER_TIME_VALUE);	/// 汎用タイマライト			<LIB.4>
	set_req_reset();													/// MDU設定要求リセット			<A.2>

	/// 内部通信異常用タイマの設定(1分)を行う
	LIB_com_tim_write_1ms(TIM_1MS_ERROR_DISP, COM_ERROR_TIME_VALUE);	/// 汎用タイマライト			<LIB.4>

	sysinf.test_mode = ON;			/// テストモード状態セット
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: コマンド解析処理											
  ﾓｼﾞｭｰﾙ番号	: COM.MDU.1.2.2.1.2											
  機能 			: 受信したオーダーフレームのコマンド～データ部を解析する。	
  呼出し		: uchar in_com_odrf_ana_cmd_data(void)						
  引数			: なし														
  戻り値		: エラー情報												
						= COM_NO_ERROR	エラーなし							
						= COM_NON_COMM	未定義コマンド						
						= COM_ERR_DATA	データ異常							
						= DEF_COM_ERR_DESTRUCTION：破棄						
  備考			: なし														
****************************************************************************/
uchar in_com_odrf_ana_cmd_data(void)
{
//@[C102] 2015-05-15 変更(香川) start
//@	uchar	work;									///ローカルデータ：データ長(旧)
//@	uchar	work2;									///ローカルデータ：データ長(新)
	uchar	ret = COM_NON_COMM;						///ローカルデータ：戻り値(初期値：未定義コマンド(4)) 
//@[C102] 2015-05-15 変更(香川) end

	///コマンド解析テーブルを検索する
	for (in_com_sts_mdu.cmd = 0; in_com_sts_mdu.cmd < SLV_CMD_NUM; in_com_sts_mdu.cmd++)
	{
		////コマンド一致チェック
		if (in_com_inf.rx_buf[OFS_CMD] == slv_ordf_tbl[in_com_sts_mdu.cmd].cmd)
		{
			/////D1,D2がコマンドの場合
			if (slv_ordf_tbl[in_com_sts_mdu.cmd].chk_sub == (uchar)ON)
			{
				//////コマンド(D1,D2)一致チェック
				if ( (slv_ordf_tbl[in_com_sts_mdu.cmd].d1_cmd == in_com_inf.rx_buf[OFS_DFRONT]) &&
					 (slv_ordf_tbl[in_com_sts_mdu.cmd].d2_cmd == in_com_inf.rx_buf[OFS_DFRONT + 1]) )
				{
//@[C102] 2015-05-15 変更(香川) start
//@//@[-80] 2014-10-11 吉井(変更) start
//@//@					///////【D1,D2コマンド一致でデータ長チェックを行う】
//@//@					if ( in_com_inf.rx_buf[OFS_DLEN] != slv_ordf_tbl[in_com_sts_mdu.cmd].len )
//@//@					{
//@//@						return ((uchar)COM_ERROR_HEADER);		//////// データ長異常のため、ヘッダ異常を返す
//@//@					}
//@//@					///////【その他】
//@//@					else
//@//@					{
//@//@						return ((uchar)COM_NO_ERROR);		//////// コマンド、データ長正常
//@//@					}
//@					///////コマンドが一致している場合、データ長のチェックを行う。
//@
//@					///////データ長チェック(旧フォーマット)
//@					if ( in_com_inf.rx_buf[OFS_DLEN] == slv_ordf_tbl[in_com_sts_mdu.cmd].len )
//@					{
//@						////////対応コマンドのフォーマット情報を更新(旧)
//@						update_format_info(in_com_sts_mdu.cmd,OFF);
//@						////////戻り値←正常
//@						return ((uchar)COM_NO_ERROR);
//@					}
//@
//@					///////データ長チェック(新フォーマット)
//@					if ( in_com_inf.rx_buf[OFS_DLEN] == slv_ordf_tbl[in_com_sts_mdu.cmd].len_new )
//@					{
//@						////////対応コマンドのフォーマット情報を更新(新)
//@						update_format_info(in_com_sts_mdu.cmd,ON);
//@						////////戻り値←正常
//@						return ((uchar)COM_NO_ERROR);
//@					}
//@
//@					///////【その他】
//@					///////戻り値←異常
//@					return ((uchar)COM_ERROR_HEADER);
//@
//@//@[-80] 2014-10-11 吉井(変更) end
					/////// 受信対象の電文かチェックする
					ret = in_com_check_cmd(in_com_sts_mdu.cmd, in_com_inf.rx_buf[OFS_DLEN], COMU_FT_NORMAL);
					break;
//@[C102] 2015-05-15 変更(香川) end
				}
			}
			/////D1,D2がコマンド以外の場合
			else
			{
//@[C102] 2015-05-15 変更(香川) start
//@//@[-80] 2014-10-11 吉井(変更) start
//@//@				////// D1,D2なしのデータ長チェック
//@//@				////// 特殊フォーマットの場合はテーブルのデータ長×2を使用する
//@//@				work = slv_ordf_tbl[in_com_sts_mdu.cmd].len;
//@//@				//////【内部通信情報 受信バッファが0でない】
//@//@				if( in_com_inf.rx_buf[OFS_FT] != 0 )
//@//@				{
//@//@					work = slv_ordf_tbl[in_com_sts_mdu.cmd].len << 1;
//@//@				}
//@//@				//////【内部通信情報 受信バッファがデータ長と違う】
//@//@				if ( in_com_inf.rx_buf[OFS_DLEN] != work )
//@//@				{
//@//@					///////return((uchar)COM_ERROR_HEADER)
//@//@					return ((uchar)COM_ERROR_HEADER);			/////// データ長異常のため、ヘッダ異常を返す
//@//@				}
//@//@				//////【その他】
//@//@				else
//@//@				{
//@//@					///////return((uchar)COM_NO_ERROR)
//@//@					return ((uchar)COM_NO_ERROR);			/////// コマンド、データ長正常
//@//@				}
//@				//////コマンドが一致している場合、データ長のチェックを行う。
//@
//@				////// D1,D2なし時のデータ長を算出(特殊フォーマットの場合はテーブルのデータ長×2を使用)
//@				////// ローカルデータ：データ長(旧)←データ長(旧フォーマット)
//@				////// ローカルデータ：データ長(新)←データ長(新フォーマット)
//@				work = slv_ordf_tbl[in_com_sts_mdu.cmd].len;
//@				work2 = slv_ordf_tbl[in_com_sts_mdu.cmd].len_new;
//@				if( in_com_inf.rx_buf[OFS_FT] != 0 )
//@				{
//@					/////// 特殊フォーマットの場合はテーブルのデータ長×2を使用
//@					/////// ローカルデータ：データ長(旧)←データ長(旧フォーマット)×２
//@					/////// ローカルデータ：データ長(新)←データ長(新フォーマット)×２
//@					work = slv_ordf_tbl[in_com_sts_mdu.cmd].len << 1;
//@					work2 = slv_ordf_tbl[in_com_sts_mdu.cmd].len_new << 1;
//@				}
//@
//@				///////データ長チェック(旧フォーマット)
//@				if ( in_com_inf.rx_buf[OFS_DLEN] == work )
//@				{
//@					///////データ長一致時は、対応コマンドのフォーマット情報を更新(旧)
//@					update_format_info(in_com_sts_mdu.cmd,OFF);
//@					///////戻り値←正常
//@					return ((uchar)COM_NO_ERROR);
//@				}
//@
//@				///////データ長チェック(新フォーマット)
//@				if ( in_com_inf.rx_buf[OFS_DLEN] == work2 )
//@				{
//@					///////データ長一致時は、対応コマンドのフォーマット情報を更新(新)
//@					update_format_info(in_com_sts_mdu.cmd,ON);
//@					///////戻り値←正常
//@					return ((uchar)COM_NO_ERROR);
//@				}
//@
//@				///////【その他】
//@				///////戻り値←異常
//@				return ((uchar)COM_ERROR_HEADER);
//@
//@//@[-80] 2014-10-11 吉井(変更) end
				/////// 受信対象の電文かチェックする
				ret = in_com_check_cmd(in_com_sts_mdu.cmd, in_com_inf.rx_buf[OFS_DLEN], in_com_inf.rx_buf[OFS_FT]);
				break;
//@[C102] 2015-05-15 変更(香川) end
			}
		}
	///Loop 1 end
	}
//@[C102] 2015-05-15 変更(香川) start
//@	return ((uchar)COM_NON_COMM);		/// コマンド異常
	return (ret);
//@[C102] 2015-05-15 変更(香川) end
}

//@[C102] 2015-05-15 追加(香川) start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: コマンドチェック処理										
  ﾓｼﾞｭｰﾙ番号	: COM.MDU.1.2.2.1.2.2										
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
	uchar ver1_length = slv_ordf_tbl[in_com_sts_mdu.cmd].len;
	uchar ver2_length = slv_ordf_tbl[in_com_sts_mdu.cmd].len_new;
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
	if ((in_com_inf.control.ini_com & in_com_inf.control.ini_com_data) == in_com_inf.control.ini_com_data)
	{
		if (ver1_length != ver2_length)
		{
			master_version = check_master_format_mdu();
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
   ﾓｼﾞｭｰﾙ番号	: COM.MDU.1.2.3												
   機能 		: リプライフレーム送信を待つ。								
   呼出し		: void	in_com_wait_repf(void)								
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void	in_com_wait_repf(void)
{
	uchar	ret_st;											///ローカルデータ：処理モジュール戻り値
	
	/// データ部解析テーブルより処理モジュールを実行する
	ret_st = slv_ordf_tbl[in_com_sts_mdu.cmd].m_adr();
	///【処理モジュールの結果が破棄】
	if ( ret_st == DEF_COM_ERR_DESTRUCTION )
	{
		in_com_sts_mdu.status = (uchar)SLAVE_IDLE;				//// 受信電文を破棄、アイドルに戻す
	}
	///【処理モジュールの結果が処理中】
	else if ( ret_st == DEF_COM_CONTINUE )
	{
		//// 処理中のためステータスを更新しないで終了する
		return;
	}
	///【その他】
	else
	{
//@[A101] 2014-11-18 荒木(追加) start
		//// エラーありでUART3エラーを設定する。
		//// 但しFRAM異常又は機能異常の場合は、UART0エラーを設定しない
		////【戻り値が エラーなし以外 かつ FRAM以上以外 かつ 機能異常以外 の場合】
		if ((ret_st != COM_NO_ERROR ) && (ret_st != COM_ERR_EEP) && (ret_st != COM_ERR_FUNC))
		{
			///// エラー情報(UARTエラービット)をセットする
			err_cnt.uart++;		
		}
//@[A101] 2014-11-18 荒木(追加) end
		in_com_sts_mdu.status = (uchar)SLAVE_MAKE_REPF;			////	リプライフレーム作成に設定する
		in_com_sts_mdu.result = ret_st;
	}
	/// 内部通信情報(制御データ:受信フレーム解析ステータス)をアイドルに設定
	in_com_inf.control.rx_ana_sts = RX_ANA_IDLE;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 属性モニタ交信処理										
   ﾓｼﾞｭｰﾙ番号	: COM.MDU.1.2.3.1											
   機能 		: モニタ系電文 属性モニタ交信処理を行う。					
   呼出し		: uchar	in_com_odrf_ana_cmd_moni_attr(void)					
   引数			: なし														
   戻り値		: ステータス												
 						= COM_NO_ERROR_エラーなし							
   備考			: なし														
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_moni_attr(void)
{
	///【テストモードの場合は、破棄する】
	if (sysinf.test_mode == ON)
	{
		return ( DEF_COM_ERR_DESTRUCTION );
	}
	
	/// 内部通信情報(送信元情報) ← 受信電文(SA)
	in_com_inf.sa_inf = in_com_sts_mdu.sa_adr;

	/// リプライ送信番号を属性モニタリプライに設定
	in_com_sts_mdu.rep_no = REP_MON_ATR_01;

	/// 内部通信情報(初期通信状態)に属性交信を設定
	in_com_inf.control.ini_com = INI_COM_ATTR;

//@[-80] 2014-10-09 追加(吉井) start
	/// イニシャル交信開始と判断し、フォーマット情報をクリアする。
	memset(fmtinfo, OFF, sizeof(uchar) * SLV_CMD_NUM);
//@[-80] 2014-10-09 追加(吉井) end

//@[C102] 2015-05-15 追加(香川) start
	/// イニシャル交信開始なので、バージョンエラーを解除する
	isVersionError = OFF;
//@[C102] 2015-05-15 追加(香川) end

	///【送信元情報により初期通信完了判定用データを設定する】
	if ( in_com_inf.sa_inf == SA_MDU )
	{
		//// 送信元がMDUの場合
		in_com_inf.control.ini_com_data = INI_COM_MDU_END;
		sysinf.mas_type = MAS_MDU;
	}
	///【その他】
	else
	{
		//// 送信元がMDU以外の場合
		in_com_inf.control.ini_com_data = INI_COM_ETR_END;
		sysinf.mas_type = MAS_NONMDU;
	}
	set_req_reset();						/// MDU設定要求リセット		<A.2>
	set_error_timer();						/// 異常表示タイマ設定処理	<A.5>
	return ( COM_NO_ERROR );
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 警報データ通報処理										
   ﾓｼﾞｭｰﾙ番号	: COM.MDU.1.2.3.2											
   機能 		: モニタ系電文 警報データ処理を行う。						
   呼出し		: uchar	in_com_odrf_ana_cmd_moni_alrm(void)					
   引数			: なし														
   戻り値		: ステータス												
 						= COM_NO_ERROR				エラーなし				
 						= DEF_COM_ERR_DESTRUCTION	データ破棄				
   備考			: なし														
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_moni_alrm(void)
{
	///【テストモードの場合は、破棄する】
	if (sysinf.test_mode == ON)
	{
		return ( DEF_COM_ERR_DESTRUCTION );
	}

	///【内部通信情報(初期通信状態)に属性交信でない場合は破棄する】
	if ( (in_com_inf.control.ini_com & INI_COM_ATTR) == OFF )
	{
		return ( DEF_COM_ERR_DESTRUCTION );
	}
	/// 警報データ設定を行う
	set_alrm_data(OFS_ALM_KEI);				/// 警報データ設定処理 <A.3>
	/// リプライ送信番号をなしに設定
	in_com_sts_mdu.rep_no = REP_NONE;

	set_req_reset();						/// MDU設定要求リセット		<A.2>
	set_error_timer();						/// 異常表示タイマ設定処理	<A.5>
	return ( COM_NO_ERROR );
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 設定データ(ETR)通報処理									
   ﾓｼﾞｭｰﾙ番号	: COM.MDU.1.2.3.3											
   機能 		: モニタ系電文 設定データ(ETR)通報処理を行う。				
   呼出し		: uchar	in_com_odrf_ana_cmd_moni_etr(void)					
   引数			: なし														
   戻り値		: ステータス												
 						= COM_NO_ERROR				エラーなし				
 						= DEF_COM_ERR_DESTRUCTION	データ破棄				
   備考			: なし														
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_moni_etr(void)
{
	/// テストモードの場合は、破棄する
	if (sysinf.test_mode == ON)
	{
		return ( DEF_COM_ERR_DESTRUCTION );
	}

	/// 内部通信情報(初期通信状態)に属性交信でない場合は破棄する
	if ( (in_com_inf.control.ini_com & INI_COM_ATTR) == OFF )
	{
		return ( DEF_COM_ERR_DESTRUCTION );
	}

	/// 受信データを設定値モニタデータへコピーする
	LIB_rx_data_set(rep_etr_type_set_tbl, &in_com_inf.rx_buf[OFS_DFRONT] );		/// 受信電文データセット	<LIB.7>

	/// リプライ送信番号をなしに設定(ここではリプライしない)
	in_com_sts_mdu.rep_no = REP_NONE;
	/// 内部通信情報(初期通信状態)に設定データETR通報を設定
	in_com_inf.control.ini_com |= INI_COM_ETR_SET;

	set_req_reset();															/// MDU設定要求リセット		<A.2>
	set_error_timer();															/// 異常表示タイマ設定処理	<A.5>
	return ( COM_NO_ERROR );
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 設定データ(MDU)通報処理									
   ﾓｼﾞｭｰﾙ番号	: COM.MDU.1.2.3.4											
   機能 		: モニタ系電文 設定データ(MDU)通報処理を行う。				
   呼出し		: uchar	in_com_odrf_ana_cmd_moni_mdu(void)					
   引数			: なし														
   戻り値		: ステータス												
 						= COM_NO_ERROR				エラーなし				
 						= DEF_COM_ERR_DESTRUCTION	データ破棄				
   備考			: なし														
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_moni_mdu(void)
{
	ushort	pulse_bak;			///ローカルデータ：パルス単位比較用前回値

	///【テストモードの場合は、破棄する】
	if (sysinf.test_mode == ON)
	{
		return ( DEF_COM_ERR_DESTRUCTION );
	}

	///【内部通信情報(初期通信状態)に属性交信でない場合は破棄する】
	if ( (in_com_inf.control.ini_com & INI_COM_ATTR) == OFF )
	{
		return ( DEF_COM_ERR_DESTRUCTION );
	}

	/// 前回のパルス単位通報値を取得
	pulse_bak = set_mon.mdu.pulse;			/// パルス単位比較用前回値

	/// 受信データを設定値モニタデータへコピーする
	LIB_rx_data_set(rep_mdu_type_set_tbl, &in_com_inf.rx_buf[OFS_DFRONT] );		/// 受信電文データセット	<LIB.7>

	///【前回、今回のパルス単位設定が異なる場合、電力量パルス出力はリセットし、初期状態から再度パルス数算出、パルス出力を行う。】
	if (set_mon.mdu.pulse != pulse_bak)
	{
		pulse_reset();						//// 電力量パルス出力リセット処理		<COM.PLS.5>
	}
	in_com_sts_mdu.rep_no = REP_NONE;					/// リプライ送信番号をなしに設定(ここではリプライしない)
	in_com_inf.control.ini_com |= INI_COM_MDU_SET;		/// 内部通信情報(初期通信状態)に設定データMDU通報を設定
	set_req_reset();									/// MDU設定要求リセット		<A.2>
	set_error_timer();									/// 異常表示タイマ設定処理	<A.5>
	return ( COM_NO_ERROR );
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 計測データ(MDU現在値)通報処理								
   ﾓｼﾞｭｰﾙ番号	: COM.MDU.1.2.3.5											
   機能 		: モニタ系電文 計測データ(MDU現在値)通報処理を行う。		
   呼出し		: uchar	in_com_odrf_ana_cmd_moni_mdu_val(void)				
   引数			: なし														
   戻り値		: ステータス												
 						= COM_NO_ERROR				エラーなし				
 						= DEF_COM_ERR_DESTRUCTION	データ破棄				
   備考			: なし														
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_moni_mdu_val(void)
{
	uchar		emg_flg = ON;			///ローカルデータ：事故情報エラー
	uchar		oldLen;					///ローカルデータ：データ長(旧フォーマット)

	///テストモードの場合は、破棄
	if (sysinf.test_mode == ON)
	{
		return ( DEF_COM_ERR_DESTRUCTION );					////戻り値←破棄
	}

	///属性交信でない場合は破棄
	if ( (in_com_inf.control.ini_com & INI_COM_ATTR) == OFF )
	{
		return ( DEF_COM_ERR_DESTRUCTION );					////戻り値←破棄
	}

	/// 新旧フォーマット共通処理
	/// 受信データを計測値データ(MDU計測値現在値)へコピーする
	LIB_rx_data_set(rep_mdu_type_val_tbl, &in_com_inf.rx_buf[OFS_DFRONT] );					//// 受信電文データセット	<LIB.7>

	/// 下記のデータは負の値を考慮するため再格納する
	chg_6byte2llong( (llong *)&meter.mdu.w_data );			/// 電力現在値
	chg_6byte2llong( (llong *)&meter.mdu.wd_data );			/// 電力デマンド現在値
	chg_6byte2llong( (llong *)&meter.mdu.var_data );		/// 無効電力現在値
	chg_6byte2llong( (llong *)&meter.mdu.vard_data );		/// 無効電力デマンド現在値

//@[-80] 2014-10-11 吉井(追加) start
	/// 新フォーマット処理
	if (fmtinfo[in_com_sts_mdu.cmd] == ON)
	{
		//// 新フォーマット時は、拡張分の受信データを計測値データ(MDU計測値現在値)へコピーする
		oldLen = slv_ordf_tbl[in_com_sts_mdu.cmd].len;
		LIB_rx_data_set(rep_mdu_type_val_ext_tbl, &in_com_inf.rx_buf[OFS_DFRONT+oldLen] );	//// 受信電文データセット	<LIB.7>

		//// 拡張データを有効とする
		meter.mdu.ext.en = ON;
	}
	else
	{
		//// 拡張データを無効とする
		meter.mdu.ext.en = OFF;
	}
//@[-80] 2014-10-11 吉井(追加) end

	/// 事故情報データ設定
	trip_inf.trip_on_off = (meter.mdu.mdu_fault.fault >> 7) & 0x01;
	///【事故発生有無のチェック】
	if (trip_inf.trip_on_off == OFF)
	{
		//// 事故発生なしなので、事故電流モニタ/16ビットモニタのための
		//// データのクリアを行う。
		trip_inf.fault = 0x00;		//// 事故原因の設定
		trip_inf.ict = 0x00;		//// CT定格/最大定格感度電流の設定
		trip_inf.ifault = 0;		//// 事故電流(受信データ)の設定
		trip_inf.ifault_calc = 0;	//// 事故電流(算出データ)の設定
	}
	///【その他】
	else
	{
		//// 事故発生ありの場合、B/NET伝送での事故電流モニタ/16ビットモニタを
		//// 行うためのデータ設定を行う。(起動時の記憶情報モニタのため)
		trip_inf.fault = (meter.mdu.mdu_fault.fault >> 4) & 0x07;	//// 事故原因の設定
		trip_inf.ict = meter.mdu.mdu_fault.fault & 0x0f;			//// CT定格/最大定格感度電流の設定
		trip_inf.ifault = meter.mdu.mdu_fault.ifault;				//// 事故電流(受信データ)の設定
		//// 事故電流(算出データ)の設定
		emg_flg = emg_data_calc();									//// 事故電流算出処理		<COM.MDU.1.1.1.1>
		if ( emg_flg != OFF )
		{
			///// エラー情報(事故情報エラービット)をセットする
			err_status |= ERR_INF_ALARM;
		}
	}

	/// 警報データ設定
	set_alrm_data(OFS_ALM_MDU);							/// 警報データ設定処理	<A.3>
	in_com_sts_mdu.rep_no = REP_NONE;					/// リプライ送信番号をなしに設定(ここではリプライしない)
	in_com_inf.control.ini_com |= INI_COM_MDU_METER;	/// 内部通信情報(初期通信状態)に計測データ(MDU現在値)通報を設定
	calc_out_cnt();										/// 出力パルス数算出処理		<COM.PLS.2>

	set_req_reset();									/// MDU設定要求リセット		<A.2>
	set_error_timer();									/// 異常表示タイマ設定処理	<A.5>
	return ( COM_NO_ERROR );							/// 戻り値←正常
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 計測データ(MDU最大値)通報処理								
   ﾓｼﾞｭｰﾙ番号	: COM.MDU.1.2.3.6											
   機能 		: モニタ系電文 計測データ(MDU最大値)通報処理を行う。		
   呼出し		: uchar	in_com_odrf_ana_cmd_moni_mdu_max(void)				
   引数			: なし														
   戻り値		: ステータス												
 						= COM_NO_ERROR				エラーなし				
 						= DEF_COM_ERR_DESTRUCTION	データ破棄				
   備考			: なし														
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_moni_mdu_max(void)
{
	uchar		oldLen;					///ローカルデータ：データ長(旧フォーマット)

	///テストモードの場合は、破棄
	if (sysinf.test_mode == ON)
	{
		return ( DEF_COM_ERR_DESTRUCTION );					////戻り値←破棄
	}

	///属性交信でない場合は破棄
	if ( (in_com_inf.control.ini_com & INI_COM_ATTR) == OFF )
	{
		return ( DEF_COM_ERR_DESTRUCTION );					////戻り値←破棄
	}

	/// 新旧フォーマット共通処理
	/// 受信データを計測値データ(MDU計測値最大値)へコピーする
	LIB_rx_data_set(rep_mdu_type_vmax_tbl, &in_com_inf.rx_buf[OFS_DFRONT] );				/// 受信電文データセット	<LIB.7>

	/// 下記のデータは負の値を考慮するため再格納する
	chg_6byte2llong( (llong *)&meter.mdu_max.wd_max.data );		/// 電力デマンド最大値
	chg_6byte2llong( (llong *)&meter.mdu_max.vard_max.data );	/// 無効電力デマンド最大値

//@[-80] 2014-10-11 吉井(追加) start
	/// 新フォーマット処理
	if (fmtinfo[in_com_sts_mdu.cmd] == ON)
	{
		//// 新フォーマット時は、拡張分の受信データを計測値データ(MDU計測値現在値)へコピーする
		oldLen = slv_ordf_tbl[in_com_sts_mdu.cmd].len;
		LIB_rx_data_set(rep_mdu_type_vmax_ext_tbl, &in_com_inf.rx_buf[OFS_DFRONT+oldLen] );	//// 受信電文データセット	<LIB.7>

		//// 拡張データを有効とする
		meter.mdu_max.ext.en = ON;
	}
	else
	{
		//// 拡張データを無効とする
		meter.mdu_max.ext.en = OFF;
	}
//@[-80] 2014-10-11 吉井(追加) end

	in_com_sts_mdu.rep_no = REP_NONE;						/// リプライ送信番号をなしに設定(ここではリプライしない)
	in_com_inf.control.ini_com |= INI_COM_MDU_METER_MAX;	/// 内部通信情報(初期通信状態)に計測データ(MDU最大値)通報を設定

	set_req_reset();										/// MDU設定要求リセット		<A.2>
	set_error_timer();										/// 異常表示タイマ設定処理	<A.5>

	return ( COM_NO_ERROR );								/// 戻り値←正常
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 計測データ(ETR/NV)通報処理								
   ﾓｼﾞｭｰﾙ番号	: COM.MDU.1.2.3.7											
   機能 		: モニタ系電文 計測データ(ETR/NV)通報処理を行う。			
   呼出し		: uchar	in_com_odrf_ana_cmd_moni_mdu_etrnv(void)			
   引数			: なし														
   戻り値		: ステータス												
 						= COM_NO_ERROR				エラーなし				
 						= DEF_COM_ERR_DESTRUCTION	データ破棄				
   備考			: なし														
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_moni_mdu_etrnv(void)
{
	/// テストモードの場合は、破棄する
	if (sysinf.test_mode == ON)
	{
		return ( DEF_COM_ERR_DESTRUCTION );
	}
	/// 内部通信情報(初期通信状態)に属性交信でない場合は破棄する
	if ( (in_com_inf.control.ini_com & INI_COM_ATTR) == OFF )
	{
		return ( DEF_COM_ERR_DESTRUCTION );
	}
	/// 受信データを計測値データ(ETR/NV)へコピーする
	LIB_rx_data_set(rep_etrnv_type_val_tbl, &in_com_inf.rx_buf[OFS_DFRONT] );	/// 受信電文データセット	<LIB.7>
	/// 警報データ設定
	set_alrm_data(OFS_ALM_ETR);													/// 警報データ設定処理		<A.3>

	in_com_sts_mdu.rep_no = REP_NONE;					/// リプライ送信番号をなしに設定(ここではリプライしない)
	in_com_inf.control.ini_com |= INI_COM_ETR_METER;	/// 内部通信情報(初期通信状態)に計測データ(ETR/NV)通報を設定

	set_req_reset();									/// MDU設定要求リセット		<A.2>
	set_error_timer();									/// 異常表示タイマ設定処理	<A.5>
	return ( COM_NO_ERROR );
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 属性モニタ処理											
   ﾓｼﾞｭｰﾙ番号	: COM.MDU.1.2.3.8											
   機能 		: モニタ系電文 属性モニタ処理を行う。						
   呼出し		: uchar	in_com_odrf_ana_cmd_moni_attrmon(void)				
   引数			: なし														
   戻り値		: ステータス												
 						= COM_NO_ERROR	エラーなし							
   備考			: なし														
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_moni_attrmon(void)
{
	/// テストモードの場合は、破棄する
	if (sysinf.test_mode == ON)
	{
		return ( DEF_COM_ERR_DESTRUCTION );
	}
	/// リプライ送信番号を属性モニタに設定
	in_com_sts_mdu.rep_no = REP_MON_ATR_b2;
	set_error_timer();							/// 異常表示タイマ設定処理	<A.5>
	return ( COM_NO_ERROR );
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 設定変更要求(ETR)交信処理									
   ﾓｼﾞｭｰﾙ番号	: COM.MDU.1.2.3.11											
   機能 		: 設定系電文 設定変更要求(ETR)交信処理を行う。				
   呼出し		: uchar	in_com_odrf_ana_cmd_set_etr_req(void)				
   引数			: なし														
   戻り値		: ステータス												
 						= COM_NO_ERROR				エラーなし				
 						= DEF_COM_ERR_DESTRUCTION	データ破棄				
   備考			: なし														
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_set_etr_req(void)
{
	ushort		*preq_data;				///ローカルデータ：要求データ
	ushort		*preq_etrdata;			///ローカルデータ：ETR要求データ
	ushort		*pset_etrdata;			///ローカルデータ：ETRセットデータ
	uchar		etr_cnt;				///ローカルデータ：要求カウンタ
	uchar		data_cnt;				///ローカルデータ：データカウンタ
	uchar		cmp_flag = OFF;			///ローカルデータ：フラグ

	///【テストモードの場合は、破棄する】
	if (sysinf.test_mode == ON)
	{
		return ( DEF_COM_ERR_DESTRUCTION );
	}
	///【内部通信情報(初期通信状態)に属性交信でない場合は破棄する】
	if ( (in_com_inf.control.ini_com & INI_COM_ATTR) == OFF )
	{
		return ( DEF_COM_ERR_DESTRUCTION );
	}
	///【設定要求(MDU設定変更要求有無)がONの場合】
	if ( set_req.mdu_req == ON )
	{
		//// 設定要求(MDU設定変更要求データ(変更要求データ[0]～[2]))の初期化
		set_req.mdu.set_chg[0] = 0;
		set_req.mdu.set_chg[1] = 0;
		set_req.mdu.set_chg[2] = 0;
		//// 設定要求(MDU設定変更要求有無)を要求なしに設定
		set_req.mdu_req = OFF;
		//// 上限値警報・下限値警報マスク変更要求フラグをクリアする
		//// 設定要求(MDU設定変更要求データ(MDU設定変更要求有無))のクリア
		//// と上限値警報・下限値警報マスク変更要求フラグをクリアは
		//// 合わせて行う
		sysinf.mskup_chg = OFF;
		sysinf.mskdown_chg = OFF;
	}
	///【ETR設定変更要求が無し】
	if(set_req.etr_req == REQ_NASHI)
	{
		////【設定要求バッファに要求あり】
		if (set_req_buff.etr_req == REQ_ARI)
		{
			///// 設定要求バッファに要求ありの場合、設定要求バッファを設定要求へコピー
			memcpy(&set_req.etr, &set_req_buff.etr, sizeof(set_req.etr));
			///// 設定要求バッファの変更要求データを初期化
			set_req_buff.etr.set_chg[0] = 0;
			set_req_buff.etr.set_chg[1] = 0;
			set_req_buff.etr.set_chg[2] = 0;
			set_req_buff.etr_req = REQ_NASHI;
		}
	}
	/// 設定変更要求[0]～[2]までチェック
	///Loop 1 start
	for ( etr_cnt = 0; etr_cnt < ETRMDU_REQ_MAX; etr_cnt++ )
	{
		preq_data = etr_req_tbl[etr_cnt].p_req_data;				//// 設定要求(ETR設定変更要求データ)のポインタセット
		preq_etrdata = etr_req_tbl[etr_cnt].p_req_etrmdudata;		//// 設定要求(ETR設定変更データ)のポインタセット
		pset_etrdata = etr_req_tbl[etr_cnt].p_set_etrmdudata;		//// 設定値モニタデータのポインタセット
		////Loop 2 start
		for ( data_cnt = 0; data_cnt < etr_req_tbl[etr_cnt].loop_cnt_max; data_cnt++ )
		{
			/////【設定変更要求あり？】
			if ( ((*preq_data >> data_cnt) & 0x0001) == ON )
			{
				//////【データ不一致の場合変更要求リプライを返すため比較終了】
				if ( *preq_etrdata != *pset_etrdata )
				{
					cmp_flag = ON;
					break;
				}
				*preq_data &= ~(0x0001 << data_cnt);		////// 一致した変更要求データはOFF
			}
			///// 次データへポインタの更新
			preq_etrdata++;
			pset_etrdata++;
		////Loop 2 end
		}
		////【フラグがON】
		if( cmp_flag == ON )
		{
			break;		///// 1つでもデータの更新が確認されたら変更要求あり
		}
	///Loop 1 end
	}
	///【フラグがON】
	if( cmp_flag == ON )
	{
		in_com_sts_mdu.rep_no = REP_SET_ETR_REQ;		//// リプライ送信番号をETR変更要求ありに設定
	}
	///【その他】
	else
	{
		//// リプライ送信番号をETR変更要求なしに設定
		in_com_sts_mdu.rep_no = REP_SET_ETR_NOREQ;
		//// 全て一致しているので
		//// 設定要求(ETR設定変更要求データ(ETR設定変更要求有無))をクリア
		set_req.etr_req = OFF;
	}

	set_req_reset();						/// MDU設定要求リセット		<A.2>
	set_error_timer();						/// 異常表示タイマ設定処理	<A.5>
	return ( COM_NO_ERROR );
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 設定変更要求(MDU)交信処理									
   ﾓｼﾞｭｰﾙ番号	: COM.MDU.1.2.3.12											
   機能 		: 設定系電文 設定変更要求(MDU)交信処理を行う。				
   呼出し		: uchar	in_com_odrf_ana_cmd_set_mdu_req(void)				
   引数			: なし														
   戻り値		: ステータス												
 						= COM_NO_ERROR				エラーなし				
 						= DEF_COM_ERR_DESTRUCTION	データ破棄				
   備考			: なし														
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_set_mdu_req(void)
{
	ushort		*preq_data;					///ローカルデータ：要求データ
	ushort		*preq_etrdata;				///ローカルデータ：ETR要求データ
	ushort		*pset_etrdata;				///ローカルデータ：ETRセットデータ
	uchar		data_cnt;					///ローカルデータ：データカウンタ
	uchar		cmp_flag = OFF;				///ローカルデータ：フラグ

	///【テストモードの場合は、破棄する】
	if (sysinf.test_mode == ON)
	{	
		return ( DEF_COM_ERR_DESTRUCTION );
	}
	///【内部通信情報(初期通信状態)に属性交信でない場合は破棄する】
	if ( (in_com_inf.control.ini_com & INI_COM_ATTR) == OFF )
	{
		return ( DEF_COM_ERR_DESTRUCTION );
	}
	///【設定要求(ETR設定変更要求有無)がONの場合】
	if ( set_req.etr_req == ON )
	{
		//// 設定要求(ETR設定変更要求データ(変更要求データ[0]～[2]))の初期化
		set_req.etr.set_chg[0] = 0;
		set_req.etr.set_chg[1] = 0;
		set_req.etr.set_chg[2] = 0;
		//// 設定要求(ETR設定変更要求有無)を要求なしに設定
		set_req.etr_req = OFF;
	}
	///【MDU設定値変更要求がなし】
	if(set_req.mdu_req == REQ_NASHI)
	{
		////【設定要求バッファに要求あり】
		if (set_req_buff.mdu_req == REQ_ARI)
		{
			///// 設定要求バッファに要求ありの場合、設定要求バッファを設定要求へコピー
			memcpy(&set_req.mdu, &set_req_buff.mdu, sizeof(set_req.mdu));
			///// 設定要求バッファの変更要求データを初期化
			set_req_buff.mdu.set_chg[0] = 0;
			set_req_buff.mdu.set_chg[1] = 0;
			set_req_buff.mdu.set_chg[2] = 0;
			///// 設定要求バッファのデータを初期化
			///// ただし、初期化は最小限に留める
			set_req_buff.mdu.mdu2.set_16bit_br = 0;
			set_req_buff.mdu.mdu2.set_16bit_reset = 0;
			set_req_buff.mdu.mdu2.latch = 0;
			set_req_buff.mdu_req = REQ_NASHI;
		}
	}
	///【上限値警報・下限値警報マスクの変更要求が存在する場合】
	if ((sysinf.mskup_chg == ON) || (sysinf.mskdown_chg == ON))
	{
		//// 設定変更要求に上限値警報・下限値警報マスクの設定変更を設定
		set_req.mdu.set_chg[SET_MDU_REQ_MDU1] |= SET_MDU1_MASK_ALARM;
		//// 設定変更要求バッファの上限値警報・下限値警報マスクの値を設定要求に設定
		set_req.mdu.mdu1.mask_alarm = set_req_buff.mdu.mdu1.mask_alarm;
	}
	preq_data = mdu_req_tbl.p_req_data;					/// 設定要求(MDU設定変更要求データ)のポインタセット
	preq_etrdata = mdu_req_tbl.p_req_etrmdudata;		/// 設定要求(MDU設定変更データ)のポインタセット
	pset_etrdata = mdu_req_tbl.p_set_etrmdudata;		/// 設定値モニタデータのポインタセット
	///Loop 1 start
	for ( data_cnt = 0; data_cnt < mdu_req_tbl.loop_cnt_max; data_cnt++ )
	{
		////【設定変更要求あり？(相線式、相切替設定値、警報保持方式、デマンド時限、電流デマンド上限警報設定値、電流デマンド下限警報設定値のみチェック)】
		if ( ((*preq_data >> data_cnt) & 0x0001) == ON )
		{
			/////【データ不一致の場合設定継続として処理終了する】
			if ( *preq_etrdata != *pset_etrdata )
			{
				cmp_flag = ON;
				break;
			}
			*preq_data &= ~(0x0001 << data_cnt);		///// 一致した変更要求データはOFF
		}
		//// 次データへポインタの更新
		preq_etrdata++;
		pset_etrdata++;
	///Loop 1 end
	}
	///【MDU設定要求変更データ[1]が0以外 または MDU設定要求変更データ[2]が0以外】
	if(( set_req.mdu.set_chg[1] != 0 ) || ( set_req.mdu.set_chg[2] != 0 ))
	{
		cmp_flag = ON;
	}
//@	 変更要求データMDU1のb15,b14,b13,b12がセットされている場合、MDU変更要求ありにする
//@	if ((set_req.mdu.set_chg[0] & SET_MDU1_DEMOBIT_MASK) != 0)
//@	{
//@		cmp_flag = ON;
//@	}
	///【フラグがON】
	if( cmp_flag == ON )
	{
		in_com_sts_mdu.rep_no = REP_SET_MDU_REQ;		//// リプライ送信番号をMDU変更要求ありに設定
	}
	///【その他】
	else
	{
		//// リプライ送信番号をMDU変更要求なしに設定
		in_com_sts_mdu.rep_no = REP_SET_MDU_NOREQ;
		//// 全て一致しているので
		//// 設定要求(MDU設定変更要求データ(MDU設定変更要求有無))をクリア
		set_req.mdu_req = OFF;
		//// 上限値警報・下限値警報マスク変更要求フラグをクリアする
		//// 設定要求(MDU設定変更要求データ(MDU設定変更要求有無))のクリア
		//// と上限値警報・下限値警報マスク変更要求フラグをクリアは
		//// 合わせて行う
		sysinf.mskup_chg = OFF;
		sysinf.mskdown_chg = OFF;
	}
	set_error_timer();						/// 異常表示タイマ設定処理	<A.5>
	return ( COM_NO_ERROR );
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 現在時刻モニタ交信処理									
   ﾓｼﾞｭｰﾙ番号	: COM.MDU.1.2.3.15											
   機能 		: モニタ系電文　現在時刻モニタ交信処理を行う。				
   呼出し		: uchar	in_com_odrf_ana_cmd_moni_time(void)					
   引数			: なし														
   戻り値		: ステータス												
 						= COM_REQ_RESET		設定要求リセット				
   備考			: なし														
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_moni_time(void)
{
	///【テストモードの場合は、破棄する】
	if (sysinf.test_mode == ON)
	{
		return ( DEF_COM_ERR_DESTRUCTION );
	}
	///【内部通信情報(初期通信状態)に属性交信でない場合は破棄する】
	if ( (in_com_inf.control.ini_com & INI_COM_ATTR) == OFF )
	{
		return ( DEF_COM_ERR_DESTRUCTION );
	}
	/// リプライ送信番号を現在時刻モニタに設定
	in_com_sts_mdu.rep_no = REP_MON_TIME;

	set_req_reset();								/// MDU設定要求リセット		<A.2>
	set_error_timer();								/// 異常表示タイマ設定処理	<A.5>
	return ( COM_NO_ERROR );						// 戻り値にエラーなしを設定
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 現在時刻セット交信処理									
   ﾓｼﾞｭｰﾙ番号	: COM.MDU.1.2.3.16											
   機能 		: 設定系電文　現在時刻セット交信処理を行う。				
   呼出し		: uchar	in_com_odrf_ana_cmd_set_time(void)					
   引数			: なし														
   戻り値		: ステータス												
 						= COM_REQ_RESET		設定要求リセット				
   備考			: なし														
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_set_time(void)
{
	///【現在時刻セット用ステータスが0】
	if( set_time_sts == SET_IDLE )
	{
		////【テストモードの場合は、破棄する】
		if (sysinf.test_mode == ON)
		{
			return ( DEF_COM_ERR_DESTRUCTION );
		}
		////【内部通信情報(初期通信状態)に属性交信でない場合は破棄する】
		if ( (in_com_inf.control.ini_com & INI_COM_ATTR) == OFF )
		{
			return ( DEF_COM_ERR_DESTRUCTION );
		}
		//// 受信データを書き込み用に格納
		incom_timed_set.timed_buff[TIMEINF_ss] = in_com_inf.rx_buf[OFS_DFRONT];		//// 秒
		incom_timed_set.timed_buff[TIMEINF_mm] = in_com_inf.rx_buf[OFS_DFRONT + 1];	//// 分
		incom_timed_set.timed_buff[TIMEINF_hh] = in_com_inf.rx_buf[OFS_DFRONT + 2];	//// 時
		incom_timed_set.timed_buff[TIMEINF_DD] = in_com_inf.rx_buf[OFS_DFRONT + 3];	//// 日
		incom_timed_set.timed_buff[TIMEINF_MM] = in_com_inf.rx_buf[OFS_DFRONT + 4];	//// 月
		incom_timed_set.timed_buff[TIMEINF_YY] = in_com_inf.rx_buf[OFS_DFRONT + 5];	//// 年
		incom_timed_set.td_req = ON;												//// 時刻設定要求←要求有り
		set_time_sts = SET_END_WAIT;												//// 設定ステータス←設定終了待ち
		return(DEF_COM_CONTINUE);													//// 戻り値＝処理中
	}
	///【その他】
	else
	{
		////【時刻設定要求がOFF】
		if( incom_timed_set.td_req == OFF )
		{
			set_time_sts = SET_IDLE;				///// 処理ステータス初期化
			in_com_sts_mdu.rep_no = REP_MON_ACK;	///// リプライ送信番号をACKに設定	※書込み結果まで待てないので正常を返す

			set_req_reset();						///// MDU設定要求リセット		<A.2>
			set_error_timer();						///// 異常表示タイマ設定処理	<A.5>
			return ( COM_NO_ERROR );				///// 戻り値にエラーなしを設定
		}
		////【その他】
		else
		{
			return(DEF_COM_CONTINUE);				///// 戻り値＝処理中
		}
	}
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 時計IC試験処理											
   ﾓｼﾞｭｰﾙ番号	: COM.MDU.1.2.3.17											
   機能 		: 設定系電文　時計IC試験処理を行う。						
   呼出し		: uchar	in_com_odrf_ana_cmd_set_time_test(void)				
   引数			: なし														
   戻り値		: ステータス												
 						= COM_REQ_RESET		設定要求リセット				
   備考			: なし														
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_set_time_test(void)
{
	ushort		tim_read;						///ローカルデータ：タイマ読込
	///【時計IC試験用ステータスが0】
	if( set_time_test_sts == SET_IDLE )
	{
		////【テストモードの場合は、破棄する】
		if (sysinf.test_mode == ON)
		{
			return ( DEF_COM_ERR_DESTRUCTION );
		}

		memcpy( incom_timed_set.timed_buff, time_test_tbl, sizeof(time_test_tbl));
		incom_timed_set.test_td_req = ON;		//// 時計IC試験用時刻設定要求←要求有り
		set_time_test_sts = SET_END_WAIT;		//// 設定ステータス←設定終了待ち
		//// 時計IC試験完了監視用タイマ設定(2s)
		LIB_com_tim_write_1ms(TIM_1MS_INTER_COM_RTCTEST,TIMEOUT_RTCTEST);		//// 汎用タイマライト		<LIB.4>
		////return(DEF_COM_CONTINUE)
		return(DEF_COM_CONTINUE);				//// 戻り値＝処理中
	}
	///【その他】
	else
	{
		//// タイマ読込み
		tim_read = LIB_com_tim_read_1ms(TIM_1MS_INTER_COM_RTCTEST);				//// 汎用タイマリード		<LIB.3>
		////【時計IC試験用時刻設定要求が0】
		if( incom_timed_set.test_td_req == OFF )		 
		{
			set_time_test_sts = SET_IDLE;					///// 処理ステータス初期化
			set_error_timer();								///// 異常表示タイマ設定処理	<A.5>
			/////【設定終了時に時計ICエラー発生を判定する】
			if(sysinf.watch_err == ON)
			{
				in_com_sts_mdu.rep_no = REP_MON_NACK_TEST;	////// リプライ送信番号をNACKに設定
				return ( COM_ERR_FUNC );					////// 戻り値にエラーありを設定
			}
			/////【その他】
			else
			{
				in_com_sts_mdu.rep_no = REP_MON_ACK_TEST;	////// リプライ送信番号をACKに設定
				return ( COM_NO_ERROR );					////// 戻り値にエラーなしを設定
			}
		}
		////【タイムアウト】
		else if(tim_read <= 0)
		{
			incom_timed_set.test_td_req = OFF;				///// 時計IC試験用時刻設定要求初期化
			set_time_test_sts = SET_IDLE;					///// 処理ステータス初期化
			set_error_timer();								///// 異常表示タイマ設定処理	<A.5>
			in_com_sts_mdu.rep_no = REP_MON_NACK_TEST;		///// リプライ送信番号をNACKに設定
			return ( COM_ERR_FUNC );						///// 戻り値にエラーありを設定
		}
		////【その他】
		else
		{
			return(DEF_COM_CONTINUE);						///// 戻り値＝処理中
		}
	}
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: B/NET伝送機能試験処理										
   ﾓｼﾞｭｰﾙ番号	: COM.MDU.1.2.3.18											
   機能 		: 設定系電文　B/NET伝送機能試験処理を行う。					
   呼出し		: uchar	in_com_odrf_ana_cmd_set_bnet_test(void)				
   引数			: なし														
   戻り値		: ステータス												
 						= COM_REQ_RESET		設定要求リセット				
   備考			: B/NET伝送機能試験→外部出力機能試験へ名称変更したが、		
 					 本モジュール名称は変更しない。[G3]改定にて追記			
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_set_bnet_test(void)
{
	///【テストモードの場合は、破棄する】
	if (sysinf.test_mode == ON)
	{
		return ( DEF_COM_ERR_DESTRUCTION );
	}
	///【B/NET伝送機能試験が起動していないに場合は起動する】
	if(sysinf.bnet_test != ON)
	{
		sysinf.bnet_test = ON;
	}
	/// リプライ送信番号をACK(個別スルーテスト用)に設定
	in_com_sts_mdu.rep_no = REP_MON_ACK_TEST;

	set_error_timer();							/// 異常表示タイマ設定処理	<A.5>
	return ( COM_NO_ERROR );					/// 戻り値にエラーなしを設定
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 警報通報処理												
   ﾓｼﾞｭｰﾙ番号	: COM.MDU.1.2.3.19											
   機能 		: モニタ系電文 警報データ処理を行う。						
   呼出し		: uchar	in_com_odrf_ana_cmd_moni_alrm_test(void)			
   引数			: なし														
   戻り値		: ステータス												
 						= COM_NO_ERROR				エラーなし				
 						= DEF_COM_ERR_DESTRUCTION	データ破棄				
   備考			: なし														
 ****************************************************************************/
uchar in_com_odrf_ana_cmd_moni_alrm_test(void)
{
	ushort		alarm1_bak;				///ローカルデータ：警報データ1バックアップ

	///【テストモードでなければ、破棄する】
	if (sysinf.test_mode != ON)
	{
		return ( DEF_COM_ERR_DESTRUCTION );
	}
	in_com_sts_mdu.rep_no = REP_NONE;		/// リプライ送信番号をなしに設定
	///【警報データ２の上位８ビットが"全て1"の場合、”警報なし”とする】
	if (in_com_inf.rx_buf[OFS_ALM_KEI + 5] != 0xFF)
	{
		alarm1_bak = alarm_inf.alarm1; 
	}
	///【その他】
	else
	{
		alarm1_bak = 0; 
	}

	/// 警報情報データに受信データをコピーする。（表示器通信警報情報データへのコピーは不要）
	LIB_rx_data_set(rep_alm_type_set_tbl, &in_com_inf.rx_buf[OFS_ALM_KEI + 2] );	/// 受信電文データセット <LIB.7>

	///【自己保持の場合警報情報（OVER以外）を保持する。】
	if (((sysinf.mas_type == ENUM_MDU) && (set_mon.mdu.alarm_type != AUTO_RESET))
		|| ((sysinf.mas_type == ENUM_NONMDU) && (sysinf.alarm_type_in != AUTO_RESET)))
	{
		alarm_inf.alarm1 |= (alarm1_bak & 0xFF7F);
	}
	///【警報データ２を事故情報データへ反映させる】
	if ((alarm_inf.alarm2 & ALARM_INST) != 0)
	{
		////【事故発生が無 または 事故原因が INST 以外】
		if ((trip_inf.trip_on_off != ON) || (trip_inf.fault != FACT_INST))
		{
			///// システム情報(事故発生フラグ)を発生にセットする
			sysinf.trip_flg = ON;
			///// 事故情報データセット
			trip_inf.trip_on_off = ON;			///// 事故発生有無
			trip_inf.fault = FACT_INST;			///// 事故原因
		}
	}
	///【警報データ2を事故情報データ(STD)へ反映させる】
	else if ((alarm_inf.alarm2 & ALARM_STD) != 0)
	{
		////【事故発生が無 または 事故原因が STD 以外】
		if ((trip_inf.trip_on_off != ON) || (trip_inf.fault != FACT_STD))
		{
			///// システム情報(事故発生フラグ)を発生にセットする
			sysinf.trip_flg = ON;
			///// 事故情報データセット
			trip_inf.trip_on_off = ON;			///// 事故発生有無
			trip_inf.fault = FACT_STD;			///// 事故原因
		}
	}
	///【警報データ2を事故情報データ(LTD)へ反映させる】
	else if ((alarm_inf.alarm2 & ALARM_LTD) != 0)
	{
		////【事故発生が無 または 事故原因が LTD 以外】
		if ((trip_inf.trip_on_off != ON) || (trip_inf.fault != FACT_LTD))
		{
			///// システム情報(事故発生フラグ)を発生にセットする
			sysinf.trip_flg = ON;
			///// 事故情報データセット
			trip_inf.trip_on_off = ON;			///// 事故発生有無
			trip_inf.fault = FACT_LTD;			///// 事故原因
		}
	}
	///【その他】
	else
	{
		////【自動リセットの場合事故情報をなしとする。】
		if (((sysinf.mas_type == ENUM_MDU) && (set_mon.mdu.alarm_type == AUTO_RESET))
			|| ((sysinf.mas_type == ENUM_NONMDU) && (sysinf.alarm_type_in == AUTO_RESET)))
		{
			trip_inf.trip_on_off = OFF;			///// 事故発生有無
			trip_inf.fault = 0;					///// 事故原因
		}
		////【警報データ2が 65280(0xFF00)】
		else if ((alarm_inf.alarm2 & 0xFF00) == 0xFF00)
		{
			trip_inf.trip_on_off = OFF;			///// 事故発生有無
			trip_inf.fault = 0;					///// 事故原因
		}
		////【その他】
		else
		{
			//// 未処理
		}
	}
	set_error_timer();							/// 異常表示タイマ設定処理	<A.5>
	return ( COM_NO_ERROR );
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: リプライフレーム作成										
   ﾓｼﾞｭｰﾙ番号	: 1.1.2.4													
   機能 		: リプライフレームを作成する。								
   呼出し		: void in_com_make_repf(void)								
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void in_com_make_repf(void)
{
	///【リプライ送信がない場合はアイドル状態に戻す】
	if ( in_com_sts_mdu.rep_no == REP_NONE )
	{
		in_com_sts_mdu.status = (uchar)SLAVE_IDLE;
		return;
	}
	///【受信したDAが通報の場合はリプライ送信しない】
	if ( in_com_sts_mdu.da_adr == DA_ALL )
	{
		in_com_sts_mdu.status = (uchar)SLAVE_IDLE;
		return;
	}
	/// リプライヘッダの作成(STX～コマンド)
	make_header();											/// リプライヘッダ作成		<A.3>
	///【データ部の作成】
	switch ( in_com_sts_mdu.rep_no )
	{
		////【属性モニタリプライ】
		case REP_MON_ATR_01:
		////【属性モニタリプライ】
		case REP_MON_ATR_b2:

			///// 内部通信情報(送信バッファ：データ部)に固定ﾃﾞｰﾀを格納
			in_com_inf.tx_buf[OFS_DFRONT] = attribute_tbl[0];
			in_com_inf.tx_buf[OFS_DFRONT+1] = attribute_tbl[1];
			///// 内部通信情報(送信バッファ：データ部)にF/Wバージョンを格納
			in_com_inf.tx_buf[OFS_DFRONT+2] = fw_version;
			break;

		//// NACK電文
		////【ポート状態モニタリプライ】
		case REP_MON_NACK:
		////【ポート状態モニタリプライ】
		case REP_MON_NACK_TEST:
			///// 内部通信情報(送信バッファ：データ部)にエラー情報を格納
			in_com_inf.tx_buf[OFS_DFRONT] = in_com_sts_mdu.result;
			break;

		////【設定データ(ETR/NV)：設定要求あり】
		case REP_SET_ETR_REQ:
			///// 設定要求(ETR設定変更要求有無)を要求有りに設定
			set_req.etr_req = ON;
			///// 内部通信情報(送信バッファ：データ部)に設定要求(ETR設定変更要求データ)を格納
			memcpy((uchar *)&in_com_inf.tx_buf[OFS_DFRONT], (uchar *)&set_req.etr.set_chg[0], DATA_LEN_ETR_REQ);
			break;

		////【設定データ(MDU)：設定要求あり】
		case REP_SET_MDU_REQ:
			set_req.mdu_req = ON;
			///// 内部通信情報(送信バッファ：データ部)に設定要求(MDU設定変更要求データ)を格納
			memcpy((uchar *)&in_com_inf.tx_buf[OFS_DFRONT], (uchar *)&set_req.mdu.set_chg[0], DATA_LEN_MDU_REQ );
			///// 電力量セットを変換(8バイト → 6バイト)し、送信バッファに格納
			chg_8byte6byte((llong *)&set_req.mdu.mdu2.wh_data,(uchar *)&in_com_inf.tx_buf[(OFS_DFRONT + DATA_LEN_MDU_REQ)] );
			///// 無効電力量セットを変換(8バイト → 6バイト)し、送信バッファに格納
			chg_8byte6byte((llong *)&set_req.mdu.mdu2.varh_data,(uchar *)&in_com_inf.tx_buf[(OFS_DFRONT + DATA_LEN_MDU_REQ + 6)] );
//@[-80] 2014-10-11 吉井(追加) start
			///// フォーマットを判定する
			if( check_master_format_mdu() == ON )
			{
				///// 電力量(回生)セットを変換(8バイト → 6バイト)し、送信バッファに格納
				chg_8byte6byte((llong *)&set_req.mdu.mdu2.regwh_data,(uchar *)&in_com_inf.tx_buf[(OFS_DFRONT + DATA_LEN_MDU_REQ + 12)] );
			}
//@[-80] 2014-10-11 吉井(追加) end
//@			 変更要求データMDU1のb15,b14,b13,b12がセットされている場合を考慮し、
//@			 設定要求(MDU設定変更要求データ(MDU1))のこれらのビットを0クリアする
//@			set_req.mdu.set_chg[0] &= SET_MDU1_DEMOBIT_CLRMASK;
//@			 設定要求(MDU設定変更要求有無)を要求有りに設定
//@			 但し、デモモード用のビットのみが存在していた場合は設定しない
//@			if ( (set_req.mdu.set_chg[0] != 0) ||
//@			     (set_req.mdu.set_chg[1] != 0) ||
//@			     (set_req.mdu.set_chg[2] != 0) )
//@			{
//@				set_req.mdu_req = ON;
//@			}
			break;
		////【時計時刻モニタ：要求あり】
		case REP_MON_TIME:
//@[-80] 2014-10-11 吉井(追加) start
			///// フォーマットを判定する
			if( check_master_format_mdu() == ON )
			{
				////// フォーマット(新)時は、伝送情報を設定する
				make_data_cominfo();
			}
//@[-80] 2014-10-11 吉井(追加) end
			///// 時計データをセット
			in_com_inf.tx_buf[OFS_DFRONT + 5] = time_inf.rtctime[TIMEINF_YY];		///// 年
			in_com_inf.tx_buf[OFS_DFRONT + 4] = time_inf.rtctime[TIMEINF_MM];		///// 月
			in_com_inf.tx_buf[OFS_DFRONT + 3] = time_inf.rtctime[TIMEINF_DD];		///// 日
			in_com_inf.tx_buf[OFS_DFRONT + 2] = time_inf.rtctime[TIMEINF_hh];		///// 時
			in_com_inf.tx_buf[OFS_DFRONT + 1] = time_inf.rtctime[TIMEINF_mm];		///// 分
			in_com_inf.tx_buf[OFS_DFRONT] = time_inf.rtctime[TIMEINF_ss];			///// 秒
			break;
		////【その他】
		default:
			break;
	}
	/// フッタ部のデータ作成
//@[-80] 2014-10-11 吉井(変更) start
//@	/// 内部通信情報(制御データ：送信バイト数)の設定
//@	in_com_inf.control.tx.bn = req_send_data_tbl[in_com_sts_mdu.rep_no].send_byte;
//@	/// チェックサム作成
//@	in_com_inf.tx_buf[in_com_inf.control.tx.bn - 2] =
//@	LIB_make_chksum( (uchar *)&in_com_inf.tx_buf[OFS_FT],( (OFS_DFRONT - OFS_FT) + req_send_data_tbl[in_com_sts_mdu.rep_no].len ) );	///	チェックサム作成 <Z.4> 
//@	/// ETX格納 
//@	in_com_inf.tx_buf[in_com_inf.control.tx.bn-1] = (uchar)COMU_FOOTER;
	make_footer();
//@[-80] 2014-10-11 吉井(変更) end

	in_com_inf.control.tx.cnt = 0;					/// 内部通信情報(制御データ：送信カウンタ)リセット
	in_com_inf.control.tx.req_end = OFF;			/// 内部通信情報(制御データ：送信完了要求)リセット
	in_com_inf.control.tx.sts = TX_IDLE;			/// 内部通信情報(制御データ：送信ステータス)リセット
	in_com_sts_mdu.status = (uchar)SLAVE_SEND_REPF;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: リプライフレーム送信										
   ﾓｼﾞｭｰﾙ番号	: COM.MDU.1.2.5												
   機能 		: リプライフレームの送信及び送信完了を監視する。			
   呼出し		: void in_com_tx_repf(void)									
   引数			: なし														
   戻り値		: なし														
   備考			: なし														
 ****************************************************************************/
void in_com_tx_repf(void)
{
	istate_t	interrupt_flag;				///ローカルデータ：割込み状態フラグ
	ushort		tim_read;					///ローカルデータ：タイマリード
	uchar		chk_req_end;				///ローカルデータ：終了要求ﾁｪｯｸ
	
	///【内部通信ステータスがアイドルでない】
	if(in_com_sts_pnl.status != SLAVE_IDLE)
	{
		return;		//// 内部通信(パネルカット)がアクティブなら無処理で抜ける
	}
	///【送信ステータスにより処理を行なう】
	switch (in_com_inf.control.tx.sts)		
	{
		////【アイドル】
		case TX_IDLE:	
			in_com_inf.control.tx.cnt++;							///// 送信カウンタの更新
			in_com_inf.control.tx.sts++;							///// 送信ステータスの更新
			UCA3TXBUF = in_com_inf.tx_buf[in_com_inf.control.tx.cnt-1];		///// 送信バッファ←送信データ(これで要求フラグはクリアされる)
			UCA3IE |= 0x02;												///// 送信割込み許可
			///// 送信タイムアウト(125ms)の設定
			LIB_com_tim_write_1ms(TIM_1MS_INTER_COM,TIMEOUT_SEND);		///// 汎用タイマライト		<LIB.4>
            
			break;
		////【送信終了待ち】
		default:		
			interrupt_flag = __get_interrupt_state();
			__disable_interrupt();						///// 割込み禁止
			chk_req_end = in_com_inf.control.tx.req_end;
			in_com_inf.control.tx.req_end = OFF;
			__set_interrupt_state(interrupt_flag);		///// 割込み復活

			///// タイマ読込み
			tim_read = LIB_com_tim_read_1ms(TIM_1MS_INTER_COM);			///// 汎用タイマリード		<LIB.3>
			/////【終了要求がON】
			if (chk_req_end == ON)
			{
				in_com_sts_mdu.status = SLAVE_IDLE;			////// 送信処理用データ初期化 
				//////【NACK電文以外の場合、UART3エラーカウンタを初期化する。】
				if ((in_com_sts_mdu.rep_no != REP_MON_NACK) && (in_com_sts_mdu.rep_no != REP_MON_NACK_TEST))
				{
					err_cnt.uart = 0;						/////// UART3エラーカウンタ初期化
				}
			}
			/////【タイムアウト】
			else if (tim_read <= 0)
			{
				////// エラー情報(UART3エラービット)をセットする
				err_cnt.uart++;								////// UART3エラーカウンタ更新
				//////	UART3を初期化する
				uart3_ini();								////// UART3初期化処理		<COM.UART.1>
				in_com_sts_mdu.status = SLAVE_IDLE;			////// 送信処理用データ初期化 
			}
			/////【その他】
			else
			{
				//////	無処理
			}
			break;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: B/NET伝送機能試験監視										
  ﾓｼﾞｭｰﾙ番号	: COM.MDU.1.3												
  機能 			: B/NET伝送機能試験中のコマンド受信監視を行う				
  呼出し		: void bnet_test_chk(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: B/NET伝送機能試験→外部出力機能試験へ名称変更したが、		
				  本モジュール名称は変更しない。[G3]改定にて追記			
****************************************************************************/
void bnet_test_chk(void)
{
	istate_t	interrupt_flag;				// 割込み状態フラグ
	uchar		chk_req;

	/// フラグレジスタ退避(割込み禁止) 
	interrupt_flag = __get_interrupt_state();
	__disable_interrupt();						/// 割込み禁止
	chk_req = in_com_inf.control.rx.req_end;
	/// フラグレジスタ復帰(割込み許可) 
	__set_interrupt_state(interrupt_flag);		/// 割込み復活
	
	///【B/NET伝送機能試験が起動中後にコマンドを受信】
	if((sysinf.bnet_test == ON) && (chk_req == ON))
	{
		sysinf.bnet_test = OFF;
		//// ソフトウェアリセット
		////Loop 1 start
		for (;;)
		{
			///// ソフトウェアリセットまではまり込む
		////Loop 1 end
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: テストモード監視											
  ﾓｼﾞｭｰﾙ番号	: COM.MDU.1.6												
  機能 			: テストモード時間（６秒）の監視を行う						
  呼出し		: void test_mode_chk(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
****************************************************************************/
void test_mode_chk(void)
{
	ushort	tim_read;
	///【テストモードの場合は、時間監視を行う】
	if (sysinf.test_mode == ON)
	{
		tim_read = LIB_com_tim_read_1ms(TIM_1MS_TESTER_COM);
		////【タイマリードが0】
		if (tim_read == 0)
		{
			///// テストモード状態セット
			sysinf.test_mode = OFF;

			///// 初期通信状態初期化
			in_com_inf.control.ini_com = 0;

			///// 警報情報データ初期化
			memset((uchar*)&alarm_inf, 0x00, sizeof(ALARM_INF));

			///// 事故情報データ初期化
			memset((uchar*)&trip_inf, 0x00, sizeof(TRIP_INF));

			///// 設定要求(ETR設定変更要求有無)クリア
			set_req.etr_req = 0;
			///// 設定要求(ETR変更要求データ)クリア
			set_req.etr.set_chg[0] = 0;
			set_req.etr.set_chg[1] = 0;
			set_req.etr.set_chg[2] = 0;
			///// 設定要求(MDU設定変更要求有無)クリア
			set_req.mdu_req = 0;
			///// 設定要求(MDU変更要求データ)クリア
			set_req.mdu.set_chg[0] = 0;
			set_req.mdu.set_chg[1] = 0;
			set_req.mdu.set_chg[2] = 0;

			///// 内部通信異常用タイマの設定(1分)を行う
			LIB_com_tim_write_1ms(TIM_1MS_ERROR_DISP, COM_ERROR_TIME_VALUE);	///// 汎用タイマライト		<LIB.4>
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 内部通信異常監視											
  ﾓｼﾞｭｰﾙ番号	: COM.MDU.1.4												
  機能 			: 内部通信異常の監視を行う									
  呼出し		: void in_com_err_chk(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
****************************************************************************/
void in_com_err_chk(void)
{
	ushort		tim_read;						///ローカルデータ：タイマリード

	tim_read = LIB_com_tim_read_1ms(TIM_1MS_ERROR_DISP);			/// 汎用タイマリード		<LIB.3>
	///【内部通信異常ではない】
	if(sysinf.intcom_err == OFF)	
	{
		////【タイマリードが0以下】
		if(tim_read <= 0)
		{
			///// タイムアウトなら内部通信異常とする
			in_com_inf.control.ini_com = 0x00;
			sysinf.intcom_err = ON;
			///// 電力量パルス出力はリセットし、初期状態から再度パルス数算出、パルス出力を行う
			pulse_reset();				///// 電力量パルス出力リセット処理		<COM.PLS.5>
		}
	}
	///【内部通信異常】
	else		
	{
		////【タイマリードが0以上】
		if(tim_read > 0)
		{
			///// タイムアウトしていない(初期化が終了すると値がセット)場合は内部通信を正常とする
			sysinf.intcom_err = OFF;
		}
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 受信処理(MDUメイン)										
  ﾓｼﾞｭｰﾙ番号	: COM.MDU.2													
  機能 			: MDUメインの受信処理を行う									
  呼出し		: void rx_func_mdu(uchar ucrx_stat, uchar ucrx_data)		
  引数			: uchar	ucrx_stat(受信ステータス)							
  				: uchar	ucrx_data (受信データ)								
  戻り値		: なし														
  備考			: なし														
****************************************************************************/
//@[-80] 2014-10-10 変更(吉井) start
//@void int_uart3_rx(void)
void rx_func_mdu(uchar ucrx_stat, uchar ucrx_data)
//@[-80] 2014-10-10 変更(吉井) end
{
//@[-80] 2014-10-10 削除(吉井) start
//@	uchar		ucrx_data;			///ローカルデータ：受信データ格納用
//@	uchar		ucrx_stat;			///ローカルデータ：受信ステータス格納用
//@
//@	ucrx_stat = UCA3STATW;						/// 受信ステータス読み捨て
//@	ucrx_data = UCA3RXBUF;						/// 受信データ読み捨て
//@[-80] 2014-10-10 削除(吉井) end

	///【受信解析中は、バッファが壊れるので読み捨てする】
	if( in_com_inf.control.rx.req_end != OFF )
	{
//@[-80] 2014-10-10 削除(吉井) start
//@		//------------------------------------------
//@		// UART3表示用用受信処理呼出し		<1.4>	
//@		//------------------------------------------
//@		d_uart3_rx(ucrx_stat,ucrx_data);
//@[-80] 2014-10-10 削除(吉井) end
		////return
		return;
	}
	///【タイムアウト(10ms)の場合は最初から受信を行う】
	if ( com_tim.tim_1ms[TIM_1MS_INTER_COM_REV] <= TIME_UP )	
	{
		in_com_inf.control.rx.sts = RX_IDLE;	//// 受信ステータスをヘッダ待ち(アイドル)に設定
		in_com_inf.control.rx.cnt = 0;			//// 受信カウンタのリセット
	}
	com_tim.tim_1ms[TIM_1MS_INTER_COM_REV] = TIMEOUT_RX;	//// 受信間隔タイマ(10ms)の設定

	///【エラーサムフラグ(対象:UCFE/UCOE/UCPE/UCBRKの何れかがエラーならセットされる)正常状態を判定】
	if((ucrx_stat & UCRXERR) == OFF )
	{
		////【受信ステータスにて処理を振り分ける】
		switch ( in_com_inf.control.rx.sts )
		{
			/////【ヘッダ待ちの場合】
			case RX_IDLE:	
				////// ヘッダ受信処理を行う
				head_rcv(ucrx_data, &in_com_inf);			////// ヘッダ受信待ち処理		<COM.LIB.3>
				break;
			/////【フォーマット待ちの場合】
			case RX_FT:	
				////// フォーマット受信処理を行う
				format_rcv(ucrx_data, &in_com_inf);			////// フォーマット受信処理		<COM.LIB.4>
				break;
			/////【その他】
			default:		
				////// 電文フレームの解析を行う
				command_rcv(ucrx_data, &in_com_inf, &com_tim.tim_1ms[TIM_1MS_ETR_COM_99], &stop_tx_flag_mdu);
															////// 電文受信処理				<COM.LIB.5>
				break;
		}
		////【事故通報受信フラグがON】
		if (in_com_inf.control.emg_inf == ON )
		{
			////【バッファ切替えが0】
			if(in_com_inf.control.page == DATA_TBL_0)
			{
				emg_frame_rcv2(ucrx_data, &in_com_inf);		////// 事故通報フレーム受信処理２		<COM.LIB.8>
			}
		}
	}
	///【その他】
	else
	{
		in_com_inf.control.rx.sts = RX_IDLE;		//// 受信エラーの場合、再度ヘッダから受信する
		in_com_inf.control.rx.cnt = 0;
	}

//@[-80] 2014-10-10 削除(吉井) start
//@		///------------------------------------------
//@		// UART3表示用用受信処理呼出し		<1.4>	
//@		//------------------------------------------
//@		d_uart3_rx(ucrx_stat,ucrx_data);
//@[-80] 2014-10-10 削除(吉井) end

}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: イニシャル処理(MDUメイン)									
  ﾓｼﾞｭｰﾙ番号	: COM.MDU.2													
  機能 			: データのイニシャル処理を行う								
  呼出し		: void ini_in_com_mdu(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
****************************************************************************/
void ini_in_com_mdu(void)
{
	/// モジュール間共通データ初期化
//@[-80] 2014-10-09 追加(吉井) start
	memset(&in_com_sts_mdu, 0x00, sizeof(IN_COM_STS));		/// 内部通信ステータス
//@[-80] 2014-10-09 追加(吉井) end
	stop_tx_flag_mdu = OFF;									/// 送信停止フラグ
//@[-80] 2014-10-09 追加(吉井) start
	memset(fmtinfo, OFF, sizeof(uchar) * SLV_CMD_NUM);		/// フォーマット情報
//@[-80] 2014-10-09 追加(吉井) end

	set_time_sts = 0;										/// 現在時刻セット用ステータス
	set_time_test_sts = 0;									/// 時計IC試験用ステータス

//@[C102] 2015-05-15 追加(香川) start
	isVersionError = OFF;									/// バージョンエラー
//@[C102] 2015-05-15 追加(香川) end

	/// パルス初期化
	ini_in_com_pulse();

	/// 共通初期化
	ini_in_com_lib();

	/// UART3初期化
	uart3_ini();
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 設定要求リセット処理										
  ﾓｼﾞｭｰﾙ番号	: A.1														
  機能 			: 設定要求リセット処理を行う								
  呼出			: void	set_req_reset(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
****************************************************************************/
void	set_req_reset(void)
{
	///【MDU設定変更要求有無が要求あり】
	if(set_req.mdu_req == ON)
	{
		//// 設定要求(MDU設定変更要求データ(変更要求データ[1]))を0に設定
		set_req.mdu.set_chg[1] = 0;
		set_req.mdu.set_chg[2] = 0;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 警報データ設定処理										
  ﾓｼﾞｭｰﾙ番号	: A.2														
  機能 			: 警報データ設定処理を行う									
  呼出			: void	set_alrm_data(uchar offs)							
  引数			: データオフセット											
  戻り値		: なし														
  備考			: なし														
****************************************************************************/
void	set_alrm_data(
uchar offs						//データオフセット
)
{
	/// 警報情報データに受信データをコピーする
	LIB_rx_data_set(rep_alm_type_set_tbl, &in_com_inf.rx_buf[offs] );		/// 受信電文データセット <Z.5>
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: リプライヘッダ作成										
  ﾓｼﾞｭｰﾙ番号	: A.3														
  機能 			: ヘッダ作成処理を行う										
  呼出			: void	make_header(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
****************************************************************************/
void	make_header(void)
{
	in_com_inf.tx_buf[OFS_HEAD1]  = (uchar)COMU_HEAD;				/// STX 
	in_com_inf.tx_buf[OFS_HEAD2]  = (uchar)COMU_HEAD;				/// STX 
	in_com_inf.tx_buf[OFS_HEAD3]  = (uchar)COMU_HEAD;				/// STX 
	/// FTを設定する
	in_com_inf.tx_buf[OFS_FT]     = COMU_FT_NORMAL;					/// FT   注）FT異常でNAK電文作成時問題　　通常固定ででＯＫ
	/// SA,DAを設定する
	in_com_inf.tx_buf[OFS_SA]     = in_com_sts_mdu.da_adr;				/// SA(受信したSA→DA/DA→SAにて格納) 
	in_com_inf.tx_buf[OFS_DA]     = in_com_sts_mdu.sa_adr;				/// DA 
//@[-80] 2014-10-11 吉井(変更) start
//@	/// データ長設定
//@	in_com_inf.tx_buf[OFS_DLEN]   = req_send_data_tbl[in_com_sts_mdu.rep_no].len;	/// データ長設定
	/// フォーマットを判定する
	if( check_master_format_mdu() == OFF )
	{
		/// フォーマット(旧)時は、データ長(旧)を設定する
		in_com_inf.tx_buf[OFS_DLEN]   = req_send_data_tbl[in_com_sts_mdu.rep_no].len;
	}
	else
	{
		/// フォーマット(新)時は、データ長(新)を設定する
		in_com_inf.tx_buf[OFS_DLEN]   = req_send_data_tbl[in_com_sts_mdu.rep_no].len_new;
	}
//@[-80] 2014-10-11 吉井(変更) end

	/// コマンド設定
	in_com_inf.tx_buf[OFS_CMD]    = req_send_data_tbl[in_com_sts_mdu.rep_no].cmd;	/// コマンド設定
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
	uchar send_byte;
	uchar len;

	/// フォーマットを判定する
	if( check_master_format_mdu() == OFF )
	{
		/// フォーマット(旧)時は、データ長(旧)を設定する
		send_byte =	req_send_data_tbl[in_com_sts_mdu.rep_no].send_byte;
		len =		req_send_data_tbl[in_com_sts_mdu.rep_no].len;
	}
	else
	{
		/// フォーマット(新)時は、データ長(新)を設定する
		send_byte =	req_send_data_tbl[in_com_sts_mdu.rep_no].send_byte_new;
		len =		req_send_data_tbl[in_com_sts_mdu.rep_no].len_new;
	}

	/// フッタ部のデータ作成
	/// 内部通信情報(制御データ：送信バイト数)の設定
	in_com_inf.control.tx.bn = send_byte;

	/// チェックサム作成
	in_com_inf.tx_buf[in_com_inf.control.tx.bn - 2] =
	LIB_make_chksum( (uchar *)&in_com_inf.tx_buf[OFS_FT],( (OFS_DFRONT - OFS_FT) + len ) );	///	チェックサム作成 <LIB.6> 

	/// ETX格納 
	in_com_inf.tx_buf[in_com_inf.control.tx.bn-1] = (uchar)COMU_FOOTER;
}
//@[-80] 2014-10-11 吉井(追加) end

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 異常表示タイマ設定処理									
  ﾓｼﾞｭｰﾙ番号	: A.5														
  機能 			: 異常表示用タイマ設定処理を行う							
  呼出			: void	set_error_timer(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
****************************************************************************/
void	set_error_timer(void)
{
	///【初期通信状態が完了している場合のみタイマ設定を行う】
	if ((in_com_inf.control.ini_com & in_com_inf.control.ini_com_data) == in_com_inf.control.ini_com_data)
	{
		//// 異常表示用タイマの設定(1分)を行う
		LIB_com_tim_write_1ms(TIM_1MS_ERROR_DISP, COM_ERROR_TIME_VALUE);		//// 汎用タイマライト		<LIB.4>
	}
}

//@[-80] 2014-10-11 吉井(追加) start
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: データ作成処理(伝送情報)									
  ﾓｼﾞｭｰﾙ番号	: A.6														
  機能 			: 伝送情報を作成する										
  呼出			: void	make_data_cominfo(void)								
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
****************************************************************************/
void	make_data_cominfo(void)
{
	uchar	address;
	uchar	ret;

	/// 伝送種別判定
	switch(sysinf.com_type)
	{
		////【B/NET】
		case SYS_BNET:
			ret = get_bnet_address(&address);			/////	B/NETアドレス取得
			break;
		////【CC-Link】
		case SYS_CCLINK:
			ret = get_cclink_address(&address);			/////	CC-Linkアドレス取得
			break;
//@ [K020] 2018-04-23 追加 (吉川）start
		////【Modbus】
		case SYS_MODBUS:
			ret = get_modbus_address(&address);			/////	Modbusアドレス取得
			break;
//@ [K020] 2018-04-23 追加 (吉川）end
//@ [F010] 2016-12-13 吉井(追加) start
		////【Pulse】
		case SYS_WHPLS:
			address = 0;
			ret = ON;
			break;
//@ [F010] 2016-12-13 吉井(追加) end
		////【伝送なし】
		case SYS_NON:
//@ [K020] 2018-04-23 削除 (吉川）start
//@		////【Modbus】
//@		case SYS_MODBUS:
//@ [K020] 2018-04-23 削除 (吉川）end
		////【その他】
		default:
			address = 0;
			ret = OFF;
			break;
	}

	/// 伝送情報作成
	if( ret == ON )
	{
		//// 有効アドレス時は、伝送種別・アドレスを格納する。
		//// →伝送種別なし時は、表示側で「---」表記となる。
		in_com_inf.tx_buf[OFS_DFRONT + 6] = sysinf.com_type;////// 伝送種別
		in_com_inf.tx_buf[OFS_DFRONT + 7] = address;		////// 伝送アドレス
	}
	else
	{
		//// 無効アドレス時は、伝送種別＝なし・アドレス＝0とする。
		//// →伝送種別なし時は、表示側で「---」表記とさせるため。
		in_com_inf.tx_buf[OFS_DFRONT + 6] = 0;				////// 伝送種別
		in_com_inf.tx_buf[OFS_DFRONT + 7] = 0;				////// 伝送アドレス
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: フォーマット更新処理										
  ﾓｼﾞｭｰﾙ番号	: COM.MDU.1.2.2.1.2.1										
  機能 			: 通信シーケンス状態を参照し、フォーマット情報の更新を行う	
  呼出			: void	update_format_info(uchar cmdpos,uchar info)			
  引数			: uchar cmdpos：コマンド番号								
  				: uchar info：フォーマット情報(ON:新、OFF:旧)				
  戻り値		: なし														
  備考			: なし														
****************************************************************************/
void	update_format_info(
uchar cmdpos,							//コマンド番号
uchar info								//フォーマット情報(ON:新、OFF:旧)
)
{
	///通信状態がイニシャル交信の場合は、フォーマット情報を更新する
	if ((in_com_inf.control.ini_com & in_com_inf.control.ini_com_data) != in_com_inf.control.ini_com_data)
	{
		////対応コマンドのフォーマット情報を更新
		fmtinfo[cmdpos] = info;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: フォーマット判定処理(MDUメイン)							
  ﾓｼﾞｭｰﾙ番号	: COM.MDU.4													
  機能 			: フォーマット情報を参照し、フォーマット判定を行う			
  呼出			: uchar	check_master_format_mdu(void)						
  引数			: なし														
  戻り値		: OFF(旧フォーマット)、ON(新フォーマット)					
  備考			: なし														
****************************************************************************/
uchar	check_master_format_mdu(void)
{
//@	///初期通信状態が完了している場合のみ、新旧判定を行う
//@	if ((in_com_inf.control.ini_com & in_com_inf.control.ini_com_data) == in_com_inf.control.ini_com_data)
//@	{
		////計測データ(MDU現在値)通報(41h)と計測データ(MDU最大値)通報(42h)が新フォーマットの場合
		if( (fmtinfo[SLV_CMD_MONI_MDU_VAL] == ON) && (fmtinfo[SLV_CMD_MONI_MDU_MAX] == ON) )
		{
			/////戻り値←ON
			return ON;
		}
//@	}

	///上記以外
	///戻り値←OFF
	return OFF;
}
//@[-80] 2014-10-11 吉井(追加) end

