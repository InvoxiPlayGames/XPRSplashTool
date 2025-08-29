#pragma once
#include <stdint.h>
#include <stdbool.h>

typedef void* (*CompressAlloc_t)(uint32_t allocSize);
typedef void (*CompressFree_t)(void* address);

typedef uint32_t(*CompressOpen_t)(uint32_t unk1, uint32_t maxOrigSize, CompressAlloc_t allocfunc, CompressFree_t freefunc, uint32_t unk2);
typedef uint32_t(*CompressOperation_t)(uint32_t handle, void* out, uint32_t outLength, void* in, uint32_t inLength);
typedef void(*CompressClose_t)(uint32_t stream);

#ifdef __cplusplus
extern "C" {
#endif
	bool InitCecompr();

	uint32_t XPR_CompressOpen(uint32_t maxOrigSize);
	uint32_t XPR_CompressEncode(uint32_t handle, void* out, uint32_t outLength, void* in, uint32_t inLength);
	void XPR_CompressClose(uint32_t stream);

	uint32_t XPR_DecompressOpen(uint32_t maxOrigSize);
	uint32_t XPR_DecompressDecode(uint32_t handle, void* out, uint32_t outLength, void* in, uint32_t inLength);
	void XPR_DecompressClose(uint32_t stream);
#ifdef __cplusplus
}
#endif

