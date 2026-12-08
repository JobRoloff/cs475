CC       = gcc
MPICC    = /usr/lib64/openmpi/bin/mpicc
CFLAGS   = -O3
OMPFLAGS = -fopenmp
MATHFLAG = -lm

OBJS    = timer.o
H_FILE  = timer.h
TARGETS = jac jacOMP jacMPI

all: $(TARGETS)

timer.o: timer.c $(H_FILE)
	$(CC) $(CFLAGS) -c timer.c -o $@

jac: jac.c $(OBJS) $(H_FILE)
	$(CC) $(CFLAGS) -o $@ jac.c $(OBJS) $(MATHFLAG)

jacOMP: jacOMP.c $(OBJS) $(H_FILE)
	$(CC) $(CFLAGS) $(OMPFLAGS) -o $@ jacOMP.c $(OBJS) $(MATHFLAG)

jacMPI: jacMPI.c $(OBJS) $(H_FILE)
	$(MPICC) $(CFLAGS) -o $@ jacMPI.c $(OBJS) $(MATHFLAG)

clean:
	rm -f $(TARGETS) $(OBJS) PA6.tar

tar:
	tar cvf PA6.tar Makefile jacOMP.c jacMPI.c report.pdf