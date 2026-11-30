__global__ void reduce(const float* __restrict__ A, float* __restrict__ reductions, int C) {
    // 1. Allocate shared memory for 128 threads in this block
    __shared__ float sdata[128];

    int tid = threadIdx.x;
    int blockid = blockIdx.x;
    int B = blockDim.x;

    // Derive total elements covered by the grid (or use 1280000000ULL)
    size_t n = static_cast<size_t>(gridDim.x) * static_cast<size_t>(B) * static_cast<size_t>(C);
    size_t block_stride = static_cast<size_t>(B) * static_cast<size_t>(C);
    size_t start_of_the_block = static_cast<size_t>(blockid) * block_stride;

    float local_max = -INFINITY;

    // Coalesced loop within the block's slice
    for (size_t offset = tid; offset < block_stride; offset += B) {
        size_t idx = start_of_the_block + offset;
        if (idx < n) {
            local_max = fmaxf(local_max, A[idx]);
        }
    }

    // 2. Move private register value into block-wide shared memory
    sdata[tid] = local_max;
    __syncthreads();

    // 3. Tree reduction: 128 -> 64 -> 32 -> 16 -> 8 -> 4 -> 2 -> 1
    for (int stride = B / 2; stride > 0; stride >>= 1) {
        if (tid < stride) {
            sdata[tid] = fmaxf(sdata[tid], sdata[tid + stride]);
        }
        __syncthreads();
    }

    // 4. Only thread 0 writes the single block result to global memory
    if (tid == 0) {
        reductions[blockid] = sdata[0];
    }
}