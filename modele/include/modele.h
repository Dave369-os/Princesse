
#pragma once
#include <string>
#include <vector>

class personne {
public:
    int id = 0;
    std::string nom;
    std::string prenom;
    std::string telephone;
};

class operation {
public:
    int id = 0;
    std::string date;
    std::string heure;
    long montant = 0;
    virtual ~operation() {}
    virtual long effet() const = 0;
};

class credit : public operation {
public:
    std::string motif;
    long effet() const override { return montant; }
};

class remboursement : public operation {
public:
    long effet() const override { return -montant; }
};

class client : public personne {
public:
    long plafondCredit = 0;
    std::vector<operation*> operations;

    client() {}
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
};

class Boutiquier : public personne {};


