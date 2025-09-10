# TPC-C – Mini-Compilateur C (L3 Informatique 2024-2025) LIU Xuanshuo, CUI Xiang

Projet de compilation réalisé en troisième année de licence (Université …).  
Le compilateur **tpcc** prend en entrée un sous-ensemble de C (langage TPC) et :

1. **Analyse lexicale & syntaxique** – *flex* / *bison*  
2. **Analyse sémantique** – symboles, types, contrôle des usages  
3. **Génération de code** – assembleur x86‑64 au format **NASM ELF64**  
4. Options de traces : arbre syntaxique abstrait (AST) et tables des symboles  

## Sommaire

- [TPC-C – Mini-Compilateur C (L3 Informatique 2024-2025) LIU Xuanshuo, CUI Xiang](#tpc-c--mini-compilateur-c-l3-informatique-2024-2025-liu-xuanshuo-cui-xiang)
  - [Sommaire](#sommaire)
  - [Prérequis](#prérequis)
  - [Compilation](#compilation)
    - [Mode *release* (par défaut)](#mode-release-par-défaut)
    - [Mode *debug* avec Sanitizers](#mode-debug-avec-sanitizers)
    - [Cibles utilitaires](#cibles-utilitaires)
  - [Utilisation](#utilisation)
  - [Structure du dépôt](#structure-du-dépôt)
  - [Dépannage](#dépannage)

---

## Prérequis

| Outil | Version testée | Rôle |
|-------|----------------|------|
| **make** | ≥ 4.3 | orchestration |
| **clang / gcc** | clang 16 • gcc 13 | backend C |
| **flex** | 2.6 | analyse lexicale |
| **bison** | 3.8 | analyse syntaxique |
| **nasm** | 2.16 | assemblage ELF64 |
| **ld** (ou gcc/clang) | — | édition de liens |
| (optionnel) Sanitizers | intégré clang/gcc | debug mémoire |

> macOS (Apple Silicon) : installez Xcode CLI + Homebrew (`brew install flex bison nasm`).

---

## Compilation

### Mode *release* (par défaut)

```bash
make            # construit bin/tpcc
```

### Mode *debug* avec Sanitizers

```bash
make CFLAGS_EXTRA="-O0 -g -fsanitize=address,undefined -fno-omit-frame-pointer"
```

### Cibles utilitaires

```bash
make clean      # supprime obj/ et bin/

```

---

## Utilisation

```text
./bin/tpcc [OPTIONS] source.tpc
```

| Option | Effet |
|--------|-------|
| `-h`, `--help` | affiche l'aide et quitte |
| `-t`, `--tree` | imprime l'AST |
| `-s`, `--symtabs` | imprime toutes les tables des symboles |


Exemple :

```bash
./bin/tpcc -t -s < examples/fibo.tpc

```

Codes de retour :

| Valeur | Signification |
|--------|---------------|
| `0` | compilation sans erreur |
| `1` | erreur lexicale ou syntaxique |
| `2` | erreur sémantique |
| `3+` | erreur interne |

---

## Structure du dépôt

```text
.
├── src/              # tous les .c / .h
├── include/          # headers publics
├── obj/              # .o intermédiaires (généré)
├── bin/              # tpcc (généré)
├── test/
│   ├── good/         # programmes valides
│   ├── syn-err/      # erreurs syntaxiques
│   ├── sem-err/      # erreurs sémantiques
│   └── warn/         # warnings
├── rep/              # rapport PDF
├── Makefile
└── README.md
└── run_all.sh
```

---

## Dépannage

| Symptôme | Cause probable | Solution |
|----------|----------------|----------|
| `Bus error: 10` sur M1/M2 | `qsort()` appelé avec longueur 0 | Retour anticipé dans `sortFuncCol()` si `cur_len <= 1`. |
| `nano zone abandoned` | Sanitizers + nombreuses `malloc` | Inoffensif ; désactiver Sanitizers en production. |
| `.asm` ne se lie pas | NASM / ld versions incompatibles | Lier avec `gcc fibo.o`. |



> Université gustave eiffel , L3 Informatique, LIU Xuanshuo, CUI Xiang – Projet de Compilation 2024‑2025
