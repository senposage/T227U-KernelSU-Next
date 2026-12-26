/* SPDX-License-Identifier: BSD-2-Clause */
/* Private v1.12.0 instance. Only Linux's wrapper symbols cross the module ABI. */
#ifndef __GENKSYMS__
#define LZ4_FREESTANDING 1
#define LZ4_PUBLISH_STATIC_FUNCTIONS
#define LZ4LIB_VISIBILITY static __maybe_unused
#define LZ4_FORCE_INLINE static __always_inline
#define LZ4_FORCE_NOINLINE static noinline
#define LZ4_HEAPMODE 1
#define LZ4_FORCE_MEMORY_ACCESS 0
#define LZ4_memcpy(dst, src, size) __builtin_memcpy(dst, src, size)
#define LZ4_memmove(dst, src, size) __builtin_memmove(dst, src, size)
#define LZ4_memset(dst, value, size) __builtin_memset(dst, value, size)

/* The upstream header defines equivalent constants in its own spelling. */
#undef LZ4_COMPRESSBOUND
#undef LZ4_MAX_INPUT_SIZE
#undef LZ4_HASHLOG
#undef LZ4_HASH_SIZE_U32

#define LZ4_stream_t lz4_v112_stream_t
#define LZ4_stream_t_internal lz4_v112_stream_t_internal
#define LZ4_streamDecode_t lz4_v112_streamDecode_t
#define LZ4_streamDecode_t_internal lz4_v112_streamDecode_t_internal
#define LZ4_compressBound lz4_v112_compressBound
#define LZ4_compress_fast lz4_v112_compress_fast
#define LZ4_compress_default lz4_v112_compress_default
#define LZ4_compress_destSize lz4_v112_compress_destSize
#define LZ4_resetStream lz4_v112_resetStream
#define LZ4_loadDict lz4_v112_loadDict
#define LZ4_saveDict lz4_v112_saveDict
#define LZ4_compress_fast_continue lz4_v112_compress_fast_continue
#define LZ4_decompress_safe lz4_v112_decompress_safe
#define LZ4_decompress_safe_partial lz4_v112_decompress_safe_partial
#define LZ4_decompress_fast lz4_v112_decompress_fast
#define LZ4_setStreamDecode lz4_v112_setStreamDecode
#define LZ4_decompress_safe_continue lz4_v112_decompress_safe_continue
#define LZ4_decompress_fast_continue lz4_v112_decompress_fast_continue
#define LZ4_decompress_safe_usingDict lz4_v112_decompress_safe_usingDict
#define LZ4_decompress_fast_usingDict lz4_v112_decompress_fast_usingDict

#include "v1.12.0/lz4.c"

#undef LZ4_decompress_fast_usingDict
#undef LZ4_decompress_safe_usingDict
#undef LZ4_decompress_fast_continue
#undef LZ4_decompress_safe_continue
#undef LZ4_setStreamDecode
#undef LZ4_decompress_fast
#undef LZ4_decompress_safe_partial
#undef LZ4_decompress_safe
#undef LZ4_compress_fast_continue
#undef LZ4_saveDict
#undef LZ4_loadDict
#undef LZ4_resetStream
#undef LZ4_compress_destSize
#undef LZ4_compress_default
#undef LZ4_compress_fast
#undef LZ4_compressBound
#undef LZ4_streamDecode_t_internal
#undef LZ4_streamDecode_t
#undef LZ4_stream_t_internal
#undef LZ4_stream_t

/* Retain the old public types so sizeof and symbol version CRCs stay stable. */
static inline void lz4_check_stream_layout(void)
{
	BUILD_BUG_ON(sizeof(lz4_v112_stream_t) != sizeof(LZ4_stream_t));
	BUILD_BUG_ON(__alignof__(lz4_v112_stream_t) > __alignof__(LZ4_stream_t));
	BUILD_BUG_ON(sizeof(lz4_v112_streamDecode_t) != sizeof(LZ4_streamDecode_t));
	BUILD_BUG_ON(__alignof__(lz4_v112_streamDecode_t) >
		     __alignof__(LZ4_streamDecode_t));
}
#endif /* !__GENKSYMS__ */
