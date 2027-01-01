# Rannikko

West Coast -tyyppinen syntikka (VST3 + Standalone, Windows), Buchla Music Easelin ja 259/292-moduulien hengessä. Ääni syntyy FM:stä ja aaltotaittajasta, ja sen muotoilee **lowpass gate**. Siinä vaktrooli avaa suotimen ja voimakkuuden yhtä aikaa ja sulkeutuu luonnollisen hitaasti. Tuloksena on orgaaninen "plok"-isku.

Ääniketju (per ääni, 8-äänisesti polyfonisesti, oskillaattorit, taittaja ja LPG:n tulon kyllästys 8× ylinäytteistettyinä):

modulaatio-oskillaattori → FM / AM → pääoskillaattori → taittaja → lowpass gate (vaktrooli) → jousikaiku → turvaketju

Ulkoasu on Music Easelin henkinen: kerman värinen alumiinipaneeli, värikoodatut osiot,
pystyliukusäätimet ja värilliset Buchla-nupit. Alhaalla on **kosketuslevy** (Buchla 218 -henkinen),
jota voi soittaa hiirellä: vaakaveto liukuu levyltä toiselle, ja mitä alempaa levyä painaa, sitä
enemmän painetta. Banaaniliittimet ovat koristetta.

![Käyttöliittymä](samples/kayttoliittyma.png)

## Säätimet

| Osio | Säätimet | Selitys |
|---|---|---|
| Modulaatio-oskillaattori | Suhde, Harmoninen, Muoto, FM, FM-verho, AM | Modulaattorin taajuus = suhde × nuotti. **Harmoninen** lukitsee suhteen puolikkaisiin (1/4, 1/2, 1, 1,5, 2 …), jolloin äänet ovat sointuvia. Pois päältä vapaalla suhteella saa epäharmonisia kelloja. FM on läpi nollan menevä lineaarinen FM. AM täysillä = rengasmodulaatio |
| Pääoskillaattori | Viritys, Muoto, Taitto, Symmetria, Taitto-verho | Sini ↔ kolmio. **Taitto** on 259-henkinen sinitaittaja, ja **Symmetria** tekee taitosta epäsymmetrisen, jolloin mukaan tulevat parilliset yläsävelet ja nasaalinen sävy |
| Lowpass gate | Tila, Taso, Verho, Vaktrooli, Reso | **Combi** = suodin ja voimakkuus yhtä aikaa (klassinen), **LP** = vain suodin, **VCA** = vain voimakkuus. **Vaktrooli** on palautumisaika. Vaktrooli syttyy alle millisekunnissa ja palautuu sitä hitaammin, mitä pimeämpi se on, ja juuri tämä tekee iskusta elävän. Taso pitää portin auki koskettimen ollessa pohjassa |
| Verho | Attack, Decay, Pito | **Pito pois:** jokainen nuotti on isku (pluck), joka soi Decayn mittaisena, vaikka kosketin olisi pohjassa. **Pito päällä:** verho pysyy ylhäällä, kunnes kosketin nostetaan |
| Epävarmuus | Epävarmuus, Velocity | Buchlan *Source of Uncertainty* -henkinen: jokainen nuotti saa hieman eri taiton, FM:n, avauksen ja vireen, ja ääni ajelehtii hitaasti. Velocity = lyöntivoiman vaikutus porttiin |
| Pulssi ja sekvensseri | Pulssi, Tahti, Nopeus, askeleet 1–5, Askelia, Sekv. sävel, Puolisävelet, Sekv. sointi | Easelin **Pulser** ja 5-portainen **Sequential Voltage Source**. Pulssi on vapaa (Hz) tai tahdistettu isännän tempoon. **Isku** = pulssi iskee verhon uudestaan pohjassa olevilla nuoteilla (pidä kosketin pohjassa ja se rytmittää), **Askel** = askeltaa sekvensseriä, **Isku + askel** = molemmat. Sekvensseri ohjaa säveltä (puolisävelille lukittuna tai liukuvasti) ja sointia (taitto + FM). Rytmi alkaa alusta ensimmäisestä koskettimesta |
| Modulaatio: Matala | Matala-kytkin | Easelin LOW-alue: modulaattori hidastuu LFO:ksi (Suhde-nuppi = 0,25–16 Hz). FM tekee vibratoa ja AM tremoloa |
| Epävarmuus ja paine | Epävarmuus, Velocity, Paine LPG, Paine taitto | Kosketinpaine (MIDI aftertouch: kanava- tai nuottikohtainen) avaa porttia ja lisää taittoa |
| Ulos | Jousi, Leveys, Liuku, Mono, Voimakkuus | Jousikaiku (dispersio-allpassit viiveen silmukassa), äänien stereolevitys ja mono-tila liukuineen |

Kaikissa säätimissä on tooltip.

## Tehdaspresetit

| # | Preset | Näyte |
|---|---|---|
| 0 | Init | `samples/00_init.mp3` |
| 1 | Bongo | `samples/01_bongo.mp3` (klassinen isketty LPG) |
| 2 | Kello | `samples/02_kello.mp3` (epäharmoninen FM, suhde 3,41) |
| 3 | Goa-pluck | `samples/03_goa_pluck.mp3` |
| 4 | Easel-lead | `samples/04_easel_lead.mp3` (mono, pito, liuku) |
| 5 | Drone | `samples/05_drone.mp3` |
| 6 | Taittobasso | `samples/06_taittobasso.mp3` |
| 7 | Sadepisarat | `samples/07_sadepisarat.mp3` |
| 8 | Rengaskello | `samples/08_rengaskello.mp3` |
| 9 | Puupuhallin | `samples/09_puupuhallin.mp3` |
| 10 | Easel-sekvenssi | `samples/10_easel_sekvenssi.mp3` (pidä kosketin pohjassa: pulssi soittaa 5 askeleen sävelkuviota 1/8-tahdissa) |
| 11 | Pulssikello | `samples/11_pulssikello.mp3` (sointu pohjassa, vapaa pulssi iskee kelloja) |
| 12 | Vibrato-huilu | `samples/12_vibrato_huilu.mp3` (Matala: modulaattori vibratona) |
| 13 | Sointisekvenssi | `samples/13_sointisekvenssi.mp3` (sävel pysyy, taitto ja FM askeltavat 1/16) |
| 14 | Painelevy | `samples/14_painelevy.mp3` (paine avaa ja taittaa) |

Näytteet ovat sama 140 BPM:n kuvio ja kolmen nuotin sointu jokaisella presetillä.

## Rakentaminen

Yhteiset suotimet ja efektit tulevat [kirjasto](https://github.com/s2000591/kirjasto)-reposta git-submodulena:

```sh
git clone --recursive https://github.com/s2000591/wc
# tai jo kloonatussa: git submodule update --init
cmake -B build && cmake --build build --config Release
```

GitHub Actions kääntää Windows-version jokaisesta pushista (Artifacts: `Rannikko-Windows`). Kun versio nostetaan `CMakeLists.txt`:ssä, mainin build tekee julkaisun.

Testit ja demot:

```sh
cmake -B build -DWC_BUILD_TESTS=ON && cmake --build build --target RenderTest && ./build/RenderTest_artefacts/Release/RenderTest out
g++ -O2 -std=c++17 -Ilib/kirjasto/include tools/render.cpp -o render && ./render out   # moottori ilman JUCEa
```

## Ideoita myöhemmäksi

- Toinen LPG ja toinen ääni, kuten Easelissa (kaksi kanavaa)
- Kirjaston efektit (phaser, multiband) tänne valinnaisiksi

## Kevennys (v0.3.1, 1.1.2027)

Kuorma on noin puolet entisestä: aloitussoundi kuudella äänellä 15 → noin 7 % yhdestä ytimestä (pilvikone). Oskillaattorit, taittaja ja portin kyllästys lasketaan kaksi näytettä kerrallaan (SSE2), ja floor-kutsut korvattiin. Ylinäytteistys on edelleen 8×. Ääni on ennallaan: 31 koetta on bitilleen samoja. Ei kokeiltu DAWissa.

## Äänen siivous (v0.3.0, 7.12.2026)

Käyttäjä: soundi "jotenkin tosi ikävä ja käy korviin". Mittaus (pidetty nuotti, epäharmonisen energian osuus
0–20 kHz): korkeilla nuoteilla taitto ja FM tuottivat **-25 … -31 dB:n epäharmonisia piikkejä** (esim. C6, taitto 1:
-25 dB). Piikit olivat parittomien yläsävelten vieressä ±0,13 × f0, eli peruskellolla (48 kHz) syntyvää
laskostumista. Syy ei ollut oskillaattorien ylinäytteistys, vaan **LPG:n tulon pehmeä kyllästys**, joka toimi
peruskellolla kirkkaan (taitetun / FM) signaalin päällä. Lisäksi modulaattorin saha oli kaistarajoittamaton
(saha-FM: C4 -29 dB).

Korjaukset:
- LPG:n tulon kyllästys siirretty ylinäytteistettyyn silmukkaan (kirjasto: `VactrolLpg::inputSat = false`,
  `softSat()`). Ääni ja taso muuten ennallaan.
- Modulaattorin saha PolyBLEP-kaistarajoitettuna.
- Ylinäytteistys 4× → 8× (FM + taitto korkeilla nuoteilla -30 → -39 dB). Prosessorikuorma noin kaksinkertainen.

Tulos: kaikki mitatut tapaukset (taitto 0,3–1, symmetria, FM 0,3–0,6, FM + taitto, kolmio, saha-FM; C2–C6) mittauksen
pohjatasolla (noin -47 dB), paitsi FM + taitto C6:ssa -39 dB. Näytteet (samples/) renderöity uudelleen.

