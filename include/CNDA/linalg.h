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
}
}

#endif