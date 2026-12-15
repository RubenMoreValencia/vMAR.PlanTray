# Estado de implementación

Fecha: 2026-12-14.

- Nombre aprobado en la conversación: `vMAR.PlanTray`.
- MP-F9/PT-H01 en candidata local 0.1.5.
- Implementadas: quíntica de frontera por coordenada; evaluación q/dq/ddq/jerk; restricciones muestreadas de posición, velocidad y aceleración; detección muestreada de cajas cerradas en coordenadas.
- Añadido en 0.1.1: cotas de Bernstein por intervalos, subdivisión adaptativa y estados distintos para infracción observada e incertidumbre por presupuesto/profundidad.
- Añadido en 0.1.2: comprobaciones nativas de contrato, ejecutor Linux y consumidor R vía puente `.C`.
- Añadido en 0.1.3: aceptación local secuencial Linux/macOS con CMake, CTest, ASan/UBSan, instalación, consumidor C externo, símbolos y hashes; R enlaza la biblioteca instalada.
- Añadido en 0.1.4: preparación local sin sobrescritura, inspección de soporte, dependencias y hashes, aceptación por SO, consumidor RStudio y actualización controlada para publicación.
- Añadido en 0.1.5: el consumidor R conserva los logs de compilación y presenta diagnóstico de ejecutable/estado al fallar.
- No implementado: búsqueda automática de duración, optimización, desvío de obstáculos, geometría de cuerpo rígido, detección continua de colisiones, multi-segmento, cinemática inversa, dinámica y conexión con CtrlMov.
- Dependencias: ninguna de compilación en H01; esta decisión no modifica D05.
- Linux GCC 14: `scripts/validate_c23_quick.sh`, ejemplo, consumidor C directo y compilación sintáctica del puente R PASS; ASan/UBSan PASS con LeakSanitizer desactivado por incompatibilidad del entorno.
- Darwin 24.6.0 (x86_64), Apple clang 17 y CMake 3.21.2: aceptación nativa PT-H01 PASS, incluidos CTest Release, consumidor C instalado, símbolos y CTest ASan/UBSan.
- La ejecución RStudio diagnosticó que `PKG_CFLAGS=-std=c2x -fno-fast-math` se dividía en el shell y `-fno-fast-math` intentaba ejecutarse como comando (estado 127). Se corrigió el entrecomillado en la misma candidata 0.1.5. La repetición reportó `R CMD SHLIB: PASS` y `R consumer: PASS`; `RESULTADO.txt` contiene `Native C sequence: PASS` y `R consumer: PASS`.
- Integración con motores posteriores, publicación, commit y tag siguen pendientes.
- La aceptación nativa se ejecutó antes de la corrección R; la biblioteca C y su ABI no cambiaron entre esa ejecución y la prueba R. Los resultados y límites de esta correspondencia se registran en `docs/RESULTADOS_PT_H01_MACOS.md`.

La revisión adaptativa certifica solo las restricciones matemáticas expresadas en el contrato, con aritmética IEEE sin `fast-math`. No presentar cajas de coordenadas como garantía de colisión libre de cuerpos físicos.
