/////   Ce projet a ete realise par Yassine BENMERAH et Chahine CHOUDAR, etudiants en 1ere annee d'ecole d'ingenieurs a Sup Galilee en specialite informatique   /////

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>

//// Constantes symboliques

#define NOS_STATIONS 304
#define TAILLE_BUFFER 100
#define TEMPS_VOYAGE 1
#define TEMPS_CORRESPONDANCE 5

//// Definition des types structures

typedef struct _station {
  uint32_t id_station;
  uint32_t ligne;
  struct _station * suivant ;
} station_t ;

typedef struct {
  station_t * tete ;
  station_t * queue ;
  uint32_t nb_voisins ;
} liste_t ;

typedef struct {
  liste_t ** stations ;
  uint32_t nb_stations ;
} graphe_t ;

typedef struct {
  station_t * tete ;
  uint32_t taille ;
} pile_t ;

typedef struct {
  pile_t * trajet;
  uint32_t temps;
} sol_t ;

//// Declaration des fonctions

station_t * creer_station(uint32_t, uint32_t);
liste_t * initialiser_liste(void);
graphe_t * initialiser_graphe(uint32_t);
pile_t * initialiser_pile(void);
sol_t * creer_solution(void);
uint32_t associer_ligne(char *);
void ajouter_tete(liste_t *, uint32_t, uint32_t);
void retirer_tete(liste_t *);
void push_pile(pile_t *, uint32_t, uint32_t);
void pop_pile(pile_t *);
void detruire_liste(liste_t *);
void detruire_graphe(graphe_t *);
void detruire_solution(sol_t *);
void detruire_pile(pile_t *);
void recup_donnees(graphe_t *, FILE *);
void afficher_stations(char **);
uint32_t minimum(uint32_t *, uint8_t *, uint32_t);
uint32_t calcul_voyage(station_t *, uint32_t);
void init_plus_court_chemin(graphe_t *, uint32_t *, uint8_t *, station_t *, uint32_t);
sol_t * plus_court_chemin(graphe_t *, uint32_t, uint32_t);
char * retraduction(uint32_t);
void obtenir_noms(char **, FILE *);
void afficher_itineraire(graphe_t *, char **, uint32_t , uint32_t, sol_t *);

//// Definition des fonctions

// Creer une station
station_t * creer_station(uint32_t gare, uint32_t num)
{
  station_t * m = malloc(sizeof(station_t));
  assert(m != NULL);
  m->id_station = gare;
  m->ligne = num;
  m->suivant = NULL;
  return m;
}

// Initialiser liste
liste_t * initialiser_liste(void)
{
  liste_t *l = malloc(sizeof(liste_t));
  assert(l != NULL);
  l->tete = NULL;
  l->queue = NULL;
  l->nb_voisins = 0;
  return l;
}

// Initialiser le tableau de liste
graphe_t * initialiser_graphe(uint32_t dim)
{
  uint32_t i;
  graphe_t * g = malloc(sizeof(graphe_t));
  assert(g != NULL);
  g->stations = malloc(dim*sizeof(liste_t *));
  assert(g->stations != NULL);
  for(i=0; i<dim; i+=1)
  {
      g->stations[i] = initialiser_liste();
  }
  g->nb_stations = dim;
  return g;
}

// Initialiser la structure pile
pile_t * initialiser_pile(void)
{
  pile_t * p = malloc(sizeof(pile_t));
  assert(p != NULL);
  p->tete = NULL;
  p->taille = 0;
  return p;
}

// Initialise la structure solution
sol_t * creer_solution(void)
{
  sol_t * s = malloc(sizeof(sol_t));
  assert(s != NULL);
  s->trajet = initialiser_pile();
  s->temps = 0;
  return s;
}

// Fonction qui associe un entier a une ligne de metro
uint32_t associer_ligne(char * l)
{
  int32_t num;
  // On traite les cas problematiques avec les stations bis
  if (strcmp(l, "3bis") == 0)
    num = -1;
  else if (strcmp(l, "7bis") == 0)
    num = -2;
  else
    num = atoi(l);
  // On prend en compte le decalage qu'entraine les stations bis
  if ((num >= 4) && (num <= 7))
    num += 1 ;
  else if ((num >= 8) && (num <= 14))
    num += 2;
  if (num == -1)
    num = 4;
  if (num == -2)
    num = 9;
  return (uint32_t) num;
}

// Fonction qui ajoute une station en tete de liste
void ajouter_tete(liste_t * l, uint32_t id_gare, uint32_t c)
{
  station_t * g = creer_station(id_gare, c);
  g->suivant = l->tete;
  l->tete = g;
  if (l->nb_voisins <= 0)
    l->queue = g;
  l->nb_voisins += 1;
}

// Fonction qui retire la tete de la liste
void retirer_tete(liste_t * l)
{
  station_t * m = l->tete;
  l->tete = l->tete->suivant;
  free(m);
  l->nb_voisins -= 1;
  if (l->nb_voisins <= 0)
    l->queue = NULL;
}

// Fonction qui insere un maillon sur le sommet de la pile
void push_pile(pile_t * p, uint32_t id_gare, uint32_t id_ligne)
{
  station_t * m = creer_station(id_gare, id_ligne);
  m->suivant = p->tete;
  p->tete = m;
  p->taille += 1;
}

// Fonction qui retire la tete de la pile en le liberant de la memoire
void pop_pile(pile_t * p)
{
  station_t * m = p->tete;
  p->tete = p->tete->suivant;
  free(m);
  p->taille -= 1;
}

// Fonction qui detruit la liste en la liberant de la memoire
void detruire_liste(liste_t * l)
{
  while(l->nb_voisins > 0)
    retirer_tete(l);
  free(l);
}

// Fonction qui detruit le graphe en le liberant de la memoire
void detruire_graphe(graphe_t * gr)
{
  uint32_t j;
  for(j = 0; j < gr->nb_stations; j+=1)
  {
    detruire_liste(gr->stations[j]);
  }
  free(gr->stations);
  free(gr);
}

// Fonction qui detruit la pile en la liberant de la memoire
void detruire_pile(pile_t * p)
{
  while (p->taille > 0)
  {
    pop_pile(p);
  }
  free(p);
}

// Fonction qui detruit la structure solution en la liberant de la memoire
void detruire_solution(sol_t * s)
{
  detruire_pile(s->trajet);
  free(s);
}

// Fonction qui lit un fichier csv d'aretes et stocke les donnees dans un graphe
void recup_donnees(graphe_t * gr, FILE * f)
{
  char lecteur[TAILLE_BUFFER];
  char * origine;
  char * destination;
  char * ligne;
  uint32_t k, v, n; // k est la station d'origine, v la station de destination et n le numero de ligne

  fgets(lecteur, TAILLE_BUFFER, f); // pour ignorer l'en-tete du fichier
  while (fgets(lecteur, TAILLE_BUFFER, f))
  {
    origine = strtok(lecteur, ",");
    k = atoi(origine)-1;
    destination = strtok(NULL, ",");
    v = atoi(destination)-1;
    ligne = strtok(NULL, ",\n");
    n = associer_ligne(ligne);
    ajouter_tete(gr->stations[k], v, n);
  }
}

// Fonction qui affiche le nom des stations et leur identifiant
void afficher_stations(char ** tab)
{
  uint32_t i;
  for (i=0; i<NOS_STATIONS; i+=1)
  {
    printf("%s --> %d\n", tab[i], i+1);
  }
}

// Fonction qui permet de trouver la station non marquee de distance minimale
uint32_t minimum(uint32_t * dist, uint8_t * marques, uint32_t n)
{
    uint32_t indice_min, val_min, i;
    indice_min = 0;
    val_min = UINT32_MAX;
    for (i=1; i<n; i+=1)
    {
      if ((dist[i] < val_min) && (marques[i] == 0))
      {
        indice_min = i;
        val_min = dist[i];
      }
    }
    return indice_min;
}

// Fonction qui calcule le temps pour aller d'une station à un voisin selon la ligne courante
uint32_t calcul_voyage(station_t * ref, uint32_t ligne_actuelle)
{
    if (ligne_actuelle != ref->ligne)
        return TEMPS_VOYAGE + TEMPS_CORRESPONDANCE;
    else
        return TEMPS_VOYAGE;
}

// Fonction qui cherche la station choix dans les voisins de depart et renvoie son numero de ligne 
uint32_t recup_num_ligne(graphe_t * gr, uint32_t depart, uint32_t choix)
{
  station_t * nav;
  nav = gr->stations[depart]->tete;
  while (nav != NULL && nav->id_station != choix)
  {
    nav = nav->suivant;
  }
  if (nav->id_station == choix)
  {
      return nav->ligne;
  }
  else
  {
    perror("Station introuvable !");
    return UINT32_MAX;
  }
}

// Fonction qui effectue l'initialisation de l'algorithme de Dijkstra
void init_plus_court_chemin(graphe_t * gr, uint32_t * dist, uint8_t * marques, station_t * prec, uint32_t depart)
{
  dist[depart] = 0;
  station_t * nav;
  nav = gr->stations[depart]->tete;
  // On suppose qu'il n'y a pas de correspondance a faire pour la gare de depart
  while (nav != NULL)
  {
    dist[nav->id_station] = TEMPS_VOYAGE;
    prec[nav->id_station].id_station = depart;
    prec[nav->id_station].ligne = recup_num_ligne(gr, depart, nav->id_station);
    nav = nav->suivant;
  }
  marques[depart] = 1;
}

// Fonction qui pour deux stations donnees renvoie le temps du plus court chemin et le trajet parcouru 
sol_t * plus_court_chemin(graphe_t * gr, uint32_t depart, uint32_t arrivee)
{
  uint32_t z;
  sol_t * solution = creer_solution();
  uint32_t distances[NOS_STATIONS] ;
  uint8_t est_marque[NOS_STATIONS] = {0};
  for (z=0; z<NOS_STATIONS; z+=1)
  {
    distances[z] = UINT32_MAX;
  }
  // Ici, on se permet de ne pas faire d'allocation dynamique car on ne va pas chainer les maillons entre eux
  station_t predecesseur_opti[NOS_STATIONS]; 
  predecesseur_opti[depart].id_station = UINT32_MAX;
  uint32_t station_choisie, c_temp ;
  station_choisie = depart;
  init_plus_court_chemin(gr, distances, est_marque, predecesseur_opti, depart);  
  station_t * nav;
 
  while (station_choisie != arrivee)
  {
    station_choisie = minimum(distances, est_marque, NOS_STATIONS);
    est_marque[station_choisie] = 1;
    nav = gr->stations[station_choisie]->tete;
     // On met a jour les distances en regardant les voisins de la station choisie
    while (nav != NULL)
    {
      c_temp = calcul_voyage(nav, predecesseur_opti[station_choisie].ligne);
      if ((!est_marque[nav->id_station]) && (distances[nav->id_station] > distances[station_choisie] + c_temp))
      {
        distances[nav->id_station] = distances[station_choisie] + c_temp;
        predecesseur_opti[nav->id_station].id_station = station_choisie;
        predecesseur_opti[nav->id_station].ligne = recup_num_ligne(gr, station_choisie, nav->id_station);
      }
      nav = nav->suivant;
    }
  }
  solution->temps = distances[arrivee];
  // Reconstitution du trajet
  push_pile(solution->trajet, arrivee, predecesseur_opti[arrivee].ligne);
  uint32_t avant;
  avant = arrivee;
  while (avant != depart)
  {
    push_pile(solution->trajet, predecesseur_opti[avant].id_station, predecesseur_opti[avant].id_station);
    avant = predecesseur_opti[avant].id_station;
  }
  return solution;
}

// Fonction qui restitue a un entier sa ligne sous forme de string
char * retraduction(uint32_t num)
{
  switch (num) {
    case (1):
      return "1";
    case(2):
      return "2";
    case(3):
      return "3";
    case(4):
      return "3bis";
    case(5):
      return "4";
    case(6):
      return "5";
    case(7):
      return "6";
    case(8):
      return "7";
    case(9):
      return "7bis";
    case(10):
      return "8";
    case(11):
      return "9";
    case(12):
      return "10";
    case(13):
      return "11";
    case(14):
      return "12";
    case(15):
      return "13";
    case(16):
      return "14";
    default:
      return "0";
  }
}

// Fonction qui lit un fichier csv contenant le nom des stations et les stocke dans un tableau de string
void obtenir_noms(char ** tab, FILE * f)
{
  char gare[TAILLE_BUFFER];
  char * champ_nom;
  char * champ_id;
  uint32_t indice;
  if (!fgets(gare, TAILLE_BUFFER, f))
  {
    printf("Fichier vide\n");
    return;
  }
  while (fgets(gare, TAILLE_BUFFER, f))
  {
    champ_nom = strtok(gare, ",");
    champ_id = strtok(NULL, ",\n");
    indice = atoi(champ_id)-1;
    tab[indice] = malloc(strlen(champ_nom) + 1);
    assert(tab[indice] != 0);
    strcpy(tab[indice], champ_nom);
  }
}

// Fonction qui permet d'afficher la solution du plus court chemin entre deux stations
void afficher_itineraire(graphe_t *gr, char **traductions, uint32_t depart, uint32_t arrivee, sol_t *soluce)
{
  ++depart;
  ++arrivee;

  if (soluce == NULL || soluce->trajet == NULL || soluce->trajet->tete == NULL)
  {
    printf("Aucun itinéraire à afficher.\n");
    return;
  }

  printf("============================\n\n");
  printf("Numéro de la station de départ : %u\n", depart);
  printf("Numéro de la station d'arrivée : %u\n\n", arrivee);
  printf("Vous avez choisi : départ = %u (%s), arrivée = %u (%s)\n\n", depart, traductions[depart-1], arrivee, traductions[arrivee-1]);
  printf("=== Résultat ===\n");
  printf("Temps total : %u minutes\n", soluce->temps);
  printf("Itinéraire :\n");

  station_t * nav = soluce->trajet->tete;
  printf("  Départ : %s (%u)\n", traductions[nav->id_station], nav->id_station + 1);

  uint32_t a, b, c, ligne_courante; // numeros de stations et ligne courante
  uint32_t ligne_ab, ligne_bc; // lignes a comparer pour voir si correspondance ou non
  
  // On cherche la ligne de depart
  if (nav->suivant != NULL)
  {
    a = nav->id_station;
    b = nav->suivant->id_station;
    ligne_courante = recup_num_ligne(gr, a, b);
    if (ligne_courante != UINT32_MAX)
      printf("  Prendre la ligne %s\n", retraduction(ligne_courante));
  }
  
  // On affiche les stations parcourues
  while (nav->suivant != NULL)
  {
    a = nav->id_station;
    b = nav->suivant->id_station;
    ligne_ab = recup_num_ligne(gr, a, b);

    printf("  -> %s (%u)\n", traductions[b], b + 1);

    // Gestion des correspondances
    if (nav->suivant->suivant != NULL)
    {
      c = nav->suivant->suivant->id_station;
      ligne_bc = recup_num_ligne(gr, b, c);

      if (ligne_ab != ligne_bc)
        printf("  Correspondance à %s : ligne %s\n", traductions[b], retraduction(ligne_bc));
    }
    nav = nav->suivant;
  }
  printf("Arrivée.\n");
}

//// Programme principal

int main(void)
{
  // Ouverture des fichiers
  FILE * f1 = fopen("Metro Paris Data - Stations.csv", "r");
  if (!f1) { perror("pblm_chargement_station"); return EXIT_FAILURE; }
  FILE * f2 = fopen("Metro Paris Data - Aretes.csv", "r");
  if (!f2) { perror("pblm_chargement_aretes"); return EXIT_FAILURE; }

  // On recupere le nom des stations et on les affiche
  char * traductions[NOS_STATIONS];
  obtenir_noms(traductions, f1);
  afficher_stations(traductions);

  // On demande a l'utilisateur d'entrer les stations
  uint32_t depart, arrivee;
  printf("Entrez le numero de la station de depart : ");
  scanf("%u", &depart);
  printf("Entrez le numero de la station d'arrivee : ");
  scanf("%u", &arrivee);
  if (depart == arrivee)
  {
    printf("Bravo, la station de depart est la station d'arrivee.\n");
    printf("Inutile de chercher plus complique, vous avez atteint votre destination en 0 minute\n");
    return EXIT_SUCCESS;
  }
  --depart; // on decremente pour creer une compatibilite avec le jeu d'indices
  --arrivee; // idem

  // On stocke les donnees dans un graphe
  graphe_t * graphe = initialiser_graphe(NOS_STATIONS);
  recup_donnees(graphe, f2);

  // Recherche du plus court chemin et affichage de la solution
  sol_t * soluce = plus_court_chemin(graphe, depart, arrivee);
  afficher_itineraire(graphe, traductions, depart, arrivee, soluce);

  // Liberation memoire et fermeture des fichiers
  uint32_t i;
  for (i=0; i<NOS_STATIONS; i+=1)
  {
    free(traductions[i]);
  }

  detruire_solution(soluce);
  detruire_graphe(graphe);
  fclose(f1);
  fclose(f2);
  return EXIT_SUCCESS;
}
