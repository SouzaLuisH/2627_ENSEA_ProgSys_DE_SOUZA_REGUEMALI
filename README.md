# TP de Synthèse : Ensea in the Shell

**Binôme :** _Prénom NOM_ et _Prénom NOM_
**Encadrant :** _Nom de l'encadrant_
2ᵉ année, Majeure Informatique, ENSEA

## Objectif

Le but de ce TP est de réaliser `enseash`, un micro shell capable de lancer des programmes et d'afficher, dans son prompt, le code de retour (ou le signal) et le temps d'exécution de la commande précédente. Le shell gère aussi les arguments, les redirections `<` et `>`, les pipes `|` et l'exécution en arrière plan avec `&`.

Contraintes respectées dans tout le code :

- aucun `printf` : tout l'affichage passe par `write` (on utilise seulement `snprintf` pour formater un texte dans un buffer avant de l'écrire) ;
- aucun appel à `system` : chaque commande est lancée avec `fork` puis `execvp` ;
- manipulation des chaînes avec les fonctions `strn…` (`strnlen`, `strncmp`, `strncpy`) ;
- pas de nombres « magiques » : toutes les tailles et valeurs sont des constantes nommées ;
- code, noms de variables et commentaires en anglais.

## Structure du dépôt

```
.
├── README.md        # ce rapport
├── Makefile         # compilation
├── .gitignore
├── images/          # captures d'écran du code utilisées dans ce rapport
└── src/
    └── enseash.c    # code source complet du shell
```

## Compilation et lancement

```bash
make
./enseash
```

Le `Makefile` compile avec `-Wall -Wextra -Werror` : le code compile sans aucun avertissement.

## Organisation du code

Le programme est découpé en petites fonctions, chacune liée à une question du sujet :

| Fonction | Rôle | Question |
|---|---|---|
| `display_welcome` | Affiche le message d'accueil | Q1 |
| `display_prompt` | Construit le prompt avec le statut et le temps | Q1, Q4, Q5, Q9 |
| `read_command` | Lit une ligne au clavier, détecte `<Ctrl>+D` | Q2, Q3 |
| `decode_wait_status` | Traduit le statut renvoyé par `wait4` | Q4 |
| `elapsed_ms` | Calcule une durée en millisecondes | Q5 |
| `parse_command_line` | Découpe la ligne en arguments, redirections, pipes, `&` | Q6 à Q9 |
| `apply_redirections` | Remplace stdin/stdout par des fichiers | Q7 |
| `launch_pipeline` | Crée les pipes et lance un processus par commande | Q2, Q8 |
| `add_background_job`, `check_background_jobs` | Gestion des tâches en arrière plan | Q9 |
| `execute_command_line` | Enchaîne parsing, lancement et attente | Q2 à Q9 |

---

## Question 1 : Message d'accueil et prompt

On commence par définir les messages comme constantes, puis on les affiche avec `write`. Une petite fonction `write_string` évite de répéter le calcul de la longueur à chaque appel.

> 📸 **Capture à insérer** : `src/enseash.c`, lignes 57 à 58 (constante `WELCOME_MESSAGE`) et lignes 110 à 123 (fonctions `write_string` et `display_welcome`).
>
> `![q1_welcome](images/q1_welcome.png)`

Résultat :

```
$ ./enseash
Bienvenue dans le Shell ENSEA.
Pour quitter, tapez 'exit'.
enseash %
```

## Question 2 : Exécution d'une commande simple (REPL)

Le shell est une boucle *read, eval, print* :

1. **Lecture** : `read` sur l'entrée standard. Il faut retirer le `\n` final, sinon `execvp` cherche un programme nommé `"date\n"` qui n'existe pas.
2. **Exécution** : le shell crée un fils avec `fork`. Le fils se remplace par la commande avec `execvp` (qui cherche le programme dans le `PATH`). Si `execvp` revient, c'est que la commande n'existe pas : le fils affiche une erreur et se termine avec le code 127, comme bash.
3. **Retour au prompt** : le père attend la fin du fils, puis réaffiche le prompt.

> 📸 **Capture à insérer** : `src/enseash.c`, lignes 149 à 163 (fonction `read_command`).
>
> `![q2_read_command](images/q2_read_command.png)`

> 📸 **Capture à insérer** : `src/enseash.c`, lignes 282 à 293 (fonction `exec_stage`).
>
> `![q2_exec_stage](images/q2_exec_stage.png)`

La boucle principale :

> 📸 **Capture à insérer** : `src/enseash.c`, lignes 473 à 489 (boucle `while (1)` de la fonction `main`).
>
> `![q2_main_loop](images/q2_main_loop.png)`

Une ligne vide (ou seulement des espaces) ne lance rien et réaffiche simplement le prompt.

```
enseash % date
Thu Dec 10 07:42:01 UTC 2026
enseash [exit:0|5ms] %
```

## Question 3 : Sortie avec `exit` ou `<Ctrl>+D`

- `exit` est comparé avec `strncmp`. On compare `sizeof(EXIT_COMMAND)` caractères, ce qui inclut le `\0` final : ainsi `exit` est reconnu mais pas `exit2` ou `exitfoo`.
- `<Ctrl>+D` ferme l'entrée standard : `read` renvoie alors 0, et `read_command` le signale à la boucle principale.

Dans les deux cas on sort de la boucle et on affiche `Bye bye...`.

> 📸 **Capture à insérer** : `src/enseash.c`, ligne 60 (constante `EXIT_COMMAND`) et lignes 165 à 168 (fonction `is_exit_command`).
>
> `![q3_exit](images/q3_exit.png)`

```
enseash [exit:0|3ms] % exit
Bye bye...
$
```

## Question 4 : Code de retour ou signal dans le prompt

Le père récupère le statut du fils avec `wait4`. Ce statut est un entier codé, qu'on décode avec les macros de `<sys/wait.h>` :

- `WIFEXITED` / `WEXITSTATUS` : le programme s'est terminé normalement, on récupère son code de sortie ;
- `WIFSIGNALED` / `WTERMSIG` : le programme a été tué par un signal, on récupère le numéro du signal.

Le résultat est rangé dans une structure, qui sert ensuite à construire le prompt.

> 📸 **Capture à insérer** : `src/enseash.c`, lignes 70 à 81 (types `status_kind_t` et `command_status_t`) et lignes 185 à 195 (fonction `decode_wait_status`).
>
> `![q4_status](images/q4_status.png)`

Le prompt est formaté avec `snprintf` dans un buffer de taille fixe (aucun risque de débordement), puis écrit avec `write` :

> 📸 **Capture à insérer** : `src/enseash.c`, lignes 125 à 143 (fonction `display_prompt` et son commentaire).
>
> `![q4_prompt](images/q4_prompt.png)`

Test : on lance `sleep 5` puis on le tue depuis un autre terminal avec `kill -9`, puis avec `kill` (SIGTERM, signal 15) :

```
enseash % false
enseash [exit:1|3ms] % foo
enseash: command not found: foo
enseash [exit:127|0ms] % sleep 5
enseash [sign:9|540ms] % sleep 5
enseash [sign:15|529ms] %
```

## Question 5 : Mesure du temps d'exécution

On lit l'horloge avec `clock_gettime` juste avant le `fork` et juste après la fin du `wait4`. On utilise `CLOCK_MONOTONIC` plutôt que `CLOCK_REALTIME` : cette horloge ne peut pas reculer si l'heure du système est modifiée pendant l'exécution, ce qui garantit une durée correcte.

> 📸 **Capture à insérer** : `src/enseash.c`, lignes 48 à 49 (constantes `NS_PER_MS` et `MS_PER_S`) et lignes 179 à 183 (fonction `elapsed_ms`).
>
> `![q5_elapsed](images/q5_elapsed.png)`

> 📸 **Capture à insérer** : `src/enseash.c`, lignes 435 à 458 (mesure du temps autour du lancement et de l'attente, dans `execute_command_line`).
>
> `![q5_timing](images/q5_timing.png)`

La différence de nanosecondes peut être négative (par exemple 1,9 s → 2,1 s) : ce n'est pas un problème, car on additionne les deux termes et le résultat global reste juste.

## Question 6 : Commandes avec arguments

`execvp` attend un tableau `argv` terminé par `NULL`. On découpe donc la ligne en mots avec `strtok_r` (version réentrante de `strtok`), en utilisant l'espace et la tabulation comme séparateurs. Les mots pointent directement dans le buffer de la ligne, il n'y a aucune copie.

Comme les questions 7 à 9 ajoutent des opérateurs (`<`, `>`, `|`, `&`), le parseur a été écrit une seule fois pour tout gérer. Chaque commande d'un pipeline est représentée par une structure :

> 📸 **Capture à insérer** : `src/enseash.c`, lignes 83 à 96 (types `simple_command_t` et `command_line_t`).
>
> `![q6_structures](images/q6_structures.png)`

La partie du parseur propre aux arguments : tout mot qui n'est pas un opérateur est ajouté à `argv`, avec une vérification pour ne pas dépasser `MAX_ARGS`.

> 📸 **Capture à insérer** : `src/enseash.c`, lignes 240 à 245 (ajout d'un mot dans `argv`, dans `parse_command_line`).
>
> `![q6_arguments](images/q6_arguments.png)`

```
enseash % hostname -i
127.0.0.1
enseash [exit:0|3ms] %
```

## Question 7 : Redirections `<` et `>`

Quand le parseur rencontre `<` ou `>`, le mot suivant est le nom du fichier. S'il manque, c'est une erreur de syntaxe.

> 📸 **Capture à insérer** : `src/enseash.c`, lignes 228 à 237 (détection de `<` et `>`, dans `parse_command_line`).
>
> `![q7_parse_redirections](images/q7_parse_redirections.png)`

La redirection elle-même est faite **dans le fils**, après le `fork` et avant `execvp`. On ouvre le fichier, puis `dup2` le copie sur le descripteur 0 (stdin) ou 1 (stdout). Le programme lancé écrit alors dans le fichier sans le savoir. Le fichier de sortie est créé s'il n'existe pas et vidé s'il existe (`O_CREAT | O_TRUNC`), avec les droits `0644` (constante `OUTPUT_FILE_PERMISSIONS`).

> 📸 **Capture à insérer** : `src/enseash.c`, lignes 257 à 280 (fonction `apply_redirections`).
>
> `![q7_apply_redirections](images/q7_apply_redirections.png)`

Faire la redirection dans le fils est essentiel : si on la faisait dans le père, c'est le shell lui-même qui perdrait son stdout.

```
enseash % ls > filelist.txt
enseash [exit:0|2ms] % wc -l < filelist.txt
2
enseash [exit:0|1ms] %
```

## Question 8 : Pipes `|`

Chaque `|` termine une commande et en commence une nouvelle dans le tableau `stages`. Le code accepte plusieurs pipes à la suite (`ls | grep bin | wc -l`), jusqu'à `MAX_PIPE_STAGES`.

> 📸 **Capture à insérer** : `src/enseash.c`, lignes 223 à 227 (détection de `|`, dans `parse_command_line`).
>
> `![q8_parse_pipe](images/q8_parse_pipe.png)`

Pour l'exécution, on lance un fils par commande. Avant chaque `fork` (sauf le dernier), on crée un pipe :

- le fils `i` lit sur le pipe précédent (s'il existe) et écrit dans le pipe suivant (s'il existe) ;
- le père ferme les extrémités qu'il n'utilise plus.

Fermer les extrémités inutiles est indispensable : tant qu'un processus garde l'extrémité d'écriture ouverte, le lecteur (par exemple `wc`) ne reçoit jamais la fin de fichier et reste bloqué.

> 📸 **Capture à insérer** : `src/enseash.c`, lignes 298 à 348 (fonction `launch_pipeline`). La fonction est longue : tu peux la couper en deux captures, la création du pipe et le code du fils (lignes 298 à 330), puis le code du père (lignes 331 à 348).
>
> `![q8_launch_pipeline](images/q8_launch_pipeline.png)`

Une commande simple est juste un pipeline à une seule étape : la même fonction sert pour les questions 2 à 9.

Le père attend ensuite **tous** les fils du pipeline. Le statut affiché est celui de la dernière commande, comme dans bash.

```
enseash % ls / | wc -l
25
enseash [exit:0|2ms] % ls / | grep bin | wc -l
3
enseash [exit:0|2ms] %
```

## Question 9 : Exécution en arrière plan avec `&`

### a) Structure de données

Chaque tâche en arrière plan est stockée dans un tableau de taille fixe. Le numéro de tâche affiché (`[1]`, `[2]`…) est l'indice de la case + 1. Chaque tâche garde son propre instant de départ, ce qui permet de calculer sa durée indépendamment des autres commandes.

> 📸 **Capture à insérer** : `src/enseash.c`, lignes 98 à 104 (type `background_job_t`).
>
> `![q9a_job_struct](images/q9a_job_struct.png)`

Quand la ligne se termine par `&`, on ne fait pas de `wait4` : on enregistre la tâche et on rend la main tout de suite.

> 📸 **Capture à insérer** : `src/enseash.c`, lignes 441 à 445 (cas `&` dans `execute_command_line`).
>
> `![q9_background](images/q9_background.png)`

`strtok_r` modifie la ligne en remplaçant les espaces par des `\0`. On en garde donc une copie (`original_line`, faite avec `strncpy`) pour pouvoir afficher la commande complète dans le message de fin.

### b) et c) Wait non bloquant et affichage

Avant chaque prompt, le shell appelle `wait4(-1, …, WNOHANG, …)` en boucle. Avec `WNOHANG`, l'appel ne bloque jamais : il renvoie le pid d'un fils terminé, ou 0 s'il n'y en a aucun. Quand le pid correspond à une tâche, on affiche le message de fin et le statut de cette tâche devient celui du prompt. Le prompt affiche `[N&]` tant que des tâches tournent encore.

> 📸 **Capture à insérer** : `src/enseash.c`, lignes 389 à 412 (fonction `check_background_jobs`).
>
> `![q9bc_check_jobs](images/q9bc_check_jobs.png)`

Les fils qui ne sont pas dans le tableau (les premières commandes d'un pipeline lancé en arrière plan) sont aussi récupérés par cette boucle : il ne reste donc pas de processus zombie.

### d) Correction de la mesure des temps avec `wait4`

Avec des tâches en arrière plan, un simple `wait()` dans le père pose problème : il rend la main dès que **n'importe quel** fils se termine. Si une tâche en arrière plan finit pendant qu'une commande au premier plan tourne, le shell croirait que la commande est terminée et afficherait un mauvais temps et un mauvais statut.

On utilise donc `wait4` avec le pid précis de chaque fils du premier plan. Les tâches en arrière plan ne peuvent plus fausser la mesure, et elles seront récupérées plus tard par `check_background_jobs`.

> 📸 **Capture à insérer** : `src/enseash.c`, lignes 447 à 454 (attente avec `wait4` dans `execute_command_line`).
>
> `![q9d_wait4](images/q9d_wait4.png)`

`wait4` remplit aussi une structure `rusage` qui contient le temps CPU consommé par le fils (`ru_utime` et `ru_stime`).

```
enseash % sleep 10 &
[1] 633
enseash [1&] %
enseash [1&] %
[1]+ Ended: sleep 10 &
enseash [exit:0|10504ms] %
```

---

## Gestion des erreurs

| Situation | Comportement |
|---|---|
| Commande inconnue | `enseash: command not found: foo`, code de retour 127 |
| Fichier de redirection impossible à ouvrir | message de `perror`, code de retour 1 |
| Opérateur sans commande (`\| wc`) ou sans fichier (`ls >`) | `enseash: syntax error`, rien n'est lancé |
| `&` qui n'est pas le dernier mot | `enseash: syntax error` |
| Ligne vide | Le prompt est simplement réaffiché |
| Plus de `MAX_BACKGROUND_JOBS` tâches | `enseash: too many background jobs` |

## Limites et améliorations possibles

- Les opérateurs doivent être séparés par des espaces : `ls > out.txt` fonctionne, `ls>out.txt` non.
- Les guillemets ne sont pas interprétés : `echo "a b"` passe deux arguments `"a` et `b"`.
- La fin d'une tâche en arrière plan est détectée au prompt suivant, donc après que l'utilisateur a validé une ligne. La durée affichée inclut ce délai. Un gestionnaire du signal `SIGCHLD` qui note l'heure de fin permettrait une mesure exacte.
- Un `<Ctrl>+C` tue le shell lui-même. Il faudrait ignorer `SIGINT` dans le shell et le rétablir dans les fils.
- Il n'y a pas de commandes internes autres que `exit` (pas de `cd` par exemple).

## Conclusion

Ce TP nous a permis de mettre en pratique les appels système vus en cours : création de processus (`fork`, `execvp`), attente et récupération du statut (`wait4` et les macros `WIFEXITED`/`WIFSIGNALED`), mesure du temps (`clock_gettime`), manipulation des descripteurs de fichiers (`open`, `dup2`, `pipe`, `close`) et attente non bloquante (`WNOHANG`). Le point le plus délicat a été la fermeture correcte des extrémités des pipes, sans laquelle les commandes en lecture restent bloquées indéfiniment.
