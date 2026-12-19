#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

#define MAX 100

// ==============================
// PARTIE B : Comptage
// ==============================
void compter_processus(int i) {
    int count;

    if (i == 0) {
        count = 1;
        fprintf(stderr, "[P0] démarre le comptage\n");

        write(STDOUT_FILENO, &count, sizeof(int));
        read(STDIN_FILENO, &count, sizeof(int));

        fprintf(stderr, "[P0] Nombre total = %d\n\n", count);
    } else {
        read(STDIN_FILENO, &count, sizeof(int));
        fprintf(stderr, "[P%d] reçoit %d → +1\n", i, count);

        count++;
        write(STDOUT_FILENO, &count, sizeof(int));
    }

    sleep(1);
}

// ==============================
// PARTIE C : Message
// ==============================
void circulation_message(int i) {
    int msg;

    if (i == 0) {
        msg = 10;
        fprintf(stderr, "\n[P0] envoie message initial = %d\n\n", msg);

        write(STDOUT_FILENO, &msg, sizeof(int));

        while (1) {
            read(STDIN_FILENO, &msg, sizeof(int));

            fprintf(stderr, "[P0] reçoit %d → décrémente\n", msg);

            msg--;
            if (msg < 0) break;

            write(STDOUT_FILENO, &msg, sizeof(int));
            sleep(1);
        }
    } else {
        while (1) {
            read(STDIN_FILENO, &msg, sizeof(int));

            fprintf(stderr, "[P%d | PID=%d] reçoit %d\n", i, getpid(), msg);

            write(STDOUT_FILENO, &msg, sizeof(int));

            if (msg <= 0) break;

            sleep(1);
        }
    }
}

// ==============================
// PARTIE D : Somme PID
// ==============================
void somme_pid(int i) {
    int sum;

    if (i == 0) {
        sum = getpid();
        fprintf(stderr, "\n[P0] démarre somme avec %d\n", sum);

        write(STDOUT_FILENO, &sum, sizeof(int));
        read(STDIN_FILENO, &sum, sizeof(int));

        fprintf(stderr, "[P0] Somme finale = %d\n\n", sum);
    } else {
        read(STDIN_FILENO, &sum, sizeof(int));

        fprintf(stderr, "[P%d] ajoute son PID %d\n", i, getpid());

        sum += getpid();

        write(STDOUT_FILENO, &sum, sizeof(int));
    }

    sleep(1);
}

// ==============================
// PARTIE E : Election
// ==============================
void election(int i) {
    int pid = getpid();
    int received;

    fprintf(stderr, "\n[P%d] participe à l'élection (PID=%d)\n", i, pid);

    write(STDOUT_FILENO, &pid, sizeof(int));

    while (1) {
        read(STDIN_FILENO, &received, sizeof(int));

        if (received > pid) {
            fprintf(stderr, "[P%d] transmet %d\n", i, received);
            write(STDOUT_FILENO, &received, sizeof(int));
        } else if (received < pid) {
            fprintf(stderr, "[P%d] remplace par %d\n", i, pid);
            write(STDOUT_FILENO, &pid, sizeof(int));
        } else {
            fprintf(stderr, "\n🎉 [P%d] ÉLU avec PID = %d 🎉\n\n", i, pid);
            write(STDOUT_FILENO, &received, sizeof(int));
            break;
        }

        sleep(1);
    }
}

// ==============================
// MAIN
// ==============================
int main(int argc, char *argv[]) {

    setbuf(stdout, NULL);
    setbuf(stderr, NULL);

    if (argc != 2) {
        fprintf(stderr, "Usage: %s <n>\n", argv[0]);
        exit(1);
    }

    int n = atoi(argv[1]);
    int pipes[MAX][2];

    // Création des pipes
    for (int i = 0; i < n; i++) {
        pipe(pipes[i]);
    }

    // Création des processus
    for (int i = 0; i < n; i++) {
        if (fork() == 0) {

            // Connexion anneau
            dup2(pipes[i][0], STDIN_FILENO);
            dup2(pipes[(i + 1) % n][1], STDOUT_FILENO);

            for (int j = 0; j < n; j++) {
                close(pipes[j][0]);
                close(pipes[j][1]);
            }

            compter_processus(i);
            circulation_message(i);
            somme_pid(i);
            election(i);

            exit(0);
        }
    }

    // Parent
    for (int i = 0; i < n; i++) {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }

    // Attendre tous les fils (évite blocage / zombies)
    for (int i = 0; i < n; i++) {
        wait(NULL);
    }

    fprintf(stderr, "\n✅ Tous les processus sont terminés proprement\n");

    return 0;
}

