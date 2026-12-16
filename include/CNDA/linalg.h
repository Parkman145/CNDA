#ifndef LINALG_H
#define LINALG_h
#include "ndarray.h"
#include <csignal>
#include <stdexcept>

namespace CNDA {
namespace linalg {
    template <typename T>
    Ndarray<T> identity_matrix(int n){
        if (n < 1) throw(std::invalid_argument("n must be >= 1"));
        Ndarray<T> result{{n, n}, 0};
        for (int i = 0; i < n; i++){
            result[{i, i}] = 1;
        }
        return result;
    }

    template <typename T>
    Ndarray<T> matmul(const Ndarray<T>& mat1, const Ndarray<T>& mat2) {
      if (mat1.get_shape().size() != 2 || mat2.get_shape().size() != 2){
        throw Ndarray<T>::InvalidShapeException();
      }
    
      if (mat1.get_shape()[1] != mat2.get_shape()[0]){
        throw Ndarray<T>::IncompatibleShape();
      }
    
    
      Ndarray<T> result({mat1.get_shape()[0], mat2.get_shape()[1]});
    
      for (int i = 0; i < mat1.get_shape()[0]; i++){
        for (int j = 0; j < mat2.get_shape()[1]; j++) {
          for (int k = 0; k < mat1.get_shape()[1]; k++){
            result[{i, j}] += mat1[{i, k}] * mat2[{k, j}];
          }
        }
      }
    
      return result;
    
    }

    template <typename T>
    Ndarray<T> outer(const Ndarray<T>& vec1, const Ndarray<T>& vec2) {
      if (vec1.ndim() > 1 or vec2.ndim() > 1) {
        throw Ndarray<T>::IncompatibleDimensions();
      }
      int n = vec1.get_size();
      int m = vec2.get_size();
      Ndarray<T> result{{n, m}};
      for (int i = 0; i < n; i++) {
        for (int j = 0; j < m; j++) {
          result[{i, j}] = vec1[i] * vec2[j];
        }
      }
      return result;
    }
}

}

#endif