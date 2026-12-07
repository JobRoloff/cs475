// A file that does the following:
// 1. Use mpi to spawn p number of processes
// 2. Divide the input array of size n amungst the p number of processes
// 3. // Look into the concept of ghost buffers in Quinn 13.3.5 and the chapter slides to get data from adjacent processes / blocks in the input array 
// Use "MPI_Gather" or "MPI_Gatherv" function calls to send the results of a process's computations back to the original process
// analyze the performance of this file on department fish machines