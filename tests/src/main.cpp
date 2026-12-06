#include <iostream>
#include "modele.h"

static int echecs = 0;

static void verifier(int etape, const char* action, long obtenu, long attendu) {
    std::cout << "étape " << etape << " : " << action << " -> " << obtenu;
    if (obtenu == attendu) {
        std::cout << "   OK\n";
    } else {
        std::cout << "   ECHEC (attendu " << attendu << ")\n";
        echecs++;
    }
}

static credit* nouveauCredit(int id, long montant) {
    credit* c = new credit;
    c->id = id;
    c->montant = montant;
    return c;
}

static remboursement* nouveauRemboursement(int id, long montant) {
    remboursement* r = new remboursement;
    r->id = id;
    r->montant = montant;
    return r;
}

int main() {
    client mama;
    mama.id = 1;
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

    std::cout << (10 - echecs) << " étapes sur 10 : "
              << (echecs == 0 ? "la logique est juste.\n" : "il y a des erreurs.\n");
    return echecs == 0 ? 0 : 1;
}
