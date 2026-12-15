# Registro de cambios

## 0.1.5 — diagnóstico reproducible del consumidor R

- Conserva por separado stdout y stderr de `R CMD SHLIB` en la carpeta de evidencia.
- Informa la ruta y disponibilidad del ejecutable R, estado de compilación y logs si falla.
- Prepara la carpeta de evidencia antes de compilar para no perder el diagnóstico.
- Corrige el entrecomillado de `PKG_CPPFLAGS`, `PKG_CFLAGS` y `PKG_LIBS` al pasarlos a `system2`; los espacios ya no se interpretan como comandos separados.


## 0.1.4 — trazabilidad de soporte local

- Añade el flujo de preparación local, inspección de dependencias y versiones, aceptación macOS/Linux, consumidor R y actualización para publicación.
- Añade los puntos de entrada `validate_macos.sh` y `validate_linux.sh`, con directorio de evidencia explícito y protección contra sobrescritura.
- Conserva el comprobador C23 rápido por separado.

## 0.1.3 — secuencia local C y consumidor instalado R

- Añade una secuencia de aceptación Linux/macOS con CMake, CTest, sanitizadores, instalación y consumidor C externo.
- Añade revisión de símbolos exportados e integridad de fuentes.
- Ajusta el consumidor R para enlazar la biblioteca compartida instalada y guardar su recibo.

## 0.1.2 — puertas Linux y consumidor R

- Añade comprobaciones nativas de contrato y un ejecutor Linux con opción ASan/UBSan.
- Añade adaptador `.C` y script R/RStudio que consumen la biblioteca C23.
- Documenta el estado real de cada puerta y los comandos de aceptación.

## 0.1.1 — candidata de factibilidad por intervalos

- Añade cotas de Bernstein con redondeo exterior y subdivisión adaptativa.
- Separa trayectoria infeasible de revisión inconclusa por límite de profundidad o presupuesto.
- Amplía el informe con intervalos revisados y el tramo pendiente de certificación.

## 0.1.0 — candidata inicial

- Añade interpolación quíntica con condiciones de posición, velocidad y aceleración en los extremos.
- Añade evaluación de posición, velocidad, aceleración y jerk.
- Añade revisión muestreada de límites y cajas prohibidas en coordenadas.
- Documenta los límites de factibilidad discreta y la composición diferida de MP-F9.
