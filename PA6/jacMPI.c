#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>
#include "timer.h"

void parseArgs(int argc, char **argv, int id, int *n, int *m, int *k, int *v, int *vp);

/**
 * jacMPI.c — Distributed-memory 1D Jacobi iterative smoother using MPI.
 *
 * Local buffer layout on each rank (total_len = local_n + 2 * k):
 *   [ 0 ... k-1 ]             -> Left ghost zone  (k values from rank id - 1)
 *   [ k ... k+local_n-1 ]     -> Owned slice      (local_n = n / p elements)
 *   [ k+local_n ... end ]     -> Right ghost zone (k values from rank id + 1)
 *
 * Arguments:
 *   argv[1] (n)  : Global array size (assumed divisible by p)
 *   argv[2] (m)  : Total number of smoothing iterations
 *   argv[3] (k)  : Halo overlap width (exchanges k elements every k iterations; 1 <= k < n/p)
 *   argv[4] (vp) : Optional rank ID to print verbose debug output
 */
int main(int argc, char **argv) {
   int     id, p;                 // Current rank ID and total number of MPI processes
   int     n, m, k;               // Global size, total iterations, halo width
   int     v  = 0;                // Verbose flag (1 if argv[4] is provided)
   int     vp = -1;               // Target rank ID for verbose debug printing
   double  *prev, *cur, *temp;    // Ping-pong buffers for t and t+1
   double  time = 0.0;            // Elapsed wall-clock time recorded by rank 0
   int     i, t, step;

   /* --- 1. Initialize MPI and parse CLI arguments --- */
   MPI_Init(&argc, &argv);
   MPI_Comm_rank(MPI_COMM_WORLD, &id);
   MPI_Comm_size(MPI_COMM_WORLD, &p);

   parseArgs(argc, argv, id, &n, &m, &k, &v, &vp);

   int local_n = n / p;           // Number of owned elements per rank
   int offset  = id * local_n;    // Starting global index for this rank's owned slice

   if ( k < 1 || k >= local_n ) {
      if (id == 0) {
         printf("[ERROR] : Require 1 <= K < N/P (got K=%d, N/P=%d)\n", k, local_n);
      }
      MPI_Finalize();
      exit(1);
   }

   /* --- 2. Allocate and initialize local owned + ghost buffers --- */
   int total_len = local_n + 2 * k;
   prev = (double *) malloc(sizeof(double) * total_len);
   cur  = (double *) malloc(sizeof(double) * total_len);
   if ( prev == NULL || cur == NULL ) {
      printf("[ERROR] : Rank %d failed to allocate memory.\n", id);
      MPI_Abort(MPI_COMM_WORLD, 1);
   }

   // Zero-initialize all slots (including left and right ghost zones)
   for ( i = 0; i < total_len; i++ ) {
      prev[i] = 0.0;
      cur[i]  = 0.0;
   }

   // Populate owned region [k .. k + local_n - 1] with global indices
   for ( i = 0; i < local_n; i++ ) {
      prev[k + i] = (double) (offset + i);
   }

   // Pin global Dirichlet boundary values in both buffers so pointer swaps preserve them
   if ( id == 0 ) {
      prev[k] = 0.0;
      cur[k]  = 0.0;
   }
   if ( id == p - 1 ) {
      prev[k + local_n - 1] = (double) (n - 1);
      cur[k + local_n - 1]  = (double) (n - 1);
   }

   // Neighbor rank IDs (MPI_PROC_NULL turns out-of-bounds exchanges into safe no-ops)
   int left  = (id == 0)     ? MPI_PROC_NULL : id - 1;
   int right = (id == p - 1) ? MPI_PROC_NULL : id + 1;

   /* --- 3. Synchronize ranks and start wall-clock timer on rank 0 --- */
   MPI_Barrier(MPI_COMM_WORLD);
   if (id == 0) {
      initialize_timer();
      start_timer();
   }

   /* --- 4. Main computation loop (advances by up to k iterations per halo exchange) --- */
   t = 0; // Completed global smoothing iterations
   while ( t < m ) {
      // Handle final partial block cleanly if m is not divisible by k
      int steps = (m - t < k) ? (m - t) : k;

      // Exchange 1: Send leftmost k owned values left; receive right ghost zone from right neighbor
      MPI_Sendrecv(&prev[k],           k, MPI_DOUBLE, left,  0,
                   &prev[k + local_n], k, MPI_DOUBLE, right, 0,
                   MPI_COMM_WORLD, MPI_STATUS_IGNORE);

      // Exchange 2: Send rightmost k owned values right; receive left ghost zone from left neighbor
      MPI_Sendrecv(&prev[k + local_n - k], k, MPI_DOUBLE, right, 1,
                   &prev[0],               k, MPI_DOUBLE, left,  1,
                   MPI_COMM_WORLD, MPI_STATUS_IGNORE);

      // Advance `steps` iterations locally; valid halo reach shrinks by 1 cell per sub-step
      for ( step = 0; step < steps; step++ ) {
         int reach = steps - 1 - step;
         int start = k - reach;
         int end   = k + local_n - 1 + reach;

         // Clamp loop bounds so global endpoints (0 and n-1) remain fixed
         if ( id == 0     && start < k + 1 )           start = k + 1;
         if ( id == p - 1 && end   > k + local_n - 2 ) end   = k + local_n - 2;

         for ( i = start; i <= end; i++ ) {
            cur[i] = (prev[i-1] + prev[i] + prev[i+1]) / 3.0;
         }

         // Swap ping-pong buffers for the next sub-step
         temp = prev;
         prev = cur;
         cur  = temp;
      }

      t += steps;
   }

   /* --- 5. Wait for all ranks to finish and stop timer on rank 0 --- */
   MPI_Barrier(MPI_COMM_WORLD);
   if (id == 0) {
      stop_timer();
      time = elapsed_time();
   }

   /* --- 6. Optional per-rank debug output and final gather to rank 0 --- */
   if ( v && vp == id ) {
      for ( i = k; i < k + local_n; i++ ) {
         printf("%f ", prev[i]);
      }
      printf("\n");
   }

   double *global_res = NULL;
   if (id == 0) {
      global_res = (double *) malloc(sizeof(double) * n);
   }

   // Collect each rank's owned slice [k .. k + local_n - 1] into global_res on rank 0
   MPI_Gather(&prev[k], local_n, MPI_DOUBLE,
              global_res, local_n, MPI_DOUBLE,
              0, MPI_COMM_WORLD);

   if (id == 0) {
      printf("first, mid, last: %f %f %f\n",
             global_res[0], global_res[n/2 - 1], global_res[n - 1]);
      printf("Data size : %d  , #iterations : %d , time : %lf sec\n", n, t, time);
      free(global_res);
   }

   free(prev);
   free(cur);
   MPI_Finalize();
   return 0;
}

/**
 * Parses CLI arguments and exits cleanly across all MPI ranks if required args are missing.
 */
void parseArgs(int argc, char **argv, int id, int *n, int *m, int *k, int *v, int *vp) {
   if ( argc < 4 ) {
      if (id == 0) {
         printf("Usage : %s [N] [M] [K] [VP]\n", argv[0]);
      }
      MPI_Finalize();
      exit(1);
   }

   *n = atoi(argv[1]);
   *m = atoi(argv[2]);
   *k = atoi(argv[3]);

   if ( argc > 4 ) {
      *v  = 1;
      *vp = atoi(argv[4]);
   }
}