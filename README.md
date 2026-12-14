# TP de synthèse — Ensea in the Shell

Nous avons réalisé en C un micro-shell qui lit une commande, la lance dans un processus fils et revient au prompt. Les versions déposées couvrent les questions 1 à 7. Le tableau indique ce que chaque version met en place.

| Fichier | Fonctionnalité |
| --- | --- |
| [question_1/q1.c](question_1/q1.c) | Message d’accueil et premier prompt |
| [question_2/q2.c](question_2/q2.c) | Boucle de lecture et d’exécution, avec découpage des arguments |
| [question_3/q3.c](question_3/q3.c) | Sortie avec `exit` ou en fin de fichier |
| [question_4/q4.c](question_4/q4.c) | Récupération du statut du processus fils |
| [question_5/q5.c](question_5/q5.c) | Mesure du temps écoulé et affichage en millisecondes |
| [question_6/q6.c](question_6/q6.c) | Exécution avec arguments, déjà mise en place en question 2 |
| [question_7/q7.c](question_7/q7.c) | Redirection de la sortie et mise en place incomplète de la redirection de l’entrée |
| [auxiliary/aux.c](auxiliary/aux.c) · [auxiliary/aux.h](auxiliary/aux.h) | Écriture des chaînes, affichage du prompt et calcul de la durée |

## Compilation

Depuis la racine du dépôt, sur un environnement Linux avec GCC, la version de la question 7 se compile avec le fichier auxiliaire partagé.

```sh
gcc -Iauxiliary question_7/q7.c auxiliary/aux.c -o enseash
./enseash
```

Pour compiler une autre version, remplacer `question_7/q7.c` par le chemin correspondant dans le tableau.

## Question 1 — Message d’accueil et prompt

```c
write_str(STDOUT_FILENO,"Bienvenue dans le shell ENSEA \n"
                        "Pour sortir, ecrivez exit. \n");
```

Au lancement, le programme affiche les messages suivants sur la sortie standard.

```text
Bienvenue dans le shell ENSEA
Pour sortir, ecrivez exit.
enseash %
```

`write_str` écrit la chaîne avec `write`. Au démarrage, `has_status` vaut zéro et `print_status` affiche le prompt simple.

## Question 2 — Boucle de lecture et d’exécution

À chaque tour de boucle, le shell affiche le prompt et lit au plus `MAX_CMD_LEN - 1` octets sur l’entrée standard. Le code teste `n < 0` avant d’utiliser `n` comme indice. Après une lecture réussie, il ajoute le caractère de fin de chaîne `'\0'`, retire le retour à la ligne et ignore une ligne vide.

```c
ssize_t n = read(STDIN_FILENO, buf, MAX_CMD_LEN -1);
if(n<0){
    continue;
}
buf[n] = '\0';
char *newline = strchr(buf, '\n');
if(newline != NULL){
    *newline = '\0';
}
if(buf[0] == '\0'){
    continue;
}
```

Le shell crée ensuite un processus fils avec `fork`. Dans le fils, `execvp(argv[0], argv)` charge le programme demandé. Si cet appel échoue, le fils écrit un message d’erreur et se termine avec `_exit(EXIT_FAILURE)`. Dans le père, `waitpid` attend la fin du fils avant le retour au prompt.

```c
pid_t pid = fork();

if(pid < 0){
    write_str(STDERR_FILENO, "fork failed\n");
    continue;
}

if(pid == 0) {
    execvp(argv[0],argv);
    write_str(STDERR_FILENO, "exec failed\n");
    _exit(EXIT_FAILURE);
}else{
    waitpid(pid, &last_status, 0);
}
```

## Question 3 — Sortie du shell

Lorsque `read` renvoie zéro, le shell a atteint la fin de l’entrée standard. Dans un terminal, on peut provoquer cette situation avec **Ctrl+D** sur une ligne vide. Le shell reconnaît aussi la commande interne `exit` avec `strncmp(buf, "exit", 5)`. Dans les deux cas, il affiche `Tchau Tchau...` et sort de la boucle.

```c
if( n == 0){
    /* Ctrl + D (EOF)*/
    write_str(STDOUT_FILENO, "Tchau Tchau...\n");
    break;
}

/* … retrait du retour à la ligne et découpage … */

if(strncmp(buf,"exit",5) == 0){
    write_str(STDOUT_FILENO, "Tchau Tchau...\n");
    break;
}
```

## Question 4 — Récupération du statut

Le père récupère dans `last_status` le statut de fin du fils via `waitpid`, puis met `has_status` à 1. Le statut permettrait de distinguer une sortie normale avec `WIFEXITED` et `WEXITSTATUS` d’une terminaison par signal avec `WIFSIGNALED` et `WTERMSIG`.

```c
waitpid(pid, &last_status, 0);
has_status = 1;
```

La fonction `print_status` reçoit ce statut. Dans la version déposée, elle utilise uniquement `has_status` et la durée pour choisir le texte du prompt. L’affichage du code de sortie et du numéro de signal reste à implémenter.

```c
void print_status(int has_status, int status, long time) {
    char prompt[MAX_CMD_LEN];

    if (has_status) {
        snprintf(prompt, sizeof(prompt), "enseash [%ldms] %% ", time);
        write_str(STDOUT_FILENO, prompt);
    } else {
        write_str(STDOUT_FILENO, "enseash % ");
    }
}
```

## Question 5 — Mesure du temps écoulé

À partir de la question 5, le shell relève l’horloge `CLOCK_MONOTONIC` juste avant `fork`, puis après `waitpid`. L’écart mesure le temps écoulé entre ces deux relevés. `get_elapsed_time_ms` convertit la différence des secondes et des nanosecondes en millisecondes.

```c
clock_gettime(CLOCK_MONOTONIC,&start_time_cmd);
pid_t pid = fork();

/* … traitement de l’erreur de fork et exécution dans le fils … */

/* Dans le père */
waitpid(pid, &last_status, 0);
clock_gettime(CLOCK_MONOTONIC,&end_time_cmd);
has_status = 1;
```

Après une commande, le prompt suit le format `enseash [Nms] %`, où `N` est la durée entière. Le calcul est actuellement appelé dès le premier prompt, avant l’initialisation des deux horodatages. Il devrait être effectué seulement lorsque les deux relevés sont disponibles.

## Question 6 — Commandes avec arguments

Le découpage est présent dès la question 2. `strtok_r` sépare les mots sur les espaces, les tabulations et les retours à la ligne. Les éléments de `argv` pointent dans le tampon de lecture. La boucle réserve la dernière case pour le pointeur `NULL` attendu par `execvp`.

```c
argc=0;
char *token = strtok_r(buf," \t\n",&save_pointer);
while( token != NULL && argc<MAX_TOKEN_LEN-1){
    argv[argc++] = token;
    token = strtok_r(NULL," \t\n",&save_pointer);
}
argv[argc] = NULL;
```

Les versions `q5.c` et `q6.c` présentent le même comportement. Une commande comme `echo bonjour ENSEA` est transmise avec le nom du programme et ses deux arguments.

## Question 7 — Redirections

Le shell recherche une redirection dans les arguments découpés. Il prend le mot suivant comme nom de fichier et insère un pointeur `NULL` à la position de l’opérateur pour terminer `argv`. La boucle s’arrête à la première redirection reconnue. Les deux variables de redirection sont réinitialisées à chaque tour.

```c
for(int i =0; argv[i] != NULL; i++){
    if(strncmp(argv[i],">",1) == 0 && argv[i+1]){
        output_file = argv[i+1];
        argv[i] = NULL;
        break;
    }

    if(strncmp(argv[i],"<",1) == 0 && argv[i+1]){
        input_file = argv[i+1];
        argv[i] = NULL;
        break;
    }
}
```

- **Sortie avec `>`**. Dans le fils, `open` ouvre ou crée le fichier en écriture et tronque son contenu s’il existe. `dup2` redirige la sortie standard vers ce fichier avant le premier appel à `execvp`. La commande `echo bonjour > sortie.txt` illustre cette utilisation.
- **Entrée avec `<`**. Le code contient l’ouverture en lecture et la redirection vers `STDIN_FILENO`. Ce bloc est placé après un premier appel à `execvp`. Quand cet appel réussit, le fils est remplacé par le programme et le bloc de redirection d’entrée n’est jamais atteint. Pour terminer cette fonctionnalité, les deux blocs de redirection doivent précéder un unique appel à `execvp`.

```c
if(output_file){
    int fd = open(output_file, O_WRONLY | O_CREAT|O_TRUNC, 0644 );
    if(fd == -1) {write_str(STDERR_FILENO, "open failed\n"); exit(EXIT_FAILURE);}
    dup2(fd, STDOUT_FILENO);
    close(fd);
}

execvp(argv[0],argv);

if(input_file){
    int fd = open(input_file, O_RDONLY);
    if(fd == -1) {write_str(STDERR_FILENO, "open failed\n"); exit(EXIT_FAILURE);}
    dup2(fd, STDIN_FILENO);
    close(fd);
}

execvp(argv[0],argv);
```

## Conclusion

Ce TP nous a permis d’utiliser `fork`, `execvp` et `waitpid` pour séparer le shell des programmes qu’il lance, puis `open` et `dup2` pour rediriger la sortie standard. L’affichage du statut et la redirection de l’entrée restent à terminer. Les tubes (`|`) et l’exécution en arrière-plan (`&`) ne sont pas implémentés dans les versions déposées.

Nous avons utilisé l’IA pour comprendre les questions et le rôle des fonctions employées.
