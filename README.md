# IMAK

IMAK est un mini-langage de programmation écrit en C. L’outil lit un fichier `.imak`, le traduit en code C, le compile avec GCC puis exécute le programme.

```
fichier.imak → lexer → parser → fichier.c → GCC → fichier.exe
```

## Prérequis

- Windows
- GCC (MinGW, fourni avec Dev-C++) accessible dans le `PATH` : vérifier avec `gcc --version`

## Installation et utilisation

Dans un terminal, à la racine du projet :

```
gcc src/main.c src/lexer.c src/parser.c -o imak.exe
.\imak.exe exemples\exemple.imak
.\imak.exe exemples\calcultrice.imak
```

## Exemple

```
# Table de multiplication
program
    number n
    number i
    number r

    show "Entrez un nombre : "
    read n

    for i from 1 to 10 step 1 do
        r = n * i
        show r
    endfor
end program
```

## Syntaxe

| IMAK | Équivalent en C |
|---|---|
| `program` … `end program` | `main()` |
| `number`, `reel`, `precision` | `int`, `float`, `double` |
| `charactere`, `txt` | `char`, chaîne de caractères |
| `constant` | `const` |
| `show`, `read` | `printf`, `scanf` |
| `check` / `orcheck` / `otherwise` / `endcheck` | `if` / `else if` / `else` |
| `choose` / `option` / `other` / `endchoose` | `switch` / `case` / `default` |
| `for i from 1 to 10 step 1 do` … `endfor` | `for` |
| `repeat (condition) do` … `endrepeat` | `while` |
| `cast` … `again while (condition)` | `do … while` |
| `stop`, `skip` | `break`, `continue` |

Opérateurs : `+ - * % == != < > <= >= && || !`

Commentaires : `# sur une ligne` ou `/ sur plusieurs lignes /`

## Limites actuelles

- Pas de division : le symbole `/` sert aux commentaires.
- La lecture d’un `txt` avec `read` ne prend qu’un seul mot.
- Le lancement automatique du programme est prévu pour Windows.

## Structure du projet

```
src/       code source (main, lexer, parser)
exemples/  programmes .imak
docs/      rapport et présentation
```

## Équipe

Imane Belkhiri, Maroua Touil, Aya Assali, Khaoula Elhassouny  
Suptech Informatique, 1re année, 2026–2027
