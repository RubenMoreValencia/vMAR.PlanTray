# Resultados de aceptación local — vMAR.PlanTray PT-H01

**Fecha informada:** 2026-12-14  
**Fuente revisada:** candidata local 0.1.5; manifiesto SHA-256 verificado después de actualizar la carpeta.  
**Máquina:** Darwin 24.6.0, x86_64; macOS Sequoia 15.7.9.  
**Herramientas:** Apple clang 17, CMake 3.21.2, R 4.6.0.

## Aceptación nativa C

El usuario ejecutó `scripts/validate_macos.sh` para PT-H01. La salida comunicada informa:

- Integridad de todas las fuentes comprobada.
- CMake Release configurado y compilación completada.
- `plantray_contract`: CTest 1/1 aprobado.
- Instalación de `libvmar_plantray.dylib`, header y configuración CMake.
- Consumidor CMake instalado compilado y ejecutado: `installed PlanTray consumer PASS`; `q=[0.500000, -0.250000]`, `dq=[0.937500, -0.468750]`.
- Símbolos públicos: PASS.
- Compilación ASan/UBSan y CTest 1/1 aprobados.
- Comprobación final de hashes: todas las entradas OK.
- Cierre informado por el script: `Native C sequence PASS`.

## Consumidor RStudio

La primera ejecución permitió localizar un error de entrecomillado en las variables de entorno que `system2` entrega a `R CMD SHLIB`: el shell intentaba ejecutar `-fno-fast-math` como comando. Se corrigió el paso de `PKG_CPPFLAGS`, `PKG_CFLAGS` y `PKG_LIBS` dentro de la misma candidata 0.1.5, sin modificar el código C ni el ABI.

Tras actualizar la carpeta local y verificar sus hashes, el usuario volvió a ejecutar el script RStudio. Resultado comunicado:

- `R CMD SHLIB: PASS`.
- `vMAR.PlanTray R consumer: PASS`.
- Biblioteca enlazada desde `Validacion_vMAR_PlanTray_PT_H01/install/lib/libvmar_plantray.dylib`.
- `q(t=1)=[0.5, -0.25]` y `dq(t=1)=[0.9375, -0.46875]`.
- Siete intervalos certificados.
- El recibo `R_CONSUMER_PASS.txt` existe; `RESULTADO.txt` contiene `Native C sequence: PASS` y `R consumer: PASS`.

## Correspondencia y alcance de la evidencia

La puerta nativa C se ejecutó antes de corregir el consumidor R. La prueba R enlazó la biblioteca ya instalada por esa ejecución. La corrección de 0.1.5 afectó el script R y documentación; no cambió `src/plantray.c`, el header público ni el ABI. Por eso se conserva la evidencia nativa reportada y se asocia con la ejecución R sobre esa misma biblioteca. No se afirma que la secuencia nativa completa se haya vuelto a ejecutar después de la corrección documental/de script.

La aceptación reportada cubre PT-H01 en esta máquina y estos casos contractuales. No constituye todavía publicación, creación de release, commit/tag ni integración con otros motores.
