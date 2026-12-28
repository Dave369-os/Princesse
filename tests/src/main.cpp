#include <iostream>
#include <cstdio>     // pour std::remove (effacer le fichier d'essai)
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

    // --- Correction d'une ligne ---
    client papa(2);
    papa.nom = "Tchoupa";
    papa.ajouterCredit(1, 20000, "riz");
    verifier(21, "corriger le crédit 1 en 15000", papa.corriger(2, 1, 15000), 1);
    verifier(22, "solde après correction", papa.solde(), 15000);
    verifier(23, "montant actuel de la ligne 1", papa.montantActuel(1), 15000);
    verifier(24, "corriger une ligne introuvable : refusé", papa.corriger(3, 99, 1000), 0);

    // --- Plafond : avertir avant de valider ---
    verifier(25, "mama dépasserait avec 5000", mama.depasserait(5000), 1);
    verifier(26, "mama ne dépasserait pas avec 1000", mama.depasserait(1000), 0);

    // --- Carnet : clients et recherche ---
    carnet c;
    client* a = c.nouveauClient(1, "Ngono", 10000, "Mama");
    client* b = c.nouveauClient(2, "Abena", 0, "Tchoupi");
    verifier(27, "nom vide : refusé", c.nouveauClient(3, "", 1000, "") == nullptr, 1);
    verifier(28, "nombre de clients", (long)c.clients.size(), 2);
    a->ajouterCredit(1, 3000, "savon");
    verifier(29, "recherche \"TCHOU\" (surnom)", (long)c.rechercher("TCHOU").size(), 1);
    verifier(30, "recherche vide : Abena en premier", c.rechercher("")[0] == b, 1);
    verifier(31, "supprimer un client qui doit : refusé", c.supprimerClient(1), 0);

    // --- Anciennete des dettes ---
    a->operations[0]->date = "01/01/26";   // on vieillit la dette pour le test
    tranches t = c.anciennete("20/12/26");
    verifier(32, "dette de plus d'un mois", t.plus, 3000);
    verifier(33, "dette de moins d'une semaine", t.moinsDUneSemaine, 0);

    // --- Fichier carnet.txt ---
    verifier(34, "enregistrer", c.enregistrer("essai_carnet.txt"), 1);
    carnet relu;
    verifier(35, "charger", relu.charger("essai_carnet.txt"), 1);
    verifier(36, "clients relus", (long)relu.clients.size(), 2);
    verifier(37, "solde relu de Ngono", relu.clients[0]->solde(), 3000);
    verifier(38, "motif relu", relu.clients[0]->operations[0]->motif == "savon", 1);
    verifier(39, "date d'origine gardée", relu.clients[0]->operations[0]->date == "01/01/26", 1);
    std::remove("essai_carnet.txt");   // efface le fichier d'essai
    verifier(40, "supprimer un client qui ne doit rien", c.supprimerClient(2), 1);

    std::cout << (total - echecs) << " étapes sur " << total << " : "
              << (echecs == 0 ? "la logique est juste.\n" : "il y a des erreurs.\n");
              
              
    return echecs == 0 ? 0 : 1;
}