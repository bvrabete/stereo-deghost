
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "Dpx.h"


uint32_t DPX_HEADER::ctMagicNumber = 0x53445058;

//SystemByteEncoding DPX_HEADER::m_ByteEncoding;

DPX_FILE_HEADER::DPX_FILE_HEADER( void )
{
	dfMagicNumber = 0x53445058;
	sprintf_s( dfHeaderVersion, "V2.0" );

	dfDittoKey = 0xFFFF;
	/* same as previous frame */

	dfFileSize = 0;

	memset( & dfDittoKey, 0xFF, 16 );
	memset( dfImageFileName, 0, sizeof( dfImageFileName ) - 1 );


	snprintf( dfCreationDate, sizeof(dfCreationDate), "%.4d:%.2d:%.2d:%.2d:%.2d:%.2dZ", 2002, 12, 6, 8, 0, 12 );

	strcpy( dfCreator, "Raw2DPX program" );
	strcpy( dfProjectName, "Palomar" );
	strcpy( dfCopyright, "(C) Blaxoft" );

	/* memset(&dpx_header.dpxFileHeader.dfImageFileName, 0, 624); */

	dfEncryptionKey = 0xFFFFFFFF;
	/* no encryption */

	memset( ( void * ) dfReserved, '0', sizeof( dfReserved ) );
}

void DPX_HEADER::InitHeader( int frame_width, int frame_height, int comp_count, int comp_size )
{
	strncpy( ( char * ) ( & ( dpxFileHeader.dfMagicNumber ) ), "SDPX", 4 );
	//dpxFileHeader.dfMagicNumber = 0x53445058;
	snprintf( dpxFileHeader.dfHeaderVersion, sizeof(dpxFileHeader.dfHeaderVersion), "V2.0" );

	dpxFileHeader.dfDittoKey = 0xFFFF;
	/* same as previous frame */

	dpxFileHeader.dfGenHeaderLen =
		 sizeof( DPX_FILE_HEADER ) + sizeof( DPX_IMG_INFO_HEADER ) + sizeof( DPX_IMG_SRC_INFO_HEADER );
	dpxFileHeader.dfIndHeaderLen = sizeof( DPX_FILM_INFO_HEADER ) + sizeof( DPX_TV_INFO_HEADER );
	dpxFileHeader.dfUsrDefHeaderLen = sizeof( DPX_USER_DEF_HEADER );

	dpxFileHeader.dfOffBits = dpxFileHeader.dfGenHeaderLen + dpxFileHeader.dfIndHeaderLen + dpxFileHeader.dfUsrDefHeaderLen;

	dpxFileHeader.dfFileSize = dpxFileHeader.dfOffBits + ( comp_size * frame_width * frame_height );

	memset( & dpxFileHeader.dfDittoKey, 0, 16 );

	snprintf( dpxFileHeader.dfCreationDate, sizeof(dpxFileHeader.dfCreationDate), 
		"%.4d:%.2d:%.2d:%.2d:%.2d:%.2dZ", 2002, 12, 6, 8, 0, 12 );

	strcpy( dpxFileHeader.dfCreator, "Raw2DPX program" );
	strcpy( dpxFileHeader.dfProjectName, "Palomar" );
	strcpy( dpxFileHeader.dfCopyright, "(C) Blaxoft" );

	/* memset(&dpxFileHeader.dfImageFileName, 0, 624); */

	dpxFileHeader.dfEncryptionKey = 0xFFFFFFFF;
	/* no encryption */

	memset( ( void * ) dpxFileHeader.dfReserved, 0xFF, sizeof( dpxFileHeader.dfReserved ) );

	/* fill the image information header */
	dpxInfoHeader.ihImageOrientation = 0;
	/* currently the only one supported by core functionality */

	dpxInfoHeader.ihImageElCount = 1;
	/* only one component: either qrayscale or RGB */

	dpxInfoHeader.ihPixelsPerLine = frame_width;
	dpxInfoHeader.ihLinesPerImageEl = frame_height;

	/* fill the used image element info */

	int i;

	for ( i = 0; i < 1; i++ )
	{
		dpxInfoHeader.ihImageElements[i].ieDataSign = 0;
		/* core set images are unsigned */

		dpxInfoHeader.ihImageElements[i].ieRefLowDataCodeVal = 0xFFFFFFFF;
		dpxInfoHeader.ihImageElements[i].ieRefLowQuantity = ( float )0xFFFFFFFF;
		dpxInfoHeader.ihImageElements[i].ieRefHiDataCodeVal = 0xFFFFFFFF;
		dpxInfoHeader.ihImageElements[i].ieRefHiQuality = ( float )0xFFFFFFFF;
		dpxInfoHeader.ihImageElements[i].ieDescriptor = 50;
		/* RGB */
		dpxInfoHeader.ihImageElements[i].ieTransferType = 6;
		/* Linear (???) */
		dpxInfoHeader.ihImageElements[i].ieColorimetricType = 6;
		/* ??? */
		dpxInfoHeader.ihImageElements[i].ieBitDepth = comp_size;
		/* ( uint8_t)pixel_size; */
		dpxInfoHeader.ihImageElements[i].iePacking = 0;
		/* Packed into 32-bit words */
		dpxInfoHeader.ihImageElements[i].ieEncoding = 0;
		/* No encoding applied */
		dpxInfoHeader.ihImageElements[i].ieEOLPadding = 0xFFFF;
		/* No padding */
		dpxInfoHeader.ihImageElements[i].ieEOIPadding = 0xFFFF;
		/* No padding */

		/* sprintf(dpxInfoHeader.ihImageElements[i].ieDescription, "The one and only channel of information"); */
		memset( dpxInfoHeader.ihImageElements[i].ieDescription, 0, sizeof( dpxInfoHeader.ihImageElements[i].ieDescription ) );

		/* calculating offset to data */
		dpxInfoHeader.ihImageElements[i].ieOffTodata = dpxFileHeader.dfOffBits;
	}

	/* fill the other image elements with default values */

	memset( ( void * ) ( & dpxInfoHeader.ihImageElements[comp_count] ), 0xFF, sizeof( DPX_IMG_ELEMENT ) );

	memset( dpxInfoHeader.ihImageElements[comp_count].ieDescription, 0,
		 sizeof( dpxInfoHeader.ihImageElements[1].ieDescription ) );

	for ( i = 1; i < 8; i++ )
	{
		memcpy( ( void * ) ( & dpxInfoHeader.ihImageElements[i] ), ( void * ) ( & dpxInfoHeader.ihImageElements[1] ),
			 sizeof( dpxInfoHeader.ihImageElements[1] ) );
	}

	memset( dpxInfoHeader.ihReserved, 0, sizeof( dpxInfoHeader.ihReserved ) );

	/* fill the image source information header (default values for the moment ) */

	dpxSrcInfoHeader.ishXOffset = 0xFFFFFFFF;
	dpxSrcInfoHeader.ishYOffset = 0xFFFFFFFF;

	dpxSrcInfoHeader.ishXCenter = ( float )0xFFFFFFFF;
	dpxSrcInfoHeader.ishYCenter = ( float )0xFFFFFFFF;

	dpxSrcInfoHeader.ishXOrigSize = 0xFFFFFFFF;
	dpxSrcInfoHeader.ishYOrigSize = 0xFFFFFFFF;

	memset( ( void * ) ( dpxSrcInfoHeader.ishSrcFileName ), 0, sizeof( dpxSrcInfoHeader.ishSrcFileName ) );
	memset( ( void * ) ( dpxSrcInfoHeader.ishDateTime ), 0, sizeof( dpxSrcInfoHeader.ishDateTime ) );
	memset( ( void * ) ( dpxSrcInfoHeader.ishInDeviceName ), 0, sizeof( dpxSrcInfoHeader.ishInDeviceName ) );
	memset( ( void * ) ( dpxSrcInfoHeader.ishInDeviceSN ), 0, sizeof( dpxSrcInfoHeader.ishInDeviceSN ) );

	dpxSrcInfoHeader.ishBorderValidity[0] = 0xFFFF;
	dpxSrcInfoHeader.ishBorderValidity[1] = 0xFFFF;
	dpxSrcInfoHeader.ishBorderValidity[2] = 0xFFFF;
	dpxSrcInfoHeader.ishBorderValidity[3] = 0xFFFF;

	dpxSrcInfoHeader.ishAspectRatio[0] = 0xFFFFFFFF;
	dpxSrcInfoHeader.ishAspectRatio[1] = 0xFFFFFFFF;

	dpxSrcInfoHeader.ishAdditionalInfo.aiXScannedSize = ( float )0xFFFFFFFF;
	dpxSrcInfoHeader.ishAdditionalInfo.aiYScannedSize = ( float )0xFFFFFFFF;

	memset( ( void * ) ( dpxSrcInfoHeader.ishAdditionalInfo.aiReserved ),
		 0, sizeof( dpxSrcInfoHeader.ishAdditionalInfo.aiReserved ) );

	/* Fill the Motion-Picture Film Information Header */
	memset( ( void * ) ( & dpxFilmInfoHeader ), 0, sizeof( dpxFilmInfoHeader ) );

	memset( ( void * ) ( & ( dpxFilmInfoHeader.fihFramePosInSeq ) ), 0xFF, 3 * sizeof( dpxFilmInfoHeader.fihFramePosInSeq ) );
	memset( ( void * ) ( & ( dpxFilmInfoHeader.fihOrigFrameRate ) ), 0xFF, 2 * sizeof( dpxFilmInfoHeader.fihOrigFrameRate ) );

	/* Fill the Television Information Header */
	memset( ( void * ) ( & dpxTVInfoHeader ), 0xFF, sizeof( dpxTVInfoHeader ) );

	memset( ( void * ) ( & ( dpxTVInfoHeader.tvihReserved ) ), 0, sizeof( dpxTVInfoHeader.tvihReserved ) );

	/* fill the user def area with 0's */
	memset( & dpxUserDefInfoHeader, 0, sizeof( dpxUserDefInfoHeader ) );

}

void DPX_HEADER::SetFileName( const char * file_name )
{
	strncpy( dpxFileHeader.dfImageFileName, file_name, sizeof( dpxFileHeader.dfImageFileName ) - 1 );
	dpxFileHeader.dfImageFileName[sizeof( dpxFileHeader.dfImageFileName ) - 1] = '\0';
}


ostream & operator << ( ostream & out_data, DPX_IMG_INFO_HEADER & ih )
{
	out_data.write( reinterpret_cast < const char * > ( & ih.ihImageOrientation ),
		 sizeof( ih.ihImageOrientation ) + sizeof( ih.ihImageElCount ) + sizeof( ih.ihPixelsPerLine ) +
		 sizeof( ih.ihLinesPerImageEl ) );

	for ( int i = 0; i < 8; i++ )
	{
		out_data << ih.ihImageElements[i];
	}

	out_data.write( ih.ihReserved, sizeof( ih.ihReserved ) );


	return out_data;
}

istream & operator >> ( istream & in_data, DPX_IMG_INFO_HEADER & ih )
{
	in_data.read( reinterpret_cast < char * > ( & ih.ihImageOrientation ),
		 sizeof( ih.ihImageOrientation ) + sizeof( ih.ihImageElCount ) + sizeof( ih.ihPixelsPerLine ) +
		 sizeof( ih.ihLinesPerImageEl ) );

	for ( int i = 0; i < 8; i++ )
	{
		in_data >> ih.ihImageElements[i];
	}

	in_data.read( ih.ihReserved, sizeof( ih.ihReserved ) );

	return in_data;

}

istream & operator >> ( istream & in_data, DPX_HEADER & header )
{
	uint16_t i;

	in_data >> header.dpxFileHeader;

	if ( reinterpret_cast < char * > ( & header.dpxFileHeader.dfMagicNumber ) [0] == 'S' )
	{
		header.m_FileByteEncoding = SystemByteEncoding::beBigEndian;
	}
	else
	{
		header.m_FileByteEncoding = SystemByteEncoding::beLittleEndian;
	}

	header.m_bNeedSwap = ( header.m_FileByteEncoding != SystemByteEncoding::GetEncoding() );

	in_data >> header.dpxInfoHeader;
	in_data >> header.dpxSrcInfoHeader;

	if ( header.dpxFileHeader.dfIndHeaderLen > 0 )
	{
		in_data >> header.dpxFilmInfoHeader;
		in_data >> header.dpxTVInfoHeader;
	}

	if ( header.m_bNeedSwap )
	{
		//SwapBytes(header.dpxFileHeader.dfMagicNumber);
		SwapBytes( header.dpxFileHeader.dfOffBits );
		SwapBytes( header.dpxFileHeader.dfFileSize );
		SwapBytes( header.dpxFileHeader.dfDittoKey );
		SwapBytes( header.dpxFileHeader.dfGenHeaderLen );
		SwapBytes( header.dpxFileHeader.dfIndHeaderLen );
		SwapBytes( header.dpxFileHeader.dfUsrDefHeaderLen );
		SwapBytes( header.dpxFileHeader.dfEncryptionKey );

		SwapBytes( header.dpxInfoHeader.ihImageOrientation );
		SwapBytes( header.dpxInfoHeader.ihImageElCount );
		SwapBytes( header.dpxInfoHeader.ihPixelsPerLine );
		SwapBytes( header.dpxInfoHeader.ihLinesPerImageEl );

		if ( header.dpxInfoHeader.ihImageElCount > 8 )
		{
			header.dpxInfoHeader.ihImageElCount = 8;
			in_data.setstate( std::ios::failbit );
		}

		for ( i = 0; i < header.dpxInfoHeader.ihImageElCount; i++ )
		{
			SwapBytes( header.dpxInfoHeader.ihImageElements[i].ieDataSign );
			SwapBytes( header.dpxInfoHeader.ihImageElements[i].ieRefLowDataCodeVal );
			SwapBytes( header.dpxInfoHeader.ihImageElements[i].ieRefLowQuantity );
			SwapBytes( header.dpxInfoHeader.ihImageElements[i].ieRefHiDataCodeVal );
			SwapBytes( header.dpxInfoHeader.ihImageElements[i].ieRefHiQuality );
			SwapBytes( header.dpxInfoHeader.ihImageElements[i].iePacking );
			SwapBytes( header.dpxInfoHeader.ihImageElements[i].ieEncoding );
			SwapBytes( header.dpxInfoHeader.ihImageElements[i].ieOffTodata );
			SwapBytes( header.dpxInfoHeader.ihImageElements[i].ieEOLPadding );
			SwapBytes( header.dpxInfoHeader.ihImageElements[i].ieEOIPadding );
		}

		//SwapBytes(header.dpxSrcInfoHeader;
		SwapBytes( header.dpxSrcInfoHeader.ishXOffset );
		SwapBytes( header.dpxSrcInfoHeader.ishYOffset );
		SwapBytes( header.dpxSrcInfoHeader.ishXCenter );
		SwapBytes( header.dpxSrcInfoHeader.ishYCenter );
		SwapBytes( header.dpxSrcInfoHeader.ishXOrigSize );
		SwapBytes( header.dpxSrcInfoHeader.ishYOrigSize );
		for ( i = 0; i < 4; i++ )
			SwapBytes( header.dpxSrcInfoHeader.ishBorderValidity[i] );
		SwapBytes( header.dpxSrcInfoHeader.ishAspectRatio[0] );
		SwapBytes( header.dpxSrcInfoHeader.ishAspectRatio[1] );

		//SwapBytes(header.dpxFilmInfoHeader;
		SwapBytes( header.dpxFilmInfoHeader.fihFramePosInSeq );
		SwapBytes( header.dpxFilmInfoHeader.fihSeqLen );
		SwapBytes( header.dpxFilmInfoHeader.fihHeldCnt );
		SwapBytes( header.dpxFilmInfoHeader.fihOrigFrameRate );
		SwapBytes( header.dpxFilmInfoHeader.fihShutterAngle );

		//SwapBytes(header.dpxTVInfoHeader;
		SwapBytes( header.dpxTVInfoHeader.tvihTimeCode );
		SwapBytes( header.dpxTVInfoHeader.tvihUserBits );
		SwapBytes( header.dpxTVInfoHeader.tvihHSampRate );
		SwapBytes( header.dpxTVInfoHeader.tvihVSampRate );
		SwapBytes( header.dpxTVInfoHeader.tvihFrameSampRate );
		SwapBytes( header.dpxTVInfoHeader.tvihTOffset );
		SwapBytes( header.dpxTVInfoHeader.tvihGamma );
		SwapBytes( header.dpxTVInfoHeader.tvihBlackLvlCodeVal );
		SwapBytes( header.dpxTVInfoHeader.tvihBlackGain );
		SwapBytes( header.dpxTVInfoHeader.tvihBreakpoint );
		SwapBytes( header.dpxTVInfoHeader.tvihRefWhiteLvlCodeVal );
		SwapBytes( header.dpxTVInfoHeader.tvihIntegrationTime );

	}

	//verify header

	if ( header.dpxFileHeader.dfUsrDefHeaderLen == 0xFFFFFFFF )
	{
		header.dpxFileHeader.dfUsrDefHeaderLen = header.dpxUserDefInfoHeader.GetDataSize();
	}

	if ( ( header.dpxInfoHeader.GetDataSize() + header.dpxFileHeader.GetDataSize() + header.dpxSrcInfoHeader.GetDataSize() ) !=
		 header.dpxFileHeader.dfGenHeaderLen )
		 {
			 std::cerr << "Error in Dpx class: Generic section header length is incorrect" << std::endl;
	}
	else if ( ( header.dpxFileHeader.dfIndHeaderLen > 0 ) &&
		 ( header.dpxFilmInfoHeader.GetDataSize() + header.dpxTVInfoHeader.GetDataSize() ) !=
		 header.dpxFileHeader.dfIndHeaderLen )
		 {
#if defined(_DEBUG)
			 std::cerr << "Error in Dpx class: Industry specific header length is incorrect" << std::endl;
#endif
			 //header.dpxFileHeader.dfIndHeaderLen = header.dpxFilmInfoHeader.GetDataSize() + header.dpxTVInfoHeader.GetDataSize();
	}
	/* if ( ( header.dpxFileHeader.dfGenHeaderLen + header.dpxFileHeader.dfIndHeaderLen +
	header.dpxFileHeader.dfUsrDefHeaderLen ) != header.dpxFileHeader.dfOffBits ) {

	header.dpxFileHeader.dfUsrDefHeaderLen = header.dpxFileHeader.dfOffBits - header.dpxFileHeader.dfGenHeaderLen -
	header.dpxFileHeader.dfIndHeaderLen;

	#if defined(_DEBUG) std::cerr << "Error in header: sum of header lengths is different from offset" << std::endl; #endif } */

	header.dpxUserDefInfoHeader.udhSize = header.dpxFileHeader.dfUsrDefHeaderLen;

	if ( header.dpxFileHeader.dfUsrDefHeaderLen > 0 )
	{
		in_data >> header.dpxUserDefInfoHeader;
	}
	else
	{
		header.dpxUserDefInfoHeader.udhSize = 0;
	}

	//fix for header reding
	//in_data.seekg( header.dpxFileHeader.dfOffBits, std::ios::beg );

	return in_data;

}

ostream & operator << ( ostream & out_data, DPX_HEADER & header )
{
	bool bIndHeader = header.dpxFileHeader.dfIndHeaderLen > 0;
	bool bUserDefHeader = header.dpxFileHeader.dfUsrDefHeaderLen > 0;

	if ( header.dpxInfoHeader.ihImageElCount > 8 )
	{
		header.dpxInfoHeader.ihImageElCount = 8;
		out_data.setstate( std::ios::failbit );
		return out_data;
	}

	int i;

	if ( header.m_bNeedSwap )
	{
		//SwapBytes(header.dpxFileHeader.dfMagicNumber);
		SwapBytes( header.dpxFileHeader.dfOffBits );
		SwapBytes( header.dpxFileHeader.dfFileSize );
		SwapBytes( header.dpxFileHeader.dfDittoKey );
		SwapBytes( header.dpxFileHeader.dfGenHeaderLen );
		SwapBytes( header.dpxFileHeader.dfIndHeaderLen );
		SwapBytes( header.dpxFileHeader.dfUsrDefHeaderLen );
		SwapBytes( header.dpxFileHeader.dfEncryptionKey );

		SwapBytes( header.dpxInfoHeader.ihImageOrientation );



		for ( i = 0; i < header.dpxInfoHeader.ihImageElCount; i++ )
		{
			SwapBytes( header.dpxInfoHeader.ihImageElements[i].ieDataSign );
			SwapBytes( header.dpxInfoHeader.ihImageElements[i].ieRefLowDataCodeVal );
			SwapBytes( header.dpxInfoHeader.ihImageElements[i].ieRefLowQuantity );
			SwapBytes( header.dpxInfoHeader.ihImageElements[i].ieRefHiDataCodeVal );
			SwapBytes( header.dpxInfoHeader.ihImageElements[i].ieRefHiQuality );
			SwapBytes( header.dpxInfoHeader.ihImageElements[i].iePacking );
			SwapBytes( header.dpxInfoHeader.ihImageElements[i].ieEncoding );
			SwapBytes( header.dpxInfoHeader.ihImageElements[i].ieOffTodata );
			SwapBytes( header.dpxInfoHeader.ihImageElements[i].ieEOLPadding );
			SwapBytes( header.dpxInfoHeader.ihImageElements[i].ieEOIPadding );
		}

		SwapBytes( header.dpxInfoHeader.ihImageElCount );
		SwapBytes( header.dpxInfoHeader.ihPixelsPerLine );
		SwapBytes( header.dpxInfoHeader.ihLinesPerImageEl );

		//SwapBytes(header.dpxSrcInfoHeader;
		SwapBytes( header.dpxSrcInfoHeader.ishXOffset );
		SwapBytes( header.dpxSrcInfoHeader.ishYOffset );
		SwapBytes( header.dpxSrcInfoHeader.ishXCenter );
		SwapBytes( header.dpxSrcInfoHeader.ishYCenter );
		SwapBytes( header.dpxSrcInfoHeader.ishXOrigSize );
		SwapBytes( header.dpxSrcInfoHeader.ishYOrigSize );

		for ( i = 0; i < 4; i++ )
		{
			SwapBytes( header.dpxSrcInfoHeader.ishBorderValidity[i] );
		}

		SwapBytes( header.dpxSrcInfoHeader.ishAspectRatio[0] );
		SwapBytes( header.dpxSrcInfoHeader.ishAspectRatio[1] );

		//SwapBytes(header.dpxFilmInfoHeader;
		SwapBytes( header.dpxFilmInfoHeader.fihFramePosInSeq );
		SwapBytes( header.dpxFilmInfoHeader.fihSeqLen );
		SwapBytes( header.dpxFilmInfoHeader.fihHeldCnt );
		SwapBytes( header.dpxFilmInfoHeader.fihOrigFrameRate );
		SwapBytes( header.dpxFilmInfoHeader.fihShutterAngle );

		//SwapBytes(header.dpxTVInfoHeader;
		SwapBytes( header.dpxTVInfoHeader.tvihTimeCode );
		SwapBytes( header.dpxTVInfoHeader.tvihUserBits );
		SwapBytes( header.dpxTVInfoHeader.tvihHSampRate );
		SwapBytes( header.dpxTVInfoHeader.tvihVSampRate );
		SwapBytes( header.dpxTVInfoHeader.tvihFrameSampRate );
		SwapBytes( header.dpxTVInfoHeader.tvihTOffset );
		SwapBytes( header.dpxTVInfoHeader.tvihGamma );
		SwapBytes( header.dpxTVInfoHeader.tvihBlackLvlCodeVal );
		SwapBytes( header.dpxTVInfoHeader.tvihBlackGain );
		SwapBytes( header.dpxTVInfoHeader.tvihBreakpoint );
		SwapBytes( header.dpxTVInfoHeader.tvihRefWhiteLvlCodeVal );
		SwapBytes( header.dpxTVInfoHeader.tvihIntegrationTime );

	}

	out_data << header.dpxFileHeader;

	int nRet;
	if ( out_data.fail() )
	{
		nRet = 1;
	}

	out_data << header.dpxInfoHeader;
	if ( out_data.fail() )
	{
		nRet = 1;
	}

	out_data << header.dpxSrcInfoHeader;
	nRet = out_data.rdstate();

	if ( bIndHeader )
	{
		out_data << header.dpxFilmInfoHeader;
		out_data << header.dpxTVInfoHeader;
	}

	if ( bUserDefHeader )
	{
		header.dpxUserDefInfoHeader.udhSize = header.dpxFileHeader.dfUsrDefHeaderLen;
		out_data << header.dpxUserDefInfoHeader;
	}

	if ( header.m_bNeedSwap )
	{
		//SwapBytes(header.dpxFileHeader.dfMagicNumber);
		SwapBytes( header.dpxFileHeader.dfOffBits );
		SwapBytes( header.dpxFileHeader.dfFileSize );
		SwapBytes( header.dpxFileHeader.dfDittoKey );
		SwapBytes( header.dpxFileHeader.dfGenHeaderLen );
		SwapBytes( header.dpxFileHeader.dfIndHeaderLen );
		SwapBytes( header.dpxFileHeader.dfUsrDefHeaderLen );
		SwapBytes( header.dpxFileHeader.dfEncryptionKey );

		SwapBytes( header.dpxInfoHeader.ihImageOrientation );
		SwapBytes( header.dpxInfoHeader.ihImageElCount );
		SwapBytes( header.dpxInfoHeader.ihPixelsPerLine );
		SwapBytes( header.dpxInfoHeader.ihLinesPerImageEl );

		if ( header.dpxInfoHeader.ihImageElCount > 8 )
		{
			header.dpxInfoHeader.ihImageElCount = 8;
		}

		for ( i = 0; i < header.dpxInfoHeader.ihImageElCount; i++ )
		{
			SwapBytes( header.dpxInfoHeader.ihImageElements[i].ieDataSign );
			SwapBytes( header.dpxInfoHeader.ihImageElements[i].ieRefLowDataCodeVal );
			SwapBytes( header.dpxInfoHeader.ihImageElements[i].ieRefLowQuantity );
			SwapBytes( header.dpxInfoHeader.ihImageElements[i].ieRefHiDataCodeVal );
			SwapBytes( header.dpxInfoHeader.ihImageElements[i].ieRefHiQuality );
			SwapBytes( header.dpxInfoHeader.ihImageElements[i].iePacking );
			SwapBytes( header.dpxInfoHeader.ihImageElements[i].ieEncoding );
			SwapBytes( header.dpxInfoHeader.ihImageElements[i].ieOffTodata );
			SwapBytes( header.dpxInfoHeader.ihImageElements[i].ieEOLPadding );
			SwapBytes( header.dpxInfoHeader.ihImageElements[i].ieEOIPadding );
		}

		//SwapBytes(header.dpxSrcInfoHeader;
		SwapBytes( header.dpxSrcInfoHeader.ishXOffset );
		SwapBytes( header.dpxSrcInfoHeader.ishYOffset );
		SwapBytes( header.dpxSrcInfoHeader.ishXCenter );
		SwapBytes( header.dpxSrcInfoHeader.ishYCenter );
		SwapBytes( header.dpxSrcInfoHeader.ishXOrigSize );
		SwapBytes( header.dpxSrcInfoHeader.ishYOrigSize );
		for ( i = 0; i < 4; i++ )
			SwapBytes( header.dpxSrcInfoHeader.ishBorderValidity[i] );
		SwapBytes( header.dpxSrcInfoHeader.ishAspectRatio[0] );
		SwapBytes( header.dpxSrcInfoHeader.ishAspectRatio[1] );

		//SwapBytes(header.dpxFilmInfoHeader;
		SwapBytes( header.dpxFilmInfoHeader.fihFramePosInSeq );
		SwapBytes( header.dpxFilmInfoHeader.fihSeqLen );
		SwapBytes( header.dpxFilmInfoHeader.fihHeldCnt );
		SwapBytes( header.dpxFilmInfoHeader.fihOrigFrameRate );
		SwapBytes( header.dpxFilmInfoHeader.fihShutterAngle );

		//SwapBytes(header.dpxTVInfoHeader;
		SwapBytes( header.dpxTVInfoHeader.tvihTimeCode );
		SwapBytes( header.dpxTVInfoHeader.tvihUserBits );
		SwapBytes( header.dpxTVInfoHeader.tvihHSampRate );
		SwapBytes( header.dpxTVInfoHeader.tvihVSampRate );
		SwapBytes( header.dpxTVInfoHeader.tvihFrameSampRate );
		SwapBytes( header.dpxTVInfoHeader.tvihTOffset );
		SwapBytes( header.dpxTVInfoHeader.tvihGamma );
		SwapBytes( header.dpxTVInfoHeader.tvihBlackLvlCodeVal );
		SwapBytes( header.dpxTVInfoHeader.tvihBlackGain );
		SwapBytes( header.dpxTVInfoHeader.tvihBreakpoint );
		SwapBytes( header.dpxTVInfoHeader.tvihRefWhiteLvlCodeVal );
		SwapBytes( header.dpxTVInfoHeader.tvihIntegrationTime );
	}

	return out_data;
}




