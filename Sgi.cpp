/* (c) Copyright 2003, DALSA Corp.
 *
 * Sgi.cpp
 *
 * Description:
 *    Implementation for SGI file header class
 *
 * Created by: Brad Vrabete
 * Date: March 3, 2003
 *
 * Revision history:
 *
 * $Log: Sgi.cpp  $
 * Revision 1.3 2005/03/03 15:26:47EST vrabete 
 * When saving the header, all the header values where big endian. Fixed
 * Revision 1.2 2005/02/24 15:33:48GMT-05:00 vrabete
 * Fixed the header: SGI files are stored in big endian format
 * Revision 1.1 2004/07/22 15:25:51GMT-05:00 vrabete
 * Initial revision
 * Member added to project d:/MKS_Projects/Digital_Cinema/DC_image_proc/CinePIX/FileFormats/project.pj
 *
 */

#include "Sgi.h"


ostream& operator <<(ostream& out_data, SGI_HEADER& sh)
{
	//SGI files are saved as big endian
	sh.m_bNeedSwap = SystemByteEncoding::GetEncoding() == SystemByteEncoding::beLittleEndian;

	sh.Magic = 474;

	if (sh.m_bNeedSwap)
	{
		SwapBytes(sh.Magic);
		SwapBytes(sh.Dimension);
		SwapBytes(sh.XSize);
		SwapBytes(sh.YSize);
		SwapBytes(sh.ZSize);
		SwapBytes(sh.PixMin);
		SwapBytes(sh.PixMax);
		SwapBytes(sh.ColorMap);
	}

	out_data.write(reinterpret_cast<const char*>(&sh.Magic), sh.m_nDataSize);

	//reverse swapping

	if (sh.m_bNeedSwap)
	{
		SwapBytes(sh.Magic);
		SwapBytes(sh.Dimension);
		SwapBytes(sh.XSize);
		SwapBytes(sh.YSize);
		SwapBytes(sh.ZSize);
		SwapBytes(sh.PixMin);
		SwapBytes(sh.PixMax);
		SwapBytes(sh.ColorMap);
	}


	return out_data;
}

istream& operator >>(istream& in_data, SGI_HEADER& sh)
{
	in_data.read(reinterpret_cast<char*>(&sh.Magic), sh.m_nDataSize);

	//SGI files are saved as big endian
	sh.m_bNeedSwap = SystemByteEncoding::GetEncoding() == SystemByteEncoding::beLittleEndian;

	if (sh.m_bNeedSwap)
	{
		SwapBytes(sh.Magic);
		SwapBytes(sh.Dimension);
		SwapBytes(sh.XSize);
		SwapBytes(sh.YSize);
		SwapBytes(sh.ZSize);
		SwapBytes(sh.PixMin);
		SwapBytes(sh.PixMax);
		SwapBytes(sh.ColorMap);
	}

	if (sh.Storage != 0)
	{
		cerr << "Canot read compressed images!" << endl;
		in_data.setstate(ios::failbit);
	}

	return in_data;
}
