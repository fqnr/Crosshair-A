# Crosshair A

Ein Crosshair-Editor für Windows. Du baust dir dein Crosshair zusammen oder malst es Pixel für Pixel, und es liegt dann in der Mitte vom Bildschirm über deinem Spiel.

![Screenshot](docs/screenshot.png)

Eine einzelne Exe, keine Installation, kein Account.

## Benutzen

1. `Crosshair.exe` starten. Beim ersten Start sind fünf Crosshairs zum Ausprobieren dabei.
2. Links eins auswählen oder mit **+** ein neues anlegen.
3. Rechts einstellen. Die Vorschau in der Mitte zeigt genau die Pixel, die später auf dem Bildschirm landen.
4. Das Spiel auf **randloses Fenster** oder Fenstermodus stellen.

Das Fenster kannst du minimieren, das Crosshair bleibt da. Wenn du das Programm schließt, ist es weg.

Mit **F8** blendest du das Crosshair ein und aus. Für eine andere Taste auf den F8-Knopf klicken und die neue drücken, auch Kombinationen wie Strg+F2 gehen. Wird die Taste rot angezeigt, benutzt sie schon ein anderes Programm.

## Was man einstellen kann

### Formen

- Innere und äußere Linien, jeweils mit Länge, Dicke und Abstand
- Jede Seite einzeln an oder aus. Ohne die obere hast du ein T-Crosshair.
- Punkt, eckig oder rund, auf Wunsch in einer eigenen Farbe
- Kreis mit Radius und Dicke
- Umrandung, damit man das Crosshair auch auf hellem Hintergrund sieht
- Farbe, Deckkraft und Drehung

### Zeichnen

Ein Raster mit 31 x 31 Pixeln. Linke Maustaste malt, rechte radiert. Gespiegelt wird standardmäßig in beide Richtungen, du musst also nur ein Viertel zeichnen. Das lässt sich abschalten.

**Aus Formen** übernimmt das, was du unter „Formen“ eingestellt hast, als Pixel. Was nicht ins Raster passt, wird abgeschnitten. Wenn dir das Ergebnis im Spiel zu klein ist, stell unter „Bild“ die Größe höher.

### Sonstiges

- **Position** verschiebt das Crosshair, falls die Mitte in deinem Spiel nicht die Mitte vom Monitor ist.
- **Bei rechter Maustaste ausblenden** ist für Spiele, die beim Zielen ihr eigenes Visier haben.
- **Monitor** legt fest, auf welchem Bildschirm das Crosshair erscheint.
- Die farbigen Punkte über der Vorschau ändern nur den Hintergrund der Vorschau.
- Das Mausrad über der Vorschau zoomt.
- Doppelklick auf eine Zahl neben einem Regler, dann kannst du den Wert eintippen.
- Strg+Z macht Änderungen rückgängig, solange du nicht zu einem anderen Crosshair wechselst. Gelöschte Crosshairs kommen damit nicht zurück.

Ob die Oberfläche hell oder dunkel ist, richtet sich nach Windows.

## Crosshairs weitergeben

Jedes Crosshair ist eine Textdatei im Ordner `crosshairs` neben der Exe, der Dateiname ist der Name in der Liste. Zum Weitergeben reicht es, die Datei zu verschicken. Der andere legt sie in seinen `crosshairs`-Ordner und startet das Programm neu.

Die übrigen Einstellungen stehen in `settings.ini`. Weil alles neben der Exe gespeichert wird, sollte sie nicht in `C:\Programme` liegen, dort fehlen die Schreibrechte.

## Selbst kompilieren

Du brauchst Windows 10 oder 11 (64 Bit) und die [Visual Studio Build Tools](https://visualstudio.microsoft.com/de/downloads/) mit „Desktopentwicklung mit C++“. Ein normales Visual Studio mit C++ geht auch.

Dann `build.bat` doppelklicken. Den Compiler sucht sich das Skript selbst, die fertige Datei liegt danach in `dist\Crosshair.exe`.

Läuft das Programm noch, bricht der Build ab, weil Windows die Exe nicht überschreiben lässt. Also vorher schließen.

Wer das Skript aus einem anderen Skript aufruft, hängt `nopause` an, dann wartet es am Ende nicht auf einen Tastendruck:

```bat
build.bat nopause
```

ImGui 1.92.9 liegt in `src\imgui`, heruntergeladen werden muss nichts.

### Aufbau

| Datei | Inhalt |
| --- | --- |
| `src/main.cpp` | Fenster, Direct3D 11, Hauptschleife, Hotkey |
| `src/ui.cpp` | komplette Oberfläche |
| `src/app.cpp` | Crosshair-Liste, Einstellungen, Rückgängig |
| `src/crosshair.cpp` | zeichnet das Crosshair, lädt und speichert die Dateien |
| `src/overlay.cpp` | das durchsichtige Fenster über dem Spiel |

## Probleme

**Im Spiel ist nichts zu sehen.**
Meistens läuft das Spiel im exklusiven Vollbild. Auf randloses Fenster umstellen. Sonst prüfen, ob „Crosshair anzeigen“ an ist und der richtige Monitor ausgewählt ist.

**Das Crosshair verschwindet beim Rechtsklick.**
Dann ist „Bei rechter Maustaste ausblenden“ an.

**Es sitzt nicht genau in der Mitte.**
Im Fenstermodus zählt die Mitte vom Monitor, nicht die vom Spielfenster. Entweder randlos spielen oder die Position anpassen.

**Werde ich dafür gebannt?**
Das Programm legt nur ein Fenster über den Bildschirm. Es liest keinen Spielspeicher und verändert keine Spieldateien. Manche Spiele verbieten Overlays aber trotzdem, also schau vorher in die Regeln. Versprechen kann ich da nichts.

## Verwendet

[Dear ImGui](https://github.com/ocornut/imgui) von Omar Cornut, MIT-Lizenz. Der Lizenztext liegt in `src/imgui/LICENSE.txt`.
