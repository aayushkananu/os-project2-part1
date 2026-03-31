#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <semaphore.h>
#include <time.h>
#include <sys/wait.h>
#include <signal.h>

static int   *BankAccount = NULL;
static sem_t *mutex       = NULL;

void handle_signal(int sig) {
    if (mutex != NULL) {
        sem_close(mutex);
        sem_unlink("banksemaphore");
    }
    if (BankAccount != NULL) {
        munmap(BankAccount, sizeof(int));
    }
    printf("\n[Exiting cleanly on signal %d]\n", sig);
    exit(0);
}

void dear_old_dad(int *BankAccount, sem_t *mutex) {
    srand(getpid());
    while (1) {
        sleep(rand() % 6);

        printf("Dear Old Dad: Attempting to Check Balance\n");
        int localBalance = 0;
        int randomNum = rand();

        if (randomNum % 2 == 0) {
            sem_wait(mutex);
            localBalance = *BankAccount;

            if (localBalance < 100) {
                int amount = rand() % 101;
                if (rand() % 2 == 0) {
                    localBalance += amount;
                    printf("Dear Old Dad: Deposits $%d / Balance = $%d\n", amount, localBalance);
                    *BankAccount = localBalance;
                } else {
                    printf("Dear Old Dad: Doesn't have any money to give\n");
                }
            } else {
                printf("Dear Old Dad: Thinks Student has enough Cash ($%d)\n", localBalance);
            }
            sem_post(mutex);
        } else {
            sem_wait(mutex);
            localBalance = *BankAccount;
            sem_post(mutex);
            printf("Dear Old Dad: Last Checking Balance = $%d\n", localBalance);
        }
    }
}

void lovable_mom(int *BankAccount, sem_t *mutex) {
    srand(getpid());
    while (1) {
        sleep(rand() % 11);

        printf("Loveable Mom: Attempting to Check Balance\n");
        int localBalance = 0;

        sem_wait(mutex);
        localBalance = *BankAccount;

        if (localBalance <= 100) {
            int amount = rand() % 125 + 1;
            localBalance += amount;
            printf("Lovable Mom: Deposits $%d / Balance = $%d\n", amount, localBalance);
            *BankAccount = localBalance;
        } else {
            printf("Loveable Mom: Thinks Student has enough Cash ($%d)\n", localBalance);
        }
        sem_post(mutex);
    }
}

void poor_student(int *BankAccount, sem_t *mutex, int studentNum) {
    srand(getpid());
    while (1) {
        sleep(rand() % 6);

        printf("Poor Student %d: Attempting to Check Balance\n", studentNum);
        int localBalance = 0;
        int randomNum = rand();

        if (randomNum % 2 == 0) {
            sem_wait(mutex);
            localBalance = *BankAccount;

            int need = rand() % 51;
            printf("Poor Student %d needs $%d\n", studentNum, need);

            if (need <= localBalance) {
                localBalance -= need;
                printf("Poor Student %d: Withdraws $%d / Balance = $%d\n", studentNum, need, localBalance);
                *BankAccount = localBalance;
            } else {
                printf("Poor Student %d: Not Enough Cash ($%d)\n", studentNum, localBalance);
            }
            sem_post(mutex);
        } else {
            sem_wait(mutex);
            localBalance = *BankAccount;
            sem_post(mutex);
            printf("Poor Student %d: Last Checking Balance = $%d\n", studentNum, localBalance);
        }
    }
}

int main(int argc, char *argv[]) {
    int numParents  = 1;
    int numChildren = 1;

    if (argc == 3) {
        numParents  = atoi(argv[1]);
        numChildren = atoi(argv[2]);
        if (numParents < 1 || numParents > 2 || numChildren < 1) {
            printf("Usage: %s [1|2] [numChildren]\n", argv[0]);
            exit(1);
        }
    }

    BankAccount = mmap(NULL, sizeof(int), PROT_READ | PROT_WRITE,
                       MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (BankAccount == MAP_FAILED) {
        perror("mmap failed");
        exit(1);
    }
    *BankAccount = 0;

    sem_unlink("banksemaphore");
    mutex = sem_open("banksemaphore", O_CREAT, 0644, 1);
    if (mutex == SEM_FAILED) {
        perror("sem_open failed");
        exit(1);
    }

    signal(SIGINT,  handle_signal);
    signal(SIGTERM, handle_signal);

    pid_t pid = fork();
    if (pid < 0) { perror("fork Dad failed"); exit(1); }
    if (pid == 0) { dear_old_dad(BankAccount, mutex); exit(0); }

    if (numParents == 2) {
        pid_t momPid = fork();
        if (momPid < 0) { perror("fork Mom failed"); exit(1); }
        if (momPid == 0) { lovable_mom(BankAccount, mutex); exit(0); }
    }

    for (int i = 1; i <= numChildren; i++) {
        pid_t childPid = fork();
        if (childPid < 0) { perror("fork Student failed"); exit(1); }
        if (childPid == 0) { poor_student(BankAccount, mutex, i); exit(0); }
    }

    for (int i = 0; i < numParents + numChildren; i++) {
        wait(NULL);
    }

    sem_close(mutex);
    sem_unlink("banksemaphore");
    munmap(BankAccount, sizeof(int));

    return 0;
}