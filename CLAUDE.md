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
| sotto 250 mm | spegne |
| 250-450 mm | dimmer, con la curva della tabella `dimmer[]` |
| 450-600 mm | massimo |
 
- La mano deve restare nel campo per 1 secondo prima che la luce cambi.
- Quando la mano esce, la luce mantiene l'ultimo livello. È voluto: non spegnerla.
- All'accensione la luce è spenta.
- Se il sensore non risponde all'avvio, la luce lampeggia ogni secondo.
 
## Correzioni da fare
 
In ordine di priorità. Togli ogni voce quando è fatta e verificata.
 
### 1. Gli oggetti fermi comandano la luce
 
Il sensore guarda in avanti. Un libro o un cuscino fermo tra 10 e 60 cm viene trattato come una mano e, dopo un secondo, cambia la luce.
 
Soluzione proposta:
 
- Se la distanza resta stabile (circa ±20 mm) per 5 secondi, memorizzala come **sfondo** e smetti di aggiornare la luce.
- Ignora le letture vicine allo sfondo.
- Torna ad ascoltare quando il campo si libera, oppure quando la distanza si scosta dallo sfondo di oltre 80 mm (una mano passata davanti all'oggetto). Riparte allora l'attesa di 1 secondo.
- Se all'avvio c'è già qualcosa nel campo, trattalo subito come sfondo.
 
Limite: un oggetto appena appoggiato è indistinguibile da una mano, quindi può cambiare la luce una volta, ma non deve continuare a farlo. I valori 20 mm, 5 s e 80 mm sono ipotesi da tarare sulla lampada.
 
### 2. Letture non valide accettate
 
Il codice scarta solo `RangeStatus == 4`, ma anche gli altri valori diversi da 0 indicano una misura inaffidabile.
 
- Accetta solo `RangeStatus` 0 e 2. Misurato sulla lampada: la mano dà sempre 2 (segnale debole) con distanze coerenti, il campo libero dà 4. Con il solo 0 la luce non si accende mai.
- Una singola lettura scartata non deve azzerare l'attesa di 1 secondo: considera il campo libero solo dopo alcune letture non valide consecutive (per esempio 5).
 
### 3. Overflow nella media
 
`d` è un `int`, che su AVR ha 16 bit (massimo 32767), e somma 10 letture. Con valori anomali intorno a 8190 bastano 5 letture per superarlo.
 
- Usa una variabile `long` separata per la somma.
 
### 4. L'attesa di 1 secondo salta ai bordi
 
`t0` parte con `d > MIN && d < MAX`, ma viene azzerato con `d < MIN || d > MAX`. A 100 o 600 mm esatti `t0` resta 0, `millis() - t0 > 1000` è già vero e la luce si muove subito.
 
- Usa `d >= MIN && d <= MAX` nel controllo che avvia `t0`.
- Meglio ancora: usa un booleano esplicito per lo stato, invece di `t0 == 0`.
 
### 5. Media sporca all'ingresso della mano
 
`last[]` parte da zeri e non viene svuotato quando la mano esce, quindi le prime medie mescolano dati vecchi. L'attesa di 1 secondo di solito lo nasconde.
 
- Svuota il buffer quando il campo si libera e dividi per il numero di letture presenti, non sempre per 10.
 
### 6. Tabella `dimmer[]` in RAM
 
Su AVR un array `const` globale occupa comunque RAM: qui 256 byte su 2048.
 
- Spostala in flash con `PROGMEM` e leggila con `pgm_read_byte()`.
 
## Miglioramenti da concordare prima
 
Cambiano il comportamento: chiedi conferma.
 
- **Velocità della dissolvenza:** la luce cambia di un passo per lettura, quindi dipende dal sensore. Con letture da circa 30 ms, da 0 a 255 servono circa 8 secondi. Si può legare a `millis()`.
- **Frequenza PWM:** la riga `TCCR1B` commentata porta il pin 9 a circa 31 kHz. Attivala solo se si nota sfarfallio, poi controlla regolazione della luce e temperatura del MOSFET.
 
## Prove sulla lampada
 
1. Mano a 15, 35 e 55 cm per almeno 2 secondi: spenta, luce bassa, massimo.
2. Mano che attraversa il campo in meno di 1 secondo: nessun cambiamento.
3. Mano tolta a metà regolazione: la luce resta al livello raggiunto.
4. Libro fermo a 40 cm: dopo il blocco la luce non cambia più, e una mano davanti al libro funziona ancora.
5. Accensione con un oggetto già davanti: la luce resta spenta.
6. Sensore scollegato all'avvio: la luce lampeggia.
 
## Parti stampate
 
I pezzi derivano da https://www.thingiverse.com/thing:4179301, con la testa modificata. Gli STL sono in millimetri.
 
- **Copie:** una di ogni pezzo, tranne `lampada-piede` che va stampato due volte. `lampada-schermo` è facoltativo e `lampada-provino-sensore` serve solo per le prove.
- **Montanti:** `lampada-montante-1` e `lampada-montante-2-speculare` sono speculari e non intercambiabili. Il secondo ha la canalina per il cavo e va a destra, guardando la lampada da davanti.
- **Sensore:** sta in orizzontale tra i due montanti, con i pin in alto, arretrato di circa 3 mm. La sede è modellata su una basetta di 25 x 10,8 mm, **ancora da verificare con il provino**.
 