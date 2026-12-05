###
### CS475 Spring 2024
### Makefile for CUDA PA5 matmult
### By Wim Bohm, and Waruna Ranasinghe
###

OPTIONS    :=  -O3 --ptxas-options -v --gpu-architecture=sm_89
MM01_FLAGS :=  $(OPTIONS) -DFOOTPRINT_SIZE=32
EXECS      :=  matmult00 matmult01 vecMax00 vecMax01 vecMax02
all:$(EXECS)

clean:
	rm -f $(EXECS) *.o

timer.o : timer.cu timer.h
	nvcc $< -c -o $@ $(OPTIONS)

matmultKernel00.o : matmultKernel00.cu matmultKernel.h 
	nvcc $< -c -o $@ $(OPTIONS)

matmult00 : matmult.cu  matmultKernel.h matmultKernel00.o timer.o
	nvcc $< matmultKernel00.o -o $@ $(LIB) timer.o $(OPTIONS)

matmultKernel01.o : matmultKernel01.cu matmultKernel.h 
	nvcc $< -c -o $@ $(MM01_FLAGS)

matmult01 : matmult.cu  matmultKernel.h matmultKernel01.o timer.o
	nvcc $< matmultKernel01.o -o $@ $(LIB) timer.o $(MM01_FLAGS)

vecMaxKernel00.o : vecMaxKernel00.cu vecMaxKernel.h
	nvcc $< -c -o $@ $(OPTIONS)

vecMaxKernel01.o : vecMaxKernel01.cu vecMaxKernel.h 
	nvcc $< -c -o $@ $(OPTIONS)

vecMaxKernel02.o : vecMaxKernel02.cu vecMaxKernel.h 
	nvcc $< -c -o $@ $(OPTIONS)

vecMax00 : vecMax.cu  vecMaxKernel.h vecMaxKernel00.o timer.o
	nvcc $< vecMaxKernel00.o -o $@ $(LIB) timer.o $(OPTIONS)

vecMax01 : vecMax.cu  vecMaxKernel.h vecMaxKernel01.o timer.o
	nvcc $< vecMaxKernel01.o -o $@ $(LIB) timer.o $(OPTIONS)

vecMax02 : vecMax.cu  vecMaxKernel.h vecMaxKernel02.o timer.o
	nvcc $< vecMaxKernel02.o -o $@ $(LIB) timer.o $(OPTIONS)

tar: matmultKernel00.cu matmultKernel01.cu matmultKernel.h matmult.cu Makefile vecMax.cu vecMaxKernel00.cu vecMaxKernel01.cu vecMaxKernel.h report.pdf
	tar cf PA5.tar  matmultKernel00.cu matmultKernel01.cu matmultKernel.h matmult.cu Makefile vecMax.cu vecMaxKernel00.cu vecMaxKernel01.cu vecMaxKernel.h report.pdf