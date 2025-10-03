
/*
 * shm_bank.c
 * Lab 3 (Part 2): Shared Memory with Tanenbaum's strict alternation.
 *
 * Two shared integers:
 *   - BankAccount (balance), initialized to 0
 *   - Turn (0 = Dad's turn, 1 = Student's turn), initialized to 0
 *
 * Parent ("Dear Old Dad") deposits; Child ("Poor Student") withdraws.
 * Each loops 25 times, sleeping 0-5 seconds between iterations.
 *
 * Build:
 *   gcc -Wall -Wextra -O2 -o shm_bank shm_bank.c
 *
 * Run:
 *   ./shm_bank
 *
 * Notes:
 * - Uses System V shared memory (IPC_PRIVATE) so the child inherits
 *   the attached segment; no extra shmget/shmat in the child is needed.
 * - At the end, parent detaches and removes the segment.
 */

#define _XOPEN_SOURCE 700
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <time.h>
#include <errno.h>
#include <sched.h>

typedef struct {
    int BankAccount;
    int Turn; // 0 = Dad, 1 = Student
} Shared;

static void die(const char *msg) {
    perror(msg);
    exit(EXIT_FAILURE);
}

static int rnd(int lo, int hi_inclusive) {
    return lo + rand() % (hi_inclusive - lo + 1);
}

int main(void) {
    srand((unsigned)time(NULL) ^ (unsigned)getpid());

    int shmid = shmget(IPC_PRIVATE, sizeof(Shared), IPC_CREAT | 0600);
    if (shmid < 0) die("shmget");

    Shared *shm = (Shared*) shmat(shmid, NULL, 0);
    if (shm == (void*)-1) die("shmat");

    // Initialize shared vars
    shm->BankAccount = 0;
    shm->Turn = 0; // Dad starts

    pid_t pid = fork();
    if (pid < 0) die("fork");

    if (pid == 0) {
        // ---- Child: Poor Student (withdraws) ----
        for (int i = 0; i < 25; i++) {
            sleep(rnd(0,5));

            // copy shared to local
            int account = shm->BankAccount;

            // spin until it's student's turn
            while (shm->Turn != 1) {
                sched_yield();
            }

            int need = rnd(0, 50); // 0..50
            if (need > 0) {
                printf("Poor Student needs $%d\n", need);
            }

            if (need <= account) {
                account -= need;
                printf("Poor Student: Withdraws $%d / Balance = $%d\n", need, account);
            } else {
                printf("Poor Student: Not Enough Cash ($%d)\n", account);
            }

            // write back to shared and give turn to Dad
            shm->BankAccount = account;
            shm->Turn = 0;
            fflush(stdout);
        }
        // detach (no remove; parent will clean up)
        if (shmdt(shm) == -1) die("child shmdt");
        _exit(0);
    }

    // ---- Parent: Dear Old Dad (deposits) ----
    for (int i = 0; i < 25; i++) {
        sleep(rnd(0,5));

        int account = shm->BankAccount;

        // spin until it's dad's turn
        while (shm->Turn != 0) {
            sched_yield();
        }

        if (account <= 100) {
            // Try to deposit
            int give = rnd(0, 100); // 0..100
            if (give % 2 == 0) {
                account += give;
                printf("Dear old Dad: Deposits $%d / Balance = $%d\n", give, account);
            } else {
                printf("Dear old Dad: Doesn't have any money to give\n");
            }
        } else {
            printf("Dear old Dad: Thinks Student has enough Cash ($%d)\n", account);
        }

        shm->BankAccount = account;
        shm->Turn = 1; // give turn to student
        fflush(stdout);
    }

    int status = 0;
    waitpid(pid, &status, 0);

    // Cleanup shared memory
    if (shmdt(shm) == -1) die("parent shmdt");
    if (shmctl(shmid, IPC_RMID, NULL) == -1) die("shmctl IPC_RMID");

    return 0;
}
