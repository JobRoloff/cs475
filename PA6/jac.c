/*
 * jacobi.c
 * 
 * TL;DR: a kernel that smooths array values by computing the average value of an array element and its neighbors
 * 
 * this program takes a size of data along with number of iterations
 * The program inits 2 arrays: prev and curr.
 * Both are as big as the input size
 * Prev's element values are equal to their index
 * Curr's first and last values are equal to their index
 * a timer is started
 * a computation is done:
   * while loop until the temporary counter is no longer less than the user specified number of iterations
   * each iteration, do a for loop for the length of the user specified data input.
      * in the for loop body, traverse the curr array and assign its elements to that of the average of the 3 values in the prev array: left of the index, the index, right of the index.
   * each iteration after the for loop, update array pointers to swap and then increment the while loop's counter
 * The program print the elapsed time
 * 
 */

#include <stdio.h>
#include <stdlib.h>
#include "timer.h"

int main(int argc, char **argv) {

   // input: problem size
   int     n;
   // a counter for later usage
   int     t;
   // input: number of iterations
   int     m = 2000;
   double  *prev, *cur;

   // Timer
   double  time;

   // temporary variables
   int i,j;
   // input: optional - for debugging
   int v = 0; //verbose
   double  *temp;

   // Check commandline args.
   if ( argc > 1 ) {
      n = atoi(argv[1]);
   } else {
      printf("Usage : %s [N]\n", argv[0]);
      exit(1);
   }
   if ( argc > 2 ) {
      m = atoi(argv[2]);
   }
   if ( argc > 3 ) {
      v = 1;
   }

   // Memory allocation for data array.
   prev  = (double *) malloc( sizeof(double) * n);
   cur   = (double *) malloc( sizeof(double) * n);
   if ( prev == NULL || cur == NULL ) {
      printf("[ERROR] : Fail to allocate memory.\n");
      exit(1);
   }

   // Initialization
   for ( i=0 ; i < n ; i++ ) {
         prev[i] = i;
      }

   cur[0]  = 0;
   cur[n-1]  = n-1;

   initialize_timer();
   start_timer();

   // Computation
   t = 0;

   while ( t < m) {

      for ( i=1 ; i < n-1 ; i++ ) {
            cur[i] = (prev[i-1]+prev[i]+prev[i+1])/3;
       }
      temp = prev;
      prev = cur;
      cur  = temp;
      t++;
   }

   stop_timer();
   time = elapsed_time();

   if(v){
     for(i=0;i<n;i++) printf("%f ",prev[i]);
     printf("\n");
   }
   else
     printf("first, mid, last: %f %f %f\n",prev[0], prev[n/2-1], prev[n-1]);
     
   printf("Data size : %d  , #iterations : %d , time : %lf sec\n", n, t, time);
}



