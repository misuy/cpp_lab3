#include "rgb_yuv_planar.hpp"
#include "thread_pool.hpp"
#include <iostream>

#define BENCH_ITERS 256

int main(void) {
  std::vector<size_t> convert_sizes;
  size_t size = 32;
  while (size <= 1048576) {
    convert_sizes.push_back(size);
    size *= 2;
  }
  rgb_yuv_planar_convert_bench(convert_sizes, BENCH_ITERS);
}
