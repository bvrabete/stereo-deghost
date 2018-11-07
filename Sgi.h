/*
 * Sgi.h
 *
 * Description:
 *    Implementation for SGI file header class
 *
 * Created by: Brad Vrabete
 * Date: March 3, 2003
 *
 * Revision history:
 *
 * $Log: Sgi.h  $
 * Revision 1.4 2005/03/01 14:17:21EST vrabete 
 * Fixed error in calculating header size
 * Revision 1.3 2005/02/28 17:13:09EST vrabete
 * Pragma directive fixed
 * Revision 1.2 2005/02/24 15:30:40GMT-05:00 vrabete
 * Fixed the header: SGI files are stored in big endian format
 * Revision 1.1 2004/07/22 15:25:52GMT-05:00 vrabete
 * Initial revision
 * 
 *
 */

#if !defined (__SGI_FF_H__)
#define __SGI_FF_H__

#include <iostream>

#include "ByteEncoding.h"

using namespace std;

#pragma pack(push, 1)

//#pragma pack(1)

class SGI_HEADER
{
public:
	uint16_t Magic;         // IRIS image file magic number
	uint8_t  Storage;       // Storage format: 0 uncompressed, 1 compressed
	uint8_t  BPC;           // Number of bytes per pixel channel
	uint16_t Dimension;     // Number of dimensions
	uint16_t XSize;         // X size in pixels
	uint16_t YSize;         // Y size in pixels
	uint16_t ZSize;         // Number of color channels
	uint32_t PixMin;        // Minimum pixel value
	uint32_t PixMax;        // Maximum pixel value
	uint8_t  Dummy1[4];     // Ignored
	uint8_t  ImageName[80]; // Image name
	uint32_t ColorMap;      // Colormap ID
	uint8_t  Dummy2[404];   // Ignored

protected:

	SystemByteEncoding::ByteEncoding m_FileByteEncoding;
	bool m_bNeedSwap;
	size_t m_nDataSize;

public:

	SGI_HEADER(void)
	{
		Magic     = 474;
		Storage   = 0;
		BPC       = 0;
		Dimension = 0;
		XSize     = 0;
		YSize     = 0;
		ZSize     = 0;
		PixMin    = 0;
		PixMax    = 0;
		ColorMap  = 0;

		memset(Dummy1,    0, sizeof Dummy1);
		memset(ImageName, 0, sizeof ImageName);
		memset(Dummy2,    0, sizeof Dummy2);

		m_nDataSize = sizeof Magic + sizeof Storage + sizeof BPC + sizeof Dimension + sizeof XSize + sizeof YSize +
			sizeof ZSize + sizeof PixMin + sizeof PixMax + sizeof Dummy1 + sizeof ImageName + sizeof ColorMap + sizeof Dummy2;
	}

	/* After reading a header from disk, tells if the bytes have to be swaped */
	bool ByteSwapNeeded(void) { return m_bNeedSwap; }

	friend ostream& operator <<(ostream& out_data, SGI_HEADER& sh);
	friend istream& operator >>(istream& in_data , SGI_HEADER& sh);
};

#pragma pack(pop)

#endif //#if !defined (__SGI_FF_H__)
