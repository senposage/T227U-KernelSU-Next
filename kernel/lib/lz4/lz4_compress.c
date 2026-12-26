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

/*
 * Probe the same prepared table and compare exact match bytes. Sampling can
 * miss sparse matches, but a skipped dictionary still produces a valid
 * independent LZ4 block with the normal compressor.
 */
static bool lz4_dictionary_may_help(const lz4_v112_stream_t *dictionary,
				    const char *source, int input_size)
{
	const lz4_v112_stream_t_internal *dict = &dictionary->internal_donotuse;
	unsigned int low_index = dict->currentOffset - dict->dictSize;
	unsigned int step = input_size / 32;
	unsigned int pos;

	if (input_size < 128)
		return true;

	for (pos = 0; pos <= input_size - sizeof(reg_t); pos += step) {
		const char *probe = source + pos;
		unsigned int hash = LZ4_hashPosition(probe, byU32);
		unsigned int index = dict->hashTable[hash];

		if (index >= low_index && index < dict->currentOffset &&
		    LZ4_read32(dict->dictionary + (index - low_index)) ==
		    LZ4_read32(probe))
			return true;
	}
	return false;
}

int LZ4_compress_fast_usingDict(const char *source, char *dest, int inputSize,
				int maxOutputSize, LZ4_stream_t *workspace,
				const LZ4_stream_t *dictionary)
{
	lz4_v112_stream_t *stream = (lz4_v112_stream_t *)workspace;
	const lz4_v112_stream_t *dict = (const lz4_v112_stream_t *)dictionary;

	lz4_check_stream_layout();
	if ((unsigned int)inputSize > 64 * 1024 || maxOutputSize <= 0)
		return 0;
	if (!inputSize || LZ4_outputMayWrap(dest, inputSize) ||
	    LZ4_dictInputMayWrap(source, inputSize) ||
	    !lz4_dictionary_may_help(dict, source, inputSize))
		return LZ4_compress_default(source, dest, inputSize,
					    maxOutputSize, workspace);

	/*
	 * The attached dictionary stays read-only. Process one independent
	 * block with the two-table compressor so the streaming API's
	 * large-input heuristic cannot clone the dictionary into workspace.
	 */
	LZ4_attach_dictionary(stream, dict);
	if (!stream->internal_donotuse.dictCtx)
		return LZ4_compress_default(source, dest, inputSize,
					    maxOutputSize, workspace);
	return LZ4_compress_generic(&stream->internal_donotuse, source, dest,
				   inputSize, NULL, maxOutputSize, limitedOutput,
				   byU32, usingDictCtx, noDictIssue,
				   LZ4_ACCELERATION_DEFAULT, 0);
}
EXPORT_SYMBOL(LZ4_compress_fast_usingDict);

MODULE_LICENSE("Dual BSD/GPL");
MODULE_DESCRIPTION("LZ4 compressor");
