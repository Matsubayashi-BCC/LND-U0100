/********************************************************************
																	
	機種名		：電子式遮断器用MDU「計測表示ユニット」部			
																	
	ファイル名	：lib_com.c											
	処理名		：共通ライブラリ									
																	
	作成日		：2013-12-13  石坂									
																	
	改定[-]		：2014-09-30  吉井		 							
																	
********************************************************************/

/********************************************************************/
/*	＜変更履歴＞													*/
/*	[-]：シス仕(LND-B1016、LND-B1016-A)対応							*/
/*	[-50] 流用元からの変更(共通)									*/
/*																	*/
/********************************************************************/

/********************************************************************
					インクルードファイル部							
********************************************************************/
#include	"../extern.h"

#define	TRD_POS_ERR			((ushort)(0xFFFF))			// 汎用タイマオフセット値範囲外時の戻り値 

/********************************************************************
					マクロ宣言部	(マジックナンバ)				
********************************************************************/
enum {												// データアドレスポインタオフセット
	ENUM_DATAOFFADR_0 = 0,							// 0 
	ENUM_DATAOFFADR_1,								// 1 
	ENUM_DATAOFFADR_2,								// 2 
	ENUM_DATAOFFADR_3,								// 3 
	ENUM_DATAOFFADR_4,								// 4 
	ENUM_DATAOFFADR_5,								// 5 
	ENUM_DATAOFFADR_6,								// 6 
	ENUM_DATAOFFADR_7,								// 7 
	ENUM_DATAOFFADR_8								// 8 
};

enum {												// データサイズ 
	ENUM_DATASIZE_0 = 0,							// 0 
	ENUM_DATASIZE_1,								// 1 
	ENUM_DATASIZE_2,								// 2 
	ENUM_DATASIZE_3,								// 3 
	ENUM_DATASIZE_4,								// 4 
	ENUM_DATASIZE_5,								// 5 
	ENUM_DATASIZE_6,								// 6 
	ENUM_DATASIZE_7,								// 7 
	ENUM_DATASIZE_8									// 8 
};

//	バックライト関係
#define	WHITE_P1MSK				(0x07)				// 白色バックライト調整用ポート出力(P1.0/P1.1/P1.2)
#define	RED_P8MSK				(0x03)				// 赤色バックライト調整用ポート出力2(P8.0/P8.1)
#define	RED_P4MSK				(0x08)				// 赤色バックライト調整用ポート出力1(P4.3)

/********************************************************************
					外部関数宣言部									
********************************************************************/

/********************************************************************
					内部関数宣言部									
********************************************************************/

/********************************************************************
					プログラム間共通データ							
********************************************************************/

/********************************************************************
					モジュール間共通データ							
********************************************************************/
//@ [-50] 2014-09-30 削除(吉井) start
//@__no_init	static uchar	sw_status;                               // スイッチ状態
//@__no_init	static uchar	sw_last_status;                          // スイッチ入力前回状態
//@ [-50] 2014-09-30 削除(吉井) end

/********************************************************************
					テーブル宣言部									
********************************************************************/
//	白色バックライト設定値(P1.2/P1.1/P1.0)
static const uchar bl_w_tbl[8][3] =
{
	{	0x00,	0x00,	0x00	},		// OFF
	{	0x00,	0x00,	0x01	},		// レベル１
	{	0x00,	0x02,	0x00	},		// レベル２
	{	0x00,	0x02,	0x01	},		// レベル３
	{	0x04,	0x00,	0x00	},		// レベル４
	{	0x04,	0x00,	0x01	},		// レベル５
	{	0x04,	0x02,	0x00	},		// レベル６
	{	0x04,	0x02,	0x01	}		// レベル７
};

//	赤色バックライト設定値(P4.3//P8.1/P8.0)
static const uchar bl_r_tbl[8][3] =
{
	{	0x00,	0x00,	0x00	},		// OFF
	{	0x00,	0x00,	0x01	},		// レベル１
	{	0x00,	0x02,	0x00	},		// レベル２
	{	0x00,	0x02,	0x01	},		// レベル３
	{	0x08,	0x00,	0x00	},		// レベル４
	{	0x08,	0x00,	0x01	},		// レベル５
	{	0x08,	0x02,	0x00	},		// レベル６
//@ [-50] 2014-09-30 追加(吉井) start
	{	0x08,	0x02,	0x01	},		// レベル７
//@ [-50] 2014-09-30 追加(吉井) end
};	

/****************************************************************************
 ﾓｼﾞｭｰﾙ名		: 共通ライブラリ初期化										
 ﾓｼﾞｭｰﾙ番号		: Z.1														
 機能 			: 共通ライブラリの初期化を行う								
 呼出			: void ini_lib_com(void)									
 引数			: なし														
 戻り値			: なし														
 備考			: なし														
****************************************************************************/
void	ini_lib_com(void)
{
	/// モジュール間共通データ初期化
//@ [-50] 2014-09-30 変更(吉井) start
//@	sw_status = 0;						/// スイッチ状態
//@	sw_last_status = 0;					/// スイッチ入力前回状態
	LIB_ini_switch();
//@ [-50] 2014-09-30 変更(吉井) end
}

/********************************************************************************
 ﾓｼﾞｭｰﾙ名		: ポート読込み													
 ﾓｼﾞｭｰﾙ番号		: Z.2															
 機能 			: 引数で指定されたアドレスのポートの2度読み一致(10μｓ間隔)を行いポートの状態を返す
 呼出し			: uchar LIB_port_read(uchar *port)								
 引数		    : 入力ポートのポインタ											
 戻り値			: ポート入力状態												
 備考			: なし															
********************************************************************************/
uchar LIB_port_read(
uchar *port				//入力ポートのポインタ
)
{
	uchar	data[3];			///ローカルデータ:入力ポートのポインタを入れる配列
	uchar	wk1, wk2, wk3;		///ローカルデータ:ビット演算用変数

	/// ポートの状態を３度読みする
	data[0] = *port;
//@ [-50] 2014-09-30 変更(吉井) start
//@	LIB_wait_10us();
	SWTIMER_x10US(1);
//@ [-50] 2014-09-30 変更(吉井) end
	data[1] = *port;
//@ [-50] 2014-09-30 変更(吉井) start
//@	LIB_wait_10us();
	SWTIMER_x10US(1);
//@ [-50] 2014-09-30 変更(吉井) end
	data[2] = *port;

	/// ポートの状態を多数決する
	wk1 = data[0] & data[1];
	wk2 = data[0] & data[2];
	wk3 = data[1] & data[2];

	/// ポート状態の多数決結果
	/// return(wk1 | wk2 | wk3))
	return(wk1 | wk2 | wk3);
}

//@ [-50] 2014-09-30 削除(吉井) start
//@/****************************************************************************
//@ ﾓｼﾞｭｰﾙ名		: 10us待ち													
//@ ﾓｼﾞｭｰﾙ番号		: Z.3														
//@ 機能 			: 10us待ちを行う											
//@ 呼出			: void LIB_wait_10us(void)									
//@ 引数			: なし														
//@ 戻り値			: なし														
//@ 備考			: なし														
//@****************************************************************************/
//@void LIB_wait_10us(void)
//@{
//@	uchar	loop_cnt;
//@	///	Loop 1 start
//@	for ( loop_cnt = 0;loop_cnt < WAIT_10US; loop_cnt++ )
//@	{
//@		LIB_wait_1us();
//@	/// Loop 1 end
//@	}
//@}
//@/********************************************************************************
//@ ﾓｼﾞｭｰﾙ名		: 1us待ち														
//@ ﾓｼﾞｭｰﾙ番号		: Z.4															
//@ 機能 			: 1usウェイトを行う												
//@ 呼出し			: void LIB_wait_1us(void)										
//@ 引数			: なし															
//@ 戻り値			: なし															
//@ 備考			: なし															
//@********************************************************************************/
//@void LIB_wait_1us(void)
//@{
//@	asm("nop");
//@	asm("nop");
//@	asm("nop");
//@	asm("nop");
//@	asm("nop");
//@	asm("nop");
//@	asm("nop");
//@	asm("nop");
//@	asm("nop");
//@	asm("nop");
//@	asm("nop");
//@	asm("nop");
//@	asm("nop");
//@	asm("nop");
//@	asm("nop");
//@	asm("nop");
//@	asm("nop");
//@	asm("nop");
//@	asm("nop");
//@	asm("nop");
//@	asm("nop");
//@	asm("nop");
//@	asm("nop");
//@	asm("nop");
//@}
//@ [-50] 2014-09-30 削除(吉井) end

/********************************************************************************
 ﾓｼﾞｭｰﾙ名		: 汎用タイマリード(1ms毎)										
 ﾓｼﾞｭｰﾙ番号		: Z.5															
 機能 			: 引数で指定された汎用タイマ(1ms毎)をリードする					
 呼出			: ushort LIB_com_tim_read_1ms(uchar pos)						
 引数			: uchar pos	 汎用タイマ(1ms毎)オフセット						
 戻り値			: 汎用タイマ値													
 備考			: 次期電子式遮断器用MDUデータ管理マイコンから流用の為変更なし	
********************************************************************************/
ushort LIB_com_tim_read_1ms(
uchar pos						//汎用タイマ(1ms毎)オフセット
)
{
	istate_t	interrupt_flag;				///ローカルデータ： 割込み状態フラグ
	ushort		t_ret;						///ローカルデータ： 汎用タイマ値
	
	/// 【汎用タイマオフセットが最大設定値の時以下の処理を行う】
	if(pos < TOTAL_TIM_1MS)								/// 汎用タイマオフセット値が指定範囲内の場合
	{
		interrupt_flag = __get_interrupt_state();
		__disable_interrupt();							//// 割込み禁止
		t_ret = com_tim.tim_1ms[pos];					//// タイマカウンタリード
		__set_interrupt_state(interrupt_flag);			//// 割込み復活
	}
	///【汎用タイマオフセット値が指定範囲外の場合】
	else												
	{
		t_ret = TRD_POS_ERR;							//// タイマカウンタリード
	}

	/// return(t_ret)
	return (t_ret);
}

/********************************************************************************
 ﾓｼﾞｭｰﾙ名		: 汎用タイマライト(1ms毎)										
 ﾓｼﾞｭｰﾙ番号		: Z.6															
 機能 			: 引数で指定された汎用タイマ(1ms毎)をライトする					
 呼出			: void LIB_com_tim_write_1ms(uchar pos, ushort value)			
 引数			: uchar pos		 汎用タイマ(1ms毎)オフセット					
 				  ushort value	 汎用タイマ値									
 戻り値			: なし															
 備考			: 次期電子式遮断器用MDUデータ管理マイコンから流用の為変更なし	
********************************************************************************/
void LIB_com_tim_write_1ms(
uchar pos, 					///汎用タイマ(1ms毎)オフセット
ushort value				///汎用タイマ値
)
{
	istate_t	interrupt_flag;				///ローカルデータ： 割込み状態フラグ

	///【汎用タイマオフセットが最大設定値の時以下の処理を行う】
	if (pos < TOTAL_TIM_1MS)							/// 汎用タイマオフセット値が指定範囲内の場合 
	{
		interrupt_flag = __get_interrupt_state();
		__disable_interrupt();							//// 割込み禁止
		com_tim.tim_1ms[pos] = value;					//// タイマカウンタ セット 
		__set_interrupt_state(interrupt_flag);			//// 割込み復活
	}
	///return
	return;
}

/********************************************************************************
 ﾓｼﾞｭｰﾙ名		: WDTリセット													
 ﾓｼﾞｭｰﾙ番号		: Z.7															
 機能 			: WDTタイマカウントのリセットを行う								
 呼出			: void LIB_wdt_reset(void)										
 引数			: なし															
 戻り値			: なし															
 備考			: 次期電子式遮断器用MDUデータ管理マイコンから流用の為変更なし	
********************************************************************************/
void LIB_wdt_reset(void)
{
	WDTCTL = REQ_WDTCTL_RESET;
}

/********************************************************************************
 ﾓｼﾞｭｰﾙ名		: チェックサム作成												
 ﾓｼﾞｭｰﾙ番号		: Z.8															
 機能 			: チェックサムを算出する。										
 呼出し			: uchar LIB_make_chksum(uchar *data_adr,uchar size)				
 引数			: uchar *data_adr	データアドレス							
 				  uchar size		サイズ									
 戻り値			: チェックサム													
 備考			: 次期電子式遮断器用MDUデータ管理マイコンから流用の為変更なし	
********************************************************************************/
uchar LIB_make_chksum(
uchar *data_adr,		//データアドレス
uchar size				//サイズ
)
{
	uchar	c_sum;			///	ローカルデータ：チェックサム 
	uchar	c_sum_wk;		///	ローカルデータ：チェックサムワーク 
	ushort	loop_cnt;		///	ローカルデータ：ループカウンタ 
	uchar *	ldata_adr;		///	ローカルデータ：データアドレス値

	///	チェックサムを算出する
	c_sum = (uchar)0;
	///【データアドレスがNULL以外の時以下の処理を行う】
	if (data_adr != NULL)
	{
		ldata_adr = data_adr;
		c_sum_wk = (uchar)0x00;
		////Loop 1 start
		for (loop_cnt = (uchar)0;loop_cnt < (ushort)size;++loop_cnt)
		{
			c_sum_wk += *ldata_adr;
			++ldata_adr;
		////Loop 1 end
		}
		c_sum = ((~c_sum_wk) + (uchar)1);
	}

	/// return(c_sum)
	return (c_sum);
}

/********************************************************************************
 ﾓｼﾞｭｰﾙ名		: 受信電文データセット											
 ﾓｼﾞｭｰﾙ番号		: Z.9															
 機能 			: 受信電文のデータを他のデータにコピーする						
 呼出し			: uchar LIB_rx_data_set											
						(const SET_TBL far * tbl_adr, uchar* p_ref)				
 引数			: ・SET_TBL far * tbl_adr	 設定データ、データ数				
 				 							 	 	の一覧テーブルのアドレス	
 				  ・uchar* p_ref 参照受信電文の先頭アドレス						
 戻り値			: セット総バイト数												
 備考			: 次期電子式遮断器用MDUデータ管理マイコンから流用の為変更なし	
********************************************************************************/
uchar LIB_rx_data_set(
const SET_TBL *tbl_adr, 		//設定データ、データ数の一覧テーブルのアドレス
uchar *p_ref					//参照受信電文の先頭アドレス
)
{
	SET_TBL 		*ltbl_adr;	///ローカルデータ：テーブルアドレス値
	uchar			*lp_ref;	///ローカルデータ：参照受信電文の先頭アドレス値
	uchar			lret;		///ローカルデータ：セット総バイト数

	/// 引数のテーブル定義分のデータへ受信バッファをコピー 
	lret = (uchar)0;
	///【それぞれのアドレスが最後でない場合】
	if ((tbl_adr != NULL) && (p_ref != NULL))
	{
		lp_ref = p_ref;
		//// Loop 1 start
		for (ltbl_adr = (SET_TBL *)tbl_adr;
			 ltbl_adr->data_size > (uchar)ENUM_DATASIZE_0;
			 ++ltbl_adr)
		{
			///// データコピー 
			///// 【データサイズから、データアドレスポインタのオフセットをコピー】
			switch (ltbl_adr->data_size)
			{
				//////【longlong】
				case (uchar)ENUM_DATASIZE_8:	
					*(ltbl_adr->data_adr + (uchar)ENUM_DATAOFFADR_7) = *(lp_ref + (uchar)ENUM_DATAOFFADR_7);
					*(ltbl_adr->data_adr + (uchar)ENUM_DATAOFFADR_6) = *(lp_ref + (uchar)ENUM_DATAOFFADR_6);
					////// break必要なし 
				//////【longlong(6Byte)】
				case (uchar)ENUM_DATASIZE_6:	
					*(ltbl_adr->data_adr + (uchar)ENUM_DATAOFFADR_5) = *(lp_ref + (uchar)ENUM_DATAOFFADR_5);
					*(ltbl_adr->data_adr + (uchar)ENUM_DATAOFFADR_4) = *(lp_ref + (uchar)ENUM_DATAOFFADR_4);
					////// break必要なし 
				//////【long】
				case (uchar)ENUM_DATASIZE_4:
					*(ltbl_adr->data_adr + (uchar)ENUM_DATAOFFADR_3) = *(lp_ref + (uchar)ENUM_DATAOFFADR_3);
					*(ltbl_adr->data_adr + (uchar)ENUM_DATAOFFADR_2) = *(lp_ref + (uchar)ENUM_DATAOFFADR_2);
					////// break必要なし 
				//////【short】
				case (uchar)ENUM_DATASIZE_2:	
					*(ltbl_adr->data_adr + (uchar)ENUM_DATAOFFADR_1) = *(lp_ref + (uchar)ENUM_DATAOFFADR_1);
					////// break必要なし 
				//////【char】
				case (uchar)ENUM_DATASIZE_1:	
					*(ltbl_adr->data_adr + (uchar)ENUM_DATAOFFADR_0) = *(lp_ref + (uchar)ENUM_DATAOFFADR_0);
					////// break必要なし 
				//////【その他】
				default:
					break;
			}

			///// 総バイト数加算 
			lret += ltbl_adr->data_size;

			/////コピー元アドレス移動 
			lp_ref += ltbl_adr->data_size;
		////Loop 1 end 
		}
	}
	/// return(lret)
	return (lret);
}

//@ [-50] 2014-09-30 削除(吉井) start
//@lib_switch.cに移動
//@/********************************************************************************
//@ ﾓｼﾞｭｰﾙ名		: スイッチリード												
//@ ﾓｼﾞｭｰﾙ番号		: Z.10															
//@ 機能 			: ポート読込み処理(Z.2)を使用してスイッチ信号(P0_0～P0_4)をリードする
//@ 呼出し			: uchar LIB_sw_port_read(void)									
//@ 引数		    : なし															
//@ 戻り値			: スイッチ入力状態												
//@ 備考			: なし															
//@********************************************************************************/
//@uchar LIB_sw_port_read(void)
//@{
//@	uchar	port_read;		///ローカルデータ：ポート読込データ
//@	
//@	/// ポート読込データの初期化
//@	port_read = 0;
//@	
//@	/// ポート０の読込み(不要ビットはマスクする)
//@	port_read = (~(LIB_port_read((uchar*)&P2IN))) & PORT0_MASK;		/// ポート読込処理 <Z.2>
//@	/// return(port_read)
//@	return(port_read);
//@}
//@
//@/********************************************************************************
//@ ﾓｼﾞｭｰﾙ名		: スイッチ入力処理												
//@ ﾓｼﾞｭｰﾙ番号		: Z.11															
//@ 機能 			: スイッチリード処理(Z.10)実行後、取得したスイッチ入力状態を判定し、スイッチデータを格納する。
//@ 呼出し			: void LIB_sw_read(void)										
//@ 引数		    : なし															
//@ 戻り値			: なし															
//@ 備考			: なし															
//@********************************************************************************/
//@void LIB_sw_read(void)
//@{
//@	uchar		sw_read;		///ローカルデータ： SWポート入力値
//@	ushort		tim_read;		///ローカルデータ： 汎用タイマ入力値
//@	uchar		cnt;			///ローカルデータ： カウンタ
//@	uchar		demo_sw_data;	///ローカルデータ： デモモード対象のスイッチデータ
//@	
//@	/// スイッチ読込み
//@	sw_read = LIB_sw_port_read();		/// スイッチリード <Z.10>
//@
//@	/// 【スイッチ入力が有りの場合状態判定を行う】
//@	if ( sw_read != 0 )
//@	{
//@		////【スイッチデータがアイドルの場合状態判定を行う】
//@		if ( sw_data == SW_IDL )
//@		{
//@			///// 【スイッチ制御状態により処理を行う】
//@			switch ( sw_status )
//@			{
//@				//////【アイドル状態】
//@				case STATUS_IDL:
//@					/////// スイッチ判定用タイマに50msを設定
//@					LIB_com_tim_write_1ms(D_TIM_1MS_SW_WAIT,WAIT_50MS);			/////// 汎用タイマライト		<Z.6>
//@					/////// スイッチ制御状態を単押下判定に設定
//@					sw_status = STATUS_ON;
//@					/////// スイッチ入力前回状態の更新を行う
//@					sw_last_status = sw_read;
//@					break;
//@
//@				//////【単押下状態】
//@				case STATUS_ON:
//@
//@					/////// 【前回入力値と一致する場合に処理する】
//@					if ( sw_read == sw_last_status )
//@					{
//@						tim_read = LIB_com_tim_read_1ms(D_TIM_1MS_SW_WAIT);			//////// 汎用タイマリード		<Z.5>
//@						//////// 【タイムアウトの場合に処理を行う】
//@						if ( tim_read <= TIME_UP )
//@						{
//@							/////////表示方向によりスイッチデータを設定する
//@							/////////Loop 1 start
//@							for ( cnt = 0; cnt < SW_MAX; cnt++ )
//@							{
//@								////////// 【入力データが押下の場合のみ格納する
//@								//////////   同時押下の場合は優先順位(SW1～SW5)により決定】
//@								if ( (sw_read & sw_conv_tbl[cnt].sw_input) != OFF )
//@								{
//@									/////////// データ変換テーブルから該当する表示方向データを設定
//@									sw_data = sw_conv_tbl[cnt].set_data[lcd_set.lcd1.directin];
//@									/////////// スイッチ制御状態をスイッチOFF待ちに設定
//@									sw_status = STATUS_OFF;
//@								}
//@							/////////Loop 1 end
//@							}
//@							///////// 【デモモード対象となる条件の場合だけ長押し確定待ちに移行】
//@							if ((demo_inf.dsp_data.dsp == DEMODSP_NONE)			///////// デモ画面非表示の場合
//@							 && (dispsts.meter.lcd.disp_on_off == OFF)			///////// 表示状態(計測値表示(LCD表示状態(計測値表示有無))) が表示なし
//@							 && (dispsts.lcdset[0] == OFF)						///////// かつ 表示状態(計測値表示以外[0]) が表示なし
//@							 && (dispsts.meter.lcd.main_menu == MENU1_SET))		///////// メインメニューで「SETTING」選択時
//@							{
//@								////////// スイッチ判定用タイマに4950msを設定
//@								LIB_com_tim_write_1ms(D_TIM_1MS_SW_WAIT,WAIT_4950MS);			////////// 汎用タイマライト		<Z.6>
//@								////////// スイッチ制御状態を長押し確定待ちに設定
//@								sw_status = STATUS_LONG_FIX_WAIT;
//@							}
//@						}
//@					}
//@					///////【その他】
//@					else
//@					{
//@						//////// スイッチ制御状態をスイッチOFF待ちに設定
//@						sw_status = STATUS_OFF;
//@					}
//@					break;
//@				//////【長押し確定待ち】
//@				case STATUS_LONG_FIX_WAIT:
//@					
//@					/////// 【前回入力値と一致する場合に処理する】
//@					if ( sw_read == sw_last_status )
//@					{
//@						tim_read = LIB_com_tim_read_1ms(D_TIM_1MS_SW_WAIT);			//////// 汎用タイマリード		<Z.5>
//@						//////// 【タイムアウトの場合に処理を行う】
//@						if ( tim_read <= TIME_UP )
//@						{
//@							demo_sw_data = 0;			///////// デモモード対象のスイッチデータ初期化
//@														
//@							//////////表示方向によりスイッチデータを設定する
//@							//////////Loop 1 start
//@							for ( cnt = 0; cnt < SW_MAX; cnt++ )
//@							{
//@								/////////// 【入力データが押下の場合のみ格納する
//@								///////////   同時押下の場合は優先順位(SW1～SW5)により決定】
//@								if ( (sw_read & sw_conv_tbl[cnt].sw_input) != OFF )
//@								{
//@									//////////// データ変換テーブルから該当する表示方向データを取得し、
//@									demo_sw_data = sw_conv_tbl[cnt].set_data[lcd_set.lcd1.directin];
//@								}
//@							//////////Loop 1 end
//@							}
//@							////////// 【Rightであれば、デモモード情報(操作データ(スイッチ検出フラグ))をONにする】
//@							if (demo_sw_data == SW_RIGHT)
//@							{
//@								demo_inf.ctl_data.sw_flg = ON;
//@							}
//@							////////// スイッチ制御状態をスイッチOFF待ちに設定
//@							sw_status = STATUS_OFF;
//@						}
//@					}
//@					///////【その他】
//@					else
//@					{
//@						//////// スイッチ制御状態をスイッチOFF待ちに設定
//@						sw_status = STATUS_OFF;
//@					}
//@					break;
//@				//////【スイッチOFF待ち】
//@				case STATUS_OFF:
//@				
//@					/////// スイッチデータをなしに設定
//@					sw_data = 0;
//@					break;
//@				//////【その他】
//@				default:
//@					break;
//@			}
//@		}
//@	}
//@	///【スイッチ入力がない場合】
//@	else
//@	{
//@		sw_data = 0;				//// スイッチデータにキーデータなしを格納
//@		sw_status = STATUS_IDL;		//// スイッチ状態をアイドル設定
//@		sw_last_status = 0;			//// スイッチ入力前回状態をなしに設定
//@	}
//@}
//@ [-50] 2014-09-30 削除(吉井) end

/********************************************************************************
 ﾓｼﾞｭｰﾙ名		: バックライトLED処理											
 ﾓｼﾞｭｰﾙ番号		: Z.12															
 機能 			: 白色LED及び赤色LEDの点灯消灯の設定を行う						
 呼出し			: void LIB_BackLed(uchar on_off,uchar color)					
 引数		    : uchar on_off		制御(点灯(1)／消灯(0))						
 				  uchar color		LED種別(0_白色／1_赤色)					
 戻り値			: なし															
 備考			: なし															
********************************************************************************/
void LIB_BackLed(
uchar on_off,					//制御(点灯(1)／消灯(0))
uchar color						//LED種別(0：白色／1：赤色)
)
{	
	/// 【LED種別(白色)の場合】
	if ( color == COLOR_WHT )
	{
		//// 制御点灯
		//// 一旦消灯
		P1OUT &= (uchar)~WHITE_P1MSK;
		//// 【点灯】
		if ( on_off == ON )
		{
			P1OUT |= (bl_w_tbl[lcd_set.lcd2.br_w][0] + bl_w_tbl[lcd_set.lcd2.br_w][1] + bl_w_tbl[lcd_set.lcd2.br_w][2]);
		}
		//// 【消灯】
		else
		{
		}
	}
	///【LED種別(赤色)の場合】
	else if ( color == COLOR_RED )
	{
		//// 制御点灯
		//// 一旦消灯
		P4OUT &= (uchar)~RED_P4MSK;
		P8OUT &= (uchar)~RED_P8MSK;
		//// 【点灯】
		if ( on_off == ON )
		{
			P4OUT |= (bl_r_tbl[lcd_set.lcd2.br_r][0]);
			P8OUT |= (bl_r_tbl[lcd_set.lcd2.br_r][1] + bl_r_tbl[lcd_set.lcd2.br_r][2]);
		}
		//// 【消灯】
		else
		{
		}
	}
	///【その他】
	else
	{
		//// 処理しない
	}
}

