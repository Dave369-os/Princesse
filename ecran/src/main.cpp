#include "NKWindow/NKMain.h"
#include "NKCanvas/App/NkCanvasGuiApp.h"
#include "NKGui/Widgets/NkGuiWidgets.h"
#include <chrono>
#include "modele.h"
#include <string>
#include <fstream>

using namespace nkentseu;
using namespace nkentseu::renderer;
using namespace nkentseu::nkgui;



class Habeum : public NkCanvasGuiApp {

public:

    Habeum() {
        Config().title = "HABEUM";
        Config().width = 800;
        Config().height = 600;
        Config().resizable = true;
        Config().clearColor = NkColor2D{25, 28, 40, 255};
        // on met une operation de 1000 dans ls modele pour voir l'operation a afficher
        unClient.nom = "Rodolph";
        credit* c = new credit();
        c->id = 1;
        c->montant = 1000;
        unClient.ajouter(c);
        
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

private:

    bool confirme = false;
    //l'ecran possede un objet de modele a afficher
    client unClient;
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
    //if(mesure)  debut = std::chrono::steady_clock::now();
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
                      +(op->effet() >= 0 ? "Credit   +" : "remboursement  -")
                      +std::to_string(op->montant);
                      
     TextAt(ctx, nkgui:: NkVec2{38.f, 215.f + 24.f * (float)i}, ligne.c_str() , clair);             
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
            credit* op = new credit();
            op->id = prochainIdOperation++;
            op->montant = 1000;
            op->motif = "achat";
            unClient.ajouter(op);
        }

        if (Button(ctx, "Rembourser 500", NkRect({250.f, 520.f, 200.f, 45.f})) && !clicDejaTraite)
        {
            clicDejaTraite = true;
            remboursement* op = new remboursement();
            op->id = prochainIdOperation++;
            op->montant = 500;
            unClient.ajouter(op);
        }
        
       

}