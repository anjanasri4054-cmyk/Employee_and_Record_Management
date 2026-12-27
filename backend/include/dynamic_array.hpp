#ifndef DYNAMIC_ARRAY_HPP
#define DYNAMIC_ARRAY_HPP

#include <cstddef>
#include <stdexcept>
#include <utility>

// Custom manual dynamic array implemented with raw pointers.
// Replaces std::vector across our data structures and algorithm modules.
template <typename T>
class DynamicArray {
private:
    T* data_;
    size_t size_;
    size_t capacity_;

    void grow(size_t minCapacity) {
        size_t newCap = (capacity_ == 0) ? 8 : capacity_ * 2;
        if (newCap < minCapacity) newCap = minCapacity;
        T* next = new T[newCap];
        for (size_t i = 0; i < size_; ++i) {
            next[i] = std::move(data_[i]);
        }
        delete[] data_;
        data_ = next;
        capacity_ = newCap;
    }

public:
    DynamicArray() : data_(nullptr), size_(0), capacity_(0) {}

    explicit DynamicArray(size_t initialCapacity)
        : data_(initialCapacity > 0 ? new T[initialCapacity] : nullptr),
          size_(0),
          capacity_(initialCapacity) {}

    DynamicArray(const DynamicArray& other)
        : data_(other.capacity_ > 0 ? new T[other.capacity_] : nullptr),
          size_(other.size_),
          capacity_(other.capacity_) {
        for (size_t i = 0; i < size_; ++i) {
            data_[i] = other.data_[i];
        }
    }

    DynamicArray(DynamicArray&& other) noexcept
        : data_(other.data_), size_(other.size_), capacity_(other.capacity_) {
        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
    }

    DynamicArray& operator=(const DynamicArray& other) {
        if (this == &other) return *this;
        T* next = other.capacity_ > 0 ? new T[other.capacity_] : nullptr;
        for (size_t i = 0; i < other.size_; ++i) {
            next[i] = other.data_[i];
        }
        delete[] data_;
        data_ = next;
        size_ = other.size_;
        capacity_ = other.capacity_;
        return *this;
    }

    DynamicArray& operator=(DynamicArray&& other) noexcept {
        if (this == &other) return *this;
        delete[] data_;
        data_ = other.data_;
        size_ = other.size_;
        capacity_ = other.capacity_;
        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
        return *this;
    }

    ~DynamicArray() {
        delete[] data_;
    }

    void pushBack(const T& value) {
        if (size_ >= capacity_) grow(size_ + 1);
        data_[size_++] = value;
    }

    void pushBack(T&& value) {
        if (size_ >= capacity_) grow(size_ + 1);
        data_[size_++] = std::move(value);
    }

    void popBack() {
        if (size_ == 0) throw std::out_of_range("DynamicArray is empty");
        --size_;
    }

    void removeAt(size_t index) {
        if (index >= size_) throw std::out_of_range("DynamicArray index out of range");
        for (size_t i = index; i + 1 < size_; ++i) {
            data_[i] = std::move(data_[i + 1]);
        }
        --size_;
    }

    void clear() {
        size_ = 0;
    }

    void reverse() {
        if (size_ < 2) return;
        size_t l = 0, r = size_ - 1;
        while (l < r) {
            T tmp = std::move(data_[l]);
            data_[l] = std::move(data_[r]);
            data_[r] = std::move(tmp);
            ++l;
            --r;
        }
    }

    void reserve(size_t newCap) {
        if (newCap > capacity_) grow(newCap);
    }

    size_t size() const { return size_; }
    size_t capacity() const { return capacity_; }
    bool empty() const { return size_ == 0; }

    T& operator[](size_t index) { return data_[index]; }
    const T& operator[](size_t index) const { return data_[index]; }

    T& at(size_t index) {
        if (index >= size_) throw std::out_of_range("DynamicArray index out of range");
        return data_[index];
    }

    const T& at(size_t index) const {
        if (index >= size_) throw std::out_of_range("DynamicArray index out of range");
        return data_[index];
    }

    T& back() {
        if (size_ == 0) throw std::out_of_range("DynamicArray is empty");
        return data_[size_ - 1];
    }

    const T& back() const {
        if (size_ == 0) throw std::out_of_range("DynamicArray is empty");
        return data_[size_ - 1];
    }
};

#endif // DYNAMIC_ARRAY_HPP
