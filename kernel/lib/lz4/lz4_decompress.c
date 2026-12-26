// SPDX-License-Identifier: BSD-2-Clause
#include <linux/kernel.h>
#include <linux/lz4.h>
#include <linux/module.h>

#include "lz4_v112_kernel.h"

int LZ4_decompress_safe(const char *source, char *dest, int compressedSize,
			int maxDecompressedSize)
{
	return lz4_v112_decompress_safe(source, dest, compressedSize,
					maxDecompressedSize);
}
EXPORT_SYMBOL(LZ4_decompress_safe);

int LZ4_decompress_safe_partial(const char *src, char *dst, int compressedSize,
				int targetOutputSize, int dstCapacity)
{
	return lz4_v112_decompress_safe_partial(src, dst, compressedSize,
						targetOutputSize, dstCapacity);
}
EXPORT_SYMBOL(LZ4_decompress_safe_partial);

int LZ4_decompress_fast(const char *source, char *dest, int originalSize)
{
	/* The legacy Linux entry point permits a 64 KiB prefix. */
	return LZ4_decompress_fast_withPrefix64k(source, dest, originalSize);
}
EXPORT_SYMBOL(LZ4_decompress_fast);

int LZ4_setStreamDecode(LZ4_streamDecode_t *stream, const char *dictionary,
			int dictSize)
{
	lz4_check_stream_layout();
	return lz4_v112_setStreamDecode((lz4_v112_streamDecode_t *)stream,
					dictionary, dictSize);
}
EXPORT_SYMBOL(LZ4_setStreamDecode);

int LZ4_decompress_safe_continue(LZ4_streamDecode_t *stream,
				 const char *source, char *dest, int compressedSize,
				 int maxOutputSize)
{
	return lz4_v112_decompress_safe_continue((lz4_v112_streamDecode_t *)stream,
			source, dest, compressedSize, maxOutputSize);
}
EXPORT_SYMBOL(LZ4_decompress_safe_continue);

int LZ4_decompress_fast_continue(LZ4_streamDecode_t *stream,
				 const char *source, char *dest, int originalSize)
{
	return lz4_v112_decompress_fast_continue((lz4_v112_streamDecode_t *)stream,
			source, dest, originalSize);
}
EXPORT_SYMBOL(LZ4_decompress_fast_continue);

int LZ4_decompress_safe_usingDict(const char *source, char *dest,
				  int compressedSize, int maxOutputSize,
				  const char *dictStart, int dictSize)
{
	return lz4_v112_decompress_safe_usingDict(source, dest, compressedSize,
			maxOutputSize, dictStart, dictSize);
}
EXPORT_SYMBOL(LZ4_decompress_safe_usingDict);

int LZ4_decompress_fast_usingDict(const char *source, char *dest,
				  int originalSize, const char *dictStart,
				  int dictSize)
{
	return lz4_v112_decompress_fast_usingDict(source, dest, originalSize,
						  dictStart, dictSize);
}
EXPORT_SYMBOL(LZ4_decompress_fast_usingDict);

MODULE_LICENSE("Dual BSD/GPL");
MODULE_DESCRIPTION("LZ4 decompressor");
