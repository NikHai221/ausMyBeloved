---
author: Meno Priezvisko
lang: slovak
---

\pagebreak

*Táto šablóna používa formát [Pandoc markdown](https://garrettgman.github.io/rmarkdown/authoring_pandoc_markdown.html). Na uvedenom odkaze nájdete dokumentáciu k formátovaniu rôznych častí dokumentu. Šablóna obsahuje ukážku základného formátovania, ktoré je na vypracovanie dokumentácie postačujúce. **Štruktúru dokumentu (sekcie, podsekcie a zlomy strán (`\pagebreak`)) nemeňte.** Text, ktorý je formátovaný kurzívou, po použití šablóny odstráňte. V hlavičke dokumentu upravte meno autora.*


# Návrh aplikácie
*V tejto sekcii popíšte návrh Vašej aplikácie. Návrh doplňte UML diagramom tried -- vnútorný pohľad na vlastné triedy, použité ÚŠ stačí vo forme hlavičky triedy.*

*Obrázky umiestnite do podpriečinku `img`. Na vkladanie použite nasledujúcu syntax:*

![UML diagram tried](img/doc-uml-example.png "Alternatívny popis obrázku"){ width=35% }

## UML
*Na vytvorenie UML diagramov **odporúčame** použiť nástroj [PlantUML](https://plantuml.com/). UML však môžete tvoriť aj v akomkoľvek inom Vami preferovanom nástroji.*

\pagebreak

# Použité údajové štruktúry
*V tejto sekcii uveďke aké údajové štruktúry ste použili. Zdôvodnite vhodnosť použitia každej štruktúry. Na konci sekcie uveďte zoznam štruktúr, ktoré sú prebraté z cvičení.*

## Prebraté údajové štruktúry
Implementácia nasledujúcich údajových štruktúr je prebratá z cvičení:
- Štruktúra 1
- Štruktúra 2

## Štruktúra 1
*Zdôvodnenie vhodnosti použitia štruktúry.*

## Štruktúra 2
*Zdôvodnenie vhodnosti použitia štruktúry.*

\pagebreak

# Ďalšie požiadavky
*Ak ste nevypracovali niektorú z úrovní, tak príslušnú podsekciu vymažte.*

## Úroveň 1
*Ďalšie požiadavky úrovne v zmysle zadania.*

## Úroveň 2
*Ďalšie požiadavky úrovne v zmysle zadania.*

## Úroveň 3
*Ďalšie požiadavky úrovne v zmysle zadania.*

## Úroveň 4
*Ďalšie požiadavky úrovne v zmysle zadania.*

\pagebreak

# Používateľská príručka
*V tejto časti popíšte, ako sa Vaša aplikácia používa.*

\pagebreak

# Programátorská príručka
*V tejto sekcii popíšte ako by postupoval programátor, ak by chcel rozšíriť Vášu aplikáciu. Na popis použite UML diagramy a/alebo ukážky zdrojového kódu.*

```cpp
#include <iostream>
int main() {
  std::cout << "Hello world!\n";
}
```
