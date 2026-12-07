#include <stdio.h>
#include "mpi.h"
#include <stdlib.h>

/* cycle
   In this program a message is sent around a circle of processes 0 - (p-1),
   where p-1 sends to 0.
*/

int main(int argc, char **argv) {
    int my_id, next_id; /* process id-s */
    int p;              /* number of processes */
    char* message;      /* storage for the message */
    int i, k, max_msgs, msg_size, v;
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

    message = (char*)malloc(msg_size);
    if (argc > 3) v = 1; else v = 0; /* are we in verbose mode */

    /* don't start timer until everybody is ok */
    MPI_Barrier(MPI_COMM_WORLD);

    if (my_id == 0) {
        next_id = 1;
        for (i = 0; i < max_msgs; i++) {
            if (msg_size > 0) message[0] = (char)(i % 100);
            MPI_Send(message, msg_size, MPI_CHAR, next_id, 0, MPI_COMM_WORLD);
            MPI_Recv(message, msg_size, MPI_CHAR, p - 1, 0, MPI_COMM_WORLD, &status);
            if (v) {
                printf("Process %d got msg %d: %d\n", my_id, i, (msg_size > 0) ? message[0] : 0);
                fflush(stdout);
            }
        }

        MPI_Barrier(MPI_COMM_WORLD);
        printf("Number, size of messages: %3d , %3d \n", max_msgs, msg_size);
        fflush(stdout);
    } else {
        int prev_id = my_id - 1;
        next_id = (my_id + 1) % p;
        for (i = 0; i < max_msgs; i++) {
            MPI_Recv(message, msg_size, MPI_CHAR, prev_id, 0, MPI_COMM_WORLD, &status);
            if (v) {
                printf("Process %d got msg %d: %d\n", my_id, i, (msg_size > 0) ? message[0] : 0);
                fflush(stdout);
            }
            MPI_Send(message, msg_size, MPI_CHAR, next_id, 0, MPI_COMM_WORLD);
        }

        MPI_Barrier(MPI_COMM_WORLD);
    }

    free(message);

EXIT:
    MPI_Finalize();
    return 0;
}