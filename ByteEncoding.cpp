// (c) Copyright 2005, DALSA Corp.
//
// ByteEncoding.cpp
//
// Description:
//    Classes and functions used for conversion between Big Endian values and Little Endian values.
//    Static member initialization.
//
// Created by: Brad Vrabete
// Date: February 22, 2005
//
// Revision history:
//
// $Log: ByteEncoding.cpp  $
// Revision 1.1 2005/02/22 13:18:59EST vrabete 
// Initial revision
// Member added to project d:/MKS_Projects/Digital_Cinema/DC_image_proc/CinePIX/FileFormats/project.pj
//
//
//

#include "ByteEncoding.h"

SystemByteEncoding::_helper SystemByteEncoding::m_uData = { 0, 0, 1, 0};

SystemByteEncoding::ByteEncoding SystemByteEncoding::m_ByteEncoding = (SystemByteEncoding::m_uData.m_short == 1) ? 
				SystemByteEncoding::beBigEndian : SystemByteEncoding::beLittleEndian;
