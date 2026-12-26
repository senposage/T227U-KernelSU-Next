// SPDX-License-Identifier: BSD-2-Clause
#include <linux/kernel.h>
#include <linux/lz4.h>
#include <linux/module.h>

#include "lz4_v112_kernel.h"

int LZ4_compress_fast(const char *source, char *dest, int inputSize,
		      int maxOutputSize, int acceleration, void *wrkmem)
{
	lz4_check_stream_layout();
	return LZ4_compress_fast_extState(wrkmem, source, dest, inputSize,
					  maxOutputSize, acceleration);
}
EXPORT_SYMBOL(LZ4_compress_fast);

int LZ4_compress_default(const char *source, char *dest, int inputSize,
			 int maxOutputSize, void *wrkmem)
{
	return LZ4_compress_fast(source, dest, inputSize, maxOutputSize,
				 LZ4_ACCELERATION_DEFAULT, wrkmem);
}
EXPORT_SYMBOL(LZ4_compress_default);

int LZ4_compress_destSize(const char *src, char *dst, int *srcSizePtr,
			  int targetDstSize, void *wrkmem)
{
	lz4_check_stream_layout();
	return LZ4_compress_destSize_extState(wrkmem, src, dst, srcSizePtr,
					     targetDstSize, LZ4_ACCELERATION_DEFAULT);
}
EXPORT_SYMBOL(LZ4_compress_destSize);

void LZ4_resetStream(LZ4_stream_t *stream)
{
	lz4_check_stream_layout();
	lz4_v112_resetStream((lz4_v112_stream_t *)stream);
}

int LZ4_loadDict(LZ4_stream_t *stream, const char *dictionary, int dictSize)
{
	lz4_check_stream_layout();
	return lz4_v112_loadDict((lz4_v112_stream_t *)stream, dictionary,
				 dictSize);
}
EXPORT_SYMBOL(LZ4_loadDict);

int LZ4_saveDict(LZ4_stream_t *stream, char *safeBuffer, int dictSize)
{
	return lz4_v112_saveDict((lz4_v112_stream_t *)stream, safeBuffer,
				 dictSize);
}
EXPORT_SYMBOL(LZ4_saveDict);

int LZ4_compress_fast_continue(LZ4_stream_t *stream, const char *source,
			       char *dest, int inputSize, int maxOutputSize,
			       int acceleration)
{
	return lz4_v112_compress_fast_continue((lz4_v112_stream_t *)stream,
			source, dest, inputSize, maxOutputSize, acceleration);
}
EXPORT_SYMBOL(LZ4_compress_fast_continue);

MODULE_LICENSE("Dual BSD/GPL");
MODULE_DESCRIPTION("LZ4 compressor");
