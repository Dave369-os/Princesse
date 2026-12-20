#include <iostream>
#include "modele.h"

static int echecs = 0;
static int total = 0;   // compte les etapes au lieu d'ecrire 10 a la main

static void verifier(int etape, const char* action, long obtenu, long attendu) {
    total++;
    std::cout << "étape " << etape << " : " << action << " -> " << obtenu;
    if (obtenu == attendu) {
        std::cout << "   OK\n";
    } else {
        std::cout << "   ECHEC (attendu " << attendu << ")\n";
        echecs++;
    }
}

static credit* nouveauCredit(int id, long montant) {
    credit* c = new credit(id);        // l'id est donne a la creation
    c->montant = montant;
    return c;
}

static remboursement* nouveauRemboursement(int id, long montant) {
    remboursement* r = new remboursement(id);
    r->montant = montant;
    return r;
}

int main() {
    client mama(1);                    // l'id est obligatoire
    mama.nom = "Ngono";
    mama.prenom = "Mama";
    mama.plafondCredit = 10000;

    verifier(1, "solde initial", mama.solde(), 0);
    verifier(2, "plafond", mama.plafondCredit, 10000);

    mama.ajouter(nouveauCredit(1, 4000));
    verifier(3, "crédit 4000, solde", mama.solde(), 4000);

    mama.ajouter(nouveauCredit(2, 3000));
    verifier(4, "crédit 3000, solde", mama.solde(), 7000);

    mama.ajouter(nouveauRemboursement(3, 5000));
    verifier(5, "remboursement 5000, solde", mama.solde(), 2000);

    verifier(6, "nombre d'opérations", (long)mama.operations.size(), 3);

    mama.ajouter(nouveauRemboursement(4, 2000));
    verifier(7, "remboursement 2000, solde", mama.solde(), 0);

    bool trouve = mama.supprimer(4);
    verifier(8, "supprimer l'opération 4 (trouvée)", trouve, 1);
    verifier(9, "solde après suppression", mama.solde(), 2000);
    verifier(10, "supprimer l'opération 99 (introuvable)", mama.supprimer(99), 0);

    // --- Les regles du modele (validation) ---
    verifier(11, "crédit de 0 refusé", mama.ajouterCredit(5, 0, ""), 0);
    verifier(12, "crédit de 9000 refusé (dépasse le plafond)", mama.ajouterCredit(5, 9000, "x"), 0);
    verifier(13, "crédit de 8000 accepté (atteint le plafond)", mama.ajouterCredit(5, 8000, "huile"), 1);
    verifier(14, "solde après crédit 8000", mama.solde(), 10000);
    verifier(15, "remboursement de 20000 refusé (> dette)", mama.ajouterRemboursement(6, 20000), 0);
    verifier(16, "remboursement de 4000 accepté", mama.ajouterRemboursement(6, 4000), 1);
    verifier(17, "solde final", mama.solde(), 6000);

    // --- Horodatage et motif ---
    const operation* derniereCredit = mama.operations[3];   // le crédit n°5
    verifier(18, "date remplie", (long)!derniereCredit->date.empty(), 1);
    verifier(19, "heure remplie", (long)!derniereCredit->heure.empty(), 1);
    verifier(20, "motif conservé", (long)(derniereCredit->motif == "huile"), 1);

    std::cout << (total - echecs) << " étapes sur " << total << " : "
              << (echecs == 0 ? "la logique est juste.\n" : "il y a des erreurs.\n");
    return echecs == 0 ? 0 : 1;
}