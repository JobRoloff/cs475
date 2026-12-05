
lab goal: Learn how to think about the factors that govern the performance of CUDA programs

## Getting Started

1. Load Cuda 12.8 engironment modules onto the machine. Without this step, youll get an error from the Makefile because the Makefile depends on the Cuda modules...

```bash
# This updates this machine's PATH variables
module load cuda/12.8
```

2. Compile the code

```bash
make
```

3. Run the provided code

```bash
blowfish:~/cs475/PA5$ ./vecMax00 320 128 1280000000
Result: 1280000000.000000
Time to copy input: 1.031336
Compute time: 0.052705
Time to  copy output and generate final answer: 0.000375
```

```bash
blowfish:~/cs475/PA5$ ./matmult00 200
Data dimensions: 3200x3200 
Grid Dimensions: 200x200 
Block Dimensions: 16x16 
Footprint Dimensions: 16x16 
Time: 0.030307 (sec), nFlops: 65536000000, GFlopsS: 2162.417846
```

4. Write vecMax01 memory coalescence ()

```bash
blowfish:~/cs475/PA5$ ./vecMax01 320 128 1280000000
Result: 1280000000.000000
Time to copy input: 0.380612
Compute time: 0.015408
Time to  copy output and generate final answer: 0.000155

blowfish:~/cs475/PA5$ ./vecMax00 320 128 1280000000
Result: 1280000000.000000
Time to copy input: 0.395692
Compute time: 0.052471
Time to  copy output and generate final answer: 0.000182
```

vecMaxKernel01 is  29.36% faster than vecMaxKernel00.

( Compute Time vecMaxKernel01 / Compute Time vecMaxKernel00 ) 100 = percent improvement
( .015408 / .052471 ) * 100 = 29.36479198

This was accomplished through modifying vecMaxKernel00 to 

<!-- but can we go faster? -->

```bash
blowfish:~/cs475/PA5$ ./vecMax02 320 128 1280000000
Result: 1280000000.000000
 Time to copy input: 0.384309
 Compute time: 0.015678
 Time to  copy output and generate final answer: 0.000154
```


Matrix multiply

```bash
blowfish:~/cs475/PA5$ ./matmult01 200
Data dimensions: 6400x6400 
Grid Dimensions: 200x200 
Block Dimensions: 16x16 
Footprint Dimensions: 32x32 
Time: 0.114876 (sec), nFlops: 524288000000, GFlopsS: 4563.945946

blowfish:~/cs475/PA5$ ./matmult00 200
Data dimensions: 3200x3200 
Grid Dimensions: 200x200 
Block Dimensions: 16x16 
Footprint Dimensions: 16x16 
Time: 0.030325 (sec), nFlops: 65536000000, GFlopsS: 2161.125754
```

the custom kernel does more than 2x the number of floating point operations per second compared to the provided kernel by 