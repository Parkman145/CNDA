#ifndef NDARRAY
#define NDARRAY

#include "vectorutils.h"
#include <cstddef>
#include <functional>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>
#include <cstring>

namespace CNDA {
template <typename T>
class Ndarray
{
private: // Private
  std::shared_ptr<T[]> data;
  std::vector<int> shape;
  std::vector<int> strides;
  int offset;
  const int size;

  int compute_index(const std::vector<int> &location) const;
  void compute_strides();

public:
  Ndarray(const std::vector<int> &shape);
  Ndarray(const std::vector<int> &shape, const std::vector<T> &data);
  Ndarray(const std::vector<int> &shape, const std::shared_ptr<T[]> input_data_ptr, int data_size, int offset, const std::vector<int> &strides);
  Ndarray(const std::vector<int> &shape, T val);

  void write_data(const std::vector<T>& new_data);
  bool is_contiguous() const ;
  int ndim() const;

  T &operator[](const std::vector<int> &location);
  T &operator[](const int location);

  const T &operator[](const std::vector<int> &location) const;
  const T &operator[](const int location) const;

  template<typename Op>
  static Ndarray<T> element_wise(const Ndarray<T> &lhs, const Ndarray<T> &rhs,  Op op); 
  template<typename Op>
  Ndarray<T> element_wise(const Ndarray<T> &other, Op op) const;
  template<typename Op>
  Ndarray<T> element_wise(Op op) const;
  template<typename Op>
  Ndarray<T> element_wise(T val, Op op) const;

  Ndarray<T> operator+(const Ndarray<T> &other) const;
  Ndarray<T> operator-(const Ndarray<T> &other) const;
  Ndarray<T> operator*(const Ndarray<T> &other) const;
  Ndarray<T> operator/(const Ndarray<T> &other) const;

  Ndarray<T> operator+(const T &other) const;
  Ndarray<T> operator-(const T &other) const;
  Ndarray<T> operator*(const T &other) const;
  Ndarray<T> operator/(const T &other) const;

  static Ndarray<T> matmul(const Ndarray<T>& mat1, const Ndarray<T>& mat2);

  friend std::ostream& operator<<(std::ostream& os, const Ndarray<T>& array) {

    std::vector<int> checkpoints(array.ndim());

    int mult = 1;
    
    for (int i = checkpoints.size()-1; i >= 0; i--) {
      mult *= array.shape[i];
      checkpoints[i] = mult;
    }

    for (int i = 0; i < array.size; i++) {
      for (auto checkpoint : checkpoints) {
        if (i % checkpoint == 0) {
          os << "[";
        }  
        
      }
      os << " " << array.data[i] << ", ";
      
      int newlines = 0;
      for (auto checkpoint : checkpoints) {
        if (i % checkpoint == checkpoint-1) {
          os << "]";
          newlines++;
        }
      }
      os << std::string(newlines, '\n');
    }
    return os;
  }

  void reshape(const std::vector<int>& shape );
  const std::vector<int> get_shape() const { return shape; };
  const std::vector<T>& get_data() const { return data; };
  const std::shared_ptr<T[]> get_data_ptr() const { return data; };
  const int get_size() const { return size; };
  class InvalidShapeException : public std::exception
  {
    virtual const char *what() const throw() { return "Invalid Shape"; }
  };

  class IncompatibleShape : public std::exception
  {
    virtual const char *what() const throw() { return "Incompatible Shape"; }
  };
  class IncompatibleDimensions : public std::exception
  {
    virtual const char *what() const throw()
    {
      return "Incompatible Dimensions";
    }
  };
};

template <typename T>
Ndarray<T>::Ndarray(const std::vector<int> &shape)
  : shape{shape}, size{vector_utils::product(shape)}
{
  data = std::shared_ptr<T[]>(new T[size](), std::default_delete<T[]>());
  compute_strides();
}

template <typename T>
Ndarray<T>::Ndarray(const std::vector<int> &shape, const std::vector<T> &input_data)
  : shape{shape}, size{vector_utils::product(shape)}
{
  if (input_data.size() != size)
  {
    throw InvalidShapeException();
  }

  data = std::shared_ptr<T[]>(new T[size], std::default_delete<T[]>());

  std::memcpy(data.get(), input_data.data(), input_data.size() * sizeof(T));
  compute_strides();
}

template <typename T>
Ndarray<T>::Ndarray(const std::vector<int> &shape, const std::shared_ptr<T[]> input_data_ptr, int data_size, int offset, const std::vector<int> &strides)
  : shape{shape}, data{input_data_ptr}, offset{offset}, strides{strides}, size{vector_utils::product(shape)}
{
  if (shape.size() != strides.size()){
    throw std::invalid_argument("size of shape and strides must match");
  }

  std::vector<int> min_index(ndim());
  std::vector<int> max_index(ndim());
  // Checking if min and max are in-bounds
  for (int i = 0; i < shape.size(); i++){
    if (strides[i] > 0){
      min_index[i] = 0;
      max_index[i] = shape[i] - 1;
    } else {
      min_index[i] = shape[i] - 1;
      max_index[i] = 0;
    
    }
  }
  if (compute_index(min_index) < 0) {
    throw std::invalid_argument("Minimum possible index must be inside data buffer range");
  }

  if (compute_index(max_index) >= data_size) {
    throw std::invalid_argument("Maximum possible index must be inside data buffer range");
  }

}

template <typename T>
Ndarray<T>::Ndarray(const std::vector<int> &shape, T val)
  : shape{shape}, size{vector_utils::product(shape)}
{
  data = std::shared_ptr<T[]>(new T[size](), std::default_delete<T[]>());
  std::fill(data.get(), data.get() + size, val);
  compute_strides();
}

// No bounds checking. Use with caution.
template <typename T>
int Ndarray<T>::compute_index(const std::vector<int> &location) const
{
  int pos = offset;

  for (int i = ndim() - 1; i >= 0; i--)
  {
    pos += location[i] * strides[i];
  }

  return pos;
}

template <typename T>
void Ndarray<T>::compute_strides(){
  offset = 0;
  strides.resize(ndim());
  int prod = 1;
  for(int i = ndim()-1; i >=0; i--) {
      strides[i] = prod;
      prod *= shape[i];
  }
}

template <typename T>
bool Ndarray<T>::is_contiguous() const {
  int expected = 1;
  for(int i = ndim()-1; i >=0; i--) {
      if (expected != strides[i]) return false;
      expected *= shape[i];
  }
  return true;
}

template <typename T>
int Ndarray<T>::ndim() const {
  return shape.size();
}

template <typename T>
void Ndarray<T>::write_data(const std::vector<T> &new_data){
  if (size != new_data.size()) {
    throw std::invalid_argument("Vectors size must match");
  }

  memcpy(data.get(), new_data.data(), size*sizeof(T));
}

template <typename T>
T &Ndarray<T>::operator[](const std::vector<int> &location)
{
  if (location.size() != ndim())
  {
    throw IncompatibleDimensions();
  }

  for (int i = 0; i < ndim(); i++)
  {
    if (location[i] >= shape[i])
    {
      throw std::out_of_range("Location out of bounds");
    }
  }

  return data[compute_index(location)];
}


template <typename T>
T &Ndarray<T>::operator[](const int location)
{
  if (location >= size)
  {
    throw std::out_of_range("Location out of data buffer range");
  }

  return data[location];
}

template <typename T>
const T &Ndarray<T>::operator[](const std::vector<int> &location) const
{
  return const_cast<Ndarray<T>&>(*this).operator[](location);
}

template <typename T>
const T &Ndarray<T>::operator[](const int location) const
{
  return const_cast<Ndarray<T>&>(*this).operator[](location);
}
template <typename T>
template <typename Op>
Ndarray<T> Ndarray<T>::element_wise(const Ndarray<T> &lhs, const Ndarray<T> &rhs, Op op) {
  if (lhs.shape != rhs.shape)
  {
    throw IncompatibleShape();
  }

  Ndarray<T> result(lhs.shape);
  if (lhs.is_contiguous() && rhs.is_contiguous()){
    for (int i = 0; i < lhs.size; i++)
    {
      result.data[i] = op(lhs.data[i], rhs.data[i]);
    }
  } else {
    // TODO
  }

  return result;

}

template <typename T>
template <typename Op>
Ndarray<T> Ndarray<T>::element_wise(const Ndarray<T> &other, Op op) const {
  return element_wise(*this, other);
}

template <typename T>
template <typename Op>
Ndarray<T> Ndarray<T>::element_wise(Op op) const {
  Ndarray<T> result(shape);
  
  if (is_contiguous()) {
    for (int i = 0; i < size; i++)
    {
      result.data[i] = op(data[i]);
    }

  } else {
    // TODO
  }

  return result;
  
}


template <typename T>
template <typename Op>
Ndarray<T> Ndarray<T>::element_wise(T val, Op op) const {
  auto func = [val, op](T other) { return op(other, val); };
  
  return element_wise(func);
  
}


template <typename T>
Ndarray<T> Ndarray<T>::operator+(const Ndarray<T> &other) const
{
  return element_wise(*this, other, std::plus<T>());
}

template <typename T>
Ndarray<T> Ndarray<T>::operator-(const Ndarray<T> &other) const
{
  return element_wise(*this, other, std::minus<T>());
}

template <typename T>
Ndarray<T> Ndarray<T>::operator*(const Ndarray<T> &other) const
{
  return element_wise(*this, other, std::multiplies<T>());
}

template <typename T>
Ndarray<T> Ndarray<T>::operator/(const Ndarray<T> &other) const
{
  return element_wise(*this, other, std::divides<T>());
}


template <typename T>
Ndarray<T> Ndarray<T>::operator+(const T &other) const
{
  return element_wise(other, std::plus<T>());
}

template <typename T>
Ndarray<T> Ndarray<T>::operator-(const T &other) const
{
  return element_wise(other, std::minus<T>());
}

template <typename T>
Ndarray<T> Ndarray<T>::operator*(const T &other) const
{
  return element_wise(other, std::multiplies<T>());
}

template <typename T>
Ndarray<T> Ndarray<T>::operator/(const T &other) const
{
  return element_wise(other, std::divides<T>());
}

template <typename T>
void Ndarray<T>::reshape(const std::vector<int>& new_shape) {
  if (vector_utils::product(new_shape) != vector_utils::product(shape)) {
    throw IncompatibleShape();
  }

  shape = new_shape;
}
}
#endif