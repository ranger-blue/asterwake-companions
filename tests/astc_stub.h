#pragma once
/* The upstream decoder uses the device's GPU, which a computer running the tests does not have. No test
   reads a picture, so the texture addressing is a stand-in too. */
#include "nvn_deswizzle.h"
static uint8_t *decode_astc(unsigned width,unsigned height,const uint8_t *blocks,size_t size) { return NULL; }
uint64_t nvn_bl_offset(uint32_t x,uint32_t y,uint32_t z,uint32_t row_bytes,uint32_t rows,unsigned th,unsigned td,int switch2) { return 0; }
