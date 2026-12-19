// FIFO, SJF, SRTF et Round Robin sur les deux cas du projet 1.
// Le temps avance d'une unite a la fois, c'est plus facile a verifier a la main.
#include <stdio.h>
#include <stdlib.h>

#define N 4

enum { FIFO, SJF, SRTF, RR };
static const char *NOMS[] = { "FIFO", "SJF", "SRTF", "RR" };
static const int DUREE[N] = { 7, 4, 1, 4 };

static int plus_court(const int reste[], const int arrivee[], int t) {
    int choix = -1;
    for (int i = 0; i < N; i++)
        if (arrivee[i] <= t && reste[i] > 0 && (choix < 0 || reste[i] < reste[choix]))
            choix = i;     // en cas d'egalite, le plus petit numero
    return choix;
}

static void simuler(int algo, const int arrivee[], int quantum) {
    int reste[N], fin[N], file[256], debut = 0, queue = 0;
    int courant = -1, tranche = 0, finis = 0;
    for (int i = 0; i < N; i++) reste[i] = DUREE[i];

    printf("%-5s ", NOMS[algo]);
    for (int t = 0; finis < N; t++) {
        for (int i = 0; i < N; i++)
            if (arrivee[i] == t) file[queue++] = i;

        // Un arrivant passe avant le processus dont le quantum vient de finir.
        if (algo == RR && courant >= 0 && tranche == quantum) {
            file[queue++] = courant;
            courant = -1;
        }
        if (algo == SRTF) courant = plus_court(reste, arrivee, t);
        if (courant < 0) {
            if (algo == SJF) courant = plus_court(reste, arrivee, t);
            else if (algo != SRTF && debut < queue) courant = file[debut++];
            tranche = 0;
        }
        if (courant < 0) { printf("-"); continue; }

        printf("%d", courant + 1);
        tranche++;
        if (--reste[courant] == 0) {
            fin[courant] = t + 1;
            finis++;
            courant = -1;
        }
    }

    double rotation = 0, attente = 0;
    for (int i = 0; i < N; i++) {
        rotation += fin[i] - arrivee[i];
        attente += fin[i] - arrivee[i] - DUREE[i];
    }
    printf("  rotation %.2f  attente %.2f\n", rotation / N, attente / N);
}

int main(int argc, char *argv[]) {
    int quantum = argc > 1 ? atoi(argv[1]) : 2;
    if (quantum < 1) { fprintf(stderr, "Usage: %s [quantum >= 1]\n", argv[0]); return 1; }
    const int cas[2][N] = { { 0, 0, 0, 0 }, { 0, 2, 4, 5 } };
    for (int c = 0; c < 2; c++) {
        printf("Cas %d, quantum RR = %d\n", c + 1, quantum);
        for (int a = FIFO; a <= RR; a++) simuler(a, cas[c], quantum);
    }
    return 0;
}
