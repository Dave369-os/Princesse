<<<<<<< HEAD
## Semaine 2 
La mesure du temps entre les frames a ete complexe, car il etait impossible de savoir ou mettre les varibles de detection de temps, il etai auss complique de ranger les variables de mesures. Il nous a ete conseille par **Meta  AI** de mesurer 60 fois entre des frames successifs car les premieres frames sont souvent lentes a cause du demarage de l'ordinateur,
=======
#include <chrono>
#include <cstdio>

double maintenant()
{
    using namespace std::chrono;
    auto t = steady_clock::now().time_since_epoch();
    return duration<double>(t).count();     // en secondes
}

int main()
{
    // 1) La boucle seule
    long long total = 0;
    double debut = maintenant();
    for (long long i = 1; i <= 1000000; i++)
        total += i;
    double fin = maintenant();
    printf("total = %lld\n", total);
    printf("duree boucle = %.9f s\n", fin - debut);

    // 2) Cinq printf mesures, durees affichees apres
    double durees[5];
    for (int k = 0; k < 5; k++)
    {
        double d = maintenant();
        printf("ligne courte\n");
        double f = maintenant();
        durees[k] = f - d;
    }
    for (int k = 0; k < 5; k++)
        printf("printf %d : %.9f s\n", k + 1, durees[k]);
    return 0;
}
>>>>>>> ad1992a (Exo 8 : mesures Debug)
