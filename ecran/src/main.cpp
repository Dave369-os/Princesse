#include "NKWindow/NKMain.h"
#include "NKCanvas/App/NkCanvasGuiApp.h"
#include "NKGui/Widgets/NkGuiWidgets.h"
#include <chrono>
#include "modele.h"
#include <string>
#include <iomanip>
#include <fstream>


using namespace nkentseu;
using namespace nkentseu::renderer;
using namespace nkentseu::nkgui;


// Fonction qui traduit une touche du SYSTEME (NkKey) en touche de l'INTERFACE (NkGuiKey).
// Les deux enumerations sont differentes : l'interface ne comprend que ses propres noms.
// "static" : la fonction n'est visible que dans ce fichier.
// "NkKey k" : la touche recue du systeme.
// "NkGuiKey& sortie" : la touche traduite (le & permet de la remplir depuis la fonction).
// Retourne true si la touche est suivie par l'interface, false sinon.
static bool convertirTouche(NkKey k, NkGuiKey& sortie){
    switch (k){ //on regarde quelle touche est arrivee
    
    case NkKey::NK_BACK: sortie = NkGuiKey::Backspace; return true;  //    Effacer
    case NkKey::NK_DELETE: sortie = NkGuiKey::Delete; return true;   //    supprim
    case NkKey::NK_ENTER:                                            //   Entrer
    case NkKey::NK_ESCAPE: sortie = NkGuiKey::Escape;  return true;  // Echap
    case NkKey::NK_LEFT: sortie = NkGuiKey::Left;  return true;      //  Fleche gauche
    case NkKey::NK_RIGHT: sortie = NkGuiKey::Right; return true;     // Fleche droite
    case NkKey::NK_UP: sortie = NkGuiKey::Up; return true;           // Fleche haut 
    case NkKey::NK_DOWN: sortie = NkGuiKey::Down; return true;       // Fleche bas 
    case NkKey::NK_HOME: sortie = NkGuiKey::Home; return true;       // Debut 
    case NkKey::NK_END: sortie = NkGuiKey::End; return true;         // Fin;
    default: return false; // toute autres touches de l'interface l'ignore
    
    }
}

class Habeum : public NkCanvasGuiApp {

public:

    //desormais le client viendra du carnet
    Habeum()  {
        Config().title = "HABEUM";
        Config().width = 800;
        Config().height = 600;
        Config().resizable = true;
        Config().clearColor = NkColor2D{25, 28, 40, 255};
        
        for (const operation* op : unClient.operations)
            if(op->id >= prochainIdOperation) prochainIdOperation = op->id +1;
        
      

        debut = std::chrono::steady_clock::now();
    }

protected:

    void OnDraw(NkGuiDrawList& dl) override;
    bool OnPointer(const NkPointer &pointer) override
    {
        NkGuiContext &ctx = Gui();

        // Transmettre la position de la souris
        ctx.input.mousePos.x = pointer.x;
        ctx.input.mousePos.y = pointer.y;

        // Transmettre l'état du bouton gauche
        switch (pointer.phase)
        {
            case NkPointerPhase::NK_POINTER_DOWN:
                ctx.input.mouseDown[0] = true;
                break;

            case NkPointerPhase::NK_POINTER_UP:
            case NkPointerPhase::NK_POINTER_CANCEL:
                ctx.input.mouseDown[0] = false;
                break;

            case NkPointerPhase::NK_POINTER_MOVE:
                // On conserve l'état actuel du bouton
                break;

            default:
                break;
        }

        return true;
    }
    
    //Appelee par le kit quand une touche est ENFONCEE.
    // "override" : on remplace la fonction de la classe mere (NkCanvasApp.h)
    bool OnKeyPress(const NkKeyPressEvent& event) override
    {
        NkGuiKey touche; //variable qui recevra la touche traduite
        if (convertirTouche(event.GetKey(), touche)) //GetKey donne la touche du systeme ; on la traduit
           Gui().input.SetKey(touche, true); // on dit a l'interface cette touche est enfoncee 
        return true;
    }
     
   //Appelee par le kit pour tous les evenements
   bool OnEvent(const NkEvent& event) override
   {
       //-----Touche Relache-----
       if (event.Is<NkKeyReleaseEvent>()){
           //on covertit l'evenement general en evenement de relachement pour lire sa Touche
           const NkKeyReleaseEvent& r = static_cast<const NkKeyReleaseEvent&>(event);
           NkGuiKey touche;
           if (convertirTouche (r.GetKey(), touche))  
           Gui().input.SetKey(touche, false); // on dit cette touche est Relachee 
       }
       
       //----TEXTE tape (Lettres, Chiffres, accents)----
       if(event.Is<NkTextInputEvent>()){
           
           const NkTextInputEvent& t = static_cast<const NkTextInputEvent&>(event);
           if (t.IsPrintable()){                       // on ignore les caracteres de controle
               Gui().input.PushChar(t.GetCodepoint()); // on envoie le caractere(code Unicode) au champ de saisie
           }
       }
          return false;
   }  

private:

    bool confirme = false;
    //l'ecran possede un objet de modele a afficher
    carnet livre;
    client& unClient{premier()};
    client& premier(){
        livre.charger("carnet.txt");
        if(livre.clients.empty())
           livre.nouveauClient(1, "TADJUIDJE Rodolph", 0, "");
             return *livre.clients[0];
    }
    //donne un numero id a chaque nouvelle operation
    int prochainIdOperation = 2;
    bool clicDejaTraite = false;
    char montantBuf[16] = "";
    char motifBuf[64] = "";


    bool mesure = true;      //Variable drapeau qui nous fera arreter la mesure.
    int nombre_mesures = 0; //qui donne le nombre de fois mesurees.
    double duree[60] = {0};       //la duree qui Contientles 60 mesures de temps.
    std::chrono::time_point<std::chrono::steady_clock> debut;  //variable pour initialiser le debut de chaque frame.

};



int nkmain(const NkEntryState& etat) {
    return NkCanvasApp::Run<Habeum>(etat);
}


void Habeum::OnDraw(nkgui::NkGuiDrawList &dl)
{
    //On met sur pieds la variable de mesure du debut de la frame, on verifie si on peut mesurer et on mesure si oui.
    if(mesure){
        auto fin = std::chrono::steady_clock::now();
        duree[nombre_mesures] = std::chrono::duration_cast<std::chrono::milliseconds>(fin - debut).count();

        std::ofstream fichier("mesures.txt", std::ios::app);
        fichier<<"mesure "<<std::setw(2)<<std::setfill('0')<<nombre_mesures + 1<<" : "<<duree[nombre_mesures]<<" ms "<<std::endl;
        nombre_mesures++;
        debut = fin;

        //On mesure 60 fois, au de la, on arrete
        if(nombre_mesures == 60){
            fichier<<"\n\n"<<std::endl;
            mesure = false;
            double moyenne = 0;
            for(int i = 0; i < nombre_mesures; i++) moyenne = moyenne + duree[i];
            moyenne = moyenne / 60;
            fichier<<"Moyenne = "<<moyenne<<" ms"<<std::endl;

            //Fermeturedu fichier
            fichier.close();
           
               }
               }

    NkGuiContext &ctx = Gui();

    //autoriser un nouveau clic apres relachement de la souris
    if(!ctx.input.mouseDown[0]) clicDejaTraite = false;

    // Couleurs visibles : alpha = 255 (opaque)
    ctx.theme.button = {45, 55, 90, 255};
    ctx.theme.buttonHover = {40, 120, 220, 255};
    ctx.theme.buttonActive = {20, 80, 160, 255};

    //input Color
    NkColor clair{235, 235, 240, 255};
    //TITRE
    TextAt(ctx, nkgui:: NkVec2{20.f, 15.f}, "HABEUM", clair);


     PanelBackground(ctx, NkRect({20.f, 55.f, 760.f, 105.f}));
     std::string nomClient = "Client : " + unClient.nom;
     TextAt(ctx, nkgui:: NkVec2{38.f, 65.f}, nomClient.c_str(), clair);
     std::string solde = "Solde : " + std::to_string(unClient.solde()) + " FCFA";
     TextAt(ctx, nkgui:: NkVec2{38.f, 95.f}, solde.c_str(), clair);
     std::string nb = "Operations : " + std::to_string(unClient.operations.size());
     TextAt(ctx, nkgui:: NkVec2{38.f, 125.f}, nb.c_str(), clair);

     //Ajout de l'historiques
     PanelBackground(ctx, NkRect({20.f, 175.f, 760.f, 250.f}));
     TextAt(ctx, nkgui:: NkVec2{38.f, 185.f}, "Historique :", clair);
     for (size_t i = 0; i < unClient.operations.size() && i < 8; ++i){

         const operation* op = unClient.operations[i];
         std::string ligne = "#" + std::to_string(op->id) + "  "
                      + op->date + " " + op->heure + "  "
                      + (op->effet() >= 0 ? "Credit   +" : "Remboursement  -")
                      + std::to_string(op->montant);
         if (!op->motif.empty())
             ligne += "  (" + op->motif + ")";

         TextAt(ctx, nkgui::NkVec2{38.f, 215.f + 24.f * (float)i}, ligne.c_str(), clair);
     }
     

     //dessine un champ de saisie
     TextAt(ctx, nkgui::NkVec2{30.f, 442.f}, "Montant", clair);
         InputTextMultiline(ctx, "montant##champ", montantBuf, (int)sizeof(montantBuf),
                            NkRect({120.f, 435.f, 300.f, 30.f}));

         TextAt(ctx, nkgui::NkVec2{30.f, 482.f}, "Motif", clair);
         InputTextMultiline(ctx, "motif##champ", motifBuf, (int)sizeof(motifBuf),
                            NkRect({120.f, 475.f, 300.f, 30.f}));


    if (Button(ctx, "Credit +1000", NkRect({30.f, 520.f, 200.f, 45.f})) && !clicDejaTraite)
        {
            clicDejaTraite = true;
            // L'id passe au constructeur ; la ligne "op->id = ..." est supprimée
            // car c'est maintenant le constructeur qui le fait.
            credit* op = new credit(prochainIdOperation++);
            op->montant = 1000;
            op->motif = "achat";
            unClient.ajouter(op);
            livre.enregistrer("carnet.txt");
        }

        if (Button(ctx, "Rembourser 500", NkRect({250.f, 520.f, 200.f, 45.f})) && !clicDejaTraite)
        {
            clicDejaTraite = true;
            // Même raison : l'id est donné à la création.
            remboursement* op = new remboursement(prochainIdOperation++);
            op->montant = 500;
            unClient.ajouter(op);
            //pour ne rien perdre a la fermeture
            livre.enregistrer("carnet.txt");
        }

}