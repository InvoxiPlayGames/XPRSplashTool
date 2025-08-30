#include "cecompr_nt.h"
#include <stdlib.h>
#include <Windows.h>

CompressOpen_t XPR_CompressOpen_Internal = NULL;
CompressOperation_t XPR_CompressEncode_Internal = NULL;
CompressClose_t XPR_CompressClose_Internal = NULL;

CompressOpen_t XPR_DecompressOpen_Internal = NULL;
CompressOperation_t XPR_DecompressDecode_Internal = NULL;
CompressClose_t XPR_DecompressClose_Internal = NULL;

bool InitCecompr()
{
	// load the library
	HMODULE cecompr = LoadLibraryA("cecompr_nt.dll");
	if (cecompr == NULL)
		return false;
	// resolve the exports
	XPR_CompressOpen_Internal = (CompressOpen_t)GetProcAddress(cecompr, "XPR_CompressOpen");
	XPR_CompressEncode_Internal = (CompressOperation_t)GetProcAddress(cecompr, "XPR_CompressEncode");
	XPR_CompressClose_Internal = (CompressClose_t)GetProcAddress(cecompr, "XPR_CompressClose");
	XPR_DecompressOpen_Internal = (CompressOpen_t)GetProcAddress(cecompr, "XPR_DecompressOpen");
	XPR_DecompressDecode_Internal = (CompressOperation_t)GetProcAddress(cecompr, "XPR_DecompressDecode");
	XPR_DecompressClose_Internal = (CompressClose_t)GetProcAddress(cecompr, "XPR_DecompressClose");
	// todo: error check
	return true;
}

void* CompressionAllocate(uint32_t len)
{
	return malloc(len);
}

void CompressionFree(void *buf)
{
	free(buf);
}

uint32_t XPR_CompressOpen(uint32_t maxOrigSize)
{
	return XPR_CompressOpen_Internal(0x10000, maxOrigSize, CompressionAllocate, CompressionFree, NULL);
}

uint32_t XPR_CompressEncode(uint32_t handle, void* out, uint32_t outLength, void* in, uint32_t inLength)
{
	return XPR_CompressEncode_Internal(handle, out, outLength, in, inLength);
}

void XPR_CompressClose(uint32_t handle)
{
	XPR_CompressClose_Internal(handle);
}

uint32_t XPR_DecompressOpen(uint32_t maxOrigSize)
{
	return XPR_DecompressOpen_Internal(0x10000, maxOrigSize, CompressionAllocate, CompressionFree, NULL);
}

uint32_t XPR_DecompressDecode(uint32_t handle, void* out, uint32_t outLength, void* in, uint32_t inLength)
{
	return XPR_DecompressDecode_Internal(handle, out, outLength, in, inLength);
}

void XPR_DecompressClose(uint32_t handle)
{
	XPR_DecompressClose_Internal(handle);
}
