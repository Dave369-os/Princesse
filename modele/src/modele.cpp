#include "modele.h"
#include <iostream>
#include <string>

    class personne{
    public:
          int id;
          std::string nom;
          std::string prenom;
          std::string telephone;
    };
     
    class client : public personne{
        public: 
             double plafondCredit;
    };
     
    class Boutiquier : public personne{ };

    class operation{
        public:
              int id;
              std::string date;
              std::string heure;
              double montant;
    };
           
    class credit : public operation{
        public:
              std::string motif;
    };

    class remboursement : public operation{

    };
