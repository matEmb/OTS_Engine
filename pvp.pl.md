# Zasady PvP: stan obecny

Dotyczy świata Open PvP (`worldType = "expert-pvp"`, `pvpSupportRule = "same-side"`). Zasady sprawdzono w kodzie, a nie tylko w SPEC.md. Polska wersja pliku `pvp.md`; nazwy trybów (Dove, White Hand, Yellow Hand, Red Fist) zostają po angielsku, tak jak w kliencie.

---

## 1. Podstawowe pojęcia

| Pojęcie | Znaczenie |
|---|---|
| **Krawędź (A → B)** | Zapis, że A zrobił B coś szkodliwego: uderzenie, blok, debuff, dołączenie albo wybranie B jako celu. Trwa **60 s od ostatniej szkodliwej akcji A na B**. Każdy kierunek ma własny licznik. |
| **W agresji** | Gracz ma co najmniej jedną aktywną krawędź, daną lub otrzymaną. |
| **Walka** | Wszyscy gracze połączeni aktywnymi krawędziami. A–B i B–C to jedna walka z udziałem A, B i C. |
| **Otwarta para** | A i B mają aktywną krawędź w dowolnym kierunku. |
| **Oznaczony** | Ma czaszkę widoczną dla wszystkich: białą, czerwoną lub czarną. |
| **Atak usprawiedliwiony** | Nie daje białej czaszki ani punktów za nieusprawiedliwione zabójstwo (patrz punkt 2). |
| **Blokada wylogowania** | Nie można się wylogować. Trwa 60 s od ostatniej szkodliwej akcji, danej lub otrzymanej. |
| **Blokada PZ** | Nie można wejść do strefy ochronnej, także teleportem, łodzią ani przez drzwi. Trwa 60 s i dostają ją tylko niektórzy (patrz punkt 4). |

**Kogo PvP nigdy nie dotyczy:**

- **Obsługa (staff):** nie ma krawędzi, nikt jej nie blokuje i ona nikogo nie blokuje.
- **Gracze poniżej 7 poziomu:** nie można ich atakować, pola ich nie ranią, ściany i ciała ich nie blokują.
- **Gracze w PZ:** nic szkodliwego nie działa ani z PZ, ani do PZ.
- **Gracze przez pierwsze 10 s po zalogowaniu:** nie mogą atakować, poza oddaniem ciosu.
- **Areny PvP:** wszystko trafia, wszystko blokuje i nic nie jest zapisywane.

---

## 2. Usprawiedliwiony czy nieusprawiedliwiony

Atak A na B jest **usprawiedliwiony**, jeśli spełniony jest co najmniej jeden warunek:

1. B jest oznaczony (biała, czerwona lub czarna czaszka).
2. B zaatakował A w ciągu ostatnich 60 s (B ma aktywną krawędź do A), **i to nie A zaczął**. Jeśli A pierwszy zaatakował B, a B oddał, kolejne ataki A na B pozostają nieusprawiedliwione, dopóki A dalej atakuje B. Dopiero gdy A przestanie na 60 s, a B nadal atakuje, A może się bronić w sposób usprawiedliwiony.
3. B zabił A bez usprawiedliwienia w ciągu ostatnich 7 dni (A widzi u B pomarańczową czaszkę).
4. Gildie A i B są w stanie wojny.
5. B zaatakował **członka drużyny lub gildii A** albo gracza, do którego walki A dołączył, **gdy ten gracz był nieoznaczony**. Obrona przyjaciela z czaszką przed nieoznaczonym graczem jest nieusprawiedliwiona.

Wszystko inne jest **nieusprawiedliwione**: A dostaje **białą czaszkę** i blokadę PZ, a zabójstwo liczy się jako nieusprawiedliwione.

---

## 3. Tryby walki: kogo każdy tryb może atakować lub blokować

Wiersze czyta się od góry. Decyduje pierwszy pasujący.

| Kim jest B z punktu widzenia A | Dove | White Hand | Yellow Hand | Red Fist |
|---|---|---|---|---|
| Członek drużyny lub gildii A | Nie | Nie | Nie | Nie |
| B zaatakował A | Tak | Tak | Tak | Tak |
| B zaatakował członka drużyny lub gildii A | Nie | Tak | Tak | Tak |
| B jest oznaczony albo zabił A (pomarańczowa czaszka) | Nie | Nie | Tak | Tak |
| Wróg z wojny gildii | Nie | Tak | Tak | Tak |
| Ktokolwiek inny | Nie | Nie | Nie | **Tak, z białą czaszką** |

Ta tabela decyduje o **blokowaniu ciałem, blokowaniu ścianą i, przy włączonym trybie bezpiecznym, o atakach bezpośrednich.**

### Tryby tylko otwierają walkę (R-60b)

Tryb decyduje wyłącznie o tym, czy akcja może **rozpocząć** walkę z nowym graczem. Gdy para jest już otwarta, niezależnie od tego, jak się zaczęła (cios, cel, blok, ściana, dołączenie, dołączenie przez leczenie), tryb przestaje mieć znaczenie między tymi dwoma graczami:

- **ciało gracza blokuje** przeciwnika, także w trybie Dove;
- **wszystkie jego ściany blokują** przeciwnika, w jakimkolwiek trybie je postawiono;
- **wszystkie jego pola, bomby i summony ranią** przeciwnika;
- **ataki bezpośrednie trwają dalej** nawet przy włączonym trybie bezpiecznym.

Gracze spoza tej walki są dalej oceniani według trybu.

### Tryb bezpieczny (secure mode)

- **Włączony:** atak bezpośredni (wręcz, z dystansu, czar lub runa na jeden cel, debuff na jeden cel) musi być usprawiedliwiony **i** dozwolony przez tabelę. W przeciwnym razie gracz widzi komunikat „Turn secure mode off if you really want to attack unmarked players.”.

  **Wyjątek:** jeśli A ma już otwartą krawędź do B, może dalej atakować B. Walka zaczęta przy wyłączonym trybie bezpiecznym trwa po jego włączeniu albo po zmianie na surowszy tryb, także Dove, dopóki krawędź A nie wygaśnie.
- **Wyłączony:** gracz może **bezpośrednio** zaatakować każdego spoza swojej drużyny i gildii, w każdym trybie. Atak nieusprawiedliwiony daje białą czaszkę i blokadę PZ.
- **Wyłączony tryb bezpieczny nigdy nie pozwala atakom obszarowym, polom ani summonom trafiać nowych graczy.** Pozwala na to tylko Red Fist.
- **Red Fist wymusza wyłączenie trybu bezpiecznego** i blokuje przełącznik. Po wyjściu z Red Fist tryb bezpieczny zostaje wyłączony, dopóki gracz sam go nie włączy.
- **Czarna czaszka:** nie można wybrać Red Fist ani atakować, blokować i trafiać obszarowo graczy nieoznaczonych. Gracz, który dostanie czarną czaszkę w Red Fist, zostaje przełączony na Yellow Hand z włączonym trybem bezpiecznym.

---

## 4. Blokada PZ: kto ją dostaje

Atakujący dostaje 60 s blokady PZ za każdą szkodliwą akcję, **z wyjątkiem**:

- **Samoobrony:** ofiara zaatakowała go pierwsza.
- **Obrony członka drużyny lub gildii:** liczy się w White Hand, Yellow Hand i Red Fist, ale **nie w Dove**.
- **Pola lub bomby rzuconej poza Red Fist:** nigdy nie daje blokady PZ, niezależnie od tego, kogo trafi.
- **Dołączenia przez leczenie:** samo w sobie nie daje blokady PZ (patrz punkt 9).

Według trybu:

- **Dove i White Hand:** oddanie ciosu lub obrona daje tylko blokadę wylogowania.
- **Yellow Hand:** atak na gracza z czaszką, który nie atakował ciebie ani twojej drużyny lub gildii, daje blokadę PZ, mimo że jest usprawiedliwiony.
- **Red Fist:** tak samo jak Yellow Hand. Dodatkowo pole rzucone w Red Fist daje blokadę PZ **już w chwili rzucenia**, nawet jeśli nikogo nie trafi.
- **Ofiara:** za bycie atakowaną dostaje tylko blokadę wylogowania, nigdy blokadę PZ.
- **Nieusprawiedliwiony zabójca:** dostaje 15 min blokady wylogowania, blokadę PZ i białą czaszkę.

**Biała czaszka zawsze idzie w parze z blokadą PZ** (R-31). Dopóki gracz ma białą czaszkę, nie wejdzie do PZ, niezależnie od powyższych wyjątków. Czaszka i blokada PZ kończą się razem z blokadą wylogowania: 60 s po ostatniej akcji gracza w walce, wykonanej lub otrzymanej. Przykład: A atakuje nieoznaczonego B i dostaje białą czaszkę. B oddaje, a A dalej bije B (teraz w samoobronie). A ma białą czaszkę **i** blokadę PZ aż do 60 s po zakończeniu walki.

---

## 5. Ataki po kolei

| Akcja | Czy zaczyna walkę? | Kogo trafia |
|---|---|---|
| **Wybranie celu** (lista bitwy lub kliknięcie) | **Tak**, od razu, z dowolnej odległości, bez obrażeń. Krawędź jest odświeżana, dopóki cel jest wybrany. | Według trybu bezpiecznego i tabeli |
| **Cios wręcz lub z dystansu** | Tak (atak bezpośredni) | Tak samo |
| **Czar lub runa na jeden cel** | Tak (atak bezpośredni) | Tak samo |
| **Debuff na jeden cel** (paraliż, spowolnienie, wysysanie many…) | Tak, oceniany jak atak bezpośredni | Tak samo; liczy się też jako **szkoda** przy udziałach w zabójstwie |
| **Czar łańcuchowy** | Pierwszy cel: atak bezpośredni, jeśli to twój wybrany cel. Kolejne przeskoki: zasady obszarowe. | |
| **Czar, runa lub fala obszarowa, debuff obszarowy** | **Tylko w Red Fist** | **Red Fist:** wszyscy spoza drużyny i gildii, z otwarciem walki z każdym (wobec nieoznaczonych nieusprawiedliwiony → biała czaszka i blokada PZ). **Inne tryby, także z wyłączonym trybem bezpiecznym:** tylko gracze, z którymi masz już otwartą parę. Reszta jest pomijana: bez obrażeń i bez zapisu. |
| **Atak obszarowy trafiający członka własnej drużyny lub gildii** | — | Tylko jeśli macie wspólnego aktywnego przeciwnika (friendly fire): obrażenia wchodzą, nic nie jest zapisywane. W przeciwnym razie pomijany. |

**Obrażenia:**

- Gracz zadaje graczowi **50%** normalnych obrażeń, a graczowi z czarną czaszką **100%**.
- Bonusy z Wheel of Destiny działają tylko na własne ciosy bezpośrednie. **Pola, bomby, obrażenia rozłożone w czasie (palenie, trucizna, energia) i summony nigdy nie dostają tych bonusów.**
- Własne pole rani cię w 100%.

**Opóźnienie ataków obszarowych** (gracze **i** potwory):

- Po wyjściu z PZ, zmianie piętra (schody, drabina, dziura, lina) lub teleportacji **czary obszarowe, runy obszarowe i czary łańcuchowe są zablokowane przez 1 s.**
- Ciosy wręcz oraz czary i runy na jeden cel działają od razu.

---

## 6. Pola i bomby (ogień, trucizna, energia)

Pole zapamiętuje **tryb właściciela z chwili rzucenia**. Późniejsza zmiana trybu na nie nie wpływa.

| Rzucone w | Trafia | Zaczyna walkę? | Blokada PZ |
|---|---|---|---|
| **Red Fist** | Wszystkich spoza drużyny i gildii, którzy na nie wejdą lub na nim stoją | **Tak**: otwiera krawędź, wobec nieoznaczonych nieusprawiedliwioną (biała czaszka) | **Tak, przy rzuceniu**, nawet jeśli nikogo nie trafi; przy trafieniach zwykłe zasady PZ |
| **Dove, White Hand, Yellow Hand** | Tylko graczy, z którymi właściciel ma już otwartą parę | Nie | **Nigdy**; trafienia dają tylko blokadę wylogowania |

- **Własne pole lub bomba rani ciebie**, na każdym typie świata, w 100%. Niczego nie zapisuje: bez krawędzi, czaszki i blokady.
- **Nowe pole trafia graczy, którzy już stoją na jego polach**, także rzucającego, tak jakby właśnie na nie weszli.
- Kolejne tyknięcia obrażeń (palenie itd.) nie są oceniane ponownie, bo oceniono już cios, który je nałożył. Ich obrażenia nadal liczą się do udziałów w zabójstwie.
- Pole działa dalej, gdy właściciel się wyloguje, i nadal może spowodować nieusprawiedliwione zabójstwo. **Gdy właściciel zginie, wszystkie jego pola, bomby i ściany znikają** (R-87a).
- **Jak wygląda pole, zależnie od patrzącego:**
  - Pola potworów i mapy oraz twoje własne pola: zawsze aktywne.
  - Pole innego gracza rzucone w Red Fist: aktywne dopiero, gdy walczysz z jego właścicielem. Do tego czasu **wygląda na nieszkodliwe, ale cię rani**.
  - Pole rzucone w innym trybie: aktywne, jeśli by cię zraniło.
  - Pole sojusznika, które zraniłoby cię jako friendly fire: aktywne.
  - Obsługa i gracze poniżej 7 poziomu: każde pole gracza wygląda na nieszkodliwe.

---

## 7. Ściany (magic wall, wild growth)

**Ściana blokuje dokładnie tych, których zablokowałoby ciało jej właściciela** (punkt 8), według trybu właściciela **z chwili postawienia**.

| Tryb właściciela przy postawieniu | Ściana blokuje |
|---|---|
| Dove | **Tylko właściciela** oraz jego przeciwników w otwartej walce (patrz niżej) |
| White Hand | Graczy, którzy zaatakowali właściciela albo jego drużynę lub gildię |
| Yellow Hand | To samo co White Hand oraz każdego gracza z czaszką |
| Red Fist | Wszystkich poza drużyną i gildią właściciela |

- **Tabela dotyczy tylko graczy, z którymi właściciel jeszcze nie walczy.** Gdy właściciel i gracz mają otwartą walkę, **każda ściana właściciela blokuje tego gracza, w jakimkolwiek trybie ją postawiono** (R-60b).
- **Własna ściana zawsze blokuje właściciela.**
- Członkowie drużyny lub gildii nigdy nie są blokowani przez swoje ściany.
- **Wejście w ścianę, która cię blokuje, liczy się jak zablokowanie ciałem przez właściciela.** Otwiera lub odświeża krawędź właściciel → idący. Daje **tę samą** blokadę PZ i białą czaszkę co blok ciałem, a nie łagodniejsze zasady pól.
- Na arenie PvP ściana blokuje wszystkich. Obsługa i gracze poniżej 7 poziomu nigdy nie są blokowani.
- **Wygląd:**
  - Twoje ściany oraz ściany potworów i mapy: zawsze aktywne.
  - Ściana innego gracza: aktywna tylko wtedy, gdy by cię zablokowała **i** masz już otwartą parę z jej właścicielem. W przeciwnym razie wygląda na otwartą, ale i tak cię blokuje i zaczyna walkę. Potem wyświetla się jako aktywna.
- Ściany potworów nie należą do PvP i zawsze blokują.

### Stanie na magic wallu, nakładanie ścian i przedmioty pod ścianą (R-88)

- **Gracza stojącego na magic wallu można atakować** (wręcz, z dystansu, runami, czarami obszarowymi), jeśli pozwalają na to zwykłe zasady. Dotyczy to też potworów, zarówno jako atakujących, jak i celów.
- **Możesz postawić magic wall na magic wallach innych graczy**, jeśli żadna z nich nie jest twoja. Nowa ściana trafia na wierzch, a każda ściana znika w swoim czasie. Jeśli któraś ściana na tym polu jest twoja, dostajesz komunikat „There is not enough room”. Wild growth nie da się nakładać.
- **Możesz rzucać przedmioty na magic wall.** Lądują pod ścianą, więc nikt nie podniesie ich z mapy, dopóki ściana stoi.
- **Przedmioty spod magic walla można zabrać tylko przez Browse Field**, i tylko wtedy, gdy jesteś pierwszy na stosie własnego pola, czyli nikt nie stoi pod tobą.
- Gdy właściciel zginie, ściany z run też znikają (wcześniej to pominięto: R-87a obejmuje teraz runy magic wall i wild growth).

### Wycinanie wild growth (R-89)

Wild growth można wyciąć maczetą, także ten z runy, którego wcześniej nie dało się wyciąć.

- **Własny wild growth** oraz wild growth z mapy lub potworów: zawsze możesz wyciąć. Nic nie jest zapisywane.
- **Wild growth innego gracza**: wycięcie liczy się jako **atak na jego właściciela**, bez obrażeń.
  - Dozwolone, jeśli ty i właściciel **już ze sobą walczycie**, w dowolnym trybie i przy włączonym secure.
  - W przeciwnym razie dozwolone, jeśli twój tryb i przełącznik secure pozwalają zaatakować właściciela, tak samo jak uderzenie. To **otwiera walkę**: twoja krawędź do właściciela, z białą czaszką i blokadą PZ, jeśli atak jest nieusprawiedliwiony.
  - W pozostałych przypadkach odmowa z komunikatem „Turn secure mode off if you really want to attack unmarked players.” albo „You may not attack this player.”; nic się nie dzieje.
- Członkowie drużyny i gildii właściciela nie mogą go wyciąć. Właściciel nie musi być online.
- Samo wycięcie nie daje udziału w zabójstwie, tak jak wybranie celu.

---

## 8. Blokowanie ciałem (wchodzenie w gracza)

Dwie zasady; każda z nich wystarczy, żeby zatrzymać krok. Ściany stosują te same dwie zasady w imieniu właściciela (sekcja 7).

**Zasada 1 (R-59): przeciwnicy blokują się nawzajem.** Jeśli M i P walczą **ze sobą** (jeden z nich zaatakował, zablokował, wybrał jako cel albo dołączył przeciw drugiemu w ciągu ostatnich 60 s), żaden nie przejdzie przez drugiego, w dowolnym trybie. Nic nowego nie jest zapisywane poza odświeżeniem istniejącej krawędzi.

Samo bycie w walce **nie** wystarcza. Gracze po tej samej stronie walki oraz gracze z osobnych walk przechodzą przez siebie.

| Sytuacja (A zaatakował B; A ma białą czaszkę i blokadę PZ) | Nie przechodzą przez siebie | Przechodzą przez siebie |
|---|---|---|
| A zaatakował B | A i B | C i D, z A i z B |
| A zaatakował B, C zaatakował A | A i B, A i C | B i C |
| A zaatakował B i C | A i B, A i C | B i C |
| A zaatakował B, C i D zaatakowali A | A i B, A i C, A i D | B, C i D między sobą |
| A zaatakował B, C zaatakował D (dwie osobne walki) | A i B, C i D | A lub B z C lub D |

Tabela zakłada, że tryb nikogo nie blokuje obcych. Zasada 2 może dodać blokowanie.

**Zasada 2 (R-60): tryb blokującego może zablokować obcego i otworzyć walkę.** P stoi w miejscu, a M próbuje w niego wejść, i jeszcze ze sobą nie walczą.

| Tryb P | P blokuje M, gdy M… | Co dostaje M | Co dostaje P |
|---|---|---|---|
| Dove | nigdy (tylko Zasada 1) | przechodzi | nic |
| White Hand | zaatakował P albo drużynę lub gildię P | krok odrzucony | krawędź P → M, usprawiedliwiona, **bez blokady PZ** |
| Yellow Hand | jak wyżej **albo ma czaszkę** | krok odrzucony | krawędź P → M, usprawiedliwiona; **blokada PZ, chyba że M zaatakował P albo drużynę lub gildię P** |
| Red Fist | jest kimkolwiek spoza drużyny i gildii P | krok odrzucony | krawędź P → M; jeśli M jest nieoznaczony: **biała czaszka i blokada PZ dla P** |

- Każda odrzucona próba kroku liczy się od nowa. Trzymanie klawisza ruchu utrzymuje krawędź P i białą czaszkę P.
- P z czarną czaszką nie może zablokować nieoznaczonego M; M przechodzi.
- Tryb M nie ma znaczenia.

**Gdzie żadna zasada nie działa:** w PZ, w strefach bez PvP i poniżej 7 poziomu gracze przechodzą przez siebie jak w zwykłej Tibii. Obsługa serwera zawsze przechodzi. Członkowie drużyny i gildii nigdy się nie blokują.

**Przykład** (A ma białą czaszkę i atakuje B; C jest w Yellow Hand):

- A wchodzi w C lub w ścianę C: krok odrzucony (Zasada 2, tryb C blokuje graczy z czaszką). Otwiera się krawędź C do A; C dołącza do walki przeciw A; C dostaje blokadę PZ, bo A nie atakował C ani drużyny lub gildii C. Od tej chwili C blokuje A także Zasadą 1.
- B wchodzi w C albo C w B: przechodzą. Nie walczą ze sobą, a B nie ma czaszki.
- B wchodzi w ścianę C: przechodzi, z tego samego powodu.

---

## 9. Leczenie i wsparcie

Dotyczy leczenia, buffów, przyspieszenia, usuwania stanów i przekazywania many. Leczenie obszarowe sprawdza każdego gracza osobno i pomija tych, którym rzucający nie może pomóc.

**Zawsze dozwolone, niczego nie zapisuje:**

- leczenie siebie;
- leczenie gracza, który **nie jest w agresji**;
- leczenie gracza, **z którym walczysz**: masz z nim krawędź w dowolnym kierunku.

**Dozwolone w każdym trybie, także Dove, jeśli jesteś już po ich stronie:**

- atakujesz jednego z ich przeciwników albo dołączyłeś do ich walki.

**W pozostałych przypadkach decyduje tryb leczącego:**

| Tryb leczącego | Może leczyć | Skutek |
|---|---|---|
| **Dove** | Nikogo w cudzej walce | „You are not part of this fight.” |
| **White Hand** | **Nieoznaczonego członka drużyny lub gildii, który jest w walce** (ma ramkę), nawet przed pierwszymi obrażeniami | Tylko wsparcie; nie dołącza do walki |
| **Yellow Hand** | (a) **Każdego gracza z czaszką**: tylko wsparcie. (b) **Nieoznaczonego członka drużyny lub gildii, który jest atakowany**, nawet przed pierwszymi obrażeniami: leczący **dołącza do walki** | Dołączenie: krawędź leczący → każdy atakujący, którego leczący może zaatakować **z usprawiedliwieniem**. Ci atakujący widzą leczącego z żółtą czaszką. Leczący nie dostaje białej czaszki. |
| **Red Fist** | **Każdego** | Jak Yellow Hand (b) dla nieoznaczonego członka drużyny lub gildii pod atakiem; dla pozostałych tylko wsparcie |

**Koszt udanego leczenia kogoś w walce** (wsparcie lub dołączenie):

- 60 s blokady wylogowania.
- Żółta ramka na leczącym dla wszystkich w tej walce.
- **Blokada PZ dla leczącego tylko wtedy, gdy leczony ma blokadę PZ**, czyli przy leczeniu agresora. Leczenie obrońcy bez blokady PZ nigdy jej nie daje.
- **Udział pomocnika**: jeśli leczony w ciągu 5 min zabije kogoś bez usprawiedliwienia, leczący dostaje 0,5 udziału. Leczenie ofiary nigdy się nie liczy.

---

## 10. Dołączanie do walki

Do walki z nowym graczem można wejść na cztery sposoby:

1. **Atak bezpośredni lub wybranie celu**: w każdym trybie przy wyłączonym trybie bezpiecznym; przy włączonym według tabeli.
2. **Blok**: ciałem lub ścianą, według tabeli.
3. **Obrażenia obszarowe, z pola lub od summona w Red Fist.**
4. **Dołączenie do walki członka drużyny lub gildii**, z menu albo przez leczenie.

### Join Aggression (menu, pakiet 0x8E)

- **Tylko na członka twojej drużyny lub gildii, który jest w walce.** Do niczyjej innej walki nie można dołączyć.
- Dostajesz krawędź do **każdego** przeciwnika tego gracza, tak jakbyś zaatakował każdego z nich.
- **Wszystko albo nic**: odrzucone, jeśli choć jeden jest niedozwolony.
- Odrzucone także, jeśli stoisz w PZ, masz już krawędź z tym graczem albo któryś z jego przeciwników jest chroniony (PZ, poziom).

| Twoje ustawienie | Możesz dołączyć przeciw |
|---|---|
| **Tryb bezpieczny włączony**: każdy wynikający atak musi być usprawiedliwiony i dozwolony | **Dove**: tylko graczom, którzy zaatakowali ciebie. **White Hand**: graczom, którzy zaatakowali twoją drużynę lub gildię (bez PZ). **Yellow Hand**: także graczom z czaszką (PZ, chyba że pierwsi zaatakowali twoją drużynę lub gildię). **Red Fist**: tryb bezpieczny jest zawsze wyłączony, patrz niżej. |
| **Tryb bezpieczny wyłączony** | Każdemu spoza twojej drużyny i gildii. Nieusprawiedliwione krawędzie dają białą czaszkę i blokadę PZ. |

- Dołączenie daje blokadę wylogowania oraz zwykłe zasady PZ i białej czaszki dla każdej krawędzi.
- ⚠️ **Klient nigdy nie pokazał opcji „Join Aggression”.** Serwer obsługuje pakiet, ale nie wiadomo, kiedy klient pokazuje tę opcję. Dołączenie przez leczenie działa bez niej.

### Dołączenie przez leczenie

Patrz punkt 9: Yellow Hand i Red Fist, nieoznaczony członek drużyny lub gildii pod atakiem. Dołącza tylko przeciw atakującym, których możesz zaatakować z usprawiedliwieniem. Bez białej czaszki i bez PZ, chyba że leczony ma blokadę PZ.

---

## 11. Summony

- Summon zapamiętuje **tryb właściciela z chwili przywołania**.
- **Summon z Red Fist**: atakuje każdego spoza drużyny i gildii właściciela i otwiera walki w jego imieniu.
- **Inne tryby**: atakuje tylko graczy, z którymi właściciel ma już otwartą parę.
- Ciosy summona liczą się jako szkoda wyrządzona przez właściciela: odświeżają jego krawędzie i blokady, ale nie są atakami bezpośrednimi.
- Obrażenia summona **nie dostają bonusu z Wheel of Destiny** i wynoszą 50% wobec graczy.
- **Atak na summona lub familiara gracza to atak na jego właściciela**: dostajesz krawędź do właściciela, według tych samych zasad trybu bezpiecznego i tabeli. Możesz ich atakować dokładnie wtedy, gdy możesz zaatakować właściciela, a gdy już walczysz z właścicielem, możesz atakować także jego summony i familiara, nawet przy włączonym secure.
- Summonów i familiarów członków twojej drużyny lub gildii nie można atakować.
- **Własnego summona możesz zawsze zaatakować** (utevo res), w każdym trybie i przy włączonym secure: bezpośrednio, czarami obszarowymi lub polami. Nic nie jest zapisywane.
- **Własnemu familiarowi nigdy nie możesz zaszkodzić**, w żaden sposób.
- **Summony znikają, gdy ich właściciel zginie** (R-87a).

---

## 12. Przepychanie

- **Nie możesz przepchnąć gracza, który walczy, jeśli nie jesteś w tej samej walce** (połączony krawędziami).
- Graczy, którzy nie walczą, przepycha się normalnie.
- Obsługa może przepychać zawsze.
- Jeśli ramki są wyłączone dla świata, to ograniczenie też jest wyłączone.

---

## 13. Ramki (co widzi każdy patrzący)

| Ramka | Widzisz ją na T, gdy |
|---|---|
| **Żółta** | T to ty i jesteś w walce; albo ty i T macie krawędź w dowolnym kierunku; albo T pomaga w twojej walce (60 s od ostatniego leczenia) |
| **Pomarańczowa** | T walczy z członkiem twojej drużyny lub gildii i nie ma krawędzi z tobą |
| **Brązowa** | T jest w walce, w której nie bierzesz udziału |
| brak | T nie walczy albo jest w twojej walce bez krawędzi z tobą |

Ramki pokazują **obie** strony walki od pierwszej akcji, niezależnie od tego, kto zaczął. Znikają, gdy wygaśnie ostatnia krawędź. Są tylko wizualne; żadna zasada ich nie odczytuje.

---

## 14. Czaszki

| Czaszka | Kto widzi | Kiedy | Kiedy znika |
|---|---|---|---|
| **Biała** | wszyscy | nieusprawiedliwiona szkodliwa akcja | Razem z blokadą wylogowania (60 s po ostatniej akcji w walce, wykonanej lub otrzymanej). Po nieusprawiedliwionym zabójstwie po 15 min. **Zawsze idzie w parze z blokadą PZ na ten sam czas.** |
| **Żółta** | tylko oznaczony gracz M | nieoznaczony T atakuje M, gdy M jest oznaczony albo gdy T ma prawo zemsty na M; także gdy leczący dołącza przeciw M | gdy wygaśnie krawędź T do M (60 s) |
| **Pomarańczowa** | ofiara oraz zabójca u siebie | nieusprawiedliwione zabójstwo | po 7 dniach za każde zabójstwo albo gdy ofiara zabije zabójcę (usuwa najstarsze) |
| **Czerwona** | wszyscy | 3 dziennie / 5 tygodniowo / 10 miesięcznie nieusprawiedliwionych zabójstw | po 30 dniach, licząc od każdego nowego punktu |
| **Czarna** | wszyscy | przy czerwonej: 6 / 10 / 20 | po 45 dniach; pełny drop; odrodzenie z 40 HP i 0 many; 100% obrażeń PvP |
| **Zielona** | członkowie drużyny oraz gildii w czasie wojny | członkostwo | — |

---

## 15. Kiedy walka się kończy

- **Każda krawędź wygasa 60 s po ostatniej szkodliwej akcji w danym kierunku.** Liczy się też cel, który pozostaje wybrany, odrzucony krok w blokującego lub w ścianę, trafienia pól i summonów oraz dołączenie.
- Gdy wygaśnie ostatnia krawędź gracza:
  - znikają ramki;
  - znikają żółte czaszki;
  - biała czaszka kończy się razem z blokadą wylogowania;
  - blokada PZ kończy się po swoim czasie.
- Jeśli gracz w środku walki z niej wypadnie, walka dzieli się na dwie.
- **Śmierć** od razu usuwa wszystkie krawędzie zmarłego gracza. Kończą się jego biała czaszka, blokada wylogowania i blokada PZ; czerwona, czarna i pomarańczowa czaszka zostają.
- **Śmierć kończy też wszystko, co gracz po sobie zostawił** (R-87a):
  - znikają wszystkie jego ściany, pola i bomby na mapie oraz te postawione przez jego summony;
  - znikają wszystkie jego summony;
  - jego udział w śmierci innych graczy jest usuwany: jeśli drużyna zabije kogoś, kogo uderzył lub zablokował przed śmiercią, nie dostaje udziału, czaszki ani blokady.

  Odrodzony gracz może więc dostać czaszkę lub blokadę PZ tylko za coś nowego, co zrobi po odrodzeniu, na przykład blok w Red Fist albo leczenie towarzysza z blokadą PZ.
- Obrażenia rozłożone w czasie, które nałożył na wrogów, tykają dalej, ale nie liczą się nikomu.
- Zmiana trybu walki lub trybu bezpiecznego nie kończy walki. Zdobyte już czaszki i blokady zostają.

---

## 16. Nieusprawiedliwione zabójstwa

Przy śmierci serwer sprawdza **ostatnie 5 minut**. Gracz zostaje obciążony, jeśli spełnione są **wszystkie** warunki:

1. W tym czasie miał krawędź do ofiary.
2. **Faktycznie brał udział**:
   - zadał obrażenia; albo
   - zablokował ofiarę (ciałem lub ścianą); albo
   - nałożył na ofiarę debuff (paraliż lub inny szkodliwy stan); albo
   - leczył lub wspierał któregoś z zabójców.
3. **Co najmniej jedna** jego akcja wobec ofiary w tym czasie była nieusprawiedliwiona. Krawędź, która była nieusprawiedliwiona, pozostaje taka, nawet jeśli ofiara później oddała.
4. Nie jest w stanie wojny gildii z ofiarą.
5. Sam nie zginął po tym, jak brał udział (R-87a).

**Nie liczy się jako udział w zabójstwie:**

- samo wybranie ofiary jako celu z daleka;
- samo dołączenie do walki;
- leczenie ofiary.

**Udziały:**

- Do 5 zadających obrażenia dzieli **jedno zabójstwo** według obrażeń.
- Przy ponad 5 dzielą **5 zabójstw**, a nikt nie dostaje więcej niż jeden pełny udział.
- Każdy pomocnik bez obrażeń dodaje 0,5.
- Suma za jedną śmierć wynosi najwyżej 5.

Każdy obciążony dostaje pomarańczową czaszkę wobec ofiary na 7 dni. Zadający obrażenia dostają też 15 min białej czaszki, blokadę wylogowania i blokadę PZ.

---

## 17. Potwory

Potwory **nie** biorą udziału w PvP: nie mają krawędzi, czaszek ani ramek.

- **Opóźnienie ataków obszarowych o 1 s dotyczy także potworów.**
- Pola i ściany potworów zawsze wyglądają na aktywne i ranią lub blokują każdego.
- Ataki potworów na graczy nie są ograniczone żadną z tych zasad.
- Summon gracza jest traktowany jak jego właściciel (punkt 11).

---

## Rzeczy, które mogą nie być zgodne z oczekiwaniami

1. ~~Ściany w trybie Dove blokują tylko właściciela.~~ Naprawione: w otwartej walce każda ściana blokuje przeciwnika właściciela, w jakimkolwiek trybie ją postawiono (R-60b).
2. **Członek drużyny lub gildii nie może przepchnąć walczącego towarzysza**, dopóki nie dołączy do jego walki. Zasada brzmi „tylko z tej samej walki”, więc dotyczy też sojuszników.
3. ~~R-59: każdych dwóch walczących się blokuje.~~ Naprawione: blokują się tylko przeciwnicy; gracze po tej samej stronie i z osobnych walk przechodzą (sekcja 8).
4. **Leczenie własnego przeciwnika** jest dozwolone w obie strony: atakujący może leczyć ofiarę, a ofiara atakującego.
5. ~~White Hand nie może leczyć towarzysza, którego atakujący tylko wybrał jako cel.~~ Zmienione: wystarczy, że towarzysz jest w walce (ma ramkę); obrażenia, debuff ani blokada nie są potrzebne (R-70a). Towarzysza z czaszką nadal mogą leczyć tylko Yellow Hand i Red Fist.
6. **Dołączenie przez leczenie nigdy nie daje leczącemu białej czaszki.** Pomija atakujących, których nie można zaatakować z usprawiedliwieniem, i nie odrzuca leczenia.
7. **Opcja Join Aggression w menu** nigdy nie pokazuje się w kliencie. Strona serwera działa.
