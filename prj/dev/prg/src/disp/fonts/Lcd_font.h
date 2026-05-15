/********************************************************************/
/*																	*/
/*	機種名		：電子式遮断器用MDU「計測表示ユニット」部			*/
/*																	*/
/*	ファイル名	：Lcd_font.h										*/
/*	処理名		：ＬＣＤ表示フォント								*/
/*																	*/
/*	作成日		：2013-11-21 石坂									*/
/*																	*/
/*	改定[-]		：xxxx-xx-xx				 						*/
/*																	*/
/*																	*/
/********************************************************************/
#ifndef	_LIB_FONT_H_
#define	_LIB_FONT_H_
/********************************************************************/
/*	改定履歴														*/
/********************************************************************/

#include	"../../typedef.h"

/* 全角フォント */
typedef struct {
	ushort	code;			/* ｼﾌﾄJISｺｰﾄﾞ */
	uchar	font[32];		/* ﾌｫﾝﾄ */
} TYP_FONT16;

// 細身全角文字定義
#define		SLIM_10						("\x10")			// "□" 
#define		SLIM_11						("\x11")			// "■" 

// 特殊記号定義
#define		SYMBOL_12					("\x10")			// "1-2" 
#define		SYMBOL_23					("\x11")			// "2-3" 
#define		SYMBOL_31					("\x12")			// "3-1" 
#define		SYMBOL_1N					("\x13")			// "1-N" 
#define		SYMBOL_2N					("\x14")			// "2-N" 
#define		SYMBOL_3N					("\x15")			// "3-N" 
#define		SYMBOL_MIN					("\x16")			// "min" 
#define		SYMBOL_AVR					("\x17")			// "Avr" 
#define		SYMBOL_12_NOR				("\x18")			// "12" 通常
#define		SYMBOL_12_LEFT				("\x19")			// "12" 左向き
#define		SYMBOL_12_REV				("\x1A")			// "12" 逆さ
#define		SYMBOL_12_RIGHT				("\x1B")			// "12" 右向き

#define		SYMBOL_DIRECTION_1			("\x1C")			// 「Ir:」
#define		SYMBOL_DIRECTION_2			("\x1D")			// 「Is:」
#define		SYMBOL_DIRECTION_3			("\x1E")			// 「Ii:」
#define		SYMBOL_DIRECTION_4			("\x1F")			// 「Ip:」
#define		SYMBOL_DIRECTION_5			("\x20")			// 「I2t:」
#define		SYMBOL_DIRECTION_6			("\x21")			// 「I6t:」
#define		SYMBOL_DIRECTION_7			("\x22")			// 「I⊿n」

#endif	/* #ifndef _LIB_FONT_H_ */
