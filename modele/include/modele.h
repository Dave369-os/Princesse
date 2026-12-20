#pragma once
#include <string>
#include <vector>
#include <ctime>

class personne {
public:
    int id;
    std::string nom;
    std::string prenom;
    std::string telephone;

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
    
};

class Boutiquier : public personne {
public:
    Boutiquier(int id) : personne(id) {}
};