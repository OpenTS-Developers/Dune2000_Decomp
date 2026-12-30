/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2025 Electronic Arts Inc.
 * Copyright 2026 OpenTS contributors
 *
 * Contains material derived from Electronic Arts source code.
 * Modified by OpenTS contributors, 2026.
 * EA's GPLv3 Section 7 additional terms and supplemental warranty
 * disclaimers apply; see LICENSE.md.
 ******************************************************************************/

#line 15 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Unvqtblc.cpp"
#include "unvqtblc.h"
#include "vqa.h"
#include "assert.h"

#include <new>

// 0x004F0EE8
unsigned short *HicolorTable = NULL;

/// #BUG Replaces any old table without freeing it.
// 0x00404EB0
int Hicolor_Init_Table(int cmode)
{
	HicolorTable = new unsigned short[65535 - 1];
	if (HicolorTable == NULL) {
		return(0);
	}

	int redshift, greenshift, blueshift;
	switch (cmode) {
	case COLORMODE_555:
		redshift = 10;
		greenshift = 5;
		blueshift = 0;
		break;
	case COLORMODE_655:
		redshift = 11;
		greenshift = 5;
		blueshift = 0;
		break;
	case COLORMODE_565:
		redshift = 11;
		greenshift = 6;
		blueshift = 0;
		break;
	case COLORMODE_556:
		redshift = 11;
		greenshift = 6;
		blueshift = 1;
		break;
	default:
		return(0);
	}

	for (int r = 0; r < 32; r++) {
		for (int g = 0; g < 32; g++) {
			for (int b = 0; b < 32; b++) {
				HicolorTable[(unsigned short)(32 * ((32 * r) | g)) | (unsigned short)b] = (r << redshift) | (g << greenshift) | (b << blueshift);
			}
		}
	}

	return(1);
}

// 0x00404FE0
void Hicolor_Clear_Table(void)
{
	delete[] HicolorTable;
	HicolorTable = NULL;
}

// 0x00405000
void Hicolor_Translate(unsigned short *buffer, int size)
{
#line 151 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Unvqtblc.cpp"
	assert(HicolorTable != 0);
	assert(buffer != 0);
	assert(size > 0);
#line 85 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Unvqtblc.cpp"

	unsigned short * buf = buffer;
	while (size > 0) {
		*buf = HicolorTable[*buf];
		buf++;
		size--;
	}
}

// 0x00405090
void UnVQ2_4x4_Table(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
#line 203 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Unvqtblc.cpp"
	assert(HicolorTable != 0);
	assert(codebook != 0);
	assert(pointers != 0);
	assert(buffer != 0);
	assert(blocksperrow > 0);
	assert(numrows > 0);
	assert(bufwidth > 0);
#line 108 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Unvqtblc.cpp"

	bufwidth *= 2;
	unsigned char * row_ptr = buffer;
	unsigned char * data_end = buffer + bufwidth * numrows * 4;
	unsigned char * last_buf_pos = buffer + blocksperrow * 8;
	unsigned int row_step = bufwidth * 4;
	unsigned short * ptrs = (unsigned short *)pointers;
	unsigned char * dst = buffer;
	while (dst < data_end) {
		unsigned short valw = *ptrs;
		int code = valw & 0xF000;
		unsigned int count = valw;
		count &= 0xFFFF0FFF;
		ptrs += 1;
		switch (code) {
		case 0: {
			unsigned short cbpixel = HicolorTable[*ptrs];
			unsigned int value = (cbpixel << 16) | cbpixel;
			ptrs += 1;
			unsigned int i;
			unsigned int * dptr = (unsigned int *)dst;
			for (i = 0; i < 2 * count; i++) dptr[i] = value;
			dptr = (unsigned int *)(dst + bufwidth);
			for (i = 0; i < 2 * count; i++) dptr[i] = value;
			dptr = (unsigned int *)(dst + 2 * bufwidth);
			for (i = 0; i < 2 * count; i++) dptr[i] = value;
			dptr = (unsigned int *)(dst + 3 * bufwidth);
			for (i = 0; i < 2 * count; i++) dptr[i] = value;
			dst += 8 * count;
		} break;
		case 0x1000: {
			dst += 8 * count;
		} break;
		case 0x2000: {
			const unsigned char * cbptr = codebook + ((unsigned int)*ptrs << 5);
			ptrs += 1;
			for (unsigned int row = 0; row < 4; row++) {
				unsigned int pixels1 = ((unsigned int)*(const unsigned short *)(cbptr + 2) << 16) | *(const unsigned short *)(cbptr + 0);
				cbptr += 4;
				unsigned int i;
				unsigned char * dptr = dst;
				for (i = 0; i < count; i++) {
					*(unsigned int *)dptr = pixels1;
					dptr += 8;
				}
				unsigned int pixels2 = ((unsigned int)*(const unsigned short *)(cbptr + 2) << 16) | *(const unsigned short *)(cbptr + 0);
				cbptr += 4;
				unsigned char * dptr2 = dst + 4;
				for (i = 0; i < count; i++) {
					*(unsigned int *)dptr2 = pixels2;
					dptr2 += 8;
				}
				dst += bufwidth;
			}
			dst += (count * 8) - row_step;
		} break;
		case 0x3000: {
			unsigned short index = *ptrs;
			const unsigned char * cbptr = codebook + 32 * index;
			unsigned int row;
			ptrs += 1;
			for (row = 0; row < 4; ++row) {
				unsigned char * lineptr = dst;
				unsigned int col;
				for (col = 0; col < 4; ++col) {
					unsigned short cbword = *(const unsigned short *)cbptr;
					if ((cbword & 0x8000) == 0) {
						unsigned char * dstb = lineptr;
						unsigned int i;
						for (i = 0; i < count; ++i) {
							*(unsigned short *)dstb = cbword;
							dstb += 8;
						}
					}
					lineptr += 2;
					cbptr += 2;
				}
				dst += bufwidth;
			}
			dst += 8 * count - row_step;
		} break;
		case 0x5000: {
			unsigned int i;
			for (i = 0; i < count; i++) {
				unsigned int step = 4 * (bufwidth >> 2);
				unsigned int j;
				unsigned int value;
				unsigned int row = 4;
				unsigned char * dstb;
				unsigned short cbpixel = HicolorTable[*ptrs];
				value = (cbpixel << 16) | cbpixel;
				ptrs += 1;
				dstb = dst;
				for (j = 0; j < row; j++) {
					*(unsigned int *)(dstb + 0) = value;
					*(unsigned int *)(dstb + 4) = value;
					dstb += step;
				}
				dst += 8;
			}
		} break;
		case 0x6000: {
			unsigned int i;
			for (i = 0; i < count; i++) {
				unsigned int step = 4 * (bufwidth >> 2);
				const unsigned char * cbptr = codebook + ((unsigned int)*ptrs << 5);
				ptrs += 1;
				unsigned char * dstb = dst;
				for (unsigned int row = 0; row < 4; ++row) {
					unsigned int pixels1;
					unsigned int pixels2;
					pixels1 = ((unsigned int)*(const unsigned short *)(cbptr + 2) << 16) | *(const unsigned short *)(cbptr + 0);
					cbptr += 4;
					*(unsigned int *)(dstb + 0) = pixels1;
					pixels2 = ((unsigned int)*(const unsigned short *)(cbptr + 2) << 16) | *(const unsigned short *)(cbptr + 0);
					cbptr += 4;
					*(unsigned int *)(dstb + 4) = pixels2;
					dstb += step;
				}
				dst += 8;
			}
		} break;
		case 0x7000: {
			unsigned int i;
			for (i = 0; i < count; ++i) {
				unsigned short index = *ptrs;
				const unsigned char * cbptr = codebook + 32 * index;
				ptrs += 1;
				unsigned char * dstb = dst;
				for (unsigned int row = 0; row < 4; ++row) {
					unsigned char * linew = dstb;
					for (unsigned int col = 0; col < 4; ++col) {
						unsigned short cbword = *(const unsigned short *)cbptr;
						if ((cbword & 0x8000) == 0) {
							*(unsigned short *)linew = cbword;
						}
						linew += 2;
						cbptr += 2;
					}
					dstb += 2 * (bufwidth >> 1);
				}
				dst += 8;
			}
		} break;
		}
		if (dst == last_buf_pos) {
			row_ptr += row_step;
			dst = row_ptr;
			last_buf_pos = row_ptr + (8 * blocksperrow);
		}
	}
}

// 0x00405510
void UnVQ2_4x2_Table(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
#line 580 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Unvqtblc.cpp"
	assert(HicolorTable != 0);
	assert(codebook != 0);
	assert(pointers != 0);
	assert(buffer != 0);
	assert(blocksperrow > 0);
	assert(numrows > 0);
	assert(bufwidth > 0);
#line 275 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Unvqtblc.cpp"

	bufwidth *= 2;
	unsigned char * row_ptr = buffer;
	unsigned char * data_end = buffer + bufwidth * numrows * 4;
	unsigned char * last_buf_pos = buffer + blocksperrow * 8;
	unsigned int row_step = bufwidth * 4;
	unsigned short * ptrs = (unsigned short *)pointers;
	unsigned char * dst = buffer;
	while (dst < data_end) {
		unsigned short valw = *ptrs;
		int code = valw & 0xF000;
		unsigned int count = valw;
		count &= 0xFFFF0FFF;
		ptrs += 1;
		switch (code) {
		case 0: {
			unsigned short cbpixel = HicolorTable[*ptrs];
			unsigned int value = (cbpixel << 16) | cbpixel;
			ptrs += 1;
			unsigned int i;
			unsigned int * dptr = (unsigned int *)dst;
			for (i = 0; i < 2 * count; i++) dptr[i] = value;
			dptr = (unsigned int *)(dst + 2 * bufwidth);
			for (i = 0; i < 2 * count; i++) dptr[i] = value;
			dst += 8 * count;
		} break;
		case 0x1000: {
			dst += 8 * count;
		} break;
		case 0x2000: {
			const unsigned char * cbptr = codebook + ((unsigned int)*ptrs << 5);
			ptrs += 1;
			for (unsigned int row = 0; row < 2; row++) {
				unsigned int pixels1 = ((unsigned int)*(const unsigned short *)(cbptr + 2) << 16) | *(const unsigned short *)(cbptr + 0);
				cbptr += 4;
				unsigned int i;
				unsigned char * dptr = dst;
				for (i = 0; i < count; i++) {
					*(unsigned int *)dptr = pixels1;
					dptr += 8;
				}
				unsigned int pixels2 = ((unsigned int)*(const unsigned short *)(cbptr + 2) << 16) | *(const unsigned short *)(cbptr + 0);
				cbptr += 12;
				unsigned char * dptr2 = dst + 4;
				for (i = 0; i < count; i++) {
					*(unsigned int *)dptr2 = pixels2;
					dptr2 += 8;
				}
				dst += 2 * bufwidth;
			}
			dst += (count * 8) - row_step;
		} break;
		case 0x3000: {
			unsigned short index = *ptrs;
			const unsigned char * cbptr = codebook + 32 * index;
			unsigned int row;
			ptrs += 1;
			for (row = 0; row < 2; ++row) {
				unsigned char * lineptr = dst;
				unsigned int col;
				for (col = 0; col < 4; ++col) {
					unsigned short cbword = *(const unsigned short *)cbptr;
					if ((cbword & 0x8000) == 0) {
						unsigned char * dstb = lineptr;
						unsigned int i;
						for (i = 0; i < count; ++i) {
							*(unsigned short *)dstb = cbword;
							dstb += 8;
						}
					}
					lineptr += 2;
					cbptr += 2;
				}
				cbptr += 8;
				dst += 2 * bufwidth;
			}
			dst += 8 * count - row_step;
		} break;
		case 0x5000: {
			unsigned int i;
			for (i = 0; i < count; i++) {
				unsigned int step = 4 * (bufwidth >> 1);
				unsigned int j;
				unsigned int value;
				unsigned int row = 2;
				unsigned char * dstb;
				unsigned short cbpixel = HicolorTable[*ptrs];
				value = (cbpixel << 16) | cbpixel;
				ptrs += 1;
				dstb = dst;
				for (j = 0; j < row; j++) {
					*(unsigned int *)(dstb + 0) = value;
					*(unsigned int *)(dstb + 4) = value;
					dstb += step;
				}
				dst += 8;
			}
		} break;
		case 0x6000: {
			unsigned int i;
			for (i = 0; i < count; i++) {
				unsigned int step = 4 * (bufwidth >> 1);
				const unsigned char * cbptr = codebook + ((unsigned int)*ptrs << 5);
				ptrs += 1;
				unsigned char * dstb = dst;
				for (unsigned int row = 0; row < 2; ++row) {
					unsigned int pixels1;
					unsigned int pixels2;
					pixels1 = ((unsigned int)*(const unsigned short *)(cbptr + 2) << 16) | *(const unsigned short *)(cbptr + 0);
					cbptr += 4;
					*(unsigned int *)(dstb + 0) = pixels1;
					pixels2 = ((unsigned int)*(const unsigned short *)(cbptr + 2) << 16) | *(const unsigned short *)(cbptr + 0);
					cbptr += 12;
					*(unsigned int *)(dstb + 4) = pixels2;
					dstb += step;
				}
				dst += 8;
			}
		} break;
		case 0x7000: {
			unsigned int i;
			for (i = 0; i < count; ++i) {
				unsigned short index = *ptrs;
				const unsigned char * cbptr = codebook + 32 * index;
				ptrs += 1;
				unsigned char * dstb = dst;
				for (unsigned int row = 0; row < 2; ++row) {
					unsigned char * linew = dstb;
					for (unsigned int col = 0; col < 4; ++col) {
						unsigned short cbword = *(const unsigned short *)cbptr;
						if ((cbword & 0x8000) == 0) {
							*(unsigned short *)linew = cbword;
						}
						linew += 2;
						cbptr += 2;
					}
					dstb += 2 * bufwidth;
				}
				dst += 8;
			}
		} break;
		}
		if (dst == last_buf_pos) {
			row_ptr += row_step;
			dst = row_ptr;
			last_buf_pos = row_ptr + (8 * blocksperrow);
		}
	}
}

// 0x00405940
void UnVQ1_4x4_Table(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
#line 944 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Unvqtblc.cpp"
	assert(codebook != 0);
	assert(pointers != 0);
	assert(buffer != 0);
	assert(blocksperrow > 0);
	assert(numrows > 0);
	assert(bufwidth > 0);
#line 438 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Unvqtblc.cpp"

	bufwidth *= 2;
	unsigned char * row_ptr = buffer;
	unsigned char * data_end = buffer + bufwidth * numrows * 4;
	unsigned char * row_end = buffer + blocksperrow * 8;
	unsigned int row_step = bufwidth * 4;
	unsigned short * src = (unsigned short *)pointers;
	unsigned char * dst = buffer;
	while (dst < data_end) {
		unsigned int type = *src & 0xE000;
		unsigned short index = *src & 0x1FFF;

		src += 1;

		switch (type) {
		case 0: {
			const unsigned char * cb = codebook + (index << 5);

			for (unsigned int i = 0; i < 2; i++) {
				unsigned int pixels1;
				unsigned int pixels2;

				pixels1 = ((unsigned int)*(const unsigned short *)(cb + 2) << 16) | *(const unsigned short *)(cb + 0);
				cb += 4;
				*(unsigned int *)(dst + 0) = pixels1;

				pixels2 = ((unsigned int)*(const unsigned short *)(cb + 2) << 16) | *(const unsigned short *)(cb + 0);
				cb += 12;
				*(unsigned int *)(dst + 4) = pixels2;

				dst += bufwidth * 2;
			}

			dst += 8 - row_step;
		} break;

		case 0x2000: {
			const unsigned short * cb = (const unsigned short *)(codebook + (index << 5));

			for (unsigned int i = 0; i < 2; i++) {
				unsigned short * dstw = (unsigned short *)dst;

				for (unsigned int j = 0; j < 4; j++) {
					if ((*cb & 0x8000) == 0) {
						*dstw = *cb;
					}
					dstw++;
					cb++;
				}
				cb += 4;
				dst += bufwidth * 2;
			}

			dst += 8 - row_step;
		} break;

		case 0x4000: {
			dst += 8;
		} break;
		}

		if (dst == row_end) {
			row_ptr += row_step;
			dst = row_ptr;
			row_end = row_ptr + blocksperrow * 8;
		}
	}
}

// 0x00405B30
void UnVQ1_4x2_Table(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
#line 1145 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Unvqtblc.cpp"
	assert(codebook != 0);
	assert(pointers != 0);
	assert(buffer != 0);
	assert(blocksperrow > 0);
	assert(numrows > 0);
	assert(bufwidth > 0);
#line 520 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Unvqtblc.cpp"

	bufwidth *= 2;
	unsigned char * row_ptr = buffer;
	unsigned char * data_end = buffer + bufwidth * numrows * 4;
	unsigned char * last_buf_pos = buffer + blocksperrow * 8;
	unsigned int row_step = bufwidth * 4;
	unsigned short * src = (unsigned short *)pointers;
	unsigned char * dst = buffer;
	while (dst < data_end) {
		unsigned int type = *src & 0xE000;
		unsigned short cb_idx = *src & 0x1FFF;
		src += 1;
		unsigned int count = 0;
		unsigned int index;
		switch (type) {
		case 0: {
			dst += (cb_idx & 0xFF) * 8;
		} break;
		case 0x2000: {
			unsigned int code = cb_idx;
			count = ((code >> 7) & 0x3E) + 2;
			index = code & 0xFF;
		}
		case 0xA000: {
			if (count == 0) {
				count = *(unsigned char *)src;
				index = cb_idx;
				src = (unsigned short *)((unsigned char *)src + 1);
			}
			const unsigned char * cb = codebook + (index << 5);
			for (unsigned int row = 0; row < 2; row++) {
				unsigned int pixels1 = ((unsigned int)*(const unsigned short *)(cb + 2) << 16) | *(const unsigned short *)(cb + 0);
				cb += 4;
				unsigned char * dstw = dst;
				for (unsigned int n = 0; n < count; n++) {
					*(unsigned int *)dstw = pixels1;
					dstw += 8;
				}
				unsigned int pixels2 = ((unsigned int)*(const unsigned short *)(cb + 2) << 16) | *(const unsigned short *)(cb + 0);
				cb += 12;
				dstw = dst + 4;
				for (unsigned int i2 = 0; i2 < count; i2++) {
					*(unsigned int *)dstw = pixels2;
					dstw += 8;
				}
				dst += bufwidth * 2;
			}
			dst += 8 * count - row_step;
		} break;
		case 0x4000: {
			index = *((unsigned char *)src - 2);
			count = ((cb_idx >> 7) & 0x3E) + 2;
			const unsigned char * cb = codebook + (index << 5);
			unsigned int stride = bufwidth >> 2;
			unsigned char * dstw = dst;
			for (unsigned int row = 0; row < 2; row++) {
				unsigned int pixels1 = ((unsigned int)*(const unsigned short *)(cb + 2) << 16) | *(const unsigned short *)(cb + 0);
				cb += 4;
				*(unsigned int *)(dstw + 0) = pixels1;
				unsigned int pixels2 = ((unsigned int)*(const unsigned short *)(cb + 2) << 16) | *(const unsigned short *)(cb + 0);
				cb += 12;
				*(unsigned int *)(dstw + 4) = pixels2;
				dstw += stride * 4;
			}
			dst += 8;
			unsigned char * byte_src = (unsigned char *)src;
			for (unsigned int n = 0; n < count; n++) {
				index = *byte_src;
				byte_src++;
				const unsigned char * cb2 = codebook + (index << 5);
				unsigned char * d2 = dst;
				for (unsigned int row2 = 0; row2 < 2; row2++) {
					unsigned int pixels1 = ((unsigned int)*(const unsigned short *)(cb2 + 2) << 16) | *(const unsigned short *)(cb2 + 0);
					cb2 += 4;
					*(unsigned int *)(d2 + 0) = pixels1;
					unsigned int pixels2 = ((unsigned int)*(const unsigned short *)(cb2 + 2) << 16) | *(const unsigned short *)(cb2 + 0);
					cb2 += 12;
					*(unsigned int *)(d2 + 4) = pixels2;
					d2 += stride * 8;
				}
				dst += 8;
			}
			src = (unsigned short *)byte_src;
		} break;
		case 0x6000: {
			index = cb_idx;
			const unsigned char * cb = codebook + (index << 5);
			for (unsigned int row = 0; row < 4; row++) {
				unsigned int pixels1 = ((unsigned int)*(const unsigned short *)(cb + 2) << 16) | *(const unsigned short *)(cb + 0);
				cb += 4;
				*(unsigned int *)(dst + 0) = pixels1;
				unsigned int pixels2 = ((unsigned int)*(const unsigned short *)(cb + 2) << 16) | *(const unsigned short *)(cb + 0);
				cb += 12;
				*(unsigned int *)(dst + 4) = pixels2;
				dst += bufwidth * 2;
			}
			dst += 8 - row_step;
		} break;
		case 0x8000: {
			index = cb_idx;
			const unsigned short * cb = (const unsigned short *)(codebook + (index << 5));
			for (unsigned int row = 0; row < 4; row++) {
				unsigned short * dstw = (unsigned short *)dst;
				for (unsigned int c2 = 0; c2 < 4; c2++) {
					if ((*cb & 0x8000) == 0) {
						*dstw = *cb;
					}
					dstw++;
					cb++;
				}
				cb += 4;
				dst += bufwidth * 2;
			}
			dst += 8 - row_step;
		} break;
		case 0xC000: {
			count = *(unsigned char *)src;
			index = cb_idx;
			src = (unsigned short *)((unsigned char *)src + 1);
			const unsigned short * cb = (const unsigned short *)(codebook + (index << 5));
			for (unsigned int row = 0; row < 2; row++) {
				unsigned short * dstw = (unsigned short *)dst;
				for (unsigned int c2 = 0; c2 < 4; c2++) {
					unsigned short pixel = *cb;
					if ((*cb & 0x8000) == 0) {
						unsigned short * d2 = dstw;
						for (unsigned int n = 0; n < count; n++) {
							*d2 = pixel;
							d2 += 4;
						}
					}
					dstw++;
					cb++;
				}
				cb += 4;
				dst += bufwidth * 2;
			}
			dst += 8 * count - row_step;
		} break;
		}
		if (dst == last_buf_pos) {
			row_ptr += row_step;
			dst = row_ptr;
			last_buf_pos = row_ptr + blocksperrow * 8;
		}
	}
}
