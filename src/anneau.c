// Anneau de n processus relies par des pipes.
// Chaque processus lit sur son entree standard et ecrit sur sa sortie standard.
// L'affichage passe donc par stderr.
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define N_MAX 100

enum { JETON, ELU };

typedef struct {
    int type;
    int valeur;
} Message;

// Si un voisin a disparu, on s'arrete avec une erreur
// au lieu de continuer avec une ancienne valeur.
static void envoyer(int type, int valeur) {
    Message m = { type, valeur };
    if (write(STDOUT_FILENO, &m, sizeof m) != sizeof m) {
        perror("write");
        exit(2);
    }
}

static Message recevoir(void) {
    Message m;
    if (read(STDIN_FILENO, &m, sizeof m) != sizeof m) {
        fprintf(stderr, "[PID %d] voisin ferme\n", getpid());
        exit(2);
    }
    return m;
}

static void compter(int i) {
    if (i == 0) {
        envoyer(JETON, 1);
        fprintf(stderr, "[P0] nombre de processus = %d\n", recevoir().valeur);
    } else {
        envoyer(JETON, recevoir().valeur + 1);
    }
}

// P0 envoie 10 et retire 1 a chaque tour. Le 0 fait un dernier tour.
static void circuler(int i) {
    if (i == 0) {
        for (int v = 10; v >= 0; v--) {
            envoyer(JETON, v);
            recevoir();
            fprintf(stderr, "[P0] tour termine avec %d\n", v);
        }
    } else {
        int v;
        do {
            v = recevoir().valeur;
            envoyer(JETON, v);
        } while (v > 0);
    }
}

static void sommer_pid(int i) {
    if (i == 0) {
        envoyer(JETON, getpid());
        fprintf(stderr, "[P0] somme des PID = %d\n", recevoir().valeur);
    } else {
        envoyer(JETON, recevoir().valeur + getpid());
    }
}

// Algorithme de Chang et Roberts.
// Un PID plus petit que le mien est abandonne : il ne peut pas gagner.
// Le gagnant envoie ensuite ELU pour que tout le monde sache quand s'arreter.
static void elire(int i) {
    int moi = getpid();
    envoyer(JETON, moi);

    while (1) {
        Message m = recevoir();
        if (m.type == ELU) {
            if (m.valeur != moi) {
                fprintf(stderr, "[P%d] l'elu est %d\n", i, m.valeur);
                envoyer(ELU, m.valeur);
            }
            return;
        }
        if (m.valeur > moi) {
            envoyer(JETON, m.valeur);
        } else if (m.valeur == moi) {
            fprintf(stderr, "[P%d] je suis elu avec le PID %d\n", i, moi);
            envoyer(ELU, moi);
        }
    }
}

int main(int argc, char *argv[]) {
    int n = argc == 2 ? atoi(argv[1]) : 0;
    if (n < 2 || n > N_MAX) {
        fprintf(stderr, "Usage: %s <n>   (2 <= n <= %d)\n", argv[0], N_MAX);
        return 1;
    }

    int tubes[N_MAX][2];
    for (int i = 0; i < n; i++) {
        if (pipe(tubes[i]) < 0) { perror("pipe"); return 1; }
    }

    for (int i = 0; i < n; i++) {
        pid_t pid = fork();
        if (pid < 0) { perror("fork"); return 1; }
        if (pid == 0) {
            dup2(tubes[i][0], STDIN_FILENO);
            dup2(tubes[(i + 1) % n][1], STDOUT_FILENO);
            for (int j = 0; j < n; j++) { close(tubes[j][0]); close(tubes[j][1]); }
            compter(i);
            circuler(i);
            sommer_pid(i);
            elire(i);
            exit(0);
        }
    }

    for (int j = 0; j < n; j++) { close(tubes[j][0]); close(tubes[j][1]); }

    // On verifie vraiment comment chaque fils s'est termine.
    int propres = 0, etat;
    while (wait(&etat) > 0) {
        if (WIFEXITED(etat) && WEXITSTATUS(etat) == 0) propres++;
    }
    fprintf(stderr, "%d/%d processus termines proprement\n", propres, n);
    return propres == n ? 0 : 1;
}
