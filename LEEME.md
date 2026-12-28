# SERNA – GUITAR GSF · Etapa 1 (motor)

## Análisis
- Imagen: negro metálico, rojo, cromado; paneles Rasgueo, Punteo, Variaciones, 12 estilos, Mezcla, Efectos, Modo, medidor y teclado.
- Video GUITARRA CUMBIERA: no recibido; no se ha analizado.
- "Rasgueo" = BASE/APOYO/STACCATO; "Punteo" = ARPEGGIO.

## Mapa MIDI
| Entrada | Función |
|---|---|
| Notas 36-95 (en FL: C3 a B7) | Acorde mayor/menor |
| 24, 25, 26, 27 | Mantener: BASE, APOYO, STACCATO, ARPEGGIO |
| modo_velocity | menor que vel_baja: APOYO; media: BASE; desde vel_alta: STACCATO |

## Estructura
Actual: Source/ (PluginProcessor, ChordRecognition, PatternEngine, GuitarEngine).
Siguiente: Source/UI, Source/Sampler, Source/Presets, Assets, Samples.

## Muestras WAV a grabar (48 kHz, 24 bit, sin efectos)
Samples/{Sustain,Staccato,Mute,Slide,Vibrato}/<nota>_<v1-v3>_<down|up>_<rr1-rr4>.wav
Ejemplo: Samples/Sustain/E2_v2_down_rr1.wav. Notas cada 3 semitonos, de E2 a E5.
La etapa 1 todavía no carga WAV.

## Compilar (Windows)
1. Instalar Visual Studio 2022 ("Desarrollo para escritorio con C++"), CMake y Git.
2. Copiar esta carpeta, por ejemplo a C:\GSF.
3. cmake -B build -G "Visual Studio 17 2022" -A x64   (descarga JUCE)
4. cmake --build build --config Release
5. Copiar "build\GuitarGSF_artefacts\Release\VST3\GUITAR GSF.vst3" a C:\Program Files\Common Files\VST3
6. FL Studio: Options > Manage plugins > Find installed plugins; añadir GUITAR GSF.
7. Prueba: mantener C-E-G (debe sonar BASE en Do mayor); A-C-E (La menor); activar otras articulaciones y *_fx.

## Pendiente
Interfaz SERNA, sampler WAV, 12 estilos, 12 variaciones, punteo, EQ, medidor, teclado, presets.
