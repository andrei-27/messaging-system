####  Pîrlea Andrei 322CAa 2023-2024


# Aplicatie client-server TCP si UDP pentru gestionarea mesajelor

## Descriere

Proiectul consta in realizarea unei aplicatii care respecta modelul
client-server pentru gestiunea mesajelor.

## Descriere

Proiectul este format din doua componente principale:

- Server: Serverul actioneaza ca un broker, gestionand conexiunile de la
  clientii TCP si UDP. Administreaza abonamentele, primeste mesaje de la
  clientii UDP si le redirecționeaza catre clientii TCP corespunzatori.
- Abonat: Abonatul se conecteaza la server si se aboneaza la anumite subiecte.
  Primeste mesaje de la server si le afiseaza in consola.


## Functionalitatea Serverului

Serverul este responsabil pentru:

- Gestionarea Conexiunilor Clientului: Accepta conexiuni de la clientii TCP si
  UDP, atribuind fiecarui client un ID unic.
- Manipularea Abonamentelor: Mentine o lista de abonamente pentru fiecare
  client, urmarind subiectele la care sunt interesati.
- Procesarea Mesajelor UDP: Primeste mesaje de la clientii UDP, extrage
  subiectul si incarcatura utila si identifica abonatii corespunzatori.
- Redirectionarea Mesajelor catre Abonati: Trimite mesajele primite catre
  abonatii TCP corespunzatori, pe baza abonamentelor lor.


## Functionalitatea Abonatului

Abonatul indeplineste urmatoarele sarcini:

- Conectarea la Server: Stabileste o conexiune TCP cu serverul, furnizand ID-ul
  sau.
- Abonarea la Subiecte: Trimite solicitari de abonare la server, specificand
  subiectele la care doreste sa primeasca mesaje.
- Primirea Mesajelor: Asculta mesajele de la server si le afiseaza pe consola.
- Dezabonarea de la Subiecte: Trimite solicitari de dezabonare la server,
  eliminandu-se de pe lista de abonati pentru subiectele specifice.


## Wildcarduri

Aplicatia suporta abonamente cu wildcard, permitand abonatilor sa primeasca
mesaje pentru o gama de subiecte. Wildcard-urile pot fi utilizate la orice nivel
al ierarhiei subiectelor:

- `*`: Se potriveste cu orice nivel al subiectului.
- `+`: Se potriveste cu un singur nivel.


## Functionalitate

Serverul actioneaza ca un broker central, gestionand conexiunile de la abonatii
TCP si clientii UDP care publica mesaje. Serverul urmareste abonamentele
fiecarui client si redirectioneaza mesajele primite de la clientii UDP catre
abonatii TCP interesati, in baza subiectelor la care sunt abonati.

Abonatii se pot conecta la server si se pot inscrie la subiecte specifice
utilizand wildcards pentru a primi mesaje dintr-o gama larga de subiecte. Dupa
abonare, acestia primesc mesaje relevante pe consola.


## Extra

Mult prea multe probleme cu checkerul. Nu stiu tot ce face acolo dar mananca
bateria la greu, daca da fail trebuie sa dai restart la laptop ca nu mai vrea sa
mearga (nici daca schimbi portul), dupa fiecare rulare trebuie sa iei o pauza de
cateva minute daor pentru checker, daca e o greseala undeva, se propaga timeout
in quickflow si astepti cateva minute sa ruleze.
Extra la extra: nici nu stim daca o sa ruleze ok pe moodle, chiar daca pe local
merge.

Pe checker pe local merge de maxim tema - am zis sa las asta aici in caz ca sunt
probleme cu moodle/vm.
