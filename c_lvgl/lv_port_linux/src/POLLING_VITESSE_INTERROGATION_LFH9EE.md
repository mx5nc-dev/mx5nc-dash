# Vitesse d'interrogation du calculateur LFH9EE : modes 01 / 22 / 23, écoute passive, blocs mémoire

Étude de la vitesse à laquelle on peut interroger l'ECU (Renesas SH7058, ROM `lfh9ee` / `iter6_correctionKR_VCT_KS`) par CAN/OBD, avec :
- un modèle de temps déduit de la ROM ;
- des valeurs typiques par mode ;
- la synthèse de ce qu'on peut obtenir **en écoute passive** du bus ;
- une proposition de **regroupement en blocs mémoire mode 23**, avec décodage dans le programme.

Base : `vars.c` (51 variables pollées), `thread_can.c` (logique d'interrogation), le log `record_20261120-100825.csv`, [CAN_BUS_LFH9EE.md](CAN_BUS_LFH9EE.md), [KWP2000_LFH9EE.md](KWP2000_LFH9EE.md), [PID_DID_LISTE_LFH9EE.md](PID_DID_LISTE_LFH9EE.md), [MX5NC.dbc](MX5NC.dbc), et la décompilation Ghidra de `iter6_correctionKR_VCT_KS.bin`.

Niveaux de preuve : ✅ prouvé (ROM ou mesure) · 🟡 déduit · ⚪ non prouvé / à mesurer.

---

## 0. Résumé

1. **Le ≈ 10 Hz actuel est limité par votre programme, pas par le calculateur ni par le bus.** `thread_can.c` envoie les requêtes mode 01/22 « à l'aveugle » avec un `usleep` fixe après chacune (1,3 ms en mode 01, 3 ms en mode 22 et 23), plus 3 ms par balayage et une seule requête mode 23 en vol à la fois. Ce modèle reproduit le cycle mesuré (≈ 98 ms ⇒ 10,2 Hz, §4.2) ✅.
2. **Mode 01 et mode 22 = même mécanisme** (une seule table, un seul identifiant par requête) ✅ : 1 à 2 octets utiles par aller-retour. Le mode 23 lit **jusqu'à 128 octets par passage de tâche** ✅ ; votre code n'en lit que 4 (réponse en trame simple, sans écho d'adresse ✅).
3. **Gain le plus rentable (sans changer de mode)** : supprimer les `usleep` fixes et réparer le mode 23. Avec les périodes cibles du §9.3 (10 Hz pour tout ce qui est rapide, 5 à 0,25 Hz pour le reste), le thread d'émission n'est occupé qu'à ≈ 37 % si le calculateur répond en ≈ 0,5 ms : **le 10 Hz par variable est tenable avec ou sans blocs**. Les **blocs mode 23** n'améliorent pas la vitesse si l'ECU est rapide ; ils apportent la **cohérence temporelle** des valeurs d'un bloc (§9.0, §9.4).
4. **PID 0x46 (température ambiante) et 0x2F : refusés par défaut par la ROM** (NRC 0x31) ✅ → votre `AAT` ne répond jamais : inutile de le poller.
5. **Aucun mode « streaming » prouvé** : les services 0x26 et 0x3B existent mais ne sont pas un push périodique (§6). Le seul « streaming » réel est l'**écoute passive** des trames émises par le calculateur et par le DSC (§7) : RPM, vitesse, pédale, couples, ECT, IAT, avance, charge, régulateur, vitesses de roues. Votre filtre CAN RX ne laisse aujourd'hui passer que `0x7E8` et la Spartan : il suffit d'ajouter des filtres (§8).
6. ⚠️ Ma borne ROM « 1 requête par passage de 8 ms » est **contredite par vos données** (§4.5) : le calculateur répond à ≈ 210–280 requêtes/s (RPM, MAF, Lambda, FUEL_PW ≈ 1 réponse par balayage, requêtes espacées de 1,3–3 ms). La cadence réelle des handlers diagnostic est donc plus rapide que ce que j'avais déduit du scheduler ; ce point est à revoir côté ROM et à mesurer (§10).
7. ⚠️ **Constat sur votre log** : les variables mode 23 (KS_*, TQ_*…) ne sont rafraîchies que **par salves toutes les ≈ 1,8 s (≈ 0,5 Hz)**, pas à 10 Hz (§4.4). Cause probable : une requête mode 23 sans réponse déclenche les temporisations de 100 + 500 + 250 ms de `thread_can.c`. C'est la première chose à réparer (§8 A1). Les variables non-CAN (Spartan, GPS, IMU) n'entrent pas dans ce débit ; le log est cadencé par une horloge régulière (≈ 10,5 ms).

---

## 1. Modèle de temps côté ECU

### 1.1 Bus CAN ✅

| Élément | Valeur | Preuve |
|---|---|---|
| Débit | 500 kbit/s | HCAN `BCR1 = 0xE320`, `BCR0 = 1` → 20 tq/bit à Pφ = 20 MHz |
| Trame 8 octets standard | ≈ 111 bits = **0,22 ms** (≈ 0,27 ms avec bit-stuffing pire cas) | calcul |
| Aller-retour simple (requête + réponse 1 trame) | ≈ **0,45 ms** de bus | 2 trames |

### 1.2 Cadencement de la tâche diagnostic ✅/🟡

- `CMT1` : `CMCOR1 = 0x9C3` (+1 = 2500), horloge Pφ/8 = 2,5 MHz → **tick 1,000 ms** ✅.
- `CMT1_SubTickScheduler_DispatchRTOSGroup1` (`0x706E`) appelle `callback[0]` à chaque tick ; pour les ticks impairs, le premier bit à 1 du compteur choisit le callback suivant : `callback[2]` (tâche 9 = `TASK_CAN_Diagnostic`) tombe sur `compteur % 8 == 5` → **toutes les 8 ms** 🟡 (lecture de la logique du scheduler ; **contredit par le log**, voir §4.5 : les débits observés exigent des passages plus fréquents ou plusieurs requêtes par passage. Cette lecture du scheduler est donc à revoir).
- La tâche 9 (priorité 2) exécute `ECU_CANBus_PeriodicDispatcher` (`0x17552`), qui appelle dans cet ordre les handlers de services : timeouts 3B/27/28/32, Svc24, Svc26, **Svc23**, **Service22_Task**, Svc21, Svc3B, Svc2F, Svc12, Svc18, Svc2E ✅. Les handlers ne sont appelés **que** depuis ce dispatcher ✅.
- Le scheduler d'**émission** des trames périodiques (`CAN_TaskScheduler`, `0x13082`) est appelé depuis `ECU_TaskDispatcher_PeriodicMain` (`0x1AA86`, paramètre 2, compteur en attente plafonné à 10) ; sa période exacte n'est **pas établie** ⚪.

### 1.3 Pile ISO-TP ✅

- Réception : `ISOTP_FrameType_Dispatcher` (`0x8DB78`) → un seul contexte de réception ; émission via `ISOTP_TX_SendFrame_0x7E8` (`0x8DEC2`).
- Timeouts : N_Cr 150 ms, attente « FC wait » 75 ms. Le calculateur respecte le `STmin`/`BS` envoyés par l'outil dans le Flow Control → **envoyer `BS = 0`, `STmin = 0`**.
- Découpage : Single Frame ≤ 7 octets utiles ; sinon First Frame (6 octets) puis Consecutive Frames de 7 octets.

### 1.4 Mode 01/22 : un identifiant par requête ✅

- Une seule table `ROM_Svc22_DID_DispatchTable` (`0x83C54`, 148 entrées × 16 octets) sert les modes 01 et 22 : 40 identifiants < 0x100 (PID) et 108 DID.
- `OBD_Svc22_ProcessRequest` (`0x812AC`) traite **un seul identifiant** par requête (DID en `0xFFFF925A`, état en `0xFFFF925C`).
- Borne ROM déduite : ≈ 1 requête mode 01/22 par passage de tâche → ≈ 125 requêtes/s si la tâche est à 8 ms 🟡. ⚠️ Le log montre ≈ 210–280 requêtes/s traitées (§4.5) : cette borne est **fausse ou pessimiste** ; la valeur fiable est la mesure.
- ⚪ Non testé : requête mode 01 multi-PID (`01 0C 0D`) ou mode 22 multi-DID. Au vu du code, peu probable que ça marche ; test simple à faire (§10).

### 1.5 Mode 23 : jusqu'à 128 octets par passage ✅

- `OBD_Svc23_ReadMemByAddr_Handler` (`0x7F74C`) : adresses début `0xFFFF9240` / fin `0xFFFF9244` (32 bits) ; copie **au plus 128 octets (0x80) par passage** du dispatcher.
- Donc 1 bloc ≤ 128 octets = 1 passage ; 1024 octets ≈ 8 passages 🟡 (durée d'un passage non établie, §4.5).
- Débit ROM max : 128 octets par passage ; en supposant 8 ms ≈ **16 ko/s** 🟡 (contre ≤ 2 octets utiles par requête en modes 01/22).
- Pas de masque de permission vu dans ce handler ✅ (contrairement au mode 22, §5).
- `OBD_Svc23_AdjustReadAddress` (`0x7F8E0`) traduit les adresses `0x80000080`–`0x80000100`.
- État du mode 23 (`g_bSvc23_Mode` `0xFFFF9254`, `g_bSvc23_Lock` `0xFFFF9255`) distinct de celui du service 22 ✅ ; entrelacer 22 et 23 est peut-être possible ⚪.

---

## 2. Coût en trames CAN selon la taille d'un bloc mode 23

Hypothèse : réponse = `63` + N octets (l'écho éventuel de l'adresse ajoute 1 à 5 octets, ⚪), trames de 8 octets, 1 requête SF + FC de l'outil si la réponse est multi-trames. Les trames sont comptées sur le bus, temps = 0,222 ms/trame (calcul).

| Octets lus N | Trames réponse | Trames totales (req + rép + FC) | Temps de bus | Passages ROM (128 o) |
|---|---|---|---|---|
| 4 | 1 (SF) | 2 | 0,44 ms | 1 |
| 7 | 2 | 4 | 0,89 ms | 1 |
| 20 | 4 | 6 | 1,33 ms | 1 |
| 60 | 9 | 11 | 2,44 ms | 1 |
| 100 | 15 | 17 | 3,8 ms | 1 |
| 128 | 19 | 21 | 4,7 ms | 1 |
| 1024 | 147 | 149 | 33 ms | 8 (≈ 64 ms) |

Lecture : lire 128 octets coûte ≈ 10 aller-retours simples en bus, mais **un seul** passage ECU. Si le goulot est le passage ECU (hypothèse ROM), le bloc gagne ; si c'est le bus (charge déjà élevée), le gain se limite à l'économie de requêtes.

---

## 3. Valeurs typiques par mode

| Mode | Octets utiles / requête | Bus / requête | Borne ROM 🟡 (pessimiste, §4.5) | Observé dans le log | Octets utiles/s (observé) |
|---|---|---|---|---|---|
| 01 (PID) | 1 à 4 (typ. 1–2) | ≈ 0,45 ms | ≈ 125 req/s | requêtes espacées de 1,3 ms, ≈ 100 % de réponses (g1) ✅ | jusqu'à ≈ 10 Hz × 11 variables (limité par le programme) |
| 22 (DID) | 1 à 7 (typ. 2) | ≈ 0,45 ms (SF) | idem mode 01 (même table) | espacées de 3 ms, ≈ 100 % de réponses (g1) ✅ | idem |
| 23, 4 octets | 4 | ≈ 0,45 ms | 1 passage / 8 ms | ⚠️ salves ≈ 0,5 Hz (§4.4) | ≈ 2 o/s par variable (au lieu de 40) |
| 23, bloc 64–128 octets | 64–128 | 2,5–4,7 ms | 1 passage / 8 ms | non mesuré | borne ROM 8–16 ko/s 🟡 |

Temps de cycle indicatif pour N requêtes séquentielles (réponse attendue avant la suivante) : `T ≈ N × t_req`. La latence réelle `t_req` du calculateur est **inconnue** ⚪ ; elle est comprise entre ≈ 0,5 ms (bus + traitement immédiat) et 8 ms (borne ROM pessimiste). Les estimations du §9.4 sont donc données pour plusieurs valeurs.

---

## 4. Ce que fait votre programme aujourd'hui

### 4.1 Contenu de `vars.c`

- **18 variables mode 01** : RPM, VSS, ECT, IAT, MAP, CAT11, AAT, MAF, LOAD_CALC, LOAD_ABS, FUELSYS, STFT, LTFT, EQ_RAT11, EQ_RAT_DSD, SPARKADV, TP, VPWR.
- **19 variables mode 22** : IDLE, MAFV, FUEL_PW, KNOCKR, ETC_DSD, ETC_ACT, APP, VT_ACT, VT_ACT_ERR, SCCS_V (0xA216), SW1–SW7, DTC_CNT, DTC_CNTD.
- **14 variables mode 23** (4 octets chacune) : LOAD_U, KS_MAG, KS_EMA, KS_BG, KS_THR, VCT_ACT, VCT_DES, VSS_RL, VSS_RR, IPW_TIPIN, TQ_DRIVER, TQ_FINAL, DSC_LIMIT, DSC_REQ.
- `sample_group` ∈ {1, 2, 3, 8} : voir §4.2 pour le fonctionnement exact (`thread_can.c`).
- Variables **hors bus de diagnostic** (donc sans influence sur le débit ECU) : Spartan 3 (trame CAN `0x400`, poussée ≈ 50 Hz), seconde sonde large bande via `/dev/ttyPI`, GPS (`gpsd`), IMU WT901C (`/dev/ttyAccelero`, ≈ 10 Hz), variables calculées (`update_calculated_values`) et bits dérivés de SW1–SW7. Le log est écrit sur une **horloge régulière** (pas de 10,3–10,6 ms, médiane 10,55 ms, max 21,8 ms ✅ mesuré) : sa cadence est indépendante des sources, elle ne perturbe donc pas la mesure des taux de mise à jour ci-dessous.

### 4.2 Comment `thread_can.c` interroge aujourd'hui ✅ (lu dans le code)

| Élément | Comportement |
|---|---|
| Boucle d'émission (`thread_can_tx`) | balayage de toutes les variables dans l'ordre de `vars.c` ; `sample_group` = compteur 0..7 (modulo **8**, pas 24) : une variable de groupe *g* est émise quand `compteur % g == 0` |
| Mode 01 | trame `02 01 PID`, envoyée **sans attendre la réponse**, puis `usleep(1300)` |
| Mode 22 | trame `03 22 DID_H DID_L`, envoyée sans attendre, puis `usleep(3000)` |
| Mode 23 | trame `07 23 A3 A2 A1 A0 00 04` (adresse 32 bits, longueur 4) ; **une seule requête en vol** : attend la réponse (`pthread_cond_timedwait` 100 ms), puis `usleep(3000)` |
| Fin de balayage | `usleep(3000)` |
| Réponse mode 23 attendue | `05 63 d0 d1 d2 d3` : **trame simple, sans écho d'adresse** ✅ (donc la réponse est associée à la requête uniquement par « la seule requête en attente ») |
| Garde-fous mode 23 | requête en attente expirée après **500 ms** ; ensuite **mode 23 muet 250 ms** (`MODE23_RECOVERY_MS`) |
| DTC (`dtc_tx_poll`) | si un échange DTC est actif, la variable est sautée et `usleep(5000)` (code non fourni) |
| Réception (`thread_can`) | filtre CAN RX = `0x7E8` + Spartan `0x400` uniquement ; une trame de réponse mode 01/22 doit tenir en **une trame simple** ; `update_calculated_values()` à chaque trame |

Modèle de durée d'un balayage (somme des `usleep` + attente des réponses mode 23, durée de l'aller-retour mode 23 notée *r*) :

| Compteur | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | Moyenne |
|---|---|---|---|---|---|---|---|---|---|
| Requêtes émises | 51 | 32 | 42 | 36 | 42 | 32 | 46 | 32 | 39,1 |
| Durée (*r* = 0) | 125 ms | 80 | 107 | 89 | 107 | 80 | 116 | 80 | **98 ms** |
| Durée (*r* = 1 ms) | 139 ms | 91 | 120 | 101 | 120 | 91 | 130 | 91 | 110 ms |

⇒ une variable de groupe 1 est demandée **≈ 9–10 fois par seconde**, quelle que soit la vitesse de réponse du calculateur : c'est la limite du programme ✅ (le log donne 9,7 à 10,7 changements/s pour RPM, MAF, Lambda, FUEL_PW).

### 4.3 Mesures sur le log `record_20261120-100825.csv` (1014 s, 95 794 lignes)

Taux de changement de valeur par variable (borne basse du taux de réponse) et écart médian entre deux changements :

| Variable (mode, groupe) | Changements/s | Écart médian | Lecture |
|---|---|---|---|
| RPM (01, g1) | 9,7 | 74 ms | ≈ 1 réponse par balayage |
| MAF (01, g1) | 10,4 | 74 ms | idem |
| Lambda (01, g1) | 10,7 | 74 ms | idem |
| FUEL_PW (22, g1) | 9,2 | 74 ms | idem |
| VPWR (01, g3) | 4,1 | 211 ms | ≈ 10 Hz / 3 + dérive |
| **KS_MAG, KS_BG, KS_THR, KS_EMA, TQ_DRIVER, TQ_FINAL (23, g1)** | **0,48** | **1,77 s** | ⚠️ voir ci-dessous |
| VCT_ACT / LOAD_U (23, g1) | 0,42 / 1,13 | 1,8 s / 0,8 s | valeurs peu variables, mêmes salves |
| DSC_LIMIT = 55534, DSC_REQ = −1000, IPW_TIPIN = 0 | 0 | — | constantes (55534 = 55535 − 1 = « pas de limite » du DSC ✅) |
| ECT / IAT (01, g8) | 0,08 / 0,05 | 8 s | moteur au ralenti, valeurs stables |
| AAT (01, g8) | jamais mis à jour | — | refusé par la ROM (§5) |

L'histogramme des écarts RPM/MAF/Lambda est **bimodal** : 40–100 ms (balayages courts, 80–107 ms) puis 120–200 ms (≈ 25 %). Les écarts longs sont cohérents avec les balayages lourds du modèle (125–140 ms) et avec les blocages de 100 ms de l'attente mode 23 (voir ci-dessous).

### 4.4 ⚠️ Constat : les variables mode 23 sont mises à jour en salves, ≈ 0,5 Hz au lieu de ≈ 10 Hz

- KS_MAG, KS_BG, KS_THR, KS_EMA, TQ_DRIVER, TQ_FINAL changent **aux mêmes instants** (0,23 s ; 1,22 s ; 5,34 s ; 8,02 s ; 10,7 s ; 12,4 s…), à ≈ 10–50 ms d'écart entre elles, puis plus rien pendant 1 à 4 s. Des grandeurs physiquement indépendantes (cliquetis, couple) ne peuvent pas changer simultanément : c'est le **mécanisme d'interrogation** qui les rafraîchit par salves ✅ (mesure).
- Cause probable 🟡 : une requête mode 23 reste sans réponse → l'attente de 100 ms bloque le thread d'émission (ce qui explique les écarts de 120–200 ms des autres variables), la requête reste « en attente » jusqu'à 500 ms (les suivantes sont ignorées), puis 250 ms de silence. Ce cycle dure ≈ 0,85 s + un balayage ≈ 1 s, ce qui correspond au plus petit écart observé (1,0 s).
- Quelle requête est perdue ? ⚪ inconnu. Candidates : une requête mode 23 arrivant juste après une requête mode 22 envoyée 3 ms plus tôt (le calculateur n'a qu'**un seul contexte de réception ISO-TP** ✅, §1.3), ou une adresse particulière. **Test immédiat** : activer `acquisition_debug_is_enabled()` : le programme écrit déjà `CAN23 timeout <nom>` ou `CAN23 rejected <nom> NRC=0x..` sur stderr.
- Conséquence : le débit mode 23 réel est **≈ 20 fois inférieur** à celui attendu. Ce n'est pas une limite du calculateur.

### 4.5 Le « paradoxe » du débit : révisé

- Mon estimation précédente (≈ 410 requêtes/s) supposait que les 39 requêtes de chaque balayage recevaient une réponse. Ce n'est pas le cas pour le mode 23 (§4.4). Hors mode 23, le programme émet ≈ 27,7 requêtes mode 01/22 par balayage de ≈ 100–130 ms, soit **≈ 210–280 requêtes/s** auxquelles le calculateur répond (RPM, MAF, Lambda, FUEL_PW à ≈ 10 Hz ≈ 1 réponse par balayage ✅).
- Cela reste **environ 2 fois la borne** que j'avais déduite de la ROM (≈ 125 requêtes/s pour un passage de tâche toutes les 8 ms). La cadence réelle des handlers diagnostic est donc plus rapide, ou les requêtes de mode 01/22 sont traitées plusieurs par passage 🟡 ; le point reste ouvert côté ROM (voir §11).
- Les variables non-CAN (Spartan, GPS, IMU, variables calculées) ne participent pas à ce débit ✅.

### 4.6 Anomalies à corriger dans `vars.c` / `thread_can.c`

- Mode 23 : un seul échec bloque le thread d'émission 100 ms et coupe tout le mode 23 pendant ≈ 750 ms (§4.4).
- Une réponse mode 23 de plus de 6 octets (First Frame) n'est pas reconnue (`data[0] != 5`) et aucun Flow Control n'est envoyé : indispensable pour les blocs (§9).
- Le filtre RX n'accepte que `0x7E8` et `0x400` : les trames passives (§7) sont aujourd'hui ignorées.

- `AAT` (PID 0x46) : jamais répondu (§5) → supprimer ou ignorer.
- Seuils du régulateur : `vars.c` utilise 0,55 / 2,10 / 3,65 / 4,60 V ; la ROM utilise 0,55 / 2,05 / 3,60 / 4,55 V ([CRUISE_CONTROL_LFH9EE.md](CRUISE_CONTROL_LFH9EE.md)). Écart de 50 mV, sans conséquence si l'affichage tolère ; à aligner sur la ROM sinon.

---

## 5. Permissions du service 22 / 01 ✅

Chaque entrée de la table (`0x83C54`) porte un masque u16 (offset +4). Une entrée est autorisée si `masque & g_wOBD_SecurityAccessMask ≠ 0`. Le masque (`0xFFFF958C`) vaut par défaut `ROM[0xDE17C] = 0x0100` (ou `0xFFFD` si `0xFFFF91A6 == 1`, via `FUN_00085634`).

**Refusés par défaut (NRC 0x31)** : DID `0xFF10/11/20/21/23/24/28/29/30/33/34/40–43/50/51/60`, `0x176B`, `0x179A`, `0x17F4–0x17FA`, `0xC900–0xC90F/C912/C913`, et les PID **0x2F** (niveau carburant) et **0x46** (température ambiante).

Tous les autres identifiants de votre `vars.c` sont autorisés (masques 0xFFF8, 0xFFC0, 0xFDF8, 0xFDC0, 0xFD40). Le niveau de carburant est disponible en passif (trame `0x430`, §7) ou en mode 23 (`0xFFFF8E44`, float %).

---

## 6. Streaming côté ECU : services 0x26 et 0x3B ⚪

| Service | Fonction ROM | Constat (décompilation iter6) | Conclusion |
|---|---|---|---|
| 0x26 | `OBD_Svc26_Handler` (`0x7ECEA`) | Sous verrou, incrémente un compteur 16 bits (`0xFFFF921E`) tant que l'état `0xFFFF9220 == 1` et que le compteur < 0xFFFF : c'est un **temporisateur**, pas un réglage de cadence. | Pas de streaming |
| 0x3B | `OBD_Svc3B_ReadDataStream_Handler` (`0x7D5B0`) | Machine à états pilotée par une table de 12 octets/entrée (`0x838A0`), un verrou et des timeouts, répond une fois puis retourne à l'état 0. En KWP2000, 0x3B est normalement *WriteDataByLocalIdentifier* : le nom « ReadDataStream » est probablement trompeur. | Pas de push périodique démontré |

Aucun service ne fait émettre au calculateur un flux périodique de variables choisies. Le « streaming » possible est donc :
1. l'**écoute passive** des trames que l'ECU émet de toute façon (§7) ;
2. des requêtes mode 23 en gros blocs, enchaînées le plus vite possible (§9).

(Ces deux handlers restent à analyser plus en détail avant de conclure définitivement ; l'analyse de la table `0x838A0` n'a pas été faite.)

---

## 7. Synthèse : ce qu'on peut lire en écoute passive du bus

Source : [CAN_BUS_LFH9EE.md](CAN_BUS_LFH9EE.md) et [MX5NC.dbc](MX5NC.dbc) (formats Motorola, `@0`). « Périodicité » = nombre d'appels du scheduler d'émission entre deux envois (attribut `SchedulerCallsPerTx` du DBC) : **la période en ms = ce nombre × la période d'appel du scheduler, non prouvée** ⚪. Mesurez-la avec un `candump -ta`.

### 7.1 Trames émises par le calculateur (PCM)

| ID | Périodicité (appels) | Contenu | Variables de `vars.c` concernées |
|---|---|---|---|
| **0x201** | 10 | octets 0–1 : **RPM** (raw × 0,25) ; 2–3 : taux de régime (raw × 0,25 − 8000) ; 4–5 : **vitesse véhicule** (raw × 0,01 − 100 km/h) ; 6 : TP2/pédale (× 0,5 %) ; 7 : constante | RPM, VSS, APP/TP (approx.) |
| **0x200** | 10 | 3 mots de couple (raw − 10000 ; 0x8000 = invalide) ; octet 7 : demande papillon (× 0,5 %) | TQ_DRIVER / TQ_FINAL (équivalents, formats à valider ⚪) |
| **0x215** | 10 | couples A/B/C (raw − 512) ; octet 6 demande papillon (× 0,5 %) ; octet 7 : bits d'état (DFCO, entrée de ralenti, rapport engagé…) | état DFCO, ralenti |
| **0x231** | 25 | indicateurs (signification inconnue) | — |
| **0x240** | 100 | charge calculée (PID 04) ; **ECT** (raw − 40) ; **avance** (raw × 0,5 − 64) ; **TP1 absolu** ; **IAT** (raw − 40) ; défauts (coupure carburant, IAT) | LOAD_CALC, ECT, SPARKADV, TP, IAT |
| **0x420** | 100 | ECT (raw − 40, 0xFF si coupure carburant) ; impulsions odomètre ; incrément consommation ; témoins (charge, voyants) | ECT, consommation |
| **0x4EC** | 25 | bits d'état (**régulateur actif** 0x0400…) ; équivalent pédale du régulateur (× 0,5 %) ; seuil de sortie DFCO (× 0,25 tr/min) ; RPM filtré (14 bits × 0,25) | état régulateur, RPM filtré |
| 0x4F0 / 0x4F1 | — | configuration statique (cylindrée 2,0 L…) | — |
| 0x4FF / 0x040 | 100 / sur requête | antidémarrage | — |
| 0x7E8 | sur requête | réponses diagnostic | — |

### 7.2 Trames reçues par l'ECU mais visibles sur le bus

| ID | Émetteur | Contenu | Variables de `vars.c` |
|---|---|---|---|
| **0x4B0** | DSC | vitesses de roues FL/FR/RL/RR (raw × 0,01 − 100 km/h) | VSS_RL, VSS_RR (en km/h, au lieu du raw u16 lu en mode 23) |
| **0x211** | DSC | limite de couple (raw − 10000) + bits d'état DSC | DSC_LIMIT (format à valider ⚪) |
| **0x21A** | DSC | requêtes de couple A/B (raw − 10000) | DSC_REQ |
| **0x430** | combiné d'instruments | niveau de carburant (× 0,392 %) | non pollé (PID 0x2F refusé) |
| 0x046 | antidémarrage | clé | — |
| 0x400 | Spartan (votre capteur) | lambda large bande | déjà utilisé |

### 7.3 Bilan : ce qui est gratuit et ce qui exige une requête

| Gratuit (écoute passive) | Exige une requête (OBD) |
|---|---|
| RPM, RPM filtré, vitesse, vitesses de roues AR, pédale/papillon approximatifs, ECT, IAT, avance, charge, couples, état DFCO, régulateur actif, niveau carburant, limite/requête DSC | MAF et sa tension, MAP, lambda ECU, STFT/LTFT, FUEL_PW/IPW, cliquetis (KS_*, KNOCKR), VCT, tensions brutes (dont SCCS), commutateurs détaillés (SW1–SW7), DTC, charge speed-density, trims |

Conséquence : **retirer du polling RPM, VSS, VSS_RL/RR (et idéalement ECT, IAT, SPARKADV, LOAD_CALC, TP, DSC_LIMIT/DSC_REQ)** libère ≈ 10 requêtes par cycle. Limites : 0x240 et 0x420 sont lentes (100 appels), et la précision/forme diffère légèrement des PID (octet 8 bits au lieu de float).

---

## 8. Proposition 1 : corrections de `thread_can.c` (sans blocs), par ordre de rentabilité

Gains calculés avec le modèle de balayage du §4.2 (durée d'une réponse mode 23 *r* ≈ 0,5 ms supposée ; à valider §10). Ils supposent que le calculateur supporte les nouveaux espacements (⚪, à vérifier en suivant le rapport `rx/tx`, voir A2).

| Scénario | Requêtes / balayage moyen | Durée du balayage moyen | Taux d'une variable g1 |
|---|---|---|---|
| S0 : état actuel | 39 | ≈ 98–104 ms | **≈ 10 Hz** (mode 23 : ≈ 0,5 Hz, §4.4) |
| S1 : S0 − AAT − variables passives | 33 | ≈ 94 ms | ≈ 10,5 Hz : **presque aucun gain** (le balayage est borné par les `usleep`) |
| S2 : S1 + `usleep` réduits (A2) | 33 | ≈ 34 ms | **≈ 29 Hz** |
| S3 : S2 + blocs F3/F4/F1 (§9) | 24 | ≈ 31 ms (CF rapides) à ≈ 49 ms (CF à 1 ms) | ≈ 20–32 Hz |

**A1. Réparer le mode 23 en premier** (salves de ≈ 1 s, §4.4).
- Activer `acquisition_debug` et lire les lignes `CAN23 timeout …` / `CAN23 rejected …` : elles désignent la variable qui échoue.
- Réduire les temporisations : `MODE23_TIMEOUT_MS` 500 → ≈ 30 ms, `MODE23_RECOVERY_MS` 250 → ≈ 0–10 ms, attente `pthread_cond_timedwait` 100 → ≈ 20 ms. Une réponse normale arrive en quelques ms ; aujourd'hui une seule perte coupe ≈ 0,85 s de mode 23.
- Ne pas laisser de requête mode 01/22 partir pendant qu'une requête mode 23 est en attente de réponse (le calculateur n'a qu'un contexte de réception ISO-TP) : test en §10.

**A2. Supprimer les `usleep` fixes** (S1 → S2).
- Mode 22 : `3000` → `1300` µs (valeur déjà utilisée et supportée en mode 01 ✅ ; à confirmer en mode 22 ⚪).
- Mode 23 : le `usleep(3000)` après une réponse reçue est inutile (la réponse prouve que l'ECU est prêt) → 0.
- Fin de balayage : `usleep(3000)` → 0 (ou 1000).
- Procéder par paliers (3000 → 2000 → 1300 → 1000) en surveillant `stats.nb_pids_tx_per_sec` et `stats.nb_pids_rx_per_sec` (déjà calculés dans le code ✅, à enregistrer dans le log) : si `rx/tx` décroît, c'est que l'ECU perd des requêtes → revenir au palier précédent.
- Alternative plus robuste : limiter le nombre de requêtes sans réponse (fenêtre de 2–3 requêtes en vol) au lieu d'un `usleep` ; nécessite d'associer réponse et requête (mode 01/22 : par PID/DID, déjà fait ✅).

**A3. Retirer l'inutile.** `AAT` (jamais répondu). Passer en passif les grandeurs du §7 (A4).

**A4. Écoute passive** : ajouter au filtre RX (`rfilter[]`) les identifiants `0x201`, `0x240`, `0x4B0`, `0x4EC`, `0x211`, `0x21A`, `0x430` (aujourd'hui seuls `0x7E8` et `0x400` passent). Décodage (formats du [MX5NC.dbc](MX5NC.dbc), octets numérotés à partir de 0) :

```c
case 0x201:                                  /* PCM, toutes les ~10 émissions */
    if (!(d[0] == 0xFF && d[1] == 0xFF))     /* 0xFFFF = défaut VSS */
        rpm = ((d[0] << 8) | d[1]) * 0.25;
    vss = ((d[4] << 8) | d[5]) * 0.01 - 100.0;          /* km/h */
    break;
case 0x240:                                  /* PCM, ~100 émissions */
    load  = d[0] * 0.392156862745098;        /* % */
    ect   = d[1] - 40;   spark = d[2] * 0.5 - 64;
    tp1   = d[3] * 0.392156862745098;   iat = d[4] - 40;
    break;
case 0x4B0:                                  /* DSC */
    rl = ((d[4] << 8) | d[5]) * 0.01 - 100.0;
    rr = ((d[6] << 8) | d[7]) * 0.01 - 100.0;
    break;
```

- La RAM de la ROM contient les mêmes valeurs brutes : `VSS_RL` vaut **10000 à l'arrêt** dans votre log, ce qui correspond à `raw × 0,01 − 100 = 0 km/h` ✅ (même codage que la trame `0x4B0`).
- ⚠️ La période réelle de `0x240` (100 appels du scheduler) est **inconnue** ⚪ : si elle dépasse 100 ms, le passif sera plus lent que votre polling actuel pour ECT/IAT/charge/avance. Mesurer d'abord (§10). RPM et vitesse (`0x201`, 10 appels) sont en revanche presque sûrement plus rapides que le polling actuel.
- Comparer en A/B (polling et passif en parallèle pendant un enregistrement) avant de retirer les requêtes.

**A5. Garder** DTC_CNT/DTC_CNTD, SW2–SW5, SW7, CAT11, VPWR dans les groupes lents.

---

## 9. Proposition 2 : blocs mémoire mode 23

### 9.0 Ce que les blocs apportent réellement (honnêtement)

- Avec des `usleep` supprimés (§8) et un calculateur qui répond en ≈ 0,5–1 ms, une lecture de 4 octets coûte déjà peu : **les blocs ne multiplient pas la vitesse** (S3 ≈ S2, §8). Ils apportent surtout : (1) la **cohérence temporelle** (toutes les valeurs d'un bloc viennent du même passage ECU), (2) moins de requêtes en vol donc moins d'occasions de perte (§4.4), (3) les octets voisins « gratuits » pour découvrir de nouvelles variables, (4) un gain réel **si la latence ECU par requête est élevée** (tableau 9.4).
- Un bloc de plus de 6 octets est renvoyé en **plusieurs trames ISO-TP** : le programme doit reconnaître le First Frame (`1x xx`), envoyer le Flow Control (`30 00 00` vers `0x7E0`) puis assembler les Consecutive Frames (`2x`). Le code actuel ne le fait pas (§4.6) ; squelette en §9.6.
- Cas particuliers **sans Flow Control** (réponse ≤ 6 octets de données = trame simple) : `VSS_RL`+`VSS_RR` (`0xFFFF6A8A`, longueur 4, deux u16 consécutifs : 2 requêtes → 1) est le seul regroupement immédiat.

### 9.1 Principe

- Une lecture de N ≤ 128 octets = **un seul** passage de tâche ECU (✅ pour la limite de 128 ; 🟡 pour la durée du passage).
- Les valeurs d'un même bloc sont copiées en un seul passage : elles sont **cohérentes entre elles** (même instant) — meilleur que 4 requêtes séquentielles étalées sur plusieurs ms. À valider : la tâche est de priorité 2 et peut être préemptée (⚪).
- Les octets intermédiaires non documentés sont lus gratuitement ; ils pourront servir à trouver de nouvelles variables.
- Adresses toutes en `0xFFFFxxxx` (RAM). Floats : IEEE 754 simple précision **big-endian**. Les noms et formats viennent de [PID_DID_LISTE_LFH9EE.md](PID_DID_LISTE_LFH9EE.md) §3.

### 9.2 Blocs proposés (13 requêtes, 714 octets) et périodicité cible

Objectif de précision : **au moins celle d'aujourd'hui, soit 10 Hz (100 ms) pour les grandeurs rapides**, 1 Hz ou moins pour les grandeurs lentes. La période cible d'un bloc est fixée par sa variable la plus rapide ; « Rôle » indique si le bloc entre dans le plan (§9.3).

| Bloc | Adresse | Long. | Contenu (offset → variable) | Remplace dans `vars.c` | Trames | Période cible | Rôle |
|---|---|---|---|---|---|---|---|
| **F1** | `0xFFFF6E34` | 72 (0x48) | +0x00 λ publié (PID 0x34) ; +0x0C tension MAF mise à l'échelle ; +0x10 charge SD finale ; +0x14 facteur SD ; +0x1C sortie table VE ; +0x20 compensation VCT ; +0x24 **charge brute SD (LOAD_U)** ; +0x2C limite de charge ; +0x34 méthode de charge ; +0x44 **débit MAF** (PID 0x10) | LOAD_U, MAF, MAFV (🟡 même grandeur que DID 0x1177), EQ_RAT11 | 13 | **100 ms (10 Hz)** : λ, débit d'air et charge varient à la cadence du moteur | retenu |
| **F2** | `0xFFFF6D00` | 104 (0x68) | +0x00 VSS ; +0x04 VSS retenue (PID 0x0D) ; +0x5C **RPM filtré** ; +0x64 RPM DFCO anticipé | RPM, VSS (si pas passif) | 18 | 100 ms | inutile si passif `0x201` |
| **F3** | `0xFFFF4E20` | 100 (0x64) | +0x00 **KS_MAG** ; +0x18 **KS_EMA** ; +0x1C **KS_BG** ; +0x38 **KS_THR** ; +0x62 index cylindre (u8) | KS_MAG, KS_EMA, KS_BG, KS_THR (4 → 1) | 17 | **100 ms (10 Hz)** : une mesure par cylindre et par cycle moteur (≈ 7 Hz à 880 tr/min, plus en charge) ; 10 Hz = échantillonnage actuel | retenu (variante 60 octets `0x4E20`–`0x4E5C` possible) |
| **F4** | `0xFFFF81FC` | 40 (0x28) | +0x00 **VCT réel** ; +0x08 **VCT demandé** ; +0x20 charge filtrée table VCT ; +0x24 écart VCT | VCT_ACT, VCT_DES, VT_ACT_ERR (2–3 → 1), VT_ACT (DID 0x16CD, même grandeur 🟡) | 8 | **100 ms (10 Hz)** : actionneur hydraulique, dynamique ≈ 0,1–0,5 s | retenu |
| **F5** | `0xFFFF384C` | 20 (0x14) | +0x00 couple estimé arbitrage ; +0x04 BMEP finale ; +0x0C **couple demandé conducteur (TQ_DRIVER)** ; +0x10 consigne papillon finale | TQ_DRIVER | 6 | **100 ms (10 Hz)** : suit la pédale | retenu |
| **F6** | `0xFFFF38F4` | 8 | +0x00 **couple final (TQ_FINAL)** ; +0x04 papillon issu du couple | TQ_FINAL | 4 | **100 ms (10 Hz)** | retenu (non fusionnable avec F5 : 156 octets d'écart) |
| **F7** | `0xFFFF6A3C` | 82 (0x52) | +0x00 **DSC_REQ** ; +0x4E **VSS_RL** (u16) ; +0x50 **VSS_RR** (u16) | DSC_REQ, VSS_RL, VSS_RR (3 → 1) | 14 | 100 ms | non retenu : roues et DSC en passif (`0x4B0`, `0x21A`) ; sinon lecture simple de 4 octets |
| **F8** | `0xFFFF7024` | 68 (0x44) | +0x00 **DSC_LIMIT** ; +0x40 réduction de couple DSC active (u8) | DSC_LIMIT | 12 | 100 ms | non retenu : passif `0x211` ; sinon lecture simple de 4 octets |
| **F9** | `0xFFFF710C` | 20 (0x14) | u16 10 bits cadrés à droite (V = raw × 5/1024) : +0x00 MAF ; +0x08 MAP ; +0x0C TP1 ; +0x0E TP2 ; +0x10 APP1 ; +0x12 APP2 | TP, ETC/APP (partiel) | 6 | 100 ms | optionnel (tensions brutes) |
| **F10** | `0xFFFF4CA6` | 50 (0x32) | u16 16 bits cadrés à gauche (V = raw × 5/65536) : +0x00 **SCCS** ; +0x06 ECT (brut) ; +0x08 IAT (brut) ; floats : +0x1E IAT publiée ; +0x2E ECT publiée | SCCS_V (0xA216), ECT, IAT | 10 | SCCS **200 ms (5 Hz)** ; ECT/IAT 1–2 s : périodes trop différentes | non retenu (SCCS reste en mode 22, ECT/IAT en mode 01 lents) |
| **F11** | `0xFFFF75A8` | 76 (0x4C) | +0x00 **IPW_TIPIN** ; +0x38 STFT ; +0x40 boucle fermée (u8) ; +0x48 LTFT | IPW_TIPIN, STFT, LTFT, FUELSYS (partiel) | 14 | 100 ms (transitoire d'enrichissement) | optionnel |
| **F12** | `0xFFFF7C20` | 48 (0x30) | +0x00 retrait cliquetis courant ; +0x08 retrait max ; +0x10 accumulateur HiDet ; +0x20 mode HiDet (u8) ; +0x2C seuil mini | KNOCKR (🟡 DID 0x1746 = retrait courant) | 10 | 100 ms | optionnel |
| **F13** | `0xFFFF70EE` | 26 (0x1A) | octets 0/1 : +0x00 frein ; +0x03 pression de frein inversée ; +0x09 clim ; +0x12 embrayage ; +0x16 direction assistée ; +0x18 point mort | SW1 (0x1101), SW6 (0xA211) | 6 | 200 ms (interrupteurs, ≥ cadence actuelle des SW2–SW7) | optionnel |
| **Total** | | **714 octets** | | les 13 blocs couvrent ≈ 32 variables actuelles (voir ci-dessous) | **138 trames** (13 requêtes + 13 Flow Control + 112 trames de réponse) | | |

**Lecture de la ligne « Total »** (elle était obscure) :
- « 35 → 13 » (corrigé : ≈ 32 → 13) : aujourd'hui ces variables coûtent **une requête chacune** (≈ 32 requêtes) ; avec les blocs, **13 requêtes** suffisent pour tout lire, chaque réponse contenant plusieurs variables.
- « 138 trames » : nombre de trames CAN échangées si on lit **les 13 blocs une fois chacun** (714 octets). Ce n'est pas une attente supplémentaire : ces trames sont le contenu même des échanges.

**Combien de temps pour lire les 13 blocs, avant de pouvoir recommencer ?**
- **Plancher imposé par le bus** : 138 trames × 0,222 ms ≈ **31 ms** (≈ 37 ms avec bit-stuffing). On ne peut pas faire mieux.
- **Temps réel** = 13 × *t* + 99 trames de suite × *c*, où *t* = latence de l'ECU pour répondre à une requête (inconnue, ≈ 0,5–2 ms probable) et *c* = intervalle entre deux Consecutive Frames de l'ECU (0,25 ms si envoyées à la suite, 1 ms si une par milliseconde 🟡 inconnu) :

| Hypothèse | Durée d'une lecture complète des 13 blocs |
|---|---|
| *t* = 0,5 ms, *c* = 0,25 ms | ≈ 31 ms |
| *t* = 2 ms, *c* = 0,25 ms | ≈ 51 ms |
| *t* = 0,5 ms, *c* = 1 ms | ≈ 105 ms |
| *t* = 2 ms, *c* = 1 ms | ≈ 125 ms |

- **Attente avant la requête suivante** : on envoie la requête du bloc n+1 dès que la réponse du bloc n est complète (le mode 23 n'admet qu'une requête en vol, §4.2). Il n'y a pas de pause à ajouter : la durée du balayage est la somme du tableau ci-dessus.
- Les 13 blocs ne sont **pas tous lus à chaque cycle** : le plan du §9.3 n'en lit que 5 (F1, F3, F4, F5, F6) toutes les 100 ms, soit **48 trames ≈ 10,7 ms de bus** (≈ 11 à 36 ms de temps réel selon *c*). Les autres variables sont lues moins souvent ou en passif.

Notes :
- `VSS_RL`/`VSS_RR` : dans la RAM ce sont des u16 bruts codés comme la trame CAN 0x4B0 : km/h = raw × 0,01 − 100 (10000 = arrêt dans votre log ✅).
- Les lectures actuelles en mode 22 ou 01 des mêmes grandeurs peuvent différer légèrement (arrondi, saturation, valeur forcée à 0 au démarrage, getters ROM). Faire une comparaison A/B avant de supprimer les anciennes requêtes.
- SW2–SW5 et SW7 (DID 0x1103, 0x0967, 0x1706, 0x160D, 0x1708) n'ont pas d'adresse RAM établie ici : les laisser en mode 22 à faible cadence.
- Format de requête déjà utilisé par votre programme ✅ : `07 23 A3 A2 A1 A0 00 LL` (adresse 32 bits ; les deux derniers octets sont très probablement la longueur, `00 04` ici 🟡). Pour un bloc : mettre la longueur (≤ `0x80` ✅ côté ROM) dans ces octets ; vérifier que l'ECU accepte jusqu'à `00 80` (⚪ test). La réponse ne répète pas l'adresse ✅.

### 9.3 Plan de cadence : périodes par variable et budget calculé

Principe : une **horloge de base de 100 ms** ; chaque requête a un diviseur (1 = 10 Hz, 2 = 5 Hz, 4 = 2,5 Hz, 10 = 1 Hz, 20 = 0,5 Hz, 40 = 0,25 Hz). Les phases des requêtes lentes sont décalées pour ne jamais les empiler dans la même tranche.

| Période | Fréq. | Variables | Source proposée | Raison physique |
|---|---|---|---|---|
| 100 ms | 10 Hz | λ ECU (EQ_RAT11), MAF, MAFV, LOAD_U | bloc F1 | transitoires d'air et de richesse |
| 100 ms | 10 Hz | KS_MAG, KS_BG, KS_THR, KS_EMA | bloc F3 | un événement cliquetis par cylindre |
| 100 ms | 10 Hz | VCT_ACT, VCT_DES, VT_ACT_ERR (et VT_ACT) | bloc F4 | actionneur VCT |
| 100 ms | 10 Hz | TQ_DRIVER, TQ_FINAL | blocs F5, F6 | suit la pédale |
| 100 ms | 10 Hz | MAP, LOAD_ABS, LOAD_CALC, FUELSYS, STFT, EQ_RAT_DSD, SPARKADV, TP | mode 01 (inchangé) | grandeurs rapides déjà à 10 Hz aujourd'hui |
| 100 ms | 10 Hz | FUEL_PW, KNOCKR, ETC_DSD, ETC_ACT, APP, SW1, SW6 | mode 22 (inchangé) | idem |
| 100 ms | 10 Hz | DSC_LIMIT, DSC_REQ, IPW_TIPIN | lecture mode 23 de 4 octets (ou passif `0x211`/`0x21A` pour le DSC) | événements brefs |
| 0 (passif) | ≈ 50 Hz (`0x201`, 🟡 à mesurer) | RPM, VSS, VSS_RL, VSS_RR (`0x4B0`) | écoute | gratuit |
| 200 ms | 5 Hz | SCCS_V, SW2, SW3, SW4, SW5, SW7 | mode 22 | cadence actuelle (groupe 2) conservée |
| 400 ms | 2,5 Hz | IDLE, VPWR | mode 22 / 01 | ≈ cadence actuelle (groupe 3 ≈ 3 Hz) |
| 1 s | 1 Hz | ECT, CAT11 | mode 01 | températures, constantes de temps de plusieurs secondes |
| 2 s | 0,5 Hz | IAT | mode 01 | idem |
| 4 s | 0,25 Hz | DTC_CNT, DTC_CNTD | mode 22 | compteurs |

Total : 36 requêtes périodiques dont 5 blocs (plan **B**), contre 45 requêtes sans blocs (plan **A**, mode 23 en lectures de 4 octets).

**Budget** : temps d'occupation du thread d'émission par seconde = Σ (fréquence × coût de la requête). Modes 01/22 : 1,3 ms (espacement existant) ; mode 23 : *t* (latence de la réponse) + n_CF × *c* (*c* = intervalle entre Consecutive Frames de l'ECU : 0,25 ms s'il les envoie à la suite, 1 ms s'il en envoie une par milliseconde 🟡 inconnu).

| Hypothèse | Plan A (45 req., 358 req/s) | Plan B (36 req., 268 req/s) |
|---|---|---|
| *t* = 0,5 ms, *c* = 0,25 ms | 37 % d'occupation | 37 % |
| *t* = 0,5 ms, *c* = 1 ms | 37 % | 61 % |
| *t* = 2 ms, *c* = 0,25 ms | 55 % | 49 % |
| *t* = 2 ms, *c* = 1 ms | 55 % | 73 % |
| *t* = 4 ms, *c* = 0,25 ms | 79 % | 65 % |
| Charge du bus due à vos requêtes | ≈ 16 % (716 trames/s) | ≈ 20 % (916 trames/s) |

Lecture :
- **Les périodes cibles (10 Hz pour tout ce qui est rapide, 5 à 0,25 Hz pour le reste) sont tenables dans tous les cas ci-dessus**, avec une marge : à *t* = 0,5 ms le thread n'est occupé qu'à 37 %, donc les variables rapides pourraient monter à ≈ 25 Hz.
- Limite à 100 % d'occupation (10 Hz tout juste tenu) : plan A tant que *t* ≲ 5,7 ms ; plan B tant que *t* ≲ 8,4 ms (*c* = 0,25 ms) mais seulement ≲ 5,4 ms (*c* = 1 ms) (extrapolation linéaire des lignes du tableau).
- **Choix** : si le calculateur répond en ≈ 1 ms (ce que le log suggère, §4.2), le plan A suffit et reste bien plus simple (pas d'ISO-TP à implémenter). Les blocs (plan B) ne gagnent en marge que si *t* est élevé **et** que l'ECU émet vite ses Consecutive Frames ; sinon ils ne font pas mieux. Leur avantage permanent est la cohérence temporelle des valeurs d'un bloc et le nombre réduit de requêtes en vol.
- Variantes conservatrices : le DSC en lecture mode 23 à 10 Hz (comme comptabilisé ici) ou en passif ; ECT/IAT peuvent aussi être lus passivement via `0x240` (période inconnue ⚪).

Le plan « deux niveaux » précédent est remplacé par ce tableau.

### 9.4 Gain estimé (modèle du §4.2, à valider)

**a) Balayage complet moyen** (voir tableau du §8) : S2 (sans blocs, `usleep` réduits) ≈ 34 ms ; S3 (avec blocs F1/F3/F4) ≈ 31 ms si le calculateur envoie les Consecutive Frames à la suite (≈ 0,25 ms chacune), ≈ 49 ms s'il en envoie une par milliseconde 🟡 (non connu : le cadencement de l'émission ISO-TP de l'ECU n'est pas établi).

**b) « Niveau rapide » seul** (variables du groupe 1 après retrait du passif : 5 PID mode 01, 7 DID mode 22, 7 lectures mode 23 ; 28 requêtes sans blocs, 19 avec blocs F1/F3/F4) :

| Variante | Durée du niveau rapide | Taux | Trames bus |
|---|---|---|---|
| Actuel (S0, balayage g1) | ≈ 80 ms | ≈ 12 Hz | 56 |
| Sans blocs, `usleep` réduits | ≈ 28 ms | ≈ 36 Hz | 56 |
| Avec blocs, CF rapides (0,25 ms) | ≈ 25 ms | ≈ 40 Hz | 64 |
| Avec blocs, CF lentes (1 ms) | ≈ 42 ms | ≈ 24 Hz | 64 |

**c) Si la latence ECU par requête *t* est élevée** (attente de chaque réponse, une requête en vol) :

| *t* | 28 requêtes sans blocs | 19 requêtes avec blocs (CF 0,25 ms) |
|---|---|---|
| 1 ms | ≈ 28 ms | ≈ 25 ms |
| 2 ms | ≈ 56 ms | ≈ 44 ms |
| 4 ms | ≈ 112 ms | ≈ 82 ms |
| 8 ms | ≈ 224 ms | ≈ 158 ms |

Lecture : plus l'ECU est lent par requête, plus les blocs comptent. La mesure de *t* (§10, point 1) décide donc si l'effort d'implémentation ISO-TP des blocs vaut le coup. Dans tous les cas le gain principal (×3) vient de la suppression des `usleep` et de la réparation du mode 23 (§8).

Charge du bus : le niveau rapide représente ≈ 12–14 ms de trames par cycle (≈ 0,22 ms/trame) ; à 40 Hz cela fait ≈ 50 % de charge due à vos requêtes (⚪ à comparer à la charge réelle du bus de la voiture ; ne pas saturer le bus).

### 9.5 Décodage dans le programme (modèle)

Principe : demander un bloc, copier la réponse dans un tampon, extraire les champs par offset (floats big-endian).

```c
typedef struct { uint32_t addr; uint16_t len; } blk_t;
static const blk_t F1 = { 0xFFFF6E34, 72 };

static float be_f32(const uint8_t *p) {
    uint32_t u = ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
    float f; memcpy(&f, &u, 4); return f;
}
static uint16_t be_u16(const uint8_t *p) { return (uint16_t)((p[0] << 8) | p[1]); }

/* b = données du bloc (après 0x63 et l'éventuel écho d'adresse) */
void decode_F1(const uint8_t *b) {
    var_lambda_pid34 = be_f32(b + 0x00);
    var_mafv         = be_f32(b + 0x0C);
    var_load_u       = be_f32(b + 0x24);
    var_maf_gps      = be_f32(b + 0x44);
}
void decode_F3(const uint8_t *b) {
    var_ks_mag = be_f32(b + 0x00); var_ks_ema = be_f32(b + 0x18);
    var_ks_bg  = be_f32(b + 0x1C); var_ks_thr = be_f32(b + 0x38);
}
void decode_F4(const uint8_t *b) {
    var_vct_act = be_f32(b + 0x00); var_vct_des = be_f32(b + 0x08);
    var_vct_err = be_f32(b + 0x24);
}
void decode_F10(const uint8_t *b) {
    var_sccs_v = be_u16(b + 0x00) * 5.0f / 65536.0f;   /* cadré à gauche */
}
void decode_F9(const uint8_t *b) {
    var_tp1_v = be_u16(b + 0x0C) * 5.0f / 1024.0f;     /* cadré à droite */
}
```

Recommandations de robustesse :
- vérifier la longueur de la réponse, sinon ignorer le bloc (pas de décodage partiel) ;
- une table `{adresse, longueur, fonction de décodage, période}` rend l'ordonnancement trivial (tourniquet du niveau lent) ;
- garder un horodatage par bloc (et non par variable) ;
- ajouter un mode « dump » qui enregistre les octets bruts de chaque bloc : les octets non documentés permettront de découvrir de nouvelles variables.

### 9.6 Réception d'une réponse mode 23 multi-trames (squelette pour `thread_can`)

Une seule requête mode 23 en vol ; la réponse (`63` + N octets, sans écho d'adresse) arrive en First Frame puis Consecutive Frames. Le Flow Control est envoyé sur le socket RX (`s`) vers `0x7E0`.

```c
static uint8_t  blk[130];          /* 0x63 + jusqu'à 128 octets */
static uint16_t blk_len, blk_got;
static uint8_t  blk_sn;

/* trame 0x7E8 reçue, d = frame.data */
if ((d[0] & 0xF0) == 0x10) {                       /* First Frame */
    blk_len = ((d[0] & 0x0F) << 8) | d[1];          /* inclut l'octet 0x63 */
    memcpy(blk, d + 2, 6);  blk_got = 6;  blk_sn = 1;
    struct can_frame fc = { .can_id = 0x7E0, .can_dlc = 8, .data = {0x30, 0, 0} };  /* BS=0, STmin=0 */
    write(s, &fc, sizeof fc);
} else if ((d[0] & 0xF0) == 0x20 && blk_got) {      /* Consecutive Frame */
    if ((d[0] & 0x0F) != (blk_sn & 0x0F)) { /* trame manquante : abandonner le bloc */ }
    uint16_t n = blk_len - blk_got; if (n > 7) n = 7;
    memcpy(blk + blk_got, d + 1, n);  blk_got += n;  blk_sn++;
    if (blk_got == blk_len && blk[0] == 0x63)
        decode_block(&blk[1], blk_len - 1);          /* puis libérer mode23_pending */
}
```

Sans écho d'adresse, la seule garantie d'appariement est « une seule requête mode 23 en attente » ; ne jamais en envoyer deux à la suite sans réponse. Contrôler `blk_len` attendu = longueur demandée + 1.

---

## 10. Plan de mesure pour lever les incertitudes

0. **Avant tout** : enregistrer `stats.nb_pids_tx_per_sec` / `stats.nb_pids_rx_per_sec` dans le log, activer `acquisition_debug` et relever les `CAN23 timeout/rejected` (§8 A1). Test de cause : désactiver temporairement les requêtes mode 01/22 et voir si les salves mode 23 disparaissent (si oui : conflit de contexte ISO-TP côté ECU).
1. **Capture bus** (`candump -ta can0` ou équivalent) pendant le polling actuel : latence requête → réponse (donne *t*, §9.4), régularité, périodes des trames 0x201/0x240/0x4EC (donne la période d'appel du scheduler d'émission) et trames de requêtes perdues (requête sans réponse).
2. **Test multi-PID** : `01 0C 0D` et `22 DID1 DID2` → l'ECU répond-il ? (la ROM suggère non).
3. **Test enchaînement** : 2 requêtes envoyées sans attendre la première réponse → file, perte ou refus ?
4. **Test mode 23** : blocs de 20, 60, 100 et 128 octets → temps d'aller-retour ; essayer ensuite 256 octets pour vérifier le comportement multi-passages.
5. **Comparaison A/B** : PID/DID existant vs variable lue dans un bloc, sur un même enregistrement, pour valider chaque remplacement.
6. **Flow Control** : `BS = 0`, `STmin = 0` ; comparer avec les valeurs actuelles.
7. Analyser plus à fond les services 0x26 et 0x3B (table `0x838A0`) pour confirmer l'absence de flux périodique.

---

## 11. Points ouverts

| Point | État |
|---|---|
| Période réelle de la tâche diagnostic (8 ms ?) | ⚪ lecture du scheduler `0x706E` contredite par le log (§4.5) ; à revoir dans la ROM |
| Débit ROM (≈ 125 req/s) vs ≈ 210–280 req/s traitées (log) | ⚪ borne ROM fausse ou pessimiste |
| Cause des salves mode 23 (perte d'une requête, conflit ISO-TP, adresse précise) | 🟡 timeouts du programme ; variable fautive inconnue (§8 A1) |
| Période d'appel du scheduler d'émission CAN (donc périodes 0x200/0x201/0x240…) | ⚪ |
| Format de la requête `23` (adresse sur 4 octets, longueur) | ✅ adresse/longueur 4 utilisées ; longueur > 4 et réponse multi-trames non testées ⚪ ; pas d'écho d'adresse ✅ |
| Équivalence exacte MAFV/DID 0x1177, KNOCKR/DID 0x1746 avec les adresses RAM proposées | 🟡 |
| Conversion u16 → km/h des vitesses de roues en RAM | ✅ même codage que 0x4B0 (10000 = 0 km/h dans le log) |
| Existence d'un mode streaming (0x26/0x3B) | ⚪ pas de preuve, noms à revoir |
| Entrelacement 22/23 | ⚪ |
| Cadencement d'émission des Consecutive Frames par l'ECU | ⚪ |
