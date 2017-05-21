
#if !defined (__DPX_H__)
#define __DPX_H__

#include <iostream>

#include "ByteEncoding.h"

using std::ostream;
using std::istream;



#pragma pack(push, 1)

class DPX_FILE_HEADER
{
public:
	/* Magic number (SDPX ASCII). (Core) */
	unsigned int dfMagicNumber;
	/* Offset to image data in bytes. (Core) */
	unsigned int dfOffBits;
	/* Version number of header format (V2.0). (Core) */
	char dfHeaderVersion[8];
	/* Total image file size in bytes (including file header). (Core) */
	unsigned int dfFileSize;
	/* Ditto key (0 = same as previous frame; 1 = new) */
	unsigned int dfDittoKey;
	/* Generic section header length in bytes */
	unsigned int dfGenHeaderLen;
	/* Industry specific header length in bytes */
	unsigned int dfIndHeaderLen;
	/* User-defined header length in bytes */
	unsigned int dfUsrDefHeaderLen;
	/* Image filename */
	char dfImageFileName[100];
	/* Creation date/time: yyyy:mm:dd:hh:mm:ssLTZ */
	char dfCreationDate[24];
	/* Creator */
	char dfCreator[100];
	/* Project name */
	char dfProjectName[200];
	/* Right to use or copyright statement */
	char dfCopyright[200];
	/* Encryption key (FFFFFFFF unencrypted) */
	unsigned int dfEncryptionKey;
	/* Reserved for future use */
	char dfReserved[104];


	DPX_FILE_HEADER( void );


	size_t GetDataSize( void )
	{
		return ( sizeof( dfMagicNumber ) + sizeof( dfOffBits ) + sizeof( dfHeaderVersion ) + sizeof( dfFileSize ) +
			 sizeof( dfDittoKey ) + sizeof( dfGenHeaderLen ) + sizeof( dfIndHeaderLen ) + sizeof( dfUsrDefHeaderLen ) +
			 sizeof( dfImageFileName ) + sizeof( dfCreationDate ) + sizeof( dfCreator ) + sizeof( dfProjectName ) +
			 sizeof( dfCopyright ) + sizeof( dfEncryptionKey ) + sizeof( dfReserved ) );
	}

	friend ostream & operator << ( ostream & out_data, DPX_FILE_HEADER & fh )
	{
		//fh.dfMagicNumber = 0x53445058;
		out_data.write( reinterpret_cast < const char * > ( & fh.dfMagicNumber ), fh.GetDataSize() );
		return out_data;
	}


	friend std::istream & operator >> ( istream & in_data, DPX_FILE_HEADER & fh )
	{
		in_data.read( reinterpret_cast < char * > ( & fh.dfMagicNumber ), fh.GetDataSize() );
		return in_data;
	}
};



class DPX_IMG_ELEMENT
{
public:
	/* Data sign (0 = unsigned; 1 = signed). Core set images are unsigned. (Core) */
	unsigned int ieDataSign;
	/* Reference low data code value */
	unsigned int ieRefLowDataCodeVal;
	/* Reference low quantity represented */
	float ieRefLowQuantity;
	/* Reference high data code value */
	unsigned int ieRefHiDataCodeVal;
	/* Reference high quantity represented */
	float ieRefHiQuality;
	/* Descriptor. (Core) */
	unsigned char ieDescriptor;
	/* Transfer characteristic. (Core) */
	unsigned char ieTransferType;
	/* Colorimetric specification. (Core) */
	unsigned char ieColorimetricType;
	/* Bit depth. (Core) */
	unsigned char ieBitDepth;
	/* Packing. (Core) */
	unsigned short iePacking;
	/* Encoding. (Core) */
	unsigned short ieEncoding;
	/* Offset to data. (Core) */
	unsigned int ieOffTodata;
	/* End-of-line padding */
	unsigned int ieEOLPadding;
	/* End-of-image padding */
	unsigned int ieEOIPadding;
	/* Description of image element */
	char ieDescription[32];


	DPX_IMG_ELEMENT( void )
	{
		ieDataSign = 0;
		/* core set images are unsigned */
		ieRefLowDataCodeVal = 0xFFFFFFFF;
		ieRefLowQuantity = ( float )0xFFFFFFFF;
		ieRefHiDataCodeVal = 0xFFFFFFFF;
		ieRefHiQuality = ( float )0xFFFFFFFF;
		ieDescriptor = 50;
		/* RGB */
		ieTransferType = 6;
		/* Linear (???) */
		ieColorimetricType = 6;
		/* ??? */
		ieBitDepth = 16;
		/* (unsigned char)pixel_size; */
		iePacking = 1;
		/* Packed into 32-bit words */
		ieEncoding = 0;
		/* No encoding applied */
		ieEOLPadding = 0xFFFF;
		/* No padding */
		ieEOIPadding = 0xFFFF;
		/* No padding */

		memset( ieDescription, 'D', sizeof( ieDescription ) );
	};

	size_t GetDataSize( void )
	{
		return ( sizeof( ieDataSign ) + sizeof( ieRefLowDataCodeVal ) + sizeof( ieRefLowQuantity ) +
			 sizeof( ieRefHiDataCodeVal ) + sizeof( ieRefHiQuality ) + sizeof( ieDescriptor ) + sizeof( ieTransferType ) +
			 sizeof( ieColorimetricType ) + sizeof( ieBitDepth ) + sizeof( iePacking ) + sizeof( ieEncoding ) +
			 sizeof( ieOffTodata ) + sizeof( ieEOLPadding ) + sizeof( ieEOIPadding ) + sizeof( ieDescription ) );
	}

	friend ostream & operator << ( ostream & out_data, DPX_IMG_ELEMENT & ie )
	{
		//int nSize = ie.GetDataSize();
		out_data.write( reinterpret_cast < const char * > ( & ie.ieDataSign ), ie.GetDataSize() );
		return out_data;
	}

	friend istream & operator >> ( istream & in_data, DPX_IMG_ELEMENT & ie )
	{
		//int nSize = ie.GetDataSize();
		in_data.read( reinterpret_cast < char * > ( & ie.ieDataSign ), ie.GetDataSize() );
		return in_data;
	}

};



class DPX_IMG_INFO_HEADER
{
public:

	/* Image orientation (see table 2).. (Core) */
	unsigned short ihImageOrientation;
	/* Number of image elements (1 - 8). (Core) */
	unsigned short ihImageElCount;
	/* Pixels per line. (Core) */
	unsigned int ihPixelsPerLine;
	/* Lines per image element. (Core) */
	unsigned int ihLinesPerImageEl;
	/* Eight image element structures */
	DPX_IMG_ELEMENT ihImageElements[8];
	/* Reserved for future use */
	char ihReserved[52];

	DPX_IMG_INFO_HEADER( void )
	{
		ihImageOrientation = 0;
		/* currently the only one supported by core functionality */
		ihImageElCount = 0;
		ihPixelsPerLine = 0;
		ihLinesPerImageEl = 0;
		memset( ihReserved, 'I', sizeof( ihReserved ) );
		ihReserved[sizeof( ihReserved ) - 1] = 'A';
	}

	size_t GetDataSize( void )
	{
		return ( sizeof( ihImageOrientation ) + sizeof( ihImageElCount ) + sizeof( ihPixelsPerLine ) +
			 sizeof( ihLinesPerImageEl ) + 8 * ihImageElements[0].GetDataSize() + sizeof( ihReserved ) );
	}

	friend ostream & operator << ( ostream & out_data, DPX_IMG_INFO_HEADER & ih );
	friend istream & operator >> ( istream & in_data, DPX_IMG_INFO_HEADER & ih );
};



class DPX_IMG_SRC_INFO_HEADER
{
public:
	/* X offset */
	unsigned int ishXOffset;
	/* Y offset */
	unsigned int ishYOffset;
	/* X center */
	float ishXCenter;
	/* Y center */
	float ishYCenter;
	/* X original size */
	unsigned int ishXOrigSize;
	/* Y original size */
	unsigned int ishYOrigSize;
	/* Source image filename */
	char ishSrcFileName[100];
	/* Source image date/time: yyyy:mm:dd:hh:mm:ssLTZ */
	char ishDateTime[24];
	/* Input device name */
	char ishInDeviceName[32];
	/* Input device serial number */
	char ishInDeviceSN[32];
	/* Border validity: XL, XR, YT, YB border */
	unsigned short ishBorderValidity[4];
	/* Pixel aspect ratio (horizontal:vertical) */
	unsigned int ishAspectRatio[2];



	/* additional source image information */
	struct ISH_ADDITIONALINFO
	{
		/* X scanned size */
		float aiXScannedSize;
		/* Y scanned size */
		float aiYScannedSize;
		/* Reserved for future use */
		char aiReserved[20];
	}
	ishAdditionalInfo;



	DPX_IMG_SRC_INFO_HEADER( void )
	{
		ishXOffset = 0xFFFFFFFF;
		ishYOffset = 0xFFFFFFFF;

		ishXCenter = ( float )0xFFFFFFFF;
		ishYCenter = ( float )0xFFFFFFFF;

		ishXOrigSize = 0xFFFFFFFF;
		ishYOrigSize = 0xFFFFFFFF;

		memset( ( void * ) ( ishSrcFileName ), 0, sizeof( ishSrcFileName ) );
		memset( ( void * ) ( ishDateTime ), 0, sizeof( ishDateTime ) );
		memset( ( void * ) ( ishInDeviceName ), 0, sizeof( ishInDeviceName ) );
		memset( ( void * ) ( ishInDeviceSN ), 0, sizeof( ishInDeviceSN ) );

		ishBorderValidity[0] = 0xFFFF;
		ishBorderValidity[1] = 0xFFFF;
		ishBorderValidity[2] = 0xFFFF;
		ishBorderValidity[3] = 0xFFFF;

		ishAspectRatio[0] = 0xFFFFFFFF;
		ishAspectRatio[1] = 0xFFFFFFFF;

		ishAdditionalInfo.aiXScannedSize = ( float )0xFFFFFFFF;
		ishAdditionalInfo.aiYScannedSize = ( float )0xFFFFFFFF;

		memset( ( void * ) ( ishAdditionalInfo.aiReserved ), 'S', sizeof( ishAdditionalInfo.aiReserved ) );

		ishAdditionalInfo.aiReserved[sizeof( ishAdditionalInfo.aiReserved ) - 1] = 'A';
	};

	size_t GetDataSize( void )
	{
		return ( sizeof( ishXOffset ) + sizeof( ishYOffset ) + sizeof( ishXCenter ) + sizeof( ishYCenter ) +
			 sizeof( ishXOrigSize ) + sizeof( ishYOrigSize ) + sizeof( ishSrcFileName ) + sizeof( ishDateTime ) +
			 sizeof( ishInDeviceName ) + sizeof( ishInDeviceSN ) + sizeof( ishBorderValidity ) + sizeof( ishAspectRatio ) +
			 sizeof( ishAdditionalInfo ) );
	}

	friend ostream & operator << ( ostream & out_data, DPX_IMG_SRC_INFO_HEADER & ish )
	{
		out_data.write( reinterpret_cast < const char * > ( & ish.ishXOffset ), ish.GetDataSize() );
		return out_data;
	}

	friend istream & operator >> ( istream & in_data, DPX_IMG_SRC_INFO_HEADER & ish )
	{
		in_data.read( reinterpret_cast < char * > ( & ish.ishXOffset ), ish.GetDataSize() );
		return in_data;

	}
};



/* Industry-Specific Headers */

/* Motion-Picture Film Information Header */
class DPX_FILM_INFO_HEADER
{
public:
	/* Film mfg. ID code (2 digits from film edge code) */
	char fihFilmMfg[2];
	/* Film type (2 digits from film edge code) */
	char fihFilmType[2];
	/* Offset in perfs (2 digits from film edge code) */
	char fihOffset[2];
	/* Prefix (6 digits from film edge code) */
	char fihPrefix[6];
	/* Count (4 digits from film edge code) */
	char fihCount[4];
	/* Format - e.g. Academy */
	char fihFormat[32];
	/* Frame position in sequence */
	unsigned int fihFramePosInSeq;
	/* Sequence length (frames) */
	unsigned int fihSeqLen;
	/* Held count (1 = default) */
	unsigned int fihHeldCnt;
	/* Frame rate of original (frames/s) */
	float fihOrigFrameRate;
	/* Shutter angle of camera in degrees */
	float fihShutterAngle;
	/* Frame identification - e.g. keyframe */
	char fihFrameId[32];
	/* Slate information */
	char fihSlateInfo[100];
	/* Reserved for future use */
	char fihReserved[56];

	DPX_FILM_INFO_HEADER( void )
	{
		memset( fihFilmMfg, 0, sizeof( fihFilmMfg ) + sizeof( fihFilmType ) + sizeof( fihOffset ) + sizeof( fihPrefix ) +
			 sizeof( fihCount ) + sizeof( fihFormat ) );

		fihFramePosInSeq = 0xFFFFFFFF;
		fihSeqLen = 0xFFFFFFFF;
		fihHeldCnt = 0xFFFFFFFF;

		fihOrigFrameRate = ( float )0xFFFFFFFF;
		fihShutterAngle = ( float )0xFFFFFFFF;

		memset( fihFrameId, 'F', sizeof( fihFrameId ) + sizeof( fihSlateInfo ) + sizeof( fihReserved ) );
		fihReserved[sizeof( fihReserved ) - 1] = 'A';

	};

	size_t GetDataSize( void )
	{
		return ( sizeof( fihFilmMfg ) + sizeof( fihFilmType ) + sizeof( fihOffset ) + sizeof( fihPrefix ) + sizeof( fihCount ) +
			 sizeof( fihFormat ) + sizeof( fihFramePosInSeq ) + sizeof( fihSeqLen ) + sizeof( fihHeldCnt ) +
			 sizeof( fihOrigFrameRate ) + sizeof( fihShutterAngle ) + sizeof( fihFrameId ) + sizeof( fihSlateInfo ) +
			 sizeof( fihReserved ) );
	}

	friend ostream & operator << ( ostream & out_data, DPX_FILM_INFO_HEADER & fih )
	{
		out_data.write( fih.fihFilmMfg, fih.GetDataSize() );
		return out_data;
	}

	friend istream & operator >> ( istream & in_data, DPX_FILM_INFO_HEADER & fih )
	{
		in_data.read( fih.fihFilmMfg, fih.GetDataSize() );
		return in_data;

	}
};



/* Television Information Header */

class DPX_TV_INFO_HEADER
{
public:
	/* SMPTE time code */
	unsigned int tvihTimeCode;
	/* SMPTE user bits */
	unsigned int tvihUserBits;
	/* Interlace (0 = noninterlaced; 1 = 2:1 interlace) */
	unsigned char tvihInterlace;
	/* Field number */
	unsigned char tvihFieldNo;
	/* Video signal standard (see ) */
	unsigned char tvihVSignalStandard;
	/* Zero (for byte alignment) */
	unsigned char tvihZero;
	/* Horizontal sampling rate (Hz) */
	float tvihHSampRate;
	/* Vertical sampling rate (Hz) */
	float tvihVSampRate;
	/* Temporal sampling rate or frame rate (Hz) */
	float tvihFrameSampRate;
	/* Time offset from sync to first pixel (ms) */
	float tvihTOffset;
	/* Gamma */
	float tvihGamma;
	/* Black level code value */
	float tvihBlackLvlCodeVal;
	/* Black gain */
	float tvihBlackGain;
	/* Breakpoint */
	float tvihBreakpoint;
	/* Reference white level code value */
	float tvihRefWhiteLvlCodeVal;
	/* Integration time (s) */
	float tvihIntegrationTime;
	/* Reserved for future use */
	char tvihReserved[76];

	DPX_TV_INFO_HEADER( void )
	{
		memset( ( void * ) ( & tvihTimeCode ),
			 0xFF, sizeof( tvihTimeCode ) + sizeof( tvihUserBits ) + sizeof( tvihInterlace ) + sizeof( tvihFieldNo ) +
			 sizeof( tvihVSignalStandard ) + sizeof( tvihZero ) + sizeof( tvihHSampRate ) + sizeof( tvihVSampRate ) +
			 sizeof( tvihFrameSampRate ) + sizeof( tvihTOffset ) + sizeof( tvihGamma ) + sizeof( tvihBlackLvlCodeVal ) +
			 sizeof( tvihBlackGain ) + sizeof( tvihBreakpoint ) + sizeof( tvihRefWhiteLvlCodeVal ) +
			 sizeof( tvihIntegrationTime ) );

		memset( tvihReserved, 'T', sizeof( tvihReserved ) );

	};

	size_t GetDataSize( void )
	{
		return ( sizeof( tvihTimeCode ) + sizeof( tvihUserBits ) + sizeof( tvihInterlace ) + sizeof( tvihFieldNo ) +
			 sizeof( tvihVSignalStandard ) + sizeof( tvihZero ) + sizeof( tvihHSampRate ) + sizeof( tvihVSampRate ) +
			 sizeof( tvihFrameSampRate ) + sizeof( tvihTOffset ) + sizeof( tvihGamma ) + sizeof( tvihBlackLvlCodeVal ) +
			 sizeof( tvihBlackGain ) + sizeof( tvihBreakpoint ) + sizeof( tvihRefWhiteLvlCodeVal ) +
			 sizeof( tvihIntegrationTime ) + sizeof( tvihReserved ) );
	}

	friend ostream & operator << ( ostream & out_data, DPX_TV_INFO_HEADER & tvih )
	{
		out_data.write( reinterpret_cast < const char * > ( & tvih.tvihTimeCode ), tvih.GetDataSize() );
		return out_data;
	}

	friend istream & operator >> ( istream & in_data, DPX_TV_INFO_HEADER & tvih )
	{
		in_data.read( reinterpret_cast < char * > ( & tvih.tvihTimeCode ), tvih.GetDataSize() );
		return in_data;

	}
};



class DPX_USER_DEF_HEADER
{
public:
	/* filled with 0 for version 1.0 */
	char udhUserID[32];
	/* Reserved for future use. Filled with 0 for version 1.0 */
	char udhReserved[6200];
	/* user defined data size */
	unsigned int udhSize;

	size_t GetDataSize( void )
	{
		return ( sizeof udhUserID + sizeof udhReserved );
	}

	DPX_USER_DEF_HEADER( void )
	{
		udhSize = GetDataSize();
	}


	friend ostream & operator << ( ostream & out_data, DPX_USER_DEF_HEADER & udh )
	{
		unsigned int nSize = udh.GetDataSize();

		if ( udh.udhSize > nSize )
		{
			udh.udhSize = nSize;
		}

		out_data.write( udh.udhUserID, udh.udhSize );
		return out_data;
	}

	friend istream & operator >> ( istream & in_data, DPX_USER_DEF_HEADER & udh )
	{
		unsigned int nSize = udh.GetDataSize();

		if ( udh.udhSize > nSize )
		{
			udh.udhSize = nSize;
		}

		in_data.read( udh.udhUserID, udh.udhSize );
		return in_data;
	}
};



class DPX_HEADER
{
public:
	/* File header */
	DPX_FILE_HEADER dpxFileHeader;
	/* Image information */
	DPX_IMG_INFO_HEADER dpxInfoHeader;
	/* Source information */
	DPX_IMG_SRC_INFO_HEADER dpxSrcInfoHeader;
	/* Film related information */
	DPX_FILM_INFO_HEADER dpxFilmInfoHeader;
	/* TV related information */
	DPX_TV_INFO_HEADER dpxTVInfoHeader;
	/* User defined information */
	DPX_USER_DEF_HEADER dpxUserDefInfoHeader;
	/* Magic number for this platform. */
	static unsigned int ctMagicNumber;

protected:

	SystemByteEncoding::ByteEncoding m_FileByteEncoding;
	bool m_bNeedSwap;

public:

	DPX_HEADER( void )
	{
		int dfGenHeaderLen = dpxFileHeader.GetDataSize() + dpxInfoHeader.GetDataSize() + dpxSrcInfoHeader.GetDataSize();

		int dfIndHeaderLen = dpxFilmInfoHeader.GetDataSize() + dpxTVInfoHeader.GetDataSize();

		int dfUsrDefHeaderLen = sizeof( dpxUserDefInfoHeader );

		dpxFileHeader.dfOffBits = dfGenHeaderLen + dfIndHeaderLen + dfUsrDefHeaderLen;
		m_FileByteEncoding = SystemByteEncoding::GetEncoding();
		m_bNeedSwap = false;

	};

public:

	void InitHeader( int frame_width, int frame_height, int comp_count, int comp_size );
	void SetFileName( const char * file_name );

	/* After reading a header from disk, tells if the bytes have to be swaped */
	bool ByteSwapNeeded( void )
	{
		return m_bNeedSwap;
	}

	int GetDataSize( void )
	{
		return dpxFileHeader.GetDataSize() + dpxInfoHeader.GetDataSize() + dpxSrcInfoHeader.GetDataSize() +
			 dpxFilmInfoHeader.GetDataSize() + dpxTVInfoHeader.GetDataSize() + dpxUserDefInfoHeader.udhSize;
	}

	friend ostream & operator << ( ostream & out_data, DPX_HEADER & header );

	friend istream & operator >> ( istream & in_data, DPX_HEADER & header );

};

#pragma pack(pop)

//int WriteDPX( const char * file_name, int frame_width, int frame_height, int comp_count, int comp_size, void * data_buffer );


#endif /* __DPX_H__ */

