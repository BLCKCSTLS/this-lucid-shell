# This Lucid Shell: Anleitung

## 1. Auf GitHub bauen

1. Auf github.com: **+** > **New repository**, Name `this-lucid-shell`, **Private**, **Create repository**.
2. **uploading an existing file** anklicken.
3. `ThisLucidShell.zip` entpacken. Aus dem Ordner `CMakeLists.txt`, `README.md` und den **ganzen Ordner**
   `Source` in den Browser ziehen. **Commit changes**.
4. **Add file > Create new file**. Als Name genau `.github/workflows/build.yml` eintippen,
   den Inhalt der Datei `build.yml` (die neue!) einfügen, **Commit changes**.
5. Tab **Actions**: warten, bis der Lauf fertig ist (ca. 10 Minuten).
6. Den Lauf anklicken, unten bei **Artifacts** `ThisLucidShell-plugin` herunterladen.

Erscheint ein rotes Kreuz, den fehlgeschlagenen Schritt öffnen und die letzten 30 Zeilen an Claude schicken.

## 2. Installieren

1. Download entpacken, bis `This Lucid Shell.component` erscheint (Zip im Zip).
2. Logic beenden. Im Finder **Cmd+Shift+G**, `~/Library/Audio/Plug-Ins/Components` eingeben, Datei hineinziehen.
3. Im Terminal, Zeile für Zeile:

       xattr -cr ~/Library/Audio/Plug-Ins/Components/"This Lucid Shell.component"
       codesign --force --deep --sign - ~/Library/Audio/Plug-Ins/Components/"This Lucid Shell.component"
       killall -9 AudioComponentRegistrar
       auval -v aumu Tlsh Pers

   Am Ende sollte `AU VALIDATION SUCCEEDED` stehen.
4. Logic starten: Software-Instrument > **AU Instruments > Personal > This Lucid Shell > Stereo**.

Nachtmeer bleibt installiert; alte Projekte funktionieren weiter.

## 3. Sample benutzen

**Load sample...** anklicken (oder eine Datei aus dem Finder auf das Plugin ziehen). WAV, AIFF, MP3, M4A, FLAC,
maximal die ersten 30 Sekunden. Das Sample wird im Logic-Projekt mitgespeichert. Presetwechsel behalten es.

| Mode | Was passiert |
|---|---|
| Loop | Das Sample selbst, als weicher Loop. C3 spielt die Originaltonhöhe |
| Cloud | Viele kleine Schnipsel rund um **Position**: flächige Textur. **Length** = Schnipselgröße |
| Clone | Die Klangfarbe wird nachgebildet: endlose, glatte Fläche ohne Rhythmus |
| Dub Chord | Eingebauter Sound, nach der Klangfarbe deines Beispiels berechnet. Braucht keine Datei |

**Level** regelt die Lautstärke des Samples, **Tune** stimmt in Halbtönen. Die Synth-Oszillatoren (Source)
lassen sich dazumischen. Bei Akkord-Samples wie deinem erklingt pro Taste der ganze Akkord: am besten
einzelne Töne spielen. Bei Einzeltönen wird die Tonhöhe automatisch erkannt.

Presets zum Start: **Sample Loop**, **Sample Cloud**, **Sample Clone**, **Deep Chamber**.

## 4. LFOs

Zwei LFOs, jeweils:
- **Wave:** Sine, Triangle, Saw Up, Saw Down, Square, Random Steps, Random Smooth, Sample Contour
  (Lautstärkeverlauf deines Samples), Sample Wave (eine Schwingung daraus)
- **Target:** Cutoff, Pitch, Volume, Pan, Sample Position, Detune, Choir, Haze, Memory, Echo, Reverb, Shimmer
- **Sync:** frei (**Rate**), im Songtempo (4 Takte bis 1/16) oder in Sample-Länge
- **Depth:** Stärke. Bei 0 % passiert nichts.

Ohne geladenes Sample verhalten sich die beiden Sample-Wellenformen wie Sine.

## Hinweis
Dein Beispiel stammt aus einer veröffentlichten Platte (Freund der Familie, "König der Welt"). Für dich privat
ist das Experimentieren eine Sache; wenn du Musik damit veröffentlichst, brauchst du die Rechte am Sample.
Gebaut mit JUCE (AGPLv3), für private Nutzung.
