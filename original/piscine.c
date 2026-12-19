#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <semaphore.h>
#include <time.h>

// Sémaphores
sem_t paniers;
sem_t cabines;
sem_t mutex;

// Variables dynamiques
int NP, NC, NB_NAGEURS;
int paniers_dispo;
int cabines_dispo;

// -----------------------

void afficher_etat(int id, char* action) {
    sem_wait(&mutex);
    printf("[Nageur %d] %s | Paniers dispo: %d | Cabines dispo: %d\n",
           id, action, paniers_dispo, cabines_dispo);
    sem_post(&mutex);
}

// -----------------------

void se_deshabiller(int id) {
    afficher_etat(id, "se déshabille");
    sleep(rand() % 3);
}

void se_baigner(int id) {
    afficher_etat(id, "se baigne");
    sleep(rand() % 3);
}

void se_rhabiller(int id) {
    afficher_etat(id, "se rhabille");
    sleep(rand() % 3);
}

// -----------------------

void nageur(int id) {

    sem_wait(&paniers);

    sem_wait(&mutex);
    paniers_dispo--;
    sem_post(&mutex);

    afficher_etat(id, "a pris un panier");

    sem_wait(&cabines);

    sem_wait(&mutex);
    cabines_dispo--;
    sem_post(&mutex);

    afficher_etat(id, "entre cabine (déshabillage)");

    se_deshabiller(id);

    sem_wait(&mutex);
    cabines_dispo++;
    sem_post(&mutex);

    sem_post(&cabines);

    afficher_etat(id, "sort cabine");

    se_baigner(id);

    sem_wait(&cabines);

    sem_wait(&mutex);
    cabines_dispo--;
    sem_post(&mutex);

    afficher_etat(id, "entre cabine (rhabillage)");

    se_rhabiller(id);

    sem_wait(&mutex);
    cabines_dispo++;
    sem_post(&mutex);

    sem_post(&cabines);

    afficher_etat(id, "sort cabine");

    sem_wait(&mutex);
    paniers_dispo++;
    sem_post(&mutex);

    sem_post(&paniers);

    afficher_etat(id, "a rendu le panier");

    exit(0);
}

// -----------------------

int main(int argc, char *argv[]) {

    if (argc != 4) {
        printf("Usage: %s NP NC NB_NAGEURS\n", argv[0]);
        exit(1);
    }

    NP = atoi(argv[1]);
    NC = atoi(argv[2]);
    NB_NAGEURS = atoi(argv[3]);

    paniers_dispo = NP;
    cabines_dispo = NC;

    srand(time(NULL));

    sem_init(&paniers, 1, NP);
    sem_init(&cabines, 1, NC);
    sem_init(&mutex, 1, 1);

    for (int i = 0; i < NB_NAGEURS; i++) {
        if (fork() == 0) {
            nageur(i);
        }
    }

    for (int i = 0; i < NB_NAGEURS; i++) {
        wait(NULL);
    }

    sem_destroy(&paniers);
    sem_destroy(&cabines);
    sem_destroy(&mutex);

    printf("\nSimulation terminée.\n");

    return 0;
}