# Lampada da comodino a gesti
 
Lampada LED da lettura regolata muovendo una mano davanti a un sensore di distanza ToF, senza toccarla. Firmware Arduino in un solo file, `main.cpp`.
 
Articolo: https://www.barattalo.it/making/lampada-da-comodino-gesture-controlled-con-arduino-nano-e-sensore-tof/
 
## Come lavorare qui
 
- Rispondi in italiano, in modo critico e conciso.
- Fai modifiche piccole, una correzione alla volta, senza riscrivere tutto il file.
- Le soglie e i tempi stanno in costanti con nome in cima al file.
- Non aggiungere librerie: la RAM è poca.
- Non puoi provare l'hardware: dopo ogni modifica compila, poi elenca cosa va verificato a mano sulla lampada.
 
## Hardware
 
| Parte | Dettaglio |
|---|---|
| Scheda | Supermini Nano, compatibile Arduino Nano: ATmega328P, 2 KB di RAM, bootloader vecchio |
| Sensore | VL53LXX-V2 (VL53L0X), I2C sui pin standard del Nano: SDA A4, SCL A5 |
| Luce | faretto LED 12 V, 2,7 W, GU5.3 |
| Pilotaggio | MOSFET IRLZ44N, gate sul **pin 9** (PWM, Timer1) con 220 ohm in serie |
| Alimentazione | 12 V 2 A; buck converter a 5 V per la scheda |
 
- Libreria: `Adafruit_VL53L0X`.
- Con PlatformIO, il bootloader vecchio corrisponde alla board `nanoatmega328` (non `nanoatmega328new`).
- I pin I2C sono dedotti dal codice, che usa i default della libreria: in caso di dubbi controlla lo schema nell'articolo.
 
## Comportamento voluto
 
| Distanza della mano | Effetto |
|---|---|
| oltre 600 mm | nessuno: la luce resta com'è |
| sotto 150 mm | spegne |
| 150-450 mm | dimmer, con la curva di `brightness()` |
| 450-600 mm | massimo |
 
- La luce cambia solo quando la mano si ferma nel campo per mezzo secondo (`STILL_MM`, `STILL_MS`). Una mano che passa o si allontana non cambia nulla.
- La regolazione non segue la mano in movimento: la mano si sposta, si ferma e la luce si adegua. È voluto.
- La dissolvenza da spenta al massimo dura circa 2 secondi (`STEP_MS`) e non dipende dalla velocità del sensore.
- Quando la mano esce, la luce mantiene l'ultimo livello. È voluto: non spegnerla.
- All'accensione la luce è spenta.
- Se il sensore non risponde all'avvio, la luce lampeggia ogni secondo.
 
## Scelte da non annullare
 
- **Stati del sensore:** `readDistance()` accetta `RangeStatus` 0 e 2. Su questa lampada la mano dà quasi sempre 2 (segnale debole) con distanze coerenti, il campo libero di solito 4. Accettando solo 0 la luce non si accende mai.
- **Lettura non bloccante:** il sensore misura in modalità continua e `loop()` non lo aspetta. Con `rangingTest()` ogni giro dura circa 40 ms e la dissolvenza va a scatti.
- **Distanza filtrata:** in `d += (x - d) / 8` la divisione intera ignora di proposito le variazioni sotto gli 8 mm, per evitare il tremolio a mano ferma.
- **PWM a 14 bit:** `setup()` imposta Timer1 a 16384 livelli e 488 Hz. Con i 256 livelli di `analogWrite()` si vedono i gradini a luce bassa. Non usare `analogWrite()` sul pin 9.
- **Dissolvenza sulla posizione:** si muove `currentPos` (0-255), non il PWM. Ogni passo vale circa +2% di luce, quindi il cambio appare uniforme.
- **Semplicità:** una versione precedente, con più filtri sovrapposti, è stata scartata perché troppo complicata. Prima di aggiungere un controllo, verifica se basta cambiare una costante.
 
## Correzioni da fare
 
Togli ogni voce quando è fatta e verificata.
 
### Gli oggetti fermi comandano la luce
 
Il sensore guarda in avanti. Un libro o un cuscino fermo entro 60 cm viene trattato come una mano e, dopo mezzo secondo, cambia la luce. Sotto i 15 cm la spegne e può impedire di riaccenderla.
 
Soluzione proposta, usando `ref` (dove si è fermato qualcosa) e `since` (da quando):
 
- Se qualcosa resta fermo per 5 secondi, memorizza la distanza come **sfondo** e smetti di aggiornare la luce.
- Ignora le letture vicine allo sfondo.
- Torna ad ascoltare quando il campo si libera, oppure quando la distanza si scosta dallo sfondo di oltre 80 mm (una mano passata davanti all'oggetto). Riparte allora l'attesa di mezzo secondo.
- Se all'avvio c'è già qualcosa nel campo, trattalo subito come sfondo.
 
Limite: un oggetto appena appoggiato è indistinguibile da una mano, quindi può cambiare la luce una volta, ma non deve continuare a farlo. I valori 5 s e 80 mm sono ipotesi da tarare sulla lampada.
 
## Miglioramenti da concordare prima
 
Cambiano il comportamento: chiedi conferma.
 
- **Frequenza PWM:** ora è 488 Hz. Se si nota sfarfallio si può alzare abbassando `PWM_TOP` (e `PWM_MIN` in proporzione), ma si perdono livelli. Controlla poi regolazione della luce e temperatura del MOSFET.
 
## Prove sulla lampada
 
1. Mano ferma a 10, 25 e 50 cm per almeno 3 secondi: spenta, luce bassa senza tremolio, massimo.
2. Mano che attraversa il campo senza fermarsi: nessun cambiamento.
3. Mano tolta a metà regolazione, di lato o all'indietro: la luce resta al livello raggiunto.
4. Sensore scollegato all'avvio: la luce lampeggia.
5. Dopo la correzione sugli oggetti fermi, libro fermo a 40 cm: dopo il blocco la luce non cambia più, e una mano davanti al libro funziona ancora.
6. Dopo la stessa correzione, accensione con un oggetto già davanti: la luce resta spenta.
 
## Parti stampate
 
I pezzi derivano da https://www.thingiverse.com/thing:4179301, con la testa modificata. Gli STL sono in millimetri.
 
- **Copie:** una di ogni pezzo, tranne `lampada-piede` che va stampato due volte. `lampada-schermo` è facoltativo e `lampada-provino-sensore` serve solo per le prove.
- **Montanti:** `lampada-montante-1` e `lampada-montante-2-speculare` sono speculari e non intercambiabili. Il secondo ha la canalina per il cavo e va a destra, guardando la lampada da davanti.
- **Sensore:** sta in orizzontale tra i due montanti, con i pin in alto, arretrato di circa 3 mm. La sede è modellata su una basetta di 25 x 10,8 mm, **ancora da verificare con il provino**.
 