/* (c) Copyright 2005, DALSA Corp.
*
* ByteEncoding.h
*
* Description:
*    Classes and functions used for conversion between Big Endian values and
*    Little Endian values
*
* Created by: Brad Vrabete
* Date: January 18, 2005
*
* Revision history:
*
* $Log: ByteEncoding.h  $
* Revision 1.4 2005/02/28 18:00:36EST vrabete 
* gcc/Linux errors
* Revision 1.3 2005/02/24 14:21:22GMT-05:00 vrabete
* Prevents multiple declaration of this class
* Revision 1.2 2005/02/22 13:13:59EST vrabete
* Static members
* Revision 1.1 2005/01/18 17:38:42EST vrabete
* Initial revision
* Member added to project d:/MKS_Projects/Digital_Cinema/DC_image_proc/CinePIX/FileFormats/project.pj
*/

#if !defined(__BYTE_ENCODING_H__)
#define __BYTE_ENCODING_H__

#include <stdlib.h>

class SystemByteEncoding
{
public:
	enum ByteEncoding{beBigEndian, beLittleEndian};

protected:
	typedef union
	{
		unsigned char m_char[4];
		unsigned int m_short;
	} _helper;

	static _helper m_uData;

	static ByteEncoding m_ByteEncoding;

public:
	static ByteEncoding GetEncoding(void ) { return m_ByteEncoding; }
};

template <class T>
T SwapBytes( T& value)
{
	register unsigned char *pe, *ps = reinterpret_cast<unsigned char*>(&value);
	register unsigned char c;
	register size_t s = (sizeof (T));

	pe = ps + s - 1;
	for (size_t i = s/2; i > 0; i--)
	{
		c = *ps;
		*ps = *pe;
		*pe = c;

		ps++; pe--;
	}

	return value;
}

inline unsigned short SwapBytes( unsigned short& value )
{
	register unsigned char *p = reinterpret_cast<unsigned char*>(&value);
	register unsigned char c = p[0];
	p[0] = p[1];
	p[1] = c;
	return value;
}

inline unsigned char SwapBytes( unsigned char& value )
{
	return value;
}

inline char SwapBytes( char& value )
{
	return value;
}

#endif //__BYTE_ENCODING_H__
