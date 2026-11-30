// Given:
// - a 1D grid of 320 threadblocks
// - each threadblock holds 128 threads
// - a problem size of n = 1,280,000,000

// each thread computes the maximum of 31,250 elements. 
// The input array is of size n, whereas the result array is of size n/31,250, in this case 320*128= 40960

// in the following reduce method, we implement memory coalescing like we've done in Lab5 to improve performance through planned memory usage rather than allowing threads to randomly use memory.

// A method for retaining the max value of an array of floats using coalesced global loads
__global__ void reduce(const float* A, float* reductions, int C) {
	int tid = threadIdx.x;          // Thread index within a thread block
	int blockid = blockIdx.x;       // Block index within the grid
	int B = blockDim.x;             // Number of threads per block

	// Each block covers B * C elements of A
	int block_stride = B * C;
	int start_of_the_block = blockid * block_stride;

	float local_max = 0.0f;         // Accumulate in register instead of global memory

	// Thread tid reads element tid, tid + B, tid + 2*B, ... within the block's slice
	// so adjacent threads read adjacent addresses on every iteration.
	for (int offset = tid; offset < block_stride; offset += B) {
		
		local_max = fmaxf(local_max, A[start_of_the_block + offset]);
	}

	reductions[blockid * B + tid] = local_max;
}