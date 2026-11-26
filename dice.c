#include <unistd.h>
#include <stdlib.h>
#include <signal.h>
#include <setjmp.h>
#include <time.h>
#include <stdio.h>
#include <string.h>

typedef void (*sighandler)(int);
void brake(int);

sigjmp_buf pos;
static volatile int state = 0;
static volatile int roll = 1;
static int comp_total = 0;
static int user_total = 0;
static char symbols[] = {'|', '/', '-', '\\'};

void brake(int c) {
    (void)c;
    signal(SIGINT, SIG_IGN);
    signal(SIGALRM, SIG_IGN);

    char buf[128];
    int len = sprintf(buf, "\033[3;1H>>> %d <<<\033[K", roll);
    write(1, buf, len);

    if (state == 0 || state == 1) {
        comp_total += roll;
        len = sprintf(buf, "\033[4;1HComputer rolled: %d (Total: %d)\033[K", roll, comp_total);
    } else {
        user_total += roll;
        len = sprintf(buf, "\033[4;1HYou rolled: %d (Total: %d)\033[K", roll, user_total);
    }
    write(1, buf, len);

    siglongjmp(pos, state + 1);
}

int main(int argc, char** argv) {
    if (argc < 2) {
        write(2, "Usage: ./dice <timeout>\n", 24);
        exit(1);
    }

    int timeout = atoi(argv[1]);
    if (timeout < 1) timeout = 1;

    srand(time(NULL) + getpid());
    write(1, "\033[?25l", 6);
    write(1, "\033[2J\033[H", 7);

    if ((state = sigsetjmp(pos, 1)) < 4) {
        signal(SIGALRM, brake);
        signal(SIGINT, brake);

        char msg[128];
        if (state == 0) {
            sprintf(msg, "\033[1;1HComputer Turn 1 (rolling...)\033[K");
        } else if (state == 1) {
            sprintf(msg, "\033[1;1HComputer Turn 2 (rolling...)\033[K");
        } else if (state == 2) {
            sprintf(msg, "\033[1;1HYour Turn 1 (Press Ctrl+C to stop)\033[K");
        } else if (state == 3) {
            sprintf(msg, "\033[1;1HYour Turn 2 (Press Ctrl+C to stop)\033[K");
        }
        write(1, msg, strlen(msg));

        if (state == 0 || state == 1) alarm(timeout);

        int spin_idx = 0;
        while (1) {
            char cmd[32];
            int len = sprintf(cmd, "\033[3;1H%c\033[K", symbols[spin_idx]);
            write(1, cmd, len);
            spin_idx = (spin_idx + 1) % 4;
            roll = (rand() % 6) + 1;
            usleep(50000);
        }
    }

    write(1, "\033[3;1H\033[2K", 10);
    write(1, "\033[?25h", 6);
    
    char out[128];
    int len = sprintf(out, "\033[5;1HResults\nComputer total: %d\nYour total: %d\n", comp_total, user_total);
    write(1, out, len);

    if (user_total > comp_total) {
        write(1, "You win!\n", 9);
    } else if (comp_total > user_total) {
        write(1, "Computer wins!\n", 15);
    } else {
        write(1, "Draw!\n", 6);
    }

    exit(0);
}