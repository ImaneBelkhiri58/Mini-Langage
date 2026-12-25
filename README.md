# 🚀 IMAK

![Langage](https://img.shields.io/badge/Langage-C-blue)
![Compilateur](https://img.shields.io/badge/Compilateur-GCC-green)
![Plateforme](https://img.shields.io/badge/Plateforme-Windows-orange)
![Projet](https://img.shields.io/badge/Projet-1re%20année-purple)

> [!NOTE]
> IMAK est un mini-langage de programmation réalisé en C. L’outil lit un fichier `.imak`, le traduit en C, le compile avec GCC puis exécute le programme.

```
fichier.imak → lexer → parser → fichier.c → GCC → fichier.exe
```

## 🛠️ Prérequis

- Windows
- GCC (MinGW, fourni avec Dev-C++)

> [!TIP]
> Vérifiez que GCC est installé avec `gcc --version`.

## ▶️ Installation et utilisation

Dans un terminal, à la racine du projet :

```bash
gcc src/main.c src/lexer.c src/parser.c -o imak.exe
.\imak.exe exemples\exemple.imak
.\imak.exe exemples\calcultrice.imak
```

## 📝 Exemple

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

## 📚 Syntaxe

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

**Opérateurs :** `+ - * % == != < > <= >= && || !`

**Commentaires :** `# sur une ligne` ou `/ sur plusieurs lignes /`

## ⚠️ Limites actuelles

> [!WARNING]
> - La division n’est pas prise en charge : le symbole `/` sert aux commentaires.
> - La lecture d’un `txt` avec `read` ne prend qu’un seul mot.
> - Le lancement automatique du programme est prévu pour Windows.

## 📁 Structure du projet

```
src/         code source (main, lexer, parser)
exemples/    programmes .imak
docs/        rapport et présentation
README.md    description du projet
```

## 👩‍💻 Équipe

Imane Belkhiri, Maroua Touil, Aya Assali, Khaoula Elhassouny

**Suptech Informatique**, 1re année, 2026–2027
