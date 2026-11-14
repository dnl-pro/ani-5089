#ifndef ACTIONS_H
#define ACTIONS_H

// Etat d'une action pour une image : trois champs.
//   courant : vrai si l'action est tenue (niveau)
//   modifie : vrai si courant a bascule depuis la synchronisation precedente
//   actif   : vrai si une source materielle est liee a l'action
struct EtatAction {
    bool courant = false;
    bool modifie = false;
    bool actif = false;
};

// Un petit systeme d'actions : on declare des actions, chacune liee ou non a
// une cle materielle, puis on synchronise une fois par image.
class SystemeActions {
public:
    static constexpr int MaxActions = 8;

    // Declare une action. cle < 0 : rien n'est lie a cette action.
    // Renvoie son indice, ou -1 si le systeme est plein.
    int Declarer(const char* nom, int cle) {
        if (mNombre >= MaxActions) {
            return -1;
        }
        mNoms[mNombre] = nom;
        mCles[mNombre] = cle;
        mEtats[mNombre] = EtatAction();
        return mNombre++;
    }

    // A appeler une fois par image. cles[i] dit si la cle i est enfoncee.
    void Synchroniser(const bool* cles, int nombreDeCles) {
        for (int i = 0; i < mNombre; ++i) {
            const bool lie = mCles[i] >= 0 && mCles[i] < nombreDeCles;
            const bool enfoncee = lie && cles[mCles[i]];

            const bool avant = mEtats[i].courant;
            // Une action inactive rend courant faux, comme un bouton relache.
            mEtats[i].actif = lie;
            mEtats[i].courant = lie && enfoncee;
            // modifie se calcule sur courant, pas sur la cle.
            mEtats[i].modifie = mEtats[i].courant != avant;
        }
    }

    int Nombre() const { return mNombre; }
    const char* Nom(int i) const { return mNoms[i]; }
    const EtatAction& Etat(int i) const { return mEtats[i]; }

private:
    const char* mNoms[MaxActions] = {};
    int mCles[MaxActions] = {};
    EtatAction mEtats[MaxActions];
    int mNombre = 0;
};

#endif
