#pragma once
#include <string>
#include <vector>
#include <ctime>
#include <fstream>   // pour lire et écrire le fichier carnet.txt

class personne {
public:
    int id;
    std::string nom;
    std::string prenom;
    std::string telephone;
    std::string surnom;   // le sujet demande de retrouver un client par son surnom

    // Constructeur qui exige l'id. Sans id, impossible de créer
    // une personne : l'oubli devient une erreur de compilation.
    // ": id(id)" copie le paramètre dans le membre avant d'entrer dans le corps.
    personne(int id) : id(id) {}
};

class operation {
public:
    int id;
    std::string date;
    std::string heure;
    long montant = 0;
    std::string motif;
    
    // Constructeur qui exige l'id de l'opération.
    operation(int id) : id(id) { horodater(); } //chaqu'operation note l'instant de sa creation.
    virtual ~operation() {}
    virtual long effet() const = 0;

    // Change une date "jj/mm/aa" en numéro de jour.
    // En soustrayant deux numéros, on obtient le nombre de jours entre deux dates.
    static long numeroDuJour(const std::string& date) {
        std::tm jour{};
        jour.tm_mday = std::stoi(date.substr(0, 2));
        jour.tm_mon  = std::stoi(date.substr(3, 2)) - 1;    // janvier = 0
        jour.tm_year = std::stoi(date.substr(6, 2)) + 100;  // "26" = 2026, compté depuis 1900
        jour.tm_hour = 12;                                  // midi : évite le piège de l'heure d'été
        return (long)(std::mktime(&jour) / 86400);          // 86400 secondes dans un jour
    }
    
    private:
    //lit l'horloge de la machine et remplit la date.
    void horodater(){
        std::time_t maintenant = std::time(nullptr);
        std::tm local{};
    #ifdef _WIN32
        localtime_s (&local, &maintenant);   
    #else 
        localtime_r(&maintenant, &local);  
    #endif 
        char horodata[16];
        std::strftime(horodata, sizeof(horodata), "%d/%m/%y", &local);
        date = horodata;
        std::strftime(horodata, sizeof(horodata), "%d/%m/%y", &local);
        std::strftime(horodata, sizeof(horodata), "%H:%M", &local);
        heure = horodata;
    }
};

class credit : public operation {
public:
    std::string motif;

    // operation n'a plus de constructeur sans argument, donc
    // credit doit lui transmettre l'id avec ": operation(id)".
    credit(int id) : operation(id) {}
    long effet() const override { return montant; }
};

class remboursement : public operation {
public:
    // Même raison que pour credit, il faut passer l'id à operation.
    remboursement(int id) : operation(id) {}
    long effet() const override { return -montant; }
};

// La 3e sorte d'opération. On ne rature pas le cahier : on ajoute une
// ligne qui dit "la ligne n°cible valait `ancien`, elle vaut maintenant `montant`".
class correction : public operation {
public:
    int cible = 0;          // l'id de la ligne corrigée
    long ancien = 0;        // ce qu'elle valait avant
    bool surCredit = true;  // vrai si la ligne corrigée est un crédit

    correction(int id) : operation(id) {}

    // Ce que la correction change au solde. Exemple : un crédit de 20000
    // corrigé en 15000 donne -5000. Pour un remboursement, c'est l'inverse.
    long effet() const override {
        long difference = montant - ancien;
        return surCredit ? difference : -difference;
    }
};

// Une dette pas encore payée : le crédit d'origine et ce qu'il en reste.
struct dette {
    const credit* origine;
    long reste;
};

class client : public personne {
public:
    long plafondCredit = 0;
    std::vector<operation*> operations;

    // Constructeur qui exige l'id et le transmet à personne.
    client(int id) : personne(id) {}
    client(const client&) = delete;
    client& operator=(const client&) = delete;

    ~client() {
        for (size_t i = 0; i < operations.size(); ++i) {
            delete operations[i];
            
            
        }
    }

    void ajouter(operation* op) {
        operations.push_back(op);
    }

    long solde() const {
        long total = 0;
        for (size_t i = 0; i < operations.size(); ++i) {
            total += operations[i]->effet();
        }
        return total;
    }

    bool supprimer(int idOperation) {
        for (size_t i = 0; i < operations.size(); ++i) {
            if (operations[i]->id == idOperation) {
                delete operations[i];
                operations.erase(operations.begin() + i);
                return true;
            }
        }
        return false;
    }
    
    // Refuse : montant nul ou negatif, ou dette qui depasserait le plafond.
    // Un plafond a 0 veut dire "pas de plafond".
    bool ajouterCredit(int idOp, long montant, const std::string& motif) {
        if (montant <= 0) return false;
        if (plafondCredit > 0 && solde() + montant > plafondCredit) return false;
        credit* c = new credit(idOp);
        c->montant = montant;
        c->motif = motif;
        ajouter(c);
        return true;
    }

    // Refuse : montant nul ou negatif, ou superieur a la dette.
    bool ajouterRemboursement(int idOp, long montant) {
        if (montant <= 0 || montant > solde()) return false;
        remboursement* r = new remboursement(idOp);
        r->montant = montant;
        ajouter(r);
        return true;
    }

    // Vrai si ce crédit ferait dépasser le plafond.
    // L'écran l'appelle pendant la saisie, pour avertir AVANT de valider.
    bool depasserait(long montant) const {
        return plafondCredit > 0 && solde() + montant > plafondCredit;
    }

    // Le montant d'une ligne après ses corrections
    // (la dernière correction compte). -1 si la ligne n'existe pas.
    long montantActuel(int idOperation) const {
        long valeur = -1;
        for (size_t i = 0; i < operations.size(); ++i) {
            correction* co = dynamic_cast<correction*>(operations[i]);
            if (co == nullptr && operations[i]->id == idOperation) valeur = operations[i]->montant;
            if (co != nullptr && co->cible == idOperation) valeur = co->montant;
        }
        return valeur;
    }

    // Corrige la ligne n°idCible, qui vaudra `nouveauMontant`.
    // Refuse : ligne introuvable, ligne qui est une correction,
    // montant nul ou négatif, ou solde qui deviendrait négatif.
    bool corriger(int idOp, int idCible, long nouveauMontant) {
        operation* visee = nullptr;
        for (size_t i = 0; i < operations.size(); ++i) {
            if (operations[i]->id == idCible) visee = operations[i];
        }
        if (visee == nullptr || dynamic_cast<correction*>(visee) != nullptr) return false;
        if (nouveauMontant <= 0) return false;

        correction* co = new correction(idOp);
        co->cible = idCible;
        co->ancien = montantActuel(idCible);
        co->montant = nouveauMontant;
        co->surCredit = (dynamic_cast<credit*>(visee) != nullptr);
        if (solde() + co->effet() < 0) {   // on ne peut pas devoir moins que rien
            delete co;
            return false;
        }
        ajouter(co);   // solde() additionne aussi l'effet de la correction : il reste juste
        return true;
    }

    // Supprime une ligne ET ses corrections (sinon le solde serait faux).
    bool supprimerLigne(int idOperation) {
        if (!supprimer(idOperation)) return false;
        for (size_t i = operations.size(); i > 0; --i) {
            correction* co = dynamic_cast<correction*>(operations[i - 1]);
            if (co != nullptr && co->cible == idOperation) supprimer(co->id);
        }
        return true;
    }

    // Les crédits pas encore payés, du plus ancien au plus récent :
    // tout ce qui a été remboursé est enlevé aux crédits, en commençant par le plus ancien.
    std::vector<dette> dettesRestantes() const {
        long paye = 0;
        for (size_t i = 0; i < operations.size(); ++i) {
            if (dynamic_cast<remboursement*>(operations[i]) != nullptr) {
                paye += montantActuel(operations[i]->id);
            }
        }
        std::vector<dette> resultat;
        for (size_t i = 0; i < operations.size(); ++i) {
            credit* cr = dynamic_cast<credit*>(operations[i]);
            if (cr == nullptr) continue;
            long du = montantActuel(cr->id);
            long absorbe = (paye < du) ? paye : du;   // le remboursement couvre ce qu'il peut
            paye -= absorbe;
            if (du - absorbe > 0) resultat.push_back({cr, du - absorbe});
        }
        return resultat;
    }

    // La date de la plus ancienne dette ("doit depuis le ..."), ou "" si rien.
    std::string doitDepuis() const {
        std::vector<dette> d = dettesRestantes();
        return d.empty() ? "" : d[0].origine->date;
    }
    
};

class Boutiquier : public personne {
public:
    Boutiquier(int id) : personne(id) {}
};

// Les sommes dues, rangées par âge, pour l'histogramme.
struct tranches {
    long moinsDUneSemaine = 0;
    long moinsDUnMois = 0;
    long plus = 0;
};

// Le carnet contient tous les clients de la boutique.
// Il crée les clients avec new et les détruit lui-même : pas de fuite.
class carnet {
public:
    std::vector<client*> clients;

    carnet() {}
    carnet(const carnet&) = delete;              // pas de copie : un seul propriétaire
    carnet& operator=(const carnet&) = delete;
    ~carnet() { vider(); }

    // La date du jour : une opération neuve la note déjà (grâce à horodater).
    std::string dateDuJour() const { credit essai(0); return essai.date; }

    // Détruit tous les clients (leur destructeur détruit leurs opérations).
    void vider() {
        for (size_t i = 0; i < clients.size(); ++i) delete clients[i];
        clients.clear();
    }

    // Crée un client et le range. Refuse (nullptr) un nom vide ou un plafond négatif.
    client* nouveauClient(int id, const std::string& nom, long plafond, const std::string& surnom) {
        if (nom.empty() || plafond < 0) return nullptr;
        client* c = new client(id);
        c->nom = nom;
        c->plafondCredit = plafond;
        c->surnom = surnom;
        clients.push_back(c);
        return c;
    }

    // Supprime un client, seulement s'il ne doit plus rien.
    bool supprimerClient(int id) {
        for (size_t i = 0; i < clients.size(); ++i) {
            if (clients[i]->id == id && clients[i]->solde() == 0) {
                delete clients[i];
                clients.erase(clients.begin() + i);
                return true;
            }
        }
        return false;
    }

    // Les clients dont le nom ou le surnom contient `lettres` (majuscules ou non),
    // triés par nom. Si `lettres` est vide : tous les clients.
    std::vector<client*> rechercher(std::string lettres) const {
        for (size_t i = 0; i < lettres.size(); ++i) {           // "TCHOU" -> "tchou"
            if (lettres[i] >= 'A' && lettres[i] <= 'Z') lettres[i] += 'a' - 'A';
        }
        std::vector<client*> trouves;
        for (size_t i = 0; i < clients.size(); ++i) {
            std::string texte = clients[i]->nom + " " + clients[i]->surnom;
            for (size_t j = 0; j < texte.size(); ++j) {          // en minuscules aussi
                if (texte[j] >= 'A' && texte[j] <= 'Z') texte[j] += 'a' - 'A';
            }
            if (texte.find(lettres) != std::string::npos) trouves.push_back(clients[i]);
        }
        for (size_t i = 1; i < trouves.size(); ++i) {           // tri par insertion
            for (size_t j = i; j > 0 && trouves[j - 1]->nom > trouves[j]->nom; --j) {
                std::swap(trouves[j], trouves[j - 1]);           // échange les deux voisins
            }
        }
        return trouves;
    }

    // L'âge des dettes de tous les clients, compté depuis `aujourdhui` ("jj/mm/aa").
    tranches anciennete(const std::string& aujourdhui) const {
        tranches t;
        long jour = operation::numeroDuJour(aujourdhui);
        for (size_t i = 0; i < clients.size(); ++i) {
            std::vector<dette> d = clients[i]->dettesRestantes();
            for (size_t j = 0; j < d.size(); ++j) {
                long age = jour - operation::numeroDuJour(d[j].origine->date);
                if (age < 7)       t.moinsDUneSemaine += d[j].reste;
                else if (age < 30) t.moinsDUnMois += d[j].reste;
                else               t.plus += d[j].reste;
            }
        }
        return t;
    }

    // Écrit le carnet : une ligne par client, puis une par opération. false si échec.
    bool enregistrer(const std::string& chemin) const {
        std::ofstream f(chemin);
        if (!f) return false;
        for (size_t i = 0; i < clients.size(); ++i) {
            client* c = clients[i];
            f << "CLIENT|" << c->id << "|" << c->nom << "|" << c->prenom << "|" << c->surnom
              << "|" << c->telephone << "|" << c->plafondCredit << "\n";
            for (size_t j = 0; j < c->operations.size(); ++j) {
                operation* op = c->operations[j];
                credit* cr = dynamic_cast<credit*>(op);
                correction* co = dynamic_cast<correction*>(op);
                if (cr != nullptr)      f << "CREDIT|";
                else if (co != nullptr) f << "CORRECTION|";
                else                    f << "REMBOURSEMENT|";
                f << op->id << "|" << op->date << "|" << op->heure << "|" << op->montant;
                if (cr != nullptr) f << "|" << cr->motif;    // le motif est rangé dans credit
                if (co != nullptr) f << "|" << co->cible << "|" << co->ancien;
                f << "\n";
            }
        }
        return true;
    }

    // Remplit le carnet avec le fichier. false s'il n'existe pas (1er lancement).
    bool charger(const std::string& chemin) {
        std::ifstream f(chemin);
        if (!f) return false;
        vider();
        client* courant = nullptr;    // les opérations vont au dernier CLIENT lu
        std::string ligne;
        while (std::getline(f, ligne)) {
            // Découpe la ligne aux '|' : "CREDIT|1|..." -> m[0]="CREDIT", m[1]="1", ...
            std::vector<std::string> m;
            size_t debut = 0, barre;
            while ((barre = ligne.find('|', debut)) != std::string::npos) {
                m.push_back(ligne.substr(debut, barre - debut));
                debut = barre + 1;
            }
            m.push_back(ligne.substr(debut));   // le dernier morceau

            if (m[0] == "CLIENT" && m.size() >= 7) {
                courant = new client(std::stoi(m[1]));
                courant->nom = m[2];
                courant->prenom = m[3];
                courant->surnom = m[4];
                courant->telephone = m[5];
                courant->plafondCredit = std::stol(m[6]);
                clients.push_back(courant);
                continue;
            }
            if (courant == nullptr || m.size() < 5) continue;   // ligne vide ou abîmée

            operation* op = nullptr;
            if (m[0] == "CREDIT") {
                credit* cr = new credit(std::stoi(m[1]));
                if (m.size() >= 6) cr->motif = m[5];
                op = cr;
            } else if (m[0] == "REMBOURSEMENT") {
                op = new remboursement(std::stoi(m[1]));
            } else if (m[0] == "CORRECTION" && m.size() >= 7) {
                correction* co = new correction(std::stoi(m[1]));
                co->cible = std::stoi(m[5]);
                co->ancien = std::stol(m[6]);
                // la ligne corrigée est déjà lue (elle est plus haut dans le fichier)
                for (size_t j = 0; j < courant->operations.size(); ++j) {
                    if (courant->operations[j]->id == co->cible) {
                        co->surCredit = (dynamic_cast<credit*>(courant->operations[j]) != nullptr);
                    }
                }
                op = co;
            }
            if (op == nullptr) continue;   // mot inconnu : on ignore la ligne
            op->date = m[2];               // on remet la date et l'heure d'origine
            op->heure = m[3];
            op->montant = std::stol(m[4]);
            courant->ajouter(op);
        }
        return true;
    }
};
