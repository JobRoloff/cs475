#include "matmultKernel.h"

#ifndef FOOTPRINT_SIZE
#define FOOTPRINT_SIZE BLOCK_SIZE
#endif

// Defines a GPU kernel to perform matrix multiplication of A x B = C
// where each thread block computes a FOOTPRINT_SIZE x FOOTPRINT_SIZE tile of C,
// and each thread computes (FOOTPRINT_SIZE / BLOCK_SIZE)^2 elements of C.
__global__ void MatMulKernel(Matrix A, Matrix B, Matrix C) {
  const int ratio = FOOTPRINT_SIZE / BLOCK_SIZE;

  const int thread_row = threadIdx.y;
  const int thread_col = threadIdx.x;
  const int block_row = blockIdx.y;
  const int block_col = blockIdx.x;

  // Top-left of this thread block's FOOTPRINT_SIZE x FOOTPRINT_SIZE tile in C
  float *Csub = &C.elements[C.stride * FOOTPRINT_SIZE * block_row + FOOTPRINT_SIZE * block_col];

  // Register accumulators for each element this thread computes in Csub
  // For FOOTPRINT_SIZE = 2 * BLOCK_SIZE, ratio = 2 -> 2x2 = 4 floats per thread
  float c_val[FOOTPRINT_SIZE / BLOCK_SIZE][FOOTPRINT_SIZE / BLOCK_SIZE];
  #pragma unroll
  for (int i = 0; i < ratio; ++i) {
    #pragma unroll
    for (int j = 0; j < ratio; ++j) {
      c_val[i][j] = 0.0f;
    }
  }

  // Shared memory tiles covering the full footprint along A's rows and B's cols
  // across a BLOCK_SIZE inner dimension per iteration m.
  __shared__ float shared_A[FOOTPRINT_SIZE][BLOCK_SIZE];
  __shared__ float shared_B[BLOCK_SIZE][FOOTPRINT_SIZE];

  const int num_steps = A.width / BLOCK_SIZE;

  for (int m = 0; m < num_steps; ++m) {
    // A slice: FOOTPRINT_SIZE rows x BLOCK_SIZE cols starting at (FOOTPRINT_SIZE * block_row, BLOCK_SIZE * m)
    // B slice: BLOCK_SIZE rows x FOOTPRINT_SIZE cols starting at (BLOCK_SIZE * m, FOOTPRINT_SIZE * block_col)
    float *Asub = &A.elements[A.stride * FOOTPRINT_SIZE * block_row + BLOCK_SIZE * m];
    float *Bsub = &B.elements[B.stride * BLOCK_SIZE * m + FOOTPRINT_SIZE * block_col];

    // Each thread loads `ratio` rows of shared_A (1 column each)
    #pragma unroll
    for (int i = 0; i < ratio; ++i) {
      int r = thread_row + i * BLOCK_SIZE;
      shared_A[r][thread_col] = Asub[r * A.stride + thread_col];
    }

    // Each thread loads `ratio` columns of shared_B (1 row each)
    #pragma unroll
    for (int j = 0; j < ratio; ++j) {
      int c = thread_col + j * BLOCK_SIZE;
      shared_B[thread_row][c] = Bsub[thread_row * B.stride + c];
    }

    __syncthreads();

    // Accumulate partial products across shared memory
    #pragma unroll
    for (int e = 0; e < BLOCK_SIZE; ++e) {
      float b_reg[FOOTPRINT_SIZE / BLOCK_SIZE];
      #pragma unroll
      for (int j = 0; j < ratio; ++j) {
        b_reg[j] = shared_B[e][thread_col + j * BLOCK_SIZE];
      }

      #pragma unroll
      for (int i = 0; i < ratio; ++i) {
        float a_elem = shared_A[thread_row + i * BLOCK_SIZE][e];
        #pragma unroll
        for (int j = 0; j < ratio; ++j) {
          c_val[i][j] += a_elem * b_reg[j];
        }
      }
    }

    __syncthreads();
  }

  // Write computed sub-tile elements back to global memory
  #pragma unroll
  for (int i = 0; i < ratio; ++i) {
    int r = thread_row + i * BLOCK_SIZE;
    #pragma unroll
    for (int j = 0; j < ratio; ++j) {
      int c = thread_col + j * BLOCK_SIZE;
      Csub[r * C.stride + c] = c_val[i][j];
    }
  }
}