In this course we've written programs using OpenMP, MPI, Cuda.

In this assignment we combine these aspects of parallel programming by having multiple processes run parallel code.

To minimize assignment scope, we'll run a simple program on multiple processes or multiple threads.

Hostfiles will be used to abstract commands for running processess across host machines.

## Getting Started

```bash
# ensure the terminal session is ready to compile mpi using the make command
export PATH=/usr/lib64/openmpi/bin:$PATH
export HWLOC_HIDE_ERRORS=1

which mpicc mpirun

make

# run provided code as an experiment
anchovy:~/cs475/PA6$ ./jac 120000 12000

for p in 1 2 3 4 5 6; do
   echo "=== Cores/Threads: $p ==="
   OMP_NUM_THREADS=$p ./jacOMP 120000 12000
   mpirun --prefix /usr/lib64/openmpi -np $p ./jacMPI 120000 12000 1
done
first, mid, last: 0.000000 59999.000000 119999.000000
Data size : 120000  , #iterations : 12000 , time : 1.090909 sec
=== Cores/Threads: 1 ===
first, mid, last: 0.000000 59999.000000 119999.000000
Data size : 120000  , #iterations : 12000 , time : 0.987546 sec
first, mid, last: 0.000000 59999.000000 119999.000000
Data size : 120000  , #iterations : 12000 , time : 0.965743 sec
=== Cores/Threads: 2 ===
first, mid, last: 0.000000 59999.000000 119999.000000
Data size : 120000  , #iterations : 12000 , time : 0.506366 sec
first, mid, last: 0.000000 59999.000000 119999.000000
Data size : 120000  , #iterations : 12000 , time : 0.487672 sec
=== Cores/Threads: 3 ===
first, mid, last: 0.000000 59999.000000 119999.000000
Data size : 120000  , #iterations : 12000 , time : 0.341672 sec
first, mid, last: 0.000000 59999.000000 119999.000000
Data size : 120000  , #iterations : 12000 , time : 0.327605 sec
=== Cores/Threads: 4 ===
first, mid, last: 0.000000 59999.000000 119999.000000
Data size : 120000  , #iterations : 12000 , time : 0.266990 sec
first, mid, last: 0.000000 59999.000000 119999.000000
Data size : 120000  , #iterations : 12000 , time : 0.247800 sec
=== Cores/Threads: 5 ===
first, mid, last: 0.000000 59999.000000 119999.000000
Data size : 120000  , #iterations : 12000 , time : 0.286760 sec
first, mid, last: 0.000000 59999.000000 119999.000000
Data size : 120000  , #iterations : 12000 , time : 0.236527 sec
=== Cores/Threads: 6 ===
first, mid, last: 0.000000 59999.000000 119999.000000
Data size : 120000  , #iterations : 12000 , time : 0.191832 sec
first, mid, last: 0.000000 59999.000000 119999.000000
Data size : 120000  , #iterations : 12000 , time : 0.168996 sec

# run multi processor (Part B) with different buffer sizes
mpirun --prefix /usr/lib64/openmpi -np 12 --hostfile h2 --mca btl_tcp_if_include eno1 jacMPI 480000 12000 30
first, mid, last: 0.000000 239999.000000 479999.000000
Data size : 480000  , #iterations : 12000 , time : 0.393266 sec

# Run omp variant
export OMP_NUM_THREADS=6
./jacOMP 12 6

first, mid, last: 0.000000 5.000000 11.000000
Data size : 12  , #iterations : 6 , time : 0.000226 sec

# run mpi variant
mpirun -np 2 jacMPI 12 6 1

first, mid, last: 0.000000 0.000000 0.000000
Data size : 12  , #iterations : 6 , time : 0.000018 sec

mpirun -np 3 jacMPI 120 60 1

first, mid, last: 0.000000 0.000000 0.000000
Data size : 120  , #iterations : 60 , time : 0.000054 sec

```

run mpi code on a single host w/ multiple processes

```bash
for p in 1 2 3 4 5 6; do
   mpirun -np $p ./jacMPI 120000 12000 1
done
```

run mpi code on multiple hosts


```bash
# 1. Check ~cs475 or /etc/hosts for fish names
cat ~cs475/machines 2>/dev/null || ls -la ~cs475 2>/dev/null
grep -E "anchovy|tuna|wahoo|salmon|trout|pike|perch|bass|cod|shark|halibut|marlin|herring|flounder|carp|walleye" /etc/hosts

# 2. Or check the department machines list / rwho / ruptime
ruptime 2>/dev/null || who


```



## Running Processes Across Host Machines

In HPC, you need to horizontally scale.

Having a file act as a single source of truth for server names and their limits allows for manageable terminal commands - imagine needing to specify usage of 100 servers via manually typing out their names.

To use host files, first you need to be able to ssh into a lab machine without using a password.

You then need to create a file with NO extension.

Within the file you add the machine's namespace, a slots argument (this represents the number of processes the machine is allowed to run), and an empty line at the end

```bash
denver.cs.colostate.edu slots=1
augusta.cs.colostate.edu slots=1

```

Here is how all of this come together:

1. mpi reads the file and maps the servers and number of allowed processes.
2. mpi ssh into each machine and launches a background process (aka a "daemon") that runs the program(s).
3. mpi tells each daemon to fork the compiled program and run whatever args were specified in the cli. Here, mpi assigns a rank to each of the processes.
4. mpi then creates network sockets so that the process's forked code could use communication methods such as MPI_Send and MPI_Recv

lastly, the following is optional but prevents a warning from printing in the terminal

```bash
export HWLOC_HIDE_ERRORS=1
```