#include <stdio.h>
#include "mpi.h"
#include <stdlib.h>
#include <math.h>

/* exchange
   In this program
      process 0 exchanges data with process 1:
        it sends n messages to process 1 and receives n messages from process 1, 
      process p-1 exchanges data with process p-2:
        it sends n messages to process p-2 and receives n messages from process p-2, 
      all other processes i exchange data both with their predecessor and their successor
        i sends n messages to process i+1 and receives n messages from process i+1,
        i sends n messages to process i-1 and receives n messages from process i-1,  
   Think about the send / receive order

*/
int main(int argc, char **argv) {
    int my_id;          /* process id */
    int p;              /* number of processes */
    char *message;      /* storage for the message */
    int i, max_msgs, msg_size, v;
    MPI_Status status;  /* return status for receive */

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &my_id);
    MPI_Comm_size(MPI_COMM_WORLD, &p);

    if (argc < 3) {
        fprintf(stderr, "need msg count and msg size as params\n");
        goto EXIT;
    }

    if ((sscanf(argv[1], "%d", &max_msgs) < 1) ||
        (sscanf(argv[2], "%d", &msg_size) < 1)) {
        fprintf(stderr, "need msg count and msg size as params\n");
        goto EXIT;
    }

    if (p < 2) {
        if (my_id == 0) fprintf(stderr, "need at least 2 processes\n");
        goto EXIT;
    }

    message = (char *)malloc(msg_size > 0 ? msg_size : 1);
    if (argc > 3) v = 1; else v = 0; /* verbose mode */

    /* don't start timer until everybody is ok */
    MPI_Barrier(MPI_COMM_WORLD);

    if (my_id == 0) {
        /* Left endpoint (even): exchange with right neighbor (1) */
        for (i = 0; i < max_msgs; i++) {
            if (msg_size > 0) message[0] = (char)my_id;
            MPI_Ssend(message, msg_size, MPI_CHAR, 1, 0, MPI_COMM_WORLD);

            MPI_Recv(message, msg_size, MPI_CHAR, 1, 0, MPI_COMM_WORLD, &status);
            if (msg_size > 0 && (unsigned char)message[0] != (unsigned char)1) {
                fprintf(stderr, "Process %d expected 1, received %d\n", my_id, (unsigned char)message[0]);
            }
            if (v) {
                printf("Process %d got msg %d from %d\n", my_id, i, (msg_size > 0) ? (unsigned char)message[0] : 1);
                fflush(stdout);
            }
        }

        MPI_Barrier(MPI_COMM_WORLD);
        printf("Number, size of messages: %3d , %3d \n", max_msgs, msg_size);
        fflush(stdout);

    } else if (my_id == p - 1) {
        /* Right endpoint: exchange with left neighbor (p - 2) */
        int left = p - 2;
        for (i = 0; i < max_msgs; i++) {
            if (my_id % 2 == 1) {
                /* Odd rank: Recv first, then Send */
                MPI_Recv(message, msg_size, MPI_CHAR, left, 0, MPI_COMM_WORLD, &status);
                if (msg_size > 0 && (unsigned char)message[0] != (unsigned char)left) {
                    fprintf(stderr, "Process %d expected %d, received %d\n", my_id, left, (unsigned char)message[0]);
                }
                if (v) {
                    printf("Process %d got msg %d from %d\n", my_id, i, (msg_size > 0) ? (unsigned char)message[0] : left);
                    fflush(stdout);
                }

                if (msg_size > 0) message[0] = (char)my_id;
                MPI_Ssend(message, msg_size, MPI_CHAR, left, 0, MPI_COMM_WORLD);
            } else {
                /* Even rank (when p is odd): Send first, then Recv */
                if (msg_size > 0) message[0] = (char)my_id;
                MPI_Ssend(message, msg_size, MPI_CHAR, left, 0, MPI_COMM_WORLD);

                MPI_Recv(message, msg_size, MPI_CHAR, left, 0, MPI_COMM_WORLD, &status);
                if (msg_size > 0 && (unsigned char)message[0] != (unsigned char)left) {
                    fprintf(stderr, "Process %d expected %d, received %d\n", my_id, left, (unsigned char)message[0]);
                }
                if (v) {
                    printf("Process %d got msg %d from %d\n", my_id, i, (msg_size > 0) ? (unsigned char)message[0] : left);
                    fflush(stdout);
                }
            }
        }

        MPI_Barrier(MPI_COMM_WORLD);

    } else {
        /* Interior processes: exchange with both left (my_id - 1) and right (my_id + 1) */
        int left = my_id - 1;
        int right = my_id + 1;
        for (i = 0; i < max_msgs; i++) {
            if (my_id % 2 == 0) {
                /* Even interior: exchange with right first, then left */
                if (msg_size > 0) message[0] = (char)my_id;
                MPI_Ssend(message, msg_size, MPI_CHAR, right, 0, MPI_COMM_WORLD);

                MPI_Recv(message, msg_size, MPI_CHAR, right, 0, MPI_COMM_WORLD, &status);
                if (msg_size > 0 && (unsigned char)message[0] != (unsigned char)right) {
                    fprintf(stderr, "Process %d expected %d, received %d\n", my_id, right, (unsigned char)message[0]);
                }
                if (v) {
                    printf("Process %d got msg %d from %d\n", my_id, i, (msg_size > 0) ? (unsigned char)message[0] : right);
                    fflush(stdout);
                }

                if (msg_size > 0) message[0] = (char)my_id;
                MPI_Ssend(message, msg_size, MPI_CHAR, left, 0, MPI_COMM_WORLD);

                MPI_Recv(message, msg_size, MPI_CHAR, left, 0, MPI_COMM_WORLD, &status);
                if (msg_size > 0 && (unsigned char)message[0] != (unsigned char)left) {
                    fprintf(stderr, "Process %d expected %d, received %d\n", my_id, left, (unsigned char)message[0]);
                }
                if (v) {
                    printf("Process %d got msg %d from %d\n", my_id, i, (msg_size > 0) ? (unsigned char)message[0] : left);
                    fflush(stdout);
                }
            } else {
                /* Odd interior: exchange with left first, then right */
                MPI_Recv(message, msg_size, MPI_CHAR, left, 0, MPI_COMM_WORLD, &status);
                if (msg_size > 0 && (unsigned char)message[0] != (unsigned char)left) {
                    fprintf(stderr, "Process %d expected %d, received %d\n", my_id, left, (unsigned char)message[0]);
                }
                if (v) {
                    printf("Process %d got msg %d from %d\n", my_id, i, (msg_size > 0) ? (unsigned char)message[0] : left);
                    fflush(stdout);
                }

                if (msg_size > 0) message[0] = (char)my_id;
                MPI_Ssend(message, msg_size, MPI_CHAR, left, 0, MPI_COMM_WORLD);

                MPI_Recv(message, msg_size, MPI_CHAR, right, 0, MPI_COMM_WORLD, &status);
                if (msg_size > 0 && (unsigned char)message[0] != (unsigned char)right) {
                    fprintf(stderr, "Process %d expected %d, received %d\n", my_id, right, (unsigned char)message[0]);
                }
                if (v) {
                    printf("Process %d got msg %d from %d\n", my_id, i, (msg_size > 0) ? (unsigned char)message[0] : right);
                    fflush(stdout);
                }

                if (msg_size > 0) message[0] = (char)my_id;
                MPI_Ssend(message, msg_size, MPI_CHAR, right, 0, MPI_COMM_WORLD);
            }
        }

        MPI_Barrier(MPI_COMM_WORLD);
    }

    free(message);

EXIT:
    MPI_Finalize();
    return 0;
}