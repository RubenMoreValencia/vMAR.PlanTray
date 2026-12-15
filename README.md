# vMAR.PlanTray

**Planificación de referencias temporales para el ecosistema vMAR**  
**Candidata actual:** 0.1.5 · MP-F9 / PT-H01  
**Estado:** PT-H01 nativo macOS y consumidor RStudio aprobados según la evidencia revisada paso a paso; publicación remota pendiente.

`vMAR.PlanTray` ofrece una primitiva C23 de trayectorias quínticas para generar referencias temporales con condiciones de posición, velocidad y aceleración en ambos extremos. La revisión adaptativa por intervalos usa cotas de Bernstein con redondeo exterior para aceptar solo los tramos donde demuestra las restricciones declaradas; si el presupuesto o la profundidad no bastan, informa incertidumbre. Se conserva además la revisión rápida sobre malla fija.

## Relación con el ecosistema

El Plan Maestro sitúa PlanTray en MP-F9, después de las capacidades geométricas y cinemáticas requeridas. PlanTray entrega referencias factibles; CtrlMov las sigue. Este candidato inicia el contrato temporal sin cambiar otros motores ni declarar enlaces obligatorios. La primitiva H01 no consume todavía geometría, Opt, Contact, CinEstArt o CtrlMov.

```mermaid
flowchart LR
  B["Fronteras y duración"] --> P["vMAR.PlanTray · referencia quíntica"]
  P --> V["Evaluación q, dq, ddq, jerk"]
  P --> C["Cotas y cajas por intervalos"]
  V -. "composición posterior" .-> M["CtrlMov · seguimiento"]
```

## Capacidades PT-H01

- Dimensión `n` configurable.
- Interpolación quíntica por coordenada con condiciones de frontera de orden 0, 1 y 2.
- Evaluación temporal de posición, velocidad, aceleración y jerk.
- Revisión sobre una malla uniforme, incluyendo ambos extremos, de cotas por coordenada y cajas prohibidas.
- Revisión adaptativa en todo el intervalo temporal de cotas de posición, velocidad, aceleración y cajas prohibidas en coordenadas.
- Datos prestados por el consumidor; sin asignación dinámica ni estado global.
- Paquete CMake e interfaz C23.

## Límites de H01

La duración y los extremos los define el consumidor; este hito no busca tiempo mínimo, evita obstáculos mediante desvíos ni ofrece continuidad multi-segmento. La comprobación adaptativa cubre continuamente los polinomios y cajas declarados, bajo aritmética IEEE con compilación sin `fast-math`; no certifica la geometría física de un mecanismo. Las cajas son coordenadas prohibidas, no volúmenes de colisión de un sistema articulado. H01 no completa MP-F9.

## Compilación

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/plantray_quintic_example
```

La especificación con trazabilidad a los documentos rectores está en [`docs/SPEC_MP_F9_PLANTRAY_H01.md`](docs/SPEC_MP_F9_PLANTRAY_H01.md). El archivo [`docs/ESTADO.md`](docs/ESTADO.md) distingue implementación de aceptación.

## Revisión de portabilidad

La secuencia de soporte, instalación y ejecución está en [`docs/SECUENCIA_LOCAL_MACOS_R.md`](docs/SECUENCIA_LOCAL_MACOS_R.md), con etapas y evidencias resumidas en [`docs/TRAZABILIDAD_SOPORTE.csv`](docs/TRAZABILIDAD_SOPORTE.csv). Los resultados locales comunicados están en [`docs/RESULTADOS_PT_H01_MACOS.md`](docs/RESULTADOS_PT_H01_MACOS.md). Las puertas nativas son [`scripts/validate_macos.sh`](scripts/validate_macos.sh) y [`scripts/validate_linux.sh`](scripts/validate_linux.sh); el consumidor R/RStudio está en [`reference/run_in_RStudio_PlanTray_H01.R`](reference/run_in_RStudio_PlanTray_H01.R).

La aceptación nativa instala la biblioteca compartida y construye un consumidor C separado. Después, R enlaza esa instalación en la misma máquina y sistema operativo. El comprobador directo más corto es `scripts/validate_c23_quick.sh`; no reemplaza la secuencia con CMake e instalación.
