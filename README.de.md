# M3 Trash

Die nächste Tonnen-Abholung und eine Zeitleiste der kommenden Tage auf einem Tessera-Bildschirm, im Material-3-Look von
[j0sp0r/m3-cards](https://github.com/j0sp0r/m3-cards): eine schlanke Fassung seiner Abfall-Karte, mit Hero und
Zeitleiste.

- **Hero**: der Wochentag der nächsten Abholung (oder die Tage, oder das Datum), mit den Tonnen und dem Abstand auf
  der Zeile darüber („Nächste Abholung: Bio · in 6 Tagen"). Heute und Morgen sind Wörter. Mehrere Tonnen am selben
  Tag werden zusammen genannt. Das Icon ist eine Tonne in der Farbe der nächsten Abholung; die Option **Tonnen an
  einem Tag** zeigt eine Tonne je Abholung an dem Tag, nebeneinander.
- **Zeitleiste**: die unterste Zeile des Hero, ein Punkt je Tonne über die kommenden Tage (7–28), mit heute, der
  Mitte und dem Ende darunter markiert. Tonnen am selben Tag stapeln sich, und eine Gruppe am Ende bleibt auf der
  Spur. Abholungen jenseits der Spanne werden weggelassen statt am Ende zu haufen. Ein Platz ohne Raum dafür zeigt
  nur den Hero.
- **Farben**: die des Bildschirms selbst — Papier blau, Bio grün, Wertstoffe und der Gelbe Sack gelb, Glas violett,
  Sperrmüll schiefergrau, der Rest grau, gelesen aus dem Namen der Tonne auf Deutsch, Englisch, Französisch und
  Niederländisch, wie die M3-Karte. Eine Tonne kann in Home Assistant umbenannt werden, um die Farbe zu lenken;
  Tessera-Kacheln nehmen keine eigene Farbe an.
- **Auf die Kachel tippen** für die kommenden Abholungen: eine Zeile je Tonne, die nächste zuerst, mit Farbe und Tag.
- Englisch, Deutsch und Niederländisch.

## Einrichtung

1. Das Plugin in Tessera zu einem Bildschirm hinzufügen. Der Bildschirm baut einmal.
2. In Layout die Kachel **Abfall** aus der Plugins-Gruppe der Bibliothek platzieren.
3. Im Inspektor die Tonnen angeben: je ein Sensor, bis zu sechs. Der Sensor einer Tonne ist einer von
   [Waste Collection Schedule](https://github.com/mampfes/ha-waste_collection_schedule), wie er kommt, oder mit dem
   Zustand die Tage bis zur Abholung (`value_template: '{{ value.daysTo }}'`) oder das Datum selbst
   (`{{ value.date }}`); jeder andere Sensor in einer dieser Formen funktioniert genauso. Eine Tonne, die ihre
   Nachricht so sendet wie die WCS-Sensoren es standardmäßig tun („Bio in 6 Tagen"), wird auch gelesen.
4. Wählen, womit der Hero führt — Wochentag, Tage oder Datum — und ob die Zeitleiste zeigt.

## Gut zu wissen

- Ein Sensor, der nicht verfügbar ist, fällt aus, bis er wieder einen Wert hat; ohne Tonne zum Zeigen sagt die Kachel
  das.
- Die Kachel rechnet mit der eigenen Uhr des Bildschirms und wechselt um Mitternacht.
- Die Spanne der Zeitleiste ist die **Zeitleiste in Tagen** der Kachel, 7 bis 28.
- Eine Karte zeigt die Tonnen der angetippten Kachel, in der Reihenfolge, in der sie kommen.