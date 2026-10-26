#pragma once
#include <algorithm>
#include <array>
#include <span>
#include <stddef.h>
#include <string>
#include <vector>

template <typename T, size_t S> class RingBuffer {
public:
  RingBuffer() = default;
  void insert(const T &element) {
    data_[size_ % S] = element;
    size_++;
    if (size_ > 2 * S) {
      size_ -= S;
    }
  }

  void clear() {
    data_ = {};
    size_ = 0;
  }

  std::vector<T> data() {
    std::vector<T> outData{};
    if (size_ > S) {
      outData.insert(outData.end(), data_.begin() + size_ % S, data_.end());
      outData.insert(outData.end(), data_.begin(), data_.begin() + size_ % S);
    } else {
      outData = {data_.begin(), data_.begin() + size_};
    }
    std::sort(outData.begin(), outData.end());
    return outData;
  }

  size_t size() { return size_ < S ? size_ : S; }

  std::string toString() {
    std::string out;
    out += "[";
    for (auto e : data()) {
      out += std::to_string(e);
      out += ", ";
    }
    if (out.length() > 1) {
      out.pop_back();
    }
    out += "]";
    return out;
  }

private:
  std::array<T, S> data_;
  size_t size_ = 0;
};
