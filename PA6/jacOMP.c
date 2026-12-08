#include <stdio.h>
#include <stdlib.h>
#include <omp.h>
#include "timer.h"

void parseArgs(int argc, char **argv, int *n, int *m, int *v);

/**
 * A variant of "jac.c" that uses multiple threads via OpenMP to compute
 * the smoothed array across iterations.
 */
int main(int argc, char **argv) {
   int     n;
   int     t;
   int     m = 2000;
   double  *prev, *cur;
   double  time;
   int     i;
   int     v = 0;
   double  *temp;

   parseArgs(argc, argv, &n, &m, &v);

   prev = (double *) malloc(sizeof(double) * n);
   cur  = (double *) malloc(sizeof(double) * n);
   if ( prev == NULL || cur == NULL ) {
      printf("[ERROR] : Fail to allocate memory.\n");
      exit(1);
   }

   // Initialize prev with index values and pin boundary values in cur
   for ( i = 0; i < n; i++ ) {
      prev[i] = (double) i;
   }
   cur[0]   = 0.0;
   cur[n-1] = (double) (n - 1);

   initialize_timer();
   start_timer();

   t = 0;

   // Create the OpenMP thread team once outside the time-step loop; keep i private
   #pragma omp parallel private(i) shared(prev, cur, temp, t, m, n)
   {
      while ( t < m ) {
         // Static schedule fits uniform per-element stencil work and cache locality
         #pragma omp for schedule(static)
         for ( i = 1; i < n - 1; i++ ) {
            cur[i] = (prev[i-1] + prev[i] + prev[i+1]) / 3.0;
         }

         // Serialize the pointer update. We want each thread to update its associated element in the cur array prior to swaping pointers.
         #pragma omp single
         {
            temp = prev;
            prev = cur;
            cur  = temp;
            t++;
         }
      }
   }

   stop_timer();
   time = elapsed_time();

   if (v) {
      for (i = 0; i < n; i++) printf("%f ", prev[i]);
      printf("\n");
   } else {
      printf("first, mid, last: %f %f %f\n", prev[0], prev[n/2-1], prev[n-1]);
   }

   printf("Data size : %d  , #iterations : %d , time : %lf sec\n", n, t, time);

   free(prev);
   free(cur);
   return 0;
}

void parseArgs(int argc, char **argv, int *n, int *m, int *v) {
   if ( argc > 1 ) {
      *n = atoi(argv[1]);
   } else {
      printf("Usage : %s [N] [M] [V]\n", argv[0]);
      exit(1);
   }
   if ( argc > 2 ) {
      *m = atoi(argv[2]);
   }
   if ( argc > 3 ) {
      *v = 1;
   }
}