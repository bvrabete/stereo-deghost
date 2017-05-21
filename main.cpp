#ifdef __BORLANDC__
#pragma argsused
#endif

#if defined (__linux__) || defined(__MINGW32_VERSION)
#define __UNIX_CMD_LINE__
#pragma message ("UNIX cmd line")
#endif


#include <math.h>
#include <fstream>
#include <list>
#include <string>

#include "FileHelper.h"
#include "Dpx.h"
#include "Sgi.h"

#if defined(_Windows)

#if defined(__BORLANDC__)
#include <dir.h>
#else
#if defined(_MSC_VER)
#include <io.h>
#else
#include <dirent.h>
#endif

struct ffblk : public _finddata_t
{
#define ff_name name
	int fsId;
};



inline int findfirst( const char * path, ffblk * fb, int attr )
{
	//_finddata_t fd = *fb;
	fb->attrib = attr;
	fb->fsId = _findfirst( path, fb );

	return ( fb->fsId != 0 ? 0 : 1 );
}

inline int findnext( ffblk * fb )
{
	//_finddata_t fd = *fb;
	return _findnext( fb->fsId, fb );
}

inline int findclose( ffblk * fb )
{
	return _findclose( fb->fsId );
}

#endif
#endif


template < typename T >
T GetMaxValue( int nBitCount = 0 )
{

	if ( nBitCount == 0 )
	{
		nBitCount = sizeof( T ) * 8;
	}

	T nMaxVal = 0;
	T val = 1;

	for ( int i = 0; i < nBitCount; i++ )
	{
		nMaxVal |= val;
		val <<= 1;
	}

	return nMaxVal;
}

template < typename T >
int makeGammaLUT( double gamma, T * & pBuffer, unsigned long maxval = 0 )
{
	static T nMaxVal;
	if ( maxval == 0 )
	{

		nMaxVal = static_cast < T > ( GetMaxValue < T > () );
	}
	else
	{
		nMaxVal = maxval;
	}

	unsigned long i;
	unsigned long size = nMaxVal + 1;
	pBuffer = new T[size];

	if ( pBuffer == 0 )
	{
		return 1;
	}

	T * p = pBuffer;

	for ( i = 0; i < size; i++ )
	{
		* p = static_cast < T > ( pow( i * 1.0 / ( nMaxVal ), 1 / gamma ) * ( nMaxVal ) );
		p++;
	}

	return 0;
}

template < typename T >
int makeUnGammaLUT( double gamma, T * & pBuffer, unsigned long maxval = 0 )
{
	static T nMaxVal;
	if ( maxval == 0 )
	{

		nMaxVal = static_cast < T > ( GetMaxValue < T > () );
	}
	else
	{
		nMaxVal = maxval;
	}


	unsigned long i;
	unsigned long size = nMaxVal + 1;
	pBuffer = new T[size];


	if ( pBuffer == 0 )
	{
		return 1;
	}


	T * p = pBuffer;

	for ( i = 0; i < size; i++ )
	{
		* p = static_cast < T > ( pow( ( i * 1.0 ) / ( nMaxVal ), gamma ) * ( nMaxVal ) );
		p++;
	}

	return 0;
}

template < typename T, typename F >
int convertBuffer( F * inBuff, T * outBuffer, unsigned int width, unsigned int height, unsigned char components_count )
{
	unsigned int i, j;
	unsigned char k;


	F * pIn = inBuff;
	T * pOut = outBuffer;

	for ( i = 0; i < height; i++ )
	{
		for ( j = 0; j < width; j++ )
		{
			for ( k = 0; k < components_count; k++ )
			{
				* pOut = static_cast < T > ( * pIn );
				pIn++;
				pOut++;
			}
		}
	}

	return 0;

}


template < typename T, typename F >
int linear2gamma( F * inBuff, T * outBuffer, T * pGammaLUT, unsigned int width, unsigned int height,
	 unsigned char components_count )
	 {
		 //static T nMaxVal = GetMaxValue < T > ();
		 unsigned int i, j;
		 unsigned char k;

		 F * pIn = inBuff;
		 T * pOut = outBuffer;

		 for ( i = 0; i < height; i++ )
		 {
			 for ( j = 0; j < width; j++ )
			 {
				 for ( k = 0; k < components_count; k++ )
				 {
					 * pOut = pGammaLUT[static_cast < T > ( * pIn )];
					 pIn++;
					 pOut++;
				 }
			 }
		 }

		 return 0;
}


template < typename T, typename F >
int gamma2linear( T * inBuff, F * outBuffer, T * pUnGammaLUT, unsigned int width, unsigned int height,
	 unsigned char components_count )
	 {
		 //static T nMaxVal = GetMaxValue < T > ();

		 T * pIn = inBuff;
		 F * pOut = outBuffer;

		 unsigned int i, j;
		 unsigned char k;
		 for ( i = 0; i < height; i++ )
		 {
			 for ( j = 0; j < width; j++ )
			 {
				 for ( k = 0; k < components_count; k++ )
				 {
					 * pOut = static_cast < F > ( pUnGammaLUT[* pIn] );
					 pIn++;
					 pOut++;
				 }
			 }
		 }

		 return 0;

}

template < typename F >
void computePair( F & vLeft, F & vRight, double dWF )
{
	register F dLeft, dRight;

	dLeft = vLeft;
	dRight = vRight;

	vLeft = ( dLeft - dRight * dWF );

	if ( vLeft < 0 )
	{
		vLeft = 0;
	}

	vRight = ( dRight - dLeft * dWF );

	if ( vRight < 0 )
	{
		vRight = 0;
	}

}

template < typename F >
int combineImages( F * pLeft, F * pRight, unsigned int width, unsigned int height, unsigned char components_count,
	 double * pWF, bool bInterlaced = true, bool bAlphaChannelFirst = false )
	 {

		 F * pL = pLeft;
		 F * pR = pRight;

		 register unsigned int i, j, k, nStep, nStartComp, nEndComp;
		 unsigned int nOffsets[3];

		 nOffsets[0] = 0;

		 if ( components_count == 4 )
		 {
			 if ( bAlphaChannelFirst )
			 {
				 nStartComp = 1;
				 nEndComp = components_count;
			 }
			 else
			 {
				 nStartComp = 0;
				 nEndComp = 3;
			 }
		 }
		 else
		 {
			 nStartComp = 0;
			 nEndComp = components_count;
		 }


		 if ( bInterlaced )
		 {
			 //RGBRGBRGB ...
			 nOffsets[1] = 1;
			 nStep = components_count;
		 }
		 else
		 {
			 nOffsets[1] = width * height;
			 nStep = 1;
		 }

		 nOffsets[2] = nOffsets[1] * 2;

		 for ( i = 0; i < height; i++ )
		 {
			 for ( j = 0; j < width; j++ )
			 {

				 pL += nStartComp;
				 pR += nStartComp;

				 for ( k = nStartComp; k < nEndComp; k++ )
				 {
					 computePair( pL[nOffsets[k]], pR[nOffsets[k]], pWF[k] );
				 }

				 pL += nStep;
				 pR += nStep;

			 }
		 }

		 return 0;
}

typedef std::list < std::string > FileNamesList;

#if defined(_Windows)
inline int strcasecmp( const char * a, const char * b )
{
	return strcmp( a, b );
}



#endif


struct CmdLineParams
{
	unsigned nParamFlags;
	FileNamesList LFileList;
	FileNamesList RFileList;
	unsigned int nImgWidth;
	unsigned int nImgHeight;
	unsigned int nOutImgWidth;
	unsigned int nOutImgHeight;
	double dGamma;
	double dWF[3];

	std::string sInDir;
	std::string sLOutDir;
	std::string sROutDir;

	CmdLineParams( void )
	{
		LFileList.clear();
		RFileList.clear();
		nParamFlags = 0;
		nImgWidth = 0;
		nImgHeight = 0;
		nOutImgWidth = 0;
		nOutImgHeight = 0;
		dWF[0] = dWF[1] = dWF[2] = 0;
		dGamma = 1.0;
		sInDir.clear();
		sLOutDir.clear();
		sROutDir.clear();
	}
};



void ProcessCmdLine( int argc, char * * argv, CmdLineParams & params )
{
	using namespace DSFileRoutines;
	using std::cerr;
	using std::endl;

	std::string sSearchPath;

	try
	{
		//! parse command line
		for ( int i = 1; i < argc; i++ )
		{
			if ( ( argv[i] [0] == '-' ) )
			{
				if ( argc <= ( i + 1 ) )
				{
					cerr << endl << "Error: No value for parameter " << argv[i] <<
						 ". (Maybe missing space between parameter and value?)" << endl;
					break;
				}
				else if ( strlen( argv[i] ) > 3 )
				{
					cerr << endl << "Error: Incorrect parameter " << argv[i] << endl;
					break;
				}
				else
				{
					switch ( argv[i] [1] )
					{
						case 'i':	//input files
							sSearchPath = argv[i + 1];

#if defined (__UNIX_CMD_LINE__)
							//build the file path
							for ( int j = ( i + 1 ); j < argc; j++ )
							{
								if ( argv[j] [0] == '-' )
								{
									break;
								}

								params.filelist.insert( params.filelist.end(), argv[j] );
							}
#endif
							params.nParamFlags |= 0x1;
							i++;
							break;

						case 'g':	// gamma
							params.dGamma = atof( argv[i + 1] );
							params.nParamFlags |= 0x2;
							i++;
							break;

						case 'f':	//weigh fact
							params.dWF[0] = atof( argv[i + 1] );
							if ( argc > ( i + 2 ) )
							{
								if ( argv[i + 2] [0] != '-' )	// 3 values
								{
									params.dWF[1] = atof( argv[i + 2] );

									if ( ( argc < i + 3 ) || ( argv[i + 3] [0] == '-' ) )
									{
										cerr << "The third weigh factor is missing" << endl;
									}
									else
									{
										params.dWF[2] = atof( argv[i + 3] );
										params.nParamFlags |= 0x4;
									}
								}
								else	//only one value
								{
									params.dWF[2] = params.dWF[1] = params.dWF[0];
									params.nParamFlags |= 0x4;
									i++;
								}
							}
							else	//if ( argv[i + 2] [0] != '-' )		 //only one value
							{
								params.dWF[2] = params.dWF[1] = params.dWF[0];
								params.nParamFlags |= 0x4;
								i++;
							}
							break;

						case 'o':	//output directory
							switch ( argv[i] [2] )
							{
								case 'l':
								case 'L':
									params.sLOutDir = argv[i + 1];
									params.nParamFlags |= 0x8;
									break;

								case 'r':
								case 'R':
									params.sROutDir = argv[i + 1];
									params.nParamFlags |= 0x10;
									break;

								default:
									cerr << "Unknown parameter: " << argv[i] << endl;
							}

							i++;
							break;

						default:
							cerr << "Unknown parameter " << argv[i + 1] << endl;

					}	//end switch
				}	// end else
			}
		}
	}



	catch ( ... )
	{
		params.nParamFlags = 0;
	}



	if ( params.nParamFlags & 0x1 != 0x1 )
	{
		return;
	}

	params.sInDir = GetFilePath( sSearchPath );



	if ( params.sLOutDir.empty() )
	{
		params.sLOutDir = params.sInDir;
	}

	if ( params.sROutDir.empty() )
	{
		params.sROutDir = params.sInDir;
	}

	IncludeTPDelimiter( params.sInDir );
	IncludeTPDelimiter( params.sLOutDir );
	IncludeTPDelimiter( params.sROutDir );

#if !defined(__UNIX_CMD_LINE__)
	params.LFileList.clear();
	params.RFileList.clear();

	std::string sFileName;

	ffblk sr;

	memset( & sr, 0, sizeof sr );

	int Attr = 0;

	if ( findfirst( sSearchPath.data(), & sr, Attr ) != 0 )
	{
		cerr << "No input files files found. Incorrect pattern " << sSearchPath << endl;
		params.nParamFlags = 0;
	}
	else
	{
		//build file list

		do
		{
			sFileName = params.sInDir + sr.ff_name;

			if ( sFileName.find( "_L_" ) != -1 || sFileName.find( "_l_" ) != -1 )
			{
				params.LFileList.insert( params.LFileList.end(), sFileName );
			}
			else if ( sFileName.find( "_R_" ) != -1 || sFileName.find( "_r_" ) != -1 )
			{
				params.RFileList.insert( params.RFileList.end(), sFileName );
			}
		}
		while ( findnext( & sr ) == 0 );

		findclose( & sr );

		if ( params.RFileList.size() != params.LFileList.size() )
		{
			cerr << "The number of left files (" << params.LFileList.size();
			cerr << ") is different than the number of right files (" << params.LFileList.size() << ")" << endl;
			params.nParamFlags = 0;
		}
		else if ( params.RFileList.size() == 0 )
		{
			cerr << "No file has been found" << endl;
			params.nParamFlags = 0;
		}
	}
#endif
}



void usage( void )
{
	using std::cerr;
	using std::endl;

	cerr << endl << "Usage:" << endl << endl;
	cerr << "3DProcess -i in_file_name_pattern ";
	cerr << "-g gamma -f weigh_factor_r [weigh_factor_g weigh_factor_b] ";
	cerr << "[-ol output_directory_for_left_files]" << endl;
	cerr << "[-or output_directory_for_right_files]" << endl << endl;
	cerr << "\t- in_file_name_pattern specifies the files to be processed. ";
	cerr << "The files are assumed to be <file_pattern>_l.sgi and <file_pattern>_r.sgi" << endl << endl;
	//cerr << "\t- gamma";
	cerr << "\t- weigh_factor: one value (equal for all components) or three values" << endl << endl;
	cerr << "\t- output_file_name (optional). Specifies the output directory. ";
	cerr << "Default is directory for input files. " << endl << endl;
	cerr << "\t- Output file name will be <original_file_name>_p.sgi" << endl << endl;
}



int main( int argc, char * argv[] )
{
	unsigned char * pLInBuffer, * pRInBuffer;
	unsigned char * pGammaLUT, * pUnGammaLUT;

	double * pLOutBuffer, * pROutBuffer;

	unsigned int nWidth  = 1920;
	unsigned int nHeight = 1080;
	unsigned char nBPC   = 1;

	unsigned int nPixelCount = nWidth * nHeight;

	double gamma = 2.6;

	unsigned char i, compCount;

	SGI_HEADER sgiHeader;
	DPX_HEADER dpxHeader;

	fstream lFile, rFile;

	int nRet;

	string in_file_path;
	string in_L_file_name;
	string in_R_file_name;
	string out_L_file_path;
	string out_R_file_path;
	string out_L_file_name;
	string out_R_file_name;

	CmdLineParams params;

	ProcessCmdLine( argc, argv, params );

	if ( ( params.nParamFlags & 0x7 ) != 0x7 )
	{
		cerr << "Incorrect command line parameters" << endl;
		usage();
		return 100;
	}

	gamma = params.dGamma;

	bool bHasGamma = ( gamma != 1.0 );

	in_file_path = params.sInDir;
	out_L_file_path = params.sLOutDir;
	out_R_file_path = params.sROutDir;

	using namespace DSFileRoutines;

	if ( !DirectoryExists( GetFilePath( out_L_file_path ).data() ) )
	{
		cerr << "Incorrect output directory " << out_L_file_path << endl;
		return 40;
	}

	if ( !DirectoryExists( GetFilePath( out_R_file_path ).data() ) )
	{
		cerr << "Incorrect output directory " << out_R_file_path << endl;
		return 40;
	}

	pLInBuffer = pRInBuffer = NULL;
	pLOutBuffer = pROutBuffer = NULL;

	FileNamesList::const_iterator l_iterator = params.LFileList.begin();
	FileNamesList::const_iterator r_iterator = params.RFileList.begin();

	if ( l_iterator != params.LFileList.end() )
	{
		in_L_file_name = ( * l_iterator ).data();
		lFile.open( in_L_file_name.c_str(), ios::in | ios::out | ios::binary );
	}

	string fileExt( GetFileExt( in_L_file_name ) );
	string::iterator it = fileExt.begin();

	while ( it != fileExt.end() )
	{
#if defined(_MSC_VER)
		* it = tolower( * it );
#else
		* it = std::tolower( * it );
#endif
		it++;
	}


	bool bSwap;
	bool bInterlaced, bAlphaChannelFirst;
	unsigned short nBitDepth;
	unsigned int nMaxVal;

	if ( lFile.is_open() )
	{
		if ( fileExt == "dpx" )
		{
			lFile >> dpxHeader;
			nRet = lFile.rdstate();

			bInterlaced = true;
			bSwap = dpxHeader.ByteSwapNeeded();

			nWidth = dpxHeader.dpxInfoHeader.ihPixelsPerLine;
			nHeight = dpxHeader.dpxInfoHeader.ihLinesPerImageEl;

			if ( dpxHeader.dpxInfoHeader.ihImageElements[0].ieDescriptor < 50 )
			{
				compCount = 1;
			}
			else if ( dpxHeader.dpxInfoHeader.ihImageElements[0].ieDescriptor == 50 )
			{
				compCount = 3;
			}
			else if ( dpxHeader.dpxInfoHeader.ihImageElements[0].ieDescriptor == 51 &&
				 dpxHeader.dpxInfoHeader.ihImageElements[0].ieDescriptor == 52 )
				 {
					 compCount = 4;
					 bAlphaChannelFirst = ( dpxHeader.dpxInfoHeader.ihImageElements[0].ieDescriptor == 52 );
			}
			else
			{
				compCount = 3;
				std::cerr << "This descriptor type is not supported yet" << endl;
			}

			nBitDepth = dpxHeader.dpxInfoHeader.ihImageElements[0].ieBitDepth;

			switch ( nBitDepth )
			{
				case 8:
					nBPC = 1;
					break;

				case 10:
#if defined(__12_bit__)
					nBitDepth = 12;
#endif
				case 12:
				case 16:
					nBPC = 2;
					break;

				default:
					std::cerr << "This bit depth for DPX files is not supported yet" << endl;
			}
		}
		else if ( fileExt == "sgi" || fileExt == "rgb" )
		{
			lFile >> sgiHeader;
			nRet = lFile.rdstate();

			bInterlaced = true;
			bSwap = sgiHeader.ByteSwapNeeded();

			if ( sgiHeader.Storage != 0 )
			{
				cerr << "Cannot read sgi images stored using run length encoding." << endl;
				lFile.close();
				return 50;
			}

			nWidth = sgiHeader.XSize;
			nHeight = sgiHeader.YSize;
			compCount = sgiHeader.ZSize;
			nBPC = sgiHeader.BPC;

			nBitDepth = nBPC << 3;

			bAlphaChannelFirst = false;
		}
		else
		{
			cerr << "This file type is not supported" << endl;
		}

		nMaxVal = GetMaxValue < unsigned int > ( nBitDepth );

#if defined(__12_bit__)
		nBitDepth = 10;
#endif

		if ( bHasGamma )
		{
			//Build LUT's
			switch ( nBPC )
			{
				case 1:

					if ( !makeGammaLUT < unsigned char > ( gamma, pGammaLUT, nMaxVal ) )
					{
						if ( makeUnGammaLUT < unsigned char > ( gamma, pUnGammaLUT, nMaxVal ) )
						{
							cerr << "Error building LUT's " << endl;
							delete[] pGammaLUT;
							return 60;
						}
					}
					else
					{
						cerr << "Error building LUT's " << endl;
						return 60;
					}

					break;

				case 2:
					if ( !makeGammaLUT < unsigned short > ( gamma, reinterpret_cast < unsigned short * > ( pGammaLUT ), nMaxVal ) )
					{
						if ( makeUnGammaLUT < unsigned short > ( gamma, reinterpret_cast < unsigned short * > ( pUnGammaLUT ), nMaxVal ) )
						{
							cerr << "Error building LUT's " << endl;
							delete[] pGammaLUT;
							return 60;
						}
					}
					else
					{
						cerr << "Error building LUT's " << endl;
						return 60;
					}

					break;

				default:
					cerr << "Incorrect file type: must be either 8 or 16 bit SGI file" << endl;
					return 70;
			}
		}
		else
		{
			pGammaLUT = pUnGammaLUT = 0;
		}

		nPixelCount = nWidth * nHeight;

		pLInBuffer = new unsigned char[nPixelCount * compCount * nBPC];
		pRInBuffer = new unsigned char[nPixelCount * compCount * nBPC];

		pLOutBuffer = new double[nPixelCount * compCount];
		pROutBuffer = new double[nPixelCount * compCount];

		lFile.close();
		lFile.clear();
	}
	else
	{
		cerr << "Could not open file " << in_L_file_name << endl;
		return 50;
	}

	std::string sNewExt( "_p." );
	sNewExt.append( fileExt );

	while ( l_iterator != params.LFileList.end() )
	{
		in_L_file_name = ( * l_iterator ).data();
		in_R_file_name = ( * r_iterator ).data();

		l_iterator++; r_iterator++;

		out_L_file_name = out_L_file_path + GetFileName( in_L_file_name );
		out_L_file_name = ReplaceFileExt( out_L_file_name, sNewExt.c_str() );

		out_R_file_name = out_R_file_path + GetFileName( in_R_file_name );
		out_R_file_name = ReplaceFileExt( out_R_file_name, sNewExt.c_str() );

		lFile.open( in_L_file_name.c_str(), ios::in | ios::binary );
		rFile.open( in_R_file_name.c_str(), ios::in | ios::binary );


		bool bEqualFileSize;
		int nFileSize;
		unsigned int i, j, k;

		if ( lFile.is_open() )
		{
			if ( rFile.is_open() )
			{
				if ( fileExt == "dpx" )
				{
					bInterlaced = true;

					lFile >> dpxHeader;
					nRet = lFile.rdstate();

					bEqualFileSize = ( dpxHeader.dpxInfoHeader.ihImageElements[0].ieDescriptor < 50 && compCount == 1 ) ||
						 ( dpxHeader.dpxInfoHeader.ihImageElements[0].ieDescriptor == 50 && compCount == 3 ) ||
						 ( ( dpxHeader.dpxInfoHeader.ihImageElements[0].ieDescriptor == 51 ||
						 dpxHeader.dpxInfoHeader.ihImageElements[0].ieDescriptor == 52 ) && compCount == 4 );

					bEqualFileSize &= ( ( nWidth == dpxHeader.dpxInfoHeader.ihPixelsPerLine ) &&
						 ( nHeight == dpxHeader.dpxInfoHeader.ihLinesPerImageEl ) );

					bEqualFileSize &= ( ( nBPC == 1 && dpxHeader.dpxInfoHeader.ihImageElements[0].ieBitDepth == 8 ) ||
						 ( nBPC == 2 && ( dpxHeader.dpxInfoHeader.ihImageElements[0].ieBitDepth >= 10 &&
						 dpxHeader.dpxInfoHeader.ihImageElements[0].ieBitDepth <= 16 ) ) );

					if ( bEqualFileSize )
					{
						rFile >> dpxHeader;
						nRet = rFile.rdstate();

						bEqualFileSize = ( dpxHeader.dpxInfoHeader.ihImageElements[0].ieDescriptor < 50 && compCount == 1 ) ||
							 ( dpxHeader.dpxInfoHeader.ihImageElements[0].ieDescriptor == 50 && compCount == 3 ) ||
							 ( ( dpxHeader.dpxInfoHeader.ihImageElements[0].ieDescriptor == 51 ||
							 dpxHeader.dpxInfoHeader.ihImageElements[0].ieDescriptor == 52 ) && compCount == 4 );

						bEqualFileSize &= ( ( nWidth == dpxHeader.dpxInfoHeader.ihPixelsPerLine ) &&
							 ( nHeight == dpxHeader.dpxInfoHeader.ihLinesPerImageEl ) );

						bEqualFileSize &= ( ( nBPC == 1 && dpxHeader.dpxInfoHeader.ihImageElements[0].ieBitDepth == 8 ) ||
							 ( nBPC == 2 && ( dpxHeader.dpxInfoHeader.ihImageElements[0].ieBitDepth >= 10 &&
							 dpxHeader.dpxInfoHeader.ihImageElements[0].ieBitDepth <= 16 ) ) );


						if ( bEqualFileSize )
						{
							//read the data from files

							lFile.read( reinterpret_cast < char * > ( pLOutBuffer ),
								 dpxHeader.dpxFileHeader.dfFileSize - dpxHeader.dpxFileHeader.dfOffBits );
							nRet = lFile.rdstate();

							rFile.read( reinterpret_cast < char * > ( pROutBuffer ),
								 dpxHeader.dpxFileHeader.dfFileSize - dpxHeader.dpxFileHeader.dfOffBits );
							nRet = rFile.rdstate();



							unsigned short * pLDest = reinterpret_cast < unsigned short * > ( pLInBuffer );
							unsigned short * pRDest = reinterpret_cast < unsigned short * > ( pRInBuffer );


							nBitDepth = dpxHeader.dpxInfoHeader.ihImageElements[0].ieBitDepth;

							switch ( nBitDepth )
							{
								case 8:
								case 16:

									memcpy( pLOutBuffer, pLInBuffer, nWidth * nHeight * compCount * nBPC );
									memcpy( pROutBuffer, pRInBuffer, nWidth * nHeight * compCount * nBPC );

									if ( bSwap && dpxHeader.dpxInfoHeader.ihImageElements[0].ieBitDepth == 16 )
									{
										// Change byte order to the current machine's one

										for ( unsigned int i = 0; i < nWidth * nHeight * compCount; i++ )
										{
											SwapBytes( * pLDest );
											SwapBytes( * pRDest );
											pLDest++;
											pRDest++;
										}
									}

									break;

								case 10:
									{

										unsigned int * pLSrc    = reinterpret_cast < unsigned int * > ( pLOutBuffer );
										unsigned int * pRSrc    = reinterpret_cast < unsigned int * > ( pROutBuffer );
										unsigned int nLineLoops = ( dpxHeader.dpxInfoHeader.ihPixelsPerLine * compCount ) / 3;

										switch ( dpxHeader.dpxInfoHeader.ihImageElements[0].iePacking )
										{
											//case 0:
											//break;

											case 1:
												for ( int iecnt = 0; iecnt < dpxHeader.dpxInfoHeader.ihImageElCount; iecnt++ )
												{
													for ( i = 0; i < dpxHeader.dpxInfoHeader.ihLinesPerImageEl; i++ )
													{
														for ( j = 0; j < nLineLoops; j++ )
														{
															if ( bSwap )
															{
																SwapBytes( pLSrc[0] );
																SwapBytes( pRSrc[0] );
															}

															pLSrc[0] >>= 2;
															pLDest[2] = pLSrc[0] & 0x3FF;

															pLSrc[0] >>= 10;
															pLDest[1] = pLSrc[0] & 0x3FF;

															pLSrc[0] >>= 10;
															pLDest[0] = pLSrc[0] & 0x3FF;

															pRSrc[0] >>= 2;
															pRDest[2] = pRSrc[0] & 0x3FF;

															pRSrc[0] >>= 10;
															pRDest[1] = pRSrc[0] & 0x3FF;

															pRSrc[0] >>= 10;
															pRDest[0] = pRSrc[0] & 0x3FF;
#if defined(__12_bit__)
															for ( k = 0; k < 3; k++ )
															{
																pLDest[k] <<= 2;
																pRDest[k] <<= 2;
															}
#endif

															pLSrc++; pRSrc++;
															pLDest += 3; pRDest += 3;
														}
													}
												}
												break;

											default:
												cerr << "Obsolete packing method for 10 bit DPX files" << endl;
										}
									}
									break;

								case 12:
									{
										unsigned short * pLSrc  = reinterpret_cast < unsigned short * > ( pLOutBuffer );
										unsigned short * pRSrc  = reinterpret_cast < unsigned short * > ( pROutBuffer );
										unsigned int nLineLoops = ( dpxHeader.dpxInfoHeader.ihPixelsPerLine * compCount );

										switch ( dpxHeader.dpxInfoHeader.ihImageElements[0].iePacking )
										{
											//case 0:
											//break;

											case 1:
												for ( int iecnt = 0; iecnt < dpxHeader.dpxInfoHeader.ihImageElCount; iecnt++ )
												{
													for ( i = 0; i < dpxHeader.dpxInfoHeader.ihLinesPerImageEl; i++ )
													{
														for ( j = 0; j < nLineLoops; j++ )
														{
															if ( bSwap )
															{
																SwapBytes( pLSrc[0] );
																SwapBytes( pRSrc[0] );
															}

															pLDest[0] = ( pLSrc[0] >> 4 );
															pRDest[0] = ( pRSrc[0] >> 4 );

															pLSrc++; pRSrc++;
															pLDest++; pRDest++;
														}
													}
												}

												break;

											default:
												cerr << "Obsolete packing method for 12 bit DPX files" << endl;
												break;
										}
									}
									break;

								default:
									cerr << "Not supported bit depth for DPX file " <<
										 dpxHeader.dpxInfoHeader.ihImageElements[0].ieBitDepth << endl;


							}

							memset( pLOutBuffer, 0, nWidth * nHeight * compCount * nBPC );
							memset( pROutBuffer, 0, nWidth * nHeight * compCount * nBPC );

						}

					}
					else if ( fileExt == "sgi" || fileExt == "rgb" )	//SGI files
					{
						lFile >> sgiHeader;

						bEqualFileSize = ( nWidth == sgiHeader.XSize && nHeight == sgiHeader.YSize && compCount == sgiHeader.ZSize &&
							 nBPC == sgiHeader.BPC );

						if ( bEqualFileSize )
						{

							rFile >> sgiHeader;

							bEqualFileSize = ( nWidth == sgiHeader.XSize && nHeight == sgiHeader.YSize &&
								 compCount == sgiHeader.ZSize && nBPC == sgiHeader.BPC );


							if ( bEqualFileSize )
							{
								//read the data from files

								lFile.read( reinterpret_cast < char * > ( pLInBuffer ), nPixelCount * compCount * nBPC );
								nRet = lFile.rdstate();

								rFile.read( reinterpret_cast < char * > ( pRInBuffer ), nPixelCount * compCount * nBPC );
								nRet = rFile.rdstate();

								if ( bSwap && ( nBPC == 2 ) )
								{

									unsigned short * pLDest = reinterpret_cast < unsigned short * > ( pLInBuffer );
									unsigned short * pRDest = reinterpret_cast < unsigned short * > ( pRInBuffer );

									// Change byte order to the current machine's one
									for ( unsigned int i = 0; i < nWidth * nHeight * compCount; i++ )
									{
										SwapBytes( * pLDest );
										SwapBytes( * pRDest );
										pLDest++;
										pRDest++;
									}
								}

							}
						}
					}

					if ( bEqualFileSize )
					{
						switch ( nBPC )
						{
							case 1:

								if ( bHasGamma )
								{
									gamma2linear < unsigned char,
										 double > ( pLInBuffer, pLOutBuffer, pUnGammaLUT, nWidth, nHeight, compCount );
									gamma2linear < unsigned char,
										 double > ( pRInBuffer, pROutBuffer, pUnGammaLUT, nWidth, nHeight, compCount );
								}
								else
								{
									convertBuffer( pLInBuffer, pLOutBuffer, nWidth, nHeight, compCount );
									convertBuffer( pRInBuffer, pROutBuffer, nWidth, nHeight, compCount );
								}


								combineImages( pLOutBuffer, pROutBuffer, nWidth, nHeight, compCount, params.dWF, bInterlaced,
									 bAlphaChannelFirst );

								if ( bHasGamma )
								{
									linear2gamma < unsigned char,
										 double > ( pLOutBuffer, pLInBuffer, pGammaLUT, nWidth, nHeight, compCount );
									linear2gamma < unsigned char,
										 double > ( pROutBuffer, pRInBuffer, pGammaLUT, nWidth, nHeight, compCount );
								}
								else
								{
									convertBuffer( pLOutBuffer, pLInBuffer, nWidth, nHeight, compCount );
									convertBuffer( pROutBuffer, pRInBuffer, nWidth, nHeight, compCount );
								}

								break;

							case 2:
								if ( bHasGamma )
								{
									gamma2linear < unsigned short,
										 double > ( reinterpret_cast < unsigned short * > ( pLInBuffer ),
										 pLOutBuffer, reinterpret_cast < unsigned short * > ( pUnGammaLUT ),
										 nWidth, nHeight, compCount );
									gamma2linear < unsigned short,
										 double > ( reinterpret_cast < unsigned short * > ( pRInBuffer ),
										 pROutBuffer, reinterpret_cast < unsigned short * > ( pUnGammaLUT ),
										 nWidth, nHeight, compCount );
								}
								else
								{
									convertBuffer( reinterpret_cast < unsigned short * > ( pLInBuffer ),
										 pLOutBuffer, nWidth, nHeight, compCount );
									convertBuffer( reinterpret_cast < unsigned short * > ( pRInBuffer ),
										 pROutBuffer, nWidth, nHeight, compCount );
								}


								combineImages( pLOutBuffer, pROutBuffer, nWidth, nHeight, compCount, params.dWF, bInterlaced,
									 bAlphaChannelFirst );

								if ( bHasGamma )
								{
									linear2gamma < unsigned short,
										 double > ( pLOutBuffer, reinterpret_cast < unsigned short * > ( pLInBuffer ),
										 reinterpret_cast < unsigned short * > ( pGammaLUT ), nWidth, nHeight, compCount );
									linear2gamma < unsigned short,
										 double > ( pROutBuffer, reinterpret_cast < unsigned short * > ( pRInBuffer ),
										 reinterpret_cast < unsigned short * > ( pGammaLUT ), nWidth, nHeight, compCount );
								}
								else
								{
									convertBuffer( pLOutBuffer, reinterpret_cast < unsigned short * > ( pLInBuffer ),
										 nWidth, nHeight, compCount );
									convertBuffer( pROutBuffer, reinterpret_cast < unsigned short * > ( pRInBuffer ),
										 nWidth, nHeight, compCount );
								}

								break;

							default:
								cerr << "Incorrect file type: must be either 8 or 16 bit file " << endl;
						}


						/* lFile.seekp(0, ios::beg); rFile.seekp(0, ios::beg); */

						lFile.close();
						rFile.close();

						lFile.clear();
						rFile.clear();

						lFile.open( out_L_file_name.c_str(), ios::out | ios::binary );
						rFile.open( out_R_file_name.c_str(), ios::out | ios::binary );

						if ( lFile.is_open() )
						{
							if ( !rFile.is_open() )
							{
								lFile.close();
							}
							else
							{
								unsigned short * pLSrc = reinterpret_cast < unsigned short * > ( pLInBuffer );
								unsigned short * pRSrc = reinterpret_cast < unsigned short * > ( pRInBuffer );

								unsigned char * pLWriteBuffer = pLInBuffer;
								unsigned char * pRWriteBuffer = pRInBuffer;

								unsigned int nWriteBufferSize = nPixelCount * compCount * nBPC;

#if defined(__12_bit__)
								nBitDepth = 12;
#endif

								if ( fileExt == "dpx" )
								{
									dpxHeader.dpxInfoHeader.ihImageElements[0].ieBitDepth = nBitDepth;

									switch ( nBitDepth )
									{
										case 10:
											dpxHeader.dpxInfoHeader.ihImageElements[0].iePacking = 1;
											{
												unsigned int * pLDest   = reinterpret_cast < unsigned int * > ( pLOutBuffer );
												unsigned int * pRDest   = reinterpret_cast < unsigned int * > ( pROutBuffer );
												unsigned int nLineLoops = ( dpxHeader.dpxInfoHeader.ihPixelsPerLine * compCount ) / 3;

												for ( int iecnt = 0; iecnt < dpxHeader.dpxInfoHeader.ihImageElCount; iecnt++ )
												{
													for ( i = 0; i < dpxHeader.dpxInfoHeader.ihLinesPerImageEl; i++ )
													{
														for ( j = 0; j < nLineLoops; j++ )
														{
															pLDest[0] = ( pLSrc[0] & 0x3FF );
															pLDest[0] <<= 10;

															pLDest[0] |= ( pLSrc[1] & 0x3FF );
															pLDest[0] <<= 10;

															pLDest[0] |= ( pLSrc[2] & 0x3FF );
															pLDest[0] <<= 2;


															pRDest[0] = ( pRSrc[0] & 0x3FF );
															pRDest[0] <<= 10;

															pRDest[0] |= ( pRSrc[1] & 0x3FF );
															pRDest[0] <<= 10;

															pRDest[0] |= ( pRSrc[2] & 0x3FF );
															pRDest[0] <<= 2;

															if (bSwap)
															{
																SwapBytes(pLDest[0]);
																SwapBytes(pRDest[0]);
															}

															pLSrc += 3; pRSrc += 3;
															pLDest++; pRDest++;
														}
													}
												}

												nWriteBufferSize = nHeight * nLineLoops * 4;

												pLWriteBuffer = reinterpret_cast < unsigned char * > ( pLOutBuffer );
												pRWriteBuffer = reinterpret_cast < unsigned char * > ( pROutBuffer );

											}

											break;

										case 12:
											dpxHeader.dpxInfoHeader.ihImageElements[0].iePacking = 1;

											{
												unsigned int nLineLoops = ( dpxHeader.dpxInfoHeader.ihPixelsPerLine * compCount );

												for ( int iecnt = 0; iecnt < dpxHeader.dpxInfoHeader.ihImageElCount; iecnt++ )
												{
													for ( i = 0; i < dpxHeader.dpxInfoHeader.ihLinesPerImageEl; i++ )
													{
														for ( j = 0; j < nLineLoops; j++ )
														{
															pLSrc[0] <<= 4;
															pRSrc[0] <<= 4;

															pLSrc++; pRSrc++;
														}
													}
												}
											}
											break;

										default:
											dpxHeader.dpxInfoHeader.ihImageElements[0].iePacking = 0;

									}

									dpxHeader.dpxFileHeader.dfFileSize = dpxHeader.dpxFileHeader.dfOffBits + nWriteBufferSize;
									dpxHeader.dpxInfoHeader.ihImageElements[0].ieRefHiDataCodeVal = nMaxVal;
									dpxHeader.dpxInfoHeader.ihImageElements[0].ieDescriptor = 50;

									lFile << dpxHeader;
									nRet = lFile.rdstate();

									rFile << dpxHeader;
									nRet = rFile.rdstate();

								}
								else if ( fileExt == "sgi" || fileExt == "rgb" )	//SGI files
								{

									lFile << sgiHeader;
									rFile << sgiHeader;
								}

								lFile.write( reinterpret_cast < char * > ( pLWriteBuffer ), nWriteBufferSize );
								nRet = lFile.rdstate();

								rFile.write( reinterpret_cast < char * > ( pRWriteBuffer ), nWriteBufferSize );
								nRet = rFile.rdstate();


								lFile.close();
								rFile.close();

							}
						}
					}
					else
					{
						cerr << "Left and right files are of different size. File " << in_L_file_name << endl;
					}

				}
				else
				{
					cerr << "File size is different from the previous ones. File " << in_L_file_name << endl;
				}
			}
		}
		else
		{
			lFile.close();
		}
	}

	delete[] pGammaLUT;
	delete[] pUnGammaLUT;

	delete[] pLInBuffer;
	delete[] pRInBuffer;

	delete[] pLOutBuffer;
	delete[] pROutBuffer;


	return 0;
}








