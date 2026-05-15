/********************************************************************/
/*																	*/
/*	機種名		：次期電子式遮断器用								*/
/*				：「MDUメイン」部									*/
/*	ファイル名	：typedef.h											*/
/*	処理名		：データ型ＴＹＰＥＤＥＦ宣言						*/
/*	作成日		：2009-01-27 石坂									*/
/*	改定[*]		：xxxx-xx-xx 						 				*/
/*																	*/
/********************************************************************/
/********************************************************************/
/*	改定履歴														*/
/********************************************************************/

#if !defined( _TYPEDEF_H_ )
#define	_TYPEDEF_H_

/********************************************************************/
/*		データ型													*/
/********************************************************************/
typedef	unsigned char		uchar;		// unsigned char → uchar に省略
typedef	unsigned short int	ushort;		// unsigned short int → ushort に省略
typedef	unsigned int		uint;		// unsigned int → uint に省略
typedef	unsigned long int	ulong;		// unsigned long int → ulong に省略
typedef	signed char 		schar;		// signed char → schar に省略
typedef	unsigned long long	ullong;		// unsigned long long → ullong に省略
typedef			 long long	llong;		// long long → llong に省略

typedef	unsigned long long	uint64_t;	// unsigned long long → uint64_tに置換え
typedef	unsigned long		uint32_t;	// unsigned long  → uint32_tに置換え
typedef	unsigned short		uint16_t;	// unsigned short → uint16_tに置換え
typedef	unsigned char		uint8_t;	// unsigned char → uint8_tに置換え
typedef	signed long long	int64_t;	// signed long long → int64_tに置換え
typedef	signed long			int32_t;	// signed long → int32_tに置換え
typedef	signed short		int16_t;	// signed short → int16_tに置換え
typedef	signed char			int8_t;		// signed char → int8_tに置換え
#endif /* !defined( _TYPEDEF_H_ ) */
