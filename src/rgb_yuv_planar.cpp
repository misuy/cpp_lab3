#include "rgb_yuv_planar.hpp"

#include <ctime>
#include <functional>
#include <immintrin.h>
#include <iostream>
#include <stdexcept>

#include "common.hpp"
#include "thread_pool.hpp"

void rgb_yuv_planar_alloc_data(size_t size, uint8_t **r_, uint8_t **g_,
                               uint8_t **b_, float **y_, float **u_,
                               float **v_) {
  srand((int)time(0));
  uint8_t *r = (uint8_t *)malloc_aligned<uint8_t>(size);
  uint8_t *g = (uint8_t *)malloc_aligned<uint8_t>(size);
  uint8_t *b = (uint8_t *)malloc_aligned<uint8_t>(size);
  float *y = (float *)malloc_aligned<float>(size);
  float *u = (float *)malloc_aligned<float>(size);
  float *v = (float *)malloc_aligned<float>(size);
  for (size_t i = 0; i < size; i++) {
    r[i] = rand() & 0xff;
    g[i] = rand() & 0xff;
    b[i] = rand() & 0xff;
  }
  *r_ = r;
  *g_ = g;
  *b_ = b;
  *y_ = y;
  *u_ = u;
  *v_ = v;
}

void rgb_planar_print(size_t size, uint8_t *r, uint8_t *g, uint8_t *b) {
  std::cout << size << ":\n";
  for (size_t i = 0; i < size; i++) {
    std::cout << '(' << (int)r[i] << ", " << (int)g[i] << ", " << (int)b[i]
              << ")\n";
  }
  std::cout << '\n';
}

void yuv_planar_print(size_t size, float *y, float *u, float *v) {
  std::cout << size << ":\n";
  for (size_t i = 0; i < size; i++) {
    std::cout << '(' << y[i] << ", " << u[i] << ", " << v[i] << ")\n";
  }
  std::cout << '\n';
}

// y = k_r * r + k_g * g + k_b * b
// u = b - y
// v = r - y
// Rec. 601
static float k_r = 0.299;
static float k_b = 0.114;
static float k_g = 1 - k_r - k_b;

void rgb_yuv_planar_convert_naive(size_t size, uint8_t *r_, uint8_t *g_,
                                  uint8_t *b_, float *y, float *u, float *v) {
  for (size_t i = 0; i < size; i++) {
    uint8_t r = r_[i];
    uint8_t g = g_[i];
    uint8_t b = b_[i];
    float y_ = k_r * r + k_g * g + k_b * b;
    y[i] = y_;
    u[i] = b - y_;
    v[i] = r - y_;
  }
}

__m256 ps_load_u8(uint8_t *data) {
  __m128i vec8 = _mm_loadu_si128((const __m128i *)data);
  __m256i vec32 = _mm256_cvtepu8_epi32(vec8);
  return _mm256_cvtepi32_ps(vec32);
}

constexpr int AVX2_FLOAT_WIDTH = 256 / sizeof(float) / 8;

void rgb_yuv_planar_convert_avx2(size_t size, uint8_t *r_, uint8_t *g_,
                                 uint8_t *b_, float *y, float *u, float *v) {
  if (size % 8 != 0) {
    throw std::invalid_argument("_");
  }

  __m256 k_r_vec = _mm256_set1_ps(k_r);
  __m256 k_g_vec = _mm256_set1_ps(k_g);
  __m256 k_b_vec = _mm256_set1_ps(k_b);
  for (size_t i = 0; i < size; i += AVX2_FLOAT_WIDTH) {
    __m256 r_vec = ps_load_u8(r_ + i);
    __m256 g_vec = ps_load_u8(g_ + i);
    __m256 b_vec = ps_load_u8(b_ + i);
    __m256 y_vec = _mm256_add_ps(_mm256_add_ps(_mm256_mul_ps(k_r_vec, r_vec),
                                               _mm256_mul_ps(k_g_vec, g_vec)),
                                 _mm256_mul_ps(k_b_vec, b_vec));
    __m256 u_vec = _mm256_sub_ps(b_vec, y_vec);
    __m256 v_vec = _mm256_sub_ps(r_vec, y_vec);
    _mm256_store_ps(y + i, y_vec);
    _mm256_store_ps(u + i, u_vec);
    _mm256_store_ps(v + i, v_vec);
  }
}

void rgb_yuv_planar_convert_naive_chunk(size_t start, size_t end, uint8_t *r_,
                                        uint8_t *g_, uint8_t *b_, float *y,
                                        float *u, float *v) {
  for (size_t i = start; i < end; i++) {
    uint8_t r = r_[i];
    uint8_t g = g_[i];
    uint8_t b = b_[i];
    float y_ = k_r * r + k_g * g + k_b * b;
    y[i] = y_;
    u[i] = b - y_;
    v[i] = r - y_;
  }
}

void rgb_yuv_planar_convert_mt(size_t size, uint8_t *r_, uint8_t *g_,
                               uint8_t *b_, float *y, float *u, float *v) {
  ThreadPool<std::function<int(void)>, int> tp;
  size_t threads_cnt = tp.threads_cnt();
  size_t per_thread = size / threads_cnt;
  for (size_t i = 0; i < threads_cnt; i++) {
    size_t start = per_thread * i;
    size_t end = i == (threads_cnt - 1) ? size : start + per_thread;
    tp.dispatch_task([&, start, end] {
      rgb_yuv_planar_convert_naive_chunk(start, end, r_, g_, b_, y, u, v);
      return 0;
    });
  }
}

void _planar_convert_bench(
    FILE *f, size_t size,
    std::function<void(size_t, uint8_t *, uint8_t *, uint8_t *, float *,
                       float *, float *)>
        fn) {
  uint8_t *r, *g, *b;
  float *y, *u, *v;
  rgb_yuv_planar_alloc_data(size, &r, &g, &b, &y, &u, &v);
  double time = measure([&]() { fn(size, r, g, b, y, u, v); });
  fprintf(f, "%f\n", time);
  free(r);
  free(g);
  free(b);
  free(y);
  free(u);
  free(v);
}

void rgb_yuv_planar_convert_bench(std::vector<size_t> sizes, size_t iters) {
  std::string dir_path = "bench/planar_convert";
  std::string naive_dir_path = dir_path + "/naive";
  for (auto size : sizes) {
    std::string file_path = naive_dir_path + "/" + std::to_string(size);
    std::cout << file_path << "\n";
    FILE *f = fopen(file_path.c_str(), "w");
    for (size_t i = 0; i < iters; i++) {
      _planar_convert_bench(f, size, rgb_yuv_planar_convert_naive);
    }
    fclose(f);
  }

  std::string avx2_dir_path = dir_path + "/avx2";
  for (auto size : sizes) {
    std::string file_path = avx2_dir_path + "/" + std::to_string(size);
    std::cout << file_path << "\n";
    FILE *f = fopen(file_path.c_str(), "w");
    for (size_t i = 0; i < iters; i++) {
      _planar_convert_bench(f, size, rgb_yuv_planar_convert_avx2);
    }
    fclose(f);
  }

  std::string mt_dir_path = dir_path + "/mt";
  for (auto size : sizes) {
    std::string file_path = mt_dir_path + "/" + std::to_string(size);
    std::cout << file_path << "\n";
    FILE *f = fopen(file_path.c_str(), "w");
    for (size_t i = 0; i < iters; i++) {
      _planar_convert_bench(f, size, rgb_yuv_planar_convert_mt);
    }
    fclose(f);
  }
}
