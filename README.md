# The Castle - port per Windows (Unreal Engine 5.8)

Port fedele del gioco MSX + V9990. La logica C originale è portata quasi 1:1 in `Source/TheCastle/Private/Core`, che è C++ puro senza dipendenze da Unreal. Il core gira su un thread dedicato a passo con un VBlank virtuale a 50 Hz, come sulla VG-8020. Disegna in un framebuffer 256x212 che emula la V9990 in modo P1. `CastleHUD` mostra quel framebuffer a tutta finestra in 4:3 e legge tastiera e gamepad. Il PSG AY-3-8910 è emulato in tempo reale (`UCastlePsgSound`).

I dati (livelli, grafica, musica) sono gli header C generati dal progetto MSX (`MSX-THECASTLE/data`), copiati in `Data/` (`level/`, `v9990/`, `psg/`) così il progetto è autonomo. Per modificarli:
- grafica: nel progetto MSX modifica i PNG e lancia `python tools/v9990_gfx.py convert`;
- musica: nel progetto MSX modifica `tools/psg_audio.py` e rigeneralo;
- poi ricopia gli header aggiornati in `Data/` e ricompila.

## Requisiti
- Unreal Engine 5.8
- Visual Studio 2022 con il workload "Sviluppo di giochi con C++" (VS 2019 non basta)

## Avvio
Clic destro su `TheCastle.uproject` > "Generate Visual Studio project files", poi compila `TheCastleEditor` (Development Editor) e avvia.

## Comandi
| Azione | Tastiera | Gamepad |
|---|---|---|
| Muovi | frecce | D-pad / levetta |
| Salta | su | A |
| Raccogli / usa / conferma | Spazio | B (o X) |
| Conferma nel menu | Invio | Start |
| ESC (Game Over: turno/menu; menu iniziale: esci a Windows) | Esc o Backspace (nel PIE, Esc chiude la sessione) | Back |
| Debug: stanza successiva / precedente | Q / A | - |

## Test senza Unreal
`Tools/Headless/build_headless.bat`, da lanciare dal "x64 Native Tools Command Prompt for VS 2022", compila il core. Poi esegue una partita scriptata e salva screenshot BMP e `audio.wav` in `Tools/Headless/out`.
