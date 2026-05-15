/********************************************************************/
/*																	*/
/*	機種名		：電子式遮断器用MDU「計測表示ユニット」部			*/
/*																	*/
/*	ファイル名	：in_com_lib.c										*/
/*	処理名		：内部通信プログラム(共通)							*/
/*																	*/
/*	作成日		：2014-10-07  吉井									*/
/*																	*/
/*	改定[-]		：xxxx-xx-xx  			 							*/
/*																	*/
/*																	*/
/********************************************************************/
/********************************************************************/
/*	＜変更履歴＞													*/
/*																	*/
/*																	*/
/********************************************************************/

/********************************************************************/
/*                  インクルードファイル部                          */
/********************************************************************/
#define		__INCOM_MAIN__
#include	"in_com.h"

/********************************************************************
*      				外部関数宣言部                                  *
********************************************************************/
/********************************************************************
*                  内部関数宣言部  （プロトタイプ宣言）             *
********************************************************************/
/********************************************************************
*					プログラム間共通データ外部参照宣言部			*
********************************************************************/
/********************************************************************
*					モジュール間共通データ							*
********************************************************************/
/********************************************************************
*					テーブル宣言部									*
********************************************************************/

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 符号付6バイトllong変換									
   ﾓｼﾞｭｰﾙ番号	: COM.LIB.1													
   機能 		: 	符号付6バイトデータをllong型に変換する					
   呼出し		: 	void	chg_6byte2llong(llong *data_adr)				
   引数			: 	変換/格納データ											
   戻り値		: 	なし													
   備考			: なし														
 ****************************************************************************/
void	chg_6byte2llong(
llong *data_adr				//変換/格納データ
)
{
	llong 	chg_data;		///ローカルデータ：変換結果

	/// 上位2バイトの不要データをマスクしておく
	chg_data = *data_adr;
	chg_data &= INCOM_2BYTE_DATA_MASK;
	///【６バイトデータをllong型のワークに格納する。】
	if(chg_data > INCOM_6BYTE_SIGN_CHK)
	{
		////	値を負に補正する
		chg_data = (llong)((ullong)chg_data | INCOM_6BYTE_SIGN_MASK);
	}
	*data_adr = chg_data;
}

/****************************************************************************
   ﾓｼﾞｭｰﾙ名		: 8バイト6バイト変換										
   ﾓｼﾞｭｰﾙ番号	: COM.LIB.2													
   機能 		: 	8バイトデータを6バイトデータに変換する					
   呼出し		: 	void	chg_8byte6byte(llong *data_adr,uchar *set_adr)	
   引数			: 	変換元データ											
  					変換先データ											
   戻り値		: 	なし													
   備考			: なし														
 ****************************************************************************/
void	chg_8byte6byte(
llong *data_adr,					//変換元データ
uchar *set_adr						//変換先データ
)
{
	typedef union {					///ユニオン
		llong	data;				/// 参照データ
		uchar	byte[8];			/// 1ﾊﾞｲﾄﾃﾞｰﾀ
	} CHANG_DATA;

	uchar	loop_cnt;				///ローカルデータ：ループカウント
	CHANG_DATA	data_p;
	
	data_p.data = *data_adr;
	///Loop 1 start
	for ( loop_cnt = 0; loop_cnt < 6; loop_cnt++ )
	{
		*set_adr = data_p.byte[loop_cnt];
		set_adr++;
	///Loop 1 end
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: ヘッダ受信待ち処理										
  ﾓｼﾞｭｰﾙ番号	: COM.LIB.3													
  機能 			: ヘッダ受信待ち処理を行う									
  呼出し		: void head_rcv(uchar ucrx_buf,IN_COM_INF* p_inf)			
  引数			: 受信データ												
  				: 内部通信ポインタ											
  戻り値		: なし														
  備考			: なし														
****************************************************************************/
void head_rcv(
uchar		ucrx_buf,			//受信データ
IN_COM_INF*	p_inf				//内部通信情報ポインタ
)
{
	///【受信データがヘッダの場合】
	if ( ucrx_buf == COMU_HEAD )
	{
		////【最初のSTXを受信した場合】
		if ( p_inf->control.rx.cnt == 0 )
		{
			/////【受信フレーム解析ステータスが2 かつ 事故通報受信フラグ がOFF】
			if ( (p_inf->control.rx_ana_sts == RX_ANA_ALM)
			  && (p_inf->control.emg_inf == OFF) )
			{
				//////return
				return;			////// 事故情報通報フレーム解析中 かつ 事故情報通報受信中でない場合は破棄
			}
		}
		p_inf->control.rx.cnt ++;		//// 受信カウンタの更新
		
		////【ヘッダ受信完了チェック(3バイト受信)】
		if ( p_inf->control.rx.cnt >= HEAD_LOOP_NO )
		{
			///// 3バイト受信完了
			p_inf->control.rx.sts = RX_FT;		///// 受信状態を遷移する(フォーマット受信処理)
			p_inf->control.sum_c = 0;			///// チェックサムリセット
		}
	}
	///【その他】
	else
	{
		p_inf->control.rx.sts = RX_IDLE;		//// ヘッダ(CCｈ)以外の受信の場合、再度ヘッダから受信する
		p_inf->control.rx.cnt = 0;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: フォーマット受信処理										
  ﾓｼﾞｭｰﾙ番号	: COM.LIB.4													
  機能 			: フォーマット受信待ち処理を行う							
  呼出し		: void format_rcv(uchar ucrx_buf,IN_COM_INF* p_inf)			
  引数			: 受信データ												
  				: 内部通信ポインタ											
  戻り値		: なし														
  備考			: なし														
****************************************************************************/
void format_rcv(
uchar		ucrx_buf,			//受信データ
IN_COM_INF*	p_inf				//内部通信情報ポインタ
)
{
	p_inf->rx_buf[p_inf->control.rx.cnt] = ucrx_buf;	/// 受信データを受信バッファへ格納する
	p_inf->control.rx.cnt ++;							/// 受信カウンタの更新

	///【通常フォーマット】
	if ( ucrx_buf == COMU_FT_NORMAL )
	{
		//// 通常フォーマットの場合
		p_inf->control.format = COMU_FT_NORMAL;
		p_inf->control.rx.sts = RX_DLEN;
		//// チェックサムの更新
		p_inf->control.sum_c += ucrx_buf;
	}
	///【特殊フォーマット】
	else if ( ucrx_buf == COMU_FT_SPECIAL )
	{
		////【特殊フォーマットの場合】
		if ( p_inf->control.emg_inf == ON )
		{
			p_inf->control.rx.sts = RX_CMND;			///// 事故通報がある場合はステータスをコマンド待ちとする
		}
		////【その他】
		else
		{
			p_inf->control.rx.sts = RX_DLEN;			///// 事故通報がない場合はステータスをデータ長待ちとする
			p_inf->control.format = COMU_FT_SPECIAL;
			p_inf->control.spec_cnt = 0;				///// 特殊フォーマットカウントリセット
			p_inf->control.sum_c += ucrx_buf;			///// チェックサムの更新
		}
	}
	///【その他】
	else
	{
		p_inf->control.rx.sts = RX_IDLE;				//// 規定フォーマット以外、再度ヘッダから受信する
		p_inf->control.rx.cnt = 0;
	}
}
/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 電文受信処理												
  ﾓｼﾞｭｰﾙ番号	: COM.LIB.5													
  機能 			: 電文の受信処理を行う										
  呼出し		: void command_rcv(uchar ucrx_buf,IN_COM_INF* p_inf,ushort* p_tim,uchar* p_flg)
  引数			: 受信データ												
  				: 内部通信ポインタ											
  				: タイマポインタ											
  				: 停止フラグポインタ										
  戻り値		: なし														
  備考			: なし														
****************************************************************************/
void command_rcv(
uchar		ucrx_buf,			//受信データ
IN_COM_INF*	p_inf,				//内部通信情報ポインタ
ushort*		p_tim,				//タイマポインタ
uchar*		p_flg				//停止フラグポインタ
)
{
	///【事故通報がある場合】
	if (p_inf->control.emg_inf == ON )
	{
		emg_frame_rcv(ucrx_buf, p_inf);									//// 事故通報フレーム受信処理
	}
	///【事故情報がない場合】
	else
	{
		////【特殊フォーマットの場合】
		if ( p_inf->control.format == COMU_FT_SPECIAL )
		{
			/////特殊フォーマットカウンタの更新
			p_inf->control.spec_cnt ++;
			/////【特殊フォーマットカウンタが奇数】
			if ( (p_inf->control.spec_cnt % 2) != OFF )
			{
				////// SP受信の場合
				//////【受信データが99h(事故情報通報コマンド)の場合】
				if ( ucrx_buf == COMU_EMG_COMM )
				{
					/////// 事故発生処理を行う
					p_inf->control.emg_inf = ON;						/////// 内部通信情報(制御データ：事故通報受信フラグ)セット
					p_inf->control.sum_c = 0;							/////// 内部通信情報(制御データ：SUMチェック)クリア
					p_inf->control.page = DATA_TBL_0;					/////// 内部通信情報(制御データ：バッファ切替)0に設定
																		/////// 内部通信情報(制御データ/受信格納状態[0]):設定なし
					p_inf->control.keep_rx[p_inf->control.page] = NO;
																		/////// 事故情報通知コマンドを受信バッファに格納
					p_inf->rx_trip_buf[p_inf->control.page][COM_EMG_COMM_OFF] = COMU_EMG_COMM;
					p_inf->control.rx.cnt = COM_EMG_DATA_OFF;			/////// 受信カウンタを５に設定
					*p_tim = TIMEOUT_EMG;								/////// タイマ(50ms)の設定
					p_inf->control.rx.sts = RX_DATA;					/////// 受信ステータスをデータ受信待ちに設定
					p_inf->control.rx_num = 0;							/////// 受信回数のリセット
					*p_flg = ON;										/////// 送信停止を行う
					p_inf->control.rx.req_end = OFF;					/////// 内部通信情報(制御データ：受信完了要求)をなしに設定
					p_inf->frm_rx_info.rx_status2 = RX_IDLE;								/////// 受信ステータス２
					p_inf->frm_rx_info.rx_cnt2 = 0x00;										/////// 受信カウンタ２
				}
				//////【受信データが0以外の場合】
				else if ( ucrx_buf != 0x00)
				{
					p_inf->control.rx.sts = RX_IDLE;					/////// 00h,99hのいずれでもない場合、ヘッダ待ちとする
					p_inf->control.rx.cnt = 0;
				}
				return;
			}
		}
		//// データ受信処理を行う
		data_rcv(ucrx_buf,p_inf);	    								//// データ受信処理		<COM.LIB.6>
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: データ受信処理											
  ﾓｼﾞｭｰﾙ番号	: COM.LIB.6													
  機能 			: データ受信処理を行う										
  呼出し		: void data_rcv(uchar ucrx_buf,IN_COM_INF* p_inf)			
  引数			: 受信データ												
  				: 内部通信ポインタ											
  戻り値		: なし														
  備考			: なし														
****************************************************************************/
void data_rcv(
uchar		ucrx_buf,			//受信データ
IN_COM_INF*	p_inf				//内部通信情報ポインタ
)
{
	///【電文解析中はヘッダ受信待ちとする】
	if (p_inf->control.rx_ana_sts != RX_ANA_IDLE)
	{
		p_inf->control.rx.sts = RX_IDLE;					//// フレーム解析中の場合、破棄する
		p_inf->control.rx.cnt = 0;
		////return
		return;
	}
	p_inf->rx_buf[p_inf->control.rx.cnt] = ucrx_buf;		/// 受信データを受信バッファに格納する
	p_inf->control.rx.cnt++;								/// 受信カウンタの更新

	///【受信ステータスの処理を行う】
	switch ( p_inf->control.rx.sts )
	{
		////【データ長受信待ち】
		case RX_DLEN:		
			/////【ステータスが7】
			if ( p_inf->control.rx.cnt == (OFS_DLEN + 1) )
			{
				//////【特殊フォーマットの場合はデータ長を1/2に設定する】
				if ( p_inf->control.format == COMU_FT_SPECIAL )
				{
					p_inf->control.rx.bn = (p_inf->rx_buf[OFS_DLEN]) / 2;	/////// 特殊フォーマットの場合のデータ長
				}
				//////【その他】
				else
				{
					p_inf->control.rx.bn = p_inf->rx_buf[OFS_DLEN];			/////// 通常フォーマットのデータ長
				}
				////// データ長異常によるバッファオーバーフローを防ぐ
				//////【(電文長が受信バッファより大きい場合は、破棄)】
				if( p_inf->control.rx.bn > ((uchar)sizeof(p_inf->rx_buf) - OFS_DFRONT - 2) )
				{
					p_inf->control.rx.sts = RX_IDLE;						/////// バッファオバーフロー時は、再度ヘッダから受信する
					p_inf->control.rx.cnt = 0;
				}
				//////【その他】
				else
				{
					p_inf->control.sum_c += ucrx_buf;						/////// チェックサムの更新
					p_inf->control.rx.sts = RX_CMND;						/////// 受信ステータスをコマンド待ちに設定
				}
			}
			/////【その他】
			else
			{
				p_inf->control.sum_c += ucrx_buf;		////// チェックサムの更新
			}
			break;
		////【コマンド受信待ち】
		case RX_CMND:		
			p_inf->control.sum_c += ucrx_buf;			///// チェックサムの更新
			/////【電文長がない場合はチェックサム待ちへ遷移】
			if ( p_inf->control.rx.bn == 0 )
			{
				p_inf->control.rx.sts = RX_CSUM;
			}
			/////【電文長がある場合はデータ受信待ちへ遷移】
			else
			{
				p_inf->control.rx.sts = RX_DATA;
			}
			break;
		////【データ受信待ち】
		case RX_DATA:		
			p_inf->control.sum_c += ucrx_buf;			///// チェックサムの更新
			/////【受信データ長分のデータ取得を行う】
			if ( p_inf->control.rx.cnt == (p_inf->control.rx.bn + OFS_DFRONT))
			{
				///// 受信ステータスをチェックサム待ちに設定
				p_inf->control.rx.sts = RX_CSUM;
			}
			break;
		////【チェックサム待ち】
		case RX_CSUM:		
			p_inf->control.sum_c += ucrx_buf;			///// チェックサムの更新
			p_inf->control.rx.sts = RX_FOOTER;			///// 受信ステータスをフッタ待ちに設定
			break;
		////【フッタ受信待ち】
		case RX_FOOTER:		
			p_inf->control.rx.sts = RX_IDLE;			///// 受信ステータスをヘッダ待ちに遷移(初期化)
			p_inf->control.rx.cnt = 0;
			/////【受信データが3(フッタ値)】
			if( ucrx_buf == COMU_FOOTER )
			{
				//////【チェックサムが正常な場合】
				if ( p_inf->control.sum_c == 0 )
				{
					p_inf->control.rx.req_end = ON;				/////// 内部通信情報(制御データ：受信完了要求)を設定
					p_inf->control.rx_ana_sts = RX_ANA_NML;		/////// 通常リプライフレーム解析中にする
				}
			}
			break;
		////【その他】
		default:
			break;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 事故通報フレーム受信処理									
  ﾓｼﾞｭｰﾙ番号	: COM.LIB.7													
  機能 			: 事故情報の受信処理を行う									
  呼出し		: void emg_frame_rcv(uchar ucrx_buf,IN_COM_INF* p_inf)		
  引数			: 受信データ												
  				: 内部通信ポインタ											
  戻り値		: なし														
  備考			: なし														
****************************************************************************/
void emg_frame_rcv(
uchar		ucrx_buf,			//受信データ
IN_COM_INF*	p_inf				//内部通信情報ポインタ
)
{
	/// 受信データを受信バッファに格納する
	p_inf->rx_trip_buf[p_inf->control.page][p_inf->control.rx.cnt] = ucrx_buf;
	/// 受信カウンタの更新
	p_inf->control.rx.cnt ++;
	
	///【受信ステータスにより処理を判別する】
	switch ( p_inf->control.rx.sts )
	{
		////【コマンド待ち】
		case	RX_CMND:		
			/////【コマンド受信で受信データ待ちへ状態遷移する】
			if ( ucrx_buf == COMU_EMG_COMM )
			{
				////// 受信データが99h(事故情報通報コマンド)の場合、受信データ待ちへ状態遷移する
				p_inf->control.rx.sts = RX_DATA;
			}
			/////【その他】
			else
			{
				////// 受信データが99h(事故情報通報コマンド)でない場合、ヘッダ待ちとする
				p_inf->control.rx.sts = RX_IDLE;
				p_inf->control.rx.cnt = 0;
			}
			break;
		////【受信データ待ち】
		case	RX_DATA:		
			p_inf->control.sum_c += ucrx_buf;		///// チェックサムの更新
			/////【データ３バイト受信でチェックサムへ遷移する】
			if ( p_inf->control.rx.cnt == COM_EMG_CSUM_OFF)
			{
				p_inf->control.rx.sts = RX_CSUM;
			}
			break;
		////【チェックサム待ち】
		case	RX_CSUM:		
			p_inf->control.sum_c += ucrx_buf;				///// チェックサムの更新
			p_inf->control.rx.sts = RX_FOOTER;				///// フッタ待ちへ状態遷移する
			break;
		////【フッタ待ち】
		case	RX_FOOTER:		
			/////【フッタコード受信の場合】
			if ( ucrx_buf == COMU_FOOTER )
			{
				//////【チェックサム正常の場合】
				if ( p_inf->control.sum_c == 0 )
				{
					/////// 内部通信情報(制御データ：受信格納状態)を設定有りにする
					p_inf->control.keep_rx[p_inf->control.page] = YES;
					p_inf->control.rx.sts = RX_IDLE;		/////// 受信ステータスをアイドルに設定
					p_inf->control.rx.cnt = 0;				/////// 受信カウンタをクリア
					p_inf->control.rx_num ++;				/////// 受信回数の更新
					///////【受信回数が2回以上】
					if ( p_inf->control.rx_num >= 2 )
					{
						p_inf->control.rx.req_end = ON;		//////// 受信回数が2回目の場合
					}
					///////【その他】
					else
					{
						p_inf->control.page = DATA_TBL_1;	//////// 受信回数が1回目の場合
					}
					///////return
					return;
				}
			}
			p_inf->control.rx.sts = RX_IDLE;				///// 受信ステータスをヘッダ待ちに遷移(初期化)
			p_inf->control.rx.cnt = 0;
			break;
		////【その他】
		default:
			break;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: 事故通報フレーム受信処理２								
  ﾓｼﾞｭｰﾙ番号	: COM.LIB.8													
  機能 			: ２個目の受信フレームを格納する							
  呼出し		: void emg_frame_rcv2(uchar ucrx_buf,IN_COM_INF* p_inf)		
  引数			: 受信データ												
  				: 内部通信ポインタ											
  戻り値		: なし														
  備考			: なし														
****************************************************************************/
void emg_frame_rcv2(
uchar		ucrx_buf,			//受信データ
IN_COM_INF*	p_inf				//内部通信情報ポインタ
)
{
	p_inf->rx_trip_buf[1][p_inf->frm_rx_info.rx_cnt2] = ucrx_buf;
	p_inf->frm_rx_info.rx_cnt2 ++;
	///【受信ステータス2】
	switch(p_inf->frm_rx_info.rx_status2)
	{
		////【ヘッダ待ち(ｱｲﾄﾞﾙ)】
		case RX_IDLE:
			/////【受信データがヘッダの場合】
			if ( ucrx_buf == COMU_HEAD )
			{
				//////【ヘッダ受信完了チェック(3バイト受信)】
				if ( p_inf->frm_rx_info.rx_cnt2 >= HEAD_LOOP_NO )
				{
					////// 3バイト受信完了
					p_inf->frm_rx_info.rx_status2 = RX_FT;		/////// 受信状態を遷移する(フォーマット受信処理)
				}
			}
			/////【その他】
			else
			{
				p_inf->frm_rx_info.rx_cnt2 = 0;
			}
			break;
		////【フォーマット受信待ち】
		case RX_FT:
			/////【受信データが特殊フォーマット】
			if( ucrx_buf == COMU_FT_SPECIAL )
			{
				p_inf->frm_rx_info.rx_status2 = RX_CMND;		////// 受信状態を遷移する(フォーマット受信処理)
				p_inf->frm_rx_info.sum_c2 = 0;					////// チェックサムリセット
			}
			/////【その他】
			else
			{
				p_inf->frm_rx_info.rx_status2 = RX_IDLE;
				p_inf->frm_rx_info.rx_cnt2 = 0;
			}
			break;
		////【コマンド受信待ち】
		case RX_CMND:		
			/////【コマンド受信で受信データ待ちへ状態遷移する】
			if ( ucrx_buf == COMU_EMG_COMM )
			{
				p_inf->frm_rx_info.rx_status2 = RX_DATA;		////// 受信データが99h(事故情報通報コマンド)の場合、受信データ待ちへ状態遷移する 
			}
			/////【その他】
			else
			{
				p_inf->frm_rx_info.rx_status2 = RX_IDLE;		////// 受信データが99h(事故情報通報コマンド)でない場合、ヘッダ待ちとする 
				p_inf->frm_rx_info.rx_cnt2 = 0;
			}
			break;
		////【受信データ待ち】
		case RX_DATA:		
			p_inf->frm_rx_info.sum_c2 += ucrx_buf;			    ///// チェックサムの更新
			/////【データ３バイト受信でチェックサムへ遷移する】
			if ( p_inf->frm_rx_info.rx_cnt2 == COM_EMG_CSUM_OFF)
			{
				p_inf->frm_rx_info.rx_status2 = RX_CSUM;
			}
			break;
		////【チェックサム待ち】
		case RX_CSUM:	
			p_inf->frm_rx_info.sum_c2 += ucrx_buf;				///// チェックサムの更新
			p_inf->frm_rx_info.rx_status2 = RX_FOOTER;			///// フッタ待ちへ状態遷移する
			break;
		////【フッタ待ち】
		case RX_FOOTER:		
			/////【フッタコード受信の場合】
			if ( ucrx_buf == COMU_FOOTER )
			{
				//////【チェックサム正常の場合】
				if ( p_inf->frm_rx_info.sum_c2 == 0 )
				{
					p_inf->control.keep_rx[1] = YES;	/////// 内部通信情報(制御データ：受信格納状態)を設定有りにする
					p_inf->control.rx.req_end = ON;
				}
			}
			p_inf->frm_rx_info.rx_status2 = RX_IDLE;				///// 受信ステータスをアイドルに設定
			p_inf->frm_rx_info.rx_cnt2 = 0;						///// 受信カウンタをクリア
			p_inf->control.rx.sts = RX_IDLE;	///// 受信ステータスをヘッダ待ちに遷移(初期化)
			p_inf->control.rx.cnt = 0;
			break;
		////【その他】
		default:
			break;
	}
}

/****************************************************************************
  ﾓｼﾞｭｰﾙ名		: イニシャル処理(共通)										
  ﾓｼﾞｭｰﾙ番号	: COM.LIB.9													
  機能 			: データのイニシャル処理を行う								
  呼出し		: void ini_in_com_lib(void)									
  引数			: なし														
  戻り値		: なし														
  備考			: なし														
****************************************************************************/
void ini_in_com_lib(void)
{
	// モジュール間共通データ初期化
}
