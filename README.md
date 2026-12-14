# TP de Synthèse – Ensea in the Shell


## Objectif

L'objectif de ce TP est de réaliser enseash, un micro shell capable de lancer des commandes et d'afficher des informations sur leur exécution : code de retour (ou signal reçu) et temps d'exécution.

Le shell est écrit en C et repose uniquement sur les appels système vus en cours (read, write, fork, execvp, waitpid, open, dup2, clock_gettime). Conformément aux consignes, nous n'utilisons ni `printf` (qui gère son propre tampon et se mélange mal avec read/write) ni system.

## Organisation du dépôt

| Fichier | Contenu |
|---|---|
| `q1.c` | Message d'accueil et premier prompt |
| `q2.c` | Boucle REPL : lecture, exécution, retour au prompt |
| `q3.c` | Sortie du shell avec `exit` ou `<Ctrl>+D` |
| `q4.c` | Affichage du code de retour dans le prompt |
| `q5.c` | Mesure du temps d'exécution avec `clock_gettime` |
| `q6.c` | Exécution de commandes avec arguments |
| `q7.c` | Redirections `<` et `>` |
| `aux.h` / `aux.c` | Fonctions utilitaires (`write_str`, `print_status`, `get_elapsed_time_ms`) |

Chaque fichier `qN.c` part du fichier de la question précédente et y ajoute la fonctionnalité demandée.

### Compilation

```bash
gcc -Wall -Wextra -o enseash q7.c aux.c
./enseash
```

(remplacer `q7.c` par le fichier de la question voulue)

### Fonctions utilitaires (`aux.h`)

Pour ne pas répéter le même code d'affichage partout, nous l'avons regroupé dans trois fonctions :

- `write_str(fd, str)` : écrit une chaîne sur un descripteur de fichier avec `write`. Elle remplace `printf`.
- `print_status(has_status, last_status, elapsed_ms)` : affiche le prompt. Si une commande a déjà été exécutée, il contient aussi son code de retour (ou son signal) et sa durée.
- `get_elapsed_time_ms(start, end)` : calcule en millisecondes le temps écoulé entre deux `struct timespec`.

---

## Question 1 – Message d'accueil et prompt

Au lancement, le shell affiche un message d'accueil puis le prompt :

```c
write_str(STDOUT_FILENO,"Bem vindo ao Shell ENSEA \n"
                        "Para sair, escreva exit. \n");

print_status(has_status, last_status, get_elapsed_time_ms(start_time_cmd,end_time_cmd));
```

Nous écrivons directement sur `STDOUT_FILENO` avec `write` (via `write_str`). Comme aucune commande n'a encore été lancée, la variable `has_status` vaut 0 et `print_status` affiche un prompt simple, `enseash %`.

---

## Question 2 – Boucle REPL (Read–Eval–Print Loop)

Le shell tourne dans une boucle infinie qui répète trois étapes : lire une commande, l'exécuter, puis réafficher le prompt.

### a) Lecture de la commande

```c
ssize_t n = read(STDIN_FILENO, buf, MAX_CMD_LEN -1);

buf[n] = '\0';                        // make the buffer a valid C string
char *newline = strchr(buf, '\n');    // remove the '\n' added by <Enter>
if(newline != NULL){
    *newline = '\0';
}
if(buf[0] == '\0'){                   // empty line: show the prompt again
    continue;
}
```

`read` ne termine pas le tampon par `'\0'`. Nous lisons donc au plus `MAX_CMD_LEN - 1` octets pour garder la place du `'\0'` final. Nous remplaçons aussi le retour à la ligne de la touche Entrée, sinon le nom du programme serait par exemple `"date\n"` et `execvp` ne le trouverait pas.

### b) Exécution de la commande

Le shell ne peut pas appeler `exec` lui-même : son propre code serait remplacé par celui du programme et il disparaîtrait. Il crée donc d'abord un processus fils avec `fork`, et c'est ce fils qui se remplace par la commande :

```c
pid_t pid = fork();

if(pid < 0){
    write_str(STDERR_FILENO, "fork failed\n");
    continue;
}

if(pid == 0) {
    execvp(argv[0],argv);                       // child: becomes the command
    write_str(STDERR_FILENO, "exec failed\n");  // only reached if exec fails
    _exit(EXIT_FAILURE);
}else{
    waitpid(pid, &last_status, 0);              // parent: waits for the child
}
```

- `fork` renvoie `0` dans le fils et le PID du fils dans le père.
- Si `execvp` réussit, il ne revient jamais. Les lignes qui le suivent ne s'exécutent donc que si la commande est introuvable. Le fils doit alors se terminer avec `_exit` : sinon il continuerait la boucle et nous aurions deux shells en même temps.
- Le père attend la fin du fils avec `waitpid` avant de réafficher le prompt.

### c) Retour au prompt

Une fois la commande terminée, la boucle `while(1)` revient au début et réaffiche le prompt.

```
enseash % date
Mon Dec 14 11:38:25 CET 2026
enseash %
```

---

## Question 3 – Sortie avec `exit` ou `<Ctrl>+D`

Nous avons deux façons de quitter le shell :

```c
if( n == 0){
    /* Ctrl + D (EOF)*/
    write_str(STDOUT_FILENO, "Tchau Tchau...\n");
    break;
}
```

- **`<Ctrl>+D`** envoie une fin de fichier (EOF) sur l'entrée standard, et `read` renvoie alors `0`. Il faut traiter ce cas, sinon le shell lirait des lignes vides en boucle.

```c
if(strncmp(buf,"exit",5) == 0){
    write_str(STDOUT_FILENO, "Tchau Tchau...\n");
    break;
}
```

- **`exit`** est une commande interne du shell (*built-in*) : il ne lance aucun programme pour elle. Nous comparons sur 5 caractères, c'est-à-dire en comptant le `'\0'` final : seul le mot exact `exit` est reconnu, pas `exitfoo` par exemple.

Dans les deux cas, `break` fait sortir de la boucle et le programme se termine par `return EXIT_SUCCESS`.

---

## Question 4 – Affichage du code de retour ou du signal

`waitpid` remplit `last_status` avec l'état de fin du fils. Une fois la première commande exécutée, nous passons `has_status` à 1 :

```c
waitpid(pid, &last_status, 0);
has_status = 1;
```

Ensuite, `print_status` interprète `last_status` avec les macros de `<sys/wait.h>` :

- `WIFEXITED(status)` est vrai si le programme s'est terminé normalement. Son code de retour s'obtient avec `WEXITSTATUS(status)`, ce qui donne `[exit:N]`.
- `WIFSIGNALED(status)` est vrai si le programme a été tué par un signal. Le numéro du signal s'obtient avec `WTERMSIG(status)`, ce qui donne `[sign:N]`.

```
enseash % true
enseash [exit:0] % false
enseash [exit:1] % sleep 100      (tué depuis un autre terminal avec kill -9)
enseash [sign:9] %
```

---

## Question 5 – Mesure du temps d'exécution

Nous lisons l'horloge juste avant le `fork` et juste après le `waitpid` :

```c
clock_gettime(CLOCK_MONOTONIC,&start_time_cmd);
pid_t pid = fork();
...
waitpid(pid, &last_status, 0);
clock_gettime(CLOCK_MONOTONIC,&end_time_cmd);
```

La durée mesurée couvre donc toute la vie du processus fils. Nous utilisons `CLOCK_MONOTONIC` plutôt que `CLOCK_REALTIME`, car cette horloge ne recule jamais : un changement de l'heure système (NTP, réglage manuel) ne peut donc pas fausser la mesure.

Une `struct timespec` contient des secondes (`tv_sec`) et des nanosecondes (`tv_nsec`). `get_elapsed_time_ms` calcule la différence entre les deux instants et la convertit en millisecondes :

```
durée_ms = (fin.tv_sec − début.tv_sec) × 1000 + (fin.tv_nsec − début.tv_nsec) / 1 000 000
```

```
enseash % sleep 1
enseash [exit:0|1003ms] %
```

---

## Question 6 – Commandes avec arguments

Pour transmettre des arguments au programme, nous découpons la ligne en mots avec `strtok_r` :

```c
argc=0;
char *token = strtok_r(buf," \t\n",&save_pointer);
while( token != NULL && argc<MAX_TOKEN_LEN-1){
    argv[argc++] = token;
    token = strtok_r(NULL," \t\n",&save_pointer);
}
argv[argc] = NULL;
```

- Les séparateurs sont l'espace, la tabulation et le retour à la ligne.
- `strtok_r` place un `'\0'` après chaque mot dans `buf` : les éléments de `argv` pointent directement dans le tampon, sans aucune copie.
- La condition `argc < MAX_TOKEN_LEN-1` garde toujours une case libre pour le `NULL` final, qu'`execvp` attend en fin de tableau.
- Nous utilisons `strtok_r` (version réentrante) plutôt que `strtok`, qui garde son état dans une variable globale cachée.

Le tableau `argv` est ensuite passé à `execvp`, qui cherche le programme dans les répertoires du `PATH` :

```
enseash % hostname -i
10.10.2.245
enseash [exit:0|2ms] % echo a b c
a b c
enseash [exit:0|1ms] %
```

Dans notre code, le découpage en arguments est en place dès la question 2, car `execvp` a besoin d'un tableau `argv`. C'est pourquoi `q6.c` est identique à `q5.c`.

---

## Question 7 – Redirections `<` et `>`

### Repérage des opérateurs

Nous parcourons les arguments à la recherche de `>` ou de `<`. Le mot qui suit l'opérateur est le nom du fichier. L'opérateur est remplacé par `NULL` : le tableau `argv` se termine donc à cet endroit, et ni l'opérateur ni le nom du fichier ne sont transmis au programme.

```c
for(int i =0; argv[i] != NULL; i++){
    if(strncmp(argv[i],">",1) == 0 && argv[i+1]){
        output_file = argv[i+1];
        argv[i] = NULL;          // cut argv here: the program does not see "> file"
        break;
    }
    if(strncmp(argv[i],"<",1) == 0 && argv[i+1]){
        input_file = argv[i+1];
        argv[i] = NULL;
        break;
    }
}
```

`input_file` et `output_file` sont remis à `NULL` au début de chaque tour de boucle, pour qu'une redirection ne soit pas réappliquée à la commande suivante.

### Mise en place dans le fils

La redirection est faite **dans le fils**, après le `fork` et avant `exec`. Les descripteurs du shell lui-même ne sont donc pas modifiés :

```c
if(output_file){
    int fd = open(output_file, O_WRONLY | O_CREAT|O_TRUNC, 0644 );
    if(fd == -1) {write_str(STDERR_FILENO, "open failed\n"); exit(EXIT_FAILURE);}
    dup2(fd, STDOUT_FILENO);   // stdout (fd 1) now points to the file
    close(fd);                 // the original descriptor is no longer needed
}
```

- `open` avec `O_WRONLY | O_CREAT | O_TRUNC` ouvre le fichier en écriture, le crée s'il n'existe pas et le vide s'il existe. `0644` donne les droits `rw-r--r--` au fichier créé.
- `dup2(fd, STDOUT_FILENO)` fait pointer le descripteur 1 vers le fichier. Le programme lancé ensuite écrit sur sa sortie standard sans savoir qu'elle a été redirigée.
- Pour `<`, le principe est le même avec `O_RDONLY` et `STDIN_FILENO`.

Les descripteurs ouverts sont conservés par `exec`, ce qui fait fonctionner la redirection.

```
enseash % ls > filelist.txt
enseash [exit:0|1ms] % wc -l < filelist.txt
44
enseash [exit:0|4ms] %
```

---

## Limites connues et améliorations possibles

En testant le shell, nous avons relevé plusieurs points à corriger :

1. **Redirection d'entrée `<` faite trop tard** : dans `q7.c`, un premier `execvp` est appelé avant le bloc qui ouvre `input_file`. Si la commande existe, le processus est remplacé avant la redirection, et `<` n'a donc aucun effet. La correction consiste à supprimer ce premier `execvp` pour faire les deux redirections avant l'unique `exec`.
2. **Une seule redirection par commande** : à cause du `break`, la boucle s'arrête au premier opérateur trouvé. Une commande comme `sort < in.txt > out.txt` n'est donc pas gérée entièrement.
3. **Comparaison trop large des opérateurs** : `strncmp(argv[i], ">", 1)` reconnaît aussi `>>` ou `>fichier`. Comparer sur 2 caractères (`'\0'` compris) n'accepterait que le symbole exact.
4. **Premier calcul de durée** : `start_time_cmd` et `end_time_cmd` ne sont pas initialisées au premier tour de boucle. Ce n'est pas gênant tant que `print_status` n'affiche pas le temps quand `has_status` vaut 0.
5. **Lecture ligne par ligne** : chaque `read` est traité comme une seule commande. Au clavier, cela fonctionne. Mais si plusieurs lignes arrivent d'un coup (`printf "a\nb\n" | ./enseash`), seule la première est exécutée.
6. **Fonctionnalités non réalisées** : les questions 8 (pipes `|`) et 9 (exécution en arrière-plan avec `&`) n'ont pas été traitées. Pour le pipe, il faudrait créer un tube avec `pipe()`, lancer deux fils et relier la sortie de l'un à l'entrée de l'autre avec `dup2`. Pour l'arrière-plan, il faudrait garder une liste des processus lancés et les surveiller avec `waitpid(..., WNOHANG)`, puis avec `wait4` pour mesurer correctement leur temps d'exécution.

## Conclusion

Ce TP nous a permis de mettre en pratique la création de processus et la gestion de leurs entrées/sorties sous Unix. Nous avons utilisé le couple `fork` / `exec` pour lancer un programme sans perdre le shell, et `waitpid` avec les macros `WIFEXITED`/`WIFSIGNALED` pour connaître la façon dont il s'est terminé. Nous avons mesuré le temps d'exécution avec une horloge monotone, et redirigé les entrées et sorties avec `open` et `dup2`.

Nous avons aussi vu l'intérêt d'utiliser directement `read`/`write` plutôt que les fonctions de `stdio`, et l'importance des chaînes bien terminées par `'\0'` et des fonctions `strn…`, qui limitent la taille lue ou écrite.
