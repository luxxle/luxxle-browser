

/* this ALWAYS GENERATED file contains the IIDs and CLSIDs */

/* link this file in with the server and any clients */


 /* File created by MIDL compiler version 8.xx.xxxx */
/* at a redacted point in time
 */
/* Compiler settings for ../../brave/chromium_src/chrome/elevation_service/elevation_service_idl.idl:
    Oicf, W1, Zp8, env=Win64 (32b run), target_arch=ARM64 8.01.0628 
    protocol : dce , ms_ext, c_ext, robust
    error checks: allocation ref bounds_check enum stub_data 
    VC __declspec() decoration level: 
         __declspec(uuid()), __declspec(selectany), __declspec(novtable)
         DECLSPEC_UUID(), MIDL_INTERFACE()
*/
/* @@MIDL_FILE_HEADING(  ) */

#pragma warning( disable: 4049 )  /* more than 64k source lines */


#ifdef __cplusplus
extern "C"{
#endif 


#include <rpc.h>
#include <rpcndr.h>

#ifdef _MIDL_USE_GUIDDEF_

#ifndef INITGUID
#define INITGUID
#include <guiddef.h>
#undef INITGUID
#else
#include <guiddef.h>
#endif

#define MIDL_DEFINE_GUID(type,name,l,w1,w2,b1,b2,b3,b4,b5,b6,b7,b8) \
        DEFINE_GUID(name,l,w1,w2,b1,b2,b3,b4,b5,b6,b7,b8)

#else // !_MIDL_USE_GUIDDEF_

#ifndef __IID_DEFINED__
#define __IID_DEFINED__

typedef struct _IID
{
    unsigned long x;
    unsigned short s1;
    unsigned short s2;
    unsigned char  c[8];
} IID;

#endif // __IID_DEFINED__

#ifndef CLSID_DEFINED
#define CLSID_DEFINED
typedef IID CLSID;
#endif // CLSID_DEFINED

#define MIDL_DEFINE_GUID(type,name,l,w1,w2,b1,b2,b3,b4,b5,b6,b7,b8) \
        EXTERN_C __declspec(selectany) const type name = {l,w1,w2,{b1,b2,b3,b4,b5,b6,b7,b8}}

#endif // !_MIDL_USE_GUIDDEF_

MIDL_DEFINE_GUID(IID, IID_IElevator,0x6509C81E,0x13F5,0x5498,0xA8,0x66,0xB1,0x40,0xCB,0x00,0x2A,0x42);


MIDL_DEFINE_GUID(IID, IID_IElevator2,0xAE5C4946,0x0B8F,0x558A,0x91,0xDE,0xB4,0x7C,0xA5,0xAC,0x37,0x16);


MIDL_DEFINE_GUID(IID, IID_IElevatorChromium,0xEF3E4150,0x3073,0x5539,0x92,0xBE,0x30,0xEC,0x62,0x8F,0xD9,0x47);


MIDL_DEFINE_GUID(IID, IID_IElevatorChrome,0x731902FA,0x4A49,0x56B6,0x81,0x0F,0x81,0x60,0x7F,0xD7,0xA4,0xA6);


MIDL_DEFINE_GUID(IID, IID_IElevatorChromeBeta,0x196B14A6,0x6DAB,0x5A0F,0x96,0xB7,0x06,0x44,0x6A,0x62,0x26,0x24);


MIDL_DEFINE_GUID(IID, IID_IElevatorChromeDev,0x1AA8B26A,0x943E,0x5DD9,0x87,0xD9,0xA5,0x31,0xAA,0x7E,0x80,0xB1);


MIDL_DEFINE_GUID(IID, IID_IElevatorChromeCanary,0xA5D0EDC6,0xA836,0x54B8,0xAC,0xE4,0xC8,0x97,0x26,0x92,0x97,0x53);


MIDL_DEFINE_GUID(IID, IID_IElevatorDevelopment,0xD7EFCF86,0xF1EA,0x5587,0xB9,0x69,0x1D,0x7C,0x96,0x4F,0x14,0x65);


MIDL_DEFINE_GUID(IID, IID_IElevator2Chromium,0x92300DFE,0xC91E,0x5CE7,0x95,0x0B,0xD6,0x13,0xD3,0xC5,0x0D,0xFD);


MIDL_DEFINE_GUID(IID, IID_IElevator2Chrome,0x4AF3B8C6,0x0E5B,0x5015,0xA9,0x3F,0xCB,0x0D,0x36,0x8C,0x6E,0xCE);


MIDL_DEFINE_GUID(IID, IID_IElevator2ChromeBeta,0xE11190C4,0xF6BF,0x5AEC,0x89,0xAD,0x7B,0x58,0x66,0x42,0xEB,0x2F);


MIDL_DEFINE_GUID(IID, IID_IElevator2ChromeDev,0x06A079A2,0x4A23,0x5DDB,0xB1,0x7F,0xF6,0x26,0xE8,0x3E,0xED,0x3E);


MIDL_DEFINE_GUID(IID, IID_IElevator2ChromeCanary,0x62BEDE56,0xD3CC,0x59D4,0xBE,0x67,0x5D,0xEB,0x5A,0xB9,0xF4,0x7C);


MIDL_DEFINE_GUID(IID, LIBID_ElevatorLib,0xFCEB2650,0x3E2C,0x5800,0xB8,0x65,0x60,0x77,0x8F,0x1C,0xB9,0xF4);

#undef MIDL_DEFINE_GUID

#ifdef __cplusplus
}
#endif



