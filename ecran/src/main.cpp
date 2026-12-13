#include "NKWindow/NKMain.h"
#include "NKCanvas/App/NkCanvasGuiApp.h"
#include "NKGui/Widgets/NkGuiWidgets.h"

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
        Config().clearColor = NkColor2D{200, 200, 200, 255};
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
};



int nkmain(const NkEntryState& etat) {
    return NkCanvasApp::Run<Habeum>(etat);
}




void Habeum::OnDraw(nkgui::NkGuiDrawList &dl)
{
    NkGuiContext &ctx = Gui();

    // Couleurs visibles : alpha = 255 (opaque)
    ctx.theme.button = {60, 60, 70, 255};
    ctx.theme.buttonHover = {40, 120, 220, 255};
    ctx.theme.buttonActive = {20, 80, 160, 255};



    // Détection du clic
    bool clique = Button(
        ctx,
        "Confirmer",
        NkRect({600.f, 535.f, 180.f, 45.f})
    );

    // Vérification du clic
    if (clique)
    {
        TextAt(ctx, nkgui::NkVec2{40.f, 160.f},
               "CLIC DETECTE !");
    }


}