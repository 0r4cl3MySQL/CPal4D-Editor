<div align="center">

# CPal4D-Editor

**Komplexní modovací nástroj, editor herních assetů a systém pro obnovu online žebříčků pro engine `CPal2d` od Centauri Production a sérii *CD-Romek*.**

<p>
  <img src="https://img.shields.io/badge/Platforma-Windows%20(x86%20%2F%20x64)-0078D6?style=flat-square&logo=windows&logoColor=white" alt="Platforma: Windows" />
  <img src="https://img.shields.io/badge/Jazyk-C%2B%2B17%2F20-00599C?style=flat-square&logo=cplusplus&logoColor=white" alt="C++" />
  <img src="https://img.shields.io/badge/UI-wxWidgets%203.3.1-2C6E91?style=flat-square" alt="wxWidgets 3.3.1" />
  <img src="https://img.shields.io/badge/Toolchain-Visual%20Studio%20%2F%20MSVC-5C2D91?style=flat-square&logo=visualstudio&logoColor=white" alt="Visual Studio" />
  <img src="https://img.shields.io/badge/Proxy%20DLL-Win32%20(x86)%20WinINet-2ea44f?style=flat-square" alt="Win32 Proxy DLL" />
  <a href="https://cdromek-revived.vercel.app">
    <img src="https://img.shields.io/badge/Webov%C3%BD%20port%C3%A1l-cdromek--revived.vercel.app-000000?style=flat-square&logo=vercel&logoColor=white" alt="Portál CD-ROMek Revived" />
  </a>
</p>

<p>
  <a href="#-přehled">Přehled</a> •
  <a href="#-hlavní-funkce">Funkce</a> •
  <a href="#-obnova-online-skóre-a-záloh-webscore-proxy">Obnova skóre</a> •
  <a href="#-upozornění">Upozornění</a>
</p>

</div>

---

## 📖 Přehled

**CPal4D-Editor** je aplikace pro Windows napsaná v **C++** a **wxWidgets**, pro úpravu her vytvořených v engine CPal2, primárně série her: *CD-Romek: Čtyřlístek*.

Klíčové vlastnosti editoru:

1. **Editor archivů a binárních formátů** — Prohlížení, dekódování, úprava a znovu zabalení formátů jak je například: `.res`, `.spr`, `.ans`, filtrační oblasti a data miniher, bez poškození původních offsetů enginu.
2. **2D pixelový editor ve textur** — Uprava spritů a textur přímo v editoru pomocí moderních nástrojů a zkratek bez nutnosti neustálého exportování do externích programů.
3. **Nástroje pro minihry a profily** — Prohlížeč a editor data miniher: *Skladník, Lasermania, Bomber Girl*, atd.., správa lokálního hráčského profilu uloženého v registrech Windows.
4. **Obnova online žebříčků (`WebScore Proxy`)** — Samostatná knihovna `version.dll`, která bez zásahu do `cdromek.exe` oživuje dávno nefunkční server `www.cdromek.cz`, anti-cheat ochrana s živým webovým portálem **[cdromek-revived.vercel.app](https://cdromek-revived.vercel.app)**.

---

## ✨ Hlavní funkce

### 🗂️ Inspektor archivů a binárních formátů
- Plná podpora archivních kontejnerů RES (`cdromek.res`, `speech.res` a souvisejících `.res` balíků).
- Nativní binární dekodéry a enkodéry například pro:
  - **Sprity (`.spr`)** — Dekódování paletizovaných i raw snímků se správným zpracováním průhlednosti.
  - **Animace (`.ans`)** — Prohlížení jednotlivých snímků, časování a přehrávání.
  - **Filtrační oblasti (`.flt`)** — Inspekce geometrie oblastí a hotspotů.
  - **Kolize (`.cbx`)** - Vizualizace kolizních polygonů, úprava pozic.
  - **Navigační cesty (`.pth`)** - Tvorba nových cest, automatické propojení, test změn velikosti postav.
- Nedestruktivní prohlížení a čistý workflow pro export a zpětný import dat.

### 🎨 Integrovaný 2D editor spritů a pixel-artu
Rychlá a přirozená práce se Sprity nebo texturou:

| Nástroj / Funkce | Chování a ovládání |
| :--- | :--- |
| **Štětec (Brush Engine)** | Nastavitelná tvrdost (hardness) a prolnutí okrajů (feathering) pro hladké i ostré pixel-art tahy. |
| **Dynamická změna velikosti** | Podržením **`Alt` + tažením myši** přímo na plátně plynule měníš velikost štětce. |
| **Rovné čáry** | Podržením **`Shift`** během kreslení uzamkneš tah do přímky. |
| **Posouvání plátna** | Podržením **`Mezerníku` + tažením** plynule posouváš přiblížený obraz. |
| **Obdélníkový výběr (Marquee)** | Výběr konkrétní oblasti pro izolované úpravy a kopírování. |
| **Kapátko (Eyedropper)** | Okamžité nabrání barvy přímo z aktivního plátna. |

### 💣 Nástroje pro minihry a hráčské profily
- **Editor miniher Skladáník, Lasermania, Bomber Girl** — Dedikovaný editor úrovní a dat pro minihry.
- **Inspektor a editor uložených pozic** — Čte a upravuje lokální profily v registrech Windows.
- **Označování upravených profilů** — Profily upravené přes Save Editor dostávají příznak `Modified`.

---

## 🏆 Obnova online skóre a záloh (`WebScore Proxy`)

Původní hry *CD-Romek* (čísla 14–42) obsahovaly systém pro odesílání medailí a obnovu profilu ze serveru `www.cdromek.cz`, který je už desítky let mimo provoz. Součástí **CPal 4D Editoru** je samostatná **32bitová (Win32 / x86) proxy knihovna `version.dll`**, která celý online systém vrací zpět k životu — **bez jakékoli úpravy původního `cdromek.exe`**.

## 📄 Upozornění

**CD-Romek** a engine **CPal2d** jsou duševním vlastnictvím studia **Centauri Production** a příslušných držitelů práv. *CPal 4D Editor* a *CD-Romek Revived* jsou nezávislé, nekomerční komunitní projekty zaměřené na archivaci a modování. Tento repozitář neobsahuje ani nešíří žádné autorsky chráněné herní soubory.
