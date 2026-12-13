# GlitchForge – plugin VST3 de glitch/stutter (original)

Efecto que corta el audio en trozos sincronizados al tempo y, al azar, aplica:
Stutter (repite), Reverse (invierte), Half Speed (mitad de velocidad/pitch), Gate (silencio) + Bitcrush.

## Como obtener el instalador (sin programar)
1. Crea una cuenta gratis en https://github.com
2. Boton "+" arriba a la derecha > "New repository" > nombre: GlitchForge > Create.
3. En la pagina del repositorio: "uploading an existing file" y arrastra TODO el contenido de esta carpeta
   (incluida la carpeta oculta .github). Luego "Commit changes".
4. Ve a la pestana "Actions". Se ejecuta solo "Build GlitchForge" (tarda ~10-15 min).
   Si no arranca: elige el workflow y pulsa "Run workflow".
5. Cuando termine (tilde verde), entra al run y baja en "Artifacts":
   descarga "GlitchForge-Installer" (zip con el .exe).
6. Ejecuta GlitchForge-Installer.exe (Windows puede avisar "editor desconocido": Mas informacion > Ejecutar de todos modos).

## Usarlo
- REAPER: Options > Preferences > Plug-ins > VST > Re-scan. Luego FX > busca "GlitchForge".
- Adobe Audition: Efectos > Administrador de plugins de audio > Buscar plugins > activar GlitchForge.
  Aparece en Efectos > VST3 (en multipista/forma de onda).

## Parametros
Rate (1/4-1/32), Glitch Chance, Stutter Repeats, interruptores de cada efecto,
Bitcrush Bits, Mix, Output dB.

## Version 1.1 – novedades
Nuevos efectos: Pitch Up, Tape Stop, Scatter. Nuevas perillas: Rate Reduce, Drive, Ring Mod (+ frecuencia), Lowpass.
Interfaz propia con perillas.
Para actualizar: en GitHub > Add file > Upload files, subi CMakeLists.txt y las carpetas Source e installer (reemplazan a las anteriores).

## Version 1.2 – secuenciador de 16 pasos
- Barras de volumen por paso (0 = corte total) = gating ritmico.
- Fila de modos por paso: NORM, SLOW, FAST, REV, STUT, STRCH (time-stretch sin cambiar el tono), STOP (tape stop).
- Perillas: STRETCH (0.25x-2x), GATE LENGTH (cuanto del paso queda abierto), GATE SMOOTH (suavizado de los cortes).
- Botones RANDOMIZE y CLEAR, y STEP RATE (1/4 a 1/32).
- SEQUENCER ON apagado = vuelve al modo de glitch aleatorio.
Para actualizar en GitHub: Add file > Upload files, subi CMakeLists.txt y las carpetas Source e installer.
