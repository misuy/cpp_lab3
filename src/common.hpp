#pragma once

#include <chrono>
#include <cstdlib>
#include <functional>

template <typename T> T *malloc_aligned(size_t size, size_t alignment = 32) {
  void *ptr;
  posix_memalign(&ptr, alignment, size * sizeof(T));
  return (T *)ptr;
}

inline double measure(std::function<void(void)> fn) {
  auto start = std::chrono::high_resolution_clock::now();
  fn();
  auto end = std::chrono::high_resolution_clock::now();
  std::chrono::duration<double, std::nano> dur = end - start;
  return dur.count();
}
