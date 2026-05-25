---
author: Nikolas Gabriel ILončiak
lang: slovak
---

\pagebreak

<!-- *Táto šablóna používa formát [Pandoc markdown](https://garrettgman.github.io/rmarkdown/authoring_pandoc_markdown.html). Na uvedenom odkaze nájdete dokumentáciu k formátovaniu rôznych častí dokumentu. Šablóna obsahuje ukážku základného formátovania, ktoré je na vypracovanie dokumentácie postačujúce. **Štruktúru dokumentu (sekcie, podsekcie a zlomy strán (`\pagebreak`)) nemeňte.** Text, ktorý je formátovaný kurzívou, po použití šablóny odstráňte. V hlavičke dokumentu upravte meno autora.* -->


# Návrh aplikácie
<!-- *V tejto sekcii popíšte návrh Vašej aplikácie. Návrh doplňte UML diagramom tried -- vnútorný pohľad na vlastné triedy, použité ÚŠ stačí vo forme hlavičky triedy.*

*Obrázky umiestnite do podpriečinku `img`. Na vkladanie použite nasledujúcu syntax:* -->
Aplikácia je navrhnutá na načítavanie, spracovanie, analýzu a filtrovanie sieťových tokov (Flow records) z formátu CSV. Hlavným cieľom bolo zabezpečiť efektívne vyhľadávanie a kategorizáciu dát podľa zdrojových IP adries a umožniť nad nimi rôzne operácie (filtrovanie, triedenie, výpis).

-  Načítanie dát: Vstupné CSV dáta sú po spustení aplikácie spracované modulom csv_loader.
Záznamy sú konvertované do inštancií štruktúry FlowRecord, pričom IP adresy sú parsované do
vlastnej štruktúry IP (pole 4 bajtov). Platné záznamy sa ukladajú do počiatočnej kolekcie
DataFrame.

-  Kategorizácia (Strom): Z načítaných dát sa vybuduje n-árny explicitný strom
(MultiWayExplicitHierarchy). Úrovne stromu (0 až 3) zodpovedajú jednotlivým oktetom
zdrojovej IP adresy. Na úrovni 4 (listy) sa ukladajú odkazy na konkrétne sieťové toky, ktoré z
danej adresy odišli. O navigáciu v tomto strome sa stará trieda HierarchyNavigator.

-  Rýchly prístup (Tabuľka): Paralelne s hierarchiou sa záznamy indexujú do vyhľadávacieho
stromu Treap (ipTable), kde kľúčom je presná zdrojová IP adresa a hodnotou je sekvencia
smerníkov na záznamy.

-  Spracovanie a Filtrovanie: Pre aplikovanie filtrov je navrhnutá trieda UniProc, ktorá využíva
návrhový vzor podobný Visitor / Strategy. Prechádza poskytnutou sekvenciou a na základe
vybraného predikátu (lambda funkcie) aplikuje požadovanú operáciu (uloženie do nového
zoznamu alebo priamy výpis).

-  Zoraďovanie: Ak používateľ požiada o zoradenie vyfiltrovaných dát, obalovacia trieda Sorter
využije algoritmus QuickSort nad poľom záznamov podľa zvoleného komparátora (napr. trvanie
toku alebo počet paketov).

<!-- ![UML diagram tried](img/UML.png "Alternatívny popis obrázku"){ width=90% } -->



## UML
<!-- *Na vytvorenie UML diagramov **odporúčame** použiť nástroj [PlantUML](https://plantuml.com/). UML však môžete tvoriť aj v akomkoľvek inom Vami preferovanom nástroji.* -->
UML diagram sa nahchádza v súboroch tejto dokumentácie, konkrétne v súbore 
\newline semestral_project/UML/UML.puml. Dôvodom je veľkosť diagramu, ktorý by v dokumentacií nebol čítateľný. 

\pagebreak

# Použité údajové štruktúry
<!-- *V tejto sekcii uveďke aké údajové štruktúry ste použili. Zdôvodnite vhodnosť použitia každej štruktúry. Na konci sekcie uveďte zoznam štruktúr, ktoré sú prebraté z cvičení.* -->


## Prebraté údajové štruktúry
<!-- Implementácia nasledujúcich údajových štruktúr je prebratá z cvičení:
- Štruktúra 1
- Štruktúra 2 -->
Pre splnenie požiadaviek aplikácie boli zvolené nasledujúce dátové štruktúry z knižnice libds, pričom ich výber bol zohľadnený tak, aby čo najlepšie sedel do našej práce:

## ds::amt::MultiWayExplicitHierarchy
<!-- *Zdôvodnenie vhodnosti použitia štruktúry.* -->
Modelovanie sietí a IP adries má hierarchicky charakter. IP adresa sa skladá zo 4 oktetov, čo presne zodpovedá hĺbke stromu. Explicitný prístup so smerníkmi na synov bol zvolený preto, že z hľadiska počtu hodnôt oktetu (0-255) môže mať jeden uzol variabilný a teoreticky až 256 synov. Použitie stromu umožňuje používateľovi plynule prechádzať po jednotlivých podsietiach až k listom, čo je pri analýze sietí kľúčové. Zložitosť presunu v strome závisí len od stupňa konkrétneho uzla.

## ds::adt::Treap
<!-- *Zdôvodnenie vhodnosti použitia štruktúry.* -->
Aplikácia vyžaduje okrem postupného prechádzania stromom aj okamžité vyhľadanie všetkých záznamov ku konkrétnej zdrojovej IP
adrese. Treap bol zvolený pre jeho výborné vlastnosti – vkladanie, vyhľadávanie aj mazanie prebieha v očakávanom čase. Keďže prichádzajúce IP adresy nemusia byť náhodne rozložené, náhodné priority v Treape chránia strom
pred degradáciou na spojitý zoznam.

## ds::amt::ImplicitSewuence
<!-- *Zdôvodnenie vhodnosti použitia štruktúry.* -->
Použitá v uzloch (listoch) hierarchie a v Treape na ukladanie smerníkov (FlowRecord*). Implicitná sekvencia (implementovaná pomocou poľa) je ideálna pre situácie, kde pridávame prvky primárne na koniec a požadujeme rýchly náhodný prístup pri neskoršom triedení (QuickSort) a iterovaní (UniProc).

\pagebreak

# Ďalšie požiadavky
<!-- *Ak ste nevypracovali niektorú z úrovní, tak príslušnú podsekciu vymažte.* -->

## Úroveň 1
<!-- *Ďalšie požiadavky úrovne v zmysle zadania.* -->
V tejto časti sme vytvorili vlastný univerzálny algoritmus (UniProc), ktorý v aplikácii slúži na prechádzanie, filtrovanie a následné spracovanie dát.
Tu je jeho UML diagram aktivít, ktorý jednoducho ukazuje, ako funguje krok za krokom:


![UML diagram aktivít](img/Aktiv.png "Alternatívny popis obrázku"){ width=35% }

## Úroveň 2
Proces transformácie dát a ich následné ukladanie do štruktúrovanej stromovej hierarchií prebieha v aplikácii prostredníctvom funkcie buildIPHierarchy. Táto funkcia berie ako svoj vstup referenciu na dynamické pole už načítaných sieťových záznamov FlowRecord. Na začiatku budovania tejto hierarchie sa v objekte typu MultiWayExplicitHierarchy vytvorí koreňový uzol, označovaný ako root. Tento uzol slúži ako bod pre celú sieťovú architektúru a jeho hodnota oktetu je nastavená na hodnotu mínus jeden. Táto hodnota vyjadruje, že uzol nereprezentuje žiadnu konkrétnu časť IP adresy, ale slúži ako most medzi jednotlivími časťami IP adries. Následne algoritmus spušťa cyklus, ktorý začne jednotlivé záznami flowRekodru. 

Vkladanie sieťového záznamu do stromu prebieha v štyroch úrovniach, ktoré zodpovedajú štyrom oktetom zdrojovej IPv4 adresy. Na každej úrovni algoritmus prehľadáva existujúcich synov aktuálneho uzla. Ak nájde zhodu s hľadaným oktetom, prejde naň; ak takáto vetva neexistuje, vytvorí nový uzol pomocou metódy emplaceSon. Tento proces končí na štvrtej úrovni v liste stromu, kde sa už nevytvárajú žiadni ďalší synovia. Namiesto toho sa do listu pomocou metódy emplaceLast bezpečne uloží výhradne smerník na pôvodný sieťový záznam.

Z hľadiska časovej zložitosti trvá vloženie jedného záznamu konštantný čas $\mathcal{O}(1)$, pretože strom má fixnú hĺbku štyri a každý uzol má maximálne 256 synov. Spracovanie kompletnej sady $N$ záznamov má preto prísne lineárnu asymptotickú zložitosť $\mathcal{O}(N)$. Priestorová zložitosť je taktiež vysoko efektívna vďaka deduplikácii – adresy so zhodnými počiatočnými oktetmi zdieľajú spoločné nadradené uzly. Operačná pamäť sa pri veľkých dátových sadách šetrí aj tým, že v listoch nie sú klonované celé objekty sieťových tokov, ale len ich pamäťové smerníky. 


![demonštračný obrázok hierarchie](img/Tree.png "Alternatívny popis obrázku"){ width=90% }

## Úroveň 3
V tejto úrovňi sme pridavali tabulku. Táto tabuľka slúži na uchovávanie ukazovateľov na už načítané údaje o sieťových tokoch, ktoré boli spracované v prvej úrovni. Týmto prístupom sa zabezpečilo rýchle vyhľadávanie bez nutnosti duplikovania samotných dát v operačnej pamäti. Súčasťou je aj analýza časovej zložitosti operácií vlož a nájdi pre zvolenú tabuľku. Teoretické predpoklady pre tieto operácie závisí od použitej dátovej štruktúry. Ak bol použitý Binárny vyhľadávací strom alebo Treap, očakávaná priemerná časová zložitosť pre operácie vyhľadania a pridania by mala byť $O(\log n)$. Napriek vyššie stanoveným teoretickým predpokladom nám však reálne merania času vykonávania operácií vlož a nájdi bohužiaľ nevyšli podľa očakávaní. Namerané hodnoty sa výrazne odchyľujú od asymptotickej teoretickej zložitosti $O(n)$.

![Vlož do tabuľky](img/Insert.png "Alternatívny popis obrázku"){ width=90% }

![Nájdi v tabuľke](img/Find.png "Alternatívny popis obrázku"){ width=90% }

## Úroveň 4
V tejto časti bolo hlavnou úlohou implementovať triediaci algoritmus určený na utriedenie prvkov v sekvenčnej priamej údajovej štruktúre. Keďže zadanie  vyžadovalo, aby mal tento algoritmus časovú zložitosť lepšiu ako $\mathcal{O}(n^{2})$, ideálne riešenie bol zvolený a použitý Quicksort. Práca spočívala predovšetkým v správnom návrhu architektúry, a preto bol samotný triediaci algoritmus zapuzdrený do svojho vlastného, samostatného objektu, čím sa stala jeho implementácia nezávislá od ostatných častí celého projektu. 

Ďalším dôležitým krokom bolo riešenie pravidiel porovnávania prvkov. Tieto komparátory, konkrétne napríklad compareDurations a comparePackets, neboli natvrdo zakódované priamo v algoritme, ale boli vyriešené formou lambda funkcií, teda pomocou std::function. Vďaka tomuto prístupu sa docielila veľká flexibilita, čo v praxi znamená, že podmienku tridenia je možné kedykoľvek dynamicky meniť len poskytnutím inej lambda funkcie. Tento spôsob tak umožňuje triediť dáta podľa rôznych parametrov úplne bez nutnosti akokoľvek zasahovať do samotného zdrojového kódu triediaceho algoritmu.

\pagebreak

# Používateľská príručka
<!-- *V tejto časti popíšte, ako sa Vaša aplikácia používa.* -->
Aplikácia je konzolová. Vyžaduje sa zadanie cesty k vstupnému CSV súboru prostredníctvom argumentu príkazového riadka pri spustení (súbor s údajmi). Ak zadáte neplatný názov alebo súbor neexistuje, program upozorní na chybu a ukončí sa. V prípade úspešného načítania dát sa na pozadí vybuduje strom a tabuľka, následne sa zobrazí hlavné menu. Po spusteni aplikacie mame nasledovne 5 volieb, ktoré možeme zadávať číselnými hodnotami do konzoly.

1. Go deeper into sub-branch - Umožní vybrať konkrétny oktet (z ponúkaných dostupných vetiev) a posunúť sa tak do konkrétnejšej podsiete.

2. Go one level up - Vráti používateľa o úroveň vyššie v strome

3. Filter / Print records in the current subtree - Zozbiera všetky záznamy z aktuálneho
podstromu a umožní nad nimi spustiť filtre:
    - Filter by destination IP and Ports: Zadáva sa IP, voliteľná maska siete a interval portov.
    - Filter by transferred bytes: Intervalový filter pre objem dát.
    - No filter: Vyberie všetky. Následne systém ponúkne možnosť výsledky zoradiť (podľa dĺžky toku alebo počtu paketov) pred ich vypísaním do konzoly.

4. Quick seartch via table: Umožňuje zadať presnú zdrojovú IP adresu. Program okamžite
vyhľadá príslušné toky z Treap tabuľky bez nutnosti manuálneho prechádzania
hierarchiou.

5. Exit: Ukonci program


\pagebreak

# Programátorská príručka
<!-- *V tejto sekcii popíšte ako by postupoval programátor, ak by chcel rozšíriť Vášu aplikáciu. Na popis použite UML diagramy a/alebo ukážky zdrojového kódu.* -->
Jadrom univerzálneho spracovania dát v aplikácii je trieda UniProc so svojou šablónovou metódou execute. Tento algoritmus abstrahuje proces prechádzania (iterovania) dát, ich filtrovania a následného spracovania do jedného univerzálneho volania.
/newline Metóda vyzerá nasledovne:

```cpp
template <typename Iterator, typename Predicate, typename Processor>
void execute(
  Iterator begin, Iterator end,
  Predicate predicate, Processor processor);
```
Funkčnosť algoritmu v súčastnosti:

1. Iterátory (begin, end): Algoritmu je jedno, či prechádza DataFrame, ImplicitSequence alebo štandardný std::vector. Stačí mu odovzdať iterátory na začiatok a koniec kolekcie.

2. Predikát (predicate): Reprezentuje podmienku (filter). Ak funkcia/lambda vráti true, záznam prešiel filtrom. V aktuálnom kóde sa takto filtruje napríklad podľa počtu prenesených bajtov (lambda vráti true, ak sú bajty v zadanom intervale) alebo podľa cieľovej IP a portov. Ak nechceme filtrovať, použije sa dummy predikát predicateAlwaysTrue.

3. Procesor (processor): Definuje, čo sa má vykonať s prvkami, ktoré prešli predikátom. V projekte sa procesor využíva na dve rôzne veci: Výpis na obrazovku: 
    - Procesorom je funkcia printRecord.
    - Ukladanie do novej štruktúry: Procesorom je lambda, ktorá vkladá vyfiltrované dáta (napríklad pomocou metódy push_back alebo emplaceLast) do novej kolekcie určenej pre triedenie (napr. pred spustením QuickSort).

Vďaka návrhu cez šablóny je pridanie nového predikátu (filtra) veľmi jednoduché a nevyžaduje žiadne zásahy do samotnej triedy UniProc alebo iných existujúcich ÚŠ. Napady pre pridanie dalšieho predikátu by mohol byť napriklad filter podla trvania toku (Duration). Tento predikat by bol vytvorený pomocou labda funkcie.
