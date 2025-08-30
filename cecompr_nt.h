#pragma once
#include <stdint.h>
#include <stdbool.h>

typedef void* (*CompressAlloc_t)(uint32_t allocSize);
typedef void (*CompressFree_t)(void* address);

// BOOL XPR_DecompressOpen(DWORD dwWindowSize, DWORD dwMaxBlockSize, PFNALLOC pfnAlloc, PFNFREE pfnFree, PVOID pReserved);
typedef uint32_t(*CompressOpen_t)(uint32_t windowSize, uint32_t maxBlockSize, CompressAlloc_t allocfunc, CompressFree_t freefunc, void * reserved);
// BOOL XPR_DecompressDecode(HDECOMPRESS hContext, PVOID pOrigData, DWORD dwOrigDataBytes, PVOID pCompData, DWORD dwCompDataBytes);
typedef uint32_t(*CompressOperation_t)(uint32_t handle, void* out, uint32_t outLength, void* in, uint32_t inLength);
// BOOL XPR_DecompressClose(HDECOMPRESS hContext);
typedef uint32_t(*CompressClose_t)(uint32_t handle);

#ifdef __cplusplus
extern "C" {
#endif
	bool InitCecompr();

	uint32_t XPR_CompressOpen(uint32_t maxOrigSize);
	uint32_t XPR_CompressEncode(uint32_t handle, void* out, uint32_t outLength, void* in, uint32_t inLength);
	void XPR_CompressClose(uint32_t handle);

	uint32_t XPR_DecompressOpen(uint32_t maxOrigSize);
	uint32_t XPR_DecompressDecode(uint32_t handle, void* out, uint32_t outLength, void* in, uint32_t inLength);
	void XPR_DecompressClose(uint32_t handle);
#ifdef __cplusplus
}
#endif

