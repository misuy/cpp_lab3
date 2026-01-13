#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

void rgb_yuv_planar_alloc_data(size_t size, uint8_t **r_, uint8_t **g_,
                               uint8_t **b_, float **y_, float **u_,
                               float **v_);

void rgb_planar_print(size_t size, uint8_t *r_, uint8_t *g_, uint8_t *b_);
void yuv_planar_print(size_t size, float *y, float *u, float *v);

void rgb_yuv_planar_convert_naive(size_t size, uint8_t *r_, uint8_t *g_,
                                  uint8_t *b_, float *y, float *u, float *v);

void rgb_yuv_planar_convert_avx2(size_t size, uint8_t *r_, uint8_t *g_,
                                 uint8_t *b_, float *y, float *u, float *v);

void rgb_yuv_planar_convert_mt(size_t size, uint8_t *r_, uint8_t *g_,
                               uint8_t *b_, float *y, float *u, float *v);

void rgb_yuv_planar_convert_bench(std::vector<size_t> sizes, size_t iters);