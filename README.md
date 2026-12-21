# Fault-Tolerant-Software-System

-----------------------------------------------------------------
Plan realizacije projekta:
MILESTONE-1 - Osnovni sistem i referentna implementacija

----------------------------------------------------------------------------------------------
Cilj: Implementirati funkcionalan PID regulator koji periodično upravlja simuliranim objektom.
---------------------------------------------------------------------------------------
  Zadaci:
  -------------------------------------------
      1.1 Odabrati simulirani objekat (predlog DC motor).
      1.2 Definisati matematicki model objekta.
      1.3 Implementirati simulaciju objekta u C++.
      1.4 Implementirati PID regulator u standardnom obliku.
      1.5 Implementirati periodicno izvrsacanje regulatora.
      1.6 Definisati ulazne parametre: zadatu vrednost (setpoint), pocetno stanje objekta i preiod izvrsavanja.
      1.7 Implementirati belezenje rezultata (vreme, setpoint, izlaz objekta, upravljacki signal).
      1.8 Testirati ponasanje sistema za nekoliko razlicitih ulaznih sekvenci.

  Rezultat prvog milestone-a 1: Potpuno funkcionalna nezasticena verzija sistema koja ce predstavljati referentnu implementaciju za ostatak projekta.

-------------------------------------------------------------------------------------------------------------------------------------------------------
MILESTONE-2 - Implementacija tehnika otpornosti na otkaz
-----------------------------------------------------------------------------------------------------------------------------------------------------
  Zadaci:
  ------------------------------------------------------------------------------------------------------------------------------------------------------
      2.1 Watchdog timer - Timing checks
        - Impementirati radni proces koji izvrsava PID regulator.
        - Implementirati zaseban watchdog proces.
        - Omoguciti radnom procesu da nakon svake uspesno zavrsene iteracije posalje signal watchdog procesu.
        - Implementirati detekciju isteka vremena.
        - Omoguciti watchdog procesu da prekine i ponovo pokrene radni proces.
        - Parametrizovati vreme isteka watchdog tajmera.
        - Testirati ponasanje sistema u slucaju zaglavljivanja radnog procesa i prekoracenja vremena izvrsavanja.

  -----------------------------------------------------------------------------------------------------------------------------------------------------------

  Rezultat 2.1: Sistem koji moze da detektuje vremenske anomalije i automatski restartuje radni proces. 

  ----------------------------------------------------------------------------------------------------------------------

      2.2 Checkpoint and restart
        - Definisati koje promenljive predstavljaju stanje sistema:
          - Stanje PID regulatora (integralna i prethodna greška).
          - Stanje simuliranog objekta.
          - Redni broj iteracije.
        - Implementirati čuvanje stanja sistema u checkpoint datoteku.
        - Implementirati učitavanje prethodno sačuvanog stanja.
        - Implementirati statički checkpoint.
        - Implementirati dinamički checkpoint sa ekvidistantnim postavljanjem.
        - Omogućiti parametrizaciju razmaka između checkpointa.
        - Implementirati nastavak izvršavanja od poslednjeg ispravnog checkpointa.
        
  -------------------------------------------------------------
  Rezultat 2.2: Sistem koji nakon restarta može da nastavi rad od prethodno sačuvanog stanja umesto da počne od početka.


  -----------------------------------------------------------------------------------------------------------------------

      2.3. CRC zaštita checkpointa
    ☐ Odabrati CRC algoritam.
    ☐ Implementirati izračunavanje CRC vrednosti prilikom čuvanja checkpointa.
    ☐ Sačuvati CRC zajedno sa podacima checkpointa.
    ☐ Implementirati proveru CRC vrednosti prilikom učitavanja.
    ☐ U slučaju neispravnog CRC-a odbaciti checkpoint.
    ☐ Omogućiti učitavanje prethodnog ispravnog checkpointa.
  ------------------------------------------------------------------------------------------------------------  
  Rezultat: Zaštita integriteta checkpointa i detekcija njegovog oštećenja.
  ------------------------------------------------------------------------------------------------------------
      2.4. Recovery blocks
    ☐ Implementirati test prihvatljivosti rezultata primarnog PID algoritma.
    ☐ Proveravati da li je upravljački signal u dozvoljenom opsegu.
    ☐ Proveravati maksimalnu dozvoljenu promenu upravljačkog signala između iteracija.
    ☐ Implementirati alternativnu verziju PID regulatora (predlog: inkrementalni PID).
    ☐ U slučaju neuspešnog testa vratiti stanje iz checkpointa.
    ☐ Ponoviti iteraciju korišćenjem alternativnog algoritma.
    ☐ Testirati prihvatanje primarnog algoritma i aktiviranje alternativnog algoritma.
   --------------------------------------------------------------------------------------------
  Rezultat: Sistem koji odbacuje neprihvatljiv rezultat primarnog algoritma i pokušava oporavak alternativnom implementacijom.
  ---------------------------------------------------------------------------------------------------------
    2.5. Provera ulaza i obrada izuzetaka
    ☐ Implementirati proveru opsega zadate vrednosti.
    ☐ Detektovati nagle promene zadate vrednosti.
    ☐ Detektovati nevalidna očitavanja senzora (NaN, beskonačnost i slično).
    ☐ Definisati reakciju na svaki tip neispravnog ulaza.
    ☐ Implementirati obradu izuzetaka.
    ☐ Definisati bezbedno stanje sistema u slučaju greške.
   ----------------------------------------------------------------------------------------------------------
  Rezultat: Sistem koji detektuje neispravne ulaze i reaguje bez nekontrolisanog ponašanja.
  
