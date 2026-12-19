// Piscine : NP paniers et NC cabines partages entre plusieurs processus.
// Les semaphores et les compteurs sont dans une memoire partagee (mmap).
// Sans elle, chaque fork() recoit sa propre copie et rien n'est limite.
#include <errno.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

typedef struct {
    sem_t paniers, cabines, mutex;
    int paniers_pris, cabines_prises;
    int max_paniers, max_cabines;
} Piscine;

static Piscine *p;

static void attendre_un_peu(void) { usleep(20000 + rand() % 80000); }

// Au bout de 3 secondes, on considere que le processus est bloque.
static void prendre(sem_t *s, int id, const char *nom) {
    struct timespec fin;
    clock_gettime(CLOCK_REALTIME, &fin);
    fin.tv_sec += 3;
    while (sem_timedwait(s, &fin) < 0) {
        if (errno == EINTR) continue;
        fprintf(stderr, "[Nageur %d] bloque : pas de %s\n", id, nom);
        exit(3);
    }
}

// Le compteur change et s'affiche sous le meme mutex,
// sinon un autre nageur peut passer entre les deux.
static void noter(int id, const char *action, int d_panier, int d_cabine) {
    sem_wait(&p->mutex);
    p->paniers_pris += d_panier;
    p->cabines_prises += d_cabine;
    if (p->paniers_pris > p->max_paniers) p->max_paniers = p->paniers_pris;
    if (p->cabines_prises > p->max_cabines) p->max_cabines = p->cabines_prises;
    printf("[Nageur %d] %-16s paniers pris: %d  cabines prises: %d\n",
           id, action, p->paniers_pris, p->cabines_prises);
    fflush(stdout);
    sem_post(&p->mutex);
}

static void prendre_panier(int id) {
    prendre(&p->paniers, id, "panier");
    noter(id, "prend un panier", 1, 0);
}

static void entrer_cabine(int id) {
    prendre(&p->cabines, id, "cabine");
    noter(id, "entre en cabine", 0, 1);
}

static void sortir_cabine(int id) {
    noter(id, "sort de cabine", 0, -1);
    sem_post(&p->cabines);
}

static void nageur(int id, int mauvais_ordre) {
    srand(getpid());   // sinon tous les fils ont les memes durees
    if (mauvais_ordre) {
        entrer_cabine(id);      // garde la cabine en attendant un panier
        attendre_un_peu();
        prendre_panier(id);
    } else {
        prendre_panier(id);
        entrer_cabine(id);
    }
    attendre_un_peu();          // se deshabille
    sortir_cabine(id);
    attendre_un_peu();          // se baigne
    entrer_cabine(id);
    attendre_un_peu();          // se rhabille
    sortir_cabine(id);
    noter(id, "rend le panier", -1, 0);
    sem_post(&p->paniers);
    exit(0);
}

int main(int argc, char *argv[]) {
    int mauvais = argc == 5 && strcmp(argv[4], "--mauvais-ordre") == 0;
    int np = argc >= 4 ? atoi(argv[1]) : 0;
    int nc = argc >= 4 ? atoi(argv[2]) : 0;
    int nb = argc >= 4 ? atoi(argv[3]) : 0;
    if (np < 1 || nc < 1 || nb < 1 || nb > 200 || (argc == 5 && !mauvais) || argc > 5) {
        fprintf(stderr, "Usage: %s <paniers> <cabines> <nageurs> [--mauvais-ordre]\n", argv[0]);
        return 1;
    }

    p = mmap(NULL, sizeof *p, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (p == MAP_FAILED) { perror("mmap"); return 1; }
    // Le 1 du milieu veut dire : partage entre processus.
    sem_init(&p->paniers, 1, np);
    sem_init(&p->cabines, 1, nc);
    sem_init(&p->mutex, 1, 1);

    for (int i = 0; i < nb; i++) {
        pid_t pid = fork();
        if (pid < 0) { perror("fork"); return 1; }
        if (pid == 0) nageur(i, mauvais);
    }

    int finis = 0, etat;
    while (wait(&etat) > 0) {
        if (WIFEXITED(etat) && WEXITSTATUS(etat) == 0) finis++;
    }
    printf("Nageurs finis: %d/%d  max paniers: %d/%d  max cabines: %d/%d\n",
           finis, nb, p->max_paniers, np, p->max_cabines, nc);
    return finis == nb ? 0 : 1;
}
