#include  <stdio.h>
#include  <stdlib.h>
#include  <sys/types.h>
#include  <sys/ipc.h>
#include  <sys/shm.h>
#include <unistd.h>
#include <sys/wait.h>
#include <semaphore.h>
#include <fcntl.h>
#include <signal.h>
#include <time.h>

#define SEM_NAME "/psdd_mutex"
#define MAX_KIDS 100

static int ShmID = -1;
static int *BankAccount = NULL;
static sem_t *mutex = SEM_FAILED;
static pid_t kids[MAX_KIDS +1];
static int nkids = 0;

void DearOldDad(void);
void LovableMom(void);
void PoorStudent(void);

static void cleanup(int sig)
{
  (void)sig;
  for (int i = 0; i < nkids; i++)
      kill(kids[i], SIGTERM);

  while (wait(NULL) > 0)
        ;
  if (mutex != SEM_FAILED) {
    sem_close(mutex);
    sem_unlink(SEM_NAME);
  }
  if (BankAccount) shmdt((void  *) BankAccount);
  if (ShmID >= 0) shmctl(ShmID, IPC_RMID, NULL);
  exit(0);
}

int main(int argc, char *argv[])
{
  int numParents = 1;
  int numStudents = 1;

  if (argc == 3) {
    numParents = atoi(argv[1]);
    numStudents = atoi(argv[2]);
    if (numParents < 1) numParents = 1;
    if (numParents > 2) numParents = 2;
    if (numStudents < 1) numStudents = 1;
    if (numStudents > MAX_KIDS -1) numStudents = MAX_KIDS -1;
  } else if (argc != 1) {
    printf("Use: %s [#parents(1|2) #students]\n", argv[0]);
    exit(1);
  }
  setbuf(stdout, NULL);

  ShmID = shmget(IPC_PRIVATE, sizeof(int), IPC_CREAT | 0666);
  if (ShmID < 0) {
    printf("*** shmget error ***\n");
    exit(1);
  }
  BankAccount = (int *)shmat(ShmID, NULL, 0);
  if (BankAccount == (int *)-1) {
    printf("*** shmat error ***\n");
    exit(1);
  }
  *BankAccount = 0;

  sem_unlink(SEM_NAME);
  mutex = sem_open(SEM_NAME, O_CREAT | O_EXCL, 0644, 1);
  if (mutex == SEM_FAILED) {
    perror("sem_open");
    cleanup(0);
  }
  signal(SIGINT, cleanup);
  signal(SIGTERM, cleanup);

  for (int i = 0; i < numStudents; i++){
    pid_t pid = fork();
    if (pid < 0) {
      printf("*** fork error***\n");
      cleanup(0);
    } else if (pid == 0) {
      signal(SIGINT, SIG_DFL);
      signal(SIGTERM, SIG_DFL);
      PoorStudent();
      exit(0);
    }
    kids[nkids++] = pid;
  }
  if (numParents == 2) {
    pid_t pid = for();
    if (pid < 0) {
      printf("*** fork error ***\n");
      cleanup(0);
    } else if (pid == 0) {
      signal(SIGINT, SIG_DFL);
      signal(SIGTERM, SIG_DFL);
      LovableMom();
      exit(0);
    }
    kids[nkids++]= pid;
  }
  DearOldDad();
  return 0;
}

void DearOldDad(void)
{
  int localBalance = 0;
  srand(time(NULL) ^ (getpid() <<16));

  while (1) {
    sleep(rand() % 6);
    printf("Dear Old Dad: Attempting to Check Balance\n");

    sem_wait(mutex);
    localBalance = *BankAccount;

    if (rand() % 2 == 0) {
      if (localBalance < 100) {
        int amount = rand() % 101;
        if (amount % 2 == 0){
          localBalance += amount;
          printf("Dear old Dad: Deposits $%d / Balance = $%d\n",
          amount, localBalance);
          *BankAccount = localBalance;

        } else {
          printf("Dear old Dad: Doesn't have any money to give\n");
        }

      } else {
        printf("Dear old Dad: Thinks Student has enough Cash ($%d)\n", 
          localBalance);
      }
    } else {
      printf("Dear old Dad: Last Checking Balance = $%d\n", localBalance);
    }
    sem_post(mutex);
  }
}

void LovableMom(void){
  int localBalance = 0;
  srand(time(NULL) ^ (getpid() << 16));

  while (1) {
    sleep(rand() % 11);
    printf("Loveable Mom: Attempting to Check Balance\n");

    sem_wait(mutex);
    localBalance = *BankAccount;
    if (localBalance <= 100) {
      int amount = rand() % 126;
      localBalance += amount;
      printf("Lovable Mom: Deposits $%d / Balance = $%d\n",
      amount, localBalance);
      *BankAccount = localBalance;
    }
    sem_post(mutex);
  }
}

void PoorStudent(void)
{
  int localBalance = 0;
  srand(time(NULL) ^ (getpid() << 16));

  while (1) {

    sleep(rand() % 6);
    printf("Poor Student: Attempting to Check Balance\n");
    sem_wait(mutex);
    localBalance = *BankAccount;

    if (rand() % 2 == 0) {

      int need = rand() % 51;
      printf("Poor Student needs $%d\n", need);
      if (need <= localBalance) {
        localBalance -= need;
        printf("Poor Student: Withdraws $%d / Balance = $%d\n", need, localBalance);

      } else {
        printf("Poor Student: Not Enough Cash ($%d)\n", localBalance);

      }
      *BankAccount = localBalance;
    } else {
      printf("Poor Student: Last Checking Balance = $%d\n", localBalance);
    }
    sem_post(mutex);
  }
}