# Rannikko

West Coast -tyyppinen syntikka (VST3 + Standalone, Windows), Buchla Music Easelin ja 259/292-moduulien hengessä. Ääni syntyy FM:stä ja aaltotaittajasta, ja sen muotoilee **lowpass gate**. Siinä vaktrooli avaa suotimen ja voimakkuuden yhtä aikaa ja sulkeutuu luonnollisen hitaasti. Tuloksena on orgaaninen "plok"-isku.

Ääniketju (per ääni, 8-äänisesti polyfonisesti, oskillaattorit ja taittaja 4× ylinäytteistettyinä):

modulaatio-oskillaattori → FM / AM → pääoskillaattori → taittaja → lowpass gate (vaktrooli) → jousikaiku → turvaketju

## Säätimet

| Osio | Säätimet | Selitys |
|---|---|---|
| Modulaatio-oskillaattori | Suhde, Harmoninen, Muoto, FM, FM-verho, AM | Modulaattorin taajuus = suhde × nuotti. **Harmoninen** lukitsee suhteen puolikkaisiin (1/4, 1/2, 1, 1,5, 2 …), jolloin äänet ovat sointuvia. Pois päältä vapaalla suhteella saa epäharmonisia kelloja. FM on läpi nollan menevä lineaarinen FM. AM täysillä = rengasmodulaatio |
| Pääoskillaattori | Viritys, Muoto, Taitto, Symmetria, Taitto-verho | Sini ↔ kolmio. **Taitto** on 259-henkinen sinitaittaja, ja **Symmetria** tekee taitosta epäsymmetrisen, jolloin mukaan tulevat parilliset yläsävelet ja nasaalinen sävy |
| Lowpass gate | Tila, Taso, Verho, Vaktrooli, Reso | **Combi** = suodin ja voimakkuus yhtä aikaa (klassinen), **LP** = vain suodin, **VCA** = vain voimakkuus. **Vaktrooli** on palautumisaika. Vaktrooli syttyy alle millisekunnissa ja palautuu sitä hitaammin, mitä pimeämpi se on, ja juuri tämä tekee iskusta elävän. Taso pitää portin auki koskettimen ollessa pohjassa |
| Verho | Attack, Decay, Pito | **Pito pois:** jokainen nuotti on isku (pluck), joka soi Decayn mittaisena, vaikka kosketin olisi pohjassa. **Pito päällä:** verho pysyy ylhäällä, kunnes kosketin nostetaan |
| Epävarmuus | Epävarmuus, Velocity | Buchlan *Source of Uncertainty* -henkinen: jokainen nuotti saa hieman eri taiton, FM:n, avauksen ja vireen, ja ääni ajelehtii hitaasti. Velocity = lyöntivoiman vaikutus porttiin |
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
- 5-askelinen sekvensseri tai pulsseri (Easelin Pulser/Sequencer)
- Kirjaston efektit (phaser, multiband) tänne valinnaisiksi
