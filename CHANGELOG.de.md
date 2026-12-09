# Änderungen

## 0.1.6
- Der Name einer Waste-Collection-Schedule-Tonne erscheint auf Kachel und Karte ohne den Präfix des Geräts:
  „Waste Collection Schedule Altpapier" wird als „Altpapier" gezeigt, kurz genug für die kleinste Kachel.

## 0.1.5
- Die Kachel führt mit den Tonnen: ihre Namen in der ersten Zeile, wann sie kommen in der zweiten („In 6 Tagen", der
  Wochentag oder das Datum, wie die Option **Zweite Zeile** sagt). „Nächste Abholung" ist weg; eine eigene
  Beschriftung steht darüber, wenn du eine setzt, und die Option wählt jetzt die zweite Zeile.

## 0.1.4
- Eine Kachel, die je Abholung eine Tonne zeigt, lässt die zweite Tonne und ihr Icon nicht mehr auf die Wörter
  fallen: die Tonnen stehen nebeneinander und der Text beginnt hinter ihnen, oder unter ihnen, wenn der Platz für
  beides nicht reicht.
- Das Icon der Tonne ist auch im hellen Look auf seiner Tonne lesbar: die Tinte ist dort vertieft, wie im dunklen
  Look schon.

## 0.1.3
- Die Zeitleiste sitzt auf jeder Kachel unter dem Hero, nicht auf breiten daneben: Icons links, die Zeilen darüber,
  die Spur darunter.

## 0.1.2
- Auch das deutsche "grün" wird als grüne Tonne gelesen: eine "Grüne Tonne" war bisher grau, nicht grün.

## 0.1.1
- Ein Binsensor darf jetzt die Nachricht senden, die die Binsensoren von Waste Collection Schedule standardmäßig
  benutzen ("Bio in 6 days", "Plastikmüll in 10 tagen"): die Tage nach dem letzten " in " werden gelesen, so
  funktioniert eine solche Tonne ohne Wertvorlage.

## 0.1.0
- Eine Tonne, deren Sensor Tage zählt, wartet jetzt auf die Uhr des Bildschirms wie eine datierte, statt einen
  Wochentag ab 1970 zu zeigen, solange die Uhr nicht gestellt ist.
- Eine Sprache ohne Wortform für Tage liest als den Wochentag der Abholung statt "heute".
- Erste Version: die nächste Abholung und eine Zeitleiste der kommenden Tage, aus bis zu sechs Binsensoren, mit
  einer Karte, die sie in der Reihenfolge zeigt, in der sie kommen.